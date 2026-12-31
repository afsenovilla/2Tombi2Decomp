/* BIN/DEMO.BIN: the title screen, the attract mode and the opening movie. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"

typedef struct { u8 pad[0x48]; u16 a48, a4A, a4C, a4E; u16 a50; u8 pad2[0x16]; u8 b68; u8 b69, b6A; u8 b6B; u8 b6C, b6D, b6E; } DSt;
typedef struct { s16 x, y, w, h; } DRect;
extern DSt *g_CurrentCooperativeWorker_DStPtr;
extern u8 g_StreamedAudioStatusFlags;
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_ButtonsHeld[];
extern u8 g_DemoInputPlaybackActive;
extern u8 D_1F80019D;
extern u8 D_80108F9C[];
extern u8 D_80044F58[];
extern u8 g_StartMenuTransitionState;
extern u8 g_RestoreSavedPositionOnAreaEntry;
extern u8 g_SceneState[];
extern u16 D_1F800198;
void f_DrawTitleBackground(void);

/* The title program. a48 is the step: movie, menus, options, attract demos. b68 is the lit line: 0 New Game, 1
 * Load Game, 2 Start, 3 Options. */

void f_RunTitleScreen(void)
{
    DRect r;
    DSt *p;
    DSt *q;
    s32 k;

    /* Black screen. */
    r.x = 0;
    r.y = 0;
    r.w = 0x140;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    p = g_CurrentCooperativeWorker_DStPtr;
    g_StreamedAudioStatusFlags = 0;
    g_ButtonsPressedThisFrame = 0;
    g_ButtonsHeld[0] = 0;
    g_ButtonsHeld[1] = 0;
    g_DemoInputPlaybackActive = 0;
    D_1F80019D = 0;
    p->a48 = 0;
    p->b6E = 0;
    f_SetDoubleBufferedClearColor(0, 0, 0);
    while (1) {
        switch (g_CurrentCooperativeWorker_DStPtr->a48) {
        case 0: /* first time: load the pictures and start the disc worker */
            { DSt *p0 = g_CurrentCooperativeWorker_DStPtr;
            p0->b68 = 0;
            p0->a48++; }
            g_CurrentCooperativeWorker_DStPtr->a4A = 0;
            f_LoadIndexedDiscResource(D_80108F9C, 2);
            f_StartCooperativeWorker(D_80044F58, 2, 0, 0);
            f_NewGameSetDefaultValues();
            f_ResetAudioMixerState();
            f_SetCdAudioMixEnabled(1);
        case 1: /* opening movie; any button skips it */
            if (f_PlayTitleMovie(0) != 0) {
                DSt *pa = g_CurrentCooperativeWorker_DStPtr;
                pa->a4A = 0;
                pa->a48++;
            } else if (g_ButtonsPressedThisFrame != 0) {
                D_1F80019D = 1;
            }
            break;
        case 2: /* New Game / Load Game */
            { s32 r2 = f_UpdateTitleMainMenu();
            /* 1: nobody touched it for 450 frames, so play a demo. 2: chosen. */
            if (r2 == 1) {
                DSt *p1 = g_CurrentCooperativeWorker_DStPtr;
                p1->a48 = 7;
                p1->a4A = 0;
                p1->a4C = 0;
            } else if (r2 == 2) {
                DSt *p2 = g_CurrentCooperativeWorker_DStPtr;
                if (p2->b68 == 0) {
                    p2->a48 = 3;
                    p2->b68 = 2;
                } else {
                    DSt *q2;
                    p2->b68 = 0;
                    q2 = g_CurrentCooperativeWorker_DStPtr;
                    p2->a48 = 4;
                    q2->a50 = 0;
                    q2->b6B = 0;
                    g_StartMenuTransitionState = 0;
                    f_StopVoicePlayback();
                }
                g_CurrentCooperativeWorker_DStPtr->a4A = 0;
            }
            }
            f_UpdateAudioSystem();
            break;
        case 3: /* Start / Options */
            { s32 r3 = f_UpdateTitleNewGameMenu();
            /* 3: back to the first menu. */
            if (r3 == 1) {
                DSt *p1 = g_CurrentCooperativeWorker_DStPtr;
                p1->a48 = 7;
                p1->a4A = 0;
                p1->a4C = 0;
            } else if (r3 == 2) {
                DSt *p2 = g_CurrentCooperativeWorker_DStPtr;
                if (p2->b68 == 2) {
                    p2->a48 = 5;
                    p2->b68 = 0;
                    g_RestoreSavedPositionOnAreaEntry = 0;
                } else {
                    DSt *q2;
                    p2->b68 = 0;
                    q2 = g_CurrentCooperativeWorker_DStPtr;
                    p2->a48 = 6;
                    q2->b6B = 0;
                    g_CurrentCooperativeWorker_DStPtr->a50 = 0;
                    g_SceneState[0] = 0;
                    f_ControlStreamedAudioTrack(0xC, 1);
                }
            } else if (r3 == 3) {
                DSt *p3 = g_CurrentCooperativeWorker_DStPtr;
                p3->a48 = 2;
                p3->b68 = 0;
            }
            }
            f_UpdateAudioSystem();
            break;
        /* load a game */
        case 4: {
            DSt *p4;
            f_UpdateStartMenuTransition(0, 0);
            p4 = g_CurrentCooperativeWorker_DStPtr;
            if (p4->b6B == 1) {
                p4->a48 = 2;
                p4->b68 = 1;
                f_StopVoicePlayback();
            } else if (p4->b6B == 2) {
                p4->a48 = 2;
                p4->b68 = 0;
                f_StopVoicePlayback();
            } else if (p4->b6B == 7) {
                /* Loaded. */
                p4->a48 = 5;
                g_RestoreSavedPositionOnAreaEntry = 1;
                f_StopVoicePlayback();
            }
            f_UpdateAudioSystem();
            break;
        }
        case 5: /* on to the game itself */
            f_RestartCurrentWorkerForGameplayOverlay(2);
            break;
        /* options */
        case 6: {
            DSt *p6;
            f_UpdateOptionsMenu();
            if (g_CurrentCooperativeWorker_DStPtr->a50 == 3) {
                f_DrawTitleChoice(1, 1);
                ((void (*)())f_DrawTitleBackground)(1);
            }
            p6 = g_CurrentCooperativeWorker_DStPtr;
            if (p6->b6B == 1) {
                p6->a48 = 3;
                p6->b68 = 3;
                f_StopVoicePlayback();
            } else if ((k = p6->b6B) == 2) {
                p6->a48 = 3;
                p6->b68 = k;
                f_StopVoicePlayback();
            }
            f_UpdateAudioSystem();
            break;
        }
        case 7: /* attract demo */
            f_UpdateAttractDemo();
            break;
        }
        D_1F800198++;
        f_YieldCurrentCooperativeWorker(1);
    }
}

