// CC gcc-2.7.2-loop4
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef struct {
    u8 b[32];
} CardB32;
typedef struct {
    u8 b[4];
} CardB4;
typedef struct {
    s32 attr;
    s32 size;
    u16 next;
    u8 pad[22];
} CardDir;
extern CardDir D_80105F68[];
extern s32 D_80106148[];
extern u8 D_80106198[];
void bzero();
s32 func_8009C2B0();

s32 _card_format(s32 chan) {
    s32 i;
    u8 *p;

    for (i = 0; i < 15; i++) {
        bzero(D_80106198, 0x80);
        bzero(&D_80105F68[i], 0x20);
        D_80105F68[i].attr = 0xA0;
        D_80105F68[i].size = 0;
        D_80105F68[i].next = 0xFFFF;
        *(CardB32 *)D_80106198 = *(CardB32 *)&D_80105F68[i];
        if (func_8009C2B0(chan, i + 1, D_80106198) != 1) {
            return 0;
        }
    }
    for (i = 0; i < 20; i++) {
        D_80106148[i] = -1;
        bzero(D_80106198, 0x80);
        *(CardB4 *)D_80106198 = *(CardB4 *)&D_80106148[i];
        if (func_8009C2B0(chan, i + 0x10, D_80106198) != 1) {
            return 0;
        }
    }
    bzero(D_80106198, 0x80);
    p = D_80106198;
    __asm__("" : "=r"(p) : "0"(p));
    p[0] = 'M';
    p[1] = 'C';
    return func_8009C2B0(chan, 0, p) == 1;
}
