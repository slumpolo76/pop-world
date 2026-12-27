# Monta il finale: fotogrammi di tools/finale.c, dissolvenze, THE END, colori del GBA (15 bit, 255 per fotogramma). Produce mp4, gif e un foglio di scene.
import os,sys,subprocess,math
import numpy as np
from PIL import Image,ImageDraw,ImageFont
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); SRC,OUT='build/fin/all','build/fin'
N=661; LOOP=622; FLY,ROOM,BED=352,472,552; END=BED+44; FPS=15
L=lambda f:Image.open(f'{SRC}/{f:04}.ppm').convert('RGB')
F=ImageFont.truetype('assets_in/fredoka.ttf',34*4)
def back(t): t=max(0,min(1,t))-1; return 1+2.6*t**3+1.6*t*t
def glyph(c):
    w=int(F.getlength(c)); g=Image.new('RGBA',(w+40,220)); d=ImageDraw.Draw(g); d.text((20,14),c,font=F,fill=(24,26,64),stroke_width=14,stroke_fill=(24,26,64)); m=Image.new('L',g.size); ImageDraw.Draw(m).text((20,14),c,font=F,fill=255)
    y=np.clip((np.arange(220)-50)/110,0,1)[:,None,None]; a=np.broadcast_to(np.array((255,240,150))*(1-y)+np.array((255,160,50))*y,(220,g.width,3)).astype('u1'); g.paste(Image.fromarray(a),(0,0),m); return g,w
def title(im,f):
    s='THE END'; W=sum(F.getlength(c) for c in s)/4; x=122-W/2
    for i,c in enumerate(s):
        w=F.getlength(c)/4; k=back((f-END-i*2)/9)
        if c!=' ' and k>.05:
            g,_=glyph(c); q=g.resize((max(1,round(g.width/4*k)),max(1,round(55*k))),Image.LANCZOS); im.paste(q,(round(x+w/2-q.width/2),round(31+1.5*math.sin(f*.16+i)-q.height/2)),q)
        x+=w
def gba(im):
    a=np.array(im).astype(int); a=(a*31+127)//255; return Image.fromarray((a*255//31).astype('u1')).quantize(255,Image.MEDIANCUT,dither=0)
if not os.path.exists(f'{SRC}/{N-1:04}.ppm'):          # fotogrammi mancanti: li calcola tutti (circa 6 minuti)
    os.makedirs(SRC,exist_ok=True); subprocess.run('clang -O3 -march=native -ffast-math -o build/finale tools/finale.c -lm && seq 0 6 %d | SS=3 xargs -P4 -I{} sh -c \'e=$(({}+6)); [ $e -gt %d ] && e=%d; build/finale {} $e 1 %s\''%(N-1,N,N,SRC),shell=True,check=True)
fr=[]
for f in range(N):
    im=L(f)
    for c in(FLY,ROOM,BED):                    # dissolvenze incrociate di 6 fotogrammi
        if c-6<=f<c: im=Image.blend(im,L(c),(f-c+6)/7)
    if f>=END: title(im,f)
    if f<6: im=Image.blend(Image.new('RGB',im.size),im,(f+1)/7)
    fr.append(gba(im))
def rom():
    "data/FINALE.bin: tabella delle posizioni, poi per ogni fotogramma 256 colori e i 38400 pixel compressi in LZ4 (blocco semplice)"
    import lz4.block as z
    o=[];pos=4*(N+1);tab=[]
    for q in fr:
        a=np.array(q).astype('u1')+1; p=np.clip((np.array((q.getpalette()+[0]*768)[:765]).reshape(-1,3)*31+127)//255,0,31)
        w=np.zeros(256,'<u2'); w[1:]=p[:,0]|p[:,1]<<5|p[:,2]<<10; b=w.tobytes()+z.compress(a.tobytes(),mode='high_compression',compression=12,store_size=False); b+=b'\0'*(-len(b)%4); tab.append(pos); pos+=len(b); o.append(b)
    tab.append(pos); open('data/FINALE.bin','wb').write(np.array(tab,'<u4').tobytes()+b''.join(o)); print('FINALE',pos/1e6,'MB')
    open('src/finale.h','w').write(f'#pragma once\n#define FN_N {N}\n#define FN_LOOP {LOOP}\n#define FN_END {END}\n#define FN_SHOT 10\n#define FN_POP 16\n#define FN_MUSIC 150\n')
if __name__=='__main__':
    rom()
    if '--video' not in sys.argv: sys.exit()
    p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','240x160','-r',str(FPS),'-i','-','-vf','scale=960:640:flags=neighbor,tpad=stop_mode=clone:stop_duration=2','-c:v','libx264','-crf','17','-pix_fmt','yuv420p','-movflags','+faststart',f'{OUT}/finale.mp4'],stdin=subprocess.PIPE)
    for q in fr: p.stdin.write(q.convert('RGB').tobytes())
    p.stdin.close(); p.wait()
    k=[10,17,60,96,135,178,212,243,276,302,328,345,372,398,430,462,488,506,535,580,628]; o=Image.new('RGB',(3*484,7*324))
    for i,f in enumerate(k): o.paste(fr[f].convert('RGB').resize((480,320),0),(i%3*484,i//3*324))
    o.save(f'{OUT}/scene.png')
    a=[]
    for i in range(0,N,2): a.append(fr[i].convert('RGB').resize((480,320),0).quantize(128,dither=0))
    a[0].save(f'{OUT}/finale.gif',save_all=True,append_images=a[1:],duration=[130]*(len(a)-1)+[2500],loop=0)
