// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: adapted from psy-q-decomp src/gte/ratan.c (MIT)
#include "common.h"

/* Sony's assembler (an old GNU as) expanded the div / divu / rem / remu macros as `div; bnez; nop; break 7; ...;
   mflo`; today's GNU as puts the div in the first branch's delay slot. Redefine the macros (div and divu purge
   themselves to reach the real instruction, then define themselves again). */
__asm__(".macro olddiv_def\n.macro div rd, rs, rt\n.purgem div\n.ifc \\rd,$0\ndiv $0,\\rs,\\rt\n.else\n"
        ".set push\n.set noreorder\n.set noat\ndiv $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nli $1,-1\n"
        "bne \\rt,$1,2f\nlui $1,0x8000\nbne \\rs,$1,2f\nnop\nbreak 6\n2:\nmflo \\rd\n.set pop\n.endif\n"
        "olddiv_def\n.endm\n.endm\nolddiv_def\n"
        ".macro olddivu_def\n.macro divu rd, rs, rt\n.purgem divu\n.ifc \\rd,$0\ndivu $0,\\rs,\\rt\n.else\n"
        ".set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nmflo \\rd\n.set pop\n.endif\n"
        "olddivu_def\n.endm\n.endm\nolddivu_def\n"
        ".macro rem rd, rs, rt\n.set push\n.set noreorder\n.set noat\ndiv $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n"
        "1:\nli $1,-1\nbne \\rt,$1,2f\nlui $1,0x8000\nbne \\rs,$1,2f\nnop\nbreak 6\n2:\nmfhi \\rd\n.set pop\n.endm\n"
        ".macro remu rd, rs, rt\n.set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\n"
        "mfhi \\rd\n.set pop\n.endm");


extern short D_800AA490[];

long ratan2(long dx, long dy) {
    long ret;
    /* The early `return 0` sets v0 before the second test (beqz a0,ret; move v0,zero): a variable in v0. */
#ifdef MIPSEL
    register long r0 __asm__("$2");
#else
    long r0;
#endif
    int flag0;
    int flag1;
    int lookup;

    flag0 = 0;
    flag1 = 0;
    if (dy < 0) {
        flag0 = 1;
        dy = -dy;
    }
    if (dx < 0) {
        flag1 = 1;
        dx = -dx;
    }
    if (dy == 0) {
        r0 = 0;
        if (dx == 0) return r0;
    }
    if (dx < dy) {
        if (dx & 0x7FE00000) {
            lookup = (dx / (dy >> 10));
        } else {
            lookup = ((dx << 10) / dy);
        }
        ret = D_800AA490[lookup];
    } else {
        if (dy & 0x7FE00000) {
            lookup = (dy / (dx >> 10));
        } else {
            lookup = ((dy << 10) / dx);
        }
        ret = 0x400 - D_800AA490[lookup];
    }
    if (flag0)
        ret = 0x800 - ret;
    if (flag1)
        ret = -ret;
    return ret;
}
