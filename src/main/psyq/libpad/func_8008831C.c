// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
void func_80088A88();
void func_80088AA8();
void func_80088AC8();
void func_80088AE8();

void func_8008831C(u8 *p) {
    switch (p[0x46]) {
    case 2:
        func_80088A88(p, p[0x47]);
        break;
    case 3:
        func_80088AA8(p, p[0x47]);
        break;
    case 4:
        if (p[0x48] == 0) {
            func_80088AC8(p, p[0x47]);
        } else {
            func_80088AE8(p);
        }
        break;
    }
}
