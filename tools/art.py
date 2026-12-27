"""Ricava dalle tavole texture, cielo e oggetti; genera i fotogrammi di Alice; scrive data/*.bin, data/assets.s e src/assets.h"""
import subprocess, math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from scipy import ndimage as nd
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
S=2688/2000
from logo import FB
sheet=Image.open('assets_in/texture_mappa.jpeg').convert('RGB')
def crop(x0,y0,x1,y1): return sheet.crop([round(v*S) for v in (x0,y0,x1,y1)])
CX=[84,180,275,384,479,574,684,779,874]; CY=[253,385,518]
def tile(c,r,pad=2): return np.asarray(crop(CX[c]+pad,CY[r]+pad,CX[c]+85-pad,CY[r]+85-pad).resize((64,64),Image.LANCZOS)).astype(float)
def seamless(a,b=8,ax=(0,1)):
    a=a.copy()
    for x in ax:
        s=np.roll(a,32,x); w=np.zeros(64); 
        i=np.arange(64); d=np.minimum(i,63-i); w=np.clip(1-d/b,0,1)      # vicino ai bordi usa la copia traslata
        # la copia traslata ha la giunta al centro, lontano dai bordi
        w=w[:,None,None] if x==0 else w[None,:,None]
        a=a*(1-w)+s*w
    return a
def flat(a,k=.7):  # toglie le variazioni di luminosita' a bassa frequenza
    m=np.stack([nd.gaussian_filter(a[...,c],14,mode='wrap') for c in range(3)],-1); return np.clip(a-(m-a.mean((0,1)))*k,0,255)
grass=seamless(flat(tile(0,0))); grass2=seamless(flat(tile(2,0)))
dirt=seamless(tile(3,0),ax=(1,)); cliff=seamless(tile(4,0),ax=(1,))
low=np.asarray(Image.fromarray(tile(4,0)[20:].astype('uint8')).resize((64,64),Image.LANCZOS)).astype(float); rock=seamless(flat(low),10)
low=np.asarray(Image.fromarray(tile(3,0)[18:].astype('uint8')).resize((64,64),Image.LANCZOS)).astype(float); earth=seamless(flat(low),10)
path=seamless(tile(8,0),ax=(0,)); sand=np.asarray(Image.fromarray(tile(8,0)[:,16:48].astype('uint8')).resize((64,64),Image.LANCZOS)).astype(float); sand=seamless(flat(sand,1),10)
sand=np.clip(sand*np.array([1.16,1.10,.92]),0,255); 
g=(path[...,1]>path[...,0]*1.04)[...,None]; path=np.where(g,path,np.clip(path*np.array([1.16,1.10,.92]),0,255))
cobble=seamless(tile(6,0)); check=tile(7,0); wall=tile(0,1); stone=tile(1,1); frieze=tile(2,1)
red=tile(6,1); blue=red[...,[2,1,0]]*np.array([.75,1.35,.95])+np.array([0,18,8]); blue=np.clip(blue,0,255)
wood=tile(0,2); log=tile(1,2); water=seamless(flat(tile(3,2))); fallw=np.asarray(Image.fromarray(tile(4,2).astype('uint8')).resize((128,32),Image.LANCZOS).crop((0,0,64,32)).resize((64,64),Image.LANCZOS)).astype(float)
fall=seamless(flat(np.transpose(tile(3,2),(1,0,2)))); fall=np.asarray(Image.fromarray(fall.astype('uint8')).resize((64,192),Image.LANCZOS)).astype(float)[64:128]; fall=seamless(np.clip(fall*1.05+22,0,255),12)
cave=tile(5,0); grate=tile(7,2); metal=tile(6,2)
def over(base,box,size,pos,key=None):
    im=Image.fromarray(base.astype('uint8')).copy(); p=crop(*box).resize(size,Image.LANCZOS); a=cut(p); im.paste(p,pos,a); return np.asarray(im).astype(float)
def cut(im,keep=.03):
    """trasparenza: sfondo quadrettato chiaro, raggiunto dai bordi"""
    a=np.asarray(im.convert('RGB')).astype(int); mx=a.max(-1); mn=a.min(-1)
    bg=(mn>168)&(mx-mn<62)&(a[...,2]>=a[...,0]-3)
    lab,n=nd.label(bg); e=set(lab[0])|set(lab[-1])|set(lab[:,0])|set(lab[:,-1]); e.discard(0)
    m=~np.isin(lab,list(e)); m=nd.binary_opening(m,iterations=1); 
    lab,n=nd.label(m); 
    if n>1: sz=nd.sum(m,lab,range(1,n+1)); m=np.isin(lab,[i+1 for i,s in enumerate(sz) if s>=max(sz)*keep])
    return Image.fromarray((m*255).astype('uint8'))
