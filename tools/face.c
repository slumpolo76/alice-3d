/* Faccia grande di Alice per il titolo: stesso modello 3D degli sprite, inquadrato da vicino.
   uso: face out.rgba < lista.  ogni riga: corpo testa inclinazione occhio_sx occhio_dx sorriso codini */
#define FACE
#define W 240
#define SS 3
#define PXU 152.0f
#define FOOT 251.0f
#define OUTL 1.5f
#define main alice_main
#include "alice.c"
#undef main
static float open_[2]={1,1},grin_;
static void set(float*b,float r,float g,float c){ b[0]=r;b[1]=g;b[2]=c; }
static float sq(float x){return x*x;}
static void face(V p,float*b,float*k){
  if(p.z<=0) return;
  float ax=fabsf(p.x),y=p.y; int s=p.x<0; float o=open_[s];
  if(sq((ax-.185f)/.055f)+sq((y+.150f)/.034f)<1) set(b,250,172,142);                       /* guance */
  if(sq(p.x/.020f)+sq((y+.122f)/.011f)<1&&y<-.120f) set(b,214,140,104);                     /* naso */
  { float bx=(ax-.118f)/.070f; float by=.085f+.022f*o-.022f*bx*bx; if(fabsf(bx)<1&&fabsf(y-by)<.0085f*(1.15f-.5f*fabsf(bx))) set(b,176,122,40); }   /* sopracciglia */
  float ex=(ax-.112f)/.062f,ey=(y+.045f)/.088f,e=ex*ex+ey*ey;
  if(o>.12f){ float lid=2*o-1.f; lid-=.25f*ex*ex*(1-o); 
    if(e<1&&ey<lid){ set(b,250,252,255); *k=1;
      float ix=(ax-.106f)/.044f,iy=(y+.052f)/.070f,i=ix*ix+iy*iy;
      if(i<1){ if(i>.80f)set(b,24,52,128); else { float t=(iy+1)*.5f; set(b,96-60*t,176-86*t,240-46*t); } if(sq(ix/.50f)+sq(iy/.52f)<1)set(b,16,26,66); }
      if(sq((p.x-(s?-.122f:.090f))/.017f)+sq((y+.022f)/.021f)<1||sq((p.x-(s?-.092f:.122f))/.008f)+sq((y+.080f)/.011f)<1)set(b,255,255,255); }
    float top=o>.95f? sqrtf(fmaxf(0,1-ex*ex)) : fminf(lid,sqrtf(fmaxf(0,1-ex*ex)));       /* ciglia */
    if(fabsf(ex)<1.12f&&ey>top-.13f&&ey<top+.10f+.06f*(ex>0)) { set(b,74,44,36); *k=1; }
    if(ex>.80f&&ex<1.35f&&fabsf(ey-(.28f+.75f*(ex-.8f))*(o>.6f?1:lid))<.10f){ set(b,74,44,36); *k=1; }
  } else { float c=-.030f-.034f*ex*ex; if(fabsf(ex)<1.15f&&fabsf(y-c)<.0125f*(1.2f-.45f*ex*ex)){ set(b,74,44,36); *k=1; }     /* occhio chiuso, contento */
    if(ex>.95f&&ex<1.35f&&fabsf(y-(c+.03f*(ex-.6f)))<.007f){ set(b,74,44,36); *k=1; } }
  float w=.050f+.040f*grin_, mx=p.x/w; if(fabsf(mx)<1.0f){                                   /* bocca */
    float up=-.196f+(.010f+.014f*grin_)*mx*mx, lo=up-(.050f*grin_)*(1-mx*mx)-.006f; 
    if(y<up+.006f&&y>lo-.006f){ if(y<up-.004f&&y>lo+.003f){ if(y>up-.017f&&grin_>.4f)set(b,255,255,255); else if(y<lo+.022f)set(b,238,120,120); else set(b,140,40,48); } else set(b,120,52,44); *k=1; } }
}
int main(int c,char**v){
  static unsigned char o[W*W*4]; FILE*f=fopen(v[1],"wb"); float body,head,roll,l,r,g,t; Pose p;
  while(scanf("%f %f %f %f %f %f %f",&body,&head,&roll,&l,&r,&g,&t)==7){
    memset(&p,0,sizeof p); p.ar[0]=p.ar[1]=16; p.el[0]=p.el[1]=12; p.tail=t; hyaw_=head; hroll_=roll; open_[0]=l; open_[1]=r; grin_=g;
    draw(&p,body,6); resolve(o); fwrite(o,1,W*160*4,f); }
  return 0; }
