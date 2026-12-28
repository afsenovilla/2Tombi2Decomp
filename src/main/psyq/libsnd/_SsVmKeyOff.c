// CC gcc-2.8.1-loop2
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct {
    s16 vag_idx;  /* 0x00 */
    u8 pad2[0xC];
    s16 unkE;     /* 0x0E */
    s16 unk10;    /* 0x10 */
    s16 pad12;
    s16 unk14;    /* 0x14 */
    s16 pad16;
    s16 unk18;    /* 0x18 */
    u8 pad1A[0x38 - 0x1A];
} SpuVoice;
extern s8 D_80105CEC;
extern s16 D_80105D10;
extern s32 D_800AC3F4;
extern SpuVoice D_801054C8[];
void vmNoiseOff();
void _SsVmKeyOffNow();

s32 _SsVmKeyOff(s16 a0, s16 a1, s16 a2, u16 a3) {
    u8 i;
    s32 count = 0;

    for (i = 0; i < D_80105CEC; i++) {
        s32 one = 1;
        if (!(D_800AC3F4 & (one << i)) && D_801054C8[i].unkE == a3 && D_801054C8[i].unk14 == a2 &&
            D_801054C8[i].unk10 == a0 && D_801054C8[i].unk18 == a1) {
            if (D_801054C8[i].vag_idx == 0xFF) {
                vmNoiseOff(i);
                count++;
            } else {
                D_80105D10 = i;
                _SsVmKeyOffNow(0);
                count++;
            }
        }
    }
    return count;
}
