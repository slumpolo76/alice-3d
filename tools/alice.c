/* Modello 3D low-poly di Alice (dalle tavole alice_01/02) e resa in sprite: 32 direzioni per ogni posa.
   uso: alice out.bin   -> per ogni posa e direzione 64x64 RGBA.  alice foglio.ppm -> foglio di controllo */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef W
#define W 64
#define SS 6
#endif
#define N (W*SS)
#ifndef PXU
#define PXU 30.0f          /* pixel per unita' */
#define OUTL .95f
#define FOOT 57            /* riga dei piedi */
#endif
typedef struct { float x,y,z; } V;
typedef struct { float m[3][3]; V t; } M;
static V v3(float x,float y,float z){V a={x,y,z};return a;}
static V add(V a,V b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);} static V sub(V a,V b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static V mul(V a,float k){return v3(a.x*k,a.y*k,a.z*k);} static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);} static V norm(V a){return mul(a,1/sqrtf(dot(a,a)+1e-12f));}
static V rot(const M*m,V a){return v3(m->m[0][0]*a.x+m->m[0][1]*a.y+m->m[0][2]*a.z,m->m[1][0]*a.x+m->m[1][1]*a.y+m->m[1][2]*a.z,m->m[2][0]*a.x+m->m[2][1]*a.y+m->m[2][2]*a.z);}
static V app(const M*m,V a){return add(rot(m,a),m->t);}
static M mm(M a,M b){M r;for(int i=0;i<3;i++)for(int j=0;j<3;j++)r.m[i][j]=a.m[i][0]*b.m[0][j]+a.m[i][1]*b.m[1][j]+a.m[i][2]*b.m[2][j];r.t=app(&a,b.t);return r;}
static M tr(float x,float y,float z){M r={{{1,0,0},{0,1,0},{0,0,1}},{x,y,z}};return r;}
#define D (3.14159265f/180)
/* rx>0 porta avanti (+z) cio' che sta in basso (gambe/braccia oscillano avanti) */
static M rx(float a){float c=cosf(a*D),s=sinf(a*D);M r={{{1,0,0},{0,c,s},{0,-s,c}},{0,0,0}};return r;}
static M ry(float a){float c=cosf(a*D),s=sinf(a*D);M r={{{c,0,s},{0,1,0},{-s,0,c}},{0,0,0}};return r;}
static M rz(float a){float c=cosf(a*D),s=sinf(a*D);M r={{{c,-s,0},{s,c,0},{0,0,1}},{0,0,0}};return r;}
/* ---- raster ---- */
enum { SKIN,HAIR,TIE,SHIRT,SKIRT,SOCK,SHOE,SOLE,HEAD,INNER };
static float zb[N][N]; static unsigned char part[N][N]; static float col[N][N][3];
static M VIEW; static int closed_, smile_; static float hyaw_,hroll_;
static const float BASE[10][3]={{247,196,152},{238,200,72},{52,104,190},{222,66,62},{66,120,196},{250,248,244},{214,52,54},{250,246,240},{247,196,152},{40,70,130}};
#ifdef FACE
static void face(V lp,float*b,float*k);
static float sq_(float x){return x*x;}
#endif
static void shade(int p,V n,V lp,float*o){
  V L=norm(v3(-.45f,.75f,.75f)); float d=dot(n,L); if(p==INNER)d=0;
  float k; if(p==HAIR) k=.80f+.34f*(d>0?d:d*.5f); else k= d>.62f?1.08f : d>.12f?.97f : .74f;
  float b[3]={BASE[p][0],BASE[p][1],BASE[p][2]};
#ifdef FACE
  if(p!=INNER&&p!=HAIR) k=.80f+.30f*(d>0?d:d*.3f);
  if(p==HEAD) face(lp,b,&k); else
#endif
  if(p==HEAD){ /* viso: lp nelle coordinate della testa */
    float ax=fabsf(lp.x), y=lp.y;
    if(lp.z>0){
      float ex=(ax-.115f)/.062f, ey=(y+.055f)/.098f;
      if(!closed_){
        if(ex*ex+ey*ey<1){ b[0]=250;b[1]=252;b[2]=255; k=1;
          float ix=(ax-.108f)/.046f, iy=(y+.062f)/.082f;
          if(ix*ix+iy*iy<1){ b[0]=44;b[1]=104;b[2]=200; if(ix*ix*2.2f+iy*iy*2.2f<1||iy>.45f){b[0]=22;b[1]=44;b[2]=110;} }
          float hx=(lp.x-(lp.x>0?.092f:-.124f))/.018f, hy=(y+.02f)/.026f; if(hx*hx+hy*hy<1){b[0]=b[1]=b[2]=255;}
        }
        if(fabsf(ex)<1.05f && y>.036f+.0f && y<.062f && ex*ex+((y+.055f)/.115f)*((y+.055f)/.115f)>.72f){ b[0]=70;b[1]=44;b[2]=40;k=1; }
      } else if(fabsf(ex)<1.1f && fabsf(y+.075f-.03f*ex*ex*(smile_?-1:1)-(smile_?.03f:0))<.016f){ b[0]=70;b[1]=44;b[2]=40;k=1; }
      if(ax<.045f+smile_*.03f && fabsf(y+.205f-(smile_?ax*ax*9:0))<.011f+smile_*.012f){ b[0]=176;b[1]=70;b[2]=70;k=1; }
      float cx=(ax-.185f)/.045f, cy=(y+.15f)/.03f; if(cx*cx+cy*cy<1){ b[0]=250;b[1]=166;b[2]=138; }
    }
  }
  for(int i=0;i<3;i++){ float c=b[i]*k; o[i]=c>255?255:c; }
}
static void tri(V a,V b,V c,V na,V nb,V nc,V la,V lb,V lc,int p,int two){
  float ax=a.x*PXU*SS+N/2, ay=FOOT*SS-a.y*PXU*SS, bx=b.x*PXU*SS+N/2, by=FOOT*SS-b.y*PXU*SS, cx=c.x*PXU*SS+N/2, cy=FOOT*SS-c.y*PXU*SS;
  float ar=(bx-ax)*(cy-ay)-(cx-ax)*(by-ay); if(fabsf(ar)<1e-6f)return; if(ar>0&&!two)return;
  if(ar>0&&two)p=two;
  int x0=floorf(fminf(ax,fminf(bx,cx))),x1=ceilf(fmaxf(ax,fmaxf(bx,cx))),y0=floorf(fminf(ay,fminf(by,cy))),y1=ceilf(fmaxf(ay,fmaxf(by,cy)));
  if(x0<0)x0=0;if(y0<0)y0=0;if(x1>N)x1=N;if(y1>N)y1=N;
  for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
    float px=x+.5f,py=y+.5f;
    float w0=((bx-px)*(cy-py)-(cx-px)*(by-py))/ar,w1=((cx-px)*(ay-py)-(ax-px)*(cy-py))/ar,w2=1-w0-w1;
    if(w0<0||w1<0||w2<0)continue;
    float z=a.z*w0+b.z*w1+c.z*w2; if(z<=zb[y][x])continue;
    zb[y][x]=z; part[y][x]=p+1;
    shade(p,norm(add(add(mul(na,w0),mul(nb,w1)),mul(nc,w2))),add(add(mul(la,w0),mul(lb,w1)),mul(lc,w2)),col[y][x]);
  }
}
/* triangolo in coordinate locali; flat = sfaccettato */
static void ltri(const M*m,V a,V b,V c,V na,V nb,V nc,int flat,int p,int two){
  M f=mm(VIEW,*m); V A=app(&f,a),B=app(&f,b),C=app(&f,c);
  if(flat){ V n=norm(cross(sub(b,a),sub(c,a))); na=nb=nc=n; }
  na=rot(&f,na);nb=rot(&f,nb);nc=rot(&f,nc);
  tri(A,B,C,na,nb,nc,a,b,c,p,two);
}
typedef int(*Keep)(V);
static void ell(const M*m,V c,V r,int nu,int nv,int flat,int p,Keep keep){
  for(int i=0;i<nu;i++)for(int j=0;j<nv;j++){
    V q[4],n[4];
    for(int k=0;k<4;k++){ int ii=i+(k==1||k==2),jj=j+(k>=2); float off=flat?(jj&1)*.5f:0;
      float a=(ii+off)*2*3.14159265f/nu,b=jj*3.14159265f/nv; V d=v3(sinf(b)*sinf(a),cosf(b),sinf(b)*cosf(a));
      q[k]=add(c,v3(d.x*r.x,d.y*r.y,d.z*r.z)); n[k]=norm(v3(d.x/r.x,d.y/r.y,d.z/r.z)); }
    if(!keep||keep(sub(mul(add(add(q[0],q[2]),q[3]),1/3.f),c))) ltri(m,q[0],q[3],q[2],n[0],n[3],n[2],flat,p,0);
    if(!keep||keep(sub(mul(add(add(q[0],q[1]),q[2]),1/3.f),c))) ltri(m,q[0],q[2],q[1],n[0],n[2],n[1],flat,p,0);
  }
}
static void cone(const M*m,float y0,float r0,float y1,float r1,int nu,int p,int cap){   /* y0 in alto */
  for(int i=0;i<nu;i++){ float a=i*2*3.14159265f/nu,b=(i+1)*2*3.14159265f/nu;
    V A=v3(sinf(a)*r0,y0,cosf(a)*r0),B=v3(sinf(b)*r0,y0,cosf(b)*r0),C=v3(sinf(b)*r1,y1,cosf(b)*r1),E=v3(sinf(a)*r1,y1,cosf(a)*r1);
    V na=v3(sinf(a),0,cosf(a)),nb=v3(sinf(b),0,cosf(b));
    ltri(m,A,E,C,na,na,nb,0,p,0); ltri(m,A,C,B,na,nb,nb,0,p,0);
    if(cap) ltri(m,v3(0,y1,0),C,E,v3(0,-1,0),v3(0,-1,0),v3(0,-1,0),0,p,0);
  }
}
/* ---- pose ---- */
typedef struct { const char*nm; float dy,dz,pitch,flip,lean,twist,head; float ap[2],ar[2],el[2]; float hp[2],hr[2],kn[2]; float tail,skirt; int closed,smile; } Pose;
static int hairkeep(V c){ /* c relativo al centro della testa: via la zona del viso */
  if(c.z>.05f && c.y<.12f) return 0; if(c.y<-.16f&&c.z>-.02f) return 0; if(c.y<-.30f) return 0; return 1; }
