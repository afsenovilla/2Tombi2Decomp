// CC gcc-2.8.1-nocse-fp
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/ut_keyv.c (VERSION 43 plus the 4.4 store of the volume; unsigned note / fine / vag held in int-wide locals).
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
	unsigned short          vag;            
	short          reserved[4];    
} VagAtr;
extern struct struct_svm D_80105CF8;
extern ProgAtr* D_80105CDC;
extern VagAtr* D_80105CE8;
extern s32 D_80104C24;
extern struct SpuVoice D_801054C8[24 ];
void _SsVmDoAllocate(void);
void _SsVmKeyOnNow(unsigned short vagCount, unsigned short pitch);
int _SsVmVSetUp(short vabId, short prog);
unsigned short note2pitch2(unsigned short note, unsigned short fine);
void vmNoiseOn(unsigned char voice);

short SsUtKeyOnV(short voice, short vabId, short prog, short tone, unsigned short note0,
                 unsigned short fine0, short voll, short volr) {
    short tn;
    unsigned note = note0;
    unsigned fine = fine0;
    unsigned vi;
    if (D_80104C24 == 1) {
        return -1;
    }
    D_80104C24 = 1;
    if (voice < 0 || voice >= 24 ) {
        D_80104C24 = 0;
        return -1;
    }
    if (_SsVmVSetUp(vabId, prog)) {
        D_80104C24 = 0;
        return -1;
    }
    D_80105CF8.seq_sep_no = 0x21;
    D_80105CF8.note = note;
    D_80105CF8.fine = fine;
    D_80105CF8.tone = tone;
    if (voll == volr) {
        D_80105CF8.pan = 0x40;
        D_80105CF8.volume = voll;
    } else if (volr < voll) {
        D_80105CF8.volume = voll;
        D_80105CF8.pan = (volr << 6) / voll;
    } else {
        D_80105CF8.volume = volr;
        D_80105CF8.pan = 127 - (voll << 6) / volr;
    }
    D_80105CF8.mvol = D_80105CDC[prog].mvol;
    D_80105CF8.mpan = D_80105CDC[prog].mpan;
    D_80105CF8.prog_tones = D_80105CDC[prog].tones;
    tn = D_80105CF8.tone + (D_80105CF8.fake_program * 16);
    D_80105CF8.tone_prior = D_80105CE8[tn].prior;
    vi = D_80105CE8[tn].vag;
    D_80105CF8.tone_vag_idx = vi;
    D_80105CF8.tone_vol = D_80105CE8[tn].vol;
    D_80105CF8.tone_pan = D_80105CE8[tn].pan;
    D_80105CF8.tone_center = D_80105CE8[tn].center;
    D_80105CF8.tone_shift = D_80105CE8[tn].shift;
    D_80105CF8.tone_mode = D_80105CE8[tn].mode;
    if (vi == 0) {
        D_80104C24 = 0;
        return -1;
    }
    D_80105CF8.voice = voice;
    D_801054C8[voice].seq_sep_no = 0x21;
    D_801054C8[voice].vabId = vabId;
    D_801054C8[voice].fake_program = D_80105CF8.fake_program;
    D_801054C8[voice].prog = prog;
    D_801054C8[voice].vag_idx = D_80105CF8.tone_vag_idx;
    D_801054C8[voice].tone = D_80105CF8.tone;
    D_801054C8[voice].note = note;
    D_801054C8[voice].unk1b = 1;
    D_801054C8[voice].unk2 = 0;
    D_801054C8[voice].unk36 = D_80105CF8.volume;
    _SsVmDoAllocate();
    if (D_80105CF8.tone_vag_idx == 0xFF) {
        vmNoiseOn(voice);
    } else {
        _SsVmKeyOnNow(1, note2pitch2(note, fine));
    }
    D_80104C24 = 0;
    return voice;
}
