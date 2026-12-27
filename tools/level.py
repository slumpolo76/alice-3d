"""Livello 1 "Il castello delle colline": geometria originale costruita sulla planimetria del progetto.
   Genera src/level.h e src/level.c: poligoni, albero BSP (ordine di disegno), griglia delle collisioni, oggetti."""
import math, os, re, random
import numpy as np
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
T={}
for i,n in enumerate("GRASS FLOWER DIRT CLIFF ROCK EARTH PATH SAND COBBLE CHECK WALL STONE FRIEZE RED BLUE WOOD LOG WATER FALL CAVE GRATE WINDOW CLOCK PAD DOOR BRONZE METAL".split()): T[n]=i
A=np.array
POLY=[]    # dict: p (n,3) antiorario visto da davanti, tex, shade, U,V (4), col, layer
def newell(p):
    q=np.roll(p,-1,0); n=A([((p[:,1]-q[:,1])*(p[:,2]+q[:,2])).sum(),((p[:,2]-q[:,2])*(p[:,0]+q[:,0])).sum(),((p[:,0]-q[:,0])*(p[:,1]+q[:,1])).sum()])
    return n/np.linalg.norm(n)
def shade(n):
    if n[1]>.75: return 0
    d=n[0]*-.62-n[2]*.70+.35*n[1]; return 0 if d>.35 else 1 if d>-.45 else 2
def poly(p,tex,uv=None,col=True,layer=0,sc=16,vtop=None,sh=None,anim=0,facing=None):
    p=A(p,float); n=newell(p)
    if facing is not None and n@A(facing,float)<0: p=p[::-1]; n=-n; uv=None if uv is None else uv[::-1]
    if uv is not None:     # uv per vertice (in texel): adattamento affine sul piano
        uv=A(uv,float); a=np.cross(n,[0,1,0]) if abs(n[1])<.9 else A([1.,0,0]); a/=np.linalg.norm(a); b=np.cross(n,a); o=p.mean(0)
        M=np.c_[(p-o)@a,(p-o)@b,np.ones(len(p))]; s,_,_,_=np.linalg.lstsq(M,uv,rcond=None)
        UU=[np.r_[a*s[0,k]+b*s[1,k],s[2,k]-(a*s[0,k]+b*s[1,k])@o] for k in (0,1)]
    elif abs(n[1])>.6: UU=[A([sc,0,0,0.]),A([0,0,-sc,0.])]
    else:
        a=np.cross([0,1,0],n); a/=np.linalg.norm(a); vt=p[:,1].max() if vtop is None else vtop; o=p[0]; UU=[np.r_[a*sc,-(a@o)*sc],A([0,-sc,0,vt*sc])]
    POLY.append(dict(p=p,n=n,tex=T[tex] if isinstance(tex,str) else tex,sh=shade(n) if sh is None else sh,U=UU[0],V=UU[1],col=col,layer=layer,anim=anim))
def tri2(a,b,c,d,tex,uv,**k): poly([a,b,c],tex,[uv[0],uv[1],uv[2]],**k); poly([a,c,d],tex,[uv[0],uv[2],uv[3]],**k)
def area(p): x,z=p[:,0],p[:,1]; return .5*(x*np.roll(z,-1)-z*np.roll(x,-1)).sum()
def convex(pts):
    """scompone un poligono semplice (x,z) in pezzi convessi"""
    P=A(pts,float); idx=list(range(len(P))); idx=idx if area(P)>0 else idx[::-1]; cr=lambda a,b,c:(P[b][0]-P[a][0])*(P[c][1]-P[a][1])-(P[b][1]-P[a][1])*(P[c][0]-P[a][0]); T_=[]
    while len(idx)>3:
        for i in range(len(idx)):
            a,b,c=idx[i-1],idx[i],idx[(i+1)%len(idx)]
            if cr(a,b,c)<=1e-6: continue
            if any(cr(a,b,q)>=-1e-9 and cr(b,c,q)>=-1e-9 and cr(c,a,q)>=-1e-9 for q in idx if q not in(a,b,c)): continue
            T_.append([a,b,c]); idx.pop(i); break
        else: raise SystemExit('convex')
    T_.append(idx); go=True
    while go:
        go=False
        for i in range(len(T_)):
            for j in range(i+1,len(T_)):
                a,b=T_[i],T_[j]
                for k in range(len(a)):
                    e=(a[k],a[(k+1)%len(a)])
                    for m in range(len(b)):
                        if (b[(m+1)%len(b)],b[m])==e:
                            q=a[k+1:]+a[:k+1]; r=b[m+1:]+b[:m+1]   # q inizia da e1, finisce in e0; r inizia da e0, finisce in e1
                            w=q+r[1:-1]
                            if all(cr(w[t-1],w[t],w[(t+1)%len(w)])>=-1e-6 for t in range(len(w))): T_[i]=w; T_.pop(j); go=True; break
                    if go: break
                if go: break
            if go: break
    return [[tuple(P[i]) for i in t] for t in T_]
def land(pts,y,top='GRASS',side='DIRT',bot=-.6,skip=(),sc=16,col=True):
    """skip = lati senza parete, oppure dict lato->quota inferiore"""
    P=A(pts,float); 
    if area(P)>0: raise SystemExit('land: dare i punti in senso orario visti da sopra (x destra, z su)')
    if top:
        for c in convex(pts): poly([(x,y,z) for x,z in c],top,facing=(0,1,0),sc=sc)
    if side:
        n=len(P)
        for i in range(n):
            b=bot
            if isinstance(skip,dict):
                if i in skip: b=skip[i]
            elif i in skip: continue
            if b is None: continue
            (x0,z0),(x1,z1)=P[i],P[(i+1)%n]; poly([(x0,y,z0),(x1,y,z1),(x1,b,z1),(x0,b,z0)],side,facing=(-(z1-z0),0,x1-x0),col=col,sc=16 if side=='STONE' else min(16,62/(y-b)))
