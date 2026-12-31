/* SCUS_944.54: the program the console starts. It shows the logo movie and loads MAIN.EXE. */
#include "common.h"
#include "game.h"
#include "m2c.h"

typedef struct { s16 x, y, w, h; } RectB;
typedef struct { RectB clip; s16 ofs[2]; RectB tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; u32 dr_env[16]; } DrawEnvB;
typedef struct { RectB disp; RectB screen; u8 isinter, isrgb24, pad0, pad1; } DispEnvB_86e1;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; } SprtB;
typedef struct { u32 tag; u32 code[2]; } DrModeB;
typedef struct { DrawEnvB draw; DispEnvB_86e1 disp; u32 ot[2]; SprtB sprt[3]; DrModeB mode; } DBuf;

void f_ShowBootLogo(void)
{
    DBuf db[2];
    RectB r;
    DBuf *cdb;
    s32 state;
    s32 cnt;
    s32 c;
    u32 col;
    u16 clut;
    u16 tpage;
    SprtB *sp;

    r.x = 0;
    r.y = 0;
    r.w = 0x140;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    SetDefDrawEnv(&db[0].draw, 0, 0, 0x280, 0x1E0);
    SetDefDrawEnv(&db[1].draw, 0, 0, 0x280, 0x1E0);
    SetDefDispEnv(&db[0].disp, 0, 0, 0x280, 0x1E0);
    SetDefDispEnv(&db[1].disp, 0, 0, 0x280, 0x1E0);
    db[0].disp.screen.x = 0;
    db[0].disp.screen.y = 8;
    db[0].disp.screen.w = 0x100;
    db[0].disp.screen.h = 0xF0;
    db[1].disp.screen.x = 0;
    db[1].disp.screen.y = 8;
    db[1].disp.screen.w = 0x100;
    db[1].disp.screen.h = 0xF0;
    db[1].disp.isinter = 1;
    db[0].disp.isinter = 1;
    db[1].draw.dfe = 1;
    db[0].draw.dfe = 1;
    db[1].draw.isbg = 1;
    db[0].draw.isbg = 1;
    db[0].draw.r0 = 0;
    db[0].draw.g0 = 0;
    db[0].draw.b0 = 0;
    db[1].draw.r0 = 0;
    db[1].draw.g0 = 0;
    db[1].draw.b0 = 0;
    PutDrawEnv(&db[0].draw);
    PutDrawEnv(&db[1].draw);
    SetDispMask(1);
    state = 0;
    cnt = 0;
    col = 0;
    while (1) {
        cdb = (cdb == db) ? db + 1 : db;
        ClearOTag(cdb->ot, 2);
        switch (state) {
        case 0:
            c = cnt * 2;
            col = (c << 16) | (c << 8) | c;
            cnt++;
            if (cnt >= 0x3E) {
                state = 1;
                cnt = 0xB4;
            }
            break;
        case 1:
            col = 0x808080;
            cnt--;
            if (cnt == -1) {
                state = 2;
                cnt = 0x3E;
            }
            break;
        case 2:
            c = cnt * 2;
            col = (c << 16) | (c << 8) | c;
            cnt--;
            if (cnt == -1) {
                state = 3;
            }
            break;
        case 3:
            goto done;
        }
        clut = GetClut(0x370, 0x1FF);
        tpage = GetTPage(0, 0, 0x340, 0x100);
        SetDrawMode(&cdb->mode, 1, 0, (s16)tpage, 0);
        AddPrim(cdb->ot, &cdb->mode);
        sp = &cdb->sprt[0];
        *(u32 *)&sp->r0 = col;
        SetSprt(sp);
        sp->x0 = 0x18;
        sp->y0 = 0xC8;
        sp->u0 = 0;
        sp->v0 = 0;
        sp->w = 0x100;
        sp->h = 0x40;
        sp->clut = clut;
        AddPrim(cdb->ot + 1, sp);
        sp = &cdb->sprt[1];
        *(u32 *)&sp->r0 = col;
        SetSprt(sp);
        sp->x0 = 0x118;
        sp->y0 = 0xC8;
        sp->u0 = 0;
        sp->v0 = 0x40;
        sp->w = 0x100;
        sp->h = 0x40;
        sp->clut = clut;
        AddPrim(cdb->ot + 1, sp);
        sp = &cdb->sprt[2];
        *(u32 *)&sp->r0 = col;
        SetSprt(sp);
        sp->x0 = 0x218;
        sp->y0 = 0xC8;
        sp->u0 = 0;
        sp->v0 = 0x80;
        sp->w = 0x40;
        sp->h = 0x20;
        sp->clut = clut;
        AddPrim(cdb->ot + 1, sp);
        DrawSync(0);
        VSync(0);
        PutDispEnv(&cdb->disp);
        PutDrawEnv(&cdb->draw);
        DrawOTag(cdb->ot);
    }
done:
    SetDispMask(0);
    SetDefDrawEnv(&db[0].draw, 0, 0, 0x140, 0xF0);
    SetDefDrawEnv(&db[1].draw, 0, 0x100, 0x140, 0xF0);
    SetDefDispEnv(&db[0].disp, 0, 0x100, 0x140, 0xF0);
    SetDefDispEnv(&db[1].disp, 0, 0, 0x140, 0xF0);
    db[0].disp.screen.x = 0;
    db[0].disp.screen.y = 8;
    db[0].disp.screen.w = 0x100;
    db[0].disp.screen.h = 0xF0;
    db[1].disp.screen.x = 0;
    db[1].disp.screen.y = 8;
    db[1].disp.screen.w = 0x100;
    db[1].disp.screen.h = 0xF0;
    db[1].disp.isinter = 0;
    db[0].disp.isinter = 0;
    PutDispEnv(&cdb->disp);
    PutDrawEnv(&cdb->draw);
}

