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
extern GEnvT g_GpuType_GEnvT;
extern volatile s32 g_GpuQueueWriteIndex;
extern volatile s32 g_GpuQueueReadIndex;
extern s32 g_GpuQueueDrainSavedInterruptMask;
extern volatile QItem g_GpuOperationQueue[];
extern volatile u32 *g_GpuGp1Register_vu32Ptr;
extern volatile u32 *g_GpuDmaChcrRegister_vu32Ptr;
s32 SetIntrMask(s32);
s32 DMACallback(s32, s32 (*)());

s32 func_80082FB4(void) {
    if (*g_GpuDmaChcrRegister_vu32Ptr & 0x01000000) {
        return 1;
    }
    g_GpuQueueDrainSavedInterruptMask = SetIntrMask(0);
    if (g_GpuQueueWriteIndex != g_GpuQueueReadIndex) {
        while (!(*g_GpuDmaChcrRegister_vu32Ptr & 0x01000000)) {
            if (((g_GpuQueueReadIndex + 1) & 0x3F) == g_GpuQueueWriteIndex && g_GpuType_GEnvT.drawSyncCb == NULL) {
                DMACallback(2, 0);
            }
            while (!(*g_GpuGp1Register_vu32Ptr & 0x04000000)) {
            }
            /* volatile queue + direct call: the func load comes last, after both arguments */
            g_GpuOperationQueue[g_GpuQueueReadIndex].func(g_GpuOperationQueue[g_GpuQueueReadIndex].param,
                                                          g_GpuOperationQueue[g_GpuQueueReadIndex].arg);
            g_GpuQueueReadIndex = (g_GpuQueueReadIndex + 1) & 0x3F;
            if (g_GpuQueueWriteIndex == g_GpuQueueReadIndex) {
                break;
            }
        }
    }
    SetIntrMask(g_GpuQueueDrainSavedInterruptMask);
    if (g_GpuQueueWriteIndex == g_GpuQueueReadIndex && !(*g_GpuDmaChcrRegister_vu32Ptr & 0x01000000) &&
        g_GpuType_GEnvT.busy != 0 && g_GpuType_GEnvT.drawSyncCb != NULL) {
        ((volatile GEnvT *)&g_GpuType_GEnvT)->busy = 0;
        g_GpuType_GEnvT.drawSyncCb();
    }
    return (g_GpuQueueWriteIndex - g_GpuQueueReadIndex) & 0x3F;
}