typedef struct { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; s16 w, h; } DSprt;
extern u8 *g_UiPrimitiveCursor;
extern u32 *g_RenderOrderingTables;
void f_DrawTitleBackground(void)
{
    DSprt *s;
    u32 *m;

    s = (DSprt *)g_UiPrimitiveCursor;
    g_UiPrimitiveCursor = (u8 *)(s + 1);
    s->code = 0x65;
    s->x = 0;
    s->y = -8;
    s->u = 0;
    s->v = 0;
    s->w = 0x100;
    s->h = 0xF0;
    s->clut = 0x7FE8;
    do {
        s->tag = g_RenderOrderingTables[0x7FF] | 0x04000000;
        g_RenderOrderingTables[0x7FF] = (u32)s;
    } while (0);
    m = (u32 *)g_UiPrimitiveCursor;
    g_UiPrimitiveCursor = (u8 *)(m + 3);
    SetDrawMode(m, 0, 0, 0x9A, 0);
    do {
        u32 *ot = g_RenderOrderingTables;
        *m = ot[0x7FF] | 0x02000000;
        ot[0x7FF] = (u32)m;
    } while (0);
    s = (DSprt *)g_UiPrimitiveCursor;
    g_UiPrimitiveCursor = (u8 *)(s + 1);
    s->code = 0x65;
    s->x = 0x100;
    s->y = -8;
    s->u = 0;
    s->v = 0;
    s->w = 0x40;
    s->h = 0xF0;
    s->clut = 0x7FE8;
    do {
        s->tag = g_RenderOrderingTables[0x7FF] | 0x04000000;
        g_RenderOrderingTables[0x7FF] = (u32)s;
    } while (0);
    m = (u32 *)g_UiPrimitiveCursor;
    g_UiPrimitiveCursor = (u8 *)(m + 3);
    SetDrawMode(m, 0, 0, 0x9C, 0);
    do {
        u32 *ot = g_RenderOrderingTables;
        *m = ot[0x7FF] | 0x02000000;
        ot[0x7FF] = (u32)m;
    } while (0);
}

