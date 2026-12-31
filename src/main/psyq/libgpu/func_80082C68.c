#include "common.h"

extern s32 *g_GpuGp1Register;
extern s32 *g_GpuDmaMadrRegister_s32Ptr;
extern s32 *g_GpuDmaBcrRegister_s32Ptr;
extern s32 *g_GpuDmaChcrRegister;
void func_80082C68(s32 arg0) {
    *g_GpuGp1Register = 0x04000002;
    *g_GpuDmaMadrRegister_s32Ptr = arg0;
    *g_GpuDmaBcrRegister_s32Ptr = 0;
    *g_GpuDmaChcrRegister = 0x01000401;
}
