/* collaudo delle regole su PC: un pilota automatico segue delle tappe nel livello vero */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../src/game.h"
s32 camx,camy,camz; int bridge_yaw; static Game g; static int evs; static int prevk;
static void st(int k){ game_step(&g,k,k&~prevk); prevk=k; evs|=g.ev; }
static double X(){return g.x/4096.;} static double Y(){return g.y/4096.;} static double Z(){return g.z/4096.;}
static int dirkeys(double tx,double tz){ int want=(int)(atan2(tx-X(),tz-Z())/M_PI*512)&1023; g.camyaw=want; return K_UP; }  /* camera allineata: si va dritti */
static void tp(double x,double y,double z){ game_reset(&g); prevk=0; evs=0; g.x=x*4096;g.y=y*4096;g.z=z*4096; for(int i=0;i<5;i++)st(0); }
/* va a (x,z); jump: 0 mai, 1 se bloccata, 2 salto continuo. restituisce i passi */
static int go(double x,double z,int jump,int max){ int stuck=0; double lx=X(),lz=Z(); int hold=0; for(int i=0;i<max;i++){ if(hypot(X()-x,Z()-z)<.7)return i; int k=dirkeys(x,z); if(g.st==ST_HANG)k=(i&8)?K_A:0;
    else { if(i%10==0){ if(hypot(X()-lx,Z()-lz)<.35)stuck++; else stuck=0; lx=X();lz=Z(); } if(jump&&stuck>=1&&hold<=0&&(g.st==ST_GROUND||g.st==ST_SWIM)){ hold=60; } if(hold>0){ hold--; if(hold>30||(hold<24&&hold>2))k|=K_A; } }
    st(k); if(g.st==ST_JOY)for(int q=0;q<130;q++)st(0); } return -1; }
