/* Motore 3D: albero BSP percorso da vicino a lontano, copertura per riga (ogni pixel e' disegnato una volta sola),
   texture con prospettiva corretta. Tutto in codice ARM nella IWRAM. */
#include "render.h"
#include "assets.h"
#define EW __attribute__((section(".ewram")))
#define NEARZ 64
#define MAXG 6
#define EWT
#define FARFLAT U(52)
#define DRAWDIST U(80)
extern const u32 RCP[1025];     /* 2^31/i, i=1024..2048 */
extern const u32 PRJ[2048];     /* 180*2^20/i */
extern const u32 INV[2048];     /* 2^26/i */
extern const u32 ZTB[4096];     /* 2^29/i, per z da I */
#define AI static inline __attribute__((always_inline))
extern const u16 RDY[512];      /* 65536/i */
u16 *fb; int fast=1; s32 camx,camy,camz; u32 animt; int bridge_yaw; u32 st_poly,st_span;
static s32 cs_,sn_,cp_,sp_; static int yaw_,hz_;
u8 gc[160]; u8 gp[160][MAXG*2]; int openrows;   /* usati anche da texloop.s */
s16 xl[320];
#define xr (xl+160)
typedef struct { s32 x,y,z,sx,sy; u32 code; } TV;
typedef struct { s16 sx,sy; u32 zc; } VC;      /* sx,sy in 12.4; zc = z<<16|stamp<<8|codici */
static EW VC vc[NVERT];
typedef struct { s32 x,y; } P2;
static P2 pt[40]; static EW u8 mark[NNODE];
typedef struct { s32 ux,uy,uz,vx,vy,vz; u32 c; u32 stamp; } TC;     /* c = v0<<16|u0 */
static EW TC tc[NTI];
static u32 stamp;
/* le texture piu' usate stanno in EWRAM, che si legge un po' piu' in fretta della ROM */
#define NTC 10
static const u8 TCI[NTC]={T_GRASS*3,T_PATH*3,T_SAND*3,T_COBBLE*3,T_WATER*3,T_CLIFF*3+1,T_WALL*3,T_WALL*3+1,T_STONE*3,T_WOOD*3};
static EW u8 tram[NTC][16384]; static EW const u8* tptr[128];
void tex_run(u16*row,int x,int n,u32 P,u32 dP,const u8*t);
void tex_run2(u16*row,int x,int n,u32 P,u32 dP,const u8*t);

