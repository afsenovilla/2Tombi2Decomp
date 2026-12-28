// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/cdread.c, cd_read_retry (4.4: the mode address held in s1, bound).
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0; u32 *u4; s32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_80026BF8;
extern s32 D_8002683C;
extern char D_800109EC[];
extern char D_80010A04[];
void func_8001B720();
void func_8001B994();

s32 func_8001BA64(s32 mode) {
    u8 param;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (D_8002683C & 1) {
        CdDataCallback(0);
    }
    if (CdStatus() & 0x10) {
        if ((VSync(-1) & 0x3F) == 0) {
            puts(D_800109EC);
        }
        CdControlF(1, 0);
        {
            volatile CdRd *p = &D_80026BF8;
            p->u1c = VSync(-1);
            p->nsec = -1;
            return p->nsec;
        }
    }
    if (mode) {
        puts(D_80010A04);
        CdControl(9, 0, 0);
        if (CdControl(2, CdLastPos(), 0) == 0) {
            goto fail;
        }
    }
    CdFlush();
    {
    register volatile s32 *mp __asm__("$17");
    mp = &D_80026BF8.uc;
    param = *mp;
    if (param != CdMode() || mode) {
        if (CdControl(0xE, &param, 0) == 0) {
        fail:
            {
                volatile CdRd *p = &D_80026BF8;
                p->nsec = -1;
                return p->nsec;
            }
        }
    }
    }
    {
    volatile CdRd *p = &D_80026BF8;
    p->cnt = CdPosToInt(CdLastPos());
    CdReadyCallback(func_8001B720);
    if (D_8002683C & 1) {
        CdDataCallback(func_8001B994);
    }
    p->addr = p->u4;
    CdControlF(6, 0);
    p->nsec = p->u0;
    p->u18 = VSync(-1);
    return p->nsec;
    }
}
