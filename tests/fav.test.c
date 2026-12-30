// Your favourite plane: where it is, what just happened to it, and what the board says about it.
// Build it like the window shape: python3 -m ziglang cc -Wno-trigraphs -Ifirmware/PlaneWindow tests/fav.test.c -lm -o fav && ./fav
#include "planewindow.c"
#include <stdio.h>
#include <stdlib.h>
static int ok,bad;static void want(const char*n,int c){if(c)ok++;else{bad++;printf("FAIL %s\n",n);}}
static char RW[6][16];
static void is(const char*n,int row,const char*s){if(!strcmp(RW[row],s))ok++;else{bad++;printf("FAIL %s: row %d is \"%s\", wanted \"%s\"\n",n,row,RW[row],s);}}
static int fits(void){static const int L[]={7,14,14,14,13,12};for(int i=0;i<6;i++)if((int)strlen(RW[i])>L[i])return 0;return 1;}
// the plane as a feed would hand it over
static PwFlight seen(const char*cs,const char*type,int alt,int kts){PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,cs);strcpy(f.type,type);strcpy(f.reg,"C-FIVS");f.alt_ft=alt;f.kts=kts;return f;}
static int row(int r,const char*s){for(int k=0;k<nc;k++)if(C[k].row==r){int g=*s?chi(*s++):0;if(C[k].tgt!=g)return 0;}return 1;} // what the flaps are turning to
#define YYZ 43.6772f,-79.6306f
#define LHR 51.4706f,-0.4619f
#define OCEAN 50.f,-35.f
#define WHEN 1798000000u   /* 23 Dec 2026, 04:26:40 UTC */
#define EST (-5*3600L)
int main(void){char a[4];
  // the closest airport
  want("Pearson from the apron",pw_airport_near(YYZ,a,8)&&!strcmp(a,"YYZ"));
  want("Heathrow from the apron",pw_airport_near(LHR,a,8)&&!strcmp(a,"LHR"));
  want("nothing in the middle of the ocean",!pw_airport_near(OCEAN,a,40)&&!a[0]);
  want("a wider look finds one from the approach",pw_airport_near(43.80f,-79.45f,a,40));
  want("a tight look doesn't",!pw_airport_near(44.20f,-79.00f,a,3));

  // picking one, and picking another
  PwFav v;memset(&v,0xff,sizeof v);pw_fav_set(&v,"C-FIVS");
  want("a new favourite starts blank",!strcmp(v.reg,"C-FIVS")&&!v.seen&&!v.since&&!v.air&&!v.type[0]&&!v.near[0]);
  pw_fav_rows(&v,WHEN,EST,0,RW);is("never seen",0,"C-FIVS");is("never seen",1,"MY FAVOURITE");is("never seen",3,"NOT SEEN YET");want("never seen fits",fits());
  want("checks every five minutes until it turns up",pw_fav_wait(&v,WHEN)==300);

  // first sighting, parked at Pearson: nothing has happened yet, it's just there
  PwFlight g=seen("C-FIVS","B789",0,4);
  want("first sighting is no event",pw_fav_look(&v,&g,0,YYZ,WHEN)==PW_FAV_SAME);
  want("it remembers where",v.seen==WHEN&&!v.air&&!strcmp(v.near,"YYZ")&&!strcmp(v.type,"B789")&&!v.since);
  pw_fav_rows(&v,WHEN+60,EST,0,RW);is("parked",1,"MY FAVOURITE");is("parked",2,pw_type_name("B789"));want("type names fit a small row",strlen(pw_type_name("B789"))<=14);is("parked",3,"ON THE GROUND");is("parked",4,"AT YYZ");is("parked",5,"");want("parked fits",fits());
  pw_fav_set(&v,"C-FIVS");want("saving the same tail again keeps what it knows",v.seen==WHEN);
  want("on the ground it looks every five minutes",pw_fav_wait(&v,WHEN)==300);

  // the feed answers without it: parked with the radio off. Still no event, and it says how long ago
  want("gone quiet on the ground is no event",pw_fav_look(&v,0,0,0,0,WHEN+7200)==PW_FAV_SAME&&v.seen==WHEN);
  pw_fav_rows(&v,WHEN+7200,EST,0,RW);is("quiet 2h",3,"LAST SEEN");is("quiet 2h",4,"AT YYZ");is("quiet 2h",5,"2 HOURS AGO");
  pw_fav_rows(&v,WHEN+3*86400+100,EST,0,RW);is("quiet 3d",5,"3 DAYS AGO");pw_fav_rows(&v,WHEN+2400,EST,0,RW);is("quiet 40m",5,"40 MIN AGO");pw_fav_rows(&v,WHEN+3700,EST,0,RW);is("quiet 1h",5,"1 HOUR AGO");want("quiet fits",fits());

  // it takes off
  uint32_t up=WHEN+86400;pw_fav_look(&v,0,0,0,0,up-240);g=seen("ACA856","B789",2400,170); // still looking every few minutes, still not there
  want("off the ground is the take-off event",pw_fav_look(&v,&g,1,43.70f,-79.60f,up)==PW_FAV_UP);
  want("and it notes when",v.air&&v.since==up&&v.seen==up&&!strcmp(v.callsign,"ACA856"));
  want("a second look in the air is no event",pw_fav_look(&v,&g,1,43.9f,-79.2f,up+120)==PW_FAV_SAME&&v.since==up);
  pw_fav_rows(&v,up+130,EST,0,RW);is("just left",1,"JUST TOOK OFF");is("just left",3,"IN THE AIR");is("just left",4," 2400FT 170KT");want("just left fits",fits());
  want("in the air it looks every two minutes",pw_fav_wait(&v,up+130)==120);

  // cruising, with the route filled in by whoever looked it up
  g=seen("ACA856","B789",37000,488);pw_fav_look(&v,&g,1,OCEAN,up+3*3600);strcpy(v.from,"YYZ");strcpy(v.to,"LHR");
  pw_fav_rows(&v,up+3*3600+30,EST,0,RW);is("cruise",1,"MY FAVOURITE");is("cruise",2,"ACA856    B789");is("cruise",3,"IN THE AIR");is("cruise",4,"37000FT 488KT");is("cruise",5,"YYZ>LHR");want("cruise fits",fits());
  pw_fav_rows(&v,up+3*3600+30,EST,1,RW);is("cruise, like a pilot",4,"FL370   488KT");
  want("out over the ocean there's no airport to name",!v.near[0]);
  // the signal drops mid-ocean: it's still flying as far as anyone knows
  want("losing it over the ocean is not a landing",pw_fav_look(&v,0,0,0,0,up+4*3600)==PW_FAV_SAME&&v.air);
  pw_fav_rows(&v,up+3*3600+45*60,EST,0,RW);is("no signal",3,"IN THE AIR");is("no signal",4,"NO SIGNAL 45M");is("no signal",5,"YYZ>LHR");
  pw_fav_rows(&v,up+6*3600,EST,0,RW);is("no signal for hours",4,"NO SIGNAL 3H");want("no signal fits",fits());

  // it lands at Heathrow where we can see it
  uint32_t dn=up+7*3600;pw_fav_look(&v,0,0,0,0,dn-180);g=seen("ACA856","B789",0,22);
  want("on the ground again is the landing event",pw_fav_look(&v,&g,0,LHR,dn)==PW_FAV_DOWN);
  want("and the trip is over",!v.air&&v.since==dn&&!strcmp(v.near,"LHR")&&!v.from[0]&&!v.to[0]);
  pw_fav_rows(&v,dn+60,0,0,RW);is("just landed",1,"JUST LANDED");is("just landed",3,"ON THE GROUND");is("just landed",4,"AT LHR");is("just landed",5,"LANDED 11:26");want("just landed fits",fits());
  pw_fav_rows(&v,dn+60,EST,0,RW);is("your own clock",5,"LANDED 06:26");
  pw_fav_rows(&v,dn+3600,0,0,RW);is("an hour on",1,"MY FAVOURITE");

  // it drops off the feed low and close to an airport: that's a landing nobody saw
  PwFav w;memset(&w,0,sizeof w);pw_fav_set(&w,"C-FIVS");g=seen("ACA857","B789",0,3);pw_fav_look(&w,&g,0,LHR,WHEN);
  pw_fav_look(&w,0,0,0,0,WHEN+3400);g=seen("ACA857","B789",36000,470);want("up again",pw_fav_look(&w,&g,1,OCEAN,WHEN+3600)==PW_FAV_UP);
  g=seen("ACA857","B789",2900,165);pw_fav_look(&w,&g,1,43.80f,-79.45f,WHEN+8*3600);
  want("low on the approach it knows the airport",w.near[0]!=0);char ap[4];strcpy(ap,w.near);
  want("two minutes of silence isn't a landing yet",pw_fav_look(&w,0,0,0,0,WHEN+8*3600+120)==PW_FAV_SAME&&w.air);
  want("six minutes is",pw_fav_look(&w,0,0,0,0,WHEN+8*3600+360)==PW_FAV_DOWN&&!w.air&&!strcmp(w.near,ap));
  want("it lands when it was last seen, not when we noticed",w.since==WHEN+8*3600&&w.seen==WHEN+8*3600);
  want("only once",pw_fav_look(&w,0,0,0,0,WHEN+8*3600+660)==PW_FAV_SAME);

  // the screen was off for two days while it flew somewhere: no pretend take-off or landing when it's back
  PwFav z;memset(&z,0,sizeof z);pw_fav_set(&z,"C-FIVS");g=seen("ACA1","B789",35000,480);pw_fav_look(&z,&g,1,OCEAN,WHEN);
  pw_fav_rows(&z,WHEN+2*86400,EST,0,RW);is("stale in the air",3,"LAST SEEN");is("stale in the air",4,"IN THE AIR");is("stale in the air",5,"2 DAYS AGO");
  g=seen("C-FIVS","B789",0,0);want("found parked two days later is no landing event",pw_fav_look(&z,&g,0,YYZ,WHEN+2*86400)==PW_FAV_SAME&&!z.air&&!z.since);
  pw_fav_look(&z,0,0,0,0,WHEN+9*86400-200);g=seen("ACA2","B789",30000,450);want("but leaving after a long sit is still a take-off, if it was being watched",pw_fav_look(&z,&g,1,OCEAN,WHEN+9*86400)==PW_FAV_UP);
  PwFav y;memset(&y,0,sizeof y);pw_fav_set(&y,"C-FIVS");g=seen("ACA1","B789",35000,480);pw_fav_look(&y,&g,1,OCEAN,WHEN);
  g=seen("ACA9","B789",31000,460);want("in the air then, in the air now, days apart: nothing to announce",pw_fav_look(&y,&g,1,OCEAN,WHEN+3*86400)==PW_FAV_SAME&&y.air&&!y.since);

  // nobody was looking for hours (the phone was in a pocket, the screen was unplugged): it catches up quietly, with no stale news
  PwFav q;memset(&q,0,sizeof q);pw_fav_set(&q,"C-FIVS");g=seen("C-FIVS","B789",0,2);pw_fav_look(&q,&g,0,YYZ,WHEN);
  g=seen("ACA856","B789",37000,488);want("found mid-flight after hours of not looking: no pretend take-off",pw_fav_look(&q,&g,1,OCEAN,WHEN+4*3600)==PW_FAV_SAME&&q.air&&!q.since);
  pw_fav_rows(&q,WHEN+4*3600+20,EST,0,RW);is("caught up in the air",1,"MY FAVOURITE");is("caught up in the air",3,"IN THE AIR");
  g=seen("ACA856","B789",0,12);want("found parked after hours of not looking: no pretend landing",pw_fav_look(&q,&g,0,LHR,WHEN+9*3600)==PW_FAV_SAME&&!q.air&&!q.since);
  pw_fav_rows(&q,WHEN+9*3600+20,EST,0,RW);is("caught up on the ground",1,"MY FAVOURITE");is("caught up on the ground",3,"ON THE GROUND");is("caught up on the ground",4,"AT LHR");is("caught up on the ground",5,"");
  pw_fav_look(&q,0,0,0,0,WHEN+10*3600-100);g=seen("ACA857","B789",2900,165);pw_fav_look(&q,&g,1,51.50f,-0.30f,WHEN+10*3600);want("it knows the airport on the way out",q.near[0]!=0);
  want("gone quiet down low while nobody looked: it's down, but that's old news",pw_fav_look(&q,0,0,0,0,WHEN+14*3600)==PW_FAV_SAME&&!q.air&&q.since==WHEN+10*3600);
  pw_fav_rows(&q,WHEN+14*3600,0,0,RW);is("it still says when",3,"ON THE GROUND");is("it still says when",5,"LANDED 14:26");is("but not that it just did",1,"MY FAVOURITE");
  // a new flight number wipes the old route
  strcpy(y.from,"YYZ");strcpy(y.to,"LHR");g=seen("ACA10","B789",31000,460);pw_fav_look(&y,&g,1,OCEAN,WHEN+3*86400+120);want("new flight number, old route forgotten",!y.from[0]&&!y.to[0]);
  strcpy(y.from,"YYZ");strcpy(y.to,"LHR");pw_fav_look(&y,&g,1,OCEAN,WHEN+3*86400+240);want("same flight number keeps it",!strcmp(y.from,"YYZ")&&!strcmp(y.to,"LHR"));
  pw_fav_set(&y,"N123AB");want("a different tail starts over",!strcmp(y.reg,"N123AB")&&!y.seen&&!y.air&&!y.from[0]);
  pw_fav_set(&y,"");want("no favourite at all",!y.reg[0]);pw_fav_rows(&y,WHEN,0,0,RW);is("no favourite",0,"NO FAVE");want("nothing to wait for",pw_fav_wait(&y,WHEN)==0);

  // long tails lose the dash to fit the big letters
  pw_fav_set(&y,"RA-82078");pw_fav_rows(&y,WHEN,0,0,RW);is("long tail",0,"RA82078");pw_fav_set(&y,"N123AB");pw_fav_rows(&y,WHEN,0,0,RW);is("short tail",0,"N123AB");

  // a tail-number flight has no flight number worth a line
  PwFav p;memset(&p,0,sizeof p);pw_fav_set(&p,"C-GSAM");g=seen("CGSAM","C172",2500,95);strcpy(g.reg,"C-GSAM");pw_fav_look(&p,&g,1,43.63f,-79.40f,WHEN);
  pw_fav_rows(&p,WHEN+20,EST,0,RW);is("no flight number",2,pw_type_name("C172"));is("low and close names the airport",5,"NEAR YTZ");

  // the plain sentence for the settings pages
  char s[120];
  pw_fav_set(&y,"");pw_fav_say(&y,WHEN,EST,s,sizeof s);want("says nothing without one",!s[0]);
  pw_fav_set(&y,"C-FIVS");pw_fav_say(&y,WHEN,EST,s,sizeof s);want("says it hasn't seen it",!strcmp(s,"Haven't seen C-FIVS yet. It looks every few minutes."));
  pw_fav_say(&v,dn+60,0,s,sizeof s);want("says it landed",!strcmp(s,"C-FIVS landed at LHR at 11:26."));
  pw_fav_say(&v,dn+5*86400,0,s,sizeof s);want("says when it last saw it",!strcmp(s,"C-FIVS was last seen 5 days ago, on the ground at LHR."));
  g=seen("ACA856","B789",37000,488);pw_fav_look(&v,&g,1,OCEAN,dn+6*86400);strcpy(v.from,"LHR");strcpy(v.to,"YYZ");pw_fav_say(&v,dn+6*86400+30,0,s,sizeof s);
  want("says it's flying",!strcmp(s,"C-FIVS is in the air at 37000 ft, LHR to YYZ."));
  pw_fav_say(&v,dn+6*86400+3000,0,s,sizeof s);want("says the signal dropped",!strcmp(s,"C-FIVS was in the air 50 min ago. No signal since."));
  char tiny[12];pw_fav_say(&v,dn+6*86400+30,0,tiny,sizeof tiny);want("never writes past the end",strlen(tiny)<sizeof tiny);

  // overhead: the board calls it out like any other special plane
  static uint16_t fb[PW_W*PW_H];pw_init(fb,0,calloc(1,PW_WORK_BYTES),0,0);pw_hour(13);
  PwFlight f=seen("ACA856","B789",9000,280);strcpy(f.from,"YYZ");strcpy(f.to,"LHR");f.bearing=90;f.dist_km=4;
  pw_show(&f);want("an ordinary plane gets its route up top",row(0,"YYZ>LHR"));
  f.fav=1;pw_show(&f);want("your favourite gets a shout",row(0,"MY FAVE"));
  {int k[9],n=kinds(k),has=0;for(int i=0;i<n;i++)has|=k[i]==8;want("and a line of its own in the turn",has);}
  f.emerg=7700;pw_show(&f);want("an emergency still comes first",row(0," 7700"));
  want("the phone writes this by hand, so it stays put",__builtin_offsetof(PwFlight,fav)==164&&sizeof(PwFlight)==168);
  want("and so does this",sizeof(PwFav)==72&&__builtin_offsetof(PwFav,callsign)==18&&__builtin_offsetof(PwFav,air)==40&&__builtin_offsetof(PwFav,seen)==60&&__builtin_offsetof(PwFav,looked)==68);
  {PwFav q;memset(&q,0,sizeof q);pw_fav_set(&q,"hp-9921cmp");want("the longest tails fit",!strcmp(q.reg,"HP-9921CMP"));}
  // on a map: the plane's marker is on it wherever in the world it is, and closing it puts the board back
  {static uint16_t mb[PW_W*PW_H];void*work=calloc(1,PW_WORK_BYTES);pw_init(mb,0,work,0,0);uint32_t ms=900000;static const char*const HI[]={"HELLO","","","","",""};pw_page(HI,0);for(int i=0;i<200;i++)pw_tick(ms+=38);static uint16_t was[PW_W*(PW_H-PW_SKY)];memcpy(was,mb+PW_W*PW_SKY,sizeof was);
   static const struct{float la,lo;const char*a,*b;int air,hd;}M[]={{52.5f,-40,"YYZ","LHR",1,70},{62,-168,"YYZ","NRT",1,265},{-10,178,"YVR","SYD",1,225},{78,16,"","",1,359},{-54.8f,-68.3f,"","",0,0},{0,180,"","",1,-10}};
   for(unsigned i=0;i<sizeof M/sizeof*M;i++){PwFav q;memset(&q,0,sizeof q);pw_fav_set(&q,"C-FIVS");PwFlight o=seen("ACA856","B789",M[i].air?36000:0,480);o.heading=M[i].hd;pw_fav_look(&q,&o,M[i].air,M[i].la,M[i].lo,WHEN);strcpy(q.from,M[i].a);strcpy(q.to,M[i].b);pw_fav_map(&q,WHEN+40);
    int n=0;for(int p=0;p<PW_W*PW_H;p++)n+=mb[p]==pack(0xd8,0x14,0x5f);char m[40];snprintf(m,40,"map %u shows the plane",i);want(m,n>15*PW_K*PW_K&&n<400*PW_K*PW_K);want("and knows if it has a heading",M[i].air?q.dir>0&&q.dir<=180:!q.dir);pw_list_close();}
   for(int i=0;i<3;i++)pw_tick(ms+=38);want("closing the map puts the board back",!memcmp(was,mb+PW_W*PW_SKY,sizeof was));}
  printf("fav %d passed %d failed\n",ok,bad);return bad!=0;}
