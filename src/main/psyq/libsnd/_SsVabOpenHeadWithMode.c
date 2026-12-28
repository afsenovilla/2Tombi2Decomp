// CC gcc-2.8.1-nocse-fp
// FLAGS -O2 -G0 -mno-split-addresses
// AS gnu
// Source: psy-q-decomp (github.com/sozud/psy-q-decomp, MIT) src/snd/vs_vh.c (VERSION 43 plus the 4.4 changes: a cleared global, int length, size rounded up to 64).
#include "common.h"
typedef struct VabHdr {
 long form;
 long ver;
 long id;
 unsigned long fsize;
 unsigned short reserved0;
 unsigned short ps;
 unsigned short ts;
 unsigned short vs;
 unsigned char mvol;
 unsigned char pan;
 unsigned char attr1;
 unsigned char attr2;
 unsigned long reserved1;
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
extern u8 D_80105D18[16 ];
extern u16 D_80105D70;
extern short D_80105CDA;
extern VabHdr* D_80105C50[16 ];
extern ProgAtr* D_80105C10[16 ];
extern VagAtr* D_80105C98[16 ];
extern unsigned D_80105D78[16 ];
extern s32 D_80105D30[16 ];
extern int D_80105CF0;
void _spu_setInTransfer(s32);

short _SsVabOpenHeadWithMode(
    unsigned char* addr, short vabid, long (*alloc)(long, long, short), long mode) {
    int vagLens[256];
    int i;
    int size;
    short vab_id;
    int vag_header_len;
    unsigned short* ptr_vag_off_table;
    unsigned int magic;
    unsigned spuAllocMem;
    unsigned char num_vags;
    unsigned char* ptr;
    ProgAtr* progAtr;
    VabHdr* vab_header;
    vab_id = 16 ;
    if (_spu_getInTransfer() == 1) {
        return -1;
    }
    _spu_setInTransfer(1);
    if (vabid >= 16 ) {
        _spu_setInTransfer(0);
        return -1;
    }
    if (vabid == -1) {
        for (i = 0; i < 16 ; i++) {
            if (D_80105D18[i] == 0) {
                D_80105D18[i] = 1;
                vab_id = i;
                D_80105D70++;
                break;
            }
        }
    } else {
        ptr = D_80105D18;
        if (ptr[vabid] == 0) {
            D_80105D18[vabid] = 1;
            vab_id = vabid;
            D_80105D70++;
        }
    }
    if (vab_id >= 0x10) {
        _spu_setInTransfer(0);
        return -1;
    }
    ptr = addr;
    D_80105C50[vab_id] = (VabHdr*)ptr;
    ptr += sizeof(VabHdr);
    vab_header = (VabHdr*)addr;
    magic = vab_header->form;
    D_80105CF0 = 0;
    if ((magic >> 8) != ('V' << 0x10 | 'A' << 0x8 | 'B')) {
        D_80105D18[vab_id] = 0;
        _spu_setInTransfer(0);
        D_80105D70--;
        return -1;
    }
    if ((magic & 0xFF) == 'p') {
        if (vab_header->ver >= 5) {
            D_80105CDA = 0x80;
        } else {
            D_80105CDA = 0x40;
        }
    } else {
        D_80105CDA = 0x40;
    }
    if (vab_header->ps > D_80105CDA) {
        D_80105D18[vab_id] = 0;
        _spu_setInTransfer(0);
        D_80105D70--;
        return -1;
    }
    D_80105C10[vab_id] = (ProgAtr*)ptr;
    progAtr = (ProgAtr*)ptr;
    ptr += D_80105CDA * 0x10;
    size = 0;
    for (i = 0; i < D_80105CDA; i++) {
        progAtr[i].reserved1 = size;
        if (progAtr[i].tones != 0) {
            size++;
        }
    }
    size = 0;
    D_80105C98[vab_id] = (VagAtr*)ptr;
    ptr_vag_off_table = (u16*)(ptr + vab_header->ps * 512);
    num_vags = vab_header->vs;
    for (i = 0; i < ((s32)(sizeof( vagLens ) / sizeof(*( vagLens )))) ; i++) {
        if (num_vags >= i) {
            vag_header_len = *ptr_vag_off_table;
            if (vab_header->ver >= 5) {
                vagLens[i] = vag_header_len * 8;
            } else {
                vagLens[i] = vag_header_len * 4;
            }
            size += vagLens[i];
        }
        ptr_vag_off_table++;
    }
    size = (size + 63) & ~63;
    spuAllocMem = alloc(size, mode, vab_id);
    if (spuAllocMem == -1) {
        return -1;
    }
    if (spuAllocMem + size > 0x80000) {
        D_80105D18[vab_id] = 0;
        _spu_setInTransfer(0);
        D_80105D70--;
        return -1;
    }
    D_80105D78[vab_id] = spuAllocMem;
    size = 0;
    for (i = 0; i <= num_vags; i++) {
        size += vagLens[i];
        if (!(i & 1)) {
            ((short*)&progAtr[i / 2].reserved2)[0] = (spuAllocMem + size) / 8;
        } else {
            ((short*)&progAtr[i / 2].reserved2)[1] = (spuAllocMem + size) / 8;
        }
    }
    D_80105D30[vab_id] = size;
    D_80105D18[vab_id] = 2;
    return vab_id;
}
