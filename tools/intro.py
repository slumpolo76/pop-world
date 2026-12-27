# Animazione iniziale in 3D: lettere estruse in prospettiva, bolla, corsa, scoppio e menu.
# Ogni fotogramma viene calcolato qui e salvato con la sua tavolozza; il gioco li mostra a 30 al secondo.
import math,os,random,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
import logo
S=2; W,H=240*S,160*S; D=300.; N=132
T_BALL,T_RUN,T_AIM,T_SHOT,T_HIT=26,58,86,91,98     # istanti chiave (fotogrammi)
cl=lambda t:max(0.,min(1.,t)); ease=lambda t:1-(1-cl(t))**3
def back(t): t=cl(t)-1; return 1+2.6*t**3+1.6*t*t
def persp(im,tex,cx,cy,sc,pos,rot,z=0,col=None,mirror=False):
    "disegna il rettangolo tex (centro cx,cy; sc = pixel di gioco per pixel) ruotato e in prospettiva"
    ry,rx,rz=rot; cyw,syw,cxw,sxw,czw,szw=math.cos(ry),math.sin(ry),math.cos(rx),math.sin(rx),math.cos(rz),math.sin(rz); q=[]
    for u,v in((0,0),(tex.width,0),(tex.width,tex.height),(0,tex.height)):
        x,y,w=(u-cx)*sc,(v-cy)*sc,z; x,y=x*czw-y*szw,x*szw+y*czw; y,w=y*cxw-w*sxw,y*sxw+w*cxw; x,w=x*cyw+w*syw,-x*syw+w*cyw
        X,Y,Z=x+pos[0]-120,y+pos[1]-80,w+pos[2]
        if D+Z<25: return
        q.append(((120+X*D/(D+Z))*S,(80+Y*D/(D+Z))*S))
    ar=sum(q[i][0]*q[(i+1)%4][1]-q[(i+1)%4][0]*q[i][1] for i in range(4))/2
    if abs(ar)<6: return
    xs=[p[0] for p in q]; ys=[p[1] for p in q]; x0,y0,x1,y1=max(0,int(min(xs))-1),max(0,int(min(ys))-1),min(W,int(max(xs))+2),min(H,int(max(ys))+2)
    if x1<=x0 or y1<=y0: return
    M=[];B=[]
    for (X,Y),(u,v) in zip(q,((0,0),(tex.width,0),(tex.width,tex.height),(0,tex.height))):
        X-=x0;Y-=y0; M+=[[X,Y,1,0,0,0,-u*X,-u*Y],[0,0,0,X,Y,1,-v*X,-v*Y]]; B+=[u,v]
    try: c=np.linalg.solve(np.array(M),np.array(B))
    except np.linalg.LinAlgError: return
    if col is None: t=tex.transform((x1-x0,y1-y0),Image.PERSPECTIVE,c,Image.BILINEAR); im.paste(t,(x0,y0),t)
    else: im.paste(col,(x0,y0),tex.getchannel('A').transform((x1-x0,y1-y0),Image.PERSPECTIVE,c,Image.BILINEAR))
def letter(im,L,pos,rot):
    tex,cx,cy,sc=L; face=math.cos(rot[0])*math.cos(rot[1])>0; n=9; order=range(n,-1,-1) if face else range(0,n+1)
    for k in order:
        if k==0: persp(im,tex,cx,cy,sc,pos,rot,0) if face else persp(im,tex,cx,cy,sc,pos,rot,0,(120,20,60))
        else: q=k/n; persp(im,tex,cx,cy,sc,pos,rot,k*1.6,(int(112-60*q),int(30-10*q),int(120-40*q)) if k>1 else (30,30,72))
