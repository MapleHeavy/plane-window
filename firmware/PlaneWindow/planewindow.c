#if defined(__XTENSA__)
#pragma GCC optimize("O3", "finite-math-only", "no-signed-zeros",                                            \
                     "no-math-errno") // or every fminf, fmaxf and sqrtf is a library call
#endif
#include "planewindow.h"
#if PW_K > 1
#include "pw_font_hi.h"
#else
#include "pw_font.h"
#endif
#include "pw_geo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#define PI 3.14159265f
#define U(n) ((n) * PW_K) // desk pixels to picture pixels
static uint16_t *FB, *FC; // FB = sky rows, FC = whole picture for the board rows

static PwFlight F;
static uint32_t T0, rng = 7;
static float HOUR = 14, NIGHT = 0;
static float DAY = 14, SALT = -99, SX_, SY_, GOLDEN, HIGH = .3f,
             skyHigh = -9; // DAY: the hour the light looks like. SALT: how high the
                           // sun is, -99 if nobody said. HIGH: 0 low down, 1 up at cruising height
static int wx;

static float clampf(float v, float a, float b) {
  return v < a ? a : v > b ? b : v;
}

static float mixf(float a, float b, float t) {
  return a + (b - a) * t;
}

static float smooth(float a, float b, float x) {
  x = clampf((x - a) / (b - a), 0, 1);
  return x * x * (3 - 2 * x);
}

static uint32_t rnd(void) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng;
}

static uint16_t pack(int r, int g, int b) {
  return (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
}

static uint32_t mixc(uint32_t a, uint32_t b, float t) {
  int k = (int)(t * 256);
  uint32_t o = 0;
  for (int s = 0; s < 24; s += 8) {
    int x = a >> s & 255, y = b >> s & 255;
    o |= (uint32_t)(x + ((y - x) * k >> 8)) << s;
  }
  return o;
}

/* ---------- airlines: plain colour schemes, no logos ---------- */
typedef struct {
  const char *icao, *iata, *name, *title;
  uint32_t body, belly;
  float line, wave;
  uint32_t t1, t2, t3;
  uint8_t pat, wrap;
  uint32_t eng, wl, ink, cheat;
  uint8_t mask;
} Livery;

// Tail patterns, all plain shapes and never an airline's logo.
enum { SOLID, SWEEP, FLAG3, DISC, STRIPES, BARS, RIBBON, RING, FACET, BAND, LEAF, CROSS };

// wrap: 0 tail only, 1 colour runs down the rear fuselage, 2 same with a second-colour edge.  cheat: thin
// line along the belly paint
static const Livery LV[] = {
    {"ACA", "AC", "AIR CANADA", "AIR CANADA", 0xf6f7f8, 0x17191c, -.46f, .10f, 0x17191c, 0xd8232a, 0, LEAF, 0,
     0x17191c, 0xd8232a, 0x17191c, 0, 1},
    {"JZA", "AC", "AIR CANADA EXP", "AIR CANADA", 0xf6f7f8, 0x17191c, -.46f, .10f, 0x17191c, 0xd8232a, 0,
     LEAF, 0, 0xf0f1f2, 0x17191c, 0x17191c, 0, 1},
    {"ROU", "AC", "ROUGE", "^ROUGE", 0xf6f7f8, 0xe6e8ea, -.6f, 0, 0xb8182c, 0x7d1020, 0xd8404c, SWEEP, 1,
     0xb8182c, 0xb8182c, 0xb8182c, 0, 0},
    {"WJA", "WS", "WESTJET", "^WESTJET", 0xf7f8f9, 0xe3e7ea, -.55f, 0, 0x0c3c60, 0x12a5a0, 0x0a6f8c, FACET, 2,
     0xf7f8f9, 0x12a5a0, 0x0c3c60, 0, 0},
    {"POE", "PD", "PORTER", "PORTER", 0xf7f8f9, 0x172b4d, -.62f, 0, 0x172b4d, 0x2a4674, 0, SWEEP, 1, 0x172b4d,
     0x172b4d, 0x172b4d, 0x8a97ab, 0},
    {"PTR", "PD", "PORTER", "PORTER", 0xf7f8f9, 0x172b4d, -.62f, 0, 0x172b4d, 0x2a4674, 0, SWEEP, 1, 0x172b4d,
     0x172b4d, 0x172b4d, 0x8a97ab, 0},
    {"TSC", "TS", "AIR TRANSAT", "TRANSAT", 0xf5f7f9, 0x1b4f94, -.5f, .22f, 0x173f7a, 0x49a5dc, 0x8fd0ee,
     FACET, 2, 0x173f7a, 0x49a5dc, 0x173f7a, 0x49a5dc, 0},
    {"FLE", "F8", "FLAIR", "^FLAIR", 0xf7f8f9, 0xf0f1f2, -.7f, 0, 0x131417, 0x9bd32b, 0, SWEEP, 2, 0x9bd32b,
     0x9bd32b, 0x131417, 0, 0},
    {"DAL", "DL", "DELTA", "^DELTA", 0xf6f7f9, 0x14264e, -.5f, .06f, 0x14264e, 0xc8203a, 0x8f1730, FACET, 0,
     0x14264e, 0x14264e, 0x14264e, 0, 0},
    {"EDV", "DL", "DELTA CONNECT", "^DELTA", 0xf6f7f9, 0x14264e, -.5f, .06f, 0x14264e, 0xc8203a, 0x8f1730,
     FACET, 0, 0xf6f7f9, 0x14264e, 0x14264e, 0, 0},
    {"UAL", "UA", "UNITED", "^UNITED", 0xf6f7f9, 0xaab3bd, -.32f, .26f, 0x0f3f97, 0x0a2a66, 0x3f7fd6, SWEEP,
     2, 0x0f3f97, 0x0f3f97, 0x0f3f97, 0x0f3f97, 0},
    {"AAL", "AA", "AMERICAN", "^AMERICAN", 0xd6dade, 0xbcc2c9, -.55f, 0, 0x1f55a5, 0xc22032, 0xeef0f2,
     STRIPES, 0, 0xd6dade, 0xd6dade, 0x35506f, 0, 0},
    {"UAE", "EK", "EMIRATES", "^EMIRATES", 0xf8f7f3, 0xf0eee8, -.75f, 0, 0xc4242b, 0x1b7a44, 0x17181b, FLAG3,
     0, 0xf8f7f3, 0xc4242b, 0xb08a36, 0, 0},
    {"DLH", "LH", "LUFTHANSA", "^LUFTHANSA", 0xf7f8f9, 0xe4e7ea, -.72f, 0, 0x0c1c46, 0xf7f8f9, 0, RING, 1,
     0xe4e7ea, 0xf7f8f9, 0x0c1c46, 0, 0},
    {"BAW", "BA", "BRITISH AIR", "BRITISH", 0xf6f7f9, 0x13265a, -.38f, .10f, 0x13265a, 0xc8202f, 0xf2f4f7,
     RIBBON, 0, 0x13265a, 0x13265a, 0x13265a, 0, 0},
    {"AFR", "AF", "AIR FRANCE", "AIR FRANCE", 0xf8f9fa, 0xf0f2f4, -.75f, 0, 0xf5f6f8, 0x1b2f6b, 0xd3222f,
     BARS, 0, 0xf5f6f8, 0xf5f6f8, 0x1b2f6b, 0, 0},
    {"KLM", "KL", "KLM", "^KLM", 0x3aa8e0, 0xeef1f4, -.12f, .08f, 0xf6f8fa, 0x3aa8e0, 0, BAND, 0, 0x3aa8e0,
     0xf6f8fa, 0xf6f8fa, 0x12386b, 0},
    {"FDX", "FX", "FEDEX", "^FED|EX", 0xf6f7f8, 0xe6e8ea, -.7f, 0, 0x43277f, 0xf06a1e, 0, SOLID, 1, 0xf6f7f8,
     0x43277f, 0x43277f, 0, 0},
    {"UPS", "5X", "UPS", "UPS", 0xf6f7f8, 0x9aa1a9, -.55f, 0, 0x432716, 0xf0ab1c, 0, BAND, 2, 0x9aa1a9,
     0x432716, 0x432716, 0xf0ab1c, 0},
    {"CJT", "W8", "CARGOJET", "^CARGOJET", 0xf6f7f8, 0xe2e4e6, -.6f, 0, 0x1c1d20, 0xe0a020, 0, SWEEP, 2,
     0xf6f7f8, 0x1c1d20, 0x1c1d20, 0, 0},
};

enum { WING, REAR, PROP, WARBIRD, LOWP, HIJET, HELI, SLEIGH, BLIMP, FIGHTER };

typedef struct {
  const char *code, *name;
  float len, span, w, h;
  uint8_t n, mount, ttail, let, decks;
  float sweep, er;
} Shape;

#include "pw_fleet.h"
static const Shape SANTA = {"SLEI", "SLEIGH", 12.8f, 4, 1.2f, 2.3f, 0,
                            SLEIGH, 0,        0,     1, 0,    0}; // only flies one night a year

static int isanta(const char *type) {
  return !strcmp(type, "SLEI");
}

static int among(const char *list, const char *x);

static const Shape *shape(const PwFlight *f) {
  if (isanta(f->type)) {
    return &SANTA;
  }
  const char *ty = among("C-FPAW C-GTFF", f->reg) ? "B74X"
                   : among("N757HW", f->reg)      ? "B75X"
                                                  : f->type; // engine test planes carry a spare on the side
  for (unsigned i = 0; i < sizeof SH / sizeof *SH; i++) {
    if (!strcmp(ty, SH[i].code)) {
      return SH + i;
    }
  }
  const char *t = "B738";
  switch (f->cat[0] == 'A' || f->cat[0] == 'B' ? f->cat[1] : 0) {
  case '1':
    t = "C172";
    break;
  case '2':
    t = "C56X";
    break;
  case '3':
    t = "A320";
    break;
  case '4':
    t = "B752";
    break;
  case '5':
    t = "B772";
    break;
  case '7':
    t = "B407";
  }
  for (unsigned i = 0; i < sizeof SH / sizeof *SH; i++) {
    if (!strcmp(t, SH[i].code)) {
      return SH + i;
    }
  }
  return SH;
}

// is x one of the words in a list like "N1A N2A"
static int among(const char *list, const char *x) {
  size_t n = strlen(x);
  if (!n) {
    return 0;
  }
  for (const char *p = list; (p = strstr(p, x)); p += n) {
    if ((p == list || p[-1] == ' ') && (!p[n] || p[n] == ' ')) {
      return 1;
    }
  }
  return 0;
}

// reg can hold several tail numbers that share one paint job
static const struct {
  const char *reg;
  Livery l;
} FAME[] = {
    {"N767CJ",
     {"DRK", "", "AIR DRAKE", "AIR DRAKE", 0x8fd0f2, 0x8fd0f2, -2, 0, 0x8fd0f2, 0xffffff, 0, SOLID, 0,
      0x8fd0f2, 0x8fd0f2, 0x1f3b5c, 0, 2}},
    {"330002",
     {"CF1", "", "CAN FORCE ONE", "CANADA", 0xf6f6f4, 0xc4202e, -.55f, .10f, 0xf6f6f4, 0xc4202e, 0xf6f6f4,
      BAND, 0, 0xf6f6f4, 0xf6f6f4, 0x20242a, 0x20242a, 0}},
    {"C-GNBN",
     {"TCA", "AC", "TRANS-CANADA", "TRANS-CANADA", 0xf6f6f4, 0xc9ced3, -.30f, 0, 0xf6f6f4, 0xc4202e, 0xc4202e,
      BARS, 0, 0xc9ced3, 0xf6f6f4, 0xc4202e, 0xc4202e, 0}},
    {"C-GVRA",
     {"VRA", "", "VERA LANCASTER", "", 0x4d5138, 0x17181a, -.15f, 0, 0x4d5138, 0x5f4a34, 0, SOLID, 0,
      0x2b2d2b, 0x4d5138, 0x9a3a30, 0, 3}},
    {"82-8000",
     {"AF1", "", "AIR FORCE ONE", "U.S.A.", 0xf4f5f6, 0x8fc1dd, -.25f, .12f, 0xf4f5f6, 0x23508c, 0x23508c,
      BAND, 0, 0x8fc1dd, 0xf4f5f6, 0x1c2c44, 0x23508c, 0}},
    {"92-9000",
     {"AF1", "", "AIR FORCE ONE", "U.S.A.", 0xf4f5f6, 0x8fc1dd, -.25f, .12f, 0xf4f5f6, 0x23508c, 0x23508c,
      BAND, 0, 0x8fc1dd, 0xf4f5f6, 0x1c2c44, 0x23508c, 0}},
    {"10+01 10+02 10+03",
     {"", "", "GERMAN AIR FRC", "DEUTSCHLAND", 0xf6f7f8, 0xd9dde2, -0.5f, 0, 0x17181a, 0xd81e2c, 0xf2c41b,
      FLAG3, 0, 0xf6f7f8, 0xf6f7f8, 0x17181a, 0x17181a, 0}},
    {"80-1111 80-1112",
     {"", "", "JAPAN AIR FRC", "JAPAN", 0xf6f7f8, 0xe3e6e9, -0.6f, 0.1f, 0xf6f7f8, 0xc8202f, 0x000000, DISC,
      0, 0xf6f7f8, 0xf6f7f8, 0x17181a, 0xc8202f, 0}},
    {"F-RARF",
     {"", "", "COTAM FRANCE", "FRANCE", 0xf6f7f8, 0xe3e6e9, -0.7f, 0, 0xf6f7f8, 0x1b2f6b, 0xd3222f, BARS, 0,
      0xf6f7f8, 0xf6f7f8, 0x1b2f6b, 0x000000, 0}},
    {"ZZ336 G-GBNI",
     {"", "", "UK GOVERNMENT", "UNITED KINGDOM", 0xf6f7f8, 0xe3e6e9, -0.6f, 0, 0x13265a, 0xc8202f, 0xf2f4f7,
      RIBBON, 0, 0xf6f7f8, 0xf6f7f8, 0xb08a36, 0x000000, 0}},
    {"K7066 K7067",
     {"", "", "AIR INDIA ONE", "INDIA", 0xf6f7f8, 0xe3e6e9, -0.6f, 0, 0xf08a24, 0xf6f7f8, 0x1b7a44, FLAG3, 0,
      0xf6f7f8, 0xf6f7f8, 0x17181a, 0xf08a24, 0}},
    {"A62-001 A62-002",
     {"", "", "AUSTRALIA GOVT", "AUSTRALIA", 0xf6f7f8, 0xc9ced3, -0.5f, 0, 0xf6f7f8, 0x13265a, 0x000000, BAND,
      0, 0xf6f7f8, 0xf6f7f8, 0x13265a, 0x000000, 0}},
    {"10001",
     {"", "", "KOREA CODE ONE", "KOREA", 0xf6f7f8, 0xe3e6e9, -0.5f, 0, 0xf6f7f8, 0x1a3d7c, 0x000000, BAND, 0,
      0xf6f7f8, 0xf6f7f8, 0x1a3d7c, 0xc8202f, 0}},
    {"PH-GOV",
     {"", "", "DUTCH GOVT", "NEDERLAND", 0xf6f7f8, 0xe3e6e9, -0.6f, 0, 0xf6f7f8, 0xae1c28, 0x21468b, BARS, 0,
      0xf6f7f8, 0xf6f7f8, 0x21468b, 0x000000, 0}},
    {"MM62243 MM62209",
     {"", "", "ITALIA GOVT", "ITALIA", 0xf6f7f8, 0xe3e6e9, -0.6f, 0, 0xf6f7f8, 0x1b7a44, 0xc8202f, BARS, 0,
      0xf6f7f8, 0xf6f7f8, 0x1c2c44, 0x000000, 0}},
    {"TC-TRK",
     {"", "", "TURKIYE GOVT", "TURKIYE", 0xf6f7f8, 0xe3e6e9, -0.5f, 0, 0xc8102e, 0xf6f7f8, 0x000000, RING, 0,
      0xf6f7f8, 0xc8102e, 0xc8102e, 0xc8102e, 0}},
    {"4X-ISR",
     {"", "", "WING OF ZION", "ISRAEL", 0xf6f7f8, 0xe3e6e9, -0.5f, 0, 0xf6f7f8, 0x1d3f91, 0x000000, BAND, 0,
      0xf6f7f8, 0xf6f7f8, 0x1d3f91, 0x1d3f91, 0}},
    {"98-0001 98-0002 99-0003 99-0004 09-0015",
     {"", "", "USAF C-32", "U.S.A.", 0xf4f5f6, 0x8fc1dd, -0.25f, 0.12f, 0xf4f5f6, 0x23508c, 0x23508c, BAND, 0,
      0x8fc1dd, 0xf4f5f6, 0x1c2c44, 0x23508c, 0}},
    {"73-1676 73-1677 74-0787 75-0125",
     {"-", "", "NIGHTWATCH", "U.S.A.", 0xf4f5f6, 0xe3e6e9, -0.45f, 0, 0xf4f5f6, 0x1c2c44, 0x000000, SOLID, 0,
      0xf4f5f6, 0xf4f5f6, 0x1c2c44, 0x1c2c44, 0}},
    {"N915NN",
     {"", "", "TWA RETRO", "TRANS WORLD", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0xc8202f, 0xf6f7f8, 0x000000, SOLID,
      0, 0xf6f7f8, 0xf6f7f8, 0xc8202f, 0xc8202f, 0}},
    {"N742PS",
     {"", "", "PSA RETRO", "PSA", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0xf6f7f8, 0xe8452c, 0xe91e63, BARS, 0,
      0xf6f7f8, 0xf6f7f8, 0x17181a, 0xf26522, 0}},
    {"N744P N837EX",
     {"", "", "PIEDMONT RETRO", "PIEDMONT", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0x1f4e9c, 0xf6f7f8, 0x000000,
      SOLID, 0, 0xf6f7f8, 0xf6f7f8, 0x1f4e9c, 0x1f4e9c, 0}},
    {"N745VJ",
     {"", "", "ALLEGHENY RTRO", "ALLEGHENY", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0x1f4e9c, 0xc8202f, 0x000000,
      SWEEP, 0, 0xf6f7f8, 0xf6f7f8, 0x1f4e9c, 0xc8202f, 0}},
    {"N838AW",
     {"", "", "AMERICA WEST", "AMERICA WEST", 0xf6f7f8, 0xe3e6e9, -0.6f, 0, 0x00877f, 0xc8202f, 0xf6f7f8,
      SWEEP, 0, 0xf6f7f8, 0x00877f, 0x00877f, 0x000000, 0}},
    {"N916NN",
     {"", "", "RENO AIR RETRO", "RENO AIR", 0xf6f7f8, 0xe3e6e9, -0.6f, 0, 0x00877f, 0x5b2a86, 0xc8202f, FACET,
      0, 0xf6f7f8, 0x5b2a86, 0x5b2a86, 0x000000, 0}},
    {"N917NN",
     {"", "", "AIRCAL RETRO", "AIRCAL", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0xf2b21b, 0xf26522, 0xc8202f, FLAG3, 0,
      0xf6f7f8, 0xf6f7f8, 0xc8202f, 0xf26522, 0}},
    {"N951AA",
     {"", "", "AA ASTROJET", "AMERICAN", 0xc9ced3, 0xc9ced3, -0.05f, 0, 0xc9ced3, 0xc8202f, 0x000000, BAND, 0,
      0xc9ced3, 0xc9ced3, 0xc8202f, 0xc8202f, 0}},
    {"N804NN",
     {"", "", "AMERICAN 100", "AMERICAN", 0xc9ced3, 0xc9ced3, -0.05f, 0, 0xc9ced3, 0xf26522, 0x1c2b4d, BARS,
      0, 0xc9ced3, 0xc9ced3, 0x1c2b4d, 0xf26522, 0}},
    {"N578UW",
     {"", "", "US AIRWAYS RTR", "US AIRWAYS", 0x1c2b4d, 0xb9bec4, -0.35f, 0, 0x1c2b4d, 0xc8202f, 0x000000,
      SOLID, 0, 0x1c2b4d, 0x1c2b4d, 0xf6f7f8, 0xc8202f, 0}},
    {"D-ABYT D-AISZ",
     {"", "", "LUFTHANSA RTRO", "LUFTHANSA", 0xf6f7f8, 0xb9bec4, -0.1f, 0, 0x0c1c46, 0xf9ba00, 0x000000, DISC,
      0, 0xb9bec4, 0xf6f7f8, 0x0c1c46, 0x0c1c46, 0}},
    {"D-AING",
     {"", "", "LUFTHANSA 100", "^LUFTHANSA", 0x0c1c46, 0x0c1c46, -2, 0, 0x0c1c46, 0xf6f7f8, 0x000000, RING, 0,
      0x0c1c46, 0x0c1c46, 0xf6f7f8, 0x000000, 0}},
    {"VH-XZP VH-VXQ",
     {"", "", "RETRO ROO", "QANTAS", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0xe0001b, 0xf6f7f8, 0x000000, SOLID, 0,
      0xf6f7f8, 0xf6f7f8, 0x17181a, 0xe0001b, 0}},
    {"HL8041",
     {"", "", "BOUND FOR MORE", "^KOREAN", 0x14254f, 0x14254f, -2, 0, 0x14254f, 0x86bfe4, 0x000000, RING, 0,
      0x14254f, 0x14254f, 0xf6f7f8, 0x000000, 0}},
    {"VT-TNS",
     {"", "", "AIR INDIA 70S", "AIR-INDIA", 0xf6f7f8, 0xeef0f2, -0.05f, 0, 0xc8202f, 0xf6f7f8, 0x000000,
      SOLID, 0, 0xf6f7f8, 0xf6f7f8, 0xc8202f, 0xc8202f, 0}},
    {"N1A N2A N3A",
     {"-", "", "GOODYEAR BLIMP", "^GOODYEAR", 0x15357a, 0xc9ced3, -0.15f, 0.12f, 0x15357a, 0xf7d117, 0x000000,
      SOLID, 0, 0xc9ced3, 0x15357a, 0xf7d117, 0xf7d117, 0}},
    {"170000",
     {"-", "", "FAT ALBERT", "MARINES", 0xf6f7f8, 0x12266b, -0.2f, 0, 0x12266b, 0xf7c21a, 0x000000, BAND, 0,
      0x12266b, 0xf6f7f8, 0x12266b, 0xf7c21a, 0}},
    {"N76055 N794UA N14120 C-FITL C-GHLM HP-1823CMP",
     {"", "", "STAR ALLIANCE", "^STAR ALLIANCE", 0xf6f7f8, 0xf6f7f8, -.3f, 0, 0x15171a, 0xc9ced3, 0, SOLID, 0,
      0xf6f7f8, 0xf6f7f8, 0x15171a, 0x15171a, 0}},
    {"C-FPAW C-GTFF",
     {"", "", "PRATT WHITNEY", "PRATT WHITNEY CANADA", 0xf6f7f8, 0xf6f7f8, -.55f, 0, 0xf6f7f8, 0x1b4f9c, 0,
      DISC, 0, 0xf6f7f8, 0xf6f7f8, 0x1b4f9c, 0x4aa3df, 5}},
    {"N757HW",
     {"", "", "HONEYWELL", "^HONEYWELL", 0xf6f7f8, 0xf6f7f8, -.3f, 0, 0xf6f7f8, 0xdc202e, 0, BAND, 0,
      0xf6f7f8, 0xf6f7f8, 0xdc202e, 0xdc202e, 0}},
    {"N175DZ N3758Y N3761R N3765 N705TW N717TW N722TW N844MH F-GZNE F-GZNN PH-BVD PH-BXO HL7733 HL7783",
     {"", "", "SKYTEAM", "^SKYTEAM", 0xc3c8cf, 0xc3c8cf, -.3f, 0, 0x1b2a6b, 0xc3c8cf, 0, SOLID, 0, 0xc3c8cf,
      0xc3c8cf, 0x1b2a6b, 0, 0}}};

// Paint that goes with the kind of plane, whoever is flying it. rare: 2 famous, 1 worth a look
static const struct {
  const char *types;
  uint8_t rare;
  Livery l;
} KIND[] = {{"BLCF",
             2,
             {"-", "", "DREAMLIFTER", "DREAMLIFTER", 0xf6f7f8, 0x1d4ea0, -0.55f, 0.2f, 0x1d4ea0, 0x4aa3e0,
              0x7fc4ee, SWEEP, 2, 0xf6f7f8, 0x1d4ea0, 0x1d4ea0, 0x4aa3e0, 0}},
            {"A337 A3ST",
             2,
             {"-", "", "BELUGA", "BELUGA", 0xf6f7f8, 0x12305a, -0.6f, 0.15f, 0x12305a, 0x4aa3e0, 0x1f6fc4,
              FACET, 1, 0xf6f7f8, 0x12305a, 0x12305a, 0x000000, 0}},
            {"SGUP",
             2,
             {"-", "", "SUPER GUPPY", "NASA", 0xf6f7f8, 0xe3e6e9, -0.5f, 0, 0xf6f7f8, 0x0b3d91, 0x000000,
              BAND, 0, 0xf6f7f8, 0xf6f7f8, 0x0b3d91, 0x0b3d91, 0}},
            {"CL41",
             2,
             {"", "", "SNOWBIRDS", "", 0xf6f7f8, 0xd81e2c, -0.05f, 0.1f, 0xf6f7f8, 0xd81e2c, 0x1f4e9c, BARS,
              0, 0xf6f7f8, 0xd81e2c, 0x000000, 0x1f4e9c, 0}},
            {"CL2T CL2P",
             1,
             {"-", "", "WATER BOMBER", "", 0xf7c31a, 0xd81e2c, -0.5f, 0, 0xf7c31a, 0xd81e2c, 0x000000, BAND,
              0, 0xf7c31a, 0xd81e2c, 0x17181a, 0x17181a, 0}},
            {"B17",
             2,
             {"-", "", "FLYING FORT", "", 0x5a5d3c, 0x8a8f94, -0.3f, 0, 0x5a5d3c, 0x5a5d3c, 0x000000, SOLID,
              0, 0x5a5d3c, 0x5a5d3c, 0x000000, 0x000000, 0}},
            {"B29",
             2,
             {"-", "", "SUPERFORTRESS", "", 0xc9ced3, 0xc9ced3, -2, 0, 0xc9ced3, 0x17181a, 0x000000, BAND, 0,
              0xc9ced3, 0xc9ced3, 0x000000, 0x000000, 0}}};

// Display teams. Fighters mostly fly with their trackers off, so these are a bonus when one does show up.
static const Livery BLUES = {"",   "",       "BLUE ANGELS", "",       0x12266b, 0x12266b,
                             -.3f, 0,        0x12266b,      0xf7c21a, 0x000000, BAND,
                             0,    0x12266b, 0xf7c21a,      0xf7c21a, 0x000000, 0};
static const Livery TBIRDS = {"",    "",       "THUNDERBIRDS", "",       0xf6f7f8, 0xf6f7f8,
                              -0.5f, 0.1f,     0xc8202f,       0xf6f7f8, 0x1d3f91, FLAG3,
                              1,     0xf6f7f8, 0xc8202f,       0x000000, 0x1d3f91, 0};
static const Livery REDS = {"",   "",       "RED ARROWS", "",       0xd0202e, 0xd0202e,
                            -.3f, 0,        0xd0202e,     0xf6f7f8, 0x1d3f91, BARS,
                            0,    0xd0202e, 0xf6f7f8,     0x000000, 0xf6f7f8, 0};
static const Livery AIRSHIP = {"-",   "",       "AIRSHIP", "",       0xf6f7f8, 0xe3e6e9,
                               -0.2f, 0,        0xf6f7f8,  0x1d4f9c, 0x000000, BAND,
                               0,     0xe3e6e9, 0xf6f7f8,  0x1d4f9c, 0x000000, 0};

static int starts(const char *s, const char *p) {
  return !strncmp(s, p, strlen(p));
}

static const Livery *team(const PwFlight *f) {
  const char *t = f->type, *c = f->callsign;
  if ((!strcmp(t, "F18S") || !strcmp(t, "F18H")) && (starts(c, "BLUE") || starts(c, "ANGEL"))) {
    return &BLUES;
  }
  if (!strcmp(t, "F16") && starts(c, "TBIRD")) {
    return &TBIRDS;
  }
  if (!strcmp(t, "HAWK") && (starts(f->reg, "XX") || starts(c, "RED"))) {
    return &REDS; // the only Hawk T1s the RAF still flies
  }
  if (!strcmp(t, "SHIP")) {
    return &AIRSHIP;
  }
  return 0;
}

static const Livery NASA = {"",     "",       "NASA",   "NASA",   0xf6f7f8, 0xe3e6e9,
                            -0.55f, 0,        0xf6f7f8, 0x0b3d91, 0x000000, BAND,
                            0,      0xf6f7f8, 0xf6f7f8, 0x0b3d91, 0x0b3d91, 0};
static const Livery PRIV = {"",       "",       "PRIVATE", "", 0xf5f4ef, 0x4d5661, -.52f, .12f,     0xf5f4ef,
                            0x8c2f39, 0x4d5661, BARS,      0,  0xf5f4ef, 0x4d5661, 0,     0x8c2f39, 0};
static const Livery NICK = {"",       "", "SANTA CLAUS", "", 0xb3202a, 0xb3202a, -2, 0, 0xb3202a,
                            0xffffff, 0,  SOLID,         0,  0xb3202a, 0xb3202a, 0,  0, 0};

static int isnasa(const PwFlight *f) {
  return (!strncmp(f->callsign, "NASA", 4) && f->callsign[4] >= '0' && f->callsign[4] <= '9') ||
         among("N577NA N426NA N926NA N927NA N928NA N806NA N809NA N817NA", f->reg);
}

static Livery gen;
static char gname[15];
static Livery prv;

// oneworld planes keep their airline's paint and swap the name on the side
static int oneworld(const char *reg) {
  return among("N486AS N487AS N491AS N791AN N796AN N837NN N838NN N919NN G-YMMR G-EUYP G-EUYR G-EUYS OH-LWB "
               "JA732J VH-EBL A7-ALZ A7-ANE A7-BAF A7-BAG CN-RGB",
               reg);
}

static Livery owl;

static const Livery *livery(const PwFlight *f) {
  const char *cs = f->callsign, *reg = f->reg;
  if (isanta(f->type)) {
    return &NICK;
  }
  for (unsigned i = 0; i < sizeof FAME / sizeof *FAME; i++) {
    if (among(FAME[i].reg, reg)) {
      return &FAME[i].l;
    }
  }
  for (unsigned i = 0; i < sizeof KIND / sizeof *KIND; i++) {
    if (among(KIND[i].types, f->type)) {
      return &KIND[i].l;
    }
  }
  if (isnasa(f)) {
    return &NASA;
  }
  {
    const Livery *t = team(f);
    if (t) {
      return t;
    }
  }
  if ((!strncmp(reg, "C-GYN", 5) && !strcmp(f->type, "A139")) ||
      (!strncmp(reg, "C-GRX", 5) && !strcmp(f->type, "PC12"))) {
    cs = "ORN1"; // Ontario air ambulance
  }
  int al = 1;
  for (int i = 0; i < 3; i++) {
    if (cs[i] < 'A' || cs[i] > 'Z') {
      al = 0;
    }
  }
  if (al && cs[3] >= '0' && cs[3] <= '9') {
    const Livery *a = 0;
    for (unsigned i = 0; i < sizeof LV / sizeof *LV && !a; i++) {
      if (!strncmp(cs, LV[i].icao, 3)) {
        a = LV + i;
      }
    }
    for (unsigned i = 0; i < sizeof LV2 / sizeof *LV2 && !a; i++) {
      if (!strncmp(cs, LV2[i].icao, 3)) {
        a = LV2 + i;
      }
    }
    if (a && oneworld(reg)) {
      owl = *a;
      owl.title = "^ONEWORLD";
      return &owl;
    }
    if (a) {
      return a;
    }
  }
  uint32_t h = 7;
  for (const char *p = reg[0] ? reg : cs; *p; p++) {
    h = h * 31 + (uint8_t)*p;
  }
  if (!al || cs[3] < '0' || cs[3] > '9') {
    static const uint32_t K[] = {0x8c2f39, 0x1f4e8c, 0x17735b, 0x23303f, 0xc2701e, 0x5a3d86};
    prv = PRIV;
    h ^= h >> 9;
    prv.t2 = prv.cheat = K[h % 6];
    prv.t3 = prv.belly = mixc(K[(h / 6) % 6], 0x3a424c, .45f);
    return &prv;
  }
  static const uint32_t C[] = {0x1f4e8c, 0xb3262e, 0x17735b,
                               0x6a3d86, 0xd0701e, 0x23303f}; // unknown airline: stable colour from its code
  h = (uint32_t)(cs[0] * 7 + cs[1] * 31 + cs[2] * 131);
  gen = PRIV;
  gen.belly = 0xe2e6ea;
  gen.t1 = C[h % 6];
  gen.t2 = mixc(gen.t1, 0xffffff, .35f);
  gen.t3 = mixc(gen.t1, 0, .35f);
  gen.pat = h % 3 == 0 ? SWEEP : h % 3 == 1 ? FACET : SOLID;
  gen.wrap = 1;
  gen.wave = 0;
  gen.cheat = 0;
  gen.wl = gen.eng = gen.t1;
  gen.ink = gen.t1;
  gen.title = gname;
  snprintf(gname, sizeof gname, "%.3s", cs);
  gen.name = gname;
  gen.iata = "";
  return &gen;
}

int pw_rarity(const PwFlight *f) { // 3 Nomadic (or Santa), 2 famous, 1 rare visitor
  if (isanta(f->type)) {
    return 3;
  }
  if (!strncmp(f->callsign, "OMD", 3) && f->callsign[3] >= '0' && f->callsign[3] <= '9') {
    return 3;
  }
  for (unsigned i = 0; i < sizeof FAME / sizeof *FAME; i++) {
    if (among(FAME[i].reg, f->reg)) {
      return 2;
    }
  }
  for (unsigned i = 0; i < sizeof KIND / sizeof *KIND; i++) {
    if (among(KIND[i].types, f->type)) {
      return KIND[i].rare;
    }
  }
  if (isnasa(f)) {
    return 2;
  }
  if (oneworld(f->reg)) {
    return 1;
  }
  if (team(f)) {
    return team(f) == &AIRSHIP ? 1 : 2;
  }
  static const char *T[] = {"A388", "B748", "B744", "B742", "A124", "A343", "A346", "MD11", "C17",
                            "C130", "C30J", "C295", "K35R", "LANC", "H47",  "DHC2", "DC3",  "P3",
                            "C5M",  "B52",  "E3TF", "E6",   "U2",   "WB57", "CONI", "CAT",  "A400"};
  for (unsigned i = 0; i < sizeof T / sizeof *T; i++) {
    if (!strcmp(f->type, T[i])) {
      return 1;
    }
  }
  const char *c = f->callsign; // the digit matters: C-FCSW sends its tail as CFCSW, and that's not CANFORCE
  return (!strncmp(c, "CFC", 3) || !strncmp(c, "RCH", 3)) && c[3] >= '0' && c[3] <= '9';
}

/* ---------- aircraft shapes, real dimensions in metres ---------- */

/* ---------- mesh ---------- */
enum { FUS, FIN, WNG, ENG, DARK, PRP, LIP, FUSB, RED, DEER, SNOW, GOLD, HORN, FACE, SACK, PINE };

typedef struct {
  float x, y, z, nx, ny, nz, u, v;
} Vtx;

#define MV 1120
#define MT 1720
static Vtx *V;
static uint16_t TR[MT][3];
static uint8_t TP[MT];
static int nv, nt, fusV;
static const Shape *S;
static const Livery *L;
static float tipx, tipy, tipz, topy, PX[2], PY[2], PZ[2], propr, rotr, rotx, roty;
static int np;

static int vt(float x, float y, float z, float nx, float ny, float nz, float u, float v) {
  if (nv >= MV) {
    return 0;
  }
  float l = sqrtf(nx * nx + ny * ny + nz * nz);
  if (l < 1e-6f) {
    l = 1;
  }
  V[nv] = (Vtx){x, y, z, nx / l, ny / l, nz / l, u, v};
  return nv++;
}

static void tri(int a, int b, int c, int p) {
  if (nt < MT) {
    TR[nt][0] = a;
    TR[nt][1] = b;
    TR[nt][2] = c;
    TP[nt++] = p;
  }
}

typedef float V3[3];

static void quad(V3 a, V3 b, V3 c, V3 d, float sgn, int p,
                 const float *uv) { // flat face, normal pointed by sgn on y (or z for the fin)
  float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], wx = d[0] - a[0], wy = d[1] - a[1],
        wz = d[2] - a[2];
  float nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx;
  float k = (fabsf(ny) > fabsf(nz) ? ny : nz) * sgn < 0 ? -1 : 1;
  float *q[4] = {a, b, c, d};
  int i[4];
  for (int j = 0; j < 4; j++) {
    i[j] = vt(q[j][0], q[j][1], q[j][2], nx * k, ny * k, nz * k, uv ? uv[j * 2] : 0, uv ? uv[j * 2 + 1] : 0);
  }
  tri(i[0], i[1], i[2], p);
  tri(i[0], i[2], i[3], p);
}

