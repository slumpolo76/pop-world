/* POP! Around the World: tutto il gioco. Posizioni in virgola fissa 24.8, pixel dello schermo. */
#include "game.h"
#include "assets.h"
#include "intro.h"
#include "music.h"
#include "finale.h"
#define R16(a) (*(volatile u16*)(0x4000000+(a)))
#define R32(a) (*(volatile u32*)(0x4000000+(a)))
#define PALB ((volatile u16*)0x5000000)
#define PALO ((volatile u16*)0x5000200)
#define SCR(n) ((volatile u16*)(0x6000000+(n)*0x800))
#define EW __attribute__((section(".ewram")))
enum{ K_A=1,K_B=2,K_SEL=4,K_START=8,K_RS=16,K_LS=32,K_U=64,K_D=128,K_R=256,K_L=512 };
typedef struct { s32 x,y,vx,vy; u8 on,sz,col,safe; } Bub;
typedef struct { s32 x,y,vy; s16 t; u8 on,kind; } Item;
typedef struct { s16 x,base; s32 y; s16 stick; u8 on,w; } Shot;
typedef struct { s32 x,y,vx,vy; s16 t; u8 kind,col,sz; } Fx;            /* kind 1 scoppio, 2 mattone, 3 vetro, 4 lampo */
#define NB 48
#define NS 8
#define NI 6
#define NF 24
static struct {
  s32 state,t,level,lives,score,hi,time,tsub;
  s32 x,y,vy,face,frame,hurtinv,climb,air,duck,slide,shoot,anim,idle;
  s32 weapon,shield,star,stop,dyna,cool,combo,nsplit,paused,bonus;
  s32 lastsz,elapsed,upmask,flyk,flyx,flydir,flyt,seed,slow,nodrop;
} g;
u32 dbg[4]; static Bub B[NB]; static Item I[NI]; static Shot S[NS]; static Fx X[NF]; static s16 spring[4]; static u8 M[18*30];
static u16 oam[128*4]; static int no; static u32 rng=12345; static int kn,kp,kh; static int ptile,ban=-1,banload=-1; static s32 fadev;
static const s16 RAD[5]={24,16,12,8,4}, VB[5]={623,675,590,515,452};   /* salita del centro: 76,89,68,52,40 pixel: radice(2*GRAV*altezza*256) */
static const s16 PTS[5]={50,50,100,150,200};
static const s32 LIFEAT[]={20000,100000};                              /* soglie di punteggio per le vite extra */
#define GRAV 10
static const s16 VXB[5]={200,230,282,333,384};                          /* specifiche: 0.9 1.1 1.3 1.5 pixel per fotogramma */
#define LVSPEED(l) ((l)<40?46+(l)*54/40:100)                                /* percentuale: 46 al livello 1, 100 dal 41 */
static u32 rnd(void){ rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return rng; }
static void dma(const void*s,u32 d,u32 n){ R32(0xD4)=(u32)s; R32(0xD8)=d; R32(0xDC)=0x84000000|(n/4); }
static int iabs(int a){return a<0?-a:a;}

/* ---------- suoni (canali PSG) */
static struct{const u16*p;s16 t;} jing;
static void sq1(int sweep,int env,int f){ R16(0x60)=sweep; R16(0x62)=env; R16(0x64)=0x8000|f; }
static void sq2(int env,int f){ R16(0x68)=env; R16(0x6C)=0x8000|f; }
static void noise(int env,int f){ R16(0x78)=env; R16(0x7C)=0x8000|f; }
enum{ SN_SHOT,SN_POP,SN_ITEM,SN_BRK,SN_DIE,SN_CLR,SN_SPR,SN_PEW,SN_START,SN_TICK,SN_CLANK };
#define N_C5 1546
#define N_E5 1650
#define N_G5 1714
#define N_C6 1797
#define N_G4 1379
static const u16 J_CLR[]={N_C5,7,N_E5,7,N_G5,7,N_C6,14,N_G5,7,N_C6,24,0}, J_DIE[]={N_G5,8,N_E5,8,N_C5,8,N_G4,20,0}, J_IT[]={N_E5,4,N_G5,4,N_C6,8,0}, J_ST[]={N_C5,6,N_G5,6,N_C6,14,0};
static void snd(int s){ switch(s){
  case SN_SHOT: noise(0x9100,0x23); sq1(0x16,0x8180,1500); break;
  case SN_POP: sq1(0x15,0xC240,1300+(rnd()&127)); noise(0x7100,0x31); break;
  case SN_BRK: noise(0xC200,0x54); break;
  case SN_CLANK: sq1(0,0x8100,1900); break;
  case SN_SPR: sq1(0x17,0xB280,1000); break;
  case SN_PEW: noise(0x7100,0x32); break;
  case SN_TICK: sq2(0x7100,1850); break;
  case SN_ITEM: jing.p=J_IT;jing.t=0; break;
  case SN_START: jing.p=J_ST;jing.t=0; break;
  case SN_DIE: jing.p=J_DIE;jing.t=0; noise(0xA300,0x45); break;
  case SN_CLR: jing.p=J_CLR;jing.t=0; break; } }
static void sndstep(void){ if(!jing.p)return; if(jing.t>0){jing.t--;return;} if(!*jing.p){jing.p=0;return;} sq2(0xB380,jing.p[0]); jing.t=jing.p[1]; jing.p+=2; }

/* ---------- schermo */
static int fidx(int c){ if(c==' ')return 0; const char*f=FONTSET; for(int i=0;f[i];i++)if(f[i]==c)return i+1; return 0; }
static void txt(int x,int y,const char*s,int pal,int bg){ volatile u16*m=SCR(30)+y*32+x; while(*s)*m++=(bg?T_FONTB:T_FONT)+fidx(*s++)|pal<<12; }
static void num(int x,int y,int v,int n,int bg){ char b[12]; b[n]=0; for(int i=n-1;i>=0;i--){b[i]='0'+v%10;v/=10;} txt(x,y,b,14,bg); }
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
static void ctxt(int y,const char*s,int pal){ txt((30-slen(s))/2,y,s,pal,0); }
static void btxt(int y,const char*s,int pal){ int n=slen(s),x=(30-n)/2; txt(x-1,y," ",pal,1); txt(x,y,s,pal,1); txt(x+n,y," ",pal,1); }
static void clrtxt(void){ for(int i=0;i<640;i++)SCR(30)[i]=0; }
static void drawcell(int i){ int c=M[i],t=0,p=0; if(c>=4){ int q=c&3; switch(c&~3){ case C_STONE:t=1+q;p=11;break; case C_SPIKE:t=5+q;p=11;break; case C_LADDER:t=9+q;p=12;break; case C_BRICK:case C_BRICKUP:t=13+q;p=12;break; case C_GLASS:t=17+q;p=13;break; case C_CRACK:t=21+q;p=13;break; case C_THIN:t=T_THIN+q;p=13;break; case C_THIN1:t=T_THIN;p=13;break; } }
  SCR(29)[i/30*32+i%30]=t|p<<12; }
