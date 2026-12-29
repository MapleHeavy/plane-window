// Everything that talks to the internet. Runs on core 0 so the picture never waits for it.
#pragma once
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <mbedtls/platform.h>
#include "app.h"
#include "store.h"

extern const uint8_t caStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caEnd[] asm("_binary_x509_crt_bundle_end");

struct PsramAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override {
    return heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  }

  void deallocate(void *p) override {
    heap_caps_free(p);
  }

  void *reallocate(void *p, size_t n) override {
    return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM);
  }
};

static PsramAlloc psa;

// A secure connection wants two 17 KB buffers in one piece each. There's plenty of slow memory, so they go
// there and leave the fast memory to Wi-Fi.
static void *tlsCalloc(size_t n, size_t s) {
  size_t b = n * s;
  void *p = b >= 4096 ? heap_caps_calloc(1, b, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : nullptr;
  return p ? p : heap_caps_calloc(n, s, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}

static void netBegin() {
  mbedtls_platform_set_calloc_free(tlsCalloc, heap_caps_free);
}

// GET with the certificate checked. Returns the HTTP status, body in out.
static int netGet(const char *url, String &out, int timeoutMs) {
  WiFiClientSecure c;
  c.setCACertBundle(caStart, caEnd - caStart);
  c.setHandshakeTimeout(15);
  HTTPClient h;
  h.setTimeout(timeoutMs);
  h.setConnectTimeout(8000);
  h.setReuse(false);
  h.setUserAgent("PlaneWindow/1.0 (desk display, personal use)");
  if (!h.begin(c, url)) {
    return -1;
  }
  int code = h.GET();
  if (code == 200 || code == 404) {
    out = h.getString();
  }
  h.end();
  if (code != 200) {
    Serial.printf("[net] %d %s\n", code, url);
  }
  return code;
}
#ifdef PW_SIM
static int get(const char *url, String &out, int = 0) {
  return simGet(url, out);
}
#else
static int get(const char *url, String &out, int timeoutMs = 12000) {
  return netGet(url, out, timeoutMs);
}
#endif
static String enc(const char *s) {
  String o;
  char b[4];
  for (; *s; s++) {
    if (isalnum((uint8_t)*s) || *s == '-' || *s == '.') {
      o += *s;
    } else {
      snprintf(b, sizeof b, "%%%02X", (uint8_t)*s);
      o += b;
    }
  }
  return o;
}

static float kmBetween(float a, float b, float c, float d) {
  float p = PI / 180, x = sinf((c - a) * p / 2), y = sinf((d - b) * p / 2),
        q = x * x + cosf(a * p) * cosf(c * p) * y * y;
  return 12742 * asinf(sqrtf(q));
}

static int bearingTo(float a, float b, float c, float d) {
  float p = PI / 180, y = sinf((d - b) * p) * cosf(c * p),
        x = cosf(a * p) * sinf(c * p) - sinf(a * p) * cosf(c * p) * cosf((d - b) * p);
  int t = (int)lroundf(atan2f(y, x) / p);
  return (t + 360) % 360;
}

static void upper(char *d, size_t n, const char *s) {
  size_t i = 0;
  for (; *s && i < n - 1; s++) {
    uint8_t c = *s;
    if (c == 0xC3 && s[1]) {
      c = *++s;
      static const char T[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY";
      c = c >= 0x80 && c < 0xC0 ? T[c - 0x80] : '-';
    } else if (c >= 0x80) {
      continue;
    }
    d[i++] = toupper(c);
  }
  d[i] = 0;
}

// ---- where are you ----------------------------------------------------------------------------
static bool locate() {
  float la, lo;
  String b;
  if (sscanf(cfg.place, " %f , %f", &la, &lo) == 2 && fabsf(la) <= 90 && fabsf(lo) <= 180) {
    cfg.lat = la;
    cfg.lon = lo;
    if (!cfg.city[0]) {
      strcpy(cfg.city, "HOME");
    }
    saveSettings();
    return true;
  }
  if (cfg.place[0]) {
    String u = "https://geocoding-api.open-meteo.com/v1/search?count=1&name=" + enc(cfg.place);
    if (get(u.c_str(), b) == 200) {
      JsonDocument d(&psa);
      if (!deserializeJson(d, b) && d["results"][0]["latitude"].is<float>()) {
        cfg.lat = d["results"][0]["latitude"];
        cfg.lon = d["results"][0]["longitude"];
        upper(cfg.city, sizeof cfg.city, d["results"][0]["name"] | "HOME");
        saveSettings();
        return true;
      }
    }
  }
  if (get("https://ipwho.is/", b) == 200) {
    JsonDocument d(&psa);
    if (!deserializeJson(d, b) && (d["success"] | false)) {
      cfg.lat = d["latitude"];
      cfg.lon = d["longitude"];
      upper(cfg.city, sizeof cfg.city, d["city"] | "HOME");
      saveSettings();
      return true;
    }
  }
  return cfg.lat != 0 || cfg.lon != 0;
}

// ---- weather and local time -------------------------------------------------------------------
static bool weather() {
  char u[200];
  snprintf(u, sizeof u,
           "https://api.open-meteo.com/v1/"
           "forecast?latitude=%.2f&longitude=%.2f&current=weather_code,temperature_2m&timezone=auto",
           cfg.lat, cfg.lon);
  String b;
  if (get(u, b) != 200) {
    return false;
  }
  JsonDocument d(&psa);
  if (deserializeJson(d, b)) {
    return false;
  }
  utcOff = d["utc_offset_seconds"] | 0L;
  if (!cfg.utcKnown || cfg.utc != utcOff) {
    cfg.utc = utcOff;
    cfg.utcKnown = true;
    saveSettings();
  }
  int c = d["current"]["weather_code"] | 0;
  int k = c >= 95                                        ? PW_STORM
          : (c >= 71 && c <= 77) || c == 85 || c == 86   ? PW_SNOW
          : (c >= 51 && c <= 67) || (c >= 80 && c <= 82) ? PW_RAIN
          : c == 45 || c == 48                           ? PW_FOG
          : c == 3                                       ? PW_CLOUD
                                                         : PW_CLEAR;
  xSemaphoreTake(lock, portMAX_DELAY);
  sky.weather = k;
  sky.tempC = (int)lroundf(d["current"]["temperature_2m"] | 0.0f);
  sky.tempOk = true;
  xSemaphoreGive(lock);
  return true;
}

// ---- weather at the nearest airport, the way pilots get it ----------------------------------------
static const char *weatherWord(const char *w) { // the part that matters most, in plain words
  static const char *const T[][2] = {{"TS", "THUNDERSTORM"},
                                     {"FZRA", "FREEZING RAIN"},
                                     {"FZDZ", "ICY DRIZZLE"},
                                     {"PL", "ICE PELLETS"},
                                     {"GR", "HAIL"},
                                     {"+SN", "HEAVY SNOW"},
                                     {"BLSN", "BLOWING SNOW"},
                                     {"-SN", "LIGHT SNOW"},
                                     {"SHSN", "SNOW SHOWERS"},
                                     {"SN", "SNOW"},
                                     {"+RA", "HEAVY RAIN"},
                                     {"-RA", "LIGHT RAIN"},
                                     {"SHRA", "SHOWERS"},
                                     {"RA", "RAIN"},
                                     {"DZ", "DRIZZLE"},
                                     {"FZFG", "ICY FOG"},
                                     {"FG", "FOG"},
                                     {"BR", "MIST"},
                                     {"FU", "SMOKE"},
                                     {"HZ", "HAZE"}};
  for (auto &t : T) {
    if (strstr(w, t[0])) {
      return t[1];
    }
  }
  return "";
}

static int parseMetar(
    const String &b,
    Airport &m) { // picks the closest station that sends a full report; 0 if none do, -1 if it's garbled
  JsonDocument flt(&psa);
  JsonObject a = flt.add<JsonObject>();
  for (const char *k : {"icaoId", "obsTime", "temp", "wdir", "wspd", "wgst", "visib", "wxString", "rawOb",
                        "lat", "lon", "name", "clouds", "fltCat"}) {
    a[k] = true;
  }
  JsonDocument d(&psa);
  if (deserializeJson(d, b, DeserializationOption::Filter(flt)) || !d.is<JsonArray>()) {
    return -1;
  }
  JsonObject best;
  float bk = 1e9f;
  for (JsonObject o : d.as<JsonArray>()) {
    if (!o["lat"].is<float>() || !o["wspd"].is<int>() || o["visib"].isNull() || !(o["fltCat"] | "")[0]) {
      continue;
    }
    float k = kmBetween(cfg.lat, cfg.lon, o["lat"], o["lon"]);
    if (k < bk) {
      bk = k;
      best = o;
    }
  }
  if (best.isNull()) {
    return 0;
  }
  JsonObject o = best;
  m = Airport();
  m.asked = m.ok = true;
  m.km = bk;
  upper(m.id, sizeof m.id, o["icaoId"] | "");
  upper(m.cat, sizeof m.cat, o["fltCat"] | "");
  m.at = o["obsTime"] | 0u;
  char full[60];
  upper(full, sizeof full, o["name"] | "");
  if (char *c = strchr(full, ',')) {
    *c = 0;
  }
  for (const char *w : {" INTL", " ARPT", " AIRPORT", " RGNL", " MUNI"}) {
    if (char *c = strstr(full, w)) {
      *c = 0; // "Toronto/Pearson Intl, ON, CA"
    }
  }
  {
    const char *s = full, *cut = strlen(full) > 14 ? strchr(full, '/') : nullptr;
    strlcpy(m.name, cut ? cut + 1 : s, sizeof m.name);
  }
  m.kts = o["wspd"];
  m.gust = o["wgst"] | 0;
  m.swings = !o["wdir"].is<int>();
  m.dir = o["wdir"] | 0;
  if (o["temp"].is<float>()) {
    m.tempOk = true;
    m.tempC = (int)lroundf(o["temp"].as<float>());
  }
  if (o["visib"].is<const char *>()) {
    upper(m.vis, sizeof m.vis, o["visib"]);
  } else {
    float v = o["visib"];
    snprintf(m.vis, sizeof m.vis, v < 3 && v != (int)v ? "%.1f" : "%.0f", v);
  }
  for (JsonObject c : o["clouds"].as<JsonArray>()) {
    const char *k = c["cover"] | "";
    bool solid = !strcmp(k, "BKN") || !strcmp(k, "OVC") || !strcmp(k, "OVX");
    if (!c["base"].is<int>() || (m.sky[0] && !solid)) {
      continue;
    }
    strlcpy(m.sky, k, 4);
    m.base = c["base"];
    if (solid) {
      break;
    }
  } // the first layer that covers the sky
  strlcpy(m.what, weatherWord(o["wxString"] | ""), sizeof m.what);
  {
    String r = o["rawOb"] | "";
    int i = r.indexOf(" RMK");
    if (i > 0) {
      r = r.substring(0, i);
    }
    i = r.indexOf(m.id);
    if (i >= 0) {
      r = r.substring(i + strlen(m.id));
    }
    r.replace("$", "");
    r.replace("=", "");
    r.trim();
    upper(m.raw, sizeof m.raw, r.c_str());
  }
  return 1;
}

static bool fetchMetar() { // false means try again soon
  char u[150];
  String b;
  Airport m;
  for (int i = 0; i < (cfg.wxAirport[0] ? 1 : 3); i++) {
    static const float R[] = {.5f, 1.5f, 4};
    float q = R[i] / max(.2f, cosf(cfg.lat * PI / 180));
    if (cfg.wxAirport[0]) {
      snprintf(u, sizeof u, "https://aviationweather.gov/api/data/metar?ids=%s&format=json", cfg.wxAirport);
    } else {
      snprintf(u, sizeof u, "https://aviationweather.gov/api/data/metar?bbox=%.1f,%.1f,%.1f,%.1f&format=json",
               cfg.lat - R[i], cfg.lon - q, cfg.lat + R[i], cfg.lon + q);
    }
    int code = get(u, b);
    if (code != 200 && code != 204) {
      return false;
    }
    int r = code == 204 || b.length() < 5 ? 0 : parseMetar(b, m);
    if (r < 0) {
      return false;
    }
    if (r) {
      break;
    }
  }
  m.asked = true;
  xSemaphoreTake(lock, portMAX_DELAY);
  metar = m;
  xSemaphoreGive(lock);
  return true;
}

// ---- routes, looked up by callsign and remembered ----------------------------------------------
struct Route {
  char cs[10], from[4], to[4], fc[16], tc[16];
  float fla, flo, tla, tlo;
  bool known;
  uint32_t used;
};

#define MAXR 64
static Route *routes;

static bool airlineCall(const char *c) {
  return isalpha((uint8_t)c[0]) && isalpha((uint8_t)c[1]) && isalpha((uint8_t)c[2]) && isdigit((uint8_t)c[3]);
}

static const Route *route(const char *cs, bool lookup) {
  if (!airlineCall(cs)) {
    return nullptr;
  }
  Route *old = &routes[0];
  for (int i = 0; i < MAXR; i++) {
    if (!strcmp(routes[i].cs, cs)) {
      routes[i].used = millis();
      return &routes[i];
    }
    if (routes[i].used < old->used) {
      old = &routes[i];
    }
  }
  if (!lookup) {
    return nullptr;
  }
  char u[80];
  snprintf(u, sizeof u, "https://api.adsbdb.com/v0/callsign/%s", cs);
  String b;
  int code = get(u, b, 8000);
  if (code != 200 && code != 404) {
    return nullptr;
  }
  memset(old, 0, sizeof *old);
  strlcpy(old->cs, cs, sizeof old->cs);
  old->used = millis();
  if (code == 200) {
    JsonDocument d(&psa);
    if (!deserializeJson(d, b)) {
      JsonObject r = d["response"]["flightroute"];
      const char *f = r["origin"]["iata_code"] | "", *t = r["destination"]["iata_code"] | "";
      if (f[0] && t[0]) {
        strlcpy(old->from, f, 4);
        strlcpy(old->to, t, 4);
        upper(old->fc, sizeof old->fc, r["origin"]["municipality"] | "");
        upper(old->tc, sizeof old->tc, r["destination"]["municipality"] | "");
        old->fla = r["origin"]["latitude"];
        old->flo = r["origin"]["longitude"];
        old->tla = r["destination"]["latitude"];
        old->tlo = r["destination"]["longitude"];
        old->known = true;
      }
    }
  }
  return old;
}

// A listed route can be last season's. If the plane is nowhere near that path, don't show it.
static bool plausible(const Route *r, float la, float lo) {
  float d = kmBetween(r->fla, r->flo, r->tla, r->tlo);
  return kmBetween(r->fla, r->flo, la, lo) + kmBetween(la, lo, r->tla, r->tlo) < d * 1.35f + 250;
}

// ---- your next flight: the airports and city from the flight number -----------------------------
static bool lookupTrip() { // false means try again later
  String b;
  int code = get(("https://api.adsbdb.com/v0/callsign/" + enc(cfg.tripFlight)).c_str(), b);
  if (code == 404) {
    tripFound = 3;
    return true;
  }
  if (code != 200) {
    return false;
  }
  JsonDocument d(&psa);
  if (deserializeJson(d, b)) {
    return false;
  }
  JsonObject r = d["response"]["flightroute"];
  const char *f = r["origin"]["iata_code"] | "", *t = r["destination"]["iata_code"] | "";
  if (!f[0] || !t[0]) {
    tripFound = 3;
    return true;
  }
  strlcpy(cfg.tripFrom, f, sizeof cfg.tripFrom);
  strlcpy(cfg.tripTo, t, sizeof cfg.tripTo);
  upper(cfg.tripCity, sizeof cfg.tripCity, r["destination"]["municipality"] | "");
  saveSettings();
  tripFound = 2;
  return true;
}

// ---- following one flight, anywhere in the world ------------------------------------------------
// Flight times are on the clock at the airport they leave from, so use that airport's zone if we know it.
// Gives real time, or 0.
static uint32_t airTime(const char *when, const char *port, int noTime) {
  int y, m, d, hh = 0, mi = 0, got = sscanf(when, "%d-%d-%dT%d:%d", &y, &m, &d, &hh, &mi);
  if (got < 3) {
    return 0;
  }
  long l = daysFrom(y, m, d) * 86400L + (got == 5 ? hh * 3600L + mi * 60L : noTime);
  uint32_t u = pw_airport_utc(port, l);
  return u ? u : (uint32_t)(l - utcOff);
}

struct Track {
  bool asked = false, tail = false, route = false, up = false, ground = false, down = false, guess = false,
       logged = false;
  char cs[12] = "", from[4] = "", to[4] = "", city[16] = "";
  float la = 0, lo = 0, a = 0, b = 0, km = 0, kms = .22f;
  PwFlight f = {};
  uint32_t seen = 0, upAt = 0, downAt = 0;
};

static Track trk;

static bool ours() {
  return !strcmp(cfg.trackWho, "OUR FLIGHT");
}

static uint32_t trackStart(const char *from) {
  uint32_t t = airTime(cfg.trackWhen, from, 0);
  return t && strchr(cfg.trackWhen, 'T') ? t - 3600 : t;
} // an hour early if you gave a time

static bool trackDue() {
  return (uint32_t)time(nullptr) >= trackStart(trk.from);
}

static float pad(float km) {
  return min(600.0f, km * 4);
} // a bit for the climb or the approach

static float trackLeft(const Track &t, uint32_t now) {
  return max(0.0f, t.km - (now > t.seen ? now - t.seen : 0) * t.kms);
} // keeps counting down between sightings, and over the ocean

static uint32_t trackLands(const Track &t, uint32_t now) {
  float left = trackLeft(t, now);
  return now + (uint32_t)(left / t.kms + pad(left));
}

// Your own flight goes in the logbook when it lands, with the plane and the hours. If it's already there,
// this only fills in the blanks.
static void landed(Track &t) {
  t.logged = true;
  Flown x;
  memset(&x, 0, sizeof x);
  int y, m, d;
  if (sscanf(cfg.trackWhen, "%d-%d-%d", &y, &m, &d) != 3) {
    return;
  }
  bool mine = !strcmp(cfg.tripFlight, cfg.trackFlight);
  x.date = y * 10000 + m * 100 + d;
  keepChars(x.reg, sizeof x.reg, t.f.reg, true);
  keepChars(x.type, sizeof x.type, t.f.type, false);
  keepChars(x.from, 4, mine && cfg.tripFrom[0] ? cfg.tripFrom : t.from, false);
  keepChars(x.to, 4, mine && cfg.tripTo[0] ? cfg.tripTo : t.to, false);
  keepChars(x.fl, sizeof x.fl, cfg.trackFlight, false);
  if (t.upAt && t.downAt > t.upAt) {
    x.min = constrain((int)((t.downAt - t.upAt + 30) / 60), 1, 1500);
  }
  bool ok = flownAdd(x);
  Serial.printf("[trip] %s down, %d minutes, %s\n", x.fl, x.min, ok ? "written in" : "already there");
}

static bool fetchTrack() { // false means try again soon
  Track t = trk;
  String b;
  char u[110];
  if (!t.asked) {
    int code = get(("https://api.adsbdb.com/v0/callsign/" + enc(cfg.trackFlight)).c_str(), b);
    if (code != 200 && code != 404) {
      return false;
    }
    strlcpy(t.cs, cfg.trackFlight, sizeof t.cs);
    t.asked = true;
    JsonDocument d(&psa);
    if (code == 200 && !deserializeJson(d, b)) {
      JsonObject r = d["response"]["flightroute"];
      strlcpy(t.cs, r["callsign_icao"] | t.cs, sizeof t.cs);
      const char *f = r["origin"]["iata_code"] | "", *o = r["destination"]["iata_code"] | "";
      if (f[0] && o[0]) {
        t.route = true;
        strlcpy(t.from, f, 4);
        strlcpy(t.to, o, 4);
        upper(t.city, sizeof t.city, r["destination"]["municipality"] | "");
        t.la = r["destination"]["latitude"];
        t.lo = r["destination"]["longitude"];
        t.a = r["origin"]["latitude"];
        t.b = r["origin"]["longitude"];
      }
    } else {
      char ic[5];
      if (strchr(t.cs, '-') || (t.cs[0] == 'N' && isdigit((uint8_t)t.cs[1]))) {
        t.tail = true;
      } else if (isdigit((uint8_t)t.cs[2]) && pw_airline(t.cs, ic)) {
        String c = String(ic) + (cfg.trackFlight + 2);
        strlcpy(t.cs, c.c_str(), sizeof t.cs);
      }
    }
  }
  uint32_t begin = trackStart(t.from);
  if (timeOk && (uint32_t)time(nullptr) >= begin) {
    bool got = false, seen = false;
    JsonDocument d(&psa);
    JsonDocument flt(&psa);
    JsonObject a = flt["ac"].add<JsonObject>();
    for (const char *k : {"r", "t", "lat", "lon", "alt_baro", "gs", "track", "year"}) {
      a[k] = true;
    }
    for (int i = 0; i < 2 && !got; i++) {
      snprintf(u, sizeof u, i ? "https://api.adsb.lol/v2/%s/%s" : "https://opendata.adsb.fi/api/v2/%s/%s",
               t.tail ? i ? "reg" : "registration" : "callsign", t.cs);
      got = get(u, b) == 200 && !deserializeJson(d, b, DeserializationOption::Filter(flt)) &&
            d["ac"].is<JsonArray>();
    }
    if (!got) {
      xSemaphoreTake(lock, portMAX_DELAY);
      trk = t;
      xSemaphoreGive(lock);
      return false;
    }
    uint32_t now = time(nullptr), eta = t.seen + (uint32_t)(t.km / t.kms + pad(t.km));
    if (t.up && !t.down && t.route && now > eta + 3 * 3600UL) {
      t.down = t.guess = true;
      t.downAt = eta;
    } // out of touch for hours after it was due, so anything using this number now is another day's flight
    for (JsonObject o : d["ac"].as<JsonArray>()) {
      if (!o["lat"].is<float>()) {
        continue;
      }
      seen = true;
      if (t.down && now - t.downAt > 1800) {
        break; // landed is landed, even if that plane heads out again
      }
      float gs = o["gs"] | 0.0f, away = t.route ? kmBetween(o["lat"], o["lon"], t.la, t.lo) : 0;
      bool air = o["alt_baro"].is<int>() && gs > 60;
      const char *ty = o["t"] | "";
      bool prop = !strncmp(ty, "DH8", 3) || !strncmp(ty, "AT", 2);
      float v = away > 250 && (o["alt_baro"] | 0) < 25000 ? max(gs, prop ? 330.0f : 440.0f) : max(gs, 120.0f),
            kms = v * 1.852f / 3600; // still climbing: use the speed it'll settle at
      if (air && !t.up) {
        bool from = t.route && (t.a != 0 || t.b != 0);
        float gone = from ? kmBetween(t.a, t.b, o["lat"], o["lon"]) : 0;
        uint32_t at = now - (uint32_t)(gone / kms + pad(gone));
        if (from && begin && at + (strchr(cfg.trackWhen, 'T') ? 7200 : 5400) < begin) {
          break;
        }
        t.upAt = at;
      } // it left before yours did: that's the one before, still on its way
      PwFlight &f = t.f;
      strlcpy(f.callsign, t.tail ? "" : t.cs, sizeof f.callsign);
      if (ty[0]) {
        upper(f.type, sizeof f.type, ty);
      }
      if ((o["r"] | "")[0]) {
        upper(f.reg, sizeof f.reg, o["r"] | "");
      }
      if (!f.callsign[0]) {
        strlcpy(f.callsign, f.reg, sizeof f.callsign);
      }
      pw_fix_type(&f);
      f.kts = (int)lroundf(gs);
      f.heading = (int)(o["track"] | 0.0f);
      f.alt_ft = air ? o["alt_baro"].as<int>() : 0;
      if (air) {
        t.kms = kms;
        t.up = true;
        t.ground = t.down = t.guess = false;
        t.km = away;
        t.seen = now;
      } else {
        t.ground = true;
        if (t.up && !t.down && (!t.route || away < 40)) {
          t.down = true;
          t.downAt = now;
        }
        t.km = away;
        t.seen = now;
      }
      break;
    }
    if (!seen && t.up && !t.down) {
      uint32_t gone = now - t.seen;
      if (t.route && t.km < 60 && t.f.alt_ft < 12000 && gone > 300) {
        t.down = true;
        t.downAt = t.seen + (uint32_t)(t.km / t.kms);
      } // dropped below the trackers right by the airport
      else if (t.route && trackLeft(t, now) <= 0 && gone > t.km / t.kms + 1800) {
        t.down = t.guess = true;
        t.downAt = eta;
      } // lost it on the way, but it's well past due
    }
    if (t.down && !t.logged && ours()) {
      landed(t);
    }
    if ((t.down && now - t.downAt > 4 * 3600UL) || (!t.up && ours() && now > begin + 30 * 3600UL)) {
      cfg.trackFlight[0] = cfg.trackWho[0] = cfg.trackWhen[0] = 0;
      saveSettings();
      t = Track();
    } // done, clean up after itself
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  trk = t;
  xSemaphoreGive(lock);
  return true;
}

// On the day of your own flight, the countdown hands it over to the tracker by itself.
static void tripHandover() {
  if (!cfg.tripTrack || !timeOk || !cfg.tripFlight[0] || !cfg.tripWhen[0] || cfg.trackFlight[0]) {
    return;
  }
  uint32_t from = airTime(cfg.tripWhen, cfg.tripFrom, 4 * 3600), l = time(nullptr);
  if (!from) {
    return;
  }
  if (strchr(cfg.tripWhen, 'T')) {
    from -= 3600;
  }
  if (l < from || l > from + 20 * 3600UL) {
    return; // an hour before it leaves, or 4 in the morning if you gave no time
  }
  uint32_t h = 2166136261u;
  for (const char *p = cfg.tripFlight; *p; p++) {
    h = (h ^ (uint8_t)*p) * 16777619u;
  }
  for (const char *p = cfg.tripWhen; *p; p++) {
    h = (h ^ (uint8_t)*p) * 16777619u;
  }
  if (h == cfg.tripDone) {
    return;
  }
  strlcpy(cfg.trackFlight, cfg.tripFlight, sizeof cfg.trackFlight);
  strcpy(cfg.trackWho, "OUR FLIGHT");
  strlcpy(cfg.trackWhen, cfg.tripWhen, sizeof cfg.trackWhen);
  cfg.tripDone = h;
  saveSettings();
  wantTrack = true;
  Serial.printf("[trip] following %s\n", cfg.trackFlight);
}

// Who's flying a number right now, for filling in today's flight on the settings page. A browser can't ask
// these services itself.
struct Look {
  char no[10] = "";
  int state = 0;
  char reg[10] = "", type[6] = "";
};

static Look look; // 1 looking, 2 done

static void fetchLook() {
  char u[110], c[12];
  strlcpy(c, look.no, sizeof c);
  if (isdigit((uint8_t)c[2])) {
    char ic[5];
    if (pw_airline(c, ic)) {
      snprintf(c, sizeof c, "%s%s", ic, look.no + 2);
    }
  }
  JsonDocument d(&psa);
  String b;
  for (int i = 0; i < 2; i++) {
    snprintf(u, sizeof u,
             i ? "https://api.adsb.lol/v2/callsign/%s" : "https://opendata.adsb.fi/api/v2/callsign/%s", c);
    if (get(u, b) != 200 || deserializeJson(d, b) || !d["ac"].is<JsonArray>()) {
      continue;
    }
    for (JsonObject o : d["ac"].as<JsonArray>()) {
      if ((o["r"] | "")[0]) {
        upper(look.reg, sizeof look.reg, o["r"] | "");
        PwFlight f;
        memset(&f, 0, sizeof f);
        strlcpy(f.callsign, c, sizeof f.callsign);
        strlcpy(f.reg, look.reg, sizeof f.reg);
        upper(f.type, sizeof f.type, o["t"] | "");
        pw_fix_type(&f);
        strlcpy(look.type, f.type, sizeof look.type);
        break;
      }
    }
    break;
  }
  look.state = 2;
}

static void clockText(char *o, size_t n, uint32_t at) {
  long l = (long)at + utcOff;
  snprintf(o, n, "%02ld:%02ld", l / 3600 % 24, l / 60 % 60);
}

// ---- the sky ----------------------------------------------------------------------------------
// A type you've never had before. In the first few days that's nearly everything, so it only starts jumping
// the queue after the first 25.
static int liferNo(const PwFlight &f, uint32_t now) {
  const Kind *k = f.type[0] ? kindFind(f.type) : nullptr;
  return k && !strcmp(k->reg, f.reg) && now - k->first < 3 * 3600UL ? (int)(k - kinds) + 1 : 0;
}

static bool newType(const PwFlight &f) {
  return timeOk && nKind >= 25 && f.type[0] && f.reg[0] && (!kindFind(f.type) || liferNo(f, time(nullptr)));
}

static bool wideLook(const Plane &p) {
  return p.f.emerg || p.f.fav || p.f.rare || p.f.flew[0] || newType(p.f);
}

static int rankOf(const Plane &p) {
  return p.f.emerg                         ? 5
         : p.f.rare == 3 || p.f.fav        ? 4
         : p.f.flew[0]                     ? 3
         : p.f.rare == 2 || p.f.lifer > 25 ? 2
                                           : p.f.rare;
}

static Plane *scan;
static float curKm = 0;
static uint32_t curSince = 0;

// 7700 is an emergency, 7600 a dead radio, 7500 a hijack. Pilots brush past them while turning the dial, so a
// plane has to still be sending it on a second look.
struct Code {
  char hex[8];
  int code;
  uint32_t first, last;
};

static Code codes[6];

static int checkCode(const char *hex, int code) {
  if (code != 7700 && code != 7600 && code != 7500) {
    return 0;
  }
  uint32_t now = millis();
  Code *c = nullptr, *old = &codes[0];
  for (auto &k : codes) {
    if (!strcmp(k.hex, hex) && k.code == code && k.last && now - k.last < 180000) {
      c = &k;
      break;
    }
    if (!k.last || k.last < old->last) {
      old = &k;
    }
  }
  if (!c) {
    *old = Code{"", code, now, now};
    strlcpy(old->hex, hex, sizeof old->hex);
    return 0;
  }
  c->last = now;
  return now - c->first >= 8000 ? code : 0;
}

static bool codeWaiting() {
  for (auto &k : codes) {
    if (k.last && millis() - k.last < 60000) {
      return true;
    }
  }
  return false;
}

static JsonDocument &planeFilter() {
  static JsonDocument flt(&psa);
  if (flt.isNull()) {
    JsonObject a = flt["ac"].add<JsonObject>();
    for (const char *k : {"hex", "flight", "r", "t", "lat", "lon", "alt_baro", "gs", "track", "category",
                          "year", "squawk", "mach", "baro_rate"}) {
      a[k] = true;
    }
  }
  return flt;
}

static bool readPlane(JsonObject o, Plane &q, int thisYear) {
  if (!o["alt_baro"].is<int>() || !o["lat"].is<float>()) {
    return false;
  }
  int alt = o["alt_baro"];
  if (alt < 150) {
    return false;
  }
  memset(&q, 0, sizeof q);
  q.lat = o["lat"];
  q.lon = o["lon"];
  strlcpy(q.hex, o["hex"] | "", sizeof q.hex);
  PwFlight &f = q.f;
  upper(f.callsign, sizeof f.callsign, o["flight"] | "");
  for (int i = strlen(f.callsign) - 1; i >= 0 && f.callsign[i] == ' '; i--) {
    f.callsign[i] = 0;
  }
  upper(f.reg, sizeof f.reg, o["r"] | "");
  f.fav = cfg.fav[0] && !strcmp(f.reg, cfg.fav);
  upper(f.type, sizeof f.type, o["t"] | "");
  strlcpy(f.cat, o["category"] | "", sizeof f.cat);
  strlcpy(f.squawk, o["squawk"] | "", sizeof f.squawk);
  if (!f.callsign[0]) {
    strlcpy(f.callsign, f.reg[0] ? f.reg : q.hex, sizeof f.callsign);
  }
  pw_fix_type(&f);
  f.alt_ft = alt;
  f.kts = (int)lroundf(o["gs"] | 0.0f);
  f.heading = (int)(o["track"] | 0.0f);
  f.mach = (int)lroundf((o["mach"] | 0.0f) * 100);
  f.vs = (int)(o["baro_rate"] | 0.0f);
  f.dist_km = kmBetween(cfg.lat, cfg.lon, q.lat, q.lon);
  f.bearing = bearingTo(cfg.lat, cfg.lon, q.lat, q.lon);
  int y = o["year"].is<int>() ? o["year"].as<int>() : atoi(o["year"] | "0");
  if (y > 1930 && y <= thisYear) {
    f.built = y;
    f.age = thisYear - y;
  }
  f.emerg = cfg.alerts ? checkCode(q.hex, atoi(f.squawk)) : 0;
  f.rare = pw_rarity(&f);
  int times;
  if (const Flown *w = flownFind(f.reg, &times)) {
    snprintf(f.flew, sizeof f.flew, "%d %s %02d", (int)(w->date % 100),
             MON[constrain((int)(w->date / 100 % 100), 1, 12) - 1], (int)(w->date / 10000 % 100));
    snprintf(f.flew_on, sizeof f.flew_on, "%s>%s", w->from, w->to);
    f.times = times;
  }
  return true;
}

static int parsePlanes(const String &b) {
  JsonDocument d(&psa);
  if (deserializeJson(d, b, DeserializationOption::Filter(planeFilter()))) {
    return -1;
  }
  if (!d["ac"].is<JsonArray>()) {
    return -1;
  }
  int n = 0, thisYear = 1970, m, dd;
  dateFrom(localNow() / 86400L, thisYear, m, dd);
  for (JsonObject o : d["ac"].as<JsonArray>()) {
    Plane q;
    if (!readPlane(o, q, thisYear)) {
      continue;
    }
    if (q.f.dist_km > cfg.radiusKm && !wideLook(q)) {
      continue;
    }
    int at = n < MAXP ? n : MAXP;
    while (at > 0 && scan[at - 1].f.dist_km > q.f.dist_km) {
      at--;
    }
    if (at >= MAXP) {
      continue;
    }
    if (n < MAXP) {
      n++;
    }
    memmove(scan + at + 1, scan + at, (n - 1 - at) * sizeof(Plane));
    scan[at] = q;
  }
  return n;
}

// Planes in trouble get spotted from farther out: there's a short worldwide list of anyone sending those
// codes.
#define EMERG_KM 250
static Plane emg;
static uint32_t emgAt = 0;

static bool fetchEmergency() {
  static const int CODE[] = {7700, 7600, 7700, 7500};
  static int turn = 0;
  static uint8_t src = 0;
  bool up = emgAt && millis() - emgAt < 90000;
  int code = up ? emg.f.emerg : CODE[turn++ & 3];
  char u[70];
  String b;
  snprintf(u, sizeof u, src ? "https://api.adsb.lol/v2/sqk/%d" : "https://opendata.adsb.fi/api/v2/sqk/%d",
           code);
  JsonDocument d(&psa);
  if (get(u, b) != 200 || deserializeJson(d, b, DeserializationOption::Filter(planeFilter())) ||
      !d["ac"].is<JsonArray>()) {
    src ^= 1;
    return false;
  }
  int y, m, dd;
  dateFrom(localNow() / 86400L, y, m, dd);
  float near = EMERG_KM;
  for (JsonObject o : d["ac"].as<JsonArray>()) {
    if (!o["lat"].is<float>() || kmBetween(cfg.lat, cfg.lon, o["lat"], o["lon"]) > EMERG_KM) {
      continue;
    }
    Plane q;
    if (!readPlane(o, q, y) || !q.f.emerg || q.f.dist_km > near) {
      continue;
    }
    near = q.f.dist_km;
    emg = q;
    emgAt = millis();
  }
  return true;
}

static void countToday(Plane &p, uint32_t now) {
  xSemaphoreTake(lock, portMAX_DELAY);
  Seen *s = seenFind(p.f.reg);
  if (!s) {
    xSemaphoreGive(lock);
    return;
  }
  int day = localNow() / 86400L;
  if (today.day != day) {
    today = Today();
    today.day = day;
  }
  if (now - s->last > 3UL * 3600UL) {
    bool newToday = (long)(s->last + utcOff) / 86400L != day || !s->count, first = !s->count;
    s->count++;
    if (first) {
      s->first = now;
    }
    seenDirty = true;
    if (p.f.type[0] && strcmp(p.f.type, "ZZZZ") && !s->type[0]) {
      strlcpy(s->type, p.f.type, sizeof s->type);
      Kind *k = kindFind(s->type);
      if (!k && nKind < MAXK) {
        k = &kinds[nKind];
        memset(k, 0, sizeof *k);
        strlcpy(k->reg, p.f.reg, sizeof k->reg);
        k->first = now;
        strlcpy(k->type, s->type, sizeof k->type);
        nKind++;
        today.lifers++;
      }
      if (k && k->planes < 65535) {
        k->planes++;
      }
      if (k && p.f.rare) {
        k->special = 1;
      }
    }
    if (p.f.rare || p.f.flew[0] || p.f.emerg) {
      s->special = 1;
    }
    if (newToday) {
      today.planes++;
      if (first) {
        today.fresh++;
      }
      if (p.f.flew[0]) {
        today.rides++;
      }
      int z = pw_size(p.f.type);
      if (z > today.bigSize) {
        today.bigSize = z;
        strlcpy(today.big, pw_type_name(p.f.type), sizeof today.big);
      }
      if (p.f.built && (!today.oldest || p.f.built < today.oldest)) {
        today.oldest = p.f.built;
      }
    }
  }
  s->last = now;
  p.f.seen = s->count;
  p.f.lifer = liferNo(p.f, now);
  xSemaphoreGive(lock);
}

// ---- your favourite plane, wherever it is ------------------------------------------------------------
// One tail number, asked after every few minutes. The rules for what counts as taking off and landing are in
// planewindow.c, shared with the phone app.
static volatile int favEvent = 0;
static volatile uint32_t favEventAt = 0; // it just took off or landed, for the screen side to announce

static void favKeep(bool now) {
  static PwFav saved;
  static uint32_t at = 0;
  xSemaphoreTake(lock, portMAX_DELAY);
  PwFav v = fav;
  xSemaphoreGive(lock); // flash wears out, so only what's changed, and not more than every half hour unless
                        // something happened
  if (!memcmp(&v, &saved, sizeof v) || (!now && at && millis() - at < 30 * 60000UL)) {
    return;
  }
  saved = v;
  at = millis() | 1;
  saveFav();
}

static bool fetchFav() { // false means try again soon
  char reg[10], u[80];
  strlcpy(reg, cfg.fav, sizeof reg);
  if (!reg[0]) {
    return true;
  }
  static uint8_t src = 0;
  String b;
  JsonDocument d(&psa);
  bool got = false;
  for (int i = 0; i < 2 && !got; i++) {
    snprintf(u, sizeof u,
             src ? "https://api.adsb.lol/v2/reg/%s" : "https://opendata.adsb.fi/api/v2/registration/%s", reg);
    got = get(u, b) == 200 && !deserializeJson(d, b, DeserializationOption::Filter(planeFilter())) &&
          d["ac"].is<JsonArray>();
    if (!got) {
      src ^= 1;
    }
  }
  if (!got) {
    return false;
  }
  PwFlight f;
  memset(&f, 0, sizeof f);
  bool have = false, air = false;
  float la = 0, lo = 0;
  uint32_t now = time(nullptr);
  for (JsonObject o : d["ac"].as<JsonArray>()) {
    char r[10];
    upper(r, sizeof r, o["r"] | "");
    if (strcmp(r, reg) || !o["lat"].is<float>()) {
      continue; // only the tail we asked for, and only if they know where it is
    }
    have = true;
    la = o["lat"];
    lo = o["lon"];
    float gs = o["gs"] | 0.0f;
    air = o["alt_baro"].is<int>() && gs > 60;
    strlcpy(f.reg, reg, sizeof f.reg);
    upper(f.type, sizeof f.type, o["t"] | "");
    upper(f.callsign, sizeof f.callsign, o["flight"] | "");
    for (int i = strlen(f.callsign) - 1; i >= 0 && f.callsign[i] == ' '; i--) {
      f.callsign[i] = 0;
    }
    if (!f.callsign[0]) {
      strlcpy(f.callsign, reg, sizeof f.callsign);
    }
    pw_fix_type(&f);
    f.alt_ft = air ? o["alt_baro"].as<int>() : 0;
    f.kts = (int)lroundf(gs);
    f.heading = (int)(o["track"] | 0.0f);
    break;
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  if (strcmp(fav.reg, reg)) {
    xSemaphoreGive(lock);
    return true;
  } // you picked another one while this was out asking
  int ev = pw_fav_look(&fav, have ? &f : nullptr, air, la, lo, now);
  bool needRoute = have && air && !fav.from[0];
  xSemaphoreGive(lock);
  if (needRoute) {
    const Route *r = route(f.callsign, true);
    if (r && r->known && plausible(r, la, lo)) {
      xSemaphoreTake(lock, portMAX_DELAY);
      if (!strcmp(fav.reg, reg) && !strcmp(fav.callsign, f.callsign)) {
        strlcpy(fav.from, r->from, 4);
        strlcpy(fav.to, r->to, 4);
      }
      xSemaphoreGive(lock);
    }
  }
  if (ev) {
    favEventAt = millis();
    favEvent = ev;
    Serial.printf("[fav] %s %s\n", reg, ev == PW_FAV_UP ? "took off" : "landed");
  }
  favKeep(ev != 0);
  return true;
}

// It's one of the planes over you right now. That's a free look, and the live board is already calling it
// out, so there's nothing more to announce.
static void favOverhead(const Plane &p, uint32_t now) {
  xSemaphoreTake(lock, portMAX_DELAY);
  pw_fav_look(&fav, &p.f, 1, p.lat, p.lon, now);
  xSemaphoreGive(lock);
  favKeep(false);
}

static char wantRoute[8] = ""; // the plane picked from the list

static const Route *addRoute(Plane &p) {
  const Route *r = route(p.f.callsign, true);
  if (!r || !r->known || !plausible(r, p.lat, p.lon)) {
    return nullptr;
  }
  strlcpy(p.f.from, r->from, 4);
  strlcpy(p.f.to, r->to, 4);
  strlcpy(p.f.from_city, r->fc, 16);
  strlcpy(p.f.to_city, r->tc, 16);
  return r;
}

// One night a year, from four in the afternoon until two: four minutes out of every twelve, so the regular
// planes get a turn.
static bool santaUp() {
  if (!timeOk) {
    return false;
  }
  long l = localNow();
  int y, m, d, mi = l % 86400L / 60;
  dateFrom(l / 86400L, y, m, d);
  return m == 12 && ((d == 24 && mi >= 16 * 60) || (d == 25 && mi < 120)) && mi % 12 < 4;
}

static void santa(Plane &p) {
  memset(&p, 0, sizeof p);
  strcpy(p.hex, "santa");
  strcpy(p.f.callsign, "HOHOHO");
  strcpy(p.f.reg, "H0H-0H0");
  strcpy(p.f.type, "SLEI");
  p.f.alt_ft = 1224;
  p.f.kts = 999;
  p.f.dist_km = 1;
  p.f.heading = localMin() % 24 < 12 ? 250 : 70;
  p.lat = cfg.lat;
  p.lon = cfg.lon;
  p.seenAt = millis();
  p.f.rare = pw_rarity(&p.f);
}

static bool fetchSky() {
  // Look a bit wider than overhead so special planes get spotted coming.
  // The service only gets your spot rounded to about a kilometre; exact distances are worked out here.
  int nm = (int)(max(cfg.radiusKm, cfg.alerts ? 40 : 0) / 1.852f) + 2;
  char u[110];
  String b;
  int n = -1;
  // adsb.fi comes first because it also knows the year each plane was built. Stick with whichever one
  // answered last.
  static const char *const SRC[] = {"https://opendata.adsb.fi/api/v3/lat/%.2f/lon/%.2f/dist/%d",
                                    "https://api.adsb.lol/v2/point/%.2f/%.2f/%d"};
  static int src = 0, onBackup = 0;
  if (src && ++onBackup > 50) {
    src = onBackup = 0;
  }
  for (int i = 0; i < 2 && n < 0; i++) {
    snprintf(u, sizeof u, SRC[src], cfg.lat, cfg.lon, nm);
    if (get(u, b) == 200) {
      n = parsePlanes(b);
    }
    b = String();
    if (n < 0) {
      src ^= 1;
      onBackup = 0;
    }
  }
  if (n < 0) {
    sky.ok = false;
    return false;
  }
  if (cfg.alerts && emgAt && millis() - emgAt < 90000) {
    bool in = false;
    for (int i = 0; i < n; i++) {
      if (!strcmp(scan[i].hex, emg.hex)) {
        in = true;
      }
    }
    if (!in) {
      if (n == MAXP) {
        n--;
      }
      scan[n++] = emg;
    }
  }
  if (santaUp()) {
    if (n == MAXP) {
      n--;
    }
    memmove(scan + 1, scan, n * sizeof(Plane));
    santa(scan[0]);
    n++;
  }
  uint32_t now = time(nullptr);
  if (timeOk) {
    for (int i = 0; i < n; i++) {
      countToday(scan[i], now);
    }
  }
  if (timeOk) {
    for (int i = 0; i < n; i++) {
      if (scan[i].f.fav) {
        favOverhead(scan[i], now);
        break;
      }
    }
  }
  // choose who gets the window: special first, otherwise nearest, but don't flick between two neighbours
  int best = -1, keep = -1;
  for (int i = 0; i < n; i++) {
    if (sky.have && !strcmp(scan[i].hex, sky.cur.hex)) {
      keep = i;
    }
    if (!cfg.alerts && scan[i].f.dist_km > cfg.radiusKm) {
      continue;
    }
    if (best < 0 || (cfg.alerts && rankOf(scan[i]) > rankOf(scan[best]))) {
      best = i;
    }
  }
  if (keep >= 0 && best >= 0 && best != keep && (!cfg.alerts || rankOf(scan[keep]) >= rankOf(scan[best])) &&
      (scan[best].f.dist_km > scan[keep].f.dist_km * .6f || millis() - curSince < 25000)) {
    best = keep;
  }
  for (int i = 0; i < n; i++) {
    if (wantRoute[0] && !strcmp(scan[i].hex, wantRoute) && i != best) {
      addRoute(scan[i]);
    }
  }
  if (best >= 0) {
    Plane &p = scan[best];
    const Route *r = addRoute(p);
    if (r) {
      float a = kmBetween(cfg.lat, cfg.lon, r->fla, r->flo), c = kmBetween(cfg.lat, cfg.lon, r->tla, r->tlo);
      if (max(a, c) > today.farKm) {
        today.farKm = max(a, c);
        strlcpy(today.far, a > c ? r->from : r->to, 4);
      }
    }
    if (!sky.have || strcmp(p.hex, sky.cur.hex)) {
      curSince = millis();
    }
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(sky.p, scan, n * sizeof(Plane));
  sky.n = n;
  sky.have = best >= 0;
  if (best >= 0) {
    sky.cur = scan[best];
  }
  sky.ok = true;
  sky.fetchedAt = millis();
  sky.seq++;
  xSemaphoreGive(lock);
  Serial.printf("[sky] %d planes, showing %s, heap %u, psram %u\n", n,
                best >= 0 ? sky.cur.f.callsign : "none", ESP.getFreeHeap(), ESP.getFreePsram());
  return true;
}
