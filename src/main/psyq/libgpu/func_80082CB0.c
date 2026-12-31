// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// ASPSX 2.79
#include "common.h"
extern s32 *g_GpuGp0Register_vu32Ptr;
extern s32 *g_GpuGp1Register;

s32 func_80082CB0(s32 arg0) {
    *g_GpuGp1Register = arg0 | 0x10000000;
    return *g_GpuGp0Register_vu32Ptr & 0xFFFFFF;
}
