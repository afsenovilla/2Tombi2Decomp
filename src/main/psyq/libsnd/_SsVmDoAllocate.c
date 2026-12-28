// CC gcc-2.8.1-loop2
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_aloc2.c, function _SsVmDoAllocate (SpuVoice padded to 0x38).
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
typedef struct ProgAtr {         
	unsigned char tones;           
	unsigned char mvol;            
	unsigned char prior;           
	unsigned char mode;            
	unsigned char mpan;            
	char          reserved0;       
	short         attr;            
	unsigned long reserved1;       
	unsigned short reserved2;
	unsigned short reserved3;
} ProgAtr;
typedef struct VagAtr {          
	unsigned char  prior;          
	unsigned char  mode;           
	unsigned char  vol;            
	unsigned char  pan;            
	unsigned char  center;         
	unsigned char  shift;          
	unsigned char  min;            
	unsigned char  max;            
	unsigned char  vibW;           
	unsigned char  vibT;           
	unsigned char  porW;           
	unsigned char  porT;           
	unsigned char  pbmin;          
	unsigned char  pbmax;          
	unsigned char  reserved1;      
	unsigned char  reserved2;      
	unsigned short adsr1;          
	unsigned short adsr2;          
	short          prog;           
	short          vag;            
	short          reserved[4];    
} VagAtr;
extern struct struct_svm D_80105CF8;
extern s16 D_80105C90;
extern ProgAtr* D_80105CDC;
extern VagAtr* D_80105CE8;
extern SPU_VOICE_REG D_80105A28[24 ];
extern unsigned char D_80105A08[24 ];
extern struct SpuVoice D_801054C8[24 ];
extern int D_80105BB0[16];

void _SsVmDoAllocate(void) {
    int i;
    short voiceOffset;
    short damper;
    VagAtr* tn;
    int idx;
    unsigned short adsr2;
    voiceOffset = D_80105CF8.voice << 3;
    D_801054C8[D_80105CF8.voice].key_stat = 0x7FFF;
    for (i = 0; i < 16 ; i++) {
        D_80105BB0[i] &= ~(1 << D_80105CF8.voice);
    }
    if ((D_80105CF8.tone_vag_idx & 1) > 0) {
        ((short*)D_80105A28)[voiceOffset + 3] =
            ((u16*)&D_80105CDC[(D_80105CF8.tone_vag_idx - 1) / 2].reserved2)[0];
        D_80105A08[D_80105CF8.voice] |= 8;
    } else {
        ((short*)D_80105A28)[voiceOffset + 3] =
            ((u16*)&D_80105CDC[(D_80105CF8.tone_vag_idx - 1) / 2].reserved2)[1];
        D_80105A08[D_80105CF8.voice] |= 8;
    }
    idx = D_80105CF8.fake_program * 16 + D_80105CF8.tone;
    ((short*)D_80105A28)[voiceOffset + 4] = D_80105CE8[idx].adsr1;
    tn = &D_80105CE8[idx];
    adsr2 = tn->adsr2 & ~0x1F;
    damper = D_80105C90 + (tn->adsr2 & 0x1F);
    if (damper >= 32) {
        damper = 31;
    }
    damper |= adsr2;
    ((short*)D_80105A28)[voiceOffset + 5] = damper;
    D_80105A08[D_80105CF8.voice] |= 0x30;
}
