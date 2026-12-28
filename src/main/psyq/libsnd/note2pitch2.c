// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct {
    u8 pad0[7];
    s8 fake_program;
    u8 pad8[4];
    u8 tone;
} svm_cur_t;
typedef struct {
    u8 prior, mode, vol, pan;
    u8 center, shift;
    u8 pad[26];
} VagAtr_t;
extern svm_cur_t D_80105CF8;
extern VagAtr_t *D_80105CE8;
extern u16 SsPitchFromNote(s16 note, s16 fine, u8 center, u8 shift);

u16 note2pitch2(s16 note, s16 fine) {
    s16 tone = D_80105CF8.fake_program * 16 + (s8)D_80105CF8.tone;
    return SsPitchFromNote(note, fine, D_80105CE8[tone].center, D_80105CE8[tone].shift);
}