static int nodark;
static void loadpic(int n){ static const u32*const T[]={PICLIST}; const u32*p=T[n]; if(!nodark){R16(0x50)=0xFF;R16(0x54)=16;} dma(p,0x5000000,352); dma((const u8*)p+352,0x6000000,38400); }
static void hudbase(void){ for(int i=0;i<30;i++){SCR(30)[18*32+i]=T_LINE|14<<12;SCR(30)[19*32+i]=T_FONTB|14<<12;}  }
static void hud(void){ num(0,19,g.score,6,1); txt(6,19," HI",15,1); num(9,19,g.hi,6,1); txt(15,19," S",15,1); num(17,19,g.level+1,2,1); if(g.level<9)txt(17,19," ",15,1); txt(19,19," ",15,1);
  txt(20,19,"T",15,1); num(21,19,g.time,3,1); char b[3]={'x','0'+(g.lives>9?9:g.lives),0}; txt(26,19,b,14,1); }
static void spr(int x,int y,int tile,int shape,int size,int pal,int fl){ if(no>=128||x<=-64||x>=240||y<=-64||y>=160)return; u16*o=oam+no++*4; o[0]=(y&255)|shape<<14|((fl&2)?0x400:0); o[1]=(x&511)|((fl&1)?0x1000:0)|size<<14; o[2]=tile|pal<<12|((fl&4)?0:1<<10); }
static void sprA(int x,int y,int tile,int pal,int m){ if(no>=128)return; u16*o=oam+no++*4; o[0]=(y&255)|0x100; o[1]=(x&511)|m<<9|2<<14; o[2]=tile|pal<<12|1<<10; }

/* ---------- mappa */
static int cell(int px,int py){ if(px<0||px>=240)return C_STONE; if(py<0)return 0; int cy=py>>3; if(cy>17)return C_STONE; return M[cy*30+(px>>3)]; }
static int solid(int c){ c&=~3; return c==C_STONE||c>=C_BRICK; }
static int freebox(int x,int y,int h){ for(int yy=y-h;yy<y;yy+=7){ if(solid(cell(x-5,yy))||solid(cell(x+4,yy)))return 0; } return !solid(cell(x-5,y-1))&&!solid(cell(x+4,y-1)); }
static int laddertop(int x,int y){ return !(y&7)&&(cell(x,y)&~3)==C_LADDER&&(cell(x,y-1)&~3)!=C_LADDER; }
static int ground(int x,int y){ return solid(cell(x-5,y))||solid(cell(x+4,y))||laddertop(x-3,y)||laddertop(x+3,y); }
/* Punto solido piu' vicino al centro della bolla: dice da che lato e' l'urto. 0 niente, 1 sopra un piano, 2 sotto, 3 parete a sinistra, 4 parete a destra */
static int bubhit(s32 X8,s32 Y8,int r){ int x=X8>>8,y=Y8>>8,best=r*r,res=0;
  for(int cy=(y-r)>>3;cy<=(y+r-1)>>3;cy++)for(int cx=(x-r)>>3;cx<=(x+r-1)>>3;cx++){ if(cy<0||cy>16||cx<0||cx>29||!solid(M[cy*30+cx]))continue;
    int dx=x<cx*8?cx*8-x:x>cx*8+8?cx*8+8-x:0,dy=y<cy*8?cy*8-y:y>cy*8+8?cy*8+8-y:0,d=dx*dx+dy*dy; if(d<best){ best=d; res=!d?1:iabs(dy)>=iabs(dx)?(dy>0?1:2):(dx<0?3:4); } } return res; }
static void bubmove(Bub*b){ int r=RAD[b->sz]; b->x+=b->vx; b->vy+=GRAV; b->y+=b->vy;
  for(int k=0;k<2;k++){ int h=bubhit(b->x,b->y,r); if(!h)break; for(int i=0;i<16&&bubhit(b->x,b->y,r)==h;i++){ if(h==1)b->y=((b->y>>8)-1)<<8; else if(h==2)b->y=((b->y>>8)+1)<<8; else if(h==3)b->x=((b->x>>8)+1)<<8; else b->x=((b->x>>8)-1)<<8; }
    if(h==1){ if(b->vy>0)b->vy=-VB[b->sz]; } else if(h==2){ if(b->vy<0)b->vy=-b->vy/2; } else if(h==3)b->vx=iabs(b->vx); else b->vx=-iabs(b->vx); }
  if(b->x<r<<8){b->x=r<<8;b->vx=iabs(b->vx);} if(b->x>(240-r)<<8){b->x=(240-r)<<8;b->vx=-iabs(b->vx);}
  if(b->y>(136-r)<<8){b->y=(136-r)<<8;b->vy=-VB[b->sz];} if(b->y<r<<8){b->y=r<<8;if(b->vy<0)b->vy=0;} }
static void addfx(int k,s32 x,s32 y,s32 vx,s32 vy,int col,int sz){ for(int i=0;i<NF;i++)if(!X[i].kind){ X[i]=(Fx){x,y,vx,vy,0,k,col,sz}; return; } }
static void additem(s32 x,s32 y,int k){ for(int i=0;i<NI;i++)if(!I[i].on){ I[i]=(Item){x<2048?2048:x>232*256?232*256:x,y,-256,0,1,k}; return; } }
static void addscore(int n){ int a=g.score; g.score+=n; if(g.score>999999)g.score=999999; for(int i=0;i<(int)(sizeof LIFEAT/4);i++)if(a<LIFEAT[i]&&g.score>=LIFEAT[i]&&g.lives<9){g.lives++;snd(SN_ITEM);addfx(6,g.x,g.y-(44<<8),0,0,0,0);} if(g.score>g.hi)g.hi=g.score; }
static void points(s32 x,s32 y,int n,int mul){ addscore(n*mul); addfx(5,x,y,n*mul,0,mul,0); }   /* somma e mostra i punti a schermo */
static void oneup(s32 x,s32 y){ if(g.upmask!=g.level+1)additem(x,y,IT_1UP); }                 /* al massimo uno raccolto per livello */
static void drop(s32 x,s32 y){ static const u8 T[16]={IT_STOP,IT_SLOW,IT_SLOW,IT_SHLD,IT_SHLD,IT_DBL,IT_DBL,IT_VULC,IT_VULC,IT_STICK,IT_STICK,IT_DYNA,IT_STAR,IT_GM0,IT_GM0,IT_DBL}; int k=T[rnd()&15]; if(k==IT_GM0)k+=rnd()&3; additem(x,y,k); }
static void pop(int i,int pts){ Bub*b=B+i; int c=b->col,z=b->sz; s32 x=b->x,y=b->y; addfx(1,x,y,0,0,c,z); snd(SN_POP); g.nsplit++;
  if(pts){ if(z==g.lastsz)g.combo++; else g.combo=1; g.lastsz=z; points(x,y,PTS[z],g.combo>=4?8:g.combo==3?4:g.combo); }
  if(z<4){ int d=RAD[z+1]<<7, n=0; b->sz=z+1; b->x=x-d; int v=VXB[z+1]*LVSPEED(g.level)/100; b->vx=-v; b->vy=-390; b->safe=pts?14:40; for(int j=0;j<NB&&!n;j++)if(!B[j].on){ B[j]=*b; B[j].x=x+d; B[j].vx=v; n=1; } } else b->on=0;
  if(pts&&g.nsplit==LEVELS[g.level].upnth&&g.seed%4==0)oneup(x,y); else if(pts){ if(g.nsplit==3||++g.nodrop>6||rnd()%7==0){ g.nodrop=0; drop(x,y); } }   /* mai piu' di 6 scoppi senza un oggetto */ }
