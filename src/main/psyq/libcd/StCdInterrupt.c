// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// EPILOGUE sony
// Source: psx_tomba src/psyq/libcd/c_011.c (MIT), cut to this function by tools/ptsrc.py; the Psy-Q 4.4 loops as in psy-q-decomp (MIT) src/cd/c_011.c, VERSION >= 41.
#define SKIP_ASM
#include "pt/common.h"
#include "psyq/libcd.h"
extern volatile u8* D_800AC3A4;
extern volatile u8* c011_cd_reg1;
extern volatile u8* D_800AC3AC;
extern volatile u8* D_800AC3B0;
extern volatile s32* D_800AC3B4;
extern volatile s32* D_800AC3B8;
extern volatile s32* c011_dpcr;
extern volatile u8* c011_dicr;
extern volatile s32* D_800AC3C4;
extern volatile s32* c011_d1_madr;
extern volatile s32* c011_d2_chcr;
extern volatile s32* c011_d2_madr;
extern volatile s32* D_800AC3D4;
extern volatile s32* c011_d3_madr;
extern volatile s32* c011_d5_chcr;
extern volatile s32* c011_d5_madr;
extern volatile s32* c011_istat;
extern volatile s32* c011_imask;
extern s32 D_800AC3EC;
extern s32 D_800963FC;
typedef char Result_t[8];
typedef struct {
    s32 madr;
    s32 bcr;
    s32 chcr;
    s32 unk;
} DMA_CONTROL;
extern volatile u16* D_80104B80;
extern s32 Stframe_no;
extern s16 Stsector_offset;
extern s32 StRgb24;
extern s32 StMode;
extern void (*StFunc2)(void);
extern s32 StCHANNEL;
extern s32 StStartFrame;
extern s32 CChannel;
extern s32 StFinalSector;
extern s32 StEmu_Idx;
extern s32 StRingIdx1;
extern s32 StRingIdx2;
extern s32 StEmu_Addr;
extern u32 StEndFrame;
extern s32 StSTART_FLAG;
extern u16* StRingBase;
extern StHEADER* StRingAddr;
extern bool StCdIntrFlag;
extern s32 StRingSize;
void StCdInterrupt(void) {
    volatile s16 subroutine_arg8[4];
    CdlLOC loc;
    Result_t result;
    u32* var_a1;
    s32 var_t0;
    u32* var_a0;
    u32 var_v1_2;
    u32 var_v1_3;
    u8* var_v1;
    s32 k;
    volatile s32* d;
#ifdef MIPSEL
    register u32 tmp __asm__("$5");
#endif

    if (StFinalSector == 1) {
        return;
    }
    if ((StRgb24 != 0) && (*D_800AC3C4 & 0x01000000)) {
        StCdIntrFlag = true;
        if (StEmu_Addr != 0) {
            StEmu_Idx++;
        }
        D_800AC3EC = 1;
        return;
    }
    if (CdReady(1, &result) == CdlDiskError) {
        return;
    }
    subroutine_arg8[1] = result[0];
    subroutine_arg8[2] = result[1];
    if (subroutine_arg8[1] & 4) {
        D_800AC3EC = 3;
        return;
    }
    D_80104B80 = (u16*)&StRingAddr[StRingIdx1];
    if (D_80104B80[0] != 0) {
        if (StEmu_Addr != 0) {
            StEmu_Idx++;
        }
        D_800AC3EC = 4;
        return;
    }
    *D_800AC3A4 = 0;
    *D_800AC3B0 = 0;
    *D_800AC3A4 = 0;
    *D_800AC3B0 = 0x80;
    *D_800AC3B4 = 0x20943;
    *D_800AC3B8 = 0x1323;
    if (StMode == 0) {
        var_v1 = (u8*)&subroutine_arg8[4];
        for (var_v1_2 = 0; var_v1_2 < 4; var_v1_2++) {
            var_v1[var_v1_2] = *D_800AC3AC;
        }
        for (var_v1_2 = 0; var_v1_2 < 8; var_v1_2++) {
            *D_800AC3AC;
        }
    }
    var_t0 = 0x11000000;
    if (StEmu_Addr != 0) {
        func_8008DA2C(D_80104B80, StEmu_Addr + (StEmu_Idx << 0xB), 8, 0);
    } else {
        func_8008DA58(3, D_80104B80, 0, 8, var_t0, 0, 0);
    }
    while (*D_800AC3D4 & 0x01000000) {
    }
    k = 0x20843;
#ifdef MIPSEL
    /* Sony's compiler took a1 for the block-move word (its local-alloc gives the scratch a register; stock 2.8.1
       leaves it to reload, which takes t1): the same five instructions, written out. */
    __asm__("lwl %0,3+%2\n\tlwr %0,%2\n\tswl %0,3+%1\n\tswr %0,%1" : "=&r"(tmp), "=m"(((StHEADER*)D_80104B80)->loc) : "m"(loc));
#else
    ((StHEADER*)D_80104B80)->loc = loc;
#endif
    *D_800AC3B4 = k;
    *D_800AC3B8 = 0x1325;
    if ((StSTART_FLAG == 1) && (StStartFrame != 0)) {
        if (StStartFrame != D_80104B80[4]) {
            D_80104B80[0] = 0;
            if (StEmu_Addr != 0) {
                StEmu_Idx++;
            }
            return;
        }
        StSTART_FLAG = 0;
    }
    if ((((u16*)D_80104B80)[0] != 0x160) || (((D_80104B80[1] >> 0xA) & 0x1F) != CChannel)) {
        if (StEmu_Addr != 0) {
            StEmu_Idx = 0;
        } else {
            D_80104B80[0];
        }
        D_800AC3EC = 5;
        D_80104B80[0] = 0;
        return;
    }
    if ((Stsector_offset != D_80104B80[2]) || ((Stframe_no != 0) && (Stframe_no != D_80104B80[4]))) {
        Stframe_no = 0;
        Stsector_offset = 0;
        init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
        StRingIdx1 = StRingIdx2;
        D_80104B80[0] = 0;
        if (StEmu_Addr != 0) {
            StEmu_Idx++;
        }
        D_800AC3EC = 6;
        return;
    }
    if (D_80104B80[2] == 0) {
        Stsector_offset = 0;
        Stframe_no = D_80104B80[4];
        if ((StEndFrame != 0) && (Stframe_no >= StEndFrame)) {
            Stframe_no = 0;
            Stsector_offset = 0;
            init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
            StRingIdx1 = StRingIdx2;
            D_80104B80[0] = 0;
            StSTART_FLAG = 1;
            if (StFunc2 != NULL) {
                StFunc2();
            }
            if (StEmu_Addr != 0) {
                StEmu_Idx++;
            }
            D_800AC3EC = 7;
            return;
        }
        if ((u32) (StRingSize - StRingIdx1 - 1) < D_80104B80[3]) {
            if (StEndFrame == 0) {
                D_80104B80[0] = 1;
                StSTART_FLAG = 1;
                if (StFunc2 != NULL) {
                    StFunc2();
                }
                if (StEmu_Addr != 0) {
                    StEmu_Idx++;
                }
                D_800AC3EC = 8;
                return;
            }
            if ((short)StRingAddr->id != 0) {
                D_80104B80[0] = 0;
                if (StEmu_Addr != 0) {
                    StEmu_Idx++;
                }
                D_800AC3EC = 9;
                return;
            }
            D_80104B80[0] = 1;
            var_a1 = StRingAddr;
            var_a0 = D_80104B80;
            StRingIdx1 = 0;
            for (var_v1_2 = 0; var_v1_2 < 8; var_v1_2++) {
                *var_a1++ = *var_a0++;
            }
            D_80104B80 = StRingAddr;
        }
        StRingIdx2 = StRingIdx1;
    }
    D_800AC3EC = 10;
    Stsector_offset++;
    StRingBase = &StRingAddr[StRingSize] + (StRingIdx1 * 0x3F);
    
    if (StRgb24 != 0) {
        var_t0 = 0x11000000;
        *D_800AC3B4 = 0x20943;
        *D_800AC3B8 = 0x1323;
    } else {
        *D_800AC3B4 = 0x21020843;
        var_t0 = 0x11400100;
    }
    if ((D_80104B80[3] - 1) == D_80104B80[2]) {
        StFinalSector = 1;
        if (StEmu_Addr != 0) {
            func_8008DA2C(StRingBase, StEmu_Addr + (StEmu_Idx << 0xB) + 0x20, 0x1F8, 1);
            StEmu_Idx++;
        } else {
            func_8008DA58(3, StRingBase, 0, 0x1F8, var_t0, 1, 0);
        }
        Stsector_offset = 0;
        Stframe_no = 0;
        CChannel = StCHANNEL;
    } else {
        if (StEmu_Addr != 0) {
            func_8008DA2C(StRingBase, StEmu_Addr + (StEmu_Idx << 0xB) + 0x20, 0x1F8, 0);
            StEmu_Idx++;
        } else {
            func_8008DA58(3, StRingBase, 0, 0x1F8, var_t0, 0, 0);
        }
    }
    *D_800AC3B8 = 0x1325;
    D_80104B80[0] = 3;
    StRingIdx1 += 1;
    if ((StEmu_Addr != 0) && (StFinalSector != 0)) {
        data_ready_callback();
    }
}
void func_8008DA2C(s32* dst, s32* src, u32 num);
void func_8008DA58(s32 id, void* addr, u32 blocks, u32 size, u32 control,
                 u_char arg5, u32 arg6);
