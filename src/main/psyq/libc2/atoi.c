// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
#include "common.h"
extern unsigned char D_800ACE75[];
unsigned int todigit();

long atoi(char *s) {
    long sign = 1;
    long base = 10;
    long n = 0;
    unsigned int d;

    if (s == 0) {
        return 0;
    }
    while (D_800ACE75[(unsigned char)*s++] & 8) {
    }
    s--;
    while (*s == '-') {
        s++;
        sign = -sign;
    }
    if (*s == '0') {
        s++;
        switch (*s) {
        case 'X':
        case 'x':
            s++;
            base = 16;
            break;
        case 'B':
        case 'b':
            s++;
            base = 2;
            break;
        default:
            base = 8;
            break;
        }
    }
    while ((d = todigit(*s++)) < base) {
        n *= base;
        n += d;
    }
    return n * sign;
}
