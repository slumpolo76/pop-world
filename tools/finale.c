/* Finale in 3D: scena modellata con campi di distanza e calcolata un raggio alla volta. finale <da> <a> <passo> <cartella>
   15 fotogrammi al secondo. Le scritte e il montaggio li aggiunge tools/finale.py. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
typedef struct{float x,y,z;}v3; typedef struct{v3 a,b,c;}m3;      /* m3: colonne (assi locali x,y,z nel mondo) */
#define V(a,b,c) ((v3){a,b,c})
static inline v3 add(v3 a,v3 b){return V(a.x+b.x,a.y+b.y,a.z+b.z);} static inline v3 sub(v3 a,v3 b){return V(a.x-b.x,a.y-b.y,a.z-b.z);} static inline v3 mul(v3 a,float k){return V(a.x*k,a.y*k,a.z*k);}
static inline v3 had(v3 a,v3 b){return V(a.x*b.x,a.y*b.y,a.z*b.z);} static inline float dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline float len(v3 a){return sqrtf(dot(a,a));}
static inline v3 nrm(v3 a){return mul(a,1/(len(a)+1e-9f));} static inline v3 crs(v3 a,v3 b){return V(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);} static inline v3 mix3(v3 a,v3 b,float t){return add(mul(a,1-t),mul(b,t));}
static inline float mn(float a,float b){return a<b?a:b;} static inline float mx(float a,float b){return a>b?a:b;} static inline float cl(float t){return t<0?0:t>1?1:t;} static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static float sm(float a,float b,float t){t=cl((t-a)/(b-a));return t*t*(3-2*t);}
static inline float smin(float a,float b,float k){float h=mx(k-fabsf(a-b),0)/k;return mn(a,b)-h*h*k*.25f;}
static inline v3 ap(m3 m,v3 p){return add(add(mul(m.a,p.x),mul(m.b,p.y)),mul(m.c,p.z));} static inline v3 inv(m3 m,v3 p){return V(dot(m.a,p),dot(m.b,p),dot(m.c,p));}
static m3 mm(m3 p,m3 q){return (m3){ap(p,q.a),ap(p,q.b),ap(p,q.c)};}
static m3 ry(float a){float c=cosf(a),s=sinf(a);return (m3){V(c,0,-s),V(0,1,0),V(s,0,c)};} static m3 rx(float a){float c=cosf(a),s=sinf(a);return (m3){V(1,0,0),V(0,c,s),V(0,-s,c)};} static m3 rz(float a){float c=cosf(a),s=sinf(a);return (m3){V(c,s,0),V(-s,c,0),V(0,0,1)};}
static float hash(float a,float b){float s=sinf(a*127.1f+b*311.7f)*43758.5453f;return s-floorf(s);}
/* forme */
static inline float sph(v3 p,v3 c,float r){return len(sub(p,c))-r;}
static inline float ell(v3 p,v3 r){float k0=len(V(p.x/r.x,p.y/r.y,p.z/r.z)),k1=len(V(p.x/(r.x*r.x),p.y/(r.y*r.y),p.z/(r.z*r.z)));return k1<1e-6f?-mn(r.x,mn(r.y,r.z)):k0*(k0-1)/k1;}
static inline float cap(v3 p,v3 a,v3 b,float ra,float rb){v3 pa=sub(p,a),ba=sub(b,a);float h=cl(dot(pa,ba)/dot(ba,ba));return len(sub(pa,mul(ba,h)))-mix(ra,rb,h);}
static inline float box(v3 p,v3 b,float r){v3 q=V(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);return len(V(mx(q.x,0),mx(q.y,0),mx(q.z,0)))+mn(mx(q.x,mx(q.y,q.z)),0)-r;}
static inline float cyl(v3 p,float r,float h){float a=hypotf(p.x,p.z)-r,b=fabsf(p.y)-h;return mn(mx(a,b),0)+hypotf(mx(a,0),mx(b,0));}
/* ---------- protagonista. Raggio della testa circa 1, viso verso +z locale */
enum{ M_NONE,M_SKIN,M_HAIR,M_RED,M_BLUE,M_SOCK,M_SHOE,M_BAND,M_BAG,M_METAL,M_GRIP,M_FACE, M_TILE,M_WATER,M_SAIL,M_STONE,M_SAND,M_IRON,M_CLOCK,M_MARBLE,M_FUJI,M_GREEN,M_FIRE,M_LAND,M_ROOF,
  M_FLOOR,M_WALL,M_WOOD,M_SHEET,M_PILLOW,M_QUILT,M_GLOBE,M_FRAME,M_RUG,M_BRASS };
typedef struct { v3 pos; m3 R; v3 hip; float lean,twist; float hy,hp,hr; v3 hL,hR,fL,fR; v3 skirt; float eye,lx,ly; int mouth; float tail,brow; int gun,bag,finger; v3 gd; } Girl;
static struct { v3 hip,neck,head,sL,sR,eL,eR,kL,kR; m3 T,H; v3 gp,gdir,fdir; } J; static Girl G; static int gon; static int scn;
static v3 ik(v3 a,v3 b,float l,v3 pole){ v3 d=sub(b,a);float D=mn(len(d),2*l*.999f);v3 u=nrm(d);v3 q=nrm(sub(pole,mul(u,dot(pole,u))));return add(add(a,mul(u,D/2)),mul(q,sqrtf(mx(l*l-D*D/4,0)))); }
static v3 reach(v3 a,v3 b,float l){v3 d=sub(b,a);float D=len(d);return D>l?add(a,mul(d,l/D)):b;}
static void rig(void){ J.T=mm(ry(G.twist),rx(G.lean)); J.hip=G.hip; J.neck=add(G.hip,ap(J.T,V(0,1.02f,0))); J.head=add(G.hip,ap(J.T,V(0,1.88f,.06f))); J.H=mm(mm(ry(G.hy),rx(G.hp)),rz(G.hr));
  J.sL=add(G.hip,ap(J.T,V(-.40f,.86f,0))); J.sR=add(G.hip,ap(J.T,V(.40f,.86f,0))); float ll=G.finger?.76f:.57f; G.hL=reach(J.sL,G.hL,ll*1.96f); G.hR=reach(J.sR,G.hR,1.12f); J.eL=ik(J.sL,G.hL,ll,V(-.5f,-.9f,.2f)); J.eR=ik(J.sR,G.hR,.57f,V(.7f,-.8f,-.2f));
  v3 a=add(G.hip,V(-.2f,-.05f,0)),b=add(G.hip,V(.2f,-.05f,0)); J.kL=ik(a,G.fL,.52f,V(-.1f,.35f,1)); J.kR=ik(b,G.fR,.52f,V(.1f,.35f,1)); J.gdir=nrm(G.gd); if(G.finger)J.fdir=nrm(inv(G.R,V(.75f,.35f,-.25f))); }