window=over(wall,(1709,472,1777,581),(30,48),(17,6))
# orologio di Alice (al posto della vetrata)
def clock():
    im=Image.fromarray(np.clip(wall,0,255).astype('uint8')).resize((256,256),Image.LANCZOS); d=ImageDraw.Draw(im)
    d.ellipse((12,12,244,244),fill=(90,58,40)); d.ellipse((20,20,236,236),fill=(226,170,60)); d.ellipse((36,36,220,220),fill=(90,58,40)); d.ellipse((42,42,214,214),fill=(252,246,226))
    for i in range(12):
        a=i*math.pi/6; r=72; x,y=128+r*math.sin(a),128-r*math.cos(a); w=9 if i%3==0 else 5; d.ellipse((x-w,y-w,x+w,y+w),fill=(52,96,180) if i%3 else (206,50,50))
    d.line((128,128,128,72),fill=(60,40,50),width=14); d.line((128,128,170,150),fill=(60,40,50),width=14); d.ellipse((114,114,142,142),fill=(206,50,50))
    return np.asarray(im.resize((64,64),Image.LANCZOS)).astype(float)
def pad():
    im=Image.new('RGB',(256,256),(150,150,152)); d=ImageDraw.Draw(im)
    d.rectangle((0,0,255,255),outline=(84,84,92),width=16); d.ellipse((34,34,222,222),fill=(84,84,92)); d.ellipse((48,48,208,208),fill=(246,206,84)); d.ellipse((84,84,172,172),fill=(255,244,190))
    return np.asarray(im.resize((64,64),Image.LANCZOS)).astype(float)
def door():
    im=np.asarray(crop(1229,452,1308,552).resize((64,64),Image.LANCZOS)).astype(float); return im
def cannonmetal():
    x=np.linspace(0,math.pi,64); a=np.zeros((64,64,3)); a[:]=np.array([188,136,44]); k=.72+.5*np.sin(x)[None,:,None]; a=a*k; a[4:10]*=1.15; a[10:12]*=.6; a[52:60]*=1.15; a[60:62]*=.6; return np.clip(a,0,255)
TEX=[('GRASS',grass),('FLOWER',grass2),('DIRT',dirt),('CLIFF',cliff),('ROCK',rock),('EARTH',earth),('PATH',path),('SAND',sand),('COBBLE',cobble),('CHECK',check),
 ('WALL',wall),('STONE',stone),('FRIEZE',frieze),('RED',red),('BLUE',blue),('WOOD',wood),('LOG',log),('WATER',water),('FALL',fall),('CAVE',cave),('GRATE',grate),
 ('WINDOW',window),('CLOCK',clock()),('PAD',pad()),('DOOR',door()),('BRONZE',cannonmetal()),('METAL',metal)]
HAZE=np.array([164,206,236.])
def mips(a,sh):
    a=np.clip(a*sh,0,255); out=[a]
    for l,(sg,hz) in enumerate([(1.0,.05),(2.2,.13),(5.0,.26)]):
        b=np.stack([nd.gaussian_filter(a[...,c],sg,mode='wrap') for c in range(3)],-1); out.append(b*(1-hz)+HAZE*hz)
    return out
texi=[]; order=[]
for n,a in TEX:
    for sh in ((1,.86,.72)): texi+=mips(a,np.array([sh,sh,min(1,sh*1.05)]) if sh<1 else 1.0)
texi=np.array(texi)      # (ntex*3*4,64,64,3)
# cielo
sk=np.asarray(crop(1040,897,1690,1001)).astype(float); h=sk.shape[0]
sk=np.concatenate([sk,sk[:,::-1]],1); im=Image.fromarray(sk.astype('uint8')).resize((1024,84),Image.LANCZOS); sk=np.asarray(im).astype(float)
SKYH=112; top=sk[0:2].mean((0,1)); up=np.zeros((SKYH-84,1024,3)); t=np.linspace(1,0,SKYH-84)[:,None,None]; up[:]=top*(1-t)+np.array([58,128,214.])*t
sk=np.concatenate([up,sk])
# oggetti
def spr(box,h,keep=.03):
    im=crop(*box); a=cut(im,keep); bb=a.getbbox(); im=im.crop(bb); a=a.crop(bb); w=max(2,round(im.width*h/im.height)); 
    rgb=np.asarray(im).astype(float); al=np.asarray(a).astype(float)/255
    pm=Image.fromarray((rgb*al[...,None]).astype('uint8')).resize((w,h),Image.BOX); al2=np.asarray(a.resize((w,h),Image.BOX)).astype(float)/255
    c=np.asarray(pm).astype(float)/np.maximum(al2,.01)[...,None]; return np.clip(c,0,255),al2>.5