static void breakcell(int px,int py){ int i=(py>>3)*30+(px>>3),c=M[i],k=c&~3,q=c&3; if(k<C_BRICK)return; i-=(q&1)+(q>>1)*30; int thin=k>=C_THIN;
  for(int j=0;j<(k==C_THIN1?1:thin?2:4);j++){int a=i+(j&1)+(j>>1)*30; M[a]=0; drawcell(a);} snd(SN_BRK);   /* un colpo solo, come nelle specifiche */
  { s32 x=(i%30*8+8)*256,y=(i/30*8+8)*256; for(int j=0;j<4;j++)addfx(k==C_GLASS||thin?3:2,x+((j&1)?1000:-1000),y,(j&1)?200+j*40:-200-j*40,-500+j*90,0,0); points(x,y,k==C_GLASS||thin?500:100,1); if(k==C_BRICKUP)oneup(x,y); else if(thin&&rnd()%12==0)oneup(x,y); else if(rnd()%3==0)drop(x,y); } }

/* ---------- partita */
static void startlevel(void){ const Level*L=LEVELS+g.level; banload=-1; for(int i=0;i<NB;i++)B[i].on=0; for(int i=0;i<NI;i++)I[i].on=0; for(int i=0;i<NS;i++)S[i].on=0; for(int i=0;i<NF;i++)X[i].kind=0; for(int i=0;i<4;i++)spring[i]=0;
  for(int i=0;i<540;i++){M[i]=L->map[i];drawcell(i);} for(int i=0;i<L->nb;i++)B[i]=(Bub){L->b[i][2]<<8,L->b[i][3]<<8,L->b[i][4],0,1,L->b[i][0],L->b[i][1]};
  g.x=L->px<<8; g.y=L->py<<8; g.vy=0; g.face=1; g.frame=2; g.climb=g.air=g.duck=g.slide=g.shoot=g.anim=g.idle=0; g.weapon=W_HOOK; g.shield=g.star=g.stop=g.dyna=g.cool=g.nsplit=0; g.slow=g.nodrop=0; g.combo=0; g.lastsz=-1; g.elapsed=0; g.flyk=0; g.seed=rnd()&0xFFFF; g.hurtinv=90; g.time=L->time; g.tsub=0;
  clrtxt(); hudbase(); hud(); loadpic(L->pic); g.state=S_READY; g.t=0; ban=0; char b[9]="STAGE "; int n=g.level+1; if(n>9){b[6]='0'+n/10;b[7]='0'+n%10;}else b[6]='0'+n; btxt(4,b,15); btxt(5,L->name,14); fadev=16; }
/* ---------- musica: 8 bit dalla cartuccia al canale A, col DMA 1. Il timer 1 conta i campioni suonati */
static u32 mpos,mclk; static u16 mlast; static const u8*msrc; static u32 mlen; static int mloop;   /* mclk: campioni passati in tutto, 264 per fotogramma */
static void musicat(u32 p){ R32(0xC4)=0; R16(0x82)=0x0B06; R32(0xBC)=(u32)msrc+p; R32(0xC0)=0x40000A0; R32(0xC4)=0xB6400000; }
static void musicstop(void){ R32(0xC4)=0; R16(0x82)=0x0806; mlen=0; }
static void musicplay(const void*src,u32 len,int loop){ msrc=src; mlen=len; mloop=loop; mpos=0; musicat(0); }
static void musicstart(void){ R16(0x102)=0; R16(0x106)=0; mlast=0; musicplay(MUSIC,MUSIC_LEN,1); R16(0x104)=0; R16(0x106)=0x84; R16(0x100)=65536-1064; R16(0x102)=0x80; }
static void musicstep(void){ u16 now=R16(0x104),d=now-mlast; mlast=now; mclk+=d; if(!mlen)return; mpos+=d; if(mpos>=mlen){ if(mloop){ mpos-=mlen; musicat(mpos&~15); } else musicstop(); } }
static void vsync(void){ while(R16(6)>=160){} while(R16(6)<160){} sndstep(); musicstep(); }
/* ---------- menu principale: le voci sono sprite caricati al posto dei cartelli */
static int msel,mpage,pcur,pbad; static u8 plet[5]; static const u8*psrc;
static void menuload(void){ dma(MENU,0x6010000+64*32,3072); dma(MENUPAL,0x50003C0,64); dma(BIGPAL,0x5000200,32); banload=-1; }
static void hiscore(int on){ char h[7]; int v=g.hi; h[6]=0; for(int i=5;i>=0;i--){h[i]='0'+v%10;v/=10;} txt(23,17,on?"BEST":"    ",15,0); txt(22,18,on?h:"      ",14,0); }
static void title(int fromintro){ clrtxt(); for(int i=0;i<640;i++)SCR(29)[i]=0; for(int i=0;i<NB;i++)B[i].on=0; for(int i=0;i<NI;i++)I[i].on=0; for(int i=0;i<NS;i++)S[i].on=0; for(int i=0;i<NF;i++)X[i].kind=0; if(!fromintro)loadpic(P_MENU); menuload();
  g.state=S_TITLE; g.t=0; ban=-1; g.paused=0; g.flyk=0; fadev=fromintro?0:16; mpage=0; hiscore(1); }
static void wipe(void){ clrtxt(); for(int i=0;i<640;i++)SCR(29)[i]=0; for(int i=0;i<NB;i++)B[i].on=0; for(int i=0;i<NI;i++)I[i].on=0; for(int i=0;i<NS;i++)S[i].on=0; for(int i=0;i<NF;i++)X[i].kind=0; ban=-1; g.flyk=0; }
/* ---------- scena finale: fotogrammi gia' calcolati (tools/finale.py), 15 al secondo, compressi in LZ4.
   La musica del gioco si ferma quando scoppia l'ultima bolla; quella del finale parte quando arriva la bollicina.
   THE END resta a ciclo finche' non si preme START o A; un tasto premuto prima porta a THE END. */
