/* Regole del gioco: movimento, collisioni con i poligoni del livello, oggetti. Nessun accesso all'hardware. */
#include "game.h"
#include "assets.h"
#define STEP U(.5)
#define RAD U(.42)
#define NOFLOOR (-U(100))
static const Cell* cell_at(s32 x,s32 z){ s32 a=(x-GX0)>>10,b=(z-GZ0)>>10; if(a<0||b<0||a>=GW||b>=GH)return 0; return &cell[b*GW+a]; }
static int in_xz(const CPoly*p,s32 x,s32 z){
  const s16(*v)[3]=&cvert[p->first]; int n=p->nv,pos=0,neg=0; s32 ax=v[n-1][0],az=v[n-1][2];
  for(int i=0;i<n;i++){ s32 bx=v[i][0],bz=v[i][2]; s32 c=((bz-az)*(x-ax)>>2)-((bx-ax)*(z-az)>>2); if(c>0)pos=1; else if(c<0)neg=1; if(pos&&neg)return 0; ax=bx;az=bz; } return 1;
}
static s32 plane_y(const CPoly*p,s32 x,s32 z){ if(p->n[1]==16384) return p->d>>14; return (p->d-p->n[0]*x-p->n[2]*z)/p->n[1]; }
s32 find_floor(s32 x,s32 y,s32 z,int*pi){
  s32 best=NOFLOOR; if(pi)*pi=-1; const Cell*c=cell_at(x,z);
  if(c) for(int i=0;i<c->nf;i++){ int k=clist[c->first+i]; const CPoly*p=&cpoly[k]; if(p->y0>y+STEP||p->y1<=best)continue; if(!in_xz(p,x,z))continue;
    s32 h=plane_y(p,x,z); if(h<=y+STEP&&h>best){ best=h; if(pi)*pi=k; } }
  s32 dx=x-BRX,dz=z-BRZ; if(dx<U(5)&&dx>-U(5)&&dz<U(5)&&dz>-U(5)&&y+STEP>=BRY&&BRY>best){
    s32 cs=CS(bridge_yaw),sn=SN(bridge_yaw),a=(dx*cs-dz*sn)>>14,b=(dx*sn+dz*cs)>>14; if(a<=BRL&&a>=-BRL&&b<=BRW&&b>=-BRW){ best=BRY; if(pi)*pi=9999; } }
  return best;
}
/* spinge fuori dalle pareti il punto (x,z) a quota y; restituisce 1 se tocca */
static int walls(Game*g,s32*px,s32 y,s32*pz){
  int hit=0; const Cell*c=cell_at(*px,*pz); if(!c)return 0;
  for(int i=0;i<c->nw;i++){ const CPoly*p=&cpoly[clist[c->first+c->nf+i]]; if(p->kind!=1||y<p->y0||y>p->y1)continue;
    s32 x=*px,z=*pz; s32 d=(p->n[0]*x+p->n[1]*y+p->n[2]*z-p->d)>>14; if(d>=RAD||d<-RAD)continue;
    /* il punto proiettato e' dentro il poligono? */
    int ax=(p->n[0]<0?-p->n[0]:p->n[0])>(p->n[2]<0?-p->n[2]:p->n[2]); s32 h=ax?z:x; const s16(*v)[3]=&cvert[p->first]; int n=p->nv,pos=0,neg=0,k=ax?2:0; s32 ah=v[n-1][k],ay=v[n-1][1];
    for(int j=0;j<n;j++){ s32 bh=v[j][k],by=v[j][1]; s32 q=((by-ay)*(h-ah)>>2)-((bh-ah)*(y-ay)>>2); if(q>0)pos=1; else if(q<0)neg=1; if(pos&&neg)break; ah=bh;ay=by; }
    if(pos&&neg)continue;
    s32 nx=p->n[0],nz=p->n[2]; s32 e=RAD-d; if(p->n[1]>3000||p->n[1]<-3000){ s32 l=nx*nx+nz*nz; l>>=14; if(l>0){ nx=(nx<<12)/l*4; nz=(nz<<12)/l*4; } }
    *px+=(nx*e)>>14; *pz+=(nz*e)>>14; hit=1; if(p->n[1]>-6000&&p->n[1]<6000){ g->wallT=8; g->wnx=p->n[0]; g->wnz=p->n[2]; } }
  return hit;
}
static s32 ceiling(s32 x,s32 y0,s32 y1,s32 z){ const Cell*c=cell_at(x,z); s32 best=U(120); if(!c)return best;
  for(int i=0;i<c->nw;i++){ const CPoly*p=&cpoly[clist[c->first+c->nf+i]]; if(p->kind!=2||p->y0>y1||p->y1<y0)continue; if(!in_xz(p,x,z))continue; s32 h=plane_y(p,x,z); if(h>=y0&&h<=y1&&h<best)best=h; } return best; }
