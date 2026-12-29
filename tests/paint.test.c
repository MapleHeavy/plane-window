// Paint and special planes: every row fits the board, can be drawn, and the right plane gets the right paint.
#include "planewindow.c"
#include <stdio.h>
static int ok,bad;static void want(const char*n,int c){if(c)ok++;else{bad++;printf("FAIL %s\n",n);}}
static const Livery*paint(const char*cs,const char*type,const char*reg){PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,cs);strcpy(f.type,type);strcpy(f.reg,reg);return livery(&f);}
static int rare(const char*cs,const char*type,const char*reg){PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,cs);strcpy(f.type,type);strcpy(f.reg,reg);return pw_rarity(&f);}
static void row(const Livery*l){char m[64];snprintf(m,64,"%s name fits",l->name);want(m,strlen(l->name)<=14);const char*t=l->title;if(*t=='^')t++;int bars=0;
  for(;*t;t++){if(*t=='|'){bars++;continue;}snprintf(m,64,"%s title letter %c",l->name,*t);want(m,*t==' '||chi(*t));}snprintf(m,64,"%s one colour change at most",l->name);want(m,bars<=1);snprintf(m,64,"%s pattern",l->name);want(m,l->pat<=CROSS);}
int main(void){
  want("among: whole words only",among("N1A N2A","N1A")&&among("N1A N2A","N2A")&&!among("N1A N2A","N1")&&!among("N1A N2A","1A")&&!among("N1A N2A","")&&!among("10+01","0+01")&&among("10+01 10+02","10+02"));
  for(unsigned i=0;i<sizeof LV/sizeof*LV;i++)row(LV+i);for(unsigned i=0;i<sizeof LV2/sizeof*LV2;i++)row(LV2+i);for(unsigned i=0;i<sizeof FAME/sizeof*FAME;i++)row(&FAME[i].l);for(unsigned i=0;i<sizeof KIND/sizeof*KIND;i++)row(&KIND[i].l);row(&NASA);row(&BLUES);row(&TBIRDS);row(&REDS);row(&AIRSHIP);
  for(unsigned i=0;i<sizeof KIND/sizeof*KIND;i++){char t[8];sscanf(KIND[i].types,"%7s",t);int has=0;for(unsigned k=0;k<sizeof SH/sizeof*SH;k++)has|=!strcmp(SH[k].code,t);char m[64];snprintf(m,64,"%s has a shape",t);want(m,has);}
  want("FedEx is two colours",!strcmp(paint("FDX12","B77L","N850FD")->title,"^FED|EX")&&paint("FDX12","B77L","")->t2==0xf06a1e);
  want("Morningstar flies FedEx paint",!strcmp(paint("MAL8062","B752","C-FMOC")->title,"^FED|EX"));
  want("a shared paint job, first tail",!strcmp(paint("GAF955","A359","10+01")->name,"GERMAN AIR FRC"));want("and last tail",!strcmp(paint("GAF1","A359","10+03")->name,"GERMAN AIR FRC"));
  want("a famous tail beats its airline",!strcmp(paint("AAL100","B738","N915NN")->name,"TWA RETRO")&&rare("AAL100","B738","N915NN")==2);want("the next tail along is just American",!strcmp(paint("AAL100","B738","N914NN")->name,"AMERICAN"));
  want("Dreamlifter by type, whoever flies it",!strcmp(paint("GTI4512","BLCF","N780BA")->name,"DREAMLIFTER")&&rare("GTI4512","BLCF","N780BA")==2);
  want("water bombers are worth a look",rare("CGOGX","CL2T","C-GOGX")==1&&!strcmp(paint("CGOGX","CL2T","C-GOGX")->name,"WATER BOMBER"));
  want("NASA by callsign",!strcmp(paint("NASA817","GLF5","N95NA")->name,"NASA")&&rare("NASA817","GLF5","")==2);want("NASA by tail",!strcmp(paint("N577NA","B772","N577NA")->name,"NASA"));
  want("not everything starting NAS",strcmp(paint("NAS123","B738","")->name,"NASA")&&strcmp(paint("NASAL","C172","")->name,"NASA"));
  want("Spirit is gone",strcmp(paint("NKS123","A320","")->name,"SPIRIT"));want("Ryanair is in",!strcmp(paint("RYR4AB","B738","")->name,"RYANAIR"));want("Canadian North is in",!strcmp(paint("AKT123","B737","")->name,"CANADIAN NORTH"));
  want("the stuck Antonov wears Volga-Dnepr",!strcmp(paint("VDA1","A124","RA-82078")->name,"VOLGA-DNEPR")&&rare("VDA1","A124","RA-82078")==1);
  want("Goodyear by tail",!strcmp(paint("N2A","SHIP","N2A")->name,"GOODYEAR BLIMP")&&rare("N2A","SHIP","N2A")==2);want("any other airship",!strcmp(paint("DLZFN","SHIP","D-LZFN")->name,"AIRSHIP")&&rare("DLZFN","SHIP","D-LZFN")==1);
  want("NASA ER-2",!strcmp(paint("N806NA","U2","N806NA")->name,"NASA"));want("an Air Force U-2 is not NASA",strcmp(paint("DRAGON1","U2","80-1065")->name,"NASA"));
  want("Blue Angels",!strcmp(paint("BLUE1","F18S","")->name,"BLUE ANGELS")&&rare("BLUE1","F18S","")==2);want("an ordinary Hornet is not",strcmp(paint("VVJT12","F18S","166380")->name,"BLUE ANGELS")&&rare("VVJT12","F18S","166380")==0);
  want("JetBlue is not the Blue Angels",!strcmp(paint("JBU123","A320","")->name,"JETBLUE"));want("Thunderbirds",!strcmp(paint("TBIRD4","F16","")->name,"THUNDERBIRDS"));want("an ordinary F-16 is not",strcmp(paint("VIPER1","F16","")->name,"THUNDERBIRDS"));
  want("Red Arrows by tail",!strcmp(paint("RRR7401","HAWK","XX232")->name,"RED ARROWS"));want("a newer Hawk is not",strcmp(paint("VYT21","HAWK","ZK020")->name,"RED ARROWS"));
  want("Fat Albert",!strcmp(paint("ALBERT","C30J","170000")->name,"FAT ALBERT"));want("the next Hercules is not",strcmp(paint("RCH1","C30J","170001")->name,"FAT ALBERT"));
  want("Star Alliance by tail",!strcmp(paint("ACA848","B77W","C-FITL")->name,"STAR ALLIANCE"));want("the next Air Canada 777 is not",strcmp(paint("ACA848","B77W","C-FITM")->name,"STAR ALLIANCE"));
  want("Pratt 747SP",!strcmp(paint("PWC40","B74S","C-FPAW")->name,"PRATT WHITNEY")&&rare("PWC40","B74S","C-GTFF")==2);want("Honeywell 757",!strcmp(paint("N757HW","B752","N757HW")->name,"HONEYWELL"));want("a Delta 757 is not",!strcmp(paint("DAL1","B752","N6700")->name,"DELTA"));
  want("SkyTeam by tail",!strcmp(paint("DAL40","B764","N844MH")->name,"SKYTEAM"));want("the next Delta 767 is not",!strcmp(paint("DAL40","B764","N845MH")->name,"DELTA"));
  want("oneworld keeps the airline",!strcmp(paint("AAL100","B772","N791AN")->name,"AMERICAN")&&!strcmp(paint("AAL100","B772","N791AN")->title,"^ONEWORLD")&&rare("AAL100","B772","N791AN")==1);
  want("the next American 777 is plain",strcmp(paint("AAL100","B772","N792AN")->title,"^ONEWORLD")&&rare("AAL100","B772","N792AN")==0);
  want("private planes unchanged",!strcmp(paint("CFABC","C172","C-FABC")->name,"PRIVATE")&&rare("CFABC","C172","C-FABC")==0);want("C-FC** is a tail, not CANFORCE",rare("CFCSW","C172","C-FCSW")==0);want("real CANFORCE",rare("CFC01","CL60","")==1);want("real REACH",rare("RCH123","B738","")==1);
  {PwFlight f;memset(&f,0,sizeof f);strcpy(f.callsign,"FDX1");strcpy(f.type,"B77L");S=shape(&f);L=livery(&f);titled();want("big name",TN==5&&TSP==3&&THC>.9f);strcpy(f.callsign,"ACA1");L=livery(&f);titled();want("ordinary name",TN==10&&TSP==99&&TV0>.18f&&TV0<.3f&&TV1>.78f&&TV1<.84f);
   strcpy(f.callsign,"ICE1");L=livery(&f);titled();want("a long name is never blown up",THC<.7f);}
  printf("paint %d passed %d failed, %d airlines %d famous tails %d kinds\n",ok,bad,(int)(sizeof LV/sizeof*LV+sizeof LV2/sizeof*LV2),(int)(sizeof FAME/sizeof*FAME),(int)(sizeof KIND/sizeof*KIND));return bad;}
