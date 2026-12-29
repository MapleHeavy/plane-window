// The phone app's door into planewindow.c. Built with -DPW_K=3 -DPW_TALL=48.
#include "planewindow.h"
#include <string.h>
#define X(n) __attribute__((export_name(n)))
static uint16_t fb[PW_W*PW_H];static uint32_t work[PW_WORK_BYTES/4],rgba[PW_W*PW_H];static PwFlight f,L[PW_LIST_ROWS];static char txt[6][16],cells[PW_LOG_ROWS][6][16],words[9][32],air[5];static int flat;static float shut;
static const char**rows(void){static const char*r[6];for(int i=0;i<6;i++)r[i]=txt[i];return r;}
X("init")void init(void){pw_init(fb,0,work,0,0);}
X("flight")PwFlight*flight(void){return &f;}
X("text")char*text_(void){return txt[0];}
X("show")void show(void){pw_show(&f);}
X("update")void update(void){pw_update(&f);}
X("page")void page(int plane){pw_page(rows(),plane?&f:0);}
X("rows")void rows_(void){pw_page_rows(rows());}
X("rim")void rim(uint32_t c){pw_rim(c);}
X("weather")void weather(int k){pw_weather(k);}
X("hour")void hour(float h){pw_hour(h);}
X("drag")void drag(float d){pw_drag(d);}
X("zoom")void zoom(void){pw_zoom();}
X("pilot")void pilot(int on){pw_pilot(on);}
X("shadecolour")void shadecolour(int c){pw_shade_colour(c);}
X("flat")void flat_(int on){flat=on;pw_flat(on);}
X("smove")float smove(int c,float from,uint32_t ms){return pw_shade_move(c,from,ms);}
// Sideways, the sky and the board sit next to each other, so each gets its own shade.
X("shade")void shade(float p){shut=p;pw_shade(flat?p*PW_SKY/PW_H:p,words[8]);}
// Draws a frame. Gives back 1 if the board changed too, 0 if only the sky did.
X("tick")int tick(uint32_t ms,int all){static float was;pw_tick(ms);int d=pw_dirty()||all||shut>0||was>0;was=shut;int n=d?PW_W*PW_H:PW_W*PW_SKY;
  for(int i=0;i<n;i++){uint32_t c=fb[i];if(shut>0){int y=i/PW_W;c=pw_shade_over((uint16_t)c,i%PW_W,flat&&y>=PW_SKY?y-PW_SKY:y);}uint32_t r=c>>11,g=c>>5&63,b=c&31;rgba[i]=0xff000000u|(b<<3|b>>2)<<16|(g<<2|g>>4)<<8|(r<<3|r>>2);}return d;}
X("pixels")uint32_t*pixels(void){return rgba;}
X("rarity")int rarity(void){f.rare=pw_rarity(&f);return f.rare;}
X("fixtype")const char*fixtype(void){pw_fix_type(&f);return f.type;}
X("tname")const char*tname(void){return pw_type_name(f.type);}
X("tsize")int tsize(void){return pw_size(f.type);}
X("icao")const char*icao(void){air[0]=0;pw_airline(f.callsign,air);air[4]=0;return air;}
X("put")void put(int i){if(i<PW_LIST_ROWS)L[i]=f;}
X("list")void list(int n){pw_list(L,n);}
X("listmax")int listmax(void){return PW_LIST_ROWS;}
X("hit")int hit(int y){return pw_list_hit(y);}
X("unlist")void unlist(void){pw_list_close();}
X("cells")char*cells_(void){return cells[0][0];}
X("words")char*words_(void){return words[0];} // footer labels, footer values, the year, a note, what the shade says
X("logmax")int logmax(void){return PW_LOG_ROWS;}
X("log")void log_(int tab,int page,int pages,int n,int red,int sort,int down){static PwLog G;memset(&G,0,sizeof G);G.tab=tab;G.page=page;G.pages=pages;G.rows=n;G.sort=sort;G.down=down;for(int r=0;r<PW_LOG_ROWS;r++){G.red[r]=red>>r&1;for(int c=0;c<6;c++)G.cell[r][c]=cells[r][c];}for(int i=0;i<3;i++){G.foot[i][0]=words[i];G.foot[i][1]=words[3+i];}G.year=words[6];if(words[7][0])G.note[0]=words[7];pw_log(&G);}
X("loghit")int loghit(int x,int y){return pw_log_hit(x,y);}
_Static_assert(__builtin_offsetof(PwFlight,emerg)==140&&__builtin_offsetof(PwFlight,squawk)==156&&__builtin_offsetof(PwFlight,cat)==136,"live.js writes these by hand");
static PwHop hops[3000];
X("hops")PwHop*hops_(void){return hops;} // 18 bytes each: from 4, to 4, flight 8, minutes 2
X("map")void map(int n,int page){pw_map(hops,n>3000?3000:n,page);}
X("logrow")int logrow(int y){return pw_log_row(y);}
X("km")float km(void){return pw_airport_km(f.from,f.to);}
X("utc")uint32_t utc(uint32_t local){return pw_airport_utc(f.from,local);}
_Static_assert(sizeof(PwHop)==18,"the JavaScript writes these by hand");
X("moon")void moon(uint32_t t,float la,float lo){pw_moon(t,la,lo);}
X("moonat")void moonat(float ph,float alt,float az){pw_moon_at(ph,alt,az,.92f,-.35f,-.35f,0);}
X("calm")void calm(int on){pw_calm(on);}
