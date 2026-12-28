// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
extern char D_8001CA50[];
void _new_card();
s32 _card_write();
s32 _card_read();
s32 _card_status();
void bzero();
s32 printf();

s32 func_8009C2B0(s32 chan, s32 block, u8 *buf) {
    u8 tmp[0x80];
    s32 n1;
    u8 *p1;
    s32 i;
    s32 n;
    s32 x;
    u8 c;
    u8 t;
    u8 *p;
    s32 one;
    u8 *q;

    i = 0;
    p1 = buf;
    c = 0;
    for (n1 = 0x7E; n1 >= 0; n1--) {
        t = c ^ *p1++;
        c = t;
    }
    *p1 = t;
    one = 1;
    q = tmp;
    for (;;) {
        if (i >= 8) {
            return 0;
        }
        _new_card();
        if (_card_write(chan, block, buf) != one) {
            return 0;
        }
        while (!(_card_status(chan >> 4) & 1)) {
        }
        bzero(q, 0x80);
        _new_card();
        if (_card_read(chan, block, q) != one) {
            printf(D_8001CA50);
        } else {
            while (!(_card_status(chan >> 4) & 1)) {
            }
        }
        p = tmp;
        x = 0;
        for (n = 0x7E; n >= 0; n--) {
            x ^= *p++;
        }
        i++;
        if (buf[0x7F] == (u8)x) {
            return 1;
        }
    }
}
