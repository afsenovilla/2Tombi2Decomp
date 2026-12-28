// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct {
    volatile u8 data;
    u8 pad[3];
    volatile u16 stat;
    u16 pad2;
    volatile u16 mode;
    volatile u16 ctrl;
    volatile u16 misc;
    volatile u16 baud;
} SioRegs;
extern SioRegs *D_800ABEB4;
extern s32 D_800ABEBC;
extern s32 D_800ABEB0;
extern s32 D_800ABE78;
extern s32 D_800ABE90[];
extern u8 *D_800ABE6C;
extern s32 (*D_800ABE44)();
extern s32 (*D_800ABE40)();
extern void (*D_800ABE58)();
extern void (*D_800ABE5C)();
extern void (*D_800ABE38)();
s32 _padSioRW2();
s32 _padSioRW();
void setRC2wait();
s32 _padClrIntSio0();
void _padWaitRXready();

s32 func_800876A0(u8 *p) {
    s32 i;
    s32 r;
    s32 e;
    u8 *t;
    s32 idx;

    if (D_800ABEBC) {
        D_800ABE44();
    }
    e = D_800ABEBC;
    __asm__("" : : "r"(p));
    if (e != 0) {
        for (i = -1; i < 4; i++) {
            if (--D_800ABEB0 <= 0) {
                break;
            }
            if (i >= 0) {
                D_800ABE44(*(s32 *)(p + 0xC) + i * 0xF0);
            }
            r = _padSioRW2(p, D_800ABE40(p, 1) & 0xFF);
            if (r < 0) {
                return r;
            }
            setRC2wait(0x3C);
            if (_padClrIntSio0() == 0) {
                return -3;
            }
        }
    }
    t = 0;
    idx = D_800ABE78 == 0;
    while (D_800ABEB0 >= 2) {
        if (D_800ABE90[idx] < 0) {
            break;
        }
        if (D_800ABE90[idx] > 0) {
#ifdef MIPSEL
            /* Sony's delay-slot pass followed both arms of a conditional branch (as gcc 2.8's does): a0 is dead
               at the switch. gcc 2.7.2 scans linearly and keeps a0 live after this call; reading $4 here ends it. */
            register s32 z __asm__("$4");
#endif
            t = (u8 *)(*(s32 *)(D_800ABE6C + idx * 0xF0 + 0xC) + D_800ABE90[idx] * 0xF0 - 0xF0);
            D_800ABE58(t);
#ifdef MIPSEL
            __asm__("" : : "r"(z));
#endif
        }
        switch (D_800ABE90[idx]) {
        case 4:
            D_800ABE90[idx] = 3;
            break;
        case 3:
            D_800ABE58(t - 0xF0);
            D_800ABE90[idx] = 1;
            break;
        case 0:
        case 1:
            t = D_800ABE6C + idx * 0xF0;
            D_800ABE58(t);
            D_800ABE5C(t);
            D_800ABE90[idx] = -1;
            break;
        }
        r = _padSioRW(p, D_800ABE40(p, e) & 0xFF);
        if (r < 0) {
            return r;
        }
        setRC2wait(0x3C);
        if (_padClrIntSio0() == 0) {
            return -3;
        }
        D_800ABEB0--;
    }
    while (--D_800ABEB0 > 0) {
        r = _padSioRW(p, D_800ABE40(p, e) & 0xFF);
        if (r < 0) {
        ret:
            return r;
        }
        if (D_800ABEB4->baud != 0x22) {
            setRC2wait(0x3C);
            if (_padClrIntSio0() == 0) {
                r = -3;
                goto ret;
            }
        }
    }
    _padWaitRXready();
    (*(u8 **)(p + 0x3C))[p[0x44]++] = D_800ABEB4->data;
    D_800ABE38(0);
    return 0;
}
