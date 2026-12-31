// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: adapted from psx_tomba (MIT) src/psyq/libgpu/sys.c, function _drs.
#include "common.h"
typedef struct { s16 x, y, w, h; } RECT;
extern s16 g_GpuVramWidth;
extern s16 g_GpuVramHeight;
extern volatile u32 *g_GpuGp0Register;
extern volatile u32 *g_GpuGp1Register_vu32Ptr;
extern volatile u32 *g_GpuDmaMadrRegister;
extern volatile u32 *g_GpuDmaBcrRegister;
extern volatile u32 *g_GpuDmaChcrRegister_vu32Ptr;
void set_alarm(void);
s32 f_CheckGpuTimeout(void);
#define CLAMP(a, b, c) (a >= b ? (a > c ? c : a) : b)

s32 f_TransferImageFromVram(RECT *rect, u32 *p) {
    s32 size;
    s32 i;
    s32 n;
    do {
        set_alarm();
        rect->w = CLAMP(rect->w, 0, g_GpuVramWidth);
        rect->h = CLAMP(rect->h, 0, g_GpuVramHeight);
        size = (rect->w * rect->h + 1) / 2;
    } while (0);
    if (size <= 0) {
        return -1;
    }
    i = size % 16;
    n = size / 16;
    if (!(*g_GpuGp1Register_vu32Ptr & 0x04000000)) {
        while (1) {
            if (f_CheckGpuTimeout()) {
                return -1;
            } else if (*g_GpuGp1Register_vu32Ptr & 0x04000000) {
                break;
            }
        }
    }
    *g_GpuGp1Register_vu32Ptr = 0x04000000;
    *g_GpuGp0Register = 0x01000000;
    *g_GpuGp0Register = 0xC0000000;
    *g_GpuGp0Register = *(u32 *)&rect->x;
    *g_GpuGp0Register = *(u32 *)&rect->w;
    if (!(*g_GpuGp1Register_vu32Ptr & 0x08000000)) {
        while (1) {
            if (f_CheckGpuTimeout()) {
                return -1;
            } else if (*g_GpuGp1Register_vu32Ptr & 0x08000000) {
                break;
            }
        }
    }
    for (i = i - 1; i != -1; i--) {
        *p++ = *g_GpuGp0Register;
    }
    if (n != 0) {
        *g_GpuGp1Register_vu32Ptr = 0x04000003;
        *g_GpuDmaMadrRegister = (u32)p;
        *g_GpuDmaBcrRegister = (n << 16) | 0x10;
        *g_GpuDmaChcrRegister_vu32Ptr = 0x01000200;
    }
    return 0;
}
