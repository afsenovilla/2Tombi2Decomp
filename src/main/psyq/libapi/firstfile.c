// CC gcc-2.7.2-psx
// FLAGS -O2 -G0
// AS gnu
// Source: psy-q-decomp src/api/gnu/first.c (MIT), helpers inlined as in psx_tomba's func_8005B668 (MIT).
#include "common.h"
typedef struct {
    char* name;
    s32 pad[12];
    s32 (*firstfile)();
    s32 pad2[6];
} DevEntry;
extern s32 (*D_80100AB0)();
extern signed char D_80100AB8[];
#define DEV_TABLE (*(DevEntry**)0x150)
#define DEV_SIZE (*(u32*)0x154)
s32 func_80080ADC();
s32 firstfile2();
s32 strcmp();

s32 firstfile(signed char* name, void* dir)
{
    signed char* s;
    signed char* p;
    DevEntry* dev;
    DevEntry* end;
    DevEntry* tmp;
    s32 found;

    s = name;
    p = D_80100AB8;
    while (*s >= ';') {
        *p++ = *s++;
    }
    *p = 0;

    dev = DEV_TABLE;
    tmp = dev + DEV_SIZE / sizeof(DevEntry);
    if (dev < tmp) {
        end = tmp;
        do {
            if (dev->name != NULL && strcmp(dev->name, D_80100AB8) == 0) {
                D_80100AB0 = dev->firstfile;
                found = 1;
                goto done;
            }
            dev++;
        } while (dev < end);
    }
    found = 0;
done:
    if (!found) {
        return 0;
    }
    dev = DEV_TABLE;
    tmp = dev + DEV_SIZE / sizeof(DevEntry);
    if (dev < tmp) {
        end = tmp;
        do {
            if (dev->name != NULL && strcmp(dev->name, D_80100AB8) == 0) {
                dev->firstfile = func_80080ADC;
                break;
            }
            dev++;
        } while (dev < end);
    }
    return firstfile2(name, dir);
}