static inline void put1(u16*p,int odd,u32 c){ volatile u16*q=p; *q= odd ? ((*q&0xff)|(c<<8)) : ((*q&0xff00)|c); }
static void fill_run(u16*row,int x,int n,u32 c){
  u16*p=row+(x>>1); if(x&1){ put1(p++,1,c); n--; } u32 cc=c|c<<8;
  while(n>=8){ p[0]=cc;p[1]=cc;p[2]=cc;p[3]=cc;p+=4;n-=8; } while(n>=2){ *p++=cc;n-=2; } if(n>0) put1(p,0,c);
}
static s32 m00,m02,m10,m11,m12,m20,m21,m22,tx_,ty_,tz_;
void view_set(s32 x,s32 y,s32 z,int yaw,int pitch){
  camx=x;camy=y;camz=z; cs_=CS(yaw); sn_=SN(yaw); cp_=CS(pitch); sp_=SN(pitch); yaw_=yaw&1023; stamp++; if((u8)stamp==0){ for(int i=0;i<NNODE;i++)mark[i]=0; for(int i=0;i<NVERT;i++)vc[i].zc=0; stamp++; }
  hz_=80-((SN(pitch)*FOC)/CS(pitch));
  m00=cs_; m02=-sn_; m10=(sn_*sp_)>>14; m11=cp_; m12=(cs_*sp_)>>14; m20=(sn_*cp_)>>14; m21=-sp_; m22=(cs_*cp_)>>14;
  tx_=-(m00*x+m02*z)+8192; ty_=-(m10*x+m11*y+m12*z)+8192; tz_=-(m20*x+m21*y+m22*z)+8192;
}
AI void rotv(s32 x,s32 y,s32 z,s32*o){ o[0]=(m00*x+m02*z)>>14; o[1]=(m10*x+m11*y+m12*z)>>14; o[2]=(m20*x+m21*y+m22*z)>>14; }
AI void project_(TV*v,s32 x,s32 y,s32 z){
  s32 r; long long a,b;
  if(z<2048){ r=PRJ[z]; a=(long long)x*r; b=(long long)y*r; v->sx=(120<<4)+(s32)(a>>16); v->sy=(80<<4)-(s32)(b>>16); }
  else if(z<8192){ r=PRJ[z>>2]; a=(long long)x*r; b=(long long)y*r; v->sx=(120<<4)+(s32)(a>>18); v->sy=(80<<4)-(s32)(b>>18); }
  else { r=PRJ[z>=32768?2047:z>>4]; a=(long long)x*r; b=(long long)y*r; v->sx=(120<<4)+(s32)(a>>20); v->sy=(80<<4)-(s32)(b>>20); }
}
static void project(TV*v){ project_(v,v->x,v->y,v->z); }
AI void tv_calc(TV*v,s32 X,s32 Y,s32 Z){
  s32 x=(m00*X+m02*Z+tx_)>>14, z=(m20*X+m21*Y+m22*Z+tz_)>>14, y=(m10*X+m11*Y+m12*Z+ty_)>>14; u32 c=0;
  v->x=x;v->y=y;v->z=z;
  if(z<NEARZ)c=33; s32 z2=z*2,z4=z*4,x3=x*3,y9=y*9;
  if(x3>z2)c|=2; else if(-x3>z2)c|=4; if(y9>z4)c|=8; else if(-y9>z4)c|=16;
  if(!(c&1)){ if((c&30)&&(x>z4||-x>z4||y>z4||-y>z4))c|=32; else project_(v,x,y,z); }
  v->code=c;
}
static void tv_world(TV*v,s32 x,s32 y,s32 z){ tv_calc(v,x,y,z); }
AI u32 vget(int i){   /* restituisce zc, con sx,sy in cache */
  VC*v=&vc[i]; u32 q=v->zc; if(((q>>8)&255)==(stamp&255)) return q;
  const s16*p=vert[i]; s32 X=p[0],Y=p[1],Z=p[2]; s32 z=(m20*X+m21*Y+m22*Z+tz_)>>14; u32 c=0;
  if(z<NEARZ) q=33; else { s32 x=(m00*X+m02*Z+tx_)>>14,y=(m10*X+m11*Y+m12*Z+ty_)>>14; s32 z2=z*2,z4=z*4,x3=x*3,y9=y*9; q=0;
    if(x3>z2)q|=2; else if(-x3>z2)q|=4; if(y9>z4)q|=8; else if(-y9>z4)q|=16;
    if(q&&(x>z4||-x>z4||y>z4||-y>z4))q|=32; else { TV t; project_(&t,x,y,z); *(u32*)v=(t.sx&0xffff)|(t.sy<<16); } if(z>32767)z=32767; q|=(u32)z<<16; }
  (void)c; q|=(stamp&255)<<8; v->zc=q; return q;
}
static void tcalc(TC*t,const s16*u,const s16*v,u32 u0,u32 v0){
  s32 o[3];
  rotv(u[0],u[1],u[2],o); t->ux=(o[0]*256)/FOC; t->uy=(o[1]*256)/FOC; t->uz=o[2];
  rotv(v[0],v[1],v[2],o); t->vx=(o[0]*256)/FOC; t->vy=(o[1]*256)/FOC; t->vz=o[2];
  u32 a=((u[0]*camx+u[1]*camy+u[2]*camz)>>6)+u0, b=((v[0]*camx+v[1]*camy+v[2]*camz)>>6)+v0;
  t->c=(b<<16)|(a&0xffff);
}
/* z(8.12) = 2^38/I */
AI u32 zrec(s32 I){
  if(I<(1<<21)){ if(I<(1<<19))I=1<<19; return ZTB[I>>9]; }
  if(I<(1<<23)) return ZTB[I>>11]>>2;
  if(I<(1<<25)) return ZTB[I>>13]>>4;
  if(I<(1<<27)) return ZTB[I>>15]>>6;
  return ZTB[(I>>17)&4095]>>8;
}
#define MIP(z) (tex+((z)<(26<<12)?((z)<(14<<12)?0:4096):((z)<(44<<12)?8192:12288)))
/* fase 1: toglie dai varchi liberi la zona [top,bot) x [xl,xr) e mette in sp_[] i tratti da disegnare */
typedef struct { u8 y,s,e,pad; } Span;
Span spans[340];
#define PUSH(S,E) { *(u32*)o=y|(S)<<8|(E)<<16; o++; }
Span* collect(int top,int bot);
/* riga con piu' varchi, chiamata da collect (texloop.s) */
__attribute__((used)) Span* collect_row(int y,int a,int b,Span*o){
  int n=gc[y]; u8*g=gp[y]; if(o>=spans+330)return o;
  for(int i=n;i>0;g+=2){ int gb=g[1]; if(gb>a)break; if(!--i)return o; n=i; }
  int i=(g-gp[y])>>1; n=gc[y]; g=gp[y];
  while(i<n){ int ga=g[i*2],gb=g[i*2+1]; if(ga>=b) break; int s=ga>a?ga:a, e=gb<b?gb:b;
    if(s==ga){ if(e==gb){ n--; for(int k=i;k<n;k++){ g[k*2]=g[k*2+2]; g[k*2+1]=g[k*2+3]; } if(!n)openrows--; } else { g[i*2]=e; i++; } }
    else if(e==gb){ g[i*2+1]=s; i++; }
    else if(n<MAXG){ for(int k=n;k>i+1;k--){ g[k*2]=g[k*2-2]; g[k*2+1]=g[k*2-1]; } g[i*2+1]=s; g[i*2+2]=e; g[i*2+3]=gb; n++; i+=2; }
    else { if(s-ga>gb-e){ g[i*2+1]=s; e=gb; } else { g[i*2]=e; s=ga; } i++; }
    PUSH(s,e) }
  gc[y]=n; return o;
}
static void scan_flat(int top,int bot,u32 col){ Span*z=collect(top,bot); for(Span*o=spans;o<z;o++) fill_run(fb+o->y*120,o->s,o->e-o->s,col); }
#define NEARDBL (u32)(5*4096+2048)      /* sotto questa distanza un texel copre gia' piu' pixel */
AI void run(int y,int s,int n,u32 P,s32 du,s32 dv,const u8*t,u32 z){
  if(fast) tex_run2(fb+y*120,s,n,P,((u32)dv<<17)+(u32)(du*2),t);
  else if(z<NEARDBL&&n>16){ u32 d=((u32)dv<<16)+(u32)du; u16*r=fb+y*120; if(s&1){ tex_run(r,s,1,P,d,t); s++; n--; P+=d; } tex_run2(r,s,n&~1,P,((u32)dv<<17)+(u32)(du*2),t); if(n&1)tex_run(r,s+n-1,1,P+((u32)(dv*(n-1))<<16)+(u32)(du*(n-1)),d,t); }
  else tex_run(fb+y*120,s,n,P,((u32)dv<<16)+(u32)du,t); }
