// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -fsigned-char -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/midicc.c, function _SsSetControlChange (adapted).
#include "common.h"
typedef void (*sCb)();
typedef struct _SsFCALL {
    sCb noteon;
    sCb programchange;
    sCb pitchbend;
    sCb metaevent;
    sCb control[13];
    sCb ccentry[20];
} _SsFCALL;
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
extern _SsFCALL D_80104B90;
extern struct SeqStruct* D_80104C30[32];
int _SsReadDeltaValue(short seq_access_num, short seq_num);

void _SsSetControlChange(s16 seq_no, s16 sep_no, u8 control) {
    struct SeqStruct* score;
    int data;
    score = &(*(D_80104C30 + seq_no))[sep_no];
    data = *score->seq_ptr++;
    switch (control) {
    case 0:
        score->vab_id = data;
        score->delta_value = _SsReadDeltaValue(seq_no, sep_no);
        break;
    case 6:
        D_80104B90.control[2](seq_no, sep_no, data);
        break;
    case 7:
        D_80104B90.control[3](seq_no, sep_no, data);
        break;
    case 10:
        D_80104B90.control[4](seq_no, sep_no, data);
        break;
    case 11:
        D_80104B90.control[5](seq_no, sep_no, data);
        break;
    case 64:
        D_80104B90.control[6](seq_no, sep_no, data);
        break;
    case 91:
        D_80104B90.control[11](seq_no, sep_no, data);
        break;
    case 98:
        D_80104B90.control[7](seq_no, sep_no, data);
        break;
    case 99:
        D_80104B90.control[8](seq_no, sep_no, data);
        break;
    case 100:
        D_80104B90.control[9](seq_no, sep_no, data);
        break;
    case 101:
        D_80104B90.control[10](seq_no, sep_no, data);
        break;
    case 121:
        D_80104B90.control[12](seq_no, sep_no);
        break;
    default:
        score->delta_value = _SsReadDeltaValue(seq_no, sep_no);
        break;
    }
}