extern void lz4(const u8*s,const u8*end,u8*d); static u8 EW fbuf[38400] __attribute__((aligned(4)));
static int press(void); static void gfx(void);
static void ending(void){ const u8*F=(const u8*)FINALE; const u32*tab=(const u32*)FINALE; int pg=0,mus=0,i=0,n=0; u32 due;
  R16(0x50)=0xFF; for(int f=1;f<=16;f++){ vsync(); R16(0x54)=f; } press(); due=mclk; dbg[2]=0;
  for(;;){ const u8*p=F+tab[i]; int k=0; lz4(p+512,F+tab[i+1],fbuf); dma(fbuf,pg?0x600A000:0x6000000,38400);
    musicstep(); if(n&&mclk-due>1056){ dbg[2]++; due=mclk-1056; }                              /* in ritardo: si riparte da qui */
    do{ vsync(); k|=press(); }while(n&&mclk-due<1056-132); due=n?due+1056:mclk;
    dma(p,0x5000000,512); R16(0)=4|0x400|(pg?0x10:0); R16(0x54)=n<8?14-n*2:0; pg^=1; dbg[0]=200; dbg[1]=i; n++;
    if(i==FN_SHOT)snd(SN_SHOT); if(i==FN_POP){ musicstop(); snd(SN_POP); noise(0xA200,0x42); }
    if(!mus&&i>=FN_MUSIC){ mus=1; musicplay(MUSICF,MUSICF_LEN,0); }
    if(k&&i>=FN_END)break; if(k&&i>4){ i=FN_END; continue; } if(++i>=FN_N)i=FN_LOOP; }
  for(int f=1;f<=32;f++){ vsync(); R16(0x54)=f/2; } musicstop(); vsync(); R16(0)=0x80;             /* poi si torna al menu: la memoria video va rifatta */
  dbg[0]=0; for(int j=0;j<128;j++)oam[j*4]=0x200; dma(oam,0x7000000,1024); gfx(); wipe(); dma(BGPAL,0x5000160,160); title(0); musicstart(); kh=0x3FF; }
static void newgame(int level){ rng^=g.t*2654435761u; if(!rng)rng=1; snd(SN_START); g.score=0; g.upmask=0; g.lives=3; mpage=0; if(level>=NLEVELS){ g.level=NLEVELS-1; ending(); return; } g.level=level; dma(OBJPAL,0x5000200,512); startlevel(); }
/* maschera della password: su/giu' cambia lettera, sinistra/destra cambia casella */
static void passkeys(void){ int n=sizeof LETTERSET-1; if(pbad&&!--pbad)ctxt(13,"              ",15);
  if(kn&K_B){ mpage=0; clrtxt(); loadpic(P_MENU); menuload(); hiscore(1); fadev=16; snd(SN_CLANK); return; }
  if(kn&(K_U|K_D)){ plet[pcur]=(plet[pcur]+(kn&K_D?1:n-1))%n; snd(SN_TICK); } if(kn&K_LS){pcur=(pcur+4)%5;snd(SN_TICK);} if(kn&K_RS){pcur=(pcur+1)%5;snd(SN_TICK);}
  if((kn&K_A)&&pcur<4){ pcur++; snd(SN_TICK); return; }
  if(kn&(K_A|K_START)){ for(int p=0;p<5;p++){ int ok=1; for(int i=0;i<5;i++)if(LETTERSET[plet[i]]!=PASSW[p].w[i])ok=0; if(ok){ newgame(PASSW[p].level); return; } } pbad=90; pcur=0; ctxt(13,"WRONG PASSWORD",15); snd(SN_BRK); } }
static void menukeys(void){ if(mpage==1){ passkeys(); return; } if(mpage){ if(kn&(K_A|K_B|K_START)){ mpage=0; loadpic(P_MENU); hiscore(1); fadev=16; snd(SN_CLANK); } return; }
  if(g.t<20)return;
  if(kn&K_D){msel=(msel+1)&3;snd(SN_TICK);} if(kn&K_U){msel=(msel+3)&3;snd(SN_TICK);}
  if(kn&(K_A|K_START)){ if(!msel){ newgame(0); return; } mpage=msel; hiscore(0); fadev=16; snd(SN_START); if(msel==1){ pcur=pbad=0; for(int i=0;i<5;i++)plet[i]=0; loadpic(P_PASS); dma(LETTERS,0x6010000+64*32,3072); } else loadpic(msel==2?P_HOW:P_INFO); } }
/* cartolina con la password quando si cambia continente (c = 1..4) o prima della scena finale (c = 5) */
static void postcard(int c){ wipe(); loadpic(P_CARD+c-1); fadev=16; g.state=S_PASS; g.t=0; snd(SN_START); }
static void nextlevel(void){ int c=LEVELS[g.level].cont; if(++g.level>=NLEVELS)postcard(5); else if(LEVELS[g.level].cont!=c)postcard(LEVELS[g.level].cont); else startlevel(); }
static void menudraw(void){ if(mpage==1){ for(int i=0;i<5;i++)spr(32+i*36,58-(pbad>76?(pbad&2)*2-2:0),64+plet[i]*16,0,2,i==pcur?15:14,4); int b=g.t>>3&1; spr(40+pcur*36,46-b,T_ARROW,1,0,13,4); spr(40+pcur*36,94+b,T_ARROW,1,0,13,4); oam[(no-1)*4+1]|=0x2000; return; } if(mpage)return; int in=g.t<16?(16-g.t)*(16-g.t)/2:0;
  psrc=(const u8*)BIGGIRL+(g.t/14&3)*2048; spr(2-in,95,0,0,3,0,4);
  for(int i=0;i<4;i++){ int x=70,y=105+i*13,d=g.t-i*4,sel=i==msel; if(d<16)y+=(16-d)*(16-d)/3; for(int k=0;k<3;k++)spr(x+k*32,y,64+i*24+k*8,1,2,sel?15:14,4);
    if(sel&&g.t>=20){ int b=g.t>>2&7; b=b<4?b:7-b; spr(x-7,y+5-b,T_B1_4,0,0,2,4); spr(x+95,y+5-b,T_B1_4,0,0,2,4); } } }
static void die(void){ if(g.state!=S_PLAY)return; g.state=S_DIE; g.t=0; g.vy=-600; g.climb=0; snd(SN_DIE); }
static void hurt(void){ if(g.hurtinv||g.star)return; if(g.shield){g.shield=0;g.hurtinv=100;snd(SN_BRK);return;} die(); }
static void fire(void){ int lim=g.weapon==W_DBL?2:g.weapon==W_VULC?4:1,n=0,f=-1; for(int i=0;i<NS;i++){if(S[i].on)n++;else if(f<0)f=i;} if(n>=lim||f<0||g.cool)return;
  int x=(g.x>>8)+g.face*8; if(x<3)x=3; if(x>236)x=236; int y=(g.y>>8); if(solid(cell(x,y-30)))x=g.x>>8;
  S[f]=(Shot){x,y,(y-(g.weapon==W_VULC?34:28))<<8,0,1,g.weapon}; g.shoot=12; g.cool=g.weapon==W_VULC?7:10; snd(g.weapon==W_VULC?SN_PEW:SN_SHOT); addfx(4,x<<8,(y-33)<<8,0,0,0,0); }
