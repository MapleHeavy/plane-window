// Shared state and saved settings.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "planewindow.h"

struct Settings {
  char place[40] = ""; // what you typed: a city, or "43.64,-79.39"
  float lat = 0, lon = 0;
  char city[24] = ""; // shown on the clock board
  int radiusKm = 15;  // how close counts as overhead
  int refresh = 12;   // seconds between looks at the sky
  bool sleepOn = true;
  int sleepFrom = 23 * 60, sleepTo = 7 * 60; // minutes after midnight
  int wakeMin = 2;
  int bright = 220, nightBright = 70;
  bool flip = false, touchFlip = false;
  int quiet = 0;      // empty sky shows: 0 clock, 1 your sign
  bool alerts = true; // rare, famous, flown and Nomadic planes jump the queue
  char big[8] = "ALL OFF", line[15] = "NOTHING ABOVE";
  char tripFlight[9] = "", tripType[6] = "B789", tripFrom[4] = "", tripTo[4] = "", tripCity[15] = "";
  long utc = 0;
  bool utcKnown = false;  // last known offset, so the clock is right before the weather loads
  char tripWhen[20] = ""; // local time, "2027-01-20T09:00", or just "2027-01-20" to count days
  bool tripTrack = true;
  uint32_t tripDone = 0;  // on the day, follow that flight live; tripDone remembers which one already was
  bool pilot = false;     // flight levels, radio names, raw airport weather
  char wxAirport[5] = ""; // airport for the weather board, empty for the closest
  char trackWho[15] = "", trackFlight[10] = "",
       trackWhen[20] =
           "";   // someone else's flight: name, flight or tail number, and when it leaves (optional)
  int nudge = 0; // slides the picture sideways a few pixels, for panels that sit off centre. New settings go
                 // below this line, never above
  int shade = 0; // the shade's colour: 0 light grey, 1 ivory, 2 ash grey, 3 charcoal
  char fav[12] = ""; // your favourite plane's tail number. Was 10, and the 2 more came out of padding
  char pass[24] = ""; // locks the settings page, empty for no lock
};

static_assert(offsetof(Settings, fav) % 4 == 0 && offsetof(Settings, pass) == offsetof(Settings, fav) + 12,
              "settings saved before the password end right where it starts");

extern Settings cfg;

struct Plane {
  PwFlight f;
  float lat, lon;
  char hex[8];
  uint32_t seenAt;
};

#define MAXP 60

struct Sky { // written by the network side, read by the screen side
  Plane p[MAXP];
  int n = 0; // nearest first, inside your radius
  Plane cur;
  bool have = false;
  uint32_t seq = 0;
  uint32_t fetchedAt = 0;
  bool ok = false;
  int weather = 0;
  int tempC = 0;
  bool tempOk = false;
};

struct Today {
  int day = -1, planes = 0, rides = 0, fresh = 0, lifers = 0, bigSize = 0, oldest = 0;
  char big[12] = "-", far[4] = "-";
  float farKm = 0;
};

extern Sky sky;
extern Today today;
extern SemaphoreHandle_t lock;

struct Airport {
  bool asked = false, ok = false;
  char id[5] = "", name[20] = "", raw[160] = "", cat[5] = "", vis[8] = "", sky[4] = "", what[14] = "";
  int dir = 0, kts = 0, gust = 0, base = 0, tempC = 0;
  bool swings = false, tempOk = false;
  float km = 0;
  uint32_t at = 0;
};

extern Airport metar;
extern PwFav fav;
extern volatile bool
    wantFav; // your favourite plane: what was last known about it, and a nudge to go and look now
extern volatile bool wantTrip, wantTrack, wantMetar, wantLook;
extern volatile int tripFound; // 0 not asked, 1 looking, 2 found, 3 no such flight
extern volatile bool wantLocate, wantFetch, wantForgetWifi, wantSleep, wantWake;
extern volatile int wantMode;
extern long utcOff;
extern bool timeOk;
extern char netState[40];