// lifting surface between two chords (x lead, y, z, chord), axis 0 = wing, 1 = fin
static void panel(float x0, float y0, float z0, float c0, float x1, float y1, float z1, float c1, float th,
                  int fin, int part, float v0, float v1) {
  for (int s = -1; s <= 1; s += 2) {
    V3 q[2][3];
    float X[2] = {x0, x1}, Y[2] = {y0, y1}, Z[2] = {z0, z1}, C[2] = {c0, c1};
    for (int e = 0; e < 2; e++) {
      for (int k = 0; k < 3; k++) {
        float f = k == 0 ? 0 : k == 1 ? .35f : 1, t = k == 1 ? th * C[e] * s : 0;
        q[e][k][0] = X[e] + C[e] * f;
        q[e][k][1] = Y[e] + (fin ? 0 : t);
        q[e][k][2] = Z[e] + (fin ? t : 0);
      }
    }
    for (int k = 0; k < 2; k++) {
      float a = k ? .35f : 0, b = k ? 1 : .35f;
      float uv[8] = {a, v0, b, v0, b, v1, a, v1};
      quad(q[0][k], q[0][k + 1], q[1][k + 1], q[1][k], s, part, uv);
    }
  }
}

static void prof(float t, float *top, float *bot,
                 float *wid) { // fuselage outline at t = 0 nose .. 1 tail, half sizes
  float H = S->h / 2, W = S->w / 2, nl = clampf(S->h * 1.35f / S->len, .05f, .16f), r = 1, yc = 0;
  if (t < nl) {
    float k = 1 - t / nl;
    r = powf(1 - powf(k, 2.1f), .62f);
    yc = -.30f * H * (1 - r);
  }
  float ts = .66f;
  if (t > ts) {
    float k = (t - ts) / (1 - ts);
    r = 1 - .93f * powf(k, 1.55f);
    yc = .72f * H * (1 - r);
  }
  if (S->mount == HELI) {
    float k = smooth(.40f, .60f, t);
    if (t > nl) {
      r = mixf(1, .17f, k) * (1 - .35f * smooth(.6f, 1, t));
      yc = H * .45f * k;
    }
  }
  if (S->mount == FIGHTER) {
    r = 1;
    yc = 0; // needle nose, blunt tailpipe, bubble canopy
    if (t < .30f) {
      float k = 1 - t / .30f;
      r = .05f + .95f * (1 - powf(k, 1.5f));
      yc = -.25f * H * (1 - r);
    } else if (t > .78f) {
      r = 1 - .32f * (t - .78f) / .22f;
    }
    *top = yc + H * r + H * .60f * smooth(.19f, .29f, t) * (1 - smooth(.36f, .54f, t));
    *bot = yc - H * r;
    *wid = W * r;
    return;
  }
  if (S->mount == BLIMP) {
    r = sqrtf(clampf(4 * t * (1 - t), 0, 1));
    yc = 0;
  } // a blimp is just a long egg
  *top = yc + H * r;
  *bot = yc - H * r;
  *wid = W * r;
  if (S->decks == 4) {
    *top += H * (S->mount == HELI ? .26f * smooth(.20f, .34f, t) * (1 - smooth(.46f, .58f, t))
                                  : .31f * smooth(.17f, .29f, t) * (1 - smooth(.44f, .66f, t)));
  }
  if (S->decks == 3) {
    *top += H * .30f * smooth(.02f, .09f, t) * (1 - smooth(.36f, .50f, t));
  }
}

static void tube(float x0, float x1, float y, float z, float r, int part) {
  int N = 12;
  static const float pr[5][2] = {{0, .86f}, {.12f, 1}, {.5f, 1}, {.8f, .82f}, {1, .58f}};
  int base = nv;
  for (int i = 0; i < 5; i++) {
    for (int a = 0; a < N; a++) {
      float A = a * 2 * PI / N;
      vt(x0 + (x1 - x0) * pr[i][0], y + cosf(A) * r * pr[i][1], z + sinf(A) * r * pr[i][1], 0, cosf(A),
         sinf(A), pr[i][0], cosf(A));
    }
  }
  for (int i = 0; i < 4; i++) {
    for (int a = 0; a < N; a++) {
      int b = (a + 1) % N, p = base + i * N;
      int pp = i == 0 ? LIP : part;
      tri(p + a, p + b, p + N + b, pp);
      tri(p + a, p + N + b, p + N + a, pp);
    }
  }
  for (int e = 0; e < 2; e++) {
    float X = e ? x1 : x0 + (x1 - x0) * .04f;
    int c = vt(X, y, z, 0, 0, 1, 0, 0), k = nv;
    for (int a = 0; a < N; a++) {
      float A = a * 2 * PI / N, q = r * (e ? .58f : .84f);
      vt(X, y + cosf(A) * q, z + sinf(A) * q, 0, 0, 1, 0, 0);
    }
    for (int a = 0; a < N; a++) {
      tri(c, k + a, k + (a + 1) % N, DARK);
    }
  }
}

// a round bar from a to b, thicker or thinner at each end. swing moves the far end back and forth, for legs
static void limb(float ax, float ay, float az, float bx, float by, float bz, float r0, float r1, int n,
                 int part, float swing, float beat) {
  float dx = bx - ax, dy = by - ay, dz = bz - az, l = sqrtf(dx * dx + dy * dy + dz * dz);
  if (l < 1e-4f) {
    return;
  }
  dx /= l;
  dy /= l;
  dz /= l;
  float ux = fabsf(dy) < .9f ? 0 : 1, uy = fabsf(dy) < .9f ? 1 : 0, k = ux * dx + uy * dy;
  ux -= k * dx;
  uy -= k * dy;
  float uz = -k * dz;
  k = sqrtf(ux * ux + uy * uy + uz * uz);
  ux /= k;
  uy /= k;
  uz /= k;
  float wx = dy * uz - dz * uy, wy = dz * ux - dx * uz, wz = dx * uy - dy * ux;
  int b = nv;
  if (nv + n * 2 > MV) {
    return;
  }
  for (int e = 0; e < 2; e++) {
    for (int i = 0; i < n; i++) {
      float A = i * 2 * PI / n + .4f, c = cosf(A), s = sinf(A), r = e ? r1 : r0, nx = ux * c + wx * s,
            ny = uy * c + wy * s, nz = uz * c + wz * s;
      vt((e ? bx : ax) + nx * r, (e ? by : ay) + ny * r, (e ? bz : az) + nz * r, nx, ny, nz, e ? swing : 0,
         beat);
    }
  }
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    tri(b + i, b + j, b + n + j, part);
    tri(b + i, b + n + j, b + n + i, part);
  }
}

static void deer(float x, float z, int lead, float beat) {
  const float B = 1.02f;
  limb(x + .62f, B + .10f, z, x + 1.02f, B + .06f, z, .13f, .21f, 6, DEER, 0, beat);
  limb(x + 1.02f, B + .06f, z, x + 1.55f, B + .05f, z, .21f, .17f, 6, DEER, 0, beat); // chest and belly
  limb(x + .74f, B + .10f, z, x + .38f, B + .58f, z, .155f, .085f, 4, DEER, 0, beat);
  limb(x + .44f, B + .63f, z, x + .02f, B + .47f, z, .10f, .05f, 4, DEER, 0, beat); // neck and head
  for (int q = -1; q <= 1; q += 2) {
    limb(x + .72f, B - .02f, z + q * .09f, x + .44f, B - .56f, z + q * .09f, .08f, .03f, 3, DEER, q * .20f,
         beat);
    limb(x + 1.48f, B, z + q * .09f, x + 1.78f, B - .54f, z + q * .09f, .095f, .03f, 3, DEER, -q * .20f,
         beat);
    limb(x + .42f, B + .70f, z + q * .04f, x + .56f, B + 1.12f, z + q * .24f, .028f, .02f, 3, HORN, 0, beat);
    V3 a = {x + .47f, B + .86f, z + q * .12f}, b = {x + .24f, B + 1.10f, z + q * .20f},
       c = {x + .51f, B + .95f, z + q * .16f}, d = {x + .50f, B + .92f, z + q * .15f};
    quad(a, b, c, d, 1, HORN, 0);
  }
  V3 a = {x + 1.52f, B + .18f, z - .05f}, b = {x + 1.70f, B + .20f, z}, c = {x + 1.52f, B + .06f, z + .05f},
     d = {x + 1.50f, B + .10f, z};
  quad(a, b, c, d, 1, SNOW, 0);
  if (lead) {
    limb(x + .03f, B + .48f, z, x - .05f, B + .46f, z, .06f, .05f, 4, RED, 0, beat);
  }
}

static void box(float x, float y, float z, float r, int part) {
  float c[8][3];
  for (int i = 0; i < 8; i++) {
    c[i][0] = x + (i & 1 ? r : -r);
    c[i][1] = y + (i & 2 ? r : -r);
    c[i][2] = z + (i & 4 ? r : -r);
  }
  quad(c[2], c[3], c[7], c[6], 1, part, 0);
  quad(c[0], c[1], c[3], c[2], -1, part, 0);
  quad(c[4], c[5], c[7], c[6], 1, part, 0);
  int k = nv;
  for (int i = 0; i < 4; i++) {
    vt(c[(int[]){0, 2, 6, 4}[i]][0], c[(int[]){0, 2, 6, 4}[i]][1], c[(int[]){0, 2, 6, 4}[i]][2], -1, 0, 0, 0,
       0);
  }
  if (nv == k + 4) {
    tri(k, k + 1, k + 2, part);
    tri(k, k + 2, k + 3, part);
  }
}

static float NOSEX, NOSEY;

static void sleigh(void) {
  nv = nt = fusV = np = 0;
  rotr = 0;
  const float X = 9.55f;
  NOSEX = -.03f;
  NOSEY = 1.49f;
  deer(0, 0, 1, 0);
  for (int r = 1; r < 5; r++) {
    for (int q = -1; q <= 1; q += 2) {
      deer(r * 1.78f, q * .42f, 0, r * 1.9f + (q > 0 ? .9f : 0));
    }
  }
  static const float TOP[6][2] = {{-.12f, 1.22f}, {.22f, .98f},   {.95f, .92f},
                                  {1.75f, 1.12f}, {2.45f, 1.52f}, {2.85f, 1.72f}},
                     BOT[6][2] = {{.10f, .72f},  {.38f, .46f},  {.95f, .40f},
                                  {1.75f, .40f}, {2.40f, .46f}, {2.72f, .70f}};
  for (int q = -1; q <= 1; q += 2) {
    float z = q * .50f;
    for (int i = 0; i < 5; i++) {
      V3 a = {X + TOP[i][0], TOP[i][1], z}, b = {X + TOP[i + 1][0], TOP[i + 1][1], z},
         c = {X + BOT[i + 1][0], BOT[i + 1][1], z * .86f}, d = {X + BOT[i][0], BOT[i][1], z * .86f};
      quad(a, b, c, d, q, RED, 0);
      if (i != 1 && i != 2) {
        limb(a[0], a[1], z, b[0], b[1], z, .035f, .035f, 3, GOLD, 0, 0);
      }
    }
    limb(X + TOP[1][0], TOP[1][1], z, X + TOP[3][0], TOP[3][1] - .04f, z, .035f, .035f, 3, GOLD, 0, 0);
    static const float RUN[4][2] = {{2.95f, .05f}, {.30f, .05f}, {-.28f, .20f}, {-.42f, .58f}};
    for (int i = 0; i < 3; i++) {
      limb(X + RUN[i][0], RUN[i][1], z, X + RUN[i + 1][0], RUN[i + 1][1], z, .04f, .04f, 3, GOLD, 0, 0);
    }
    limb(X + .75f, .42f, z * .86f, X + .75f, .05f, z, .03f, .03f, 3, GOLD, 0, 0);
    limb(X + 2.1f, .42f, z * .86f, X + 2.1f, .05f, z, .03f, .03f, 3, GOLD, 0, 0);
    limb(X + 1.12f, 1.42f, q * .22f, X + .62f, 1.28f, q * .24f, .12f, .08f, 4, RED, 0, 0);
    limb(X + .55f, 1.27f, q * .24f, 1.0f, 1.12f, q * .16f, .014f, .014f, 3, HORN, 0, 0);
  } // sleeves and reins
  {
    V3 a = {X + TOP[5][0], TOP[5][1], -.5f}, b = {X + TOP[5][0], TOP[5][1], .5f},
       c = {X + BOT[5][0], BOT[5][1], .43f}, d = {X + BOT[5][0], BOT[5][1], -.43f};
    quad(a, b, c, d, 1, RED, 0);
  }
  {
    V3 a = {X + TOP[0][0], TOP[0][1], -.5f}, b = {X + TOP[0][0], TOP[0][1], .5f},
       c = {X + BOT[0][0], BOT[0][1], .43f}, d = {X + BOT[0][0], BOT[0][1], -.43f};
    quad(a, b, c, d, 1, RED, 0);
  }
  limb(X + 1.25f, .80f, 0, X + 1.18f, 1.25f, 0, .36f, .36f, 7, RED, 0, 0);
  limb(X + 1.18f, 1.25f, 0, X + 1.12f, 1.68f, 0, .36f, .20f, 7, RED, 0, 0);
  limb(X + 1.12f, 1.66f, 0, X + 1.09f, 1.98f, 0, .17f, .16f, 6, FACE, 0, 0); // the man himself
  limb(X + .98f, 1.80f, 0, X + .94f, 1.45f, 0, .17f, .06f, 5, SNOW, 0, 0);
  limb(X + 1.09f, 1.95f, 0, X + 1.12f, 2.04f, 0, .20f, .20f, 6, SNOW, 0, 0);
  limb(X + 1.12f, 2.02f, 0, X + 1.38f, 2.38f, 0, .17f, .04f, 6, RED, 0, 0);
  limb(X + 1.36f, 2.36f, 0, X + 1.46f, 2.40f, 0, .075f, .05f, 4, SNOW, 0, 0);
  limb(X + 2.12f, .70f, 0, X + 2.10f, 1.45f, 0, .42f, .46f, 7, SACK, 0, 0);
  limb(X + 2.10f, 1.45f, 0, X + 2.12f, 1.92f, 0, .46f, .20f, 7, SACK, 0, 0);
  box(X + 2.02f, 2.0f, -.12f, .15f, PINE);
  box(X + 2.30f, 1.95f, .12f, .12f, GOLD);
  tipx = tipy = tipz = topy = 0;
}

static void build(void) {
  if (S->mount == SLEIGH) {
    sleigh();
    return;
  }
  nv = nt = 0;
  float LN = S->len, H = S->h / 2, hs = S->span / 2;
  const int NS = 26, NA = 20;
  for (int i = 0; i <= NS; i++) {
    float t = (float)i / NS;
    t = t < .5f ? 2 * t * t * .72f + t * .28f : t; // tighter rings at the nose
    float a, b, w, a2, b2, w2;
    prof(t, &a, &b, &w);
    prof(t + .01f > 1 ? 1 : t + .01f, &a2, &b2, &w2);
    float dr = ((a2 - b2) - (a - b)) / 2 / (.01f * LN);
    for (int k = 0; k < NA; k++) {
      float A = k * 2 * PI / NA, c = cosf(A), s = sinf(A), m = (a + b) / 2, h = (a - b) / 2;
      vt(t * LN, m + c * h, s * w, -dr, c, s, t, (m + c * h) / H);
    }
  }
  for (int i = 0; i < NS; i++) {
    for (int k = 0; k < NA; k++) {
      int b = (k + 1) % NA, p = i * NA;
      int q = k < NA / 2 ? FUS : FUSB;
      tri(p + k, p + b, p + NA + b, q);
      tri(p + k, p + NA + b, p + NA + k, q);
    }
  }
  fusV = nv;
  int m = S->mount, war = m == WARBIRD, lowp = m == LOWP, str = m == PROP || lowp || war,
      hi = m == PROP || m == HIJET, one = str && !S->n;
  np = 0;
  tipz = hs;
  rotr = 0;
  if (m == HELI) { // tail boom, fin, stabiliser; the rotors are drawn live
    panel(.90f * LN, H * .25f, 0, .085f * LN, .985f * LN, H * 1.45f, 0, .05f * LN, .06f, 1, FIN, 0, 1);
    for (int s = -1; s <= 1; s += 2) {
      panel(.80f * LN, H * .42f, 0, .06f * LN, .81f * LN, H * .42f, s * .10f * LN, .05f * LN, .06f, 0, WNG, 4,
            5);
    }
    panel(.34f * LN, H * 1.1f, 0, .05f * LN, .345f * LN, H * 1.62f, 0, .035f * LN, .5f, 1, DARK, 0, 0);
    rotr = hs;
    rotx = .36f * LN;
    roty = H * 1.62f;
    topy = H * 1.4f;
    tipx = .83f * LN;
    tipy = H * .42f;
    tipz = .10f * LN;
    return;
  }
  if (m == FIGHTER) {
    int gl = S->span > S->len, big = S->n == 4; // gl: long straight wings (U-2, WB-57)
    float W = S->w / 2,
          rc = (big  ? .27f
                : gl ? .17f
                     : .33f) *
               LN,
          wx = (gl ? .43f : .40f) * LN, tc = (gl ? .045f : .06f) * LN, tx = wx + hs * S->sweep, y = -H * .12f,
          fh = S->h * (gl ? 1.9f : 1.35f), ts = gl ? hs * .24f : hs * .58f;
    for (int s = -1; s <= 1; s += 2) {
      panel(wx, y, s * W * .5f, rc, tx, y, s * hs, tc, .035f, 0, WNG, 0, 1); // wing
      if (!gl) {
        panel(wx - .17f * LN, y, s * W * .45f, .19f * LN, wx, y, s * W * 1.7f, .03f * LN, .03f, 0, WNG, 0,
              .2f); // strake ahead of it
      }
      if (gl && !big) {
        tube(wx - .04f * LN, wx + .15f * LN, y, s * hs * .40f, H * .42f, ENG); // the ER-2's wing pods
      }
      if (big) {
        tube(wx - .07f * LN, wx + .25f * LN, y, s * hs * .24f, H * .95f,
             ENG); // the WB-57's engines sit in the wing
      }
      panel(.83f * LN, y, s * W * .5f, .14f * LN, .83f * LN + ts * .75f, y, s * ts, .05f * LN, .035f, 0, WNG,
            4, 5); // tailplane
      if (S->ttail) {
        panel(.70f * LN, H * .7f, s * W * .6f, .16f * LN, .79f * LN, H * .7f + fh, s * (W * .6f + fh * .36f),
              .07f * LN, .05f, 1, FIN, 0, 1); // twin canted fins
      }
      if (S->n == 2) {
        tube(.34f * LN, .50f * LN, -H * .30f, s * W * .98f, H * .42f, ENG);
      }
    } // side intakes
    if (!S->ttail) {
      panel(.69f * LN, H * .8f, 0, .18f * LN, .81f * LN, H * .8f + fh, 0, .06f * LN, .05f, 1, FIN, 0, 1);
    }
    if (S->n == 1) {
      tube(.27f * LN, .44f * LN, -H * 1.0f, 0, H * .40f, ENG); // chin intake
    }
    topy = H * 1.5f;
    tipx = tx + tc * .5f;
    tipy = y;
    return;
  }
  if (m == BLIMP) {
    float W = S->w / 2; // four tail fins, a gondola and two little engines
    for (int s = -1; s <= 1; s += 2) {
      panel(.78f * LN, s * H * .50f, 0, .14f * LN, .90f * LN, s * H * 1.12f, 0, .07f * LN, .06f, 1, FIN, 0,
            1);
      panel(.78f * LN, 0, s * W * .50f, .14f * LN, .90f * LN, 0, s * W * 1.12f, .07f * LN, .06f, 0, WNG, 4,
            5);
      tube(.44f * LN, .49f * LN, -H * .55f, s * W * .86f, H * .07f, ENG);
    }
    tube(.33f * LN, .45f * LN, -H * 1.0f, 0, H * .13f, DARK);
    topy = H;
    tipx = .5f * LN;
    tipy = 0;
    tipz = W;
    return;
  }
  float rc = war         ? .225f * LN
             : one       ? S->span * .125f
             : lowp      ? S->span * .135f
             : m == PROP ? (S->n == 4 ? .16f : .115f) * LN
             : m == REAR ? .20f * LN
                         : .215f * LN;
  float wx = (war ? .27f : m == PROP ? .40f : lowp ? .35f : m == REAR ? .46f : .345f) * LN;
  if (one) {
    wx = (m == PROP ? .27f : .31f) * LN;
  }
  float cab = S->decks == 4 && m == PROP ? H * 1.26f : H * .92f,
        wy = war    ? -H * .25f
             : hi   ? cab
             : lowp ? -H * .66f
                    : -H * .55f,
        dih = war          ? .07f
              : m == HIJET ? -.05f
              : hi         ? .03f
                           : .10f;
  float kz = hs * .36f, kc = str ? rc : rc * .60f, tc = str ? rc * .55f : rc * .22f;
  topy = H;
  tipx = wx + hs * S->sweep + tc * .5f;
  tipy = wy + hs * dih;
  if (one) {
    np = 1;
    PX[0] = -.02f * LN;
    PY[0] = -.12f * H;
    PZ[0] = 0;
    propr = S->er * 3.15f;
  }
  for (int s = -1; s <= 1; s += 2) {
    float kx = wx + kz * S->sweep, ky = wy + kz * dih, tx = wx + hs * S->sweep;
    panel(wx, wy, 0, rc, kx, ky, s * kz, kc, .055f, 0, WNG, 0, .36f);
    panel(kx, ky, s * kz, kc, tx, tipy, s * hs, tc, .05f, 0, WNG, .36f, 1);
    if (one && m == PROP) {
      panel(wx + rc * .25f, -H * .7f, s * S->w * .45f, rc * .10f, wx + rc * .3f, wy + hs * .5f * dih,
            s * hs * .5f, rc * .10f, .4f, 0, WNG, .5f, .6f); // strut
    }
    if (S->let == 2 && s > 0) {
      float er = S->er * .78f, ex = (S->decks == 3 ? .21f : .19f) * LN,
            ez = S->decks == 3 ? S->w * .30f + er * 1.05f : S->w / 2 + er * 2.3f,
            ey = S->decks == 3 ? H * 1.02f : H * .30f; // the engine being tested, on a stub by the front door
      if (S->n < 4) {
        panel(ex, ey, S->w * .40f, er * 3.2f, ex + er * .3f, ey, ez, er * 2.4f, .06f, 0, WNG, 0,
              .2f); // a four-engine plane has no points to spare for the stub
      }
      tube(ex - er * 1.2f, ex + er * 2.2f, ey, ez, er, ENG);
    }
    if (S->let == 1) {
      float lh = S->span * .055f;
      panel(tx, tipy, s * hs, tc, tx + lh * .9f, tipy + lh, s * (hs + lh * .25f), tc * .45f, .05f, 1, WNG, 2,
            3);
    }
    float ts = S->span * (S->ttail ? .15f : .165f), fh = S->ttail ? S->h * 1.35f : S->h * 1.45f,
          ry = S->ttail ? H + fh * .96f : H * .42f, rx = S->ttail ? .915f * LN : .865f * LN;
    if (str) {
      ts *= 1.1f;
    }
    panel(rx, ry, 0, .085f * LN, rx + ts * (str ? .15f : .6f), ry + ts * (S->ttail ? 0 : .1f), s * ts,
          .04f * LN, .05f, 0, WNG, 4, 5);
    for (int e = 0; e < S->n / 2; e++) {
      float er = S->er;
      if (m == REAR) {
        tube(.70f * LN, .84f * LN, H * .35f, s * (S->w / 2 + er * 1.15f), er, ENG);
        continue;
      }
      float ez = S->n == 4 ? hs * (war   ? (e ? .46f : .24f)
                                   : str ? (e ? .55f : .28f)
                                         : (e ? .64f : .36f))
                           : hs * (str ? .29f : .33f),
            lx = wx + ez * S->sweep, ly = wy + ez * dih;
      if (str) {
        float ey = ly + (war    ? -er * .1f
                         : lowp ? er * .25f
                                : -er * .35f),
              x0 = lx - (war    ? .085f
                         : lowp ? .10f
                                : .075f) *
                            LN;
        tube(x0, lx + rc * (m == PROP ? 1.25f : .8f), ey, s * ez, er * (m == PROP ? 1.05f : 1), ENG);
        if (s > 0) {
          PX[np] = x0 - .004f * LN;
          PY[np] = ey;
          PZ[np] = ez;
          np++;
          propr = er * 3.15f;
        }
      } else {
        float el = er * 3.3f, ey = ly - er * 1.15f;
        tube(lx - el * .72f, lx + el * .28f, ey, s * ez, er, ENG);
        V3 a = {lx - el * .35f, ey + er * .8f, s * ez}, b = {lx + el * .5f, ey + er * .6f, s * ez},
           c = {lx + el * .7f, ly, s * ez}, d = {lx + el * .0f, ly + .1f, s * ez};
        quad(a, b, c, d, s, WNG, 0);
      }
    }
  }
  if (S->n == 3) {
    if (m == REAR) {
      tube(.755f * LN, .965f * LN, H * 1.02f + S->er * .7f, 0, S->er, ENG);
    } else {
      tube(.80f * LN, 1.01f * LN, H * 1.0f + S->er * 1.25f, 0, S->er, ENG);
    }
  }
  if (war) {
    float ts = S->span * .165f * 1.1f, x = .885f * LN;
    for (int q = -1; q <= 1; q += 2) {
      panel(x, -H * .35f, q * ts, .075f * LN, x + .012f * LN, H * 1.75f, q * ts, .06f * LN, .05f, 1, FIN, 0,
            1);
    }
  } else {
    float fh = S->ttail ? S->h * 1.35f : S->h * 1.45f, b = .155f * LN, x = .79f * LN,
          sw = S->ttail ? fh * .75f : fh * .95f;
    if (S->ttail) {
      b = .17f * LN;
      x = .775f * LN;
    }
    if (str) {
      sw *= .72f;
    }
    panel(x, H * .80f, 0, b * 1.12f, x + sw * .10f, H + fh * .10f, 0, b, .05f, 1, FIN, -.05f, .1f);
    panel(x + sw * .10f, H + fh * .10f, 0, b, x + sw, H + fh, 0, b * (S->ttail ? .62f : .40f), .05f, 1, FIN,
          .1f, 1);
  }
}

