// CC gcc-2.8.1-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
struct Unk {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    u16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
};

void _SsUtBuildADSR(struct Unk *arg0, s16 *arg1, s16 *arg2) {
    u16 temp_t1;
    u16 var_v0;
    s16 temp4;
    s16 temp5;
    if (arg0->unkC != 0) {
        temp_t1 = 0x8000;
    } else {
        temp_t1 = 0;
    }

    if (arg0->unkA != 0) {
        var_v0 = 0x8000;
    } else {
        var_v0 = 0;
    }

    if (arg0->unk10 != 0) {
        temp_t1 = temp_t1 | 0x4000;
    }
    if (arg0->unkE != 0) {
        temp_t1 = temp_t1 | 0x20;
    }
    temp4 = var_v0 | ((arg0->unk0 << 8) & 0x7F00) | ((arg0->unk2 << 4) & 0xF0) |
            (arg0->unk4 & 0xF);
    temp5 = temp_t1 | ((arg0->unk6 << 6) & 0x1FC0) | (arg0->unk8 & 0x1F);
    temp_t1 = temp5;
    *arg1 = temp4;
    *arg2 = temp_t1;
}
