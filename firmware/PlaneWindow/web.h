#pragma once
#include <WebServer.h>
#include <ESPmDNS.h>
#include "net.h"
#include "page.h"
static WebServer web(80);
static bool webUp = false;

static void copyText(char *d, size_t n, JsonVariant v, bool up) {
  if (!v.is<const char *>()) {
    return;
  }
  if (up) {
    upper(d, n, v.as<const char *>());
  } else {
    strlcpy(d, v.as<const char *>(), n);
  }
}

// Only accept changes sent by the settings page itself, not by some other site open in your browser.
static bool sameSite() {
  String o = web.header("Origin");
  if (!o.length()) {
    return true;
  }
  o = o.substring(o.indexOf("//") + 2);
  if (o == web.hostHeader()) {
    return true;
  }
  web.send(403, "text/plain", "no");
  return false;
}

static void webState() {
  JsonDocument d(&psa);
  char b[120];
  xSemaphoreTake(lock, portMAX_DELAY);
  if (!sky.ok) {
    strcpy(b, "Can't reach the flight data right now. It keeps trying.");
  } else if (!sky.have) {
    strcpy(b, "Nothing overhead right now.");
  } else {
    snprintf(b, sizeof b, "Showing %s, %.0f km away. %d planes nearby.", sky.cur.f.callsign,
             sky.cur.f.dist_km, sky.n);
  }
  xSemaphoreGive(lock);
  d["now"] = b;
  snprintf(b, sizeof b, "Using %s (%.4f, %.4f)", cfg.city[0] ? cfg.city : "no location yet", cfg.lat,
           cfg.lon);
  d["loc"] = b;
  d["flown"] = nFlown;
  d["types"] = nKind;
  if (tripFound == 3) {
    snprintf(b, sizeof b, "Couldn't find %s. Fill in the airports and city yourself.", cfg.tripFlight);
  } else if (wantTrip) {
    snprintf(b, sizeof b, "Looking up %s...", cfg.tripFlight);
  } else if (cfg.tripTo[0]) {
    snprintf(b, sizeof b, "Counting down to %s, %s to %s.",
             cfg.tripFlight[0] ? cfg.tripFlight : "your flight", cfg.tripFrom, cfg.tripTo);
  } else {
    b[0] = 0;
  }
  d["trip"] = b;
  {
    xSemaphoreTake(lock, portMAX_DELAY);
    Track k = trk;
    xSemaphoreGive(lock);
    uint32_t t = time(nullptr);
    char h[8];
    if (!cfg.trackFlight[0]) {
      b[0] = 0;
    } else if (!k.asked) {
      snprintf(b, sizeof b, "Looking up %s...", cfg.trackFlight);
    } else if ((uint32_t)time(nullptr) < trackStart(k.from)) {
      snprintf(b, sizeof b, "Waiting for the day of the flight.");
    } else if (k.down) {
      strcpy(b, k.logged   ? "It has landed and it's in your logbook. This clears itself in a few hours."
                : !k.guess ? "It has landed. This clears itself in a few hours."
                           : "It should be down by now, but nobody saw it land.");
    } else if (k.up && k.route) {
      clockText(h, sizeof h, trackLands(k, t));
      snprintf(b, sizeof b, "%.0f km from %s, landing around %s your time.", trackLeft(k, t), k.to, h);
    } else if (k.up) {
      strcpy(b, "In the air. The route isn't listed, so there's no landing time.");
    } else {
      snprintf(b, sizeof b, "Can't see %s in the air yet. If it has left, try the tail number instead.",
               cfg.trackFlight);
    }
    d["track"] = b;
  }
  {
    xSemaphoreTake(lock, portMAX_DELAY);
    PwFav v = fav;
    xSemaphoreGive(lock);
    if (timeOk) {
      pw_fav_say(&v, time(nullptr), utcOff, b, sizeof b);
    } else {
      b[0] = 0;
    }
    d["fav"] = b;
  }
  {
    xSemaphoreTake(lock, portMAX_DELAY);
    Airport m = metar;
    xSemaphoreGive(lock);
    if (m.ok) {
      snprintf(b, sizeof b, "Using %s, %.0f km away.", m.id, m.km);
    } else if (m.asked) {
      strcpy(b, cfg.wxAirport[0] ? "No report from that one. It needs the 4 letter code, like CYYZ."
                                 : "No airport near you sends reports.");
    } else {
      b[0] = 0;
    }
    d["airport"] = b;
  }
  snprintf(b, sizeof b, "Connected to %s at %s, signal %d dBm. Firmware from " __DATE__ ".", WiFi.SSID().c_str(),
           WiFi.localIP().toString().c_str(), WiFi.RSSI());
  d["wifi"] = b;
  JsonObject c = d["cfg"].to<JsonObject>();
  c["place"] = cfg.place;
  c["radiusKm"] = cfg.radiusKm;
  c["refresh"] = cfg.refresh;
  c["sleepOn"] = cfg.sleepOn;
  c["sleepFrom"] = cfg.sleepFrom;
  c["sleepTo"] = cfg.sleepTo;
  c["wakeMin"] = cfg.wakeMin;
  c["bright"] = cfg.bright;
  c["nightBright"] = cfg.nightBright;
  c["flip"] = cfg.flip;
  c["touchFlip"] = cfg.touchFlip;
  c["nudge"] = cfg.nudge;
  c["shade"] = cfg.shade;
  c["quiet"] = cfg.quiet;
  c["alerts"] = cfg.alerts;
  c["big"] = cfg.big;
  c["line"] = cfg.line;
  c["tripFlight"] = cfg.tripFlight;
  c["tripFrom"] = cfg.tripFrom;
  c["tripTo"] = cfg.tripTo;
  c["tripCity"] = cfg.tripCity;
  c["tripWhen"] = cfg.tripWhen;
  c["trackWho"] = cfg.trackWho;
  c["trackFlight"] = cfg.trackFlight;
  c["trackWhen"] = cfg.trackWhen;
  c["tripTrack"] = cfg.tripTrack;
  c["pilot"] = cfg.pilot;
  c["wxAirport"] = cfg.wxAirport;
  c["fav"] = cfg.fav;
  d["locked"] = cfg.pass[0] != 0; // whether, never what
  String o;
  serializeJson(d, o);
  web.send(200, "application/json", o);
}