static int isfood(int k){ return (k>=IT_FR0&&k<IT_GM0)||(k>=IT_CORN&&k<=IT_ICE); }
static int worth(int k){ return isfood(k)?500*LEVELS[g.level].world+100*(k<IT_GM0?k-IT_FR0:k-IT_CORN+5):1000+(k-IT_GM0)*500; }   /* il cibo vale di piu' a ogni luogo */
static void take(Item*p){ int k=p->kind; snd(SN_ITEM); if(isfood(k)||(k>=IT_GM0&&k<IT_STAR)){ points(p->x,p->y,worth(k),1); return; } switch(k){ case IT_STOP:g.stop=300;break; case IT_SLOW:g.slow=420;break; case IT_SHLD:g.shield=1;break; case IT_DBL:g.weapon=W_DBL;break; case IT_VULC:g.weapon=W_VULC;break; case IT_STICK:g.weapon=W_STICK;break; case IT_DYNA:g.dyna=1;break; case IT_1UP:if(g.lives<9)g.lives++;g.upmask=g.level+1;addfx(6,p->x,p->y,0,0,0,0);break; case IT_STAR:g.star=480;break;
  default: return; } addscore(200); }

static void player(void){ int x=g.x>>8,y=g.y>>8,l=kh&K_LS,r=kh&K_RS,mv=0; const Level*L=LEVELS+g.level; (void)L;
  if(g.cool)g.cool--; if(g.shoot)g.shoot--; g.anim++;
  int lx=-1; for(int d=-4;d<=4;d+=4){ int c=cell(x+d,y-1); if((c&~3)==C_LADDER)lx=((x+d)>>3)*8-(c&1)*8+8; } int dx=-1; for(int d=-4;d<=4;d+=4){ int c=cell(x+d,y); if((c&~3)==C_LADDER)dx=((x+d)>>3)*8-(c&1)*8+8; }
  if(!g.climb&&!g.slide&&!g.air){ if((kh&K_U)&&lx>=0&&iabs(lx-x)<7){g.climb=1;g.x=lx<<8;} else if((kh&K_D)&&dx>=0&&iabs(dx-x)<7){g.climb=1;g.x=dx<<8;g.y+=256;} }
  if(g.climb){ g.shoot=0; int d=(kh&K_U)?-1:(kh&K_D)?1:0; if(d){ g.y+=d*256; y=g.y>>8; g.idle++; x=g.x>>8;
      if(d<0&&(cell(x,y-1)&~3)!=C_LADDER){ g.climb=0; g.y=(y&~7)<<8; if(y&7)g.y=((y+7)&~7)<<8; }
      else if(d>0&&solid(cell(x,y))){ g.climb=0; g.y=(y&~7)<<8; } }
    else if((l||r)&&freebox(x,y,28)&&ground(x,y)){ g.climb=0; }
    else if((kn&(K_LS|K_RS))&&freebox(x+(r?5:-5),y,28)){ g.climb=0; g.air=1; g.vy=0; }
    g.frame=14+(g.idle>>3&3); g.duck=0; return; }
  if(g.slide){ g.slide--; int nx=x+g.face*2; if(nx>=8&&nx<=232&&freebox(nx,y,14))g.x+=g.face*600; if(g.slide==0&&!freebox(g.x>>8,y,28))g.slide=1; }
  else { g.duck=!g.air&&((kh&K_D)||(g.duck&&!freebox(x,y,28)));
    if((kn&(K_L|K_R))&&!g.air){ g.slide=20; if(l)g.face=-1; if(r)g.face=1; snd(SN_SHOT); }
    else if((l||r)&&!g.duck&&!(g.shoot>9)){ g.face=l?-1:1; s32 nx=g.x+g.face*384; int px=nx>>8; if(px>=8&&px<=232&&freebox(px,y,28)){g.x=nx;mv=1;} }
    else if(g.duck){ if(l)g.face=-1; if(r)g.face=1; }
    if(((kn&(K_A|K_B))||(g.weapon==W_VULC&&(kh&(K_A|K_B))))&&!g.duck)fire(); }
  x=g.x>>8; if(g.air||!ground(x,y)){ g.air=1; g.vy+=40; if(g.vy>1000)g.vy=1000; int st=g.vy>>8; g.y+=g.vy; int ny=g.y>>8; (void)st;
      if(g.vy<0){ if(solid(cell(x-5,ny-30))||solid(cell(x+4,ny-30))||ny<32){g.y=y<<8;g.vy=0;} }
      else for(int yy=y;yy<=ny;yy++)if(!(yy&7)&&ground(x,yy)&&yy>=y){ g.y=yy<<8; g.vy=0; g.air=0; break; } }
  y=g.y>>8; for(int i=0;i<LEVELS[g.level].ns;i++){ if(spring[i])spring[i]--; int sx=LEVELS[g.level].sp[i][0],sy=LEVELS[g.level].sp[i][1]; if(iabs(x-sx)<9&&y>=sy-1&&y<=sy&&!g.slide&&g.vy>=0){ g.vy=-1060; g.air=1; g.y=(sy-2)<<8; spring[i]=12; snd(SN_SPR); } }
  if((cell(x-4,y-1)&~3)==C_SPIKE||(cell(x+3,y-1)&~3)==C_SPIKE)hurt();
  if(mv)g.idle=0; else g.idle++;
  if(g.slide)g.frame=g.slide>15?29:g.slide>6?31:30; else if(g.shoot)g.frame=g.shoot>9?12:13; else if(g.air)g.frame=5; else if(g.duck)g.frame=(kh&K_D)?18:19; else if(mv)g.frame=3+(g.anim/5&3); else if(kh&K_U)g.frame=1; else g.frame=g.idle>240?2:0; }

static void bubbles(int live){ int n=0,h=g.duck||g.slide?12:23; int x0=(g.x>>8)-4,x1=x0+8,y1=(g.y>>8)-2,y0=y1-h;   /* il corpo, senza coda, braccia e fucile */
  for(int i=0;i<NB;i++){ Bub*b=B+i; if(!b->on)continue; n++; int r=RAD[b->sz];
    if((!g.stop&&!(g.slow&1))||!live)bubmove(b); if(b->safe)b->safe--;
    if(live&&!b->safe&&g.state==S_PLAY){ int x=b->x>>8,y=b->y>>8,nx=x<x0?x0:x>x1?x1:x,ny=y<y0?y0:y>y1?y1:y,rr=r-1-(r>>3); if((x-nx)*(x-nx)+(y-ny)*(y-ny)<rr*rr){ if(g.star){pop(i,1);continue;} hurt(); } }
    if(live)for(int k=0;k<NS;k++){ Shot*s=S+k; if(!s->on)continue; int x=b->x>>8,y=b->y>>8,t=s->y>>8,bt=s->w==W_VULC?t+12:s->base,ny=y<t?t:y>bt?bt:y,dx=iabs(x-s->x)-4; if(dx<0)dx=0; if(dx*dx+(y-ny)*(y-ny)<r*r){ s->on=0; pop(i,1); break; } } }
  if(live&&!n&&g.state==S_PLAY){ g.state=S_CLEAR; g.t=0; ban=2; snd(SN_CLR); g.bonus=g.time; for(int i=0;i<NS;i++)S[i].on=0; } }
