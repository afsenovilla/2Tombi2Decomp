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
extern volatile CD_intr D_80026BAC;
extern volatile Alarm_t D_80039EC0;
extern s32 D_80039EC4;
extern Result_t D_80039EA8[3];
extern volatile u8 *D_80026B94;
extern char *D_800268F4[];
extern char *D_80026974[];
extern u8 D_800268ED;
extern CdlCB D_800268D4;
extern CdlCB D_800268D0;
extern char D_80010750[];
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
    D_80039EC4 = 0;
    ((Alarm_t *)&D_80039EC0)->unk8 = name;
}

static inline int get_alarm(volatile CD_intr *ip) {
    s32 old, cpy;
    register s32 k __asm__("$2");

    if (((Alarm_t *)&D_80039EC0)->unk0 < VSync(-1) ||
        ({
            old = D_80039EC4;
            cpy = old;
            __asm__ volatile("" : "=r"(cpy) : "0"(cpy));
            D_80039EC4 = old + 1;
            __asm__ volatile("");
            k = 0x3C0000;
            k < cpy;
        })) {
        puts(D_800106C0);
        printf(D_800106D0, ((Alarm_t *)&D_80039EC0)->unk8,
               D_800268F4[D_800268ED], D_80026974[ip->sync],
               D_80026974[ip->ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

static inline void callback(volatile CD_intr *ip) {
    int interrupt;
    unsigned char temp_s1;

    temp_s1 = *D_80026B94 & 3;
    while (1) {
        interrupt = func_8001961C();
        if (interrupt == 0) {
            break;
        }
        if ((interrupt & 4) && D_800268D4 != NULL) {
            D_800268D4(D_80026BAC.ready, D_80039EA8[1]);
        }
        if ((interrupt & 2) && D_800268D0 != NULL) {
            D_800268D0(ip->sync, D_80039EA8[0]);
        }
    }
    *D_80026B94 = temp_s1;
}

int CD_ready(int mode, u8 *result) {
    int c;
    int ready;
    CD_intr *ip = (CD_intr *)&D_80026BAC;

    set_alarm(D_80010750);
    while (1) {
        if (get_alarm(ip)) {
            return -1;
        }
        if (CheckCallback()) {
            callback(ip);
        }
        c = D_80026BAC.c;
        if (c != 0) {
            ip->c = 0;
            _memcpy(result, D_80039EA8[2], sizeof(Result_t));
            return c;
        }
        do {
            ready = D_80026BAC.ready;
        } while (0);
        if (ready != 0) {
            ip->ready = 0;
            __asm__ volatile("");
            _memcpy(result, D_80039EA8[1], sizeof(Result_t));
            return ready;
        }
        if (mode != 0) {
            return 0;
        }
    }
}
