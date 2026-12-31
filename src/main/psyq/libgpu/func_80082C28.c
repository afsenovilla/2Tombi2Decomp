// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses -fno-delayed-branch
// AS gnu
#include "common.h"
extern volatile s32 *g_GpuGp1Register;
extern volatile s32 *g_GpuGp0Register_vu32Ptr;

s32 func_80082C28(s32 *p, s32 n) {
    s32 i;
    *g_GpuGp1Register = 0x04000000;
    for (i = n - 1; i != -1; i--) *g_GpuGp0Register_vu32Ptr = *p++;
    return 0;
}