/* angolo (0..1023, 0=+z, 256=+x) di un vettore */
static int atan_(s32 x,s32 z){ int best=0; s32 bd=-(1<<30); for(int a=0;a<1024;a+=64){ s32 d=(x>>4)*(SN(a)>>4)+(z>>4)*(CS(a)>>4); if(d>bd){bd=d;best=a;} } for(int s=32;s;s>>=1)for(int k=-1;k<=1;k+=2){ int a=best+k*s; s32 d=(x>>4)*(SN(a)>>4)+(z>>4)*(CS(a)>>4); if(d>bd){bd=d;best=a;} } return best&1023; }
void game_reset(Game*g){ u8*p=(u8*)g; for(u32 i=0;i<sizeof*g;i++)p[i]=0; g->x=Q(-82);g->y=Q(2);g->ang=256;g->camyaw=256;g->camy=U(2);g->msg=-1;g->floory=U(2); }
static int angd(int a,int b){ return ((a-b+512)&1023)-512; }
static void air(Game*g,int kind,s32 vy){ g->st=ST_AIR; g->air=kind; g->vy=vy; g->t=0; g->coyote=0; g->crouch=0; }
void game_step(Game*g,int keys,int pressed){
  g->ev=0; g->time++; g->t++; if(g->wallT)g->wallT--; if(g->spin)g->spin--; if(g->landT)g->landT--; if(g->msgT)g->msgT--;
  /* ponte girevole: fermo 4 s, gira di un quarto in 2 s */
  int oy=bridge_yaw; { int k=g->time%720; int q=k<240?0:k<360?((k-240)*256)/120:k<600?256:256+((k-600)*256)/120; bridge_yaw=q&511; }
  if(g->st!=ST_CANNON){ if(keys&K_L)g->camyaw-=6; if(keys&K_R)g->camyaw+=6; }
  int dx=((keys&K_RIGHT)?1:0)-((keys&K_LEFT)?1:0),dz=((keys&K_UP)?1:0)-((keys&K_DOWN)?1:0); int mv=dx||dz;
  static const s16 DIR[3][3]={{640,512,384},{768,0,256},{896,0,128}}; int want=(DIR[dz+1][dx+1]+g->camyaw)&1023;
  s32 X=g->x>>4,Y=g->y>>4,Z=g->z>>4;
  switch(g->st){
  case ST_JOY: if(g->t>110){ g->st=ST_GROUND; } g->sp=0; return;
  case ST_CANNON:
    if(dx)g->cyaw+=dx*2; if(dz)g->cel+=dz; { int d=angd(g->cyaw,CANYAW); if(d>170)g->cyaw=CANYAW+170; if(d<-170)g->cyaw=CANYAW-170; } if(g->cel<60)g->cel=60; if(g->cel>210)g->cel=210; g->camyaw=g->cyaw;
    if((pressed&K_A)&&g->t>10){ g->ang=g->cyaw&1023; s32 v=Q(.765); g->x=(CANX+((SN(g->ang)*((CS(g->cel)*U(2.8))>>14))>>14))<<4; g->z=(CANZ+((CS(g->ang)*((CS(g->cel)*U(2.8))>>14))>>14))<<4; g->y=(CANY+((SN(g->cel)*U(2.8))>>14))<<4;
      g->sp=(CS(g->cel)*v)>>14; air(g,AIR_FLY,(SN(g->cel)*v)>>14); g->dbl=1; g->ev|=EV_CANNON; }
    else if((pressed&K_B)&&g->t>10){ g->st=ST_GROUND; g->x=(CANX-U(2.6))<<4; g->z=CANZ*16; g->y=Q(6); }
    return;
  case ST_HANG: g->sp=0;
    if((pressed&K_A)||((keys&K_UP)&&g->t>14)||(mv&&g->t>14&&angd(want,g->ang)<200&&angd(want,g->ang)>-200)){ g->st=ST_CLIMB; g->t=0; }
    else if((pressed&K_B)||(mv&&g->t>14&&(angd(want,g->ang)>300||angd(want,g->ang)<-300))){ air(g,AIR_FALL,0); g->wallT=0; g->t=0; g->landT=0; g->runT=20; }
    return;
  case ST_CLIMB: { int n=24; g->y+=((g->floory<<4)-g->y)/(n-g->t>0?n+1-g->t:1); if(g->t>n/2){ g->x+=(SN(g->ang)*Q(.075))>>14; g->z+=(CS(g->ang)*Q(.075))>>14; } if(g->t>=n){ g->st=ST_GROUND; g->y=g->floory<<4; g->sp=0; } return; }
  }
  if(g->runT)g->runT--;
  /* ---- velocita' orizzontale ---- */
  int fly=g->st==ST_AIR&&g->air==AIR_FLY, lng=g->st==ST_AIR&&g->air==AIR_LONG;
  s32 vmax= g->st==ST_SWIM?Q(.085):Q(.165);
  if(g->st==ST_GROUND){
    if(keys&K_B){ if(!g->crouch){ g->crouch=1; g->slide=g->sp>Q(.09); } } else g->crouch=0,g->slide=0;
    if(g->crouch){ if(g->slide){ g->sp-=Q(.004); if(g->sp<Q(.04))g->slide=0; mv=mv&&!g->slide; } vmax=Q(.04); }
  }
  if(!(g->crouch&&g->slide)){
    if(fly||lng){ if(mv){ int d=angd(want,g->ang); if(d>4)d=4; if(d<-4)d=-4; g->ang=(g->ang+d)&1023; } }
    else if(mv){ int d=angd(want,g->ang),ad=d<0?-d:d; int turn=g->st==ST_AIR?22:44;
      if(g->st==ST_GROUND&&ad>340&&g->sp>Q(.08)){ g->sp-=Q(.02); }
      else { if(g->sp<Q(.03)&&g->st!=ST_AIR)turn=160; if(d>turn)d=turn; if(d<-turn)d=-turn; g->ang=(g->ang+d)&1023;
        if(g->st==ST_AIR&&ad>300){ g->sp-=Q(.007); if(g->sp<0)g->sp=0; } else { s32 ac=g->st==ST_AIR?Q(.0045):Q(.0065); if(g->sp<vmax){ g->sp+=ac; if(g->sp>vmax)g->sp=vmax; } else if(g->st!=ST_AIR){ g->sp-=Q(.008); if(g->sp<vmax)g->sp=vmax; } } } }
    else { s32 fr=g->st==ST_AIR?Q(.0025):Q(.014); g->sp-=fr; if(g->sp<0)g->sp=0; }
    /* la telecamera segue piano la direzione di marcia */
    if(mv&&!(keys&(K_L|K_R))&&g->sp>Q(.08)&&(g->time&1)) { s32 s=SN(angd(g->ang,g->camyaw)); g->camyaw+= s>4500?1:s<-4500?-1:0; if(s>11000)g->camyaw++; if(s<-11000)g->camyaw--; }
  }
  g->walk+=g->sp;
  /* ---- salti e azioni ---- */
  if(g->st==ST_GROUND)g->coyote=7; else if(g->coyote)g->coyote--;
  if(pressed&K_A){
    if(g->st==ST_SWIM){ air(g,AIR_JUMP,Q(.24)); g->dbl=0; g->ev|=EV_JUMP; g->t=0; }
    else if(g->st==ST_GROUND||g->coyote){ g->dbl=0;
      if((keys&K_B)&&(g->sp>Q(.085)||g->slide)){ g->sp=Q(.27); air(g,AIR_LONG,Q(.185)); g->dbl=1; g->ev|=EV_JUMP; }
      else { air(g,AIR_JUMP,Q(.243)); g->ev|=EV_JUMP; } }
    else if(g->st==ST_AIR&&!fly){
      if(g->wallT&&g->t>4){ g->ang=atan_(g->wnx,g->wnz); g->sp=Q(.17); air(g,AIR_WALL,Q(.25)); g->wallT=0; g->dbl=0; g->ev|=EV_WALL; }
      else if(!g->dbl){ g->dbl=1; air(g,AIR_FLIP,Q(.225)); g->ev|=EV_FLIP; } }
  }
  if((pressed&K_B)&&g->st==ST_AIR&&!fly&&!g->spin){ g->spin=26; if(g->vy<Q(.07))g->vy=Q(.07); g->ev|=EV_SPIN; }
  if((pressed&K_B)&&g->st==ST_GROUND){ s32 a=X-CANX,b=Z-CANZ; if(a<U(3)&&a>-U(3)&&b<U(3)&&b>-U(3)&&Y<U(8.5)&&Y>U(5)){ g->st=ST_CANNON; g->t=0; g->cyaw=CANYAW; g->cel=137; g->sp=0; g->crouch=0; g->camyaw=CANYAW; return; } }
  if(g->st==ST_AIR&&g->air==AIR_JUMP&&!(keys&K_A)&&g->vy>Q(.10)) g->vy-=Q(.02);
  /* ---- spostamento, in due passi se veloce ---- */
  int sub=g->sp>Q(.3)?3:1; s32 step=g->sp/sub; int touched=0;
  s32 ox=g->x,oz=g->z;
  for(int k=0;k<sub;k++){
    g->x+=(SN(g->ang)*step)>>14; g->z+=(CS(g->ang)*step)>>14;
    s32 x=g->x>>4,z=g->z>>4,x0=x,z0=z; Y=g->y>>4;
    touched|=walls(g,&x,Y+U(.62),&z); touched|=walls(g,&x,Y+U(g->crouch?.7:1.25),&z);
    for(int i=0;i<NDECO;i++){ const Deco*d=&deco[i]; s32 a=x-d->x,b=z-d->z; if(a>U(1.2)||a<-U(1.2)||b>U(1.2)||b<-U(1.2)||d->kind==2)continue; s32 r=d->kind==5?U(1.15):d->kind<2?U(.8):U(.6); if(Y>d->y+(d->kind<2?U(3):U(1.2))||Y<d->y-U(1.5))continue;
      s32 q=a*a+b*b; if(q<r*r&&q>0){ int an=atan_(a<<6,b<<6); x=d->x+((SN(an)*r)>>14); z=d->z+((CS(an)*r)>>14); } }
    if(x!=x0||z!=z0){ g->x=x<<4; g->z=z<<4; }
  }
  if(g->x>Q(98))g->x=Q(98); if(g->x<-Q(98))g->x=-Q(98); if(g->z>Q(42))g->z=Q(42); if(g->z<-Q(42))g->z=-Q(42);
  X=g->x>>4;Z=g->z>>4;Y=g->y>>4;
  int fp; s32 fl=find_floor(X,Y,Z,&fp);
  if(g->st==ST_GROUND){
    /* pendio troppo ripido o parete: non si sale di oltre STEP */
    if(fl<Y-U(.45)){ if(fl>=-U(.75)||Y>-U(.7)) air(g,AIR_FALL,0), g->coyote=7, g->dbl=0; }
    else { g->y=fl<<4; g->floory=fl; if(fp==9999){ int d=angd(bridge_yaw,oy); if(d>200||d<-200)d=0; if(d){ s32 a=X-BRX,b=Z-BRZ,c=CS(d),s=SN(d); g->x=(BRX+((a*c+b*s)>>14))<<4; g->z=(BRZ+((b*c-a*s)>>14))<<4; g->ang=(g->ang+d)&1023; } }
      if(fl<-U(.7)){ g->st=ST_SWIM; g->t=0; g->crouch=0; } }
  }
  if(g->st==ST_AIR){
    s32 gr=Q(.012); if(g->spin&&g->vy<0)gr=Q(.005); g->vy-=gr; if(g->vy<-Q(.5))g->vy=-Q(.5);
    s32 ny=g->y+g->vy; if(g->vy>0){ s32 c=ceiling(X,Y+U(.8),(ny>>4)+U(1.65),Z); if(c<U(119)){ ny=(c-U(1.66))<<4; if(ny<g->y)ny=g->y; g->vy=0; } }
    else if(fl==NOFLOOR||fl<Y-U(1)) fl=find_floor(X,Y,Z,&fp);
    if(g->vy<=0&&fl>NOFLOOR&&(ny>>4)<=fl&&fl>=-U(.7)){ ny=fl<<4; g->st=ST_GROUND; g->floory=fl; g->landT=(g->vy<-Q(.2))?14:0; if(g->air==AIR_FLY)g->sp=0; if(g->air==AIR_LONG)g->sp=Q(.165); if(g->vy<-Q(.15))g->ev|=EV_LAND; g->vy=0; g->t=0; g->dbl=0; g->spin=0; }
    g->y=ny;
    if(g->st==ST_AIR&&g->y<=0&&g->vy<=0&&fl<-U(.7)){ g->y=0; g->vy=0; g->st=ST_SWIM; g->t=0; g->sp=g->sp>Q(.085)?Q(.085):g->sp; g->ev|=EV_SPLASH; g->spin=0; g->floory=0; }
    /* appiglio al bordo */
    if(g->st==ST_AIR&&touched&&g->vy<Q(.10)&&!g->runT&&g->air!=AIR_FLY){ int wa=atan_(-g->wnx,-g->wnz); s32 x=X+((SN(wa)*U(.85))>>14),z=Z+((CS(wa)*U(.85))>>14); Y=g->y>>4; int q; s32 h=find_floor(x,Y+U(1.45),z,&q);
      int d=angd(wa,g->ang); if(h>Y+U(.85)&&h<=Y+U(1.95)&&d<220&&d>-220&&(mv||g->sp>Q(.02))){ g->st=ST_HANG; g->t=0; g->ang=wa; g->floory=h; g->y=(h-U(1.62))<<4; g->vy=0; g->sp=0; g->spin=0; g->dbl=0; } }
  }
  if(g->st==ST_SWIM){ g->y=0; g->floory=0; if(fl>=-U(.7)){ g->st=ST_GROUND; g->y=fl<<4; } if(mv&&g->time%40==0)g->ev|=EV_SPLASH; }
  if(touched&&g->st==ST_GROUND){ s32 a=(g->x-ox)>>4,b=(g->z-oz)>>4; if(a<U(.02)&&a>-U(.02)&&b<U(.02)&&b>-U(.02)&&g->sp>Q(.05))g->sp=Q(.05); }
  if(touched&&fly)g->sp=0;
  if(g->y<-Q(20)){ game_reset(g); return; }
  /* ---- oggetti ---- */
  X=g->x>>4;Y=(g->y>>4)+U(.8);Z=g->z>>4;
  #define NEARP(px,py,pz,r,ry) (X-(px)<r&&(px)-X<r&&Z-(pz)<r&&(pz)-Z<r&&Y-(py)<ry&&(py)-Y<ry)
  for(int i=0;i<NRUBY;i++) if(!(g->rubies>>i&1)&&NEARP(ruby[i][0],ruby[i][1],ruby[i][2],U(1),U(1.4))){ g->rubies|=1<<i; g->nr++; g->ev|=EV_RUBY; if(g->nr==NRUBY){ g->msg=100; g->msgT=360; } }
  for(int i=0;i<NKEY;i++) if(!(g->keys>>i&1)&&(i!=3||g->nr==NRUBY)&&NEARP(gkey[i][0],gkey[i][1],gkey[i][2],U(1.2),U(1.6))&&g->st==ST_GROUND){ g->keys|=1<<i; g->nk++; g->joyKey=i; g->st=ST_JOY; g->t=0; g->sp=0; g->crouch=0; g->ang=(g->camyaw+512)&1023; g->ev|=g->nk==NKEY?EV_ALL:EV_KEY; return; }
  /* pedane di teletrasporto */
  { int on=-1; if(g->st==ST_GROUND) for(int i=0;i<NPAD;i++) if(NEARP(pad_[i].x,pad_[i].y+U(.8),pad_[i].z,U(1.2),U(.6)))on=i;
    if(on<0){ g->warpOff=0; g->warpT=0; } else if(!g->warpOff){ if(++g->warpT>40){ int t=pad_[on].to; g->x=pad_[t].x<<4; g->y=pad_[t].y<<4; g->z=pad_[t].z<<4; g->camy=pad_[t].y; g->floory=pad_[t].y; g->warpT=0; g->warpOff=1; g->sp=0; g->ev|=EV_WARP; } } }
  /* cartelli */
  if(g->msg<100||!g->msgT){ g->msg=-1; for(int i=0;i<NSIGN;i++){ s32 a=X-sign_[i].x,b=Z-sign_[i].z; if(a<U(2.6)&&a>-U(2.6)&&b<U(2.6)&&b>-U(2.6)&&g->st!=ST_AIR)g->msg=i; } }
}
/* ---- raggio contro il livello, per la telecamera ---- */
static s32 rb;
static int ray_in(const Poly*q,const s16*n,s32 x,s32 y,s32 z){
  int ax=n[0]<0?-n[0]:n[0],ay=n[1]<0?-n[1]:n[1],az=n[2]<0?-n[2]:n[2]; int u=0,v=2; if(ax>ay&&ax>az){u=1;v=2;} else if(az>ay){u=0;v=1;} s32 P[3]={x,y,z},pu=P[u],pv=P[v]; int pos=0,neg=0; const u16*ix=pidx+q->first; const s16*a=vert[ix[q->n-1]];
  for(int i=0;i<q->n;i++){ const s16*b=vert[ix[i]]; s32 c=((b[v]-a[v])*(pu-a[u])>>2)-((b[u]-a[u])*(pv-a[v])>>2); if(c>2)pos=1; else if(c<-2)neg=1; if(pos&&neg)return 0; a=b; } return 1; }
