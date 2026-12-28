// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct {
    s8 prog_tones;
    s8 vabId;
    s8 note;
    s8 fine;
    s8 volume;
    s8 pan;
    s8 prog;
    s8 fake_program;
} svm_cur_t;
typedef struct {
    u8 prior;
    u8 mode;
    u8 vol;
    u8 pan;
    u8 center;
    u8 shift;
    u8 min;
    u8 max;
    u8 pad8[14];
    u8 vag;
    u8 vag_hi;
    u8 pad18[8];
} VagAtr_t;
extern svm_cur_t D_80105CF8;
extern VagAtr_t *D_80105CE8;

u8 _SsVmSelectToneAndVag(u8* toneIdx, u8* vagIdx) {
    s8 i;
    u8 vagCount;

    vagCount = 0;
    for (i = 0; i < D_80105CF8.prog_tones; i++) {
        if (D_80105CE8[D_80105CF8.fake_program * 16 + i].min <= D_80105CF8.note &&
            D_80105CF8.note <= D_80105CE8[D_80105CF8.fake_program * 16 + i].max) {
            vagIdx[vagCount] = D_80105CE8[D_80105CF8.fake_program * 16 + i].vag;
            toneIdx[vagCount++] = i;
        }
    }
    return vagCount;
}
