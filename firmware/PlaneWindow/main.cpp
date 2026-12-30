// Plane Window: a desk display of the planes overhead, for the Guition JC4827W543C (ESP32-S3, 4.3" 480x272
// touch). Core 1 draws and reads the touch panel. Core 0 does Wi-Fi, flight data, the settings page, and
// helps with drawing. Inspired by PlaneRadar (github.com/brokosz/PlaneRadar). None of its code is used here.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <bb_spi_lcd.h>
#include <esp_task_wdt.h>
#include <bb_captouch.h>
#include <algorithm>
#ifdef PW_SIM
#include "sim.h"
#endif
#include "app.h"
#include "web.h"

Settings cfg;
Sorting sorting[3];
Sky sky;
Today today;
SemaphoreHandle_t lock;
volatile bool wantLocate = false, wantFetch = false, wantForgetWifi = false, wantSleep = false,
              wantWake = false;
volatile int wantMode = -1;
volatile bool wantTrip = false, wantTrack = false, wantMetar = false, wantLook = false;
volatile int tripFound = 0;
Airport metar;
PwFav fav;
volatile bool wantFav = false;
long utcOff = 0;
bool timeOk = false;
char netState[40] = "STARTING";
static volatile bool online = false, portal = false, asleep = false, forced = false;
static char shown[8] = "";

static bool localOk() {
  return timeOk && (sky.tempOk || cfg.utcKnown);
}

static bool napTime();

BB_SPI_LCD lcd;
BBCapTouch touch;
static uint16_t *fb, *skyFast;
static uint16_t *strip;

// ---- drawing on two cores -----------------------------------------------------------------------
static void (*volatile job)(int);
static TaskHandle_t helper, screenTask;

static void helperLoop(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    job(0);
    xTaskNotifyGive(screenTask);
  }
}

static void both(void (*fn)(int)) {
  job = fn;
  xTaskNotifyGive(helper);
  fn(1);
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}

// ---- sending pixels: the panel is wired sideways, so rows of our tall picture become its columns ----
static float shadePos = 0; // the window shade: 0 up, 1 all the way down

// This stays on one core on purpose: the network needs the other one for its encryption, and starved of it
// the board restarts
static void push(const uint16_t *src, int y0, int rows) { // src starts at the picture's row 0
  const int w = PW_W;
  const int c0 = max(0, -cfg.nudge), wide = w; // nudged one way the picture starts further along the panel,
                                               // the other way its first columns fall off the edge
  lcd.setAddrWindow(cfg.flip ? PW_H - y0 - rows : y0, max(0, cfg.nudge), rows, wide - c0);
  for (int done = c0, end; done < wide; done = end) {
    end =
        min(done / 16 * 16 + 16, wide); // slow memory comes 16 pixels at a time, so use up each lot in one go
    int n = 0;
    for (int c = done; c < end; c++) {
      int px = cfg.flip ? c : w - 1 - c;
      const uint16_t *s = src + (cfg.flip ? y0 + rows - 1 : y0) * w + px;
      int step = cfg.flip ? -w : w;
      if (shadePos > 0) {
        for (int r = 0; r < rows; r++, s += step) {
          uint16_t v = pw_shade_over(*s, px, cfg.flip ? y0 + rows - 1 - r : y0 + r);
          strip[n++] = (uint16_t)(v << 8 | v >> 8);
        }
      } else {
        for (int r = 0; r < rows; r++, s += step) {
          uint16_t v = *s;
          strip[n++] = (uint16_t)(v << 8 | v >> 8);
        }
      }
    }
    lcd.pushPixels(strip, n, DRAW_TO_LCD);
  }
}

static void pushBoard(bool all) {
  int y, end;
  pw_dirty_rows(&y, &end);
  if (all) {
    y = PW_SKY;
    end = PW_H;
  }
  for (; y < end; y += 139) {
    push(fb, y, min(139, end - y));
  }
}

static uint32_t blinkAt = 0; // when it last blinked for a special plane
static char looked[8] = "";  // and which one

static void light(int v) {
  static int now = -1;
  if (v != now) {
    now = v;
    lcd.setBrightness(v);
  }
}

// ---- boards that aren't a plane ------------------------------------------------------------------
enum { LIVE, CLOCK, AIRPORT, RECAP, LOGBOOK, TRIP, TRACK, FAV, SIGN, LISTVIEW, FAVMAP };

enum { BOARDS = LISTVIEW };

static int mode = LIVE;
static bool pageUp = false;
static int pageKind = -1;
static char rowText[6][16];
static const char *rowPtr[6];

static void rows(const char *a, const char *b = "", const char *c = "", const char *d = "",
                 const char *e = "", const char *f = "") {
  const char *r[] = {a, b, c, d, e, f};
  for (int i = 0; i < 6; i++) {
    strlcpy(rowText[i], r[i], 16);
    rowPtr[i] = rowText[i];
  }
}

// The airport's own weather report. Plain words normally, the raw thing in pilot mode.
static uint32_t airportRim() {
  const char *c = metar.cat;
  return !metar.ok            ? 0
         : !strcmp(c, "VFR")  ? 0x2fcf6a
         : !strcmp(c, "MVFR") ? 0x3a7bff
         : !strcmp(c, "IFR")  ? 0xff3b30
                              : 0xe052e0;
} // the colours every flight app uses

// Easter egg: tap the Pearson weather board. A Volga-Dnepr An-124 landed there on 27 Feb 2022, hours before
// Canada shut its sky to Russian planes, and never left. The airport said in 2022 it bills 74 cents a minute
// to park, so the tab is that rate times the days.
static uint32_t eggUntil = 0;

static bool eggOn() {
  if (eggUntil && (int32_t)(eggUntil - millis()) <= 0) {
    eggUntil = 0; // cleared when it runs out, or it would come back when the clock wraps
  }
  return eggUntil && (!strcasecmp(cfg.wxAirport, "CYYZ") || !strcasecmp(cfg.wxAirport, "YYZ"));
}

static void fillEgg() {
  char d[16] = "", b[16] = "NO CLOCK YET";
  if (timeOk) {
    long n = ((long)time(nullptr) + utcOff - 1645920000L) / 86400L;
    snprintf(d, 16, "%ld DAYS", n);
    if (millis() / 6000 % 2) {
      strcpy(b, "AND COUNTING");
    } else {
      snprintf(b, 16, "BILL %.2fM", n * 1065.6 / 1e6);
    }
  }
  rows("RA82078", "ANTONOV AN-124", "STUCK AT YYZ", "SINCE FEB 2022", d, b);
}