static inline void U(float*d,int*m,float e,int k){if(e<*d){*d=e;*m=k;}}
static float girl(v3 w,int*mat){ v3 p=inv(G.R,sub(w,G.pos)); float bs=len(sub(p,V(J.head.x*.5f+J.hip.x*.5f,J.head.y*.5f+J.hip.y*.5f,J.head.z*.5f+J.hip.z*.5f+.1f)))-(G.gun?3.3f:2.6f); if(bs>.6f){*mat=M_NONE;return bs;}
  float d=1e9f;int m=0;
  { v3 q=inv(J.H,sub(p,J.head)); float hb=len(sub(q,V(-.2f,.1f,-.2f)))-2.1f; if(hb>.4f)U(&d,&m,hb,M_HAIR); else {
    float face=ell(q,V(.90f,.86f,.86f)); face=smin(face,sph(q,V(0,-.46f,.24f),.42f),.35f); U(&d,&m,face,M_FACE);
    U(&d,&m,mn(sph(q,V(-.88f,-.16f,.02f),.16f),sph(q,V(.88f,-.16f,.02f),.16f)),M_SKIN);
    float h=ell(sub(q,V(0,.12f,-.10f)),V(1.04f,1.02f,1.02f)); float cut=ell(sub(q,V(0,-.36f,.95f)),V(.80f,.86f,.80f)); h=mx(h,-cut);                   /* calotta con l'apertura del viso */
    float s=-q.x; (void)s; static const float B[7][5]={{-.60f,.42f,.62f,-.74f,.02f},{-.34f,.58f,.78f,-.50f,.14f},{-.08f,.64f,.84f,-.20f,.20f},{.18f,.64f,.84f,.10f,.17f},{.42f,.56f,.76f,.42f,.12f},{.62f,.42f,.62f,.74f,.00f},{0,0,0,0,0}};
    for(int i=0;i<6;i++)h=smin(h,cap(q,V(B[i][0],B[i][1],B[i][2]),V(B[i][3],B[i][4],.86f-.25f*fabsf(B[i][3])),.20f,.045f),.10f);                       /* frangia */
    for(int k=-1;k<=1;k+=2){ h=smin(h,cap(q,V(k*.84f,.22f,.30f),V(k*.86f,-.42f,.34f),.20f,.12f),.12f); h=mn(h,cap(q,V(k*.86f,-.42f,.34f),V(k*.76f,-.86f,.40f),.13f,.02f)); }       /* ciocche */
    float t=G.tail; v3 a=V(-.52f,.92f,-.42f),b=V(-1.00f-.1f*t,1.12f,-.70f),c=V(-1.42f-.25f*t,.62f+.2f*t,-.84f),e=V(-1.46f-.4f*t,-.14f+.45f*t,-.80f),f=V(-1.18f-.6f*t,-.62f+.7f*t,-.72f);
    h=mn(h,smin(smin(cap(q,a,b,.18f,.30f),cap(q,b,c,.30f,.36f),.2f),smin(cap(q,c,e,.36f,.26f),cap(q,e,f,.26f,.03f),.15f),.2f)); U(&d,&m,h,M_HAIR);
    U(&d,&m,cap(q,V(-.60f,.96f,-.46f),V(-.72f,1.01f,-.53f),.27f,.27f),M_BAND); } }
  float body=len(sub(p,J.hip))-1.9f-(G.gun?1.2f:0); if(body>d)goto out;
  { v3 q=inv(J.T,sub(p,J.hip)); U(&d,&m,cap(q,V(0,.86f,0),V(0,1.18f,.02f),.15f,.15f),M_SKIN);
    U(&d,&m,smin(ell(sub(q,V(0,.62f,0)),V(.42f,.46f,.32f)),ell(sub(q,V(0,.18f,0)),V(.36f,.36f,.29f)),.15f),M_RED);
    if(G.bag){ U(&d,&m,box(sub(q,V(0,.55f,-.50f)),V(.38f,.42f,.20f),.14f),M_BAG); U(&d,&m,box(sub(q,V(0,.38f,-.70f)),V(.24f,.18f,.08f),.07f),M_BAG); for(int k=-1;k<=1;k+=2)U(&d,&m,cap(q,V(k*.27f,.98f,.05f),V(k*.30f,.36f,.27f),.055f,.055f),M_BAG); } }
  if(scn!=3){ v3 ax=nrm(G.skirt),q=sub(p,J.hip); float h=dot(q,ax); v3 o=sub(q,mul(ax,h)); float an=atan2f(o.x,o.z),r=mix(.38f,.74f,cl((h+.16f)/.66f))+.03f*cosf(an*13)*cl(h+.2f); float e=mx((len(o)-r)*.85f,mx(-h-.18f,h-.48f)); e=mx(e,mn(r-.07f-len(o),h-.34f)*.85f); U(&d,&m,e-.02f,M_BLUE); } if(scn==3)goto arms;
  arms: U(&d,&m,smin(cap(p,J.sL,J.eL,.17f,.13f),cap(p,J.eL,G.hL,.13f,.11f),.05f),M_SKIN); U(&d,&m,smin(cap(p,J.sR,J.eR,.17f,.13f),cap(p,J.eR,G.hR,.13f,.11f),.05f),M_SKIN);
  U(&d,&m,cap(p,J.sL,mix3(J.sL,J.eL,.55f),.21f,.21f),M_RED); U(&d,&m,cap(p,J.sR,mix3(J.sR,J.eR,.55f),.21f,.21f),M_RED);
  U(&d,&m,mn(sph(p,G.hL,.17f),sph(p,G.hR,.17f)),M_SKIN); if(G.finger){ U(&d,&m,cap(p,G.hL,add(G.hL,mul(J.fdir,.36f)),.07f,.055f),M_SKIN); }
  if(scn!=3){ v3 a=add(J.hip,V(-.2f,-.05f,0)),b=add(J.hip,V(.2f,-.05f,0)); U(&d,&m,mn(smin(cap(p,a,J.kL,.19f,.16f),cap(p,J.kL,G.fL,.16f,.12f),.05f),smin(cap(p,b,J.kR,.19f,.16f),cap(p,J.kR,G.fR,.16f,.12f),.05f)),M_SKIN);
    U(&d,&m,mn(cap(p,mix3(J.kL,G.fL,.6f),G.fL,.155f,.15f),cap(p,mix3(J.kR,G.fR,.6f),G.fR,.155f,.15f)),M_SOCK);
    for(int k=0;k<2;k++){ v3 f=k?G.fR:G.fL,kn=k?J.kR:J.kL,dn=nrm(sub(f,kn)); v3 fw=nrm(sub(V(0,0,1),mul(dn,dn.z*.9f))); if(dn.z>.75f)fw=V(0,.8f,.45f); U(&d,&m,cap(p,add(f,mul(dn,.03f)),add(f,add(mul(fw,.26f),mul(dn,.05f))),.18f,.17f),M_SHOE); } }
  if(G.gun){ v3 g=G.hR,u=J.gdir; if(G.gun==2)g=V(1.35f,.16f,.35f); U(&d,&m,cap(p,add(g,mul(u,-.35f)),add(g,mul(u,.45f)),.13f,.12f),M_GRIP); U(&d,&m,cap(p,add(g,mul(u,.4f)),add(g,mul(u,1.05f)),.075f,.06f),M_METAL);
    v3 t=add(g,mul(u,1.45f)),q=sub(p,t); float h=dot(q,u),o=len(sub(q,mul(u,h))); U(&d,&m,mx((o-(.02f+.24f*cl(-h/.5f)))*.85f,mx(-h-.42f+o*.7f,h)),M_METAL); }
out: *mat=m; return d; }
/* ---------- monumenti in miniatura, base a y=0 */
static float sail(v3 p,float x,float s,float t){ p=mul(sub(p,V(x,0,0)),1/s); float c=cosf(t),n=sinf(t); v3 q=V(p.x*c+p.y*n,-p.x*n+p.y*c,p.z); v3 o=sub(q,V(.55f,-.35f,0)); float a=len(sub(o,V(0,0,1.25f)))-1.95f,b=len(sub(o,V(0,0,-1.25f)))-1.95f; return mx(mx(mx(a,b),q.x-.42f+.10f*q.y),-p.y)*s; }
static float monu(int k,v3 p,int*m){ float d=1e9f; int t=0; switch(k){
  case 0: /* Sydney */ U(&d,&t,box(sub(p,V(0,.35f,0)),V(4.4f,.35f,1.7f),.05f),M_STONE); { v3 q=sub(p,V(0,.7f,0)); U(&d,&t,mn(mn(sail(q,-2.9f,1.35f,.30f),sail(q,-1.6f,1.9f,.30f)),mn(sail(q,.2f,2.5f,.30f),mn(sail(V(-q.x,q.y,q.z),-2.1f,1.9f,.25f),sail(V(-q.x,q.y,q.z),-3.5f,1.3f,.25f))))*.9f,M_SAIL); } break;
  case 1: /* Liberty */ U(&d,&t,box(sub(p,V(0,.4f,0)),V(1.7f,.4f,1.7f),.05f),M_STONE); U(&d,&t,box(sub(p,V(0,1.6f,0)),V(.8f-.08f*(p.y-1.6f),1.1f,.8f),.05f),M_STONE); U(&d,&t,smin(cap(p,V(0,2.9f,0),V(0,4.9f,0),.55f,.33f),cap(p,V(0,4.9f,0),V(0,5.2f,0),.3f,.2f),.2f),M_GREEN); U(&d,&t,sph(p,V(0,5.6f,0),.29f),M_GREEN);
    U(&d,&t,cap(p,V(-.25f,5.0f,0),V(-.62f,6.6f,.05f),.14f,.10f),M_GREEN); U(&d,&t,cap(p,V(.25f,4.9f,0),V(.45f,4.2f,.3f),.15f,.16f),M_GREEN); U(&d,&t,cyl(sub(p,V(-.64f,6.75f,.05f)),.18f,.07f),M_GREEN); U(&d,&t,ell(sub(p,V(-.64f,7.02f,.05f)),V(.14f,.24f,.14f)),M_FIRE);
    for(int i=0;i<5;i++){float a=(i-2)*.5f;U(&d,&t,cap(p,V(sinf(a)*.25f,5.72f+cosf(a)*.12f,0),V(sinf(a)*.62f,5.76f+cosf(a)*.45f,0),.04f,.015f),M_GREEN);} break;
  case 2: /* Chichen Itza */ { float h=floorf(p.y/.55f)*.55f; float w=mx(3.1f-h*.62f,.2f); (void)w; float e=1e9f; for(int i=0;i<7;i++)e=mn(e,box(sub(p,V(0,.275f+i*.55f,0)),V(3.1f-i*.36f,.28f,3.1f-i*.36f),.03f)); U(&d,&t,e,M_STONE); U(&d,&t,box(sub(p,V(0,4.3f,0)),V(.75f,.5f,.75f),.03f),M_STONE); v3 q=V(p.x,p.y-1.9f,p.z-2.05f); v3 r=V(q.x,q.y*.838f+q.z*.545f,q.z*.838f-q.y*.545f+.12f); U(&d,&t,box(r,V(.55f,2.4f,.32f),.03f),M_MARBLE); } break;
  case 3: /* Eiffel */ { float w=.10f+1.75f*expf(-p.y*.62f); v3 a=V(fabsf(p.x),p.y,fabsf(p.z)); float e=mx(mx(a.x,a.z)-w,mx(-p.y,p.y-7.2f)); if(p.y<2.9f){ float g=w*(p.y<1.75f?.52f:.40f); e=mx(e,-mn(a.x-g,a.z-g)*-1.f>0?e:e); float hole=mn(g-a.x,1e9f),ho2=g-a.z; float arch=mx(len(V(p.x/1.0f,mx(p.y,0),0))-1.12f,0); (void)arch; float c1=mx(-hole,-9),c2=-ho2; e=mx(e,-mx(c1,p.y-1.55f)); e=mx(e,-mx(c2,p.y-1.55f)); }
      U(&d,&t,e*.62f,M_IRON); U(&d,&t,box(sub(p,V(0,1.68f,0)),V(.86f,.13f,.86f),.02f),M_IRON); U(&d,&t,box(sub(p,V(0,3.0f,0)),V(.44f,.09f,.44f),.02f),M_IRON); U(&d,&t,box(sub(p,V(0,6.5f,0)),V(.2f,.12f,.2f),.02f),M_FIRE); U(&d,&t,cap(p,V(0,7,0),V(0,7.8f,0),.05f,.02f),M_IRON); } break;
  case 4: /* Big Ben */ U(&d,&t,box(sub(p,V(-1.6f,2.6f,0)),V(.62f,2.6f,.62f),.03f),M_CLOCK); { v3 q=sub(p,V(-1.6f,5.2f,0)); float a=mx(fabsf(q.x),fabsf(q.z)); U(&d,&t,mx((a-.72f+q.y*.42f)*.9f,mx(-q.y,q.y-1.75f)),M_ROOF); } U(&d,&t,box(sub(p,V(1.3f,.95f,0)),V(2.4f,.95f,.75f),.03f),M_CLOCK); for(int i=0;i<4;i++)U(&d,&t,cap(p,V(-.6f+i*1.35f,1.8f,.6f),V(-.6f+i*1.35f,2.7f,.6f),.13f,.02f),M_ROOF); U(&d,&t,box(sub(p,V(3.4f,1.5f,0)),V(.5f,1.5f,.6f),.03f),M_CLOCK); break;
  case 5: /* Colosseo */ { float r=hypotf(p.x*.86f,p.z); float top=2.9f-.95f*sm(-.4f,1.0f,p.x*.45f+p.z*.25f); U(&d,&t,mx(fabsf(r-2.6f)-.35f,mx(-p.y,p.y-top))*.8f,M_SAND); } break;
  case 6: /* Giza */ { for(int i=0;i<3;i++){ static const float X[3][3]={{-1.3f,0,3.6f},{2.3f,-1.6f,2.9f},{4.6f,.4f,1.9f}}; v3 q=sub(p,V(X[i][0],0,X[i][1])); float a=mx(fabsf(q.x),fabsf(q.z)); U(&d,&t,mx(a*.72f+q.y*.69f-X[i][2]*.69f,-q.y),M_SAND+100); } } break;
  case 7: /* Taj Mahal */ U(&d,&t,box(sub(p,V(0,.3f,0)),V(3.1f,.3f,2.2f),.03f),M_MARBLE); U(&d,&t,box(sub(p,V(0,1.5f,0)),V(1.5f,.95f,1.3f),.05f),M_MARBLE+100); U(&d,&t,cyl(sub(p,V(0,2.7f,0)),.78f,.35f),M_MARBLE); U(&d,&t,smin(ell(sub(p,V(0,3.6f,0)),V(1.0f,.95f,1.0f)),cap(p,V(0,4.4f,0),V(0,4.95f,0),.18f,.02f),.35f),M_MARBLE);
    for(int k=-1;k<=1;k+=2){ U(&d,&t,ell(sub(p,V(k*1.12f,2.75f,.5f)),V(.36f,.42f,.36f)),M_MARBLE); for(int j=-1;j<=1;j+=2){ U(&d,&t,cap(p,V(k*2.75f,.5f,j*1.8f),V(k*2.75f,3.5f,j*1.8f),.20f,.15f),M_MARBLE); U(&d,&t,sph(p,V(k*2.75f,3.7f,j*1.8f),.24f),M_MARBLE);} } break;
  case 8: /* Fuji */ { float r=hypotf(p.x,p.z); float an=atan2f(p.x,p.z); float h=6.2f*expf(-r*.42f)*(1+.03f*sinf(an*9)); h=mn(h,4.9f); U(&d,&t,(p.y-h)*.42f,M_FUJI); } break; }
  *m=t; return d; }