static int chi(char c) {
  static uint8_t T[128];
  if (!T['A']) {
    for (int i = 0; i < PW_NCH; i++) {
      T[(int)PW_CH[i]] = (uint8_t)i;
    }
  }
  if (c >= 'a' && c <= 'z') {
    c -= 32;
  }
  return c < 0 ? 0 : T[(int)c];
}

static float DIRN = 1;
static char REG[12];
// Name on the side. A leading ^ makes it billboard size, and a | switches to the second tail colour (FED|EX).
static const char *TTL;
static int TN, TSP;
static float TV0, TV1, TA0, TAD, THC;

static void titled(void) {
  const char *t = L->title;
  float k = 1;
  if (*t == '^') {
    t++;
    k = 1.5f;
  }
  TTL = t;
  TN = (int)strlen(t);
  const char *b = strchr(t, '|');
  TSP = b ? (int)(b - t) : 99;
  if (b) {
    TN--;
  }
  if (TN > 9 || S->decks > 1) {
    k = 1; // two decks of windows leave no room for a big one
  }
  TV0 = k > 1 ? .28f : .26f; // clear of the windows and the doors
  TV1 = k > 1 ? .94f : .81f;
  TA0 = asinf(TV0);
  TAD = asinf(TV1) - TA0;
  THC = .62f * k;
}

static int freight(void) {
  static const Livery *was;
  static int yes;
  if (L != was || L == &prv || L == &gen || L == &owl) {
    was = L;
    yes = L->mask == 3;
    static const char T[] = "FDX UPS CJT MAL GTI PAC CKS CLX NCA GEC ABX ATN DHK DAE SOO ADB RCH";
    if (L->icao[0] == '-' || (L->icao[0] && strstr(T, L->icao))) {
      yes = 1;
    }
  }
  return yes;
} // a - marks paint for a plane with no cabin windows

static uint32_t special(uint32_t c, float x, float y) { // x,y in metres on the skin
  if (L->mask == 2) {
    float n = sinf(x * .55f + 1.3f * sinf(y * .9f)) + sinf(x * .31f - y * 1.1f + 2) +
              .55f * sinf(x * 1.7f + y * 1.9f);
    return n > 1.05f ? 0xffffff : n > .75f ? mixc(c, 0xffffff, .55f) : c;
  }
  if (L->mask == 3) {
    float n = sinf(x * .75f + 1.6f * sinf(y * .8f)) + sinf(x * .42f + y * 1.3f + 1);
    return n > .25f ? L->t2 : c;
  }
  return c;
}

// Our own maple leaf, just the right half since the other side is the same. A plain leaf, not anybody's logo.
static const float LF[][2] = {{0, 1},        {.15f, .63f},  {.36f, .74f}, {.29f, .27f}, {.53f, .50f},
                              {.60f, .35f},  {.95f, .40f},  {.80f, .13f}, {.93f, .02f}, {.43f, -.34f},
                              {.50f, -.52f}, {.07f, -.43f}, {.06f, -1},   {0, -1}};

static int inleaf(float x, float y) {
  int in = 0;
  x = fabsf(x);
  if (x > .95f || y > 1 || y < -1) {
    return 0;
  }
  for (int i = 0, j = 13; i < 14; j = i++) {
    if ((LF[i][1] > y) != (LF[j][1] > y) &&
        x < (LF[j][0] - LF[i][0]) * (y - LF[i][1]) / (LF[j][1] - LF[i][1]) + LF[i][0]) {
      in = !in;
    }
  }
  return in;
}

static uint32_t leaf(float u,
                     float v) { // the fin leans back and narrows, so work in metres to keep the leaf upright
  float fh = S->ttail ? S->h * 1.35f : S->h * 1.45f, b = (S->ttail ? .17f : .155f) * S->len,
        sw = S->ttail ? fh * .75f : fh * .95f, tp = S->ttail ? .62f : .40f;
  if (S->mount == PROP || S->mount == LOWP) {
    sw *= .72f;
  }
  const float vc = .50f;
  float ch = b * (1 - (1 - tp) * (vc - .1f) / .9f), r = fminf(ch * .50f, fh * .37f);
  int n = 0;
  for (int k = 0; k < 16; k++) {
    float U1 = u + ((k & 3) - 1.5f) / (4 * 64), V1 = v + ((k >> 2) - 1.5f) / (4 * 61),
          c = b * (1 - (1 - tp) * (V1 - .1f) / .9f);
    n += inleaf((sw * (V1 - vc) + (U1 * c - .47f * ch)) / r, fh * (V1 - vc) / r);
  }
  return n ? mixc(L->t1, L->t2, n / 16.f) : L->t1;
}

static uint32_t paint_tail(float u, float v) {
  float d = v + u * .42f;
  switch (L->pat) {
  case SWEEP: {
    float e = v + .55f * (1 - u) * (1 - u) - .10f * u;
    return e > .98f ? L->t2 : e > .90f && L->t3 ? L->t3 : L->t1;
  }
  case FLAG3: {
    float e = d + .05f * sinf(u * 7);
    return e < .50f ? L->t1 : e < .86f ? L->t2 : L->t3;
  }
  case DISC:
  case RING:
  case CROSS: {
    float a = (u - .50f) * .105f * S->len, b = (v - .55f) * 1.4f * S->h, k = S->h * S->h * .105f,
          q = (a * a + b * b) / k;
    if (L->pat == CROSS) {
      a *= a / k;
      b *= b / k;
      return (a < .07f && b < .78f) || (b < .07f && a < .78f) ? L->t2 : L->t1;
    }
    return q < 1 && (L->pat == DISC || q > .70f) ? L->t2 : L->t1;
  }
  case LEAF:
    return leaf(u, v);
  case STRIPES: {
    int k = (int)((v + .05f) * 11);
    return k & 1 ? L->t3 : (k >> 1) & 1 ? L->t2 : L->t1;
  }
  case BARS: {
    float e = v * .9f + (1 - u) * .55f;
    return e < .42f   ? L->t2
           : e < .48f ? L->t1
           : e < .62f ? L->t2
           : e < .70f ? L->t1
           : e < .76f ? L->t3
                      : L->t1;
  }
  case RIBBON: {
    float e = v - .34f - .30f * u - .09f * sinf(u * 6);
    return e > .0f && e < .10f       ? L->t3
           : e >= .10f && e < .30f   ? L->t2
           : e >= .30f && e < .36f   ? L->t3
           : e < -.12f && e > -.20f  ? L->t3
           : e <= -.20f && e > -.30f ? L->t2
                                     : L->t1;
  }
  case FACET:
    return v > .30f + .62f * u ? (v > 1.02f - .25f * u ? L->t1 : L->t2) : v > .62f * u - .02f ? L->t3 : L->t1;
  case BAND:
    return v > .40f && v < .62f ? L->t2 : L->t1;
  }
  return L->t1;
}
#if PW_K > 1
#define GX(f) ((int)((1 + (f) * 14) * PW_K))
#define GY(f) ((int)((25.9f - (f) * 21) * PW_K))
#else
#define GX(f) (1 + (int)((f) * 14))
#define GY(f) (25 - (int)((f) * 21))
#endif
static uint32_t skin(int p, float u, float v, int *lit) {
  switch (p) {
  case FUS:
  case FUSB: {
    float len = S->len, nl = clampf(S->h * 1.35f / len, .05f, .16f), k = u / nl;
    float ln = L->line + L->wave * (smooth(.55f, .95f, u) * 1.6f -
                                    smooth(0, .22f, .22f - u) * .8f); // belly paint sweeps up toward the tail
    uint32_t c = v < ln ? L->belly : L->cheat && v < ln + .09f ? L->cheat : L->body;
    if (L->mask > 1 && L->mask < 5 && v >= ln) {
      c = special(c, u * len, v * S->h / 2);
    }
    if (L->mask == 5 && v > -.30f && v < .30f) {
      c = v < -.23f || v > .23f ? L->cheat : L->ink; // one fat stripe down the window line
    }
    if (L->wrap) {
      float e = u - (.845f - .085f * v - .055f * v * fabsf(v));
      if (e > 0) {
        c = L->t1;
      } else if (L->wrap == 2 && e > -.018f) {
        c = L->t2;
      }
    }
    if (L->mask == 4 && v > -.9f) {
      int k4 = (int)(u * len / 2.6f);
      if (k4 & 1) {
        c = L->t2;
      }
    }
    if (S->decks == 4) {
      int heli = S->mount == HELI; // big cabin glass instead of airliner windows
      if (S->mount == FIGHTER) {
        if (u > .205f && u < .50f && v > 1.04f && fabsf(u - .30f) > .006f) {
          return 0x1d2b38;
        }
      } else if (heli ? u > .015f && u < .30f && v > -.18f + u * .9f && v < .98f &&
                            fabsf(u - .165f - (v - .4f) * .03f) > .009f
                      : u > .180f && u < .46f && v > .46f + (u < .23f ? (.23f - u) * 4 : 0) && v < 1.19f &&
                            fabsf(u - .265f) > .007f && fabsf(u - .365f) > .007f) {
        return 0x1d2b38;
      }
      if (heli && u > .325f && u < .42f && v > .02f && v < .62f) {
        return 0x1d2b38;
      }
    } else {
      float wy = S->decks == 3   ? .74f
                 : S->decks == 2 ? .42f
                                 : .38f,
            lo = wy - .16f + (k - .2f) * .2f, hi = wy + .16f + (k - .2f) * .35f;
      if (k > .17f && k < .52f && v > lo && v < hi) {
        return fabsf(k - .27f) < .012f || fabsf(k - .38f) < .012f ? mixc(L->body, 0x30363d, .6f)
               : v > hi - .09f ? 0x4a5f74
                               : 0x15202b; // cockpit glass, with its frames and a bit of sky in it
      }
      if (L->mask == 1 && k > .10f && k < .64f && v > lo - .09f && v < hi + .08f) {
        return 0x17191c;
      }
      static const float DR[] = {0, .36f, .60f, .80f};
      for (int i = v <= -.22f || v >= .27f || L->mask == 3 ? 4 : len < 17 ? 3 : 0; i < 4; i++) {
        float x = (u - (i ? DR[i] : nl * 1.28f)) * len;
        if (fabsf(x) < .55f) {
          if (fabsf(x) > .33f || v > .20f || v < -.16f) {
            c = mixc(c, 0x30363d, .38f);
          }
          return c;
        }
      }
    }
    int n = S->decks == 4 ? 0 : TN;
    if (n && v > TV0 && v < TV1) {
      float hc = THC * S->h / 2, cw = hc * .60f / len, u0 = S->decks == 3 ? .43f : nl * 1.75f;
      if (n * cw > .42f) {
        cw = .42f / n; // name on the side
      }
      float q = (u - u0) / cw;
      if (q >= 0 && q < n) {
        if ((p == FUSB ? 1 : -1) * DIRN < 0) {
          q = n - q - 1e-3f;
        }
        int i = (int)q;
        if (i >= 0 && i < n) {
          int gx = GX(q - i), gy = GY((asinf(v) - TA0) / TAD);
          int a = gy >= 0 && gy < PW_SML_H
                      ? PW_SML[(chi(TTL[i + (i >= TSP)]) * PW_SML_H + gy) * PW_SML_W + gx]
                      : 0;
          if (a > 40) {
            return mixc(c, i >= TSP ? L->t2 : L->ink, a > 200 ? 1 : a / 200.f);
          }
        }
        if (S->decks > 1) {
          return c;
        }
      }
    }
    if (REG[0] && v > .20f && v < .56f) {
      int k2 = (int)strlen(REG);
      float hc = .36f * S->h / 2, cw = hc * .62f / len,
            q = (u - (.785f - k2 * cw)) / cw; // tail number near the back
      if (q >= 0 && q < k2) {
        if ((p == FUSB ? 1 : -1) * DIRN < 0) {
          q = k2 - q - 1e-3f;
        }
        int i = (int)q;
        if (i >= 0 && i < k2) {
          int gx = GX(q - i), gy = GY((asinf(v) - .201f) / .393f);
          if (gy >= 0 && gy < PW_SML_H && PW_SML[(chi(REG[i]) * PW_SML_H + gy) * PW_SML_W + gx] > 105) {
            return mixc(c, L->ink ? L->ink : 0x30363d, .85f);
          }
        }
      }
    }
    if (S->decks != 4 || len > 12) {
      float j = u * len / 5.2f;
      if (fabsf(j - floorf(j + .5f)) * 5.2f < .05f && u > nl * 2 && u < .86f) {
        c = mixc(c, 0x6b747e, .16f);
      }
      if (v > .60f && v < .93f) {
        c = mixc(c, 0xffffff, .20f * smooth(.60f, .74f, v) * (1 - smooth(.80f, .93f, v)));
      } else if (v < -.34f && u > .30f && u < .64f) {
        c = mixc(c, 0x10151c,
                 .30f * smooth(.30f, .37f, u) * (1 - smooth(.54f, .64f, u)) * smooth(.34f, .62f, -v));
      }
    }
    float m = u * len / (len > 50 ? 1.25f : 1.05f);
    m -= floorf(m);
    int row = (v > .03f && v < .17f) || (S->decks == 2 && v > .50f && v < .63f) ||
              (S->decks == 3 && v > .80f && v < .93f && u < .36f);
    if (row && m < .5f && u > nl * 1.5f && u < (len < 20 ? .64f : .80f) && S->decks != 4 && !freight()) {
      int w = (int)(u * len / (len > 50 ? 1.25f : 1.05f)) * 7 + (p == FUSB) * 3 + (v > .3f) * 5;
      if (w * 2654435761u >> 29 == 0) {
        return mixc(c, 0xb9c0c7, .7f); // somebody's pulled the shade down
      }
      *lit = 1;
      return m > .36f || m < .08f ? 0x3d4a58 : 0x1c2530;
    }
    return c;
  }
  case FIN: {
    uint32_t c = paint_tail(u, v);
    if (L->mask > 1) {
      c = special(c, u * 6 + v * 3, v * S->h);
    }
    if (fabsf(u - .70f) < .018f) {
      c = mixc(c, 0x808890, .35f);
    }
    if (u < .035f) {
      c = mixc(c, 0xd0d5da, .6f);
    }
    return c;
  }
  case WNG:
    if (v >= 4 && L->mask == 3) {
      return special(L->body, u * 3, v * 5);
    }
    if (v >= 4) {
      return u < .08f ? 0xdfe3e7 : fabsf(u - .68f) < .03f ? 0x9aa2ab : 0xd4d8dd;
    }
    if (v >= 2) {
      return L->wl;
    }
    if (L->mask == 3) {
      if (v >= 2) {
        return 0x17181a;
      }
      return special(L->body, u * 5, v * 14);
    }
    if (u < .07f) {
      return 0xf8fafc; // bare metal leading edge
    }
    if (u > .16f && u < .19f && v < .9f) {
      return 0xb6bdc5;
    }
    if (fabsf(u - .72f) < .012f || (u > .72f && (fabsf(v - .34f) < .008f || fabsf(v - .68f) < .008f))) {
      return 0x868e97;
    }
    return u > .72f ? 0xb4bac2 : 0xc2c8cf;
  case ENG:
    return u > .74f && L->mask != 3  ? 0x7d848c
           : fabsf(u - .42f) < .012f ? mixc(L->eng, 0x808890, .4f)
                                     : L->eng;
  case LIP:
    return 0xfafcfe;
  case PRP:
    return 0x2a2d31;
  case RED:
    return 0xc4202b;
  case DEER:
    return 0x8a5a34;
  case SNOW:
    return 0xf7f7f4;
  case GOLD:
    return 0xe2b13c;
  case HORN:
    return 0x4a3220;
  case FACE:
    return 0xe8b48c;
  case SACK:
    return 0x7a5a32;
  case PINE:
    return 0x1f7a43;
  default:
    return 0x1b1e22;
  }
}

/* ---------- paint is baked into textures once per plane, so each frame only looks colours up ---------- */
#define TFW (1024 * PW_TEXK)
#define TFH (128 * PW_TEXK)
#define TS (64 * PW_TEXK)
#define TFS (54 * PW_TEXK)

typedef struct {
  uint16_t fus[2][TFW * TFH], fin[TS * TS], wng[3][TS * TS], eng[TS];
} Tex;

_Static_assert(sizeof(Tex) * 2 <= PW_TEX_BYTES, "PW_TEX_BYTES too small");
static Tex *TX, *TB;
static int bakerow, bakeend;

static void serial(void (*fn)(int)) {
  fn(0);
  fn(1);
}

static void (*RUN)(void (*fn)(int)) = serial;

void pw_cores(void (*run)(void (*fn)(int))) {
  RUN = run ? run : serial;
}

// Work for both cores is dealt out a few rows at a time, so whichever is free takes the next lot and neither
// sits waiting.
static int DEAL;
#define TAKE(p, n) __atomic_fetch_add(p, n, __ATOMIC_RELAXED)
#define WINKEY 0x2187

static uint16_t texel(int p, float u, float v) {
  int lit = 0;
  uint32_t c;
  if (p == FIN && L->pat != LEAF &&
      L->pat != SOLID) { // four looks a dot, so stripes come out smooth. The leaf does its own
    const float d = .25f / TS;
    c = mixc(mixc(skin(p, u - d, v - d, &lit), skin(p, u + d, v - d, &lit), .5f),
             mixc(skin(p, u - d, v + d, &lit), skin(p, u + d, v + d, &lit), .5f), .5f);
  } else {
    c = skin(p, u, v, &lit);
  }
  uint16_t q = pack(c >> 16, c >> 8 & 255, c & 255);
  return lit ? WINKEY : q == WINKEY ? q ^ 1 : q;
}

#define BAKEROWS (TFH * 2 + TS * 4 + 1)

static void bake_rows(int core) {
  (void)core;
  for (int k; (k = TAKE(&bakerow, 1)) < bakeend;) {
    if (k < TFH * 2) {
      int side = k / TFH, y = k % TFH;
      for (int x = 0; x < TFW; x++) {
        TB->fus[side][y * TFW + x] =
            texel(side ? FUSB : FUS, (x + .5f) / TFW, (y + .5f) / (float)TFS - 1.02f);
      }
    } else if ((k -= TFH * 2) < TS) {
      for (int x = 0; x < TS; x++) {
        TB->fin[k * TS + x] = texel(FIN, (x + .5f) / TS, (k + .5f) / TS * 1.05f - .05f);
      }
    } else if ((k -= TS) < TS * 3) {
      for (int x = 0; x < TS; x++) {
        TB->wng[k / TS][(k % TS) * TS + x] = texel(WNG, (x + .5f) / TS, (k % TS + .5f) / TS + (k / TS) * 2);
      }
    } else {
      for (int x = 0; x < TS; x++) {
        TB->eng[x] = texel(ENG, (x + .5f) / TS, 0);
      }
    }
  }
}

static int freight(void);

static void bake(int rows) { // fills the spare texture set a few rows at a time
  titled();
  freight();
  bakeend = bakerow + rows < BAKEROWS ? bakerow + rows : BAKEROWS;
  RUN(bake_rows);
  bakerow = bakeend;
} // freight remembers its answer, so ask before the cores split up

/* ---------- raster at 2x, then averaged down for clean edges ---------- */
typedef struct {
  float x, y, z, s, u, v;
} Pt;

static Pt P[MV + 16];
static uint32_t LIT;

typedef struct {
  int x0, x1, y0, y1, lo, hi;
  uint16_t *sc;
  int16_t *sz;
} Band; // one strip of rows, lo to hi, with its own small buffers

static uint8_t *STR[2];
static int16_t TY[MT][2];

static void rast(const Pt *a, const Pt *b, const Pt *c, int part, Band *B) {
  float ar = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
  if (fabsf(ar) < .02f) {
    return;
  }
  float fy0 = fminf(a->y, fminf(b->y, c->y)), fy1 = fmaxf(a->y, fmaxf(b->y, c->y)),
        fx0 = fminf(a->x, fminf(b->x, c->x)), fx1 = fmaxf(a->x, fmaxf(b->x, c->x));
  if (fx1 < 0 || fx0 > PW_SSW) {
    return;
  }
  int y0 = (int)fmaxf(B->lo, fy0 + .5f), y1 = (int)fminf(B->hi, fy1 + .5f);
  if (y0 >= y1) {
    return;
  }
  const uint16_t *tx = 0;
  int sh = 0, mu = 0, mv = 0;
  float ku = 0, kv = 0, ov = 0;
  uint16_t solid = 0;
  switch (part) {
  case FUS:
  case FUSB:
    tx = TX->fus[part == FUSB];
    sh = PW_K > 1 ? 11 : 10;
    mu = TFW - 1;
    mv = TFH - 1;
    ku = TFW;
    kv = TFS;
    ov = 1.02f;
    break;
  case FIN:
    tx = TX->fin;
    sh = PW_K > 1 ? 7 : 6;
    mu = mv = TS - 1;
    ku = TS;
    kv = TS / 1.05f;
    ov = .05f;
    break;
  case WNG: {
    int t = (int)((a->v + b->v + c->v) * (1 / 6.f));
    if (t > 2) {
      t = 2;
    }
    tx = TX->wng[t];
    sh = PW_K > 1 ? 7 : 6;
    mu = mv = TS - 1;
    ku = kv = TS;
    ov = -2.f * t;
    break;
  }
  case ENG:
    tx = TX->eng;
    sh = PW_K > 1 ? 7 : 6;
    mu = TS - 1;
    ku = TS;
    break;
  default: {
    int l;
    uint32_t q = skin(part, 0, 0, &l);
    solid = pack(q >> 16, q >> 8 & 255, q & 255);
  }
  }
  const float K = 65536, k = 1 / ar;
  const Pt *T[3] = {a, b, c};
#define AT(p, i)                                                                                             \
  (i == 0   ? p->z                                                                                           \
   : i == 1 ? p->s * 256                                                                                     \
   : i == 2 ? clampf(p->u * ku, .5f, mu + .4f)                                                               \
            : clampf((p->v + ov) * kv, .5f, mv + .4f))
  float gx[4], gy[4], g0[4];
  for (int i = 0; i < 4; i++) {
    float A = AT(a, i), D = AT(b, i) - A, C = AT(c, i) - A;
    gx[i] = (D * (c->y - a->y) - C * (b->y - a->y)) * k;
    gy[i] = (C * (b->x - a->x) - D * (c->x - a->x)) * k;
    g0[i] = A;
  }
#define FX(f) ((uint32_t)(int32_t)clampf((f) * K, -2.1e9f, 2.1e9f))
  uint32_t dz = FX(gx[0]), ds = FX(gx[1]), du = FX(gx[2]), dv = FX(gx[3]);
  int nb = (int)(NIGHT * 15 - GOLDEN * 30), rb = (int)(GOLDEN * 24),
      dim = nb < 0 ? -nb : 0; // cool at night, warm when the sun's low
  uint16_t lit = NIGHT > .35f ? pack(0xff, 0xd9, 0x8c) : WINKEY;
  if (y0 < B->y0) {
    B->y0 = y0;
  }
  if (y1 > B->y1) {
    B->y1 = y1 - 1;
  }
  float ex[3], es[3], ea[3], eb[3];
  int ne = 0;
  for (int e = 0; e < 3; e++) {
    const Pt *p = T[e], *q = T[e == 2 ? 0 : e + 1];
    if (p->y == q->y) {
      continue;
    }
    if (p->y > q->y) {
      const Pt *w = p;
      p = q;
      q = w;
    }
    float m = (q->x - p->x) / (q->y - p->y);
    es[ne] = m;
    ex[ne] = p->x + (y0 + .5f - p->y) * m;
    ea[ne] = p->y;
    eb[ne++] = q->y;
  }
  for (int y = y0; y < y1; y++) {
    float py = y + .5f, xl = 1e9f, xr = -1e9f;
    for (int e = 0; e < ne; e++) {
      float x = ex[e];
      ex[e] = x + es[e];
      if (ea[e] > py || eb[e] <= py) {
        continue;
      }
      if (x < xl) {
        xl = x;
      }
      if (x > xr) {
        xr = x;
      }
    }
    if (xl > xr) {
      continue;
    }
    int x0 = (int)fmaxf(0, xl + .5f), x1 = (int)fminf(PW_SSW, xr + .5f);
    if (x0 >= x1) {
      continue;
    }
    if (x0 < B->x0) {
      B->x0 = x0;
    }
    if (x1 > B->x1) {
      B->x1 = x1 - 1;
    }
    float px = x0 + .5f - a->x, qy = py - a->y;
    uint32_t z = FX(g0[0] + gx[0] * px + gy[0] * qy), si = FX(g0[1] + gx[1] * px + gy[1] * qy),
             u = FX(g0[2] + gx[2] * px + gy[2] * qy), v = FX(g0[3] + gx[3] * px + gy[3] * qy);
    uint16_t *sc = B->sc + (y - B->lo) * PW_SSW + x0;
    int16_t *sz = B->sz + (y - B->lo) * PW_SSW + x0;
    for (int n = x1 - x0; n > 0; n--, sc++, sz++, z += dz, si += ds, u += du, v += dv) {
      int zi = (int32_t)z >> 16;
      if (zi <= *sz) {
        continue;
      }
      *sz = (int16_t)zi;
      uint32_t q = tx ? tx[((v >> 16 & mv) << sh) + (u >> 16 & mu)] : solid;
      if (q == WINKEY && lit != WINKEY) {
        *sc = lit;
        continue;
      }
      int s8 = (int32_t)si >> 16;
      if (s8 < dim) {
        s8 = dim;
      }
      uint32_t R = (q >> 11) * (s8 + rb) >> 8, G = (q >> 5 & 63) * s8 >> 8, L5 = (q & 31) * (s8 + nb) >> 8;
      *sc = (uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (L5 > 31 ? 31 : L5));
    }
  }
}

/* ---------- sky ---------- */
static uint16_t skyrow[PW_SKY][4];
static uint8_t (*CL)[64 * 160];
static float skyH = -9;
static const float SKT[] = {0, 5.2f, 6.6f, 8.2f, 16, 18, 19.6f, 21, 24};
static const uint32_t SKC[][3] = {
    {0x070d1e, 0x14213c, 0x2a3a58}, {0x0a1230, 0x27355f, 0x5a5f86}, {0x3c5f98, 0xe39a86, 0xffd7a4},
    {0x2f78c0, 0x86bfe6, 0xe4f1f6}, {0x2a70ba, 0x82bbe4, 0xe4eef2}, {0x39639f, 0xe0a37c, 0xffcf8f},
    {0x1c2a58, 0x8a4f74, 0xe98a5c}, {0x0a1126, 0x1a2747, 0x34405f}, {0x070d1e, 0x14213c, 0x2a3a58}};
static uint32_t CLOUD;
static const uint8_t BAY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static void mkroof(void);
static void mkground(const uint32_t *c);

