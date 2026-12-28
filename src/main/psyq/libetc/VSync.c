// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (MIT) src/etc/vsync.c, VSync (VERSION >= 41).
#include "common.h"
extern volatile s32 *D_800AACA8;
extern volatile s32 *D_800AACAC;
extern volatile s32 D_800AACB0;
extern volatile s32 D_800AACB4;
extern volatile s32 D_800ABDE0;
void func_80085A78(s32 count, s32 max);

s32 VSync(s32 mode) {
    s32 temp_s0;
    s32 ret;
    s32 max;
    s32 waitCount;
    volatile s32 count;

    temp_s0 = *D_800AACA8;
    do {
        count = *D_800AACAC;
    } while (count != *D_800AACAC);
    ret = (count - D_800AACB0) & 0xFFFF;
    if (mode < 0) {
        return D_800ABDE0;
    }
    if (mode == 1) {
        return ret;
    }
    if (mode > 0) {
        waitCount = 1;
        waitCount = (D_800AACB4 - waitCount) + mode;
    } else {
        waitCount = D_800AACB4;
    }
    max = 0;
    if (mode > 0) {
        max = mode - 1;
    }
    func_80085A78(waitCount, max);
    temp_s0 = *D_800AACA8;
    func_80085A78(D_800ABDE0 + 1, 1);
    if ((temp_s0 & 0x400000) && ((temp_s0 ^ *D_800AACA8) >= 0)) {
        do {
        } while (!((temp_s0 ^ *D_800AACA8) & 0x80000000));
    }
    D_800AACB4 = D_800ABDE0;
    do {
        D_800AACB0 = *D_800AACAC;
    } while (D_800AACB0 != *D_800AACAC);
    return ret;
}
