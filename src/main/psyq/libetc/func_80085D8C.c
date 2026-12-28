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
extern IntrEnv D_800AAD18;
extern volatile u16 *D_800ABDA4;
extern volatile u16 *D_800ABDA8;
extern s32 D_800ABDB0;
extern char D_8001C064[];
extern char D_8001C080[];

void func_80085D8C(void) {
    s32 i;
    u16 mask;
    IntrEnv *env = &D_800AAD18;
    Callback *h;
    s32 one;

    if (env->interruptsInitialized == 0) {
        printf(D_8001C064, *D_800ABDA4);
        ReturnFromException();
    }
    env->inInterrupt = 1;
    while ((mask = (D_800AAD18.enabledInterruptsMask & *D_800ABDA4) & *D_800ABDA8) != 0) {
        one = 1;
        h = env->handlers;
        for (i = 0; mask && i < 11; ++i, mask >>= 1) {
            if (mask & 1) {
                *D_800ABDA4 = ~(one << i);
                if (h[i] != NULL) {
                    h[i]();
                }
            }
        }
    }
    if (*D_800ABDA4 & *D_800ABDA8) {
        s32 *p = &D_800ABDB0;
        s32 old = *p;
        s32 cpy = old;
        __asm__ volatile("" : "=r"(cpy) : "0"(cpy));
        *p = old + 1;
        if (cpy > 0x800) {
            printf(D_8001C080, *D_800ABDA4, *D_800ABDA8);
            D_800ABDB0 = 0;
            *D_800ABDA4 = 0;
        }
    } else {
        D_800ABDB0 = 0;
    }
    D_800AAD18.inInterrupt = 0;
    ReturnFromException();
}