/* ---------- mondo */
static float FT; static v3 cam,Ld,Lc,amb,Pp,Pc; static float dusk,moonk; static v3 moonD; static float fogk; static v3 fogc;
#define NM 9
static const float MX[NM][3]={{-14,-10,1.15f},{-2,-7,1.f},{9,-11,1.15f},{19,-6.5f,1.05f},{30,-9,1.1f},{41,-7,1.25f},{53,-11,1.45f},{65,-7.5f,1.2f},{79,-15,1.9f}};
static float gh(float x,float z){ float dx=x-cam.x,dz=z-cam.z; return -(dx*dx+dz*dz)*.0045f; }
static int shd; static float map(v3 p,int*mat){ float d=1e9f,e;int m=0,k; if(gon){ d=girl(p,&m); }
  if(scn==0){ U(&d,&m,p.z>-7?p.y:mx(p.y,-7-p.z)<0?p.y:hypotf(mx(p.y,0),mx(-7-p.z,0)),M_TILE); U(&d,&m,p.y+.35f,M_WATER);
    e=box(sub(p,V(0,.0f,-7)),V(60,.5f,.22f),.05f); U(&d,&m,e,M_STONE);
    v3 q=mul(sub(p,V(6.5f,-.4f,-40)),1/2.6f); e=len(sub(q,V(0,2,0)))-5.5f; if(e>.5f)U(&d,&m,e*2.6f,M_SAIL); else { e=monu(0,q,&k)*2.6f; U(&d,&m,e,k); } }
  else if(scn==1){ float g=gh(p.x,p.z); U(&d,&m,(p.y-g)*.92f,M_LAND);
    for(int i=0;i<NM-shd;i++){ float s=MX[i][2]; v3 c=V(MX[i][0],gh(MX[i][0],MX[i][1])-.12f,MX[i][1]); v3 q=mul(sub(p,c),1/s); e=len(sub(q,V(0,2.6f,0)))-(i==8?9.5f:5.6f); if(e*s>d)continue; if(e>.6f)U(&d,&m,e*s,M_STONE); else { e=monu(i,q,&k)*s; U(&d,&m,e,k); } } }
  else { U(&d,&m,p.y,M_FLOOR); /* parete di fondo con la finestra */ float wl=box(sub(p,V(0,4.5f,-4.3f)),V(9,4.5f,.3f),0),ho=box(sub(p,V(3.7f,4.6f,-4.3f)),V(1.45f,1.55f,1),0); U(&d,&m,mx(wl,-ho),M_WALL); U(&d,&m,mx(7.4f+p.x,-1e9f)*1.f,M_WALL);
    float fr=mx(box(sub(p,V(3.7f,4.6f,-3.98f)),V(1.65f,1.75f,.12f),.04f),-box(sub(p,V(3.7f,4.6f,-3.98f)),V(1.40f,1.5f,1),0)); fr=mn(fr,mn(box(sub(p,V(3.7f,4.6f,-4.1f)),V(.06f,1.5f,.06f),.02f),box(sub(p,V(3.7f,4.6f,-4.1f)),V(1.4f,.06f,.06f),.02f))); U(&d,&m,fr,M_FRAME);
    /* letto */ U(&d,&m,box(sub(p,V(.4f,.72f,-2.2f)),V(3.5f,.32f,1.55f),.06f),M_WOOD); U(&d,&m,box(sub(p,V(-3.15f,1.45f,-2.2f)),V(.14f,1.45f,1.6f),.12f),M_WOOD); U(&d,&m,box(sub(p,V(3.95f,1.0f,-2.2f)),V(.14f,1.0f,1.6f),.12f),M_WOOD); U(&d,&m,box(sub(p,V(.4f,1.2f,-2.2f)),V(3.4f,.3f,1.5f),.16f),M_SHEET);
    U(&d,&m,box(sub(p,V(-2.15f,1.66f,-2.2f)),V(.78f,.30f,1.15f),.28f),M_PILLOW);
    { float br=.03f*sinf(FT*.16f); if(scn==3){ float h=.45f+.85f*sm(3.75f,2.2f,p.x); v3 q=sub(p,V(1.35f,1.5f,-2.15f)); float top=(h+br)*sqrtf(mx(1-powf(fabsf(q.z)/1.75f,2.6f),0)); float e=mx(box(q,V(2.35f,1.75f,1.70f),.2f),(q.y-top)*.62f); U(&d,&m,e,M_QUILT); }
      else { v3 q=sub(p,V(2.2f,1.52f,-2.2f)); U(&d,&m,box(q,V(1.6f,.16f,1.62f),.15f),M_QUILT); } }
    /* comodino e mappamondo */ U(&d,&m,box(sub(p,V(-5.0f,.85f,-2.6f)),V(.95f,.85f,.9f),.07f),M_WOOD); U(&d,&m,box(sub(p,V(-5.0f,1.1f,-1.68f)),V(.72f,.26f,.05f),.03f),M_WALL); U(&d,&m,sph(p,V(-5.0f,1.1f,-1.6f),.08f),M_BRASS);
    v3 q=sub(p,V(-5.0f,2.95f,-2.5f)); U(&d,&m,len(q)-.86f,M_GLOBE); U(&d,&m,cyl(sub(q,V(0,-1.18f,0)),.42f,.06f),M_BRASS); U(&d,&m,cap(q,V(0,-1.15f,0),V(0,-.95f,0),.08f,.08f),M_BRASS); { v3 r=inv(rz(-.4f),q); float a=hypotf(r.x,r.y)-1.0f; U(&d,&m,mx(hypotf(a,r.z)-.055f,-r.x-.15f),M_BRASS); }
    /* tappeto */ U(&d,&m,cyl(sub(p,V(.8f,.03f,1.4f)),2.3f,.04f),M_RUG); }
  *mat=m; return d; }