static void scan_floor(const Span*z,const s32*nc,s32 R,const TC*t,const u8*tex){
  s32 RF=(s32)(((long long)R*23302)>>22), I0=-(s32)(((long long)nc[2]*R)>>14), Iy=-(s32)(((long long)nc[1]*RF)>>14);
  s32 ux=t->ux,vx=t->vx,uy=0,vy=0,du=0,dv=0; u32 c=t->c,zf=0; const u8*ft=0; int py=-1;
  for(const Span*o=spans;o<z;o++){ int y=o->y,s=o->s;
    if(y!=py){ py=y; int yy=80-y; zf=zrec(I0+Iy*yy); uy=(t->uz<<8)+t->uy*yy; vy=(t->vz<<8)+t->vy*yy; ft=MIP(zf); du=(s32)(zf*(u32)ux)>>18; dv=(s32)(zf*(u32)vx)>>18; }
    int x=s-120; u32 u=((zf*(u32)((uy+ux*x)>>8))>>10)+c, v=((zf*(u32)((vy+vx*x)>>8))>>10)+(c>>16);
    run(y,s,o->e-s,(v<<16)|(u&0xffff),du,dv,ft,zf); }
}
typedef struct { s32 I0,Ix,Iy,uz,ux,uy,vz,vx,vy; } GR;
AI u32 uvz(const GR*g,int x,int yy,u32*u,u32*v){ u32 z=zrec(g->I0+g->Iy*yy+g->Ix*x); *u=z*(u32)((g->uz+g->uy*yy+g->ux*x)>>8); *v=z*(u32)((g->vz+g->vy*yy+g->vx*x)>>8); return z; }
AI s32 frac(s32 d,int m){ s32 r=RDY[m]; return (d<30000&&d>-30000)?(d*r)>>16:((d>>4)*r)>>12; }
static void grad(GR*g,const s32*nc,s32 R,const TC*t){
  s32 RF=(s32)(((long long)R*23302)>>22); g->I0=-(s32)(((long long)nc[2]*R)>>14); g->Ix=-(s32)(((long long)nc[0]*RF)>>14); g->Iy=-(s32)(((long long)nc[1]*RF)>>14);
  g->uz=t->uz<<8; g->ux=t->ux; g->uy=t->uy; g->vz=t->vz<<8; g->vx=t->vx; g->vy=t->vy; }
