// CC gcc-2.8.1-fp66
// FLAGS -O2 -G0 -mno-split-addresses -fsigned-char
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vm_vol.c _SsVmSetVol (VERSION 43), adapted to the Psy-Q 4.4 retail code.
typedef struct VabHdr {          
	long           form;           
	long           ver;            
	long           id;             
	unsigned long  fsize;          
	unsigned short reserved0;      
	unsigned short ps;             
	unsigned short ts;             
	unsigned short vs;             
	unsigned char  mvol;           
	unsigned char  pan;            
	unsigned char  attr1;          
	unsigned char  attr2;          
	unsigned long  reserved1;      
} VabHdr;			 
typedef struct ProgAtr {         
	unsigned char tones;           
	unsigned char mvol;            
	unsigned char prior;           
	unsigned char mode;            
	unsigned char mpan;            
	char          reserved0;       
	short         attr;            
	unsigned long reserved1;       
	unsigned short reserved2;
	unsigned short reserved3;
} ProgAtr;			 
typedef struct VagAtr {          
	unsigned char  prior;          
	unsigned char  mode;           
	unsigned char  vol;            
	unsigned char  pan;            
	unsigned char  center;         
	unsigned char  shift;          
	unsigned char  min;            
	unsigned char  max;            
	unsigned char  vibW;           
	unsigned char  vibT;           
	unsigned char  porW;           
	unsigned char  porT;           
	unsigned char  pbmin;          
	unsigned char  pbmax;          
	unsigned char  reserved1;      
	unsigned char  reserved2;      
	unsigned short adsr1;          
	unsigned short adsr2;          
	short          prog;           
	short          vag;            
	short          reserved[4];    
} VagAtr;			 
typedef struct {
        unsigned short left;     
        unsigned short right;    
} SndVolume;
typedef void (*SsMarkCallbackProc)(short, short, short);
extern short SsVabOpen (unsigned char*, VabHdr*);
extern void  SsVabClose (short);          
extern short SsVabTransCompleted (short);
extern short SsVabOpenHead (unsigned char*, short);
extern short SsVabTransBody (unsigned char*, short);
extern short SsVabTransBodyPartly (unsigned char*, unsigned long, short);
extern short SsVabOpenHeadSticky (unsigned char*, short, unsigned long);
extern short SsVabTransfer (unsigned char *, unsigned char *, short, short);
extern void  SsInit (void);
extern void  SsInitHot (void);
extern void  SsQuit (void);
extern void  SsSetTableSize (char*, short, short);
extern void  SsSetTickMode (long);
extern int   SsSetTickCallback (void (*cb)());
extern void  SsStart (void);
extern void  SsStart2 (void);
extern void  SsEnd (void);
extern void  SsSeqCalledTbyT (void);           
extern short SsSeqOpen (unsigned long*, short); 
extern void  SsSeqPlay (short, char, short);    
extern void  SsSeqPause (short);                    
extern void  SsSeqReplay (short);                  
extern void  SsSeqStop (short);                   
extern void  SsSeqSetVol (short, short, short);  
extern void  SsSeqSetNext (short, short);             
extern void  SsSeqSetCrescendo (short, short, long); 
extern void  SsSeqSetDecrescendo (short, short, long); 
extern void  SsSeqSetRitardando (short, long, long);   
extern void  SsSeqSetAccelerando (short, long, long);  
extern void  SsSeqClose (short);                       
extern short SsSepOpen (unsigned long*, short, short);
extern void  SsSepPlay (short, short, char, short);
extern void  SsSepPause (short, short);
extern void  SsSepReplay (short, short);
extern void  SsSepStop (short, short);
extern void  SsSepSetVol (short, short, short, short);
extern void  SsSepSetCrescendo (short, short, short, long);
extern void  SsSepSetDecrescendo (short, short, short, long);
extern void  SsSepSetRitardando (short, short, long, long);   
extern void  SsSepSetAccelerando (short, short, long, long); 
extern void  SsSepClose (short);
extern long  SsVoKeyOn (long, long, unsigned short, unsigned short);
extern long  SsVoKeyOff (long, long);                
extern void  SsSetMVol (short, short);              
extern void  SsGetMVol (SndVolume*);             
extern void  SsSetRVol (short, short);             
extern void  SsGetRVol (SndVolume*);              
extern void  SsSetMute (char);                        
extern void  SsSetSerialAttr (char, char, char);     
extern char  SsGetSerialAttr (char, char);           
extern void  SsSetSerialVol (char, short, short);    
extern void  SsGetSerialVol (char, SndVolume*); 
extern void  SsSetNck (short);                         
extern short SsGetNck (void);                          
extern void  SsSetNoiseOn (short, short);    
extern void  SsSetNoiseOff (void);                     
extern void  SsSetMono (void);                         
extern void  SsSetStereo (void);                       
extern void  SsSetTempo (short, short, short);
extern void  SsSetLoop (short, short, short);
extern short SsIsEos (short, short);
extern void  SsPlayBack (short, short, short);
extern void  SsSetMarkCallback (short, short, SsMarkCallbackProc);
extern char  SsSetReservedVoice (char);
extern short SsUtKeyOn (short, short, short, short, short, short, short);
extern short SsUtKeyOff (short, short, short, short, short);
extern short SsUtKeyOnV (short voice, short vabId, short prog, short tone, short note, short fine, short voll, short volr);
extern short SsUtKeyOffV (short voice);
extern short SsUtPitchBend (short, short, short, short, short);
extern short SsUtChangePitch (short, short, short, short, short,
                              short, short);