typedef struct { u8 b0; u8 b1; s16 h2; } DAttr;
typedef struct { s16 x; s16 y; s16 z; s16 w; } DPos;
extern s16 D_80107704[][2];
extern void *D_80017334[];
extern void *g_FileTable;
void f_DrawTitleChoice(s32 a, s32 b)
{
    DAttr q;
    DPos pos;
    s32 i0, i1, f0, f1;
    void *t;

    if (a == 0) {
        i0 = 0x8E;
        i1 = 0x8F;
    } else {
        i0 = 0x90;
        i1 = 0x91;
    }
    f0 = 0x50;
    if (b == 0) {
        f0 = 0;
        f1 = 0x50;
    } else {
        f1 = 0;
    }
    t = g_FileTable;
    f_DrawMenuSelectionCursor(D_80107704[a][b], 0xB0, 4);
    q.b1 = 4;
    q.b0 = f0;
    q.h2 = 0;
    pos.x = 0x5A;
    pos.y = 0xB4;
    pos.z = 0;
    pos.w = 0;
    f_DrawPackedUiQuadFrame(&pos, D_80017334[i0], t, &q);
    q.b1 = 4;
    pos.x = 0xE6;
    q.b0 = f1;
    q.h2 = 0;
    pos.y = 0xB4;
    pos.z = 0;
    pos.w = 0;
    f_DrawPackedUiQuadFrame(&pos, D_80017334[i1], t, &q);
}

extern u8 *g_CurrentCooperativeWorker_s8Array;
/* New Game / Load Game. Returns 0 while choosing, 1 after 450 frames without a button, 2 when chosen. */
s32 f_UpdateTitleMainMenu(void)
{
    u8 *p;
    u16 b;
    u16 st; s32 one;

    st = *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A);
    do {
        do {
            one = 1;
        } while (0);
    } while (0);
    if (st == 0) {
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = one;
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x5A) = 450;
    } else if (st != one) {
        return 0;
    }
    {
        ((void (*)())f_DrawTitleBackground)(0);
        if (g_CurrentCooperativeWorker_s8Array[0x68] == 0) {
            f_DrawTitleChoice(0, 0);
        } else {
            f_DrawTitleChoice(0, 1);
        }
        p = g_CurrentCooperativeWorker_s8Array;
        if (--*(s16 *)(p + 0x5A) == 0) {
            return 1;
        }
        b = g_ButtonsPressedThisFrame;
        if (b & 0x20) {
            if (p[0x68] != 1) {
                f_PlaySoundEffect(0x15, 0, 0);
            }
            g_CurrentCooperativeWorker_s8Array[0x68] = 1;
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 0;
        } else if (b & 0x80) {
            if (p[0x68] != 0) {
                f_PlaySoundEffect(0x15, 0, 0);
            }
            g_CurrentCooperativeWorker_s8Array[0x68] = 0;
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 0;
        } else {
            if (b & 0x4008) {
                f_PlaySoundEffect(0x11, 0, 0);
                return 2;
            }
            return 0;
        }
        return 0;
    }
}