static void shots(void){ for(int i=0;i<NS;i++){ Shot*s=S+i; if(!s->on)continue; if(s->stick){ if(--s->stick==0)s->on=0; else { int c=cell(s->x,(s->y>>8)-1); if((s->y>>8)>0&&!solid(c))s->stick=0; } continue; }
  for(int k=0;k<5&&s->on&&!s->stick;k++){ s->y-=256; int y=s->y>>8; if(y<=0||solid(cell(s->x,y))){ int brk=y>0&&(cell(s->x,y)&~3)>=C_BRICK; if(brk){breakcell(s->x,y);s->on=0;} else if(s->w==W_STICK){s->stick=170;s->y+=256;snd(SN_CLANK);} else {s->on=0;if(s->w!=W_VULC)snd(SN_CLANK);} } } } }
static void items(void){ for(int i=0;i<NI;i++){ Item*p=I+i; if(!p->on)continue; int x=p->x>>8,y=p->y>>8; if(!(solid(cell(x,y+8))&&p->vy>=0)){ p->vy+=14; if(p->vy>420)p->vy=420; p->y+=p->vy; y=p->y>>8; if(y>128)p->y=128<<8,p->vy=0; else if(p->vy>0&&solid(cell(x,y+8)))p->y=(((y+8)&~7)-8)<<8,p->vy=0; }
  if(isfood(p->kind)&&p->t>10)for(int k=0;k<NS;k++){ Shot*s=S+k; int t=s->y>>8; if(s->on&&!s->stick&&iabs(s->x-x)<10&&y+7>t&&y-7<(s->w==W_VULC?t+12:s->base)){ s->on=0; p->on=0; points(p->x,p->y,worth(p->kind)/2,1); snd(SN_CLANK); break; } } if(!p->on)continue;
  if(++p->t>(isfood(p->kind)?700:540))p->on=0; if(p->t>15&&iabs(x-(g.x>>8))<13&&iabs(y-((g.y>>8)-14))<22){ p->on=0; take(p); } } }
static const s16 FLYPTS[3]={2000,5000,10000};   /* uccellino, sacchetto $, astronauta */
static void events(void){ const Level*L=LEVELS+g.level; for(int i=0;i<L->ne;i++)if(L->ev[i][0]*60==g.elapsed){ int e=L->ev[i][1]; if(e<EV_BIRD)additem((24+rnd()%192)<<8,2048,e<5?IT_FR0+e:IT_CORN+e-5); else { g.flyk=e-EV_BIRD+1; g.flydir=rnd()&1?1:-1; g.flyx=g.flydir>0?-4096:65536; g.flyt=0; } } g.elapsed++;
  if(g.flyk){ g.flyt++; g.flyx+=g.flydir*(g.flyk==1?256:g.flyk==2?220:190); int x=g.flyx>>8,y=30+(iabs((g.flyt>>1&31)-16)>>1),r=g.flyk==3?14:9; if(x<-20||x>260){g.flyk=0;return;}
    for(int k=0;k<NS;k++){ Shot*s=S+k; int t=s->y>>8; if(s->on&&iabs(s->x-x)<r+2&&y+r>t&&y-r<(s->w==W_VULC?t+12:s->base)){ s->on=0; points(g.flyx,y<<8,FLYPTS[g.flyk-1],1); addfx(1,g.flyx,y<<8,0,0,3,1); snd(SN_ITEM); snd(SN_POP); g.flyk=0; return; } } } }
static void fxs(void){ for(int i=0;i<NF;i++){ Fx*f=X+i; if(!f->kind)continue; f->t++; if(f->kind==2||f->kind==3){ f->vy+=40; f->x+=f->vx; f->y+=f->vy; if(f->t>40)f->kind=0; } else if(f->kind>=5){ if(f->t<30)f->y-=100; if(f->t>50)f->kind=0; } else if(f->t>=(f->kind==1?16:5))f->kind=0; } }

