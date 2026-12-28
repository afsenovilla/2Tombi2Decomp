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
extern int D_800268D8;
extern int D_800268E4;
extern int D_80026BEC;
extern CdlFILE D_80039EE0[64];
extern char D_800107E4[], D_80010800[], D_80010818[], D_80010834[], D_80010854[], D_80010860[];
s32 func_8001B074(void);
s32 func_8001B338(s32 parent, char *name);
s32 func_8001B3DC(s32 dir);
s32 func_8001B054(char *a, char *b);

CdlFILE *CdSearchFile(CdlFILE *fp, char *name) {
    char buf[0x20];
    int parentDirNum;
    int i;
    char *pathPtr;
    char *nameEnd;
    u_char ch;

    if (D_80026BEC != D_800268E4) {
        if (func_8001B074() == 0) {
            return NULL;
        }
        D_80026BEC = D_800268E4;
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
        parentDirNum = func_8001B338(parentDirNum, buf);
        if (parentDirNum == -1) {
            buf[0] = '\0';
            break;
        }
    } while (++i < 8);
out:
    if (i >= 8) {
        if (D_800268D8 > 0) {
            printf(D_800107E4, name, i);
        }
        return NULL;
    }
    if (buf[0] == '\0') {
        if (D_800268D8 > 0) {
            printf(D_80010800, name);
        }
        return NULL;
    }
    *nameEnd = '\0';
    if (func_8001B3DC(parentDirNum) == 0) {
        if (D_800268D8 > 0) {
            printf(D_80010818);
        }
        return NULL;
    }
    if (D_800268D8 >= 2) {
        printf(D_80010834, buf);
    }
    for (i = 0; i < 64; i++) {
        if (D_80039EE0[i].name[0] == '\0') {
            break;
        }
        if (func_8001B054(D_80039EE0[i].name, buf)) {
            if (D_800268D8 >= 2) {
                printf(D_80010854, buf);
            }
            *fp = D_80039EE0[i];
            return &D_80039EE0[i];
        }
    }
    if (D_800268D8 > 0) {
        printf(D_80010860, buf);
    }
    return NULL;
}
