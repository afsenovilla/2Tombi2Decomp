// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern s32 D_800ABEB8;
extern s32 (*D_800ABE50)();
extern s32 D_800ABE84;
extern s32 D_800ABEB0;
s32 _padSioRW2();

s32 func_80087530(u8 *p) {
    s32 r;

    if (D_800ABEB8) {
        D_800ABE50(*(s32 *)(p + 0xC) + 0x1E0);
        D_800ABE50(*(s32 *)(p + 0xC) + 0x2D0);
    }
    r = _padSioRW2(p, p[0x37] ? 0 : D_800ABE84);
    if (r < 0) {
        return r;
    }
    D_800ABEB0 = (r & 0xF) * 2;
    if (D_800ABEB0 == 0) {
        D_800ABEB0 = 0x20;
    }
    return 0;
}
