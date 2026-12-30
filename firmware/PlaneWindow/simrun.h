#pragma once
#include <mbedtls/base64.h>
#undef setup
#undef loop
static volatile int simEm = 0;
static volatile bool simHold = false, simHeld = false;
static int simFail = 0;

static int simGet(const char *u, String &o) {
  simGets++;
  if (strstr(u, "ipwho")) {
    o = "{\"success\":true,\"city\":\"Toronto\",\"latitude\":43.64,\"longitude\":-79.39}";
    return 200;
  }
  if (strstr(u, "geocoding")) {
    if (!strstr(u, "Montr%C3%A9al")) {
      Serial.printf("@@NOTE odd geocode %s\n", u);
    }
    o = "{\"results\":[{\"name\":\"Montr\xC3\xA9"
        "al\",\"latitude\":45.50884,\"longitude\":-73.58781}]}";
    return 200;
  }
  if (strstr(u, "forecast")) {
    o = "{\"utc_offset_seconds\":-18000,\"current\":{\"time\":\"2026-12-22T22:45\",\"interval\":900,"
        "\"weather_code\":73,\"temperature_2m\":-6.4}}";
    return 200;
  }
  if (strstr(u, "callsign/ACA148")) {
    o = "{\"response\":{\"flightroute\":{\"callsign\":\"ACA148\",\"origin\":{\"iata_code\":\"YYC\","
        "\"latitude\":51.1139,\"longitude\":-114.02,\"municipality\":\"Calgary\"},\"destination\":{\"iata_"
        "code\":\"YYZ\",\"latitude\":43.6772,\"longitude\":-79.6306,\"municipality\":\"Toronto\"}}}}";
    return 200;
  }
  if (strstr(u, "v0/callsign/AC849")) {
    o = "{\"response\":{\"flightroute\":{\"callsign\":\"AC849\",\"callsign_icao\":\"ACA849\",\"origin\":{"
        "\"iata_code\":\"LHR\",\"municipality\":\"London\",\"latitude\":51.4706,\"longitude\":-0.46194},"
        "\"destination\":{\"iata_code\":\"YYZ\",\"municipality\":\"Toronto\",\"latitude\":43.6772,"
        "\"longitude\":-79.6306}}}}";
    return 200;
  }
  if (strstr(u, "/sqk/")) {
    o = "{\"ac\":[";
    if (simEm == 2 && strstr(u, "7700")) {
      o += "{\"hex\":\"a77777\",\"flight\":\"UAL907  "
           "\",\"r\":\"N000UA\",\"t\":\"B77W\",\"alt_baro\":14200,\"gs\":390,\"track\":200,\"baro_rate\":-"
           "2100,\"category\":\"A5\",\"squawk\":\"7700\",\"lat\":44.95,\"lon\":-79.60},{\"hex\":\"4b1801\","
           "\"flight\":\"XYZ1    \",\"alt_baro\":30000,\"squawk\":\"7700\",\"lat\":47.4,\"lon\":8.5}";
    }
    o += "],\"total\":2}";
    return 200;
  }
  if (strstr(u, "aviationweather")) {
    if (strstr(u, "ids=CYYZ")) {
      o = "[{\"icaoId\":\"CYYZ\",\"obsTime\":1798048800,\"temp\":-7,\"dewp\":-9,\"wdir\":320,\"wspd\":18,"
          "\"wgst\":31,\"visib\":0.75,\"altim\":1009,\"wxString\":\"-SN BLSN\",\"rawOb\":\"METAR CYYZ "
          "231800Z 32018G31KT 3/4SM R06L/3500FT/N -SN BLSN SCT008 BKN015 OVC030 M07/M09 A2980 RMK SF3SC4 "
          "SLP105\",\"lat\":43.679,\"lon\":-79.629,\"elev\":173,\"name\":\"Toronto/Pearson Intl, ON, "
          "CA\",\"clouds\":[{\"cover\":\"SCT\",\"base\":800},{\"cover\":\"BKN\",\"base\":1500},{\"cover\":"
          "\"OVC\",\"base\":3000}],\"fltCat\":\"LIFR\"}]";
    } else if (strstr(u, "ids=")) {
      o = "[]";
    } else {
      o = "[{\"icaoId\":\"CXTO\",\"obsTime\":1798048800,\"temp\":7.4,\"dewp\":1.5,\"slp\":1016.2,\"rawOb\":"
          "\"METAR CXTO 231800Z AUTO 07/02 RMK AO1 SLP162\",\"lat\":43.667,\"lon\":-79.4,\"name\":\"Toronto "
          "City, ON, CA\",\"clouds\":[]},"
          "{\"icaoId\":\"CYYZ\",\"obsTime\":1798048800,\"temp\":7,\"wdir\":100,\"wspd\":4,\"visib\":15,"
          "\"rawOb\":\"METAR CYYZ 231800Z 10004KT 15SM SCT054 BKN078 07/00 "
          "A2999\",\"lat\":43.679,\"lon\":-79.629,\"name\":\"Toronto/Pearson Intl, ON, "
          "CA\",\"clouds\":[{\"cover\":\"SCT\",\"base\":5400},{\"cover\":\"BKN\",\"base\":7800}],\"fltCat\":"
          "\"VFR\"},"
          "{\"icaoId\":\"CYTZ\",\"receiptTime\":\"2026-12-23T18:09:04.219Z\",\"obsTime\":1798048800,"
          "\"reportTime\":\"2026-12-23T18:00:00.000Z\",\"temp\":7,\"dewp\":3,\"wdir\":70,\"wspd\":10,"
          "\"visib\":9,\"altim\":1016,\"slp\":1016.3,\"qcField\":2,\"metarType\":\"METAR\",\"rawOb\":\"METAR "
          "CYTZ 231800Z AUTO 07010KT 9SM BKN060 OVC081 07/03 A3000 RMK "
          "SLP163\",\"lat\":43.627,\"lon\":-79.397,\"elev\":76,\"name\":\"Toronto/Bishop Arpt, ON, "
          "CA\",\"cover\":\"OVC\",\"clouds\":[{\"cover\":\"BKN\",\"base\":6000},{\"cover\":\"OVC\",\"base\":"
          "8100}],\"fltCat\":\"VFR\"}]";
    }
    return 200;
  }
  if (strstr(u, "v2/callsign/ACA880") || strstr(u, "v2/callsign/ACA849") ||
      strstr(u, "v2/registration/C-FTWO") || strstr(u, "v2/reg/C-FTWO")) {
    static const char *const P[] = {
        "",
        "\"alt_baro\":38000,\"gs\":480.5,\"track\":245.2,\"lat\":48.0,\"lon\":-68.0",
        "",
        "\"alt_baro\":3000,\"gs\":170,\"track\":230,\"lat\":43.75,\"lon\":-79.30",
        "\"alt_baro\":\"ground\",\"gs\":11,\"lat\":43.68,\"lon\":-79.63",
        "",
        "\"alt_baro\":\"ground\",\"gs\":14,\"lat\":49.0,\"lon\":2.55"};
    if (simTrk == 5) {
      return -1;
    }
    o = "{\"ac\":[";
    if (P[simTrk][0]) {
      o += String("{\"hex\":\"c01234\",\"flight\":\"ACA849  "
                  "\",\"r\":\"C-FTWO\",\"t\":\"B789\",\"year\":\"2018\",") +
           P[simTrk] + "}";
    }
    o += "],\"total\":1}";
    return 200;
  }
  if (strstr(u, "callsign/AC880")) {
    o = "{\"response\":{\"flightroute\":{\"callsign\":\"AC880\",\"callsign_icao\":\"ACA880\",\"origin\":{"
        "\"iata_code\":\"YYZ\",\"municipality\":\"Toronto\",\"latitude\":43.6772,\"longitude\":-79.6306},"
        "\"destination\":{\"iata_code\":\"CDG\",\"municipality\":\"Paris\",\"latitude\":49.0128,"
        "\"longitude\":2.55}}}}";
    return 200;
  }
  if (strstr(u, "callsign/")) {
    o = "{\"response\":\"unknown callsign\"}";
    return 404;
  }
  if (strstr(u, "adsb.fi")) {
    if (simCase == 0) {
      return 403;
    }
  } else if (!strstr(u, "adsb.lol")) {
    Serial.printf("@@NOTE unexpected %s\n", u);
    return -1;
  }
  if (simCase == 7) {
    return -1; // nobody answers
  }
  if (simCase == 9) {
    o = "{\"ac\":[],\"msg\":\"No error\",\"total\":0}";
    return 200;
  }
  if (simCase == 8) {
    o = "{\"ac\":[{\"hex\":\"c05e";
    return 200;
  }
  o = "{\"ac\":[{\"hex\":\"c012c0\",\"type\":\"tisb_icao\",\"flight\":\"CFHCP   "
      "\",\"r\":\"C-FHCP\",\"year\":\"1964\",\"alt_baro\":2575,\"gs\":124.2,\"track\":76.97,\"category\":"
      "\"A1\",\"lat\":43.672833,\"lon\":-79.231595,\"nav_modes\":[]},"
      "{\"hex\":\"c05ea6\",\"type\":\"adsb_icao\",\"flight\":\"ACA148  "
      "\",\"r\":\"C-GJVX\",\"t\":\"A321\",\"desc\":\"AIRBUS "
      "A-321\",\"year\":\"2002\",\"alt_baro\":3950,\"gs\":188.8,\"track\":226.07,\"mach\":0.31,\"baro_rate\":"
      "-960,\"squawk\":\"2177\",\"category\":\"A3\",\"lat\":43.665161,\"lon\":-79.443467},"
      "{\"hex\":\"c0616e\",\"type\":\"adsb_icao\",\"flight\":\"POE236  "
      "\",\"r\":\"C-GKXH\",\"t\":\"DH8D\",\"year\":\"2013\",\"alt_baro\":3975,\"gs\":197.6,\"track\":211.76,"
      "\"squawk\":\"@@SQK\",\"category\":\"A3\",\"lat\":43.600687,\"lon\":-79.303575},"
      "{\"hex\":\"c0561f\",\"flight\":\"CGGPY   "
      "\",\"r\":\"C-GGPY\",\"t\":\"P28R\",\"alt_baro\":\"ground\",\"gs\":5,\"lat\":43.68,\"lon\":-79.4}";
  if (simCase == 2) {
    o += ",{\"hex\":\"a1b2c3\",\"flight\":\"OMD172  "
         "\",\"r\":\"N123AB\",\"t\":\"B738\",\"alt_baro\":36000,\"gs\":440.1,\"track\":270.0,";
    o += simNear ? "\"lat\":43.66,\"lon\":-79.40}" : "\"lat\":43.90,\"lon\":-79.10}";
  }
  if (simCase == 3) {
    o += ",{\"hex\":\"0c2222\",\"flight\":\"CMP472  \",\"r\":\"HP-9921CMP\",\"t\":\"B39M\",\"alt_baro\":36000,"
         "\"gs\":440.1,\"track\":270.0,\"lat\":43.66,\"lon\":-79.40}";
  }
  o.replace("@@SQK", simEm == 1 ? "7700" : "1234");
  o += "],\"msg\":\"No error\",\"now\":1798050600000,\"total\":4,\"ctime\":1,\"ptime\":0}";
  return 200;
}

