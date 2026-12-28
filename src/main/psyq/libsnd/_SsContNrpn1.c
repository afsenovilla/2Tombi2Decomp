// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct {
    u8 pad[0x1A];
    u8 nrpn_val; /* 0x1A */
    u8 nrpn_type; /* 0x1B */
    u8 unk1C;
    u8 pad1D[2];
    u8 cnt; /* 0x1F */
    u8 pad2[0x90 - 0x20];
    s32 delta;
    u8 pad3[0xB0 - 0x94];
} Seq;
extern Seq *D_80104C30[];
extern void (*D_80104CB0[][16])();
s32 _SsReadDeltaValue();

void _SsContNrpn1(s16 acc, s16 seq, u8 ch) {
    Seq *s = &D_80104C30[acc][seq];

    if (s->nrpn_type == 0x28 && D_80104CB0[acc][seq] != NULL) {
        D_80104CB0[acc][seq](acc, seq, ch);
    }
    if (s->nrpn_type != 0x1E && s->nrpn_type != 0x14 && s->nrpn_type != 0x28) {
        s->nrpn_val = ch;
        s->unk1C = 0;
        s->cnt++;
    }
    s->delta = _SsReadDeltaValue(acc, seq);
}