static void mksky(void) {
  int i = 0;
  while (DAY >= SKT[i + 1] && i < 7) {
    i++;
  }
  float f = (DAY - SKT[i]) / (SKT[i + 1] - SKT[i]);
  uint32_t c[3];
  for (int k = 0; k < 3; k++) {
    c[k] = mixc(SKC[i][k], SKC[i + 1][k], f);
  }
  if (wx) {
    for (int k = 0; k < 3; k++) {
      int l = ((c[k] >> 16) * 3 + (c[k] >> 8 & 255) * 5 + (c[k] & 255) * 2) / 10;
      l = (int)(l * (wx == PW_STORM ? .55f : wx == PW_RAIN ? .72f : .88f));
      uint32_t g = (uint32_t)(l << 16 | (l + 3 > 255 ? 255 : l + 3) << 8 | (l + 8 > 255 ? 255 : l + 8));
      c[k] = mixc(c[k], g, .82f);
    }
  }
  { // up high the blue is deep and the horizon a bright haze. Down low it's all a bit milky
    float day = DAY < 12 ? smooth(5.5f, 8, DAY) : 1 - smooth(17.5f, 20, DAY), h = smooth(.55f, 1, HIGH) * day,
          l = (1 - smooth(0, .22f, HIGH)) * day;
    c[0] = mixc(c[0], 0x0b2c74, h * .62f);
    c[1] = mixc(c[1], 0x3f86cf, h * .55f);
    c[2] = mixc(c[2], 0xf4f9fc, h * .6f);
    c[0] = mixc(c[0], c[2], l * .16f);
    c[1] = mixc(c[1], c[2], l * .34f);
    c[2] = mixc(c[2], 0xff9a48, GOLDEN * .38f);
  }
  NIGHT = DAY < 12 ? 1 - smooth(5, 7, DAY) : smooth(18.2f, 20.4f, DAY);
  CLOUD = mixc(mixc(0xffffff, c[2], .35f), mixc(c[1], 0x8090b0, .18f), NIGHT);
  CLOUD = mixc(CLOUD, 0xffb27a, GOLDEN * .42f);
  LIT = 0xffd98c;
  for (int y = 0; y < PW_SKY; y++) {
    float t = (float)y / PW_SKY;
    uint32_t q = t < .6f ? mixc(c[0], c[1], t / .6f) : mixc(c[1], c[2], (t - .6f) / .4f);
    for (int x = 0; x < 4; x++) {
      int d = BAY[y & 3][x], r = (q >> 16) + (d >> 1), g = (q >> 8 & 255) + (d >> 2),
          b = (q & 255) + (d >> 1);
      skyrow[y][x] = pack(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
    }
  }
  mkground(c);
  skyH = DAY;
  skyHigh = HIGH;
}

static void mkcloud(void) {
  for (int k = 0; k < 3; k++) {
    memset(CL[k], 0, sizeof CL[k]);
    for (int n = 0; n < 26; n++) {
      float cx = 28 + rnd() % 104, e = 1 - fabsf(cx - 80) / 78, r = 6 + (rnd() % 100) * .13f * e + 5 * e,
            cy = 46 - r * .55f - (rnd() % 10) * e;
      for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 160; x++) {
          float dx = (x - cx) / (r * 1.7f), dy = (y - cy) / r, d = 1 - (dx * dx + dy * dy);
          if (d <= 0) {
            continue;
          }
          float a = CL[k][y * 160 + x] / 255.f, b = smooth(0, 1.f, d) * .34f * (1 - smooth(44, 58, y));
          a = a + b * (1 - a);
          CL[k][y * 160 + x] = (uint8_t)(a * 255);
        }
      }
    }
  }
}
#if PW_K > 1
static uint8_t CLK[3][64 * 160 * PW_K * PW_K];

static void growcloud(void) {
  for (int k = 0; k < 3; k++) {
    for (int y = 0; y < U(64); y++) {
      for (int x = 0; x < U(160); x++) {
        float u = clampf((x + .5f) / PW_K - .5f, 0, 158.99f), v = clampf((y + .5f) / PW_K - .5f, 0, 62.99f);
        int a = (int)u, b = (int)v;
        const uint8_t *p = CL[k] + b * 160 + a;
        u -= a;
        v -= b;
        CLK[k][y * U(160) + x] = (uint8_t)(mixf(mixf(p[0], p[1], u), mixf(p[160], p[161], u), v) + .5f);
      }
    }
  }
}

#define CLD CLK
#else
#define growcloud()
#define CLD CL
#endif
static void blend(uint16_t *p, uint32_t c, int a) {
  int r = *p >> 11 << 3, g = (*p >> 5 & 63) << 2, b = (*p & 31) << 3;
  r += (((int)(c >> 16) - r) * a) >> 8;
  g += (((int)(c >> 8 & 255) - g) * a) >> 8;
  b += (((int)(c & 255) - b) * a) >> 8;
  *p = pack(r, g, b);
}

static void cloud(int k, float fx, int y0, int op, int lo, int hi) {
  int x0 = (int)floorf(U(fx));
  for (int y = 0; y < U(64); y++) {
    int Y = U(y0) + y;
    if (Y < lo || Y >= hi) {
      continue;
    }
    for (int x = x0 < 0 ? -x0 : 0; x < U(160) && x0 + x < PW_W; x++) {
      int a = CLD[k][y * U(160) + x] * op >> 8;
      if (a > 3) {
        blend(FB + Y * PW_W + x0 + x, CLOUD, a);
      }
    }
  }
}

static void glow(float x, float y, float r, uint32_t c, float k) {
  r *= PW_K;
  for (int j = (int)(y - r); j <= y + r; j++) {
    for (int i = (int)(x - r); i <= x + r; i++) {
      if (i < 0 || j < 0 || i >= PW_W || j >= PW_SKY) {
        continue;
      }
      float d = 1 - ((i - x) * (i - x) + (j - y) * (j - y)) / (r * r);
      if (d > 0) {
        blend(FB + j * PW_W + i, c, (int)(d * d * k * 255));
      }
    }
  }
}

/* ---------- the moon: the real one, at its real phase, about where it is in the sky ---------- */
#define MR U(13)
#define MD (MR * 2 + 2)
static uint8_t MLIT[MD * MD], MTONE[MD * MD];
static float MX, MY, MALT = -90, MFULL, MDIM; // how lit each dot is, and how bright the ground there is

void pw_moon_at(float phase, float alt, float az, float bx, float by, float tilt,
                int south) { // phase: 0 new, 180 full. bx, by point at the sun. tilt leans the face over
  MALT = alt;
  MFULL = (1 - cosf(phase * PI / 180)) / 2;
  if (alt < -2) {
    return;
  }
  float a = az - (south ? 0 : 180);
  while (a > 180) {
    a -= 360;
  }
  while (a < -180) {
    a += 360;
  }
  a = clampf(a / 90, -1, 1);
  MX = 136 + a * 66;
  MY = PW_SKY / PW_K - 52 - (PW_SKY / PW_K - 52 - 36) * clampf(alt / 68, 0, 1) + 4 * fabsf(a);
  float l = sqrtf(bx * bx + by * by);
  if (l < 1e-4f) {
    bx = 1;
    by = 0;
  } else {
    bx /= l;
    by /= l;
  }
  float e = phase * PI / 180, sn = sinf(e), cs = cosf(e), ct = cosf(tilt), st = sinf(tilt);
  static const float SEA[][4] = {
      {-.30f, .46f, .44f, .95f}, {.20f, .42f, .30f, .95f},   {.40f, .14f, .34f, .95f},
      {.74f, .28f, .17f, 1},     {-.60f, .16f, .46f, .75f},  {-.40f, -.10f, .34f, .55f},
      {-.22f, -.36f, .30f, .7f}, {-.56f, -.40f, .19f, .75f}, {.64f, -.10f, .25f, .75f},
      {.50f, -.26f, .19f, .6f},  {.0f, .80f, .22f, .25f}};
  for (int y = 0; y < MD; y++) {
    for (int x = 0; x < MD; x++) {
      float u = (x + .5f - MD / 2) / MR, v = (MD / 2 - y - .5f) / MR, r = u * u + v * v;
      int i = y * MD + x;
      if (r >= 1.15f) {
        MLIT[i] = MTONE[i] = 0;
        continue;
      }
      float ed = clampf((1 - sqrtf(r)) * MR + .5f, 0, 1), z = sqrtf(fmaxf(0, 1 - r)),
            q = smooth(-.05f, .16f, (u * bx + v * by) * sn - z * cs);
      MLIT[i] = (uint8_t)(q * ed * 255);
      float X = u * ct - v * st, Y = u * st + v * ct, d = 0;
      for (unsigned k = 0; k < sizeof SEA / sizeof *SEA; k++) {
        float p = X - SEA[k][0], g = Y - SEA[k][1], t = 1 - (p * p + g * g) / (SEA[k][2] * SEA[k][2]);
        if (t > 0) {
          d = 1 - (1 - d) * (1 - t * (2 - t) * .8f * SEA[k][3]);
        }
      }
      float ty = (X + .12f) * (X + .12f) + (Y + .70f) * (Y + .70f);
      MTONE[i] = ed > 0 ? (uint8_t)(1 + (247 - d * 74 + (ty < .012f ? 9 : 0) - 24 * r) * 1) : 0;
    }
  }
}

void pw_moon(uint32_t utc, float lat, float lon) {
  const double R = 3.14159265358979 / 180;
  double d =
      utc / 86400.0 - 10957.5; // good to about a third of a degree, which is less than the moon is wide
#define SN(x) sin(fmod(x, 360) * R)
  double ms = 357.5291 + .98560028 * d, ls = 280.459 + .98564736 * d + 1.915 * SN(ms) + .020 * SN(2 * ms),
         m = 134.963 + 13.06499295 * d, f = 93.272 + 13.22935024 * d, e = 297.850 + 12.19074912 * d;
  double lm = 218.316 + 13.17639647 * d + 6.289 * SN(m) + 1.274 * SN(2 * e - m) + .658 * SN(2 * e) +
              .214 * SN(2 * m) - .186 * SN(ms) - .114 * SN(2 * f),
         bm = 5.128 * SN(f) + .281 * SN(m + f) + .278 * SN(m - f) + .173 * SN(2 * e - f);
  double ob = 23.439 * R, st = 280.46062 + 360.98564737 * d + lon, la = lat * R, A[2], Z[2], hm = 0, dm = 0;
  for (int k = 0; k < 2; k++) {
    double l = fmod(k ? ls : lm, 360) * R, b = k ? 0 : bm * R, x = cos(b) * cos(l),
           y = cos(b) * sin(l) * cos(ob) - sin(b) * sin(ob), z = cos(b) * sin(l) * sin(ob) + sin(b) * cos(ob),
           ra = atan2(y, x), dc = asin(z), h = fmod(st, 360) * R - ra;
    A[k] = asin(sin(la) * sin(dc) + cos(la) * cos(dc) * cos(h));
    Z[k] = atan2(-cos(dc) * sin(h), sin(dc) * cos(la) - cos(dc) * sin(la) * cos(h));
    if (!k) {
      hm = h;
      dm = dc;
    }
  }
  A[0] -= .95 * R * cos(A[0]);
  double g = Z[1] - Z[0], ph = acos(cos(bm * R) * cos(fmod(lm - ls, 360) * R)) / R,
         q = atan2(sin(hm), tan(la) * cos(dm) - sin(dm) * cos(hm));
  pw_moon_at((float)ph, (float)(A[0] / R), (float)fmod(Z[0] / R + 360, 360), (float)(cos(A[1]) * sin(g)),
             (float)(sin(A[1]) * cos(A[0]) - cos(A[1]) * sin(A[0]) * cos(g)), (float)q, lat < 0);
  pw_sun_at((float)(A[1] / R), (float)fmod(Z[1] / R + 360, 360), lat < 0);
}

float pw_moon_now(float *alt) {
  *alt = MALT;
  return MFULL;
}

/* ---------- the sun: where it really is, lined up with the moon ---------- */
void pw_sun_at(float alt, float az, int south) {
  float a = az - (south ? 0 : 180), h = PW_SKY / PW_K;
  a = clampf((a - 360 * floorf(a / 360 + .5f)) / 90, -1, 1);
  SALT = alt;
  SX_ = 136 + a * 88;
  SY_ = h - 10 - (h - 10 - 36) * clampf(alt / 50, 0, 1);
  static const float UP[][2] = {{-14, 3}, {-7, 5.4f}, {-2, 6.4f}, {3, 7}, {10, 8.4f}, {90, 12}},
                     DN[][2] = {{-14, 22.5f}, {-9, 20.8f}, {-3, 19.4f}, {2, 18.1f}, {10, 16.4f}, {90, 12.1f}};
  const float (*t)[2] = az < 180 ? UP : DN; // east in the morning, wherever you are
  int i = 0;
  while (i < 4 && alt > t[i + 1][0]) {
    i++;
  }
  DAY = mixf(t[i][1], t[i + 1][1], clampf((alt - t[i][0]) / (t[i + 1][0] - t[i][0]), 0, 1));
}

static void sun(int y0, int y1) {
  float up = clampf((SALT + 1.5f) / 3, 0, 1) * MDIM;
  if (up <= 0) {
    return;
  }
  int cx = (int)(SX_ * PW_K), cy = (int)(SY_ * PW_K), R = U(8), G = U(38);
  uint32_t c = mixc(0xff9440, 0xfff2cf, clampf(SALT / 14, 0, 1)),
           w = mixc(0xffd9a0, 0xffffff, clampf(SALT / 10, 0, 1));
  int halo = (int)(up * mixf(120, 205, GOLDEN));
  for (int y = cy - G < y0 ? y0 : cy - G; y < cy + G && y < y1; y++) {
    for (int x = cx - G < 0 ? 0 : cx - G; x < cx + G && x < PW_W; x++) {
      int d = (x - cx) * (x - cx) + (y - cy) * (y - cy), t = 256 - d * 256 / (G * G);
      if (t <= 0) {
        continue;
      }
      if (d < R * R) {
        blend(FB + y * PW_W + x, w, (int)(up * (d > (R - PW_K) * (R - PW_K) ? 190 : 255)));
      } else {
        blend(FB + y * PW_W + x, c, (t * t >> 8) * halo >> 8);
      }
    }
  }
}

static void moon(int y0, int y1) {
  float up = clampf((MALT - 1) / 6, 0, 1) * MDIM;
  if (up <= 0) {
    return;
  }
  int cx = (int)(MX * PW_K), cy = (int)(MY * PW_K), G = U(46), nk = (int)(NIGHT * 256),
      halo = (int)(up * MFULL * NIGHT * 105);
  if (halo > 2) {
    for (int y = cy - G < y0 ? y0 : cy - G; y < cy + G && y < y1; y++) {
      for (int x = cx - G < 0 ? 0 : cx - G; x < cx + G && x < PW_W; x++) {
        int d = (x - cx) * (x - cx) + (y - cy) * (y - cy), t = 256 - d * 256 / (G * G);
        if (t > 0) {
          t = t * t >> 8;
          t = t * t >> 8;
          blend(FB + y * PW_W + x, 0xdfe6f5, t * halo >> 8);
        }
      }
    }
  }
  int k = (int)(up * mixf(165, 256, NIGHT));
  for (int j = 0; j < MD; j++) {
    int y = cy - MD / 2 + j;
    if (y < y0 || y >= y1) {
      continue;
    }
    for (int i = 0; i < MD; i++) {
      int x = cx - MD / 2 + i, q = j * MD + i, t = MTONE[q];
      if (!t || x < 0 || x >= PW_W) {
        continue;
      }
      int l = MLIT[q];
      uint16_t *p = FB + y * PW_W + x;
      if (nk > 190 && l < 250 && t > 1) {
        blend(p, 0x34436c,
              (255 - l) * (int)(up * (nk - 190) * 2) >>
                  8); // the unlit side still blocks the stars, and glows a little
      }
      int c = nk > 128 ? t : 255, a = l * k >> 8;
      if (nk <= 128) {
        a = a * (t - 90) / 160;
      }
      if (a > 0) {
        blend(p,
              (uint32_t)c << 16 | (uint32_t)(c * 250 >> 8) << 8 | (uint32_t)(c * (nk > 128 ? 232 : 255) >> 8),
              a > 255 ? 255 : a);
      }
    }
  }
}

/* ---------- lightning ---------- */
static int16_t BOLT[44][4];
static int nbolt, bolton, CALM;
static uint32_t boltno;
static float FLASH;

void pw_calm(int on) {
  CALM = on;
}

static void fork_(float x, float y, float x1, float y1, int n, int w, uint32_t *r) {
  float px = x, py = y;
  for (int i = 1; i <= n; i++) {
    *r = *r * 1664525u + 1013904223u;
    float t = (float)i / n, j = ((int)(*r >> 16 & 255) - 128) / 128.f * (i < n ? 11 : 0),
          qx = mixf(x, x1, t) + j, qy = mixf(y, y1, t);
    if (nbolt < 44) {
      BOLT[nbolt][0] = (int16_t)U(px);
      BOLT[nbolt][1] = (int16_t)U(py);
      BOLT[nbolt][2] = (int16_t)U(qx);
      BOLT[nbolt][3] = (int16_t)((int)U(qy) * 4 + w);
      nbolt++;
    }
    if (w == 2 && (i == n / 3 || i == n * 2 / 3)) {
      float d = (*r >> 8 & 1) ? 1 : -1;
      fork_(qx, qy, qx + d * (18 + (int)(*r >> 24 & 15)), qy + 30 + (int)(*r >> 20 & 15), 5, 1, r);
    }
    px = qx;
    py = qy;
  }
}

// Now and then a bolt, with a soft double flicker and then at least five seconds of nothing, so it's easy on
// the eyes. Calm mode has no flicker.
static void storm(uint32_t now) {
  bolton = 0;
  FLASH = 0;
  if (wx != PW_STORM) {
    return;
  }
  uint32_t n = now / 8000, r = (n + 1) * 2654435761u;
  uint32_t at = n * 8000 + (r >> 20) % 2400;
  if (n != boltno) {
    boltno = n;
    nbolt = 0;
    uint32_t q = r ^ 0x9e37;
    float x = 46 + (q >> 8 & 127) * 1.4f;
    fork_(x, 30 + PW_TALL * .4f, x + (float)((int)(q >> 16 & 63) - 32), PW_SKY / PW_K - 6, 13, 2, &q);
  }
  if (now < at) {
    return;
  }
  int t = (int)(now - at);
  if (CALM) {
    bolton = t < 900 ? (int)(255 * sinf(t * PI / 900)) : 0;
    return;
  }
  bolton = t < 70 ? 255 : t < 120 ? 70 : t < 230 ? 235 : t < 520 ? (520 - t) * 235 / 290 : 0;
  FLASH = t < 70 ? .34f : t < 120 ? .12f : t < 230 ? .42f : t < 650 ? .42f * (650 - t) / 420.f : 0;
}

static void bolt(int y0, int y1) {
  for (int i = 0; i < nbolt; i++) {
    int w = BOLT[i][3] & 3, ya = BOLT[i][1], yb = BOLT[i][3] >> 2, xa = BOLT[i][0], xb = BOLT[i][2];
    if (yb <= ya) {
      continue;
    }
    int st = (xb - xa) / (yb - ya), hw = U(w == 2 ? 7 : 4) + (st < 0 ? -st : st);
    for (int y = ya < y0 ? y0 : ya; y < yb && y < y1; y++) {
      float x = xa + (xb - xa) * (float)(y - ya) / (yb - ya), sl = fabsf((float)(xb - xa) / (yb - ya)),
            co = 1 / sqrtf(1 + sl * sl);
      for (int X = (int)x - hw; X <= (int)x + hw; X++) {
        if (X < 0 || X >= PW_W) {
          continue;
        }
        float d = fabsf(X + .5f - x) * co / PW_K, a = clampf((w == 2 ? 1.1f : .6f) - d + .5f, 0, 1) +
                                                      fmaxf(0, 1 - d / (w == 2 ? 6.5f : 3.6f)) * .30f;
        if (a > 1) {
          a = 1;
        }
        blend(FB + y * PW_W + X, 0xeaf0ff, (int)(a * bolton * (w == 2 ? 1 : .7f)));
      }
    }
  }
}

/* ---------- split-flap board ---------- */
#define ROWS 6

typedef struct {
  int16_t x, y;
  uint8_t big, row, cur, tgt, left, dirty;
  uint32_t t;
} Cell;

static Cell C[7 + 14 * 5];
static int nc;
static const int16_t RY[ROWS] = {210, 278, 312, 346, 380, 414}, RN[ROWS] = {7, 14, 14, 14, 13, 12};
#define RYK(r) U(RY[r] + PW_TALL)

static void setrow(int row, const char *s, uint32_t now) {
  int i = 0;
  for (int k = 0; k < nc; k++) {
    if (C[k].row == row) {
      int g = *s ? chi(*s++) : 0;
      Cell *c = C + k;
      if (c->tgt != g) {
        int d = (g - c->cur + PW_NCH) % PW_NCH;
        int n = d > 9 ? 6 + (int)(rnd() % 5) : d;
        c->left = n < 1 ? 1 : n;
        c->tgt = g;
        c->cur = (g - c->left + PW_NCH * 2) % PW_NCH;
        c->t = now + i * 22 + rnd() % 70;
      }
      i++;
    }
  }
}

#define GREY(g)                                                                                              \
  pack((g) & ~7, (g) & ~7, (g) & ~7) // greys that stay grey: the three colours only line up in steps of 8

static void half(const Cell *c, int g, int bot, float sc, float sh,
                 int from) { // one flap leaf; sc = how far it has folded
  int W = c->big ? PW_BIG_W : PW_SML_W, H = c->big ? PW_BIG_H : PW_SML_H, m = H / 2;
  const uint8_t *src = (c->big ? PW_BIG : PW_SML) + g * W * H;
  (void)from;
  int n = (int)(m * sc + .5f);
  uint32_t ink = c->row == 1 || c->row == 4 || c->row == 5 ? 0xf2c230 : 0xf3f1ea;
  for (int k = 0; k < n; k++) {
    int sy = (int)((k + .5f) / sc);
    if (sy >= m) {
      sy = m - 1;
    }
    int y = bot ? m + k : m - 1 - k, s = bot ? m + sy : m - 1 - sy;
    uint16_t *d = FC + (c->y + y) * PW_W + c->x;
    float base = (bot ? .86f : 1.f) * sh * (1 - .10f * (float)k / m * (bot ? 1 : -1));
#if PW_K == 1 // the desk panel turns dark greys blue, so these are darker, and plain
    int bg = (int)(26 * (bot ? .72f : 1.f) * sh + 1) & ~7;
    const int gg_ = 0, gb = 0;
#else
    int bg = (int)(37 * base);
    const int gg_ = 1, gb = 3;
#endif
    for (int x = 0; x < W; x++) {
      int edge = (s < H - 1 - s ? s : H - 1 - s) + (x < W - 1 - x ? x : W - 1 - x) < PW_K;
      if (edge) {
        continue;
      }
      int a = src[s * W + x];
      float q = sh * (bot ? .94f : 1);
      int r = (int)(bg + ((int)((ink >> 16) * q) - bg) * a / 255),
          gg = (int)(bg + gg_ + ((int)((ink >> 8 & 255) * q) - bg - gg_) * a / 255),
          b = (int)(bg + gb + ((int)((ink & 255) * q) - bg - gb) * a / 255);
      d[x] = pack(r, gg, b);
    }
  }
}

static void cell(Cell *c, uint32_t now) {
  if (!c->left && !c->dirty) {
    return;
  }
  int W = c->big ? PW_BIG_W : PW_SML_W, H = c->big ? PW_BIG_H : PW_SML_H;
  const uint32_t D = 62;
  while (c->left && (int32_t)(now - c->t) >= (int32_t)D) {
    c->cur = (c->cur + 1) % PW_NCH;
    c->left--;
    c->t += D;
    if (!c->left) {
      c->cur = c->tgt;
    }
  }
  int nx = (c->cur + 1) % PW_NCH;
  if (c->left == 1) {
    nx = c->tgt;
  }
  float p = c->left && (int32_t)(now - c->t) > 0 ? (float)(now - c->t) / D : 0;
  if (p <= 0) {
    half(c, c->cur, 0, 1, 1, 0);
    half(c, c->cur, 1, 1, 1, 0);
  } else {
    half(c, nx, 0, 1, .75f + .25f * p, 0);
    half(c, c->cur, 1, 1, 1 - .25f * p, 0);
    if (p < .5f) {
      half(c, c->cur, 0, cosf(p * PI), 1 - p * .7f, 0);
    } else {
      half(c, nx, 1, -cosf(p * PI), .65f + (p - .5f) * .7f, 0);
    }
  }
  uint16_t k = PW_K == 1 ? pack(0, 4, 0) : pack(9, 10, 11);
  uint16_t pin = pack(120, 124, 128);
  for (int j = 0; j < PW_K; j++) {
    uint16_t *m = FC + (c->y + H / 2 - (PW_K + 1) / 2 + j) * PW_W + c->x;
    for (int x = 0; x < W; x++) {
      m[x] = x < PW_K || x >= W - PW_K ? pin : k;
    }
  } // the hinge
  c->dirty = 0;
}

/* ---------- window shape: the picture is a rounded cabin window, its rim is a compass ---------- */
// WA and WB are half the window's width and height, WR its corner. The picture carries on OVER pixels past
// that edge.
#if PW_K == 1
#define WA                                                                                                   \
  131.3f // the hole in the case: 52 x 93 mm with 15 mm corners, 0.198 mm a pixel, centred on the picture
#define WB 234.85f
#define WR 75.8f
#define OVER 6  // hidden by the plastic, so a case that's a little off never shows black
#define UNDER 1 // how far the rim's glow goes under it too. Any more won't fit in PW_MAXRIM
#else           // the phone has no plastic in front: same shape, right out to the edge of the picture
#define WA (PW_W / 2.f)
#define WB (PW_H / 2.f)
#define WR (PW_W * 75.8f / 262.6f)
#define OVER 0
#define UNDER .5f
#endif
#define RIML 3.5f // the rim's line is this far inside the edge
#define MAXRIM PW_MAXRIM

typedef struct {
  int16_t x, y;
  uint16_t bg;
  uint8_t cov, lh;
} Rim; // lh = line strength, low bit = lit last frame

_Static_assert(sizeof(Vtx) * MV + sizeof(Rim) * MAXRIM + 3 * 64 * 160 <= PW_MISC_BYTES,
               "PW_MISC_BYTES too small");
static Rim *RM;
static int nrim;
static int16_t inset[PW_H];
static float brg, rimk;
static int FLAT;

static float inside(float x, float y) {
  float u = fabsf(x - PW_W / 2.f) - WA + WR, v = fabsf(y - PW_H / 2.f) - WB + WR;
  return u > 0 && v > 0 ? WR - sqrtf(u * u + v * v) : WR - fmaxf(u, v);
} // pixels inside the edge, negative outside

static void mkrim(void) {
  nrim = 0;
  if (FLAT) {
    memset(inset, 0, sizeof inset);
    return;
  }
  for (int y = 0; y < PW_H; y++) {
    inset[y] = PW_W / 2;
    for (int x = 0; x < PW_W; x++) {
      float d = inside(x + .5f, y + .5f);
      if (d > -OVER - .5f && x < inset[y]) {
        inset[y] = (int16_t)x;
      }
      if (d <= -OVER - .5f) {
        if (y >= PW_SKY) {
          FC[y * PW_W + x] = 0;
        }
      } else if (d > -UNDER && d < U(RIML + 1.7f) && nrim < MAXRIM) {
        float l = 1 - fabsf(d / PW_K - RIML) / 1.7f;
        RM[nrim++] = (Rim){(int16_t)x, (int16_t)y, y >= PW_SKY ? FC[y * PW_W + x] : (uint16_t)0,
                           (uint8_t)(clampf(d + OVER + .5f, 0, 1) * 255),
                           (uint8_t)((int)(clampf(l * 1.5f, 0, 1) * 255) | 1)};
      }
    }
  }
}

// puts back what the list drew over, without working the outline out again
static void rimback(void) {
  for (int y = PW_SKY; y < PW_H; y++) {
    uint16_t *p = FC + y * PW_W;
    for (int x = 0; x < inset[y]; x++) {
      p[x] = p[PW_W - 1 - x] = 0;
    }
  }
  for (int i = 0; i < nrim; i++) {
    if (RM[i].y >= PW_SKY) {
      RM[i].bg = FC[RM[i].y * PW_W + RM[i].x];
      RM[i].lh |= 1;
    }
  }
}

static uint32_t FLC = 0xffc21a, ALC;
static int BD, BY0 = PW_H,
               BY1; // 0 board unchanged, 1 rim glow moved, 2 flaps moved, and the rows it happened in

static void moved(int what, int y0, int y1) {
  if (what > BD) {
    BD = what;
  }
  if (y0 < BY0) {
    BY0 = y0;
  }
  if (y1 > BY1) {
    BY1 = y1;
  }
}

static uint32_t RB[64];

static void drawrim(uint32_t now, int on, float target, int flown, float alert, int rb) {
  if (!RB[1]) {
    for (int i = 0; i < 64; i++) {
      float a = i * 2 * PI / 64;
      RB[i] = (uint32_t)(140 + 115 * sinf(a)) << 16 | (uint32_t)(140 + 115 * sinf(a + 2.09f)) << 8 |
              (uint32_t)(140 + 115 * sinf(a + 4.19f));
    }
  }
  float df = target - brg;
  while (df > 180) {
    df -= 360;
  }
  while (df < -180) {
    df += 360;
  }
  brg += df * .12f;
  rimk += ((on ? 1.f : 0.f) - rimk) * .1f;
  float A = brg * PI / 180, sx = sinf(A), sy = -cosf(A), ax = fabsf(sx), ay = fabsf(sy),
        t = fminf(WA / fmaxf(ax, 1e-6f), WB / fmaxf(ay, 1e-6f)), cx = WA - WR, cy = WB - WR;
  if (ax * t > cx && ay * t > cy) {
    float b = ax * cx + ay * cy;
    t = b + sqrtf(b * b - cx * cx - cy * cy + WR * WR);
  } // from the middle toward the plane, out to the edge
  float tx = PW_W / 2 + sx * t, ty = PW_H / 2 + sy * t, k = rimk * (.88f + .12f * sinf(now * .004f));
  for (int y = 0; y < PW_SKY; y++) {
    uint16_t *p = FB + y * PW_W;
    int n = inset[y];
    for (int x = 0; x < n; x++) {
      p[x] = p[PW_W - 1 - x] = 0;
    }
  }
  static uint8_t SW[256];
  if (!SW[64]) {
    for (int i = 0; i < 128; i++) {
      SW[i] = (uint8_t)(255 * sinf(i * PI / 128));
    }
  }
  int ka = (int)(alert * 256);
  uint32_t sp = now >> 1; // the sweep, from a table: 8000 sines a frame is too many
  int itx = (int)tx, ity = (int)ty, ik = (int)(k * 256),
      fl = flown ? (int)((.72f + .28f * sinf(now * .0035f)) * 256) : 0, al = alert > 0;
  for (int i = 0; i < nrim; i++) {
    Rim *q = RM + i;
    int line = q->lh & 254, washot = q->lh & 1;
    int dx = q->x - itx, dy = q->y - ity, d2 = dx * dx + dy * dy, near = ik > 2 && d2 < 9000 * PW_K * PW_K,
        hot = (near || fl || al || rb) ? 1 : 0, sky = q->y < PW_SKY;
    if (!sky && !hot && !washot) {
      continue;
    }
    if (hot != washot) {
      q->lh = (uint8_t)(line | (hot ? 1 : 0));
    }
    if (sky && !hot && !line && q->cov == 255) {
      continue;
    }
    uint16_t *p = (sky ? FB : FC) + q->y * PW_W + q->x;
    if (!sky) {
      *p = q->bg;
      moved(1, q->y, q->y + 1);
    }
    if (line) {
      blend(p, 0xffffff, line * 46 >> 8);
    }
    if (near) {
      int g = 256 - d2 * 256 / (9000 * PW_K * PW_K);
      g = g * g * 346 >> 16;
      if (g > 256) {
        g = 256;
      }
      blend(p, 0xffb800, (g * ik >> 8) * (190 + (line >> 2)) >> 8);
    }
    if (fl) {
      blend(p, FLC, (60 + (line * 154 >> 8)) * fl >> 8);
    }
    if (rb == 2) {
      int c = ((q->x + (q->y >> 1)) / (9 * PW_K) + (int)(now >> 8)) & 1;
      blend(p, c ? 0xd8202c : 0xf6f6f2, 150 + (line * 105 >> 8));
    } else if (rb) {
      blend(p, RB[(((q->x + (q->y >> 1)) / (4 * PW_K)) + (now >> 5)) & 63], 110 + (line * 145 >> 8));
    }
    if (al && !rb) {
      int w = SW[(((q->x + q->y) * 117 / (64 * PW_K)) - (int)sp) & 255] * ka >> 8;
      if (w) {
        blend(p, ALC, w * (110 + (line * 141 >> 8)) >> 8);
      }
    }
    if (q->cov < 255) {
      blend(p, 0, 255 - q->cov);
    }
  }
}