static void draw(const Pose*P,float dir,float camp){
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){zb[y][x]=-1e9f;part[y][x]=0;}
  closed_=P->closed; smile_=P->smile;
  VIEW=mm(tr(0,0,0),mm(rx(-camp),ry(dir)));
  /* VIEW.rx: camera un po' in alto */
  M root=tr(0,P->dy,P->dz);
  if(P->flip||P->pitch) root=mm(root,mm(tr(0,.75f,0),mm(rx(-P->pitch-P->flip),tr(0,-.75f,0))));
  M pel=mm(root,tr(0,.52f,0));
  /* gambe */
  for(int s=0;s<2;s++){ float sx=s?-1:1;
    M hip=mm(pel,mm(tr(sx*.095f,0,0),mm(rz(sx*P->hr[s]),rx(P->hp[s]))));
    cone(&hip,.02f,.078f,-.22f,.066f,14,SKIN,0); ell(&hip,v3(0,-.22f,0),v3(.066f,.066f,.066f),12,8,0,SKIN,0);
    M kn=mm(hip,mm(tr(0,-.22f,0),rx(-P->kn[s])));
    cone(&kn,0,.066f,-.10f,.06f,14,SKIN,0); cone(&kn,-.09f,.068f,-.22f,.064f,14,SOCK,0);
    ell(&kn,v3(0,-.225f,.045f),v3(.082f,.066f,.135f),14,10,0,SHOE,0);
    ell(&kn,v3(0,-.268f,.045f),v3(.086f,.028f,.142f),14,8,0,SOLE,0);
    ell(&kn,v3(0,-.215f,.135f),v3(.06f,.045f,.05f),10,8,0,SOLE,0);
  }
  /* gonna a pieghe */
  M tor=mm(pel,mm(rx(-P->lean),ry(P->twist)));
  { float open=P->skirt; int n=20; M sk=mm(pel,rx(-P->lean*.6f));
    for(int i=0;i<n;i++){ float a=i*2*3.14159265f/n,b=(i+1)*2*3.14159265f/n; float ra=(i&1)?.235f:.275f, rb=(i&1)?.275f:.235f; ra+=open;rb+=open;
      V A=v3(sinf(a)*.15f,.12f,cosf(a)*.13f),B=v3(sinf(b)*.15f,.12f,cosf(b)*.13f),C=v3(sinf(b)*rb,-.15f+open*.6f,cosf(b)*rb),E=v3(sinf(a)*ra,-.15f+open*.6f,cosf(a)*ra);
      ltri(&sk,A,E,C,A,A,A,1,SKIRT,INNER); ltri(&sk,A,C,B,A,A,A,1,SKIRT,INNER); } }
  /* busto */
  cone(&tor,.40f,.10f,.32f,.165f,18,SHIRT,0); cone(&tor,.32f,.165f,.08f,.155f,18,SHIRT,0);
  cone(&tor,.46f,.055f,.38f,.06f,12,SKIN,0);
  for(int s=0;s<2;s++){ float sx=s?-1:1;
    M sh=mm(tor,mm(tr(sx*.165f,.33f,0),mm(rz(sx*P->ar[s]),rx(P->ap[s]))));
    ell(&sh,v3(0,0,0),v3(.08f,.075f,.08f),12,8,0,SHIRT,0); cone(&sh,0,.08f,-.12f,.088f,14,SHIRT,INNER);
    cone(&sh,-.08f,.05f,-.19f,.045f,12,SKIN,0);
    M el=mm(sh,mm(tr(0,-.19f,0),rx(P->el[s])));
    ell(&el,v3(0,0,0),v3(.046f,.046f,.046f),10,8,0,SKIN,0); cone(&el,0,.045f,-.16f,.042f,12,SKIN,0);
    ell(&el,v3(0,-.20f,0),v3(.06f,.066f,.062f),12,8,0,SKIN,0);
  }
  /* testa */
  M hd=mm(tor,mm(tr(0,.44f,.0f),mm(rx(-P->head),mm(tr(0,.30f,0),mm(rz(hroll_),ry(hyaw_))))));
  ell(&hd,v3(0,0,0),v3(.285f,.30f,.275f),40,28,0,HEAD,0);
  for(int s=0;s<2;s++) ell(&hd,v3((s?-1:1)*.285f,-.06f,.02f),v3(.035f,.06f,.045f),8,8,0,SKIN,0);
  ell(&hd,v3(0,.03f,-.025f),v3(.335f,.335f,.335f),12,8,1,HAIR,hairkeep);
  /* frangia: ciuffi a punta */
