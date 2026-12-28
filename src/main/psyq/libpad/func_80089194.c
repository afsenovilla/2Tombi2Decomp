// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern void (*D_800ABE3C)();
void _padCmdParaMode();
void _padSendAtLoadInfo();

s32 func_80089194(u8 *p) {
    if (**(u8 **)(p + 0x3C) == 0xF3) {
        if (p[0xE8] == 0) {
            _padCmdParaMode(p, 0);
            return 0;
        }
        if (p[0x46] == 0xFF) {
            _padCmdParaMode(p, 0);
            return 0;
        }
        if (p[0x49] == 2) {
            D_800ABE3C(p);
        }
    }
    switch (p[0x46]) {
    case 0:
        break;
    case 1:
        _padCmdParaMode(p, 1);
        break;
    case 0xFE:
        _padCmdParaMode(p, 0);
        break;
    case 0xFF:
        break;
    default:
        if (*(void (**)())(p + 0x14) != 0) {
            (*(void (**)())(p + 0x14))(p);
        } else {
            _padSendAtLoadInfo(p);
        }
        break;
    }
    return 0;
}
