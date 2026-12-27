"""schermata d'apertura: il logo diviso in contorno rosso (in ordine di disegno), "GBA" e "REVIVE PROJECT" """
import numpy as np
from PIL import Image

def make():
    im=Image.open('assets_in/revive.png').convert('RGB')
    k=224/856
    small=im.crop((0,0,1024,1024)).resize((round(1024*k),round(1024*k)),Image.LANCZOS)
    scr=Image.new('RGB',(240,160)); scr.paste(small,(120-round(512*k),80-round(512*k)))
    a=np.array(scr).astype(float); r,g,b=a[...,0],a[...,1],a[...,2]
    red=(r>36)&(r-g>28)
    white=~red&(g>30)
    yy,xx=np.mgrid[0:160,0:240]
    # lunghezza percorsa lungo la pista: parte dal centro in alto e gira in senso orario
    R=191*k; A=224*k; x=xx+.5-120; y=yy+.5-80
    P=4*A+2*np.pi*R
    ang=np.arctan2(y,np.abs(x)-A)                              # -pi/2 in alto, +pi/2 in basso
    half=np.where(np.abs(x)<=A, np.where(y<0,np.abs(x),2*A+np.pi*R-np.abs(x)), A+(ang+np.pi/2)*R)
    s=np.where(x>=0,half,P-half)/P
    out={}
    idx=np.nonzero(red.ravel())[0]; idx=idx[np.argsort(s.ravel()[idx],kind='stable')]
    out['RPOS']=idx; out['RCOL']=np.clip((r.ravel()[idx]/228*15).round(),1,15).astype(int)
    lv=np.clip(((r+g+b)/3/255*15).round(),0,15).astype(int)
    big=yy<80+round((592-512)*k)
    for name,m,base in (('GPOS',white&big,16),('VPOS',white&~big,32)):
        i=np.nonzero((m&(lv>0)).ravel())[0]; out[name]=i; out[name[0]+'COL']=base+lv.ravel()[i]
    return out
