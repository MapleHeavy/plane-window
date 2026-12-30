// Things kept on the screen itself: your flights, every plane that's gone over, and every type you've ever
// spotted.
#pragma once
#include <LittleFS.h>
#include <esp_heap_caps.h>
#include "app.h"

struct Flown {
  uint32_t date;
  char reg[12], from[4], to[4], type[5], fl[8];
  uint16_t min;
}; // date = 20250704, min = minutes in the air, 0 if unknown, fl = flight number

#define MAXF 1500
static Flown *flown;
static int nFlown = 0; // oldest first
static volatile uint32_t bookRev =
    1; // goes up whenever the logbook changes behind the page you're looking at

struct Seen {
  char reg[12], type[5];
  uint8_t special;
  uint16_t count;
  uint32_t first, last;
}; // first and last = unix time

#define MAXS 4096
static Seen *seen;
static bool seenDirty = false;
static uint32_t seenSaved = 0;

struct Kind {
  char type[5], reg[12];
  uint8_t special;
  uint16_t planes;
  uint32_t first;
}; // the life list, in the order you got them

#define MAXK 400
static Kind *kinds;
static int nKind = 0;

static bool readAll(const char *name, void *to, size_t n) {
  File f = LittleFS.open(name, "r");
  if (!f) {
    return false;
  }
  bool ok = f.size() == n && f.read((uint8_t *)to, n) == n;
  f.close();
  return ok;
}

static bool writeAll(const char *name, const void *from,
                     size_t n) { // written beside the old one first, so a power cut can't lose both
  String tmp = String(name) + ".tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) {
    return false;
  }
  bool ok = f.write((const uint8_t *)from, n) == n;
  f.close();
  if (ok) {
    LittleFS.remove(name);
    LittleFS.rename(tmp, name);
  } else {
    LittleFS.remove(tmp);
  }
  return ok;
}

static void rescue(const char *name) {
  String tmp = String(name) + ".tmp";
  if (!LittleFS.exists(tmp)) {
    return;
  }
  if (LittleFS.exists(name)) {
    LittleFS.remove(tmp);
  } else {
    LittleFS.rename(tmp, name);
  }
} // power went out between the two steps above

// Planes spotted before their type was known to be wrong get the right one, and the life list follows. A type
// you only had by mistake comes off. Same rules as retype in book.js.
static bool retype() {
  bool any = false;
  PwFlight f;
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < MAXS;
         i++) { // first mark them all, so a wrong one can't stand in for another wrong one
      Seen &s = seen[i];
      if (!s.reg[0] || !s.type[0]) {
        continue;
      }
      memset(&f, 0, sizeof f);
      strlcpy(f.reg, s.reg, sizeof f.reg);
      strlcpy(f.type, s.type, sizeof f.type);
      if (!pw_fix_type(&f)) {
        continue;
      }
      any = true;
      if (!pass) {
        continue;
      }
      char was[5];
      strlcpy(was, s.type, sizeof was);
      strlcpy(s.type, f.type, sizeof s.type);
      for (int k = 0; k < nKind; k++) {
        if (!strcmp(kinds[k].type, was)) {
          Kind &q = kinds[k];
          Seen *next = nullptr;
          bool mine = !strcmp(q.reg, s.reg);
          if (q.planes) {
            q.planes--;
          }
          if (mine) {
            for (int j = 0; j < MAXS; j++) {
              if (seen[j].reg[0] && !strcmp(seen[j].type, was) && (!next || seen[j].first < next->first)) {
                PwFlight g;
                memset(&g, 0, sizeof g);
                strlcpy(g.reg, seen[j].reg, sizeof g.reg);
                strlcpy(g.type, was, sizeof g.type);
                if (!pw_fix_type(&g)) {
                  next = &seen[j];
                }
              }
            }
          }
          if (!q.planes || (mine && !next)) {
            memmove(kinds + k, kinds + k + 1, (nKind - k - 1) * sizeof(Kind));
            memset(&kinds[--nKind], 0, sizeof(Kind));
          } else if (mine) {
            strlcpy(q.reg, next->reg, sizeof q.reg);
            q.first = next->first;
          }
          break;
        }
      }
      Kind *q = nullptr;
      for (int k = 0; k < nKind && !q; k++) {
        if (!strcmp(kinds[k].type, s.type)) {
          q = &kinds[k];
        }
      }
      if (!q && nKind < MAXK) {
        q = &kinds[nKind++];
        memset(q, 0, sizeof *q);
        strlcpy(q->type, s.type, sizeof q->type);
        strlcpy(q->reg, s.reg, sizeof q->reg);
        q->first = s.first;
        q->planes = 1;
        q->special = s.special;
      } else if (q) {
        if (q->planes < 65535) {
          q->planes++;
        }
        if (s.first < q->first) {
          strlcpy(q->reg, s.reg, sizeof q->reg);
          q->first = s.first;
        }
      }
    }
  }
  if (any) {
    for (int i = 1; i < nKind; i++) {
      Kind t = kinds[i];
      int j = i;
      for (; j > 0 && kinds[j - 1].first > t.first; j--) {
        kinds[j] = kinds[j - 1];
      }
      kinds[j] = t;
    }
  }
  return any;
}

