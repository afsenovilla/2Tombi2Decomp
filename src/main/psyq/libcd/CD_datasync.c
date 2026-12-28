// CC gcc-2.7.2-loop4
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp (MIT) src/cd/bios.c, CD_datasync (set_alarm / get_alarm inlined).
// The empty asms reproduce Sony's `x++ > K` copy and the constant kept in the loop.
#include "common.h"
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
extern char *D_800ABFE0[];
extern char *D_800AC060[];
extern u8 D_800ABFD9;
extern char D_8001C25C[];
extern char D_8001C26C[];
static inline void set_alarm(char *name) {
    ((Alarm_t *)&D_80102748)->unk0 = VSync(-1) + 960;
    D_8010274C = 0;
    ((Alarm_t *)&D_80102748)->unk8 = name;
}
static inline int get_alarm(void) {
    s32 old, cpy;

    if (((Alarm_t *)&D_80102748)->unk0 < VSync(-1) ||
        ({ old = D_8010274C; cpy = old; __asm__ volatile("" : "=r"(cpy) : "0"(cpy)); D_8010274C = old + 1; cpy > 0x3C0000; })) {
        puts(D_8001C25C);
        printf(D_8001C26C, ((Alarm_t *)&D_80102748)->unk8,
               D_800ABFE0[D_800ABFD9], D_800AC060[g_CdSyncInterruptResult.sync],
               D_800AC060[g_CdSyncInterruptResult.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}
extern volatile s32 *D_800AC2C4;
extern char D_8001C368[];

int CD_datasync(int mode) {
    int ret;
    register s32 m __asm__("$3");
    s32 v;

    set_alarm(D_8001C368);
    while (1) {
        if (get_alarm()) {
            ret = -1;
            break;
        }
        v = *D_800AC2C4;
        __asm__ volatile("");
        m = 0x01000000;
        __asm__ volatile("" : "=r"(m) : "0"(m));
        if (!(v & m)) {
            ret = 0;
            break;
        }
        if (mode != 0) {
            ret = 1;
            break;
        }
    }
    return ret;
}