extern short SsUtChangeADSR (short, short, short, short, 
                             unsigned short, unsigned short);
extern short SsUtSetVabHdr (short, VabHdr*);
extern short SsUtGetVabHdr (short, VabHdr*);
extern short SsUtSetProgAtr (short, short, ProgAtr*);
extern short SsUtGetProgAtr (short, short, ProgAtr*);
extern short SsUtSetVagAtr (short, short, short, VagAtr*);
extern short SsUtGetVagAtr (short, short, short, VagAtr*);
extern short SsUtSetDetVVol (short, short, short);
extern short SsUtGetDetVVol (short, short*, short*);
extern short SsUtSetVVol (short, short, short);
extern short SsUtGetVVol (short, short*, short*);
extern short SsUtAutoVol (short, short, short, short);
extern short SsUtAutoPan (short, short, short, short);
extern void  SsUtReverbOn (void);
extern void  SsUtReverbOff (void);
extern short SsUtSetReverbType (short);
extern short SsUtGetReverbType (void);
extern void  SsUtSetReverbDepth (short, short);
extern void  SsUtSetReverbFeedback (short);
extern void  SsUtSetReverbDelay (short);
extern void  SsUtAllKeyOff (short);
extern void  SsSetAutoKeyOffMode( short mode );
extern void  SsUtFlush( void );
extern short SsVabFakeHead (unsigned char*, short, unsigned long);
extern short SsVabFakeBody (short);
extern unsigned long SsUtGetVBaddrInSB (short);
extern long SsUtGetVagAddr( short vabId, short vagId );
extern unsigned long SsUtGetVagAddrFromTone(short vabId, short progId, short toneId);
extern void  SsSetNext (short, short, short, short);             
extern void SsSeqGetVol (short, short, short*, short*);
typedef struct {
    short left;	        
    short right;        
} SpuVolume;
typedef struct {
    unsigned short left;	 
    unsigned short right;        
} SpuVolume16;
typedef struct {
    unsigned long	voice;		 
    unsigned long	mask;		 
    SpuVolume		volume;		 
    SpuVolume		volmode;	 
    SpuVolume		volumex;	 
    unsigned short	pitch;		 
    unsigned short	note;		 
    unsigned short	sample_note;	 
    short		envx;		 
    unsigned long	addr;		 
    unsigned long	loop_addr;	 
    long		a_mode;		 
    long		s_mode;		 
    long		r_mode;		 
    unsigned short	ar;		 
    unsigned short	dr;		 
    unsigned short	sr;		 
    unsigned short	rr;		 
    unsigned short	sl;		 
    unsigned short	adsr1;		 
    unsigned short	adsr2;		 
} SpuVoiceAttr;
typedef struct {
    unsigned long	mask;	   
    long		mode;	   
    SpuVolume		depth;	   
    long                delay;	   
    long                feedback;  
} SpuReverbAttr;
typedef struct {
    short cd_left  [0x200 ];
    short cd_right [0x200 ];
    short voice1   [0x200 ];
    short voice3   [0x200 ];
} SpuDecodedData;
typedef SpuDecodedData SpuDecodeData;
typedef struct {
    SpuVolume	volume;		   
    long	reverb;		   
    long	mix;		   
} SpuExtAttr;
typedef struct {
    unsigned long	mask;	   
    SpuVolume		mvol;	   
    SpuVolume		mvolmode;  
    SpuVolume		mvolx;	   
    SpuExtAttr		cd;	   
    SpuExtAttr		ext;	   
} SpuCommonAttr;
typedef void (*SpuIRQCallbackProc)(void);
typedef void (*SpuTransferCallbackProc)(void);
extern void SpuInit (void);
extern void SpuInitHot (void);
extern void SpuStart (void);
extern void SpuQuit (void);
extern long SpuSetMute (long on_off);
extern long SpuGetMute (void);
extern long SpuSetNoiseClock (long n_clock);
extern long SpuGetNoiseClock (void);
extern unsigned long SpuSetNoiseVoice (long on_off, unsigned long voice_bit);
extern unsigned long SpuGetNoiseVoice (void);
extern long SpuSetReverb (long on_off);
extern long SpuGetReverb (void);
extern long SpuSetReverbModeParam (SpuReverbAttr *attr);
extern void SpuGetReverbModeParam (SpuReverbAttr *attr);
extern long SpuSetReverbDepth (SpuReverbAttr *attr);
extern long SpuReserveReverbWorkArea (long on_off);
extern long SpuIsReverbWorkAreaReserved (long on_off);
extern unsigned long SpuSetReverbVoice (long on_off, unsigned long voice_bit);
extern unsigned long SpuGetReverbVoice (void);
extern long SpuClearReverbWorkArea (long mode);
extern unsigned long SpuWrite (unsigned char *addr, unsigned long size);
extern unsigned long SpuWrite0 (unsigned long size);
extern unsigned long SpuRead (unsigned char *addr, unsigned long size);
extern long SpuSetTransferMode (long mode);
extern long SpuGetTransferMode (void);
extern unsigned long SpuSetTransferStartAddr (unsigned long addr);
extern unsigned long SpuGetTransferStartAddr (void);
extern unsigned long SpuWritePartly (unsigned char *addr, unsigned long size);
extern long SpuIsTransferCompleted (long flag);
extern SpuTransferCallbackProc SpuSetTransferCallback (SpuTransferCallbackProc func);
extern long SpuReadDecodedData (SpuDecodedData *d_data, long flag);
extern long SpuSetIRQ (long on_off);
extern long SpuGetIRQ (void);
extern unsigned long SpuSetIRQAddr (unsigned long);
extern unsigned long SpuGetIRQAddr (void);
extern SpuIRQCallbackProc SpuSetIRQCallback (SpuIRQCallbackProc);
extern void SpuSetVoiceAttr (SpuVoiceAttr *arg);
extern void SpuGetVoiceAttr (SpuVoiceAttr *arg);
extern void SpuSetKey (long on_off, unsigned long voice_bit);
extern void SpuSetKeyOnWithAttr (SpuVoiceAttr *attr);
extern long SpuGetKeyStatus (unsigned long voice_bit);
extern void SpuGetAllKeysStatus (char *status);
extern unsigned long SpuSetPitchLFOVoice (long on_off, unsigned long voice_bit);
extern unsigned long SpuGetPitchLFOVoice (void);
extern void SpuSetCommonAttr (SpuCommonAttr *attr);
extern void SpuGetCommonAttr (SpuCommonAttr *attr);
extern long SpuInitMalloc (long num, char *top);
extern long SpuMalloc (long size);
extern long SpuMallocWithStartAddr (unsigned long addr, long size);
extern void SpuFree (unsigned long addr);
extern long SpuRGetAllKeysStatus (long min_, long max_, char *status);
extern long SpuRSetVoiceAttr (long min_, long max_, SpuVoiceAttr *arg);
extern short SpuGetCurrentEnvelope (unsigned long arg);
typedef struct {
    char status;		 
    char pad1;			 
    char pad2;			 
    char pad3;			 
    long last_size;		 
    unsigned long buf_addr;	 
    unsigned long data_addr;	 
} SpuStVoiceAttr;
typedef struct {
    long size;			 
    SpuStVoiceAttr voice [24];
} SpuStEnv;
typedef void (*SpuStCallbackProc)(unsigned long, long);
extern SpuStEnv *SpuStInit (long);
extern long SpuStQuit (void);
extern long SpuStGetStatus (void);
extern unsigned long SpuStGetVoiceStatus (void);
extern long SpuStTransfer (long flag, unsigned long voice_bit);
extern SpuStCallbackProc SpuStSetPreparationFinishedCallback (SpuStCallbackProc func);
extern SpuStCallbackProc SpuStSetTransferFinishedCallback (SpuStCallbackProc func);
extern SpuStCallbackProc SpuStSetStreamFinishedCallback (SpuStCallbackProc func);
typedef char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long long int64_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;
typedef unsigned long u_long;
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef signed long long s64;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed char byte;
typedef enum { false, true } bool;
typedef union {
    s32 val;
    struct {
        s16 lo;
        s16 hi;
    } i;
} f32;
typedef void (*SndSsMarkCallbackProc)(short seq_no, short sep_no, short data);
typedef void (*sCb)();
typedef struct _SsFCALL {
    sCb noteon;
    sCb programchange;
    sCb pitchbend;
    sCb metaevent;
    sCb control[13 ];
    sCb ccentry[20 ];
} _SsFCALL;
struct Unk {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    u16 unk8;
    s16 unkA;
    s16 unkC;
    u16 unkE;
    s16 unk10;
};
typedef struct {
    u16 ar;
    u16 dr;
    u16 sl;
    u16 sr;
    u16 rr;
    s16 a_mode;
    s16 s_mode;
    s16 r_mode;
    s16 s_dir;
} SsAdsr;
struct SeqStruct {
      u8* seq_ptr;
      u8* read_pos;
      u8* next_sep_pos;
      u8* loop_pos;
      u32 unk10;
      u8 play_mode;
      u8 unk15;
      u8 running_status;
      u8 channel_idx;
      u8 unk18;
      u8 unk19;
      u8 fn_idx;
      u8 unk1B;
      u8 unk1C;
      u8 unk1D;
      u8 unk1E;
      u8 unk1F;
      char l_count;
      char unk21;
      char unk22;
      char unk23;
      char rhythm_n;
      char rhythm_d;
      char vab_id;
      u8 panpot[16];
      u8 programs[16];
      u8 unk47;
      short vol_l;
      short vol_r;
      s16 unk4C;
      s16 unk4E;
      s16 resolution;
      s16 unk52;
      s16 unk54;
      s16 unk56;
      u16 voll;
      u16 volr;
      s16 unk5C;
      s16 unk5E;
      short vol[16];
      s16 channel_mute;
      u8 unk82;
      u8 unk83;
      s32 unk84;
      s32 unk88;
      s32 tempo;
      s32 delta_value;
      u32 unk94;
      unsigned int flags;
      int v_time_l;
      int v_time_r;
      u32 unkA4;
      s32 unkA8;
      s32 unkAC;
};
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
struct SpuVoice {
    s16 vag_idx;
    s16 unk2;
    s16 unk04;
    u16 key_stat;
    s16 voll1;
    char pan;
    char unkb;
    s16 unkc;
    s16 note;
    s16 seq_sep_no;
    s16 fake_program;
    s16 prog;
    s16 tone;
    s16 vabId;
    s16 priority;
    u8 pad4[1];
    char unk1b;
    s16 auto_vol;
    s16 unk1e;
    s16 unk20;
    s16 unk22;
    s16 start_vol;
    s16 end_vol;
    s16 auto_pan;
    s16 unk2a;
    s16 unk2c;
    s16 unk2e;
    s16 start_pan;
    s16 end_pan;
    s16 unk36;
};
struct struct_svm {
    char prog_tones;
    char vabId;
    char note;
    char fine;
    char volume;
    char pan;
    char prog;
    char fake_program;
    char field_8_unknown;
    char field_0x9;
    char mvol;
    char mpan;
    char tone;
    char tone_vol;
    char tone_pan;
    char tone_prior;
    char tone_center;
    char tone_shift;
    u8 tone_mode;
    u8 pad;
    short seq_sep_no;
    short tone_vag_idx;
    short voice;
};
typedef struct tagSpuVoiceRegister {
    SpuVolume volume;
    u16 pitch;
    u16 addr;
    u16 adsr[2];
    u16 volumex;
    u16 loop_addr;
} SPU_VOICE_REG;
typedef struct tagSpuControl {
    SPU_VOICE_REG voice[24];
    SpuVolume main_vol;
    SpuVolume rev_vol;
    u16 key_on[2];
    u16 key_off[2];
    u16 chan_fm[2];
    u16 noise_mode[2];
    u16 rev_mode[2];
    u32 chan_on;
    u16 unk;
    u16 rev_work_addr;
    u16 irq_addr;
    u16 trans_addr;
    u16 trans_fifo;
    u16 spucnt;
    u16 data_trans;
    u16 spustat;
    SpuVolume cd_vol;
    SpuVolume ex_vol;
    SpuVolume main_volx;
    SpuVolume unk_vol;
    u16 rev_regs[32];
} SPU_RXX;
extern short D_80105CD8;
extern SpuReverbAttr _svm_rattr;
extern u8 _svm_vab_used[16 ];
extern char D_80105CEC;
extern unsigned long _snd_vmask;
extern u16 _svm_vab_count;
extern short kMaxPrograms;
extern struct struct_svm D_80105CF8;
extern s16 _svm_damper;
extern char _svm_auto_kof_mode;
extern VabHdr* _svm_vab_vh[16 ];
extern ProgAtr* _svm_vab_pg[16 ];
extern VagAtr* _svm_vab_tn[16 ];
extern unsigned _svm_vab_start[16 ];
extern s32 _svm_vab_total[16 ];
extern VabHdr* D_80105CE4;
extern ProgAtr* _svm_pg;
extern VagAtr* D_80105CE8;
extern u_long* _svm_vg;
extern _SsFCALL SsFCALL;
extern SndSsMarkCallbackProc _SsMarkCallback[32][16];
extern struct SeqStruct* D_80104C30[32];
extern u32 VBLANK_MINUS;
extern s32 _snd_openflag;
extern s16 _snd_seq_s_max;
extern s16 _snd_seq_t_max;
extern s32 _snd_ev_flag;
extern struct SndSeqTickEnv _snd_seq_tick_env;
extern SPU_RXX* _svm_sreg;
extern SPU_VOICE_REG D_80105A28[24 ];
extern unsigned char D_80105A08[24 ];
extern unsigned short _svm_okon1;
extern unsigned short _svm_okon2;
extern unsigned short _svm_okof1;
extern unsigned short _svm_onos1;
extern unsigned short _svm_onos2;
extern unsigned short _svm_okof2;
extern unsigned short _svm_orev1;
extern unsigned short _svm_orev2;
extern struct SpuVoice D_801054C8[24 ];
extern unsigned int _svm_envx_ptr;
extern int _svm_envx_hist[16];
extern void (*_autovol)();
extern void (*_autopan)();
extern s32 _svm_brr_start_addr[];
extern u8 spuVmMaxVoice;
void ResetCallback();
void SpuInit();
void SetAutoPan(short voice);
void SetAutoVol(short voice);
void SeAutoPan(short, short, short, short);
void SeAutoVol(short, short, short, short);
void Snd_SetPlayMode(s16, s16, char, s16);
long SpuIsTransferCompleted(long);
void SpuQuit(void);
void SpuSetCommonAttr(SpuCommonAttr* attr);
void _SsInit(void);
void _SsVmInit(char numVoices);
void _SsVmFlush(void);
void _SsSeqPlay(short seq_access_num, short arg1);
void _SsSndCrescendo(short seq_access_num, short arg1);
void _SsSndDecrescendo(short seq_access_num, short arg1);
void _SsSndPause(short seq_access_num, short arg1);
void _SsSndPlay(short seq_access_num, short arg1);
void _SsSndReplay(short seq_access_num, short arg1);
void _SsSndTempo(short seq_access_num, short arg1);
void _SsSndStop(short seq_access_num, short arg1);
void _SsUtResolveADSR(u16 adsr1, u16 adsr2, SsAdsr* adsr);
void _SsUtBuildADSR(SsAdsr* adsr, u16* adsr1, u16* adsr2);
void _SsVmSeqKeyOff(s16 seq_sep_num);
short _SsVmSetSeqVol(
    short seq_sep_no, unsigned short voll, unsigned short volr, short arg3);
