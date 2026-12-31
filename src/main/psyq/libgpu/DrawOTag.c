// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#define DrawOTag DrawOTag_hdr
#include "psyq_all.h"
#undef DrawOTag
extern M2C_UNK D_8001BF80;
extern void *g_ActiveGpuEnvironment;
extern M2C_UNK (*g_GpuDebugPrinter)(M2C_UNK *, u32 *);
extern u8 g_GraphDebugLevel;

void DrawOTag(u32 *p) {
    if ((u8) g_GraphDebugLevel >= 2U) {
        g_GpuDebugPrinter(&D_8001BF80, p);
    }
    M2C_FIELD(g_ActiveGpuEnvironment, M2C_UNK (**)(s32, u32 *, M2C_UNK, M2C_UNK), 8)(M2C_FIELD(g_ActiveGpuEnvironment, s32 *, 0x18), p, 0, 0);
}
