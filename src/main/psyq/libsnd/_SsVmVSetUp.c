// CC gcc-2.8.1-psx
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// RETURN sony thread
// Source: psyz (github.com/Xeeynamo/psyz, MIT) decomp/src/libsnd/vm_vsu.c, function _SsVmVSetUp.
#include "common.h"
typedef struct {
    u8 pad0;
    s8 vabId;
    u8 pad2[4];
    s8 prog;
    s8 fake_program;
} svm_cur_t;
typedef struct {
    u8 pad[8];
    u8 reserved1;
    u8 pad9[7];
} ProgAtr;
extern svm_cur_t D_80105CF8;
extern u8 D_80105D18[];
extern s16 D_80105CDA;
extern void *D_80105C50[];
extern ProgAtr *D_80105C10[];
extern void *D_80105C98[];
extern void *D_80105CE4;
extern ProgAtr *D_80105CDC;
extern void *D_80105CE8;

s32 _SsVmVSetUp(s16 vabId, s16 prog) {
    if (vabId < 0 || vabId >= 16) {
        goto fail;
    }
    if (D_80105D18[vabId] != 1) {
        goto fail;
    }
    if (prog >= D_80105CDA) {
    fail:
        return -1;
    }
    D_80105CE4 = D_80105C50[vabId];
    D_80105CDC = D_80105C10[vabId];
    D_80105CE8 = D_80105C98[vabId];
    D_80105CF8.vabId = vabId;
    D_80105CF8.prog = prog;
    D_80105CF8.fake_program = D_80105CDC[prog].reserved1;
    return 0;
}
