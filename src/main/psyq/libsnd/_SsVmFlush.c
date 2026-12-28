// CC gcc-2.8.1-nocse-fp
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_f.c (VERSION 43, SpuVoice padded to 0x38; pointer-style history accesses, single exit by an empty asm).
#include "common.h"
typedef struct {
    short left;
    short right;
} SpuVolume;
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
extern char D_80105CEC;
extern char D_80105D28;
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
extern unsigned int D_80105BAC;
extern int D_80105BB0[16];
extern void (*D_80105BA8)();
extern void (*D_80105A20)();

void _SsVmFlush(void) {
    SpuVoiceAttr attr;
    s32 i;
    u32 env_mask;
    s16 lo;
    u8 hi;
    D_80105BAC = (D_80105BAC + 1) & 0xF;
    *(D_80105BB0 + D_80105BAC) = 0;
    for (i = 0; i < D_80105CEC; i++) {
        SpuGetVoiceEnvelope(i, &D_801054C8[i].key_stat);
        if (D_801054C8[i].key_stat == 0) {
            *(D_80105BB0 + D_80105BAC) |= 1 << i;
        }
    }
    if (D_80105D28 == 0) {
        env_mask = 0xFFFFFFFF;
        for (i = 0; i < 15; i++) {
            env_mask &= *(D_80105BB0 + i);
        }
        for (i = 0; i < D_80105CEC; i++) {
            if (env_mask & (1 << i)) {
                if (D_801054C8[i].unk1b == 2) {
                    if (i < 16) {
                        lo = 1 << i;
                        hi = 0;
                    } else {
                        lo = 0;
                        hi = 1 << (i - 16);
                    }
                    SpuSetNoiseVoice(0, (hi << 16) | lo);
                }
                D_801054C8[i].unk1b = 0;
            }
        }
    }
    D_801054B8 &= ~D_80105BF0;
    D_801054BA &= ~D_80105BF2;
    for (i = 0; i < 24 ; i++) {
        if (D_801054C8[i].auto_vol != 0) {
            D_80105BA8(i);
        }
        if (D_801054C8[i].auto_pan != 0) {
            D_80105A20(i);
        }
    }
    for (i = 0; i < 24 ; i++) {
        attr.mask = 0;
        attr.voice = 1 << i;
        if (D_80105A08[i] & 1) {
            attr.mask = (0x01 <<  0)  | (0x01 <<  1) ;
            attr.volume.left = ((u16*)D_80105A28)[i * 8];
            attr.volume.right = ((u16*)D_80105A28)[i * 8 + 1];
        }
        if (D_80105A08[i] & 4) {
            attr.mask |= (0x01 <<  4) ;
            attr.pitch = ((u16*)D_80105A28)[i * 8 + 2];
        }
        if (D_80105A08[i] & 8) {
            attr.mask |= (0x01 <<  7) ;
            attr.addr = ((u16*)D_80105A28)[i * 8 + 3] << 3;
        }
        if (D_80105A08[i] & 0x10) {
            attr.mask |= (0x01 << 17)  | (0x01 << 18) ;
            attr.adsr1 = ((u16*)D_80105A28)[i * 8 + 4];
            attr.adsr2 = ((u16*)D_80105A28)[i * 8 + 5];
        }
        if (attr.mask != 0) {
            SpuSetVoiceAttr(&attr);
        }
        D_80105A08[i] = 0;
    }
    SpuSetKey(0, ((D_80105BF2 & 0xFF) << 16) | D_80105BF0);
    SpuSetKey(1, ((D_801054BA & 0xFF) << 16) | D_801054B8);
    SpuSetReverbVoice(8, ((D_801054BE & 0xFF) << 16) | D_801054BC);
    SpuSetNoiseVoice(8, ((D_801054C2 & 0xFF) << 16) | D_801054C0);
    D_80105BF0 = 0;
    D_80105BF2 = 0;
    D_801054B8 = 0;
    D_801054BA = 0;
    D_801054C0 = 0;
    D_801054C2 = 0;
    __asm__ volatile("");
}
