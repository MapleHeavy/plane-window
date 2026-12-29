// Drawing on two cores at once gives the same picture as drawing on one, and sending only the board rows that changed never leaves an old one on the panel.
#include "planewindow.c"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
static int ok,bad;static void want(const char*n,int c){if(c)ok++;else{bad++;printf("FAIL %s\n",n);}}
static void(*job)(int);static void*other(void*a){(void)a;job(0);return 0;}
static void two(void(*fn)(int)){pthread_t t;job=fn;pthread_create(&t,0,other,0);fn(1);pthread_join(t,0);}
static uint16_t fb[PW_W*PW_H],glass[PW_W*PW_H];static struct{uint32_t sum[2][3000];int stale,sent,all;}*R; // shared by the two runs, which each get a fresh process
static void play(int pass){memset(fb,0,sizeof fb);memset(glass,0,sizeof panel);rng=7;T0=0;have=pend=gone=mode=0;S=0;L=0;yawd=zoom=zoomt=brg=rimk=MDIM=0;pw_cores(pass?two:0);pw_init(fb,0,calloc(1,PW_WORK_BYTES),0,0);
  static const char*const T[]={"B789","A388","DH8D","SLEI"};uint32_t t=1000;int n=0;
  for(int w=0;w<6;w++){pw_weather(w);pw_hour(w&1?22:13);PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,w==4?"FDX12":"ACA848");strcpy(f.type,T[w&3]);strcpy(f.reg,"C-FRSR");strcpy(f.from,"YYZ");strcpy(f.to,"LHR");f.heading=w&1?80:270;f.bearing=60+w*40;f.dist_km=7;f.alt_ft=21000;f.kts=440;f.rare=w==3?3:0;pw_show(&f);
    for(int i=0;i<220;i++){if(i==150){static const char*const B[]={" 12:34","TUE 29 DEC","TORONTO","","",""};pw_page(B,0);}if(i==190){pw_list(&f,1);pw_list_close();}
      pw_tick(t+=38);uint32_t h=5;for(int k=0;k<PW_W*PW_H;k++)h=h*31+fb[k];R->sum[pass][n++]=h;
      int d=pw_dirty(),a,b;if(d){pw_dirty_rows(&a,&b);if(a<b){memcpy(glass+a*PW_W,fb+a*PW_W,(size_t)(b-a)*PW_W*2);R->sent+=b-a;}R->all+=PW_H-PW_SKY;}
      if(memcmp(glass+PW_SKY*PW_W,fb+PW_SKY*PW_W,(size_t)(PW_H-PW_SKY)*PW_W*2))R->stale++;}}}
// The dots after a swipe go away again and leave nothing behind, also when the sky has a buffer of its own
static void dots(int own){static uint16_t was[PW_W*(PW_H-PW_SKY)];uint16_t*sky=own?malloc(PW_W*PW_SKY*2):0;const size_t n=sizeof was;static const char*const B[]={" 12:34","TUE 29 DEC","TORONTO","","",""};uint32_t t=1000;
  pw_cores(0);pw_init(fb,sky,calloc(1,PW_WORK_BYTES),0,0);pw_page(B,0);for(int i=0;i<200;i++)pw_tick(t+=38);memcpy(was,fb+PW_SKY*PW_W,n);pw_dirty();int a,b;pw_dirty_rows(&a,&b);
  pw_dots(0,8);pw_tick(t+=38);pw_dots(5,8);pw_tick(t+=38);want("dots show",memcmp(was,fb+PW_SKY*PW_W,n)&&pw_dirty()==2);for(int i=0;i<70;i++)pw_tick(t+=38);want("dots go",!memcmp(was,fb+PW_SKY*PW_W,n)&&pw_dirty()==2);}
int main(void){R=mmap(0,sizeof*R,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
  for(int p=0;p<2;p++){int st=1;if(!fork()){play(p);_exit(0);}wait(&st);want(p?"two cores finish":"one core finishes",!st);}
  want("two cores draw what one does",R->sum[0][0]&&!memcmp(R->sum[0],R->sum[1],sizeof R->sum[0]));want("the panel is never behind",!R->stale);want("and gets fewer rows",R->sent<R->all);dots(0);dots(1);
  printf("%d checks, %d failed. Board rows sent: %d%% of before\n",ok+bad,bad,(int)(R->sent*100LL/R->all));return bad>0;}
