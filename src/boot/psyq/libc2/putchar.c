// CC gcc-2.7.2-psx
// FLAGS -O2 -G0 -fsigned-char
// AS gnu
#include "common.h"
extern char D_80027229[];
extern int D_800272B8;
extern int D_800272BC;
extern char D_8003C328[];
void _putchar(char c);
static inline void putc_body(char c) {
    switch (c) {
    case '\n':
        _putchar('\r');
        D_800272B8 = 0;
        break;
    case '\t':
        do {
            _putchar(' ');
        } while (D_800272B8 & 7);
        return;
    default:
        if (D_80027229[(unsigned char)c] & 0x97) {
            D_800272B8++;
        }
        break;
    }
    if (D_800272BC >= 32) {
        write(1, D_8003C328, D_800272BC);
        D_800272BC = 0;
    }
    {
        int n = D_800272BC;
        D_8003C328[n] = c;
        D_800272BC = n + 1;
    }
}

void putchar(char c) {
    putc_body(c);
    if (D_800272BC > 0) {
        write(1, D_8003C328, D_800272BC);
        D_800272BC = 0;
    }
}