static void draw(void){ no=0; int st=g.state; psrc=0; if(st==S_TITLE)menudraw();
  if(ban>=0){ if(banload!=ban){ dma((const u8*)BANNER+ban*3072,0x6010000+64*32,3072); banload=ban; } int y=ban==0?72:ban==1?50:48; if(g.t<12&&st!=S_READY)y-=(12-g.t)*5; for(int i=0;i<3;i++)spr(24+i*64,y,64+i*32,1,3,11,4); }
  if(st<S_END&&st!=S_TITLE){ static const u16 W[4]={0,T_IT_DBL,T_IT_STICK,T_IT_VULC}; spr(191,144,T_HEAD,0,1,13,4); if(W[g.weapon])spr(224,144,W[g.weapon],0,1,7,4); else spr(224,144,T_TIP,2,2,6,4); }
  for(int i=0;i<NF;i++){ Fx*f=X+i; int x=f->x>>8,y=f->y>>8; if(f->kind==5){ int d[6],n=0,v=f->vx; do{d[n++]=v%10;v/=10;}while(v); x-=n*3; if(x<2)x=2; if(x>238-n*6-(f->col>1?14:0))x=238-n*6-(f->col>1?14:0); if(y<2)y=2; for(int j=0;j<n;j++)spr(x+j*6,y,T_D0+d[n-1-j],0,0,15,0); if(f->col>1){ spr(x+n*6+2,y,T_DX,0,0,15,0); spr(x+n*6+8,y,T_D0+f->col,0,0,15,0); } } else if(f->kind==6)spr(x-16,y,T_UP,1,1,15,0); }
  if(g.flyk&&st>=S_PLAY&&st<=S_OVER){ int x=g.flyx>>8,y=30+(iabs((g.flyt>>1&31)-16)>>1),fl=g.flydir<0; if(g.flyk==1)spr(x-16,y-8,(g.flyt>>3&1)?T_BIRD1:T_BIRD0,1,2,15,fl); else if(g.flyk==2)spr(x-16,y-8,(g.flyt>>3&1)?T_CASH1:T_CASH0,1,2,15,0); else spr(x-16,y-16,T_ASTRO,0,2,15,fl); }
  if(st==S_PLAY){ int x=4; if(g.stop&&(g.stop>60||g.stop&4)){spr(x,4,T_IT_STOP,0,1,7,4);x+=18;} if(g.slow&&(g.slow>60||g.slow&4))spr(x,4,T_IT_SLOW,0,1,14,4); }   /* effetti attivi, lampeggiano nell'ultimo secondo */
  int px=g.x>>8,py=g.y>>8; int vis=st!=S_TITLE&&st!=S_PASS&&!((g.hurtinv&4)&&st==S_PLAY)&&!(g.star&&g.star<90&&(g.star&4));
  if(vis){ int f=g.frame,fl=g.face<0; if(fl){ if(f==0){f=11;fl=0;} else if(f>=3&&f<=6){f+=4;fl=0;} } if(st==S_CLEAR||f==2||(f>=14&&f<=17))fl=0; ptile=f; spr(px-32,py-64,0,0,3,0,fl); }
  if(st==S_PLAY&&(g.shield||g.star)){ spr(px-32,py-50,g.star?T_B3_0:T_B1_0,0,3,g.star?4:2,0); oam[(no-1)*4]|=1<<10; }
  for(int i=0;i<NF;i++){ Fx*f=X+i; int x=f->x>>8,y=f->y>>8; if(f->kind==1){ static const u16 R[5]={T_RING0,T_RING1,T_RING2,T_RING3,T_RING4}; int k=f->t/4; if(k==0)sprA(x-16,y-16,R[f->col],1+f->col,f->sz); else sprA(x-16,y-16,k==1?T_BUR0:k==2?(f->col>=3?T_BUR2:T_BUR1):T_BUR3,10,f->sz); if(f->sz==0&&no){ oam[(no-1)*4]|=0x200; oam[(no-1)*4]=(oam[(no-1)*4]&~255)|((y-32)&255); oam[(no-1)*4+1]=(oam[(no-1)*4+1]&~511)|((x-32)&511); } }
    else if(f->kind>=5){} else if(f->kind==4)spr(x-8,y-12,T_FLASH,0,1,10,0); else if(f->kind)spr(x-4,y-4,f->kind==2?T_DEBB:T_DEBG,0,0,12,f->t>>3&1); }
  for(int i=0;i<NI;i++){ Item*p=I+i; if(!p->on||(p->t>420&&(p->t&4)))continue; static const u16 T[]={T_IT_STOP,T_IT_SHLD,T_IT_DBL,T_IT_VULC,T_IT_DYNA,T_IT_STICK,T_HEAD,T_IT_FR0,T_IT_FR1,T_IT_FR2,T_IT_FR3,T_IT_FR4,T_IT_GM0,T_IT_GM1,T_IT_GM2,T_IT_GM3,T_IT_GM4,T_IT_CORN,T_IT_DONUT,T_IT_COFFEE,T_IT_ICE,T_IT_SLOW}; int k=p->kind; spr((p->x>>8)-8,(p->y>>8)-8,T[k],0,1,k<IT_1UP?7:k==IT_1UP?13:k<IT_GM0?8:k<IT_CORN?9:14,0); }
  for(int i=0;i<NB;i++){ Bub*b=B+i; if(!b->on)continue; if(g.stop&&g.stop<60&&(g.stop&4))continue; static const u16 T[5][5]={{T_B0_0,T_B0_1,T_B0_2,T_B0_3,T_B0_4},{T_B1_0,T_B1_1,T_B1_2,T_B1_3,T_B1_4},{T_B2_0,T_B2_1,T_B2_2,T_B2_3,T_B2_4},{T_B3_0,T_B3_1,T_B3_2,T_B3_3,T_B3_4},{T_B4_0,T_B4_1,T_B4_2,T_B4_3,T_B4_4}}; static const u8 Z[5]={3,2,2,1,0},H[5]={32,16,16,8,4}; spr((b->x>>8)-H[b->sz],(b->y>>8)-H[b->sz],T[b->col][b->sz],0,Z[b->sz],1+b->col,0); }
  for(int i=0;i<NS;i++){ Shot*s=S+i; if(!s->on)continue; int y=s->y>>8; if(s->w==W_VULC){ spr(s->x-4,y,T_BUL,2,0,10,0); continue; } int c=s->w==W_HOOK?T_CHAIN:T_ROPE,h=s->w==W_STICK?9:26; int end=s->base-(s->stick||g.climb?0:0); 
    if(s->w==W_STICK)spr(s->x-8,y,T_STICKTIP,0,1,12,0); else spr(s->x-8,y,s->w==W_DBL?T_TIP2:T_TIP,2,2,6,0);
    int yy=end-16; for(;yy>=y+h;yy-=16)spr(s->x-4,yy,c,2,0,6,0); if(yy+16>y+h){ int rem=yy+16-(y+h); if(rem>8)spr(s->x-4,yy+16-rem,c,2,0,6,0),oam[(no-1)*4]=oam[(no-1)*4]; else spr(s->x-4,yy+8,c,0,0,6,0); } }
  if(st!=S_TITLE&&st<S_END)for(int i=0;i<LEVELS[g.level].ns;i++)spr(LEVELS[g.level].sp[i][0]-16,LEVELS[g.level].sp[i][1]-16+(spring[i]>6?3:0),i&1?T_SPRY:T_SPRB,1,2,12,0);
  for(int i=no;i<128;i++)oam[i*4]=0x200;
  static const s16 SC[5]={341,256,300,430,600}; for(int m=0;m<5;m++){ oam[m*16+3]=SC[m]*(m==0?1:1); oam[m*16+7]=0; oam[m*16+11]=0; oam[m*16+15]=SC[m]; oam[0+3]=175; oam[15]=175; } }

static void savehi(void){ volatile u8*s=(u8*)0xE000000; s[0]='G';s[1]='B'; for(int i=0;i<4;i++)s[2+i]=g.hi>>(i*8); s[6]=(g.hi^(g.hi>>8)^(g.hi>>16)^0x5A); }
static void loadhi(void){ volatile u8*s=(u8*)0xE000000; g.hi=0; if(s[0]=='G'&&s[1]=='B'){ int v=0; for(int i=0;i<4;i++)v|=s[2+i]<<(i*8); if(s[6]==(u8)(v^(v>>8)^(v>>16)^0x5A)&&v>=0&&v<=999999)g.hi=v; } }
__attribute__((used)) const char SAVETYPE[]="SRAM_V113";

static void step(void){ g.t++; if(fadev&&!(g.t&1))fadev--; rnd();
  switch(g.state){
  case S_TITLE: menukeys(); break;
  case S_READY: g.frame=2; if(g.t>=110){ g.state=S_PLAY; g.t=0; ban=-1; for(int y=4;y<8;y++)for(int i=0;i<30;i++)SCR(30)[y*32+i]=0; } break;
  case S_PLAY: if(kn&K_START){ g.paused^=1; R16(0x82)=g.paused?0x0302:0x0306; ctxt(8,g.paused?"PAUSE":"     ",15); } if(g.paused)break;
    if(g.hurtinv)g.hurtinv--; if(g.star)g.star--; if(g.stop)g.stop--; if(g.slow)g.slow--;
    player(); if(g.state!=S_PLAY)break; shots(); events(); items(); bubbles(1); fxs();
    if(g.dyna&&g.state==S_PLAY&&++g.dyna%10==0){ int any=0; u8 o[NB]; for(int i=0;i<NB;i++)o[i]=B[i].on&&B[i].sz<4; for(int i=0;i<NB;i++)if(o[i]){pop(i,0);any=1;} if(!any)g.dyna=0; }
    if(g.state==S_PLAY&&++g.tsub>=60){ g.tsub=0; g.time--; if(g.time<=10&&g.time>0)snd(SN_TICK); if(g.time<=0){g.time=0;die();} } hud(); break;
  case S_DIE: { if(g.t<20)g.frame=21; else if(g.vy||g.air)g.frame=22; g.air=1; int y0=g.y>>8; g.vy+=30; g.y+=g.vy; int x=(g.x>>8)-g.face; if(g.t<40&&x>12&&x<228&&!solid(cell(x+(g.face<0?6:-6),(g.y>>8)-4)))g.x=x<<8; int ny=g.y>>8; if(g.vy>0)for(int y=y0;y<=ny;y++)if(!(y&7)&&ground(g.x>>8,y)){ g.y=y<<8; g.vy=0; g.air=0; break; }
      if(ny>136){g.y=136<<8;g.vy=0;g.air=0;} if(!g.air)g.frame=g.t<90?23:24; fxs();
      if(g.t==150){ if(--g.lives<=0){ g.lives=0; hud(); g.state=S_OVER; g.t=0; ban=1; savehi(); } else { startlevel(); g.shield=1; } } } break;
  case S_CLEAR: fxs(); if(g.air||g.climb){ int y=g.y>>8; g.climb=0; g.y+=512; for(int yy=y;yy<=(g.y>>8);yy++)if(!(yy&7)&&ground(g.x>>8,yy)){g.y=yy<<8;g.air=0;break;} if((g.y>>8)>=136){g.y=136<<8;g.air=0;} }
      { static const u8 V[4]={25,26,27,28}; g.frame=V[g.t/14&3]; } if(g.t>60&&g.time>0){ g.time--; addscore(100); if(!(g.t&3))snd(SN_TICK); hud(); } if(g.time==0&&g.t>200&&g.bonus>=0){ g.bonus=-1; g.t=1000; }
      if(g.t>=1040){ savehi(); nextlevel(); } break;
  case S_PASS: if(g.t>30)ctxt(16,g.t&32?"PRESS START":"           ",15); if(g.t>30&&(kn&(K_START|K_A))){ if(g.level>=NLEVELS){ g.level=NLEVELS-1; ending(); } else startlevel(); } break;
  case S_OVER: fxs(); if(g.t>90&&(kn&(K_START|K_A))||g.t>600)title(0); break;
  case S_END: g.frame=25+(g.t/16&3); if(g.t>120&&(kn&(K_START|K_A)))title(0); break; }
  dbg[0]=g.state; dbg[1]=g.t; int n=0; for(int i=0;i<NB;i++)n+=B[i].on; dbg[2]=n; }

