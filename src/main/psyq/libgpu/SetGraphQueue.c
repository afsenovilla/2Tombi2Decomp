// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct { u8 version; u8 queue; u8 level; u8 reverse; s16 w; s16 h; } GEnvT;
typedef struct { void *f[16]; } GPUF;
extern GEnvT g_GpuType;
extern GPUF *g_ActiveGpuEnvironment;
extern s32 (*g_GpuDebugPrinter)();
extern char D_8001BE98[];
void DMACallback(s32, void *);

int SetGraphQueue(int mode) {
    u8 *q = &g_GpuType.queue;
    int prev = *q;

    if (q[1] >= 2) {
        do { /* a debug-print macro: raises mode above q for s0 */
            g_GpuDebugPrinter(D_8001BE98, mode);
        } while (0);
    }
    if (mode != *q) {
        ((void (*)(s32))g_ActiveGpuEnvironment->f[13])(1);
        *q = mode;
        DMACallback(2, 0);
    }
    return prev;
}
