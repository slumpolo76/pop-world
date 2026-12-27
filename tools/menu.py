# Schermata del menu con il logo, voci del menu, pagine HOW TO PLAY e INFO.
import numpy as np
from PIL import Image,ImageDraw,ImageFont
import logo
FT=lambda s:ImageFont.truetype('assets_in/fredoka.ttf',s)
NAVY=(24,26,64)
def back(pic):
    im=pic.convert('RGB').copy(); a=np.array(im).astype(float); y=np.arange(160)[:,None,None]; k=np.clip((y-96)/22,0,1)*.62; a=a*(1-k)+np.array((30,34,92))*k; im=Image.fromarray(a.astype('u1'))
    f=Image.fromarray(logo.full()); A=np.array(f).astype(float); al=A[...,3:]/255; p=np.concatenate([A[...,:3]*al,A[...,3:]],2); w,h=round(f.width*logo.K),round(f.height*logo.K)
    c=np.stack([np.array(Image.fromarray(p[...,i].astype('f4')).resize((w,h),Image.LANCZOS)) for i in range(4)],2); q=np.clip(c[...,3:],0,255)/255; rgb=np.clip(c[...,:3]/np.maximum(q,.02),0,255)
    s=Image.fromarray(np.dstack([rgb,q*255]).astype('u1')); im.paste(s,(round(logo.OX),logo.OY),s); return im
ITEMS=['START GAME','PASSWORD','HOW TO PLAY','INFO']
def item(t):
    "96x16, indici: 0 trasparente, 1 bordo, 2..7 sfumatura del riempimento"
    f=FT(13); m=Image.new('L',(96,16),0); d=ImageDraw.Draw(m); d.fontmode='1'; w=d.textlength(t,font=f); d.text(((96-w)//2,0),t,font=f,fill=255); a=np.array(m)>0
    e=np.zeros_like(a)
    for dy in(-1,0,1):
        for dx in(-1,0,1): e|=np.roll(np.roll(a,dy,0),dx,1)
    e|=np.roll(e,1,0); ix=np.where(a,2+np.clip((np.arange(16)[:,None]-2)//2,0,5),np.where(e,1,0)); return ix.astype('u1')
def panel(title,pic):
    im=Image.blend(pic.convert('RGB'),Image.new('RGB',(240,160),(26,30,84)),.55); d=ImageDraw.Draw(im); d.rounded_rectangle((7,20,232,152),8,fill=(28,32,82),outline=(250,206,90),width=2)
    f=FT(18); w=d.textlength(title,font=f); d.text((120-w/2,-1),title,font=f,fill=(255,206,80),stroke_width=2,stroke_fill=NAVY); return im,d
def howto(pic,ic):
    im,d=panel('HOW TO PLAY',pic); f=FT(11)
    for i,(k,t) in enumerate((('D-PAD','Run, climb, duck'),('A / B','Shoot the harpoon'),('L / R','Slide'),('START','Pause'))):
        y=26+i*14; d.rounded_rectangle((14,y,62,y+12),4,fill=(250,96,70)); w=d.textlength(k,font=f); d.text((38-w/2,y-1),k,font=f,fill=(255,255,255)); d.text((70,y-1),t,font=f,fill=(255,250,235))
    d.line((16,84,223,84),fill=(90,100,170))
    for i,(k,t) in enumerate((('POP','Same size in a row: x2 x4 x8'),('FOOD','Grab it for full points'),('CASH','Shoot flying bonuses'),('1UP','Extra life at 20000, 100000'))):
        y=88+i*15; s=Image.fromarray(ic[k]); im.paste(s,(16+(20-s.width)//2,y+(14-s.height)//2),s); d.text((42,y),t,font=f,fill=(255,250,235))
    return im
def ctr(d,x,y,t,f,c): d.text((x-d.textlength(t,font=f)/2,y),t,font=f,fill=c)
SLOT=[48+36*i for i in range(5)]          # centro delle cinque caselle: le stesse coordinate sono in src/main.c
def password(pic):
    "maschera per inserire la password: le lettere e le frecce le disegna il gioco"
    im,d=panel('PASSWORD',pic); ctr(d,120,25,'Enter the 5-letter word',FT(12),(255,250,235))
    for x in SLOT: d.rounded_rectangle((x-16,57,x+15,90),6,fill=(16,18,52),outline=(120,132,210),width=2)
    f=FT(11)
    for x,k,t in((14,'D-PAD','Choose letters'),(14,'START','Travel!'),(144,'B','Back')):
        y=119 if k=='D-PAD' else 135; w=48 if x<100 else 18; d.rounded_rectangle((x,y,x+w,y+12),4,fill=(250,96,70)); ctr(d,x+w/2,y-1,k,f,(255,255,255)); d.text((x+w+8,y-1),t,font=f,fill=(255,250,235))
    return im
def card(pic,top,name,word,balls):
    "cartolina tra un continente e l'altro, con la password dentro le bolle"
    im=Image.blend(pic,Image.new('RGB',(240,160),(26,30,84)),.12); sh=Image.blend(im,Image.new('RGB',(240,160),(20,24,70)),.72); m=Image.new('L',(240,160),0); ImageDraw.Draw(m).rounded_rectangle((16,14,223,146),10,fill=255); im.paste(sh,(0,0),m)
    d=ImageDraw.Draw(im); d.rounded_rectangle((16,14,223,146),10,outline=(250,206,90),width=2); ctr(d,120,17,top,FT(13),(190,214,255))
    f=FT(26); d.text((120-d.textlength(name,font=f)/2,28),name,font=f,fill=(255,206,80),stroke_width=2,stroke_fill=NAVY); ctr(d,120,65,'Your password',FT(12),(255,250,235)); f=FT(24)
    for i,(x,c) in enumerate(zip(SLOT,word)):
        b=balls[i]; q=Image.new('L',(b.width,b.height),0); ImageDraw.Draw(q).ellipse((1,1,b.width-2,b.height-2),fill=255); im.paste(b.resize((34,34),Image.LANCZOS).convert('RGB'),(x-17,84),q.resize((34,34),Image.LANCZOS))
        d.text((x-d.textlength(c,font=f)/2,86),c,font=f,fill=(255,255,255),stroke_width=2,stroke_fill=NAVY)
    return im
def letter(c):
    "32x32, stessi indici delle voci del menu"
    f=FT(28); m=Image.new('L',(32,32),0); d=ImageDraw.Draw(m); d.fontmode='1'; b=d.textbbox((0,0),c,font=f); d.text(((32-b[2]-b[0])//2,(32-b[3]-b[1])//2),c,font=f,fill=255); a=np.array(m)>0; e=np.zeros_like(a)
    for dy in(-1,0,1):
        for dx in(-1,0,1): e|=np.roll(np.roll(a,dy,0),dx,1)
    return np.where(a,2+np.clip((np.arange(32)[:,None]-6)//4,0,5),np.where(e,1,0)).astype('u1')
def info(pic):
    im,d=panel('INFO',pic)
    for y,s,t,c in((25,13,'POP! Around the World',(255,206,80)),(41,11,'A homebrew by GBA Revive Project',(255,250,235)),(60,11,'Free game - Not for sale',(130,220,255)),(80,11,'Not affiliated with or endorsed',(255,250,235)),(92,11,'by Nintendo.',(255,250,235)),(110,11,'All trademarks belong to',(200,206,240)),(122,11,'their respective owners.',(200,206,240)),(137,11,'B  Back',(255,206,80))):
        f=FT(s); d.text((120-d.textlength(t,font=f)/2,y),t,font=f,fill=c)
    return im
