// CC gcc-2.7.2-loop4
// FLAGS -O2 -G0
// AS gnu
// Source: psyz (github.com/Xeeynamo/psyz, MIT) decomp/src/libcd/iso9660.c, function CdSearchFile.
#include "common.h"
#define char signed char
#undef char
typedef unsigned char u_char;
#define char signed char
typedef unsigned long u_long;
typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;
typedef struct {
    CdlLOC pos;
    u_long size;
    char name[16];
} CdlFILE;
extern int D_800ABFC4;
extern int D_800ABFD0;
extern int g_CachedIsoMediaGeneration;
extern CdlFILE D_80102768[64];
extern char D_8001C380[], D_8001C39C[], D_8001C3B4[], D_8001C3D0[], D_8001C3F0[], D_8001C3FC[];
s32 func_8008BBE8(void);
s32 func_8008BEAC(s32 parent, char *name);
s32 func_8008BF50(s32 dir);
s32 func_8008BBC8(char *a, char *b);

CdlFILE *CdSearchFile(CdlFILE *fp, char *name) {
    char buf[0x20];
    int parentDirNum;
    int i;
    char *pathPtr;
    char *nameEnd;
    u_char ch;

    if (g_CachedIsoMediaGeneration != D_800ABFD0) {
        if (func_8008BBE8() == 0) {
            return NULL;
        }
        g_CachedIsoMediaGeneration = D_800ABFD0;
    }
    if (*name != '\\') {
        return NULL;
    }
    buf[0] = '\0';
    __asm__ volatile("");
    parentDirNum = 1;
    pathPtr = name;
    i = 0;
    do {
        ch = *(volatile u_char *)pathPtr;
        nameEnd = buf;
        while (*pathPtr != '\\') {
            if (!ch) {
                goto out;
            }
            pathPtr++;
            *nameEnd++ = ch;
            ch = *(volatile u_char *)pathPtr;
        }
        if (!*pathPtr) {
            break;
        }
        pathPtr++;
        *nameEnd = '\0';
        parentDirNum = func_8008BEAC(parentDirNum, buf);
        if (parentDirNum == -1) {
            buf[0] = '\0';
            break;
        }
    } while (++i < 8);
out:
    if (i >= 8) {
        if (D_800ABFC4 > 0) {
            printf(D_8001C380, name, i);
        }
        return NULL;
    }
    if (buf[0] == '\0') {
        if (D_800ABFC4 > 0) {
            printf(D_8001C39C, name);
        }
        return NULL;
    }
    *nameEnd = '\0';
    if (func_8008BF50(parentDirNum) == 0) {
        if (D_800ABFC4 > 0) {
            printf(D_8001C3B4);
        }
        return NULL;
    }
    if (D_800ABFC4 >= 2) {
        printf(D_8001C3D0, buf);
    }
    for (i = 0; i < 64; i++) {
        if (D_80102768[i].name[0] == '\0') {
            break;
        }
        if (func_8008BBC8(D_80102768[i].name, buf)) {
            if (D_800ABFC4 >= 2) {
                printf(D_8001C3F0, buf);
            }
            *fp = D_80102768[i];
            return &D_80102768[i];
        }
    }
    if (D_800ABFC4 > 0) {
        printf(D_8001C3FC, buf);
    }
    return NULL;
}
