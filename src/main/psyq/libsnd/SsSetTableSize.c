// CC gcc-2.7.2-loop4
// FLAGS -O2 -G0 -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/sstable.c, function SsSetTableSize (loops rewritten as guarded do-while).
#include "common.h"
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
extern struct SeqStruct *D_80104C30[32];
extern s16 D_801054B0;
extern s16 D_801054B2;
extern s32 D_80104C28;

void SsSetTableSize(char* table, int s_max0, int t_max0) {
    short s_max; short t_max;
    int i;
    int j;
    D_801054B0 = s_max0;
    D_801054B2 = t_max0;
    s_max = s_max0; t_max = t_max0;
    i = 0;
    if (s_max > 0) {
        do {
            D_80104C30[i] = (struct SeqStruct*)table + i * t_max;
            i++;
        } while (i < s_max);
    }
    for (i = s_max; i < 32; i++) {
        D_80104C28 |= 1 << i;
    }
    i = 0;
    if (D_801054B0 > 0) {
        do {
            j = 0;
            if (D_801054B2 > 0) {
                do {
            D_80104C30[i][j].flags = 0;
            D_80104C30[i][j].unk22 = -1;
            D_80104C30[i][j].unk23 = 0;
            D_80104C30[i][j].vol_l = 0;
            D_80104C30[i][j].vol_r = 0;
            D_80104C30[i][j].v_time_l = 0;
            D_80104C30[i][j].v_time_r = 0;
            D_80104C30[i][j].unk4C = 0;
            D_80104C30[i][j].unkAC = 0;
            D_80104C30[i][j].unkA8 = 0;
            D_80104C30[i][j].unkA4 = 0;
            D_80104C30[i][j].unk4E = 0;
            D_80104C30[i][j].voll = 127;
            D_80104C30[i][j].volr = 127;
            D_80104C30[i][j].unk5C = 127;
            D_80104C30[i][j].unk5E = 127;
                    j++;
                } while (j < D_801054B2);
            }
            i++;
        } while (i < D_801054B0);
    }
}
