// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern s32 (*D_800ABE50)();
extern s32 D_800ABEB8;
void _padSioRW();

/* libpad static after SysDeqIntRP (0x80087410, 0x48 bytes), written from the retail asm. */
void func_80087410(u8 *p)
{
    s32 r;
    u8 *q;

    r = D_800ABE50(p);
    q = *(u8 **)(p + 0x3C);
    D_800ABEB8 = r;
    *q = 0;
    _padSioRW(p, -2);
}
