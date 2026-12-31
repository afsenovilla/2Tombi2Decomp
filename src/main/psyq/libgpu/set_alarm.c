// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// ASPSX 2.79
#define set_alarm func_800834A0_hdr
#include "psyq_all.h"
#undef set_alarm
extern s32 g_GpuTimeoutDeadline;
extern s32 g_GpuTimeoutSpinCount;

void set_alarm(void) {
    g_GpuTimeoutDeadline = VSync(-1) + 0xF0;
    g_GpuTimeoutSpinCount = 0;
}