def box(x0,x1,y0,y1,z0,z1,tex,top=None,faces='wensT',sc=16,col=True,vtop=None):
    top=top or tex; k=dict(sc=sc,col=col)
    if 'w' in faces: poly([(x0,y0,z0),(x0,y1,z0),(x0,y1,z1),(x0,y0,z1)],tex,facing=(-1,0,0),vtop=vtop,**k)
    if 'e' in faces: poly([(x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1)],tex,facing=(1,0,0),vtop=vtop,**k)
    if 's' in faces: poly([(x0,y0,z0),(x0,y1,z0),(x1,y1,z0),(x1,y0,z0)],tex,facing=(0,0,-1),vtop=vtop,**k)
    if 'n' in faces: poly([(x0,y0,z1),(x0,y1,z1),(x1,y1,z1),(x1,y0,z1)],tex,facing=(0,0,1),vtop=vtop,**k)
    if 'T' in faces: poly([(x0,y1,z0),(x0,y1,z1),(x1,y1,z1),(x1,y1,z0)],top,facing=(0,1,0),**k)
    if 'B' in faces: poly([(x0,y0,z0),(x0,y0,z1),(x1,y0,z1),(x1,y0,z0)],tex,facing=(0,-1,0),**k)
def ring(cx,cz,r,n,ph=.5): return [(cx+r*math.sin((i+ph)*2*math.pi/n),cz+r*math.cos((i+ph)*2*math.pi/n)) for i in range(n)]
def prism(cx,cz,r,y0,y1,tex,n=8,top=None,r1=None,wins=(),sc=16,col=True):
    a=ring(cx,cz,r,n); b=ring(cx,cz,r1 or r,n)
    for i in range(n):
        j=(i+1)%n; q=[(a[i][0],y0,a[i][1]),(b[i][0],y1,b[i][1]),(b[j][0],y1,b[j][1]),(a[j][0],y0,a[j][1])]; o=((a[i][0]+a[j][0])/2-cx,0,(a[i][1]+a[j][1])/2-cz)
        poly(q,tex,facing=o,sc=sc,vtop=y1,col=col)
    if top: poly([(x,y1,z) for x,z in b],top,facing=(0,1,0),col=col)
def conetop(cx,cz,r,y0,y1,tex,n=8):
    a=ring(cx,cz,r,n)
    for i in range(n):
        j=(i+1)%n; w=math.dist(a[i],a[j])*8; h=math.hypot(r,y1-y0)*8; poly([(a[i][0],y0,a[i][1]),(cx,y1,cz),(a[j][0],y0,a[j][1])],tex,[(0,h),(w/2,0),(w,h)],facing=((a[i][0]+a[j][0])/2-cx,.3,(a[i][1]+a[j][1])/2-cz),col=False)
def ribbon(pts,w,y,tex='PATH',layer=1):
    P=A(pts,float); d=np.diff(P,axis=0); L=np.linalg.norm(d,axis=1); d/=L[:,None]; N=np.c_[-d[:,1],d[:,0]]; off=[]; s=0
    for i in range(len(P)):
        if i==0: m=N[0]
        elif i==len(P)-1: m=N[-1]
        else: m=N[i-1]+N[i]; m/=m@N[i]
        off.append(m*w/2)
    k=64/w
    for i in range(len(d)):
        q=[P[i]-off[i],P[i]+off[i],P[i+1]+off[i+1],P[i+1]-off[i+1]]; uv=[((v-P[i])@N[i]*k+32,((v-P[i])@d[i]+s)*k) for v in q]
        poly([(v[0],y,v[1]) for v in q],tex,uv,facing=(0,1,0),col=False,layer=layer); s+=L[i]
def rect(x0,x1,z0,z1,y,tex,layer=2,fit=False,sc=16): 
    uv=[(0,64),(0,0),(64,0),(64,64)] if fit else None; poly([(x0,y,z0),(x0,y,z1),(x1,y,z1),(x1,y,z0)],tex,uv,facing=(0,1,0),col=False,layer=layer,sc=sc)
def ramp(x0,x1,z0,z1,ya,yb,tex,axis,side=None,bot=-.6):
    """axis 'x': quota ya in x0, yb in x1;  'z': ya in z0, yb in z1"""
    h=lambda x,z: ya+(yb-ya)*((x-x0)/(x1-x0) if axis=='x' else (z-z0)/(z1-z0)); f=lambda x,z:(x,h(x,z),z)
    poly([f(x0,z0),f(x0,z1),f(x1,z1),f(x1,z0)],tex,facing=(0,1,0))
    if side:
        for (a,b,o) in (((x0,z0),(x1,z0),(0,0,-1)),((x0,z1),(x1,z1),(0,0,1)),((x0,z0),(x0,z1),(-1,0,0)),((x1,z0),(x1,z1),(1,0,0))):
            p=f(*a); q=f(*b); v=[p,q]+[(r[0],bot,r[2]) for r in (q,p) if r[1]>bot+.01]
            if len(v)>=3: poly(v,side,facing=o,vtop=max(p[1],q[1]))