// The list of planes seen has room for 4096, mostly empty. Only the ones that are there get written, each
// with its place in the list, because the whole chip stops while it writes.
struct SeenAt {
  uint16_t at;
  Seen s;
};

// How both lists were laid out when a tail number stopped at 9 letters. Only read, then written the new way.
struct Seen9 {
  char reg[10], type[5];
  uint8_t special;
  uint16_t count;
  uint32_t first, last;

  Seen now() const {
    Seen s = {};
    memcpy(s.reg, reg, 9);
    memcpy(s.type, type, 4);
    s.special = special;
    s.count = count;
    s.first = first;
    s.last = last;
    return s;
  }
};

struct SeenAt9 {
  uint16_t at;
  Seen9 s;
};

struct Kind9 {
  char type[5], reg[10];
  uint8_t special;
  uint16_t planes;
  uint32_t first;
};

static void dropOld(const char *name) {
  if (LittleFS.exists(name)) {
    LittleFS.remove(name);
  }
}

static bool seenWrite() {
  SeenAt *b = (SeenAt *)heap_caps_calloc(MAXS, sizeof(SeenAt), MALLOC_CAP_SPIRAM);
  if (!b) {
    return false;
  }
  int n = 0;
  for (int i = 0; i < MAXS; i++) {
    if (seen[i].reg[0]) {
      b[n].at = i;
      b[n++].s = seen[i];
    }
  }
  bool ok = writeAll("/seen3.bin", b, n * sizeof(SeenAt));
  heap_caps_free(b);
  if (ok) {
    dropOld("/seen.bin");
    dropOld("/seen2.bin");
  }
  return ok;
}

static void seenRead() { // seen2.bin has the shorter tails, and seen.bin before it wrote all 4096
  memset(seen, 0, MAXS * sizeof(Seen));
  File f;
  if (LittleFS.exists("/seen3.bin") && (f = LittleFS.open("/seen3.bin", "r"))) {
    SeenAt e;
    while (f.read((uint8_t *)&e, sizeof e) == sizeof e) {
      if (e.at < MAXS) {
        seen[e.at] = e.s;
      }
    }
  } else if (LittleFS.exists("/seen2.bin") && (f = LittleFS.open("/seen2.bin", "r"))) {
    SeenAt9 e;
    while (f.read((uint8_t *)&e, sizeof e) == sizeof e) {
      if (e.at < MAXS) {
        seen[e.at] = e.s.now();
      }
    }
    seenDirty = true;
  } else if (LittleFS.exists("/seen.bin") && (f = LittleFS.open("/seen.bin", "r"))) {
    Seen9 e;
    for (int i = 0; i < MAXS && f.read((uint8_t *)&e, sizeof e) == sizeof e; i++) {
      seen[i] = e.now();
    }
    seenDirty = true;
  }
  if (f) {
    f.close();
  }
}

static bool kindWrite() {
  bool ok = writeAll("/types2.bin", kinds, MAXK * sizeof(Kind));
  if (ok) {
    dropOld("/types.bin");
  }
  return ok;
}

