// The window shape: the picture reaches past the plastic, the rim line shows just inside it, and nothing runs out of room.
// Build it once plain for the screen, and once with -DPW_K=3 -DPW_TALL=48 for the phone, which has no plastic in front.
#include "planewindow.c"
#include <stdio.h>
#include <stdlib.h>
static int ok,bad;static void want(const char*n,int c){if(c)ok++;else{bad++;printf("FAIL %s\n",n);}}
// The case's opening, worked out here from the print: 52 x 93 mm with 15 mm corners, on 0.198 mm pixels. The phone's window is its whole picture, same corners for its width.
#define CASE (PW_K==1)
static float OA,OB,OR; // half width, half height, corner
static float in(float x,float y){float u=fabsf(x-PW_W/2.f)-(OA-OR),v=fabsf(y-PW_H/2.f)-(OB-OR),o=sqrtf((u>0?u*u:0)+(v>0?v*v:0));return OR-o-fminf(fmaxf(u,v),0);} // pixels inside the edge
static uint16_t fb[PW_W*PW_H];
static int black(const uint16_t*p,int x,int y){return !p[y*PW_W+x];}
int main(void){
  OA=CASE?52/.198f/2:PW_W/2.f;OB=CASE?93/.198f/2:PW_H/2.f;OR=CASE?15/.198f:OA*30/52;
  pw_init(fb,0,calloc(1,PW_WORK_BYTES),0,0);pw_hour(13);
  PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,"ACA1446");strcpy(f.type,"BCS3");strcpy(f.from,"YYZ");strcpy(f.to,"YOW");f.bearing=90;f.dist_km=4;pw_show(&f);
  uint32_t t=1000;for(int i=0;i<200;i++)pw_tick(t+=33);

  int dark=0,slip=0,outside=0;for(int y=0;y<PW_H;y++)for(int x=0;x<PW_W;x++){float d=in(x+.5f,y+.5f);if(d>0&&black(fb,x,y))dark++;if(CASE&&d>-3&&black(fb,x,y))slip++;if(d<(CASE?-9:-1)&&!black(fb,x,y))outside++;}
  want("no black inside the opening",!dark);want("still no black with the case 3 pixels off",!slip);want("black well outside it",!outside);

  want("room to spare for the rim",nrim>0&&nrim<MAXRIM);int gap=0,wrong=0,strongest=0;
  {static uint8_t got[PW_H][PW_W];for(int i=0;i<nrim;i++)got[RM[i].y][RM[i].x]=(uint8_t)(RM[i].lh|1);
   for(int y=0;y<PW_H;y++)for(int x=0;x<PW_W;x++){float d=in(x+.5f,y+.5f)/PW_K;if(d>.5f&&d<5&&!got[y][x])gap++;int l=got[y][x]&254;if(l==254&&(d<1.5f||d>5.5f))wrong++;if(d>3.2f&&d<3.8f&&l!=254)strongest++;}}
  want("the rim goes all the way round",!gap);want("the line is 3 to 4 pixels inside the edge",!strongest);want("and nowhere else",!wrong);
  int under=0;for(int i=0;i<nrim;i++)for(int c=0;c<nc;c++){int W=C[c].big?PW_BIG_W:PW_SML_W,H=C[c].big?PW_BIG_H:PW_SML_H;if(RM[i].y>=PW_SKY&&RM[i].x>=C[c].x&&RM[i].x<C[c].x+W&&RM[i].y>=C[c].y&&RM[i].y<C[c].y+H)under++;}want("the rim never touches the letters",!under);

  // the glow points at the plane: straight up, right, and into a corner
  static const int B[]={0,60,90,150,180,270,335};for(unsigned k=0;k<sizeof B/sizeof*B;k++){F.bearing=B[k];for(int i=0;i<150;i++)pw_tick(t+=33);
    float a=B[k]*PI/180,sx=sinf(a),sy=-cosf(a),r=0;while(in(PW_W/2.f+sx*r,PW_H/2.f+sy*r)>3.5f*PW_K)r+=.25f; // walk out to the line
    int x=(int)(PW_W/2.f+sx*r),y=(int)(PW_H/2.f+sy*r);uint16_t c=fb[y*PW_W+x],o=fb[(PW_H-1-y)*PW_W+PW_W-1-x];char m[64];snprintf(m,64,"glow at %d degrees is amber",B[k]);want(m,(c>>11)>24&&(c&31)<14);snprintf(m,64,"and not on the far side at %d",B[k]);want(m,!((o>>11)>24&&(o&31)<14));}

  // opening and closing a page puts the board back exactly
  F.bearing=90;gone=0;for(int i=0;i<200;i++)pw_tick(t+=33);
  pw_list(&f,1);int hole=0;for(int y=0;y<PW_H;y++)for(int x=0;x<PW_W;x++)if(in(x+.5f,y+.5f)>(CASE?-3:0)&&black(fb,x,y))hole++;want("the list fills the opening too",!hole);
  pw_list_close();for(int i=0;i<60;i++)pw_tick(t+=33);hole=0;for(int y=0;y<PW_H;y++)for(int x=0;x<PW_W;x++)if(in(x+.5f,y+.5f)>(CASE?-3:0)&&black(fb,x,y))hole++;want("and so does the board after it",!hole);
  pw_shade(1,"GOOD NIGHT");hole=0;for(int y=0;y<PW_H;y++)for(int x=0;x<PW_W;x++)if(in(x+.5f,y+.5f)>(CASE?-3:0)&&!pw_shade_over(0,x,y))hole++;want("the shade covers the opening",!hole);
  static PwLog G;G.pages=1;G.year="2026";for(int i=0;i<3;i++){G.foot[i][0]="TOTAL HOURS";G.foot[i][1]="114.1";}
  pw_log(&G);int tight=0;for(int y=LFOOT;y<PW_H;y++)for(int x=0;x<PW_W;x++){uint16_t c=fb[y*PW_W+x];if((c>>11)<12&&(c&31)>12&&in(x+.5f,y+.5f)<4*PW_K)tight++;}want("the logbook's totals stay clear of the edge",!tight);pw_list_close();
  int n=nrim;pw_flat(1);want("no rim when the phone is sideways",!nrim&&!inset[0]);
  printf("window %d passed %d failed, rim %d of %d\n",ok,bad,n,MAXRIM);return bad;}