/* percorso con pila propria in EWRAM: al primo poligono colpito si ha gia' il punto piu' vicino */
#ifdef __arm__
__attribute__((section(".ewram")))
#endif
static struct { s16 node,fr; s32 t,t1; } rst[128];
static void ray(const s32*a,const s32*d){
  int sp=0,i=0; s32 t0=0,t1=4096;
  for(;;){
    while(i>=0){ const Node*N=&node[i];
      s32 s=(N->n[0]*a[0]+N->n[1]*a[1]+N->n[2]*a[2]-N->d)>>10, m=(N->n[0]*d[0]+N->n[1]*d[1]+N->n[2]*d[2])>>10;   /* s + m*t */
      s32 s0=s+((m*(t0>>2))>>10),s1=s+((m*(t1>>2))>>10);
      if(s0>=0&&s1>=0){ i=N->f; continue; } if(s0<0&&s1<0){ i=N->b; continue; }
      s32 t=t0; if(m){ s32 p=-s,q=m; while(p>=(1<<18)||p<=-(1<<18)){ p>>=1; q>>=1; } if(q)t=(p*4096)/q; } if(t<t0)t=t0; if(t>t1)t=t1; int fr=s0>=0;
      if(sp<128){ rst[sp].node=i; rst[sp].fr=fr; rst[sp].t=t; rst[sp].t1=t1; sp++; }
      i=fr?N->f:N->b; t1=t; }
    if(!sp)return; sp--; const Node*N=&node[rst[sp].node]; int fr=rst[sp].fr; s32 t=rst[sp].t;
    s32 x=a[0]+((d[0]*t)>>12),y=a[1]+((d[1]*t)>>12),z=a[2]+((d[2]*t)>>12); int k0=fr?0:N->nf,k1=fr?N->nf:N->nf+N->nb;
    for(int k=k0;k<k1;k++) if(ray_in(&poly[N->poly+k],N->n,x,y,z)){ rb=t; return; }
    i=fr?N->b:N->f; t0=t; t1=rst[sp].t1; }
}
int raycast(const s32*a,const s32*b){ s32 d[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]}; rb=4097; ray(a,d); return rb>4096?4096:rb; }
