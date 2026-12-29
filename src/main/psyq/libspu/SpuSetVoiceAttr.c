// CC gcc-2.7.2-fp
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (MIT) src/spu/s_sva.c _SpuSetVoiceAttr (VERSION 43), rewritten to the Psy-Q 4.4 order from the retail code.
#include "common.h"
typedef struct {
    s16 left;
    s16 right;
} SpuVolume;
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
union SpuUnion {
    volatile u16 raw[0x100];
};
extern union SpuUnion *_spu_RXX;
extern u32 _spu_FsetRXXa(s32 arg0, u32 arg1);
extern u16 D_800AC5C0[];
extern s32 _spu_note2pitch(s32, s32, s32, s32);
void SpuSetVoiceAttr(SpuVoiceAttr* attr) {
    volatile s32 sp10;
    volatile s32 sp14;
    s32 bSetAll;
    s32 voice;
    u32 mask;
    s32 pos;
    u16 val;
    u16 adsr;
    s32 m10, m12, m13;
    u16 t1;
    u16 t3;

    mask = attr->mask;
    bSetAll = mask == 0;
    for (voice = 0; voice < 24; voice++) {
        if ((attr->voice & (1 << voice)) == 0) {
            continue;
        }
        pos = voice * 8;
        if (bSetAll || mask & 0x10) {
            _spu_RXX->raw[voice * 8 + 2] = attr->pitch;
        }
        if (bSetAll || mask & 0x40) {
            D_800AC5C0[voice] = attr->sample_note;
        }
        if (bSetAll || mask & 0x20) {
            t1 = D_800AC5C0[voice];
            t3 = attr->note;
            _spu_RXX->raw[pos + 2] = _spu_note2pitch(t1 >> 8, t1 & 0xFF, t3 >> 8, t3 & 0xFF);
        }
        if (bSetAll || mask & 1) {
            s32 v4;
            s32 m4;
            v4 = attr->volume.left & 0x7FFF;
            m4 = 0;
            if (bSetAll || mask & 4) {
                switch (attr->volmode.left) {
                case 1: m4 = 0x8000; break;
                case 2: m4 = 0x9000; break;
                case 3: m4 = 0xA000; break;
                case 4: m4 = 0xB000; break;
                case 5: m4 = 0xC000; break;
                case 6: m4 = 0xD000; break;
                case 7: m4 = 0xE000; break;
                }
            }
            if (m4 != 0) {
                if (attr->volume.left > 0x7F) {
                    v4 = 0x7F;
                } else if (attr->volume.left < 0) {
                    v4 = 0;
                }
            }
            _spu_RXX->raw[pos] = v4 | m4;
        }
        if (bSetAll || mask & 2) {
            s32 v5;
            s32 m5;
            v5 = attr->volume.right & 0x7FFF;
            m5 = 0;
            if (bSetAll || mask & 8) {
                switch (attr->volmode.right) {
                case 1: m5 = 0x8000; break;
                case 2: m5 = 0x9000; break;
                case 3: m5 = 0xA000; break;
                case 4: m5 = 0xB000; break;
                case 5: m5 = 0xC000; break;
                case 6: m5 = 0xD000; break;
                case 7: m5 = 0xE000; break;
                }
            }
            if (m5 != 0) {
                if (attr->volume.right > 0x7F) {
                    v5 = 0x7F;
                } else if (attr->volume.right < 0) {
                    v5 = 0;
                }
            }
            _spu_RXX->raw[pos + 1] = v5 | m5;
        }
        if (bSetAll || mask & 0x80) {
            _spu_FsetRXXa(pos | 3, attr->addr);
        }
        if (bSetAll || mask & 0x10000) {
            _spu_FsetRXXa(pos | 7, attr->loop_addr);
        }
        if (bSetAll || mask & 0x20000) {
            _spu_RXX->raw[pos + 4] = attr->adsr1;
        }
        if (bSetAll || mask & 0x40000) {
            _spu_RXX->raw[pos + 5] = attr->adsr2;
        }
        if (bSetAll || mask & 0x800) {
            val = attr->ar;
            if (val > 0x7F) {
                val = 0x7F;
            }
            m10 = 0;
            if (bSetAll || mask & 0x100) {
                if (attr->a_mode == 5) {
                    m10 = 0x80;
                }
            }
            adsr = _spu_RXX->raw[pos + 4];
            adsr &= 0xFF;
            _spu_RXX->raw[pos + 4] = adsr | ((val | m10) << 8);
        }
        if (bSetAll || mask & 0x1000) {
            val = attr->dr;
            if (val > 0xF) {
                val = 0xF;
            }
            _spu_RXX->raw[pos + 4] = (_spu_RXX->raw[pos + 4] & 0xFF0F) | (val << 4);
        }
        if (bSetAll || mask & 0x2000) {
            val = attr->sr;
            if (val > 0x7F) {
                val = 0x7F;
            }
            m12 = 0x100;
            if (bSetAll || mask & 0x200) {
                switch (attr->s_mode) {
                case 1: m12 = 0; break;
                case 5: m12 = 0x200; break;
                case 7: m12 = 0x300; break;
                }
            }
            adsr = _spu_RXX->raw[pos + 5];
            adsr &= 0x3F;
            _spu_RXX->raw[pos + 5] = adsr | ((val | m12) << 6);
        }
        if (bSetAll || mask & 0x4000) {
            val = attr->rr;
            if (val > 0x1F) {
                val = 0x1F;
            }
            m13 = 0;
            if (bSetAll || mask & 0x400) {
                switch (attr->r_mode) {
                case 3: break;
                case 7: m13 = 0x20; break;
                }
            }
            _spu_RXX->raw[pos + 5] = (_spu_RXX->raw[pos + 5] & 0xFFC0) | (val | m13);
        }
        if (bSetAll || mask & 0x8000) {
            val = attr->sl;
            if (val > 0xF) {
                val = 0xF;
            }
            adsr = _spu_RXX->raw[pos + 4];
            adsr &= 0xFFF0;
            _spu_RXX->raw[pos + 4] = adsr | val;
        }
    }
    sp14 = 1;
    for (sp10 = 0; sp10 < 2; sp10 += 1) {
        sp14 *= 13;
    }
}
