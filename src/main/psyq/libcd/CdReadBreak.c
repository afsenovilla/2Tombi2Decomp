// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef struct { s32 u0, u4; s32 *addr; s32 uc; s32 size; s32 nsec; s32 u18, u1c; s32 cnt; s32 done; CdlCB cbsync; CdlCB cbready; void (*cbdata)(void); u8 *result; } CdRd;
extern volatile CdRd D_800AC2E4;
extern s32 CD_read_dma_mode;
void func_8008C260(u8, u8 *);

void CdReadBreak(void) {
    s32 t;
    s32 ret;
    s32 t_f;

    if (CD_read_dma_mode & 1) {
        CdDataSync(0);
    }
    {
        volatile CdRd *rs_p1 = &D_800AC2E4;
        rs_p1->nsec = 0;
        if (rs_p1->done != 0) {
            goto wait1;
        }
    }
    ret = 1;
    goto check;
timeout1:
    CdSyncCallback(D_800AC2E4.cbsync);
    {
        volatile CdRd *rs_p0 = &D_800AC2E4;
        (*rs_p0).done = 0;
    }
    ret = -1;
    goto check;
timeout2:
    CdSyncCallback(D_800AC2E4.cbsync);
    {
        volatile CdRd *rs_p0 = &D_800AC2E4;
        (*rs_p0).done = 0;
    }
    /* retail leaves this j's delay slot empty: stop GNU as moving the store into it */
    __asm__ volatile(".set noreorder\n.set reorder");
    goto end;
wait1:
    t = VSync(-1);
    if (D_800AC2E4.done) {
        do {
            if ((u32)(VSync(-1) - t) > 120) {
                goto timeout1;
            }
        } while (D_800AC2E4.done);
    }
    ret = 0;
check:
    if (ret == 0) {
        goto end;
    }
    CdReadyCallback(D_800AC2E4.cbready);
    if (CD_read_dma_mode & 1) {
        CdDataCallback(D_800AC2E4.cbdata);
    }
    {
        volatile CdRd *rs_p0 = &D_800AC2E4;
        CdSyncCallback(func_8008C260);
        CdControlF(9, 0);
        (*rs_p0).done = 1;
    }
    if (D_800AC2E4.done) {
        t_f = VSync(-1);
        if (D_800AC2E4.done) {
            do {
                if ((u32)(VSync(-1) - t_f) > 120) {
                    goto timeout2;
                }
            } while (D_800AC2E4.done);
        }
    }
end:;
}
