// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct {
    s16 vag_idx;  /* 0x00 */
    u8 pad2[0xC];
    u16 note;     /* 0x0E */
    s16 seq_sep_no; /* 0x10 */
    s16 pad12;
    s16 prog;     /* 0x14 */
    u16 tone;     /* 0x16 */
    s16 vabId;    /* 0x18 */
    u8 pad1A[0x38 - 0x1A];
} SpuVoice;
typedef struct {
    u8 pad[0xC];
    u8 pbmin;
    u8 pbmax;
    u8 padE[0x12];
} VagAtr_t;
typedef struct {
    u8 pad[0xC];
    u8 tone;
    u8 padD[11];
    s16 voice;
} svm_cur_t;
typedef struct {
    s16 volL;
    s16 volR;
    u16 pitch;
    u8 pad[10];
} sreg_t;
extern SpuVoice D_801054C8[];
extern s8 D_80105CFF;
extern VagAtr_t *D_80105CE8;
extern svm_cur_t D_80105CF8;
extern sreg_t D_80105A28[];
extern u8 D_80105A08[];
u16 note2pitch2();

s32 _SsVmPBVoice(s16 voice, s16 seq_sep_no, s16 vabId, s16 prog, u16 pitch) {
    s16 bend;
    u16 note;
    u16 fine;
    s32 tone;
    s32 x;
    s32 x_f;
    u8 *p;
    s32 fp;
    u8 t;

    bend = pitch - 64;
    if (D_801054C8[voice].seq_sep_no != seq_sep_no) {
        return 0;
    }
    if (D_801054C8[voice].vabId != vabId) {
        return 0;
    }
    if (D_801054C8[voice].prog != prog) {
        return 0;
    }
    fp = D_80105CFF;
    do {
        tone = D_801054C8[voice].tone;
        note = D_801054C8[voice].note;
    } while (0);
    tone += fp * 16;
    if (bend > 0) {
        x = bend * D_80105CE8[(u16)tone].pbmax;
        note += x / 63;
        fine = (x % 63) * 2;
    } else if (bend < 0) {
        __asm__ volatile("");
        x_f = bend * D_80105CE8[tone & 0xFFFF].pbmin;
        note = note + x_f / 64 - 1;
        fine = (x_f % 64) * 2 + 0x7F;
    } else {
        fine = 0;
    }
    t = *(u8 *)&D_801054C8[voice].tone;
    /* retail keeps &_svm_cur.tone in a register for the two stores (gcc 2.7.2 folds a plain pointer): opaque copy */
    __asm__("" : "=r"(p) : "0"(&D_80105CF8.tone), "r"(t));
    *(s16 *)(p + 12) = voice;
    *p = t;
    D_80105A28[voice].pitch = note2pitch2(note, fine);
#ifdef MIPSEL
    {
        /* v0 kept busy: retail ORs in v1 and loads the result after the store */
        register s32 z __asm__("$2");
        __asm__("" : "=r"(z));
        D_80105A08[voice] |= 4;
        __asm__("" : : "r"(z));
    }
    __asm__ volatile("");
#else
    D_80105A08[voice] |= 4;
#endif
    return 1;
}