DECO=[]; RUBY=[]; KEYS=[]; SIGNS=[]; PADS=[]
def deco(k,x,y,z): DECO.append((k,x,y,z))
# ============ 1. PRATO DI PARTENZA (quota 2) ============
YM=2
land([(-86,-30),(-86,30),(-59,30),(-57,18),(-59,8),(-58,3),(-58,-3),(-60,-10),(-57,-20),(-60,-30)],YM)
ribbon([(-79,0),(-68,0.5),(-58,0)],5,YM)
rect(-77,-69,10,18,YM,'FLOWER'); rect(-80,-72,-24,-16,YM,'FLOWER')
rect(-83.5,-80.5,-1.5,1.5,YM,'COBBLE',layer=3)
# collinetta
prism(-68,-19,7,YM,YM+2.4,'GRASS',r1=3.6,top='FLOWER')
# spiaggia
ramp(-59.3,-51,-18.6,-12.5,YM,-1.4,'SAND','x',side='EARTH',bot=-1.6)
# ponte di legno ad arco sul fiume
xs=[-58,-54.5,-51,-47.5,-44]; ys=[2,3.6,4.6,4.6,4]
for i in range(4):
    a,b,ya,yb=xs[i],xs[i+1],ys[i],ys[i+1]; L=math.hypot(b-a,yb-ya)*16; s=(a+58)*16
    poly([(a,ya,-2.5),(a,ya,2.5),(b,yb,2.5),(b,yb,-2.5)],'WOOD',[(0,s),(80,s),(80,s+L),(0,s+L)],facing=(0,1,0))
    for z,o in((-2.5,-1),(2.5,1)):
        w=.35*o; z1=z+w; h=.9
        poly([(a,ya-.5,z1),(a,ya+h,z1),(b,yb+h,z1),(b,yb-.5,z1)],'LOG',[(0,22),(0,0),(56,0),(56,22)],facing=(0,0,o))
        poly([(a,ya,z),(a,ya+h,z),(b,yb+h,z),(b,yb,z)],'LOG',[(0,14),(0,0),(56,0),(56,14)],facing=(0,0,-o))
        poly([(a,ya+h,z),(a,ya+h,z1),(b,yb+h,z1),(b,yb+h,z)],'LOG',[(0,5),(0,0),(56,0),(56,5)],facing=(0,1,0))
# ============ 2. TERRE DEL CASTELLO (quota 4) ============
YC=4
land([(-44,-30),(-45,-18),(-44,-3),(-44,3),(-46,14),(-43,24),(-44,31),(-31,31),(-31,9),(-31,5),(-31,-14),(-13,-14),(-9,-14),(8,-14),(8,-16.5),(8,-21.5),(8,-25),(-4,-25),(-6,-30)],YC,side='CLIFF')
ribbon([(-44,0),(-38,0),(-35.5,3),(-34.5,7),(-31,7)],4.4,YC); ribbon([(-39.6,-1),(-39,-9),(-35,-17),(-27,-19),(-11,-19),(8,-19)],4.4,YC); ribbon([(-11,-17),(-11,-14)],4,YC,layer=2)
rect(-43,-37,13,21,YC,'FLOWER'); rect(-28,-20,-28.5,-23,YC,'FLOWER')
# lago con cascata
box(-3,5,4,7.4,-25,-22.4,'ROCK',top='GRASS',faces='wenT'); box(-3,5,4,7.4,-25,-22.4,'ROCK',faces='s',vtop=7.4)
poly([(-1,-.4,-25.15),(-1,7.5,-25.15),(3,7.5,-25.15),(3,-.4,-25.15)],'FALL',facing=(0,0,-1),col=False,anim=1,sh=0); poly([(-1,7.5,-25.15),(-1,7.5,-24),(3,7.5,-24),(3,7.5,-25.15)],'FALL',facing=(0,1,0),col=False,anim=1)
ramp(-17,-11,-36,-30,-1.4,YC,'SAND','z',side='EARTH',bot=-1.6)
# isola del castello
land([(-26,-6),(-26,5),(-26,9),(-26,20),(-23,23),(1,23),(4,20),(4,-6),(1,-9),(-9,-9),(-13,-9),(-23,-9)],YC,top='COBBLE',side='STONE')
for (x0,x1,z0,z1,ax) in ((-31,-26,5,9,'x'),(-13,-9,-14,-9,'z')):
    box(x0,x1,YC-1,YC,z0,z1,'STONE',top='CHECK',faces='snT' if ax=='x' else 'weT')
    if ax=='x':
        for z in (z0-.5,z1): box(x0,x1,YC-1,YC+.8,z,z+.5,'STONE',faces='snweT')
    else:
        for x in (x0-.5,x1): box(x,x+.5,YC-1,YC+.8,z0,z1,'STONE',faces='wesnT')
# cinta muraria: torri d'angolo ottagonali col tetto blu, muri con fregio
W0=9
for cx,cz in ((-22.5,-5.5),(-22.5,19.5),(0.5,-5.5),(0.5,19.5)):
    prism(cx,cz,3,YC,13,'WALL'); conetop(cx,cz,3.7,13,18.5,'BLUE'); deco('FLAG',cx,18.2,cz)
    poly([(x,13,z) for x,z in ring(cx,cz,3.7,8)],'WOOD',facing=(0,-1,0),col=False,sh=2)
def wallrun(x0,x1,z0,z1,f):
    box(x0,x1,W0-4,W0,z0,z1,'FRIEZE',top='COBBLE',faces=f+'T'); box(x0,x1,YC,W0-4,z0,z1,'WALL',faces=f)