/* ---------- colori */
static v3 hsv(float h,float s,float v){ v3 c=V(cl(fabsf(fmodf(h*6,6)-3)-1),cl(2-fabsf(fmodf(h*6,6)-2)),cl(2-fabsf(fmodf(h*6,6)-4)));return mul(mix3(V(1,1,1),c,s),v); }
static v3 sky(v3 d){ float h=mx(d.y,0); v3 n=mix3(V(.075f,.11f,.27f),V(.018f,.028f,.10f),powf(h,.5f)); v3 u=mix3(V(1.0f,.56f,.36f),V(.24f,.20f,.46f),powf(cl(h*1.7f),.6f)); v3 c=mix3(n,u,dusk);
  float th=atan2f(d.x,-d.z)*34,ph=asinf(cl(d.y))*34; float ix=floorf(th),iy=floorf(ph),r=hash(ix,iy); if(r>.72f&&d.y>.02f){ float sx=ix+.25f+.5f*hash(ix+9,iy),sy=iy+.25f+.5f*hash(ix,iy+5),q=hypotf(th-sx,ph-sy); float b=cl(1-q/(.07f+.09f*(r-.72f)/.28f)); c=add(c,mul(V(.9f,.95f,1),b*(1-dusk)*(.65f+.35f*sinf(FT*.35f+r*300)))); }
  float a=acosf(mn(dot(d,moonD),1)); float R=.105f; if(moonk>0){ c=add(c,mul(V(.42f,.52f,.80f),moonk*(.55f*expf(-mx(a-R,0)*9)+.12f*expf(-a*2.2f)))); if(a<R){ v3 rt=nrm(crs(V(0,1,0),moonD)),up=crs(moonD,rt); float x=dot(d,rt)/R,y=dot(d,up)/R; float cr=0; static const float K[6][3]={{-.35f,.3f,.27f},{.3f,.45f,.18f},{.15f,-.1f,.3f},{-.4f,-.4f,.2f},{.5f,-.45f,.16f},{-.05f,-.65f,.13f}}; for(int i=0;i<6;i++)cr+=.12f*sm(K[i][2],K[i][2]*.6f,hypotf(x-K[i][0],y-K[i][1])); c=mix3(c,mul(V(1.f,.98f,.86f),1-cr),moonk*sm(1,.93f,hypotf(x,y))); } }
  return c; }
static const char*WM[18]={
"....................................",
"........##.######......####.........",
".######.##..###...#.################",
".#########..#....##################.",
"...########....#.################.#.",
"....######......#################.#.",
"....#####......##.#.###########.##..",
".....##.#.....#####.##########......",
"......##......########.##.###.......",
".......###....########..#..##.#.....",
".........####...######......##.#....",
".........#####...####.......####.##.",
".........####....###.#........####..",
".........###.....###.#......######..",
".........##.......#.........##..##..",
".........#.......................#.#",
"....................................",
"###################################."};
static const float LL[17][2]={{139,35},{110,25},{100,14},{104,13},{78,27},{35,30},{31,30},{24,38},{12,42},{2,49},{0,52},{13,53},{2,41},{-88,21},{-72,-13},{-74,41},{151,-34}};
static float gspin,glit;
static v3 facec(v3 q){ /* viso dipinto: q in coordinate della testa */ v3 c=V(1.0f,.80f,.65f); if(q.z<.1f)return c; float x=q.x,y=q.y; 
  for(int k=-1;k<=1;k+=2){ float ex=k*.36f,ey=-.13f; float bl=hypotf((x-k*.56f)/.17f,(y+.42f)/.10f); c=mix3(c,V(1,.52f,.46f),.55f*sm(1,.4f,bl)); float o=G.eye; 
    if(o>.18f){ float hh=.25f*o; float r=hypotf((x-ex)/.185f,(y-ey)/hh); if(r<1.0f){ c=V(1,1,1); float ix=x-ex-G.lx*.05f,iy=y-ey-G.ly*.06f; float ir=hypotf(ix/.135f,iy/.20f); if(ir<1){ c=mix3(V(.10f,.30f,.72f),V(.30f,.72f,.98f),cl(.5f-iy*3.2f)); if(hypotf(ix/.07f,iy/.11f)<1)c=V(.03f,.05f,.18f); } if(hypotf(ix+.05f,iy-.085f)<.052f||hypotf(ix-.05f,iy+.09f)<.028f)c=V(1.25f,1.25f,1.3f); }
      if(r>.93f&&r<1.22f&&y>ey+hh*.25f)c=V(.22f,.10f,.10f); if(r>=1&&r<1.10f)c=mix3(c,V(.35f,.16f,.14f),.7f); }
    else { float u=(x-ex)/.2f,yy=ey-.06f+(u*u)*.075f; if(fabsf(u)<1&&fabsf(y-yy)<.034f)c=V(.25f,.11f,.10f); }
    float u=(x-ex)/.2f,by=ey+.36f-u*u*.03f+G.brow*k*(x-ex)*.6f; if(fabsf(u)<.95f&&fabsf(y-by)<.024f)c=V(.62f,.38f,.16f); }
  { float my=-.50f,u=x/.13f; if(G.mouth==1){ if(fabsf(x)<.16f&&fabsf(y-(my-.03f+x*x*2.6f))<.024f)c=V(.55f,.16f,.16f); } else if(G.mouth==2){ if(fabsf(x)<.12f&&fabsf(y-(my+.0f-x*x*3))<.022f)c=V(.50f,.18f,.18f); } else if(G.mouth==3){ if(hypotf(x/.085f,(y-my)/.095f)<1)c=V(.48f,.10f,.13f); } else if(G.mouth==4){ if(y<my+.05f&&hypotf(x/.17f,(y-my-.05f)/.17f)<1)c=y<my-.05f?V(1,.5f,.5f):V(.5f,.10f,.13f); } else if(fabsf(u)<.8f&&fabsf(y-my)<.02f)c=V(.55f,.2f,.18f); }
  if(hypotf(x,(y+.30f)*1.3f)<.04f)c=V(.93f,.62f,.50f); return c; }
