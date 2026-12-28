// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// RETURN sony
#include "common.h"
extern void *D_800ABDF4[];
extern volatile u32 *D_800ABDF0;

void *func_8008651C(s32 dma, void *func) {
    void **tbl = D_800ABDF4;
    void **p = &tbl[dma];
    void *old = *p;

    if (func != old) {
        if (func != NULL) {
            volatile u32 *r = D_800ABDF0;
            *p = func;
            *r = (*r & 0xFFFFFF) | 0x800000 | (1 << (dma + 16));
        } else {
            volatile u32 *r = D_800ABDF0;
            *p = NULL;
            *r = ((*r & 0xFFFFFF) | 0x800000) & ~(1 << (dma + 16));
        }
    }
    return old;
}
