#ifndef TYPES_H
#define TYPES_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef signed char s8; typedef signed short s16; typedef signed int s32;
#define U(v) ((s32)((v)*256))          /* unita' di gioco in virgola fissa 24.8 */
extern const s16 SIN[1024];
#define SN(a) SIN[(a)&1023]
#define CS(a) SIN[((a)+256)&1023]
#endif
