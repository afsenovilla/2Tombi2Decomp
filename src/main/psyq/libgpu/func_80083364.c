// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// ASPSX 2.79
#include "common.h"
extern volatile s32 *g_GpuGp1Register;
extern volatile s32 *g_GpuDmaChcrRegister;
extern volatile s32 g_GpuQueueWriteIndex_vs32;
extern volatile s32 g_GpuQueueReadIndex_vs32;
void set_alarm(void);
s32 f_CheckGpuTimeout(void);
s32 func_80082FB4(void);

s32 func_80083364(s32 mode) {
    s32 n;
    if (!mode) {
        set_alarm();
        while (g_GpuQueueWriteIndex_vs32 != g_GpuQueueReadIndex_vs32) {
            func_80082FB4();
            if (f_CheckGpuTimeout()) return -1;
        }
        while ((*g_GpuDmaChcrRegister & 0x01000000) || !(*g_GpuGp1Register & 0x04000000)) {
            if (f_CheckGpuTimeout()) return -1;
        }
        return 0;
    }
    n = (g_GpuQueueWriteIndex_vs32 - g_GpuQueueReadIndex_vs32) & 0x3F;
    if (n) func_80082FB4();
    if ((*g_GpuDmaChcrRegister & 0x01000000) || !(*g_GpuGp1Register & 0x04000000)) {
        if (n) return n;
        return 1;
    }
    return n;
}
