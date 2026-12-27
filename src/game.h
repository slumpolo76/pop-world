#pragma once
#include "types.h"
typedef struct { const char*name; s16 time,pic,px,py,nb; s16 b[8][5]; s16 ns; s16 sp[4][2]; s16 ne; s16 ev[6][2]; s16 upnth,world,cont; u8 map[18*30]; } Level;
extern const Level LEVELS[]; extern const int NLEVELS;
typedef struct { char w[6]; s16 level; } Pass; extern const Pass PASSW[5];   /* password: Africa, Europe, Americas, Oceania, scena finale (level = NLEVELS) */
/* celle della mappa: gruppi di 4 (quadranti di un blocco 16x16) */
enum{ C_EMPTY=0,C_STONE=4,C_SPIKE=8,C_LADDER=12,C_BRICK=16,C_GLASS=20,C_CRACK=24,C_BRICKUP=28,C_THIN=32,C_THIN1=36 };
enum{ IT_STOP,IT_SHLD,IT_DBL,IT_VULC,IT_DYNA,IT_STICK,IT_1UP,IT_FR0,IT_GM0=IT_FR0+5,IT_STAR=IT_GM0+4,IT_CORN,IT_DONUT,IT_COFFEE,IT_ICE,IT_SLOW };
enum{ W_HOOK,W_DBL,W_STICK,W_VULC };
enum{ EV_FOOD=0, EV_BIRD=20,EV_CASH,EV_ASTRO };   /* eventi a tempo: 0..8 cibo, 20.. bonus volanti */
enum{ S_TITLE,S_READY,S_PLAY,S_DIE,S_CLEAR,S_OVER,S_END,S_PASS };