static void fillAirport() {
  if (eggOn()) {
    fillEgg();
    return;
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  static Airport m;
  m = metar;
  xSemaphoreGive(lock);
  static const char *const W[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  bool flip = millis() / 6000 % 2;
  char w[16], v[24], k[16], e[16];
  if (!m.ok) {
    if (m.asked) {
      rows(cfg.wxAirport[0] ? cfg.wxAirport : "NO WX", "NO REPORT",
           cfg.wxAirport[0] ? "CHECK THE CODE" : "NEAR YOU");
    } else {
      rows("AIRPORT", "GETTING THE", "WEATHER");
    }
    return;
  }
  if (cfg.pilot) { // word-wrapped onto the five small rows, over two turns if it's a long one
    static const int L[] = {14, 14, 14, 13, 12};
    char out[2][5][16];
    memset(out, 0, sizeof out);
    int pg = 0, r = 0;
    char t[160];
    strlcpy(t, m.raw, sizeof t);
    for (char *q = strtok(t, " "); q && pg < 2; q = strtok(nullptr, " ")) {
      int have = strlen(out[pg][r]), n = strlen(q);
      if (have && have + 1 + n > L[r]) {
        if (++r > 4) {
          r = 0;
          if (++pg > 1) {
            break;
          }
        }
        have = 0;
      }
      snprintf(out[pg][r] + have, 16 - have, have ? " %s" : "%s", q);
    }
    int p = out[1][0][0] && flip;
    rows(m.id, out[p][0], out[p][1], out[p][2], out[p][3], out[p][4]);
    return;
  }
  if (!m.kts) {
    strcpy(w, "WIND CALM");
  } else if (m.gust) {
    snprintf(w, 16, "WIND %s %dG%d", m.swings ? "ANY" : W[((m.dir + 22) / 45) & 7], m.kts, m.gust);
  } else {
    snprintf(w, 16, "WIND %s %dKT", m.swings ? "ANY" : W[((m.dir + 22) / 45) & 7], m.kts);
  }
  snprintf(v, 16, "VIS %s MILE%s", m.vis, strcmp(m.vis, "1") ? "S" : "");
  if (m.what[0] && flip) {
    strlcpy(k, m.what, 14);
  } else if (!m.sky[0]) {
    strcpy(k, "SKY CLEAR");
  } else if (!m.base) {
    strcpy(k, "CLOUD ON DECK");
  } else {
    snprintf(k, 16, "CLOUD %dFT", m.base);
  }
  if (flip || !m.tempOk) {
    char h[8];
    clockText(h, sizeof h, m.at);
    snprintf(e, 16, "AT %s", h);
  } else {
    snprintf(e, 16, "%-6s %3dC", m.cat, m.tempC);
  }
  rows(m.id, m.name, w, v, k, e);
}

static void fillPage(int kind) {
  char a[16], b[16], c[16], e[16], g[16];
  long t = localNow();
  int y, m, d;
  dateFrom(t / 86400L, y, m, d);
  if (kind == CLOCK) {
    if (localOk()) {
      snprintf(a, 16, " %02d:%02d", localMin() / 60, localMin() % 60);
    } else {
      strcpy(a, " --:--");
    }
    snprintf(b, 16, "%s %d %s", DOW[(t / 86400L) % 7], d, MON[m - 1]);
    static const char *W[] = {"CLEAR", "CLOUDY", "RAIN", "SNOW", "FOG", "STORM"};
    if (sky.tempOk) {
      snprintf(c, 16, "%dC %s", sky.tempC, W[sky.weather]);
    } else {
      c[0] = 0;
    }
    rows(a, localOk() ? b : "", cfg.city, c, "", sky.fetchedAt && !sky.ok ? "NO SIGNAL" : "");
    if (cfg.pilot && timeOk) {
      long z = time(nullptr);
      snprintf(rowText[4], 16, "%02ld%02ld ZULU", z / 3600 % 24, z / 60 % 60);
    }
  } else if (kind == AIRPORT) {
    fillAirport();
  } else if (kind == RECAP) {
    snprintf(a, 16, "%d PLANES", today.planes);
    snprintf(b, 16, "BIG %s", today.big);
    if (today.oldest) {
      snprintf(c, 16, "OLDEST %d", today.oldest);
    } else {
      snprintf(c, 16, "NEW TO YOU %d", today.fresh);
    }
    if (today.lifers && millis() / 5000 % 2) {
      snprintf(c, 16, today.lifers > 1 ? "%d LIFERS" : "%d LIFER", today.lifers);
    }
    snprintf(e, 16, "FARTHEST %s", today.far);
    snprintf(g, 16, "MY RIDES %d", today.rides);
    rows("TODAY", a, b, c, e, g);
  } else if (kind == TRIP) {
    int hh = 0, mi = 0, got = sscanf(cfg.tripWhen, "%d-%d-%dT%d:%d", &y, &m, &d, &hh, &mi);
    if (got < 3 || (!cfg.tripTo[0] && !cfg.tripFlight[0])) {
      rows("NO TRIP", "ADD ONE AT", "PLANEWINDOW", ".LOCAL", "", "");
      return;
    }
    long day = daysFrom(y, m, d),
         left = ((long)airTime(cfg.tripWhen, cfg.tripFrom, 0) - (long)time(nullptr)) / 60;
    long days = day - t / 86400L;
    if (cfg.tripTo[0]) {
      snprintf(a, 16, "%s>%s", cfg.tripFrom, cfg.tripTo);
    } else {
      strlcpy(a, cfg.tripFlight, sizeof a);
    }
    const char *when = left > 0 ? "DEPARTS IN" : "HAVE FUN";
    snprintf(b, 16, "%s %d %s", DOW[((day % 7) + 7) % 7], d, MON[constrain(m, 1, 12) - 1]);
    if (got < 5) {
      when = days > 1 ? "DEPARTS IN" : days >= 0 ? "DEPARTS" : "HAVE FUN";
      if (days > 1) {
        snprintf(c, 16, "%ld DAYS", days);
      } else {
        strcpy(c, days == 1 ? "TOMORROW" : days == 0 ? "TODAY" : "");
      }
    } // no time given
    else if (left > 0) {
      snprintf(c, 16, "%ldD %02ldH %02ldM", left / 1440, left / 60 % 24, left % 60);
    } else {
      c[0] = 0;
    }
    rows(a, cfg.tripFlight[0] ? cfg.tripFlight : "YOUR FLIGHT", cfg.tripCity, b, when, c);
  } else if (kind == TRACK) {
    xSemaphoreTake(lock, portMAX_DELAY);
    Track k = trk;
    xSemaphoreGive(lock);
    if (!cfg.trackFlight[0]) {
      rows("TRACK", "SOMEONE'S", "FLIGHT AT", "PLANEWINDOW", ".LOCAL", "");
      return;
    }
    uint32_t now = time(nullptr);
    bool flip = millis() / 5000 % 2;
    char h[16];
    h[0] = c[0] = 0;
    if (k.route) {
      snprintf(a, 16, "%s>%s", k.from, k.to);
    } else {
      strlcpy(a, cfg.trackFlight, 16);
    }
    if (k.route) {
      snprintf(b, 16, "TO %s", k.city);
    } else {
      strcpy(b, k.asked ? "ROUTE UNKNOWN" : "");
    }
    if (k.up && !k.down && flip) {
      if (now - k.seen > 240) {
        int mi = (now - k.seen) / 60;
        snprintf(b, 16, mi < 100 ? "NO SIGNAL %dM" : "NO SIGNAL %dH", mi < 100 ? mi : mi / 60);
      } else if (cfg.pilot && k.f.alt_ft >= 18000) {
        snprintf(b, 16, "FL%03d   %3dKT", (k.f.alt_ft + 50) / 100, k.f.kts);
      } else {
        snprintf(b, 16, "%5dFT %3dKT", k.f.alt_ft, k.f.kts);
      }
    }
    {
      int sp = 14 - (int)strlen(cfg.trackFlight) - (int)strlen(k.f.type);
      snprintf(c, 16, "%s%*s%s", cfg.trackFlight, max(sp, 1), "", k.f.type);
    }
    if (!k.asked) {
      strcpy(e, "LOOKING");
      strcpy(g, "IT UP");
    } else if (!trackDue()) {
      sscanf(cfg.trackWhen, "%d-%d-%d", &y, &m, &d);
      long s = daysFrom(y, m, d);
      m = constrain(m, 1, 12);
      strcpy(e, "FLIES");
      snprintf(g, 16, "%s %d %s", DOW[((s % 7) + 7) % 7], d, MON[m - 1]);
    } else if (k.down && k.logged && flip) {
      strcpy(e, "SAVED IN");
      strcpy(g, "YOUR LOGBOOK");
    } else if (k.down) {
      if (!k.guess) {
        strcpy(e, "LANDED");
        clockText(h, 16, k.downAt);
        snprintf(g, 16, "AT %s", h);
      } else {
        strcpy(e, "SHOULD BE");
        strcpy(g, "DOWN BY NOW");
      }
    } else if (!k.up) {
      strcpy(e, k.ground ? "ON THE" : "NOT UP YET");
      strcpy(g, k.ground ? "GROUND" : "");
    } else if (k.ground) {
      strcpy(e, "ON THE");
      strcpy(g, "GROUND");
    } else if (k.route) {
      if (cfg.pilot) {
        snprintf(e, 16, "%.0fNM TO GO", trackLeft(k, now) / 1.852f);
      } else {
        snprintf(e, 16, "%.0fKM TO GO", trackLeft(k, now));
      }
      uint32_t at = trackLands(k, now);
      int mi = (at - now + 30) / 60;
      if (flip) {
        if (mi >= 60) {
          snprintf(g, 16, "IN %dH %02dM", mi / 60, mi % 60);
        } else {
          snprintf(g, 16, "IN %d MIN", mi);
        }
      } else {
        clockText(h, 16, at);
        snprintf(g, 16, "LANDS %s", h);
      }
    } else {
      strcpy(e, "IN THE AIR");
      g[0] = 0;
    }
    rows(a, cfg.trackWho[0] ? cfg.trackWho : "TRACKING", b, c, e, g);
  } else if (kind == FAV) {
    if (!cfg.fav[0]) {
      rows("NO FAVE", "PICK A PLANE", "AT", "PLANEWINDOW", ".LOCAL", "");
      return;
    }
    xSemaphoreTake(lock, portMAX_DELAY);
    PwFav v = fav;
    xSemaphoreGive(lock);
    char r[6][16];
    pw_fav_rows(&v, time(nullptr), utcOff, cfg.pilot, r);
    if (!timeOk && v.seen) {
      strcpy(r[3], "NO CLOCK YET");
      r[4][0] = r[5][0] = 0;
    }
    rows(r[0], r[1], r[2], r[3], r[4], r[5]);
  } else {
    rows(cfg.big, cfg.line);
  }
}

static void showPage(int kind) {
  fillPage(kind);
  static char typeUp[6] = "";
  bool typeNew =
      (kind == TRACK && strcmp(typeUp, trk.f.type)) ||
      (kind == FAV && strcmp(typeUp, fav.type)); // its type just became known, so the right plane can fly in
  static bool eggUp = false;
  bool egg = kind == AIRPORT && eggOn();
  if (!pageUp || pageKind != kind || typeNew || egg != eggUp) {
    PwFlight f;
    memset(&f, 0, sizeof f);
    bool plane = kind == TRIP && cfg.tripTo[0];
    eggUp = egg;
    if (egg) {
      strcpy(f.callsign, "VDA1");
      strcpy(f.type, "A124");
      strcpy(f.reg, "RA-82078");
      f.heading = 250;
      plane = true;
    } else if (kind == TRACK) {
      xSemaphoreTake(lock, portMAX_DELAY);
      f = trk.f;
      xSemaphoreGive(lock);
      strlcpy(typeUp, f.type, sizeof typeUp);
      plane = cfg.trackFlight[0] && f.type[0];
    } else if (kind == FAV) {
      xSemaphoreTake(lock, portMAX_DELAY);
      PwFav v = fav;
      xSemaphoreGive(lock);
      strlcpy(f.callsign, v.callsign[0] ? v.callsign : v.reg, sizeof f.callsign);
      strlcpy(f.type, v.type, sizeof f.type);
      strlcpy(f.reg, v.reg, sizeof f.reg);
      f.heading = 250;
      strlcpy(typeUp, f.type, sizeof typeUp);
      plane = cfg.fav[0] && f.type[0];
    } else if (plane) {
      char ic[5] = "ACA";
      pw_airline(cfg.tripFlight, ic);
      snprintf(f.callsign, sizeof f.callsign, "%s1", ic);
      strlcpy(f.type, cfg.tripType, sizeof f.type);
      f.heading = 200;
    }
    pw_page(rowPtr, plane ? &f : nullptr);
    pageUp = true;
    pageKind = kind;
  } else {
    pw_page_rows(rowPtr);
  }
  pw_rim(kind == AIRPORT ? airportRim() : 0);
}

// ---- the shade -------------------------------------------------------------------------------------
// Bedtime pulls it down before the screen goes dark, waking puts it back up, and you can pull it yourself
// from the top.
enum { SH_UP, SH_FALLING, SH_SHUT, SH_RISING, SH_HELD };

static int shade = SH_UP;
static uint32_t shadeAt = 0;
static float shadeFrom = 0;

static void shadeGo(int s) {
  shade = s;
  shadeAt = millis();
  shadeFrom = shadePos;
}

static void shadeStep(uint32_t now) {
  if (shade == SH_FALLING || shade == SH_RISING) {
    shadePos = pw_shade_move(shade == SH_FALLING, shadeFrom, now - shadeAt);
    if (shade == SH_FALLING && shadePos >= 1) {
      shadeGo(SH_SHUT);
    } else if (shade == SH_RISING && shadePos <= 0) {
      shade = SH_UP;
    }
  }
  int h = localMin() / 60;
  pw_shade_colour(cfg.shade);
  pw_shade(shadePos, shade != SH_RISING || shadeFrom < .98f ? "GOOD NIGHT"
                     : h >= 4 && h < 12                     ? "GOOD MORNING"
                                                            : "HELLO AGAIN");
}

// ---- touch ---------------------------------------------------------------------------------------
static uint32_t wakeUntil = 0, lastTouch = 0, modeSince = 0;
static Plane *view;
static int viewN = 0;
// ---- the logbook ----------------------------------------------------------------------------------
static int logTab = 0, logPage = 0, logPages = 1;
static bool logUp = false;
static uint16_t *logIdx;
static int logN = 0;

static void dayMonth(char *o, int d, int m) {
  snprintf(o, 16, "%02d %s", d, MON[constrain(m, 1, 12) - 1]);
}

static void hoursText(char *o, long min) {
  snprintf(o, 16, "%ld.%ld", (min + 3) / 60, (min + 3) % 60 / 6);
} // tenths of an hour, like every logbook

// Blanks go last whichever way it's pointing, and ties go newest first.
static int cmpText(const char *a, const char *b, bool down) {
  if (!a[0] || !b[0]) {
    return !a[0] && !b[0] ? 0 : a[0] ? -1 : 1;
  }
  int c = strcmp(a, b);
  return down ? -c : c;
}

static int cmpNum(uint32_t a, uint32_t b, bool down) {
  if (!a || !b) {
    return !a && !b ? 0 : a ? -1 : 1;
  }
  return a == b ? 0 : (a < b) != down ? -1 : 1;
}

static uint32_t logRev = 0;

static void sortLog(int tab) { // logIdx holds the order the page is shown in
  const int col = sorting[tab].col;
  const bool down = sorting[tab].down;
  logN = 0;
  if (tab == 1) {
    for (int i = 0; i < MAXS; i++) {
      if (seen[i].count) {
        logIdx[logN++] = i;
      }
    }
  } else {
    for (int n = tab ? nKind : nFlown; logN < n; logN++) {
      logIdx[logN] = logN;
    }
  }
  auto by = [&](uint16_t a, uint16_t b) {
    int c = 0;
    if (tab == 0) {
      const Flown &x = flown[a], &y = flown[b];
      switch (col) {
      case 0:
        c = cmpNum(x.date, y.date, down);
        break;
      case 1:
        c = cmpText(x.type, y.type, down);
        break;
      case 2:
        c = cmpText(x.reg, y.reg, down);
        break;
      case 3:
        c = cmpText(x.from, y.from, down);
        break;
      case 4:
        c = cmpText(x.to, y.to, down);
        break;
      default:
        c = cmpNum(x.min, y.min, down);
      }
      if (!c && !col) {
        return down ? a > b : a < b;
      }
      if (!c) {
        return a > b;
      }
    } else if (tab == 1) {
      const Seen &x = seen[a], &y = seen[b];
      switch (col) {
      case 0:
        c = cmpNum(x.first, y.first, down);
        break;
      case 1:
        c = cmpText(x.type, y.type, down);
        break;
      case 2:
        c = cmpText(x.reg, y.reg, down);
        break;
      case 3:
        c = cmpNum(x.count, y.count, down);
        break;
      default:
        c = cmpNum(x.last, y.last, down);
      }
      if (!c) {
        c = cmpNum(x.last, y.last, true);
      }
      if (!c) {
        return a < b;
      }
    } else {
      const Kind &x = kinds[a], &y = kinds[b];
      switch (col) {
      case 0:
        return down ? a > b : a < b;
      case 1:
        c = cmpNum(x.first, y.first, down);
        break;
      case 2:
        c = cmpText(x.type, y.type, down);
        break;
      case 3:
        c = cmpText(pw_type_name(x.type), pw_type_name(y.type), down);
        break;
      default:
        c = cmpNum(x.planes, y.planes, down);
      }
      if (!c) {
        return a > b;
      }
    }
    return c < 0;
  };
  std::sort(logIdx, logIdx + logN, by);
}

static void dayCell(char *o, int d, int m, int y, bool years) {
  if (years) {
    snprintf(o, 16, "%s '%02d", MON[constrain(m, 1, 12) - 1], y % 100);
  } else {
    dayMonth(o, d, m);
  }
} // out of date order a page can jump between years, so those say JUL '24 instead of the day

static void openMap(int page) {
  static PwHop *h = nullptr;
  if (!h) {
    h = (PwHop *)heap_caps_calloc(MAXF, sizeof(PwHop), MALLOC_CAP_SPIRAM);
  }
  if (!h) {
    return;
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  int n = nFlown;
  for (int i = 0; i < n; i++) {
    memcpy(h[i].from, flown[i].from, 4);
    memcpy(h[i].to, flown[i].to, 4);
    memcpy(h[i].flight, flown[i].fl, 8);
    h[i].min = flown[i].min;
  }
  logRev = bookRev;
  xSemaphoreGive(lock);
  logTab = 3;
  logPages = 2;
  logPage = constrain(page, 0, 1);
  pw_map(h, n, logPage);
  logUp = true;
}

static void openLog(int tab, int page) { // page -1 is wherever this section opens: the newest entries, or the
                                         // top once you've sorted it
  if (tab == 3) {
    return openMap(page);
  }
  static char t[PW_LOG_ROWS][6][16], foot[3][24], year[8];
  static PwLog L;
  memset(&L, 0, sizeof L);
  memset(t, 0, sizeof t);
  memset(foot, 0, sizeof foot);
  year[0] = 0;
  xSemaphoreTake(lock, portMAX_DELAY);
  const int sc = sorting[tab].col;
  if (page < 0 && (sc || sorting[tab].down)) {
    page = 0;
  }
  if (!logUp || logTab != tab || logRev != bookRev) {
    logRev = bookRev;
    sortLog(tab);
  }
  int n = logN;
  logPages = max(1, (n + PW_LOG_ROWS - 1) / PW_LOG_ROWS);
  logPage = page < 0 || page >= logPages ? logPages - 1 : page;
  logTab = tab;
  int at = logPage * PW_LOG_ROWS, cnt = min(PW_LOG_ROWS, n - at), y0 = 9999, y1 = 0, z0 = 9999, z1 = 0, y, m,
      d;
  auto split = [](uint32_t u, int &y, int &m, int &d) {
    dateFrom(((long)u + utcOff) / 86400L, y, m, d);
  };
  for (int r = 0; r < cnt; r++) {
    int i = logIdx[at + r];
    if (tab == 0) {
      y = flown[i].date / 10000;
    } else {
      split(tab == 1 ? seen[i].first : kinds[i].first, y, m, d);
    }
    y0 = min(y0, y);
    y1 = max(y1, y);
    if (tab == 1) {
      split(seen[i].last, y, m, d);
      z0 = min(z0, y);
      z1 = max(z1, y);
    }
  }
  for (int r = 0; r < cnt; r++) {
    int i = logIdx[at + r];
    if (tab == 0) {
      const Flown &f = flown[i];
      dayCell(t[r][0], f.date % 100, f.date / 100 % 100, f.date / 10000, sc && y0 != y1);
      strlcpy(t[r][1], f.type, 16);
      strlcpy(t[r][2], f.reg, 16);
      strlcpy(t[r][3], f.from, 16);
      strlcpy(t[r][4], f.to, 16);
      if (f.min) {
        hoursText(t[r][5], f.min);
      }
    } else if (tab == 1) {
      const Seen &s = seen[i];
      split(s.first, y, m, d);
      dayCell(t[r][0], d, m, y, sc && y0 != y1);
      strlcpy(t[r][1], s.type, 16);
      strlcpy(t[r][2], s.reg, 16);
      snprintf(t[r][3], 16, "X%d", s.count);
      split(s.last, y, m, d);
      dayCell(t[r][4], d, m, y, sc != 4 && z0 != z1);
      L.red[r] = s.special;
    } else {
      const Kind &k = kinds[i];
      snprintf(t[r][0], 16, "%d", i + 1);
      split(k.first, y, m, d);
      dayCell(t[r][1], d, m, y, sc > 1 && y0 != y1);
      strlcpy(t[r][2], k.type, 16);
      strlcpy(t[r][3], pw_type_name(k.type), 16);
      snprintf(t[r][4], 16, "%d", k.planes);
      L.red[r] = k.special;
    }
    for (int c = 0; c < 6; c++) {
      L.cell[r][c] = t[r][c];
    }
  }
  if (cnt > 0) {
    if (y0 == y1) {
      snprintf(year, sizeof year, "%d", y0);
    } else {
      snprintf(year, sizeof year, "%02d/%02d", y0 % 100, y1 % 100);
    }
  }
  if (tab == 0) {
    long pg = 0, before = 0, all = 0;
    for (int i = 0; i < n; i++) {
      int v = flown[logIdx[i]].min;
      all += v;
      if (i < at) {
        before += v;
      } else if (i < at + cnt) {
        pg += v;
      }
    }
    L.foot[0][0] = "THIS PAGE";
    L.foot[1][0] = "BROUGHT FORWARD";
    L.foot[2][0] = all ? "TOTAL HOURS" : "TOTAL FLIGHTS";
    if (all) {
      hoursText(foot[0], pg);
      hoursText(foot[1], before);
      hoursText(foot[2], all);
    } else {
      snprintf(foot[0], 24, "%d", cnt);
      snprintf(foot[1], 24, "%d", at);
      snprintf(foot[2], 24, "%d", n);
    }
    if (!n) {
      L.note[0] = "NOTHING IN HERE YET.";
      L.note[1] = "ADD YOURS IN THE SETTINGS.";
    }
  } else if (tab == 1) {
    uint32_t sum = 0;
    const Seen *top = nullptr;
    for (int i = 0; i < n; i++) {
      const Seen &s = seen[logIdx[i]];
      sum += s.count;
      if (!top || s.count > top->count) {
        top = &s;
      }
    }
    L.foot[0][0] = "DIFFERENT PLANES";
    snprintf(foot[0], 24, "%d", n);
    L.foot[1][0] = "SIGHTINGS";
    snprintf(foot[1], 24, "%lu", (unsigned long)sum);
    L.foot[2][0] = "MOST OFTEN";
    if (top) {
      snprintf(foot[2], 24, "%s X%d", top->reg, top->count);
    }
    if (!n) {
      L.note[0] = "WAITING FOR THE FIRST PLANE.";
    }
  } else {
    int big = 0;
    const char *bn = "";
    for (int i = 0; i < nKind; i++) {
      int z = pw_size(kinds[i].type);
      if (z > big) {
        big = z;
        bn = pw_type_name(kinds[i].type);
      }
    }
    L.foot[0][0] = "TYPES SPOTTED";
    snprintf(foot[0], 24, "%d", n);
    L.foot[1][0] = "BIGGEST";
    strlcpy(foot[1], bn, 24);
    L.foot[2][0] = "NEWEST";
    if (nKind) {
      strlcpy(foot[2], pw_type_name(kinds[nKind - 1].type), 24);
    }
    if (!n) {
      L.note[0] = "WAITING FOR THE FIRST PLANE.";
    }
  }
  xSemaphoreGive(lock);
  for (int i = 0; i < 3; i++) {
    L.foot[i][1] = foot[i];
  }
  L.year = year;
  L.tab = tab;
  L.page = logPage;
  L.pages = logPages;
  L.rows = max(cnt, 0);
  L.sort = sc;
  L.down = sorting[tab].down;
  pw_log(&L);
  logUp = true;
}

// Tap a heading to sort by it, tap again to flip it. Numbers and dates start with the biggest or newest,
// words start at A.
static void sortBy(int col) {
  if (logTab > 2) {
    return;
  }
  static const uint8_t BIG[3] = {0b100001, 0b011001, 0b010010};
  Sorting &s = sorting[logTab];
  if (s.col == col) {
    s.down ^= 1;
  } else {
    s.col = col;
    s.down = BIG[logTab] >> col & 1;
  }
  saveSorting();
  logUp = false;
  openLog(logTab, 0);
}

static bool paper() {
  return mode == LISTVIEW || mode == LOGBOOK || mode == FAVMAP;
} // pages that cover the whole screen

static void go(int m) {
  if (paper()) {
    pw_list_close();
  }
  logUp = false;
  mode = m;
  pageUp = false;
  modeSince = millis();
}

static void openList() {
  xSemaphoreTake(lock, portMAX_DELAY);
  viewN = sky.n;
  memcpy(view, sky.p, viewN * sizeof(Plane));
  xSemaphoreGive(lock);
  static PwFlight l[PW_LIST_ROWS];
  int n = min(viewN, PW_LIST_ROWS);
  for (int i = 0; i < n; i++) {
    l[i] = view[i].f;
  }
  mode = LISTVIEW;
  pw_list(l, n);
  modeSince = millis();
}

static uint32_t mapSeen = 0, mapAt = 0; // the sighting it shows, and when it was drawn

static bool openFavMap() { // false if it's never been seen, so there's nowhere to point
  xSemaphoreTake(lock, portMAX_DELAY);
  PwFav v = fav;
  xSemaphoreGive(lock);
  if (!v.seen || !timeOk) {
    return false;
  }
  if (mode != FAVMAP) {
    modeSince = millis();
  }
  mode = FAVMAP;
  mapSeen = v.seen;
  mapAt = millis();
  pw_fav_map(&v, time(nullptr));
  return true;
}

static char pinned[8] = "";
static uint32_t pinnedAt = 0; // a plane picked from the list stays up for a minute

static void tap(int x, int y) {
  if (mode == LISTVIEW) {
    int i = pw_list_hit(y);
    go(LIVE);
    if (i >= 0 && i < viewN) {
      strlcpy(pinned, view[i].hex, sizeof pinned);
      strlcpy(shown, view[i].hex, sizeof shown);
      strlcpy(wantRoute, view[i].hex, sizeof wantRoute);
      wantFetch = true;
      pinnedAt = millis();
      PwFlight f = view[i].f;
      pw_show(&f);
    }
    return;
  }
  if (mode == FAVMAP) {
    go(FAV);
    return;
  }
  if (mode == LOGBOOK) {
    int h = pw_log_hit(x, y);
    if (h >= 10) {
      sortBy(h - 10);
    } else if (h < 4) {
      if (h != logTab || !logUp) {
        openLog(h, -1);
      }
    } else {
      int p = logPage + (h == 5 ? 1 : -1);
      if (p >= 0 && p < logPages) {
        openLog(logTab, p);
      }
    }
    modeSince = millis();
    return;
  }
  if (y < PW_SKY) {
    pw_zoom();
  } else if (mode == AIRPORT && !eggOn() && (eggUntil = (millis() + 15000) | 1, eggOn())) {
    pageUp = false;
  } else if (mode != FAV || !openFavMap()) {
    eggUntil = 0;
    openList();
  } // a second tap puts the weather back and opens the list
}

static void swipe(int dir) {
  int m = mode == LISTVIEW ? LIVE : mode == FAVMAP ? FAV : mode;
  do {
    m = (m + dir + BOARDS) % BOARDS;
  } while ((m == TRACK && !cfg.trackFlight[0]) || (m == FAV && !cfg.fav[0]));
  go(m);
  int i = 0, n = 0;
  for (int k = 0; k < BOARDS; k++) {
    if ((k != TRACK || cfg.trackFlight[0]) && (k != FAV || cfg.fav[0])) {
      if (k < m) {
        i++;
      }
      n++;
    }
  }
  if (m != LOGBOOK) {
    pw_dots(i, n);
  }
} // no flight to track or no favourite, no board for it

static void touchPoll() {
  static uint32_t last = 0;
  static bool down = false, pull = false;
  static int x0, y0, x1, moved;
  static uint32_t t0;
  static float sy;
  if (millis() - last < 15) {
    return;
  }
  last = millis();
  TOUCHINFO ti;
  bool hit = touch.getSamples(&ti) > 0 && ti.count > 0;
  if (hit) {
    int X = ti.x[0], Y = ti.y[0];
    if (cfg.flip == cfg.touchFlip) {
      X = PW_H - 1 - X;
      Y = PW_W - 1 - Y;
    } // the touch layer on this board is mounted the other way up from the picture
    int py = constrain(X, 0, PW_H - 1), px = constrain(PW_W - 1 - Y, 0, PW_W - 1);
    lastTouch = millis();
    if (!down) {
      down = true;
      pull = false;
      x0 = x1 = px;
      y0 = py;
      moved = 0;
      t0 = millis();
    } else if (pull || (y0 < 110 && py - y0 > 22 && py - y0 > abs(px - x0) * 5 / 4 && online && !asleep &&
                        !paper() && shade == SH_UP)) {
      if (!pull) {
        sy = py;
      }
      sy += (py - sy) * .45f;
      pull = true;
      shade = SH_HELD;
      shadePos = constrain(sy / (float)PW_H, 0.02f, 0.97f);
    } // eased, because the touch chip wobbles a few pixels
    else {
      int dx = px - x1;
      moved += abs(dx) + abs(py - y0) / 8;
      x1 = px;
      if (y0 < PW_SKY && !paper() && !asleep) {
        pw_drag(dx);
      }
    }
  } else if (down && millis() - lastTouch > 60) {
    down = false;
    if (pull) {
      pull = false;
      if (shadePos > .45f) {
        shadeGo(SH_FALLING);
        wantSleep = true;
      } else {
        shadeGo(SH_RISING);
      }
      return;
    }
    if (asleep) {
      wantSleep = false;
      forced = false;
      wakeUntil = napTime() ? millis() + cfg.wakeMin * 60000UL : 0;
      return;
    }
    if (wakeUntil) {
      wakeUntil = millis() + cfg.wakeMin * 60000UL;
    }
    int dx = x1 - x0;
    if ((y0 >= PW_SKY || mode == LOGBOOK) && abs(dx) > 45) {
      swipe(dx < 0 ? 1 : -1);
    } else if (moved < 14 && millis() - t0 < 900) {
      tap(x1, y0);
    }
  }
}

// ---- network side --------------------------------------------------------------------------------
static WiFiManager wm;
#ifndef TRACK_HURRY
#define TRACK_HURRY 1
#define EMERG_HURRY 1
#define FAV_HURRY 1
#define FAV_HOLD 90000 // how long your favourite keeps the board when it takes off or lands
#endif
static void netLoop(void *) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("planewindow");
  wm.setConfigPortalBlocking(false);
  wm.setTitle("Plane window");
  wm.setClass("invert");
  wm.setShowInfoUpdate(false);
  wm.setScanDispPerc(true);
  wm.setMinimumSignalQuality(10);
  wm.setSaveConfigCallback([] { // forgot the password: setting up the Wi-Fi again takes the lock off
    cfg.pass[0] = 0;
    saveSettings();
  });
  if (!wm.autoConnect("PlaneWindow")) {
    portal = true;
  }
  uint32_t portalAt = millis(), nextSky = 0, nextWx = 0, backoff = 0;
  for (;;) {
    if (wantForgetWifi) {
      seenSave(true);
      vTaskDelay(pdMS_TO_TICKS(800));
      wm.resetSettings();
      ESP.restart();
    }
    if (WiFi.status() != WL_CONNECTED) {
      online = false;
      wm.process();
      if (portal && wm.getWiFiIsSaved() && !WiFi.softAPgetStationNum() && millis() - portalAt > 240000UL) {
        ESP.restart(); // router was probably just slow to come back
      }
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    if (!online) {
      wm.process();
      if (portal) {
        wm.stopConfigPortal();
        portal = false;
        vTaskDelay(pdMS_TO_TICKS(500));
      }
      configTime(0, 0, "pool.ntp.org", "time.google.com");
      for (int i = 0; i < 80 && time(nullptr) < 1700000000; i++) {
        vTaskDelay(pdMS_TO_TICKS(150));
      }
      timeOk = time(nullptr) > 1700000000;
      if (!webUp) {
        webBegin();
      }
      online = true;
      Serial.printf("[wifi] %s, clock %s\n", WiFi.localIP().toString().c_str(), timeOk ? "set" : "not set");
    }
    web.handleClient();
    if (!timeOk && time(nullptr) > 1700000000) {
      timeOk = true;
    }
    uint32_t now = millis();
    // nobody has answered for two minutes, so those planes are long gone
    if (sky.n && now - sky.fetchedAt > 120000 + cfg.refresh * 1000UL) {
      xSemaphoreTake(lock, portMAX_DELAY);
      sky.n = 0;
      sky.have = false;
      xSemaphoreGive(lock);
    }
    if (wantLocate || (cfg.lat == 0 && cfg.lon == 0 && (int32_t)(now - nextSky) >= 0)) {
      wantLocate = false;
      if (locate()) {
        nextWx = nextSky = 0;
        sky.have = false;
        wantMetar = true;
      } else {
        nextSky = now + 30000;
      }
    }
    static uint32_t nextTrack = 0;
    if (wantTrack) {
      wantTrack = false;
      nextTrack = now;
      xSemaphoreTake(lock, portMAX_DELAY);
      trk = Track();
      xSemaphoreGive(lock);
    }
    if (cfg.trackFlight[0] && (int32_t)(now - nextTrack) >= 0) {
      bool ok = fetchTrack();
      nextTrack = millis() + (!ok                                               ? 45000
                              : mode == TRACK && !asleep && trk.up && !trk.down ? 20000
                                                                                : 90000) /
                                 TRACK_HURRY;
    }
    if (wantLook) {
      wantLook = false;
      fetchLook();
    }
    static uint32_t handAt = 0;
    if (now - handAt > 5000) {
      handAt = now;
      tripHandover();
    }
    static uint32_t nextTrip = 0;
    if (wantTrip && (int32_t)(now - nextTrip) >= 0) {
      wantTrip = false;
      if (!lookupTrip()) {
        wantTrip = true;
        nextTrip = now + 60000;
      }
    }
    if (cfg.lat != 0 || cfg.lon != 0) {
      if ((int32_t)(now - nextWx) >= 0) {
        nextWx = now + (weather() ? 15 * 60000UL : 2 * 60000UL);
      }
      static uint32_t nextMetar = 0;
      if (wantMetar) {
        wantMetar = false;
        nextMetar = now;
        xSemaphoreTake(lock, portMAX_DELAY);
        metar = Airport();
        xSemaphoreGive(lock);
      }
      if (!asleep && (int32_t)(now - nextMetar) >= 0) {
        nextMetar = millis() + (fetchMetar() ? 10 * 60000UL : 90000UL);
      }
      static uint32_t nextEmerg = 0;
      static uint32_t skyAt = 0;
      if (!asleep && cfg.alerts && (int32_t)(now - nextEmerg) >= 0 && now - skyAt > 2000 &&
          (int32_t)(now - nextSky) < 0) {
        fetchEmergency();
        if ((int32_t)(nextSky - millis()) < 2000 || (emgAt && millis() - emgAt < 1000)) {
          nextSky = millis() + 2000; // the free services allow one question a second
        }
        nextEmerg =
            millis() + (codeWaiting() || (emgAt && millis() - emgAt < 90000) ? 15000 : 60000) / EMERG_HURRY;
      }
      // your favourite plane gets asked after between looks at the sky, so the two never land in the same
      // second. It carries on overnight, so the morning knows where it is
      static uint32_t nextFav = 0;
      if (wantFav) {
        wantFav = false;
        nextFav = now;
      }
      if (cfg.fav[0] && timeOk && (int32_t)(now - nextFav) >= 0 && now - skyAt > 2000 &&
          (asleep || (int32_t)(nextSky - now) > 2000)) {
        bool ok = fetchFav();
        xSemaphoreTake(lock, portMAX_DELAY);
        int w = pw_fav_wait(&fav, time(nullptr));
        xSemaphoreGive(lock);
        if ((mode == FAV || mode == FAVMAP) && !asleep) {
          w = min(w, 60);
        }
        nextFav = millis() + (ok ? w * 1000UL : 60000UL) / FAV_HURRY;
        if ((int32_t)(nextSky - millis()) < 2000) {
          nextSky = millis() + 2000;
        }
      }
      if (!asleep && (wantFetch || (int32_t)(now - nextSky) >= 0)) {
        wantFetch = false;
        bool ok = fetchSky();
        backoff = ok ? 0 : min<uint32_t>(backoff * 2 + 10000, 300000);
        skyAt = millis();
        nextSky = skyAt + cfg.refresh * 1000UL + backoff;
      }
    }
    seenSave(asleep);
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

// ---- start ---------------------------------------------------------------------------------------
static void *fast(size_t n) {
  return heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}

void setup() {
  Serial.begin(115200);
  // a secure connection can keep core 0 busy for longer than the usual 5 seconds. netGet gives up on one
  // after 15
  esp_task_wdt_config_t dog = {.timeout_ms = 25000, .idle_core_mask = 1, .trigger_panic = true};
  esp_task_wdt_reconfigure(&dog);
  lock = xSemaphoreCreateMutex();
  netBegin();
  loadSettings();
  loadFav();
  loadSorting();
  utcOff = cfg.utc;
  storeBegin();
  flownLoad();
  fb = (uint16_t *)heap_caps_aligned_calloc(32, PW_W * PW_H, 2, MALLOC_CAP_SPIRAM);
  void *work = heap_caps_malloc(PW_WORK_BYTES, MALLOC_CAP_SPIRAM);
  scan = (Plane *)heap_caps_calloc(MAXP, sizeof(Plane), MALLOC_CAP_SPIRAM);
  view = (Plane *)heap_caps_calloc(MAXP, sizeof(Plane), MALLOC_CAP_SPIRAM);
  routes = (Route *)heap_caps_calloc(MAXR, sizeof(Route), MALLOC_CAP_SPIRAM);
  logIdx = (uint16_t *)heap_caps_calloc(MAXS, 2, MALLOC_CAP_SPIRAM);
  strip = (uint16_t *)heap_caps_malloc(16 * PW_SKY * 2, MALLOC_CAP_DMA);
  lcd.begin(DISPLAY_CYD_543);
  lcd.setRotation(0);
  light(0);
  if (!fb || !work || !scan || !view || !routes || !strip || !logIdx || !flown || !seen || !kinds) {
    Serial.println("[boot] Not enough memory. Is PSRAM on?");
    light(200);
    lcd.fillScreen(0xF800);
    for (;;) {
      delay(1000);
    }
  }
  void *s0 = fast(PW_STRIP_BYTES), *s1 = fast(PW_STRIP_BYTES);
  skyFast =
      ESP.getFreeHeap() > 215000 ? (uint16_t *)fast(PW_W * PW_SKY * 2) : nullptr; // leave room for Wi-Fi
  Serial.printf("[boot] strips %d %d, sky %s, heap %u, psram %u\n", s0 != 0, s1 != 0,
                skyFast ? "fast" : "psram", ESP.getFreeHeap(), ESP.getFreePsram());
  screenTask = xTaskGetCurrentTaskHandle();
  xTaskCreatePinnedToCore(helperLoop, "draw", 6144, nullptr, 3, &helper, 0);
  pw_init(fb, skyFast, work, s0, s1);
  pw_cores(both);
  touch.init(TOUCH_CYD_543);
  pw_hour(12);
  rows(" HELLO", "PLANE WINDOW", "STARTING UP");
  pw_page(rowPtr, nullptr);
  pageUp = true;
  pageKind = 99;
  xTaskCreatePinnedToCore(netLoop, "net", 14336, nullptr, 1, nullptr, 0);
}

static bool napTime() {
  if (!cfg.sleepOn || !localOk()) {
    return false;
  }
  int m = localMin(), a = cfg.sleepFrom, b = cfg.sleepTo;
  return a < b ? m >= a && m < b : a > b && (m >= a || m < b); // the same time twice means never
}

void loop() {
  static uint32_t seq = 0, nextPage = 0, emptySince = 0, frames = 0, fpsAt = 0, boardAt = 0;
  static bool wasPortal = false;
  touchPoll();
  uint32_t now = millis(); // after the touch, so nothing it starts looks like it's from the future
  // asleep or awake
  if (wantSleep) {
    wantSleep = false;
    forced = true;
    wakeUntil = 0;
  }
  if (wantWake) {
    wantWake = false;
    forced = false;
    wakeUntil = now + max(cfg.wakeMin, 5) * 60000UL;
  }
  if (wakeUntil && (int32_t)(now - wakeUntil) >= 0) {
    wakeUntil = 0;
  }
  if (forced && napTime()) {
    forced = false; // from here the schedule takes over
  }
  bool nap = !portal && (online || asleep) && !wakeUntil && (forced || napTime());
  if (nap && !asleep) {
    if (shade == SH_UP || shade == SH_RISING) {
      shadeGo(SH_FALLING);
    } else if (shade == SH_SHUT && now - shadeAt > 700) {
      asleep = true;
      light(0);
    }
  } else if (!nap && (asleep || shade == SH_FALLING || shade == SH_SHUT)) {
    if (asleep) {
      wantFetch = true;
    }
    asleep = false;
    shadeGo(SH_RISING);
  }
  if (asleep) {
    delay(25);
    return;
  }
  if (wantMode >= 0) {
    go(wantMode);
    wantMode = -1;
  }
  {
    static int was = -1;
    if (was != cfg.pilot) {
      was = cfg.pilot;
      pw_pilot(was);
    }
  }
  float hour = localOk() ? localMin() / 60.f : 12;
  pw_hour(hour);
  static int wx = -1;
  int sees = sky.weather;
  if (metar.ok && metar.km < 60 && timeOk && (uint32_t)time(nullptr) - metar.at < 5400 &&
      !strcmp(metar.what, "THUNDERSTORM")) {
    sees = PW_STORM;
  }
  if (sees != wx) {
    wx = sees;
    pw_weather(wx);
  } // the airport can see a storm before the forecast does
  {
    static uint32_t moonAt = 0;
    static float la = 0;
    if (timeOk && (cfg.lat != 0 || cfg.lon != 0) && (!moonAt || now - moonAt > 60000 || la != cfg.lat)) {
      moonAt = now | 1;
      la = cfg.lat;
      pw_moon(time(nullptr), cfg.lat, cfg.lon);
    }
  }
  // what to show
  if (!online) {
    if (paper()) {
      go(LIVE); // these cover everything, so get them out of the way of the Wi-Fi message
    }
    if (portal != wasPortal || pageKind != (portal ? 98 : 99)) {
      wasPortal = portal;
      if (portal) {
        rows("SETUP", "ON YOUR PHONE", "JOIN WI-FI", "PLANEWINDOW");
      } else {
        rows(" HELLO", "PLANE WINDOW", "FINDING WI-FI");
      }
      pw_page(rowPtr, nullptr);
      pageUp = true;
      pageKind = portal ? 98 : 99;
      shown[0] = 0;
    }
  } else {
    static uint32_t helloUntil = 0;
    if (pageKind >= 98) { // just connected: show where the settings page is
      String ip = WiFi.localIP().toString();
      int cut = ip.length() > 14 ? ip.lastIndexOf('.') + 1 : ip.length();
      rows("ONLINE", "SETTINGS AT", "PLANEWINDOW", ".LOCAL  OR", ip.substring(0, cut).c_str(),
           ip.substring(cut).c_str());
      if (cut <= 13) {
      } else {
        strlcpy(rowText[4], ip.substring(0, 8).c_str(), 16);
        strlcpy(rowText[5], ip.substring(8).c_str(), 16);
      }
      pw_page(rowPtr, nullptr);
      pageUp = true;
      pageKind = 97;
      helloUntil = now + 14000;
    }
    if (pageKind == 97 && (int32_t)(now - helloUntil) < 0) {
      goto draw;
    }
    xSemaphoreTake(lock, portMAX_DELAY);
    bool fresh = sky.seq != seq, have = sky.have;
    Plane cur = sky.cur;
    if (pinned[0]) {
      if ((int32_t)(now - pinnedAt) > 60000 || (have && cur.f.emerg)) {
        pinned[0] = wantRoute[0] = 0;
      } else {
        for (int i = 0; i < sky.n; i++) {
          if (!strcmp(sky.p[i].hex, pinned)) {
            cur = sky.p[i];
            have = true;
            break;
          }
        }
      }
    }
    seq = sky.seq;
    xSemaphoreGive(lock);
    if (have) {
      emptySince = 0;
    } else if (!emptySince) {
      emptySince = now;
    }
    // a special plane pulls you back to the live view, once per visit
    static char called[8] = "";
    static int calledFor = 0;
    if (fresh && have && cfg.alerts && rankOf(cur) >= 2 &&
        (strcmp(called, cur.hex) || rankOf(cur) > calledFor)) {
      strlcpy(called, cur.hex, sizeof called);
      calledFor = rankOf(cur);
      if (rankOf(cur) == 5 ? mode != LIVE : mode != LIVE && !paper() && mode != TRACK) {
        go(LIVE);
      }
    }
    // your own flight takes over once when it leaves the ground, and whoever you're following does half an
    // hour out
    static bool left = false;
    if (trk.up && !trk.down) {
      if (!left) {
        left = true;
        if (!strcmp(cfg.trackWho, "OUR FLIGHT") && !paper()) {
          go(TRACK);
        }
      }
    } else if (!trk.up) {
      left = false;
    }
    static bool soon = false;
    if (trk.up && !trk.down && !trk.ground && trk.route && timeOk) {
      uint32_t t = time(nullptr);
      if (trackLands(trk, t) - t < 1800) {
        if (!soon) {
          soon = true;
          go(TRACK);
        }
      } else {
        soon = false;
      }
    } else if (!trk.up) {
      soon = false;
    }
    // your favourite plane taking off or landing gets the board for a minute and a half, then it goes back to
    // what was up. It doesn't butt in on the logbook, the list or an emergency
    static uint32_t favUntil = 0;
    static int favBack = LIVE;
    if (favEvent) {
      bool stale = millis() - favEventAt > 60000;
      favEvent = 0;
      if (!stale && cfg.fav[0] && !paper() && mode != FAV && !(have && cur.f.emerg)) {
        favBack = mode;
        go(FAV);
        favUntil = (now + FAV_HOLD) | 1;
      }
    }
    if (favUntil && (mode != FAV || (int32_t)(now - favUntil) >= 0)) {
      if (mode == FAV) {
        go(favBack);
      }
      favUntil = 0;
    }
    if (mode == LISTVIEW) {
      if ((int32_t)(now - modeSince) > 30000) {
        go(LIVE);
      }
    } else if (mode == FAVMAP) {
      if (!cfg.fav[0] || (int32_t)(now - modeSince) > 120000) {
        go(FAV);
      } else if (fav.seen != mapSeen || (int32_t)(now - mapAt) > 60000) {
        openFavMap();
      }
    } else if (mode == LOGBOOK) {
      if (!logUp) {
        openLog(logTab, -1);
      } else if (logRev != bookRev) {
        openLog(logTab, logPage);
      } else if ((int32_t)(now - modeSince) > 120000) {
        go(LIVE);
      }
    } else if (mode == LIVE) {
      if (have) {
        if (pageUp || strcmp(shown, cur.hex)) {
          pageUp = false;
          pageKind = -1;
          strlcpy(shown, cur.hex, sizeof shown);
          pw_show(&cur.f);
        } else if (fresh) {
          pw_update(&cur.f);
        }
        // blink once when a special plane gets close enough to see
        if (cfg.alerts && rankOf(cur) >= 1 && cur.f.dist_km <= 10 && strcmp(looked, cur.hex)) {
          strlcpy(looked, cur.hex, sizeof looked);
          blinkAt = now;
          pw_look();
        }
      } else if (now - emptySince > 45000 || !shown[0]) {
        int k = cfg.quiet ? SIGN : CLOCK;
        if (!pageUp || pageKind != k || (int32_t)(now - nextPage) >= 0) {
          showPage(k);
          shown[0] = 0;
          nextPage = now + 2000;
        }
      }
    } else if (!pageUp || (int32_t)(now - nextPage) >= 0) {
      showPage(mode);
      shown[0] = 0;
      nextPage = now + 1000;
    }
  }
draw:
  int bright = hour >= 7 && hour < 20 ? cfg.bright : cfg.nightBright;
  light(blinkAt && now - blinkAt < 2400 && (now - blinkAt) / 300 % 2 ? bright / 4 + 1 : bright);
  // draw a frame and send only what changed
  static bool shaded = false;
  shadeStep(now);
  if (shadePos > 0) {
    shaded = true;
  }
  static uint32_t drawing = 0, sending = 0; // microseconds, for the log
  uint32_t t0 = micros();
  pw_tick(now);
  uint32_t t1 = micros();
  drawing += t1 - t0;
  int d = pw_dirty();
  bool all = shaded;
  if (shaded) {
    d = 2;
  }
  {
    static int nudged = 0;
    if (nudged != cfg.nudge) {
      nudged = cfg.nudge;
      lcd.fillScreen(0);
      d = 2;
      all = true;
    }
  }
  if (shadePos <= 0) {
    shaded = false;
  }
  push(skyFast ? skyFast : fb, 0, PW_SKY);
  if (d == 2 || (d == 1 && now - boardAt > 180)) {
    boardAt = now;
    pushBoard(all);
  }
  sending += micros() - t1;
  frames++;
  if (now - fpsAt >= 10000) {
    Serial.printf("[draw] %.1f frames a second, %.1f ms to draw and %.1f to send\n",
                  frames * 1000.f / (now - fpsAt), drawing / 1000.f / frames, sending / 1000.f / frames);
    frames = drawing = sending = 0;
    fpsAt = now;
  }
  uint32_t took = millis() - now;
  if (took < 38) {
    delay(38 - took);
  } else {
    delay(1);
  }
}
#ifdef PW_SIM
#include "simrun.h"
#endif