static void snap(const char *name) {
  simHold = true;
  while (!simHeld) {
    delay(2);
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  Serial.printf("\n@@PAN %s light %d\n", name, lcd.lightv);
  static uint8_t o[1100];
  const int N = 768, total = 480 * 272 * 2;
  const uint8_t *p = (const uint8_t *)lcd.pan;
  for (int i = 0; i < total; i += N) {
    int n = min(N, total - i);
    size_t w = 0;
    mbedtls_base64_encode(o, sizeof o, &w, p + i, n);
    o[w] = 0;
    Serial.println((char *)o);
  }
  Serial.println("@@END");
  xSemaphoreGive(lock);
  simHold = false;
}

static void press(int px, int py) {
  simX = cfg.flip ? py : PW_H - 1 - py;
  simY = cfg.flip ? PW_W - 1 - px : px;
}

static void simTap(int px, int py) {
  press(px, py);
  simDown = true;
  delay(90);
  simDown = false;
  delay(250);
}

static void simSwipe(int x0, int x1, int py) {
  press(x0, py);
  simDown = true;
  delay(60);
  for (int i = 1; i <= 8; i++) {
    press(x0 + (x1 - x0) * i / 8, py);
    delay(30);
  }
  simDown = false;
  delay(250);
}

static int http(const char *path, const char *body, String &o, const char *origin = nullptr,
                const char *pass = nullptr) {
  NetworkClient c;
  HTTPClient h;
  h.setTimeout(8000);
  String u = String("http://127.0.0.1") + path;
  if (!h.begin(c, u)) {
    return -99;
  }
  if (origin) {
    h.addHeader("Origin", origin);
  }
  if (pass) {
    h.setAuthorization("anyone", pass);
  }
  if (body) {
    h.addHeader("Content-Type", "application/json");
  }
  int r = body ? h.POST(String(body)) : h.GET();
  o = h.getString();
  h.end();
  return r;
}

static void want(const char *what, bool ok) {
  if (!ok) {
    simFail++;
  }
  Serial.printf("@@%s %s\n", ok ? "PASS" : "FAIL", what);
}

#define UNTIL(c, ms)                                                                                         \
  ([&] {                                                                                                     \
    uint32_t t_ = millis();                                                                                  \
    while (!(c) && millis() - t_ < (ms))                                                                     \
      delay(20);                                                                                             \
    return (bool)(c);                                                                                        \
  }())
#include <mbedtls/ssl.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
// a throwaway secure server inside the emulator, to see how much memory a real secure download needs
static const char SIMCERT[] = "-----BEGIN CERTIFICATE-----\n"
                              "MIIBgDCCASWgAwIBAgIUHFrRaZXjFY85YuYuM8GTOrqQjTIwCgYIKoZIzj0EAwIw\n"
                              "FDESMBAGA1UEAwwJMTI3LjAuMC4xMCAXDTI2MTIyMzA0MDEwMFoYDzIwNTEwODE0\n"
                              "MDQwMTAwWjAUMRIwEAYDVQQDDAkxMjcuMC4wLjEwWTATBgcqhkjOPQIBBggqhkjO\n"
                              "PQMBBwNCAATyHAbHlScUdwzBRUJiDLU0B/23chkprVCrgBVJhvpGvZbgaaqpTm3N\n"
                              "4mn3s1X2v3KLKOQg6oSLJBrnskG0iMxKo1MwUTAdBgNVHQ4EFgQUVV5MVOFF9gWv\n"
                              "Lq3eZfs5Wi3e+aMwHwYDVR0jBBgwFoAUVV5MVOFF9gWvLq3eZfs5Wi3e+aMwDwYD\n"
                              "VR0TAQH/BAUwAwEB/zAKBggqhkjOPQQDAgNJADBGAiEA31NuInBH3wL3Jv679Lza\n"
                              "+sc4lLJFnq38hFz2KDeMSKMCIQDPWWzXsaoUMINGcKuc5Nxg9JVIN5/xVqp+cVqU\n"
                              "HYgx7g==\n"
                              "-----END CERTIFICATE-----\n";
// Made up for the emulator checks and used nowhere else. It protects nothing and is never in the real firmware.
static const char SIMKEY[] = "-----BEGIN EC PRIVATE KEY-----\n"
                             "MHcCAQEEIF9SuTGXq74uBHNQZL3/D2Cw68OkfX2LqIhnBGRrr/1UoAoGCCqGSM49\n"
                             "AwEHoUQDQgAE8hwGx5UnFHcMwUVCYgy1NAf9t3IZKa1Qq4AVSYb6Rr2W4GmqqU5t\n"
                             "zeJp97NV9r9yiyjkIOqEiyQa57JBtIjMSg==\n"
                             "-----END EC PRIVATE KEY-----\n";
static volatile int simSrv = 0;
static volatile uint32_t simLow = 0;
static volatile bool simWatch = false;

static void simWatcher(void *) {
  for (;;) {
    if (simWatch) {
      uint32_t h = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      if (h < simLow) {
        simLow = h;
      }
    }
    vTaskDelay(1);
  }
}

static void simServer(void *) {
  static mbedtls_net_context l, c;
  static mbedtls_ssl_config cf;
  static mbedtls_x509_crt crt;
  static mbedtls_pk_context pk;
  static mbedtls_entropy_context en;
  static mbedtls_ctr_drbg_context rn;
  mbedtls_net_init(&l);
  mbedtls_ssl_config_init(&cf);
  mbedtls_x509_crt_init(&crt);
  mbedtls_pk_init(&pk);
  mbedtls_entropy_init(&en);
  mbedtls_ctr_drbg_init(&rn);
  mbedtls_ctr_drbg_seed(&rn, mbedtls_entropy_func, &en, nullptr, 0);
  int a = mbedtls_x509_crt_parse(&crt, (const uint8_t *)SIMCERT, sizeof SIMCERT),
      b = mbedtls_pk_parse_key(&pk, (const uint8_t *)SIMKEY, sizeof SIMKEY, nullptr, 0,
                               mbedtls_ctr_drbg_random, &rn);
  int e = mbedtls_ssl_config_defaults(&cf, MBEDTLS_SSL_IS_SERVER, MBEDTLS_SSL_TRANSPORT_STREAM,
                                      MBEDTLS_SSL_PRESET_DEFAULT);
  mbedtls_ssl_conf_rng(&cf, mbedtls_ctr_drbg_random, &rn);
  int g = mbedtls_ssl_conf_own_cert(&cf, &crt, &pk),
      k = mbedtls_net_bind(&l, "127.0.0.1", "8443", MBEDTLS_NET_PROTO_TCP);
  if (a || b || e || g || k) {
    Serial.printf("@@NOTE server %d %d %d %d %d\n", a, b, e, g, k);
    simSrv = -1;
    vTaskDelete(nullptr);
  }
  simSrv = 1;
  char *body = (char *)heap_caps_malloc(24000, MALLOC_CAP_SPIRAM);
  memset(body, 'x', 24000);
  for (;;) {
    mbedtls_net_init(&c);
    if (mbedtls_net_accept(&l, &c, nullptr, 0, nullptr)) {
      continue;
    }
    mbedtls_ssl_context s;
    mbedtls_ssl_init(&s);
    mbedtls_ssl_setup(&s, &cf);
    mbedtls_ssl_set_bio(&s, &c, mbedtls_net_send, mbedtls_net_recv, nullptr);
    int r;
    while ((r = mbedtls_ssl_handshake(&s)) == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE)
      ;
    if (!r) {
      uint8_t q[600];
      mbedtls_ssl_read(&s, q, sizeof q);
      char h[80];
      int n =
          snprintf(h, sizeof h, "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n");
      mbedtls_ssl_write(&s, (uint8_t *)h, n); // in pieces, the way the real services send it
      for (int at = 0; at < 24000; at += 6000) {
        n = snprintf(h, sizeof h, "%x\r\n", 6000);
        mbedtls_ssl_write(&s, (uint8_t *)h, n);
        for (int k = 0; k < 6000 && (n = mbedtls_ssl_write(&s, (uint8_t *)body + at + k, 6000 - k)) > 0;) {
          k += n;
        }
        mbedtls_ssl_write(&s, (const uint8_t *)"\r\n", 2);
      }
      mbedtls_ssl_write(&s, (const uint8_t *)"0\r\n\r\n", 5);
      mbedtls_ssl_close_notify(&s);
    } else {
      Serial.printf("[server] handshake -0x%x\n", -r);
    }
    mbedtls_ssl_free(&s);
    mbedtls_net_free(&c);
  }
}

static void simTls() {
  xTaskCreatePinnedToCore(simServer, "srv", 10000, nullptr, 1, nullptr, 1);
  xTaskCreatePinnedToCore(simWatcher, "watch", 2500, nullptr, 5, nullptr, 1);
  UNTIL(simSrv, 20000);
  want("test server up", simSrv == 1);
  delay(200);
  uint32_t h0 = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  simLow = h0;
  simWatch = true;
  String o;
  uint32_t t = millis();
  int r;
  {
    WiFiClientSecure c;
    c.setInsecure();
    c.setHandshakeTimeout(60);
    HTTPClient h;
    h.setTimeout(30000);
    h.setReuse(false);
    h.begin(c, "https://127.0.0.1:8443/x");
    r = h.GET();
    if (r == 200) {
      o = h.getString();
    }
    h.end();
  }
  simWatch = false;
  Serial.printf(
      "@@TLS result %d, %d bytes, %lu ms, memory before %u, lowest %u, so both ends together used %u\n", r,
      o.length(), millis() - t, h0, simLow, h0 - simLow);
  want("secure download works", r == 200 && o.length() == 24000);
  r = netGet("https://127.0.0.1:8443/x", o, 30000);
  want("refuses a server with a fake certificate", r < 0);
  delay(300);
  Serial.printf("@@TLS after %u\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

static TaskHandle_t simTask;

static void simScript(void *) {
  String o;
  delay(2500);
  snap("setup");
  want("Wi-Fi setup page showing", pageKind == 98);
  simNet = true;
  want("goes online", UNTIL(online, 20000));
  want("finds you from the internet", UNTIL(cfg.lat > 43 && cfg.lat < 44, 9000));
  want("first service refused, backup used", UNTIL(sky.ok && sky.n == 3, 20000));
  delay(3000);
  snap("online");
  want("says it is online", pageKind == 97);
  want("clock and weather",
       timeOk && sky.tempOk && sky.weather == PW_SNOW && sky.tempC == -6 && localMin() / 60 == 13);
  simCase = 1;
  want("live plane up", UNTIL(shown[0] && pageKind == -1, 25000));
  delay(7000);
  snap("live");
  want("nearest plane picked, not the parked one", !strcmp(sky.cur.f.callsign, "ACA148"));
  want("route found", !strcmp(sky.cur.f.from, "YYC") && !strcmp(sky.cur.f.to, "YYZ"));
  want("year built known", sky.cur.f.built == 2002 && sky.cur.f.age == 24);
  want("settings page loads",
       http("/", nullptr, o) == 200 && o.indexOf("planewindow") < 0 ? o.length() > 5000 : o.length() > 5000);
  int r = http("/api/state", nullptr, o);
  want("settings page reads state", r == 200 && o.indexOf("Showing ACA148") > 0 && o.indexOf("TestNet") > 0);
  Serial.printf("@@STATE %s\n", o.c_str());
  r = http("/api/settings",
           "{\"place\":\"\",\"radiusKm\":25,\"tripFrom\":\"\",\"tripTo\":\"\",\"tripFlight\":\"ac "
           "880\",\"tripCity\":\"\",\"tripWhen\":\"2027-01-20\",\"big\":\"hello\",\"line\":\"nothing "
           "above\",\"wakeMin\":1,\"sleepFrom\":1380,\"sleepTo\":420}",
           o);
  want("saves settings", r == 200 && cfg.radiusKm == 25 && !strcmp(cfg.tripFlight, "AC880") &&
                             !strcmp(cfg.big, "HELLO") && cfg.wakeMin == 1);
  want("fills in the trip from the flight number",
       UNTIL(!strcmp(cfg.tripTo, "CDG") && !strcmp(cfg.tripFrom, "YYZ") && !strcmp(cfg.tripCity, "PARIS") &&
                 tripFound == 2,
             9000));
  http("/api/state", nullptr, o);
  want("page says so", o.indexOf("Counting down to AC880, YYZ to CDG") > 0);
  {
    Settings keep = cfg;
    cfg = Settings();
    loadSettings();
    want("settings survive a power cut", !strcmp(cfg.tripTo, "CDG") && cfg.radiusKm == 25);
    cfg = keep;
  }
  want("refuses changes from other sites",
       http("/api/settings", "{\"radiusKm\":80}", o, "http://evil.example") == 403 && cfg.radiusKm == 25);
  want("refuses junk", http("/api/settings", "{oops", o) == 400);
  {
    String b;
    for (int i = 0; i < 26; i++) {
      b += String(20240101 + i) + (i % 5 ? "|C-TST" : "|") + (i % 5 ? String(i) : String()) +
           "|YYZ|LHR|B789|" + String(400 + i) + "\n";
    }
    b += "20230304|C-GKXH|YTZ|YUL|DH8D|75\n20260815|C-GKXH|YYZ|YTZ|DH8D|66\njunk|line\n99999999|X|A|B|C|1\n";
    r = http("/api/flown", b.c_str(), o);
  }
  want("takes your flight history, skips the junk",
       r == 200 && nFlown == 28 && flown[0].date == 20230304 && flown[27].min == 66);
  {
    int t;
    const Flown *w = flownFind("C-GKXH", &t);
    want("knows your latest ride on a plane", w && t == 2 && w->date == 20260815);
  }
  want("a plane you've flown jumps the queue",
       UNTIL(!strcmp(sky.cur.f.callsign, "POE236") && !strcmp(sky.cur.f.flew, "15 AUG 26") &&
                 !strcmp(sky.cur.f.flew_on, "YYZ>YTZ") && sky.cur.f.times == 2,
             25000));
  delay(7000);
  snap("myride");
  simTap(136, 90);
  delay(1500);
  snap("closeup");
  simTap(136, 90);
  delay(1200);
  simSwipe(200, 90, 100);
  want("dragging the sky doesn't change boards", mode == LIVE);
  simTap(136, 330);
  want("tap the board for the list", mode == LISTVIEW);
  delay(900);
  snap("list");
  simTap(136, 75);
  want("tap a row to pick a plane", UNTIL(mode == LIVE && pinned[0], 600));
  want("picked plane gets its route", UNTIL(!strcmp(sky.p[0].f.from, "YYC"), 9000));
  delay(5000);
  snap("picked");
  pinned[0] = 0;
  delay(3500);
  simSwipe(210, 60, 350);
  want("swipe to the clock", mode == CLOCK);
  delay(4500);
  snap("clock");
  simSwipe(210, 60, 350);
  want("swipe to the airport", mode == AIRPORT);
  want("closest airport that sends a full report", UNTIL(metar.ok && !strcmp(metar.id, "CYTZ"), 9000));
  delay(5000);
  Serial.printf("@@AIRPORT %s | %s | %s | %s | %s | %s\n", rowText[0], rowText[1], rowText[2], rowText[3],
                rowText[4], rowText[5]);
  want("reads the report", !strcmp(rowText[0], "CYTZ") && !strcmp(rowText[1], "TORONTO/BISHOP") &&
                               !strcmp(rowText[2], "WIND E 10KT") && !strcmp(rowText[3], "VIS 9 MILES") &&
                               !strcmp(rowText[4], "CLOUD 6000FT") && airportRim() == 0x2fcf6a);
  snap("airport");
  http("/api/settings", "{\"wxAirport\":\"cyyz\"}", o);
  want("or the airport you pick", UNTIL(metar.ok && !strcmp(metar.id, "CYYZ"), 9000));
  want("plain words for snow and gusts",
       UNTIL(!strcmp(rowText[4], "LIGHT SNOW") || !strcmp(rowText[4], "BLOWING SNOW"), 14000) &&
           !strcmp(rowText[1], "PEARSON") && !strcmp(rowText[2], "WIND NW 18G31") &&
           !strcmp(rowText[3], "VIS 0.8 MILES"));
  Serial.printf("@@AIRPORT %s | %s | %s | %s | %s | %s\n", rowText[0], rowText[1], rowText[2], rowText[3],
                rowText[4], rowText[5]);
  http("/api/settings", "{\"pilot\":true}", o);
  want("raw report in pilot mode, on two pages",
       UNTIL(!strcmp(rowText[1], "231800Z") && !strcmp(rowText[2], "32018G31KT"), 14000));
  Serial.printf("@@RAW %s | %s | %s | %s | %s | %s\n", rowText[0], rowText[1], rowText[2], rowText[3],
                rowText[4], rowText[5]);
  delay(3000);
  snap("rawmetar");
  want("second page too",
       UNTIL(strstr(rowText[1], "BKN015") || strstr(rowText[2], "BKN015") || strstr(rowText[1], "OVC030"),
             14000));
  Serial.printf("@@RAW %s | %s | %s | %s | %s | %s\n", rowText[0], rowText[1], rowText[2], rowText[3],
                rowText[4], rowText[5]);
  http("/api/settings", "{\"wxAirport\":\"ZZZZ\"}", o);
  want("owns up to a bad airport code", UNTIL(!strcmp(rowText[1], "NO REPORT"), 9000));
  http("/api/settings", "{\"wxAirport\":\"\"}", o);
  want("back to the closest", UNTIL(metar.ok && !strcmp(metar.id, "CYTZ"), 9000));
  go(LIVE);
  delay(9000);
  snap("pilot");
  http("/api/settings", "{\"pilot\":false}", o);
  go(AIRPORT);
  delay(300);
  simSwipe(210, 60, 350);
  want("swipe to the recap", mode == RECAP);
  delay(4500);
  snap("recap");
  Serial.printf("@@TODAY planes %d rides %d fresh %d big %s oldest %d far %s\n", today.planes, today.rides,
                today.fresh, today.big, today.oldest, today.far);
  simSwipe(210, 60, 350);
  want("swipe to the logbook", mode == LOGBOOK && logUp);
  delay(400);
  want("opens on your newest flights", logTab == 0 && logPages == 3 && logPage == 2);
  snap("log");
  simTap(60, 250);
  want("tap the left side for the page before", logPage == 1);
  delay(300);
  snap("log2");
  simTap(210, 250);
  simTap(210, 250);
  want("stops at the last page", logPage == 2);
  simTap(136, 50);
  delay(300);
  want("tap a tab for planes spotted", logTab == 1 && logN == 3);
  snap("spotted");
  simTap(175, 50);
  delay(300);
  want("and one for the life list",
       logTab == 2 && nKind == 2 && !strcmp(kinds[0].type, "A321") + !strcmp(kinds[1].type, "A321") == 1);
  snap("lifelist");
  {
    uint32_t t = millis();
    for (int i = 0; i < 4; i++) {
      simTap(60, 50);
      simTap(136, 50);
    }
    want("pages turn quickly", millis() - t < 4500);
  }
  // sorting: headings have their own zone, tap again to flip, and it remembers
  simTap(60, 50);
  delay(200);
  simTap(247, 78);
  want("tap a heading to sort, longest first", sorting[0].col == 5 && sorting[0].down && logPage == 0 &&
                                                   flown[logIdx[0]].min >= flown[logIdx[1]].min &&
                                                   flown[logIdx[0]].min == 425);
  snap("sorted");
  simTap(247, 100);
  want("low on the heading still counts, and flips it",
       sorting[0].col == 5 && !sorting[0].down && logPage == 0 && flown[logIdx[0]].min == 66);
  {
    Sorting was[3];
    memcpy(was, sorting, sizeof was);
    for (auto &q : sorting) {
      q = Sorting();
    }
    loadSorting();
    want("remembers your sort after a power cut", !memcmp(was, sorting, sizeof was) && sorting[0].col == 5);
  }
  simTap(130, 75);
  want("sort by tail, blanks at the end", sorting[0].col == 2 && !sorting[0].down &&
                                              !strcmp(flown[logIdx[0]].reg, "C-GKXH") &&
                                              !flown[logIdx[logN - 1]].reg[0]);
  simTap(210, 250);
  want("the side still turns the page", logPage == 1);
  simTap(115, 50);
  simTap(182, 78);
  want("spotted by times seen", logTab == 1 && sorting[1].col == 3 && sorting[1].down &&
                                    seen[logIdx[0]].count >= seen[logIdx[logN - 1]].count);
  simTap(234, 78);
  want("spotted by last seen", sorting[1].col == 4 && seen[logIdx[0]].last >= seen[logIdx[logN - 1]].last);
  simTap(80, 78);
  want("spotted by type", sorting[1].col == 1);
  simTap(130, 78);
  want("spotted by tail", sorting[1].col == 2 && strcmp(seen[logIdx[0]].reg, seen[logIdx[1]].reg) < 0);
  simTap(175, 50);
  simTap(160, 78);
  want("life list by aircraft",
       logTab == 2 && sorting[2].col == 3 &&
           strcmp(pw_type_name(kinds[logIdx[0]].type), pw_type_name(kinds[logIdx[1]].type)) < 0);
  {
    int64_t a = esp_timer_get_time();
    simTap(230, 50);
    delay(500);
    Serial.printf("@@FULL map took under %d ms\n", (int)((esp_timer_get_time() - a) / 1000));
  }
  want("the map opens", logTab == 3 && logUp && logPages == 2);
  snap("map");
  simTap(210, 250);
  want("and its second page", logPage == 1);
  delay(200);
  snap("map2");
  simTap(210, 80);
  want("no headings to trip over there", logTab == 3);
  for (auto &q : sorting) {
    q = Sorting();
  }
  saveSorting();
  // the flight list, in and out
  r = http("/api/flown", nullptr, o);
  want("reads your flights back", r == 200 && o.startsWith("20230304|C-GKXH|YTZ|YUL|DH8D|75|\n") &&
                                      o.endsWith("20260815|C-GKXH|YYZ|YTZ|DH8D|66|\n"));
  {
    String b = o;
    b.replace("|DH8D|66|", "|DH8D|66|PD2951");
    r = http("/api/flown", b.c_str(), o);
    want("keeps flight numbers", r == 200 && nFlown == 28 && !strcmp(flown[27].fl, "PD2951"));
    http("/api/flown", nullptr, o);
    want("word for word", o == b);
  }
  want("other sites can't change them", http("/api/flown", "\n", o, "http://evil.example") == 403 &&
                                            http("/api/spotted", "\n", o, "http://evil.example") == 403 &&
                                            nFlown == 28);
  {
    File f = LittleFS.open("/flights.txt.tmp", "w");
    f.print("half a li");
    f.close();
    rescue("/flights.txt");
    want("ignores a half-written file",
         !LittleFS.exists("/flights.txt.tmp") && LittleFS.exists("/flights.txt"));
    LittleFS.rename("/flights.txt", "/flights.txt.tmp");
    rescue("/flights.txt");
    flownLoad();
    want("finishes the job if the power went out between steps", nFlown == 28);
  }
  {
    String b;
    http("/api/spotted", nullptr, b);
    int n = 0;
    for (int i = 0; i < MAXS; i++) {
      n += seen[i].count > 0;
    }
    int k = nKind;
    r = http("/api/spotted", (b + "S|junk\nK|X|Y\nS|N1|B738|0|0|0|0\n").c_str(), o);
    int m = 0;
    for (int i = 0; i < MAXS; i++) {
      m += seen[i].count > 0;
    }
    String c;
    http("/api/spotted", nullptr, c);
    want("spotted planes out and back in", r == 200 && n == 3 && m == n && nKind == k && c == b);
  }
  http("/api/km?a=YYZ&b=LHR", nullptr, o);
  want("knows how far apart airports are", abs(o.toInt() - 5705) < 25);
  simTrk = 1;
  http("/api/look?f=AC849", "", o);
  want("finds who's flying a number right now",
       UNTIL((http("/api/look", nullptr, o), o.indexOf("\"state\":2") > 0), 9000) &&
           o.indexOf("C-FTWO") > 0 && o.indexOf("B789") > 0);
  simTrk = 0;
  want("knows the clocks at both ends", pw_airport_utc("YYZ", 1798102800) == 1798102800 + 5 * 3600 &&
                                            pw_airport_utc("LHR", 1784000000) == 1784000000 - 3600 &&
                                            pw_airport_utc("MEX", 1784000000) == 1784000000 + 6 * 3600 &&
                                            pw_airport_utc("SYD", 1798102800) == 1798102800 - 11 * 3600 &&
                                            !pw_airport_utc("QQQ", 1798102800));
  {
    size_t z = MAXS * sizeof(Seen);
    Seen *was = (Seen *)heap_caps_malloc(z, MALLOC_CAP_SPIRAM);
    int n = 0;
    memcpy(was, seen, z);
    for (int i = 0; i < MAXS; i++) {
      n += seen[i].reg[0] != 0;
    }
    // both older files, from when a tail stopped at 9 letters
    Seen9 *old = (Seen9 *)heap_caps_calloc(MAXS, sizeof(Seen9), MALLOC_CAP_SPIRAM);
    SeenAt9 *few = (SeenAt9 *)heap_caps_calloc(MAXS, sizeof(SeenAt9), MALLOC_CAP_SPIRAM);
    int k = 0;
    for (int i = 0; i < MAXS; i++) {
      strlcpy(old[i].reg, seen[i].reg, 10);
      memcpy(old[i].type, seen[i].type, 5);
      old[i].special = seen[i].special;
      old[i].count = seen[i].count;
      old[i].first = seen[i].first;
      old[i].last = seen[i].last;
      if (seen[i].reg[0]) {
        few[k].at = i;
        few[k++].s = old[i];
      }
    }
    auto same = [&] {
      for (int i = 0; i < MAXS; i++) {
        const Seen &a = was[i], &b = seen[i];
        if (strncmp(a.reg, b.reg, 9) || strcmp(a.type, b.type) || a.special != b.special || a.count != b.count ||
            a.first != b.first || a.last != b.last) {
          return false;
        }
      }
      return true;
    };
    dropOld("/seen3.bin");
    writeAll("/seen.bin", old, MAXS * sizeof(Seen9));
    seenRead();
    want("planes seen load from the oldest file", n && same());
    writeAll("/seen2.bin", few, k * sizeof(SeenAt9));
    dropOld("/seen.bin");
    seenDirty = false;
    seenRead();
    want("and from the one after it, and get saved the new way", n && same() && seenDirty);
    heap_caps_free(old);
    heap_caps_free(few);
    memcpy(seen, was, z);
    seenDirty = true;
    seenSave(true);
    File f = LittleFS.open("/seen3.bin", "r");
    want("only the planes there are get written",
         !seenDirty && f && f.size() == n * sizeof(SeenAt) && !LittleFS.exists("/seen.bin") &&
             !LittleFS.exists("/seen2.bin"));
    f.close();
    memset(seen, 0, z);
    seenRead();
    want("and they come back where they were", !memcmp(was, seen, z));
    heap_caps_free(was);
  }
  {
    size_t z = MAXK * sizeof(Kind);
    uint8_t *buf = (uint8_t *)heap_caps_malloc(z, MALLOC_CAP_SPIRAM);
    seenDirty = true;
    seenSave(true);
    want("the log survives a power cut",
         !seenDirty && readAll("/types2.bin", buf, z) && !memcmp(buf, kinds, z));
    Kind9 *old = (Kind9 *)heap_caps_calloc(MAXK, sizeof(Kind9), MALLOC_CAP_SPIRAM);
    for (int i = 0; i < nKind; i++) {
      memcpy(old[i].type, kinds[i].type, 5);
      strlcpy(old[i].reg, kinds[i].reg, 10);
      old[i].special = kinds[i].special;
      old[i].planes = kinds[i].planes;
      old[i].first = kinds[i].first;
    }
    dropOld("/types2.bin");
    writeAll("/types.bin", old, MAXK * sizeof(Kind9));
    kindRead();
    bool ok = nKind > 0;
    for (int i = 0; i < nKind; i++) {
      const Kind &a = ((Kind *)buf)[i], &b = kinds[i];
      ok &= !strcmp(a.type, b.type) && !strncmp(a.reg, b.reg, 9) && a.special == b.special &&
            a.planes == b.planes && a.first == b.first;
    }
    want("the life list loads from the older file", ok);
    memcpy(kinds, buf, z);
    seenDirty = true;
    seenSave(true);
    heap_caps_free(old);
    heap_caps_free(buf);
  }
  simSwipe(210, 60, 350);
  want("swipe to your flight", mode == TRIP);
  delay(7000);
  want("counts days without a time", !strcmp(rowText[5], "28 DAYS"));
  snap("trip");
  http("/api/settings",
       "{\"tripFlight\":\"AC880\",\"tripFrom\":\"YYZ\",\"tripTo\":\"CDG\",\"tripCity\":\"PARIS\","
       "\"tripWhen\":\"2027-01-20T09:00\"}",
       o);
  delay(2500);
  want("counts hours with a time", !strncmp(rowText[5], "27D 19H", 7));
  http("/api/settings", "{\"tripWhen\":\"2026-12-24\"}", o);
  delay(2200);
  want("says tomorrow", !strcmp(rowText[5], "TOMORROW") && !strcmp(cfg.tripTo, "CDG"));
  http("/api/settings", "{\"tripFlight\":\"ZZ123\"}", o);
  want("owns up when it can't find a flight", UNTIL(tripFound == 3, 9000));
  http("/api/state", nullptr, o);
  want("page says fill it in", o.indexOf("find ZZ123") > 0);
  http("/api/settings", "{\"tripFrom\":\"YYZ\",\"tripTo\":\"LIS\",\"tripCity\":\"Lisbon\"}", o);
  delay(1500);
  want("takes it by hand", !strcmp(cfg.tripTo, "LIS") && !wantTrip && !strcmp(rowText[0], "YYZ>LIS"));
  http("/api/settings", "{\"trackWho\":\"Mom\",\"trackFlight\":\"ac 849\",\"trackWhen\":\"2026-12-24\"}", o);
  simSwipe(210, 60, 350);
  want("swipe to the tracked flight", mode == TRACK);
  want("waits for the day", UNTIL(!strcmp(rowText[4], "FLIES") && !strcmp(rowText[5], "THU 24 DEC"), 9000));
  http("/api/settings", "{\"trackWhen\":\"\"}", o);
  want("not up yet", UNTIL(!strcmp(rowText[4], "NOT UP YET") && !strcmp(rowText[0], "LHR>YYZ") &&
                               !strcmp(rowText[1], "MOM"),
                           12000));
  simTrk = 1;
  want("finds it in the air", UNTIL(trk.up && strstr(rowText[4], "KM TO GO"), 12000));
  delay(6000);
  Serial.printf("@@TRACK %s | %s | %s | %s | %s | %s\n", rowText[0], rowText[1], rowText[2], rowText[3],
                rowText[4], rowText[5]);
  snap("track");
  want("distance left is right", trk.km > 990 && trk.km < 1060);
  {
    uint32_t t = time(nullptr);
    int m = (trackLands(trk, t) - t) / 60;
    Serial.printf("@@TRACK %.0f km, lands in %d min\n", trk.km, m);
    want("landing time is sane", m > 70 && m < 90);
  }
  http("/api/state", nullptr, o);
  want("page gives the landing time",
       o.indexOf("km from YYZ, landing around 14:") > 0 || o.indexOf("km from YYZ, landing around 15:") > 0);
  {
    float k = trackLeft(trk, time(nullptr));
    simTrk = 2;
    delay(1500);
    simClock(time(nullptr) + 1200);
    delay(2500);
    float n = trackLeft(trk, time(nullptr));
    want("keeps counting when the signal drops", trk.up && !trk.down && k - n > 250 && k - n < 340);
    want("says there's no signal", UNTIL(!strncmp(rowText[2], "NO SIGNAL 2", 11), 12000));
    Serial.printf("@@TRACK %s | %s | %s\n", rowText[2], rowText[4], rowText[5]);
  }
  simTrk = 5;
  delay(4000);
  want("shrugs off a service that's down", trk.up && !trk.down);
  go(CLOCK);
  simTrk = 3;
  want("takes over the window near landing", UNTIL(mode == TRACK, 15000));
  simTrk = 4;
  want("says landed", UNTIL(!strcmp(rowText[4], "LANDED") && !strncmp(rowText[5], "AT 1", 4), 15000));
  delay(2500);
  snap("landed");
  simClock(time(nullptr) + 5 * 3600);
  want("clears itself later", UNTIL(!cfg.trackFlight[0] && !cfg.trackWho[0], 15000));
  simTrk = 1;
  http("/api/settings", "{\"trackFlight\":\"AC849\"}", o);
  UNTIL(trk.up, 12000);
  simTrk = 2;
  delay(3000);
  simClock(time(nullptr) + 3 * 3600);
  want("owns up to guessing it's down",
       UNTIL(trk.down && trk.guess && !strcmp(rowText[4], "SHOULD BE"), 12000));
  http("/api/settings", "{\"trackFlight\":\"C-FTWO\"}", o);
  simTrk = 1;
  want("tail numbers work too", UNTIL(trk.up && trk.tail && !strcmp(rowText[4], "IN THE AIR"), 15000));
  http("/api/settings", "{\"trackFlight\":\"\"}", o);
  delay(1500);
  want("shows how to add one", !strcmp(rowText[0], "TRACK"));
  simClock(1798050600 + 3000);
  {
    char d[90];
    int y, m, dd;
    dateFrom(localNow() / 86400L, y, m, dd);
    snprintf(
        d, sizeof d,
        "{\"tripFlight\":\"AC880\",\"tripFrom\":\"\",\"tripTo\":\"\",\"tripWhen\":\"%d-%02d-%02dT18:00\"}", y,
        m, dd);
    http("/api/settings", d, o);
    simTrk = 0;
    go(TRIP);
    delay(6500);
    want("doesn't jump the gun on your trip", !cfg.trackFlight[0]);
    snprintf(d, sizeof d, "{\"tripWhen\":\"%d-%02d-%02dT15:00\"}", y, m, dd);
    http("/api/settings", d, o);
    want("your trip starts tracking itself on the day",
         UNTIL(!strcmp(cfg.trackFlight, "AC880") && !strcmp(cfg.trackWho, "OUR FLIGHT"), 9000));
    delay(1500);
    want("countdown stays up until it leaves", mode == TRIP);
    simTrk = 1;
    want("then the board switches over",
         UNTIL(mode == TRACK && trk.up && !strcmp(rowText[1], "OUR FLIGHT"), 15000));
    delay(4000);
    snap("ourflight");
    // and when it lands, it's in the logbook, once
    int n = nFlown;
    uint32_t t0 = time(nullptr);
    simClock(t0 + 6 * 3600);
    simTrk = 6;
    want("your flight writes itself in when it lands", UNTIL(trk.down && nFlown == n + 1, 15000));
    {
      const Flown &f = flown[nFlown - 1];
      Serial.printf("@@TRIP %lu %s %s %s %s %d %s\n", (unsigned long)f.date, f.reg, f.from, f.to, f.type,
                    f.min, f.fl);
      want("with the tail, type and hours", !strcmp(f.reg, "C-FTWO") && !strcmp(f.from, "YYZ") &&
                                                !strcmp(f.to, "CDG") && !strcmp(f.type, "B789") &&
                                                !strcmp(f.fl, "AC880") && f.min > 420 && f.min < 460 &&
                                                (int)f.date == y * 10000 + m * 100 + dd);
    }
    want("the board says so", UNTIL(!strcmp(rowText[4], "SAVED IN"), 12000));
    snap("saved");
    trk.logged = false;
    delay(9000);
    want("never writes it twice", nFlown == n + 1 && trk.logged);
    {
      Flown f = flown[nFlown - 1];
      f.min = 1;
      strcpy(f.fl, "ACA880");
      want("not under its other number either", !flownAdd(f) && nFlown == n + 1);
      flown[nFlown - 1].min = 0;
      f.min = 431;
      want("but it fills in blanks", flownAdd(f) && nFlown == n + 1 && flown[nFlown - 1].min == 431);
    }
    http("/api/flown", nullptr, o);
    want("and it's saved", o.endsWith("|C-FTWO|YYZ|CDG|B789|431|AC880\n"));
    simTrk = 0;
    simClock(t0 + 60);
    http("/api/settings", "{\"trackFlight\":\"\",\"trackWho\":\"\"}", o);
    delay(6500);
    want("doesn't start over once you stop it", !cfg.trackFlight[0]);
    go(TRACK);
    delay(300);
  }
  // your favourite plane: one tail, found wherever it is, and it only speaks up when it leaves, lands or
  // flies over
  simTrk = 4;
  r = http("/api/settings", "{\"fav\":\" c-ftwo \"}", o);
  want("takes a favourite and tidies it",
       r == 200 && !strcmp(cfg.fav, "C-FTWO") && !strcmp(fav.reg, "C-FTWO"));
  http("/api/state", nullptr, o);
  want("page says it's looking",
       o.indexOf("Haven't seen C-FTWO yet") > 0 || o.indexOf("C-FTWO is on the ground") > 0);
  want("finds it parked at Pearson",
       UNTIL(fav.seen && !fav.air && !strcmp(fav.near, "YYZ") && !strcmp(fav.type, "B789"), 25000));
  delay(600);
  want("and makes no fuss about it", !favEvent && mode == TRACK);
  http("/api/state", nullptr, o);
  want("page says where it is", o.indexOf("C-FTWO is on the ground at YYZ.") > 0);
  {
    favKeep(true);
    xSemaphoreTake(lock, portMAX_DELAY);
    PwFav was = fav;
    memset(&fav, 0, sizeof fav);
    loadFav();
    bool same = !strcmp(fav.reg, "C-FTWO") && !strcmp(fav.near, "YYZ") && fav.seen &&
                was.seen - fav.seen < 120 && !fav.air;
    fav = was;
    xSemaphoreGive(lock);
    want("remembers where it was through a power cut", same);
  }
  {
    Settings keep = cfg;
    cfg = Settings();
    loadSettings();
    want("and which plane it is", !strcmp(cfg.fav, "C-FTWO"));
    cfg = keep;
  }
  simSwipe(210, 60, 350);
  want("its board is one swipe past tracking", mode == FAV);
  want("says it's on the ground",
       UNTIL(!strcmp(rowText[0], "C-FTWO") && !strcmp(rowText[1], "MY FAVOURITE") &&
                 !strcmp(rowText[3], "ON THE GROUND") && !strcmp(rowText[4], "AT YYZ"),
             9000));
  delay(5000);
  snap("fav-parked");
  simTap(136, 350);
  want("tap its board for a map", mode == FAVMAP && mapSeen == fav.seen);
  snap("fav-map");
  simTap(136, 350);
  want("and again to go back", mode == FAV);
  simSwipe(210, 60, 350);
  want("and the sign is one more", mode == SIGN);
  simSwipe(60, 210, 350);
  want("back the other way too", mode == FAV);
  simSwipe(60, 210, 350);
  want("and past tracking when there's nobody to track", mode == TRIP);
  go(CLOCK);
  delay(300);
  simTrk = 1;
  want("takes the board when it leaves the ground", UNTIL(mode == FAV, 40000));
  want("says it just took off",
       UNTIL(!strcmp(rowText[1], "JUST TOOK OFF") && !strcmp(rowText[2], "ACA849    B789") &&
                 !strcmp(rowText[3], "IN THE AIR") && !strcmp(rowText[4], "38000FT 481KT"),
             9000));
  Serial.printf("@@FAV %s | %s | %s | %s | %s | %s\n", rowText[0], rowText[1], rowText[2], rowText[3],
                rowText[4], rowText[5]);
  delay(4500);
  snap("fav-up");
  http("/api/state", nullptr, o);
  want("page says it's flying", o.indexOf("C-FTWO is in the air at 38000 ft") > 0);
  want("then hands the board back", UNTIL(mode == CLOCK, 30000));
  simTrk = 5;
  delay(9000);
  want("shrugs off a service that's down", fav.air && mode == CLOCK);
  simTrk = 4;
  want("takes it again when it lands", UNTIL(mode == FAV && !strcmp(rowText[1], "JUST LANDED"), 40000));
  want("and says where and when",
       UNTIL(!strcmp(rowText[3], "ON THE GROUND") && !strcmp(rowText[4], "AT YYZ") &&
                 !strncmp(rowText[5], "LANDED ", 7),
             9000));
  delay(4500);
  snap("fav-landed");
  want("hands it back again", UNTIL(mode == CLOCK, 30000));
  go(LOGBOOK);
  delay(400);
  simTrk = 3;
  want("it's off again, low over the city", UNTIL(fav.air && fav.near[0], 40000));
  delay(1500);
  want("but it doesn't butt in on the logbook", mode == LOGBOOK && !favEvent);
  go(CLOCK);
  delay(300);
  simTrk = 0;
  delay(2500);
  simClock(time(nullptr) + 400);
  want("dropping off the list down low counts as landing",
       UNTIL(!fav.air && mode == FAV && !strcmp(rowText[1], "JUST LANDED"), 40000));
  want("back to the clock", UNTIL(mode == CLOCK, 30000));
  http("/api/settings", "{\"fav\":\"n123ab\"}", o);
  want("a new favourite starts blank", !strcmp(fav.reg, "N123AB") && !fav.seen);
  simCase = 2;
  want("your favourite overhead jumps the queue",
       UNTIL(mode == LIVE && !strcmp(shown, "a1b2c3") && sky.cur.f.fav, 30000));
  delay(1500);
  snap("fav-overhead");
  want("and that counts as a sighting", UNTIL(fav.seen && fav.air && !strcmp(fav.type, "B738"), 5000));
  simCase = 1;
  http("/api/settings", "{\"fav\":\"\"}", o);
  want("and it can be dropped", !cfg.fav[0] && !fav.reg[0]);
  UNTIL(sky.ok && strcmp(sky.cur.hex, "a1b2c3"), 30000);
  go(TRACK);
  delay(300);
  simSwipe(210, 60, 350);
  want("no favourite, no board for it", mode == SIGN);
  go(TRACK);
  delay(300);
  go(LOGBOOK);
  delay(300);
  strlcpy(pinned, "c05ea6", sizeof pinned);
  pinnedAt = millis() + 30000;
  simEm = 1;
  want("one look at 7700 isn't enough", UNTIL(codeWaiting(), 25000) && !sky.cur.f.emerg);
  want("an emergency takes over, even from the logbook",
       UNTIL(mode == LIVE && sky.cur.f.emerg == 7700 && !strcmp(shown, "c0616e"), 40000));
  delay(4500);
  snap("emergency");
  simEm = 0;
  want("and it's over when they stop sending it", UNTIL(!sky.cur.f.emerg, 30000));
  simEm = 2;
  want("spots one far away too", UNTIL(sky.cur.f.emerg == 7700 && !strcmp(shown, "a77777") &&
                                           sky.cur.f.dist_km > 130 && sky.cur.f.dist_km < 170,
                                       60000));
  delay(5000);
  snap("faraway");
  simEm = 0;
  emgAt = millis() - 89000;
  want("lets go of it later", UNTIL(sky.ok && strcmp(sky.cur.hex, "a77777"), 30000));
  for (auto &k : codes) {
    k = Code();
  }
  go(TRACK);
  delay(300);
  simSwipe(210, 60, 350);
  want("swipe to your sign", mode == SIGN);
  delay(4000);
  snap("sign");
  simCase = 2;
  want("Nomadic pulls the window back", UNTIL(mode == LIVE && !strcmp(shown, "a1b2c3"), 25000));
  delay(7000);
  snap("nomadic");
  want("no blink while it's too far to see", strcmp(looked, "a1b2c3"));
  simNear = true;
  want("blinks when it gets close", UNTIL(!strcmp(looked, "a1b2c3") && lcd.lightv < cfg.nightBright, 30000));
  simNear = false;
  // the moon, a thunderstorm at the airport, and one very special night
  {
    float up, lit = pw_moon_now(&up);
    Serial.printf("@@MOON %.3f lit, %.1f degrees up\n", lit, up);
    want("full moon two days before Christmas, not up at lunchtime", lit > .985f && up < 0);
    long t0 = time(nullptr);
    simClock(1798102800 + 4 * 3600 + 1800);
    delay(61500);
    lit = pw_moon_now(&up);
    Serial.printf("@@MOON %.3f lit, %.1f degrees up\n", lit, up);
    xSemaphoreTake(lock, portMAX_DELAY);
    strcpy(metar.what, "THUNDERSTORM");
    metar.at = time(nullptr);
    xSemaphoreGive(lock);
    delay(300);
    simCase = 1;
    go(CLOCK);
    delay(12000);
    snap("storm");
    xSemaphoreTake(lock, portMAX_DELAY);
    metar.what[0] = 0;
    xSemaphoreGive(lock);
    simClock(1798146000 + 5 * 60);
    go(LIVE);
    wantFetch = true;
    delay(1500);
    want("no Santa at four oh five in the wrong minutes", !santaUp() && strcmp(shown, "santa"));
    int k = nKind;
    simClock(1798146000 + 12 * 60 + 5);
    wantFetch = true;
    want("Santa on Christmas Eve",
         UNTIL(!strcmp(shown, "santa") && !strcmp(sky.cur.f.reg, "H0H-0H0"), 25000));
    want("a spot on your life list", nKind == k + 1 && !strcmp(kinds[k].type, "SLEI") &&
                                         !strcmp(pw_type_name("SLEI"), "SLEIGH") && kinds[k].special);
    delay(6500);
    snap("santa");
    simTap(136, 90);
    delay(1500);
    snap("santa2");
    simTap(136, 90);
    simClock(1798146000 + 17 * 60);
    wantFetch = true;
    want("then the regular planes get a turn", UNTIL(strcmp(shown, "santa") && shown[0], 25000));
    simClock(1798146000 + 86400 + 12 * 60);
    want("not on Christmas night", !santaUp());
    simClock(1798146000 - 86400 + 12 * 60);
    want("or the night before", !santaUp());
    simClock(t0 + 90);
  }
  press(136, 30);
  simDown = true;
  for (int i = 0; i < 6; i++) {
    delay(60);
    press(136, 30 + i * 22);
  }
  delay(150);
  want("shade follows your finger", shade == SH_HELD && shadePos > .2f && shadePos < .4f);
  snap("pull");
  simDown = false;
  want("a short pull springs back", UNTIL(shade == SH_UP && shadePos == 0 && !asleep, 3000));
  press(136, 30);
  simDown = true;
  for (int i = 0; i < 12; i++) {
    delay(50);
    press(136, 30 + i * 24);
  }
  delay(100);
  simDown = false;
  want("pull it down and it sleeps", UNTIL(asleep && lcd.lightv == 0, 4000));
  snap("shut");
  simTap(136, 200);
  want("tap and it goes back up", UNTIL(!asleep && lcd.lightv > 0 && shade == SH_RISING, 2500));
  delay(520);
  snap("rising");
  want("all the way up", UNTIL(shade == SH_UP, 4000));
  simSwipe(60, 210, 350);
  want("swipe the other way", mode == SIGN);
  r = http("/api/do?c=mode0", "", o);
  want("page can switch boards", r == 200 && UNTIL(mode == LIVE, 3000));
  simCase = 8;
  {
    uint32_t s = sky.seq;
    wantFetch = true;
    want("survives a cut-off reply", UNTIL(!sky.ok, 20000) && sky.seq == s);
  }
  simCase = 9;
  want("recovers", UNTIL(sky.ok && !sky.have, 60000));
  want("empty sky turns into the clock", UNTIL(pageUp && pageKind == CLOCK, 70000));
  simCase = 1;
  want("planes come back", UNTIL(shown[0] && pageKind == -1, 30000));
  simCase = 7;
  wantFetch = true;
  want("a missed answer or two changes nothing", UNTIL(!sky.ok, 20000) && sky.have);
  sky.fetchedAt = sky.fetchedAt - 120000 - cfg.refresh * 1000;
  want("but after two minutes those planes are gone", UNTIL(!sky.have && !sky.n, 20000));
  go(CLOCK);
  want("and the clock says why", UNTIL(!strcmp(rowText[5], "NO SIGNAL"), 6000));
  go(LIVE);
  simCase = 1;
  wantFetch = true;
  want("planes come back again", UNTIL(sky.ok && shown[0] && pageKind == -1, 30000));
  {
    int a = cfg.sleepFrom, b = cfg.sleepTo;
    cfg.sleepFrom = cfg.sleepTo = localMin();
    want("the same time twice means it never sleeps", cfg.sleepOn && localOk() && !napTime());
    cfg.sleepFrom = a;
    cfg.sleepTo = b;
  }
  UNTIL(!wantWake, 1000);
  wakeUntil = 0;
  simClock(1798050600 + 9 * 3600 + 40 * 60);
  want("goes dark at bedtime", UNTIL(asleep && lcd.lightv == 0, 4000));
  {
    int g = simGets;
    delay(14000);
    want("stops asking for planes while asleep", simGets == g);
  }
  simNet = false;
  delay(2500);
  want("stays dark if the Wi-Fi drops at night", asleep && lcd.lightv == 0);
  simNet = true;
  UNTIL(online, 8000);
  simTap(136, 240);
  want("tap wakes it, and only wakes it", UNTIL(!asleep && lcd.lightv > 0, 2000) && mode == LIVE);
  want("dim at night", lcd.lightv == cfg.nightBright);
  wakeUntil = millis() + 300;
  want("goes back to sleep", UNTIL(asleep && lcd.lightv == 0, 4000));
  http("/api/do?c=wake", "", o);
  want("page can wake it", UNTIL(!asleep, 3000));
  http("/api/do?c=sleep", "", o);
  want("page can put it to sleep", UNTIL(asleep, 3000));
  simTap(136, 240);
  simClock(1798050600 + 86400);
  http("/api/settings", "{\"shade\":1}", o);
  want("shade colour can be set", cfg.shade == 1);
  http("/api/settings", "{\"shade\":9}", o);
  want("and only to a real one", cfg.shade == 3);
  http("/api/settings", "{\"shade\":0}", o);
  {
    long was = lcd.bad;
    http("/api/settings", "{\"nudge\":-5}", o);
    delay(600);
    want("picture can be nudged sideways", cfg.nudge == -5 && lcd.bad == was);
    http("/api/settings", "{\"nudge\":99}", o);
    want("and only so far", cfg.nudge == 16);
    http("/api/settings", "{\"nudge\":0}", o);
    delay(300);
    lcd.bad = was;
  }
  http("/api/settings", "{\"flip\":true,\"place\":\"Montr\\u00e9al\"}", o);
  want("finds a city by name, accents and all", UNTIL(cfg.lat > 45 && !strcmp(cfg.city, "MONTREAL"), 15000));
  go(CLOCK);
  delay(5000);
  snap("flipped");
  simSwipe(210, 60, 350);
  want("swipes still right when upside down", mode == AIRPORT);
  {
    String b;
    b.reserve(60000);
    for (int i = 0; i < 1600; i++) {
      char l[48];
      snprintf(l, sizeof l, "%d|C-F%c%c%c|YYZ|LHR|B789|%d\n",
               20000101 + i / 336 * 10000 + i / 28 % 12 * 100 + i % 28, 'A' + i % 26, 'A' + i / 26 % 26,
               'A' + i / 676, 60 + i % 700);
      b += l;
    }
    uint32_t t = millis();
    r = http("/api/flown", b.c_str(), o);
    Serial.printf("@@FULL %d flights in %lu ms\n", nFlown, millis() - t);
    want("holds 1500 flights", r == 200 && nFlown == MAXF);
    for (int i = 0; seen && i < 4096; i++) {
      char q[10];
      snprintf(q, sizeof q, "N%d", 1000 + i);
      Seen *s = seenFind(q);
      s->count = 1 + i % 40;
      s->first = 1798000000 + i * 7919 % 90000;
      s->last = s->first + 9000;
      strcpy(s->type, "B738");
    }
    while (nKind < MAXK) {
      Kind &k = kinds[nKind];
      memset(&k, 0, sizeof k);
      snprintf(k.type, 5, "T%d", nKind);
      k.first = 1798000000 + nKind;
      k.planes = 1;
      nKind++;
    }
    {
      String b;
      uint32_t t = millis();
      r = http("/api/spotted", nullptr, b);
      uint32_t t1 = millis();
      int k = nKind;
      r = r == 200 ? http("/api/spotted", b.c_str(), o) : r;
      int m = 0;
      for (int i = 0; i < MAXS; i++) {
        m += seen[i].count > 0;
      }
      Serial.printf("@@FULL %d bytes of planes out in %lu ms, back in %lu ms, %d planes\n", b.length(),
                    t1 - t, millis() - t1, m);
      want("backs up and restores a full spotting log",
           r == 200 && m > 3500 && nKind == k && b.length() > 120000);
      http("/api/flown", nullptr, b);
      r = http("/api/flown", b.c_str(), o);
      want("and a full logbook", r == 200 && nFlown == MAXF);
      Flown f = flown[5];
      f.date++;
      strcpy(f.reg, "C-FULL");
      want("a full logbook refuses more instead of losing any", !flownAdd(f) && nFlown == MAXF);
    }
    go(LOGBOOK);
    delay(600);
    simTap(60, 50);
    want("a full logbook opens", logUp && logPages == 137);
    int64_t a = esp_timer_get_time();
    simTap(136, 50);
    UNTIL(logTab == 1, 3000);
    Serial.printf("@@FULL %d planes, tab took %d ms\n", logN, (int)((esp_timer_get_time() - a) / 1000));
    want("so does a full spotting log", logTab == 1 && logN > 3500);
    snap("fullspotted");
    simTap(175, 50);
    delay(400);
    want("and a full life list", logTab == 2 && logPages == 37);
    {
      int64_t a = esp_timer_get_time();
      simTap(230, 50);
      UNTIL(logTab == 3, 9000);
      Serial.printf("@@FULL map of %d flights took %d ms\n", nFlown,
                    (int)((esp_timer_get_time() - a) / 1000));
      want("a map of 1500 flights", logTab == 3 && logUp);
    }
    go(LIVE);
    http("/api/settings", "{\"place\":\"43.6426, -79.3871\"}", o);
    simClock(time(nullptr) + 86400);
    want("still finds planes with everything full",
         UNTIL(sky.ok && sky.have && shown[0] && cfg.lat < 44, 30000));
    delay(6000);
    want("a full spotting log still takes new ones", seenFind("C-GJVX")->last > 0);
  }
  http("/api/settings", "{\"trackFlight\":\"AC849\",\"trackWhen\":\"0026-12-30\"}", o);
  go(TRACK);
  want("a mistyped year still names a weekday", UNTIL(!strcmp(rowText[4], "FLIES"), 9000) &&
                                                     !strcmp(rowText[5] + 3, " 30 DEC"));
  http("/api/settings", "{\"trackFlight\":\"\",\"trackWhen\":\"\"}", o);
  go(LIVE);
  simCase = 3;
  http("/api/settings", "{\"fav\":\"hp-9921cmp\"}", o);
  want("the longest tails keep their last letter",
       !strcmp(cfg.fav, "HP-9921CMP") &&
           UNTIL(sky.cur.f.fav && !strcmp(sky.cur.f.reg, "HP-9921CMP") && !strcmp(shown, "0c2222"), 40000));
  delay(1500);
  snap("long-tail");
  want("in the spotting log too", UNTIL(seenFind("HP-9921CMP")->count == 1, 5000));
  simCase = 1;
  http("/api/settings", "{\"fav\":\"\"}", o);
  r = http("/api/settings", "{\"pass\":\"window seat\"}", o);
  want("the page can be locked", r == 200 && !strcmp(cfg.pass, "window seat"));
  want("then nothing opens without the password",
       http("/", nullptr, o) == 401 && http("/api/flown", nullptr, o) == 401 &&
           http("/api/flown", "x", o) == 401 && http("/api/do?c=wifi", "", o) == 401 &&
           http("/nope", nullptr, o) == 401 && !wantForgetWifi);
  want("or with the wrong one", http("/api/state", nullptr, o, nullptr, "window") == 401);
  r = http("/api/state", nullptr, o, nullptr, "window seat");
  want("the right one works, and the page never says what it is",
       r == 200 && o.indexOf("\"locked\":true") > 0 && o.indexOf("window") < 0);
  want("another site still can't use it",
       http("/api/settings", "{\"pass\":\"\"}", o, "http://evil.example", "window seat") == 403 && cfg.pass[0]);
  loadSettings();
  want("it's still locked after a restart", !strcmp(cfg.pass, "window seat"));
  http("/api/settings", "{\"pass\":\"\"}", o, nullptr, "window seat");
  want("and the lock comes off", !cfg.pass[0] && http("/api/state", nullptr, o) == 200);
  go(LOGBOOK);
  delay(300);
  simNet = false;
  want("notices lost Wi-Fi", UNTIL(!online && pageKind == 99, 5000));
  simNet = true;
  want("comes back by itself", UNTIL(online && pageKind != 99, 15000));
  simTls();
  Serial.printf("@@STACK screen %u, net %u, draw %u, bytes never used\n",
                uxTaskGetStackHighWaterMark(screenTask), uxTaskGetStackHighWaterMark(xTaskGetHandle("net")),
                uxTaskGetStackHighWaterMark(helper));
  Serial.printf("@@HEAP now %u, lowest %u, biggest block %u, psram %u. Bad pixel windows %ld\n",
                ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT), ESP.getFreePsram(),
                lcd.bad);
  want("no stray pixels", lcd.bad == 0);
  Serial.printf("@@RESULT %d failed\n@@DONE\n", simFail);
  vTaskDelete(nullptr);
}

static void *wifiStandIn[12];

void setup() {
  cfg = Settings();
  saveSettings();
  LittleFS.begin(true);
  LittleFS.remove("/flights.txt");
  LittleFS.remove("/types2.bin");
  LittleFS.remove("/seen3.bin");
  realSetup();
  for (auto &p : wifiStandIn) {
    p = heap_caps_malloc(5200, MALLOC_CAP_INTERNAL); // about what Wi-Fi takes
  }
  Serial.printf("@@AFTER start, heap %u, biggest block %u\n", ESP.getFreeHeap(),
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  xTaskCreatePinnedToCore(simScript, "sim", 12000, nullptr, 1, &simTask, 1);
}

void loop() {
  static int64_t was = 0;
  int64_t t = esp_timer_get_time();
  if (was && t - was > 130000) {
    Serial.printf("@@SLOW %d ms, mode %d, shown %s, page %d\n", (int)((t - was) / 1000), mode, shown,
                  pageKind);
  }
  was = t;
  if (simHold) {
    was = 0;
  }
  if (simHold) {
    simHeld = true;
    while (simHold) {
      delay(4);
    }
    simHeld = false;
  }
  realLoop();
}