def make(ball,girl,menu):
    "ball: bolla del gioco RGBA; girl(nome)->RGBA con i piedi in basso al centro; menu: immagine finale 240x160"
    random.seed(5); LT={}
    for n,b,t in logo.letters():
        t=Image.fromarray(t); f=.5; r=t.resize((round(t.width*f),round(t.height*f)),Image.LANCZOS); p=logo.scr((b[0]+b[2])/2,(b[1]+b[3])/2)
        LT[n]=((r,r.width/2,r.height/2,logo.K/f),p)
    bx,by=logo.scr(*logo.O[:2]); br=logo.O[2]*logo.K; DY=8
    F=Image.fromarray(logo.full()); of=Image.new('L',F.size,0); ox,oy=logo.O[0]-logo.BOX[0],logo.O[1]-logo.BOX[1]; ImageDraw.Draw(of).ellipse((ox-150,oy-150,ox+150,oy+150),fill=255)
    crack=F.copy(); crack.putalpha(of); crack=crack.crop((ox-150,oy-150,ox+150,oy+150)).resize((150,150),Image.LANCZOS)
    # sfondo: raggi che girano e pavimento in prospettiva
    yy,xx=np.mgrid[0:H,0:W]; gx,gy=xx/S-120.,yy/S-46.; ang=np.arctan2(gy,gx); rad=np.hypot(gx,gy); FL=126
    def bg(f):
        k=((ang+f*.012)*12/(2*math.pi)%1<.5)[...,None]; g=np.clip(1.15-rad/190,.35,1.15)[...,None]
        a=np.where(k,(70,150,235),(44,104,205))*g
        dz=np.maximum(yy/S-FL+1.5,.5); wz=900/dz; wx=(xx/S-120)*wz/90; c=((np.floor(wx/9)+np.floor((wz+f*0)/60))%2)[...,None]
        fl=np.where(c>0,(250,214,120),(236,178,84))*np.clip(.62+dz/60,.6,1.05)[...,None]
        a=np.where((yy/S>=FL)[...,None],fl,a); a[(yy/S>=FL)&(yy/S<FL+1)]=(120,72,50); return Image.fromarray(np.clip(a,0,255).astype('u1'))
    def shadow(im,x,y,w,al):
        m=Image.new('L',(W,H),0); ImageDraw.Draw(m).ellipse(((x-w)*S,(y-w*.18)*S,(x+w)*S,(y+w*.18)*S),fill=int(al*255)); im.paste((70,40,50),(0,0),m)
    def put(im,s,x,y,h=1.):
        s=s.resize((round(s.width*S),round(s.height*S*h)),Image.BILINEAR); im.paste(s,(round(x*S-s.width/2),round(y*S-s.height)),s)
    # schegge della bolla
    P=[]; cw=crack.width
    for ring,(r0,r1,n) in enumerate(((0,.42,5),(.42,.75,9),(.75,1,13))):
        for i in range(n):
            a0,a1=(i+random.uniform(-.2,.2))*2*math.pi/n,(i+1+random.uniform(-.2,.2))*2*math.pi/n; m=Image.new('L',(cw,cw),0); c=cw/2
            ImageDraw.Draw(m).polygon([(c+math.cos(a)*r*c*1.02,c+math.sin(a)*r*c*1.02) for a,r in((a0,r0),(a1,r0),(a1,r1),((a0+a1)/2,r1*1.06),(a0,r1))],fill=255)
            t=crack.copy(); t.putalpha(Image.fromarray(np.minimum(np.array(m),np.array(crack)[...,3]))); bb=t.getbbox(); t=t.crop(bb); am,rm=(a0+a1)/2,(r0+r1)/2
            P.append((t,((bb[0]+bb[2])/2-c)*2*br/cw,((bb[1]+bb[3])/2-c)*2*br/cw,math.cos(am)*random.uniform(3,7),math.sin(am)*random.uniform(3,6)-1.2,-random.uniform(3,13),[random.uniform(-.35,.35) for _ in range(3)]))
    DR=[(random.uniform(0,6.28),random.uniform(3,10),-random.uniform(0,9),random.uniform(1.2,3.2)) for _ in range(46)]
    G=52; gyf=152; stop=bx-17; frames=[]; mbig=menu.resize((W,H),Image.BICUBIC)
    for f in range(N):
        im=bg(f); t=f-T_HIT; boom=t>=3; shake=(random.uniform(-3,3)*max(0,1-t/12),random.uniform(-3,3)*max(0,1-t/12)) if boom else (0,0)
        land=[f-13,f-19,f-24]; hit=max(0,1-abs(f-T_BALL-18)/5) if f>=T_BALL+18 else 0
        sway=math.sin((f-20)*.075)*.30*cl((f-22)/14)*(1 if f<T_HIT else max(0,1-t/10))
        # lettere
        E=[('P1',-2,(-40,30,900),(-6.9,.9,-.6)),('P2',4,(40,30,900),(6.9,-.9,.6)),('EX',9,(60,-190,-150),(1.6,3.4,.9))]
        for n,s0,frm,ro in E:
            L,p=LT[n]; k=ease((f-s0)/16); q=1-k
            if f<s0: continue
            wob=math.sin((f-s0-15)*.8)*.16*math.exp(-(f-s0-15)*.22) if f>=s0+15 else 0
            if hit: wob+=(-.22 if n=='P1' else .22)*hit
            pos=[p[0]+DY*0+frm[0]*q+shake[0],p[1]+DY+frm[1]*q+shake[1],frm[2]*q]
            dx=p[0]-120; pos[0]=120+dx*math.cos(sway) + frm[0]*q+shake[0]; pos[2]+=dx*-math.sin(sway)
            if boom: pos[2]-=0; pos[1]-=DY*ease(t/14)
            letter(im,L,pos,(ro[0]*q+sway+wob,ro[1]*q+.10*math.sin(f*.06)*k,ro[2]*q))
        # bolla: cade, rimbalza come in gioco e sale al posto della O
        if f>=T_BALL and not boom:
            u=f-T_BALL; ty=by+DY; sq=1.
            if u<10: x=bx+70-70*u/18*1.0; y=-34+(gyf-br+34)*(u/10)**2; z=0
            elif u<20: v=(u-10)/10; x=bx+70*(1-min(1,(u)/18)); y=(gyf-br)+(ty-(gyf-br))*(1-(1-v)**2); sq=1-.28*max(0,1-abs(u-10)/2.5)
            else: x=bx; y=ty+math.sin((u-20)*.16)*1.2; sq=1+.10*math.sin((u-20)*.9)*math.exp(-(u-20)*.18)
            if u<20: shadow(im,x,gyf,br*(.5+.5*cl(y/110)),.45*cl(y/110))
            x=120+(x-120)*math.cos(sway); tex=ball if t<0 else crack; e=1+.05*t if t>=0 else 1; rr=br*e
            b=tex.resize((round(rr*2*S*(2-sq)),round(rr*2*S*sq)),Image.LANCZOS); im.paste(b,(round((x)*S-b.width/2),round(y*S-b.height/2)+ (round(br*(1-sq)*S) if u<20 else 0)),b)
        # protagonista
        gx=None
        if f>=T_RUN:
            gx=-30+(stop+30)*cl((f-T_RUN)/(T_AIM-T_RUN))
            nm=('run%d'%((f-T_RUN)//3%4)) if f<T_AIM else 'look' if f<T_SHOT-2 else 'aim' if f<T_HIT+8 else 'joy%d'%((f-T_HIT)//6%4)
            shadow(im,gx,gyf,17,.4); put(im,girl(nm),gx,gyf+1)
            if f<T_AIM:
                d=ImageDraw.Draw(im)
                for j in range(3): w=((f-T_RUN)*7+j*13)%26; r=3.4-w*.1; d.ellipse(((gx-16-w-r)*S,(gyf-1-w*.12-r)*S,(gx-16-w+r)*S,(gyf-1-w*.12+r)*S),fill=(255,240,200))
        # rampino
        if T_SHOT<=f<T_HIT+3:
            x=bx; y0=gyf-46; y1=y0+(by+DY+br-6-y0)*cl((f-T_SHOT+1)/(T_HIT-T_SHOT)); d=ImageDraw.Draw(im)
            for j,yv in enumerate(np.arange(y1+6,y0+4,3.2)):
                d.ellipse(((x-2.2)*S,yv*S,(x+2.2)*S,(yv+4)*S),outline=(30,30,60),width=S+1) if j%2 else d.line((x*S,yv*S,x*S,(yv+4)*S),fill=(225,230,240),width=S+1)
            d.polygon([(x*S,(y1-6)*S),((x-6)*S,(y1+5)*S),(x*S,(y1+2)*S),((x+6)*S,(y1+5)*S)],fill=(235,240,250),outline=(30,30,60))
            if f<T_SHOT+3: r=9-2*(f-T_SHOT); d.polygon([((x+math.cos(a*.524)*(r if a%2 else r*.45))*S,(y0+2+math.sin(a*.524)*(r if a%2 else r*.45))*S) for a in range(12)],fill=(255,220,90),outline=(250,130,40))
        # esplosione: dal buco esce il menu
        if boom:
            u=t-3; R=(u/15)**1.25*175
            m=Image.new('L',(W,H),0); d=ImageDraw.Draw(m); n=40; cx,cy=bx,by+DY*(1-ease(t/14))
            star=lambda R:[((cx+math.cos(i*math.pi/n*2)*R*(1.12 if i%2 else .92+.05*math.sin(i*2.3)))*S,(cy+math.sin(i*math.pi/n*2)*R*(1.12 if i%2 else .92+.05*math.sin(i*1.7)))*S) for i in range(n)]
            d2=ImageDraw.Draw(im)
            if u<20: d2.polygon(star(R+16),fill=(110,205,250)); d2.polygon(star(R+9),fill=(255,255,255))
            d.polygon(star(R),fill=255); a=mbig
            if u<9: a=Image.blend(mbig,Image.new('RGB',(W,H),(255,255,255)),max(0,1-u/9))
            im.paste(a,(0,0),m)
            for tx,x,y,vx,vy,vz,ro in P: persp(im,tx,tx.width/2,tx.height/2,2*br/cw,(cx+x+vx*u,cy+y+vy*u+.16*u*u,vz*u),(ro[0]*u*2,ro[1]*u*2,ro[2]*u))
            d2=ImageDraw.Draw(im)
            for a,v,vz,r in DR:
                k=D/(D+max(vz*u,-240)); x=120+(cx+math.cos(a)*v*(u+3)-120)*k; y=80+(cy+math.sin(a)*v*(u+3)+.14*u*u-80)*k; q=r*k
                if u<26: d2.ellipse(((x-q)*S,(y-q*1.2)*S,(x+q)*S,(y+q*1.2)*S),fill=(200,240,255),outline=(70,140,210)); d2.ellipse(((x-q*.5)*S,(y-q*.7)*S,(x)*S,(y-q*.1)*S),fill=(255,255,255))
        frames.append(im.resize((240,160),Image.BOX) if f<N-1 else menu.copy())
    return frames
def pack(frames):
    o=[]
    for im in frames:
        a=np.array(im).astype(int); a=np.clip((a*31+127)//255,0,31).astype('u1'); q=Image.fromarray((a.astype(int)*255//31).astype('u1')).quantize(255,Image.MEDIANCUT,dither=0)
        p=np.array((q.getpalette()+[0]*768)[:765]).reshape(-1,3); p=np.clip((p*31+127)//255,0,31); pal=np.zeros(256,'<u2'); pal[1:1+len(p)]=p[:,0]|p[:,1]<<5|p[:,2]<<10; o.append(pal.tobytes()+(np.array(q)+1).astype('u1').tobytes())
    return b''.join(o)