wallrun(-23.2,-21.8,-2.8,4,'wen'); wallrun(-23.2,-21.8,10,16.8,'wes')
wallrun(-.2,1.2,-2.8,16.8,'we'); wallrun(-19.8,-2.2,18.8,20.2,'ns')
wallrun(-19.8,-14,-6.2,-4.8,'nse'); wallrun(-8,-2.2,-6.2,-4.8,'nsw')
# casa del portone, con l'orologio
box(-24,-21,9,13,3.4,10.6,'WALL',top='COBBLE',faces='wensTB'); box(-24,-21,4,9,3.4,4.6,'WALL',faces='wens'); box(-24,-21,4,9,9.4,10.6,'WALL',faces='wens')
poly([(-24.06,9.2,5.2),(-24.06,12.8,5.2),(-24.06,12.8,8.8),(-24.06,9.2,8.8)],'CLOCK',[(64,64),(64,0),(0,0),(0,64)],facing=(-1,0,0),col=False,sh=0)
box(-14.6,-7.4,8.4,11,-6.6,-4.4,'FRIEZE',top='COBBLE',faces='wensTB',vtop=11); box(-14.6,-13.4,4,8.4,-6.6,-4.4,'WALL',faces='wens'); box(-8.6,-7.4,4,8.4,-6.6,-4.4,'WALL',faces='wens')
# mastio ottagonale con rampa a chiocciola
KX,KZ=-11,7; KY=13
prism(KX,KZ,5.6,YC,KY,'WALL',top='CHECK')
ph=5   # primo spicchio della rampa (verso il portone ovest)
def oct_(k,r): a=(k+.5)*2*math.pi/8; return KX+r*math.sin(a),KZ+r*math.cos(a)
for i in range(8):
    y0=YC+(KY-YC)*i/8; y1=YC+(KY-YC)*(i+1)/8; k=ph+i; a,b,c,d=oct_(k,5.6),oct_(k,8.4),oct_(k+1,8.4),oct_(k+1,5.6)
    tri2((a[0],y0,a[1]),(b[0],y0,b[1]),(c[0],y1,c[1]),(d[0],y1,d[1]),'COBBLE',[(0,i*80),(45,i*80),(45,i*80+80),(0,i*80+80)],facing=(0,1,0))
    if i==0:   # raccordo davanti al portone: si sale anche arrivando di lato
        e,g_=oct_(k+1,10.5),oct_(k+2,8.4); poly([(b[0],y0,b[1]),(c[0],y1,c[1]),(e[0],YC,e[1])],'COBBLE',facing=(0,1,0)); poly([(c[0],y1,c[1]),(g_[0],YC,g_[1]),(e[0],YC,e[1])],'COBBLE',facing=(0,1,0)); continue
    p=[(b[0],y0,b[1]),(c[0],y1,c[1]),(c[0],YC,c[1])]+([(b[0],YC,b[1])] if i else []); poly(p,'STONE',facing=(b[0]+c[0]-2*KX,0,b[1]+c[1]-2*KZ),vtop=KY)
a,b=oct_(ph,5.6),oct_(ph,8.4); t=2*math.pi*(ph+.5-1)/8; poly([(a[0],YC,a[1]),(a[0],KY,a[1]),(b[0],KY,b[1]),(b[0],YC,b[1])],'STONE',facing=(-math.sin(t),0,-math.cos(t)))
POLY[-1]['fix']=True
prism(KX,KZ,3,KY,19,'WALL',top='CHECK'); box(KX+2.4,KX+4.6,KY,KY+2.5,KZ-1.3,KZ+1.3,'STONE',faces='wensT')
for k in (0,2,4,6):
    x,z=KX+2.45*math.sin(k*math.pi/4),KZ+2.45*math.cos(k*math.pi/4); box(x-.4,x+.4,19,19.8,z-.4,z+.4,'FRIEZE',faces='wensT')
for sx,sz,yy in ((-1,0,14.4),(0,1,14.4),(0,-1,14.4)):
    c=A([KX+sx*2.83,0,KZ+sz*2.83]); s=A([sz,0,sx])*.95; poly([c-s+[0,yy,0],c-s+[0,yy+3.2,0],c+s+[0,yy+3.2,0],c+s+[0,yy,0]],'WINDOW',[(12,56),(12,4),(52,4),(52,56)],facing=(sx,0,sz),col=False)
KEYS.append((KX,20.2,KZ))
# ============ 3. FORTE (quota 6) ============
YF=6
land([(19,-30),(19,-21.5),(19,-16.5),(19,5),(33,11),(38,31),(89,31),(89,-30)],YF,side='CLIFF')
ramp(15.6,19,-21.5,-16.5,4.5,YF,'WOOD','x',side='LOG',bot=-.6)
ramp(19,25,5.5,5.6,0,0,'SAND','x') if 0 else None
ramp(10,19,-3,2,-1.4,YF,'SAND','x',side='EARTH',bot=-1.6)
prism(11.8,-19,1.1,-.6,3.55,'STONE',top='STONE',n=6)
FX0,FX1,FZ0,FZ1=24,42,-28,-3
rect(FX0+1.4,FX1-1.4,FZ0+1.4,FZ1-1.4,YF,'SAND',layer=1)
def fw(x0,x1,z0,z1,f): box(x0,x1,YF,YF+4,z0,z1,'STONE',top='COBBLE',faces=f+'T')
fw(FX0,FX0+1.4,-25,-21.4,'wen'); fw(FX0,FX0+1.4,-16.6,-6,'wes'); fw(FX0+3,FX1-3,FZ0,FZ0+1.4,'ns'); fw(FX0+3,FX1-3,FZ1-1.4,FZ1,'ns'); fw(FX1-1.4,FX1,-25,-12,'wen'); fw(FX1-1.4,FX1,-7.6,-6,'wes')
box(FX0-.4,FX0+1.8,YF+4,YF+5.4,-22,-16,'STONE',faces='wensTB'); 
for x,z in ((FX0+1,FZ0+1),(FX0+1,FZ1-1),(FX1-1,FZ0+1),(FX1-1,FZ1-1)):
    box(x-2.2,x+2.2,YF,YF+6.5,z-2.2,z+2.2,'STONE',top='COBBLE',faces='wensT')
    for sx in(-1,1):
        for sz in(-1,1): 
            if (sx>0)==(x>33) or (sz>0)==(z>-15): box(x+sx*1.7-.5,x+sx*1.7+.5,YF+6.5,YF+7.3,z+sz*1.7-.5,z+sz*1.7+.5,'STONE',faces='wensT')
