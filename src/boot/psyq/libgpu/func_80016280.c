// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
#include "common.h"
typedef struct {
    u32 vert, nvert, norm, nnorm, prim, nprim, scale;
} TmdObj;
typedef struct {
    u32 id;
    u32 flags;
    u32 nobj;
    TmdObj obj[1];
} TMD;
extern char D_8001038C[];
extern char D_800103A0[];
extern char D_800103C8[];
extern char D_800103E0[];
extern char D_800103F8[];
int GetGraphDebug(void);
int printf(const char *, ...);

int func_80016280(TMD *tmd, int objid, u32 **t_prim, u32 **v_ofs, u32 **n_ofs) {
    TmdObj *obj;
    {
        int d = GetGraphDebug();
        obj = tmd->obj;
        if (d == 2) {
            printf(D_8001038C);
        }
    }
    if (GetGraphDebug() == 2) {
        /* four nested loops: weight objid's refs so it outranks obj in global alloc */
        do {
            do {
                do {
                    do {
                        printf(D_800103A0, tmd->id, tmd->flags, tmd->nobj, objid);
                    } while (0);
                } while (0);
            } while (0);
        } while (0);
    }
    if (GetGraphDebug() == 2) {
        printf(D_800103C8, obj[objid].vert, obj[objid].nvert);
    }
    if (GetGraphDebug() == 2) {
        printf(D_800103E0, obj[objid].norm, obj[objid].nnorm);
    }
    if (GetGraphDebug() == 2) {
        printf(D_800103F8, obj[objid].prim, obj[objid].nprim);
    }
    *v_ofs = (u32 *)((u8 *)obj + obj[objid].vert);
    *n_ofs = (u32 *)((u8 *)obj + obj[objid].norm);
    *t_prim = (u32 *)((u8 *)obj + obj[objid].prim);
    return obj[objid].nprim;
}
