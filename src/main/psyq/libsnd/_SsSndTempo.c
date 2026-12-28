// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/tempo.c, adapted.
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

struct SeqStruct {
      u8* seq_ptr;
      u8* read_pos;
      u8* next_sep_pos;
      u8* loop_pos;
      u32 unk10;
      u8 play_mode;
      u8 unk15;
      u8 running_status;
      u8 channel_idx;
      u8 unk18;
      u8 unk19;
      u8 fn_idx;
      u8 unk1B;
      u8 unk1C;
      u8 unk1D;
      u8 unk1E;
      u8 unk1F;
      char l_count;
      char unk21;
      char unk22;
      char unk23;
      char rhythm_n;
      char rhythm_d;
      char vab_id;
      u8 panpot[16];
      u8 programs[16];
      u8 unk47;
      short vol_l;
      short vol_r;
      s16 unk4C;
      s16 unk4E;
      s16 resolution;
      s16 unk52;
      s16 unk54;
      s16 unk56;
      u16 voll;
      u16 volr;
      s16 unk5C;
      s16 unk5E;
      short vol[16];
      s16 channel_mute;
      u8 unk82;
      u8 unk83;
      s32 unk84;
      s32 unk88;
      s32 tempo;
      s32 delta_value;
      u32 unk94;
      unsigned int flags;
      int v_time_l;
      int v_time_r;
      u32 unkA4;
      s32 unkA8;
      s32 unkAC;
};
extern struct SeqStruct *D_80104C30[];
extern u32 D_80104C2C;

void _SsSndTempo(short seq_no, short sep_no) {
    struct SeqStruct* score;
    /* retail copies seq_no to a2 after its first use and extends it again for the two tails: a register-bound,
       opaque (tied operand) copy; a plain local is extended once, a plain copy lands in t1 */
#ifdef MIPSEL
    register short sq __asm__("$6");
    __asm__("" : "=r"(sq) : "0"(seq_no));
#else
    short sq = seq_no;
#endif
    score = &D_80104C30[seq_no][sep_no];
    score->unkA8--;
    if (score->unkA8 < 0) {
        D_80104C30[seq_no][sep_no].flags &= ~0x40;
        D_80104C30[seq_no][sep_no].flags &= ~0x80;
        return;
    }
    if (score->unk4E > 0) {
        if (score->unkA8 % score->unk4E == 0) {
            if (score->unk94 > score->unkAC) {
                score->unk94--;
            } else if (score->unk94 < score->unkAC) {
                score->unk94++;
            }
            score->unk54 =
                (score->resolution * score->unk94 * 10) / (D_80104C2C * 60);
            if (score->unk54 <= 0) {
                score->unk54 = 1;
            }
            if (score->unkA8 == 0 || score->unk94 == score->unkAC) {
                D_80104C30[sq][sep_no].flags &= ~0x40;
                D_80104C30[sq][sep_no].flags &= ~0x80;
            }
        }
    } else {
        if (score->unk94 > score->unkAC) {
            score->unk94 += score->unk4E;
            if (score->unk94 < score->unkAC) {
                score->unk94 = score->unkAC;
            }
        } else if (score->unk94 < score->unkAC) {
            score->unk94 -= score->unk4E;
            if (score->unk94 > score->unkAC) {
                score->unk94 = score->unkAC;
            }
        }
        score->unk54 =
            (score->resolution * score->unk94 * 10) / (D_80104C2C * 60);
        if (score->unk54 <= 0) {
            score->unk54 = 1;
        }
        if (score->unkA8 == 0 || score->unk94 == score->unkAC) {
            D_80104C30[sq][sep_no].flags &= ~0x40;
            D_80104C30[sq][sep_no].flags &= ~0x80;
        }
    }
}
