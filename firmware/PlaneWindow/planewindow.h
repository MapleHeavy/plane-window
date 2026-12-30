// Plane Window: sky + 3D plane + split-flap board for a 272x480 RGB565 screen.
// Plain C, no OS or browser calls, so the ESP32-S3 and the web mockup share it.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#ifndef PW_K
#define PW_K 1 // the phone app draws the same picture this many times finer
#endif
#ifndef PW_TALL
#define PW_TALL 0 // and with this many more rows of sky
#endif
#define PW_W (272 * PW_K)
#define PW_H ((480 + PW_TALL) * PW_K)
#define PW_SKY ((202 + PW_TALL) * PW_K) // rows of sky; the board is below
#define PW_SSW (PW_W * 2)
#define PW_SSH (PW_SKY * 2)
#define PW_TEXK (PW_K > 1 ? 2 : 1)
#define PW_TEX_BYTES                                                                                         \
  (2 * 2 *                                                                                                   \
   (2 * 1024 * 128 * PW_TEXK * PW_TEXK + 4 * 64 * 64 * PW_TEXK * PW_TEXK +                                   \
    64 * PW_TEXK)) // two sets of baked paint
#define PW_STRIP 8
#define PW_STRIP_BYTES (PW_SSW * PW_STRIP * 4) // two of these; fast memory if there is room
#define PW_MAXRIM (8400 * PW_K * PW_K * (480 + PW_TALL) / 480)
#define PW_MISC_BYTES (68800 + PW_MAXRIM * 8)                             // vertices, rim and clouds
#define PW_WORK_BYTES (PW_TEX_BYTES + 2 * PW_STRIP_BYTES + PW_MISC_BYTES) // PSRAM on the board

typedef struct {
  char callsign[10];   // "ACA123"
  char type[6];        // ICAO type, "B789"
  char from[4], to[4]; // IATA, empty if unknown
  char from_city[16], to_city[16];
  int alt_ft, kts, heading;
  float dist_km;
  int bearing;                // where to look, from you
  char reg[12];               // tail number, "C-FABC", empty if unknown. The longest are 10, "HP-9921CMP"
  int built, age;             // year and age, 0 if unknown
  int seen;                   // sightings counted on this device
  char flew[12], flew_on[14]; // your own log: "12 JUN 26", "YYZ>CDG"; empty if never flown
  int times, rare;            // times you flew it; 1 = rare visitor, 2 = famous, 3 = Nomadic
  char cat[4];                // ADS-B category, "A3"; picks a shape when the type is unknown
  int emerg;                  // 7700 emergency, 7600 lost radio, 7500 hijack, otherwise 0
  int lifer;                  // first time you've seen this type: its number on your life list, otherwise 0
  int mach, vs;               // Mach x 100 and feet a minute, 0 if unknown
  char squawk[5];             // the four digits the plane is sending
  int fav;                    // 1 if this is your favourite plane
} PwFlight;

void pw_init(
    uint16_t *fb, uint16_t *sky, void *work, void *strip0,
    void *strip1); // fb = PW_W*PW_H pixels; sky = PW_W*PW_SKY; sky and strips in fast memory, or NULL
void pw_show(const PwFlight *f);   // new plane: flaps flip, plane swaps
int pw_rarity(const PwFlight *f);  // works out the rare field: 0 to 3. Type SLEI is Santa
void pw_update(const PwFlight *f); // same plane, fresh numbers
void pw_dots(int i, int n);        // after a swipe: which of the n boards this is, for a couple of seconds
void pw_look(void);                // says LOOK UP for a few seconds, then goes back to the route
// A full board of your own: clock, recap, trip countdown, empty-sky sign.
// rows = 6 lines of 7, 14, 14, 14, 13 and 12 letters. plane may be NULL for just sky.
void pw_page(const char *const *rows, const PwFlight *plane);
void pw_page_rows(const char *const *rows); // refresh the text only

enum { PW_CLEAR, PW_CLOUD, PW_RAIN, PW_SNOW, PW_FOG, PW_STORM };

void pw_rim(uint32_t colour); // steady rim glow on your own boards, 0 for none. Call it after pw_page
void pw_pilot(int on);        // flight levels, Mach, radio names and nautical miles
void pw_weather(int kind);
void pw_hour(float h); // local time, 0 to 24
void pw_moon(uint32_t utc, float lat,
             float lon); // the real moon: call it about once a minute. Never called, no moon
void pw_moon_at(float phase, float alt, float az, float bx, float by, float tilt,
                int south); // or one of your own: phase 0 new to 180 full, bx and by point at the sun
void pw_sun_at(
    float alt, float az,
    int south); // where the sun is, which then sets the light instead of pw_hour. pw_moon does this too
