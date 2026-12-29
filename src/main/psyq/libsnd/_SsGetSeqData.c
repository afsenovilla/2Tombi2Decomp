// CC gcc-2.8.1-nocse-scr-nop
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (MIT) src/snd/midiread.c _SsGetSeqData (VERSION >= 40), with this project's SeqStruct offsets.
// x281nocse-scr-nop: gcc-2.8.1-nocse with local-alloc assigning SCRATCH operands in place (gcc 2.7.2 form) and
// sched keeping no-op moves after reload (/tmp/r65/a/mkscr.py, mknop.py); x281nocse-nop matches too.
#include "common.h"
typedef struct {
    u8 *seq_ptr;
    u8 pad4[0x10 - 4];
    u8 *unk10;
    u8 pad14[2];
    u8 running_status;
    u8 channel_idx;
    u8 pad18[0x90 - 0x18];
    s32 delta_value;
    s32 unk94;
    u32 flags;
    u8 pad9C[0xB0 - 0x9C];
} Seq;
typedef struct {
    void (*noteon)();
    void (*programchange)();
    void (*pitchbend)();
    void (*metaevent)();
    void (*control[13])();
} SsFCallTable;
extern Seq *D_80104C30[];
extern SsFCallTable D_80104B90;
s32 _SsReadDeltaValue(s16, s16);
void _SsSeqGetEof(s16, s16, u8);
int _SsGetSeqData(s16 access_num, s16 seq_num) {
    Seq *score = *(D_80104C30 + access_num) + seq_num;
    s32 data;
    s32 velocity;
    int ret;

    ret = 0;
    data = *score->seq_ptr++;
    if (((*(D_80104C30 + access_num) + seq_num)->flags & 0x401) == 0x401 && score->seq_ptr == score->unk10 + 1) {
        _SsSeqGetEof(access_num, seq_num, score->unk10[1]);
        return -1;
    }
    if (data & 0x80) {
        score->channel_idx = data & 0xF;
        switch (data & 0xF0) {
        case 0x90:
            score->running_status = 0x90;
            data = *score->seq_ptr++;
            velocity = *score->seq_ptr++;
            score->delta_value = _SsReadDeltaValue(access_num, seq_num);
            D_80104B90.noteon(access_num, seq_num, data, velocity);
            break;
        case 0xB0:
            score->running_status = 0xB0;
            D_80104B90.control[0](access_num, seq_num, *score->seq_ptr++);
            break;
        case 0xC0:
            score->running_status = 0xC0;
            D_80104B90.programchange(access_num, seq_num, *score->seq_ptr++);
            break;
        case 0xE0:
            score->running_status = 0xE0;
            score->seq_ptr++;
            D_80104B90.pitchbend(access_num, seq_num);
            break;
        case 0xF0:
            score->running_status = 0xFF;
            {
                register s32 d __asm__("$6");
                register u8 d8 __asm__("$6");
                d8 = *score->seq_ptr++;
                d = d8;
                if (d == 0x2F) {
                    ret = 1;
                    _SsSeqGetEof(access_num, seq_num, d);
                } else {
                    D_80104B90.metaevent(access_num, seq_num, d);
                }
            }
            break;
        }
    } else {
        __asm__("" : : "r"(data), "r"(data), "r"(data), "r"(data), "r"(data), "r"(data), "r"(data), "r"(data));
        switch (score->running_status) {
        case 0x90:
            velocity = *score->seq_ptr++;
            score->delta_value = _SsReadDeltaValue(access_num, seq_num);
            D_80104B90.noteon(access_num, seq_num, data, velocity);
            break;
        case 0xB0:
            D_80104B90.control[0](access_num, seq_num, data);
            break;
        case 0xC0:
            D_80104B90.programchange(access_num, seq_num, data);
            break;
        case 0xE0:
            D_80104B90.pitchbend(access_num, seq_num);
            break;
        case 0xFF:
            {
                register s32 d __asm__("$6");
                __asm__("" : "=r"(data) : "0"(data));
                d = data & 0xFF;
                if (d == 0x2F) {
                    ret = 1;
                    _SsSeqGetEof(access_num, seq_num, d);
                } else {
                    D_80104B90.metaevent(access_num, seq_num, d);
                }
            }
            break;
        }
    }
    return ret;
}
