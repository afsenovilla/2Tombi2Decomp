// CC gcc-2.8.1-nocse-loop2-scr-blk
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_key.c _SsVmKeyOn (VERSION 43), adapted to the Psy-Q 4.4 retail code.
#include "common.h"
typedef struct {
    u8 pad0[0x17];
    u8 channel;   /* 0x17 */
    u8 pad18[0x60 - 0x18];
    s16 vol[16];  /* 0x60 */
    u8 pad80[0xB0 - 0x80];
} Seq;
typedef struct {
    u8 tones;
    u8 mvol;
    u8 prior;
    u8 mode;
    u8 mpan;
    u8 pad5[11];
} ProgAtr_t;
typedef struct {
    u8 prior;
    u8 mode;
    u8 vol;
    u8 pan;
    u8 center;
    u8 shift;
    u8 pad6[26];
} VagAtr_t;
typedef struct {
    u8 pad0[0x12];
    u16 ps;
} VabHdr_t;
typedef struct {
    s16 vag_idx;    /* 0x00 */
    s16 unk2;       /* 0x02 */
    u8 pad4[4];
    s16 voll;       /* 0x08 */
    s8 pan;       /* 0x0A */
    u8 padB;
    s16 channel;    /* 0x0C */
    u16 note;       /* 0x0E */
    s16 seq_sep_no; /* 0x10 */
    s16 fake_program; /* 0x12 */
    s16 prog;       /* 0x14 */
    s16 tone;       /* 0x16 */
    s16 vabId;      /* 0x18 */
    s16 priority;   /* 0x1A */
    u8 pad1C;
    u8 unk1D;       /* 0x1D */
    u8 pad1E[0x36 - 0x1E];
    s16 unk36;      /* 0x36 */
} SpuVoice;
typedef struct {
    s8 prog_tones;   /* 0x00 CF8 */
    s8 vabId;        /* 0x01 */
    s8 note;         /* 0x02 */
    s8 fine;         /* 0x03 */
    s8 volume;       /* 0x04 */
    s8 pan;          /* 0x05 */
    s8 unk6;
    s8 fake_program; /* 0x07 */
    s8 unk8;
    s8 unk9;
    s8 mvol;         /* 0x0A */
    s8 mpan;         /* 0x0B */
    s8 tone;         /* 0x0C */
    s8 tone_vol;     /* 0x0D */
    s8 tone_pan;     /* 0x0E */
    s8 tone_prior;   /* 0x0F */
    s8 tone_center;  /* 0x10 */
    s8 tone_shift;   /* 0x11 */
    s8 tone_mode;    /* 0x12 */
    s8 unk13;
    s16 seq_sep_no;    /* 0x14 */
    s16 tone_vag_idx;  /* 0x16 */
    s16 voice;         /* 0x18 */
} svm_cur_t;
extern Seq *D_80104C30[];
extern ProgAtr_t *D_80105CDC;
extern VabHdr_t *D_80105CE4;
extern VagAtr_t *D_80105CE8;
extern s8 D_80105CEC;
extern svm_cur_t D_80105CF8;
extern SpuVoice D_801054C8[];
#define _ss_score D_80104C30
#define _svm_pg D_80105CDC
#define _svm_vh D_80105CE4
#define _svm_tn D_80105CE8
#define _SsVmMaxVoice D_80105CEC
#define _svm_cur D_80105CF8
#define _svm_voice D_801054C8

s32 _SsVmKeyOn(s16 seq_sep, s16 vabId, s16 prog, u16 note, u16 vol_, u16 pan_) {
    s32 voll = vol_;
    s32 pan = pan_;
    s32 one;
    u8 vagIdx[0x80];
    s8 toneIdx[0x80];
    Seq *score;
    u8 i;
    s32 ret;
    u16 tone;
    u8 vagCount;

    { int off = (seq_sep & 0xFF) * 4; score = *(Seq **)((char *)_ss_score + off) + ((seq_sep & 0xFF00) >> 8); }
    ret = 0;
    if (_SsVmVSetUp(vabId, prog)) {
        return -1;
    }
    _svm_cur.seq_sep_no = seq_sep;
    _svm_cur.note = note;
    _svm_cur.fine = 0;
    if (seq_sep == 0x21) {
        _svm_cur.volume = voll;
    } else {
        _svm_cur.volume = ({ int o2 = score->channel * 2; (voll * *(s16 *)((char *)score->vol + o2)) / 127; });
    }
    _svm_cur.pan = pan;
    _svm_cur.mvol = _svm_pg[prog].mvol;
    _svm_cur.mpan = _svm_pg[prog].mpan;
    _svm_cur.prog_tones = _svm_pg[prog].tones;
    if (_svm_cur.fake_program >= _svm_vh->ps) {
        return -1;
    }
    if (voll == 0) {
        ret = _SsVmKeyOff(seq_sep, vabId, prog, note);
    } else {
        vagCount = _SsVmSelectToneAndVag(toneIdx, vagIdx);
        one = 1;
        for (i = 0; i < vagCount; i++) {
            _svm_cur.tone_vag_idx = vagIdx[i];
            _svm_cur.tone = toneIdx[i];
            tone = _svm_cur.tone + _svm_cur.fake_program * 16;
            _svm_cur.tone_prior = _svm_tn[tone].prior;
            _svm_cur.tone_vol = _svm_tn[tone].vol;
            _svm_cur.tone_pan = _svm_tn[tone].pan;
            _svm_cur.tone_center = _svm_tn[tone].center;
            _svm_cur.tone_shift = _svm_tn[tone].shift;
            _svm_cur.tone_mode = _svm_tn[tone].mode;
            _svm_cur.voice = (u8)_SsVmAlloc(0);
            if (_svm_cur.voice < _SsVmMaxVoice) {
                _svm_voice[_svm_cur.voice].unk1D = one;
                _svm_voice[_svm_cur.voice].unk2 = 0;
                _svm_voice[_svm_cur.voice].seq_sep_no = seq_sep;
                _svm_voice[_svm_cur.voice].vabId = _svm_cur.vabId;
                _svm_voice[_svm_cur.voice].fake_program = _svm_cur.fake_program;
                _svm_voice[_svm_cur.voice].prog = prog;
                if (seq_sep != 0x21) {
                    _svm_voice[_svm_cur.voice].voll = voll;
                    _svm_voice[_svm_cur.voice].channel = score->channel;
                }
                _svm_voice[_svm_cur.voice].pan = pan;
                _svm_voice[_svm_cur.voice].unk36 = _svm_cur.volume;
                _svm_voice[_svm_cur.voice].tone = _svm_cur.tone;
                _svm_voice[_svm_cur.voice].note = note;
                _svm_voice[_svm_cur.voice].priority = _svm_cur.tone_prior;
                _svm_voice[_svm_cur.voice].vag_idx = _svm_cur.tone_vag_idx;
                _SsVmDoAllocate();
                if (_svm_cur.tone_vag_idx == 0xFF) {
                    vmNoiseOn((u8)_svm_cur.voice);
                } else {
                    _SsVmKeyOnNow(vagCount, note2pitch() & 0xFFFF);
                }
                ret |= one << _svm_cur.voice;
            } else {
                ret = -1;
            }
        }
    }
    return ret;
}