float pw_moon_now(float *alt);               // how much of it is lit, 0 to 1, and how high it is
void pw_calm(int on);                        // no flicker when lightning strikes
void pw_zoom(void);                          // tap: close-up, tap again to go back
void pw_drag(float dx);                      // finger drag spins the plane
void pw_cores(void (*run)(void (*fn)(int))); // optional: runs fn(0) and fn(1) at the same time on two cores
void pw_tick(uint32_t ms);                   // draw one frame
#define PW_LIST_TOP (56 * PW_K)
#define PW_LIST_H (42 * PW_K)
#define PW_LIST_ROWS (9 + PW_TALL / 42)
void pw_list(const PwFlight *l, int n); // the plain list page; pw_tick pauses while it is up
int pw_list_hit(int y);                 // which row was tapped, or -1
void pw_list_close(void);
// The window shade. Set how far down it is (0 to 1), then pass each outgoing pixel through pw_shade_over.
void pw_shade(float pos, const char *text);
void pw_shade_colour(
    int which); // 0 light grey, 1 ivory, 2 ash grey, 3 charcoal: to match the plastic the case was printed in
uint16_t pw_shade_over(uint16_t v, int x, int y);
float pw_shade_move(int closing, float from, uint32_t ms); // where it is, ms after it starts moving
// The logbook. tab 0: your flights (date, type, ident, from, to, hours). tab 1: planes seen (first, type,
// ident, times, last). tab 2: your life list of types (no, first, type, name, planes).
#define PW_LOG_ROWS (11 + PW_TALL / 24)

typedef struct {
  int tab, page, pages, rows;
  const char *cell[PW_LOG_ROWS][6];
  const char *foot[3][2];
  const char *year, *note[2];
  uint8_t red[PW_LOG_ROWS];
  int sort, down;
} PwLog; // sorted by column number sort, down = 1 for Z to A or biggest first

void pw_log(const PwLog *L); // like pw_list: stays up until pw_list_close

// Tab 3: where you've been. Page 0 is the map and the totals, page 1 the airports and airlines.
typedef struct {
  char from[4], to[4], flight[8];
  uint16_t min;
} PwHop;

void pw_map(const PwHop *h, int n, int page);
int pw_log_hit(int x, int y); // 0 to 3 for a tab, 4 page back, 5 page on, 10 and up for a column heading
int pw_log_row(int y);        // which line of the page that is, or -1
int pw_airport(const char *iata, float *lat, float *lon); // 0 if it isn't one we know
float pw_airport_km(const char *from, const char *to);    // 0 if either one isn't known
uint32_t
pw_airport_utc(const char *iata,
               uint32_t local); // the clock on the wall there to real time; 0 if it isn't one we know
const char *pw_airline_name(const char *flight); // "AC615" or "ACA615" to "AIR CANADA", empty if unknown
void pw_flat(int on); // no window shape: the phone turned sideways rounds the corners itself
int pw_dirty(void);   // since last call: 0 only the sky moved, 1 rim glow, 2 flaps
void pw_dirty_rows(
    int *y0,
    int *y1); // the board rows that changed since this was last called: y0 up to but not including y1
int pw_airline(const char *iata, char *icao4); // "AC" to "ACA"
int pw_size(const char *type);                 // length times span, to rank the biggest plane
const char *pw_type_name(const char *type);
int pw_fix_type(PwFlight *f); // call it on every plane as it comes in: the public lists get some types wrong

// Your favourite plane: one tail number, and what was last known about it. Keep it between looks, and save it
// so it's still there after a restart.
typedef struct {
  char reg[12], type[6],
      callsign[10];    // the tail you picked, and its type and flight number once it has been seen
  char near[4];        // the airport it was at, or low and close to, when last seen. Empty out in the open
  char from[4], to[4]; // its route, if you looked one up for that flight number. A new flight number or a
                       // landing clears it
  uint8_t air, dir; // air: 1 flying, 0 on the ground, as of seen. dir: 1 plus half its heading, 0 if unknown
  float lat, lon;
  int32_t alt_ft, kts;
  uint32_t seen, since; // when a plane list last had it, and when it took off or landed if that was caught.
                        // Unix time, 0 for never
  uint32_t looked; // when a list was last asked, whether or not it had it. Taking off and landing only count
                   // as news if somebody was watching
} PwFav;

enum { PW_FAV_SAME, PW_FAV_UP, PW_FAV_DOWN };

void pw_fav_set(PwFav *v, const char *reg); // pick a favourite. A different tail forgets the old one's
                                            // whereabouts, the same one changes nothing
// One look. o is the plane as a list has it and air says whether it's flying; o is NULL when the list
// answered without it. Says if it just took off or landed.
int pw_fav_look(PwFav *v, const PwFlight *o, int air, float lat, float lon, uint32_t now);
int pw_fav_wait(const PwFav *v, uint32_t now); // seconds to leave between looks, 0 if there's no favourite
void pw_fav_rows(const PwFav *v, uint32_t now, long utc_off, int pilot, char rows[6][16]); // its board
void pw_fav_say(const PwFav *v, uint32_t now, long utc_off, char *out,
                int n); // the same in a sentence, for a settings page
void pw_fav_map(
    const PwFav *v,
    uint32_t now); // where it is on a map, once it has been seen. Stays up like the list, until pw_list_close
int pw_airport_near(float lat, float lon, char iata[4],
                    float max_km); // the closest airport we know within that far: 1 and its code, or 0
#ifdef __cplusplus
}
#endif
