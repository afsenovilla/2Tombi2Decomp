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
extern volatile CD_intr g_CdSyncInterruptResult;
extern volatile Alarm_t D_80102748;
extern Result_t D_80102730[3];
extern volatile u8 *D_800AC280;
extern char *D_800ABFE0[];
extern char *D_800AC060[];
extern u8 D_800ABFD9;
extern CdlCB D_800ABFC0;
extern CdlCB D_800ABFBC;
extern char D_8001C2F8[];
extern char D_8001C300[];
extern char D_8001C310[];
extern s32 D_800ABFC4;
extern s32 D_800AC100[3][0x40]; /* ComAttr[1..3] */
extern u8 D_800ABFD4[];
extern u8 D_800ABFD8;
extern volatile u8 *D_800AC284;
extern volatile u8 *D_800AC288;
extern char D_8001C25C[];
extern char D_8001C26C[];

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
    ((Alarm_t *)&D_80102748)->unk0 = VSync(-1) + 960;
    ((Alarm_t *)&D_80102748)->unk4 = 0;
    ((Alarm_t *)&D_80102748)->unk8 = name;
}

static inline int get_alarm(void) {
    if (((Alarm_t *)&D_80102748)->unk0 < VSync(-1) || ((Alarm_t *)&D_80102748)->unk4++ > 0x3C0000) {
        puts(D_8001C25C);
        printf(D_8001C26C, ((Alarm_t *)&D_80102748)->unk8,
               *(D_800ABFE0 + D_800ABFD9), *(D_800AC060 + g_CdSyncInterruptResult.sync),
               *(D_800AC060 + g_CdSyncInterruptResult.ready));
        CD_flush();
        return -1;
    }
    return 0;
}

static inline void callback(void) {
    int interrupt;
    unsigned char temp_s1;

    temp_s1 = *D_800AC280 & 3;
    while (1) {
        interrupt = f_ServiceCdControllerInterrupt();
        if (interrupt == 0) {
            break;
        }
        if ((interrupt & 4) && D_800ABFC0 != NULL) {
            D_800ABFC0(g_CdSyncInterruptResult.ready, D_80102730[1]);
        }
        if ((interrupt & 2) && D_800ABFBC != NULL) {
            D_800ABFBC(g_CdSyncInterruptResult.sync, D_80102730[0]);
        }
    }
    *D_800AC280 = temp_s1;
}

int CD_cw(u8 com, u8 *param, u8 *result, s32 arg3) {
    int i;

    if (D_800ABFC4 > 1) {
        printf(D_8001C2F8, D_800ABFE0[com]);
    }
    if (D_800AC100[1][com] != 0 && param == NULL) {
        if (D_800ABFC4 > 0) {
            printf(D_8001C300, D_800ABFE0[com]);
        }
        return -2;
    }
    CD_sync(0, 0);
    /* Two more references to param: global alloc then ranks it above com (param in s0, com in s1). */
    __asm__("" : : "r"(param));
    __asm__("" : : "r"(param));
    if (com == 2) {
        for (i = 0; i < 4; i++) {
            D_800ABFD4[i] = param[i];
        }
    }
    if (com == 0xE) {
        D_800ABFD8 = param[0];
    }
    g_CdSyncInterruptResult.sync = 0;
    if (*(D_800AC100[0] + com)) {
        g_CdSyncInterruptResult.ready = 0;
    }
    *D_800AC280 = 0;
    for (i = 0; i < *(D_800AC100[1] + com); i++) {
        *D_800AC288 = param[i];
    }
    D_800ABFD9 = com;
    *D_800AC284 = com;
    if (arg3 != 0) {
        return 0;
    }
    set_alarm(D_8001C310);
    while (g_CdSyncInterruptResult.sync == 0) {
        if (get_alarm()) {
            return -1;
        }
        if (CheckCallback()) {
            callback();
        }
    }
    _memcpy(result, D_80102730[0], sizeof(Result_t));
    return -(g_CdSyncInterruptResult.sync == 5);
}
