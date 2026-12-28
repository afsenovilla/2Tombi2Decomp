// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
#include "common.h"

s32 func_80088DCC(u8 *p) {
    s32 i = p[0x45] - 3;

    switch (p[0x37]) {
    case 0:
        if (i < 6 && (p + i)[0x57] == 0) {
            return 0;
        }
        return i < p[0x34] ? (*(u8 **)(p + 0x28))[i] : 0;
    case 0x4D:
        return i < p[0x36] ? (*(u8 **)(p + 0x2C))[i] : 0xFF;
    default:
        return i < p[0x36] ? (*(u8 **)(p + 0x2C))[i] : 0;
    }
}
