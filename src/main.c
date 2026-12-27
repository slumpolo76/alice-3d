/* Alice 3D: ciclo principale, telecamera, sprite di Alice, scritte e suoni. */
#include "render.h"
#include "assets.h"
#include "game.h"
#include "intro.h"
#include "music.h"
#include "splash.h"
#define REG(a) (*(volatile u16*)(a))
#define REG32(a) (*(volatile u32*)(a))
#define KEYS_ ((~REG(0x04000130))&0x3ff)
/* i tasti si leggono a ogni vblank, cosi' anche un tocco breve non si perde */
static volatile u32 kpress,klast=0x3ff,vbl;
/* musica: Direct Sound A letto dalla cartuccia col DMA 1, timer 0 a 18157 Hz; riparte da capo ogni MUSIC_FRAMES vblank */
static volatile int musleft;
__attribute__((section(".iwram.isr"),target("arm"),noinline)) void isr(void){ u32 k=(~REG(0x04000130))&0x3ff; kpress|=k&~klast; klast=k; vbl++; if(musleft&&--musleft==0){ REG(0x040000C6)=0; REG32(0x040000BC)=(u32)MUSIC; REG(0x040000C6)=0xB600; musleft=MUSIC_FRAMES; } REG(0x04000202)=1; REG(0x03007FF8)|=1; }
static Game g; static u16 oam[128*4]; static int no; u32 dbg[8];
/* ---- scritte: OBJ hardware ---- */
#define TILE_FONT 512
#define TILE_BOX (512+NFONT*2)
#define TILE_ICON (TILE_BOX+32)
static void objp(int a0,int a1,int a2){ if(no<128){ oam[no*4]=a0;oam[no*4+1]=a1;oam[no*4+2]=a2; no++; } }
static int gl(int ch){ return ch>=96&&ch<=101?ch-32:ch==1?NFONT-2:ch==2?NFONT-1:(ch>='a'&&ch<='z')?ch-64:ch-32; }
static int twidth(const char*s){ int w=0; for(;*s&&*s!='\n';s++)w+=FONTW[gl((u8)*s)]; return w; }
static int text(int x,int y,const char*s){ int x0=x; for(;*s;s++){ if(*s=='\n'){ x=x0;y+=12;continue; } int k=gl((u8)*s); if(k){ objp((y&255)|0x8000,(x&511),(TILE_FONT+k*2)); } x+=FONTW[k]; } return x; }
static void ctext(int y,const char*s){ text(120-twidth(s)/2,y,s); }
static void boxbg(int y,int rows){ for(int r=0;r<rows;r++)for(int i=0;i<7;i++) objp(((y+r*16)&255)|0x4400,(i*32+8)|0x8000,TILE_BOX|0x3000); }
/* ---- suoni (PSG) ---- */
static void ch1(int sw,int env,int f){ REG(0x04000060)=sw; REG(0x04000062)=env; REG(0x04000064)=0x8000|f; }
static void ch2(int env,int f){ REG(0x04000068)=env; REG(0x0400006C)=0x8000|f; }
static void noise(int env,int p){ REG(0x04000078)=env; REG(0x0400007C)=0x8000|p; }
static const u16 *mel; static int melT; static const u16 M_KEY[]={1547,1650,1714,1798,1714,1798,1798,0},M_RUBY[]={1750,1849,0},M_WARP[]={1546,1650,1750,1849,0},M_ALL[]={1547,1547,1650,1714,1650,1714,1798,1798,1849,1849,1899,1899,0};
static void musicvol(int half){ REG(0x04000082)=half?0x0302:0x0306; }
static void musicstart(void){
  musleft=0; REG(0x04000102)=0; REG(0x040000C6)=0; REG(0x04000082)=0x0B06; REG32(0x040000C0)=0x040000A0; REG(0x04000100)=65536-924; u32 v=vbl; while(vbl==v){}
  REG32(0x040000BC)=(u32)MUSIC; REG(0x040000C6)=0xB600; musleft=MUSIC_FRAMES; REG(0x04000102)=0x80; }
