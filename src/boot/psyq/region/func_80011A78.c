// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
extern s32 D_80025454;
extern u8 D_80025444[];
extern u8 D_8002544C[];
extern s32 D_8003849C;
extern s32 D_80038498;
extern u8 D_800384A0;
extern u8 D_800384A1;
s32 func_800123B0(s32);
void func_80012584(s32);
void func_80012674(void);
int VSync(int);
#define ST D_80025454
#define FAIL case -2: func_80012584(0); ST = 0x11; r = -1; goto end; case -1: ST = 1; goto end;

// Unidentified licensed-region boot module [0x80011A0C, 0x80012D2C): BIOS region byte check and a message screen
// (Krom2RawAdd / libgpu), built with the library compiler; not a known Psy-Q library (no signature covers it).

s32 func_80011A78(s32 arg0)
{
    s32 r;
    s32 a, b, v, t;

    r = 0;
top:
    {
        switch (ST) {
        case 1:
            func_80012584(1);
            ST = 2;
            r = 1;
            break;
        case 2:
            r = func_800123B0(1);
            switch (r) {
            case -2:
                func_80012584(0);
                ST = 0x11;
                r = 2;
                break;
            case 0:
                r = 2;
                break;
            case 1:
                D_8003849C = D_8002544C[2];
                func_80012584(6);
                ST = 3;
                r = 2;
                break;
            case -1:
                func_80012584(1);
                r = 2;
                break;
            default:
                r = 2;
                break;
            }
            break;
        case 3:
            r = func_800123B0(6);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                D_80025444[0] = (D_8003849C > 1) << 1;
                func_80012584(2);
                ST = 4;
                break;
            }
            r = 3;
            break;
        case 4:
            r = func_800123B0(2);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                a = (D_8002544C[1] >> 4) * 10 + (D_8002544C[1] & 0xF);
                b = (D_8002544C[2] >> 4) * 10 + (D_8002544C[2] & 0xF);
                v = a * 60 + b;
                t = v >> 1;
                D_800384A0 = t / 60;
                D_800384A1 = t % 60;
                D_800384A0 = ((D_800384A0 / 10) << 4) | (D_800384A0 % 10);
                D_800384A1 = ((D_800384A1 / 10) << 4) | (D_800384A0 % 10);
                func_80012584(0xC);
                ST = 5;
                break;
            }
            r = 7;
            break;
        case 5:
            r = func_800123B0(0xC);
            switch (r) {
            case -1:
                if (!(D_8002544C[0] & 1)) {
                    ST = 1;
                    goto end;
                }
                if (D_8002544C[1] & 0x40) {
                    r = 5;
                    D_80025444[0] = D_800384A0;
                    D_80025444[1] = D_800384A1;
                    D_80025444[2] = 0;
                    func_80012584(3);
                    ST = 7;
                }
                goto end;
            case -2:
                func_80012584(0);
                ST = 0x11;
                r = -1;
                goto end;
            case 0:
                break;
            case 1:
                func_80012584(0xD);
                ST = 6;
                break;
            }
            r = 5;
            break;
        case 6:
            r = func_800123B0(0xD);
            switch (r) {
            case -1:
                func_80012674();
                goto end;
            case -2:
                func_80012584(0);
                ST = 0x11;
                r = -1;
                goto end;
            case 0:
                break;
            case 1:
                D_80025444[0] = D_800384A0;
                D_80025444[1] = D_800384A1;
                D_80025444[2] = 0;
                func_80012584(3);
                ST = 7;
                break;
            }
            r = 6;
            break;
        case 7:
            r = func_800123B0(3);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                D_80025444[0] = 1;
                func_80012584(5);
                ST = 8;
                break;
            }
            r = 7;
            break;
        case 8:
            r = func_800123B0(5);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                D_80038498 = VSync(-1);
                ST = 9;
                break;
            }
            r = 8;
            break;
        case 9:
            if (VSync(-1) > D_80038498 + 3) {
                func_80012584(4);
                ST = 10;
            }
            r = 9;
            break;
        case 10:
            r = func_800123B0(4);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                func_80012584(7);
                ST = 11;
                break;
            }
            r = 10;
            break;
        case 11:
            r = func_800123B0(7);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                func_80012584(8);
                ST = 12;
                break;
            }
            r = 11;
            break;
        case 12:
            r = func_800123B0(8);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                D_80025444[0] = 4;
                func_80012584(9);
                ST = 13;
                break;
            }
            r = 12;
            break;
        case 13:
            r = func_800123B0(9);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                D_80038498 = VSync(-1);
                ST = 14;
                break;
            }
            r = 13;
            break;
        case 14:
            if (VSync(-1) > D_80038498 + 200) {
                D_80025444[0] = 5;
                func_80012584(10);
                ST = 15;
            }
            r = 14;
            break;
        case 15:
            r = func_800123B0(10);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                if (D_8002544C[1] != 0) {
                    func_80012584(0);
                    ST = 16;
                } else {
                    D_80038498 = VSync(-1);
                    ST = 0x13;
                }
                break;
            }
            r = 15;
            break;
        case 16:
            r = func_800123B0(0);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                func_80012674();
                break;
            }
            r = 16;
            break;
        case 17:
            r = func_800123B0(0);
            switch (r) {
            case -1:
                ST = 1;
                goto end;
            case 1:
                ST = 1;
                r = 16;
                break;
            case 0:
                r = 16;
                break;
            case -2:
                func_80012584(0);
                r = 16;
                break;
            default:
                r = 16;
                break;
            }
            break;
        case 18:
            r = func_800123B0(0xB);
            switch (r) {
            FAIL
            case 0:
                break;
            case 1:
                ST = 0;
                break;
            }
            r = 18;
            break;
        case 19:
            if (VSync(-1) > D_80038498 + 10) {
                func_80012584(0xB);
                ST = 0x12;
            }
            r = 19;
            break;
        case 0:
            r = 0;
            break;
        }
    }
end:
    if (arg0 == 0 && r != 0) {
        goto top;
    }
    return r;
}
