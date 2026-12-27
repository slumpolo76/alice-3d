"""Animazione del titolo: Alice si gira, fa l'occhiolino, poi compare la scritta. Scrive data/INTRO*.bin, data/intro.s e src/intro.h.
   Ogni fotogramma e' una schermata 240x160 a 8 bit con una tavolozza propria (0 riservato)."""
import subprocess, math, os, sys
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as nd
from scipy.spatial import cKDTree
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); sys.path.insert(0,'tools')
from logo import logo
F=[]   # (corpo, testa, inclinazione, occhio sx, occhio dx, sorriso, codini, scala scritta, scintilla)
def f(body=0,head=0,roll=0,l=1,r=1,g=.15,t=0,logo=0,sp=-1): F.append((body,head,roll,l,r,g,t,logo,sp))
ez=lambda x:x*x*(3-2*x)
# 1. di spalle, poi si gira
N=30
for i in range(N):
    x=i/(N-1); e=1-(1-x)**3; v=(1-x)**2; f(-200*(1-e),-8*math.sin(x*math.pi),0,t=55*v+2)
for i in range(8): f(0,0,0,l=[1,.5,.0,.0,.5,1,1,1][i],r=[1,.5,.0,.0,.5,1,1,1][i],g=.15+.06*i,t=8*math.cos(i*.9)*(1-i/8))
# 2. occhiolino
wink=[(1,0),(.6,.3),(.25,.65),(0,.9),(0,1),(0,1),(0,1),(0,1),(0,1),(0,1)]
for i,(o,k) in enumerate(wink): f(0,0,-9*k,r=o,g=.6+.4*k,t=6*k,sp=i-3 if i>=3 else -1)
W1=len(F); 
for i,(o,k) in enumerate(((.3,.7),(.7,.35),(1,0))): f(0,0,-9*k,r=o,g=.6+.4*k,t=6*k)
# 3. compare la scritta
L0=len(F)
for s in (.15,.4,.7,.95,1.12,1.18,1.12,1.03,.97,1): f(g=.6,logo=s)
# 4. ciclo: dondola la testa e ogni tanto rifa' l'occhiolino
C0=len(F); M=40
for i in range(M):
    a=i*2*math.pi/M; bl=.0 if i in(9,29) else .5 if i in(8,10,28,30) else 1; f(9*math.sin(a),20*math.sin(a),3*math.sin(a),bl,bl,.6,4*math.sin(2*a),1)
C1=len(F)
for i,(o,k) in enumerate(wink+[(0,1)]*3+[(.3,.7),(.7,.35)]): f(0,0,-9*k,r=o,g=.6+.4*k,t=6*k,logo=1,sp=i-3 if 3<=i<13 else -1)
C2=len(F)
subprocess.check_call('gcc -O3 -ffast-math -w tools/face.c -o build/face -lm',shell=True)
subprocess.run(['build/face','build/face.rgba'],input='\n'.join(' '.join('%.3f'%v for v in x[:7]) for x in F)+'\n',text=True,check=True)
face=np.memmap('build/face.rgba','u1',mode='r').reshape(-1,160,240,4); assert len(face)==len(F)
# sfondo: cielo e colline della tavola
S=2688/2000; sh=Image.open('assets_in/texture_mappa.jpeg').convert('RGB').crop([round(v*S) for v in (1040,897,1690,1001)])
bg=np.zeros((160,240,3)); hills=np.asarray(sh.resize((520,83),Image.LANCZOS).crop((150,0,390,83)).filter(ImageFilter.GaussianBlur(.8))).astype(float); y0=62; bg[y0:y0+83]=hills
t=np.linspace(1,0,y0)[:,None,None]; bg[:y0]=hills[:2].mean((0,1))*(1-t)+np.array([64,140,222.])*t; bg[y0+83:]=hills[-3:].mean((0,1))
yy,xx=np.mgrid[0:160,0:240]; glow=np.exp(-(((xx-120)/95)**2+((yy-62)/70)**2))[...,None]; bg=bg*(1-.38*glow)+np.array([255,252,228.])*.38*glow
rgb,m=logo(); LG=Image.fromarray(np.dstack([rgb,m*255.]).astype('uint8')); LY=123
def star(im,k):
    r=[4,9,13,11,8,5,3][k] if k<7 else 0
    if not r: return
    for cx,cy,q in ((177,44,1.),(192,58,.55)):
        R=r*q; dx,dy=abs(xx-cx),abs(yy-cy); o=(np.sqrt(dx+.01)+np.sqrt(dy+.01)<np.sqrt(R+2.5)); i=(np.sqrt(dx+.01)+np.sqrt(dy+.01)<np.sqrt(R)); im[o]=(236,150,30); im[i]=(255,246,170); im[dx+dy<R*.32]=(255,255,255)