static void sfx(int e){
  if(e&EV_JUMP)ch1(0x25,0xA180,1500); if(e&EV_FLIP)ch1(0x25,0xA180,1650); if(e&EV_WALL)ch1(0x25,0xB180,1580); if(e&EV_SPIN)noise(0x7200,0x33); if(e&EV_LAND)noise(0x5100,0x55); if(e&EV_SPLASH)noise(0x6300,0x42); if(e&EV_CANNON)noise(0xF500,0x64);
  if(e&EV_RUBY)mel=M_RUBY,melT=0; if(e&EV_KEY)mel=M_KEY,melT=0; if(e&EV_ALL)mel=M_ALL,melT=0; if(e&EV_WARP)mel=M_WARP,melT=0;
  if(mel){ musicvol(1); if(melT%7==0){ int f=mel[melT/7]; if(!f){mel=0;musicvol(0);return;} ch2(0xA280,f); } melT++; }
}
/* ---- Alice ---- */
static void add_alice(void){
  int f=A_IDLE,ang=g.ang; s32 y=g.y>>4; int clip=0; u32 t=g.time; int air=g.st==ST_AIR;
  switch(g.st){
  case ST_GROUND: if(g.landT>4&&g.sp<Q(.05))f=A_LAND; else if(g.crouch)f=g.slide?A_LAND:g.sp>Q(.012)?A_CRAWL+((g.walk>>10)&3):A_CROUCH; else if(g.sp>Q(.10))f=A_RUN+((g.walk/1500)&7); else if(g.sp>Q(.01))f=A_WALK+((g.walk/900)&7); else f=(t%190)<8?A_BLINK:A_IDLE+((t/22)&3); break;
  case ST_AIR: if(g.spin){ f=A_SPIN; ang+=(26-g.spin)*80; } else if(g.air==AIR_FLIP&&g.t<30)f=A_FLIP+((g.t*8/30)&7); else if(g.air==AIR_LONG)f=A_LONG; else if(g.air==AIR_FLY)f=g.t<70?A_LONG:A_FALL; else if(g.air==AIR_WALL&&g.t<14)f=A_WALL; else f=g.vy>Q(.08)?A_RISE:g.vy>-Q(.06)?A_APEX:A_FALL; break;
  case ST_SWIM: f=g.sp>Q(.02)?A_SWIM+((t/9)&3):A_FLOAT+((t/24)&1); clip=60; break;
  case ST_HANG: f=A_HANG; break; case ST_CLIMB: f=g.t<11?A_CLIMB:A_CLIMB+1; break;
  case ST_JOY: f=g.t<14?A_IDLE:A_TAUNT+((g.t/14)&1); break; case ST_CANNON: return; }
  int d=((ang-g.camyaw+512+16)>>5)&31; d=(32-d)&31;
  const Frame*F=&AFR[f*32+d]; Obj o; o.x=g.x>>4;o.y=y;o.z=g.z>>4;o.ay=y+U(.9);o.type=O_SPR;o.img=ALICED+F->off;o.w=F->w;o.h=F->h;o.ox=32-F->x;o.oy=57-F->y;o.scale=2185;o.snap=1;o.clip=clip?clip-F->y:0; if(clip&&o.clip<1)return; obj_add(&o);
  if(g.st!=ST_SWIM){ int p; s32 fl=air?find_floor(o.x,y,o.z,&p):g.st==ST_GROUND||g.st==ST_JOY?y:-U(100); if(fl<0&&y>=0&&air&&fl>-U(100))fl=0; if(fl>-U(50)){ s32 h=y-fl; int w=34-(h>>7); if(w<14)w=14; Obj s=o; s.type=O_SHADOW; s.y=fl; s.ay=fl+24; s.w=w; s.h=w*3/8; s.ox=w/2; s.oy=s.h/2; s.clip=0; s.snap=0; obj_add(&s); } }
}
static const s32 DH[7]={U(4.6),U(4.8),U(1.2),U(1.7),U(1.7),U(1.7),U(3)};
static void add_objs(void){
  u32 t=g.time;
  for(int i=0;i<NDECO;i++){ const Deco*d=&deco[i]; const Spr*s=&SPRI[d->kind]; Obj o; o.x=d->x;o.y=d->y;o.z=d->z;o.ay=d->y+U(.8);o.type=O_SPR;o.img=SPRD+s->off;o.w=s->w;o.h=s->h;o.ox=d->kind==6?s->w/8:s->w/2;o.oy=s->h;o.scale=(DH[d->kind]<<8)/s->h;o.snap=0;o.clip=0; obj_add(&o); 
    if(d->kind<2||d->kind==5){ s32 a=o.x-camx,b=o.z-camz; if(a<U(26)&&a>-U(26)&&b<U(26)&&b>-U(26)){ o.type=O_SHADOW;o.ay=d->y+24;o.w=d->kind==5?64:88;o.h=30;o.ox=o.w/2;o.oy=15;o.scale=2185; obj_add(&o); } } }
  for(int i=0;i<NRUBY;i++) if(!(g.rubies>>i&1)){ const Spr*s=&SPRI[S_RUBY+((t/6+i*3)%12)]; Obj o; o.x=ruby[i][0];o.y=ruby[i][1]+((SN(t*8+i*200)*U(.12))>>14);o.z=ruby[i][2];o.ay=o.y;o.type=O_SPR;o.img=SPRD+s->off;o.w=s->w;o.h=s->h;o.ox=12;o.oy=12;o.scale=2500;o.snap=1;o.clip=0; obj_add(&o); }
  for(int i=0;i<NKEY;i++) if((!(g.keys>>i&1)&&(i!=3||g.nr==NRUBY))||(g.st==ST_JOY&&g.joyKey==i)){ const Spr*s=&SPRI[S_KEY+((t/5)&15)]; Obj o; o.x=gkey[i][0];o.y=gkey[i][1]+((SN(t*8)*U(.15))>>14);o.z=gkey[i][2]; if(g.st==ST_JOY&&g.joyKey==i){ o.x=g.x>>4;o.z=g.z>>4;o.y=(g.y>>4)+U(2.5); } o.ay=o.y;o.type=O_SPR;o.img=SPRD+s->off;o.w=s->w;o.h=s->h;o.ox=16;o.oy=16;o.scale=3400;o.snap=0;o.clip=0; obj_add(&o); }
  { Obj o={BRX,BRY,BRZ,BRY+U(.05),0,0,0,0,0,0,O_BRIDGE,0,0,0}; obj_add(&o); }
}
/* ---- telecamera ---- */
#define PITCH 46
static s32 cdist=U(6);
static void camera(void){
  if(g.st==ST_CANNON){ view_set(CANX+((SN(g.cyaw)*U(1.6))>>14),CANY+U(3),CANZ+((CS(g.cyaw)*U(1.6))>>14),g.cyaw,-(g.cel-50)); return; }
  s32 ty=g.y>>4; if(g.st==ST_AIR&&ty>g.floory&&g.air!=AIR_FLY)ty=ty<g.floory+U(1.5)?g.floory:ty-U(1.5); g.camy+=(ty-g.camy)>>2;
  s32 f[3]={g.x>>4,g.camy+U(1.45),g.z>>4}; int yaw=g.camyaw; s32 c=CS(PITCH),s=SN(PITCH),D=U(6);
  s32 b[3]={f[0]-((((SN(yaw)*c)>>14)*D)>>14),f[1]+((s*D)>>14),f[2]-((((CS(yaw)*c)>>14)*D)>>14)};
  int t=raycast(f,b); s32 want=(D*t)>>12; if(t<4096)want-=U(.35); if(want<U(1))want=U(1);
  if(want<cdist)cdist=want; else cdist+=(want-cdist+3)>>2; if(cdist>D)cdist=D;
  b[0]=f[0]-((((SN(yaw)*c)>>14)*cdist)>>14); b[1]=f[1]+((s*cdist)>>14); b[2]=f[2]-((((CS(yaw)*c)>>14)*cdist)>>14);
  if(b[1]<U(.6))b[1]=U(.6);
  view_set(b[0],b[1],b[2],yaw,PITCH);
}
static void copy32(const void*s,void*d,int n){ const u32*a=s;u32*b=d; n>>=2; while(n--)*b++=*a++; }
static char*num(char*p,int v){ if(v>9)*p++='0'+v/10; *p++='0'+v%10; return p; }
static void hud(int pause,int info){
  no=0;
  if(pause){
    ctext(6,"PAUSA"); static const char*OB[4]={"LA TORRE DEL CASTELLO","LA CIMA DELLA COLLINA","L'ISOLA VOLANTE","GLI 8 RUBINI"};
    for(int i=0;i<4;i++){ int y=26+i*14; if(g.keys>>i&1)objp(y|0,0x4000|14,(TILE_ICON+4)|0x2000); text(34,y,OB[i]); }
    { int x=text(14,88,"SELECT: GRAFICA "); text(x,88,fast?"VELOCE":"DETTAGLIATA"); } text(14,104,"START: CONTINUA"); text(14,120,"L+R+A: RICOMINCIA"); 
  } else {
    char b[16],*p; objp(4,0x4000|4,(TILE_ICON)|0x1000); p=num(b,g.nr); *p++='/'; *p++='8'; *p=0; text(22,4,b);
    objp(4,0x4000|196,(TILE_ICON+4)|0x2000); p=num(b,g.nk); *p++='/'; *p++='4'; *p=0; text(213,4,b);
    const char*m=0; if(info)m=fast?"GRAFICA VELOCE":"GRAFICA DETTAGLIATA"; 
    else if(g.st==ST_JOY)m=g.nk==NKEY?"HAI TROVATO TUTTE LE CHIAVI!\nGRAZIE PER AVER GIOCATO":"CHIAVE D'ORO!"; else if(g.st==ST_CANNON){ text(116,72,"+"); m="CROCE: MIRA  A: SPARA  B: ESCI"; }
    else if(g.msg==100)m="8 RUBINI! UNA CHIAVE \141 APPARSA\nVICINO AL CASTELLO, A SUD" ;
    else if(g.msg>=0)m=sign_[g.msg].t;
    if(m){ int l=1; for(const char*q=m;*q;q++)l+=*q=='\n'; int y=154-l*12-2; int w=0; for(const char*q=m;;){ int k=twidth(q); if(k>w)w=k; while(*q&&*q!='\n')q++; if(!*q)break; q++; } text(120-w/2,y,m); boxbg(y-3,l==1?1:l==2?2:3); }
  }
  for(int i=no;i<128;i++)oam[i*4]=0x200;
}
static void show_oam(void){ for(int i=0;i<512;i++)((volatile u16*)0x07000000)[i]=oam[i]; }
static void bgpal(const u16*p){ for(int i=0;i<256;i++)((volatile u16*)0x05000000)[i]=p[i]; }
/* ---- sigla GBA Revive Project, come in GBA Rally: il contorno rosso si disegna, poi "GBA" e "REVIVE PROJECT" ---- */
static void waitv(void){ u32 v=vbl; while(vbl==v){} }
static void plot(int pos,int c){ volatile u16*p=(volatile u16*)0x06000000+(pos>>1); u16 v=*p; *p=(pos&1)?(v&255)|(c<<8):(v&0xff00)|c; }
static u16 rgb5(int r,int gg,int b,int k){ return ((r*k)>>11)|(((gg*k)>>11)<<5)|(((b*k)>>11)<<10); }
static void ramps(int kr,int kg,int kv){ volatile u16*P=(volatile u16*)0x05000000; for(int i=0;i<16;i++){ P[i]=rgb5(i*228/15,i*3/15,i*19/15,kr); P[16+i]=rgb5(i*17,i*17,i*17,kg); P[32+i]=rgb5(i*17,i*17,i*17,kv); } P[48]=rgb5(255,190,180,kr); }
static int ease(int f,int from,int len){ int t=f-from; return t<=0?0:t>=len?256:(t<<8)/len; }
static void splash(void){
  for(int i=0;i<240*160/2;i++)((volatile u16*)0x06000000)[i]=0; 
  ramps(256,0,0); waitv(); REG(0x04000050)=0; REG(0x04000000)=4|0x400;
  for(int i=0;i<SPL_N[1];i++)plot(SPL_GPOS[i],SPL_GCOL[i]); for(int i=0;i<SPL_N[2];i++)plot(SPL_VPOS[i],SPL_VCOL[i]);
  int head=0,tail=0,n=SPL_N[0]; kpress=0;
  for(int f=0;f<196;f++){ waitv(); sfx(f==46?EV_RUBY:0); if(f==12)ch1(0x57,0x8380,900);
    if(kpress&(K_START|K_A)){ kpress=0; if(f>15&&f<172)f=172; }
    int kr=256-ease(f,176,18); ramps(kr,(ease(f,46,12)*kr)>>8,(ease(f,62,18)*kr)>>8);
    int to=(ease(f,12,34)*n)>>8,t2=f>48?n:to-n/14; while(head<to){ plot(SPL_RPOS[head],48); head++; } while(tail<t2){ plot(SPL_RPOS[tail],SPL_RCOL[tail]); tail++; } }
}
/* ---- titolo: la faccia di Alice, fotogrammi gia' pronti con una tavolozza propria. Esce con START o A. ---- */
#define DARK 0xF4      /* scurisce BG2, sprite e sfondo */
static void intro(void){
  int page=0,k=0,rounds=0,fade=16,out=0; u32 at=vbl,t=0; REG(0x04000050)=DARK; REG(0x04000054)=16; bgpal(INTROP); mel=0; kpress=0; musicstart();
  for(;;){
    REG32(0x040000D4)=(u32)INTROD[k]; REG32(0x040000D8)=page?0x0600A000:0x06000000; REG32(0x040000DC)=0x84000000|9600;
    no=0; if(k>=IN_LOOP&&(t%100)<70)ctext(147,"PREMI START"); for(int i=no;i<128;i++)oam[i*4]=0x200;
    u32 due=at+(k>=IN_LOOP&&k<IN_WINK2?4:2); if((s32)(vbl-due)>=0)due=vbl+1; 
    while((s32)(vbl-due)<0){ u32 v=vbl; while(vbl==v){} t++; sfx(0); if(out){ if(fade<16)fade++; } else if(fade)fade--; REG(0x04000054)=fade; }
    at=vbl;
    REG(0x04000000)=4|0x400|0x1000|0x40|(page?0x10:0); page^=1; show_oam();
    if(k==IN_WINK||k==IN_WINK2+3)sfx(EV_RUBY);
    if(kpress&(K_START|K_A))out=1; if(out&&fade==16)break;
    if(++k==IN_WINK2&&++rounds<2)k=IN_LOOP; else if(k==IN_END){ k=IN_LOOP; rounds=0; }
  }
  mel=0; musicvol(0); kpress=0; bgpal(PALD);
}
int main(void){
  REG(0x04000204)=0x4317; REG(0x05000000)=0; REG(0x04000000)=0;   /* schermo nero durante il caricamento */
  for(int i=0;i<256;i++)((volatile u16*)0x05000200)[i]=0;
  volatile u16*op=(volatile u16*)0x05000200; op[1]=0x7fff; op[2]=0x1882; for(int i=0;i<32;i++)op[16+i]=ICONP[i]; op[49]=0x2863;
  copy32(FONTD,(void*)0x06014000,NFONT*64);
  { u32*b=(u32*)(0x06010000+TILE_BOX*32); for(int i=0;i<256;i++)b[i]=0x11111111; }
  copy32(ICOND,(void*)(0x06010000+TILE_ICON*32),256);
  REG(0x04000050)=0x3F00&0; REG(0x04000050)=0x2400|0; REG(0x04000052)=0x0709;
  REG(0x04000084)=0x80; REG(0x04000080)=0x3377; REG(0x04000082)=2;
  REG(0x04000108)=0; REG(0x0400010A)=0x83;     /* 16384 Hz: la fisica fa sempre 60 passi al secondo */
  render_init(); REG32(0x03007FFC)=(u32)isr; REG(0x04000004)=8; REG(0x04000200)=1; REG(0x04000208)=1; splash(); intro(); game_reset(&g); int page=0,pause=0,info=0; u16 last=REG(0x04000108); u32 acc=0;
  for(;;){
    REG(0x04000208)=0; int pr=kpress; kpress=0; int keys=klast|pr; REG(0x04000208)=1; u16 now=REG(0x04000108); u32 el=(u16)(now-last); last=now; acc+=el*60; int steps=acc>>14; acc&=16383; if(steps>6)steps=6;
    if(pr&K_SEL){ fast^=1; info=50; } if(info>0&&(info-=steps)<0)info=0;
    if(pause){ if(pr&K_START)pause=0; if((keys&(K_L|K_R))==(K_L|K_R)&&(pr&K_A)){ intro(); game_reset(&g); cdist=U(6); pause=0; last=REG(0x04000108); acc=0; } }
    else if(pr&K_START)pause=1;
    else { for(int i=0;i<steps;i++){ game_step(&g,keys,pr); pr=0; keys=klast; sfx(g.ev); } }
    
    animt+=steps; fb=(u16*)(page?0x0600A000:0x06000000);
    u16 t0=REG(0x04000108); camera(); add_objs(); add_alice(); u16 t1=REG(0x04000108); render_world(); u16 t2=REG(0x04000108);
    hud(pause,info);
    dbg[0]=t1-t0; dbg[1]=t2-t1; dbg[2]=st_poly; dbg[3]++; dbg[4]=g.x; dbg[5]=g.y; dbg[6]=g.z; dbg[7]=g.st;
    while(REG(0x04000006)>=160){} while(REG(0x04000006)<160){}
    musicvol(pause||mel);
    if(pause){ REG(0x04000050)=0x00C4; REG(0x04000054)=9; } else REG(0x04000050)=0x2400;
    REG(0x04000000)=4|0x400|0x1000|0x40|(page?0x10:0); page^=1;
    show_oam();
  }
}