static void kindRead() { // types.bin has the shorter tails
  if (LittleFS.exists("/types2.bin") && readAll("/types2.bin", kinds, MAXK * sizeof(Kind))) {
    return;
  }
  memset(kinds, 0, MAXK * sizeof(Kind));
  File f;
  if (LittleFS.exists("/types.bin") && (f = LittleFS.open("/types.bin", "r"))) {
    Kind9 e;
    for (int i = 0; i < MAXK && f.read((uint8_t *)&e, sizeof e) == sizeof e; i++) {
      memcpy(kinds[i].type, e.type, 4);
      memcpy(kinds[i].reg, e.reg, 9);
      kinds[i].special = e.special;
      kinds[i].planes = e.planes;
      kinds[i].first = e.first;
    }
    f.close();
    seenDirty = true;
  }
}

static void storeBegin() {
  LittleFS.begin(true);
  for (const char *n : {"/flights.txt", "/seen.bin", "/seen2.bin", "/seen3.bin", "/types.bin", "/types2.bin"}) {
    rescue(n);
  }
  flown = (Flown *)heap_caps_calloc(MAXF, sizeof(Flown), MALLOC_CAP_SPIRAM);
  seen = (Seen *)heap_caps_calloc(MAXS, sizeof(Seen), MALLOC_CAP_SPIRAM);
  kinds = (Kind *)heap_caps_calloc(MAXK, sizeof(Kind), MALLOC_CAP_SPIRAM);
  if (!flown || !seen || !kinds) {
    return;
  }
  seenRead();
  kindRead();
  for (int i = 0; i < MAXS; i++) {
    seen[i].reg[11] = seen[i].type[4] = 0;
  }
  for (nKind = 0; nKind < MAXK && kinds[nKind].type[0]; nKind++) {
    kinds[nKind].type[4] = kinds[nKind].reg[11] = 0;
  }
  if (retype()) {
    seenDirty = true;
  }
}

static void seenSave(bool force) {
  if (!seenDirty || (!force && millis() - seenSaved < 60UL * 60000UL)) {
    return;
  }
  uint32_t t = millis();
  if (seenWrite() && kindWrite()) {
    seenDirty = false;
  }
  seenSaved = millis();
  Serial.printf("[store] saved what's been spotted in %lu ms\n", (unsigned long)(seenSaved - t));
}

// finds the entry for a tail number; when full, the plane not seen for longest gives up its spot nearby
static Seen *seenFind(const char *reg) {
  if (!reg[0] || !seen) {
    return nullptr;
  }
  uint32_t h = 2166136261u;
  for (const char *p = reg; *p; p++) {
    h = (h ^ (uint8_t)*p) * 16777619u;
  }
  Seen *old = nullptr;
  for (int i = 0; i < 24; i++) {
    Seen *s = &seen[(h + i) % MAXS];
    if (!strcmp(s->reg, reg)) {
      return s;
    }
    if (!s->reg[0]) {
      strlcpy(s->reg, reg, sizeof s->reg);
      return s;
    }
    if (!old || s->last < old->last) {
      old = s;
    }
  }
  memset(old, 0, sizeof *old);
  strlcpy(old->reg, reg, sizeof old->reg);
  return old;
}

static Kind *kindFind(const char *type) {
  for (int i = 0; i < nKind; i++) {
    if (!strcmp(kinds[i].type, type)) {
      return &kinds[i];
    }
  }
  return nullptr;
}

// each line: 20250704|C-SAMP|YHZ|YYZ|BCS3|140|AC615. Older files stop at the minutes.
static void keepChars(char *d, size_t n, const char *s, bool dash) {
  size_t i = 0;
  for (; *s && i < n - 1; s++) {
    char c = toupper((uint8_t)*s);
    if (isalnum((uint8_t)c) || (dash && c == '-' && i)) {
      d[i++] = c;
    }
  }
  d[i] = 0;
}

static char *field(char *&l) {
  static char none[1];
  char *f = strsep(&l, "|");
  none[0] = 0;
  return f ? f : none;
} // this chip's strsep gives back nothing at all for an empty field at the end

