// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern s32 D_800ABE78;
extern s32 D_800ABE88;
extern s32 D_800ABE74;
extern void (*D_800ABE68)();
extern void (*D_800ABE64)();
extern s32 D_800ABEB8;
extern void (*D_800ABE50)();
s32 _padSioRW2();

s32 func_80087458(u8 *p) {
    if (D_800ABE78 == D_800ABE88 && D_800ABE74) {
        D_800ABE68();
        D_800ABE64();
    }
    if (D_800ABEB8) {
        D_800ABE50(*(s32 *)(p + 0xC));
        D_800ABE50(*(s32 *)(p + 0xC) + 0xF0);
    }
    if (p[0x37] != 0) {
        return _padSioRW2(p, p[0x37]);
    }
    return _padSioRW2(p, 0x42);
}
