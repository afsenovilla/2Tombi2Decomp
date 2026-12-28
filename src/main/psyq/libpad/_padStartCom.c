// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern volatile s32 D_800ABE70;
extern u8 D_80102440[];
extern s32 *D_800ABE98;
extern s32 D_800ABE6C;
extern void (*D_800ABE3C)();
extern s32 D_80102450[];
void EnterCriticalSection();
void ExitCriticalSection();
void SysDeqIntRP();
void SysEnqIntRP();
void ChangeClearRCnt();

void _padStartCom(void) {
    volatile s32 *r;
    s32 *q;

    D_800ABE70 = 0;
    EnterCriticalSection();
    SysDeqIntRP(2, D_80102440);
    SysEnqIntRP(2, D_80102440);
    r = (volatile s32 *)D_800ABE98;
    r[0] = -2;
    r[1] |= 1;
    ChangeClearRCnt(3, 0);
    ExitCriticalSection();
    D_800ABE3C(D_800ABE6C);
    D_800ABE3C(D_800ABE6C + 0xF0);
    q = D_80102450;
    q[1] = 0;
    q[0] = 0;
    D_800ABE70 = 1;
    __asm__ volatile("");
}
