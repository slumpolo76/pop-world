# levels/levels.json -> src/levels.c  (schermo 240x160, pavimento a y=160)
import json,os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
COUNT=50                                   # quanti livelli mettere nel gioco
import world as W                          # continenti e password
COL={'red':0,'blue':1,'green':2,'yellow':3,'orange':4}
RAD=[24,16,12,8,4]                         # size 5 speciale (48 pixel), 4 enorme (32), 3 grande (24), 2 media (16), 1 piccola (8)
VXB=[200,230,282,333,384]                  # velocita' per grandezza e per livello: come VXB e LVSPEED in src/main.c
BASE=46
speed=lambda z,vx,n: round(VXB[z]*(BASE+n*(100-BASE)/40 if n<40 else 100)/100*vx/(1.2+.0125*min(n,40)))   # la vx del file pesa in rapporto a quella tipica del livello (1.2 all'inizio, 1.7 dal 40)
FOOD='apple cherry melon banana grapes corn donut coffee icecream'.split(); FLY=['bird','cash','bird','astronaut']
EV={n:i for i,n in enumerate(FOOD)}|{'bird':20,'cash':21,'astronaut':22}
r8=lambda v:int(v/8+.5); sy=lambda y:r8(y*136/160)     # il nostro pavimento e' a 136: sotto c'e' il punteggio
def start(bs):
    "dove parte la protagonista se il file non lo dice: al centro, oppure dove nessuna bolla le cade addosso nei primi due secondi e mezzo"
    def room(x):
        m=999
        for z,_,bx,by,v in bs:
            p,vy,q=by*256,0,bx*256
            for t in range(150):
                q+=v; vy+=10; p+=vy; r=RAD[z]
                if p>(136-r)*256: p=(136-r)*256; vy=-VB[z]
                if q<r*256 or q>(240-r)*256: v=-v
                if p/256+r>100: m=min(m,abs(q/256-x)-r)
        return m
    c=[120,96,144,72,168,48,192,24,216]; return next((x for x in c if room(x)>=16),max(c,key=room))
VB=[623,675,590,515,452]                   # rimbalzi, come in src/main.c
out=['#include "game.h"','const Level LEVELS[]={']
lv=sorted(json.load(open('levels/levels.json'))['levels'],key=lambda l:l['id'])[:COUNT]
assert [l['id'] for l in lv]==list(range(1,COUNT+1)),'mancano dei livelli'
for l in lv:
    m=[[0]*30 for _ in range(18)]; tops=[]
    def row(p,f):
        y=sy(p['y']); a,b=max(0,r8(p['x'])),min(30,r8(p['x']+p['w'])); tops.append((y*8,a*8,b*8))
        for x in range(a,b): m[y][x]=f(x-a,x,y)
    def block(x,y,t):
        for i in range(4): m[y+i//2][x+i%2]=t+i
    for x in range(30): m[17][x]=4+2+(x&1)
    for p in l['platforms']: row(p,lambda i,x,y:4+(y&1)*2+(x&1))
    for p in l['destructible']: odd=(r8(p['x']+p['w'])-r8(p['x']))%2; row(p,lambda i,x,y:36 if odd and x==r8(p['x']+p['w'])-1 else 32+i%2)   # cristalli da 16 pixel, l'ultimo da 8 se la misura e' dispari
    for p in l.get('bricks',[]): block(r8(p['x']),sy(p['y']),28 if p.get('oneup') else 16); tops.append((sy(p['y'])*8,p['x'],p['x']+16))
    for p in l.get('glass',[]): block(r8(p['x']),sy(p['y']),20); tops.append((sy(p['y'])*8,p['x'],p['x']+16))
    for x in l.get('spikes',[]): block(r8(x),15,8)
    for q in l['ladders']:
        x=r8(q['x']-8)
        for y in range(sy(q['y']),17):
            for i in(0,1): m[y][x+i]=12+(y&1)*2+i
    bs=[]
    for b in l['bubbles']:
        z=5-b['size']; r=RAD[z]; x,y=b['x'],b['y']
        for t,a,c in tops:                                # la bolla parte sopra le piattaforme, come nel file
            if y<t and a-r<x<c+r: y=min(y,t-r)
        bs.append((z,COL[b['color']],int(x),int(max(r,y)),speed(z,b['vx'],l['id']-1)))
    n=l['id']; ev=[(e['time'],EV[e['what']]) for e in l.get('events',[{'time':10,'what':FOOD[(n*2+1)%9]},{'time':24,'what':FLY[n%4]},{'time':45,'what':FOOD[(n*2+5)%9]}])]
    sp=[(int(x),136) for x in l.get('springs',[])]; assert len(bs)<=8 and len(sp)<=4 and len(ev)<=6 and 1<=l['bg_id']<=17,n
    J=lambda s:','.join('{'+','.join(map(str,v))+'}' for v in s)
    out.append('{"%s",%d,%d,%d,136,%d,{%s},%d,{%s},%d,{%s},%d,%d,%d,{%s}},'%(l['location'].split(' (')[0].upper(),l['time_limit'],l['bg_id']-1,l.get('start_x') or start(bs),len(bs),J(bs),len(sp),J(sp) or '{0}',len(ev),J(ev) or '{0}',l.get('oneup_pop',4+n%4 if n%3==0 else 0),l['world'],W.CONT_OF(l['world']),','.join(str(v) for r in m for v in r)))
first=[next(i for i,l in enumerate(lv) if W.CONT_OF(l['world'])==c) for c in range(1,5)]+[len(lv)]
out+=['};','const Pass PASSW[5]={'+','.join('{"%s",%d}'%q for q in zip(W.PASS,first))+'};',f'const int NLEVELS={len(lv)};']; open('src/levels.c','w').write('\n'.join(out)+'\n')