out=[]
for k,x in enumerate(F):
    im=bg.copy(); a=face[k]; q=a[...,3]>0; im[q]=a[...,:3][q]
    if x[8]>=0: star(im,x[8])
    if x[7]>0:
        w,h=round(LG.width*x[7]),round(LG.height*x[7]); g=np.asarray(LG if x[7]==1 else LG.resize((w,h),Image.BICUBIC)); X,Y=120-w//2,LY-h//2
        for j in range(h):
            if 0<=Y+j<160: 
                a0=max(0,-X); a1=min(w,240-X); r=g[j,a0:a1]; z=r[:,3]>127; im[Y+j,X+a0:X+a1][z]=r[z][:,:3]
    out.append(im.astype('uint8'))
out=np.array(out); rng=np.random.default_rng(2)
px=out.reshape(-1,3)[rng.integers(0,out.size//3,400000)]; px=np.concatenate([px,np.repeat(np.asarray(LG)[m][:,:3],4,0),np.repeat(face[W1-3][...,:3][face[W1-3][...,3]>0],2,0)])
im=Image.fromarray(px.reshape(1,-1,3)); q=im.quantize(255,Image.MEDIANCUT,kmeans=3); pal=np.array(q.getpalette()[:765]).reshape(-1,3).astype(float)
p5=np.clip(np.round(pal/255*31),0,31).astype(int); P8=p5*255/31; Wt=np.array([.55,.75,.42]); K=cKDTree(P8*Wt)
B4=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47; B=np.tile(B4,(40,60))[...,None]*6
ix=np.array([(K.query((np.clip(a+B,0,255)).reshape(-1,3)*Wt,workers=-1)[1]+1).astype('u1').reshape(160,240) for a in out.astype(float)])
np.concatenate([[0],p5[:,0]|p5[:,1]<<5|p5[:,2]<<10]).astype('<u2').tofile('data/INTROP.bin'); ix.tofile('data/INTROD.bin')
open('data/intro.s','w').write(''.join(f'    .section .rodata.{n},"a"\n    .align 2\n    .global {n}\n{n}:\n    .incbin "data/{n}.bin"\n' for n in('INTROP','INTROD')))
open('src/intro.h','w').write(f"""/* generato da tools/intro.py */
extern const u16 INTROP[256]; extern const u8 INTROD[][38400];
#define IN_WINK {N+8+3}   /* scintilla dell'occhiolino */
#define IN_LOGO {L0}   /* compare la scritta */
#define IN_LOOP {C0}   /* dondolio con la scritta */
#define IN_WINK2 {C1}   /* occhiolino con la scritta */
#define IN_END {C2}
""")
print('titolo:',C2,'fotogrammi',ix.nbytes//1024,'KB')
P=np.concatenate([[[0,0,0]],P8]).astype('uint8'); pick=[0,8,14,20,29,33,N+8+5,L0+1,L0+5,C0,C0+10,C0+30]; o=Image.new('RGB',(4*242,3*162))
for i,k in enumerate(pick): o.paste(Image.fromarray(P[ix[k]]),(i%4*242,i//4*162))
o.resize((o.width*3//2,o.height*3//2),0).save('build/intro.png')
