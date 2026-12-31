// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// EPILOGUE sony
#include "common.h"
extern volatile s32 *g_GpuGp1Register;
extern volatile s32 *g_GpuDmaMadrRegister_s32Ptr;
extern volatile s32 *g_GpuDmaChcrRegister;
extern volatile s32 *g_DmaControlRegister;
extern volatile s32 g_GpuQueueWriteIndex_vs32;
extern volatile s32 g_GpuQueueReadIndex_vs32;
extern s32 g_GpuResetSavedInterruptMask;
extern s32 g_GpuTimeoutDeadline;
extern s32 g_GpuTimeoutSpinCount;
extern char D_8001BFE0[];
s32 VSync(s32);
s32 SetIntrMask(s32);

s32 f_CheckGpuTimeout(void) {
    s32 m;
    if (g_GpuTimeoutDeadline < VSync(-1) || g_GpuTimeoutSpinCount++ > 0xF0000) {
        *g_GpuGp1Register;
        printf(D_8001BFE0, (g_GpuQueueWriteIndex_vs32 - g_GpuQueueReadIndex_vs32) & 0x3F, *g_GpuGp1Register, *g_GpuDmaChcrRegister, *g_GpuDmaMadrRegister_s32Ptr);
        m = SetIntrMask(0);
        g_GpuQueueReadIndex_vs32 = 0;
        g_GpuResetSavedInterruptMask = m;
        g_GpuQueueWriteIndex_vs32 = g_GpuQueueReadIndex_vs32;
        *g_GpuDmaChcrRegister = 0x401;
        *g_DmaControlRegister |= 0x800;
        *g_GpuGp1Register = 0x02000000;
        *g_GpuGp1Register = 0x01000000;
        SetIntrMask(g_GpuResetSavedInterruptMask);
        return -1;
    }
    return 0;
}