/* ---------- state ---------- */
static uint32_t tsw, tcity;
static int have, pend, cityside, gone;
static float yawd, yawv;
static uint32_t tdrag;
static float dirn = 1;
static float zoom, zoomt;
static const Shape *nS;
static const Livery *nL;
static float nd;
static int mode, phase, hold, PILOT;
static uint32_t tshow, RIMC;

void pw_pilot(int on) {
  PILOT = on;
}

void pw_rim(uint32_t colour) {
  RIMC = colour;
}

// What controllers actually call them, where it isn't just the airline's name.
static const struct {
  char icao[4];
  const char *say;
} RADIO[] = {
    {"BAW", "SPEEDBIRD"},    {"JZA", "JAZZ"},      {"WEN", "ENCORE"},         {"TSC", "AIR TRANSAT"},
    {"EDV", "ENDEAVOR"},     {"AFR", "AIRFRANS"},  {"PVL", "PROVINCIAL"},     {"EJA", "EXECJET"},
    {"VJT", "VISTA"},        {"VJH", "VISTA AM"},  {"RPA", "BRICKYARD"},      {"GJS", "LINDBERGH"},
    {"ASH", "AIR SHUTTLE"},  {"ENY", "ENVOY"},     {"PDT", "PIEDMONT"},       {"JIA", "BLUE STREAK"},
    {"VIR", "VIRGIN"},       {"EIN", "SHAMROCK"},  {"ICE", "ICEAIR"},         {"SAS", "SCANDINAVIAN"},
    {"TAP", "AIR PORTUGAL"}, {"ITY", "ITARROW"},   {"BEL", "BEELINE"},        {"RZO", "AIR AZORES"},
    {"TOM", "TOMJET"},       {"QTR", "QATARI"},    {"RJA", "JORDANIAN"},      {"CAL", "DYNASTY"},
    {"ANA", "ALL NIPPON"},   {"GTI", "GIANT"},     {"CKS", "CONNIE"},         {"RCH", "REACH"},
    {"CFC", "CANFORCE"},     {"ABX", "ABEX"},      {"CSN", "CHINA SOUTHERN"}, {"EZY", "EASY"},
    {"IGO", "IFLY"},         {"WZZ", "WIZZ AIR"},  {"AXM", "RED CAP"},        {"SAA", "SPRINGBOK"},
    {"VOZ", "VELOCITY"},     {"MXY", "MOXY"},      {"NOZ", "NORDIC"},         {"ANZ", "NEW ZEALAND"},
    {"EXS", "CHANNEX"},      {"TRA", "TRANSAVIA"}, {"AEE", "AEGEAN"},         {"QFA", "QANTAS"},
    {"AKT", "ARCTIC"},       {"CRQ", "CREE"},      {"GLR", "GLACIER"},        {"PCO", "PASCO"}};

static int wide(void) { // 1 heavy, 2 super: the word goes on the end of the callsign
  if (!strcmp(F.type, "A388")) {
    return 2;
  }
  if (!strncmp(F.cat, "A5", 2)) {
    return 1;
  }
  static const char T[] =
      "A306 A310 A332 A333 A337 A338 A339 A342 A343 A345 A346 A359 A35K B742 B744 B748 B762 B763 B764 B772 "
      "B77L B77W B779 B788 B789 B78X MD11 DC10 C17 C5M K35R A124 A400";
  return strlen(F.type) > 2 && strstr(T, F.type) != 0;
}

static int kinds(int *k) {
  int n = 0;
  if (F.emerg) {
    k[n++] = 5;
  }
  if (F.fav) {
    k[n++] = 8;
  }
  if (F.lifer) {
    k[n++] = 6;
  }
  k[n++] = 0;
  k[n++] = 1;
  if (F.flew[0]) {
    k[n++] = 4;
  }
  if (PILOT && F.squawk[0]) {
    k[n++] = 7;
  }
  if (F.built && F.reg[0]) {
    k[n++] = 2;
  }
  if (!F.flew[0] && F.reg[0]) {
    k[n++] = 3;
  }
  return n;
}

static void route(uint32_t now) {
  char b[40];
  const char *num = F.callsign;
  while (*num >= 'A' && *num <= 'Z') {
    num++;
  }
  if (F.from[0] && F.to[0]) {
    snprintf(b, 40, "%s>%s", F.from, F.to);
  } else if (nL->iata[0] && *num) { // no route: the biggest line says who it is instead
    snprintf(b, 40, "%s%s", nL->iata, num);
  } else {
    snprintf(b, 40, "%.7s", F.reg[0] ? F.reg : F.callsign);
  }
  setrow(0, b, now);
}

static void shout(uint32_t now) {
  char b[40];
  if (F.emerg) {
    snprintf(b, 40, " %d", F.emerg);
  } else {
    snprintf(b, 40, "%s",
             F.fav            ? "MY FAVE"
             : F.flew[0]      ? "MY RIDE"
             : isanta(F.type) ? "HOHOHO"
             : F.rare == 3    ? "NOMADIC"
             : F.rare == 2    ? " FAMOUS"
             : F.rare         ? "LOOK UP"
                              : " LIFER");
  }
  setrow(0, b, now);
}

static void who(uint32_t now) {
  char b[48];
  const char *num = F.callsign;
  while (*num >= 'A' && *num <= 'Z') {
    num++; // "SPEEDBIRD 99 HEAVY", over two turns if it doesn't fit
  }
  if (!PILOT || num - F.callsign != 3 || !*num) {
    setrow(1, nL->name, now);
    return;
  }
  const char *nm = nL->name;
  for (unsigned i = 0; i < sizeof RADIO / sizeof *RADIO; i++) {
    if (!strncmp(F.callsign, RADIO[i].icao, 3)) {
      nm = RADIO[i].say;
    }
  }
  int w = wide(), odd = phase & 1;
  const char *hv = w == 2 ? " SUPER" : w ? " HEAVY" : "";
  int a = (int)strlen(nm), n = (int)strlen(num), h = (int)strlen(hv);
  if (a + 1 + n + h <= 14) {
    snprintf(b, 48, "%s %s%s", nm, num, hv);
  } else if (odd && h) {
    snprintf(b, 48, "%s%s", num, hv);
  } else if (a + 1 + n <= 14) {
    snprintf(b, 48, "%s %s", nm, num);
  } else {
    snprintf(b, 48, "%s", nm);
  }
  setrow(1, b, now);
}