void f_DrawTitleBackground();
/* Start / Options. Returns as f_UpdateTitleMainMenu, and 3 to go back. */
s32 f_UpdateTitleNewGameMenu(void)
{
    u8 *p;
    u16 b;
    u16 st; s32 one;
    s32 k;

    st = *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A);
    do {
        do {
            one = 1;
        } while (0);
    } while (0);
    if (st == 0) {
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = one;
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x5A) = 450;
    } else if (st != one) {
        return 0;
    }
    {
        ((void (*)())f_DrawTitleBackground)(0);
        if (g_CurrentCooperativeWorker_s8Array[0x68] == 2) {
            f_DrawTitleChoice(1, 0);
        } else {
            f_DrawTitleChoice(1, 1);
        }
        p = g_CurrentCooperativeWorker_s8Array;
        if (--*(s16 *)(p + 0x5A) == 0) {
            return 1;
        }
        b = g_ButtonsPressedThisFrame;
        if (b & 0x20) {
            k = 3;
            if (p[0x68] != k) {
                f_PlaySoundEffect(0x15, 0, 0);
            }
            g_CurrentCooperativeWorker_s8Array[0x68] = k;
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 0;
        } else if (b & 0x80) {
            k = 2;
            if (p[0x68] != k) {
                f_PlaySoundEffect(0x15, 0, 0);
            }
            g_CurrentCooperativeWorker_s8Array[0x68] = k;
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 0;
        } else {
            if (b & 0x4008) {
                f_PlaySoundEffect(0x11, 0, 0);
                return 2;
            }
            if (b & 0x2000) {
                f_PlaySoundEffect(0x14, -9, 0);
                return 3;
            }
            return 0;
        }
        return 0;
    }
}

#define G ((u8 *)&g_GameState)
extern u16 g_FrameCounter;
extern u8 D_8010770C[];
extern u8 D_800452C0[];
extern u8 D_8010624C[];
/* Plays one of the three recorded demos in turn. */
void f_UpdateAttractDemo(void)
{
    u8 *p;
    s32 one;

    p = g_CurrentCooperativeWorker_s8Array;
    one = 1;
    switch (*(u16 *)(p + 0x4A)) {
    case 0: /* load its area and start the recorded buttons */
        *(u16 *)(p + 0x4A) = one;
        *(u16 *)(p + 0x5A) = 0x384;
        f_StartNewGameValues();
        G[0] = D_8010770C[g_CurrentCooperativeWorker_s8Array[0x6E] << 2];
        G[0x2C] = 4;
        f_StartCooperativeWorker(D_800452C0, G[0], 1, 2);
        f_ResetResidentRuntimeSystems();
        f_ResetAreaTransientState();
        f_SpawnAreaEffects();
        f_SpawnAreaActors();
        f_ResetAudioMixerState();
        f_InitializeTombaAreaEntryState();
        f_InitializeAreaCameraState();
        f_InitializeDemoInputPlayback(g_CurrentCooperativeWorker_s8Array[0x6E]);
        g_DemoInputPlaybackActive = one;
        if (++g_CurrentCooperativeWorker_s8Array[0x6E] >= 3) {
            g_CurrentCooperativeWorker_s8Array[0x6E] = 0;
        }
        break;
    case 1: /* run it for 900 frames, or until a button is pressed */
        if (g_FrameCounter & 0x10) {
            f_DrawTallMenuText(0x100, 0x20, 0, D_8010624C, 0);
        }
        if (G[0] == 3) {
            f_UpdateRecordedTrolleyDemoFrame();
        } else {
            f_UpdateRecordedDemoFrame();
        }
        if (--*(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x5A) == 0 || (s16)f_ReadControllerButtons(0) != 0) {
            U16_AT(g_CurrentCooperativeWorker_s8Array, 0x4A)++;
        }
        break;
    case 2: /* back to the start of the title program */
        f_StopAllAudioPlayback();
        g_DemoInputPlaybackActive = 0;
        U16_AT(g_CurrentCooperativeWorker_s8Array, 0x48) = 0;
        break;
    }
}

extern u8 D_1F800136;
void f_UpdateRecordedDemoFrame(void)
{
    g_FrameCounter++;
    if (D_1F800136 == 0) {
        f_DispatchTombaAreaUpdate();
        f_UpdateActiveWorldActors();
        f_UpdateAreaEffects();
        f_UpdateSecondaryActorLists();
        f_UpdateGameplayHudAndEventNotifications();
        f_UpdatePopupManager();
        f_UpdateTemplateEffects();
        f_RunCurrentAreaActorContacts();
        f_UpdateCameraController();
        f_UpdateVisibleMeshCells();
        f_UpdateCurrentAreaTilemapLayer();
    }
    if (D_1F800136 < 2) {
        f_DrawGameplayFrame();
    }
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
}

