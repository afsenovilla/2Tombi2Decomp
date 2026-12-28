// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// RETURN sony thread
#include "common.h"
typedef struct {
    s16 left;
    s16 right;
    u8 pad[12];
} sreg_t;
extern sreg_t D_80105A28[];
extern u8 D_80105A08[];

s16 SsUtSetVVol(s16 voice, s16 voll, s16 volr) {
    s32 r;

    if ((u16)voice < 24) {
        r = volr * 0x81;
        D_80105A28[voice].right = r;
        D_80105A28[voice].left = voll * 0x81;
        D_80105A08[voice] |= 3;
        return 0;
    }
    return -1;
}
