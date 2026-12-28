// CC gcc-2.8.1-fp
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_init.c, function _SsVmInit (SpuVoice padded to 0x38 with a field at 0x36; one more global cleared).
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
typedef struct {
    unsigned long	voice;		 
    unsigned long	mask;		 
    SpuVolume		volume;		 
    SpuVolume		volmode;	 
    SpuVolume		volumex;	 
    unsigned short	pitch;		 
    unsigned short	note;		 
    unsigned short	sample_note;	 
    short		envx;		 
    unsigned long	addr;		 
    unsigned long	loop_addr;	 
    long		a_mode;		 
    long		s_mode;		 
    long		r_mode;		 
    unsigned short	ar;		 
    unsigned short	dr;		 
    unsigned short	sr;		 
    unsigned short	rr;		 
    unsigned short	sl;		 
    unsigned short	adsr1;		 
    unsigned short	adsr2;		 
} SpuVoiceAttr;
typedef struct {
    unsigned long	mask;	   
    long		mode;	   
    SpuVolume		depth;	   
    long                delay;	   
    long                feedback;  
} SpuReverbAttr;
/* &_ss_spu_vm_rec[2] of the file-static long _ss_spu_vm_rec[0x44] (0x80105DB8) */
extern long D_80105DC0[];
extern short D_80105CD8;
extern SpuReverbAttr D_80105BF8;
extern u8 D_80105D18[16 ];
extern signed char D_80105CEC;
extern int D_80105CF0;
extern u16 D_80105D70;
extern short D_80105CDA;
extern struct struct_svm D_80105CF8;
extern s16 D_80105C90;
extern char D_80105D28;
extern SPU_VOICE_REG D_80105A28[24 ];
extern unsigned char D_80105A08[24 ];
extern unsigned short D_801054B8;
extern unsigned short D_801054BA;
extern unsigned short D_80105BF0;
extern unsigned short D_801054C0;
extern unsigned short D_801054C2;
extern unsigned short D_801054BC;
extern unsigned short D_801054BE;
extern struct SpuVoice D_801054C8[24 ];
void _SsVmFlush(void);
void _spu_setInTransfer(s32);

void _SsVmInit(signed char numVoices) {
    SpuVoiceAttr attr;
    unsigned short i;
    unsigned int n;
    _spu_setInTransfer(0);
    D_80105C90 = 0;
    SpuInitMalloc(32, (char*)D_80105DC0);
    for (i = 0; i < 24  * 8; i++) {
        ((short*)D_80105A28)[i] = 0;
    }
    for (i = 0; i < 24 ; i++) {
        D_80105A08[i] = 0;
    }
    D_80105D70 = 0;
    for (i = 0; i < 16 ; i++) {
        D_80105D18[i] = 0;
    }
    n = numVoices;
    if (n >= 24 ) {
        D_80105CEC = 24 ;
    } else {
        D_80105CEC = n;
    }
    attr.mask = (0x01 <<  0)  | (0x01 <<  1)  | (0x01 <<  4)  |
                (0x01 <<  7)  | (0x01 << 17)  | (0x01 << 18) ;
    attr.pitch = 0x1000;
    attr.addr = 0x1000;
    attr.adsr1 = 0x80FF;
    attr.volume.left = 0;
    attr.volume.right = 0;
    attr.adsr2 = 0x4000;
    for (i = 0; i < D_80105CEC; i++) {
        D_801054C8[i].unk2 = 0x18;
        D_801054C8[i].vag_idx = 0xFF;
        D_801054C8[i].unk1b = 0;
        D_801054C8[i].unk04 = 0;
        D_801054C8[i].key_stat = 0;
        D_801054C8[i].seq_sep_no = -1;
        D_801054C8[i].fake_program = 0;
        D_801054C8[i].prog = 0;
        D_801054C8[i].tone = 0xFF;
        D_801054C8[i].voll1 = 0;
        D_801054C8[i].unkc = 0;
        D_801054C8[i].pan = 0x40;
        D_801054C8[i].unk36 = 0;
        D_801054C8[i].auto_vol = 0;
        D_801054C8[i].unk1e = 0;
        D_801054C8[i].unk20 = 0;
        D_801054C8[i].unk22 = 0;
        D_801054C8[i].auto_pan = 0;
        D_801054C8[i].unk2a = 0;
        D_801054C8[i].unk2c = 0;
        D_801054C8[i].unk2e = 0;
        D_801054C8[i].start_pan = 0;
        D_801054C8[i].start_vol = 0;
        attr.voice = 1 << i;
        SpuSetVoiceAttr(&attr);
        D_80105CF8.voice = i;
        _SsVmKeyOffNow(1);
    }
    D_80105BF8.mask = 0;
    D_80105BF8.depth.left = 0x3FFF;
    D_80105BF8.depth.right = 0x3FFF;
    D_80105BF8.mode = 0;
    D_801054B8 = 0;
    D_801054BA = 0;
    D_80105BF0 = 0;
    D_801054BC = 0;
    D_801054BE = 0;
    D_801054C0 = 0;
    D_801054C2 = 0;
    D_80105D28 = 0;
    D_80105CD8 = 0;
    D_80105CF0 = 0;
    D_80105CDA = 128;
    _SsVmFlush();
}