static v3 albedo(int m,v3 p,v3*em){ *em=V(0,0,0); switch(m){
  case M_SKIN: return V(1.f,.80f,.65f); case M_FACE: return facec(inv(J.H,sub(inv(G.R,sub(p,G.pos)),J.head)));
  case M_HAIR: { v3 q=inv(J.H,sub(inv(G.R,sub(p,G.pos)),J.head)); float s=.5f+.5f*sinf(atan2f(q.x,q.z)*17+q.y*2.5f); return mix3(V(1.f,.72f,.30f),V(.94f,.53f,.18f),.55f*s*s); }
  case M_RED: return V(.88f,.17f,.18f); case M_BLUE: return V(.17f,.35f,.80f); case M_SOCK: return V(.95f,.95f,.97f); case M_SHOE: return V(.48f,.26f,.13f); case M_BAND: return V(.15f,.55f,.90f); case M_BAG: return V(.55f,.33f,.17f); case M_METAL: return V(.80f,.85f,.92f); case M_GRIP: return V(.36f,.42f,.50f);
  case M_TILE: { float a=p.x/1.9f,b=p.z/1.5f; a+=.5f*(((int)floorf(b))&1); float g=mn(fabsf(a-roundf(a))*1.9f,fabsf(b-roundf(b))*1.5f); float h=hash(floorf(a+.5f),floorf(b+.5f)); return mul(V(.80f,.70f,.58f),g<.05f?.5f:.86f+.18f*h); }
  case M_WATER: return V(.10f,.22f,.42f); case M_SAIL: return V(.98f,.96f,.90f); case M_STONE: return V(.62f,.57f,.50f);
  case M_SAND: { v3 q=mul(sub(p,V(MX[5][0],gh(MX[5][0],MX[5][1])-.12f,MX[5][1])),1/MX[5][2]); float r=hypotf(q.x*.86f,q.z),a=atan2f(q.z,q.x*.86f)*4.6f,fl=q.y/.82f; float u=(a-floorf(a))-.5f,v=fl-floorf(fl); if(r>2.6f&&fl<3&&fabsf(u)<.27f&&v>.12f&&v<.55f+.27f*sqrtf(mx(1-u*u/.073f,0))){ *em=V(.95f,.52f,.16f); return V(.2f,.12f,.08f);} return V(.86f,.70f,.50f); }
  case M_SAND+100: { float r=p.y*1.7f; return mul(V(.96f,.74f,.46f),(r-floorf(r))<.16f?.8f:1.f); }
  case M_IRON: { float a=(p.x-p.z+p.y)*3.4f,b=(p.x+p.z-p.y)*3.4f; int l=mn(a-floorf(a),b-floorf(b))<.3f; *em=mul(V(1.f,.66f,.22f),l?.50f:.10f); float tw=hash(floorf(p.y*5),floorf(p.x*7)+floorf(FT/3)); if(tw>.95f)*em=V(1.3f,1.2f,.9f); return V(.55f,.38f,.24f); }
  case M_CLOCK: { v3 q=mul(sub(p,V(MX[4][0],gh(MX[4][0],MX[4][1])-.12f,MX[4][1])),1/MX[4][2]); float r=hypotf(q.x+1.6f,q.y-4.55f); if(q.z>.5f&&r<.50f){ float a=fabsf(q.x+1.6f); if(r>.43f||(a<.05f&&q.y>4.55f)||(fabsf(q.y-4.55f)<.045f&&q.x>-1.6f&&r<.3f)){return V(.1f,.08f,.06f);} *em=V(1.f,.93f,.68f); return V(1,1,.9f);} float a=q.x*3.2f,b=q.y*2.1f; float u=a-floorf(a),v=b-floorf(b); if(q.z>.45f&&u>.3f&&u<.7f&&v>.25f&&v<.8f&&q.y<4){ if(hash(floorf(a),floorf(b))>.45f)*em=V(.95f,.62f,.22f); return V(.25f,.18f,.10f);} return V(.80f,.62f,.36f); }
  case M_ROOF: return V(.27f,.33f,.42f); case M_MARBLE: return V(.97f,.93f,.90f); case M_MARBLE+100: { v3 q=mul(sub(p,V(MX[7][0],gh(MX[7][0],MX[7][1])-.12f,MX[7][1])),1/MX[7][2]); float x=fabsf(q.x); if(q.z>1.2f){ if(hypotf(x/.5f,mx(q.y-1.6f,0)/.55f)<1&&q.y>.6f){*em=V(.62f,.36f,.14f);return V(.35f,.25f,.22f);} float a=hypotf((x-1.05f)/.24f,mx(fmodf(q.y-.6f,.9f)-.45f,0)/.28f); if(a<1&&fmodf(q.y-.6f,.9f)>.12f)return V(.55f,.47f,.50f);} return V(.97f,.93f,.90f); }
  case M_FUJI: { v3 q=mul(sub(p,V(MX[8][0],gh(MX[8][0],MX[8][1])-.12f,MX[8][1])),1/MX[8][2]); float an=atan2f(q.x,q.z); return q.y>2.7f+.35f*sinf(an*8)+.18f*sinf(an*19)?V(.98f,.98f,1.f):V(.28f,.36f,.55f); }
  case M_GREEN: return V(.42f,.80f,.68f); case M_FIRE: *em=V(1.3f,.85f,.30f); return V(1,.8f,.3f);
  case M_LAND: { float n=sinf(p.x*.31f)+sinf(p.z*.43f+p.x*.13f)+.6f*sinf(p.x*.83f+1.7f*sinf(p.z*.4f)); int sea=n<-.75f&&p.z>-22; float gx=p.x*1.7f,gz=p.z*1.7f,ix=floorf(gx),iz=floorf(gz); if(!sea&&hash(ix,iz)>.86f){ float q=hypotf(gx-ix-.5f,(gz-iz-.5f)); *em=mul(V(1.f,.68f,.28f),1.1f*cl(1.2f-q*3.6f)*(.75f+.25f*sinf(FT*.3f+hash(iz,ix)*40))); } return sea?V(.10f,.24f,.46f):mix3(V(.17f,.33f,.23f),V(.24f,.42f,.27f),.5f+.5f*sinf(p.x*1.1f)*sinf(p.z*1.3f)); }
  case M_FLOOR: { float a=p.z/.7f,b=p.x/3.f+.37f*floorf(a); return mul(V(.58f,.38f,.23f),mn((a-floorf(a))*.7f,(b-floorf(b))*3)<.045f?.6f:.88f+.2f*hash(floorf(a),floorf(b))); }
  case M_WALL: { if(p.z>-1.75f&&p.x<-4&&p.y<1.7f&&p.x>-6.5f)return V(.72f,.48f,.28f); if(p.y<1.0f)return V(.86f,.84f,.88f); float a=(p.x+(((int)floorf(p.y/1.2f))&1)*.6f)/1.2f,b=p.y/1.2f; float q=hypotf(a-floorf(a)-.5f,b-floorf(b)-.5f); return q<.09f?V(.95f,.80f,.55f):V(.45f,.52f,.74f); }
  case M_WOOD: return mul(V(.62f,.40f,.23f),.92f+.08f*sinf(p.y*22+3*sinf(p.x*2))); case M_SHEET: return V(.95f,.95f,1.f); case M_PILLOW: return V(1.f,.97f,.93f);
  case M_QUILT: { float a=p.x/.8f,b=scn==3?-atan2f(p.y-.9f,p.z+2.15f)*2.2f:(p.z+p.y*.9f)/.8f; float x=a-floorf(a)-.5f,y=b-floorf(b)-.5f; int c=((int)floorf(a)+(int)floorf(b))&1; float r=hypotf(x,y),an=atan2f(y,x); static const float H[5]={.0f,.58f,.36f,.13f,.07f}; if(p.x<-.55f)return V(.97f,.97f,1.f); if(!c&&r<.30f){ int h=(int)(hash(floorf(a),floorf(b)+3)*4.99f); return r>.25f?V(1,1,1):hsv(H[h],.68f,.98f);} (void)an; return c?V(.22f,.38f,.76f):V(.28f,.46f,.84f); }
  case M_GLOBE: { v3 q=nrm(inv(mm(rx(.42f),rz(-.25f)),sub(p,V(-5.0f,2.95f,-2.5f)))); float la=asinf(q.y)*57.2958f,lo=atan2f(q.x,q.z)*57.2958f+gspin; lo=fmodf(lo+540+3600,360)-180; float cx=(lo+180)/10-.5f,cy=(90-la)/10-.5f; int ix=(int)floorf(cx),iy=(int)floorf(cy); float fx=cx-ix,fy=cy-iy,s=0; for(int j=0;j<2;j++)for(int i=0;i<2;i++){ int yy=iy+j<0?0:iy+j>17?17:iy+j,xx=(ix+i+36)%36; s+=(WM[yy][xx]=='#')*(i?fx:1-fx)*(j?fy:1-fy);} v3 c=s>.5f?V(.42f,.78f,.36f):V(.12f,.42f,.82f); if(la<-70||la>78)c=V(.95f,.97f,1.f); *em=mul(c,.13f); c=mul(c,.42f);
    if(s>.5f&&la>-58&&la<72){ float a=lo/5,b=la/5,ia=floorf(a),ib=floorf(b),h=hash(ia,ib); if(h>.45f){ float g=hypotf((a-ia-.5f)*cosf(la/57.3f),b-ib-.5f); *em=add(*em,mul(V(1.f,.72f,.28f),1.5f*sm(.32f,.12f,g)*sm(h*14,h*14+3,glit))); } }
    for(int i=0;i<17;i++){ float on=sm(i*.9f,i*.9f+2,glit); if(on<=0)continue; float a=LL[i][0]/57.2958f,b=LL[i][1]/57.2958f; float L0=lo/57.2958f,A0=la/57.2958f; float co=sinf(b)*sinf(A0)+cosf(b)*cosf(A0)*cosf(L0-a); float g=acosf(mn(co,1)); *em=add(*em,mul(V(1.f,.80f,.32f),on*(2.6f*sm(.115f,.06f,g)+.75f*expf(-g*8)))); } return c; }
  case M_FRAME: return V(.95f,.94f,.90f); case M_RUG: { float r=hypotf(p.x-.8f,p.z-1.4f); return ((int)(r*1.6f))&1?V(.92f,.46f,.38f):V(.98f,.84f,.60f); } case M_BRASS: return V(.86f,.66f,.30f); }
  return V(1,0,1); }
