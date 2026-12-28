// CC gcc-2.8.1-nocse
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
    s32 func;
    s32 param;
    s32 arg;
    s32 data[0x15];
} QItem;
extern GEnvT D_80025514;
extern volatile s32 D_8002563C;
extern volatile s32 D_80025640;
extern s32 D_80025644;
extern volatile QItem D_800385F8[];
extern volatile s32 D_80038604[];
extern volatile u32 *D_8002561C;
extern volatile u32 *D_80025628;
void func_8001577C(void);
s32 func_800157B0(void);
s32 func_80015290(void);
s32 SetIntrMask(s32);
s32 DMACallback(s32, s32 (*)());

s32 func_80014FE0(void (*func)(s32 *, s32), s32 *param, s32 len, s32 arg) {
    s32 i;
    GEnvT *e;
    func_8001577C();
    while (((D_8002563C + 1) & 0x3F) == D_80025640) {
        if (func_800157B0() != 0) {
            return -1;
        }
        func_80015290();
    }
    D_80025644 = SetIntrMask(0);
    e = &D_80025514;
    e->busy = 1;
    if (e->queue == 0 ||
        (D_8002563C == D_80025640 && !(*D_80025628 & 0x01000000) &&
         e->drawSyncCb == NULL)) {
        while (!(*D_8002561C & 0x04000000)) {
        }
        func(param, arg);
        SetIntrMask(D_80025644);
        return 0;
    }
    DMACallback(2, func_80015290);
    if (len) {
        for (i = 0; i < len / 4; i++) {
            {
                volatile s32 *row = &D_80038604[D_8002563C * 24];
                row[i] = param[i];
            }
        }
        D_800385F8[D_8002563C].param = (s32)D_800385F8[D_8002563C].data;
    } else {
        D_800385F8[D_8002563C].param = (s32)param;
    }
    D_800385F8[D_8002563C].arg = arg;
    D_800385F8[D_8002563C].func = (s32)func;
    D_8002563C = (D_8002563C + 1) & 0x3F;
    SetIntrMask(D_80025644);
    func_80015290();
    return (D_8002563C - D_80025640) & 0x3F;
}
