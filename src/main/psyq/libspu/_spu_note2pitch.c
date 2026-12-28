// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// ASPSX 2.79
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/spu/s_n2p.c, function _spu_note2pitch.
#include "common.h"
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
extern u16 D_800ACA74[12];
extern u16 D_800ACA8C[128];

u16 _spu_note2pitch(int cen_note, int cen_fine, int note, int fine) {
    u_long pitch;
    u_int f;
    short n;
    short octave;
    short semi;
    fine += cen_fine;
    f = (u_short)fine;
    n = note + (f >> 7) - cen_note;
    octave = n / 12 - 2;
    semi = n % 12;
    fine = f & 0x7F;
    if (semi < 0) {
        semi += 12;
        octave = n / 12 - 3;
    }
    pitch = (D_800ACA74[semi] * D_800ACA8C[(u_short)fine]) >> 16;
    if (octave >= 0) {
        pitch = 0x3FFF;
    } else {
        pitch += 1 << (-octave - 1);
        pitch >>= -octave;
    }
    return pitch;
}