#ifdef FACE
  /* ciocche che seguono la testa: radice sulla calotta, punta sulla fronte o davanti alle orecchie */
  { static const float L[9][4]={{-104,-66,-88,-.20f},{-76,-40,-66,-.06f},{-52,-20,-44,.055f},{-31,-3,-25,.085f},{-13,17,-3,.060f},{6,34,21,.090f},{24,54,43,.055f},{42,78,66,-.06f},{68,104,88,-.20f}};
    for(int i=0;i<9;i++){ const float*q=L[i]; float ty=q[3]; V R[5][3]; int n=4;
      for(int k=0;k<=n;k++){ float t=k/(float)n,y=.185f+(ty-.185f)*t,c=(q[0]+q[1])*.5f*(1-t)+q[2]*t,w=(q[1]-q[0])*.5f*(1-t*t);
        float rr=sqrtf(fmaxf(.02f,1-sq_((y-.03f)/.335f)))*.335f, rh=sqrtf(fmaxf(.02f,1-y*y/.09f))*.285f+.014f; float r=rr+.006f+(rh-rr-.006f)*t*t; if(r<rh)r=rh;
        for(int j=0;j<3;j++){ float an=(c+(j-1)*w)*D,e=r+(j==1?.020f*(1-t)*(t>0):0); R[k][j]=v3(sinf(an)*e,y,cosf(an)*e-.012f); } }
      for(int k=0;k<n;k++)for(int j=0;j<2;j++){ V A=R[k][j],B=R[k][j+1],C=R[k+1][j+1],E=R[k+1][j]; ltri(&hd,A,E,C,A,A,A,1,HAIR,HAIR); if(k<=n-1) ltri(&hd,A,C,B,A,A,A,1,HAIR,HAIR); } } }
