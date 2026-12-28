// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// ASPSX 2.79
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_n2p.c, function SsPitchFromNote.
#include "common.h"
typedef unsigned long u_long;
extern u16 D_800AC464[12];
extern u16 D_800AC47C[128];

unsigned short SsPitchFromNote(short note, short fine, unsigned char center, unsigned char shift) {
    u_long pitch;
    int s;
    int q;
    short f;
    short n;
    short octave;
    short semi;
    s = (short)(shift + fine);
    q = s / 128;
    note += q;
    note -= center;
    n = note;
    f = s - q * 128;
    if (f < 0) {
        f += 128;
        note--;
        n = note + f / 128;
    }
    octave = n / 12 - 2;
    semi = n % 12;
    if (semi < 0) {
        semi += 12;
        octave = n / 12 - 3;
    }
    pitch = (D_800AC464[semi] * D_800AC47C[f]) >> 16;
    if (octave >= 0) {
        pitch = 0x3FFF;
    } else {
        pitch += 1 << (-octave - 1);
        pitch >>= -octave;
    }
    return pitch;
}