short _SsVmGetSeqVol(short seq_sep_no, short* voll, short* volr);
void _spu_setInTransfer(s32);
void vmNoiseOn2(u8 arg0, u16 arg1, u16 arg2, u16 arg3, u16 arg4);
void _SsSndSetVolData(
    short sep_access_num, short seq_num, short vol, int v_time);
void _SsVmDamperOff(void);
int _SsInitSoundSep(short flag, short i, short vab_id, unsigned long* addr);
short _SsInitSoundSeq(short seq_no, short vab_id, u8* addr);
int _SsReadDeltaValue(short seq_access_num, short seq_num);
unsigned char _SsVmAlloc(short voice);
void vmNoiseOn(unsigned char voice);
void vmNoiseOff(unsigned char voice);
unsigned short note2pitch2(unsigned short note, unsigned short fine);
void _SsVmKeyOnNow(unsigned short vagCount, unsigned short pitch);
int _SsVmVSetUp(short vabId, short prog);
void _SsVmDoAllocate(void);
void _SsNoteOn(short a0, short a1, unsigned char a2, unsigned char a3);
void _SsSetProgramChange(short a0, short a1, unsigned char a2);
void _SsGetMetaEvent(short a0, short a1, unsigned char a2);
void _SsSetPitchBend(short a0, short a1);
void _SsSetControlChange(short a0, short a1, unsigned char a2);
void _SsContBankChange(short a0, short a1);
void _SsContDataEntry(short a0, short a1, unsigned char a2);
void _SsContMainVol(short a0, short a1, unsigned char a2);
void _SsContPanpot(short a0, short a1, unsigned char a2);
void _SsContExpression(short a0, short a1, unsigned char a2);
void _SsContDamper(short a0, short a1, unsigned char a2);
void _SsContExternal(short a0, short a1, unsigned char a2);
void _SsContNrpn1(short a0, short a1, unsigned char a2);
void _SsContNrpn2(short a0, short a1, unsigned char a2);
void _SsContRpn1(short a0, short a1, unsigned char a2);
void _SsContRpn2(short a0, short a1, unsigned char a2);
void _SsContResetAll(short a0, short a1);
void _SsVmNoiseOn(unsigned short voll, unsigned short volr);
void _SsVmNoiseOff(void);
short _hdr_SsVmSetVol (short seq_sep_no, short vabId, short prog, unsigned short voll, unsigned short volr);
int _SsVmKeyOn(short seq_sep_no, short vabId, short prog, unsigned short note, unsigned short voll, unsigned short volr);
int _SsVmKeyOff(short seq_sep_no, short vabId, short prog, unsigned short note);
int _SsVmSeKeyOn(short vabId, short prog, unsigned short note, long pitch, unsigned short voll, unsigned short volr);
int _SsVmSeKeyOff(short vabId, short prog, unsigned short note, long pitch);
int _SsVmPitchBend(short seq_sep_no, short vabId, short prog, short pitch);
int _SsVmSetProgVol(short vabId, short prog, unsigned char vol);
int _SsVmGetProgVol(short vabId, short prog);
int _SsVmSetProgPan(short vabId, short prog, unsigned char pan);
int _SsVmGetProgPan(short vabId, short prog);
short _SsVmGetSeqLVol(short seq_sep_no);
short _SsVmGetSeqRVol(short seq_sep_no);
void _SsVmDamperOn(void);
short _SsVmPBVoice(short voice, short seq_sep_no, short vabId, short prog, unsigned short pbend);
void _SsSetNrpnVabAttr0(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr1(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr2(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr3(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr4(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr5(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr6(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr7(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr8(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr9(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr10(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr11(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr12(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr13(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr14(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr15(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr16(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr17(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr18(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
void _SsSetNrpnVabAttr19(
    short a0, short a1, short a2, VagAtr a3, short a4, unsigned char a5);
typedef struct { char pad[0x60]; short v; } Seq2;
extern s32 D_800AC3F4;
int _SsVmSetVol(short seq_sep_no, short vabId, short prog, u16 vol, u16 pan_) {
    int pan = pan_;
    struct SeqStruct* score;
    int count;
    short i;
    int v;
    int vol_scaled;
    int tone;
    unsigned voll_t, volr_t;
    unsigned voll, volr;
    u8 p;
    count = 0;
    { int off = (seq_sep_no & 0xFF) * 4;
      score = &(*(struct SeqStruct **)((char *)D_80104C30 + off))[(seq_sep_no & 0xFF00) >> 8]; }
    _SsVmVSetUp(vabId, prog);
    D_80105CF8.seq_sep_no = seq_sep_no;
    if (pan == 0) {
        pan = 1;
    }
    if (vol == 0) {
        vol = 1;
    }
    for (i = 0; i < D_80105CEC; i++) {
        int one = 1;
        if (!(D_800AC3F4 & (one << i)) && D_801054C8[i].seq_sep_no == seq_sep_no && D_801054C8[i].prog == prog &&
            D_801054C8[i].vabId == vabId) {
            { Seq2 *q = (Seq2 *)(score->channel_idx * 2 + (int)score);
            __asm__("" : : "r"(q));
            if (q->v != vol && q->v == 0) {
                q->v = 1;
            } }
            v = D_801054C8[i].voll1 * vol / 127;
            vol_scaled = D_80105CE4->mvol * 0x3FFF;
            voll_t = v * vol_scaled / 0x3F01;
            tone = D_801054C8[i].fake_program * 16 + D_801054C8[i].tone;
            volr_t = voll_t * _svm_pg[prog].mvol * D_80105CE8[tone].vol / 0x3F01;
            voll_t = volr_t * score->voll / 127;
            volr_t = volr_t * score->volr / 127;
            p = D_80105CE8[tone].pan;
            if (p < 64) {
                voll = voll_t;
                volr = (volr_t * p) / 63;
            } else {
                volr = volr_t;
                voll = (voll_t * (127 - p)) / 63;
            }
            do {
                do {
                    p = _svm_pg[D_801054C8[i].prog].mpan;
                } while (0);
            } while (0);
            if (p < 64) {
                volr = (volr * p) / 63;
            } else {
                voll = (voll * (127 - p)) / 63;
            }
            do {
                do {
                    p = pan;
                } while (0);
            } while (0);
            if (p < 64) {
                volr = (volr * p) / 63;
            } else {
                voll = (voll * (127 - p)) / 63;
            }
            if (D_80105CD8 == 1) {
                if (voll < volr) {
                    voll = volr;
                } else {
                    volr = voll;
                }
            }
            voll = (voll * voll) / 0x3FFF;
            volr = (volr * volr) / 0x3FFF;
            ((short*)D_80105A28)[i * 8 + 0] = voll;
            ((short*)D_80105A28)[i * 8 + 1] = volr;
            count++;
            D_80105A08[i] |= 3;
        }
    }
    return count;
}
