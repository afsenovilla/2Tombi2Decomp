// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern s32 D_800ABE7C;
extern s32 (*D_800ABEC0[])();
extern void (*D_800ABE38)();
void setRC2wait();
s32 _padClrIntSio0();

void func_80086DB4(u8 *p) {
    s32 r;
    s32 *c = &D_800ABE7C;

    r = D_800ABEC0[(*c)++](p);
    if (r >= 0) {
        if (D_800ABE7C != 0) {
            if (D_800ABE7C != 3 || **(u8 **)(p + 0x3C) != 0x80) {
                setRC2wait(0x3C);
                if (_padClrIntSio0() == 0) {
                    D_800ABE38(-3);
                }
            }
        }
        if (D_800ABE7C >= 5) {
            D_800ABE7C--;
        }
    } else {
        D_800ABE38(r);
    }
}