box(27,29.4,YF,YF+2.2,-26.6,-24.2,'WOOD',faces='wensT'); box(29.4,31.8,YF,YF+3.1,-26.6,-24.4,'WOOD',faces='wensT')
ribbon([(19,-19),(24.5,-19)],4.6,YF,layer=2); ribbon([(41.5,-9.8),(45,-9.8),(48,-11.5)],4.4,YF,layer=2)
# cannone (geometria): canna ottagonale verso l'isola volante
CN=A([33.,YF+1.5,-14.]); IS=A([20.,20.,20.])
aim=IS-CN; yaw=math.atan2(aim[0],aim[2]); el=math.radians(48); D=A([math.sin(yaw)*math.cos(el),math.sin(el),math.cos(yaw)*math.cos(el)]); R=A([math.cos(yaw),0,-math.sin(yaw)]); UPV=np.cross(D,R)
def bar(s,r): return [CN+D*s+(R*math.cos(i*math.pi/4)+UPV*math.sin(i*math.pi/4))*r for i in range(8)]
a,b=bar(-1.1,1.0),bar(2.6,.85)
for i in range(8):
    j=(i+1)%8; o=(a[i]+a[j])/2-(CN-D*1.1); poly([a[i],b[i],b[j],a[j]],'BRONZE',[(0,0),(64,0),(64,16),(0,16)],facing=o,col=False)
poly(b,'CAVE',[(32+20*math.cos(i*math.pi/4),32+20*math.sin(i*math.pi/4)) for i in range(8)],facing=D,col=False,sh=0); poly(a,'BRONZE',facing=-D,col=False,sc=8)
box(CN[0]-1.3,CN[0]+1.3,YF,YF+.9,CN[2]-1.3,CN[2]+1.3,'METAL',faces='wensT')
# ============ 4. COLLINA A SPIRALE ============
HX,HZ=65,0; NS=12; NT=21; YT=22; R0,R1=24,11.6; RW=5.4; t0=math.radians(245); CL=(R0-R1)/NT*NS-RW
def hp(k,r,y): a=t0-k*2*math.pi/NS; return (HX+r*math.sin(a),y,HZ+r*math.cos(a))
ro=lambda k:R0+(R1-R0)*k/NT; yy=lambda k:YF+(YT-YF)*min(k,NT-2)/(NT-2)
for k in range(NT):
    a,b,c,d=hp(k,ro(k),yy(k)),hp(k+1,ro(k+1),yy(k+1)),hp(k+1,ro(k+1)-RW,yy(k+1)),hp(k,ro(k)-RW,yy(k)); s0,s1=k*128,k*128+128
    tri2(a,b,c,d,'PATH',[(0,s0),(0,s1),(64,s1),(64,s0)],facing=(0,1,0))
    def cl(kk,r,y,yt): return (kk*44,(yt-y)*7)
    # parete interna: fino al giro successivo o alla cima
    def up(kk,last): 
        if kk+NS<=NT and not last: return hp(kk+NS,ro(kk+NS),yy(kk+NS))
        return hp(kk,R1-RW,YT)
    last=k+NS>=NT; e,f=up(k,last),up(k+1,last); q=[d,c,f,e]; uv=[(kk*44,(max(e[1],f[1])-p[1])*7) for kk,p in zip((k,k+1,k+1,k),q)]
    if min(p[1] for p in q)>YT-.01: poly([p for i,p in enumerate(q) if math.dist(p,q[i-1])>.05],'GRASS',facing=(0,1,0))
    else: tri2(d,c,f,e,'CLIFF',uv,facing=((HX-d[0])*-1,.2,(HZ-d[2])*-1))
    if k<NS:   # parete esterna verso il prato
        g,h=hp(k,ro(k)+CL,YF),hp(k+1,ro(k+1)+CL,YF); m=max(a[1],b[1]); 
        if k==0: poly([a,b,h],'CLIFF',[(0,0),(44,0),(44,(b[1]-YF)*7)],facing=(a[0]-HX,.2,a[2]-HZ))
        else: tri2(a,b,h,g,'CLIFF',[(k*44,(a[1]*0)),(k*44+44,0),(k*44+44,(b[1]-YF)*7),(k*44,(a[1]-YF)*7)],facing=(a[0]-HX,.2,a[2]-HZ))
a=t0-(NT)*2*math.pi/NS; poly([hp(NT,R1,YT),hp(NT,R1-RW,YT),hp(NT,ro(NT-NS)-RW,yy(NT-NS))],'CLIFF',facing=(-math.cos(a),0,math.sin(a)),sc=7)
poly([hp(k,R1-RW,YT) for k in range(NS)],'GRASS',facing=(0,1,0)); 
rect(HX-2,HX+2,HZ-2,HZ+2,YT,'COBBLE',layer=1)
KEYS.append((HX,YT+1.3,HZ)); deco('FLAG',HX+4,YT,HZ+3)
# ============ 5. ISOLA VOLANTE ============
ix,iy,iz=IS; prism(ix,iz,6.5,iy-3,iy,'CLIFF',top='GRASS'); 
r=ring(ix,iz,6.5,8)
for i in range(8): j=(i+1)%8; poly([(r[i][0],iy-3,r[i][1]),(r[j][0],iy-3,r[j][1]),(ix,iy-9,iz)],'ROCK',[(0,0),(50,0),(25,60)],facing=((r[i][0]+r[j][0])/2-ix,-.5,(r[i][1]+r[j][1])/2-iz),col=False,sh=2)
KEYS.append((ix,iy+1.3,iz+3)); deco('TREE',ix-3.5,iy,iz+1.5); deco('BOULDER',ix+3.8,iy,iz+1)
KEYS.append((-20,YC+1.3,-20))     # appare con gli 8 rubini
PADS=[((-72,YM,-9),1),((46,YF,-20),0),((ix-1,iy,iz-3.2),0)]
for (x,y,z),_ in PADS: rect(x-1.3,x+1.3,z-1.3,z+1.3,y,'PAD',layer=4,fit=True)
RUBY=[(-68,YM+3.4,-19),(-51,1.0,12),(2,.8,-28.5),(-34,YC+1,27),(-2.5,YC+1,16),(33,YF+5,FZ0+.7),(HX+19,None,HZ-6),(HX-3,None,HZ-17)]
def floor_at(x,z,top=99):
    b=-9
    for q in POLY:
        if q['col'] and q['n'][1]>.6:
            p=q['p']; e=np.roll(p,-1,0)-p; c=e[:,2]*(x-p[:,0])-e[:,0]*(z-p[:,2])
            if (c>=-1e-6).all() or (c<=1e-6).all():
                y=p[0][1]-(q['n'][0]*(x-p[0][0])+q['n'][2]*(z-p[0][2]))/q['n'][1]
                if b<y<top: b=y
    return b