void f_UpdateRecordedTrolleyDemoFrame(void)
{
    g_FrameCounter++;
    if (D_1F800136 == 0) {
        f_UpdateAreaEffects();
        f_UpdateSecondaryActorLists();
        f_DispatchTombaAreaUpdate();
        f_UpdateGameplayHudAndEventNotifications();
        f_UpdatePopupManager();
        f_UpdateCameraController();
        f_UpdateVisibleMeshCells();
    }
    if (D_1F800136 < 2) {
        func_8010B328();
    }
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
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
    u32 unk0;
    u8 *buf;
    u32 unk8;
} MovieDef;
extern MovieDef D_80107718[];
extern DecEnv g_ScratchMatrix0;
extern u8 D_1F800135;
extern u8 D_1F80019C;
extern s32 D_1F800034;
extern s16 D_800E809C;
extern u8 D_7FFFFF[];
extern char D_80106264[];
extern char D_8010627C[];
extern char D_801062A8[];
void f_UploadStrFrameSlice(void);
/* Plays movie `idx`, one step per call. Returns 1 when it has ended or was skipped (D_1F80019D). */
s32 f_PlayTitleMovie(s32 idx)
{
    u8 buf[0x18];
    u8 c;
    s32 n;
    u8 *p;
    u16 t;
    u8 *p_f;

    if (D_1F80019D != 0) {
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 7;
    }
    switch (*(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A)) {
    case 0: /* double speed */
        p = g_CurrentCooperativeWorker_s8Array;
        p[0x69] = idx;
        c = 0x80;
        (MEMBER_AT(s16, p, 0x4A))++;
        do {
        } while (CdControl(0xE, &c, 0) == 0);
        break;
    case 1: /* let the drive settle */
    case 2:
    case 3:
        (*(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A))++;
        break;
    case 4: /* find the file */
        CdSearchFile(buf, D_80107718[idx].unk0);
        p_f = g_CurrentCooperativeWorker_s8Array;
        t = *(u16 *)(p_f + 0x4A);
        D_1F80019C = 1;
        *(s16 *)(p_f + 0x4A) = t + 1;
        f_ApplyFullExternalAudioVolume();
        break;
    case 5: /* start the stream and decode the first frame */
        f_InitializeTitleMovieDecoder(&g_ScratchMatrix0, 0, 0, 0, 0x100);
        f_StartStrRingStream((s32)buf, (s32)f_UploadStrFrameSlice);
        if (f_DecodeNextStrFrame(&g_ScratchMatrix0, (s16)D_80107718[idx].unk8) == -1) {
            printf(D_80106264);
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 7;
            return 0;
        }
        (*(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A))++;
    case 6: /* show a frame while the next one is decoded */
        DecDCTin(g_ScratchMatrix0.vlcbuf[g_ScratchMatrix0.vlcid], 0);
        DecDCTout(g_ScratchMatrix0.imgbuf[g_ScratchMatrix0.imgid], g_ScratchMatrix0.slice.w * g_ScratchMatrix0.slice.h / 2);
        if (f_DecodeNextStrFrame(&g_ScratchMatrix0, (s16)D_80107718[idx].unk8) == -1) {
            printf(D_8010627C);
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 7;
        }
        /* Do not wait for ever for the decoder. */
        n = 0x800000;
        while (g_ScratchMatrix0.isdone == 0) {
            if (--n == 0) {
                printf(D_801062A8);
                g_ScratchMatrix0.isdone = 1;
                g_ScratchMatrix0.rectid = D_1F800135;
                g_ScratchMatrix0.slice.x = g_ScratchMatrix0.rect[g_ScratchMatrix0.rectid].x;
                g_ScratchMatrix0.slice.y = g_ScratchMatrix0.rect[g_ScratchMatrix0.rectid].y;
            }
        }        D_1F800034 = 0;
        D_1F80019C = 2;
        *(volatile s16 *)&D_800E809C = 1;
        break;
    case 7: /* stop everything */
        f_SetCdAudioMixEnabled(0);
        DecDCTinSync(0);
        DecDCToutCallback(0);
        StUnSetRing();
        StClearRing();
        do {
        } while (CdControlB(9, 0, 0) == 0);
        D_1F80019C = 0;
        D_1F80019D = 0;
        return 1;
    }
    return 0;
}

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
void f_UploadStrFrameSlice(void)
{
    Rect16 r;
    s32 id;
    r = g_ScratchMatrix0.slice;
    id = g_ScratchMatrix0.imgid;
    g_ScratchMatrix0.imgid = 1 - id;
    g_ScratchMatrix0.slice.x += 16;
    if (g_ScratchMatrix0.slice.x < g_ScratchMatrix0.rect[g_ScratchMatrix0.rectid].x + g_ScratchMatrix0.rect[g_ScratchMatrix0.rectid].w) {
        DecDCTout(g_ScratchMatrix0.imgbuf[g_ScratchMatrix0.imgid], g_ScratchMatrix0.slice.w * g_ScratchMatrix0.slice.h / 2);
    } else {
        g_ScratchMatrix0.isdone = 1;
        g_ScratchMatrix0.rectid = D_1F800135;
        g_ScratchMatrix0.slice.x = g_ScratchMatrix0.rect[g_ScratchMatrix0.rectid].x;
        g_ScratchMatrix0.slice.y = g_ScratchMatrix0.rect[g_ScratchMatrix0.rectid].y;
    }
    LoadImage(&r, g_ScratchMatrix0.imgbuf[id]);
}