typedef struct { s16 left, right; } SpuVolB;
typedef struct { SpuVolB volume; s32 reverb; s32 mix; } SpuExtB;
typedef struct { u32 mask; SpuVolB mvol, mvolmode, mvolx; SpuExtB cd, ext; } SpuCommonB;
typedef struct { u32 mode; void *crect; u32 *caddr; void *prect; u32 *paddr; } TimB;
extern u8 D_8001FB5C[];
extern char D_800253A4_f3a9[];
void f_BootMain(void)
{
    s32 unused[2];
    SpuCommonB attr;
    TimB tim;

    __main();
    ResetCallback();
    CdInit();
    PadInit(0);
    ResetGraph(0);
    SetGraphDebug(0);
    SetDispMask(0);
    SetVideoMode(0);
    SsUtReverbOff();
    SpuSetTransferStartAddr(0x1010);
    SpuWrite0(0x20000);
    SpuIsTransferCompleted(1);
    OpenTIM(D_8001FB5C);
    ReadTIM(&tim);
    LoadImage(tim.prect, tim.paddr);
    if (tim.mode & 8) {
        LoadImage(tim.crect, tim.caddr);
    }
    DrawSync(0);
    f_ShowBootLogo();
    func_80011A0C();
    func_80011A78(0);
    CdInit();
    attr.mask = 0x2C3;
    attr.mvol.left = 0x1FFF;
    attr.mvol.right = 0x1FFF;
    attr.cd.volume.left = 0x7FFF;
    attr.cd.volume.right = 0x7FFF;
    attr.cd.mix = 1;
    SpuSetCommonAttr(&attr);
    while (f_PlayBootMovie() == 0) {
    }
    attr.cd.mix = 0;
    SpuSetCommonAttr(&attr);
    CdReadyCallback(0);
    StopRCnt(0xF2000000);
    StopRCnt(0xF2000001);
    StopRCnt(0xF2000002);
    StopRCnt(0xF2000003);
    SpuQuit();
    PadStop();
    DecDCTinSync(0);
    DecDCToutCallback(0);
    StUnSetRing();
    StClearRing();
    CdControlB(9, 0, 0);
    ResetGraph(3);
    CdFlush();
    StopCallback();
    _96_init();
    LoadExec(D_800253A4_f3a9, 0x80200000, 0);
}

