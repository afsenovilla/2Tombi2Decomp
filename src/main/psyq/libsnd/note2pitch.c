// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct {
    u8 pad0[2];
    s8 note;
    u8 pad3[13];
    u8 tone_center;
    u8 tone_shift;
} svm_cur_t;
extern svm_cur_t D_80105CF8;
extern u16 SsPitchFromNote();

u16 note2pitch(void) {
    s32 shift = D_80105CF8.tone_shift;
    __asm__("" : "+r"(shift));
    if ((u32)(shift & 0xFF) >= 0x80) {
        shift = 0x7F;
    }
    return SsPitchFromNote(D_80105CF8.note, 0, D_80105CF8.tone_center, shift);
}
