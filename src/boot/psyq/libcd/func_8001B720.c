// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/cdread.c, cb_read (4.4: the sync callback is restored by func_8001B6EC).
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0; u32 *u4; u32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_80026BF8;
extern s32 D_8002683C;
extern CdlCB D_80026838;
extern char D_800109D4[];
void func_8001B6EC();
void func_8001B994();
s32 func_8001BA64(s32);

void func_8001B720(u8 intr, u8 *result) {
    u32 buf[3];
    volatile CdRd *p = &D_80026BF8;

    p->result = result;
    if (intr == 1) {
        if (p->nsec > 0) {
            if (p->size == 0x200) {
                if (D_8002683C & 1) {
                    CdDataCallback(0);
                    CdGetSector2(buf, 3);
                    CdDataSync(0);
                    CdDataCallback(func_8001B994);
                } else {
                    CdGetSector(buf, 3);
                }
                {
                    volatile s32 *a = &D_80026BF8.cnt;
                    if (CdPosToInt(buf) != *a) {
                        volatile CdRd *q;
                        puts(D_800109D4);
                        q = (volatile CdRd *)((u8 *)a - 0x20);
                        q->nsec = -1;
                    }
                }
            }
            if (D_8002683C & 1) {
                CdGetSector2(D_80026BF8.addr, D_80026BF8.size);
            } else {
                u32 *volatile *a = &D_80026BF8.addr;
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
        volatile CdRd *p = &D_80026BF8;
        p->u18 = VSync(-1);
        if (p->nsec < 0) {
            func_8001BA64(1);
        }
        if (VSync(-1) > p->u1c + 1200) {
            p->nsec = -1;
        }
        if (p->nsec == 0 || VSync(-1) > p->u1c + 1200) {
            CdReadyCallback(p->cbready);
            if (D_8002683C & 1) {
                CdDataCallback(p->cbdata);
            }
            CdSyncCallback(func_8001B6EC);
            CdControlF(9, 0);
            p->done = 1;
            if (D_80026838) {
                D_80026838(p->nsec == 0 ? 2 : 5, result);
            }
        }
    }
}