typedef struct { s16 x, y, w, h; } RECT544;
typedef struct {
    u32 *vlcbuf[2];
    s32 vlcid;
    u16 *imgbuf[2];
    s32 imgid;
    RECT544 rect[2];
    s32 rectid;
    RECT544 slice;
    s32 isdone;
} DecEnv544;
typedef struct { RECT544 disp; RECT544 screen; u8 isinter, isrgb24, pad0, pad1; } DispEnvB;
typedef struct { u8 pos[4]; u32 size; char name[16]; } CdlFileB;
extern DecEnv544 D_80038460;
extern char *D_800253E8;
extern s32 D_800253EC;
extern s32 D_800253F0;
extern char D_80010014[];
extern char D_80010024[];
extern char D_8001003C[];
void f_HandleBootMovieSliceDecoded(void);
s32 f_PlayBootMovie(void)
{
    DispEnvB disp;
    CdlFileB file;

    if (CdSearchFile(&file, D_800253E8) == 0) {
        printf(D_80010014);
        return 1;
    }
    f_InitializeBootMovieDecoder(&D_80038460, 0, 0, 0, 0x100);
    f_StartBootMovieStream(&file, f_HandleBootMovieSliceDecoded);
    if (f_DecodeNextBootMovieFrame(&D_80038460) == -1) {
        printf(D_80010024);
        return 1;
    }
loop:
        DecDCTin(D_80038460.vlcbuf[D_80038460.vlcid], 0);
        DecDCTout(D_80038460.imgbuf[D_80038460.imgid], D_80038460.slice.w * D_80038460.slice.h / 2);
        if (f_DecodeNextBootMovieFrame(&D_80038460) == -1) {
            printf(D_8001003C);
            return 1;
        }
        f_WaitForBootMovieFrame(&D_80038460, 0);
        VSync(0);
        SetDefDispEnv(&disp, 0, D_80038460.rectid == 0 ? 256 : 0, 0x140, 0xF0);
        disp.screen.x = 0;
        disp.screen.y = 8;
        disp.screen.w = 0x100;
        disp.screen.h = 0xE0;
        PutDispEnv(&disp);
        if (++D_800253F0 >= 3) {
            SetDispMask(1);
        }
    if (D_800253EC != 1) goto loop;
    return 1;
}

void f_HandleBootMovieSliceDecoded(void) {
    RECT544 snap_rect;
    s32 id;
    s32 n;

    id = D_80038460.imgid;
    snap_rect = D_80038460.slice;
    D_80038460.imgid = D_80038460.imgid ? 0 : 1;
    D_80038460.slice.x += D_80038460.slice.w;
    if (D_80038460.slice.x < D_80038460.rect[D_80038460.rectid].x + D_80038460.rect[D_80038460.rectid].w) {
        DecDCTout(D_80038460.imgbuf[D_80038460.imgid], D_80038460.slice.w * D_80038460.slice.h / 2);
    } else {
        D_80038460.isdone = 1;
        D_80038460.rectid = D_80038460.rectid ? 0 : 1;
        D_80038460.slice.x = D_80038460.rect[D_80038460.rectid].x;
        D_80038460.slice.y = D_80038460.rect[D_80038460.rectid].y;
    }
    LoadImage(&snap_rect, D_80038460.imgbuf[id]);
}

