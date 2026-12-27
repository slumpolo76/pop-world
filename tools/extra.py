# Disegni fatti in codice: cibi che mancano nella tavola, bonus volanti e cifre dei punti.
import numpy as np
from PIL import Image,ImageDraw
def make(shrink,thick,G):
    def art(w,h,f,ow=None):
        im=Image.new('RGBA',(w*8,h*8)); d=ImageDraw.Draw(im); f(d); return thick(shrink(np.array(im).astype(float),w,h))
    W=(255,255,255); S=8
    def P(d,k,pts,c): getattr(d,k)([v*S for v in pts],fill=c)
    def corn(d):
        P(d,'ellipse',(5,1,11,14),(250,205,50))
        for y in range(2,12,2):
            for x in (6,8,10): P(d,'ellipse',(x-.8,y,x+.6,y+1.4),(255,238,140))
        P(d,'polygon',(2,6,5,8,8,15,5,14.6,3,12),(70,160,60)); P(d,'polygon',(14,6,11,8,8,15,11,14.6,13,12),(50,130,50))
    def donut(d):
        P(d,'ellipse',(1,2,15,15),(205,140,75)); P(d,'ellipse',(1,1,15,12.6),(245,120,170)); P(d,'ellipse',(5.6,5.4,10.4,9.4),(110,60,40)); P(d,'ellipse',(6.4,6.4,9.6,9.4),(30,24,34))
        for x,y,c in((4,4,W),(8,3,(250,205,50)),(12,5,W),(3,8,(250,205,50)),(12,9,(110,60,40)),(7,11,W)): P(d,'rectangle',(x-.5,y-.5,x+.6,y+.5),c)
    def coffee(d):
        P(d,'ellipse',(9,6,15,12),W); P(d,'ellipse',(10.6,7.6,13.4,10.4),(110,60,40)); P(d,'rectangle',(2,6,11,11),W); P(d,'ellipse',(2,8,11,14.5),(225,225,240)); P(d,'ellipse',(2,4,11,8),W); P(d,'ellipse',(3,4.8,10,7.4),(110,60,40))
        P(d,'rectangle',(4,1,5,3.4),(200,205,225)); P(d,'rectangle',(7,.8,8,3),(200,205,225))
    def ice(d):
        P(d,'polygon',(4,8,12,8,8,15.4),(205,140,75)); P(d,'ellipse',(3,1,13,10),(245,120,170)); P(d,'ellipse',(5,2,8,5),W); P(d,'ellipse',(9.5,.2,12,2.8),(215,50,60))
    def hour(d):
        P(d,'polygon',(3.4,3,12.6,3,8.8,8,12.6,13,3.4,13,7.2,8),(200,235,255)); P(d,'polygon',(5,4.6,11,4.6,8,8),(245,190,70)); P(d,'polygon',(4.6,12.6,11.4,12.6,8,9.4),(245,190,70))
        P(d,'rectangle',(2,1,14,3),(205,140,75)); P(d,'rectangle',(2,13,14,15),(205,140,75))
    def arrow(d): P(d,'polygon',(8,.8,14.5,7,1.5,7),(255,214,80))
    def bird(up):
        def f(d):
            P(d,'polygon',(4,9,10,8,9,12),(60,130,215)); P(d,'ellipse',(8,6,22,14),(90,170,240)); P(d,'ellipse',(17,3,25,11),(90,170,240)); P(d,'ellipse',(11,9.6,20,14),W)
            P(d,'polygon',(24.4,6,28.5,7.6,24.4,9),(250,160,40)); P(d,'ellipse',(21,5,23.4,7.6),W); P(d,'ellipse',(22,5.6,23.4,7.2),(20,20,40))
            P(d,'polygon',(12,8,17,9,9,.6) if up else (11,8,18,8,10,15.6),(40,95,180))
        return f
    def cash(up):
        def f(d):
            y=0 if up else 5
            P(d,'polygon',(10,7,2,y+1,3,y+6,10,11),W); P(d,'polygon',(22,7,30,y+1,29,y+6,22,11),W)
            P(d,'ellipse',(9,1.6,23,15.4),(225,160,30)); P(d,'ellipse',(10,2.4,22,14.4),(255,215,70))
            for r in((13,4.6,19,5.9),(13,7.8,19,9.1),(13,11,19,12.3),(13,5,14.5,8.6),(17.5,8.4,19,12),(15.4,3.2,16.7,13.8)): P(d,'rectangle',r,(125,75,20))
        return f
    def astro(d):
        P(d,'rectangle',(7,12,13,22),(150,160,185)); P(d,'ellipse',(10,13,23,26),(240,243,250)); P(d,'ellipse',(9,2,25,17),W); P(d,'ellipse',(12,5,24,14.4),(40,70,130)); P(d,'ellipse',(18,6,22.5,9.5),(150,215,250))
        P(d,'ellipse',(19,14,29,19),(240,243,250)); P(d,'ellipse',(26,13,30.5,18),(250,160,40)); P(d,'ellipse',(5,16,14,21),(240,243,250)); P(d,'ellipse',(3,17.5,7.5,22),(250,160,40))
        P(d,'ellipse',(10,22,16,30),(215,222,235)); P(d,'ellipse',(17,22,23,29),(215,222,235)); P(d,'rectangle',(9.6,27.6,16,31),(250,160,40)); P(d,'rectangle',(17.6,26.6,24,30),(250,160,40)); P(d,'rectangle',(15,18,19.4,20.6),(215,50,60))
    def dig(bits):
        a=np.zeros((8,8),bool)
        for y in range(7):
            for x in range(5): a[y,x+1]=bits[y]>>(4-x)&1
        r=np.zeros((8,8,3)); r[a]=(255,255,255); return thick((r,a))
    up=np.zeros((8,32),bool)
    for i,ch in enumerate('1UP'):
        for y in range(7):
            for x in range(5): up[y,x+6+i*7]=G[ch][y]>>(4-x)&1
    r=np.zeros((8,32,3)); r[up]=(255,215,70)
    global ARROW; ARROW=art(16,8,arrow)
    return ([('IT_CORN',art(16,16,corn)),('IT_DONUT',art(16,16,donut)),('IT_COFFEE',art(16,16,coffee)),('IT_ICE',art(16,16,ice)),('IT_SLOW',art(16,16,hour))],
            [(f'D{i}',dig(G[str(i)])) for i in range(10)]+[('DX',dig(G['x'])),('UP',thick((r,up))),('BIRD0',art(32,16,bird(1))),('BIRD1',art(32,16,bird(0))),('CASH0',art(32,16,cash(1))),('CASH1',art(32,16,cash(0))),('ASTRO',art(32,32,astro))])
