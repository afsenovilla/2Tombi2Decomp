// CC gcc-2.8.1-nocse-loop2-scr-blk
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct VagAtr {
    unsigned char prior;
    unsigned char mode;
    unsigned char vol;
    unsigned char pan;
    unsigned char center;
    unsigned char shift;
    unsigned char min;
    unsigned char max;
    unsigned char vibW;
    unsigned char vibT;
    unsigned char porW;
    unsigned char porT;
    unsigned char pbmin;
    unsigned char pbmax;
    unsigned char reserved1;
    unsigned char reserved2;
    unsigned short adsr1;
    unsigned short adsr2;
    short prog;
    short vag;
    short reserved[4];
} VagAtr;
typedef struct ProgAtr {
    unsigned char tones;
    unsigned char mvol;
    unsigned char prior;
    unsigned char mode;
    unsigned char mpan;
    char reserved0;
    short attr;
    unsigned long reserved1;
    unsigned long reserved2;
} ProgAtr;
typedef struct {
    u8 pad0[0x15];
    u8 unk15;
    u8 pad16;
    u8 channel;   /* 0x17 */
    u8 unk18;
    u8 unk19;
    u8 nrpn_val;  /* 0x1A */
    u8 nrpn_type; /* 0x1B */
    u8 unk1C;
    u8 unk1D;
    u8 unk1E;
    u8 cnt;       /* 0x1F */
    u8 pad20[6];
    signed char vab_id; /* 0x26 */
    u8 panpot[16];
    u8 programs[16]; /* 0x37 */
    u8 pad47[0x90 - 0x47];
    s32 delta;    /* 0x90 */
    u8 pad94[0xB0 - 0x94];
} Seq;
extern Seq *D_80104C30[];
extern void (*D_80104BD4[])();
s32 _SsReadDeltaValue(short, short);
short SsUtGetProgAtr(short, short, ProgAtr *);
short SsUtSetVagAtr(short, short, short, VagAtr *);
short SsUtGetVagAtr(short, short, short, VagAtr *);

void _SsContDataEntry(arg0, arg1, arg2)
short arg0;
short arg1;
unsigned char arg2;
{
    ProgAtr progAtr;
    VagAtr vagAtr;
    s32 toneNum;
    s32 w;
    struct { } e;
    s32 channel;
    u8 t;
    Seq *score;
    s32 m;
    s32 dd;
    s32 lt;
    s32 in;

    { int off = arg0 * 4; score = *(Seq **)((char *)D_80104C30 + off) + arg1; }
    channel = score->channel;
    SsUtGetProgAtr(score->vab_id, channel[score->programs], &progAtr);
    t = score->unk1C;
    if (t == 1 && score->unk15 == 0) {
        score->unk1D = arg2;
        score->unk1C = 0;
        score->unk15 = t;
        score->delta = _SsReadDeltaValue(arg0, arg1);
    } else if (score->unk1E == 2) {
        if (score->unk19 == 0) {
            toneNum = 0;
            if (progAtr.tones != 0) { __asm__("" : : "r"(toneNum)); do {
                __asm__("" : : "r"(toneNum));
                SsUtGetVagAtr(score->vab_id, channel[score->programs], toneNum, &vagAtr);
                lt = arg2 < 0x40;
                in = arg2 > 0x40 && arg2 < 0x80;
                __asm__("");
                __asm__("");
                __asm__("");
                __asm__("");
                __asm__("");
                __asm__("");
                __asm__("");
                __asm__("");
                switch (score->unk18) {
                case 0:
                    vagAtr.pbmin = vagAtr.pbmax = arg2 & 0x7F;
                    break;
                case 1: {
                    u16 temp;
                    if (in) {
                        m = arg2 * 25;
                        dd = arg2 * 100;
                        __asm__("" : : "r"(m));
                        temp = ((dd / 0x2000) * 0x2000) & 0xE000;
                    } else {
                        temp = 0;
                    }
                    if (lt) {
                        vagAtr.shift += temp;
                    } else {
                        vagAtr.shift += temp;
                    }
                    break;
                }
                case 2: {
                    u16 temp2;
                    if (arg2 >= 0x40 && arg2 < 0x80) {
                        temp2 = (arg2 * 100) * 0x40;
                    } else {
                        temp2 = 0;
                    }
                    if (lt) {
                        vagAtr.center += temp2;
                    } else {
                        vagAtr.center += temp2;
                    }
                    break;
                }
                }
                SsUtSetVagAtr(score->vab_id, channel[score->programs], toneNum, &vagAtr);
                toneNum++;
            } while (toneNum < progAtr.tones); }
        }
        score->delta = _SsReadDeltaValue(arg0, arg1);
        score->unk1E = 0;
    } else if (score->cnt == 2) {
        if (score->nrpn_type == 0x10) { D_80104BD4[score->nrpn_val](score->vab_id, channel[score->programs], 0, vagAtr, score->nrpn_val, arg2, ({ w = *(u16 *)&vagAtr; __asm__("" : "=m"(D_80104C30[0]) : "r"(w)); e; })); } else { D_80104BD4[score->nrpn_val](score->vab_id, channel[score->programs], score->nrpn_type, vagAtr, score->nrpn_val, arg2, ({ w = *(u16 *)&vagAtr; __asm__("" : "=m"(D_80104C30[0]) : "r"(w)); e; })); }
        score->delta = _SsReadDeltaValue(arg0, arg1);
        score->cnt = 0;
    } else {
        score->delta = _SsReadDeltaValue(arg0, arg1);
    }
    { s32 pad; __asm__("" : : "g"(pad)); }
}
