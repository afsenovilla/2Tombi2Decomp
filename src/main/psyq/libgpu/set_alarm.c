// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// ASPSX 2.79
#define set_alarm func_800834A0_hdr
#include "psyq_all.h"
#undef set_alarm
extern s32 D_800A5ADC;
extern s32 D_800A5AE0;

void set_alarm(void) {
    D_800A5ADC = VSync(-1) + 0xF0;
    D_800A5AE0 = 0;
}
