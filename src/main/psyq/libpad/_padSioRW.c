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
s32 chkRC2wait();

s32 _padSioRW(u8 *p, s32 d) {
    s32 baud;
    s32 r;
    s32 shift = 4;

    if (d < 0) {
        r = D_800ABE9C->data;
        p[0x44] = 0xFF;
        p[0x45] = 1;
        **(u8 **)(p + 0x40) = ~d;
        while (!(D_800ABE9C->stat & 1)) {
        }
        while (chkRC2wait() == 0) {
        }
        D_800ABE9C->data = ~d;
        goto end;
    }
    baud = 0x88;
    if ((**(u8 **)(p + 0x3C) >> shift) == 8 && p[0x44] >= 9) {
        baud = 0x22;
    }
    D_801026E4 = 0x1AE;
    D_801026E0 = *(volatile u16 *)0x1F801120;
    while (!(D_800ABE9C->stat & 2)) {
    }
    r = D_800ABE9C->data;
    D_800ABE9C->baud = baud;
    while (!(D_800ABE98->stat & 0x80)) {
        if (chkRC2wait()) {
            return -20;
        }
    }
    D_800ABE9C->data = d;
    if (baud == 0x22) {
        D_800ABE98->stat = ~0x80;
        D_800ABE9C->ctrl |= 0x10;
    }
    p[0x45]++;
    (*(u8 **)(p + 0x3C))[p[0x44]] = r;
    p[0x44]++;
end:
    return r;
}
