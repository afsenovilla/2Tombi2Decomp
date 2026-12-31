// CC gcc-2.8.1-psx
// FLAGS -O2 -G0
// ASPSX 2.79
#define DrawSync DrawSync_hdr
#include "psyq_all.h"
#undef DrawSync
extern M2C_UNK D_8001BEDC;
extern void *g_ActiveGpuEnvironment;
extern M2C_UNK (*g_GpuDebugPrinter)(M2C_UNK *, s32);
extern u8 g_GraphDebugLevel;

s32 DrawSync(s32 mode) {
    if ((u8) g_GraphDebugLevel >= 2U) {
        g_GpuDebugPrinter(&D_8001BEDC, mode);
    }
    return M2C_FIELD(g_ActiveGpuEnvironment, s32 (**)(s32), 0x3C)(mode);
}
