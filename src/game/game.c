/* BIN/GAME.BIN: the frame loop of the game itself, loaded next to an area overlay. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"

extern u8 *g_CurrentCooperativeWorker;
extern u16 D_1F800198;
extern u8 D_1F800206;
extern u8 g_GameplayPhase;
extern u8 D_1F800234;
extern u8 g_DemoInputPlaybackActive;
extern u8 g_RestoreSavedPositionOnAreaEntry;
extern u8 g_StreamedAudioStatusFlags;
s32 f_StartNewGame(void);
void f_StartLoadedGame(void);
void f_UpdateGameMode(void);

void f_RunGameWorker(void)
{
    u8 *p;

    D_1F800206 = 0;
    g_GameplayPhase = 0;
    D_1F800234 = 0;
    g_DemoInputPlaybackActive = 2;
    p = g_CurrentCooperativeWorker;
    D_1F800198 = 0;
    g_StreamedAudioStatusFlags = 0;
    *(u16 *)(p + 0x48) = g_RestoreSavedPositionOnAreaEntry;
    *(u16 *)(p + 0x4A) = 0;
    *(u16 *)(p + 0x4C) = 0;
    *(u16 *)(p + 0x4E) = 0;
    *(u16 *)(p + 0x50) = 0;
    while (1) {
        switch (*(u16 *)(g_CurrentCooperativeWorker + 0x48)) {
        case 0:
            f_StartNewGame();
            break;
        case 1:
            f_StartLoadedGame();
            break;
        case 2:
            f_UpdateGameMode();
            break;
        }
        D_1F800198++;
        f_YieldCurrentCooperativeWorker(1);
    }
}

typedef struct { u8 pad[0x48]; u16 a48, a4A, a4C, a4E; u16 a50; u8 pad2[0xA]; s16 a5C; u8 pad3[0xD]; u8 b6B; } GSt;
extern GSt *g_CurrentCooperativeWorker_GStPtr;
extern u16 g_ButtonsPressedThisFrame;
extern u8 g_StartMenuTransitionState;
/* The screen after Tomba runs out of health: the "game over" picture, then a menu to save, to continue or to
 * quit. a4C is the step, a4E the chosen line. */
