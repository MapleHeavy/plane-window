// Browser/desktop wrapper only. Not used on the board.
#include "planewindow.h"
static uint16_t fb[PW_W*PW_H];static uint32_t work[PW_WORK_BYTES/4];static PwFlight f;static uint32_t rgba[PW_W*PW_H];static char txt[6][16];
#define X(n) __attribute__((export_name(n)))
static const char**rows(void){static const char*r[6];for(int i=0;i<6;i++)r[i]=txt[i];return r;}
X("init")void init(void){pw_init(fb,0,work,0,0);}
X("flight")PwFlight*flight(void){return &f;}
X("text")char*text_(void){return txt[0];}
X("show")void show(void){pw_show(&f);}
X("update")void update(void){pw_update(&f);}
X("page")void page(int plane){pw_page(rows(),plane?&f:0);}
X("rows")void rows_(void){pw_page_rows(rows());}
X("weather")void weather(int k){pw_weather(k);}
X("hour")void hour(float h){pw_hour(h);}
X("drag")void drag(float d){pw_drag(d);}
X("zoom")void zoom(void){pw_zoom();}
X("dots")void dots(int i,int n){pw_dots(i,n);}
static int shut;static const char*ST[]={"GOOD NIGHT","GOOD MORNING","HELLO AGAIN"};
X("shade")void shade(float p,int t){shut=p>0;pw_shade(p,ST[t]);}
X("smove")float smove(int c,float from,uint32_t ms){return pw_shade_move(c,from,ms);}
X("tick")uint32_t*tick(uint32_t ms){pw_tick(ms);for(int i=0;i<PW_W*PW_H;i++){uint32_t c=shut?pw_shade_over(fb[i],i%PW_W,i/PW_W):fb[i],r=c>>11,g=c>>5&63,b=c&31;rgba[i]=0xff000000u|(b<<3|b>>2)<<16|(g<<2|g>>4)<<8|(r<<3|r>>2);}return rgba;}
static PwFlight L[PW_LIST_ROWS];
X("rarity")int rarity(void){f.rare=pw_rarity(&f);return f.rare;}
X("put")void put(int i){L[i]=f;}
X("list")void list(int n){pw_list(L,n);}
X("hit")int hit(int y){return pw_list_hit(y);}
X("unlist")void unlist(void){pw_list_close();}
static char cells[PW_LOG_ROWS][6][16],words[9][32]; // words: three footer labels, three values, the year, two notes
X("cells")char*cells_(void){return cells[0][0];}
X("words")char*words_(void){return words[0];}
X("log")void log_(int tab,int page,int pages,int n,int red,int sort,int down){static PwLog G;G.tab=tab;G.page=page;G.pages=pages;G.rows=n;G.sort=sort;G.down=down;for(int r=0;r<PW_LOG_ROWS;r++){G.red[r]=red>>r&1;for(int c=0;c<6;c++)G.cell[r][c]=cells[r][c];}for(int i=0;i<3;i++){G.foot[i][0]=words[i];G.foot[i][1]=words[3+i];}G.year=words[6];G.note[0]=words[7];G.note[1]=words[8];pw_log(&G);}
X("loghit")int loghit(int x,int y){return pw_log_hit(x,y);}
X("pilot")void pilot(int on){pw_pilot(on);}
X("rim")void rim(uint32_t c){pw_rim(c);}
_Static_assert(__builtin_offsetof(PwFlight,emerg)==140&&__builtin_offsetof(PwFlight,squawk)==156,"demo.js writes these by hand");
static PwHop hops[3000];
X("hops")PwHop*hops_(void){return hops;} // 18 bytes each: from 4, to 4, flight 8, minutes 2
X("map")void map(int n,int page){pw_map(hops,n>3000?3000:n,page);}
X("logrow")int logrow(int y){return pw_log_row(y);}
X("km")float km(void){return pw_airport_km(f.from,f.to);}
X("utc")uint32_t utc(uint32_t local){return pw_airport_utc(f.from,local);}
_Static_assert(sizeof(PwHop)==18,"the JavaScript writes these by hand");
X("moon")void moon(uint32_t t,float la,float lo){pw_moon(t,la,lo);}
X("sunat")void sunat(float alt,float az){pw_sun_at(alt,az,0);}
X("moonat")void moonat(float ph,float alt,float az){pw_moon_at(ph,alt,az,.92f,-.35f,-.35f,0);}
X("calm")void calm(int on){pw_calm(on);}