/* ---------- bolle: sfere trasparenti con il riflesso, se serve con gli occhi */
typedef struct { v3 c; float r,h,s,face,al; v3 f; float el,er; int mo; } Bubble; static Bubble Q[64]; static int nq;
static v3 bubshade(Bubble*b,v3 ro,v3 rd,float t,v3 bg){ v3 p=add(ro,mul(rd,t)),n=nrm(sub(p,b->c)); float nv=mx(-dot(n,rd),0),fr=powf(1-nv,2.6f); v3 tint=mix3(hsv(b->h,b->s,1.f),hsv(fmodf(b->h+.35f*nv+.9f,1),b->s*.7f,1.f),.35f); v3 c=mix3(bg,mul(tint,.35f+.65f*mx(moonk,dusk)*.9f),b->al*(.13f+.77f*fr)); 
  v3 H=nrm(sub(Ld,rd)); float s=powf(mx(dot(n,H),0),b->r<.2f?14:b->face>0?90:b->r>1?260:60); c=add(c,mul(V(1,1,1),(b->face>0?.55f:1.f)*s*mn(b->al*1.5f,1))); v3 H2=nrm(sub(V(-Ld.x,-Ld.y*.6f,Ld.z),rd)); c=add(c,mul(tint,.30f*powf(mx(dot(n,H2),0),26)*b->al)); if(nv<.24f)c=mix3(c,mul(tint,.62f),.55f*b->al);
  if(b->face>0){ v3 f=nrm(b->f),r=nrm(crs(V(0,1,0),f)),u=crs(f,r); float x=dot(n,r),y=dot(n,u); if(dot(n,f)>0){ v3 k=V(.04f,.07f,.22f); for(int i=-1;i<=1;i+=2){ float e=i<0?b->el:b->er,ex=i*.30f,ey=.10f; if(e>.25f){ if(hypotf((x-ex)/.13f,(y-ey)/(.23f*e))<1){ c=mix3(c,k,b->face); if(hypotf(x-ex+.035f,y-ey-.08f*e)<.058f)c=mix3(c,V(1,1,1),b->face); } } else { float v=(x-ex)/.19f; if(fabsf(v)<1&&fabsf(y-(ey+.09f-v*v*.13f))<.052f)c=mix3(c,k,b->face); } if(hypotf((x-i*.52f)/.13f,(y+.13f)/.08f)<1)c=mix3(c,V(1.f,.50f,.60f),.6f*b->face); }
      if(b->mo==1){ if(fabsf(x)<.17f&&fabsf(y-(-.20f+x*x*4))<.05f)c=mix3(c,k,b->face); } else if(b->mo==2){ if(fabsf(x)<.13f&&fabsf(y+.22f-.03f*sinf(x*40))<.045f)c=mix3(c,k,b->face);} else if(b->mo==3){ if(y<-.13f&&hypotf(x/.17f,(y+.13f)/.2f)<1)c=mix3(c,V(.65f,.12f,.25f),b->face); } } }
  return c; }
static float shadow(v3 p,v3 l,float tm){ float t=.06f,s=1,kk=scn==1?22:9; int m; shd=1; for(int i=0;i<70&&t<tm;i++){ float d=map(add(p,mul(l,t)),&m); s=mn(s,kk*d/t); if(s<.02f){shd=0;return 0;} t+=mn(mx(d*.55f,.035f),.45f); } shd=0; return s*s*(3-2*s); }
static v3 trace(v3 ro,v3 rd,int depth){ float t=.05f,far=scn==0?90:scn==1?75:26; int m=0; float d=0; int hit=0; for(int i=0;i<260&&t<far;i++){ d=map(add(ro,mul(rd,t)),&m); if(d<.0012f*t+.0005f){hit=1;break;} t+=d*.92f; }
  v3 c; if(!hit){ c=sky(rd); t=1e9f; } else { v3 p=add(ro,mul(rd,t)); int k; float e=.0012f*t+.0012f; v3 a=V(1,-1,-1),b=V(-1,-1,1),q=V(-1,1,-1),w=V(1,1,1); v3 n=nrm(add(add(mul(a,map(add(p,mul(a,e)),&k)),mul(b,map(add(p,mul(b,e)),&k))),add(mul(q,map(add(p,mul(q,e)),&k)),mul(w,map(add(p,mul(w,e)),&k)))));
    v3 em,al=albedo(m,p,&em); if(m==M_WATER){ n=nrm(V(.05f*sinf(p.x*2.1f+FT*.12f+sinf(p.z*1.3f)),1,.10f*sinf(p.z*3.1f+FT*.2f+p.x*.4f))); }
    float nl=dot(n,Ld),sh=nl>0?shadow(add(p,mul(n,.02f)),Ld,scn==1?14:12):0; if(m==M_QUILT||m==M_FUJI)sh=.6f+.4f*(m==M_FUJI?1:sh); if(m==M_FACE)sh=.72f+.28f*sh; else if(m<=M_BAG)sh=.25f+.75f*sh; float lit=sm(m==M_FACE?-.45f:-.05f,m==M_FACE?.35f:.55f,nl)*sh; float ao=cl(.35f+.65f*map(add(p,mul(n,.28f)),&k)/.28f);
    v3 L=mul(amb,ao*(.72f+.28f*n.y)); L=add(L,mul(Lc,lit)); if(Pc.x+Pc.y+Pc.z>0&&m!=M_GLOBE){ v3 v=sub(Pp,p); float r=len(v); L=add(L,mul(Pc,mx(dot(n,v)/r*.7f+.3f,0)*ao/(1+r*r*.16f))); }
    c=add(had(al,L),em); float nv=mx(-dot(n,rd),0); if(m<=M_FACE&&m!=M_FACE)c=mul(c,nv<.28f?.42f:1); if(m==M_FACE&&nv<.2f)c=mul(c,.5f); if(m<=M_FACE)c=add(c,mul(Lc,.32f*powf(1-nv,3)*cl(dot(n,Ld)+.6f))); if(m==M_METAL||m==M_BRASS)c=add(c,mul(Lc,.8f*powf(mx(dot(n,nrm(sub(Ld,rd))),0),24)));
    if(m==M_HAIR)c=add(c,mul(Lc,.20f*sm(.90f,.98f,dot(n,nrm(sub(Ld,rd))))*lit));
    if(m==M_WATER&&depth<1){ v3 r=sub(rd,mul(n,2*dot(rd,n))); c=mix3(c,trace(add(p,mul(n,.05f)),r,1),.62f); }
    if(fogk>0)c=mix3(c,fogc,1-expf(-powf(t*fogk,2))); }
  /* bolle dalla piu' lontana alla piu' vicina */ float T[64];int id[64],n=0; for(int i=0;i<nq;i++){ v3 o=sub(ro,Q[i].c); float b=dot(o,rd),D=b*b-dot(o,o)+Q[i].r*Q[i].r; if(D<0)continue; float s=-b-sqrtf(D); if(s<.05f||s>t)continue; int j=n++; while(j&&T[j-1]<s){T[j]=T[j-1];id[j]=id[j-1];j--;} T[j]=s;id[j]=i; } for(int i=0;i<n;i++)c=bubshade(Q+id[i],ro,rd,T[i],c);
  return c; }
