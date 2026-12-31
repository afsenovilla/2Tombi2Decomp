// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern volatile u32 *g_GpuGp0Register_vu32Ptr;
extern volatile u32 *g_GpuGp1Register;

s32 f_ProbeGpuRevision(s32 mode) {
    *g_GpuGp1Register = 0x10000007;
    if ((*g_GpuGp0Register_vu32Ptr & 0xFFFFFF) != 2) {
        *g_GpuGp0Register_vu32Ptr = 0xE1001000 | (*g_GpuGp1Register & 0x3FFF);
        *g_GpuGp0Register_vu32Ptr;
        return 0;
    }
    if (!(mode & 8)) return 1;
    *g_GpuGp1Register = 0x09000001;
    return 2;
}
