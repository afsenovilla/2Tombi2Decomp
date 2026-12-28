// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (MIT) src/etc/vsync.c, VSync (VERSION >= 41).
#include "common.h"
extern volatile s32 *D_8002567C;
extern volatile s32 *D_80025680;
extern volatile s32 D_80025684;
extern volatile s32 D_80025688;
extern volatile s32 D_800267B4;
void func_80017FC4(s32 count, s32 max);

s32 VSync(s32 mode) {
    s32 temp_s0;
    s32 ret;
    s32 max;
    s32 waitCount;
    volatile s32 count;

    temp_s0 = *D_8002567C;
    do {
        count = *D_80025680;
    } while (count != *D_80025680);
    ret = (count - D_80025684) & 0xFFFF;
    if (mode < 0) {
        return D_800267B4;
    }
    if (mode == 1) {
        return ret;
    }
    if (mode > 0) {
        waitCount = 1;
        waitCount = (D_80025688 - waitCount) + mode;
    } else {
        waitCount = D_80025688;
    }
    max = 0;
    if (mode > 0) {
        max = mode - 1;
    }
    func_80017FC4(waitCount, max);
    temp_s0 = *D_8002567C;
    func_80017FC4(D_800267B4 + 1, 1);
    if ((temp_s0 & 0x400000) && ((temp_s0 ^ *D_8002567C) >= 0)) {
        do {
        } while (!((temp_s0 ^ *D_8002567C) & 0x80000000));
    }
    D_80025688 = D_800267B4;
    do {
        D_80025684 = *D_80025680;
    } while (D_80025684 != *D_80025680);
    return ret;
}