static void text(uint32_t now, int all) {
  char b[40];
  if (all) {
    phase = 0;
    tshow = now;
    hold = F.emerg || F.fav || F.flew[0] || F.rare || F.lifer;
    if (hold) {
      shout(now);
    } else {
      route(now);
    }
    tcity = now;
  }
  int ks[10], kn = kinds(ks);
  cityside = ks[phase % kn];
  who(now);
  char no2[12];
  {
    const char *num = F.callsign;
    while (*num >= 'A' && *num <= 'Z') {
      num++;
    }
    if (nL->iata[0]) {
      snprintf(no2, 12, "%s%s", nL->iata, num);
    } else {
      snprintf(no2, 12, "%s", F.callsign);
    }
  }
  const char *nm = !strcmp(nS->code, F.type) && !PILOT ? nS->name : F.type;
  if (strlen(no2) + strlen(nm) > 13) {
    nm = F.type;
  }
  int sp = 14 - (int)strlen(no2) - (int)strlen(nm);
  if (sp < 1) {
    sp = 1;
  }
  snprintf(b, 40, "%s%*s%s", no2, sp, "", nm);
  if (!F.from[0] || !F.to[0]) { // the number is already up top
    snprintf(b, 40, "%s", PILOT ? F.type : pw_type_name(F.type));
  }
  if (cityside == 2 && F.built) {
    snprintf(b, 40, "BUILT %d %2dY", F.built, F.age);
  }
  if (cityside == 3) {
    if (F.seen < 2) {
      snprintf(b, 40, "FIRST SIGHTING");
    } else {
      snprintf(b, 40, "SEEN %d TIMES", F.seen);
    }
  }
  if (cityside == 4) {
    if (F.times > 1) {
      snprintf(b, 40, "%s  X%d", F.flew_on, F.times);
    } else {
      snprintf(b, 40, "%s", F.flew_on);
    }
  }
  if (cityside == 6) {
    snprintf(b, 40, "%s", pw_type_name(F.type));
  }
  if (cityside == 7) {
    if (F.vs > 250) {
      snprintf(b, 40, "CLIMB %dFPM", F.vs);
    } else if (F.vs < -250) {
      snprintf(b, 40, "DESC %dFPM", -F.vs);
    } else {
      snprintf(b, 40, "LEVEL HDG %03d", F.heading);
    }
  }
  setrow(3, b, now);
  if (cityside == 5) {
    snprintf(b, 40, "%s",
             F.emerg == 7600   ? "RADIO OUT 7600"
             : F.emerg == 7500 ? "HIJACK 7500"
                               : "EMERGENCY 7700");
  } else if (cityside == 6) {
    snprintf(b, 40, "LIFER NO %d", F.lifer);
  } else if (cityside == 7) {
    snprintf(b, 40, "SQUAWK %s", F.squawk);
  } else if (cityside == 8) {
    snprintf(b, 40, "MY FAVOURITE");
  } else if (cityside == 4) {
    snprintf(b, 40, "FLEW %s", F.flew);
  } else if (cityside > 1 && F.reg[0]) {
    snprintf(b, 40, strlen(F.reg) > 9 ? "%s" : "TAIL %s", F.reg); // a row holds 14
  } else if (isanta(F.type)) {
    snprintf(b, 40, "%s", cityside ? "TO YOUR ROOF" : "FROM NORTHPOLE");
  } else if (F.from[0] && F.to[0]) {
    snprintf(b, 40, cityside ? "TO %s" : "FROM %s", cityside ? F.to_city : F.from_city);
  } else {
    snprintf(b, 40, "ROUTE UNKNOWN");
  }
  setrow(2, b, now);
  if (PILOT) {
    char a[16], v[16];
    if (F.alt_ft >= 18000) {
      snprintf(a, 16, "FL%03d", (F.alt_ft + 50) / 100);
    } else {
      snprintf(a, 16, "%dFT", F.alt_ft);
    }
    if (F.mach >= 40 && phase % 2 == 0) {
      snprintf(v, 16, "M.%02d", F.mach);
    } else {
      snprintf(v, 16, "%dKT", F.kts);
    }
    snprintf(b, 40, "%-7s%6s", a, v);
  } else {
    snprintf(b, 40, "%5dFT %3dKT", F.alt_ft, F.kts);
  }
  setrow(4, b, now);
  static const char *W[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  if (F.dist_km < 1.5f) {
    snprintf(b, 40, "  LOOK UP");
  } else if (PILOT) {
    snprintf(b, 40, "BRG %03d%3dNM", F.bearing, (int)(F.dist_km / 1.852f + .5f));
  } else {
    snprintf(b, 40, "LOOK %-2s%3dKM", W[((F.bearing + 22) / 45) & 7], (int)(F.dist_km + .5f));
  }
  setrow(5, b, now);
}

static void panelrow(int y, int x0, int x1) { // the board's own colour, before any flaps
  int k = (y - PW_SKY) / PW_K, g = k < 2 ? 92 - k * 20 : (PW_K == 1 ? 33 : 44) - k * 10 / 270;
  for (int x = x0; x < x1; x++) {
    FC[y * PW_W + x] = PW_K == 1 ? GREY(g) : pack(g, g + 2, g + 5);
  }
}

static void backdrop(void) {
  for (int y = PW_SKY; y < PW_H; y++) {
    panelrow(y, 0, PW_W);
  }
  for (int r = 0; r < ROWS; r++) {
    int n = RN[r], w = r ? PW_SML_W : PW_BIG_W, gp = r ? U(2) : U(3), h = r ? PW_SML_H : PW_BIG_H,
        x0 = (PW_W - (n * w + (n - 1) * gp)) / 2;
    for (int y = RYK(r) - U(3); y < RYK(r) + h + U(3); y++) {
      for (int x = x0 - U(3); x < PW_W - x0 + U(3); x++) {
        FC[y * PW_W + x] = PW_K == 1 ? GREY(8) : pack(12, 13, 15);
      }
    }
  }
}

static uint16_t *at(int x, int y) {
  return (y < PW_SKY ? FB : FC) + y * PW_W + x;
}

static void tiny(int x, int y, const char *t, uint32_t ink) {
  for (; *t; t++, x += PW_TNY_W) {
    const uint8_t *g = PW_TNY + chi(*t) * PW_TNY_W * PW_TNY_H;
    for (int j = 0; j < PW_TNY_H; j++) {
      for (int i = 0; i < PW_TNY_W; i++) {
        if (g[j * PW_TNY_W + i] && x + i >= 0 && x + i < PW_W && y + j < PW_H) {
          blend(at(x + i, y + j), ink, g[j * PW_TNY_W + i]);
        }
      }
    }
  }
}

static int listed;

void pw_list(const PwFlight *l, int n) {
  listed = n > PW_LIST_ROWS ? PW_LIST_ROWS : n;
  if (!listed) {
    listed = -1;
  }
  char b[24];
  for (int y = 0; y < PW_H; y++) {
    for (int x = 0; x < PW_W; x++) {
      int k = y - PW_LIST_TOP, row = k < 0 ? -1 : k / PW_LIST_H;
      *at(x, y) = x < inset[y] || x >= PW_W - inset[y] ? 0
                  : row < 0 || row >= PW_LIST_ROWS     ? pack(17, 17, 17)
                  : row & 1                            ? pack(13, 13, 13)
                                                       : pack(24, 24, 24);
    }
  }
  tiny((PW_W - 8 * PW_TNY_W) / 2, U(26), "OVERHEAD", 0x00e676);
  if (n < 1) {
    tiny((PW_W - 13 * PW_TNY_W) / 2, U(220), "NOTHING ABOVE", 0x9aa0a6);
  }
  const char *tip = n < 1 ? "TAP TO GO BACK" : "TAP ONE TO SEE IT";
  tiny((PW_W - (int)strlen(tip) * PW_TNY_W) / 2, PW_H - U(36), tip, 0x9aa0a6);
  for (int i = 0; i < n && i < PW_LIST_ROWS; i++) {
    int y = PW_LIST_TOP + i * PW_LIST_H;
    const PwFlight *f = l + i;
    int s = f->callsign[0] && f->flew[0] ? 1 : 0;
    tiny(U(26), y + U(2), f->callsign,
         f->emerg  ? 0xff3b30
         : f->fav  ? 0xff5fa2
         : s       ? 0xffc21a
         : f->rare ? 0xff6b5e
                   : 0x00e676);
    snprintf(b, sizeof b, "%.1fKM", (double)f->dist_km);
    tiny(PW_W - U(26) - (int)strlen(b) * PW_TNY_W, y + U(2), b, 0x4fc3f7);
    snprintf(b, sizeof b, "%dFT", f->alt_ft);
    tiny(U(26), y + U(21), b, 0x66bb6a);
    tiny(U(116), y + U(21), f->type, 0x8b9299);
    snprintf(b, sizeof b, "%dKT", f->kts);
    tiny(PW_W - U(26) - (int)strlen(b) * PW_TNY_W, y + U(21), b, 0xffb74d);
  }
  moved(2, PW_SKY, PW_H);
}

int pw_list_hit(int y) {
  int k = (y - PW_LIST_TOP) / PW_LIST_H;
  return y >= PW_LIST_TOP && k < listed ? k : -1;
}

static int DOTN; // how many dots are up, 0 for none

void pw_list_close(void) {
  if (!listed) {
    return;
  }
  listed = 0;
  DOTN = 0;
  backdrop();
  rimback();
  for (int i = 0; i < nc; i++) {
    C[i].dirty = 1;
  }
  moved(2, PW_SKY, PW_H);
}

void pw_flat(int on) {
  if (FLAT == on) {
    return;
  }
  FLAT = on;
  listed = 0;
  backdrop();
  mkrim();
  for (int i = 0; i < nc; i++) {
    C[i].dirty = 1;
  }
  moved(2, PW_SKY, PW_H);
}

int pw_dirty(void) {
  int d = BD;
  BD = 0;
  return d;
}

void pw_dirty_rows(int *y0, int *y1) {
  *y0 = BY0 < PW_SKY ? PW_SKY : BY0;
  *y1 = BY1;
  BY0 = PW_H;
  BY1 = 0;
}

int pw_airline(const char *iata, char *out) {
  for (unsigned i = 0; i < sizeof LV / sizeof *LV; i++) {
    if (!strncmp(iata, LV[i].iata, 2)) {
      memcpy(out, LV[i].icao, 4);
      return 1;
    }
  }
  for (unsigned i = 0; i < sizeof LV2 / sizeof *LV2; i++) {
    if (LV2[i].iata[0] && !strncmp(iata, LV2[i].iata, 2)) {
      memcpy(out, LV2[i].icao, 4);
      return 1;
    }
  }
  return 0;
}

// The public plane lists look a type up by tail number. Canada hands tail numbers on, and the lists can keep
// the old plane's type for years, so these airliners come through as a business jet, a trainer or a
// helicopter. Checked against Flightradar24, December 2026. "was" has to match too, so a row stops doing
// anything the day the lists catch up.
static const struct {
  char reg[8], was[5], now[5];
} HANDED[] = {
    {"C-FDHG", "M20T", "A333"}, {"C-FFIP", "CL35", "B38M"}, {"C-FHEO", "M20T", "BCS3"},
    {"C-FHGK", "B06", "BCS3"},  {"C-FHGQ", "C172", "BCS3"}, {"C-FHIO", "B412", "BCS3"},
    {"C-FHLG", "C550", "BCS3"}, {"C-FHPE", "DH3T", "BCS3"}, {"C-FHPH", "RC3", "BCS3"},
    {"C-FLGD", "GLEX", "B38M"}, {"C-FLPA", "BE20", "B752"}, {"C-FLUJ", "B738", "B38M"},
    {"C-FZPJ", "PA31", "B763"}, {"C-GFJO", "GL7T", "B38M"}, {"C-GFJQ", "GL7T", "B38M"},
    {"C-GKXS", "C56X", "E295"}, {"C-GKZE", "B738", "E295"}, {"C-GMIQ", "B738", "B38M"},
    {"C-GPAJ", "CL60", "B763"}, {"C-GUUL", "B37M", "B38M"}, {"C-GXBS", "C172", "A21N"},
};

// could an airline be flying one of these?
static int airliner(const char *t) {
  char a = t[0], b = t[1], c = t[2], d = t[3];
  if (a == 'A' && b >= '0' && b <= '9') {
    return b == '3' ||
           (d == 'N' && ((b == '1' && c == '9') || b == '2')); // not the A109, A139 and other helicopters
  }
  if (a == 'B' && b >= '0' && b <= '9') {
    return b == '7' || (b == '3' && d == 'M') || !strcmp(t, "B190"); // not the B350, B06 or B407
  }
  if (a == 'E' && b >= '0' && b <= '9') {
    return b == '1' || b == '7' || (b == '2' && c == '9') ||
           !strcmp(t, "E45X"); // not the Phenoms, Praetors and Legacys
  }
  return starts(t, "BCS") || starts(t, "CRJ") || starts(t, "DH8") || starts(t, "AT4") || starts(t, "AT7") ||
         starts(t, "MD") || starts(t, "DC") || among("C919 F70 F100 SF34 SB20 SU95 RJ85 RJ1H D328", t);
}

// Puts a wrong type right, or blanks it if it can't be true and the real one isn't known. Gives back 1 if it
// changed something.
int pw_fix_type(PwFlight *f) {
  const char *c = f->callsign;
  if (!f->type[0]) {
    return 0;
  }
  for (unsigned i = 0; i < sizeof HANDED / sizeof *HANDED; i++) {
    if (!strcmp(f->reg, HANDED[i].reg) && !strcmp(f->type, HANDED[i].was)) {
      strcpy(f->type, HANDED[i].now);
      return 1;
    }
  }
  char al[4] = {c[0], c[0] ? c[1] : 0, c[0] && c[1] ? c[2] : 0, 0};
  if (strlen(al) < 3 || c[3] < '0' || c[3] > '9') {
    return 0;
  }
  // passenger airlines and Cargojet. FedEx, UPS and the charter companies do fly small ones
  if (!among("ACA JZA ROU WJA WEN POE PTR TSC FLE CJT DAL EDV UAL AAL SWA JBU ASA UAE DLH BAW AFR KLM", al) ||
      airliner(f->type)) {
    return 0;
  }
  f->type[0] = 0;
  return 1;
}

int pw_size(const char *type) {
  if (isanta(type)) {
    return 51;
  }
  for (unsigned i = 0; i < sizeof SH / sizeof *SH; i++) {
    if (!strcmp(type, SH[i].code)) {
      return (int)(SH[i].len * SH[i].span);
    }
  }
  return 0;
}

const char *pw_type_name(const char *type) {
  if (isanta(type)) {
    return SANTA.name;
  }
  for (unsigned i = 0; i < sizeof SH / sizeof *SH; i++) {
    if (!strcmp(type, SH[i].code)) {
      return SH[i].name;
    }
  }
  return type;
}

void pw_init(uint16_t *fb, uint16_t *sky, void *work, void *sa, void *sb) {
  mkroof();
  FC = fb;
  FB = sky ? sky : fb;
  TX = (Tex *)work;
  TB = TX + 1;
  STR[0] = sa ? sa : (uint8_t *)work + PW_TEX_BYTES;
  STR[1] = sb ? sb : (uint8_t *)work + PW_TEX_BYTES + PW_STRIP_BYTES;
  {
    uint8_t *p = (uint8_t *)work + PW_TEX_BYTES + 2 * PW_STRIP_BYTES;
    V = (Vtx *)(void *)p;
    p += sizeof(Vtx) * MV;
    RM = (Rim *)(void *)p;
    p += sizeof(Rim) * MAXRIM;
    CL = (uint8_t (*)[64 * 160])(void *)p;
  }
  mkcloud();
  growcloud();
  nc = 0;
  backdrop();
  for (int r = 0; r < ROWS; r++) {
    int n = RN[r], w = r ? PW_SML_W : PW_BIG_W, gp = r ? U(2) : U(3),
        x0 = (PW_W - (n * w + (n - 1) * gp)) / 2;
    for (int i = 0; i < n; i++) {
      C[nc++] = (Cell){(int16_t)(x0 + i * (w + gp)), (int16_t)RYK(r), !r, (uint8_t)r, 0, 0, 0, 1, 0};
    }
  }
  for (int k = 0; k < 2; k++) {
    for (int i = 0; i < PW_SSW * PW_STRIP; i++) {
      ((int16_t *)(void *)(STR[k] + PW_SSW * PW_STRIP * 2))[i] = -32768;
    }
  }
  skyH = -9;
  mkrim();
  moved(2, PW_SKY, PW_H);
}

void pw_hour(float h) {
  HOUR = clampf(h, 0, 23.99f);
}

static void swap(const PwFlight *f) {
  if (gone) {
    gone = 0;
    have = 0;
  }
  F = *f;
  nL = livery(&F);
  nS = shape(&F);
  nd = F.heading >= 180 ? 1 : -1;
  pend = 1;
  bakerow = 0;
  zoomt = 0;
  tsw = T0;
}

void pw_page(const char *const *rows, const PwFlight *plane) {
  mode = 1;
  hold = 0;
  RIMC = 0;
  if (plane) {
    swap(plane);
  } else if (have && !gone) {
    gone = 1;
    tsw = T0;
    pend = 0;
  }
  for (int i = 0; i < ROWS; i++) {
    setrow(i, rows[i] ? rows[i] : "", T0);
  }
}

void pw_page_rows(const char *const *rows) {
  if (mode == 1) {
    for (int i = 0; i < ROWS; i++) {
      setrow(i, rows[i] ? rows[i] : "", T0);
    }
  }
}

void pw_weather(int k) {
  wx = k;
  skyH = -9;
}

void pw_show(const PwFlight *f) {
  mode = 0;
  swap(f);
  text(T0, 1);
}

static uint32_t DOTT;

static void undot(void) {
  for (int y = PW_H - U(28); y < PW_H - U(16); y++) {
    panelrow(y, PW_W / 4, PW_W - PW_W / 4);
  }
  moved(2, PW_H - U(28), PW_H - U(16));
  DOTN = 0;
}

void pw_dots(int i, int n) {
  undot();
  DOTN = n;
  DOTT = T0;
  for (int k = 0; k < n; k++) {
    int cx = PW_W / 2 + U(12) * (2 * k - n + 1) / 2, cy = PW_H - U(22), r = k == i ? U(4) : U(3);
    for (int y = -r; y <= r; y++) {
      for (int x = -r; x <= r; x++) {
        float d = r + .3f - sqrtf((float)(x * x + y * y));
        if (d > 0) {
          blend(FC + (cy + y) * PW_W + cx + x, k == i ? 0xffc21a : 0x7c8087, d > 1 ? 255 : (int)(d * 255));
        }
      }
    }
  }
}

void pw_look(void) {
  if (!mode && !hold) {
    hold = 1;
    tshow = T0;
    setrow(0, "LOOK UP", T0);
  }
}

void pw_update(const PwFlight *f) {
  if (mode) {
    return;
  }
  int nw = strcmp(F.from, f->from) || strcmp(F.to, f->to);
  int em = F.emerg != f->emerg;
  F = *f;
  text(T0, em);
  if (nw && !hold) {
    route(T0);
  }
}

void pw_zoom(void) {
  zoomt = zoomt > .5f ? 0 : 1;
}

void pw_drag(float dx) {
  yawd += dx * .012f * (dirn > 0 ? 1 : -1);
  tdrag = T0;
}

static Pt BL[110][3];
static int nbl, ymin, ymax;

static void plane_band(int k) {
  for (int lo; (lo = TAKE(&DEAL, PW_STRIP)) < ymax;) {
    int hi = lo + PW_STRIP < PW_SSH ? lo + PW_STRIP : PW_SSH;
    Band B = {PW_SSW,
              -1,
              PW_SSH,
              -1,
              lo,
              hi,
              (uint16_t *)(void *)STR[k],
              (int16_t *)(void *)(STR[k] + PW_SSW * PW_STRIP * 2)};
    for (int i = 0; i < nt; i++) {
      if (TY[i][1] >= lo && TY[i][0] < hi) {
        rast(P + TR[i][0], P + TR[i][1], P + TR[i][2], TP[i], &B);
      }
    }
    for (int i = 0; i < nbl; i++) {
      rast(BL[i], BL[i] + 1, BL[i] + 2, PRP, &B);
    }
    if (B.x1 >= B.x0 && B.y1 >= B.y0) {
      for (int y = B.y0 / 2; y <= B.y1 / 2; y++) {
        int x0 = B.x0 / 2, x1 = B.x1 / 2;
        uint32_t *z0 = (uint32_t *)(void *)(B.sz + (y * 2 - lo) * PW_SSW), *z1 = z0 + PW_SSW / 2;
        const uint16_t *c0 = B.sc + (y * 2 - lo) * PW_SSW, *c1 = c0 + PW_SSW;
        uint16_t *d = FB + y * PW_W;
        for (int x = x0; x <= x1; x++) {
          const uint32_t E = 0x80008000u;
          uint32_t a = z0[x], b = z1[x];
          if (a == E && b == E) {
            continue;
          }
          z0[x] = E;
          z1[x] = E;
          const uint16_t *p = c0 + x * 2, *q = c1 + x * 2;
          if ((a & 0xffff) != 0x8000 && a >> 16 != 0x8000 && (b & 0xffff) != 0x8000 &&
              b >> 16 != 0x8000) { // fully covered: average four samples
            uint32_t A = p[0], E1 = p[1], C = q[0], D = q[1], M = 0xf81f;
            uint32_t rb = (A & M) + (E1 & M) + (C & M) + (D & M) + 0x1002,
                     g = (A & 0x7e0) + (E1 & 0x7e0) + (C & 0x7e0) + (D & 0x7e0) + 0x40;
            d[x] = (uint16_t)((rb >> 2 & M) | (g >> 2 & 0x7e0));
            continue;
          }
          int n = 0, r = 0, g = 0, bl = 0;
          uint16_t zz[4] = {(uint16_t)a, (uint16_t)(a >> 16), (uint16_t)b, (uint16_t)(b >> 16)},
                   cc[4] = {p[0], p[1], q[0], q[1]};
          for (int i = 0; i < 4; i++) {
            if (zz[i] != 0x8000) {
              n++;
              r += cc[i] >> 11 << 3;
              g += (cc[i] >> 5 & 63) << 2;
              bl += (cc[i] & 31) << 3;
            }
          }
          blend(d + x, (uint32_t)(r / n) << 16 | (uint32_t)(g / n) << 8 | (uint32_t)(bl / n), n * 64);
        }
      }
    }
  }
}

static float GEAR; // 0 wheels up, 1 down

// one white streak, getting wider and fainter
static void trail(float x0, float y0, float x1, float y1, float w, float k) {
  float dx = x1 - x0;
  int st = dx < 0 ? -1 : 1;
  for (int X = (int)x0; X >= 0 && X < PW_W && (X - x1) * st < 0; X += st) {
    float t = (X - x0) / dx, y = y0 + (y1 - y0) * t, h = w * (.35f + t * 1.5f),
          a = k * clampf(t * 9, 0, 1) * (1 - t * .55f);
    for (int Y = (int)(y - h); Y <= y + h; Y++) {
      if (Y >= 0 && Y < PW_SKY) {
        float e = (Y + .5f - y) / h;
        if (e * e < 1) {
          blend(FB + Y * PW_W + X, CLOUD, (int)(a * (1 - e * e) * 255));
        }
      }
    }
  }
}

// ---- the ground: a skyline when the plane is low, and city lights far below when it's up high at night
enum { ROOFW = 360, ROOFH = 52 };

static uint8_t ROOF[2][ROOFW];                   // how tall the city is at each column, far and near
static uint16_t ROOFC[2][ROOFH], WINLIT, WINFAR; // its colours from the ground up
static float CITY = 1;                           // 1 the skyline is up, 0 it has sunk out of view

static void mkroof(void) {
  uint32_t s = 7;
  for (int k = 0; k < 2; k++) {
    for (int x = 0; x < ROOFW;) {
      s = s * 1103515245u + 12345u;
      uint32_t r = s >> 8;
      int w = (k ? 11 : 7) + r % 9;
      // downtown in the middle, houses and trees either side
      float d = 1 - fabsf(x - (k ? 120.f : 230.f)) / 95;
      int h = (k ? 5 : 9) + (r >> 5) % 6 + (int)(clampf(d, 0, 1) * ((r >> 9) % (k ? 27 : 33)));
      int spire = h > (k ? 22 : 28) && (r >> 15) % 2, step = (r >> 17) % 3;
      for (int i = 0; i < w && x < ROOFW; i++, x++) {
        int in = i < w - 1 - i ? i : w - 1 - i;
        ROOF[k][x] = (uint8_t)(h - (step == 1 && in < 2 ? 4 : 0) + (spire && i == w / 2 ? 8 : 0));
      }
    }
  }
}

static void mkground(const uint32_t *c) { // c: the sky's own three colours, so the city sits in the same haze
  for (int k = 0; k < 2; k++) {
    uint32_t body =
        mixc(mixc(c[2], 0x4a6078, k ? .52f : .26f), k ? 0x070a14 : 0x141b33, NIGHT * (k ? .96f : .85f));
    for (int y = 0; y < ROOFH; y++) {
      uint32_t q =
          mixc(mixc(body, c[2], .30f), body, (float)y / ROOFH + .25f > 1 ? 1 : (float)y / ROOFH + .25f);
      q = mixc(q, 0xffa050, NIGHT * (1 - smooth(0, 22, (float)y)) * (k ? .10f : .26f)); // street glow
      ROOFC[k][y] = pack(q >> 16, q >> 8 & 255, q & 255);
    }
  }
  WINLIT = pack(0xff, 0xcf, 0x7a);
  WINFAR = pack(0xb8, 0x90, 0x58);
}

static void skyline(uint32_t now, int y0, int y1) {
  int sink = (int)((1 - CITY) * ROOFH * PW_K), top = PW_SKY - ROOFH * PW_K + sink;
  int lit = (int)(smooth(.25f, 1, NIGHT) * 110); // the windows come on a few at a time
  int off[2] = {(int)(now / 900 % ROOFW), (int)(now / 420 % ROOFW)};
  for (int y = top > y0 ? top : y0; y < y1; y++) {
    int h = (PW_SKY - 1 - y + sink) / PW_K;
    uint16_t *o = FB + y * PW_W;
    for (int x = 0; x < PW_W; x++) {
      int b = dirn > 0 ? ROOFW - 1 - x / PW_K : x / PW_K; // it slides by the way the clouds do
      int n = (b + off[1]) % ROOFW, f = (b + off[0]) % ROOFW, k = ROOF[1][n] > h;
      if (!k && ROOF[0][f] <= h) {
        continue;
      }
      int q = k ? n : f;
      o[x] = ROOFC[k][h];
      if (lit && q % 3 == 1 && h % 4 > 1 && h > 2 && h < ROOF[k][q] - 1 &&
          ((uint32_t)(q * 7919 + (h / 4) * 104729 + k * 31) * 2654435761u >> 24) < (uint32_t)lit) {
        o[x] = k ? WINLIT : WINFAR;
      }
    }
  }
}

static void lights(uint32_t now, int y0, int y1) { // towns sliding by, from cruising height
  float k = smooth(.3f, .9f, NIGHT) * (1 - CITY) * (wx ? .35f : 1);
  int deep = U(58), top = PW_SKY - deep;
  if (k < .03f || y1 <= top) {
    return;
  }
  for (int y = top > y0 ? top : y0; y < y1; y++) { // dark land with a soft edge where it meets the sky
    int a = (int)(smooth(0, 40 * PW_K, (float)(y - top)) * k * 150);
    for (int x = 0; x < PW_W; x++) {
      blend(FB + y * PW_W + x, 0x060a16, a);
    }
  }
  uint32_t s = 11;
  for (int t = 0; t < 17; t++) {
    s = s * 1103515245u + 12345u;
    float far = (float)t / 16, cy = 10 + far * far * 42, span = 420, wide = 14 + far * 40,
          cx = fmodf((s >> 16) % 420 + now * .001f * (1.6f + far * 7), span) - 70;
    if (dirn < 0) {
      cx = 272 - cx;
    }
    for (int i = 0; i < 34; i++) {
      s = s * 1103515245u + 12345u;
      float a = (float)((s >> 16) % 628) * .01f, r = (float)((s >> 8) % 100) * .01f;
      int x = (int)((cx + cosf(a) * r * wide) * PW_K),
          y = top + (int)((cy + sinf(a) * r * wide * .16f) * PW_K);
      if (y < y0 || y >= y1 || y < top || x < 0 || x + PW_K > PW_W) {
        continue;
      }
      int al = (int)(k * (1.15f - r * .7f) * (110 + far * 130));
      for (int j = 0; j < (PW_K + 1) / 2; j++) {
        for (int q = 0; q < (PW_K + 1) / 2 && y + j < y1; q++) {
          blend(FB + (y + j) * PW_W + x + q, i % 7 ? 0xffb65c : 0xdfeaff, al > 255 ? 255 : al);
        }
      }
    }
  }
}

static void comet(uint32_t now, int y0, int y1) { // a shooting star, about once a minute
  uint32_t n = now / 53000, t = now % 53000;
  if (NIGHT < .7f || wx || t > 900 || !n) {
    return;
  }
  uint32_t s = n * 2654435761u;
  float x = 40 + s % 150, y = 12 + (s >> 9) % 50, d = s >> 20 & 1 ? 1 : -1, h = t * .15f;
  for (int i = 0; i < 34 * PW_K; i++) {
    float b = h - (float)i / PW_K;
    if (b < 0) {
      break;
    }
    int px = (int)((x + d * b) * PW_K), py = (int)((y + b * .45f) * PW_K);
    if (py >= y0 && py < y1 && px >= 0 && px < PW_W) {
      blend(FB + py * PW_W + px, 0xffffff, (int)((1 - i / (34.f * PW_K)) * (1 - t / 900.f) * 255));
    }
  }
}

static void sky_band(int core) {
  (void)core;
  uint32_t now = T0;
  for (int y0, y1; (y0 = TAKE(&DEAL, U(26))) < PW_SKY;) {
    y1 = y0 + U(26) < PW_SKY ? y0 + U(26) : PW_SKY;
    for (int y = y0; y < y1; y++) {
      uint32_t *r = (uint32_t *)(void *)(FB + y * PW_W), q[2];
      memcpy(q, skyrow[y], 8);
      for (int x = 0; x < PW_W / 2; x += 2) {
        r[x] = q[0];
        r[x + 1] = q[1];
      }
    }
    if (NIGHT > .3f) {
      uint32_t s = 99;
      for (int i = 0; i < 46; i++) {
        s = s * 1103515245u + 12345u;
        int x = U((int)((s >> 16) % 272));
        s = s * 1103515245u + 12345u;
        int y = U((int)((s >> 16) % (150 + PW_TALL)));
        if (y + PW_K < y0 || y >= y1) {
          continue;
        }
        float tw = .55f + .45f * sinf(now * .0012f + i * 1.7f);
        for (int j = 0; j < (PW_K + 1) / 2; j++) {
          for (int q = 0; q < (PW_K + 1) / 2; q++) {
            if (y + j >= y0 && y + j < y1) {
              blend(FB + (y + j) * PW_W + x + q, 0xffffff,
                    (int)(tw * (NIGHT - .3f) * 330 * (i % 5 ? .6f : 1)) & 255);
            }
          }
        }
      }
    }
    comet(now, y0, y1);
    sun(y0, y1);
    moon(y0, y1);
    lights(now, y0, y1);
    float s = now * .001f;
    int op = (int)(mixf(225, 120, NIGHT));
    for (int i = 0; i < 3; i++) {
      float sp = 9 + i * 3, w = 272 + 170;
      float x = fmodf(s * sp + i * 150, w);
      cloud(i, dirn > 0 ? x - 165 : 272 - x,
            8 + i * 34 + PW_TALL / 3 + (int)(smooth(.55f, 1, HIGH) * (116 - i * 26 + PW_TALL * .6f)),
            op * (5 + i) / 9, y0, y1);
    }
    if (wx) {
      for (int i = 0; i < 5; i++) {
        float w = 272 + 170;
        float x = fmodf(s * (6 + i * 2) + i * 97 + 40, w);
        cloud((i + 1) % 3, dirn > 0 ? x - 165 : 272 - x, -14 + (i * 47) % (120 + PW_TALL),
              wx == PW_FOG     ? 150
              : wx == PW_STORM ? 150
                               : 190,
              y0, y1);
      }
    }
    if (bolton) {
      bolt(y0, y1);
    }
    if (CITY > .02f) {
      skyline(now, y0, y1);
    }
  }
}

static uint32_t VC;
static int VA;

static void veil(int k) {
  for (int i = k ? PW_W * PW_SKY / 2 : 0, n = k ? PW_W * PW_SKY : PW_W * PW_SKY / 2; i < n; i++) {
    blend(FB + i, VC, VA);
  }
} // one colour over the whole sky

void pw_tick(uint32_t now) {
  T0 = now;
  if (listed) {
    return;
  }
  if (SALT < -90) {
    DAY = HOUR;
  }
  GOLDEN = SALT < -90 ? 0
                      : clampf(1 - fabsf(SALT - 3) / 9, 0, 1) * (wx == PW_CLEAR   ? 1
                                                                 : wx == PW_CLOUD ? .4f
                                                                                  : 0);
  int alt = mode == 0 && nS && !isanta(F.type) ? F.alt_ft : 0; // 0: not a plane that's up there right now
  HIGH += ((alt > 0 ? clampf(alt / 38000.f, 0, 1) : .3f) - HIGH) * .05f;
  CITY += ((alt < 14000 ? 1.f : 0.f) - CITY) * .04f;
  if (skyH != DAY || fabsf(skyHigh - HIGH) > .012f) {
    mksky();
  }
  storm(now);
  {
    float t = wx == PW_CLEAR ? 1 : wx == PW_CLOUD ? .45f : 0;
    MDIM += (t - MDIM) * .06f;
    if (MDIM < .004f && t == 0) {
      MDIM = 0;
    }
  }
  DEAL = 0;
  RUN(sky_band);
  float s = now * .001f;
  if (gone && now - tsw > 900) {
    have = gone = 0;
  }
  float tr = (now - tsw) * .001f, off = 0;
  if (pend) {
    float t = have ? tr / .8f : 1; // paint a little each frame, and only swap planes once it's all dry
    {
      const Shape *oS = S;
      const Livery *oL = L;
      char oR[12];
      float oD = DIRN;
      memcpy(oR, REG, sizeof REG);
      S = nS;
      L = nL;
      DIRN = nd;
      memcpy(REG, F.reg, sizeof REG);
      REG[11] = 0;
      bake(U(26));
      S = oS;
      L = oL;
      DIRN = oD;
      memcpy(REG, oR, sizeof REG);
    }
    if (t >= 1 && bakerow >= BAKEROWS) {
      Tex *x = TX;
      TX = TB;
      TB = x;
      S = nS;
      L = nL;
      memcpy(REG, F.reg, sizeof REG);
      REG[11] = 0;
      dirn = nd;
      build();
      pend = 0;
      have = 1;
      tsw = now;
      tr = 0;
      yawd = yawv = 0;
      off = 1;
    } else {
      off = -t * t;
    }
  }
  if (have) {
    if (gone && !pend) {
      off = -(tr / .8f) * (tr / .8f);
    } else if (!pend) {
      float t = clampf(tr / 1.5f, 0, 1);
      t = 1 - t;
      off = t * t * t;
    }
    if ((int32_t)(now - tdrag) > 1800) {
      yawd *= .94f;
    }
    float yaw = .50f + .16f * sinf(s * .42f) + yawd, pit = .27f + .04f * sinf(s * .31f),
          bank = .05f * sinf(s * .53f) - off * .12f;
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pit), sp = sinf(pit), cb = cosf(bank), sb = sinf(bank);
    float fit = U(462.f) / (S->len * .93f) * (.80f + .20f * clampf(S->len / 70, 0, 1)),
          wmax = U(462.f) / (S->span * .98f);
    if (fit > wmax) {
      fit = wmax;
    }
    DIRN = dirn;
    zoom += (zoomt - zoom) * .09f;
    fit *= (1 + 1.05f * zoom) * (1 - .13f * smooth(.6f, .95f, HIGH));
    float ox = PW_W + off * PW_W * 2.3f + zoom * PW_W * .80f * sinf(s * .38f),
          oy = U(222 + PW_TALL + 3.5f * sinf(s * .9f) + fabsf(off) * -18), cx = S->len * .49f,
          cyy = S->h * .42f;
    const float far_ = 60 / S->len, deep = 12000 / (S->len + S->span);
#define PROJ(X, Y, Z, o)                                                                                     \
  {                                                                                                          \
    float x_ = (X) - cx, y_ = (Y) - cyy, z_ = (Z);                                                           \
    float y1 = y_ * cb - z_ * sb, z1 = y_ * sb + z_ * cb;                                                    \
    float x2 = x_ * cy - z1 * sy, z2 = -x_ * sy * 1.f - z1 * cy; /* z2 toward viewer */                      \
    float y3 = y1 * cp - z2 * -sp * -1.f, z3 = z2 * cp + y1 * sp;                                            \
    float pk = 1 / (1 - z3 * .0035f * far_);                                                                 \
    o.x = x2 * fit * pk;                                                                                     \
    o.y = y3 * fit * pk;                                                                                     \
    o.z = z3 * deep;                                                                                         \
  }
    float side = dirn > 0 ? 1 : -1, lx = mixf(-.30f, clampf((SX_ - 136) / 60, -1, 1) * side * .72f, GOLDEN),
          ly = mixf(.82f, .42f, GOLDEN), lz = mixf(.48f, .55f, GOLDEN),
          hl = 1 / sqrtf(lx * lx + ly * ly + (lz + 1) * (lz + 1)), shine = 0, amb = mixf(.50f, .29f, NIGHT),
          dif = mixf(.62f, .30f, NIGHT);
    if (S->mount == SLEIGH) {
      amb = mixf(.55f, .46f, NIGHT);
      dif = mixf(.66f, .52f, NIGHT);
    } // he brings his own light
    int team = S->mount == SLEIGH, best = 0;
    for (int i = 0; i < nv; i++) {
      Vtx *v = V + i;
      Pt q;
      if (team) {
        float g = s * 7.5f - v->v, X = v->x + v->u * 1.4f * sinf(g),
              Y = v->y + (v->x < 9.3f ? .07f * sinf(g * .5f + v->x * .35f) : .05f * sinf(s * 2.3f));
        PROJ(X, Y, v->z, q);
      } else {
        PROJ(v->x, v->y, v->z, q);
      }
      float y1 = v->ny * cb - v->nz * sb, z1 = v->ny * sb + v->nz * cb, x2 = v->nx * cy - z1 * sy,
            z2 = -v->nx * sy - z1 * cy, y3 = y1 * cp - z2 * sp, z3 = z2 * cp + y1 * sp;
      float d = x2 * lx + y3 * ly + z3 * lz,
            sh = amb + dif * (d > 0 ? d : d * .25f) + (y3 < 0 ? -y3 * .10f : 0);
      if (NIGHT > .1f && !team && S->mount <= HIJET && S->len > 25 && v->x > S->len * .80f &&
          v->y > S->h * .42f) {
        sh += NIGHT * .52f; // lamps on the tailplane light up the airline's tail
      }
      if (!team) { // gloss: brightest where the light would bounce straight at you
        float g = (x2 * lx + y3 * ly + z3 * (lz + 1)) * hl;
        if (g > .90f) {
          sh += (g - .90f) * (i < fusV ? 3.4f : 2) * (1 - NIGHT * .7f) * (1 + GOLDEN);
        }
        if (i < fusV && g > shine) {
          shine = g;
          best = i;
        }
      }
      P[i] = (Pt){ox + (dirn > 0 ? q.x : -q.x), oy - q.y, q.z, sh, v->u, v->v};
    }
#define BLADE(X0, Y0, Z0, X1, Y1, Z1, X2, Y2, Z2)                                                            \
  {                                                                                                          \
    Pt t[3], q;                                                                                              \
    PROJ(X0, Y0, Z0, q);                                                                                     \
    t[0] = (Pt){ox + (dirn > 0 ? q.x : -q.x), oy - q.y, q.z, .9f, 0, 0};                                     \
    PROJ(X1, Y1, Z1, q);                                                                                     \
    t[1] = (Pt){ox + (dirn > 0 ? q.x : -q.x), oy - q.y, q.z, .9f, 0, 0};                                     \
    PROJ(X2, Y2, Z2, q);                                                                                     \
    t[2] = (Pt){ox + (dirn > 0 ? q.x : -q.x), oy - q.y, q.z, .9f, 0, 0};                                     \
    if (nbl < 110)                                                                                           \
      memcpy(BL[nbl++], t, sizeof t);                                                                        \
  }
    nbl = 0;
    int legs = S->mount <= HIJET, fixed = np == 1 && S->len < 9.6f; // little ones never tuck theirs in
    float down = legs && (fixed || (alt > 0 && alt < 3500 && F.vs < 200)) ? 1 : 0;
    GEAR = tr < .1f && off > .5f ? down : GEAR + (down - GEAR) * .05f;
    if (legs && GEAR > .02f) {
      float wr = S->h * (S->len > 50 ? .085f : .11f), bot = -S->h * (.5f + .36f * GEAR), sw = wr * .30f;
      for (int g = 0; g < 3; g++) {
        float gx = S->len * (!g                 ? .12f
                             : S->mount == REAR ? .58f
                             : np == 1          ? .38f
                                                : .50f),
              gz = !g ? 0 : (g == 1 ? 1 : -1) * S->w * .66f, gt = gz * .4f, gy = -S->h * .40f;
        BLADE(gx - sw, gy, gt, gx + sw, gy, gt, gx + sw, bot, gz);
        BLADE(gx - sw, gy, gt, gx + sw, bot, gz, gx - sw, bot, gz);
        int two = g && S->len > 44;
        for (int q = -two; q <= two; q += 2) {
          for (int h = 0; h < 6; h++) {
            float a = h * PI / 3, b = a + PI / 3, wx_ = gx + q * wr * 1.15f;
            BLADE(wx_, bot, gz, wx_ + cosf(a) * wr, bot + sinf(a) * wr, gz, wx_ + cosf(b) * wr,
                  bot + sinf(b) * wr, gz);
          }
        }
      }
    }
    {
      int nb = S->n ? 6 : 3;
      float w = S->n ? .13f : .16f;
      for (int k = 0; k < np; k++) {
        for (int e = PZ[k] > 0 ? -1 : 1; e <= 1; e += 2) {
          for (int b = 0; b < nb; b++) {
            float A = s * 21 + b * 2 * PI / nb;
            BLADE(PX[k], PY[k], e * PZ[k], PX[k], PY[k] + cosf(A - w) * propr,
                  e * PZ[k] + sinf(A - w) * propr, PX[k], PY[k] + cosf(A + w) * propr,
                  e * PZ[k] + sinf(A + w) * propr);
          }
        }
      }
    }
    if (rotr > 0) {
      for (int b = 0; b < 4; b++) {
        float A = s * 13 + b * PI / 2, c0 = cosf(A) * rotr, s0 = sinf(A) * rotr, w = .028f;
        BLADE(rotx, roty, 0, rotx + c0 - s0 * w, roty, s0 + c0 * w, rotx + c0 + s0 * w, roty, s0 - c0 * w);
      }
      float tr = rotr * .19f, tx = .97f * S->len, ty = S->h * .62f;
      for (int b = 0; b < 3; b++) {
        float A = s * 25 + b * 2 * PI / 3;
        BLADE(tx, ty, -.2f, tx + cosf(A - .16f) * tr, ty + sinf(A - .16f) * tr, -.2f,
              tx + cosf(A + .16f) * tr, ty + sinf(A + .16f) * tr, -.2f);
      }
    }
    {
      float lo = 1e9f, hi = -1e9f;
      for (int i = 0; i < nv; i++) {
        if (P[i].y < lo) {
          lo = P[i].y;
        }
        if (P[i].y > hi) {
          hi = P[i].y;
        }
      }
      // sort out which rows each triangle covers, and drop the ones facing away
      for (int i = 0; i < nt; i++) {
        const Pt *a = P + TR[i][0], *b = P + TR[i][1], *c = P + TR[i][2];
        int p = TP[i];
        float ar = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
        if ((p == FUS || p == FUSB || p == ENG || p == LIP) && (dirn > 0 ? ar : -ar) <= 0) {
          TY[i][0] = 32000;
          TY[i][1] = -32000;
          continue;
        }
        float y0 = fminf(a->y, fminf(b->y, c->y)), y1 = fmaxf(a->y, fmaxf(b->y, c->y));
        TY[i][0] = (int16_t)clampf(y0 - 1, -30000, 30000);
        TY[i][1] = (int16_t)clampf(y1 + 1, -30000, 30000);
      }
      for (int i = 0; i < nbl; i++) {
        for (int k = 0; k < 3; k++) {
          if (BL[i][k].y < lo) {
            lo = BL[i][k].y;
          }
          if (BL[i][k].y > hi) {
            hi = BL[i][k].y;
          }
        }
      }
      ymin = (int)clampf(lo - 2, 0, PW_SSH);
      ymax = (int)clampf(hi + 2, 0, PW_SSH);
    }
    int m = S->mount, jet = m == WING || m == REAR || m == HIJET;
    float ice = smooth(26000, 31000, (float)alt) * mixf(.80f, .34f, NIGHT) * (1 - fabsf(off));
    if (jet && ice > .02f) {
      float ez = m == REAR ? S->w * .8f : S->span * (S->n == 4 ? .24f : .165f);
      for (int e = 1; e >= -1; e -= 2) { // far side first
        Pt a, b;
        PROJ(S->len * (m == REAR ? .90f : .62f), -S->h * (m == REAR ? 0 : .42f), e * ez, a);
        PROJ(S->len * 3.2f, -S->h * .5f, e * ez, b);
        trail((ox + side * a.x) / 2, (oy - a.y) / 2, (ox + side * b.x) / 2, (oy - b.y) / 2,
              U(4.2f) * (1 + zoom), ice);
      }
    }
    DEAL = ymin / PW_STRIP * PW_STRIP;
    RUN(plane_band);
    // lights: red and green wingtips, blinking beacon and strobes
    Pt q;
    float lk = mixf(.45f, 1, NIGHT);
    uint32_t ph = now % 1300;
    if (team) {
      PROJ(NOSEX, NOSEY, 0, q);
      float ax = (ox + (dirn > 0 ? q.x : -q.x)) / 2, ay = (oy - q.y) / 2, p = .75f + .25f * sinf(s * 3);
      glow(ax, ay, 9 + 5 * zoom, 0xff2a1c, p * .62f);
      glow(ax, ay, 2.6f + 2 * zoom, 0xff6a50, 1); // guess who
      for (int i = 0; i < 34; i++) {
        uint32_t r = (uint32_t)(i + 5) * 2654435761u;
        float a = fmodf(s * .42f + (r & 1023) / 1024.f, 1), w = ((int)(r >> 10 & 255) - 128) / 128.f;
        PROJ(12.4f + a * 6.5f, .5f + w * .8f - a * 1.1f + .25f * sinf(s * 2 + i),
             ((int)(r >> 18 & 255) - 128) / 160.f, q);
        float x = (ox + (dirn > 0 ? q.x : -q.x)) / 2, y = (oy - q.y) / 2;
        if (y < PW_SKY - U(2)) {
          glow(x, y, 1.5f + 1.8f * (1 - a), i % 3 ? 0xffd860 : 0xffffff,
               (1 - a) * (.7f + .3f * sinf(s * 9 + i * 2)));
        }
      }
    } // stardust
    else {
      if (GOLDEN > .1f && shine > .97f) { // the sun catching the metal
        float g = GOLDEN * (.7f + .3f * sinf(s * 1.7f)) * (shine - .97f) * 33;
        glow(P[best].x / 2, P[best].y / 2, 9 + 4 * zoom, 0xffe2a8, g * .55f);
        glow(P[best].x / 2, P[best].y / 2, 3, 0xffffff, g);
      }
      if (legs && !fixed && GEAR > .3f) {
        for (int g = 0; g < 2; g++) {
          PROJ(S->len * (g ? .37f : .115f), -S->h * (g ? .22f : .62f), g ? -S->w * .8f : 0, q);
          float x = (ox + side * q.x) / 2, y = (oy - q.y) / 2, k = (GEAR - .3f) / .7f;
          glow(x, y, (g ? 9 : 7) + 6 * NIGHT + 4 * zoom, 0xfff0c8, k * mixf(.6f, .85f, NIGHT));
          glow(x, y, 2.4f + zoom, 0xffffff, k);
        }
      }
      PROJ(tipx, tipy, -tipz, q);
      float ax = (ox + (dirn > 0 ? q.x : -q.x)) / 2, ay = (oy - q.y) / 2;
      glow(ax, ay, 3, dirn > 0 ? 0xff4030 : 0x30ff70, lk);
      if (ph < 60 || (ph > 130 && ph < 190)) {
        glow(ax, ay, 8, 0xffffff, lk);
      }
      PROJ(S->len * .42f, topy * 1.03f, 0, q);
      if (ph > 600 && ph < 760) {
        glow((ox + (dirn > 0 ? q.x : -q.x)) / 2, (oy - q.y) / 2, 6, 0xff3020, lk);
      }
    }
  }
  if (mode == 0 && hold && (F.rare == 3 || F.emerg) && now - tshow > (F.emerg ? 5000u : 7000u)) {
    tshow = now;
    if (F.from[0] && F.to[0]) {
      static int al;
      al ^= 1;
      if (al) {
        route(now);
      } else {
        shout(now);
      }
    }
  }
  if (mode == 0 && hold && F.rare != 3 && !F.emerg && now - tshow > 3600) {
    hold = 0;
    route(now);
  }
  if (mode == 0 && have && !gone && now - tcity > 5000) {
    tcity = now;
    phase++;
    text(now, 0);
  }
  for (int i = 0; i < nc; i++) {
    if (C[i].left || C[i].dirty) {
      moved(2, C[i].y, C[i].y + (C[i].big ? PW_BIG_H : PW_SML_H));
    }
    cell(C + i, now);
  }
  if (DOTN && now - DOTT > 2200) {
    undot();
  }
  if (wx == PW_FOG) {
    VC = CLOUD;
    VA = 118;
    RUN(veil);
  }
  if (wx == PW_RAIN || wx == PW_STORM) {
    for (int i = 0; i < 95; i++) {
      uint32_t h = (uint32_t)(i + 1) * 2654435761u;
      float v = 300 + (h >> 24) * .9f;
      int y = (int)fmodf((h & 1023) + s * v, PW_SKY / PW_K + 20) - 20,
          x = (int)fmodf((h >> 10 & 1023) + 4000 - s * v * .28f * 0 + y * -.22f + 60, 272);
      for (int k = 0; k < U(11); k++) {
        for (int q = 0; q < (PW_K + 1) / 2; q++) {
          int Y = U(y) + k, X = U(x) - k / 4 + q;
          if (Y >= 0 && Y < PW_SKY && X >= 0 && X < PW_W) {
            blend(FB + Y * PW_W + X, 0xdfe9f2, 40 + k * 7 / PW_K);
          }
        }
      }
    }
    for (int i = 0; i < 26; i++) {
      uint32_t h = (uint32_t)(i + 7) * 2246822519u;
      float cyc = 7 + (h >> 28), p = fmodf(s + (h & 255) * .1f, cyc) / cyc;
      int x = (h >> 8) % 272;
      float y = ((h >> 16) & 127) + (p > .7f ? (p - .7f) * (p - .7f) * 1500 : 0);
      if (y < PW_SKY / PW_K - 2) {
        glow(U(x), U(y), 2.6f, 0xffffff, .55f);
        glow(U(x + .8f), U(y + 1.2f), 1.8f, 0x41586e, .5f);
      }
    }
  }
  if (wx == PW_SNOW) {
    for (int i = 0; i < 130; i++) {
      uint32_t h = (uint32_t)(i + 3) * 2654435761u;
      float z = .45f + (h >> 28) / 12.f, y = fmodf((h & 1023) + s * (18 + z * 26), PW_SKY / PW_K + 6) - 3,
            x = fmodf((h >> 10 & 1023) + s * z * 9 + 7 * sinf(s * .8f + i), 272);
      glow(U(x), U(y), .9f + z, 0xffffff, .9f);
    }
  }
  if (FLASH > 0) {
    VC = 0xdfe7ff;
    VA = (int)(FLASH * 255);
    RUN(veil);
  }
  int me = mode == 0 && (F.flew[0] || F.fav) && !F.emerg, up = mode == 0 && (have || pend) && !gone;
  FLC = mode ? RIMC : F.fav ? 0xff5fa2 : 0xffc21a;
  ALC = F.emerg ? 0xff2414 : F.rare == 2 ? 0x9fe6ff : F.rare ? 0xff3b30 : 0x46e08c;
  drawrim(now, up, F.bearing, me || (mode && RIMC),
          mode == 0 && F.emerg ? 1
          : mode == 0 && (F.rare || F.lifer) && !me
              ? clampf(((F.rare == 2 ? 14000 : 9000) - (float)(now - tshow)) / 1500, 0, 1)
              : 0,
          up && F.rare == 3 && !F.emerg ? isanta(F.type) ? 2 : 1 : 0);
}

/* ---------- the window shade: laid over the finished picture on its way out ---------- */
static uint8_t SHL[PW_H];
static int SHE;

static inline uint16_t shgrey(int g) {
  int a = g >> 3;
  return (uint16_t)(a << 11 | ((a << 1 | a >> 4) - (g > 150)) << 5 | (g > 150 && a ? a - 1 : a));
} // same step on all three colours, so it doesn't go green or purple at night

static char SHT[16];
static uint8_t SHC[3] = {255, 255, 255}; // the shade's plastic: light grey unless told otherwise

void pw_shade_colour(int c) {
  static const uint8_t T[4][3] = {{255, 255, 255}, {255, 252, 240}, {186, 190, 197}, {92, 95, 101}};
  memcpy(SHC, T[c < 0 || c > 3 ? 0 : c], 3);
}

