// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// ASPSX 2.79
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/spu/s_n2p.c, function _spu_pitch2note.
#include "common.h"
typedef unsigned short u_short;
typedef unsigned int u_int;
extern u16 D_800ACA74[12];
extern u16 D_800ACA8C[128];

s32 _spu_pitch2note(short note_high, int note_low, u_short pitch) {
    int octave = 0;
    int i;
    u_short semitone;
    int fine;
    int step;
    u_int lo;
    u_short frac;
    if (pitch >= 0x4000) {
        pitch = 0x3FFF;
    }
    for (i = 0; i < 14; i++) {
        if ((pitch >> i) & 1) {
            octave = i;
        }
    }
    pitch = pitch << (15 - octave);
    for (i = 11; i >= 0; i--) {
        if (pitch >= D_800ACA74[i]) {
            semitone = i;
            break;
        }
    }
    frac = ((u_int)pitch << 15) / D_800ACA74[semitone];
    for (i = 127; i >= 0; i--) {
        if (frac >= D_800ACA8C[i]) {
            fine = i;
            break;
        }
    }
    step = fine + 1;
    fine = note_low;
    fine += step;
    semitone = semitone + (note_high + (octave - 12) * 12) + ((lo = (u_short)fine) >> 7);
    return (semitone << 8) | (lo & 0x7E);
}
