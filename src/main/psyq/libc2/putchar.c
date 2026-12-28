// CC gcc-2.7.2-psx
// FLAGS -O2 -G0 -fsigned-char
// AS gnu
#include "common.h"
extern char D_800ACE75[];
extern int D_800ACF04;
extern int D_800ACF08;
extern char D_80105EF8[];
void _putchar(char c);
static inline void putc_body(char c) {
    switch (c) {
    case '\n':
        _putchar('\r');
        D_800ACF04 = 0;
        break;
    case '\t':
        do {
            _putchar(' ');
        } while (D_800ACF04 & 7);
        return;
    default:
        if (D_800ACE75[(unsigned char)c] & 0x97) {
            D_800ACF04++;
        }
        break;
    }
    if (D_800ACF08 >= 32) {
        write(1, D_80105EF8, D_800ACF08);
        D_800ACF08 = 0;
    }
    {
        int n = D_800ACF08;
        D_80105EF8[n] = c;
        D_800ACF08 = n + 1;
    }
}

void putchar(char c) {
    putc_body(c);
    if (D_800ACF08 > 0) {
        write(1, D_80105EF8, D_800ACF08);
        D_800ACF08 = 0;
    }
}