#else
  { static const float F[7][5]={{-.31f,.12f,.03f,-.292f,-.06f},{-.25f,.18f,.19f,-.20f,.05f},{-.13f,.22f,.25f,-.10f,.075f},{0,.235f,.27f,.01f,.07f},{.13f,.22f,.25f,.115f,.08f},{.25f,.18f,.19f,.20f,.045f},{.31f,.12f,.03f,.292f,-.06f}};
    for(int i=0;i<7;i++){ float x=F[i][0],y=F[i][1]+.03f,z=F[i][2],tx=F[i][3],ty=F[i][4]; float w=.10f;
      float tz=sqrtf(fmaxf(0,1-tx*tx/.09f-ty*ty/.095f))*.285f+.012f; 
      V a=v3(x-w*(1-fabsf(x)*1.2f),y+.03f,z-fabsf(x)*.05f),b=v3(x+w*(1-fabsf(x)*1.2f),y+.03f,z-fabsf(x)*.05f),t=v3(tx,ty,tz),m=v3(x*.98f,y-.03f,z+.03f);
      ltri(&hd,a,t,m,a,a,a,1,HAIR,HAIR); ltri(&hd,m,t,b,a,a,a,1,HAIR,HAIR); ltri(&hd,a,m,b,a,a,a,1,HAIR,HAIR); } }
