# Dal logo (assets_in/logo.png): logo intero ritagliato, lettere separate e nastro.
import numpy as np
from PIL import Image
from scipy import ndimage as N
NAVY=(30,30,72)
A=np.array(Image.open('assets_in/logo.png').convert('RGB')).astype(int)
BOX=(174,166,1170,706); K=.195                       # riquadro del logo nella tavola e riduzione a schermo
OX=120-(BOX[2]-BOX[0])*K/2; OY=1                      # angolo del logo sullo schermo 240x160
def scr(x,y): return OX+(x-BOX[0])*K,OY+(y-BOX[1])*K  # tavola -> schermo
def full():
    w=A.min(2)>236; L,_=N.label(w); keep={L[3,3],L[340,342],L[335,898]}|set(L[c] for c in((620,120),(620,1200)))
    bg=np.isin(L,[k for k in keep if k]); bg=N.binary_dilation(bg,iterations=2)&(A.min(2)>150)|bg
    x0,y0,x1,y1=BOX; return np.dstack([A,np.where(bg,0,255)]).astype('u1')[y0:y1,x0:x1]
def letters():
    R,G,B=A[...,0],A[...,1],A[...,2]; warm=(R>150)&(R-B>45); warm|=(R>225)&(G>200)&(R-B>12)
    navy=(R<90)&(B<120)&(B>=R); out=[]
    for name,(x0,y0,x1,y1) in(('P1',(190,200,478,545)),('P2',(766,195,1012,520)),('EX',(985,215,1160,550))):
        m=np.zeros(warm.shape,bool); m[y0:y1,x0:x1]=warm[y0:y1,x0:x1]
        if name=='P2': m[:,985:]&=np.mgrid[0:m.shape[0],0:m.shape[1]-985][0]<470
        m=N.binary_closing(m,iterations=3); L,n=N.label(m); s=N.sum(m,L,range(1,n+1)); m=np.isin(L,[i+1 for i in range(n) if s[i]>2500])
        if name=='EX': L,n=N.label(m); m=np.isin(L,[i+1 for i in range(n) if N.center_of_mass(m,L,i+1)[1]>1015])
        if name=='P2': m[430:492,777:805]=True; L,n=N.label(m); m=L==1+np.argmax(N.sum(m,L,range(1,n+1)))
        h=N.binary_fill_holes(m)&~m; L,n=N.label(h)
        for i in range(1,n+1):
            q=L==i
            if (navy&q).sum()<60: m|=q
        ok=m&warm|(m&(R>235)&(G>235)&(np.mgrid[0:756,0:1344][0]<300))
        for cx,cy,r in((797,375,22),(790,427,11),(772,463,30)): ok&=(np.mgrid[0:756,0:1344][1]-cx)**2+(np.mgrid[0:756,0:1344][0]-cy)**2>r*r
        idx=N.distance_transform_edt(~ok,return_distances=False,return_indices=True); c=A[idx[0],idx[1]].copy()
        o=N.distance_transform_edt(~m)<17; c[~m]=NAVY; al=np.where(o,255,0)
        ys,xs=np.where(o); b=(xs.min()-2,ys.min()-2,xs.max()+3,ys.max()+3)
        out.append((name,b,np.dstack([c,al]).astype('u1')[b[1]:b[3],b[0]:b[2]]))
    return out
O=(615,359,150)                                       # centro e raggio della O nella tavola
if __name__=='__main__':
    im=Image.new('RGB',(1400,900),(90,160,90)); f=Image.fromarray(full()); im.paste(f,(0,0),f); x=0
    for n,b,t in letters(): t=Image.fromarray(t); im.paste(t,(x,545),t); x+=t.width+20; print(n,b)
    s=f.resize((round(f.width*K),round(f.height*K)),Image.LANCZOS); im.paste(s,(1010,560),s); s=s.resize((s.width*2,s.height*2),0); im.paste(s,(1000,680),s); im.save('build/v_logo.png')