static int ok,bad; static void chk(const char*n,int c){ printf("%s %-34s x %.1f y %.1f z %.1f stato %d chiavi %d rubini %d\n",c?"OK ":"NO ",n,X(),Y(),Z(),g.st,g.nk,g.nr); if(c)ok++; else bad++; }
int main(){
  double m;
  tp(-82,2,0); chk("partenza a terra",g.st==ST_GROUND&&fabs(Y()-2)<.01);
  m=0; for(int i=0;i<60;i++){ st(K_A); if(Y()>m)m=Y(); } printf("salto %.2f\n",m-2);
  tp(-82,2,0); m=0; for(int i=0;i<100;i++){ st(i<20||i>24?K_A:0); if(Y()>m)m=Y(); } printf("doppio salto %.2f\n",m-2); chk("ricade",g.st==ST_GROUND);
  tp(-82,2,-5); g.ang=256; g.camyaw=256; for(int i=0;i<40;i++)st(K_UP); double x0=X(); st(K_UP|K_B); st(K_UP|K_B|K_A); while(g.st==ST_AIR)st(K_UP|K_B); printf("salto in lungo %.2f\n",X()-x0);
  tp(-82,2,0); { int r=go(-58,0,0,600),q=go(-44.5,0,0,300); chk("ponte di legno",r>0&&q>0&&fabs(Y()-4)<.6); }
  go(-35,7,0,300); { int r=go(-22.5,7,0,400); chk("entra dal portone",r>0&&fabs(Y()-4)<.1); }
  { double a0=(5+.5)*M_PI/4; go(-11+9.6*sin(a0-.5),7+9.6*cos(a0-.5),1,400); int f=0; for(int i=0;i<=9;i++){ double a=a0+i*M_PI/4*.98; if(!i)a+=.35; double r=i>=8?4.6:7.0; if(i==9)a=a0+8*M_PI/4+.3; if(go(-11+r*sin(a),7+r*cos(a),0,300)<0){ f=1; printf("rampa %d: %.1f %.1f %.1f\n",i,X(),Y(),Z()); } } chk("rampa del mastio",!f&&Y()>12.8); }
  { int r=go(-11+3.5,7+2.6,0,200); r=go(-11+3.5,7,1,300); for(int i=0;i<60;i++)st(0); chk("blocco sulla terrazza",Y()>15.4); r=go(-11,7,1,400); for(int i=0;i<90;i++)st(0); chk("chiave della torre",g.keys&1); }
  tp(-50,3,14); chk("cade nel fiume e nuota",g.st==ST_AIR||g.st==ST_SWIM); for(int i=0;i<80;i++)st(0); chk("nuota",g.st==ST_SWIM);
  { int r=go(-40,14,1,900); chk("esce arrampicandosi (quota 4)",r>0&&Y()>3.9); }
  tp(-50,1,-15); for(int i=0;i<80;i++)st(0); { int r=go(-62,-15,0,900); chk("spiaggia del prato",r>0&&Y()>1.9); }
  tp(-14,1,-38); for(int i=0;i<80;i++)st(0); { int r=go(-14,-27,0,900); chk("spiaggia del castello",r>0&&Y()>3.9); }
  tp(6,1,-.5); for(int i=0;i<80;i++)st(0); { int r=go(22,-.5,0,900); chk("spiaggia del forte",r>0&&Y()>5.9); }
  tp(7,4,-19); { int r=0; while(g.time%720>60)st(0); r=go(21,-19,0,500); chk("ponte girevole",r>0&&Y()>5.9); }
  { int r=go(28,-19,0,300); chk("porta del forte",r>0); r=go(30,-11,1,300); r=go(38,-9.8,0,300); r=go(46,-9.8,0,300); chk("uscita est",r>0); }
  { double t0=245*M_PI/180; int f=0; for(int k=0;k<=20;k++){ double a=t0-k*M_PI/6,ro=24+(11.6-24)*k/21.-2.7; if(go(65+ro*sin(a),ro*cos(a),0,500)<0){ f=1; printf("tappa %d\n",k); break; } } chk("sentiero a spirale",!f&&Y()>21); go(65,0,0,300); chk("chiave della collina",g.keys&2); }
  tp(30.6,6,-14); for(int i=0;i<10;i++)st(0); st(K_B); chk("entra nel cannone",g.st==ST_CANNON); for(int i=0;i<20;i++)st(0); st(K_A); m=0; for(int i=0;i<400&&g.st!=ST_GROUND&&g.st!=ST_SWIM;i++){ st(0); if(Y()>m)m=Y(); } printf("quota massima volo %.1f\n",m); chk("atterra sull'isola",Y()>19.5);
  go(20,23,0,300); chk("chiave dell'isola",g.keys&4); { int r=go(19,16.8,0,300); for(int i=0;i<60;i++)st(0); printf("warpT %d off %d\n",g.warpT,g.warpOff); chk("pedana verso il prato",X()<-60); }
  for(int i=0;i<60;i++)st(0); go(-66,-9,0,200); go(-72,-9,0,200); for(int i=0;i<60;i++)st(0); chk("pedana verso il forte",X()>40);
  extern const s16 ruby[][3]; for(int i=0;i<NRUBY;i++){ int fp; double x=ruby[i][0]/256.,y=ruby[i][1]/256.,z=ruby[i][2]/256.; s32 f=find_floor(ruby[i][0],ruby[i][1],ruby[i][2],&fp); printf("rubino %d (%.1f %.1f %.1f) terreno %.2f\n",i,x,y,z,f/256.); }
  /* passeggiata casuale: non deve mai finire sotto il terreno o incastrarsi in stati strani */
  srand(5); int sotto=0,out=0; for(int run=0;run<60;run++){ static const float S[8][3]={{-70,2,5},{-36,4,-10},{-18,4,12},{0,4,-18},{30,6,-15},{50,6,5},{65,22,0},{-11,13,2}}; const float*s=S[run%8]; tp(s[0],s[1],s[2]); int k=0; for(int i=0;i<3000;i++){ if(rand()%25==0){ static const int D[9]={0,K_UP,K_UP,K_UP,K_LEFT,K_RIGHT,K_DOWN,K_UP|K_LEFT,K_UP|K_RIGHT}; k=D[rand()%9]|(rand()%3==0?K_A:0)|(rand()%7==0?K_B:0)|(rand()%5==0?K_L:0)|(rand()%5==0?K_R:0); } st(k);
      if(g.st==ST_GROUND){ int fp; s32 f=find_floor(g.x>>4,g.y>>4,g.z>>4,&fp); if(f<-U(1))sotto++; } if(Y()<-1.5)out++; if(g.st>6)out++; } } printf("casuale: %d %d\n",sotto,out); chk("cammino casuale",!sotto&&!out);
  printf("%d ok, %d no\n",ok,bad); return bad; }
