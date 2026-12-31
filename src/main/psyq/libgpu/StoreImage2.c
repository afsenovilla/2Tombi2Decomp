// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct { s16 x, y, w, h; } RECT_;
typedef struct { void *f[16]; } GPUF;
extern GPUF *g_ActiveGpuEnvironment;
extern volatile s32 *g_GpuGp1Register;
extern volatile s32 *g_GpuDmaChcrRegister;
extern s32 g_GpuTimeoutDeadline;
extern s32 g_GpuTimeoutSpinCount;
s32 VSync(s32);
void checkRECT(char *, RECT_ *);
s32 f_CheckGpuTimeout(void);
void DMACallback(s32, void *);
void _GPU_ResetCallback(void);
extern char D_8001BF38[];

s32 StoreImage2(RECT_ *rect, u32 *p) {
    checkRECT(D_8001BF38, rect);
    g_GpuTimeoutDeadline = VSync(-1) + 240;
    g_GpuTimeoutSpinCount = 0;
    while ((*g_GpuDmaChcrRegister & 0x01000000) || !(*g_GpuGp1Register & 0x04000000)) {
        if (f_CheckGpuTimeout()) return -1;
    }
    DMACallback(2, _GPU_ResetCallback);
    ((s32 (*)(RECT_ *, u32 *))g_ActiveGpuEnvironment->f[7])(rect, p);
    return 0;
}
