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
extern s32 D_800ABE78;
extern s32 D_800ABE90[];
extern void (*D_800ABE58)();
extern void (*D_800ABE5C)();
s32 chkRC2wait();
void setRC2wait();
s32 _padClrIntSio0();
void _padWaitRXready();

s32 _padInitSioMode(u8 *p) {
    s32 n;
    s32 *q;

    D_800ABE9C->ctrl = 0x40;
    D_800ABE9C->ctrl = 0;
    D_800ABE9C->mode = 0xD;
    D_800ABE9C->baud = 0x88;
    if (p[0xE8] == 8) {
        setRC2wait(0x50);
    } else {
        setRC2wait(0x91);
    }
    D_800ABE9C->ctrl = D_800ABE78 != 0 ? 0x3003 : 0x1003;
    q = &D_800ABE90[D_800ABE78];
    n = *q;
    if (n >= 0) {
        if (n > 0) {
            do {
                D_800ABE90[D_800ABE78]--;
                D_800ABE58(*(s32 *)(p + 0xC) + D_800ABE90[D_800ABE78] * 0xF0);
            } while (D_800ABE90[D_800ABE78] > 0);
        }
        q = &D_800ABE90[D_800ABE78];
        if (*q == 0) {
            D_800ABE90[D_800ABE78] = -1;
            D_800ABE58(p);
            D_800ABE5C(p);
        }
    }
    if (D_800ABE9C->stat & 0x200) {
        D_800ABE9C->ctrl |= 0x10;
        if (D_800ABE9C->stat & 0x200) {
            while (chkRC2wait() == 0) {
            }
            D_800ABE9C->data = 1;
            setRC2wait(0x7D0);
            if (_padClrIntSio0() == 0) {
                return 0;
            }
            _padWaitRXready();
            D_800ABE9C->data;
            setRC2wait(0x1AE);
            while (!(D_800ABE98->stat & 0x80)) {
                if (chkRC2wait() != 0) {
                    return 0;
                }
            }
            D_800ABE9C->data = 0x42;
            setRC2wait(0x3C);
            if (_padClrIntSio0() == 0) {
                return 0;
            }
            _padWaitRXready();
            D_800ABE9C->data;
            setRC2wait(0x1AE);
            while (!(D_800ABE98->stat & 0x80)) {
                if (chkRC2wait() != 0) {
                    return 0;
                }
            }
            D_800ABE9C->data = 1;
            setRC2wait(0x3C);
            if (_padClrIntSio0() == 0) {
                return 0;
            }
            _padWaitRXready();
            D_800ABE9C->data;
            return 0;
        }
        D_800ABE98->stat = ~0x80;
    }
    if (p[0x50] != 0) { s32 t; { register s32 z __asm__("$2"); __asm__("" : "=r"(z)); t = p[0x37]; __asm__("" : : "r"(z)); }
      if (t != 0) return 0; }
    return 1;
}