void f_UpdateGameOverScreen(void)
{
    GSt *m_1;
    GSt *m_2;
    GSt *m_3;
    GSt *m_4;
    GSt *m_5;
    GSt *m_6;
    GSt *m_7;
    GSt *m_8;
    GSt *m_9;
    GSt *m_10;
    GSt *m_11;
    GSt *m_12;
    GSt *m_13;
    GSt *m_14;
    GSt *m_15;
    GSt *m_16;
    GSt *m2_1;
    GSt *m2_2;
    GSt *m2_3;
    u16 pad;

    f_UpdateAudioSystem();
    switch (g_CurrentCooperativeWorker_GStPtr->a4C) {
    case 0: /* start its music and show the picture for 330 frames */
        f_StopVoicePlayback();
        f_SetStreamedAudioVolumeTarget(0x47FF);
        m_1 = g_CurrentCooperativeWorker_GStPtr;
        m_1->a5C = 0x14A;
        m_1->a4C++;
        f_ControlStreamedAudioTrack(0x2C, 0);
        f_ClearItemCounts();
        D_1F800206 = 0;
        break;
    case 1: /* a button skips it, after the first second */
        m_2 = g_CurrentCooperativeWorker_GStPtr;
        if (--m_2->a5C == 0 || (m_2->a5C < 0x10E && g_ButtonsPressedThisFrame != 0)) {
            m_2->a4C++;
        }
        f_DrawUiQuadResource(0xA0, 0x70, 0, 0x17A);
        break;
    case 2: /* open the save question */
        f_StopVoicePlayback();
        f_PlayStreamedBackgroundTrack(4);
        m_3 = g_CurrentCooperativeWorker_GStPtr;
        m_3->a4E = 1;
        m_3->b6B = 0;
        m_3->a4C++;
        g_CurrentCooperativeWorker_GStPtr->a50 = 0;
    case 3: /* save before going on? */
        f_DrawSaveConfirmationMenu(g_CurrentCooperativeWorker_GStPtr->a4E);
        if (g_ButtonsPressedThisFrame & PAD_CROSS) {
            m_4 = g_CurrentCooperativeWorker_GStPtr;
            switch (m_4->a4E) {
            case 0: /* yes: the saving screen (step 8) */
                f_SnapshotCurrentWarpSpawnForSave();
                *(u16 *)((u8 *)g_CurrentCooperativeWorker_GStPtr + 0x4C) = 8;
                g_StartMenuTransitionState = 0;
                break;
            case 1: /* no: the next menu */
                m_4->a4C++;
                break;
            }
            m2_1 = g_CurrentCooperativeWorker_GStPtr;
            m2_1->b6B = 0;
            m2_1->a4E = 0;
            g_CurrentCooperativeWorker_GStPtr->a50 = 0;
            f_PlaySoundEffect(0x11, 0, 0);
        }
        pad = g_ButtonsPressedThisFrame;
        if (pad & 0x10) {
            m_5 = g_CurrentCooperativeWorker_GStPtr;
            if (m_5->a4E != 0) {
                m_5->a4E--;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        } else if (pad & 0x40) {
            m_6 = g_CurrentCooperativeWorker_GStPtr;
            if (m_6->a4E == 0) {
                m_6->a4E++;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        }
        break;
    case 4: /* the continue menu */
        f_DrawContinueMenu(g_CurrentCooperativeWorker_GStPtr->a4E);
        pad = g_ButtonsPressedThisFrame;
        if (pad & 0x4000) {
            m_7 = g_CurrentCooperativeWorker_GStPtr;
            switch (m_7->a4E) {
            case 0: /* continue from the last entrance */
                m_7->a48 = 2;
                m_7->a4A = 1;
                m_7->a4C = 0;
                f_StopVoicePlayback();
                break;
            case 1: /* load a saved game (step 7) */
                m_7->a4C = 7;
                g_StartMenuTransitionState = 0;
                f_StopVoicePlayback();
                break;
            case 2: /* quit, after one more question */
                m_7->a4C++;
                break;
            }
            m2_2 = g_CurrentCooperativeWorker_GStPtr;
            m2_2->b6B = 0;
            m2_2->a4E = 0;
            g_CurrentCooperativeWorker_GStPtr->a50 = 0;
            f_PlaySoundEffect(0x11, 0, 0);
        } else if (pad & 0x2000) {
            m_8 = g_CurrentCooperativeWorker_GStPtr;
            m_8->a4E = 0;
            m_8->b6B = 0;
            m_8->a4C--;
            f_PlaySoundEffect(0x14, -9, 0);
        }
        pad = g_ButtonsPressedThisFrame;
        if (pad & 0x10) {
            m_9 = g_CurrentCooperativeWorker_GStPtr;
            if (m_9->a4E != 0) {
                m_9->a4E--;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        } else if (pad & 0x40) {
            m_10 = g_CurrentCooperativeWorker_GStPtr;
            if (m_10->a4E < 2) {
                m_10->a4E++;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        }
        break;
    case 5: /* quit? */
        f_DrawQuitConfirmationMenu(g_CurrentCooperativeWorker_GStPtr->a4E);
        pad = g_ButtonsPressedThisFrame;
        if (pad & 0x4000) {
            m_11 = g_CurrentCooperativeWorker_GStPtr;
            switch (m_11->a4E) {
            case 0:
                m_11->a4C++;
                f_StopVoicePlayback();
                break;
            case 1:
                m_11->a4E = 0;
                m_11->b6B = 0;
                m_11->a4C--;
                f_PlaySoundEffect(0x14, -9, 0);
                break;
            }
        } else if (pad & 0x10) {
            m_12 = g_CurrentCooperativeWorker_GStPtr;
            if (m_12->a4E != 0) {
                m_12->a4E--;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        } else if (pad & 0x40) {
            m_13 = g_CurrentCooperativeWorker_GStPtr;
            if (m_13->a4E == 0) {
                m_13->a4E++;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        }
        break;
    case 6: /* back to the title screen */
        m_14 = g_CurrentCooperativeWorker_GStPtr;
        m_14->a4A = 4;
        m_14->a4C = 0;
        m_14->a4E = 0;
        break;
    case 7: /* the loading screen */
        f_UpdateStartMenuTransition(0, 1);
        m_15 = g_CurrentCooperativeWorker_GStPtr;
        /* Loaded: start the game from the saved place. */
        if (m_15->b6B == 7) {
            f_CommitPendingSettings();
            { s32 one = 1;
            g_RestoreSavedPositionOnAreaEntry = one;
            m2_3 = g_CurrentCooperativeWorker_GStPtr;
            m2_3->a4A = one; }
            m2_3->a4C = 0;
            m2_3->a4E = 0;
        } else if ((u8)(m_15->b6B - 1) < 2) {
            m_15->a4C = 4;
            m_15->a4E = 1;
        }
        break;
    case 8: /* the saving screen */
        f_UpdateStartMenuTransition(0x81, 1);
        m_16 = g_CurrentCooperativeWorker_GStPtr;
        if (m_16->b6B == 9) {
            m_16->b6B = 0;
            m_16->a4C = 4;
            m_16->a4E = 0;
            g_CurrentCooperativeWorker_GStPtr->a50 = 0;
        } else if ((u8)(m_16->b6B - 1) < 2) {
            m_16->a4C = 3;
            m_16->a4E = 1;
        }
        break;
    }
}

typedef struct { u8 pad[0x48]; u16 a48, a4A, a4C, a4E; } St138;
extern St138 *g_CurrentCooperativeWorker_St138Ptr;
extern u8 D_1F80019D;
extern u8 D_1F80019C;
extern s32 D_1F800250;
void f_PlayEndingMovies(void) {
    switch (g_CurrentCooperativeWorker_St138Ptr->a4C) {
    case 0:
        f_SetDoubleBufferedClearEnabled(0);
        f_StopVoicePlayback();
        f_ResetAudioMixerState();
        f_SetCdAudioMixEnabled(1);
        D_1F80019D = 0;
        D_1F80019C = 0;
        D_1F800250 = 0;
        g_ButtonsPressedThisFrame = 0;
        g_CurrentCooperativeWorker_St138Ptr->a4E = 0;
        g_CurrentCooperativeWorker_St138Ptr->a4C++;
        break;
    case 1:
        if (func_80112660(0) != 0) {
            g_CurrentCooperativeWorker_St138Ptr->a4C++;
        } else if (D_1F800250 >= 0x466 && g_ButtonsPressedThisFrame != 0) {
            D_1F80019D = 1;
        }
        break;
    case 2:
        f_ResetAudioMixerState();
        f_SetCdAudioMixEnabled(1);
        D_1F80019D = 0;
        D_1F80019C = 0;
        D_1F800250 = 0;
        g_CurrentCooperativeWorker_St138Ptr->a4E = 0;
        g_CurrentCooperativeWorker_St138Ptr->a4C++;
        break;
    case 3:
        if (func_80112660(1) != 0) {
            g_CurrentCooperativeWorker_St138Ptr->a4C++;
        }
        break;
    case 4:
        f_StopVoicePlayback();
        g_CurrentCooperativeWorker_St138Ptr->a4A = 4;
        g_CurrentCooperativeWorker_St138Ptr->a4C = 0;
        g_CurrentCooperativeWorker_St138Ptr->a4E = 0;
        break;
    }
}

extern u8 g_SceneState[];
extern s16 g_Tomba_health;
extern u8 g_Travelling;
extern u16 D_1F800194;
extern u8 g_DiscReadPending_s8Array;
extern u8 g_IntroCutscene;
extern u8 g_UsingItem;
extern u8 g_CameraState_u8Array[];
extern u8 g_Tomba[];
/* f_ContinueAreaAtState6, inlined */
static inline void inl_80108DA4(void)
{
    u8 *p;

    if (g_GameplayPhase >= 5) {
        f_SetDoubleBufferedClearEnabled(0);
    }
    p = g_CurrentCooperativeWorker;
    *(s16 *)(p + 0x4A) = 1;
    *(s16 *)(p + 0x4C) = 2;
    *(s16 *)(p + 0x4E) = 6;
}
static inline u8 *GS(void)
{
    return (u8 *)&g_GameState;
}
/* The game itself, one call per frame. +0x4E of the worker is the phase: 1 is ordinary play, the others are
 * entering an area, coming back from an interior, dying and leaving for another area. */
void f_UpdateGameplayPhase(void)
{
    u8 c;
    u8 *g;

    switch (U16_AT(g_CurrentCooperativeWorker, 0x4E)) {
    case 0: /* enter the area: reset everything and place Tomba, the actors and the camera */
        f_ResetResidentRuntimeSystems();
        f_ResetAreaTransientState();
        f_SpawnAreaEffects();
        f_SpawnAreaActors();
        f_ResetAudioMixerState();
        f_InitializeTombaAreaEntryState();
        f_InitializeAreaCameraState();
        { u8 *p1 = g_CurrentCooperativeWorker;
        U16_AT(p1, 0x4E) = 1;
        p1[0x6B] = 0; }
        /* A new game starts with the opening scene; area 0x15 has its own loop. */
        if (GS()[0x2C] == 2) {
            U16_AT(g_CurrentCooperativeWorker, 0x4E) = 9;
        } else if (g_GameState.area == 8) {
            func_80114B90();
        } else if (*(u16 *)&g_GameState == 0x15) {
            U16_AT(g_CurrentCooperativeWorker, 0x4E) = 0xB;
            break;
        }
        f_PlayAreaBackgroundTrack(g_GameState.area);
        break;
    case 5: /* an interior of area 7 was left */
        if (g_GameState.area == 7) {
            func_801128BC();
            f_ApplyCurrentAreaClearColor();
        }
        U16_AT(g_CurrentCooperativeWorker, 0x4E) = 1;
        f_UpdateGameplayFrame();
        break;
    case 4: /* an interior was left */
        f_LeaveCurrentAreaInterior();
        f_ApplyCurrentAreaClearColor();
        U16_AT(g_CurrentCooperativeWorker, 0x4E) = 1;
    case 1: /* play */
        f_UpdateGameplayFrame();
        /* Tomba is out: with health left he comes back at the entrance. */
        if ((s8)g_SceneState[5] == 3) {
            if (g_SceneState[7] == 0) {
                f_StopAllAudioPlayback();
                if (g_Tomba_health != 0) {
                    g_Travelling = 1;
                    D_1F800194 = g_Tomba_health;
                    U16_AT(g_CurrentCooperativeWorker, 0x4E) = 0;
                } else {
                    U16_AT(g_CurrentCooperativeWorker, 0x4E)++;
                }
            }
        } else if (g_SceneState[0x31] != 0 && g_SceneState[7] == 0) {
            /* He is leaving by a door or by a warp. */
            if (g_SceneState[0x31] == 8) {
                { u8 *p2 = g_CurrentCooperativeWorker;
                U16_AT(p2, 0x4A) = 3;
                U16_AT(p2, 0x4C) = 0;
                U16_AT(p2, 0x4E) = 0; }
            } else {
                inl_80108DA4();
            }
        }
        break;
    case 2: /* no health: clear his conditions */
        f_ApplyTombaStatusCommand(g_Tomba, 0xC);
        U16_AT(g_CurrentCooperativeWorker, 0x4E)++;
    case 3: /* and go to the game over screen */
        f_StopAllAudioPlayback();
        if (g_GameState.area == 8) {
            func_80114B90();
        }
        { u8 *p3 = g_CurrentCooperativeWorker;
        U16_AT(p3, 0x4A) = 2;
        U16_AT(p3, 0x4C) = 0;
        U16_AT(p3, 0x4E) = 0; }
        f_SetDoubleBufferedClearColor(0, 0, 0);
        break;
    case 6: /* load the next area; the destination is area << 8 | entrance */
        if (g_Tomba_health != 0) {
            g_Travelling = 1;
            D_1F800194 = g_Tomba_health;
        }
        f_StopAllAudioPlayback();
        g = g_SceneState;
        g_GameState.area = (U16_AT(g, 0x32) >> 8) & 0x1F;
        ((u8 *)&g_GameState)[1] = g[0x32] & 0x3F;
        if (g[0x31] == 7) {
            func_80114B90();
            g[0x31] = 3;
        }
        /* 3 loads everything again, the others only what changes. */
        if (g[0x31] != 3) {
            { u8 *p4 = g_CurrentCooperativeWorker;
            s32 t;
            U16_AT(p4, 0x48) = 2;
            t = g_GameplayPhase;
            U16_AT(p4, 0x4A) = 5;
            U16_AT(p4, 0x4E) = 0;
            U16_AT(p4, 0x4C) = t; }
        } else {
            f_ResetControllerVibration();
            { u8 *p5 = g_CurrentCooperativeWorker;
            U16_AT(p5, 0x48) = 2;
            U16_AT(p5, 0x4A) = 1;
            U16_AT(p5, 0x4C) = 1;
            U16_AT(p5, 0x4E) = 0; }
        }
        break;
    case 7: /* opening skipped: load the first area for real */
        if (f_StartIndexedAreaPoolLoad(1) != 0) {
            U16_AT(g_CurrentCooperativeWorker, 0x4E)++;
        }
        break;
    case 8: /* and start in it */
        if (g_DiscReadPending_s8Array != 0) {
            g_IntroCutscene = 4;
            g_GameplayPhase = 0;
            g_SceneState[0x31] = 3;
            U16_AT(g_SceneState, 0x32) = 0;
            { St138 *m = g_CurrentCooperativeWorker_St138Ptr;
            { s32 one = 1; m->a4A = one; }
            m->a4C = 2;
            m->a4E = 6; }
        }
        break;
    case 9: /* opening scene; START skips it */
        f_UpdateGameplayFrame();
        if (g_IntroCutscene == 2 && (g_ButtonsPressedThisFrame & 8)) {
            { u8 *p7 = g_CurrentCooperativeWorker;
            U16_AT(p7, 0x4E)++;
            g_UsingItem = 1;
            p7[0x6E] = 0x1F; }
        }
        break;
    case 10: /* fading out after the skip */
        f_UpdateGameplayFrame();
        c = -(g_CurrentCooperativeWorker[0x6E] * 8);
        f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 0, 0);
        g_CurrentCooperativeWorker[0x6E]--;
        { u8 *p8 = g_CurrentCooperativeWorker;
        if (p8[0x6E] == 0) {
            U16_AT(p8, 0x4E) = 7;
            f_StopVoicePlayback();
        } }
        break;
    case 11: /* area 0x15 */
        func_8010957C(g_CameraState_u8Array);
        break;
    }
}

/* f_ReturnToAreaState3, inlined */
static inline void inl_80108D80(void)
{
    u8 *p = g_CurrentCooperativeWorker;

    *(s16 *)(p + 0x4A) = 1;
    *(s16 *)(p + 0x4C) = 2;
    *(s16 *)(p + 0x4E) = 3;
}
void f_UpdateInteriorStage(void)
{
    u8 *p = g_CurrentCooperativeWorker;
    u8 *q;

    switch (*(u16 *)(p + 0x4E)) {
    case 0:
        *(u16 *)(p + 0x4E) = 1;
        f_EnterCurrentAreaInterior();
        f_SetDoubleBufferedClearColor(0, 0, 0);
    case 1:
        f_UpdateInteriorFrame();
        if ((s8)g_SceneState[5] == 3) {
            if (g_SceneState[7] == 0) {
                f_StopAllAudioPlayback();
                q = g_CurrentCooperativeWorker;
                *(s16 *)(q + 0x4C) = 2;
                if (g_Tomba_health != 0) {
                    g_Travelling = 1;
                    D_1F800194 = g_Tomba_health;
                    *(s16 *)(q + 0x4E) = 0;
                } else {
                    *(s16 *)(q + 0x4E) = 2;
                }
            }
        } else if (g_SceneState[0x31] != 0 && g_SceneState[7] == 0) {
            if (g_SceneState[0x31] == 8) {
                inl_80108D80();
            } else {
                inl_80108DA4();
            }
        }
        break;
    case 2:
        *(u16 *)(p + 0x4E) = 1;
        break;
    }
}

extern u8 D_1F800136_u8;
extern u16 g_FrameCounter;
typedef struct { u8 pad0[8]; s32 frames; } GameFrames;
/* f_UpdateGameplayFrame, inlined */
static inline void inl_80108B0C(void)
{
    g_FrameCounter++;
    ((GameFrames *)&g_GameState)->frames++;
    if (D_1F800136_u8 == 0) {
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
    if (D_1F800136_u8 < 2) {
        f_DrawGameplayFrame();
    }
    f_UpdateInGameMenus();
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
}
/* f_UpdateInteriorFrame, inlined */
static inline void inl_80108BE4(void)
{
    g_FrameCounter++;
    ((GameFrames *)&g_GameState)->frames++;
    if (D_1F800136_u8 == 0) {
        f_DispatchTombaAreaUpdate();
        f_UpdateActiveWorldActors();
        f_UpdateAreaEffects();
        f_UpdateActorsActiveInPause();
        f_UpdateGameplayHudAndEventNotifications();
        f_UpdatePopupManager();
        f_UpdateTemplateEffects();
        f_RunCurrentAreaActorContacts();
        f_UpdateCameraController();
    }
    if (D_1F800136_u8 < 2) {
        f_DrawPresentationFrame();
    }
    f_UpdateInGameMenus();
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
}
void f_UpdateStageWithInteriors(void)
{
    u8 *p;

    switch (*(u16 *)(g_CurrentCooperativeWorker + 0x4E)) {
    case 0:
        p = g_CurrentCooperativeWorker;
        p[0x6B] = 0;
        (*(u16 *)(p + 0x4E))++;
        f_ResetResidentRuntimeSystems();
        f_ResetAreaTransientState();
        f_SpawnAreaEffects();
        f_SpawnAreaActors();
        f_ResetAudioMixerState();
        f_InitializeTombaAreaEntryState();
        f_InitializeAreaCameraState();
        f_PlayAreaBackgroundTrack(g_GameState.area);
        break;
    case 1:
        inl_80108B0C();
        if (g_SceneState[0x31] != 0 && g_SceneState[7] == 0) {
            if (g_SceneState[0x31] == 1) {
                inl_80108DA4();
            } else {
                inl_80108D80();
            }
        }
        break;
    case 2:
        f_EnterCurrentAreaInterior();
        (*(u16 *)(g_CurrentCooperativeWorker + 0x4E))++;
    case 3:
        inl_80108BE4();
        if (g_SceneState[0x31] != 0 && g_SceneState[7] == 0) {
            inl_80108DA4();
        }
        break;
    case 4:
        f_LeaveCurrentAreaInterior();
        *(u16 *)(g_CurrentCooperativeWorker + 0x4E) = 1;
        break;
    case 5:
        if (g_GameState.area == 7) {
            func_801128BC();
        }
        g_CurrentCooperativeWorker_St138Ptr->a4E = 1;
        inl_80108B0C();
        break;
    }
}

void f_UpdateTrolleyRaceStage(void)
{
    u8 *p = g_CurrentCooperativeWorker;
    u8 *q;

    if (*(u16 *)(p + 0x4E) == 0) {
        (*(u16 *)(p + 0x4E))++;
        p[0x6B] = 0;
        f_ResetResidentRuntimeSystems();
        f_ResetAreaTransientState();
        f_SpawnAreaEffects();
        f_ResetAudioMixerState();
        f_InitializeTombaAreaEntryState();
        f_InitializeAreaCameraState();
        f_PlayAreaBackgroundTrack(g_GameState.area);
        return;
    }
    f_UpdateTrolleyRaceFrame();
    if ((s8)g_SceneState[5] == 3) {
        if (g_SceneState[7] == 0) {
            if (g_Tomba_health != 0) {
                g_Travelling = 1;
                D_1F800194 = g_Tomba_health;
            }
            *(s16 *)(g_CurrentCooperativeWorker + 0x4E) = 0;
        }
    } else if (g_SceneState[0x31] == 3 && g_SceneState[7] == 0) {
        g_SceneState[0x31] = 2;
        g_GameplayPhase = 2;
        q = g_CurrentCooperativeWorker;
        *(s16 *)(q + 0x4A) = 1;
        *(s16 *)(q + 0x4C) = 2;
        *(s16 *)(q + 0x4E) = 6;
    }
}

void f_UpdateRestartedAreaStage(void)
{
    u8 *p;

    if (*(u16 *)(g_CurrentCooperativeWorker + 0x4E) == 0) {
        if (g_GameState.area == 5) {
            g_GameState.pad1[0] = 3;
        }
        f_ResetResidentRuntimeSystems();
        f_ResetAreaTransientState();
        f_SpawnAreaEffects();
        f_SpawnAreaActors();
        f_ResetAudioMixerState();
        f_InitializeTombaAreaEntryState();
        f_InitializeAreaCameraState();
        p = g_CurrentCooperativeWorker;
        *(s16 *)(p + 0x4E) = 1;
        p[0x6B] = 0;
        f_PlayAreaRestartBackgroundTrack(g_GameState.area);
        return;
    }
    inl_80108B0C();
    if ((s8)g_SceneState[5] == 3) {
        if (g_SceneState[7] == 0) {
            if (g_Tomba_health != 0) {
                g_GameState.pad1[0xF] = 1;
                D_1F800194 = g_Tomba_health;
            }
            *(s16 *)(g_CurrentCooperativeWorker + 0x4E) = 0;
        }
    } else if (g_SceneState[0x31] == 3 && g_SceneState[7] == 0) {
        inl_80108DA4();
    }
}

extern u8 D_80108F78[];
extern u8 D_80108F84[];
extern u8 D_80108F90[];
void f_SetUpAreaLoadingScene(void)
{
    Tomba *tomba = g_Tomba;
    u8 *e = g_CameraState_u8Array;
    u8 *o;

    if (g_GameplayPhase == 2) {
        tomba->flags = 0;
    } else {
        tomba->flags = 3;
    }
    tomba->x = 0x3E8;
    tomba->y = -0x3E8;
    tomba->z = 0xBB8;
    tomba->rotY = 0xC00;
    if (g_GameplayPhase < 3) {
        f_SetCameraTransform(e, D_80108F78);
        f_SnapCameraPositionAndRebuildView(e, e + 0x38);
        o = f_SpawnTransientEffect(0x19, 0);
        *(s16 *)(o + 0x2C) = tomba->x;
        *(s16 *)(o + 0x2E) = tomba->y + 0x82;
        *(s16 *)(o + 0x30) = tomba->z + 0x1194;
    } else {
        if (g_GameplayPhase == 3) {
            f_SetCameraTransform(e, D_80108F84);
        } else {
            f_SetCameraTransform(e, D_80108F90);
        }
        o = f_SpawnTransientEffect(0x23, 0);
        *(s16 *)(o + 0x2C) = tomba->x;
        *(s16 *)(o + 0x2E) = tomba->y;
        *(s16 *)(o + 0x30) = tomba->z;
        *(s16 *)(e + 0x70) = 0xC00;
        f_UpdateOrbitingCamera();
    }
    f_PlaySequencedMusic(8);
}

extern u8 D_800452C0[];
/* f_DrawLoadingFadeOut, inlined */
static inline void inl_80108E58(void)
{
    u8 c = g_CurrentCooperativeWorker[0x6B] * 8;

    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 0, 4);
    g_CurrentCooperativeWorker[0x6B]--;
}
/* f_DrawLoadingFadeIn, inlined */
static inline void inl_80108EBC(void)
{
    u8 c = -(g_CurrentCooperativeWorker[0x6B] * 8);

    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 1, 4);
    g_CurrentCooperativeWorker[0x6B]--;
}
void f_UpdateAreaLoadingScene(void)
{
    u8 *p, *q, *r, *t, *w;

    switch (*(u16 *)(g_CurrentCooperativeWorker + 0x4E)) {
    case 0:
        D_1F800234 = 1;
        f_InitializeTombaAndAttackPool();
        f_InitializeActorPools();
        f_InitializeModelPartPool();
        f_SetUpAreaLoadingScene();
        p = g_CurrentCooperativeWorker;
        p[0x6B] = 0x1F;
        (*(u16 *)(p + 0x4E))++;
        f_DrawFullscreenOverlay(0xFFFFFF, 0, 4);
        f_StartCooperativeWorker(D_800452C0, g_GameState.area, 0, 1);
        break;
    case 1:
        inl_80108E58();
        q = g_CurrentCooperativeWorker;
        if (q[0x6B] == 0) {
            (*(u16 *)(q + 0x4E))++;
        }
        goto common;
    case 2:
        if (g_DiscReadPending_s8Array != 0) {
            r = g_CurrentCooperativeWorker;
            r[0x6B] = 0x1F;
            (*(u16 *)(r + 0x4E))++;
        }
        goto common;
    case 3:
        inl_80108EBC();
        t = g_CurrentCooperativeWorker;
        if (t[0x6B] == 0) {
            (*(u16 *)(t + 0x4E))++;
            f_SetDoubleBufferedClearEnabled(0);
        }
    common:
        f_UpdateTombaInPresentation();
        f_UpdateOrbitingCamera();
        f_UpdatePresentationActors();
        f_DrawTombaAndPresentationActors();
        break;
    case 4:
        f_StopSequencedMusic();
        w = g_CurrentCooperativeWorker;
        *(s16 *)(w + 0x48) = 2;
        *(s16 *)(w + 0x4A) = 1;
        *(s16 *)(w + 0x4C) = 1;
        *(s16 *)(w + 0x4E) = 0;
        break;
    }
}

void f_UpdateScanlineAreaTransition(void)
{
    St138 *m = g_CurrentCooperativeWorker_St138Ptr;
    switch (m->a4E) {
    case 0:
        D_1F800234 = 1;
        m->a4E++;
        f_StartCooperativeWorker(D_800452C0, g_GameState.area, 0, 1);
        break;
    case 1:
        f_InitializeAreaTransitionGradientScanlines();
        g_CurrentCooperativeWorker_St138Ptr->a4E++;
        break;
    case 2:
        if (g_DiscReadPending != 0) {
            m->a48 = 2;
            m->a4A = 1;
            m->a4C = 1;
            m->a4E = 0;
        } else {
            f_DrawAreaTransitionGradientScanlines();
        }
        break;
    }
}

void f_UpdateTiledAreaTransition(void)
{
    switch (g_CurrentCooperativeWorker_St138Ptr->a4E) {
    case 0:
        f_PlaySequencedMusic(9);
        f_DrawAreaTransitionFramebufferTiles();
        g_CurrentCooperativeWorker_St138Ptr->a4E++;
        D_1F800234 = 1;
        f_StartCooperativeWorker(D_800452C0, g_GameState.area, 0, 1);
        break;
    case 1:
        f_DrawAreaTransitionFramebufferTiles();
        g_CurrentCooperativeWorker_St138Ptr->a4E++;
        break;
    case 2:
        f_DrawAreaTransitionRotatingFramebufferTiles();
        if (g_DiscReadPending != 0) {
            f_StopSequencedMusic();
            g_CurrentCooperativeWorker_St138Ptr->a48 = 2;
            g_CurrentCooperativeWorker_St138Ptr->a4A = 1;
            g_CurrentCooperativeWorker_St138Ptr->a4C = 1;
            g_CurrentCooperativeWorker_St138Ptr->a4E = 0;
        }
        break;
    }
}

extern s16 D_1F800240;
extern u8 D_80044F58[];
void f_UpdateStripCollapseAreaTransition(void)
{
    switch (g_CurrentCooperativeWorker_St138Ptr->a4E) {
    case 0:
        f_PlaySequencedMusic(9);
        f_DrawAreaTransitionFramebufferTiles();
        D_1F800234 = 1;
        g_CurrentCooperativeWorker_St138Ptr->a4E++;
        f_StartCooperativeWorker(D_80044F58, (D_1F800240 + 0x1A) & 0xFF, 0, 1);
        break;
    case 2:
        f_DrawAreaTransitionRotatingFramebufferTiles();
        if (g_DiscReadPending_s8Array != 0) {
            g_CurrentCooperativeWorker_St138Ptr->a4E++;
            f_StopSequencedMusic();
            f_PlayOrStopVoiceLine(9);
            f_InitializeAreaTransitionStripCollapse();
        }
        break;
    case 3:
        if (f_UpdateAndDrawAreaTransitionStripCollapse() != 0) {
            f_StopVoicePlayback();
            g_CurrentCooperativeWorker_St138Ptr->a4E++;
        }
        break;
    case 4:
        f_PlaySequencedMusic(8);
        f_DrawAreaTransitionFramebufferTiles();
        g_CurrentCooperativeWorker_St138Ptr->a4E++;
        f_StartCooperativeWorker(D_800452C0, g_GameState.area, 0, 1);
        break;
    case 1:
    case 5:
        f_DrawAreaTransitionFramebufferTiles();
        g_CurrentCooperativeWorker_St138Ptr->a4E++;
        break;
    case 6:
        f_DrawAreaTransitionRotatingFramebufferTiles();
        if (g_DiscReadPending_s8Array != 0) {
            St138 *m;
            f_StopSequencedMusic();
            m = g_CurrentCooperativeWorker_St138Ptr;
            m->a48 = 2;
            m->a4A = 1;
            m->a4C = 1;
            m->a4E = 0;
        }
        break;
    }
}

typedef struct { u8 pad[0x48]; u16 a48, a4A, a4C, a4E; s16 a50; u8 pad2[0x19]; u8 b6B; } St138b;
extern St138b *g_CurrentCooperativeWorker_St138bPtr;
extern u8 g_ControllerPort1Status;
extern u16 D_1F800176;
extern u8 g_Tomba_state;
extern u8 g_ScriptedInteractionMode;
extern u8 D_800BF819_u8;
extern u8 D_1F800232;
/* The menus that stop the game. b6B is the open one: 0 none, 1 the START menu, 3 options, 4 load, 5 quit, 6 the
 * pause menu, 8 save. */
void f_UpdateInGameMenus(void)
{
    u16 pad;
    switch (g_CurrentCooperativeWorker_St138bPtr->b6B) {
    case 0:
        if (g_SceneState[7] != 0) return;
        if (g_SceneState[0x44] != 0) return;
        if (g_IntroCutscene != 4) return;
        if (g_DiscReadPending_s8Array == 0) return;
        pad = g_ButtonsPressedThisFrame;
        /* START, or the controller was pulled out. */
        if ((pad & 8) || g_ControllerPort1Status != 0) {
            if (!(g_StreamedAudioStatusFlags & 4)) {
                f_RequestStreamedAudioStop();
            }
            g_CurrentCooperativeWorker_St138bPtr->b6B = 1;
            D_1F800136_u8 = 1;
            g_SceneState[0] = 0;
            g_SceneState[0x42] = 0;
            f_PlaySequencedMusic(0);
        } else if (pad & D_1F800176) {
            /* The items button, only while Tomba is in control. */
            if (g_SceneState[0x16] == 0) return;
            if (g_Tomba_state != 1) return;
            if (((s8)g_SceneState[5] | g_ScriptedInteractionMode | g_SceneState[0x31]) != 0) return;
            if (g_SceneState[0x10] == 1) return;
            if (g_SceneState[0x10] == 3) return;
            g_CurrentCooperativeWorker_St138bPtr->b6B = 6;
            D_1F800136_u8 = 1;
            g_CurrentCooperativeWorker_St138bPtr->a50 = 0;
        }
        break;
    case 1: /* START menu */
        f_DrawFullscreenOverlay(0x808080, 0, 4);
        f_UpdateStartMenuInput();
        break;
    case 3: /* options */
        f_UpdateOptionsMenu();
        break;
    case 4: /* load a game */
        f_UpdateStartMenuTransition(0, 1);
        break;
    case 5: /* quit? */
        f_DrawQuitConfirmationMenu(g_SceneState[0]);
        pad = g_ButtonsPressedThisFrame;
        if (pad & 0x4000) {
            switch (g_SceneState[0]) {
            case 0: /* yes: to the title screen */
                f_StopAllAudioPlayback();
                g_CurrentCooperativeWorker_St138bPtr->a4A = 4;
                g_CurrentCooperativeWorker_St138bPtr->a4C = 0;
                g_CurrentCooperativeWorker_St138bPtr->a4E = 0;
                break;
            case 1: /* no: go on playing */
                g_CurrentCooperativeWorker_St138bPtr->b6B = 0;
                D_1F800136_u8 = 0;
                g_SceneState[0x11] = 8;
                f_RestoreGameplayClearColor();
                f_PlaySoundEffect(0x11, 0, 0);
                break;
            }
        } else if (pad & 0x10) {
            if (g_SceneState[0] != 0) {
                g_SceneState[0]--;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        } else if (pad & 0x40) {
            if (g_SceneState[0] == 0) {
                g_SceneState[0]++;
                f_PlaySoundEffect(0x15, 0, 0);
            }
        }
        break;
    case 6: /* pause menu, or what some areas show instead */
        if (g_GameState.area == 3) {
            func_8011185C();
        } else if (g_GameState.area == 5) {
            if (((u8 *)&g_GameState)[0x153] & 0x80) {
                func_8010A704();
            } else {
                f_UpdateOpenPauseMenu();
            }
        } else if (g_GameState.area == 0x14 && (((u8 *)&g_GameState)[0x153] & 0x80)) {
            func_80110938();
        } else {
            f_UpdateOpenPauseMenu();
        }
        break;
    case 7: /* a saved game was loaded: start again from it */
        f_StopAllAudioPlayback();
        g_RestoreSavedPositionOnAreaEntry = 1;
        g_CurrentCooperativeWorker_St138bPtr->a48 = 1;
        g_CurrentCooperativeWorker_St138bPtr->a4A = 0;
        g_CurrentCooperativeWorker_St138bPtr->a4C = 0;
        g_CurrentCooperativeWorker_St138bPtr->a4E = 0;
        break;
    case 8: /* save the game */
        f_UpdateStartMenuTransition(1, 1);
        break;
    case 10:
        func_80121040();
        break;
    case 2: /* close */
    case 9:
    case 11:
        g_CurrentCooperativeWorker_St138bPtr->b6B = 0;
        D_1F800136_u8 = 0;
        D_800BF819_u8 = 8;
        f_RestoreGameplayClearColor();
        break;
    }
    D_1F800232 = 0;
    g_SceneState[0x16] &= 2;
}

extern u8 g_SceneState_u8;
/* Moves through the three lines of the START menu (options, load, quit) and opens the chosen one. */
void f_UpdateStartMenuInput(void)
{
    u16 b;
    u8 *p;
    u8 k;

    f_DrawStartMenu();
    b = g_ButtonsPressedThisFrame;
    if (b & 0x10) {
        if (g_SceneState_u8 != 0) {
            g_SceneState_u8--;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (b & 0x40) {
        if (g_SceneState_u8 < 2) {
            g_SceneState_u8++;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (b & 0x2008) {
        g_CurrentCooperativeWorker[0x6B] = 2;
        f_PlaySequencedMusic(1);
    } else if (b & 0x4000) {
        g_CurrentCooperativeWorker[0x6B] = g_SceneState_u8 + 3;
        p = g_CurrentCooperativeWorker;
        *(s16 *)(p + 0x50) = 0;
        k = p[0x6B];
        if (k == 3) {
            g_SceneState_u8 = 0;
        } else {
            if (k == 4) {
                g_SceneState_u8 = 0;
            } else {
                g_SceneState_u8 = 1;
            }
            f_SetDoubleBufferedClearColor(0, 0, 0);
        }
        D_1F800136_u8 = 2;
        f_PlaySoundEffect(0x11, 0, 0);
    }
}

void f_UpdateOpenPauseMenu(void)
{
    u8 *p = g_CurrentCooperativeWorker;
    s32 s = *(u16 *)(p + 0x50);

    switch (s) {
    case 0:
    case 1:
        *(s16 *)(p + 0x50) = s + 1;
        break;
    case 2:
        *(s16 *)(p + 0x50) = 3;
        f_SetDoubleBufferedClearEnabled(0);
        D_1F800136_u8 = 2;
        f_ClearPauseMenuState();
        break;
    case 3:
        if (f_UpdatePauseMenu() != 0) {
            *(s16 *)(g_CurrentCooperativeWorker + 0x50) = 0;
            g_CurrentCooperativeWorker[0x6B] = 0;
            D_1F800136_u8 = 0;
            D_800BF819_u8 = 8;
            f_RestoreGameplayClearColor();
        }
        break;
    }
}

s32 f_StartNewGame(void) {
    void *temp_v0;

    temp_v0 = *(void **)0x1F800138;
    S16_AT(temp_v0, 0x48) = 2;
    S16_AT(temp_v0, 0x4A) = 0;
    S16_AT(temp_v0, 0x4C) = 0;
    S8_AT(temp_v0, 0x69) = 0;
    f_StartNewGameValues();
    return f_UpdateSettings();
}

extern u8 D_1F8001FF;
extern s16 D_1F800278;
void f_StartLoadedGame(void)
{
    u8 *p = g_CurrentCooperativeWorker;

    *(s16 *)(p + 0x48) = 2;
    *(s16 *)(p + 0x4A) = 1;
    *(s16 *)(p + 0x4C) = 0;
    p[0x69] = 0;
    D_1F8001FF = 0xFF;
    D_1F800278 = 0;
    f_CommitPendingSettings();
    D_1F800206 = 0;
    g_GameplayPhase = 0;
    D_1F800234 = 0;
}

void f_UpdateGameMode(void)
{
    switch (*(u16 *)(g_CurrentCooperativeWorker + 0x4A)) {
    case 0:
        f_UpdateIntroMode();
        break;
    case 1:
        f_UpdateAreaMode();
        break;
    case 2:
        f_UpdateGameOverScreen();
        break;
    case 3:
        f_PlayEndingMovies();
        break;
    case 4:
        f_ReturnToTitle();
        break;
    case 5:
        f_UpdateAreaChangeMode();
        break;
    }
}

void f_UpdateIntroMode(void)
{
    u8 pad[0x10];
    u8 *p = g_CurrentCooperativeWorker;

    switch (*(u16 *)(p + 0x4C)) {
    case 0:
        switch (*(u16 *)(p + 0x4E)) {
        case 0:
            f_SetDoubleBufferedClearColor(0, 0, 0);
            p = g_CurrentCooperativeWorker;
            *(s16 *)(p + 0x50) = 0;
            (*(s16 *)(p + 0x4E))++;
            break;
        case 1:
            func_80109450();
            break;
        }
        break;
    case 1:
        *(s16 *)(p + 0x4C) = 0;
        (*(s16 *)(p + 0x4A))++;
        break;
    }
}

extern u8 D_80108F60[];
void f_UpdateAreaMode(void)
{
    switch (*(u16 *)(g_CurrentCooperativeWorker + 0x4C)) {
    case 0:
        f_ResetControllerVibration();
        f_StartCooperativeWorker(D_800452C0, g_GameState.area, 0, 2);
    case 1:
        D_1F800234 = 0;
        *(s16 *)(g_CurrentCooperativeWorker + 0x4C) = D_80108F60[g_GameState.area];
        break;
    case 2:
        f_UpdateGameplayPhase();
        break;
    case 3:
        f_UpdateInteriorStage();
        break;
    case 4:
        f_UpdateStageWithInteriors();
        break;
    case 5:
        f_UpdateTrolleyRaceStage();
        break;
    case 6:
        f_UpdateRestartedAreaStage();
        break;
    }
}

void f_ReturnToTitle(void)
{
    switch (*(u16 *)(g_CurrentCooperativeWorker + 0x4C)) {
    case 0:
        f_StopAllAudioPlayback();
        (*(s16 *)(g_CurrentCooperativeWorker + 0x4C))++;
        break;
    case 1:
        g_CurrentCooperativeWorker[0x69] = 0;
        g_CurrentCooperativeWorker[0x6A] = 0;
        g_CurrentCooperativeWorker[0x6B] = 0;
        *(s16 *)(g_CurrentCooperativeWorker + 0x4A) = 0;
        *(s16 *)(g_CurrentCooperativeWorker + 0x4C) = 0;
        *(s16 *)(g_CurrentCooperativeWorker + 0x4E) = 0;
        f_RestartCurrentWorkerForGameplayOverlay(1);
        break;
    }
}

void f_UpdateAreaChangeMode(void)
{
    u8 *p;

    switch (*(u16 *)(g_CurrentCooperativeWorker + 0x4C)) {
    case 0:
    case 9:
        p = g_CurrentCooperativeWorker;
        *(s16 *)(p + 0x48) = 2;
        *(s16 *)(p + 0x4A) = 1;
        *(s16 *)(p + 0x4C) = 0;
        *(s16 *)(p + 0x4E) = 0;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        f_UpdateAreaLoadingScene();
        break;
    case 7:
        f_UpdateTiledAreaTransition();
        break;
    case 5:
    case 6:
        f_UpdateScanlineAreaTransition();
        break;
    case 8:
        f_UpdateStripCollapseAreaTransition();
        break;
    }
}

/* One frame of play: Tomba, actors, effects, messages, contacts and camera. */
void f_UpdateGameplayFrame(void)
{
    g_FrameCounter++;
    ((GameFrames *)&g_GameState)->frames++;
    if (D_1F800136_u8 == 0) {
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
    if (D_1F800136_u8 < 2) {
        f_DrawGameplayFrame();
    }
    f_UpdateInGameMenus();
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
}

void f_UpdateInteriorFrame(void)
{
    g_FrameCounter++;
    ((GameFrames *)&g_GameState)->frames++;
    if (D_1F800136_u8 == 0) {
        f_DispatchTombaAreaUpdate();
        f_UpdateActiveWorldActors();
        f_UpdateAreaEffects();
        f_UpdateActorsActiveInPause();
        f_UpdateGameplayHudAndEventNotifications();
        f_UpdatePopupManager();
        f_UpdateTemplateEffects();
        f_RunCurrentAreaActorContacts();
        f_UpdateCameraController();
    }
    if (D_1F800136_u8 < 2) {
        f_DrawPresentationFrame();
    }
    f_UpdateInGameMenus();
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
}

void f_UpdateTrolleyRaceFrame(void)
{
    g_FrameCounter++;
    ((GameFrames *)&g_GameState)->frames++;
    if (D_1F800136_u8 == 0) {
        f_UpdateAreaEffects();
        f_UpdateSecondaryActorLists();
        f_DispatchTombaAreaUpdate();
        f_UpdateGameplayHudAndEventNotifications();
        f_UpdatePopupManager();
        f_UpdateCameraController();
        f_UpdateVisibleMeshCells();
    }
    if (D_1F800136_u8 < 2) {
        func_8010B328();
    }
    f_UpdateInGameMenus();
    f_UpdateDelayedSceneSound();
    f_UpdateAudioSystem();
}

s32 f_StartGameMode3(void) {
    void *temp_v0;

    temp_v0 = *(void **)0x1F800138;
    S16_AT(temp_v0, 0x4A) = 3;
    S16_AT(temp_v0, 0x4C) = 0;
    S16_AT(temp_v0, 0x4E) = 0;
    return (s32) temp_v0;
}

void f_ReturnToAreaState3(void)
{
    u8 *p = g_CurrentCooperativeWorker;

    *(s16 *)(p + 0x4A) = 1;
    *(s16 *)(p + 0x4C) = 2;
    *(s16 *)(p + 0x4E) = 3;
}

void f_ContinueAreaAtState6(void)
{
    u8 *p;

    if (g_GameplayPhase >= 5) {
        f_SetDoubleBufferedClearEnabled(0);
    }
    p = g_CurrentCooperativeWorker;
    *(s16 *)(p + 0x4A) = 1;
    *(s16 *)(p + 0x4C) = 2;
    *(s16 *)(p + 0x4E) = 6;
}

void f_SetUpAreaStage(void)
{
    u8 *p;

    f_ResetResidentRuntimeSystems();
    f_ResetAreaTransientState();
    f_SpawnAreaEffects();
    f_SpawnAreaActors();
    f_ResetAudioMixerState();
    f_InitializeTombaAreaEntryState();
    f_InitializeAreaCameraState();
    p = g_CurrentCooperativeWorker;
    *(s16 *)(p + 0x4E) = 1;
    p[0x6B] = 0;
}

void f_DrawLoadingFadeOut(void)
{
    u8 c = g_CurrentCooperativeWorker[0x6B] * 8;

    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 0, 4);
    g_CurrentCooperativeWorker[0x6B]--;
}

void f_DrawLoadingFadeIn(void)
{
    u8 c = -(g_CurrentCooperativeWorker[0x6B] * 8);

    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 1, 4);
    g_CurrentCooperativeWorker[0x6B]--;
}

extern s8 D_1F800136[];
extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 D_800BF819;
s32 f_ResumeFromPause(void) {
    S8_AT(*((void **)g_CurrentCooperativeWorker_s8Array), 0x6B) = 0;
    *((s8 *)D_1F800136) = 0;
    D_800BF819 = 8;
    return f_RestoreGameplayClearColor();
}
