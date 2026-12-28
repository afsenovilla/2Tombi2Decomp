// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/etc/intr.c, function trapIntr (adapted).
#include "common.h"
typedef void (*Callback)();
typedef struct {
    u16 interruptsInitialized;
    u16 inInterrupt;
    Callback handlers[11];
    u16 enabledInterruptsMask;
} IntrEnv;
extern IntrEnv D_800256EC;
extern volatile u16 *D_80026778;
extern volatile u16 *D_8002677C;
extern s32 D_80026784;
extern char D_800104E8[];
extern char D_80010504[];

void func_800182D8(void) {
    s32 i;
    u16 mask;
    IntrEnv *env = &D_800256EC;
    Callback *h;
    s32 one;

    if (env->interruptsInitialized == 0) {
        printf(D_800104E8, *D_80026778);
        ReturnFromException();
    }
    env->inInterrupt = 1;
    while ((mask = (D_800256EC.enabledInterruptsMask & *D_80026778) & *D_8002677C) != 0) {
        one = 1;
        h = env->handlers;
        for (i = 0; mask && i < 11; ++i, mask >>= 1) {
            if (mask & 1) {
                *D_80026778 = ~(one << i);
                if (h[i] != NULL) {
                    h[i]();
                }
            }
        }
    }
    if (*D_80026778 & *D_8002677C) {
        s32 *p = &D_80026784;
        s32 old = *p;
        s32 cpy = old;
        __asm__ volatile("" : "=r"(cpy) : "0"(cpy));
        *p = old + 1;
        if (cpy > 0x800) {
            printf(D_80010504, *D_80026778, *D_8002677C);
            D_80026784 = 0;
            *D_80026778 = 0;
        }
    } else {
        D_80026784 = 0;
    }
    D_800256EC.inInterrupt = 0;
    ReturnFromException();
}
