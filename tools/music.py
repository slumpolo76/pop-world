# assets_in/*.mp3 -> data/MUSIC.bin (gioco) e data/MUSICF.bin (finale): 8 bit mono, 15768 Hz (264 campioni esatti per fotogramma). Richiede ffmpeg.
import os,subprocess
import numpy as np
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
def conv(src,dst,loop):
    r=subprocess.run(['ffmpeg','-v','error','-i','assets_in/'+src,'-vn','-ac','1','-ar','15768','-f','f32le','-'],capture_output=True,check=True).stdout
    a=np.frombuffer(r,'<f4').astype(float); on=np.nonzero(abs(a)>.004)[0]; a=a[on[0]:on[-1]+1]      # via il silenzio in testa e in coda
    a=a/a.std()*.2; a=np.tanh(a*1.15)/1.15*.86                                                      # volume, con limitatore morbido
    if not loop: k=min(len(a),7884); a[-k:]*=np.linspace(1,0,k)
    n=len(a)//264*264; a=a[:n]; rng=np.random.default_rng(1); d=rng.random(n)-rng.random(n)         # dither triangolare
    q=np.clip(np.round(a*127+d*.5),-127,127).astype('i1'); q=np.concatenate([q,q[:4224] if loop else np.zeros(4224,'i1')])   # coda uguale all'inizio (la ripartenza non si sente) o silenzio
    q.tofile(f'data/{dst}.bin'); print(src,n/15768,'s'); return n
a=conv('One_More_Life.mp3','MUSIC',1); b=conv('Save_Point_at_Midnight.mp3','MUSICF',0)
open('src/music.h','w').write(f'#pragma once\n#define MUSIC_LEN {a}\n#define MUSICF_LEN {b}\n')
