// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern s32 D_800ABE8C;
extern s32 D_800ABE88;
extern s32 D_800ABE70;
extern s32 D_80102450[];
extern s32 D_800ABE6C;
extern void (*D_800ABE3C)();

s32 PadEnableCom(s32 mode) {
    s32 old;
    register s32 *c1 __asm__("$18");
    s32 *c2;
    s32 n;

    old = (D_800ABE8C << 1) | (D_800ABE88 == 0);
    if (old != mode) {
        D_800ABE70 = 0;
        if (mode & 1) {
            c1 = &D_80102450[0];
            n = *c1;
            D_800ABE88 = 0;
            if (n >= 0x96) {
                D_800ABE3C(D_800ABE6C);
            }
            *c1 = 0;
        } else {
            D_800ABE88 = 1;
        }
        if (mode & 2) {
            c2 = &D_80102450[1];
            D_800ABE8C = 1;
            if (*c2 >= 0x96) {
                D_800ABE3C(D_800ABE6C + 0xF0);
            }
            *c2 = 0;
        } else {
            D_800ABE8C = 0;
        }
        D_800ABE70 = 1;
    }
    return old;
}