#endif
  /* codini */
  for(int s=0;s<2;s++){ float sx=s?-1:1; V at=v3(sx*.315f,.02f,-.09f);
    ell(&hd,at,v3(.05f,.055f,.055f),8,6,0,TIE,0);
    M pt=mm(hd,mm(tr(at.x,at.y,at.z),mm(rz(sx*(28+P->tail)),rx(-18-P->tail*.35f))));
    static const float R[5][2]={{0,.035f},{-.09f,.105f},{-.20f,.12f},{-.31f,.075f},{-.41f,.0f}};
    for(int k=0;k<4;k++){ int n=6; for(int i=0;i<n;i++){ float o0=(k&1)*.5f,o1=((k+1)&1)*.5f; float a=(i+o0)*2*3.14159265f/n,b=(i+1+o0)*2*3.14159265f/n,c=(i+o1)*2*3.14159265f/n,d=(i+1+o1)*2*3.14159265f/n;
      V A=v3(sinf(a)*R[k][1],R[k][0],cosf(a)*R[k][1]),B=v3(sinf(b)*R[k][1],R[k][0],cosf(b)*R[k][1]),C=v3(sinf(c)*R[k+1][1],R[k+1][0],cosf(c)*R[k+1][1]),E=v3(sinf(d)*R[k+1][1],R[k+1][0],cosf(d)*R[k+1][1]);
      ltri(&pt,A,C,E,A,A,A,1,HAIR,HAIR); ltri(&pt,A,E,B,A,A,A,1,HAIR,HAIR); } } }
}
static void resolve(unsigned char*out){
  static float c2[N][N][4]; static unsigned char ed[N][N];
  int R=(int)(SS*OUTL);
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){ ed[y][x]=0;
    if(part[y][x]){ for(int k=0;k<4;k++){ int X=x+(k==0)*2-(k==1)*2,Y=y+(k==2)*2-(k==3)*2; if(X<0||Y<0||X>=N||Y>=N)continue;
        if(part[Y][X]&&zb[Y][X]-zb[y][x]>.10f) ed[y][x]=1; } } }
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
    if(part[y][x]){ float k=ed[y][x]?.42f:1; for(int i=0;i<3;i++)c2[y][x][i]=col[y][x][i]*k; c2[y][x][3]=1; }
    else { int hit=0; for(int j=-R;j<=R&&!hit;j++)for(int i=-R;i<=R;i++) if(i*i+j*j<=R*R&&x+i>=0&&x+i<N&&y+j>=0&&y+j<N&&part[y+j][x+i]){hit=1;break;}
      c2[y][x][0]=52;c2[y][x][1]=34;c2[y][x][2]=44;c2[y][x][3]=hit; } }
  for(int y=0;y<W;y++)for(int x=0;x<W;x++){ float s[4]={0};
    for(int j=0;j<SS;j++)for(int i=0;i<SS;i++){ float*c=c2[y*SS+j][x*SS+i]; for(int k=0;k<3;k++)s[k]+=c[k]*c[3]; s[3]+=c[3]; }
    unsigned char*o=out+(y*W+x)*4; if(s[3]>=SS*SS*.5f){ for(int k=0;k<3;k++)o[k]=s[k]/s[3]; o[3]=255; } else memset(o,0,4); }
}
static Pose P[80]; static int np;
static Pose*np_(const char*n){ Pose*p=&P[np++]; memset(p,0,sizeof*p); p->nm=n; p->ar[0]=p->ar[1]=16; p->el[0]=p->el[1]=12; p->hr[0]=p->hr[1]=3; return p; }
static void poses(void){
  Pose*p;
  for(int i=0;i<4;i++){ p=np_("idle"); float b=sinf(i*90*D); p->dy=0; p->ap[0]=p->ap[1]=2+b*3; p->ar[0]=p->ar[1]=17+b*2; p->tail=b*3; p->head=b*1.5f; p->closed=0; }
  p=np_("blink"); p->closed=1;
  for(int i=0;i<8;i++){ p=np_("walk"); float f=i*45*D,s=sinf(f),c=cosf(f); p->lean=5; p->hp[0]=27*s+3; p->hp[1]=-27*s+3; p->kn[0]=8+30*fmaxf(0,c); p->kn[1]=8+30*fmaxf(0,-c);
    p->ap[0]=-30*s; p->ap[1]=30*s; p->el[0]=22; p->el[1]=22; p->dy=-.03f+.03f*fabsf(c); p->tail=6+5*fabsf(s); p->twist=-6*s; p->ar[0]=p->ar[1]=12; }
  for(int i=0;i<8;i++){ p=np_("run"); float f=i*45*D,s=sinf(f),c=cosf(f); p->lean=17; p->head=-9; p->hp[0]=48*s+12; p->hp[1]=-48*s+12; p->kn[0]=22+62*fmaxf(0,c)+(s<0?22*-s:0); p->kn[1]=22+62*fmaxf(0,-c)+(s>0?22*s:0);
    p->ap[0]=-52*s; p->ap[1]=52*s; p->el[0]=82; p->el[1]=82; p->dy=-.05f+.09f*fabsf(c); p->tail=30+10*fabsf(s); p->skirt=.03f; p->twist=-12*s; p->ar[0]=p->ar[1]=14; }
  p=np_("rise"); p->ap[0]=60;p->ap[1]=-10;p->ar[0]=60;p->ar[1]=50;p->el[0]=40;p->el[1]=30;p->hp[0]=55;p->kn[0]=80;p->hp[1]=-8;p->kn[1]=20;p->tail=-6;
  p=np_("apex"); p->ar[0]=p->ar[1]=72;p->ap[0]=p->ap[1]=5;p->hp[0]=30;p->kn[0]=50;p->hp[1]=5;p->kn[1]=45;p->tail=25;p->skirt=.04f;
  p=np_("fall"); p->ar[0]=p->ar[1]=100;p->el[0]=p->el[1]=20;p->hp[0]=35;p->kn[0]=25;p->hp[1]=15;p->kn[1]=30;p->tail=75;p->skirt=.08f;p->head=6;
  p=np_("land"); p->dy=-.19f;p->hp[0]=p->hp[1]=72;p->kn[0]=p->kn[1]=105;p->hr[0]=p->hr[1]=16;p->lean=22;p->ar[0]=p->ar[1]=48;p->tail=45;p->closed=1;p->dz=-.05f;
  for(int i=0;i<8;i++){ p=np_("flip"); p->flip=i*45; p->lean=38;p->head=22;p->hp[0]=p->hp[1]=105;p->kn[0]=p->kn[1]=120;p->ap[0]=p->ap[1]=62;p->el[0]=p->el[1]=70;p->ar[0]=p->ar[1]=4;p->tail=30;p->dy=.08f; }
  p=np_("crouch"); p->dy=-.23f;p->hp[0]=p->hp[1]=88;p->kn[0]=p->kn[1]=122;p->hr[0]=p->hr[1]=14;p->lean=24;p->ap[0]=p->ap[1]=52;p->el[0]=p->el[1]=30;p->ar[0]=p->ar[1]=6;p->head=-12;p->tail=8;p->dz=-.06f;
  for(int i=0;i<4;i++){ p=np_("crawl"); float s=sinf(i*90*D+.5f); p->dy=-.27f; p->dz=-.12f; p->lean=66;p->head=-56;p->hp[0]=30+26*s;p->hp[1]=30-26*s;p->kn[0]=p->kn[1]=100;p->ap[0]=66-24*s;p->ap[1]=66+24*s;p->el[0]=p->el[1]=8;p->ar[0]=p->ar[1]=8;p->tail=18; }
  p=np_("long"); p->pitch=48;p->lean=16;p->head=-46;p->ap[0]=p->ap[1]=150;p->el[0]=p->el[1]=12;p->hp[0]=-4;p->hp[1]=-14;p->kn[0]=16;p->kn[1]=34;p->tail=60;p->skirt=.03f;p->dy=.0f;
  p=np_("wall"); p->lean=-12;p->ap[0]=60;p->ar[0]=20;p->ar[1]=95;p->hp[0]=85;p->kn[0]=70;p->hp[1]=30;p->kn[1]=35;p->tail=35;p->skirt=.05f;
  p=np_("hang"); p->ap[0]=p->ap[1]=172;p->ar[0]=p->ar[1]=10;p->el[0]=p->el[1]=6;p->hp[0]=10;p->hp[1]=-4;p->kn[0]=18;p->kn[1]=10;p->head=-14;p->tail=0;
  p=np_("climb"); p->lean=28;p->ap[0]=p->ap[1]=105;p->el[0]=p->el[1]=20;p->hp[0]=95;p->kn[0]=95;p->hp[1]=-10;p->kn[1]=15;p->tail=12;
  p=np_("climb"); p->dy=-.22f;p->hp[0]=95;p->kn[0]=115;p->hp[1]=60;p->kn[1]=110;p->lean=42;p->ap[0]=p->ap[1]=48;p->el[0]=p->el[1]=10;p->head=-22;p->tail=16;
  for(int i=0;i<4;i++){ p=np_("swim"); float s=sinf(i*90*D),c=cosf(i*90*D); p->dy=-.62f;p->pitch=62;p->head=-55;p->lean=8;p->hp[0]=24*s-6;p->hp[1]=-24*s-6;p->kn[0]=20;p->kn[1]=20;p->ap[0]=p->ap[1]=110+50*c;p->ar[0]=p->ar[1]=20+34*(1-c)*.5f+10;p->el[0]=p->el[1]=14;p->tail=26; }
  for(int i=0;i<2;i++){ p=np_("float"); float s=i?1:-1; p->dy=-.80f; p->ar[0]=p->ar[1]=75+s*10;p->el[0]=p->el[1]=20;p->hp[0]=20*s;p->hp[1]=-20*s;p->kn[0]=p->kn[1]=25;p->tail=30;p->skirt=.05f; }
  p=np_("spin"); p->ar[0]=p->ar[1]=88;p->el[0]=p->el[1]=2;p->hp[0]=14;p->hp[1]=-10;p->kn[1]=22;p->tail=68;p->skirt=.09f;
  for(int i=0;i<2;i++){ p=np_("taunt"); p->closed=1;p->smile=1;p->ar[0]=p->ar[1]=i?150:128;p->ap[0]=p->ap[1]=14;p->el[0]=p->el[1]=i?22:44;p->dy=i?.05f:0;p->tail=i?24:6;p->skirt=i?.04f:0;p->head=-6; }
}
int main(int c,char**v){
  poses(); int sheet=strstr(v[1],".ppm")!=0; float cam=17;
  if(sheet){ int cols=8,rows=1+(np+7)/8; int S=c>2?atoi(v[2]):0; unsigned char*im=malloc(cols*W*rows*W*3); memset(im,150,cols*W*rows*W*3);
    for(int i=0;i<np+8;i++){ unsigned char o[W*W*4]; if(i<8)draw(&P[0],i*45,cam); else draw(&P[i-8],S?S:90,cam); resolve(o);
      for(int y=0;y<W;y++)for(int x=0;x<W;x++) if(o[(y*W+x)*4+3]) memcpy(im+(((i/8)*W+y)*cols*W+(i%8)*W+x)*3,o+(y*W+x)*4,3); }
    FILE*f=fopen(v[1],"wb"); fprintf(f,"P6 %d %d 255\n",cols*W,rows*W); fwrite(im,3,cols*W*rows*W,f); fclose(f); return 0; }
  FILE*f=fopen(v[1],"wb"); static unsigned char o[W*W*4];
  for(int i=0;i<np;i++)for(int d=0;d<32;d++){ draw(&P[i],d*11.25f,cam); resolve(o); fwrite(o,1,sizeof o,f); }
  fclose(f); const char*l=""; for(int i=0;i<np;i++){ if(strcmp(l,P[i].nm)) printf("%s %d\n",P[i].nm,i); l=P[i].nm; } printf("END %d\n",np); return 0;
}