def shaded(fn,n,sz): 
    return [fn(i/n*2*math.pi,sz) for i in range(n)]
def ray(objs,ang,sz):
    """piccolo modellatore: poligoni 3D sfaccettati ruotati attorno a y, 4x supercampionati"""
    N=sz*4; z=np.full((N,N),-9.); rgb=np.zeros((N,N,3)); m=np.zeros((N,N),bool); c,s=math.cos(ang),math.sin(ang); yy,xx=np.mgrid[0:N,0:N]+.5
    for P,col in objs:
        P=np.array(P,float); R=np.stack([P[:,0]*c+P[:,2]*s,P[:,1]*.97+(-P[:,0]*s+P[:,2]*c)*-.24*0,-P[:,0]*s+P[:,2]*c],1)
        nn=np.cross(R[1]-R[0],R[2]-R[0]); nn/=np.linalg.norm(nn)+1e-9
        if nn[2]<=1e-3: continue
        k=.62+.55*max(0,nn@np.array([-.45,.6,.66])); X=R[:,0]*N/2+N/2; Y=N/2-R[:,1]*N/2; ins=np.ones((N,N),bool)
        for i in range(len(P)):
            j=(i+1)%len(P); ins&=((X[j]-X[i])*(yy-Y[i])-(Y[j]-Y[i])*(xx-X[i]))<=0
        px=(xx-N/2)*2/N; py=(N/2-yy)*2/N; Z=R[0,2]-(nn[0]*(px-R[0,0])+nn[1]*(py-R[0,1]))/nn[2]; w=ins&(Z>z); z[w]=Z[w]; m|=w; rgb[w]=np.clip(np.array(col)*k,0,255)
    o=nd.binary_dilation(m,iterations=4); rgb[o&~m]=(60,30,30); a=o.reshape(sz,4,sz,4).mean((1,3)); c2=(rgb*o[...,None]).reshape(sz,4,sz,4,3).mean((1,3))/np.maximum(a,.01)[...,None]; return c2,a>.5
def box(x0,x1,y0,y1,z0,z1,c): return [([(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)],c),([(x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0)],c),([(x1,y0,z1),(x1,y0,z0),(x1,y1,z0),(x1,y1,z1)],c),([(x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0)],c),([(x0,y1,z1),(x1,y1,z1),(x1,y1,z0),(x0,y1,z0)],c),([(x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)],c)]
def ruby(a,sz):
    o=[];n=6;R=.62
    for i in range(n):
        p=lambda k,r,y:(math.sin(k*2*math.pi/n)*r,y,math.cos(k*2*math.pi/n)*r)
        A,B=p(i,R,.28),p(i+1,R,.28); C,D=p(i,R*.6,.62),p(i+1,R*.6,.62); c=(236,44,70) if i%2 else (255,92,110)
        o+=[([A,B,D,C],c),([(0,-.82,0),B,A],(206,24,52) if i%2 else (232,48,72)),([(0,.62,0),C,D],(255,150,160))]
    return ray(o,a,sz)
def key(a,sz):
    g=(250,204,60); o=[]; n=8
    for i in range(n):
        p=lambda k,r,z:(math.sin(k*2*math.pi/n)*r,.48+math.cos(k*2*math.pi/n)*r,z)
        for z,f in((.11,1),(-.11,-1)):
            q=[p(i,.42,z),p(i+1,.42,z),p(i+1,.20,z),p(i,.20,z)]; o.append((q[::-1] if f>0 else q,g))
        o.append(([p(i,.42,-.11),p(i+1,.42,-.11),p(i+1,.42,.11),p(i,.42,.11)][::-1],g)); o.append(([p(i,.20,-.11),p(i+1,.20,-.11),p(i+1,.20,.11),p(i,.20,.11)],(206,150,40)))
    o+=box(-.10,.10,-.92,.10,-.11,.11,g)+box(.10,.42,-.90,-.72,-.11,.11,g)+box(.10,.34,-.60,-.44,-.11,.11,g); return ray(o,a,sz)
def spark(k,sz=16):
    a=np.zeros((sz,sz,3)); y,x=np.mgrid[0:sz,0:sz]-(sz-1)/2; r=(k+1)*2.6; m=(abs(x)*abs(y)<r*.35)&(abs(x)+abs(y)<r); a[:]=(255,240,150); a[abs(x)+abs(y)<r*.5]=(255,255,255); return a,m