/* ---------- sigla GBA Revive Project: il contorno rosso si disegna, poi "GBA" e "REVIVE PROJECT" */
static void plot2(int pos,int c){ volatile u16*p=(volatile u16*)0x6000000+(pos>>1); u16 v=*p; *p=(pos&1)?(v&255)|(c<<8):(v&0xff00)|c; }
static u16 rgb5(int r,int gg,int b,int k){ return ((r*k)>>8)>>3|((((gg*k)>>8)>>3)<<5)|((((b*k)>>8)>>3)<<10); }
static void ramps(int kr,int kg,int kv){ for(int i=0;i<16;i++){ PALB[i]=rgb5(i*228/15,i*3/15,i*19/15,kr); PALB[16+i]=rgb5(i*17,i*17,i*17,kg); PALB[32+i]=rgb5(i*17,i*17,i*17,kv); } PALB[48]=rgb5(255,190,180,kr); }
static int fade(int f,int from,int len){ int t=f-from; return t<=0?0:t>=len?256:(t<<8)/len; }
static int press(void){ kp=~R16(0x130)&0x3FF; kn=kp&~kh; kh=kp; return kn&(K_A|K_START); }
static void splash(void){ for(int i=0;i<240*160/2;i++)((volatile u16*)0x6000000)[i]=0; ramps(256,0,0); vsync(); R16(0x50)=0; R16(0)=4|0x400;
  for(int i=0;i<SPL_N[1];i++)plot2(SPL_GPOS[i],SPL_GCOL[i]); for(int i=0;i<SPL_N[2];i++)plot2(SPL_VPOS[i],SPL_VCOL[i]);
  int head=0,tail=0,n=SPL_N[0]; for(int f=0;f<196;f++){ vsync(); if(press()&&f>15&&f<172)f=172; int kr=256-fade(f,176,18); ramps(kr,(fade(f,46,12)*kr)>>8,(fade(f,62,18)*kr)>>8);
    int to=(fade(f,12,34)*n)>>8,t2=f>48?n:to-n/14; while(head<to){plot2(SPL_RPOS[head],48);head++;} while(tail<t2){plot2(SPL_RPOS[tail],SPL_RCOL[tail]);tail++;}
    if(f==12)sq1(0x57,0x8380,900); if(f==46)snd(SN_ITEM); } }
/* ---------- animazione iniziale: fotogrammi gia' calcolati (tools/intro.py), 30 al secondo, due pagine */
static void intro(void){ musicstart(); R16(0x50)=0xFF; R16(0x54)=16; for(int i=0;i<IN_N;i++){ const u8*p=(const u8*)INTRO+i*38912; int pg=i&1;
    dma(p+512,pg?0x600A000:0x6000000,38400); vsync(); int k=press(); dma(p,0x5000000,512); R16(0)=4|0x400|(pg?0x10:0); R16(0x54)=i<8?14-i*2:0;
    if(i==12||i==18||i==24)noise(0xA100,0x44); if(i==IN_BALL+10)sq1(0x16,0xB180,900); if(i==IN_BALL+20)snd(SN_CLANK); if(i>=IN_RUN&&i<IN_AIM&&(i-IN_RUN)%5==0)noise(0x3100,0x22);
    if(i==IN_SHOT)snd(SN_SHOT); if(i==IN_HIT)snd(SN_BRK); if(i==IN_HIT+3){noise(0xF500,0x55);sq1(0x1F,0xF380,1500);} if(i==IN_HIT+12)snd(SN_CLR);
    vsync(); k|=press(); dbg[1]=i; if(k&&i>2&&i<IN_N-2)i=IN_N-2; } }
static void gfx(void){ dma(TILES,0x600C000,TILES_SIZE); dma(OBJ,0x6010000+160*32,OBJ_SIZE); { volatile u16*m=SCR(28); for(int y=0;y<20;y++)for(int x=0;x<30;x++)m[y*32+x]=y*30+x; } }
int main(void){ R16(0)=0x80; R16(0x204)=0x4317; R16(0x84)=0x80; R16(0x80)=0xFF77; R16(0x82)=2;
  R16(8)=0|3<<2|30<<8; R16(0xA)=2|3<<2|29<<8; R16(0xC)=0; R16(0x52)=0x0808; loadhi(); dbg[0]=100; splash(); dbg[0]=101; intro();
  /* il menu prende il posto dell'ultimo fotogramma senza stacchi: prima lo sfondo nella pagina nascosta, poi il resto nel vblank */
  dma((const u8*)PICMENU+352,0x6000000,38400); vsync(); for(int i=0;i<128;i++)oam[i*4]=0x200; dma(oam,0x7000000,1024); R16(0xC)=3|0x80|28<<8; gfx(); dma(PICMENU,0x5000000,352); dma(BGPAL,0x5000160,160); dma(OBJPAL,0x5000200,512); R16(0)=0x1440; title(1);
  for(;;){ kp=~R16(0x130)&0x3FF; kn=kp&~kh; kh=kp; step(); draw(); dbg[3]=R16(6); vsync();
    dma(oam,0x7000000,1024); dma(psrc?psrc:(const u8*)ALICE+ptile*2048,0x6010000,2048); if(fadev){R16(0x50)=0x00FF;R16(0x54)=fadev;} else R16(0x50)=0x3F40; R16(0)=0x1740; } }
