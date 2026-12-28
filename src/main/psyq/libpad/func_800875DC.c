// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// RETURN sony thread
#include "common.h"
extern s32 D_800ABE84;
extern s32 D_800ABEBC;
extern void (*D_800ABE44)();
extern s32 (*D_800ABE40)();
s32 _padSioRW2();

s32 func_800875DC(u8 *p) {
    s32 r;

    D_800ABEBC = D_800ABE84 && (**(u8 **)(p + 0x3C) >> 4) == 8 && p[0x37] == 0;
    if (!D_800ABEBC) {
        D_800ABE44(p);
    }
    r = _padSioRW2(p, (u8)D_800ABE40(p, D_800ABEBC));
    if (r == 0x5A || r == 0) {
        return r;
    }
    if (r >= 0) {
        return -4;
    }
    return r;
}
