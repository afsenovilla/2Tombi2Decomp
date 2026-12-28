// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: adapted from psx_tomba (MIT) src/psyq/libgpu/sys.c, function _dws.
#include "common.h"
typedef struct { s16 x, y, w, h; } RECT;
extern s16 D_80025518;
extern s16 D_8002551A;
extern volatile u32 *D_80025618;
extern volatile u32 *D_8002561C;
extern volatile u32 *D_80025620;
extern volatile u32 *D_80025624;
extern volatile u32 *D_80025628;
void func_8001577C(void);
s32 func_800157B0(void);
#define CLAMP(a, b, c) (a >= b ? (a > c ? c : a) : b)

s32 func_80014A10(RECT *rect, u32 *p) {
    s32 size;
    s32 i;
    s32 n;
    s32 flag;
    func_8001577C();
    do {
        flag = 0;
        rect->w = CLAMP(rect->w, 0, D_80025518);
        rect->h = CLAMP(rect->h, 0, D_8002551A);
        size = (rect->w * rect->h + 1) / 2;
    } while (0);
    if (size <= 0) {
        return -1;
    }
    i = size % 16;
    n = size / 16;
    if (!(*D_8002561C & 0x04000000)) {
        while (1) {
            if (func_800157B0()) {
                return -1;
            } else if (*D_8002561C & 0x04000000) {
                break;
            }
        }
    }
    *D_8002561C = 0x04000000;
    *D_80025618 = 0x01000000;
    *D_80025618 = flag ? 0xB0000000 : 0xA0000000;
    *D_80025618 = *(u32 *)&rect->x;
    *D_80025618 = *(u32 *)&rect->w;
    for (i = i - 1; i != -1; i--) {
        *D_80025618 = *p++;
    }
    if (n != 0) {
        *D_8002561C = 0x04000002;
        *D_80025620 = (u32)p;
        *D_80025624 = (n << 16) | 0x10;
        *D_80025628 = 0x01000201;
    }
    return 0;
}
