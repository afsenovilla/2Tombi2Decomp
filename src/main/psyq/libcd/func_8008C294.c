// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/cdread.c, cb_read (4.4: the sync callback is restored by func_8008C260).
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0; u32 *u4; u32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_800AC2E4;
extern s32 CD_read_dma_mode;
extern CdlCB D_800ABF24;
extern char D_8001C570[];
void func_8008C260();
void func_8008C508();
s32 func_8008C5D8(s32);

void func_8008C294(u8 intr, u8 *result) {
    u32 buf[3];
    volatile CdRd *p = &D_800AC2E4;

    p->result = result;
    if (intr == 1) {
        if (p->nsec > 0) {
            if (p->size == 0x200) {
                if (CD_read_dma_mode & 1) {
                    CdDataCallback(0);
                    CdGetSector2(buf, 3);
                    CdDataSync(0);
                    CdDataCallback(func_8008C508);
                } else {
                    CdGetSector(buf, 3);
                }
                {
                    volatile s32 *a = &D_800AC2E4.cnt;
                    if (CdPosToInt(buf) != *a) {
                        volatile CdRd *q;
                        puts(D_8001C570);
                        q = (volatile CdRd *)((u8 *)a - 0x20);
                        q->nsec = -1;
                    }
                }
            }
            if (CD_read_dma_mode & 1) {
                CdGetSector2(D_800AC2E4.addr, D_800AC2E4.size);
            } else {
                u32 *volatile *a = &D_800AC2E4.addr;
                volatile CdRd *q;
                CdGetSector(*a, a[2]);
                q = (volatile CdRd *)((u8 *)a - 8);
                q->addr = *a + (s32)a[2];
                q->nsec--;
                q->cnt++;
            }
        }
    } else {
        p->nsec = -1;
    }

    {
        volatile CdRd *p = &D_800AC2E4;
        p->u18 = VSync(-1);
        if (p->nsec < 0) {
            func_8008C5D8(1);
        }
        if (VSync(-1) > p->u1c + 1200) {
            p->nsec = -1;
        }
        if (p->nsec == 0 || VSync(-1) > p->u1c + 1200) {
            CdReadyCallback(p->cbready);
            if (CD_read_dma_mode & 1) {
                CdDataCallback(p->cbdata);
            }
            CdSyncCallback(func_8008C260);
            CdControlF(9, 0);
            p->done = 1;
            if (D_800ABF24) {
                D_800ABF24(p->nsec == 0 ? 2 : 5, result);
            }
        }
    }
}
