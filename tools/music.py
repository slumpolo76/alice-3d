"""assets_in/Victory_Lap_At_Dawn.mp3 -> data/MUSIC.bin: 8 bit mono, 18157 Hz (304 campioni esatti per fotogramma). Richiede ffmpeg."""
import os, subprocess
import numpy as np
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); RATE=16777216/924; N=304
r=subprocess.run(['ffmpeg','-v','error','-i','assets_in/Victory_Lap_At_Dawn.mp3','-vn','-ac','1','-af',f'highpass=f=45,treble=g=2:f=5000,aresample={round(RATE)}:filter_size=64','-f','f32le','-'],capture_output=True,check=True).stdout
a=np.frombuffer(r,'<f4').astype(float); on=np.nonzero(abs(a)>.004)[0]; print('durata %.2f s, silenzio in testa %.2f e in coda %.2f'%(len(a)/RATE,on[0]/RATE,(len(a)-on[-1])/RATE)); a=a[on[0]:on[-1]+1]
s=int(RATE); print('volume ultimi 12 s:',' '.join('%.3f'%a[len(a)-(k+1)*s:len(a)-k*s].std() for k in range(11,-1,-1)),'| primi 4 s:',' '.join('%.3f'%a[k*s:(k+1)*s].std() for k in range(4)))
a=a/a.std()*.2; a=np.tanh(a*1.15)/1.15*.86          # volume, con limitatore morbido
a[-200:]*=np.linspace(1,0,200); a[:100]*=np.linspace(0,1,100)
n=len(a)//N*N; a=a[:n]; g=np.random.default_rng(1); d=g.random(n)-g.random(n)      # dither triangolare
q=np.clip(np.round(a*127+d*.5),-127,127).astype('i1'); np.concatenate([q,q[:N*8]]).tofile('data/MUSIC.bin')   # coda uguale all'inizio: se la ripartenza ritarda non si sente
open('data/music.s','w').write('    .section .rodata.MUSIC,"a"\n    .balign 4\n    .global MUSIC\nMUSIC:\n    .incbin "data/MUSIC.bin"\n')
open('src/music.h','w').write(f'/* generato da tools/music.py */\nextern const signed char MUSIC[];\n#define MUSIC_FRAMES {n//N}\n'); print('musica: %.1f s, %d KB'%(n/RATE,n//1024))