RUBY=[(x,floor_at(x,z)+1 if y is None else y,z) for x,y,z in RUBY]
for k,x,z in [('TREE',-81,16),('TREE',-66,24),('PINE',-77,24),('TREE',-83,-9),('PINE',-63,-26),('TREE',-78,-27),('BUSH',-74,7),('BUSH',-63,12),('SIGN',-75,3.6),('SIGN',-61.5,-4.6),('ARROW',-70,4),
  ('TREE',-38,26),('PINE',-34,18),('TREE',-41,-13),('PINE',-34,-27),('TREE',-9,-26.5),('BUSH',-36,-6),('SIGN',-34,1),('SIGN',5.5,-15.8),('BUSH',-24,-16.5),('ARROW',-29,-15.8),
  ('SIGN',22,-15.6),('TREE',22,-27.5),('PINE',45,26),('TREE',50,-26),('PINE',84,26),('TREE',84,-26),('PINE',86,2),('BUSH',44,10),('SIGN',44,-14.5),('BOULDER',28,1),('SIGN',30,-9)]: deco(k,x,floor_at(x,z),z)
for a_,r_ in ((60,20.7),(170,19),(-20,17.6),(-150,14)): 
    k=a_; x,z=HX+r_*math.sin(math.radians(a_)),HZ+r_*math.cos(math.radians(a_)); deco('BOULDER' if a_!=170 else 'BUSH',x,floor_at(x,z),z)
SIGNS=[(-75,3.6,"CROCE: MUOVI  L/R: TELECAMERA\nA: SALTA  A IN ARIA: CAPRIOLA\nB: ABBASSATI  B IN ARIA: GIRO"),
 (-61.5,-4.6,"CORRI, POI B E SUBITO A:\nSALTO IN LUNGO.\nIN ACQUA A: BRACCIATA"),
 (-34,1,"CASTELLO: SALI SULLA RAMPA\nINTORNO AL MASTIO. LA CHIAVE\nÈ IN CIMA ALLA TORRE"),
 (5.5,-15.8,"IL PONTE GIRA: ASPETTA\nCHE SI FERMI. SE CADI,\nRISALI DALLE SPIAGGE"),
 (22,-15.6,"IL FORTE: DENTRO C'È IL CANNONE.\nAVVICINATI E PREMI B"),
 (44,-14.5,"LA COLLINA A SPIRALE:\nSEGUI IL SENTIERO\nFINO ALLA BANDIERA"),
 (30,-9,"CANNONE: B PER ENTRARE\nCROCE: MIRA  A: SPARA\nPUNTA ALL'ISOLA VOLANTE")]
# ================= COMPILAZIONE =================
print('poligoni di partenza',len(POLY))
for q in POLY: q['p']=np.round(q['p']*256)/256; q['d']=float(q['n']@q['p'].mean(0))
EPS=.012
def side(q,n,d): s=q['p']@n-d; return s
def split(q,n,d):
    s=q['p']@n-d; p=q['p']; f=[];b=[]
    for i in range(len(p)):
        j=(i+1)%len(p); a,c=s[i],s[j]
        if a>=-EPS: f.append(p[i])
        if a<=EPS: b.append(p[i])
        if (a>EPS and c<-EPS) or (a<-EPS and c>EPS): x=np.round((p[i]+(p[j]-p[i])*a/(a-c))*256)/256; f.append(x); b.append(x)
    r=[]
    for l in(f,b):
        l=[v for i,v in enumerate(l) if np.abs(v-l[i-1]).max()>1e-6]
        r.append(dict(q,p=A(l)) if len(l)>=3 else None)
    return r
random.seed(3); NODES=[]; nsplit=0
def build(L):
    global nsplit
    if not L: return -1
    cand=L if len(L)<=999 else random.sample(L,999); best=None
    AP=np.concatenate([q['p'] for q in L]); cut_=np.cumsum([0]+[len(q['p']) for q in L])[:-1]
    for c in cand:
        s=AP@c['n']-c['d']; mx=np.maximum.reduceat(s,cut_); mn=np.minimum.reduceat(s,cut_); sp=((mx>EPS)&(mn<-EPS)).sum(); f=((mx>EPS)&(mn>=-EPS)).sum(); b=((mn<-EPS)&(mx<=EPS)).sum()
        cost=sp*30+abs(f-b)-(4 if abs(c['n'][1])<.05 and len(L)>60 else 0)
        if best is None or cost<best[0]: best=(cost,c)
    c=best[1]; n,d=c['n'],c['d']; F=[];B=[];on=[[],[]]
    for q in L:
        s=q['p']@n-d; m,M=s.min(),s.max()
        if M<=EPS and m>=-EPS: on[0 if q['n']@n>0 else 1].append(q)
        elif m>=-EPS: F.append(q)
        elif M<=EPS: B.append(q)
        else:
            f,b=split(q,n,d); nsplit+=1
            if f: F.append(f)
            if b: B.append(b)
    if not on[0]: on[0].append(c)
    i=len(NODES); NODES.append(None); f=build(F); b=build(B)
    NODES[i]=dict(n=n,d=d,f=f,b=b,on=[sorted(o,key=lambda q:-q['layer']) for o in on]); return i