SPR=[('TREE',[spr((80,884,192,1040),88,1)]),('PINE',[spr((196,882,286,1027),88,1)]),('BUSH',[spr((158,998,225,1057),32,1)]),('SIGN',[spr((306,726,379,834),48)]),('ARROW',[spr((386,726,460,834),48)]),
 ('BOULDER',[spr((372,990,456,1055),40)]),('FLAG',[spr((1808,450,1918,602),48)]),('RUBY',shaded(ruby,12,24)),('KEY',shaded(key,16,32)),('SPARK',[spark(i) for i in range(3)])]
# Alice
subprocess.check_call('gcc -O3 -ffast-math -w tools/alice.c -o build/alice -lm',shell=True)
poses=subprocess.run(['build/alice','build/alice.rgba'],capture_output=True,text=True,check=True).stdout.split(); AN=dict(zip(poses[::2],map(int,poses[1::2])))
al=np.fromfile('build/alice.rgba','u1').reshape(-1,64,64,4)
# ---- palette: 1..47 Alice e scritte, 48..255 mondo ----
def quant(px,n,seed=1):
    im=Image.fromarray(px.reshape(1,-1,3).astype('uint8')); q=im.quantize(n,Image.MEDIANCUT,kmeans=4); return np.array(q.getpalette()[:n*3]).reshape(-1,3).astype(float)
apx=al[al[...,3]>0][:,:3]; rng=np.random.default_rng(1); apal=quant(apx[rng.integers(0,len(apx),200000)],44)
ui=np.array([[255,255,255],[24,18,30],[255,214,72]])
wp=[texi[k].reshape(-1,3)[::(3 if k%12<4 else 7)] for k in range(len(texi))]+[sk.reshape(-1,3)[::6]]
for n,fr in SPR: 
    for c,m in fr[:4]: wp+= [c[m]]*3
