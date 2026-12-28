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
extern volatile CD_intr D_80026BAC;
extern volatile Alarm_t D_80039EC0;
extern s32 D_80039EC4;
extern char *D_800268F4[];
extern char *D_80026974[];
extern u8 D_800268ED;
extern char D_800106C0[];
extern char D_800106D0[];
static inline void set_alarm(char *name) {
    ((Alarm_t *)&D_80039EC0)->unk0 = VSync(-1) + 960;
    D_80039EC4 = 0;
    ((Alarm_t *)&D_80039EC0)->unk8 = name;
}
static inline int get_alarm(void) {
    s32 old, cpy;

    if (((Alarm_t *)&D_80039EC0)->unk0 < VSync(-1) ||
        ({ old = D_80039EC4; cpy = old; __asm__ volatile("" : "=r"(cpy) : "0"(cpy)); D_80039EC4 = old + 1; cpy > 0x3C0000; })) {
        puts(D_800106C0);
        printf(D_800106D0, ((Alarm_t *)&D_80039EC0)->unk8,
               D_800268F4[D_800268ED], D_80026974[D_80026BAC.sync],
               D_80026974[D_80026BAC.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}
extern volatile s32 *D_80026BD8;
extern char D_800107CC[];

int CD_datasync(int mode) {
    int ret;
    register s32 m __asm__("$3");
    s32 v;

    set_alarm(D_800107CC);
    while (1) {
        if (get_alarm()) {
            ret = -1;
            break;
        }
        v = *D_80026BD8;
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
