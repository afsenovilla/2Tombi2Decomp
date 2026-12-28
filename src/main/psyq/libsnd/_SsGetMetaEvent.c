// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"

/* Sony's assembler (an old GNU as) expanded the div / divu / rem / remu macros as `div; bnez; nop; break 7; ...;
   mflo`; today's GNU as puts the div in the first branch's delay slot. Redefine the macros (div and divu purge
   themselves to reach the real instruction, then define themselves again). */
__asm__(".macro olddiv_def\n.macro div rd, rs, rt\n.purgem div\n.ifc \\rd,$0\ndiv $0,\\rs,\\rt\n.else\n"
        ".set push\n.set noreorder\n.set noat\ndiv $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nli $1,-1\n"
        "bne \\rt,$1,2f\nlui $1,0x8000\nbne \\rs,$1,2f\nnop\nbreak 6\n2:\nmflo \\rd\n.set pop\n.endif\n"
        "olddiv_def\n.endm\n.endm\nolddiv_def\n"
        ".macro olddivu_def\n.macro divu rd, rs, rt\n.purgem divu\n.ifc \\rd,$0\ndivu $0,\\rs,\\rt\n.else\n"
        ".set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nmflo \\rd\n.set pop\n.endif\n"
        "olddivu_def\n.endm\n.endm\nolddivu_def\n"
        ".macro rem rd, rs, rt\n.set push\n.set noreorder\n.set noat\ndiv $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n"
        "1:\nli $1,-1\nbne \\rt,$1,2f\nlui $1,0x8000\nbne \\rs,$1,2f\nnop\nbreak 6\n2:\nmfhi \\rd\n.set pop\n.endm\n"
        ".macro remu rd, rs, rt\n.set push\n.set noreorder\ndivu $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\n"
        "mfhi \\rd\n.set pop\n.endm");

typedef struct {
    u8 *read_pos;
    u8 pad4[0x50 - 0x4];
    s16 unk50;
    s16 unk52;
    s16 unk54;
    u8 pad56[0x90 - 0x56];
    s32 delta_value;
    s32 unk94;
    u8 pad98[0xB0 - 0x98];
} Seq;
extern Seq *D_80104C30[];
extern u32 D_80104C2C;
s32 _SsReadDeltaValue();

void _SsGetMetaEvent(s16 arg0, s16 arg1, u8 arg2) {
    s32 b0, b1, b2;
    Seq *score = *(D_80104C30 + arg0) + arg1;

    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b2 = *score->read_pos++;
    b2 |= (b0 << 16) | (b1 << 8);
    score->unk94 = 60000000 / b2;
    if ((score->unk50 * score->unk94 * 10) < D_80104C2C * 60) {
        score->unk54 = score->unk52 = (D_80104C2C * 600) / (score->unk50 * score->unk94);
    } else {
        score->unk52 = -1;
        score->unk54 = (score->unk50 * score->unk94 * 10) / (D_80104C2C * 60);
        if ((D_80104C2C * 30) < (score->unk50 * score->unk94 * 10) % (D_80104C2C * 60)) {
            score->unk54++;
        }
    }
    score->delta_value = _SsReadDeltaValue(arg0, arg1);
}
