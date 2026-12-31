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
extern int D_800ABFC4;
extern int g_CachedIsoDirectoryId_int;
extern CdlDIR D_80102D68[128];
extern unsigned char D_80104368[0x800];
extern char D_8001C40C[], D_8001C438[], D_8001C440[], D_8001C470[], D_8001C494[], D_8001C4B4[], D_8001C4C8[];
int func_8008C1EC(int n_sectors, int sector_no, unsigned char *ptr);

s32 func_8008BBE8(void) {
    LBA pathTableLBA;
    unsigned char *pathTablePtr;
    int i;
    unsigned char *buf;

    if (func_8008C1EC(1, 0x10, D_80104368) != 1) {
        if (D_800ABFC4 > 0) {
            printf(D_8001C40C);
        }
        return 0;
    }
    buf = D_80104368;
    if (strncmp(((IsoPVD *)buf)->id, D_8001C438, 5) != 0) {
        if (D_800ABFC4 > 0) {
            printf(D_8001C440);
        }
        return 0;
    }
    __asm__("" : "=r"(buf) : "0"(buf));
    (&pathTableLBA)->i = ((IsoPVD *)buf)->pathTableLBA.i;
    if (func_8008C1EC(1, pathTableLBA.addr, buf) != 1) {
        if (D_800ABFC4 > 0) {
            printf(D_8001C470, pathTableLBA.addr);
        }
        return 0;
    }
    if (D_800ABFC4 > 1) {
        printf(D_8001C494);
    }
    do {
        i = 0;
        pathTablePtr = buf;
        while (pathTablePtr < buf + 0x800) {
            if (pathTablePtr[0] == 0) {
                break;
            }
            do {
                D_80102D68[i].lba.i = ((LBA *)(&pathTablePtr[2]))->i;
            } while (0);
            { char *dst = D_80102D68[i].name; //P
            D_80102D68[i].parentNum = pathTablePtr[6]; //P
            D_80102D68[i].num = i + 1; //P
            memcpy(dst, &pathTablePtr[8], pathTablePtr[0]); }
            D_80102D68[i].name[pathTablePtr[0]] = '\0';
            pathTablePtr += 8 + pathTablePtr[0] + pathTablePtr[0] % 2;
            if (D_800ABFC4 > 1) {
                printf(D_8001C4B4, D_80102D68[i].lba.addr, D_80102D68[i].num,
                       D_80102D68[i].parentNum, D_80102D68[i].name);
            }
            if (++i >= 128) {
                break;
            }
        }
        if (i < 128) {
            D_80102D68[i].parentNum = 0;
        }
    } while (0);

    g_CachedIsoDirectoryId_int = 0;
    if (D_800ABFC4 > 1) {
        printf(D_8001C4C8, i);
    }
    return 1;
}