static void scan_wall(const Span*z,const s32*nc,s32 R,const TC*t,const u8*tex){
  GR g; grad(&g,nc,R,t); u32 c=t->c;
  for(const Span*o=spans;o<z;o++){ int yy=80-o->y; u32 u,v,z1=uvz(&g,o->s-120,yy,&u,&v); int s=o->s,e=o->e;
    do{ int m=e-s; if(m>40){ s32 dI=g.Ix*m; if(dI<0)dI=-dI; s32 q=(s32)(0x40000000u/((z1>>4)+1)); (void)q; q=(g.I0+g.Iy*yy+g.Ix*(s-120))>>4; if(dI>q)m= dI>q*4?32:m>>1; }
      u32 u2,v2,z2=uvz(&g,s+m-120,yy,&u2,&v2); s32 du=frac((s32)(u2-u)>>10,m),dv=frac((s32)(v2-v)>>10,m);
      run(o->y,s,m,(((v>>10)+(c>>16))<<16)|(((u>>10)+c)&0xffff),du,dv,MIP(z1),z1); s+=m; z1=z2;u=u2;v=v2; }while(s<e); }
}
/* poligoni piccoli o lontani: texture affine, con errore sotto il pixel */
static void scan_aff(const Span*z,int x0,int x1,int y0,int y1,const s32*nc,s32 R,const TC*t,const u8*tex){
  GR g; grad(&g,nc,R,t); int xm=(x0+x1)>>1,ym=(y0+y1)>>1; u32 ua,va,ub,vb,uc,vc_,ud,vd; if(x1<=x0)x1=x0+1; if(y1<=y0)y1=y0+1;
  uvz(&g,x0-120,80-ym,&ua,&va); uvz(&g,x1-120,80-ym,&ub,&vb); uvz(&g,xm-120,80-y0,&uc,&vc_); uvz(&g,xm-120,80-y1,&ud,&vd); u32 u0,v0,zc=uvz(&g,xm-120,80-ym,&u0,&v0);
  s32 kx=INV[x1-x0]>>10,ky=INV[y1-y0]>>10;    /* 65536/n */
  s32 gux=(s32)(((long long)((s32)(ub-ua)>>4)*kx)>>16),gvx=(s32)(((long long)((s32)(vb-va)>>4)*kx)>>16),guy=(s32)(((long long)((s32)(ud-uc)>>4)*ky)>>16),gvy=(s32)(((long long)((s32)(vd-vc_)>>4)*ky)>>16);   /* texel 16.16 */
  u32 U0=(u0>>4)+(t->c<<6)-gux*xm-guy*ym, V0=(v0>>4)+((t->c>>16)<<6)-gvx*xm-gvy*ym; const u8*tt=MIP(zc); int st=fast; u32 dP=((u32)(gvx>>6)<<16)+(u32)(gux>>6); if(st)dP=((u32)(gvx>>5)<<16)+(u32)(gux>>5);
  for(const Span*o=spans;o<z;o++){ int y=o->y,s=o->s; u32 U=U0+gux*s+guy*y,V=V0+gvx*s+gvy*y; u32 P=((V>>6)<<16)|((U>>6)&0xffff);
    if(st)tex_run2(fb+y*120,s,o->e-s,P,dP,tt); else tex_run(fb+y*120,s,o->e-s,P,dP,tt); }
}
/* c'e' ancora un varco nella riga y fra a e b? */
#define OPEN(y,a,b) (gc[y]&&gp[y][0]<(b)&&gp[y][gc[y]*2-1]>(a))
static int clip_plane(const TV*in,int n,TV*out,int k){   /* k: 0 vicino, 1 x<=4z, 2 x>=-4z, 3 y<=4z, 4 y>=-4z */
  int m=0;
  #define DD(p) (k==0?(p)->z-NEARZ:k==1?(p)->z*4-(p)->x:k==2?(p)->z*4+(p)->x:k==3?(p)->z*4-(p)->y:(p)->z*4+(p)->y)
  for(int i=0;i<n;i++){
    const TV*a=&in[i],*b=&in[i+1==n?0:i+1]; s32 da=DD(a),db=DD(b);
    if(da>=0) out[m++]=*a;
    if((da>=0)!=(db>=0)){
      s32 d=da-db, t; { s32 p=da,q=d; if(q<0){p=-p;q=-q;} while(q>=32768){q>>=1;p>>=1;} t=(p<<15)/q; }
      TV*o=&out[m++]; o->x=a->x+(s32)(((long long)(b->x-a->x)*t)>>15); o->y=a->y+(s32)(((long long)(b->y-a->y)*t)>>15); o->z=a->z+(s32)(((long long)(b->z-a->z)*t)>>15);
      if(k==0) o->z=NEARZ;
    }
  }
  return m;
}
/* pt[0..n): poligono convesso proiettato (12.4) */
static void raster(int n,s32 zmin,s32 zmax,const s32*nc,s32 S,const TC*t,int ti_,int texi,int anim){
  s32 ymin=1<<30,ymax=-(1<<30),xmin=1<<30,xmax=-(1<<30);
  for(const P2*p=pt,*e=pt+n;p<e;p++){ s32 x=p->x,y=p->y; if(y<ymin)ymin=y; if(y>ymax)ymax=y; if(x<xmin)xmin=x; if(x>xmax)xmax=x; }
  int top=(ymin+15)>>4,bot=(ymax+15)>>4; if(top<0)top=0; if(bot>160)bot=160; if(top>=bot)return;
  { int a=(xmin+15)>>4,b=(xmax+15)>>4; if(a>=b)return; while(top<bot&&!OPEN(top,a,b))top++; if(top>=bot)return; while(!OPEN(bot-1,a,b))bot--; }
  for(int y=top;y<bot;y++){ xl[y]=240; xr[y]=0; }
  const P2*a=&pt[n-1];
  for(const P2*b=pt,*pe_=pt+n;b<pe_;a=b,b++){
    s32 y0=a->y,y1=b->y,x0=a->x,x1=b->x; s16*e=xr; if(y0==y1)continue;
    if(y0>y1){ s32 k=y0;y0=y1;y1=k; k=x0;x0=x1;x1=k; e=xl; }
    int ya=(y0+15)>>4,yb=(y1+15)>>4; if(ya<top)ya=top; if(yb>bot)yb=bot; if(ya>=yb)continue;
    s32 dy=y1-y0,sl; if(dy<2048) sl=(s32)(((long long)(x1-x0)*INV[dy])>>10); else sl=(s32)(((long long)(x1-x0)*INV[dy>>4])>>14);   /* 16.16 per riga */
    s32 x=(x0<<12)+(s32)(((long long)sl*((ya<<4)-y0))>>4)+0xffff;
    if(yb-ya==1){ s32 lo=x0<x1?x0:x1,hi=x0<x1?x1:x0; if(x<(lo<<12))x=lo<<12; if(x>(hi<<12)+0xffff)x=(hi<<12)+0xffff; }
    for(s16*p=e+ya,*pe=e+yb;p<pe;x+=sl){ s32 c=x>>16; if((u32)c>240)c=c<0?0:240; *p++=c; }
  }
  st_poly++;
  if(zmin>FARFLAT){ scan_flat(top,bot,AVGD[texi>>2]); return; }
  Span*se_=collect(top,bot); if(se_==spans)return;
  if(!t){ TC*k=&tc[ti_]; if(k->stamp!=stamp){ const Texinfo*x=&texinfo[ti_]; k->stamp=stamp; tcalc(k,x->u,x->v,x->u0,x->v0); } t=k; }
  /* R = 2^48/S con interpolazione */
  int neg=S<0; u32 u=neg?-S:S; if(u<(1u<<17))return; int sh=0; while(u>=(1u<<22)){ u>>=1; sh++; } while(u<(1u<<21)){ u<<=1; sh--; }
  u32 k=(u>>11)-1024,f=u&2047; s32 r=RCP[k]-(((RCP[k]-RCP[k+1])*f)>>11);   /* r = 2^42/u */
  sh-=6; r= sh>=0? r>>sh : (sh<-9? 0x3fffffff : r<<-sh); if(neg)r=-r;
  TC tt; if(anim){ tt=*t; tt.c-=(animt*40)<<16; t=&tt; }
  const u8*tex=tptr[texi>>2];
  if(nc[0]==0) scan_floor(se_,nc,r,t,tex);
  else { int w=(xmax-xmin)>>4,h=(ymax-ymin)>>4; if(h>w)w=h; if(xmin>-1600&&xmax<5440&&ymin>-1600&&ymax<4160&&zmax<30000&&w*(zmax-zmin)<zmin*8) scan_aff(se_,xmin>>4,xmax>>4,ymin>>4,ymax>>4,nc,r,t,tex); else scan_wall(se_,nc,r,t,tex); }
}
static TV ca[34],cb[34];
static void clipped(int n,const s32*nc,s32 S,const TC*t,int ti_,int texi,int anim){   /* vertici completi in ca */
  TV*p=ca,*q=cb; s32 zmin=1<<30;
  for(int k=0;k<5;k++){ int need=0; for(int i=0;i<n;i++) if(DD(&p[i])<0){need=1;break;} if(!need)continue; n=clip_plane(p,n,q,k); if(n<3)return; TV*x=p;p=q;q=x; }
  for(int i=0;i<n;i++){ if(p[i].z<16)p[i].z=16; project(&p[i]); pt[i].x=p[i].sx; pt[i].y=p[i].sy; if(p[i].z<zmin)zmin=p[i].z; }
  raster(n,zmin,1<<24,nc,S,t,ti_,texi,anim);
}
static void emit(const TV*const*v,int n,const s32*nc,s32 S,const TC*t,int texi,int anim){
  u32 an=~0u,oc=0; for(int i=0;i<n;i++){ an&=v[i]->code; oc|=v[i]->code; } if(an&31)return;
  if(oc&32){ for(int i=0;i<n;i++)ca[i]=*v[i]; clipped(n,nc,S,t,0,texi,anim); return; }
  s32 zmin=1<<30; for(int i=0;i<n;i++){ pt[i].x=v[i]->sx; pt[i].y=v[i]->sy; if(v[i]->z<zmin)zmin=v[i]->z; } raster(n,zmin,1<<24,nc,S,t,0,texi,anim);
}
/* ---- oggetti ---- */
#define MAXO 64
static EW Obj obj[MAXO]; static int nobj; static EW s16 head[NNODE][2];
void obj_add(const Obj*o){ s32 p[3]; if(nobj>=MAXO)return; s32 r=o->type==O_BRIDGE?U(5):U(3); rotv(o->x-camx,o->y-camy,o->z-camz,p); if(p[2]<-r||p[2]>U(100))return; s32 a=p[0]<0?-p[0]:p[0]; if(a*3>p[2]*2+r*4)return; obj[nobj++]=*o; }
void render_init(void){ for(int i=0;i<128;i++)tptr[i]=TEXD+i*16384; for(int k=0;k<NTC;k++){ const u32*a=(const u32*)tptr[TCI[k]]; u32*b=(u32*)tram[k]; for(int i=0;i<4096;i++)b[i]=a[i]; tptr[TCI[k]]=tram[k]; } }
typedef struct { s16 x,y,w,h; s32 stx,sty; const u8*img; s16 sw,sh; u16*mask; u8 type; } Def;
static EW Def def[MAXO]; static int ndef; static EW u16 mbuf[7000]; static int mb;
static int mask_rect(Def*d){
  int x0=d->x<0?0:d->x,x1=d->x+d->w; if(x1>240)x1=240; int y0=d->y<0?0:d->y,y1=d->y+d->h; if(y1>160)y1=160;
  if(x0>=x1||y0>=y1)return 0; int m0=mb,any=0; if(mb+(y1-y0)*5>6900)return 0;
  for(int y=y0;y<y1;y++){ int at=mb++,c=0; u8*g=gp[y]; for(int i=0;i<gc[y];i++,g+=2){ int a=g[0]>x0?g[0]:x0,b=g[1]<x1?g[1]:x1; if(a<b){ mbuf[mb++]=a|b<<8; c++; if(mb>6980)break; } } mbuf[at]=c; any|=c; }
  if(!any){ mb=m0; return 0; } d->mask=&mbuf[m0]; return 1;
}
static void bridge_draw(void);
static void obj_visit(int i){
  for(;i>=0;i=obj[i].next){ Obj*o=&obj[i];
    if(o->type==O_BRIDGE){ bridge_draw(); continue; }
    s32 p[3]; rotv(o->x-camx,o->y-camy,o->z-camz,p); if(p[2]<NEARZ*2||p[2]>U(110))continue;
    if((p[0]<0?-p[0]:p[0])>p[2]+U(3))continue;
    TV v; v.x=p[0];v.y=p[1];v.z=p[2]; if(v.y>v.z*4||v.y<-v.z*4)continue; project(&v);
    s32 k,z_=p[2]; if(z_<2048)k=(s32)(((long long)o->scale*PRJ[z_])>>12); else if(z_<8192)k=(s32)(((long long)o->scale*PRJ[z_>>2])>>14); else k=(s32)(((long long)o->scale*PRJ[z_>>4])>>16);
    if(o->snap&&k>59000&&k<73000)k=65536;
    Def*d=&def[ndef]; d->type=o->type; d->img=o->img; d->sw=o->w; d->sh=o->h;
    d->w=(o->w*k+32768)>>16; int hh=o->h; if(o->clip&&o->clip<hh)hh=o->clip; d->h=(hh*k+32768)>>16; if(d->w<1||d->h<1||d->w>400||d->h>400)continue;
    d->x=(v.sx>>4)-((o->ox*k)>>16); d->y=(v.sy>>4)-((o->oy*k)>>16);
    if(o->type==O_SPR){ if(k==65536)d->stx=d->sty=65536; else { d->stx=(o->w*INV[d->w])>>10; d->sty=(hh*INV[d->h])>>10; } }
    if(mask_rect(d)&&++ndef>=MAXO)ndef=MAXO-1;
  }
}
static void def_draw(void){
  for(int i=ndef-1;i>=0;i--){ Def*d=&def[i]; u16*m=d->mask; int y0=d->y<0?0:d->y,y1=d->y+d->h; if(y1>160)y1=160;
    if(d->type==O_SHADOW){
      s32 rx=d->w>>1,ry=d->h>>1; if(ry<1)continue; s32 q=65536/(ry*ry+1);
      for(int y=y0;y<y1;y++){ int c=*m++; s32 dy=y-d->y-ry; s32 t=65536-dy*dy*q; if(t<0)t=0; t>>=8; s32 hw=(rx*((t*(486-((230*t)>>8)))>>8))>>8; int a0=d->x+rx-hw,b0=d->x+rx+hw;
        while(c--){ int a=*m&255,b=*m++>>8; if(a<a0)a=a0; if(b>b0)b=b0; volatile u16*p=fb+y*120+(a>>1); if(a<b&&(a&1)){ u32 k=*p; *p++=(k&255)|DARKD[k>>8]<<8; a++; }
          for(;a+1<b;a+=2){ u32 k=*p; *p++=DARKD[k&255]|DARKD[k>>8]<<8; } if(a<b){ u32 k=*p; *p=(k&0xff00)|DARKD[k&255]; } } }
      continue;
    }
    s32 vy=(y0-d->y)*d->sty; 
    for(int y=y0;y<y1;y++,vy+=d->sty){ int c=*m++; const u8*r=d->img+(vy>>16)*d->sw;
      while(c--){ int a=*m&255,b=*m++>>8; u32 ux=(a-d->x)*d->stx; u32 st=d->stx; u16*p=fb+y*120+(a>>1);
        if(a&1){ u32 q=r[ux>>16]; if(q)put1(p,1,q); p++; ux+=st; a++; }
        for(int n=(b-a)>>1;n>0;n--,p++){ u32 q=r[ux>>16]; ux+=st; u32 w=r[ux>>16]; ux+=st; if(q&&w)*p=q|w<<8; else if(q)put1(p,0,q); else if(w)put1(p,1,w); }
        if(b>a&&((b-a)&1)){ u32 q=r[ux>>16]; if(q)put1(p,0,q); } } }
  }
}
/* ---- ponte girevole: scatola ruotata ---- */
static void bridge_draw(void){
  s32 c=CS(bridge_yaw),s=SN(bridge_yaw); TV v[8]; s32 lx=BRL,lz=BRW,hy=U(.35);
  for(int i=0;i<8;i++){ s32 a=(i&1)?lx:-lx,b=(i&2)?lz:-lz; tv_world(&v[i],BRX+((a*c+b*s)>>14),BRY-((i&4)?2*hy:0),BRZ+((b*c-a*s)>>14)); }
  static const u8 F[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{3,2,6,7},{2,0,4,6},{1,3,7,5}};
  for(int f=0;f<6;f++){
    s32 n[3]={0,0,0},d;
    if(f<2) n[1]=f?-16384:16384; else if(f<4){ n[0]=(f==2?-s:s); n[2]=(f==2?-c:c); } else { n[0]=(f==4?-c:c); n[2]=(f==4?s:-s); }
    s32 hh=f==0?0:f==1?2*hy:f<4?lz:lx; d=((n[0]*BRX+n[2]*BRZ+n[1]*BRY)>>4)+(hh<<10);
    s32 S=((n[0]*camx+n[1]*camy+n[2]*camz)>>4)-d; if(S<=(1<<14))continue; if(S>(1<<27))S=(1<<27)-1; 
    s32 nc[3]; rotv(n[0],n[1],n[2],nc); if(f<2)nc[0]=0;
    s16 u[3],w[3]; TC t;
    /* assi locali: a=(c,0,-s) b=(s,0,c), 16 texel per unita' */
    if(f<2){ u[0]=s>>2;u[1]=0;u[2]=c>>2; w[0]=c>>2;w[1]=0;w[2]=-s>>2; } else if(f<4){ u[0]=c>>2;u[1]=0;u[2]=-s>>2; w[0]=0;w[1]=-4096;w[2]=0; } else { u[0]=s>>2;u[1]=0;u[2]=c>>2; w[0]=0;w[1]=-4096;w[2]=0; }
    u32 u0=-((u[0]*BRX+u[1]*BRY+u[2]*BRZ)>>6)+32768, w0=-((w[0]*BRX+w[1]*BRY+w[2]*BRZ)>>6);
    tcalc(&t,u,w,u0,w0);
    const TV*q[4]; for(int i=0;i<4;i++)q[i]=&v[F[f][i]];
    emit(q,4,nc,S<<4,&t,(f<2?T_WOOD:T_LOG)*12+(f<2?0:f<4?4:8),0);
  }
}
/* ---- BSP ---- */
/* senza ricorsione: la pila dei nodi sta in EWRAM. Con la ricorsione le scene del castello riempivano la IWRAM e il gioco si bloccava. */
#define WSTK 256
static EW u16 wst[WSTK];
AI int hidden(int i){
  const Node*N=&node[i]; if(mark[i]==(u8)stamp)return 0;
  s32 X=N->c[0],Y=N->c[1],Z=N->c[2],r=N->r;
  s32 z=(m20*X+m21*Y+m22*Z+tz_)>>14; if(z+r<NEARZ||z-r>DRAWDIST)return 1; s32 x=(m00*X+m02*Z+tx_)>>14; s32 ax=x<0?-x:x;
  if(ax*3-z*2>((r*923)>>8)) return 1;            /* 3.606 r */
  s32 y=(m10*X+m11*Y+m12*Z+ty_)>>14, ay=y<0?-y:y; if(ay*9-z*4>((r*2522)>>8)) return 1;           /* 9.85 r */
  if(z>r*2){ /* sottoalbero lontano: troppo piccolo o gia' coperto? */
    s32 k=PRJ[z>=32768?2047:z>>4]>>4; s32 pr=(r*k)>>20; if(z<r*4)pr+=pr>>2; if(((r*k)>>18)<5)return 1; int cx=120+((x*k)>>20),cy=80-((y*k)>>20); int t=cy-pr-1,b=cy+pr+2,l=cx-pr-1,q=cx+pr+2; if(t<0)t=0; if(b>160)b=160; if(l<0)l=0;
    while(t<b&&!OPEN(t,l,q))t++; if(t>=b)return 1; }
  return 0;
}
static void draw_node(const Node*N,int fr){
  int cnt=fr?N->nf:N->nb; if(!cnt)return;
  s32 S=N->n[0]*camx+N->n[1]*camy+N->n[2]*camz-N->d; int p=N->poly+(fr?0:N->nf); s32 nc[3]; rotv(N->n[0],N->n[1],N->n[2],nc); if(N->n[0]==0&&N->n[2]==0)nc[0]=0;
  while(cnt--){ const Poly*q=&poly[p++]; const u16*ix=pidx+q->first; int n=q->n; u32 an=31,oc=0,zm=~0u,zx=0; P2*o=pt;
    for(int k=0;k<n;k++,o++){ int j=ix[k]; u32 c=vget(j); an&=c; oc|=c; if(c<zm)zm=c; if(c>zx)zx=c; o->x=vc[j].sx; o->y=vc[j].sy; }
    if(an)continue;
    if(oc&32){ for(int k=0;k<n;k++){ const s16*w=vert[ix[k]]; tv_world(&ca[k],w[0],w[1],w[2]); } clipped(n,nc,S,0,q->ti,q->tex,q->anim); }
    else raster(n,zm>>16,zx>>16,nc,S,0,q->ti,q->tex,q->anim); }
}
static void walk(void){
  int sp=0,i=0;
  for(;;){
    while(i>=0&&!hidden(i)){ const Node*N=&node[i]; int fr=N->n[0]*camx+N->n[1]*camy+N->n[2]*camz-N->d>0; if(sp<WSTK)wst[sp++]=i<<1|fr; int a=fr?N->f:N->b; if(a<0&&mark[i]==(u8)stamp)obj_visit(head[i][!fr]); i=a; }
    for(;;){ if(!sp||openrows<=0)return; int e=wst[--sp],k=e>>1,fr=e&1; const Node*N=&node[k]; draw_node(N,fr); i=fr?N->b:N->f; if(i>=0)break; if(mark[k]==(u8)stamp)obj_visit(head[k][fr]); }
  }
}
static void sky(void){
  int h=hz_; if(h>160)h=160; u32 off=(yaw_*1u)&1022;
  for(int y=0;y<h;y++){ int n=gc[y]; if(!n)continue; int ry=SKYH-hz_+y; if(ry<0)ry=0; const u8*r=SKYD+ry*1024; u16*row=fb+y*120;
    for(int i=0;i<n;i++){ int a=gp[y][i*2],b=gp[y][i*2+1]; if(a&1){ put1(row+(a>>1),1,r[(a+off)&1023]); a++; }
      while(b-a>=2){ u32 s=(a+off)&1023; int m=(b-a)>>1,k=(1024-s)>>1; if(m>k)m=k; const u16*q=(const u16*)(r+s); u16*p=row+(a>>1); a+=m*2;
        while(m>=4){ p[0]=q[0];p[1]=q[1];p[2]=q[2];p[3]=q[3];p+=4;q+=4;m-=4; } while(m-->0)*p++=*q++; }
      if(a<b) put1(row+(a>>1),0,r[(a+off)&1023]); } }
}
void render_world(void){
  for(int y=0;y<160;y++){ gc[y]=1; gp[y][0]=0; gp[y][1]=240; } openrows=160; ndef=0; mb=0; st_poly=0;
  
  /* colloca gli oggetti nelle foglie */
  for(int i=0;i<nobj;i++){ Obj*o=&obj[i]; int k=0;
    for(;;){ const Node*N=&node[k]; if(mark[k]!=(u8)stamp){ mark[k]=stamp; head[k][0]=head[k][1]=-1; }
      s32 S=N->n[0]*o->x+N->n[1]*o->ay+N->n[2]*o->z-N->d; int s=S>0?0:1, c=s?N->b:N->f; if(c<0){ o->next=head[k][s]; head[k][s]=i; break; } k=c; } }
  walk();
  /* acqua: piano orizzontale infinito */
  { int top=hz_+1; if(top<0)top=0; if(top<160){ s32 n[3],D=camy-WATER_Y; if(D<16)D=16; rotv(0,16384,0,n); n[0]=0;
      int fy=hz_+(D*FOC*2)/U(150)+1; if(fy<top)fy=top; if(fy>160)fy=160; if(hz_>=0&&hz_<160)top=hz_;
      for(int y=top;y<160;y++){ xl[y]=0; xr[y]=240; }
      scan_flat(top,fy,AVGD[T_WATER*3]);
      s16 u[3]={2048,0,0},v[3]={0,0,-2048}; TC t; tcalc(&t,u,v,animt*12,animt*7);
      u32 R=(0x40000000u/(u32)D)<<4; scan_floor(collect(fy,160),n,R,&t,tptr[T_WATER*3]); } }
  sky(); def_draw(); nobj=0;
}
