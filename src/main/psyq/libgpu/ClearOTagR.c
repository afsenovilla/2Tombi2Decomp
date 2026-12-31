// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// ASPSX 2.79
#include "common.h"
typedef struct { u8 pad[0x2C]; void (*otc)(u32 *, s32); } GpuCb;
extern GpuCb *g_ActiveGpuEnvironment;
extern s32 (*g_GpuDebugPrinter)();
extern u8 g_GraphDebugLevel;
extern u32 D_800A5A60;
extern u32 D_800A5A4C;
extern char D_8001BF68[];

u32 *ClearOTagR(u32 *ot, s32 n) {
    u32 *t;
    if (g_GraphDebugLevel >= 2) g_GpuDebugPrinter(D_8001BF68, ot, n);
    g_ActiveGpuEnvironment->otc(ot, n);
    t = &D_800A5A60;
    *t = ((u32)&D_800A5A4C & 0xFFFFFF) | 0x04000000;
    *ot = (u32)t & 0xFFFFFF;
    return ot;
}
