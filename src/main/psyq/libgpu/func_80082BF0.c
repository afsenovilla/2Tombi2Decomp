// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern volatile u32 *g_GpuGp1Register;
extern u8 g_GpuCachedControlParameters[];

void func_80082BF0(u32 x) { *g_GpuGp1Register = x; g_GpuCachedControlParameters[x >> 24] = x; }
