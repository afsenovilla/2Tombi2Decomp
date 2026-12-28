// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0; u32 *u4; s32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_800AC2E4;
extern s32 CD_read_dma_mode;
s32 func_8008C5D8(s32);

int CdRead(int sectors, u32 *buf, int mode) {
    s32 t;
    s32 m;

    if (D_800AC2E4.done) {
        t = VSync(-1);
        if (D_800AC2E4.done) {
            do {
                if ((u32)(VSync(-1) - t) > 120) {
                    goto timeout;
                }
            } while (D_800AC2E4.done);
        }
    }
go:
    {
        volatile CdRd *p = &D_800AC2E4;
        p->uc = mode;
        switch (p->uc & 0x30) {
        timeout:
            CdSyncCallback(D_800AC2E4.cbsync);
            {
                volatile CdRd *p = &D_800AC2E4;
                p->done = 0;
            }
            __asm__ volatile(".set noreorder\n.set reorder");
            goto go;
        case 0:
            p->size = 0x200;
            break;
        case 0x20:
            p->size = 0x249;
            break;
        default:
            {
                volatile CdRd *q = &D_800AC2E4;
                q->size = 0x246;
            }
            break;
        }
    }
    {
        volatile CdRd *r = &D_800AC2E4;
        r->uc |= 0x20;
        r->u4 = buf;
        r->u0 = sectors;
        r->cbsync = CdSyncCallback(0);
        r->cbready = CdReadyCallback(0);
        if (CD_read_dma_mode & 1) {
            r->cbdata = CdDataCallback(0);
        }
        r->u1c = VSync(-1);
        __asm__ volatile(".set noreorder\n.set reorder");
    }
    if (CdStatus() & 0xE0) {
        CdControlB(9, 0, 0);
    }
    {
        s32 ret = func_8008C5D8(0) > 0;
        __asm__ volatile("" : "=r"(ret) : "0"(ret));
        return ret;
    }
}
