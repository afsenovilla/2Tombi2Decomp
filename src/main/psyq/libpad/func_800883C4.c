// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern u8 *D_80102460;

s32 func_800883C4(u8 *p) {
    u8 *q;
    u8 *e;
    u8 *e3;
    u8 **pp;
    u8 *src;
    u8 *d;
    u8 *w;
    s32 n;
    u16 v;
    s32 t;

    switch (p[0x46]) {
    case 2:
        if ((*(u8 **)(p + 0x3C))[2] != 0) {
            goto ret0;
        }
        if ((*(u8 **)(p + 0x3C))[3] != 0) {
            goto ret0;
        }
        (*(u16 **)p)[p[0x47]] = (*(u8 **)(p + 0x3C))[5] + ((*(u8 **)(p + 0x3C))[4] << 8);
        v = (*(u16 **)p)[p[0x47]];
        if (*(u16 *)(p + 0xEE) != v) {
            *(u16 *)(p + 0xEE) = v;
        ret0:
            return 0;
        }
        *(u16 *)(p + 0xEE) = 0;
        p[0xEB] = 0;
        if (++p[0x47] < p[0xE3]) {
            goto ret0;
        }
        p[0x47] = 0;
        break;
    case 3:
        q = *(u8 **)(p + 0x3C);
        if (q[2] != 0) {
            goto ret0;
        }
        if (q[3] != 0) {
            goto ret0;
        }
        e3 = *(u8 **)(p + 4) + p[0x47] * 5;
        if (e3[0] == q[4] && e3[1] == (q[5] & 0x7F) && e3[2] == q[6] && e3[3] == q[7]) {
            __asm__("" : : : "memory");
            t = q[5];
            if (e3[4] == (t >> 7)) {
                *(u16 *)(p + 0xEE) = 0;
                goto same;
            }
        }
        *(u16 *)(p + 0xEE) = 0xFFFF;
    same:
        e3[0] = (*(u8 **)(p + 0x3C))[4];
        e3[1] = (*(u8 **)(p + 0x3C))[5] & 0x7F;
        e3[2] = (*(u8 **)(p + 0x3C))[6];
        e3[3] = (*(u8 **)(p + 0x3C))[7];
        t = (*(u8 **)(p + 0x3C))[5];
        e3[4] = t >> 7;
        if (*(u16 *)(p + 0xEE) != 0) {
            goto ret0;
        }
        p[0xEB] = 0;
        if (++p[0x47] < p[0xE9]) {
            goto ret0;
        }
        p[0x47] = 0;
        p[0x48] = 0;
        break;
    case 4:
        q = *(u8 **)(p + 0x3C);
        if (q[2] != 0) {
            p[0x48] = 0;
            goto ret0;
        }
        e = *(u8 **)(p + 8) + p[0x47] * 8;
        if (p[0x48] == 0) {
            e[0] = p[0x48] = q[4];
            n = 3;
            src = *(u8 **)(p + 0x3C) + 5;
            if (p[0x47] == 0) {
                d = *(u8 **)(p + 8) + p[0xEA] * 8;
            } else {
                d = *(u8 **)(e - 4) + ((e[-8] + 3) & 0x1FC);
            }
            *(u8 **)(e + 4) = d;
            D_80102460 = d;
        } else {
            n = 5;
            src = q + 3;
        }
        while (--n != -1) {
            if (p[0x48] == 0) {
                goto done;
            }
            if (!(D_80102460 < p + 0xE3)) {
                p[0x47] = 0;
                p[0x48] = 0;
                return 0;
            }
            if (*D_80102460 != *src) {
                *(u16 *)(p + 0xEE) = 0xFFFF;
            }
            pp = &D_80102460;
            w = *pp;
            *w++ = *src++;
            *pp = w;
            p[0x48]--;
        }
        if (p[0x48] != 0) {
            goto ret0;
        }
    done:
        if (*(u16 *)(p + 0xEE) != 0) {
            *(u16 *)(p + 0xEE) = 0;
            p[0x48] = 0;
            return 0;
        }
        if (!(++p[0x47] < p[0xEA])) {
            p[0x49] = 6;
            p[0x46] = 0xFE;
            p[0xEB] = 0;
            return 0;
        }
        p[0x48] = 0;
        p[0xEB] = 0;
        return 0;
    }
    return 1;
}
