// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/cdread.c, cd_read_retry (4.4: the mode address held in s1, bound).
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0; u32 *u4; s32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_800AC2E4;
extern s32 CD_read_dma_mode;
extern char D_8001C588[];
extern char D_8001C5A0[];
void func_8008C294();
void func_8008C508();

s32 func_8008C5D8(s32 mode) {
    u8 param;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (CD_read_dma_mode & 1) {
        CdDataCallback(0);
    }
    if (CdStatus() & 0x10) {
        if ((VSync(-1) & 0x3F) == 0) {
            puts(D_8001C588);
        }
        CdControlF(1, 0);
        {
            volatile CdRd *p = &D_800AC2E4;
            p->u1c = VSync(-1);
            p->nsec = -1;
            return p->nsec;
        }
    }
    if (mode) {
        puts(D_8001C5A0);
        CdControl(9, 0, 0);
        if (CdControl(2, CdLastPos(), 0) == 0) {
            goto fail;
        }
    }
    CdFlush();
    {
    register volatile s32 *mp __asm__("$17");
    mp = &D_800AC2E4.uc;
    param = *mp;
    if (param != CdMode() || mode) {
        if (CdControl(0xE, &param, 0) == 0) {
        fail:
            {
                volatile CdRd *p = &D_800AC2E4;
                p->nsec = -1;
                return p->nsec;
            }
        }
    }
    }
    {
    volatile CdRd *p = &D_800AC2E4;
    p->cnt = CdPosToInt(CdLastPos());
    CdReadyCallback(func_8008C294);
    if (CD_read_dma_mode & 1) {
        CdDataCallback(func_8008C508);
    }
    p->addr = p->u4;
    CdControlF(6, 0);
    p->nsec = p->u0;
    p->u18 = VSync(-1);
    return p->nsec;
    }
}
