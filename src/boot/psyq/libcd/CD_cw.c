// CC gcc-2.8.1-nocse-fp
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/bios.c, CD_cw (set_alarm / get_alarm / callback / _memcpy inlined).
// ComAttr rows 1 and 3 through one array (the loop bound is row 1's address + 0x100); pointer-add table reads
// keep each table's address in a register.
#include "common.h"
typedef void (*CdlCB)(u8, u8 *);
typedef u8 Result_t[8];
typedef struct {
    u8 sync;
    u8 ready;
    u8 c;
} CD_intr;
typedef struct {
    s32 unk0;
    s32 unk4;
    char *unk8;
} Alarm_t;
extern volatile CD_intr cd_intr;
extern volatile Alarm_t D_80039EC0;
extern Result_t D_80039EA8[3];
extern volatile u8 *cd_reg0;
extern char *CD_comstr[];
extern char *CD_intstr[];
extern u8 D_800268ED;
extern CdlCB CD_cbready;
extern CdlCB CD_cbsync;
extern char D_8001075C[];
extern char D_80010764[];
extern char D_80010774[];
extern s32 D_800268D8;
extern s32 D_80026A14[3][0x40]; /* ComAttr[1..3] */
extern u8 D_800268E8[];
extern u8 D_800268EC;
extern volatile u8 *cd_reg1;
extern volatile u8 *cd_reg2;
extern char D_800106C0[];
extern char D_800106D0[];

static inline void _memcpy(void *_dst, void *_src, u32 _size) {
    char *pDst = (char *)_dst;
    char *pSrc = (char *)_src;

    if (pDst == NULL) {
        return;
    }
    while (_size--) {
        *pDst++ = *pSrc++;
    }
}

static inline void set_alarm(char *name) {
    ((Alarm_t *)&D_80039EC0)->unk0 = VSync(-1) + 960;
    ((Alarm_t *)&D_80039EC0)->unk4 = 0;
    ((Alarm_t *)&D_80039EC0)->unk8 = name;
}

static inline int get_alarm(void) {
    if (((Alarm_t *)&D_80039EC0)->unk0 < VSync(-1) || ((Alarm_t *)&D_80039EC0)->unk4++ > 0x3C0000) {
        puts(D_800106C0);
        printf(D_800106D0, ((Alarm_t *)&D_80039EC0)->unk8,
               *(CD_comstr + D_800268ED), *(CD_intstr + cd_intr.sync),
               *(CD_intstr + cd_intr.ready));
        CD_flush();
        return -1;
    }
    return 0;
}

static inline void callback(void) {
    int interrupt;
    unsigned char temp_s1;

    temp_s1 = *cd_reg0 & 3;
    while (1) {
        interrupt = getintr();
        if (interrupt == 0) {
            break;
        }
        if ((interrupt & 4) && CD_cbready != NULL) {
            CD_cbready(cd_intr.ready, D_80039EA8[1]);
        }
        if ((interrupt & 2) && CD_cbsync != NULL) {
            CD_cbsync(cd_intr.sync, D_80039EA8[0]);
        }
    }
    *cd_reg0 = temp_s1;
}

int CD_cw(u8 com, u8 *param, u8 *result, s32 arg3) {
    int i;

    if (D_800268D8 > 1) {
        printf(D_8001075C, CD_comstr[com]);
    }
    if (D_80026A14[1][com] != 0 && param == NULL) {
        if (D_800268D8 > 0) {
            printf(D_80010764, CD_comstr[com]);
        }
        return -2;
    }
    CD_sync(0, 0);
    /* Two more references to param: global alloc then ranks it above com (param in s0, com in s1). */
    __asm__("" : : "r"(param));
    __asm__("" : : "r"(param));
    if (com == 2) {
        for (i = 0; i < 4; i++) {
            D_800268E8[i] = param[i];
        }
    }
    if (com == 0xE) {
        D_800268EC = param[0];
    }
    cd_intr.sync = 0;
    if (*(D_80026A14[0] + com)) {
        cd_intr.ready = 0;
    }
    *cd_reg0 = 0;
    for (i = 0; i < *(D_80026A14[1] + com); i++) {
        *cd_reg2 = param[i];
    }
    D_800268ED = com;
    *cd_reg1 = com;
    if (arg3 != 0) {
        return 0;
    }
    set_alarm(D_80010774);
    while (cd_intr.sync == 0) {
        if (get_alarm()) {
            return -1;
        }
        if (CheckCallback()) {
            callback();
        }
    }
    _memcpy(result, D_80039EA8[0], sizeof(Result_t));
    return -(cd_intr.sync == 5);
}
