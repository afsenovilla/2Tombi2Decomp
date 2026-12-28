// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern void (*D_800ABE3C)();
s32 _padRecvAtLoadInfo();

void func_800892A4(u8 *p) {
    u32 c;
    s32 old;
    s32 i;
    u8 m;

    c = **(u8 **)(p + 0x3C);
    if ((c & 0xF0) == 0) {
        (*(u8 **)(p + 0x30))[0] = 0xFF;
        (*(u8 **)(p + 0x30))[1] = 0;
        p[0xE8] = 0;
        p[0x35] = 0;
        D_800ABE3C(p);
        return;
    }
    c >>= 4;
    old = p[0xE8];
    p[0xE8] = c;
    if (c == 0xF) {
        p[0xE8] = old;
    } else {
        (*(u8 **)(p + 0x30))[0] = 0;
        (*(u8 **)(p + 0x30))[1] = (*(u8 **)(p + 0x3C))[0];
        p[0x35] = p[0x44];
        for (i = 2; i < p[0x44]; i++) {
            (*(u8 **)(p + 0x30))[i] = (*(u8 **)(p + 0x3C))[i];
        }
    }
    if (((*(u8 **)(p + 0x3C))[1] == 0 && (p[0x46] != 1 || *(void **)(p + 0x14) != 0) && p[0x50] == 0)
        || p[0xE8] != old) {
        D_800ABE3C(p);
    }
    m = p[0x46];
    p[0x4A] = 0;
    if (m == 0xFF) {
        return;
    }
    if (m != 0 && p[0x37] == 0) {
        return;
    }
    if ((u8)(m - 2) < 0xFC && **(u8 **)(p + 0x3C) != 0xF3) {
        D_800ABE3C(p);
        return;
    }
    switch (p[0x46]) {
    case 0:
        p[0x49] = 1;
        p[0x46]++;
        break;
    case 1:
        p[0x47] = 0;
        p[0x46]++;
        break;
    case 0xFE:
        p[0x46] = 0xFF;
        break;
    default:
        if (*(s32 (**)())(p + 0x18) != 0) {
            p[0x46] += (*(s32 (**)())(p + 0x18))(p);
        } else {
            p[0x46] += _padRecvAtLoadInfo(p);
        }
        break;
    }
}
