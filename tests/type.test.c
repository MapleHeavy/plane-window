// The plane lists the app reads keep the old type when a tail number is handed on, so an airliner can turn up as a business jet.
// Known ones get their real type back, and a type an airline can't be flying is dropped. Everything else is left alone.
#include "planewindow.c"
#include <stdio.h>
static int ok,bad;static void want(const char*n,int c){if(c)ok++;else{bad++;printf("FAIL %s\n",n);}}
static const char*fix(const char*cs,const char*type,const char*reg){static PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,cs);strcpy(f.type,type);strcpy(f.reg,reg);pw_fix_type(&f);return f.type;}
static int is(const char*cs,const char*type,const char*reg,const char*to){return !strcmp(fix(cs,type,reg),to);}
int main(void){char m[80];
  for(unsigned i=0;i<sizeof HANDED/sizeof*HANDED;i++){const char*r=HANDED[i].reg,*w=HANDED[i].was,*n=HANDED[i].now;
    snprintf(m,80,"%s gets its real type",r);want(m,is("WJA100",w,r,n)&&is(r,w,r,n));
    snprintf(m,80,"%s is left alone once the list is right",r);want(m,is("WJA100",n,r,n));
    snprintf(m,80,"%s: the real type has a name and a shape",r);want(m,pw_size(n)>0&&strcmp(pw_type_name(n),n));
    for(unsigned k=0;k<i;k++){snprintf(m,80,"%s listed once",r);want(m,strcmp(HANDED[k].reg,r));}}
  // an airline flight with an impossible type loses it
  static const char*const NO[]={"GL7T","GLEX","CL35","C172","C56X","RC3","M20T","BE20","B350","B06","B407","B412","A139","A109","AS50","DH3T","PA31"};
  for(unsigned i=0;i<sizeof NO/sizeof*NO;i++){snprintf(m,80,"WestJet doesn't fly the %s",NO[i]);want(m,is("WJA100",NO[i],"C-SAMP",""));}
  // every airliner stays
  static const char*const YES[]={"A319","A320","A321","A19N","A20N","A21N","A332","A333","A339","A343","A359","A35K","A388","BCS1","BCS3","B37M","B38M","B39M","B3XM","B712","B737","B738","B744","B748","B752","B763","B772","B77L","B77W","B788","B789","B78X","E170","E75L","E75S","E190","E195","E290","E295","E135","E145","E45X","CRJ2","CRJ7","CRJ9","CRJX","DH8A","DH8C","DH8D","AT43","AT76","MD83","MD11"};
  for(unsigned i=0;i<sizeof YES/sizeof*YES;i++){snprintf(m,80,"an airline can fly the %s",YES[i]);want(m,is("ACA100",YES[i],"C-SAMP",YES[i]));}
  // private planes, business jet operators and freight companies with their own small jets keep what they have
  want("a private Global",is("C-SAMP","GL7T","C-SAMP","GL7T"));want("VistaJet's Global",is("VJT100","GL7T","9H-SAMP","GL7T"));want("a NetJets Citation",is("EJA100","C68A","N1SAMP","C68A"));want("a FedEx Challenger",is("FDX1","CL30","N1SAMP","CL30"));
  want("no type stays no type",is("ACA100","","C-SAMP",""));want("an air ambulance",is("ORN1","A139","C-GYNX","A139"));want("Santa",is("HOHOHO","SLEI","H0H-0H0","SLEI"));
  printf("%d checks, %d failed\n",ok+bad,bad);return bad!=0;}
