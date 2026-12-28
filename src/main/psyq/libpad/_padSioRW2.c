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
extern SioRegs *D_800ABE9C;
typedef struct {
    volatile s32 stat;
} IntRegs;
extern IntRegs *D_800ABE98;
extern s32 D_801026E0;
extern s32 D_801026E4;
extern s32 D_800ABE7C;
s32 chkRC2wait();
void setRC2wait();

s32 _padSioRW2(u8 *p, s32 d) {
    s32 r;
    s32 baud;
    u32 cur;
    s32 shift = 4;

    do {
        baud = 0x88;
    } while (0);
    if ((**(u8 **)(p + 0x3C) >> shift) == 8 && p[0x44] >= 9) {
        baud = 0x22;
    }
    while (!(D_800ABE9C->stat & 2)) {
    }
    setRC2wait(0x190);
    r = D_800ABE9C->data;
    if (p[0x44] != 0 || (r >> 4) != 8) {
        D_800ABE9C->baud = baud;
    } else {
        D_800ABE9C->baud = 0x22;
    }
    while (!(D_800ABE98->stat & 0x80)) {
        cur = *(volatile u16 *)0x1F801120 & 0xFFFF;
        if (cur < D_801026E0) {
            if (*(volatile u16 *)0x1F801128 != 0) {
                cur += *(volatile u16 *)0x1F801128;
            } else {
                cur += 0x10000;
            }
        }
        if (*(volatile u16 *)0x1F801124 & 0x200) {
            if (!(cur - D_801026E0 < D_801026E4)) {
                return -2;
            }
        } else {
            if (!((cur - D_801026E0) >> 3 < D_801026E4)) {
                return -2;
            }
        }
    }
    if (p[0xE8] != 8 && D_800ABE7C == 2) {
        setRC2wait(0x3C);
        while (chkRC2wait() == 0) {
        }
    }
    D_800ABE9C->data = d;
    if (D_800ABE7C == 3 && r == 0x80) {
        D_800ABE98->stat = ~0x80;
        D_800ABE9C->ctrl |= 0x10;
    }
    { s32 i = p[0x44];
    p[0x45]++;
    if (i != 0xFF) {
        (*(u8 **)(p + 0x3C))[p[0x44]] = r;
    }
    }
    p[0x44]++;
    return r;
}