static bool flownRead(char *l, Flown &x) {
  char *c[7];
  int k = 0;
  while (k < 7 && l) {
    c[k++] = field(l);
  }
  if (k < 6) {
    return false;
  }
  memset(&x, 0, sizeof x);
  x.date = atol(c[0]);
  int mo = x.date / 100 % 100, d = x.date % 100;
  if (x.date < 19300101 || x.date > 21001231 || mo < 1 || mo > 12 || d < 1 || d > 31) {
    return false;
  }
  keepChars(x.reg, sizeof x.reg, c[1], true);
  keepChars(x.from, 4, c[2], false);
  keepChars(x.to, 4, c[3], false);
  keepChars(x.type, 5, c[4], false);
  x.min = constrain(atoi(c[5]), 0, 1500);
  if (k > 6) {
    keepChars(x.fl, sizeof x.fl, c[6], false);
  }
  return true;
}

static int flownLine(char *o, size_t n, const Flown &x) {
  return snprintf(o, n, "%lu|%s|%s|%s|%s|%d|%s\n", (unsigned long)x.date, x.reg, x.from, x.to, x.type, x.min,
                  x.fl);
}

static void flownLoad() {
  int n = 0;
  File f = LittleFS.open("/flights.txt", "r");
  size_t len = f ? f.size() : 0;
  char *b = (char *)heap_caps_malloc(len + 1, MALLOC_CAP_SPIRAM);
  Flown *t = (Flown *)heap_caps_calloc(MAXF, sizeof(Flown), MALLOC_CAP_SPIRAM);
  if (b && t) {
    len = f ? f.read((uint8_t *)b, len) : 0;
    b[len] = 0;
    char *rest = b;
    while (char *l = strsep(&rest, "\r\n")) {
      Flown x;
      if (n >= MAXF || !flownRead(l, x)) {
        continue;
      }
      int at = n++;
      while (at > 0 && t[at - 1].date > x.date) {
        t[at] = t[at - 1];
        at--;
      }
      t[at] = x;
    }
  } // already in order, unless someone edited it
  if (f) {
    f.close();
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  if (t) {
    memcpy(flown, t, MAXF * sizeof(Flown));
  }
  nFlown = n;
  bookRev = bookRev + 1;
  xSemaphoreGive(lock);
  heap_caps_free(b);
  heap_caps_free(t);
  Serial.printf("[store] %d flights\n", n);
}

static const Flown *flownFind(const char *reg, int *times) {
  const Flown *w = nullptr;
  *times = 0;
  if (reg[0]) {
    for (int i = 0; i < nFlown; i++) {
      if (!strcmp(flown[i].reg, reg)) {
        w = &flown[i];
        ++*times;
      }
    }
  }
  return w;
} // the latest one

// Everything as text, and back. Lines starting with a date are flights, S| is a plane seen, K| is a type on
// the life list.
static bool flownWrite(const char *b, size_t n) {
  File f = LittleFS.open("/flights.txt.tmp", "w");
  bool ok = f && f.write((const uint8_t *)b, n) == n;
  if (f) {
    f.close();
  }
  if (!ok) {
    LittleFS.remove("/flights.txt.tmp");
    return false;
  }
  LittleFS.remove("/flights.txt");
  return LittleFS.rename("/flights.txt.tmp", "/flights.txt");
}

static String flownText() {
  String o;
  char l[64];
  xSemaphoreTake(lock, portMAX_DELAY);
  o.reserve(nFlown * 46 + 1);
  for (int i = 0; i < nFlown; i++) {
    flownLine(l, sizeof l, flown[i]);
    o += l;
  }
  xSemaphoreGive(lock);
  return o;
}

static bool sameTrip(const Flown &a, const Flown &b) { // the same rules as book.js: blanks don't count
                                                       // against it, and a codeshare goes by the plane
  if (a.date != b.date) {
    return false;
  }
  auto off = [](const char *x, const char *y) {
    return x[0] && y[0] && strcmp(x, y);
  };
  auto on = [](const char *x, const char *y) {
    return x[0] && !strcmp(x, y);
  };
  if (off(a.from, b.from) || off(a.to, b.to)) {
    return false;
  }
  auto dig = [](const char *s) {
    if (strlen(s) > 2) {
      s += 2;
    }
    while (*s && !isdigit((uint8_t)*s)) {
      s++;
    }
    return atoi(s);
  };
  if (a.fl[0] && b.fl[0]) {
    return (dig(a.fl) == dig(b.fl) && a.fl[0] == b.fl[0]) ||
           (on(a.reg, b.reg) && on(a.from, b.from) && on(a.to, b.to));
  }
  return on(a.from, b.from) && on(a.to, b.to) && !off(a.reg, b.reg);
}

// Writes one flight in, or fills in the blanks if it's already there. Never changes anything you typed.
static bool flownAdd(const Flown &x) {
  bool changed = false;
  xSemaphoreTake(lock, portMAX_DELAY);
  int i = nFlown - 1;
  while (i >= 0 && !sameTrip(flown[i], x)) {
    i--;
  }
  if (i >= 0) {
    Flown &f = flown[i];
    auto fill = [&](char *d, const char *s, size_t n) {
      if (!d[0] && s[0]) {
        strlcpy(d, s, n);
        changed = true;
      }
    };
    fill(f.reg, x.reg, sizeof f.reg);
    fill(f.from, x.from, 4);
    fill(f.to, x.to, 4);
    fill(f.type, x.type, 5);
    fill(f.fl, x.fl, sizeof f.fl);
    if (!f.min && x.min) {
      f.min = x.min;
      changed = true;
    }
  } else if (nFlown < MAXF) {
    int at = nFlown++;
    while (at > 0 && flown[at - 1].date > x.date) {
      flown[at] = flown[at - 1];
      at--;
    }
    flown[at] = x;
    changed = true;
  }
  if (changed) {
    bookRev = bookRev + 1;
  }
  xSemaphoreGive(lock);
  if (!changed) {
    return false;
  }
  String t = flownText();
  return flownWrite(t.c_str(), t.length());
}

static String spottedText() {
  String o;
  char l[64];
  o.reserve(60000);
  for (int i = 0; i < MAXS; i++) {
    xSemaphoreTake(lock, portMAX_DELAY);
    Seen s = seen[i];
    xSemaphoreGive(lock);
    if (!s.count) {
      continue;
    }
    snprintf(l, sizeof l, "S|%s|%s|%d|%lu|%lu|%d\n", s.reg, s.type, s.count, (unsigned long)s.first,
             (unsigned long)s.last, s.special);
    o += l;
  }
  for (int i = 0; i < nKind; i++) {
    const Kind &k = kinds[i];
    snprintf(l, sizeof l, "K|%s|%s|%d|%lu|%d\n", k.type, k.reg, k.planes, (unsigned long)k.first, k.special);
    o += l;
  }
  return o;
}

static bool spottedLoad(char *b) { // replaces what's there, so the settings page sends the whole lot
  xSemaphoreTake(lock, portMAX_DELAY);
  memset(seen, 0, MAXS * sizeof(Seen));
  memset(kinds, 0, MAXK * sizeof(Kind));
  nKind = 0;
  char *rest = b;
  while (char *l = strsep(&rest, "\r\n")) {
    char *c[7];
    int k = 0;
    while (k < 7 && l) {
      c[k++] = field(l);
    }
    char reg[12], type[5];
    if (k == 7 && !strcmp(c[0], "S")) {
      keepChars(reg, sizeof reg, c[1], true);
      keepChars(type, sizeof type, c[2], false);
      int n = constrain(atoi(c[3]), 0, 65535);
      uint32_t a = strtoul(c[4], nullptr, 10), z = strtoul(c[5], nullptr, 10);
      if (!reg[0] || !n || !a || !z) {
        continue;
      }
      Seen *s = seenFind(reg);
      if (!s) {
        continue;
      }
      strlcpy(s->type, type, sizeof s->type);
      s->count = n;
      s->first = min(a, z);
      s->last = max(a, z);
      s->special = atoi(c[6]) ? 1 : 0;
    } else if (k == 6 && !strcmp(c[0], "K") && nKind < MAXK) {
      keepChars(type, sizeof type, c[1], false);
      keepChars(reg, sizeof reg, c[2], true);
      uint32_t a = strtoul(c[4], nullptr, 10);
      if (!type[0] || !a || kindFind(type)) {
        continue;
      }
      Kind &q = kinds[nKind++];
      strlcpy(q.type, type, sizeof q.type);
      strlcpy(q.reg, reg, sizeof q.reg);
      q.planes = constrain(atoi(c[3]), 1, 65535);
      q.first = a;
      q.special = atoi(c[5]) ? 1 : 0;
    }
  }
  retype();
  bookRev = bookRev + 1;
  xSemaphoreGive(lock);
  seenDirty = true;
  seenSave(true);
  return !seenDirty;
}
