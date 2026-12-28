// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct {
    u8 pad[0x52];
    s16 unk52;
    s16 unk54;
    u8 pad56[0x90 - 0x56];
    s32 delta_value;
    u8 pad94[0xB0 - 0x94];
} Seq;
extern Seq *D_80104C30[];
s32 _SsGetSeqData();

void _SsSeqPlay(s16 arg0, s16 arg1) {
    Seq *score = *(D_80104C30 + arg0) + arg1;
    s32 var_s0;

    if (score->delta_value - score->unk54 > 0) {
        if (score->unk52 > 0) {
            score->unk52--;
        } else if (score->unk52 == 0) {
            score->unk52 = score->unk54;
            score->delta_value--;
        } else {
            score->delta_value -= score->unk54;
        }
    } else if (score->delta_value <= score->unk54) {
        var_s0 = score->delta_value;
        do {
            do {
                _SsGetSeqData(arg0, arg1);
            } while (score->delta_value == 0);
            var_s0 += score->delta_value;
        } while (var_s0 < score->unk54);
        score->delta_value = var_s0 - score->unk54;
    }
}
