// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// ASPSX 2.79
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
extern char D_8001BF44[];
extern u32 move_image[];

s32 MoveImage2(RECT_ *rect, s32 x, s32 y) {
    checkRECT(D_8001BF44, rect);
    g_GpuTimeoutDeadline = VSync(-1) + 240;
    g_GpuTimeoutSpinCount = 0;
    while ((*g_GpuDmaChcrRegister & 0x01000000) || !(*g_GpuGp1Register & 0x04000000)) {
        if (f_CheckGpuTimeout()) return -1;
    }
    DMACallback(2, _GPU_ResetCallback);
    if (rect->w == 0 || rect->h == 0) return -1;
    move_image[2] = *(u32 *)&rect->x;
    move_image[3] = (y << 16) | (x & 0xFFFF);
    move_image[4] = *(u32 *)&rect->w;
    ((void (*)(u32 *))g_ActiveGpuEnvironment->f[6])(move_image);
    return 0;
}
