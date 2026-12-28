// CC gcc-2.7.2-psx
// FLAGS -O2 -G0 -fno-rerun-cse-after-loop
// AS gnu
// Source: psy-q-decomp (MIT) src/etc/intr.c, setIntr.
#include "common.h"
typedef void (*Callback)();
typedef struct {
    u16 interruptsInitialized;
    u16 inInterrupt;
    Callback handlers[11];
    u16 enabledInterruptsMask;
} IntrEnv;
extern IntrEnv D_800256EC;
extern volatile u16 *D_8002677C;
void ChangeClearPAD();
void ChangeClearRCnt();

Callback func_800184A8(s32 arg0, Callback arg1) {
    Callback temp_s4;
    u16 temp_v1;
    s32 var_s3;

    temp_s4 = D_800256EC.handlers[arg0];
    if ((arg1 != temp_s4) && (D_800256EC.interruptsInitialized != 0)) {
        temp_v1 = *D_8002677C;
        *D_8002677C = 0;
        var_s3 = temp_v1 & 0xFFFF;
        if (arg1 != 0) {
            D_800256EC.handlers[arg0] = arg1;
            var_s3 = var_s3 | (1 << arg0);
            D_800256EC.enabledInterruptsMask |= (1 << arg0);
        } else {
            D_800256EC.handlers[arg0] = 0;
            var_s3 = var_s3 & ~(1 << arg0);
            D_800256EC.enabledInterruptsMask &= ~(1 << arg0);
        }
        if (arg0 == 0) {
            ChangeClearPAD(arg1 == 0);
            ChangeClearRCnt(3, arg1 == 0);
        }
        if (arg0 == 4) {
            ChangeClearRCnt(0, arg1 == 0);
        }
        if (arg0 == 5) {
            ChangeClearRCnt(1, arg1 == 0);
        }
        if (arg0 == 6) {
            ChangeClearRCnt(2, arg1 == 0);
        }
        *D_8002677C = var_s3;
    }
    return temp_s4;
}