/* ---------- regia: tutto dipende dal fotogramma f */
enum{ F_POP=16,F_SIT=66,F_BUB=150,F_TOUCH=212,F_GROW=296,F_FLY=352,F_ROOM=472,F_GLOBE=512,F_BED=552,F_END=630 };
static v3 ct; static float fov,wh; static const v3 I={0,0,0};
static Bubble bub(v3 c,float r,float h,float s){ Bubble b={c,r,h,s,0,1,V(0,0,1),1,1,0}; return b; }
static void stand(void){ G=(Girl){I,ry(0),V(0,1.12f,0),0,0,0,0,0,V(-.62f,1.05f,.2f),V(.62f,1.05f,.2f),V(-.22f,.16f,0),V(.22f,.16f,0),V(0,-1,0),1,0,0,0,0,0,0,1,0,V(0,1,0)}; }
static void director(int f){ FT=f; nq=0; gon=1; Pc=I; Pp=I; fogk=0; wh=0; dusk=0; moonk=1; gspin=glit=0; fov=.62f; stand();
  if(f<F_FLY){ scn=0; dusk=1-sm(30,92,f); moonk=1-dusk; moonD=nrm(V(.20f,.33f,-1)); Ld=nrm(mix3(V(.55f,.8f,.75f),V(.42f,.66f,.80f),1-dusk)); Lc=mix3(V(.86f,.92f,1.16f),V(1.10f,.78f,.58f),dusk); amb=mix3(V(.17f,.19f,.36f),V(.50f,.40f,.50f),dusk); fogk=.012f; fogc=mix3(V(.05f,.08f,.21f),V(.75f,.42f,.40f),dusk);
    G.R=ry(.22f); float lo=sm(F_POP+16,F_POP+42,f),si=sm(F_SIT,F_SIT+20,f); 
    /* rampino in alto, poi giu', poi posato a terra */
    G.gun=1; G.hR=mix3(V(.80f,2.62f,.55f),V(.62f,1.02f,.32f),lo); G.hL=mix3(V(-.55f,1.25f,.45f),V(-.60f,1.05f,.15f),lo); G.gd=mix3(V(.12f,1,.02f),V(.25f,-.55f,.6f),lo); G.hp=mix(-.55f,.10f,lo)+.28f*sm(F_POP+44,F_POP+50,f); G.mouth=f<F_POP+20?4:0; G.ly=f<F_POP+16?.6f:-.3f; G.eye=f>F_POP+44&&f<F_POP+56?.0f:1; if(f>=F_POP&&f<F_POP+5)G.eye=.0f; G.tail=.15f*sinf(f*.12f)+.5f*sm(F_POP-1,F_POP+3,f)*(1-sm(F_POP+4,F_POP+16,f));
    if(f<F_POP){ Bubble b=bub(V(.95f,5.75f+.12f*sinf(f*.3f),.35f),.78f,.0f,.85f); b.al=1.15f; Q[nq++]=b; }
    if(f>=F_POP-6&&f<F_POP+10){ /* catena */ v3 a=add(G.pos,ap(G.R,add(G.hR,V(.1f,1.4f,0)))); float k=f<F_POP?sm(F_POP-6,F_POP,f):1-sm(F_POP+1,F_POP+10,f); v3 e=V(.95f,mix(a.y,5.2f,k),.35f); for(int i=0;i<16;i++){ Bubble q=bub(mix3(a,e,i/15.f),i==15?.15f:.06f,.58f,.1f); q.al=1.6f; Q[nq++]=q; } }
    if(f>=F_POP&&f<F_POP+26){ int u=f-F_POP; for(int i=0;i<34;i++){ float a=hash(i,1)*6.283f,e=(hash(i,2)-.35f)*2.2f,s=.10f+.16f*hash(i,3); Bubble q=bub(V(.95f+cosf(a)*(.6f+u*s),5.8f+e*(.4f+u*.09f)-.011f*u*u,.35f+sinf(a)*(.5f+u*s*.8f)),(.06f+.12f*hash(i,4))*(1-u/27.f),.0f+.04f*hash(i,5),.7f); if(q.c.y>.05f){q.al=1.5f;Q[nq++]=q;} } wh=u<2?.55f-.25f*u:0; }
    cam=V(1.2f,1.7f,9.6f); ct=V(.4f,3.45f,0); fov=.60f; float dw=sm(F_POP+8,F_POP+48,f); ct=mix3(ct,V(.1f,2.35f,0),dw); cam=mix3(cam,V(.9f,2.1f,8.4f),dw);
    if(f>=F_SIT-4){ G.hip=mix3(V(0,1.12f,0),V(0,.40f,-.15f),si); G.fL=mix3(V(-.22f,.16f,0),V(-.32f,.17f,.72f),si); G.fR=mix3(V(.22f,.16f,0),V(.30f,.17f,.80f),si); G.skirt=mix3(V(0,-1,0),V(0,-.35f,.9f),si); G.lean=.55f*sinf(si*3.1416f)*.7f+.10f*si; if(si>.55f)G.gun=2,G.gd=V(-.25f,.0f,1); 
      G.hR=mix3(V(.62f,1.02f,.32f),V(.50f,.62f,.62f),si); G.hL=mix3(V(-.60f,1.05f,.15f),V(-.50f,.62f,.62f),si); float br=sinf(f*.13f)*.02f; G.hip.y+=br*.5f; G.hp=mix(.38f,.20f,si)+br;
      float mo=sm(F_SIT+34,F_SIT+48,f)*(1-sm(F_BUB+4,F_BUB+16,f)); G.hy=-.50f*mo; G.hp-=.42f*mo; G.eye=f<F_SIT+24?.74f:.88f; G.lx=-.6f*mo; G.ly=.2f+.5f*mo; G.mouth=mo>.5f?0:2; G.brow=-.75f; if(f>F_SIT+26&&f<F_SIT+34)G.eye=0; 
      float cz=sm(F_SIT+6,F_SIT+44,f); cam=mix3(cam,V(.75f,1.95f,5.55f),cz); ct=mix3(ct,V(.32f,1.98f,0),cz); fov=mix(.60f,.62f,cz); }
    if(f>=F_BUB){ float u=f; /* arriva timida: scende, esita, torna un po' indietro */ v3 hand=V(1.38f,1.34f,.72f); v3 P[6]={V(3.6f,4.2f,.4f),V(2.2f,3.0f,.8f),V(2.6f,3.15f,.6f),V(1.75f,2.45f,1.0f),V(1.95f,2.5f,.9f),add(hand,V(.02f,.47f,0))}; float K[6]={F_BUB,F_BUB+18,F_BUB+28,F_BUB+42,F_BUB+50,F_TOUCH}; v3 c=P[5]; for(int i=0;i<5;i++)if(u<K[i+1]){ c=mix3(P[i],P[i+1],sm(K[i],K[i+1],u)); break; } c.y+=.05f*sinf(u*.25f);
      float ha=sm(F_BUB+26,F_BUB+44,f),th=sm(F_TOUCH+14,F_TOUCH+30,f)*(1-sm(F_TOUCH+50,F_TOUCH+62,f)); G.R=ry(.22f); G.hL=G.hL; /* la mano che la accoglie e' quella a destra nell'immagine */
      v3 hl=inv(G.R,hand); G.hR=mix3(G.hR,hl,ha); G.hy=mix(G.hy,.42f,sm(F_BUB+6,F_BUB+18,f)); G.hp=mix(G.hp,.16f,sm(F_BUB+30,F_BUB+50,f)); G.lx=.7f; G.ly=mix(.5f,-.45f,sm(F_BUB+10,F_BUB+55,f)); G.eye=1; G.mouth=f<F_TOUCH?3:0; G.brow=0; if(f<F_BUB+8)G.eye=.9f;
      /* l'altra mano si avvicina col dito, poi si ferma */ G.twist=.45f*th; v3 near=inv(G.R,add(c,V(-.78f,-.30f,.40f))); G.hL=mix3(G.hL,near,th*.98f); if(th>.05f)G.finger=1; int sm2=f>F_TOUCH+46; if(f>=F_TOUCH+12&&!sm2){ G.mouth=2; G.brow=.55f; G.eye=.8f; } if(sm2){ G.mouth=f>F_TOUCH+58?1:0; if(f>F_TOUCH+46&&f<F_TOUCH+51)G.eye=0; }
      Bubble b=bub(c,.40f,.54f,.55f); b.face=1; b.al=1.7f; b.f=V(-.25f,.0f,1); b.mo=1; b.el=b.er=1; if(th>.35f&&!sm2){ b.mo=2; b.c.x+=.02f*sinf(f*2.6f); b.r*=.93f; b.el=b.er=f<F_TOUCH+34?1.1f:.2f; } if(sm2)b.mo=f>F_TOUCH+56?3:1; if(f%47<3&&f<F_TOUCH)b.el=b.er=0; 
      cam=mix3(cam,V(.35f,2.05f,5.3f),sm(F_BUB+20,F_BUB+60,f)); ct=mix3(ct,V(.62f,1.95f,.2f),sm(F_BUB+20,F_BUB+60,f));
      if(f>=F_GROW){ float g=sm(F_GROW,F_GROW+22,f),up=powf(cl((f-F_GROW-24)/32.f),2)*9; b.c=mix3(b.c,V(.05f,1.62f,.1f),g); b.c.y+=up; b.r=mix(.40f,2.5f,g)*(1+.03f*sinf(f*.7f)*g); b.face=1-sm(F_GROW+6,F_GROW+16,f); b.al=mix(1.7f,.85f,g); G.pos.y=up+.25f*sm(F_GROW+16,F_GROW+28,f); G.hy*=1-g; G.hp=mix(G.hp,.1f,g); G.mouth=g>.3f?4:3; G.lx=0; G.ly=0; if(f>F_GROW+16)G.gun=0; G.hR=mix3(G.hR,V(1.05f,1.35f,.5f),g); G.hL=mix3(G.hL,V(-1.05f,1.35f,.5f),g); cam=mix3(cam,V(.5f,2.2f,9.8f),sm(F_GROW,F_GROW+26,f)); ct=mix3(ct,V(.1f,1.9f+up*.72f,0),sm(F_GROW,F_GROW+26,f)); cam.y+=up*.25f; }
      Q[nq++]=b; } }
  else if(f<F_ROOM){ scn=1; float u=f-F_FLY,k=u/(F_ROOM-F_FLY),x=-13+92*k; moonD=nrm(V(.20f,.165f,-1)); Ld=nrm(V(-.35f,.62f,.75f)); Lc=V(.88f,.94f,1.14f); amb=V(.18f,.21f,.40f); fogk=.0165f; fogc=V(.075f,.11f,.27f);
    v3 c=V(x,6.9f+.35f*sinf(u*.09f)+4*powf(1-cl(u/16),2),.5f); cam=V(x+1.4f+1.2f*sinf(u*.02f),8.2f,14.5f); ct=V(x+1.4f,5.6f,-3); fov=.58f; G.pos=add(c,V(.15f,-1.55f,0)); G.R=ry(.45f+.15f*sinf(u*.05f)); G.hip=V(0,.42f,-.1f); G.fL=V(-.34f,.25f,.62f); G.fR=V(.28f,.12f,.70f); G.skirt=V(0,-.45f,.85f); G.hR=V(.80f,1.15f,.75f); G.hL=V(-.78f,1.2f,.72f); G.hy=.35f*sinf(u*.055f); G.hp=.22f; G.ly=-.5f; G.lx=sinf(u*.055f); G.mouth=(int)(u/30)&1?1:4; if((int)u%40<3)G.eye=0; G.tail=.5f+.15f*sinf(u*.25f); G.lean=.12f;
    Bubble b=bub(c,2.5f*(1+.012f*sinf(u*.4f)),.54f,.55f); b.al=.85f; Q[nq++]=b; for(int i=0;i<9;i++){ float v=fmodf(u*.9f+i*7,40); Bubble q=bub(V(x-2.2f-v*.22f,c.y-.8f+1.6f*hash(i,3)+.2f*sinf(v*.3f+i),c.z+1-2*hash(i,7)),.07f+.12f*hash(i,9)*(1-v/40),.54f,.5f); Q[nq++]=q; } }
  else { v3 gp=V(-5.0f,2.95f,-2.5f); moonD=nrm(V(.27f,.12f,-1)); Ld=nrm(V(.34f,.62f,.55f)); Lc=V(.42f,.48f,.70f); amb=V(.21f,.22f,.36f); Pp=add(gp,V(.45f,.35f,1.35f)); gspin=48+(f-F_GLOBE-24)*1.1f; glit=(f-F_ROOM-14)*.55f; Pc=mul(V(1.35f,.92f,.46f),.35f+.65f*sm(F_ROOM+14,F_GLOBE,f)); G.bag=1;
    if(f<F_BED){ scn=2; float u=f-F_ROOM,dn=sm(0,20,u),sh=sm(22,31,u); G.pos=mix3(V(2.3f,3.1f,-.3f),V(.3f,1.16f,-1.15f),dn); G.pos.y+=.0f; G.R=ry(-.25f); G.hip=V(0,.42f,-.1f); G.fL=mix3(V(-.34f,.25f,.62f),V(-.24f,-.35f,.72f),dn); G.fR=mix3(V(.28f,.12f,.70f),V(.26f,-.32f,.74f),dn); G.skirt=V(0,-.35f,.9f); G.hR=V(.55f,.72f,.55f); G.hL=V(-.55f,.72f,.55f); G.hy=-.55f*sm(24,34,u); G.lx=-.6f*sm(24,34,u); G.mouth=u<24?1:4; G.tail=.4f*(1-dn);
      Bubble b=bub(add(G.pos,V(0,1.50f,0)),2.45f,.54f,.55f); b.al=.85f; b.c=mix3(b.c,V(1.9f,3.7f,-.6f),sh); b.r=mix(2.45f,.42f,sh); b.face=sm(.7f,1,sh); b.f=V(-.3f,0,1); b.mo=1; b.c.y+=.06f*sinf(f*.25f); Q[nq++]=b; float z=sm(F_GLOBE-F_ROOM-8,F_GLOBE-F_ROOM+20,u); cam=mix3(V(-.6f,4.2f,10.2f),V(-4.2f,3.5f,1.9f),z); ct=mix3(V(-.7f,2.65f,-2),V(-4.75f,2.85f,-2.5f),z); fov=.62f; }
    else { scn=3; float u=f-F_BED; glit=99; m3 R={V(0,1,0),V(-1,0,0),V(0,0,1)}; G.R=R; G.pos=V(.92f,2.42f,-1.72f); G.bag=0; G.hip=V(0,1.12f,0); G.hy=0; G.hp=.02f; G.hr=-.10f; G.eye=0; G.mouth=1; G.tail=-.1f; G.hL=V(-.30f,1.75f,.95f); G.hR=V(.05f,1.55f,.9f); G.fL=V(-.1f,.1f,-.1f); G.fR=V(.12f,.1f,-.1f); Pp=V(-3.9f,4.0f,.6f); Pc=V(1.25f,.86f,.48f);
      cam=mix3(V(-.9f,3.9f,5.4f),V(-.85f,3.75f,4.7f),sm(0,70,u)); ct=V(-.95f,3.05f,-2); fov=.62f; v3 c=V(1.15f,3.62f+.09f*sinf(u*.16f),-.9f); Bubble b=bub(c,.50f,.54f,.55f); b.face=1; b.al=1.6f; b.f=V(-.35f,.02f,1); b.mo=1; float w=(u>=38&&u<58); if(u>14&&u<17)b.el=b.er=0; if(u<30)b.f=V(-.75f,-.25f,.8f); if(w){ b.er=0; b.mo=3; b.r*=1+.05f*sinf((u-38)*.8f)*expf(-(u-38)*.15f); } Q[nq++]=b; } }
  rig(); }