inline long localNow() {
  return (long)time(nullptr) + utcOff;
}

inline int localMin() {
  return (int)((localNow() % 86400L) / 60);
}

// How each section of the logbook is sorted: a column, and which way. Kept apart from the settings so an
// update doesn't reset them.
struct Sorting {
  uint8_t col = 0, down = 0;
};

extern Sorting sorting[3];

inline void saveSorting() {
  Preferences p;
  p.begin("pw", false);
  p.putBytes("sort", sorting, sizeof sorting);
  p.end();
}

inline void loadSorting() {
  Preferences p;
  p.begin("pw", true);
  if (p.getBytesLength("sort") == sizeof sorting) {
    p.getBytes("sort", sorting, sizeof sorting);
  }
  p.end();
  static const uint8_t N[] = {6, 5, 5};
  for (int i = 0; i < 3; i++) {
    if (sorting[i].col >= N[i]) {
      sorting[i] = Sorting();
    }
  }
}

inline void saveSettings() {
  Preferences p;
  p.begin("pw", false);
  p.putBytes("cfg3", &cfg, sizeof cfg);
  p.end();
}

// Settings saved by older firmware are shorter. They still load, and whatever is new keeps its default.
#define PW_CFG_FIRST (offsetof(Settings, nudge)) // the size before any settings were added at the end

inline void loadSettings() {
  Preferences p;
  p.begin("pw", true);
  size_t n = p.getBytesLength("cfg3");
  if (n >= PW_CFG_FIRST && n <= sizeof cfg) {
    p.getBytes("cfg3", &cfg, n);
    if (n == PW_CFG_FIRST) {
      cfg.touchFlip = !cfg.touchFlip;
    }
  } // touch used to be read the other way round
  p.end();
  cfg.nudge = constrain(cfg.nudge, -16, 16);
  cfg.shade = constrain(cfg.shade, 0, 3);
}

// Where your favourite plane was last seen is kept apart from the settings: it changes every few minutes
// while it's flying, and it should outlive a restart.
inline void saveFav() {
  Preferences p;
  p.begin("pw", false);
  p.putBytes("fav", &fav, sizeof fav);
  p.end();
}

inline void loadFav() {
  Preferences p;
  p.begin("pw", true);
  if (p.getBytesLength("fav") == sizeof fav) {
    p.getBytes("fav", &fav, sizeof fav);
  }
  p.end();
  fav.reg[11] = fav.type[5] = fav.callsign[9] = fav.near[3] = fav.from[3] = fav.to[3] = 0;
  pw_fav_set(&fav, cfg.fav);
  strlcpy(cfg.fav, fav.reg, sizeof cfg.fav);
} // a different tail in the settings wins, and starts it blank

// days since 1970 from a calendar date, and back
inline long daysFrom(int y, int m, int d) {
  y -= m <= 2;
  long e = (y >= 0 ? y : y - 399) / 400;
  unsigned yo = (unsigned)(y - e * 400), dy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1,
           de = yo * 365 + yo / 4 - yo / 100 + dy;
  return e * 146097L + (long)de - 719468L;
}

inline void dateFrom(long z, int &y, int &m, int &d) {
  z += 719468;
  long e = (z >= 0 ? z : z - 146096) / 146097;
  unsigned de = (unsigned)(z - e * 146097), yo = (de - de / 1460 + de / 36524 - de / 146096) / 365;
  y = (int)yo + (int)e * 400;
  unsigned dy = de - (365 * yo + yo / 4 - yo / 100), mp = (5 * dy + 2) / 153;
  d = dy - (153 * mp + 2) / 5 + 1;
  m = mp + (mp < 10 ? 3 : -9);
  y += m <= 2;
}

static const char *const MON[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                  "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
static const char *const DOW[] = {"THU", "FRI", "SAT", "SUN", "MON", "TUE", "WED"};