void pw_shade(float pos, const char *text) {
  SHE = (int)(clampf(pos, 0, 1) * PW_H + .5f);
  snprintf(SHT, sizeof SHT, "%s", text ? text : "");
  if (SHE <= 0) {
    return;
  }
  static float was = -1;
  if (fabsf(was - NIGHT) < .02f) {
    return;
  }
  was = NIGHT;
  float k = mixf(1, .40f, NIGHT);
  for (int q = 0; q < PW_H; q++) {
    int d = q / PW_K, g = d < 2    ? 120
                          : d < 4  ? 170
                          : d < 24 ? 236 - (d > 20 ? (d - 20) * 4 : 0)
                          : d < 26 ? 160
                          : d < 28 ? 232
                                   : 218; // lip, handle, groove, panel
    if (d >= 60 && (d - 60) % 26 < 2) {
      g = (d - 60) % 26 ? 226 : 200;
    }
    SHL[q] = (uint8_t)(g * k);
  }
}

uint16_t pw_shade_over(uint16_t v, int x, int y) {
  int d = SHE - 1 - y;
  if (d < 0) {
    if (d < -U(10)) {
      return v;
    }
    int k = (-d) * 20 / PW_K + 40;
    return (uint16_t)(((v >> 11) * k >> 8) << 11 | ((v >> 5 & 63) * k >> 8) << 5 | ((v & 31) * k >> 8));
  } // its shadow on the glass
  int e = x < PW_W / 2 ? x - inset[y] : PW_W - 1 - x - inset[y];
  if (e < 0) {
    return v;
  }
  int c = SHL[d];
  int k = e < U(12) ? 150 + e * 9 / PW_K : 256;
  if (d >= U(8) && d < U(17) && x > PW_W / 2 - U(38) && x < PW_W / 2 + U(38)) {
    k = k * (d >= U(15) ? 170 : d < U(10) ? 250 : 205) >> 8;
  } // finger grip
  if (d >= U(34) && d < U(34) + PW_TNY_H) {
    int n = (int)strlen(SHT), q = x - (PW_W - n * PW_TNY_W) / 2;
    if (q >= 0 && q < n * PW_TNY_W) {
      int g = PW_TNY[chi(SHT[q / PW_TNY_W]) * PW_TNY_W * PW_TNY_H + (U(34) - 1 + PW_TNY_H - d) * PW_TNY_W +
                     q % PW_TNY_W];
      k = k * (256 - (g * 110 >> 8)) >> 8;
    }
  }
  int g = c * k >> 8;
  if (SHC[0] == 255 && SHC[2] == 255) {
    return shgrey(g);
  }
  int r5 = g * SHC[0] >> 11, g5 = g * SHC[1] >> 11, b5 = g * SHC[2] >> 11;
  return (uint16_t)(r5 << 11 | (g5 << 1 | g5 >> 4) << 5 | b5);
} // green stepped like the other two, so a dim shade doesn't turn green

// Where the shade is, ms after it starts moving. It sticks partway, like they all do. Gives exactly 1 or 0
// once it's done.
float pw_shade_move(int closing, float from, uint32_t ms) {
  float t = (float)ms, a;
  if (closing) {
    if (from > .02f) {
      a = clampf(t / 380, 0, 1);
      return a >= 1 ? 1 : fminf(from + (1 - from) * a * a, .998f);
    }
    if (t < 520) {
      a = t / 520;
      return .41f * (1 - (1 - a) * (1 - a));
    }
    if (t < 1120) {
      a = (t - 520) / 600;
      return .41f - .03f * sinf(a * PI * 3) * (1 - a * .4f);
    }
    if (t < 1370) {
      a = (t - 1120) / 250;
      return .41f + .588f * a * a;
    }
    if (t < 1560) {
      a = (t - 1370) / 190;
      return .998f - .045f * sinf(a * PI);
    }
    return 1;
  }
  if (from < .98f) {
    a = clampf(t / 300, 0, 1);
    return a >= 1 ? 0 : fmaxf(from * (1 - a) * (1 - a), .002f);
  }
  if (t < 160) {
    return 1 - .02f * sinf(t / 160 * PI);
  }
  if (t < 460) {
    a = (t - 160) / 300;
    return 1 - .79f * (1 - (1 - a) * (1 - a));
  }
  if (t < 760) {
    a = (t - 460) / 300;
    return .21f + .02f * sinf(a * PI * 2);
  }
  if (t < 960) {
    a = (t - 760) / 200;
    return fmaxf(.21f * (1 - a * a), .002f);
  }
  return 0;
}

/* ---------- the logbook: a page of green ledger paper filled in by hand ---------- */
static int pw_width(const uint8_t *W, const char *s) {
  int w = 0;
  for (; *s; s++) {
    int c = *s >= 'a' && *s <= 'z' ? *s - 32 : *s;
    w += W[c < 32 || c > 95 ? 0 : c - 32];
  }
  return w;
}

static void ink(int hand, int x, int y, const char *s, uint32_t col, int k, int tight) {
  const uint8_t *W = hand ? PW_HND_W : PW_LAB_W, *D = hand ? PW_HND : PW_LAB;
  const PW_FOFF *O = hand ? PW_HND_O : PW_LAB_O;
  int h = hand ? PW_HND_H : PW_LAB_H;
  for (; *s; s++) {
    int c = *s >= 'a' && *s <= 'z' ? *s - 32 : *s;
    c = c < 32 || c > 95 ? 0 : c - 32;
    int w = W[c] + U(3);
    const uint8_t *g = D + O[c];
    for (int j = 0; j < h; j++) {
      for (int i = 0; i < w; i++) {
        int a = g[j * w + i] * k >> 8, X = x + i - PW_K, Y = y + j;
        if (a && Y >= 0 && Y < PW_H && X >= inset[Y] && X < PW_W - inset[Y]) {
          blend(at(X, Y), col, a);
        }
      }
    }
    x += W[c] - tight;
  }
}

#define LTOP U(96)
#define LROW U(25)
#define LFOOT (LTOP + LROW * PW_LOG_ROWS)
static const uint32_t GRN = 0x2f5a3c, RUL = 0x7fa87a, PEN = 0x1c2f72, REDINK = 0xb3261e;
static int logtab;
static const int LX[3][7] = {{8, 59, 101, 160, 195, 229, 264},
                             {8, 59, 101, 160, 204, 264, 264},
                             {8, 40, 91, 133, 221, 262, 264}}; // column edges
static const char *const LH[3][6] = {{"DATE", "TYPE", "IDENT", "FROM", "TO", "HOURS"},
                                     {"FIRST", "TYPE", "IDENT", "TIMES", "LAST SEEN", ""},
                                     {"NO.", "FIRST", "TYPE", "AIRCRAFT", "PLANES", ""}};

static void bar(int x0, int y0, int x1, int y1, uint32_t c, int a) {
  for (int y = y0; y < y1; y++) {
    for (int x = x0 < inset[y] ? inset[y] : x0; x < x1 && x < PW_W - inset[y]; x++) {
      blend(at(x, y), c, a);
    }
  }
}

static int labw(const char *s) {
  return pw_width(PW_LAB_W, s);
}

// The paper, the title and the cut-out tabs. Every other row is shaded between y0 and y1.
static void sheet(int t, int y0, int y1) {
  listed = -1;
  logtab = t;
  for (int y = 0; y < PW_H; y++) {
    for (int x = 0; x < PW_W; x++) {
      int r = (y - y0) / LROW,
          g = y < U(36)                    ? 0
              : y >= y0 && y < y1 && r & 1 ? 2
                                           : 1,
          n = (int)(((uint32_t)(x * 7919 + y * 104729) * 2654435761u) >> 30); // a little grain in the paper
      *at(x, y) = x < inset[y] || x >= PW_W - inset[y] ? 0
                  : g == 0                             ? pack(38, 72, 50)
                  : g == 1                             ? pack(233 - n, 239 - n, 218 - n * 2)
                                                       : pack(219 - n, 230 - n, 199 - n * 2);
    }
  }
  if (t > 3) {
    return; // not the logbook, so no title or tabs
  }
  tiny((PW_W - 10 * PW_TNY_W) / 2, U(11), "FLYING LOG", 0xe6d9a2);
  static const char *const TN[4] = {"MY FLIGHTS", "SPOTTED", "LIFE LIST", "MAP"};
  static const int TX4[5] = {15, 85, 145, 205, 258};
  for (int i = 0; i < 4; i++) {
    int x0 = U(TX4[i]), x1 = U(TX4[i + 1] - 4);
    if (i != t) {
      bar(x0, U(40), x1, U(62), 0x8fb088, 150);
    } else {
      bar(x0, U(38), x1, U(40), GRN, 255);
    }
    ink(0, (x0 + x1 - labw(TN[i])) / 2, U(44), TN[i], i == t ? GRN : 0x3f6a4a, 255, 0);
  }
  bar(0, U(62), PW_W, U(63), GRN, 255);
}

static void turner(int page, int pages) {
  char b[24];
  snprintf(b, sizeof b, "PAGE %d OF %d", page + 1, pages);
  int w = labw(b);
  ink(0, (PW_W - w) / 2, PW_H - U(34), b, GRN, 255, 0);
  if (page > 0) {
    ink(0, (PW_W - w) / 2 - U(22), PW_H - U(34), "<", GRN, 255, 0);
  }
  if (page + 1 < pages) {
    ink(0, (PW_W + w) / 2 + U(14), PW_H - U(34), ">", GRN, 255, 0);
  }
}

void pw_log(const PwLog *L) {
  int t = L->tab < 0 || L->tab > 2 ? 0 : L->tab;
  sheet(t, LTOP, LFOOT);
  bar(0, LTOP - U(1), PW_W, LTOP, GRN, 255);
  int nc = t ? 5 : 6;
  for (int c = 0; c < nc; c++) {
    int on = c == L->sort, cx = (U(LX[t][c]) + U(LX[t][c + 1])) / 2;
    if (on) {
      bar(c ? U(LX[t][c]) : 0, U(63), c == nc - 1 ? PW_W : U(LX[t][c + 1]), LTOP - U(1), 0x8fb088, 120);
    }
    ink(0, cx - labw(LH[t][c]) / 2, on ? U(66) : U(71), LH[t][c], GRN, 255, 0);
    if (on) {
      for (int j = 0; j < U(5); j++) {
        int w = L->down ? U(5) - 1 - j : j;
        bar(cx - w, U(84) + j, cx + w + 1, U(84) + j + 1, REDINK, 255);
      } // points up for A to Z, oldest or smallest first
    }
    if (c) {
      bar(U(LX[t][c]) - U(1), U(63), U(LX[t][c]), LFOOT, c == 1 ? GRN : RUL, c == 1 ? 150 : 255);
    }
  }
  bar(U(LX[t][1] + 1), U(63), U(LX[t][1] + 2), LFOOT, GRN, 150);
  for (int r = 0; r <= PW_LOG_ROWS; r++) {
    bar(0, LTOP + r * LROW - U(1), PW_W, LTOP + r * LROW, r == PW_LOG_ROWS ? GRN : RUL,
        r == PW_LOG_ROWS ? 255 : 200);
  }
  if ((L->page + t) % 3 == 1) {
    float cx = t == 1 ? 92 : 186, cy = 300;
    for (int y = U(240); y < U(362); y++) {
      for (int x = U((int)cx - 60); x < U((int)cx + 60); x++) {
        float dx = (float)x / PW_K - cx, dy = ((float)y / PW_K - cy) * 1.03f, d = sqrtf(dx * dx + dy * dy),
              a = 1 - fabsf(d - 45) / 2.6f, b = 1 - fabsf(d - 49) / 1.2f;
        float w = .65f + .35f * sinf(atan2f(dy, dx) * 3 + 1);
        a = (a > 0 ? a * 46 : 0) + (b > 0 ? b * 26 : 0);
        if (a > 0 && x >= 0 && x < PW_W) {
          blend(at(x, y), 0x7a5230, (int)(a * w));
        }
      }
    }
  } // somebody put their mug down
  for (int r = 0; r < L->rows && r < PW_LOG_ROWS; r++) {
    for (int c = 0; c < nc; c++) {
      const char *s = L->cell[r][c];
      if (!s || !*s) {
        continue;
      }
      uint32_t h =
          (uint32_t)(r * 31 + c * 17 + L->page * 7 + s[0] * 13 + (uint8_t)s[strlen(s) - 1]) * 2654435761u;
      int n = (int)strlen(s), w = pw_width(PW_HND_W, s), x0 = U(LX[t][c] + 3), x1 = U(LX[t][c + 1] - 2),
          q = w > x1 - x0 ? (w - (x1 - x0) + n - 1) / n : 0;
      w -= q * n;
      int x = (x0 + x1 - w) / 2 + (w < x1 - x0 - U(3) ? U((int)(h >> 30) - 1) : 0);
      ink(1, x, LTOP + r * LROW - U(2) + U((int)((h >> 20) % 3)), s, L->red[r] ? REDINK : PEN, 240, q);
    }
  }
  for (int i = 0; i < 3; i++) {
    int y = LFOOT + U(2 + i * 20);
    if (!L->foot[i][0]) {
      continue;
    }
    ink(0, U(t ? 84 : 104), y + U(3), L->foot[i][0], GRN, 255, 0);
    if (i < 2) {
      bar(U(t ? 80 : 100), y + U(19), U(264), y + U(20), RUL, 200);
    }
    int rt = PW_W - U(9) - OVER - inset[y + U(17)];
    if (rt > U(262)) {
      rt = U(262);
    }
    if (L->foot[i][1]) {
      ink(1, rt - pw_width(PW_HND_W, L->foot[i][1]), y - U(3), L->foot[i][1], PEN, 240, 0);
    }
  }
  for (int i = 0; i < 2; i++) {
    if (L->note[i]) {
      ink(1, (PW_W - pw_width(PW_HND_W, L->note[i])) / 2, LTOP + (3 + i) * LROW - U(1), L->note[i], PEN, 240,
          0);
    }
  }
  if (L->year && *L->year) {
    ink(0, U(24), LFOOT + U(5), "YEAR", GRN, 255, 0);
    ink(1, U(22), LFOOT + U(18), L->year, PEN, 240, 0);
    bar(U(20), LFOOT + U(42), U(66), LFOOT + U(43), RUL, 220);
  }
  turner(L->page, L->pages);
  moved(2, PW_SKY, PW_H);
}

// Headings reach down over the top line so there's a finger's worth to hit, and never turn the page.
int pw_log_hit(int x, int y) {
  x /= PW_K;
  y /= PW_K;
  if (y < 62) {
    return x < 83 ? 0 : x < 143 ? 1 : x < 203 ? 2 : 3;
  }
  if (logtab < 3 && y < 104) {
    int c = logtab ? 4 : 5;
    while (c > 0 && x < LX[logtab][c]) {
      c--;
    }
    return 10 + c;
  }
  return x < 136 ? 4 : 5;
}

int pw_log_row(int y) {
  int r = y < LTOP || y >= LFOOT ? -1 : (y - LTOP) / LROW;
  return r;
}

/* ---------- airports ---------- */
static const PwPort *port(const char *c) {
  if (!c || strlen(c) != 3) {
    return 0;
  }
  for (int i = 0; i < 3; i++) {
    if (c[i] < 'A' || c[i] > 'Z') {
      return 0;
    }
  }
  int id = (c[0] - 65) * 676 + (c[1] - 65) * 26 + c[2] - 65, a = 0, b = PW_PORTS - 1;
  while (a <= b) {
    int m = (a + b) / 2;
    if (PORT[m].id == id) {
      return PORT + m;
    }
    if (PORT[m].id < id) {
      a = m + 1;
    } else {
      b = m - 1;
    }
  }
  return 0;
}

int pw_airport(const char *c, float *la, float *lo) {
  const PwPort *p = port(c);
  if (!p) {
    return 0;
  }
  *la = p->la / 180.f;
  *lo = p->lo / 180.f;
  return 1;
}

static float gckm(const PwPort *p, const PwPort *q) {
  const float R = PI / 180 / 180;
  float a = p->la * R, b = q->la * R, s = sinf((b - a) / 2), t = sinf((q->lo - p->lo) * R / 2),
        h = s * s + cosf(a) * cosf(b) * t * t;
  return 12742 * asinf(sqrtf(h > 1 ? 1 : h));
}

float pw_airport_km(const char *f, const char *t) {
  const PwPort *p = port(f), *q = port(t);
  return p && q ? gckm(p, q) : 0;
}

static int32_t dayno(int y, int m, int d) {
  y -= m <= 2;
  int e = y / 400, o = y - e * 400, n = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return e * 146097 + o * 365 + o / 4 - o / 100 + n - 719468;
}

static int32_t sunday(int y, int m, int k) {
  int32_t d = dayno(y, m, k);
  return d + (10 - d % 7) % 7;
} // the first Sunday on or after that date

uint32_t pw_airport_utc(const char *c, uint32_t t) {
  const PwPort *p = port(c);
  if (!p) {
    return 0;
  }
  int32_t d = (int32_t)(t / 86400);
  int y = 1970 + (int)(d / 365.2425f);
  while (dayno(y + 1, 1, 1) <= d) {
    y++;
  }
  while (dayno(y, 1, 1) > d) {
    y--;
  }
  int s = 0;
  if (p->rule == 1) {
    s = d >= sunday(y, 3, 8) && d < sunday(y, 11, 1);
  } else if (p->rule == 2) {
    s = d >= sunday(y, 3, 25) && d < sunday(y, 10, 25);
  } else if (p->rule == 3) {
    s = d >= sunday(y, 10, 1) || d < sunday(y, 4, 1);
  }
  return t - (uint32_t)(p->tz * 900 + s * 3600);
}

static const Livery *carrier(const char *f) {
  int n = f[0] >= 'A' && f[0] <= 'Z' && f[1] >= 'A' && f[1] <= 'Z' && f[2] >= 'A' && f[2] <= 'Z' ? 3 : 2;
  if ((int)strlen(f) <= n || f[n] < '0' || f[n] > '9') {
    return 0;
  }
  for (unsigned i = 0; i < sizeof LV / sizeof *LV; i++) {
    if (!strncmp(f, n == 3 ? LV[i].icao : LV[i].iata, (size_t)n)) {
      return LV + i;
    }
  }
  for (unsigned i = 0; i < sizeof LV2 / sizeof *LV2; i++) {
    if ((n == 3 || LV2[i].iata[0]) && !strncmp(f, n == 3 ? LV2[i].icao : LV2[i].iata, (size_t)n)) {
      return LV2 + i;
    }
  }
  return 0;
}

const char *pw_airline_name(const char *f) {
  const Livery *l = carrier(f);
  return l ? l->name : "";
}

/* ---------- the map: every trip inked onto a chart ---------- */
#define MLEGS 1500
#define MPORTS 600
#define MLINES 120

typedef struct {
  char c[4];
  const PwPort *p;
  int n;
} Stop;

typedef struct {
  uint16_t a, b;
  int n;
} Leg;

typedef struct {
  char c[4];
  const char *name;
  int n;
} Line;

#define LANDN ((int)(sizeof LAND / sizeof *LAND))

typedef struct {
  Stop s[MPORTS];
  Leg l[MLEGS];
  Line k[MLINES];
  uint8_t lon[360];
  uint8_t m[PW_W * U(230 + PW_TALL)];
} Chart; // borrowed from the spare paint while nothing is being painted

_Static_assert(sizeof(Chart) <= sizeof(Tex), "no room to draw the map");
static int cX0, cY0, cW, cH;
static uint8_t *cM;

static float miller(float la) {
  return 1.25f * logf(tanf(PI / 4 + .4f * la * PI / 180)) * 180 / PI;
}

// one pen stroke, kept as "how much ink" so crossing lines don't get darker where they overlap
static void stroke(float x0, float y0, float x1, float y1, float w) {
  float dx = x1 - x0, dy = y1 - y0, l = dx * dx + dy * dy, r = w / 2 + 1;
  int a = (int)(fminf(x0, x1) - r), b = (int)(fmaxf(x0, x1) + r + 1), c = (int)(fminf(y0, y1) - r),
      d = (int)(fmaxf(y0, y1) + r + 1);
  if (a < 0) {
    a = 0;
  }
  if (c < 0) {
    c = 0;
  }
  if (b > cW) {
    b = cW;
  }
  if (d > cH) {
    d = cH;
  }
  for (int y = c; y < d; y++) {
    for (int x = a; x < b; x++) {
      float px = x + .5f - x0, py = y + .5f - y0, t = l > 0 ? clampf((px * dx + py * dy) / l, 0, 1) : 0,
            ex = px - t * dx, ey = py - t * dy, k = w / 2 + .5f - sqrtf(ex * ex + ey * ey);
      if (k <= 0) {
        continue;
      }
      int v = k >= 1 ? 255 : (int)(k * 255);
      uint8_t *m = cM + y * cW + x;
      if (*m < v) {
        *m = (uint8_t)v;
      }
    }
  }
}

static void soak(uint32_t c, int a) {
  for (int y = 0; y < cH; y++) {
    for (int x = 0; x < cW; x++) {
      int m = cM[y * cW + x], X = x + cX0, Y = y + cY0;
      if (m && X >= inset[Y] && X < PW_W - inset[Y]) {
        blend(at(X, Y), c, m * a / 255);
      }
    }
  }
  memset(cM, 0, (size_t)(cW * cH));
}

static void nums(char *o, size_t n, float v) {
  long k = lroundf(v);
  if (k >= 1000000) {
    snprintf(o, n, "%ld,%03ld,%03ld", k / 1000000, k / 1000 % 1000, k % 1000);
  } else if (k >= 1000) {
    snprintf(o, n, "%ld,%03ld", k / 1000, k % 1000);
  } else {
    snprintf(o, n, "%ld", k);
  }
}

static void entry(int y, int x0, int x1, const char *lab, const char *val) {
  ink(0, U(x0), y + U(6), lab, GRN, 255, 0);
  int w = pw_width(PW_HND_W, val), n = (int)strlen(val), room = U(x1 - x0 - 4) - labw(lab),
      q = n && w > room ? (w - room + n - 1) / n : 0;
  ink(1, U(x1) - w + q * n, y - U(1), val, PEN, 240, q);
}

#define SX(lo) (((lo) - cx) * k + cW / 2.f)
#define SY(y) ((cy - (y)) * k + cH / 2.f)

// the sea and the land, with cx and cy in the middle and k pixels to a degree
static void land(float cx, float cy, float k) {
  for (int y = cY0; y < cY0 + cH; y++) {
    for (int x = inset[y]; x < PW_W - inset[y]; x++) {
      blend(at(x, y), 0xb9d3d6, 150);
    }
  }
  // land: flip a bit wherever a coast crosses a row, then sweep along the row. Lakes flip it back.
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < LANDN;) {
      int np = LAND[i];
      const int16_t *q = LAND + i + 2;
      i += 2 + np * 2;
      float lo0 = 1e9f, lo1 = -1e9f, la0 = 1e9f, la1 = -1e9f;
      for (int j = 0; j < np; j++) {
        float o = q[j * 2] / 180.f, a = q[j * 2 + 1] / 180.f;
        if (o < lo0) {
          lo0 = o;
        }
        if (o > lo1) {
          lo1 = o;
        }
        if (a < la0) {
          la0 = a;
        }
        if (a > la1) {
          la1 = a;
        }
      }
      if (SY(miller(la1)) > cH || SY(miller(la0 < -80 ? -80 : la0)) < 0) {
        continue;
      }
      for (int w = -360; w <= 360; w += 360) {
        if (SX(lo0 + w) > cW || (pass && SX(lo1 + w) < 0) || SX(lo1 + w) < 0) {
          continue;
        }
        float px = SX(q[np * 2 - 2] / 180.f + w), py = SY(miller(q[np * 2 - 1] / 180.f));
        int pe = q[np * 2 - 2];
        for (int j = 0; j < np; j++) {
          float x = SX(q[j * 2] / 180.f + w), y = SY(miller(q[j * 2 + 1] / 180.f));
          int e = q[j * 2];
          if (pass) {
            if (!((e >= 32380 && pe >= 32380) || (e <= -32380 && pe <= -32380)) &&
                !((x < -4 && px < -4) || (x > cW + 4 && px > cW + 4) || (y < -4 && py < -4) ||
                  (y > cH + 4 && py > cH + 4))) {
              stroke(px, py, x, y, PW_K * .75f);
            }
          } else {
            float ax = px, ay = py, bx = x, by = y;
            if (ay > by) {
              float s = ax;
              ax = bx;
              bx = s;
              s = ay;
              ay = by;
              by = s;
            }
            int r0 = (int)ceilf(ay - .5f), r1 = (int)ceilf(by - .5f);
            if (r0 < 0) {
              r0 = 0;
            }
            if (r1 > cH) {
              r1 = cH;
            }
            for (int r = r0; r < r1; r++) {
              float X = ax + (bx - ax) * (r + .5f - ay) / (by - ay);
              int c = (int)ceilf(X - .5f);
              if (c < cW) {
                cM[r * cW + (c < 0 ? 0 : c)] ^= 255;
              }
            }
          }
          px = x;
          py = y;
          pe = e;
        }
      }
    }
    if (!pass) {
      for (int y = 0; y < cH; y++) {
        uint8_t f = 0;
        for (int x = 0; x < cW; x++) {
          f ^= cM[y * cW + x];
          cM[y * cW + x] = f;
        }
      }
    }
    soak(pass ? 0x6d8f66 : 0xe3e3c0, pass ? 210 : 255);
  }
}