import sys; sys.setrecursionlimit(9999)
build(POLY); allp=[q for N in NODES for o in N['on'] for q in o]
def dep(i): return 0 if i<0 else 1+max(dep(NODES[i]['f']),dep(NODES[i]['b']))
print('profondita',dep(0),'nodi',len(NODES),'poligoni',len(allp),'tagli',nsplit)
# giunzioni a T
# prima salda i vertici quasi coincidenti
from scipy.spatial import cKDTree
V=np.unique(np.concatenate([q['p'] for q in allp]),axis=0); par=list(range(len(V)))
def rad(i):
    while par[i]!=i: i=par[i]
    return i
for a,b in sorted(cKDTree(V).query_pairs(.022)): par[rad(b)]=rad(a)
key_={tuple(v):V[rad(i)] for i,v in enumerate(V)}; print('vertici saldati',sum(rad(i)!=i for i in range(len(V))))
def weld(q):
    p=[key_[tuple(v)] for v in q['p']]; p=[v for i,v in enumerate(p) if np.abs(v-p[i-1]).max()>1e-6]; return p
for N in NODES:
    for o in N['on']:
        for q in list(o):
            p=weld(q)
            if len(p)<3: o.remove(q)
            else: q['p']=A(p)
allp=[q for N in NODES for o in N['on'] for q in o]
V=np.unique(np.concatenate([q['p'] for q in allp]),axis=0)
ins=0
for q in allp:
    if q['layer']: continue
    out=[]; p=q['p']
    for i in range(len(p)):
        a,b=p[i],p[(i+1)%len(p)]; d=b-a; L=np.linalg.norm(d); out.append(a)
        if L<1e-6: continue
        t=(V-a)@d/L; o=np.linalg.norm(V-a-np.outer(t,d/L),axis=1); h=np.where((t>.015)&(t<L-.015)&(o<.022))[0]
        for k in h[np.argsort(t[h])]: out.append(V[k]); ins+=1
    q['p']=A(out)
