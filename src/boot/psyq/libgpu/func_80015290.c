// CC gcc-2.8.1-nocse-loop2
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct {
    u8 version;
    u8 queue;
    u8 level;
    u8 reverse;
    s16 w;
    s16 h;
    s32 busy;
    void (*drawSyncCb)();
} GEnvT;
typedef struct {
    void (*func)(s32, s32);
    s32 param;
    s32 arg;
    s32 data[0x15];
} QItem;
extern GEnvT D_80025514;
extern volatile s32 D_8002563C;
extern volatile s32 D_80025640;
extern s32 D_80025648;
extern volatile QItem D_800385F8[];
extern volatile u32 *D_8002561C;
extern volatile u32 *D_80025628;
s32 SetIntrMask(s32);
s32 DMACallback(s32, s32 (*)());

s32 func_80015290(void) {
    if (*D_80025628 & 0x01000000) {
        return 1;
    }
    D_80025648 = SetIntrMask(0);
    if (D_8002563C != D_80025640) {
        while (!(*D_80025628 & 0x01000000)) {
            if (((D_80025640 + 1) & 0x3F) == D_8002563C && D_80025514.drawSyncCb == NULL) {
                DMACallback(2, 0);
            }
            while (!(*D_8002561C & 0x04000000)) {
            }
            /* volatile queue + direct call: the func load comes last, after both arguments */
            D_800385F8[D_80025640].func(D_800385F8[D_80025640].param,
                                                          D_800385F8[D_80025640].arg);
            D_80025640 = (D_80025640 + 1) & 0x3F;
            if (D_8002563C == D_80025640) {
                break;
            }
        }
    }
    SetIntrMask(D_80025648);
    if (D_8002563C == D_80025640 && !(*D_80025628 & 0x01000000) &&
        D_80025514.busy != 0 && D_80025514.drawSyncCb != NULL) {
        ((volatile GEnvT *)&D_80025514)->busy = 0;
        D_80025514.drawSyncCb();
    }
    return (D_8002563C - D_80025640) & 0x3F;
}
