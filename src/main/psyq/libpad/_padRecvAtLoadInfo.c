// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern void (*D_800ABE3C)();
s32 _padGetActSize();
void _padLoadActInfo();

s32 _padRecvAtLoadInfo(u8 *p) {
    s32 v;
    u32 chunk;
    u32 next;

    switch (p[0x46]) {
    case 2:
        if ((*(u8 **)(p + 0x3C))[7] != 0) {
            return 0;
        }
        if (p[0xE3] == (*(u8 **)(p + 0x3C))[3] && p[0xE4] == (*(u8 **)(p + 0x3C))[4] && p[0xE9] == (*(u8 **)(p + 0x3C))[5] && p[0xEA] == (*(u8 **)(p + 0x3C))[6]) {
            *(u16 *)(p + 0xEE) = 0;
        } else {
            *(u16 *)(p + 0xEE) = 0xFFFF;
        }
        p[0xE3] = (*(u8 **)(p + 0x3C))[3];
        p[0xE4] = (*(u8 **)(p + 0x3C))[4];
        *(u16 *)(p + 0xE6) = 0;
        p[0xE9] = (*(u8 **)(p + 0x3C))[5];
        p[0xEA] = (*(u8 **)(p + 0x3C))[6];
        *(u16 *)(p + 0xEC) = 0;
        if (*(u16 *)(p + 0xEE) != 0) {
            goto ret0;
        }
        p[0xEB] = 0;
        break;
    case 3:
        if ((*(u8 **)(p + 0x3C))[2] != 0) {
            return 0;
        }
        if ((*(u8 **)(p + 0x3C))[3] != 0) {
            return 0;
        }
        v = (*(u8 **)(p + 0x3C))[5] + ((*(u8 **)(p + 0x3C))[4] << 8);
        *(u16 *)(p + 0xE6) = v;
        if (*(u16 *)(p + 0xEE) != (u16)v) {
            *(u16 *)(p + 0xEE) = v;
        ret0:
            return 0;
        }
        *(u16 *)(p + 0xEE) = 0xFFFF;
        p[0xEB] = 0;
        p[0x47] = 0;
        break;
    case 4:
        if ((*(u8 **)(p + 0x3C))[2] != 0) {
            goto ret0;
        }
        if ((*(u8 **)(p + 0x3C))[3] != 0) {
            goto ret0;
        }
        chunk = *(u16 *)(p + 0xEC) + 8;
        chunk += ((*(u8 **)(p + 0x3C))[4] + 3) & 0x1FC;
        *(u16 *)(p + 0xEC) = chunk;
        if (++p[0x47] < p[0xEA]) {
            goto ret0;
        }
        if (_padGetActSize(p) > 0x80) {
            D_800ABE3C(p);
            p[0x46] = 0xFE;
            p[0x49] = 2;
            goto ret0;
        }
        if (*(u16 *)(p + 0xEE) != *(u16 *)(p + 0xEC)) {
            *(u16 *)(p + 0xEE) = *(u16 *)(p + 0xEC);
            p[0x47] = 0;
            *(u16 *)(p + 0xEC) = 0;
            return 0;
        }
        *(u16 *)(p + 0xEE) = 0;
        p[0xEB] = 0;
        p[0x46] = 0xFF;
        _padLoadActInfo(p, p + 0x63);
        p[0x46] = 2;
        goto ret0;
    }
    return 1;
}
