// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_no1.c, function vmNoiseOn (SpuVoice padded to 0x38; single exit by an empty asm).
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
extern short D_80105CD8;
extern char D_80105CEC;
extern unsigned long D_800AC3F4;
extern struct struct_svm D_80105CF8;
extern VabHdr* D_80105CE4;
extern struct SeqStruct* D_80104C30[32];
extern SPU_VOICE_REG D_80105A28[24 ];
extern unsigned char D_80105A08[24 ];
extern unsigned short D_801054B8;
extern unsigned short D_801054BA;
extern unsigned short D_80105BF0;
extern unsigned short D_801054C0;
extern unsigned short D_801054C2;
extern unsigned short D_80105BF2;
extern unsigned short D_801054BC;
extern unsigned short D_801054BE;
extern struct SpuVoice D_801054C8[24 ];

void vmNoiseOn(unsigned char voice) {
    struct SeqStruct* score;
    s16 i;
    u16 bitsUpper;
    u16 bitsLower;
    u32 voll, volr;
    u32 voll_t, volr_t;
    u32 temp;
    s32 mvol_scaled;
    s32 pos;
    score = &D_80104C30[D_80105CF8.seq_sep_no & 0xFF]
                      [(D_80105CF8.seq_sep_no & 0xFF00) >> 8];
    mvol_scaled = D_80105CE4->mvol * 0x3FFF;
    voll_t = (D_80105CF8.volume * mvol_scaled) / 16129;
    voll_t = (voll_t * D_80105CF8.mvol * D_80105CF8.tone_vol) / 16129;
    volr_t = voll_t;
    if (D_80105CF8.seq_sep_no != 0x21) {
        voll_t = (voll_t * score->voll) / 127;
        volr_t = (volr_t * score->volr) / 127;
    }
    temp = D_80105CF8.tone_pan;
    if (temp < 64) {
        voll = voll_t;
        volr = (volr_t * temp) / 63;
    } else {
        voll = (voll_t * (127 - temp)) / 63;
        volr = volr_t;
    }
    temp = D_80105CF8.mpan;
    if (temp < 64) {
        volr = (volr * temp) / 63;
    } else {
        voll = (voll * (127 - temp)) / 63;
    }
    temp = D_80105CF8.pan;
    if (temp < 64) {
        volr = (temp * volr) / 63;
    } else {
        voll = (voll * (127 - temp)) / 63;
    }
    if (D_80105CD8 == 1) {
        if (voll < volr) {
            voll = volr;
        } else {
            volr = voll;
        }
    }
    if (D_80105CF8.seq_sep_no != 0x21) {
        voll = (voll * voll) / 16383;
        volr = (volr * volr) / 16383;
    }
    pos = voice * 8;
    SpuSetNoiseClock((D_80105CF8.note - D_80105CF8.tone_center) & 0x3F);
    ((u16*)D_80105A28)[pos + 0] = voll;
    ((u16*)D_80105A28)[pos + 1] = volr;
    D_80105A08[voice] |= 3;
    if (voice < 16) {
        bitsLower = 1 << voice;
        bitsUpper = 0;
    } else {
        bitsLower = 0;
        bitsUpper = 1 << (voice - 16);
    }
    D_801054C8[voice].unk04 = 10;
    for (i = 0; i < D_80105CEC; i++) {
        if ((D_800AC3F4 & (1 << i)) == 0) {
            D_801054C8[i].unk1b &= 1;
        }
    }
    D_801054C8[voice].unk1b = 2;
    D_801054B8 |= bitsLower;
    D_801054BA |= bitsUpper;
    D_80105BF0 &= ~D_801054B8;
    D_80105BF2 &= ~D_801054BA;
    if (D_80105CF8.tone_mode & 4) {
        D_801054BC |= bitsLower;
        D_801054BE |= bitsUpper;
    } else {
        D_801054BC &= ~bitsLower;
        D_801054BE &= ~bitsUpper;
    }
    D_801054C0 = bitsLower;
    D_801054C2 = bitsUpper;
    __asm__ volatile("");
}