static void webSettings() {
  if (!sameSite()) {
    return;
  }
  JsonDocument d(&psa);
  if (deserializeJson(d, web.arg("plain"))) {
    web.send(400, "text/plain", "bad");
    return;
  }
  char was[40];
  strlcpy(was, cfg.place, sizeof was);
  Settings old = cfg;
  auto num = [&](const char *k, int &v, int lo, int hi) {
    if (d[k].is<int>()) {
      v = constrain(d[k].as<int>(), lo, hi);
    }
  };
  auto yes = [&](const char *k, bool &v) {
    if (d[k].is<bool>()) {
      v = d[k];
    }
  };
  copyText(cfg.place, sizeof cfg.place, d["place"], false);
  num("radiusKm", cfg.radiusKm, 2, 80);
  num("refresh", cfg.refresh, 5, 600);
  yes("sleepOn", cfg.sleepOn);
  num("sleepFrom", cfg.sleepFrom, 0, 1439);
  num("sleepTo", cfg.sleepTo, 0, 1439);
  num("wakeMin", cfg.wakeMin, 1, 120);
  num("bright", cfg.bright, 5, 255);
  num("nightBright", cfg.nightBright, 2, 255);
  yes("flip", cfg.flip);
  yes("touchFlip", cfg.touchFlip);
  num("nudge", cfg.nudge, -16, 16);
  num("shade", cfg.shade, 0, 3);
  num("quiet", cfg.quiet, 0, 1);
  yes("alerts", cfg.alerts);
  yes("tripTrack", cfg.tripTrack);
  yes("pilot", cfg.pilot);
  copyText(cfg.wxAirport, sizeof cfg.wxAirport, d["wxAirport"], true);
  if (strcmp(old.wxAirport, cfg.wxAirport)) {
    wantMetar = true;
  }
  copyText(cfg.pass, sizeof cfg.pass, d["pass"], false);
  copyText(cfg.big, sizeof cfg.big, d["big"], true);
  copyText(cfg.line, sizeof cfg.line, d["line"], true);
  copyText(cfg.tripFlight, sizeof cfg.tripFlight, d["tripFlight"], true);
  copyText(cfg.tripFrom, sizeof cfg.tripFrom, d["tripFrom"], true);
  copyText(cfg.tripTo, sizeof cfg.tripTo, d["tripTo"], true);
  copyText(cfg.tripCity, sizeof cfg.tripCity, d["tripCity"], true);
  copyText(cfg.tripWhen, sizeof cfg.tripWhen, d["tripWhen"], false);
  copyText(cfg.trackWho, sizeof cfg.trackWho, d["trackWho"], true);
  copyText(cfg.trackFlight, sizeof cfg.trackFlight, d["trackFlight"], true);
  copyText(cfg.trackWhen, sizeof cfg.trackWhen, d["trackWhen"], false);
  {
    char *w = cfg.tripFlight;
    for (const char *r = cfg.tripFlight; *r; r++) {
      if (isalnum((uint8_t)*r)) {
        *w++ = *r;
      }
    }
    *w = 0;
  } // "AC 880" works too
  {
    char *w = cfg.trackFlight;
    for (const char *r = cfg.trackFlight; *r; r++) {
      if (isalnum((uint8_t)*r) || *r == '-') {
        *w++ = *r;
      }
    }
    *w = 0;
  }
  if (strcmp(old.trackFlight, cfg.trackFlight) || strcmp(old.trackWhen, cfg.trackWhen)) {
    wantTrack = true;
  }
  copyText(cfg.fav, sizeof cfg.fav, d["fav"], true);
  if (strcmp(old.fav, cfg.fav)) {
    xSemaphoreTake(lock, portMAX_DELAY);
    pw_fav_set(&fav, cfg.fav);
    strlcpy(cfg.fav, fav.reg, sizeof cfg.fav);
    xSemaphoreGive(lock);
    saveFav();
    wantFav = true;
  } // tidied the same way wherever it's typed
  bool typed = strcmp(old.tripFrom, cfg.tripFrom) || strcmp(old.tripTo, cfg.tripTo) ||
               strcmp(old.tripCity, cfg.tripCity),
       changed = strcmp(old.tripFlight, cfg.tripFlight);
  if (typed || changed) {
    tripFound = 0;
    wantTrip = false;
  }
  if (cfg.tripFlight[0] && ((changed && !typed) || !cfg.tripTo[0])) {
    if (changed && !typed) {
      cfg.tripFrom[0] = cfg.tripTo[0] = cfg.tripCity[0] = 0;
    }
    tripFound = 1;
    wantTrip = true;
  }
  saveSettings();
  if (strcmp(was, cfg.place)) {
    cfg.city[0] = 0;
    wantLocate = true;
  }
  wantFetch = true;
  web.send(200, "text/plain", "ok");
}

