// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct { u8 version; u8 x1; u8 level; u8 reverse; } GEnvT;
extern GEnvT g_GpuType;
extern s32 (*g_GpuDebugPrinter)(const char *, ...);
extern char D_8001BE6C[];

s32 SetGraphDebug(s32 level) {
    s32 prev = g_GpuType.level;
    g_GpuType.level = level;
    if (g_GpuType.level) g_GpuDebugPrinter(D_8001BE6C, g_GpuType.level, g_GpuType.version, g_GpuType.reverse);
    return prev;
}
