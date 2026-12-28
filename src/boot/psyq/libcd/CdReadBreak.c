// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0, u4; s32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_80026BF8;
extern s32 D_8002683C;
void func_8001B6EC(u8, u8 *);

void CdReadBreak(void) {
    s32 t;
    s32 ret;
    s32 t_f;

    if (D_8002683C & 1) {
        CdDataSync(0);
    }
    {
        volatile CdRd *rs_p1 = &D_80026BF8;
        rs_p1->nsec = 0;
        if (rs_p1->done != 0) {
            goto wait1;
        }
    }
    ret = 1;
    goto check;
timeout1:
    CdSyncCallback(D_80026BF8.cbsync);
    {
        volatile CdRd *rs_p0 = &D_80026BF8;
        (*rs_p0).done = 0;
    }
    ret = -1;
    goto check;
timeout2:
    CdSyncCallback(D_80026BF8.cbsync);
    {
        volatile CdRd *rs_p0 = &D_80026BF8;
        (*rs_p0).done = 0;
    }
    /* retail leaves this j's delay slot empty: stop GNU as moving the store into it */
    __asm__ volatile(".set noreorder\n.set reorder");
    goto end;
wait1:
    t = VSync(-1);
    if (D_80026BF8.done) {
        do {
            if ((u32)(VSync(-1) - t) > 120) {
                goto timeout1;
            }
        } while (D_80026BF8.done);
    }
    ret = 0;
check:
    if (ret == 0) {
        goto end;
    }
    CdReadyCallback(D_80026BF8.cbready);
    if (D_8002683C & 1) {
        CdDataCallback(D_80026BF8.cbdata);
    }
    {
        volatile CdRd *rs_p0 = &D_80026BF8;
        CdSyncCallback(func_8001B6EC);
        CdControlF(9, 0);
        (*rs_p0).done = 1;
    }
    if (D_80026BF8.done) {
        t_f = VSync(-1);
        if (D_80026BF8.done) {
            do {
                if ((u32)(VSync(-1) - t_f) > 120) {
                    goto timeout2;
                }
            } while (D_80026BF8.done);
        }
    }
end:;
}
