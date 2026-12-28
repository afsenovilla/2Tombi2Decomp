// CC gcc-2.8.1-nocse-fp
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_aloc1.c, function _SsVmAlloc (SpuVoice padded to 0x38).
#include "common.h"
typedef struct VabHdr {
 long form;
 long ver;
 long id;
 unsigned long fsize;
 unsigned short reserved0;
 unsigned short ps;
 unsigned short ts;
 unsigned short vs;
 unsigned char mvol;
 unsigned char pan;
 unsigned char attr1;
 unsigned char attr2;
 unsigned long reserved1;
} VabHdr;
typedef struct {
    short left;
    short right;
} SpuVolume;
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
struct SpuVoice {
    s16 vag_idx;
    s16 unk2;
    s16 unk04;
    u16 key_stat;
    s16 voll1;
    char pan;
    char unkb;
    s16 unkc;
    s16 note;
    s16 seq_sep_no;
    s16 fake_program;
    s16 prog;
    s16 tone;
    s16 vabId;
    s16 priority;
    u8 pad4[1];
    char unk1b;
    s16 auto_vol;
    s16 unk1e;
    s16 unk20;
    s16 unk22;
    s16 start_vol;
    s16 end_vol;
    s16 auto_pan;
    s16 unk2a;
    s16 unk2c;
    s16 unk2e;
    s16 start_pan;
    s16 end_pan;
    s16 unk36;
};
struct struct_svm {
    char prog_tones;
    char vabId;
    char note;
    char fine;
    char volume;
    char pan;
    char prog;
    char fake_program;
    char field_8_unknown;
    char field_0x9;
    char mvol;
    char mpan;
    char tone;
    char tone_vol;
    char tone_pan;
    char tone_prior;
    char tone_center;
    char tone_shift;
    u8 tone_mode;
    u8 pad;
    short seq_sep_no;
    short tone_vag_idx;
    short voice;
};
typedef struct tagSpuVoiceRegister {
    SpuVolume volume;
    u16 pitch;
    u16 addr;
    u16 adsr[2];
    u16 volumex;
    u16 loop_addr;
} SPU_VOICE_REG;
extern char D_80105CEC;
extern unsigned long D_800AC3F4;
extern struct struct_svm D_80105CF8;
extern struct SpuVoice D_801054C8[24 ];

unsigned char _SsVmAlloc(short voice) {
    u8 alloc;
    u16 lowestKeyStat;
    u8 matches;
    u16 lowestAge;
    u8 lowest;
    u8 i;
    u16 lowestPrior;
    alloc = 99;
    lowestKeyStat = 0xFFFF;
    matches = 0;
    lowestAge = 0;
    lowest = 99;
    lowestPrior = D_80105CF8.tone_prior;
    for (i = 0; i < D_80105CEC; i++) {
        if ((D_800AC3F4 & (1 << i)) == 0) {
            if (D_801054C8[i].unk1b == 0 && D_801054C8[i].key_stat == 0) {
                alloc = i;
                break;
            }
            if (D_801054C8[i].priority < lowestPrior) {
                lowestPrior = D_801054C8[i].priority;
                lowest = i;
                lowestKeyStat = D_801054C8[i].key_stat;
                lowestAge = D_801054C8[i].unk2;
                matches = 1;
            } else if (D_801054C8[i].priority == lowestPrior) {
                matches++;
                if (D_801054C8[i].key_stat < lowestKeyStat) {
                    lowestAge = D_801054C8[i].unk2;
                    lowestKeyStat = D_801054C8[i].key_stat;
                    lowest = i;
                } else if (D_801054C8[i].key_stat == lowestKeyStat) {
                    if (lowestAge < D_801054C8[i].unk2) {
                        lowestAge = D_801054C8[i].unk2;
                        lowest = i;
                    }
                }
            }
        }
    }
    if (alloc == 99) {
        if (matches == 0) {
            alloc = D_80105CEC;
        } else {
            alloc = lowest;
        }
    }
    if (alloc < D_80105CEC) {
        for (i = 0; i < D_80105CEC; i++) {
            if ((D_800AC3F4 & (1 << i)) == 0) {
                D_801054C8[i].unk2++;
            }
        }
        D_801054C8[alloc].unk2 = 0;
        D_801054C8[alloc].priority = D_80105CF8.tone_prior;
        D_801054C8[alloc].auto_pan = 0;
        D_801054C8[alloc].auto_vol = 0;
    }
    return alloc;
}
