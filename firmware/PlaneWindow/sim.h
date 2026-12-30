// Emulator check of the whole program: pretend screen, touch panel, Wi-Fi and internet. Not in the normal
// build.
#pragma once
#include <sys/time.h>

struct SimLCD {
  uint16_t *pan = nullptr;
  int x = 0, y = 0, w = 1, h = 1, n = 0, lightv = -1;
  long bad = 0;

  int begin(int) {
    pan = (uint16_t *)heap_caps_calloc(480 * 272, 2, MALLOC_CAP_SPIRAM);
    return 0;
  }

  void setRotation(int) {
  }

  void fillScreen(int) {
  }

  void setBrightness(int v) {
    lightv = v;
  }

  void setAddrWindow(int a, int b, int c, int d) {
    if (n != w * h && n) {
      bad++;
    }
    x = a;
    y = b;
    w = c;
    h = d;
    n = 0;
    if (a < 0 || b < 0 || a + c > 480 || b + d > 272) {
      bad++;
    }
  }

  void pushPixels(uint16_t *s, int c, int) {
    while (c--) {
      int px = x + n % w, py = y + n / w;
      n++;
      if (px < 0 || py < 0 || px >= 480 || py >= 272) {
        bad++;
        s++;
        continue;
      }
      uint16_t v = *s++;
      pan[py * 480 + px] = (uint16_t)(v << 8 | v >> 8);
    }
  }
};

static volatile bool simDown = false;
static volatile int simX = 0, simY = 0;

struct SimTouch {
  int init(int) {
    return 0;
  }

  int getSamples(TOUCHINFO *t) {
    t->count = simDown;
    t->x[0] = simX;
    t->y[0] = simY;
    return simDown;
  }
};

static volatile bool simNet = false;

struct SimWiFi {
  void mode(int) {
  }

  void setHostname(const char *) {
  }

  int status() {
    return simNet ? WL_CONNECTED : WL_DISCONNECTED;
  }

  int softAPgetStationNum() {
    return 0;
  }

  IPAddress localIP() {
    return IPAddress(192, 168, 1, 42);
  }

  String SSID() {
    return "TestNet";
  }

  int RSSI() {
    return -52;
  }
} simWiFi;

struct SimWM {
  void setSaveConfigCallback(void (*)()) {}

  void setConfigPortalBlocking(bool) {
  }

  void setTitle(const char *) {
  }

  void setClass(const char *) {
  }

  void setShowInfoUpdate(bool) {
  }

  void setScanDispPerc(bool) {
  }

  void setMinimumSignalQuality(int) {
  }

  bool autoConnect(const char *) {
    Network.begin();
    return false;
  }

  void process() {
  }

  void stopConfigPortal() {
  }

  void resetSettings() {
  }

  bool getWiFiIsSaved() {
    return false;
  }
};

static void simClock(long t) {
  timeval v = {t, 0};
  settimeofday(&v, nullptr);
}

static void simConfigTime(long, int, const char *, const char *) {
  if (time(nullptr) < 1790000000) {
    simClock(1798050600);
  }
} // 23 Dec 2026, 13:30 in Toronto

static volatile int simCase = 0;
static volatile bool simNear = false; // brings the Nomadic plane close enough to see
static int simGets = 0;
static int simGet(const char *url, String &out);
#define TRACK_HURRY 15
#define FAV_HURRY 20
#define FAV_HOLD 12000
#define EMERG_HURRY 4
static volatile int simTrk = 0;
#define BB_SPI_LCD SimLCD
#define BBCapTouch SimTouch
#define WiFiManager SimWM
#define WiFi simWiFi
#define configTime simConfigTime
#define setup realSetup
#define loop realLoop
