// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/seqread.c (_SsContNrpn2, VERSION 43 shape).
#include "common.h"
typedef struct {
    u8 *read_pos; /* 0x00 */
    u8 pad4[4];
    u8 *loop_pos; /* 0x08 */
    u8 padC[9];
    u8 unk15;
    u8 pad16[4];
    u8 nrpn_val; /* 0x1A */
    u8 nrpn_type; /* 0x1B */
    u8 unk1C;
    u8 loop_cnt; /* 0x1D */
    u8 pad1E;
    u8 cnt; /* 0x1F */
    u8 pad2[0x90 - 0x20];
    s32 delta;
    u8 pad3[0xB0 - 0x94];
} Seq;
extern Seq *D_80104C30[];
s32 _SsReadDeltaValue();

void _SsContNrpn2(s16 acc, s16 seq, u8 val0) {
    Seq *s;
    u8 val;
    /* retail keeps the byte parameter in a2 for the two loop cases and a copy in a3 for the switch and the default
       case: an opaque tied copy (gcc ties a plain `val = val0` to a2) */
    __asm__("" : "=r"(val) : "0"(val0));
    s = &D_80104C30[acc][seq];

    switch (val) {
    case 0x14:
        s->nrpn_type = val0;
        s->unk1C = 1;
        s->delta = _SsReadDeltaValue(acc, seq);
        s->loop_pos = s->read_pos;
        break;
    case 0x1E:
        s->nrpn_type = val0;
        if (s->loop_cnt == 0) {
            s->unk15 = 0;
            s->delta = _SsReadDeltaValue(acc, seq);
        } else if (s->loop_cnt < 0x7FU) {
            s->loop_cnt--;
            s->delta = _SsReadDeltaValue(acc, seq);
            if (s->loop_cnt != 0) {
                s->read_pos = s->loop_pos;
            } else {
                s->unk15 = 0;
            }
        } else {
            _SsReadDeltaValue(acc, seq);
            s->delta = 0;
            s->read_pos = s->loop_pos;
        }
        break;
    default:
        s->nrpn_type = val;
        s->cnt++;
        s->delta = _SsReadDeltaValue(acc, seq);
        break;
    }
}
