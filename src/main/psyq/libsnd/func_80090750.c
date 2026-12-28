// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/ssstart.c, function _SsStart (VERSION >= 41).
#include "common.h"

/* Sony's assembler (an old GNU as) expanded the `div` macro as div; bnez; nop; break 7; li at,-1; bne; lui at,0x8000;
   bne; nop; break 6; mflo. Today's GNU as puts the div in the first branch's delay slot: redefine the macro (it
   purges itself to reach the real instruction, then defines itself again). */
__asm__(".macro olddiv_def\n.macro div rd, rs, rt\n.purgem div\n.set push\n.set noreorder\n.set noat\n"
        "div $0,\\rs,\\rt\nbnez \\rt,1f\nnop\nbreak 7\n1:\nli $1,-1\nbne \\rt,$1,2f\nlui $1,0x8000\n"
        "bne \\rs,$1,2f\nnop\nbreak 6\n2:\nmflo \\rd\n.set pop\nolddiv_def\n.endm\n.endm\nolddiv_def");

struct SndSeqTickEnv {
    s32 tick_mode;
    s32 manual_tick;
    void (*tick_cb)(void);
    void (*vsync_cb)();
    char vsync_tick;
    char unk11;
    char alarm_tick;
    u8 unk13;
};
extern struct SndSeqTickEnv D_800AC424; /* _snd_seq_tick_env */
void func_800909C0(void); /* _SsTrapIntrVSync */
void func_80090A0C(void); /* _SsSeqCalledTbyT_1per2 */
void EnterCriticalSection();
void ExitCriticalSection();
void VSyncCallback();
void ResetRCnt();
void SetRCnt();
void *InterruptCallback();

void func_80090750(int use_vsync) {
    unsigned short rcnt_target;
    int wait;
    int rcnt_spec;
    int alarm_tick;
    void (*cb)(void);
    void (*prevCb)(void);
    struct SndSeqTickEnv* env = &D_800AC424;
    wait = 999;
    do {
        wait--;
    } while (wait >= 0);
    D_800AC424.vsync_tick = 0;
    D_800AC424.alarm_tick = 6;
    D_800AC424.unk11 = 0;
    D_800AC424.vsync_cb = 0;
    rcnt_spec = 0xF2000002;
    rcnt_target = 17640;
    switch (D_800AC424.tick_mode) {
    case 0 :
        D_800AC424.alarm_tick = 127;
        return;
    case 5 :
        D_800AC424.alarm_tick = 0;
        if (use_vsync == 0) {
            D_800AC424.vsync_tick = 1;
        } else {
            rcnt_spec = 0xF2000003;
            rcnt_target = 1;
        }
        break;
    case 3 :
        rcnt_target = 35280;
        break;
    case 2 :
        break;
    default:
        if (D_800AC424.manual_tick) {
            return;
        }
        if (D_800AC424.tick_mode < 70) {
            rcnt_target = 2116800 / D_800AC424.tick_mode;
            D_800AC424.unk11++;
        } else {
            rcnt_target = 4233600 / D_800AC424.tick_mode;
        }
        break;
    }
    if (D_800AC424.vsync_tick) {
        EnterCriticalSection();
        VSyncCallback(D_800AC424.tick_cb);
    } else {
        EnterCriticalSection();
        ResetRCnt(rcnt_spec);
        SetRCnt(rcnt_spec, rcnt_target, 0x1000);
        alarm_tick = D_800AC424.alarm_tick;
        if (alarm_tick == 0) {
            prevCb = InterruptCallback(0, 0);
            cb = func_800909C0;
            alarm_tick = D_800AC424.alarm_tick;
            D_800AC424.vsync_cb = prevCb;
        } else {
            cb = func_80090A0C;
            if (D_800AC424.unk11 == 0) {
                cb = D_800AC424.tick_cb;
            }
        }
        InterruptCallback(alarm_tick, cb);
    }
    ExitCriticalSection();
}
