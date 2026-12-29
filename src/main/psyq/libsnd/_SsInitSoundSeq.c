// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/snd/seqinit.c _SsInitSoundSeq (VERSION 43), with the Psy-Q 4.4 fields from the retail code.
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
    u8 *seq_ptr;
    u8 *next_sep_pos;
    u8 *read_pos;
    u8 *unkC;
    u8 *unk10;
    u8 unk14;
    u8 unk15;
    u8 running_status;
    u8 channel_idx;
    u8 unk18;
    u8 unk19;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 unk1D;
    u8 unk1E;
    u8 unk1F;
    u8 unk20;
    u8 unk21;
    u8 unk22;
    u8 unk23;
    u8 unk24;
    u8 unk25;
    char vab_id;
    u8 panpot[16];
    u8 programs[16];
    u8 pad47[0x50 - 0x47];
    s16 resolution;
    s16 unk52;
    s16 unk54;
    s16 unk56;
    u8 pad58[8];
    s16 vol[16];
    s16 unk80;
    s16 pad82;
    s32 unk84;
    s32 unk88;
    s32 tempo;
    s32 delta_value;
    s32 unk94;
    u8 pad98[0xB0 - 0x98];
} Seq;
extern Seq *D_80104C30[];
extern s32 D_80104C2C;
extern char D_8001C610[];
extern char D_8001C628[];
int printf(char *fmt, ...);
s32 _SsReadDeltaValue(s16, s16);
short _SsInitSoundSeq(short seq_no, short vab_id, u8 *addr) {
    Seq *score;
    int channel;
    int off = seq_no * 4;
    s32 t1, t2, t3, r1, r2;

    score = *(Seq **)((char *)D_80104C30 + off);

    score->vab_id = vab_id;
    score->resolution = 0;
    score->unk18 = 0;
    score->unk19 = 0;
    score->unk1E = 0;
    score->unk1A = 0;
    score->unk1B = 0;
    score->unk1F = 0;
    score->channel_idx = 0;
    score->unk84 = 0;
    score->unk88 = 0;
    score->tempo = 0;
    score->unk56 = 0;
    score->unk21 = 0;
    score->unk20 = 1;
    score->unk14 = 0;
    score->delta_value = 0;
    score->unk1C = 0;
    score->unk1D = 0;
    score->unk15 = 0;
    score->running_status = 0;
    score->unk80 = 0;
    score->unk24 = 0;
    score->unk25 = 0;
    for (channel = 0; channel < 16; channel++) {
        score->programs[channel] = channel;
        score->panpot[channel] = 0x40;
        score->vol[channel] = 0x7F;
    }
    score->unk52 = 1;
    score->seq_ptr = addr;
    if (*score->seq_ptr == 'S' || *score->seq_ptr == 'p') {
        score->seq_ptr += 7;
        if (*score->seq_ptr++ != 1) {
            printf(D_8001C610);
            return -1;
        }
    } else {
        printf(D_8001C628);
        return 0;
    }
    r1 = *score->seq_ptr++;
    r2 = *score->seq_ptr++;
    score->resolution = r2 | (r1 << 8);
    t1 = *score->seq_ptr++;
    t2 = *score->seq_ptr++;
    t3 = *score->seq_ptr++;
    score->tempo = t3 | ((t1 << 16) | (t2 << 8));
    if ((s32)((u32)score->tempo / 2) < 60000000 % score->tempo) {
        score->tempo = 60000000 / score->tempo + 1;
    } else {
        score->tempo = 60000000 / score->tempo;
    }
    score->unk94 = score->tempo;
    score->unk24 = *score->seq_ptr++;
    score->unk25 = *score->seq_ptr++;
    score->delta_value = score->unk84 = _SsReadDeltaValue(seq_no, 0);
    score->unk10 = 0;
    score->next_sep_pos = score->seq_ptr;
    score->read_pos = score->seq_ptr;
    score->unkC = score->seq_ptr;
    if (score->resolution * (u32)score->tempo * 10 < D_80104C2C * 60) {
        score->unk54 = score->unk52 = D_80104C2C * 600 / (score->resolution * (u32)score->tempo);
    } else {
        score->unk52 = -1;
        score->unk54 = score->resolution * (u32)score->tempo * 10 / (D_80104C2C * 60);
        if (D_80104C2C * 30 < score->resolution * (u32)score->tempo * 10 % (D_80104C2C * 60)) {
            score->unk54++;
        }
    }
    score->unk56 = score->unk54;
    return 0;
}
