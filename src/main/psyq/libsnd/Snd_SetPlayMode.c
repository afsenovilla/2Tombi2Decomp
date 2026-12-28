// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// EPILOGUE sony
// Source: psyz (github.com/Xeeynamo/psyz, MIT) decomp/src/libsnd/playmode.c, function Snd_SetPlayMode (adapted to 4.4).
#include "common.h"
struct SeqStruct {
    u8 *seq_ptr;      /* 0x00 */
    u8 *read_pos;     /* 0x04 */
    u8 *next_sep_pos; /* 0x08 */
    u8 *loop_pos;     /* 0x0C */
    u32 unk10;
    u8 play_mode;     /* 0x14 */
    u8 pad15[0x20 - 0x15];
    u8 l_count;       /* 0x20 */
    u8 unk21;         /* 0x21 */
    u8 pad22[0x58 - 0x22];
    u16 voll;         /* 0x58 */
    u16 volr;         /* 0x5A */
    u8 pad5C[0x98 - 0x5C];
    u32 flags;        /* 0x98 */
    u8 pad9C[0xB0 - 0x9C];
};
extern struct SeqStruct *D_80104C30[];
void _SsVmSetSeqVol();

void Snd_SetPlayMode(s16 sep_access_num, s16 seq_num, s32 play_mode, s16 l_count) {
    struct SeqStruct *score = &D_80104C30[sep_access_num][seq_num];

    play_mode = (s8)play_mode;
    score->seq_ptr = score->read_pos;
    score->next_sep_pos = score->read_pos;
    score->loop_pos = score->read_pos;
    D_80104C30[sep_access_num][seq_num].flags &= ~0x200;
    D_80104C30[sep_access_num][seq_num].flags &= ~0x4;
    score->l_count = l_count;

    if (play_mode == 1) {
        D_80104C30[sep_access_num][seq_num].flags |= 1;
        score->unk21 = 0;
        score->play_mode = play_mode;
        _SsVmSetSeqVol((s16)(sep_access_num | (seq_num << 8)), score->voll, score->volr, 1);
    } else if (play_mode == 0) {
        D_80104C30[sep_access_num][seq_num].flags |= 2;
    }
}
