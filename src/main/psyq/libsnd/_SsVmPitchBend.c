// CC gcc-2.8.1-loop2
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern s8 D_80105CEC;
extern s16 D_80105D0C;
s32 _SsVmVSetUp();
s16 _SsVmPBVoice();

s32 _SsVmPitchBend(s16 seq_sep_no, s16 vabId, s16 prog, u16 pitch) {
    s16 i;
    s32 sum;

    _SsVmVSetUp(vabId, prog);
    sum = 0;
    D_80105D0C = seq_sep_no;
    for (i = 0; i < D_80105CEC; i++) {
        sum += _SsVmPBVoice(i, seq_sep_no, vabId, prog, pitch);
    }
    return sum;
}
