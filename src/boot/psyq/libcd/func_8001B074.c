// CC gcc-2.7.2-loop4
// FLAGS -O2 -G0
// AS gnu
#include "common.h"
typedef unsigned char u_char;
typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;
typedef union {
    int addr;
    CdlLOC i;
} LBA;
typedef struct {
    int num;
    int parentNum;
    LBA lba;
    char name[0x20];
} CdlDIR;
typedef struct {
    unsigned char _unused0;
    char id[5];
    unsigned char _unused[0x86];
    LBA pathTableLBA;
} IsoPVD;
extern int D_800268D8;
extern int D_80026BE8;
extern CdlDIR D_8003A4E0[128];
extern unsigned char D_8003BAE0[0x800];
extern char D_80010870[], D_8001089C[], D_800108A4[], D_800108D4[], D_800108F8[], D_80010918[], D_8001092C[];
int func_8001B678(int n_sectors, int sector_no, unsigned char *ptr);

s32 func_8001B074(void) {
    LBA pathTableLBA;
    unsigned char *pathTablePtr;
    int i;
    unsigned char *buf;

    if (func_8001B678(1, 0x10, D_8003BAE0) != 1) {
        if (D_800268D8 > 0) {
            printf(D_80010870);
        }
        return 0;
    }
    buf = D_8003BAE0;
    if (strncmp(((IsoPVD *)buf)->id, D_8001089C, 5) != 0) {
        if (D_800268D8 > 0) {
            printf(D_800108A4);
        }
        return 0;
    }
    __asm__("" : "=r"(buf) : "0"(buf));
    (&pathTableLBA)->i = ((IsoPVD *)buf)->pathTableLBA.i;
    if (func_8001B678(1, pathTableLBA.addr, buf) != 1) {
        if (D_800268D8 > 0) {
            printf(D_800108D4, pathTableLBA.addr);
        }
        return 0;
    }
    if (D_800268D8 > 1) {
        printf(D_800108F8);
    }
    do {
        i = 0;
        pathTablePtr = buf;
        while (pathTablePtr < buf + 0x800) {
            if (pathTablePtr[0] == 0) {
                break;
            }
            do {
                D_8003A4E0[i].lba.i = ((LBA *)(&pathTablePtr[2]))->i;
            } while (0);
            { char *dst = D_8003A4E0[i].name; //P
            D_8003A4E0[i].parentNum = pathTablePtr[6]; //P
            D_8003A4E0[i].num = i + 1; //P
            memcpy(dst, &pathTablePtr[8], pathTablePtr[0]); }
            D_8003A4E0[i].name[pathTablePtr[0]] = '\0';
            pathTablePtr += 8 + pathTablePtr[0] + pathTablePtr[0] % 2;
            if (D_800268D8 > 1) {
                printf(D_80010918, D_8003A4E0[i].lba.addr, D_8003A4E0[i].num,
                       D_8003A4E0[i].parentNum, D_8003A4E0[i].name);
            }
            if (++i >= 128) {
                break;
            }
        }
        if (i < 128) {
            D_8003A4E0[i].parentNum = 0;
        }
    } while (0);

    D_80026BE8 = 0;
    if (D_800268D8 > 1) {
        printf(D_8001092C, i);
    }
    return 1;
}
