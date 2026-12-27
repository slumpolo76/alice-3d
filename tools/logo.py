"""Scritta ALICE 3D del titolo"""
import os, subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
def fnt(sz): return ImageFont.truetype(FB,sz)
FB=next(p for p in ['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf']+[l.split(':')[0] for l in subprocess.run(['fc-list'],capture_output=True,text=True).stdout.splitlines() if 'Bold' in l] if os.path.exists(p))
def logo(s=1):   # s=1 per il gioco, s=4 per la pagina del progetto
    K=4; W,H=200*K,52*K; m=Image.new('L',(W,H)); d=ImageDraw.Draw(m); out=Image.new('RGB',(W,H)); al=Image.new('L',(W,H)); x=8*K
    cols=[(236,66,60),(252,206,64),(70,140,226),(92,196,84),(236,66,60),None,(252,206,64),(70,140,226)]; f=ImageFont.truetype(FB,40*K)
    for i,ch in enumerate('ALICE 3D'):
        if ch==' ': x+=8*K; continue
        g=Image.new('L',(60*K,60*K)); ImageDraw.Draw(g).text((10*K,4*K),ch,255,font=f); g=g.rotate((-5,4)[i%2],Image.BICUBIC); a=np.asarray(g)>128
        ed=nd.binary_dilation(a,iterations=2*K); sh=np.roll(ed,(2*K,1*K),(0,1))|ed; yy=np.linspace(1.18,.78,60*K)[:,None,None]; c=np.zeros((60*K,60*K,3)); c[:]=(50,28,62); c[ed]=(255,252,240); 
        inn=nd.binary_dilation(a,iterations=K//2); c[inn]=(50,28,62); t=np.clip(np.array(cols[i])*yy,0,255)*np.ones((60*K,60*K,1)); c[a]=t[a]; hl=a&~np.roll(a,(K,K),(0,1)); c[hl]=c[hl]*.4+153
        sh=nd.binary_dilation(sh,iterations=K//2); out.paste(Image.fromarray(c.astype('uint8')),(x-10*K,(1+(i%2)*2)*K-4*K),Image.fromarray((sh*255).astype('uint8'))); al.paste(255,(x-10*K,(1+(i%2)*2)*K-4*K),Image.fromarray((sh*255).astype('uint8'))); x+=int(f.getlength(ch)-1.0*K)
    w=(x//K+6)*s; r=np.asarray(out.resize((200*s,52*s),Image.BOX)).astype(float); a=np.asarray(al.resize((200*s,52*s),Image.BOX))/255.; r=np.clip(r/np.maximum(a,.01)[...,None],0,255); return r[:,:w],a[:,:w]>.5
