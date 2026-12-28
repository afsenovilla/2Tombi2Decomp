// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// RETURN sony
#include "common.h"
extern void *D_800267C8[];
extern volatile u32 *D_800267C4;

void *func_80018A68(s32 dma, void *func) {
    void **tbl = D_800267C8;
    void **p = &tbl[dma];
    void *old = *p;

    if (func != old) {
        if (func != NULL) {
            volatile u32 *r = D_800267C4;
            *p = func;
            *r = (*r & 0xFFFFFF) | 0x800000 | (1 << (dma + 16));
        } else {
            volatile u32 *r = D_800267C4;
            *p = NULL;
            *r = ((*r & 0xFFFFFF) | 0x800000) & ~(1 << (dma + 16));
        }
    }
    return old;
}
