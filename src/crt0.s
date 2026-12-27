    .section .header,"ax"
    .arm
    .global _start
_start:
    b start
    .space 156                 @ logo (vedi LEGGIMI)
    .ascii "POP WORLD\0\0\0"      @ titolo
    .ascii "PATE00"
    .byte 0x96,0,0,0,0,0,0,0,0,0,0,0,0,0
    .text
    .arm
start:
    mov r0,#0x12
    msr cpsr_c,r0
    ldr sp,=0x03007FA0
    mov r0,#0x1F
    msr cpsr_c,r0
    ldr sp,=0x03007F00
    ldr r0,=__iwram_lma
    ldr r1,=__iwram_start
    ldr r2,=__iwram_end
1:  cmp r1,r2
    ldrlo r3,[r0],#4
    strlo r3,[r1],#4
    blo 1b
    ldr r1,=__bss_start
    ldr r2,=__bss_end
    mov r3,#0
2:  cmp r1,r2
    strlo r3,[r1],#4
    blo 2b
    ldr r1,=__ewram_start
    ldr r2,=__ewram_end
3:  cmp r1,r2
    strlo r3,[r1],#4
    blo 3b
    ldr r0,=main
    bx r0
