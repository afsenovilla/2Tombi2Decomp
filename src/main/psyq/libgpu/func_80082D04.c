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
extern GEnvT g_GpuType_GEnvT;
extern volatile s32 g_GpuQueueWriteIndex;
extern volatile s32 g_GpuQueueReadIndex;
extern s32 g_GpuQueueInsertSavedInterruptMask;
extern volatile QItem g_GpuOperationQueue[];
extern volatile s32 D_80100C3C[];
extern volatile u32 *g_GpuGp1Register_vu32Ptr;
extern volatile u32 *g_GpuDmaChcrRegister_vu32Ptr;
void set_alarm(void);
s32 f_CheckGpuTimeout(void);
s32 func_80082FB4(void);
s32 SetIntrMask(s32);
s32 DMACallback(s32, s32 (*)());

s32 func_80082D04(void (*func)(s32 *, s32), s32 *param, s32 len, s32 arg) {
    s32 i;
    GEnvT *e;
    set_alarm();
    while (((g_GpuQueueWriteIndex + 1) & 0x3F) == g_GpuQueueReadIndex) {
        if (f_CheckGpuTimeout() != 0) {
            return -1;
        }
        func_80082FB4();
    }
    g_GpuQueueInsertSavedInterruptMask = SetIntrMask(0);
    e = &g_GpuType_GEnvT;
    e->busy = 1;
    if (e->queue == 0 ||
        (g_GpuQueueWriteIndex == g_GpuQueueReadIndex && !(*g_GpuDmaChcrRegister_vu32Ptr & 0x01000000) &&
         e->drawSyncCb == NULL)) {
        while (!(*g_GpuGp1Register_vu32Ptr & 0x04000000)) {
        }
        func(param, arg);
        SetIntrMask(g_GpuQueueInsertSavedInterruptMask);
        return 0;
    }
    DMACallback(2, func_80082FB4);
    if (len) {
        for (i = 0; i < len / 4; i++) {
            {
                volatile s32 *row = &D_80100C3C[g_GpuQueueWriteIndex * 24];
                row[i] = param[i];
            }
        }
        g_GpuOperationQueue[g_GpuQueueWriteIndex].param = (s32)g_GpuOperationQueue[g_GpuQueueWriteIndex].data;
    } else {
        g_GpuOperationQueue[g_GpuQueueWriteIndex].param = (s32)param;
    }
    g_GpuOperationQueue[g_GpuQueueWriteIndex].arg = arg;
    g_GpuOperationQueue[g_GpuQueueWriteIndex].func = (s32)func;
    g_GpuQueueWriteIndex = (g_GpuQueueWriteIndex + 1) & 0x3F;
    SetIntrMask(g_GpuQueueInsertSavedInterruptMask);
    func_80082FB4();
    return (g_GpuQueueWriteIndex - g_GpuQueueReadIndex) & 0x3F;
}