int main(int c,char**v){ int a=atoi(v[1]),e=atoi(v[2]),st=atoi(v[3]); int SS=getenv("SS")?atoi(getenv("SS")):2,W=240,H=160; for(int f=a;f<e;f+=st){ director(f); v3 fw=nrm(sub(ct,cam)),rt=nrm(crs(fw,V(0,1,0))),up=crs(rt,fw); char n[300]; sprintf(n,"%s/%04d.ppm",v[4],f); FILE*o=fopen(n,"wb"); fprintf(o,"P6 %d %d 255\n",W,H);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){ v3 s=I; for(int j=0;j<SS;j++)for(int i=0;i<SS;i++){ float X=(x+(i+.5f)/SS-120)/80*fov*.62f,Y=(80-(y+(j+.5f)/SS))/80*fov*.62f; v3 q=trace(cam,nrm(add(fw,add(mul(rt,X),mul(up,Y)))),0); s=add(s,V(mn(q.x,1),mn(q.y,1),mn(q.z,1))); } s=mul(s,1.f/(SS*SS)); s=mix3(s,V(1,1,1),wh); unsigned char b[3]={255*powf(cl(s.x),.80f),255*powf(cl(s.y),.80f),255*powf(cl(s.z),.80f)}; fwrite(b,1,3,o); } fclose(o); } }
