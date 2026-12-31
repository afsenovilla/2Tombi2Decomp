// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct { void *f[16]; } GPUF;
extern GPUF *g_ActiveGpuEnvironment;
extern volatile s32 *g_GpuGp1Register;
extern volatile s32 *g_GpuDmaChcrRegister;
extern s32 g_GpuTimeoutDeadline;
extern s32 g_GpuTimeoutSpinCount;
extern char D_8001BF80[];
extern s32 (*g_GpuDebugPrinter)();
extern u8 g_GraphDebugLevel;
s32 VSync(s32);
s32 f_CheckGpuTimeout(void);
void _GPU_ResetCallback(void);

s32 DrawOTag2(u32 *p) {
    if (g_GraphDebugLevel >= 2) g_GpuDebugPrinter(D_8001BF80, p);
    g_GpuTimeoutDeadline = VSync(-1) + 240;
    g_GpuTimeoutSpinCount = 0;
    while ((*g_GpuDmaChcrRegister & 0x01000000) || !(*g_GpuGp1Register & 0x04000000)) {
        if (f_CheckGpuTimeout()) return -1;
    }
    DMACallback(2, _GPU_ResetCallback);
    ((s32 (*)(u32 *))g_ActiveGpuEnvironment->f[6])(p);
    return 0;
}
