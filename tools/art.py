# Rigenera la grafica (data/) dalle tre tavole in assets_in/.
import os,sys,colorsys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as N
from scipy.cluster.vq import kmeans2
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
os.makedirs('data',exist_ok=True); os.makedirs('build',exist_ok=True)
CH=np.array(Image.open('assets_in/personaggio.png').convert('RGBA')).astype(float)
OB=np.array(Image.open('assets_in/oggetti.png').convert('RGB')).astype(float)
SF=Image.open('assets_in/sfondi.png').convert('RGB')

def shrink(rgba,w,h):
    "riduzione a media pesata sull'alfa; restituisce rgb e maschera piena"
    a=rgba[...,3:]/255.; p=np.concatenate([rgba[...,:3]*a,a*255],2)
    ch=[np.array(Image.fromarray(p[...,i].astype('f4')).resize((w,h),Image.BOX)) for i in range(4)]
    al=ch[3]/255.; rgb=np.stack(ch[:3],2)/np.maximum(al,1e-3)[...,None]
    return np.clip(rgb,0,255),al>.5
def sprite(box,w,h,W,H,ax='c',ay='c',outline=False,rot=0,round_=False):
    "ritaglia dalla tavola oggetti, toglie lo sfondo, riduce a w x h dentro W x H"
    x0,y0,x1,y1=box; c=OB[y0:y1,x0:x1]
    if round_:
        yy,xx=np.mgrid[0:y1-y0,0:x1-x0]; m=((xx+.5)/(x1-x0)-.5)**2+((yy+.5)/(y1-y0)-.5)**2<=.25
    else:
        bg=(c.max(2)<84)&(c[...,2]>=c[...,0]-4); L,_=N.label(np.pad(bg,1,constant_values=True)); m=(L!=L[0,0])[1:-1,1:-1]
    r=np.dstack([c,m*255.])
    if rot: r=np.rot90(r,rot).copy()
    rgb,al=shrink(r,w,h); R=np.zeros((H,W,3)); A=np.zeros((H,W),bool)
    ox={'c':(W-w)//2,'l':0}[ax]; oy={'c':(H-h)//2,'b':H-h,'t':0}[ay]
    R[oy:oy+h,ox:ox+w]=rgb; A[oy:oy+h,ox:ox+w]=al
    if outline:
        o=N.binary_dilation(A)&~A; R[o]=(16,16,24); A|=o
    return R,A
def quant(imgs,n):
    "palette comune di n colori (indice 0 trasparente)"
    px=np.concatenate([i[a] for i,a in imgs]); np.random.seed(1)
    u=np.unique((px/8).astype(int),axis=0)
    if len(u)<=n: C=u*8.+4
    else:
        s=px[np.random.permutation(len(px))[:20000]]; C,_=kmeans2(s,n,iter=25,minit='++',seed=3)
    C=np.clip(C,0,255); out=[]
    for i,a in imgs:
        d=((i[:,:,None]-C[None,None])**2).sum(3) if i.size<200000 else np.stack([((r[:,None]-C[None])**2).sum(2) for r in i])
        out.append(np.where(a,d.argmin(2)+1,0).astype('u1'))
    return C,out
def rgb15(C): c=np.clip(np.round(np.asarray(C)/255*31),0,31).astype(int); return c[:,0]|c[:,1]<<5|c[:,2]<<10
def t4(ix):
    o=b''
    for y in range(0,ix.shape[0],8):
        for x in range(0,ix.shape[1],8):
            t=ix[y:y+8,x:x+8]; o+=(t[:,::2]|t[:,1::2]<<4).astype('u1').tobytes()
    return o
objpal=np.zeros(256,'<u2'); bgpal=np.zeros(80,'<u2')
def setp(p,b,C): v=rgb15(C); p[b*16+1:b*16+1+len(v)]=v

GLY={}
for l in open('tools/font.txt'):
    if len(l)>8: k,*r=l.rstrip('\n').split(' '); GLY[k]=[int(x,16) for x in r]
# ---------- personaggio
F=[(0,2),(0,3),(0,0),(1,1),(1,2),(1,4),(1,5),(2,1),(2,3),(2,4),(2,5),(0,1),(3,2),(3,3),(3,4),(3,5),(3,6),(3,7),
   (4,0),(4,1),(4,2),(4,4),(4,5),(4,6),(4,7),(5,0),(5,1),(5,2),(5,3),(5,4),(5,5),(5,6)]
def cell(r,c):
    k=np.zeros((192,192,4)); s=CH[r*144:r*144+144,c*144:c*144+144].copy()
    LAB={0:1,1:2,2:2,3:1,4:1,5:2}
    if c<LAB[r] or (r in(3,4,5) and c==4): s[:25,:]=0
    g=np.abs(s[...,0]-s[...,2])<30
    for yy in(0,143):
        for xx in(0,143):
            m=np.zeros((144,144),bool); m[max(0,yy-3):yy+4,max(0,xx-13):xx+14]=1; m[max(0,yy-13):yy+14,max(0,xx-3):xx+4]=1; s[m&g]=0
    R,G,B=s[...,0],s[...,1],s[...,2]
    if r==3 and c in(2,3):              # il rampino lo disegna il gioco: qui resta solo il fucile
        yy,xx=np.mgrid[0:144,0:144]
        s[(xx-yy>(70 if c==2 else 62))&(xx>80)]=0
    if r==3 and c>=4:                   # via la scala: la disegna la mappa
        yy,xx=np.mgrid[0:144,0:144]
        brown=(R-B>25)&(R<190)&(G<135)&(R-G<85)&(G-B>5)
        dark=(s[...,:3].max(2)<75)
        side=(xx<59)|(xx>89); feet=(yy>127)
        body=(xx>55)&(xx<93)&(yy>38)&(yy<128)
        kill=(brown|dark)&(side|~body)
        s[kill|feet]=0
        L,n=N.label(s[...,3]>60)
        if n: z=np.bincount(L.ravel()); z[0]=0; s[z[L]<60]=0
    k[24:168,24:168]=s; return k
frames=[]
for r,c in F:
    k=cell(r,c); a=k[...,3]>128; ys,xs=np.where(a); R,G,B=k[...,0],k[...,1],k[...,2]
    blue=a&(B>R+30)&(B>90)&(np.mgrid[0:192,0:192][0]>90)
    cx=np.where(blue)[1].mean() if (r,c) not in((4,7),(4,6),(5,5),(5,6)) and blue.sum()>50 else (xs.min()+xs.max())/2
    bot=ys.max()+1 if (r,c) not in((5,0),(4,4),(4,5),(4,6)) else 24+138
    big=np.zeros((192,192,4)); dx=int(round(96-cx)); dy=192-bot
    sh=np.roll(np.roll(k,dx,1),dy,0); frames.append(shrink(sh,64,64))
C,ix=quant(frames,15); setp(objpal,0,C); open('data/ALICE.bin','wb').write(b''.join(t4(i) for i in ix))
def show(ix,C,cols,path,z=3):
    pal=np.vstack([[255,0,255],C]); h,w=ix[0].shape; rows=(len(ix)+cols-1)//cols; o=np.zeros((rows*h,cols*w,3),'u1')
    for n,i in enumerate(ix): o[n//cols*h:n//cols*h+h,n%cols*w:n%cols*w+w]=pal[i]
    Image.fromarray(o).resize((cols*w*z,rows*h*z),0).save(path)
show(ix,C,8,'build/v_alice.png')

# ---------- sprite degli oggetti: un unico blocco di tile con nomi
OBJ=b''; H=[]; allv=[]
def add(name,ix):
    global OBJ
    H.append(f'#define T_{name} {160+len(OBJ)//32}'); OBJ+=t4(ix)
def group(bank,items,n=15):
    C,ix=quant([i for _,i in items],n); setp(objpal,bank,C)
    for (nm,_),i in zip(items,ix):
        add(nm,i); z=np.zeros((64,64),'u1'); z[:i.shape[0],:i.shape[1]]=i[:64,:64]; allv.append((z,C))
def hue(img,h,s=1.):
    r,a=img; o=r.copy()
    for y,x in zip(*np.where(a)):
        q=colorsys.rgb_to_hsv(*(r[y,x]/255)); o[y,x]=np.array(colorsys.hsv_to_rgb(h,min(1,q[1]*s),min(1,q[2]*1.15)))*255
    return o,a
X=[[(139,145,211,218),(140,238,193,293),(139,311,181,354),(142,373,172,403),(147,426,167,446)],
   [(223,145,296,218),(223,238,278,293),(222,311,266,354),(226,373,257,403),(231,426,251,446)],
   [(308,145,380,218),(307,238,362,293),(307,311,350,354),(312,373,341,403),(317,426,336,446)],
   [(392,145,466,218),(391,238,447,293),(391,311,435,354),(396,373,426,403),(400,426,421,446)],
   [(477,145,551,218),(475,238,532,293),(476,311,519,354),(481,373,511,403),(485,426,505,446)]]
SZ=[(48,64),(32,32),(24,32),(16,16),(8,8)]
ring=[sprite(b,30,30,32,32) for b in((139,472,183,516),(197,472,241,516),(257,472,300,516))]
ring+=[hue(ring[0],.14),hue(ring[0],.07)]
for c in range(5):
    group(1+c,[(f'B{c}_{s}',sprite(X[c][s],SZ[s][0],SZ[s][0],SZ[s][1],SZ[s][1],round_=True)) for s in range(5)]+[(f'RING{c}',ring[c])])
group(6,[('TIP',sprite((779,168,854,202),24,11,32,16,rot=0)[0:2])],15) if 0 else None
def up(box,w,h,W,HH,ay='t'): return sprite(box,w,h,W,HH,ay=ay,outline=False,rot=1)
def thick(i):
    r,a=i; o=N.binary_dilation(a)&~a; r=r.copy(); r[o]=(16,16,24); return r,a|o
def chain(box,w,h,flip=False):
    x0,y0,x1,y1=box; c=OB[y0:y1,x0:x1]; m=c.max(2)>88; rgb,a=shrink(np.dstack([c,m*255.]),w,h)
    R=np.zeros((h,8,3)); A=np.zeros((h,8),bool); o=(8-w)//2; R[:,o:o+w]=rgb; A[:,o:o+w]=a
    e=N.binary_dilation(np.pad(A,((h,h),(0,0)),mode='wrap'))[h:2*h]&~A; R[e]=(16,16,24); return R,A|e
def ropev(box):
    x0,y0,x1,y1=box; c=np.rot90(OB[y0:y1,x0:x1],1); rgb,a=shrink(np.dstack([c,np.full(c.shape[:2],255.)]),4,16)
    R=np.zeros((16,8,3)); A=np.zeros((16,8),bool); R[:,2:6]=rgb; A[:,2:6]=1; R[:,1]=R[:,6]=(30,20,16); A[:,1]=A[:,6]=1; return R,A
group(6,[('TIP',thick(up((780,169,853,201),14,28,16,32))),('TIP2',thick(up((663,260,749,290),14,30,16,32))),
         ('CHAIN',chain((986,160,1000,197),6,16)),('ROPE',ropev((880,265,926,281)))])
pw=[('STOP',(54,583,97,630)),('SHLD',(141,583,185,630)),('DBL',(230,581,281,630)),('VULC',(329,581,380,630)),('DYNA',(421,579,479,630)),]
group(7,[('IT_'+n,sprite(b,16,16,16,16)) for n,b in pw]+[('IT_STICK',thick(sprite((736,364,768,410),14,12,16,16,rot=1)))])
fr=[(585,585,622,627),(632,586,672,627),(681,586,720,627),(728,585,770,628),(779,584,820,628)]
group(8,[(f'IT_FR{i}',sprite(b,15,16,16,16)) for i,b in enumerate(fr)])
gm=[(848,590,889,625),(897,590,940,625),(951,587,982,626),(992,590,1035,625),(1064,583,1111,628)]
group(9,[(f'IT_GM{i}',sprite(b,14 if i==2 else 16,15,16,16)) for i,b in enumerate(gm)])
def raw(box,w,h,W,HH,rot=0):
    x0,y0,x1,y1=box; c=OB[y0:y1,x0:x1]; r=np.dstack([c,(c.max(2)>95)*255.]); r=np.rot90(r,rot).copy() if rot else r
    a=r[...,3:]/255; rgb,al=shrink(r,w,h); p=np.array(Image.fromarray(r[...,3].astype('f4')).resize((w,h),Image.BOX))
    R=np.zeros((HH,W,3)); A=np.zeros((HH,W),bool); ox=(W-w)//2; oy=(HH-h)//2; R[oy:oy+h,ox:ox+w]=rgb; A[oy:oy+h,ox:ox+w]=p>70; return R,A
group(10,[('BUR0',raw((312,470,358,517),30,30,32,32)),('BUR1',raw((370,470,416,517),32,32,32,32)),('BUR2',raw((425,470,471,517),30,30,32,32)),('BUR3',raw((483,476,516,510),22,22,32,32)),
  ('FLASH',raw((689,163,763,208),16,16,16,16,1)),('BUL',raw((740,475,768,493),8,14,8,16,1))])
bn=[('GETREADY',(964,801,1109,828)),('GAMEOVER',(796,801,945,828)),('CLEAR',(601,801,776,828))]
def ban(b):
    x0,y0,x1,y1=b; c=OB[y0:y1,x0:x1]; m=c.max(2)>110; m=N.binary_fill_holes(m)&(c.max(2)>70); R=np.zeros((32,192,3)); A=np.zeros((32,192),bool)
    w,h=x1-x0,y1-y0; ox=(192-w)//2; R[2:2+h,ox:ox+w]=c; A[2:2+h,ox:ox+w]=m
    e=N.binary_dilation(A,iterations=2)&~A; R[e]=(14,14,34); return R,A|e
C,ix=quant([ban(b) for _,b in bn],15); setp(objpal,11,C); show(ix,C,1,'build/v_ban.png')
open('data/BANNER.bin','wb').write(b''.join(t4(i[:,x:x+64]) for i in ix for x in(0,64,128)))
def deb(box): return sprite(box,8,8,8,8)
def tint(i,m): return np.clip(i[0]*np.array(m),0,255),i[1]
group(12,[('SPRB',sprite((493,734,550,770),24,16,32,16,ay='b')),('SPRY',sprite((492,792,552,827),24,16,32,16,ay='b')),
  ('DEBB',deb((206,808,223,825))),('DEBG',deb((91,808,112,829))),('STICKTIP',sprite((746,366,768,408),14,8,16,8,rot=0) if 0 else thick(sprite((738,366,768,408),14,9,16,16,rot=1,ay='t')))])
# testa per le vite e 1UP: presa dalla nostra protagonista
h=CH[28:86,42:104].copy(); rgb,a=shrink(h,16,15); R=np.zeros((16,16,3)); A=np.zeros((16,16),bool); R[:15]=rgb; A[:15]=a
import extra,world as W; g14,g15=extra.make(shrink,thick,GLY)
group(13,[('HEAD',(R,A)),('ARROW',extra.ARROW)])
group(14,g14); group(15,g15)
n=len(allv); o=Image.new('RGB',(8*66,(n+7)//8*66),(255,0,255))
for i,(z,C) in enumerate(allv): o.paste(Image.fromarray(np.vstack([[60,60,90],C]).astype('u1')[z]),(i%8*66,i//8*66))
o.resize((o.width*2,o.height*2),0).save('build/v_obj.png')
assert 160+len(OBJ)//32<=1024,len(OBJ)
open('data/OBJ.bin','wb').write(OBJ); objpal.tofile('data/OBJPAL.bin')

# ---------- tile della mappa (4bpp) e caratteri; palette di sfondo 11..15
def tile(box,w=16,h=16):
    x0,y0,x1,y1=box; return np.array(Image.fromarray(OB[y0:y1,x0:x1].astype('u1')).resize((w,h),Image.BOX)).astype(float),np.ones((h,w),bool)
def lad():
    c=OB[721:769,282:324]; m=(c[...,0]>70)&(c[...,0]>c[...,2]+15); return shrink(np.dstack([c,m*255.]),16,16)
def spk():
    c=OB[793:828,281:308]; m=c.max(2)>84; rgb,a=shrink(np.dstack([c,m*255.]),16,16); return thick((rgb,a))
TB=[(11,[tile((37,723,83,767)),spk()]),(12,[lad(),tile((149,780,195,825))]),(13,[tile((37,780,84,827)),tile((415,722,462,768)),tile((37,780,84,827),16,8),tile((415,722,462,768),16,8)])]
tb=b'\0'*32; tv=[]
for b,g in TB:
    C,ix=quant(g,15); bgpal[(b-11)*16+1:(b-11)*16+1+len(C)]=rgb15(C)
    for i in ix: tb+=t4(i); tv.append(np.vstack([[60,60,90],C]).astype('u1')[i])
Image.fromarray(np.hstack(tv[:6])).resize((16*6*8,128),0).save('build/v_tile.png')
# ordine: pietra 1, spuntoni 5, scala 9, mattone 13, vetro 17, vetro crepato 21, poi caratteri da 25
FS="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!.-:x'"
fb=b''
def glyph(bits,bg):
    i=np.zeros((8,8),'u1')
    for y in range(7):
        for x in range(5):
            if bits[y]>>(4-x)&1: i[y,x+1]=2 if y<4 else 3
    s=np.zeros((8,8),'u1'); s[1:,1:]=(i>0)[:-1,:-1]; i[(i==0)&(s>0)]=1
    if bg: i[i==0]=4
    return i
for bg in(0,1):
    fb+=t4(np.full((8,8),4 if bg else 0,'u1'))
    for ch in FS: fb+=t4(glyph(GLY[ch],bg))
line=np.full((8,8),4,'u1'); line[0]=5; line[1]=6; fb+=t4(line)
bgpal[48+1:48+7]=rgb15([(12,14,34),(255,250,235),(250,214,120),(24,34,62),(232,176,72),(120,84,40)])   # banco 14
bgpal[64+1:64+7]=rgb15([(12,14,34),(255,226,120),(240,160,60),(24,34,62),(232,176,72),(120,84,40)])    # banco 15
open('data/TILES.bin','wb').write(tb+fb); bgpal.tofile('data/BGPAL.bin')
H+=['#define T_THIN 25','#define T_FONT 29',f'#define T_FONTB {29+1+len(FS)}',f'#define T_LINE {29+2*(1+len(FS))}',f'#define FONTSET "{FS}"']

# ---------- sfondi 240x160 a 175 colori
def pic(n,top,hh):
    x=17+round((n%5)*268.75); y=110+(n//5)*358
    return SF.crop((x,y+top,x+233,y+top+hh)).resize((240,160),Image.LANCZOS)
def save(im,name):
    a=np.array(im).astype(float); C,(i,)=quant([(a,np.ones(a.shape[:2],bool))],175)
    p=np.zeros(176,'<u2'); p[1:1+len(C)]=rgb15(C); p[0]=0
    o=p.tobytes()+b''.join(i[y:y+8,x:x+8].tobytes() for y in range(0,160,8) for x in range(0,240,8)); open(f'data/{name}.bin','wb').write(o)
    Image.fromarray(np.vstack([[0,0,0],C]).astype('u1')[i]).save(f'build/v_{name}.png')
# (numero dello sfondo, riga iniziale, altezza usata)
PL=[Image.open(f'assets_in/sfondi/bg_{i:02}.jpg').convert('RGB').resize((240,160),Image.LANCZOS) for i in range(1,18)]   # i 17 luoghi, bg_id 1..17
for i,p in enumerate(PL): save(p,f'PIC{i}')
import logo,menu,intro,splash
def rgba(i): return np.dstack([i[0],i[1]*255]).astype('u1')
def crop(i): a=rgba(i); y,x=np.where(a[...,3]>0); return a[y.min():y.max()+1,x.min():x.max()+1]
fuji=pic(0,12,178); scr=menu.back(fuji); save(scr,f'PIC{W.P_MENU}')
save(menu.howto(fuji,{'POP':crop(sprite(X[1][3],14,14,16,16,round_=True)),'FOOD':crop(sprite(fr[1],14,14,16,16)),'CASH':crop([i for n,i in g15 if n=='CASH0'][0])[:,6:-6],'1UP':crop((R,A))}),f'PIC{W.P_HOW}'); save(menu.info(fuji),f'PIC{W.P_INFO}'); save(menu.password(fuji),f'PIC{W.P_PASS}')
for i,(bg,t) in enumerate(((6,('NEXT STOP','AFRICA')),(7,('NEXT STOP','EUROPE')),(13,('NEXT STOP','AMERICAS')),(16,('NEXT STOP','OCEANIA')),(16,W.FINAL))): save(menu.card(PL[bg],*t,W.PASS[i],[Image.fromarray(np.dstack([OB[b[1]:b[3],b[0]:b[2]],np.full((b[3]-b[1],b[2]-b[0]),255.)]).astype('u1')) for b in(x[0] for x in X)]),f'PIC{W.P_CARD+i}')
open('data/LETTERS.bin','wb').write(b''.join(t4(menu.letter(c)) for c in W.LETTERS))
open('data/MENU.bin','wb').write(b''.join(t4(menu.item(t)[:,k:k+32]) for t in menu.ITEMS for k in(0,32,64)))
mp=np.zeros(32,'<u2'); mp[1:8]=rgb15([(24,26,64)]+[(255,255,255),(236,242,255),(214,226,255),(190,208,250),(168,190,244),(150,174,236)]); mp[17:24]=rgb15([(110,20,40)]+[(255,250,200),(255,232,130),(255,212,80),(255,186,60),(255,156,50),(250,120,50)]); mp.tofile('data/MENUPAL.bin')
def big(r,c,flip=False):
    "protagonista a meta' della tavola (circa 52 pixel), piedi in basso"
    k=cell(r,c); a=k[...,3]>128; ys,xs=np.where(a); Rr,Bb=k[...,0],k[...,2]; bl=a&(Bb>Rr+30)&(Bb>90)&(np.mgrid[0:192,0:192][0]>90); cx=np.where(bl)[1].mean(); bot=(ys.max()+1) if (r,c)!=(5,0) else 24+138
    k=np.roll(np.roll(k,int(round(96-cx)),1),192-bot,0); rgb,al=shrink(k,96,96); return np.dstack([rgb,al*255]).astype('u1')
GF={'look':(0,3),'aim':(3,3)}|{f'run{i}':c for i,c in enumerate(((1,1),(1,2),(1,4),(1,5)))}|{f'joy{i}':(5,i) for i in range(4)}
GC={k:Image.fromarray(big(*v)) for k,v in GF.items()}
cj,ij=quant([(np.array(GC[f'joy{i}'])[32:,16:80,:3].astype(float),np.array(GC[f'joy{i}'])[32:,16:80,3]>0) for i in range(4)],15)
o=Image.new('RGB',(200,220),(60,70,120)); [o.paste(Image.fromarray(np.vstack([[60,70,120],rgb]).astype('u1')[menu.item(t)]),(2+96*(i%2),2+i//2*18)) for i,t in enumerate(menu.ITEMS) for rgb in[np.array([(24,26,64),(255,255,255),(236,242,255),(214,226,255),(190,208,250),(168,190,244),(150,174,236)])]]; o.resize((800,880),0).save('build/v_items.png')
open('data/BIGGIRL.bin','wb').write(b''.join(t4(i) for i in ij)); bp=np.zeros(16,'<u2'); bp[1:1+len(cj)]=rgb15(cj); bp.tofile('data/BIGPAL.bin')
x0,y0,x1,y1=X[1][0]; yy,xx=np.mgrid[0:y1-y0,0:x1-x0]; bm=((xx+.5)/(x1-x0)-.5)**2+((yy+.5)/(y1-y0)-.5)**2<=.25; ballhi=Image.fromarray(np.dstack([OB[y0:y1,x0:x1],bm*255]).astype('u1'))
fin=scr.copy(); g0=GC['joy0'].crop((16,32,80,96)); fin.paste(g0,(2,95),g0)
if '--anteprima' in sys.argv or not os.path.exists('data/INTRO.bin') or '--intro' in sys.argv:
    FRM=intro.make(ballhi,lambda n:GC[n],scr); open('data/INTRO.bin','wb').write(intro.pack(FRM))
    k=list(range(0,intro.N,3)); o=Image.new('RGB',(8*242,(len(k)+7)//8*162))
    for i,n in enumerate(k): o.paste(FRM[n],(i%8*242,i//8*162))
    o.save('build/v_intro.png')
SP=splash.make()
def cc(n,t,a): return f'const {t} {n}[{len(a)}]={{'+','.join(str(int(v)) for v in a)+'};\n'
open('src/splashdata.c','w').write('#include "types.h"\n'+cc('SPL_N','int',[len(SP[k]) for k in('RPOS','GPOS','VPOS')])+''.join(cc('SPL_'+k,'u16' if k.endswith('POS') else 'u8',v) for k,v in SP.items()))
open('src/intro.h','w').write('#pragma once\n#include "types.h"\nextern const int SPL_N[3]; extern const u16 SPL_RPOS[],SPL_GPOS[],SPL_VPOS[]; extern const u8 SPL_RCOL[],SPL_GCOL[],SPL_VCOL[];\n'+''.join(f'#define IN_{k} {getattr(intro,"T_"+k)}\n' for k in('BALL','RUN','AIM','SHOT','HIT'))+f'#define IN_N {intro.N}\n')
names=['MENU','MENUPAL','BIGGIRL','BIGPAL','INTRO','ALICE','OBJ','OBJPAL','BANNER','TILES','BGPAL','LETTERS']+[f'PIC{i}' for i in range(W.P_CARD+5)]+['MUSIC','MUSICF','FINALE']
open('data/assets.s','w').write('.section .rodata\n'+''.join(f'.align 2\n.global {n}\n{n}: .incbin "data/{n}.bin"\n' for n in names))
open('src/assets.h','w').write('#pragma once\n#include "types.h"\n'+''.join(f'extern const u32 {n}[];\n' for n in names)+f'#define OBJ_SIZE {len(OBJ)}\n#define TILES_SIZE {len(tb+fb)}\n'+'\n'.join(H)+'\n#define PICLIST '+','.join(f'PIC{i}' for i in range(W.P_CARD+5))+f'\n#define PICMENU PIC{W.P_MENU}\n#define LETTERSET "{W.LETTERS}"\n'+''.join(f'#define {k} {getattr(W,k)}\n' for k in('P_MENU','P_HOW','P_INFO','P_PASS','P_CARD')))
print('tile sprite',160+len(OBJ)//32,'tile mappa',len(tb+fb)//32)