// an airport's code, with a pale edge so it reads over anything
static void place(int x, int y, const char *code) {
  for (int d = 0; d < 8; d++) {
    static const int8_t O[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
    ink(0, x + O[d][0] * PW_K, y + O[d][1] * PW_K, code, 0xf2f1da, 150, 0);
  }
  ink(0, x, y, code, 0x16301f, 255, 0);
}

void pw_map(const PwHop *h, int n, int page) {
  Chart *G = (Chart *)(void *)TB;
  bakerow = 0;
  memset(G, 0, sizeof *G);
  int ns = 0, nl = 0, nk = 0, far = -1, mins = 0;
  float km = 0, best = 0;
  for (int i = 0; i < n; i++) {
    int e[2];
    for (int k = 0; k < 2; k++) {
      const char *c = k ? h[i].to : h[i].from;
      int j = -1;
      if (c[0]) {
        j = 0;
        while (j < ns && strcmp(G->s[j].c, c)) {
          j++;
        }
        if (j == ns) {
          if (ns == MPORTS) {
            j = -1;
          } else {
            memcpy(G->s[ns].c, c, 4);
            G->s[ns].c[3] = 0;
            G->s[ns++].p = port(c);
          }
        }
      }
      e[k] = j;
      if (j >= 0 && !(k && e[0] == j)) {
        G->s[j].n++;
      }
    }
    mins += h[i].min;
    if (e[0] >= 0 && e[1] >= 0 && e[0] != e[1] && G->s[e[0]].p && G->s[e[1]].p) {
      int a = e[0] < e[1] ? e[0] : e[1], b = e[0] + e[1] - a, j = 0;
      float d = gckm(G->s[a].p, G->s[b].p);
      km += d;
      if (d > best) {
        best = d;
        far = i;
      }
      while (j < nl && (G->l[j].a != a || G->l[j].b != b)) {
        j++;
      }
      if (j < nl) {
        G->l[j].n++;
      } else if (nl < MLEGS) {
        G->l[nl++] = (Leg){(uint16_t)a, (uint16_t)b, 1};
      }
    }
    const char *f = h[i].flight;
    if (f[0]) {
      const Livery *v = carrier(f);
      char c[4] = "";
      int m = f[0] >= 'A' && f[0] <= 'Z' && f[1] >= 'A' && f[1] <= 'Z' && f[2] >= 'A' && f[2] <= 'Z' ? 3 : 2;
      if (v && v->iata[0]) {
        memcpy(c, v->iata, 2);
        c[2] = 0;
      } else if ((int)strlen(f) > m && f[m] >= '0' && f[m] <= '9') {
        memcpy(c, f, (size_t)m);
        c[m] = 0;
      }
      if (c[0]) {
        int j = 0;
        while (j < nk && strcmp(G->k[j].c, c)) {
          j++;
        }
        if (j < nk) {
          G->k[j].n++;
        } else if (nk < MLINES) {
          memcpy(G->k[nk].c, c, 4);
          G->k[nk].name = v ? v->name : 0;
          if (v && !strcmp(c, "AC")) {
            G->k[nk].name = "AIR CANADA";
          }
          if (v && !strcmp(c, "DL")) {
            G->k[nk].name = "DELTA";
          }
          G->k[nk++].n = 1;
        }
      }
    }
  }
  char b[32], v[64];
  const char *un = PILOT ? "NM" : "KM";
  float uk = PILOT ? 1 / 1.852f : 1;
  if (page) {
    int y0 = U(96), rows = (PW_H - U(48) - y0) / LROW;
    sheet(3, y0, y0 + rows * LROW);
    bar(0, y0 - U(1), PW_W, y0, GRN, 255);
    const int mid = 112;
    bar(U(mid), U(63), U(mid) + U(1), y0 + rows * LROW, GRN, 150);
    bar(U(mid + 2), U(63), U(mid + 2) + U(1), y0 + rows * LROW, GRN, 150);
    for (int r = 0; r <= rows; r++) {
      bar(0, y0 + r * LROW - U(1), PW_W, y0 + r * LROW, RUL, 200);
    }
    ink(0, U(16), U(71), "AIRPORT", GRN, 255, 0);
    ink(0, U(mid - 6) - labw("FLIGHTS"), U(71), "FLIGHTS", GRN, 255, 0);
    ink(0, U(mid + 10), U(71), "AIRLINE", GRN, 255, 0);
    ink(0, U(256) - labw("FLIGHTS"), U(71), "FLIGHTS", GRN, 255, 0);
    for (int side = 0; side < 2; side++) {
      int tot = side ? nk : ns;
      for (int r = 0; r < rows && r < tot; r++) {
        int y = y0 + r * LROW - U(2), x0 = side ? mid + 10 : 18, x1 = side ? 254 : mid - 8;
        if (x0 < inset[y + U(20)] / PW_K + 8) {
          x0 = inset[y + U(20)] / PW_K + 8;
        }
        if (x1 > PW_W / PW_K - inset[y + U(20)] / PW_K - 8) {
          x1 = PW_W / PW_K - inset[y + U(20)] / PW_K - 8;
        }
        if (r == rows - 1 && tot > rows) {
          snprintf(b, sizeof b, "AND %d MORE", tot - r);
          ink(1, U(x0), y, b, PEN, 240, 0);
          break;
        }
        int m = -1;
        if (side) {
          for (int j = 0; j < nk; j++) {
            if (G->k[j].n > 0 && (m < 0 || G->k[j].n > G->k[m].n)) {
              m = j;
            }
          }
          snprintf(b, sizeof b, "%s", G->k[m].name ? G->k[m].name : G->k[m].c);
          snprintf(v, sizeof v, "%d", G->k[m].n);
          G->k[m].n = 0;
        } else {
          for (int j = 0; j < ns; j++) {
            if (G->s[j].n > 0 && (m < 0 || G->s[j].n > G->s[m].n)) {
              m = j;
            }
          }
          snprintf(b, sizeof b, "%s", G->s[m].c);
          snprintf(v, sizeof v, "%d", G->s[m].n);
          G->s[m].n = 0;
        }
        int w = pw_width(PW_HND_W, v);
        ink(1, U(x1) - w, y, v, PEN, 240, 0);
        int q = 0, nn = (int)strlen(b), bw = pw_width(PW_HND_W, b), room = U(x1 - x0 - 6) - w;
        if (bw > room) {
          q = (bw - room + nn - 1) / nn;
        }
        ink(1, U(x0), y, b, PEN, 240, q);
      }
    }
    if (!nk) {
      ink(1, U(mid + 10), y0 + U(23), "ADD FLIGHT NUMBERS", PEN, 150, U(1));
    }
    turner(1, 2);
    moved(2, PW_SKY, PW_H);
    return;
  }
  const int SR = 6;
  int y0 = PW_H - U(44) - SR * LROW;
  sheet(3, PW_H, PW_H);
  cX0 = 0;
  cY0 = U(63);
  cW = PW_W;
  cH = y0 - U(4) - cY0;
  if (cH > U(230 + PW_TALL)) {
    cH = U(230 + PW_TALL);
  }
  cM = G->m;
  // how much of the world to show: everything you've flown over, with the widest empty stretch of longitude
  // left out
  float ylo = 1e9f, yhi = -1e9f;
  int any = 0;
  const float RD = PI / 180;
#define PATH(q, ...)                                                                                         \
  {                                                                                                          \
    const PwPort *A = G->s[(q)->a].p, *B = G->s[(q)->b].p;                                                   \
    float a1 = A->la * RD / 180, o1 = A->lo * RD / 180, a2 = B->la * RD / 180, o2 = B->lo * RD / 180,        \
          D = gckm(A, B) / 6371, sD = sinf(D);                                                               \
    int N = 2 + (int)(D * 57.3f / 1.5f);                                                                     \
    if (sD < 1e-4f)                                                                                          \
      sD = 1e-4f;                                                                                            \
    for (int i = 0; i <= N; i++) {                                                                           \
      float t = (float)i / N, ka = sinf((1 - t) * D) / sD, kb = sinf(t * D) / sD,                            \
            X = ka * cosf(a1) * cosf(o1) + kb * cosf(a2) * cosf(o2),                                         \
            Y = ka * cosf(a1) * sinf(o1) + kb * cosf(a2) * sinf(o2), Z = ka * sinf(a1) + kb * sinf(a2),      \
            lo = atan2f(Y, X) / RD, la = atan2f(Z, sqrtf(X * X + Y * Y)) / RD;                               \
      __VA_ARGS__                                                                                            \
    }                                                                                                        \
  }
#define MARK(lo, la)                                                                                         \
  {                                                                                                          \
    int k = ((int)floorf(lo) + 540) % 360;                                                                   \
    G->lon[k] = 1;                                                                                           \
    float y = miller(la);                                                                                    \
    if (y < ylo)                                                                                             \
      ylo = y;                                                                                               \
    if (y > yhi)                                                                                             \
      yhi = y;                                                                                               \
    any = 1;                                                                                                 \
  }
  for (int i = 0; i < ns; i++) {
    if (G->s[i].p) {
      float la = G->s[i].p->la / 180.f, lo = G->s[i].p->lo / 180.f;
      MARK(lo, la)
    }
  }
  for (int i = 0; i < nl; i++) {
    float pl = 999;
    PATH(G->l + i, {
      MARK(lo, la) if (pl < 998) {
        float d = lo - pl;
        if (d > 180) {
          d -= 360;
        }
        if (d < -180) {
          d += 360;
        }
        for (float g = 0; fabsf(g) < fabsf(d); g += d > 0 ? .9f : -.9f) {
          int k = ((int)floorf(pl + g) + 900) % 360;
          G->lon[k] = 1;
        }
      }
      pl = lo;
    })
  }
  int gs = 170, gl = 0;
  if (any) {
    int run = 0;
    gl = 0;
    for (int i = 0; i < 720; i++) {
      if (G->lon[i % 360]) {
        run = 0;
      } else if (++run > gl && run <= 360) {
        gl = run;
        gs = i - run + 1;
      }
    }
  } else {
    ylo = miller(24);
    yhi = miller(60);
    gs = 130;
    gl = 290;
  } // nothing yet: show home
  float west = (gs + gl) % 360 - 180.f, wide = 360.f - gl;
  if (gl < 8) {
    west = -170;
    wide = 360;
  } // a gap that small isn't worth cutting at
  float xs = wide + fmaxf(6, wide * .13f), ys = yhi - ylo + fmaxf(5, (yhi - ylo) * .16f);
  if (xs < 16) {
    xs = 16;
  }
  if (xs > 360) {
    xs = 360;
  }
  float k = fminf(cW / xs, cH / ys), cx = west + wide / 2, cy = (ylo + yhi) / 2;
  if (k < cW / 360.f) {
    k = cW / 360.f;
  }
  float hh = cH / k / 2, top = miller(84), bot = miller(-60);
  if (hh * 2 < top - bot) {
    if (cy + hh > top) {
      cy = top - hh;
    }
    if (cy - hh < bot) {
      cy = bot + hh;
    }
  } else {
    cy = (top + bot) / 2;
  }
  land(cx, cy, k);
  // the trips, thicker the more often you've flown them
  for (int i = 0; i < nl; i++) {
    float px = 0, py = 0, pl = 0, w = PW_K * (1.05f + .42f * fminf(4, log2f((float)G->l[i].n)));
    PATH(G->l + i, {
      float o = lo;
      if (i) {
        while (o - pl > 180) {
          o -= 360;
        }
        while (o - pl < -180) {
          o += 360;
        }
      } else {
        while (o < west - 1) {
          o += 360;
        }
      }
      float x = SX(o), y = SY(miller(la));
      if (i) {
        for (int c = -1; c <= 1; c++) {
          float s = c * 360 * k;
          if (fmaxf(x, px) + s > -3 && fminf(x, px) + s < cW + 3) {
            stroke(px + s, py, x + s, y, w);
          }
        }
      }
      px = x;
      py = y;
      pl = o;
    })
  }
  soak(PEN, 215);
  // a dot for every airport, and its code wherever there's room, busiest first
  static int16_t R[64][4];
  int nr = 0;
  for (int i = 0; i < ns; i++) {
    if (G->s[i].p) {
      for (int c = -1; c <= 1; c++) {
        float x = SX(G->s[i].p->lo / 180.f + c * 360), y = SY(miller(G->s[i].p->la / 180.f));
        if (x > -3 && x < cW + 3) {
          stroke(x, y, x, y, PW_K * 4.6f);
        }
      }
    }
  }
  soak(0xfaf6e6, 255);
  for (int i = 0; i < ns; i++) {
    if (G->s[i].p) {
      for (int c = -1; c <= 1; c++) {
        float x = SX(G->s[i].p->lo / 180.f + c * 360), y = SY(miller(G->s[i].p->la / 180.f));
        if (x > -3 && x < cW + 3) {
          stroke(x, y, x, y, PW_K * 3.1f);
        }
      }
    }
  }
  soak(REDINK, 255);
  for (int r = 0; r < ns && nr < 40; r++) {
    int m = -1;
    for (int j = 0; j < ns; j++) {
      if (G->s[j].n > 0 && (m < 0 || G->s[j].n > G->s[m].n)) {
        m = j;
      }
    }
    if (m < 0) {
      break;
    }
    G->s[m].n = -G->s[m].n;
    const PwPort *p = G->s[m].p;
    if (!p) {
      continue;
    }
    float o = p->lo / 180.f;
    while (o < west - 1) {
      o += 360;
    }
    while (o > west + 361) {
      o -= 360;
    }
    int x = (int)SX(o), y = (int)SY(miller(p->la / 180.f)), w = labw(G->s[m].c), hgt = PW_LAB_H - U(3);
    const int P[8][2] = {{x + U(4), y - hgt / 2}, {x - U(4) - w, y - hgt / 2}, {x - w / 2, y - U(4) - hgt},
                         {x - w / 2, y + U(4)},   {x + U(3), y - U(2) - hgt},  {x - U(3) - w, y - U(2) - hgt},
                         {x + U(3), y + U(2)},    {x - U(3) - w, y + U(2)}};
    for (int q = 0; q < 8; q++) {
      int X = P[q][0], Y = P[q][1],
          ok = X >= inset[cY0 + (Y < 0 ? 0 : Y)] + U(3) &&
               X + w <= PW_W - inset[cY0 + (Y < 0 ? 0 : Y)] - U(3) && Y >= 0 && Y + hgt <= cH;
      for (int j = 0; j < nr && ok; j++) {
        if (X < R[j][2] && X + w > R[j][0] && Y < R[j][3] && Y + hgt > R[j][1]) {
          ok = 0;
        }
      }
      for (int j = 0; j < ns && ok && nr < 12; j++) {
        if (j != m && G->s[j].p) {
          float u = G->s[j].p->lo / 180.f;
          while (u < west - 1) {
            u += 360;
          }
          int dx = (int)SX(u), dy = (int)SY(miller(G->s[j].p->la / 180.f));
          if (dx > X - U(1) && dx < X + w + U(1) && dy > Y - U(1) && dy < Y + hgt) {
            ok = 0;
          }
        }
      }
      if (!ok) {
        continue;
      }
      R[nr][0] = (int16_t)X;
      R[nr][1] = (int16_t)Y;
      R[nr][2] = (int16_t)(X + w);
      R[nr++][3] = (int16_t)(Y + hgt);
      place(X, cY0 + Y - U(2), G->s[m].c);
      break;
    }
  }
  bar(0, cY0 + cH, PW_W, cY0 + cH + U(1), GRN, 255);
  for (int r = 1; r <= SR; r++) {
    bar(0, y0 + r * LROW - U(1), PW_W, y0 + r * LROW, RUL, 200);
  }
  bar(U(135), y0 - U(2), U(136), y0 + LROW * 2 - U(1), RUL, 220);
  snprintf(v, sizeof v, "%d", n);
  entry(y0, 14, 129, "FLIGHTS", v);
  snprintf(v, sizeof v, "%d.%d", (mins + 3) / 60, (mins + 3) % 60 / 6);
  entry(y0, 143, 258, "HOURS", v);
  snprintf(v, sizeof v, "%d", ns);
  entry(y0 + LROW, 14, 129, "AIRPORTS", v);
  snprintf(v, sizeof v, "%d", nk);
  entry(y0 + LROW, 143, 258, "AIRLINES", v);
  if (far >= 0) {
    nums(b, sizeof b, best * uk);
    snprintf(v, sizeof v, "%.3s TO %.3s  %s %s", h[far].from, h[far].to, b, un);
  } else {
    v[0] = 0;
  }
  entry(y0 + LROW * 2, 14, 258, "LONGEST", v);
  nums(b, sizeof b, km * uk);
  snprintf(v, sizeof v, "%s %s", b, un);
  entry(y0 + LROW * 3, 15, 257, "DISTANCE", v);
  snprintf(v, sizeof v, "%.2f", km / 40075.f);
  entry(y0 + LROW * 4, 16, 256, "LAPS AROUND THE EARTH", v);
  {
    int m = -1;
    for (int j = 0; j < nl; j++) {
      if (m < 0 || G->l[j].n > G->l[m].n) {
        m = j;
      }
    }
    if (m >= 0) {
      snprintf(v, sizeof v, "%s AND %s  X%d", G->s[G->l[m].a].c, G->s[G->l[m].b].c, G->l[m].n);
    } else {
      v[0] = 0;
    }
    entry(y0 + LROW * 5, 19, 253, "USUAL ROUTE", v);
  }
  turner(0, 2);
  moved(2, PW_SKY, PW_H);
}

/* ---------- your favourite plane ---------- */
#define FAV_FRESH 600u        // a look this recent counts as now
#define FAV_LOST (20 * 3600u) // out of touch this long and the flight it was on is over, one way or another
#define FAV_WATCH                                                                                            \
  1200u // looks come every two to five minutes. A gap longer than this means nobody was watching

int pw_airport_near(float lat, float lon, char iata[4], float max_km) {
  const float R = PI / 180;
  int best = -1;
  float bk = max_km, c = cosf(lat * R);
  iata[0] = 0;
  for (int i = 0; i < PW_PORTS; i++) {
    float dy = (PORT[i].la / 180.f - lat) * 111.2f;
    if (fabsf(dy) > bk) {
      continue;
    }
    float dx = PORT[i].lo / 180.f - lon;
    if (dx > 180) {
      dx -= 360;
    }
    if (dx < -180) {
      dx += 360;
    }
    dx *= 111.2f * c;
    float k = sqrtf(dx * dx + dy * dy);
    if (k <= bk) {
      bk = k;
      best = i;
    }
  }
  if (best < 0) {
    return 0;
  }
  int id = PORT[best].id;
  iata[0] = (char)(65 + id / 676);
  iata[1] = (char)(65 + id / 26 % 26);
  iata[2] = (char)(65 + id % 26);
  iata[3] = 0;
  return 1;
}

void pw_fav_set(PwFav *v, const char *reg) {
  char r[12];
  int n = 0;
  for (; reg && *reg && n < 10; reg++) {
    char c = *reg;
    if (c >= 'a' && c <= 'z') {
      c = (char)(c - 32);
    }
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == '-' && n)) {
      r[n++] = c;
    }
  }
  r[n] = 0;
  if (strncmp(v->reg, r, sizeof v->reg)) {
    memset(v, 0, sizeof *v);
    memcpy(v->reg, r, (size_t)n + 1);
  }
}

static int fav_plain(const char *a, const char *b) {
  for (;;) {
    while (*a == '-') {
      a++;
    }
    while (*b == '-') {
      b++;
    }
    if (*a != *b) {
      return 0;
    }
    if (!*a) {
      return 1;
    }
    a++;
    b++;
  }
} // the same letters, dashes aside: CGSAM is C-GSAM flying under its own name

int pw_fav_look(PwFav *v, const PwFlight *o, int air, float lat, float lon, uint32_t now) {
  if (!v->reg[0]) {
    return PW_FAV_SAME;
  }
  int known = v->seen != 0, lost = known && now - v->seen > FAV_LOST, ev = PW_FAV_SAME;
  int watching = v->looked && now - v->looked <= FAV_WATCH;
  v->looked = now; // if nobody has looked for a while, whatever it did in between is old news: note it, don't
                   // announce it
  if (!o) { // not on the list. If it went quiet low and close to an airport, it landed where nobody was
            // listening
    if (!known || !v->air || lost || now - v->seen <= 300 || v->alt_ft >= 10000 || !v->near[0]) {
      return PW_FAV_SAME;
    }
    v->air = 0;
    v->since = v->seen;
    v->alt_ft = v->kts = 0;
    v->from[0] = v->to[0] = 0;
    return watching ? PW_FAV_DOWN : PW_FAV_SAME;
  }
  air = air != 0;
  if (known && v->air != air) {
    if (watching && (air || !lost)) {
      ev = air ? PW_FAV_UP : PW_FAV_DOWN;
      v->since = now;
    } else {
      v->since = 0;
    }
  } // leaving counts however long it sat there. Otherwise it changed while nobody was looking, so nobody
    // knows when
  else if (known && v->air && lost) {
    v->since = 0; // days out of touch in the air: it landed somewhere in between
  }
  if (o->type[0]) {
    snprintf(v->type, sizeof v->type, "%s", o->type);
  }
  if (!air || strcmp(v->callsign, o->callsign)) {
    v->from[0] = v->to[0] = 0;
  }
  snprintf(v->callsign, sizeof v->callsign, "%s", o->callsign);
  v->lat = lat;
  v->lon = lon;
  v->alt_ft = air ? o->alt_ft : 0;
  v->kts = o->kts;
  v->air = (uint8_t)air;
  v->dir = air ? (uint8_t)(1 + ((o->heading % 360 + 360) % 360) / 2) : 0;
  v->seen = now;
  if (!air) {
    pw_airport_near(lat, lon, v->near, 8);
  } else if (v->alt_ft < 10000) {
    pw_airport_near(lat, lon, v->near, 40);
  } else {
    v->near[0] = 0;
  }
  return ev;
}

int pw_fav_wait(const PwFav *v, uint32_t now) {
  return !v->reg[0] ? 0 : v->seen && v->air && now - v->seen <= FAV_LOST ? 120 : 300;
}

static void fav_ago(char *o, int n, uint32_t s, int caps) {
  unsigned m = (unsigned)(s / 60), h = m / 60, d = m / 1440;
  if (d > 999) {
    d = 999;
  }
  if (m < 60) {
    snprintf(o, (size_t)n, caps ? "%u MIN AGO" : "%u min ago", m);
  } else if (h < 48) {
    snprintf(o, (size_t)n,
             caps ? (h == 1 ? "%u HOUR AGO" : "%u HOURS AGO") : (h == 1 ? "%u hour ago" : "%u hours ago"), h);
  } else {
    snprintf(o, (size_t)n, caps ? "%u DAYS AGO" : "%u days ago", d);
  }
}

static void fav_clock(char *o, uint32_t t, long off) {
  long l = ((long)(t % 86400) + off % 86400 + 86400) % 86400;
  snprintf(o, 8, "%02d:%02d", (int)(l / 3600), (int)(l / 60 % 60));
}

void pw_fav_rows(const PwFav *v, uint32_t now, long utc_off, int pilot, char rows[6][16]) {
  char (*r)[16] = rows;
  for (int i = 0; i < 6; i++) {
    r[i][0] = 0;
  }
  if (!v->reg[0]) {
    strcpy(r[0], "NO FAVE");
    return;
  }
  {
    int n = 0, tight = strlen(v->reg) > 7;
    for (const char *p = v->reg; *p && n < 7; p++) {
      if (!(tight && *p == '-')) {
        r[0][n++] = *p;
      }
    }
    r[0][n] = 0;
  } // long tails lose the dash to fit the big letters
  uint32_t age = v->seen ? now - v->seen : 0, ev = v->since ? now - v->since : 0;
  int fresh = v->seen && age < FAV_FRESH, flying = v->seen && v->air && age <= FAV_LOST,
      down = !v->air && v->since && ev < 12 * 3600;
  strcpy(r[1], v->since && ev < 900 ? v->air ? "JUST TOOK OFF" : "JUST LANDED" : "MY FAVOURITE");
  if (flying && v->callsign[0] && !fav_plain(v->callsign, v->reg)) {
    int sp = 14 - (int)strlen(v->callsign) - (int)strlen(v->type);
    snprintf(r[2], 15, "%s%*s%s", v->callsign, sp < 1 ? 1 : sp, "", v->type);
  } else if (v->type[0]) {
    snprintf(r[2], 15, "%s", pw_type_name(v->type));
  }
  if (!v->seen) {
    strcpy(r[3], "NOT SEEN YET");
    return;
  }
  if (flying) {
    strcpy(r[3], "IN THE AIR");
    unsigned m = (unsigned)(age / 60);
    if (!fresh) {
      snprintf(r[4], 14, m < 100 ? "NO SIGNAL %uM" : "NO SIGNAL %uH", m < 100 ? m : m / 60);
    } else if (pilot && v->alt_ft >= 18000) {
      snprintf(r[4], 14, "FL%03d   %3dKT", (int)((v->alt_ft + 50) / 100), (int)v->kts);
    } else {
      snprintf(r[4], 14, "%5dFT %3dKT", (int)v->alt_ft, (int)v->kts);
    }
    if (v->from[0] && v->to[0]) {
      snprintf(r[5], 13, "%s>%s", v->from, v->to);
    } else if (v->near[0]) {
      snprintf(r[5], 13, "NEAR %s", v->near);
    }
    return;
  }
  if (!v->air && (fresh || down)) {
    strcpy(r[3], "ON THE GROUND");
    if (v->near[0]) {
      snprintf(r[4], 14, "AT %s", v->near);
    }
    if (down) {
      char h[8];
      fav_clock(h, v->since, utc_off);
      snprintf(r[5], 13, "LANDED %s", h);
    }
    return;
  }
  strcpy(r[3], "LAST SEEN");
  if (v->near[0]) {
    snprintf(r[4], 14, v->air ? "NEAR %s" : "AT %s", v->near);
  } else {
    strcpy(r[4], v->air ? "IN THE AIR" : "ON THE GROUND");
  }
  fav_ago(r[5], 13, age, 1);
}

void pw_fav_say(const PwFav *v, uint32_t now, long utc_off, char *out, int n) {
  if (n < 1) {
    return;
  }
  out[0] = 0;
  if (!v->reg[0]) {
    return;
  }
  size_t N = (size_t)n;
  char a[24], h[8], at[12] = "";
  if (!v->seen) {
    snprintf(out, N, "Haven't seen %s yet. It looks every few minutes.", v->reg);
    return;
  }
  uint32_t age = now - v->seen, ev = v->since ? now - v->since : 0;
  int fresh = age < FAV_FRESH;
  fav_ago(a, sizeof a, age, 0);
  if (v->air && age <= FAV_LOST) {
    if (!fresh) {
      snprintf(out, N, "%s was in the air %s. No signal since.", v->reg, a);
    } else if (v->from[0] && v->to[0]) {
      snprintf(out, N, "%s is in the air at %d ft, %s to %s.", v->reg, (int)v->alt_ft, v->from, v->to);
    } else if (v->near[0]) {
      snprintf(out, N, "%s is in the air at %d ft, near %s.", v->reg, (int)v->alt_ft, v->near);
    } else {
      snprintf(out, N, "%s is in the air at %d ft.", v->reg, (int)v->alt_ft);
    }
    return;
  }
  if (v->near[0]) {
    snprintf(at, sizeof at, v->air ? " near %s" : " at %s", v->near);
  }
  if (!v->air && v->since && ev < 12 * 3600) {
    fav_clock(h, v->since, utc_off);
    snprintf(out, N, "%s landed%s at %s.", v->reg, at, h);
  } else if (!v->air && fresh) {
    snprintf(out, N, "%s is on the ground%s.", v->reg, at);
  } else {
    snprintf(out, N, "%s was last seen %s, %s%s.", v->reg, a, v->air ? "in the air" : "on the ground", at);
  }
}

/* ---------- your favourite plane on a map ---------- */
// The short way around the globe from the plane to an airport. With k at 0 it only measures how much map that
// needs.
static void fav_leg(const PwFav *v, const PwPort *p, float box[4], float cx, float cy, float k, float w) {
  const float RD = PI / 180;
  float a1 = v->lat * RD, o1 = v->lon * RD, a2 = p->la * RD / 180, o2 = p->lo * RD / 180,
        s = sinf((a2 - a1) / 2), t = sinf((o2 - o1) / 2),
        D = 2 * asinf(sqrtf(clampf(s * s + cosf(a1) * cosf(a2) * t * t, 0, 1))), sD = fmaxf(sinf(D), 1e-4f),
        px = v->lon, py = miller(v->lat);
  for (int i = 0, N = 2 + (int)(D * 38); i <= N; i++) {
    float f = (float)i / N, ka = sinf((1 - f) * D) / sD, kb = sinf(f * D) / sD,
          X = ka * cosf(a1) * cosf(o1) + kb * cosf(a2) * cosf(o2),
          Y = ka * cosf(a1) * sinf(o1) + kb * cosf(a2) * sinf(o2), Z = ka * sinf(a1) + kb * sinf(a2),
          x = atan2f(Y, X) / RD, y = miller(atan2f(Z, sqrtf(X * X + Y * Y)) / RD);
    x -= 360 * floorf((x - px) / 360 + .5f); // carry on across the date line
    if (k > 0) {
      stroke(SX(px), SY(py), SX(x), SY(y), w);
    }
    box[0] = fminf(box[0], x);
    box[1] = fmaxf(box[1], x);
    box[2] = fminf(box[2], y);
    box[3] = fmaxf(box[3], y);
    px = x;
    py = y;
  }
  if (k > 0) {
    soak(PEN, 215);
    for (int i = 0; i < 2; i++) {
      stroke(SX(px), SY(py), SX(px), SY(py), PW_K * (i ? 3.1f : 4.6f));
      soak(i ? REDINK : 0xfaf6e6, 255);
    }
  }
}

static void fav_name(const PwPort *p, const char *code, float ref, float cx, float cy, float k) {
  float o = p->lo / 180.f;
  o -= 360 * floorf((o - ref) / 360 + .5f);
  int w = labw(code), h = PW_LAB_H, gap = fabsf(o - ref) * k < U(14) ? U(12) : U(4), // clear of the plane
      x = (int)SX(o) + (o < cx ? -gap - w : gap),
      y = cY0 + (int)clampf(SY(miller(p->la / 180.f)) - h / 2.f, 0, (float)(cH - h));
  int edge = inset[y] > inset[y + h] ? inset[y] : inset[y + h];
  place((int)clampf((float)x, (float)(edge + U(3)), (float)(PW_W - edge - U(3) - w)), y, code);
}

void pw_fav_map(const PwFav *v, uint32_t now) {
  Chart *G = (Chart *)(void *)TB; // borrows the spare paint, like the logbook's map
  bakerow = 0;
  memset(G, 0, sizeof *G);
  const int SR = 6, y0 = PW_H - U(44) - SR * LROW;
  sheet(4, PW_H, PW_H);
  tiny((PW_W - (int)strlen(v->reg) * PW_TNY_W) / 2, U(12), v->reg, 0xe6d9a2);
  cX0 = 0;
  cY0 = U(38);
  cW = PW_W;
  cH = y0 - U(4) - cY0;
  if (cH > U(230 + PW_TALL)) {
    cH = U(230 + PW_TALL);
  }
  cM = G->m;
  uint32_t age = now - v->seen;
  int flying = v->air && age <= FAV_LOST;
  const PwPort *a = flying && v->from[0] && v->to[0] ? port(v->from) : 0, *b = a ? port(v->to) : 0;
  float mid = miller(v->lat), box[4] = {v->lon, v->lon, mid, mid};
  if (b) {
    fav_leg(v, a, box, 0, 0, 0, 0);
    fav_leg(v, b, box, 0, 0, 0, 0);
  }
  float xs = fmaxf((box[1] - box[0]) * 1.35f, b ? 8 : 26), ys = fmaxf((box[3] - box[2]) * 1.35f, 6),
        k = fmaxf(fminf(cW / fminf(xs, 360), cH / ys), cW / 360.f), cx = (box[0] + box[1]) / 2,
        half = cH / k / 2, top = miller(84), bot = miller(-60),
        cy = half * 2 < top - bot ? clampf((box[2] + box[3]) / 2, bot + half, top - half) : (top + bot) / 2;
  land(cx, cy, k);
  if (b) { // thick for what it's flown, thin for what's left
    fav_leg(v, b, box, cx, cy, k, PW_K * 1.1f);
    fav_leg(v, a, box, cx, cy, k, PW_K * 2.6f);
    fav_name(a, v->from, v->lon, cx, cy, k);
    fav_name(b, v->to, v->lon, cx, cy, k);
  } else if (v->near[0] && port(v->near)) {
    fav_name(port(v->near), v->near, v->lon, cx, cy, k);
  }
  float x = SX(v->lon), y = SY(mid), h = (v->dir - 1) * 2 * PI / 180, s = sinf(h), c = cosf(h);
  for (int i = 0; i < 2; i++) {
    float w = PW_K * (i ? 2.4f : 5.2f);
    if (!flying || !v->dir) {
      stroke(x, y, x, y, w + PW_K * 4);
    } else {
      static const int8_t P[5][4] = {
          {0, 8, 0, -7}, {0, 2, -8, -3}, {0, 2, 8, -3}, {0, -6, -3, -8}, {0, -6, 3, -8}};
      for (int j = 0; j < 5; j++) { // across, then forward
        const int8_t *q = P[j];
        stroke(x + (q[0] * c + q[1] * s) * PW_K, y + (q[0] * s - q[1] * c) * PW_K,
               x + (q[2] * c + q[3] * s) * PW_K, y + (q[2] * s - q[3] * c) * PW_K, w);
      }
    }
    soak(i ? 0xd8145f : 0xffffff, 255);
  }
  bar(0, cY0 + cH, PW_W, cY0 + cH + U(1), GRN, 255);
  for (int r = 1; r <= SR; r++) {
    bar(0, y0 + r * LROW - U(1), PW_W, y0 + r * LROW, RUL, 200);
  }
  char t[32], n[16];
  entry(y0, 14, 258, "PLANE", v->type[0] ? pw_type_name(v->type) : "UNKNOWN");
  entry(y0 + LROW, 14, 258, "FLIGHT", fav_plain(v->callsign, v->reg) ? "PRIVATE" : v->callsign);
  if (b) {
    snprintf(t, sizeof t, "%s TO %s", v->from, v->to);
  } else {
    snprintf(t, sizeof t, "%s", v->near[0] ? v->near : "UNKNOWN");
  }
  entry(y0 + LROW * 2, 14, 258, b ? "ROUTE" : flying ? "NEAR" : "AT", t);
  if (flying) {
    nums(n, sizeof n, (float)v->alt_ft);
    snprintf(t, sizeof t, "%s FT", n);
  }
  entry(y0 + LROW * 3, 15, 257, "HEIGHT", flying ? t : v->air ? "UNKNOWN" : "ON THE GROUND");
  if (b) {
    PwPort here = {0, (int16_t)(v->lat * 180), (int16_t)(v->lon * 180), 0, 0};
    nums(n, sizeof n, gckm(&here, b) / (PILOT ? 1.852f : 1));
    snprintf(t, sizeof t, "%s %s", n, PILOT ? "NM" : "KM");
  } else if (flying) {
    snprintf(t, sizeof t, "%d KT", (int)v->kts);
  } else {
    snprintf(t, sizeof t, "%.2f%c %.2f%c", fabsf(v->lat), v->lat < 0 ? 'S' : 'N', fabsf(v->lon),
             v->lon < 0 ? 'W' : 'E');
  }
  entry(y0 + LROW * 4, 16, 256, b ? "LEFT TO GO" : flying ? "SPEED" : "WHERE", t);
  fav_ago(t, sizeof t, age, 1);
  entry(y0 + LROW * 5, 19, 253, "SEEN", age < 60 ? "JUST NOW" : t);
  ink(0, (PW_W - labw("TAP TO GO BACK")) / 2, PW_H - U(34), "TAP TO GO BACK", GRN, 255, 0);
  moved(2, PW_SKY, PW_H);
}
