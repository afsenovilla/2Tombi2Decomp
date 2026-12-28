// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern u16 *D_800ABE9C;
extern s32 D_800ABE88;
extern s32 D_800ABE8C;
extern s32 D_800ABEA0;
extern s32 D_80102450[];
extern s32 D_800ABE70;
extern s32 D_800ABE78;
extern s32 D_800ABE7C;
extern s32 D_800ABE80;
extern u8 *D_800ABE6C;
extern void (*D_800ABE38)();
s32 _padInitSioMode();
void func_80086DB4();

s32 func_800867CC(void) {
    s32 *c;
    s32 n;

    if (D_800ABE9C[5] & 2) {
        D_800ABE9C[5] = 0;
    } else {
        D_800ABEA0 = 1;
        if (D_800ABE88) {
            c = &D_80102450[0];
            n = *c;
            if (n < 0x96) {
                *c = n + 1;
            }
        }
        if (D_800ABE8C == 0) {
            c = &D_80102450[1];
            n = *c;
            if (n < 0x96) {
                *c = n + 1;
            }
        }
        if (D_800ABE70) {
            if (D_800ABE88 <= D_800ABE8C) {
                D_800ABE7C = 0;
                D_800ABE78 = D_800ABE88;
                if (_padInitSioMode(D_800ABE6C + D_800ABE88 * 240) == 0) {
                    D_800ABE38(0xFFFF);
                }
                D_800ABE80 = 0;
                while (D_800ABE78 <= D_800ABE8C) {
                    func_80086DB4(D_800ABE6C + D_800ABE78 * 240);
                }
                D_800ABE9C[7] = 0x88;
            }
        }
    }
    return 0;
}