typedef struct { s32 base; } G654;
typedef struct {
    s32 p0, p4, p8, pC, p10, p14;
    s16 w18, w1A; s32 pad1C; s16 w20, w22; s32 pad24; s32 p28;
    s16 w2C, w2E, w30, w32; s32 p34;
} B654;
extern G654 D_800253E4_8d75;
void f_InitializeBootMovieDecoder(B654 *a, s16 x, s16 y, s16 w, s16 h) {
    s32 base = D_800253E4_8d75.base;
    a->p0 = base;
    a->p4 = base + 0xA000;
    a->p8 = 0;
    a->pC = base + 0x14000;
    a->p10 = base + 0x16000;
    a->p14 = 0;
    a->w18 = x;
    a->w1A = y;
    a->w20 = w;
    a->w22 = h;
    a->p28 = 0;
    a->w2C = x;
    a->w2E = y;
    a->w30 = 0x10;
    a->w32 = 0xF0;
    a->p34 = 0;
}

extern s32 D_800253E4;
void f_StartBootMovieStream(s32 arg0, M2C_UNK arg1) {
    s32 temp_s1;

    temp_s1 = D_800253E4;
    DecDCTReset(0);
    DecDCToutCallback(arg1);
    StSetRing(temp_s1 + 0x18000, 0x20);
    StSetStream(0, 1, -1, 0, 0);
    f_SeekAndReadBootMovie(arg0);
}

typedef struct {
    u32 *vlcbuf[2];
    s32 vlcid;
} DecEnvHead;
s32 f_DecodeNextBootMovieFrame(DecEnvHead *dec)
{
    s32 cnt = 2000;
    u32 *next;

    while ((next = (u32 *)f_GetNextBootMovieFrame(dec)) == NULL) {
        if (--cnt == 0) {
            return -1;
        }
    }
    dec->vlcid = dec->vlcid ? 0 : 1;
    DecDCTvlc(next, dec->vlcbuf[dec->vlcid]);
    StFreeRing(next);
    return 0;
}

typedef struct {
    s16 x, y, w, h;
} Rect16;
typedef struct {
    u32 *vlcbuf[2];
    s32 vlcid;
    u16 *imgbuf[2];
    s32 imgid;
    Rect16 rect[2];
    s32 rectid;
    Rect16 slice;
    s32 isdone;
} DecEnv;
typedef struct {
    u16 id;
    u16 type;
    u16 secCount;
    u16 nSectors;
    u32 frameCount;
    u32 bsHeadSize;
    u16 width;
    u16 height;
} StHeader;
void f_WaitForBootMovieFrame(DecEnv *dec)
{
    volatile u32 cnt = 0x800000;

    while (dec->isdone == 0) {
        if (--cnt == 0) {
            dec->isdone = 1;
            dec->rectid = dec->rectid ? 0 : 1;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}

u32 *f_GetNextBootMovieFrame(DecEnv *dec)
{
    u32 *addr;
    StHeader *sector;
    s32 cnt = 2000;

    while (StGetNext(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= 250) {
        D_800253EC = 1;
    }
    dec->rect[0].w = dec->rect[1].w = sector->width;
    dec->rect[0].h = dec->rect[1].h = sector->height;
    dec->slice.h = sector->height;
    return addr;
}

void f_SeekAndReadBootMovie(u8 *pos)
{
    u8 mode = 0x80;

    do {
        while (CdControl(2, pos, 0) == 0) {
        }
        while (CdControl(0xE, &mode, 0) == 0) {
        }
        VSync(3);
    } while (CdRead2(0x1C0) == 0);
}

typedef struct {
    u32 mode;
    void *crect;
    u32 *caddr;
    void *prect;
    u32 *paddr;
} TimImage;
void f_UploadTimImage(u32 *addr)
{
    TimImage t;

    OpenTIM(addr);
    ReadTIM(&t);
    LoadImage(t.prect, t.paddr);
    if (t.mode & 8) {
        LoadImage(t.crect, t.caddr);
    }
    DrawSync(0);
}

extern M2C_UNK D_800253A4;
void f_LoadAndRunExecutable(void) {
    _96_init();
    LoadExec(&D_800253A4, 0x80200000, 0);
}