def halves(q):
    p=q['p']; n=len(p)
    if n<=22: return [q]
    best=None
    for i in range(n):
        for j in range(i+n//3,min(n,i+2*n//3+1)):
            a=p[i:j+1]; b=np.r_[p[j:],p[:i+1]]; ar=lambda v:np.linalg.norm(sum(np.cross(v[k]-v[0],v[k+1]-v[0]) for k in range(1,len(v)-1)))
            m=min(ar(a),ar(b)); 
            if best is None or m>best[0]: best=(m,a,b)
    return halves(dict(q,p=best[1]))+halves(dict(q,p=best[2]))
for N in NODES:
    for k,o in enumerate(N['on']): N['on'][k]=[h for q in o for h in halves(q)]
print('vertici inseriti',ins,'max',max(len(q['p']) for N in NODES for o in N['on'] for q in o))
vid={}; verts=[]
def vi(v):
    k=tuple(int(round(x*256)) for x in v)
    if k not in vid: vid[k]=len(verts); verts.append(k); assert max(map(abs,k))<32768
    return vid[k]
TI={}; tis=[]
def ti(q):
    f=lambda W:(tuple(int(round(x/16*4096)) for x in W[:3]))
    u,v=f(q['U']),f(q['V']); k=(u,v,int(round((q['U'][3]%64)*1024)),int(round((q['V'][3]%64)*1024)))
    # costante calcolata coi coefficienti arrotondati, ancorata a un vertice del poligono
    p0=q['p'][0]; c=[int(round(((W[:3]@p0+W[3])*1024)-(sum(a*b for a,b in zip(w,p0*256))/64)))&0xffff for W,w in((q['U'],u),(q['V'],v))]; k=(u,v,c[0],c[1])
    if k not in TI: TI[k]=len(tis); tis.append(k)
    return TI[k]
polys=[]; index=[]; nd=[]
def bound(i):
    if i<0: return []
    N=NODES[i]; P=[q['p'] for o in N['on'] for q in o]+bound(N['f'])+bound(N['b']); a=np.concatenate(P); lo,hi=a.min(0),a.max(0); c=np.round((lo+hi)/2*256)/256; N['c']=c; N['r']=np.linalg.norm(a-c,axis=1).max(); return [np.unique(a,axis=0)]
bound(0)
for N in NODES:
    f=len(polys)
    for o in N['on']:
        for q in o:
            ix_=[vi(v) for v in q['p']]; polys.append((ti(q),q['tex']*12+q['sh']*4,len(index),len(ix_),q['anim'])); index+=ix_
    n=N['n']; nd.append((*[int(round(x*16384)) for x in n],*[int(round(x*256)) for x in N['c']],int(math.ceil(N['r']*256))+2,N['f'],N['b'],f,len(N['on'][0]),len(N['on'][1]),int(round(N['d']*256*16384))))
print('vertici',len(verts),'indici',len(index),'texinfo',len(tis))
# collisioni: poligoni originali
CQ=[q for q in POLY if q['col']]; cv=[]; cp=[]; GX,GZ,GW,GH,GS=-92,-36,46,18,4
cells=[[[],[]] for _ in range(GW*GH)]
for i,q in enumerate(CQ):
    p=q['p']; n=q['n']; kind=0 if n[1]>.68 else 2 if n[1]<-.4 else 1; cp.append((*[int(round(x*16384)) for x in n],kind,int(round(q['d']*256*16384)),len(cv),len(p),int(math.floor(p[:,1].min()*256)),int(math.ceil(p[:,1].max()*256)),q['tex'])); cv+=[tuple(int(round(x*256)) for x in v) for v in p]
    m=0 if kind==0 else .6; lo=p.min(0)-m; hi=p.max(0)+m; P2=p[:,[0,2]]
    for gz in range(max(0,int((lo[2]-GZ)//GS)),min(GH-1,int((hi[2]-GZ)//GS))+1):
        for gx in range(max(0,int((lo[0]-GX)//GS)),min(GW-1,int((hi[0]-GX)//GS))+1):
            # separazione cella/poligono in pianta
            C=A([(GX+gx*GS+a*(GS+2*m)-m,GZ+gz*GS+b*(GS+2*m)-m) for a,b in((0,0),(1,0),(1,1),(0,1))]); ok=True
            for j in range(len(P2)):
                e=P2[(j+1)%len(P2)]-P2[j]; 
                if np.hypot(*e)<1e-6: continue
                w=A([-e[1],e[0]]); a=P2@w; b=C@w
                if a.max()<b.min() or b.max()<a.min(): ok=False; break
            if ok: cells[gz*GW+gx][0 if kind==0 else 1].append(i)
cl=[]; cs=[]
for c in cells: cs.append((len(cl),len(c[0]),len(c[1]))); cl+=c[0]+c[1]
print('collisioni',len(CQ),'max per cella',max(len(c[0])+len(c[1]) for c in cells))
H=['/* generato da tools/level.py */','#ifndef LEVEL_H','#define LEVEL_H','#include "types.h"',
'typedef struct { s16 n[3],c[3]; u16 r; s16 f,b; u16 poly; u8 nf,nb; u16 pad; s32 d; } Node;','typedef struct { u16 ti,tex,first; u8 n,anim; } Poly;','typedef struct { s16 u[3],v[3]; u16 u0,v0; } Texinfo;',
'typedef struct { s16 n[3]; u16 kind; s32 d; u16 first; u8 nv,tex; s16 y0,y1; } CPoly;','typedef struct { u16 first; u8 nf,nw; } Cell;','typedef struct { s16 x,y,z; u8 kind,spr; } Deco;','typedef struct { s16 x,z; const char*t; } Sign;','typedef struct { s16 x,y,z,to; } Pad;',
f'#define NNODE {len(nd)}',f'#define NVERT {len(verts)}',f'#define NTI {len(tis)}',f'#define NDECO {len(DECO)}',f'#define NRUBY {len(RUBY)}',f'#define NKEY {len(KEYS)}',f'#define NSIGN {len(SIGNS)}',f'#define NPAD {len(PADS)}',
f'#define GX0 U({GX})',f'#define GZ0 U({GZ})',f'#define GW {GW}',f'#define GH {GH}',
f'#define CANX {int(CN[0]*256)}',f'#define CANY {int(CN[1]*256)}',f'#define CANZ {int(CN[2]*256)}',f'#define CANYAW {int(round(yaw/2/math.pi*1024))&1023}','#define BRX U(11.8)','#define BRZ U(-19)','#define BRY U(4.2)','#define BRL U(3.6)','#define BRW U(1.9)',
'extern const Node node[]; extern const Poly poly[]; extern const u16 pidx[]; extern const s16 vert[][3]; extern const Texinfo texinfo[];','extern const CPoly cpoly[]; extern const s16 cvert[][3]; extern const Cell cell[]; extern const u16 clist[];',
'extern const Deco deco[]; extern const s16 ruby[][3],gkey[][3]; extern const Sign sign_[]; extern const Pad pad_[];','#endif']
open('src/level.h','w').write('\n'.join(H)+'\n')
j=lambda L:',\n'.join('{'+','.join(map(str,x))+'}' for x in L)
KN={k:i for i,k in enumerate('TREE PINE BUSH SIGN ARROW BOULDER FLAG'.split())}
C=['/* generato da tools/level.py */','#include "level.h"',
'const Node node[]={'+',\n'.join('{{%d,%d,%d},{%d,%d,%d},%d,%d,%d,%d,%d,%d,0,%d}'%n for n in nd)+'};','const Poly poly[]={'+j(polys)+'};','const u16 pidx[]={'+','.join(map(str,index))+'};','const s16 vert[][3]={'+j(verts)+'};',
'const Texinfo texinfo[]={'+',\n'.join('{{%d,%d,%d},{%d,%d,%d},%d,%d}'%(*u,*v,a,b) for u,v,a,b in tis)+'};','const CPoly cpoly[]={'+',\n'.join('{{%d,%d,%d},%d,%d,%d,%d,%d,%d,%d}'%(a,b,c,k,d,f,n,t,y0,y1) for a,b,c,k,d,f,n,y0,y1,t in cp)+'};','const s16 cvert[][3]={'+j(cv)+'};',
'const Cell cell[]={'+j(cs)+'};','const u16 clist[]={'+','.join(map(str,cl))+'};']
q8=lambda v:int(round(v*256))
C+=['const Deco deco[]={'+j([(q8(x),q8(y),q8(z),KN[k],0) for k,x,y,z in DECO])+'};','const s16 ruby[][3]={'+j([map(q8,r) for r in RUBY])+'};','const s16 gkey[][3]={'+j([map(q8,r) for r in KEYS])+'};']
CHM={'À':96,'È':97,'É':98,'Ì':99,'Ò':100,'Ù':101}
enc=lambda s:''.join('\\%03o'%CHM[c] if c in CHM else {'\n':'\\n','"':'\\"'}.get(c,c) for c in s)
C+=['const Sign sign_[]={'+',\n'.join('{%d,%d,"%s"}'%(q8(x),q8(z),enc(t)) for x,z,t in SIGNS)+'};','const Pad pad_[]={'+j([(q8(p[0]),q8(p[1]),q8(p[2]),t) for p,t in PADS])+'};']
open('src/level.c','w').write('\n'.join(C)+'\n')
