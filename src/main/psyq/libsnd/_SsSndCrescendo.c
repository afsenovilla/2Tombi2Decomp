// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/cres.c, adapted.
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
short _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr);
short _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short arg3);

void _SsSndCrescendo(short seq_access_num, short arg1) {
    struct SeqStruct* score = &D_80104C30[seq_access_num][arg1];
    int vol;
    int l, r;
    unsigned short t;
    unsigned short voll, volr;
    if (++score->v_time_r > score->v_time_l) {
        D_80104C30[seq_access_num][arg1].flags &= ~0x10;
    } else {
        vol = (score->vol_l * score->v_time_r) / score->v_time_l;
        vol -= score->vol_r;
        /* the unsigned twin of the read above, kept apart from it (lh + lhu in retail) */
        t = *(volatile unsigned short *)&score->vol_r;
        if (vol != 0) {
            score->vol_r = t + vol;
            _SsVmGetSeqVol(seq_access_num | (arg1 << 8), &voll, &volr);
            l = voll + vol;
            if (l > 127) {
                l = 127;
            }
            if (l < 0) {
                l = 0;
            }
            r = volr + vol;
            if (r > 127) {
                r = 127;
            }
            if (r < 0) {
                r = 0;
            }
            _SsVmSetSeqVol(seq_access_num | (arg1 << 8), l, r, 1);
            if ((l == 127 && r == 127) || (l == 0 && r == 0)) {
                D_80104C30[seq_access_num][arg1].flags &= ~0x10;
            }
        }
    }
    _SsVmGetSeqVol(seq_access_num | (arg1 << 8), &score->unk5C, &score->unk5E);
}
