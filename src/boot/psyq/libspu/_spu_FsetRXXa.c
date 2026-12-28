// regswap: temp copy of parameter offset (0 words off)
// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// RETURN sony
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/spu/spu.c, function _spu_FsetRXXa (adapted).
#include "common.h"

/* Sony's assembler (an old GNU as) expanded `remu` as divu; bnez; nop; break 7; mfhi. Today's GNU as puts the divu
   in the branch delay slot: redefine the macro. */
__asm__(".macro remu rd, rs, rt\n.set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\n"
        "mfhi \\rd\n.set pop\n.endm");
extern s32 D_80026DAC;
extern u32 D_80026DB0;
extern u32 D_80026DB4;
extern u32 D_80026DB8;
extern u16 *D_80026D88;

u32 _spu_FsetRXXa(s32 offset, u32 unit) {
    u16 value;
    s32 offset_p = offset;

    if (D_80026DAC != 0 && (unit % D_80026DB4) != 0) {
        unit += D_80026DB4;
        unit &= ~D_80026DB8;
    }

    value = (unit >> D_80026DB0);
    switch (offset_p) {
    case -1:
        return value & 0xFFFF;
    case -2:
        return unit;
    default:
        D_80026D88[offset_p] = value;
    }

    return unit;
}
