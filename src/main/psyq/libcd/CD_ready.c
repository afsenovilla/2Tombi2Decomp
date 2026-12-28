// CC gcc-2.7.2-loop4
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/bios.c, CD_ready (set_alarm / get_alarm / callback / _memcpy inlined).
// The base register: a local `ip` for the stores and the sync reads; an empty asm keeps the ready store first.
// The empty asms reproduce Sony's `x++ > K` (a copy of the old value, the compare after the store).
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
extern s32 D_8010274C;
extern Result_t D_80102730[3];
extern volatile u8 *D_800AC280;
extern char *D_800ABFE0[];
extern char *D_800AC060[];
extern u8 D_800ABFD9;
extern CdlCB D_800ABFC0;
extern CdlCB D_800ABFBC;
extern char D_8001C2EC[];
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
    D_8010274C = 0;
    ((Alarm_t *)&D_80102748)->unk8 = name;
}

static inline int get_alarm(volatile CD_intr *ip) {
    s32 old, cpy;
    register s32 k __asm__("$2");

    if (((Alarm_t *)&D_80102748)->unk0 < VSync(-1) ||
        ({
            old = D_8010274C;
            cpy = old;
            __asm__ volatile("" : "=r"(cpy) : "0"(cpy));
            D_8010274C = old + 1;
            __asm__ volatile("");
            k = 0x3C0000;
            k < cpy;
        })) {
        puts(D_8001C25C);
        printf(D_8001C26C, ((Alarm_t *)&D_80102748)->unk8,
               D_800ABFE0[D_800ABFD9], D_800AC060[ip->sync],
               D_800AC060[ip->ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

static inline void callback(volatile CD_intr *ip) {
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
            D_800ABFBC(ip->sync, D_80102730[0]);
        }
    }
    *D_800AC280 = temp_s1;
}

int CD_ready(int mode, u8 *result) {
    int c;
    int ready;
    CD_intr *ip = (CD_intr *)&g_CdSyncInterruptResult;

    set_alarm(D_8001C2EC);
    while (1) {
        if (get_alarm(ip)) {
            return -1;
        }
        if (CheckCallback()) {
            callback(ip);
        }
        c = g_CdSyncInterruptResult.c;
        if (c != 0) {
            ip->c = 0;
            _memcpy(result, D_80102730[2], sizeof(Result_t));
            return c;
        }
        do {
            ready = g_CdSyncInterruptResult.ready;
        } while (0);
        if (ready != 0) {
            ip->ready = 0;
            __asm__ volatile("");
            _memcpy(result, D_80102730[1], sizeof(Result_t));
            return ready;
        }
        if (mode != 0) {
            return 0;
        }
    }
}