wp=np.concatenate(wp); wpal=quant(wp[rng.integers(0,len(wp),500000)],208)
pal=np.concatenate([[[0,0,0]],ui,apal,wpal]); assert len(pal)<=256,len(pal)
pal=np.concatenate([pal,np.zeros((256-len(pal),3))]); p5=np.clip(np.round(pal/255*31),0,31).astype(int); P8=p5*255/31
Wt=np.array([.55,.75,.42])
from scipy.spatial import cKDTree
KW=cKDTree(P8[1:]*Wt); KA=cKDTree(P8[1:48]*Wt)
def mp(a,K=KW): return (K.query(np.clip(a,0,255).reshape(-1,3)*Wt)[1]+1).astype('u1').reshape(a.shape[:-1])
B4=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47
def dith(a,k): h,w=a.shape[:2]; return a+(np.tile(B4,(h//4+1,w//4+1))[:h,:w]*k)[...,None]
data={}
data['PALD']=(p5[:,0]|p5[:,1]<<5|p5[:,2]<<10).astype('<u2')
data['TEXD']=np.concatenate([mp(dith(t,5)).ravel() for t in texi]); data['SKYD']=mp(dith(sk,9))
# colore medio per texture/ombra (poligoni lontani) e tabella per le ombre
avg=mp(np.array([texi[k*4+3].mean((0,1)) for k in range(len(texi)//4)])[None])[0]; data['AVGD']=avg
data['DARKD']=np.concatenate([[0],mp(P8[1:][None]*.55)[0]]).astype('u1')
hdr=['/* generato da tools/art.py */','#include "types.h"','typedef struct { u32 off; u8 x,y,w,h; } Frame;','extern const Frame AFR[];','extern const u8 ALICED[],SPRD[];',
 'extern const u16 PALD[]; extern const u8 TEXD[],SKYD[],AVGD[],DARKD[],FONTD[],FONTW[],ICOND[]; extern const u16 ICONP[];','typedef struct { u32 off; u16 w,h; } Spr;','extern const Spr SPRI[];',f'#define SKYH {SKYH}']
hdr+=[f'#define T_{n} {i}' for i,(n,a) in enumerate(TEX)]+['#define A_%s %d'%(k.upper(),v) for k,v in AN.items()]
# alice ritagliata
off=0; fr=[]; blob=[]
idx=mp(al[...,:3].astype(float),KA); idx[al[...,3]==0]=0
for i in range(len(al)):
    m=idx[i]>0; r=np.where(m.any(1))[0]; c=np.where(m.any(0))[0]; y0,y1,x0,x1=r[0],r[-1]+1,c[0],c[-1]+1
    b=idx[i,y0:y1,x0:x1]; fr.append((off,x0,y0,x1-x0,y1-y0)); blob.append(b.ravel()); off+=b.size
data['ALICED']=np.concatenate(blob); 
off=0; sb=[]; si=[]
for n,f in SPR:
    hdr.append(f'#define S_{n} {len(si)}')
    for c,m in f: q=mp(c); q[~m]=0; si.append((off,q.shape[1],q.shape[0])); sb.append(q.ravel()); off+=q.size
data['SPRD']=np.concatenate(sb)
# font 8x16 a 4bpp (1 bianco, 2 contorno) per gli OBJ
CH=''.join(chr(c) for c in range(32,96))+'ÀÈÉÌÒÙ'+'\x01\x02'; f=ImageFont.truetype(FB,10); fd=np.zeros((len(CH),16,8),'u1'); fw=[]
ref=None
for i,ch in enumerate(CH):
    im=Image.new('1',(8,16)); d=ImageDraw.Draw(im); d.fontmode='1'
    if ch=='\x01': d.ellipse((1,4,6,11),fill=1)
    elif ch=='\x02': d.polygon([(1,3),(1,11),(6,7)],fill=1)
    else:
        b=d.textbbox((0,0),ch,font=f); d.text((1-b[0],2),ch,1,font=f)
    a=np.asarray(im).copy()
    if ch in 'MW':
        rows=['1100011','1110111','1111111','1101011','1100011','1100011','1100011']; rows=rows if ch=='M' else rows[::-1]; r=np.where(ref.any(1))[0]; a[:]=0
        for j,w in enumerate(rows): a[r[0]+j,1:8]=[c=='1' for c in w]
    if ch=='E': ref=a
    c=np.where(a.any(0))[0]; fw.append(min(8,(c[-1]+2) if len(c) else 4)); o=nd.binary_dilation(a,np.ones((3,3))); fd[i]=np.where(a,1,np.where(o,2,0))
# icone 16x16 per i contatori
ic=[];ip=[]
for f in (ruby(.3,16),key(.25,16)):
    c,m=f; im=Image.fromarray(np.clip(c,0,255).astype('uint8')); px=c[m]; q=quant(np.repeat(px,20,0),14); i=1+np.argmin(((c[:,:,None]-q[None,None])**2).sum(-1),-1); i[~m]=0; ic.append(i); pp=np.zeros((16,3)); pp[1:1+len(q)]=q; ip.append(np.round(pp/255*31).astype(int))
ic=np.concatenate([i.reshape(2,8,2,8).transpose(0,2,1,3).reshape(4,8,8) for i in ic]); data['ICOND']=(ic[...,0::2]|ic[...,1::2]<<4).astype('u1'); ip=np.concatenate(ip); data['ICONP']=(ip[:,0]|ip[:,1]<<5|ip[:,2]<<10).astype('<u2')
t=fd.reshape(len(CH),2,8,8); data['FONTD']=(t[...,0::2]|t[...,1::2]<<4).astype('u1'); data['FONTW']=np.array(fw,'u1'); hdr.append(f'#define NFONT {len(CH)}')
s=['.section .rodata']
for k,v in data.items(): open(f'data/{k}.bin','wb').write(v.tobytes()); s.append(f'.balign 4\n.global {k}\n{k}: .incbin "data/{k}.bin"')
s.append('.balign 4\n.global AFR\nAFR:'); s+=[f'.word {a}\n.byte {b},{c},{d},{e}' for a,b,c,d,e in fr]
s.append('.global SPRI\nSPRI:'); s+=[f'.word {a}\n.hword {b},{c}' for a,b,c in si]
open('data/assets.s','w').write('\n'.join(s)+'\n'); open('src/assets.h','w').write('\n'.join(hdr)+'\n')
print({k:v.nbytes for k,v in data.items()})
# foglio di controllo
o=np.zeros((64*7,64*13+0,3)); q=data['TEXD'].reshape(-1,64,64)
for i in range(len(TEX)): 
    for k,j in ((0,0),(2,0)): pass
    y,x=divmod(i,13); o[y*64:y*64+64,x*64:x*64+64]=P8[q[i*12]]
    if i<13: o[192:256,x*64:x*64+64]=P8[q[i*12+2]]; o[256:320,x*64:x*64+64]=P8[q[i*12+11]]
o[320:320+112]=P8[data['SKYD'][:,:832]]
im=Image.fromarray(o.astype('uint8')); x=2; 
for (n,f),k in zip(SPR,range(99)):
    c,m=f[2%len(f)]; im.paste(Image.fromarray(c.astype('uint8')),(x,325),Image.fromarray((m*255).astype('uint8'))); x+=c.shape[1]+3
im.resize((1664,896),0).save('build/art.png')