static void webBegin() {
  static const char *keep[] = {"Origin"};
  web.collectHeaders(keep, 1);
  web.addMiddleware([](WebServer &s, Middleware::Callback next) { // the lock, in front of every page
    if (!cfg.pass[0] || s.authenticate([](HTTPAuthMethod how, String, String[]) {
          return how == BASIC_AUTH ? new String(cfg.pass) : nullptr;
        })) {
      return next();
    }
    s.requestAuthentication(BASIC_AUTH, "Plane Window. Any name will do", "Wrong password.");
    return true;
  });
  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html; charset=utf-8", PAGE); });
  web.on("/api/state", HTTP_GET, webState);
  web.on("/api/settings", HTTP_POST, webSettings);
  web.on("/api/flown", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "text/plain", flownText());
  });
  web.on("/api/flown", HTTP_POST, [] {
    if (!sameSite()) {
      return;
    }
    const String &b = web.arg("plain");
    if (b.length() > 100000) {
      web.send(413, "text/plain", "too big");
      return;
    }
    bool ok = flownWrite(b.c_str(), b.length());
    if (ok) {
      flownLoad();
    }
    wantFetch = true;
    web.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "no");
  });
  web.on("/api/spotted", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "text/plain", spottedText());
  });
  web.on("/api/spotted", HTTP_POST, [] {
    if (!sameSite()) {
      return;
    }
    String b = web.arg("plain");
    if (b.length() > 320000) {
      web.send(413, "text/plain", "too big");
      return;
    }
    bool ok = spottedLoad(b.begin());
    web.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "no");
  });
  web.on("/api/km", HTTP_GET, [] {
    char b[16];
    snprintf(b, sizeof b, "%.0f", pw_airport_km(web.arg("a").c_str(), web.arg("b").c_str()));
    web.send(200, "text/plain", b);
  });
  web.on("/api/look", HTTP_POST, [] {
    if (!sameSite()) {
      return;
    }
    Look l;
    keepChars(l.no, sizeof l.no, web.arg("f").c_str(), false);
    l.state = strlen(l.no) > 2 ? 1 : 2;
    look = l;
    wantLook = l.state == 1;
    web.send(200, "text/plain", "ok");
  }); // the asking happens back in the main loop, where there's room for a secure connection
  web.on("/api/look", HTTP_GET, [] {
    char b[80];
    snprintf(b, sizeof b, "{\"state\":%d,\"r\":\"%s\",\"t\":\"%s\"}", look.state, look.reg, look.type);
    web.send(200, "application/json", b);
  });
  web.on("/api/do", HTTP_POST, [] {
    if (!sameSite()) {
      return;
    }
    String c = web.arg("c");
    if (c == "sleep") {
      wantSleep = true;
    } else if (c == "wake") {
      wantWake = true;
    } else if (c == "wifi") {
      wantForgetWifi = true;
    } else if (c.startsWith("mode")) {
      wantWake = true;
      wantMode = constrain(c.substring(4).toInt(), 0, 8);
    }
    web.send(200, "text/plain", "ok");
  });
  web.onNotFound([] {
    web.sendHeader("Location", "/");
    web.send(302, "text/plain", "");
  });
  web.begin();
  if (MDNS.begin("planewindow")) {
    MDNS.addService("http", "tcp", 80);
  }
  webUp = true;
}
