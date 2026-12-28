// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct { u8 a; u8 n; u8 r; u8 t; } Ent;
extern Ent D_800253FC[];
extern u8 D_8002544C[];
extern s32 D_80025458;
extern volatile u8 *D_80025434;
extern volatile u8 *D_80025438;
extern volatile u8 *D_8002543C;
extern volatile u8 *D_80025440;

// Unidentified licensed-region boot module [0x80011A0C, 0x80012D2C): BIOS region byte check and a message screen
// (Krom2RawAdd / libgpu), built with the library compiler; not a known Psy-Q library (no signature covers it).

s32 func_800123B0(s32 arg0)
{
    s32 i;
    u8 st;
    s32 t;
    s32 lim;
    s32 j;
    /* One exit (Sony's compiler had no return insn): the result variable is v0, every return a goto. */
#ifdef MIPSEL
    register s32 r __asm__("$2");
#else
    s32 r;
#endif

    lim = D_800253FC[arg0].t;
    *D_80025434 = 1;
    t = *D_80025440 & 7;
    if (t != (*D_80025440 & 7)) {
        goto ret0a;
    }
    st = t;
    if (st == 0) {
        goto ret0a;
    }
    D_80025458 += st;
    *D_80025434 = 1;
    *D_80025440 = 7;
    for (i = 0; i < 4; i++) {
        *(s32 *)0 = i;
    }
    if (D_80025458 < lim) {
        goto ret0;
    }
    D_80025458 = 0;
    if (st == 5) {
        D_8002544C[0] = *D_80025438;
        D_8002544C[1] = *D_80025438;
        *D_80025434 = 1;
        *D_8002543C = 0x1F;
        if (!(D_8002544C[0] & 0x10)) {
            r = -1;
            goto ret;
        }
        r = -2;
        goto ret;
    }
    for (j = 0; j < D_800253FC[arg0].r; j++) {
        D_8002544C[j] = *D_80025438;
    }
    *D_80025434 = 1;
    *D_8002543C = 0x1F;
    if (arg0 == 10) {
        r = 1;
        goto ret;
    }
    if (!(D_8002544C[0] & 0x10)) {
        r = 1;
        goto ret;
    }
    r = -2;
    goto ret;
ret0a:
    __asm__ volatile("");
ret0:
    r = 0;
ret:
    __asm__ volatile("");
    return r;
}