void f_InitializeTitleMovieDecoder(DecEnv *d, s16 x0, s16 y0, s16 x1, s16 y1)
{
    u8 *b;
    s32 i;
    b = D_80107718[g_CurrentCooperativeWorker_s8Array[0x69]].buf;
    d->vlcid = 0;
    d->imgid = 0;
    d->rect[0].x = x0;
    d->rect[0].y = y0;
    d->rect[1].x = x1;
    d->rect[1].y = y1;
    d->isdone = 0;
    i = 1 - D_1F800135;
    d->vlcbuf[0] = (u32 *)b;
    d->rectid = i;
    d->vlcbuf[1] = (u32 *)(b + 0xA000);
    d->imgbuf[0] = (u16 *)(b + 0x14000);
    d->imgbuf[1] = (u16 *)(b + 0x16000);
    d->slice.x = d->rect[i].x;
    d->slice.y = d->rect[i].y;
    d->slice.w = 0x10;
    d->slice.h = 0xF0;
}

void f_StartStrRingStream(s32 a, s32 b)
{
    u8 *buf = D_80107718[g_CurrentCooperativeWorker_s8Array[0x69]].buf;

    DecDCTReset(0);
    DecDCToutCallback(b);
    StSetRing(buf + 0x18000, 0x20);
    StSetStream(0, 1, -1, 0, 0);
    f_StartStrDiscRead(a);
}

typedef struct {
    u32 *vlcbuf[2];
    s32 vlcid;
} VlcEnv;
s32 f_DecodeNextStrFrame(VlcEnv *dec, s32 b)
{
    s32 cnt = 2000;
    u32 *next;

    while ((next = (u32 *)f_WaitForNextStrFrame(dec, b)) == NULL) {
        if (--cnt == 0) {
            return -1;
        }
    }
    dec->vlcid = 1 - dec->vlcid;
    DecDCTvlc(next, dec->vlcbuf[dec->vlcid]);
    StFreeRing(next);
    return 0;
}

u32 *f_WaitForNextStrFrame(DecEnv *dec, u32 limit)
{
    u32 *addr;
    StHeader *sector;
    s32 cnt = 2000;

    while (StGetNext(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= limit) {
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4A) = 7;
    }
    dec->rect[0].w = dec->rect[1].w = sector->width;
    dec->rect[0].h = dec->rect[1].h = sector->height;
    dec->slice.h = sector->height;
    return addr;
}

/* Seeks to a disc position and starts streaming from it. */
void f_StartStrDiscRead(s32 a)
{
    s32 n = 0x1C0;

    do {
        while (CdControl(2, a, 0) == 0) {
        }
    } while (CdRead2(n) == 0);
}
