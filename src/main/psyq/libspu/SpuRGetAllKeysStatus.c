// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// RETURN sony thread
// Source: psyz (github.com/Xeeynamo/psyz, MIT) decomp/src/libspu/sr_gaks.c, function SpuRGetAllKeysStatus.
#include "common.h"
typedef struct {
    u16 volume_l;
    u16 volume_r;
    u16 pitch;
    u16 addr;
    u16 adsr1;
    u16 adsr2;
    u16 volumex;
    u16 loop_addr;
} VoiceReg;
extern volatile VoiceReg *D_800AC604;
extern s32 D_800AC590;

__asm__("#sony taken bltz");

s32 SpuRGetAllKeysStatus(s32 min, s32 max, char *status) {
    s32 voice;
    s32 voice_mask;
    u16 volumex;

    if (min < 0) {
        min = 0;
    }
    if (min >= 24) {
        return -3;
    }
    if (max >= 24) {
        max = 24 - 1;
    }
    if (max < 0 || max < min) {
        return -3;
    }

    max++;
    for (voice = min; voice < max; voice++) {
        volumex = D_800AC604[voice].volumex;
        voice_mask = 1 << voice;
        if (D_800AC590 & voice_mask) {
            if (volumex > 0) {
                status[voice] = 1;
            } else {
                status[voice] = 3;
            }
        } else if (volumex > 0) {
            status[voice] = 2;
        } else {
            status[voice] = 0;
        }
    }

    return 0;
}
