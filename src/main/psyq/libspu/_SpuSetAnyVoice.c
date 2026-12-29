// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psx_tomba src/psyq/libspu/s_sav.c (MIT); rewritten from the retail code (the pointer form of each arm, 2.8.1).
#include "common.h"
typedef volatile u16 vu16;
union SpuUnion {
    vu16 raw[0x100];
};
extern s32 D_800AC5F0;
extern volatile s32 D_800AC5BC;
extern union SpuUnion *_spu_RXX;
extern vu16 D_80105D40[];
u32 _SpuSetAnyVoice(long on_off, unsigned long voice_bit, s32 arg2, s32 arg3) {
    s32 var_t2;
#ifdef MIPSEL
    /* the pointer in a0: on_off and voice_bit move to t1 / t0 as in retail */
    register vu16 *p __asm__("$4");
#else
    vu16 *p;
#endif
    vu16 *q;
    if (!(D_800AC5F0 & 1)) {
        p = _spu_RXX->raw;
        var_t2 = ((p[arg3] & 0xFF) << 0x10) | p[arg2];
    } else {
        p = D_80105D40;
        var_t2 = ((p[arg3] & 0xFF) << 0x10) | p[arg2];
    }
    switch (on_off) {
        case 1:
            if (D_800AC5F0 & 1) {
                *(D_80105D40 + arg2) |= voice_bit;
                *(D_80105D40 + arg3) |= (voice_bit >> 0x10) & 0xFF;
                D_800AC5BC |= 1 << ((arg2 - 0xC6) >> 1);
    __asm__("" : : "r"(voice_bit), "r"(voice_bit), "r"(voice_bit), "r"(voice_bit), "r"(voice_bit), "r"(voice_bit));
    __asm__("" : : "r"(voice_bit), "r"(voice_bit), "r"(voice_bit), "r"(voice_bit), "r"(voice_bit), "r"(voice_bit));
            } else {
                q = _spu_RXX->raw;
                q[arg2] |= voice_bit;
                q[arg3] |= (voice_bit >> 0x10) & 0xFF;
            }
            var_t2 |= voice_bit & 0xFFFFFF;
        break;
        case 0:
            if (D_800AC5F0 & 1) {
                *(D_80105D40 + arg2) &= ~voice_bit;
                *(D_80105D40 + arg3) &= ~((voice_bit >> 0x10) & 0xFF);
                D_800AC5BC |= 1 << ((arg2 - 0xC6) >> 1);
            } else {
                q = _spu_RXX->raw;
                q[arg2] &= ~voice_bit;
                q[arg3] &= ~((voice_bit >> 0x10) & 0xFF);
            }
            var_t2 &= ~(voice_bit & 0xFFFFFF);
        break;
        case 8:
            __asm__("" : : "r"(on_off), "r"(on_off), "r"(on_off));
            if (D_800AC5F0 & 1) {
                *(D_80105D40 + arg2) = voice_bit;
                *(D_80105D40 + arg3) = (voice_bit >> 0x10) & 0xFF;
                D_800AC5BC |= 1 << ((arg2 - 0xC6) >> 1);
            } else {
                vu16 *r = _spu_RXX->raw;
                r[arg2] = voice_bit;
                r[arg3] = (voice_bit >> 0x10) & 0xFF;
            }
            var_t2 = voice_bit & 0xFFFFFF;
        break;
    }
    return var_t2 & 0xFFFFFF;
}
