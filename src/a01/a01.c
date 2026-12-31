/* BIN/A01.BIN: the Pipe Area, the large mine underground. An area overlay: its actors, its terrain and drawing
 * rules, and its scenes. Only one area is in memory at a time, so the same address holds other code in another
 * area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

typedef struct {
    u8 pad[0xD0];
    s32 *p0;
    u8 pad2[8];
    s32 *p1;
} PairOwner;

typedef struct { u8 pad[0x58]; s16 h58; u8 pad2[0x140 - 0x5A]; s16 h140; s16 h142; u8 pad3[0x16B - 0x144]; u8 b16B; } TS_6cff;
extern u8 g_SceneState_u8Array[];
extern u8 g_ScriptedInteractionMode;
extern u8 *g_CurrentCooperativeWorker;
extern s32 D_1F800184;
extern s16 D_1F800210;

void f_InitializeMineTomba(Tomba *tomba)
{
    u8 *g;
    u8 *e;
    s32 v;
    u8 *p;
    u8 k;
    u8 t;

    f_SpawnTombaMovementHintController(tomba);
    tomba->active = 1;
    g = g_SceneState_u8Array;
    if (g[0xE] != 0 && (k = g[0xF]) == 2) {
        f_BeginScriptedInteractionAudio(1, 1);
        D_1F800184 = 0;
        tomba->forcedOrientation = 8;
        ((TS_6cff *)tomba)->h140 = 0x400;
        D_1F800210 = 0x400;
        ((TS_6cff *)tomba)->h142 = 0;
        ((TS_6cff *)tomba)->h58 = 0;
        S16_AT(g_CurrentCooperativeWorker, 0x4C) = 3;
        S16_AT(g_CurrentCooperativeWorker, 0x4E) = 1;
        g[0x10] = k;
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
    } else {
        f_UpdateTombaMovementOrientation(tomba);
        tomba->targetYaw = 0;
        tomba->rotZ = 0;
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
        e = (u8 *)&g_GameState;
        if (U16_AT(e, 0x5E6) & 2) {
            t = e[1];
            if ((u32)(t - 7) < 7 || (u32)(t - 0xF) < 7) {
                g_ScriptedInteractionMode = 2;
            }
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
        }
    }
    f_SpawnLinkedActorShadow(tomba);
}

extern u16 g_ButtonsHeld;
extern u16 g_JumpButton;
s32 f_UpdateTombaPulleyHang(Tomba *tomba, u8 *b)
{
    u8 *e = tomba->linked;

    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(tomba, 1);
    f_AdvanceActorSkeletalAnimation(tomba);
    if (f_ResolveTombaGroundTerrainContact(tomba) & 1) {
        tomba->velY = 0;
        tomba->unk50 = 0;
        tomba->unk148 = 0;
        b[0x29] = 0;
        tomba->supportKind = 0;
        AS_S32(tomba->supportTarget) = 0;
        tomba->subState = 0;
        tomba->step = 0;
        f_SetTombaAnimationIfChanged(tomba, 2, 3);
        return 0;
    }
    if (tomba->supportInput == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        s32 s = (rcos(tomba->rotY) * tomba->supportDistance) >> 12;
        s32 c = rsin(tomba->rotY) * tomba->supportDistance;
        tomba->x = U16_AT(e, 0x2C) - s;
        tomba->z = U16_AT(e, 0x34) + (c >> 12);
        S16_AT(tomba, 0x32) = AS_U16(tomba->unk64) + (U16_AT(e, 0x30) + AS_U16(tomba->supportOffsetY));
        return g_ButtonsHeld;
    } else {
        s32 s = (rcos(tomba->rotY) * tomba->supportDistance) >> 12;
        s32 c = rsin(tomba->rotY) * tomba->supportDistance;
        s16 r;
        s32 s2, c2;
        tomba->x = U16_AT(e, 0x2C) - s;
        tomba->z = U16_AT(e, 0x34) + (c >> 12);
        r = (rsin(tomba->rotZ) * tomba->unk64) >> 12;
        s2 = (rcos(tomba->rotY) * r) >> 12;
        c2 = rsin(tomba->rotY) * r;
        tomba->x = AS_U16(tomba->x) - s2;
        tomba->z = AS_U16(tomba->z) + (c2 >> 12);
        S16_AT(tomba, 0x32) = U16_AT(e, 0x30) + AS_U16(tomba->supportOffsetY);
        S16_AT(tomba, 0x32) = U16_AT(tomba, 0x32) + ((rcos(tomba->rotZ) * tomba->unk64) >> 12);
    }
    return 0;
}

extern u8 D_800BF840;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void f_HandleTombaClingDirectionInput(u8 *a, u8 *b) {
    if (++S16_AT(a, 0x42) >= 6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            S16_AT(a, 0x154) = 0;
            S16_AT(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x37, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            S16_AT(a, 0x154) = 0;
            S16_AT(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x37, 0);
            return;
        }
    }
    if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 1) {
        a[7] = 6;
        f_SetTombaAnimationIfChanged(a, 0xA8, 0);
    } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 0) {
        a[7] = 6;
        f_SetTombaAnimationIfChanged(a, 0xA8, 0);
    } else if (g_ButtonsHeld & PAD_UP) {
        a[7] = 5;
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        f_UpdateTombaClingVerticalMotion(a, b, 0);
    } else if (g_ButtonsHeld & PAD_DOWN) {
        a[7] = 5;
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        f_UpdateTombaClingVerticalMotion(a, b, 1);
    } else {
        if (S16_AT(a, 0x42) >= 0x97) {
            D_800BF840 = 0x48;
        }
        if (g_ScriptedInteractionMode == 0) {
            f_UpdateTombaClingVerticalMotion(a, b, 3);
        }
    }
}

extern u16 g_FrameCounter;
extern u16 g_PurifiedAreas;
s32 f_UpdateTombaClingToChain(u8 *a, u8 *b, s32 skip) {
    u8 *p;
    s16 ang;

    a[0x160] = 0;
    if (skip == 0) {
        /* +0x40 counts frames, +0x147 is the side he faces. */
        switch (a[7]) {
        case 0: /* pushing off to turn round it */
            f_AccelerateTombaClingTurn(a);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 1: /* slowing down */
            f_DecelerateTombaClingTurn(a);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 2: /* hang still */
            a[0x5E] = 0;
            S16_AT(a, 0x42) = 0;
            f_SetTombaAnimationIfChanged(a, 0x29, 4);
            S16_AT(a, 0x40) = 0x5A;
            a[7]++;
        case 3: /* still; from time to time he looks round */
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x5A;
                a[7]++;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x28, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x27, 0);
                }
            }
            f_HandleTombaClingDirectionInput(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 4: /* looking round */
            if (--S16_AT(a, 0x40) == 0) {
                a[7]--;
                S16_AT(a, 0x40) = ((rand() & 3) + 3) * 30;
                if (S16_AT(a, 0x42) < 8) {
                    S16_AT(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
            }
            f_HandleTombaClingDirectionInput(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5: /* climbing up or down */
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ButtonsHeld & PAD_UP) {
                if (!(g_FrameCounter & 3)) {
                    f_PlaySoundEffect(0x27, -5, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x34, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 0);
            } else if (g_ButtonsHeld & PAD_DOWN) {
                if (!(g_FrameCounter & 3)) {
                    f_PlaySoundEffect(0x27, -3, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 1);
            } else {
                a[7] = 3;
                S16_AT(a, 0x42) = 8;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                S16_AT(a, 0x40) = 0x5A;
                f_UpdateTombaClingVerticalMotion(a, b, 3);
            }
            break;
        case 6: /* just caught: go on with the direction held */
            if (g_ButtonsHeld & PAD_DIRECTIONS) {
                if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                    a[7] = 0;
                    S16_AT(a, 0x154) = 0;
                    S16_AT(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x37, 0);
                } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                    a[7] = 0;
                    S16_AT(a, 0x154) = 0;
                    S16_AT(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x37, 0);
                } else if (g_ButtonsHeld & PAD_UP) {
                    a[7] = 5;
                    f_SetTombaAnimationIfChanged(a, 0x34, 0);
                    f_UpdateTombaClingVerticalMotion(a, b, 0);
                } else if (g_ButtonsHeld & PAD_DOWN) {
                    a[7] = 5;
                    f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                    f_UpdateTombaClingVerticalMotion(a, b, 1);
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                    f_UpdateTombaClingVerticalMotion(a, b, 3);
                }
            } else {
                S16_AT(a, 0x40) = 0x5A;
                S16_AT(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xA9, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 3);
            }
            break;
        }
    } else {
        f_UpdateTombaClingVerticalMotion(a, b, 3);
    }
    p = *(u8 **)(a + 0x10);
    /* Follow the support: round it, or only in height. */
    if (*(s32 *)(a + 0x158) != 0) {
        ang = S16_AT(a, 0x56) + 0x800;
        S16_AT(a, 0x2E) = S16_AT(p, 0x2C) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
        S16_AT(a, 0x36) = S16_AT(p, 0x34) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
        S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
        if ((a[5] == 4 && a[7] >= 2) || a[5] == 9) {
            if (!(g_PurifiedAreas & 2) && S16_AT(a, 0x32) >= -0xB7B) {
                a[5] = 4;
                a[6] = 3;
                a[7] = 0;
                return 1;
            }
        }
        return 0;
    }
    S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
    return 1;
}

extern u8 D_800BFAD6;
void f_UpdateTombaBurnedWhileHanging(u8 *a)
{
    u8 *b = PTR_AT(a, 0x158);
    s16 v[6];

    switch (a[7]) {
    case 0:
        a[0x146] = 0;
        f_ApplyTombaStatusCommand(a, 1);
        if (D_800BFAD6 == 0 && a[0] == 1) {
            a[0] |= 6;
            f_ApplyTombaEnvironmentalDamage(a, 1);
            if (S16_AT(a, 0x16E) <= 0) {
                S16_AT(a, 0x16E) = 0;
                a[0] = 3;
                a[0x164] = 0;
                a[0x2B] = (S16_AT(a, 0x56) + 0x800) >> 4;
            }
        }
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        S16_AT(a, 0x40) = 0x28;
        a[7]++;
        v[1] = U16_AT(a, 0x2E);
        v[3] = U16_AT(a, 0x32) + U16_AT(a, 0x62);
        v[5] = U16_AT(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0xE, v, -0x50);
        break;
    case 1: {
        s16 ang;
        u8 *c;
        u16 t;

        f_UpdateTombaClingVerticalMotion(a, b, 2);
        ang = U16_AT(a, 0x56) + 0x800;
        c = PTR_AT(a, 0x10);
        S16_AT(a, 0x2E) = U16_AT(c, 0x2C) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
        S16_AT(a, 0x36) = U16_AT(c, 0x34) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
        t = g_FrameCounter;
        S16_AT(a, 0x32) = U16_AT(c, 0x30) + U16_AT(a, 0x156);
        if (!(t & 3)) {
            v[1] = U16_AT(a, 0x2E);
            v[3] = U16_AT(a, 0x32) + U16_AT(a, 0x62);
            v[5] = U16_AT(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0xE, v, -0x50);
        }
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
            a[7] = 0;
            a[0] &= 3;
        }
        break;
    }
    }
}

/* Updates Tomba on a moving support of this area. */
s32 f_UpdateTombaSupportAttachment(Tomba *tomba) {
    u8 *p = tomba->supportTarget;
    s32 r;

    if (p[0xC] == 4 && p[2] == 0x16) {
        r = f_UpdateTombaPulleyHang(tomba, p);
        if (tomba->y >= -0xB7B) {
            tomba->health = 0;
            f_ClampTombaHealthAtZero(tomba);
        }
        return r;
    }
    return 0;
}

/* Updates Tomba hanging on an actor of this area. */
s32 f_UpdateTombaClingAttachment(Tomba *tomba, s32 arg1) {
    s32 var_a3;
    void *temp_a1;

    temp_a1 = tomba->supportTarget;
    var_a3 = 0;
    if ((U8_AT(temp_a1, 0xC) == 4) && (U8_AT(temp_a1, 2) == 0x17)) {
        var_a3 = f_UpdateTombaClingToChain(tomba, (s32) temp_a1, arg1);
    }
    return var_a3;
}

typedef struct { u8 pad[0x140]; u16 h140; } TS;
extern u8 g_Tomba[];
extern u8 g_CameraState_u8Array[];
extern u8 D_1F80019C;
void f_LoadAreaExtraDataTask(void);
/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void)
{
    Tomba *tomba = g_Tomba;
    u8 *c = g_CameraState_u8Array;
    u16 x;

    f_ResetTombaControlState(tomba);
    tomba->subState = 0x24;
    tomba->step = 0;
    g_SceneState_u8Array[0xE] = 1;
    switch (g_SceneState_u8Array[0xF]) {
    case 0:
        c[0x64] = 0x80;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        f_UnlockWarpDestinationAndAreaDoor(*(u8 *)&g_GameState, 3);
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x16, 0, 3);
        D_1F80019C = 0;
        break;
    case 5:
        tomba->step = 5;
        c[0x64] = 0x80;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    default:
        c[0x64] = 0x80;
        break;
    }
    x = ((TS *)tomba)->h140;
    D_1F800184 = 0;
    tomba->forcedOrientation = 8;
    D_1F800210 = x;
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosAE30;
typedef struct { s16 x, y, z; } V3AE30;
extern s16 g_Camera_s16Array_9[];
extern u8 g_SceneState_u8Array_7[];
extern u8 g_Tomba_x[];
extern V3AE30 D_80134BFC[];
s32 f_PlaceMineInteriorCamera(u8 *a)
{
    u8 *g = g_SceneState_u8Array_7;

    switch (g[0xF]) {
    case 0:
    case 1:
        {
            PosAE30 pos;
            V3AE30 *t;

            f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x);
            t = &D_80134BFC[g[0xF]];
            pos.x = t->x;
            pos.y = t->y;
            pos.z = t->z;
            f_ApproachFixedPosition3D(g_Camera_s16Array_9, &pos, 0);
            a[0x66] = 3;
        }
        return 1;
    case 4:
        f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x);
        {
            s16 *c = g_Camera_s16Array_9;

            c[1] = 0x2995;
            c[3] = -0x14AB;
            c[5] = 0x3D03;
        }
        return 1;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x);
        {
            s16 *c = g_Camera_s16Array_9;

            c[1] = 0x1B64;
            c[3] = -0x17AE;
            c[5] = 0x1F76;
        }
        return 1;
    }
    return 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosAF6C;
extern s16 g_Camera_s16Array_7[];
extern u8 g_InteriorTransitionGate;
extern s16 g_CameraDistance_s16_7;
#define COPYAF6C() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
#define SETCAF6C(X, Y, Z) \
    if (g_InteriorTransitionGate != 0) { \
        s16 *c = g_Camera_s16Array_7; \
        c[1] = X; \
        c[3] = Y; \
        c[5] = Z; \
    }
#define POSAF6C(X, Y, Z) \
    { \
        PosAF6C pos; \
        pos.x = X; \
        pos.y = Y; \
        pos.z = Z; \
        f_ApproachFixedPosition3D(g_Camera_s16Array_7, &pos, 0xE0); \
    }
/* Camera of the interiors of the area: by plane (b[0x2A]), either a limit on one side or a fixed place for
 * the camera. */
void f_UpdateMineCameraByPlane(u8 *a, u8 *b)
{
    a[0x72] = 0;
    a[0x64] &= 0x7F;
    switch (a[3]) {
    case 0:
        g_CameraDistance_s16_7 = -0x802;
        a[3]++;
    case 1: /* a[0x72] = which way it cannot go on; SETCAF6C / POSAF6C = a fixed place */
        switch (b[0x2A]) {
        case 27: /* He is at the end of the room: stop there. */
            if (S16_AT(b, 0x2E) < 0x21E8) {
                a[0x72] = 2;
            }
            break;
        case 36:
            if (S16_AT(b, 0x2E) >= 0x2EB4) {
                a[0x72] = 3;
            }
            break;
        case 37:
            SETCAF6C(0x1FAF, -0x9FE, 0x40E6);
            COPYAF6C();
            POSAF6C(0x1FAF, -0x9FE, 0x40E6);
            a[0x66] = 3;
            break;
        case 38:
            SETCAF6C(0x25A1, -0x99C, 0x40E6);
            COPYAF6C();
            POSAF6C(0x25A1, -0x99C, 0x40E6);
            a[0x66] = 3;
            break;
        case 41:
        case 43:
            {
                s16 *c = g_Camera_s16Array_7;

                if (c[5] >= 0x2F47) {
                    a[0x66] |= 1;
                    c[5] = 0x2F46;
                }
            }
            break;
        case 44:
            {
                s16 *c = g_Camera_s16Array_7;

                if (c[5] < 0x2829) {
                    a[0x66] |= 1;
                    c[5] = 0x2829;
                }
            }
            break;
        case 46:
            SETCAF6C(0x189A, -0x99C, 0x2904);
            COPYAF6C();
            POSAF6C(0x189A, -0x99C, 0x2904);
            a[0x66] = 3;
            break;
        case 47: /* fixed, but turned */
        case 48:
            a[0x64] |= 0x80;
            {
                s16 *c = g_Camera_s16Array_7;

                c[1] = 0x40E7;
                c[3] = -0x963;
                c[5] = 0x31DC;
            }
            S16_AT(a, 0xA) = 0x3B54;
            S16_AT(a, 0xE) = -0x80C;
            S16_AT(a, 0x12) = 0x2C8F;
            f_SnapCameraPositionAndRebuildView(a, a + 8);
            break;
        case 49:
            if (S16_AT(b, 0x2E) < 0x259E) {
                a[0x72] = 3;
            }
            break;
        case 50:
            SETCAF6C(0x2910, -0x9FE, 0x1A1B);
            COPYAF6C();
            POSAF6C(0x2910, -0x9FE, 0x1A1B);
            a[0x66] = 3;
            break;
        case 55: /* the shafts: the camera goes up and down with him */
        case 56:
        case 57:
            COPYAF6C();
            POSAF6C(0x36AE, U16_AT(b, 0x32) - 0x15A, 0x1C8B);
            a[0x66] = 3;
            break;
        case 58:
            SETCAF6C(0x36D5, -0x87B, 0x1EDB);
        case 59:
        case 60:
        case 61:
        case 62:
        case 63:
            COPYAF6C();
            POSAF6C(0x36D5, -0x87B, 0x1EDB);
            a[0x66] = 3;
            break;
        case 67:
            SETCAF6C(0x3977, -0xA88, 0x1DB7);
        case 64:
        case 65:
        case 66:
            COPYAF6C();
            POSAF6C(0x3977, U16_AT(b, 0x32) - 0x21C, 0x1DB7);
            a[0x66] = 3;
            break;
        case 69: /* Being here unlocks the warp to this area. */
            if (S16_AT(b, 0x2E) < 0x4480) {
                a[0x72] = 3;
            }
            f_UnlockWarpDestinationAndAreaDoor(1, 0x1F);
            break;
        case 73:
            if (S16_AT(b, 0x2E) >= 0x4971) {
                a[0x72] = 2;
            }
            break;
        case 74: /* follows him from a fixed distance */
            a[0x64] |= 0x80;
            {
                s16 *c = g_Camera_s16Array_7;

                c[1] = 0x3768;
                c[3] = -0x96A;
                c[5] = 0x1F5E;
            }
            S16_AT(a, 0xA) = U16_AT(b, 0x2E);
            S16_AT(a, 0xE) = U16_AT(b, 0x32);
            S16_AT(a, 0x12) = U16_AT(b, 0x36);
            f_ApproachCameraPositionAndRebuildView(a, a + 8);
            a[0x66] = 3;
            break;
        }
        break;
    case 2:
        break;
    }
    if (b[0x61] != 0) {
        a[0x72] = 0x40;
    }
}

extern s16 g_Camera_s16Array_4[];
extern u8 g_InsideWeaponlessInterior;
extern u8 g_AreaSection;
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 k;

    if (g_InsideWeaponlessInterior != 0 && f_PlaceMineInteriorCamera(a) != 0) {
        return;
    }
    a[0x72] = 0;
    /* the interiors */
    if (g_AreaSection >= 0xF) {
        f_UpdateMineCameraByPlane(a, tomba);
        return;
    }
    /* a[3]: which part of the area he is in; c[] = the camera's limits */
    switch (a[3]) {
    case 0:
        a[3]++;
    case 1:
        S16_AT(a, 0x26) = -0x200;
        if (tomba->zone < 3) {
            s16 *c = g_Camera_s16Array_4;

            if (c[1] < 0xA28) {
                a[0x66] |= 1;
                c[1] = 0xA28;
                break;
            }
            if (tomba->x < 0x1AEF && tomba->y >= -0x176F) {
                S16_AT(a, 0x26) = -0x578;
            }
            break;
        }
        a[3]++;
        break;
    case 2: /* leaving the entrance */
        S16_AT(a, 0x26) = -0x200;
        {
            s32 j = tomba->zone;

            if (j != 0) {
                if (j < 3) {
                    a[3]--;
                    break;
                }
                if (j == 0x10) {
                    a[3] = 4;
                    break;
                }
            }
        }
        a[3]++;
        break;
    case 3: /* the main part, by plane */
        S16_AT(a, 0x52) = 0x400;
        S16_AT(a, 0x26) = -0x200;
        k = tomba->zone;
        if (k < 3) {
            a[3]--;
        } else if (k == 10) {
            /* looks up */
            if (tomba->y >= -0x1A8F && tomba->x >= 0x4A78) {
                a[0x72] |= 2;
            }
            {
                s16 *c = g_Camera_s16Array_4;

                if (c[1] >= 0x4F0D) {
                    a[0x66] |= 1;
                    c[1] = 0x4F0D;
                }
            }
        } else if (k < 0x10) {
            if (k == 0xB) {
                s16 *c = g_Camera_s16Array_4;

                if (c[5] < 0x199E) {
                    a[0x66] |= 1;
                    c[5] = 0x199D;
                }
            } else if (k == 0xF) {
                /* inside and outside the house */
                if (g_InsideWeaponlessInterior != 0) {
                    s16 *c = g_Camera_s16Array_4;

                    S16_AT(a, 0x26) = 0;
                    if (c[5] < 0x3C8C) {
                        a[0x66] |= 1;
                        c[5] = 0x3C8C;
                    }
                } else {
                    s16 *c = g_Camera_s16Array_4;

                    if (c[5] >= 0x3413) {
                        a[0x66] |= 1;
                        c[5] = 0x3412;
                    }
                }
            }
            if (tomba->y < -0x17D4 && (u16)(U16_AT(g_Camera_s16Array_4, 0xA) - 0x1F04) < 0xA29) {
                S16_AT(a, 0x26) = 0x100;
            }
        } else if (k == 0x10) {
            a[3]++;
        } else if (k == 0x18) {
            s16 *c = g_Camera_s16Array_4;

            if (c[1] < 0x252B) {
                a[0x66] |= 1;
                c[1] = 0x252A;
            }
        } else if (k == 0x19) {
            S16_AT(a, 0x52) = 0;
        } else if (k == 0x1A) {
            S16_AT(a, 0x52) = 0x800;
        }
        break;
    case 4: /* on the last road */
        S16_AT(a, 0x26) = -0x200;
        if (tomba->zone == 0x10) {
            s16 *c = g_Camera_s16Array_4;

            if (c[5] >= 0x38A5) {
                a[0x66] |= 1;
                c[5] = 0x38A4;
            }
            break;
        }
        a[3]--;
        break;
    }
    /* the lowest and the highest it goes; the water is lower once the area is purified */
    if (g_InsideWeaponlessInterior == 0) {
        if (g_PurifiedAreas & 2) {
            s16 *c = g_Camera_s16Array_4;

            if (c[3] >= -0x1388) {
                a[0x74] = 2;
                c[3] = -0x1388;
                S16_AT(a, 0x4A) = -0x1388;
            } else if (c[3] < -0x29D7) {
                a[0x74] = 8;
                c[3] = -0x29D8;
                S16_AT(a, 0x4A) = -0x29D8;
            } else {
                a[0x74] = 0;
            }
        } else {
            s16 *c = g_Camera_s16Array_4;

            if (c[3] >= -0x15E0) {
                a[0x74] = 2;
                c[3] = -0x15E0;
                S16_AT(a, 0x4A) = -0x15E0;
            } else if (c[3] < -0x29D7) {
                a[0x74] = 8;
                c[3] = -0x29D8;
                S16_AT(a, 0x4A) = -0x29D8;
            } else {
                a[0x74] = 0;
            }
        }
    } else {
        a[0x74] = 0;
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void f_LoadAreaExtraDataTask(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

extern u8 g_CurrentInterior;
/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void) {
    u8 *g = g_CameraState_u8Array;
    Tomba *tomba = g_Tomba;

    f_ResetTombaControlState(tomba);
    tomba->subState = 0x24;
    if (g_CurrentInterior == 4) {
        tomba->step = 6;
    } else if (g_CurrentInterior == 5) {
        tomba->step = 5;
    } else {
        tomba->step = 0;
    }
    tomba->forcedOrientation = 0;
    g_InsideWeaponlessInterior = 0;
    g[0x64] = 0;
    D_1F800184 = 0;
}

extern s8 g_SceneState[];
extern s32 g_ContactAngle;
typedef struct { u8 pad[0x60]; s32 unk60; s32 unk64; } AreaStateF58;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[6]; u8 unkE; u8 unkF; u8 pad10[0x21]; u8 unk31; s16 unk32; } AreaState808_E;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;
typedef struct { s16 unk0; s16 x, y, z; } PartPose;
typedef struct { u8 pad[0x5E]; u8 pose; u8 pad2[0xC0 - 0x5F]; s16 *parts[3]; } PosedActor;
typedef struct { s16 x, y, w, h; } ClutRect;
typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;
typedef struct { s16 x, y, z, pad; } RingVec;
typedef struct { s16 pos; s16 vel; } RiseMotion;
/* Handles Tomba contact with actor type 0x65. Normal contact sets the actor hit flag and global interaction
 * state; alternate Tomba state repositions against the actor and records a facing contact class. */
void f_ResolveTombaType65ActorContact(Tomba *tomba, Actor *actor) {
    s32 t, u;

    if (g_ScriptedInteractionMode != 0 || g_SceneState[5] != 0) {
        return;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, 0x20) != 0) {
            if (!(tomba->flags & 4)) {
                t = (rcos(g_ContactAngle + 0x800) * (tomba->radius + 0x20)) >> 12;
                u = rsin(g_ContactAngle + 0x800) * (tomba->radius + 0x20);
                tomba->x = actor->x + t;
                tomba->z = actor->z - (u >> 12);
            }
            tomba->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), tomba->planeYaw, 1) + 2;
        }
    } else if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        actor->onGround = 1;
        g_ScriptedInteractionMode = 2;
        g_SceneState[0x39] = 1;
    }
}

extern s8 D_800BF80D;
extern u8 g_ActorLoopCount;
/* Handles an active collider against actor type 0x65. It tests the expanded contact volume, optionally snaps
 * the collider to the actor according to collider orientation, applies impact, and stops the candidate scan. */
void f_ResolveActiveColliderType65Contact(Actor *actor, Actor *other) {
    u8 *q = (u8 *)&actor->unk60;
    u32 k;
    s32 s;
    s32 c;

    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (D_800BF80D != 0) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(actor, other, 0x50) == 0) {
        return;
    }
    if (actor->contactSide == 0x10) {
        if ((u16)(actor->heightOffset + (actor->y - (other->y + (other->height - other->heightOffset)) + 20)) <= actor->height + 40) {
            k = actor->animation >> 1;
            if ((s32)k >= 0) {
                if ((s32)k < 2) {
                    s = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + 0x20)) >> 12;
                    c = rsin(S16_AT(q, 8) + 0x800) * (actor->radius + 0x20);
                    actor->x = other->x + s;
                    actor->z = other->z - (c >> 12);
                    actor->y = other->y + (other->height - other->heightOffset);
                } else if ((s32)k < 4) {
                    actor->y = other->y + (other->height - other->heightOffset);
                    actor->x = other->x;
                    actor->z = other->z;
                }
            }
            f_ApplyActiveColliderImpactResponse(actor, other, 0, 0x100);
        } else {
            f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        }
        g_ActorLoopCount = 0;
    } else if (!(f_ApplyActiveColliderImpactResponse(actor, other, 0, 0) & 0x80)) {
        g_ActorLoopCount = 0;
    }
}

extern u8 D_1F800253;
/* Tomba against the actor's cylinder. -1 = apart, 3 = its underside stopped a jump. */
s32 f_ResolveTombaCylinderVerticalContact(Tomba *tomba, Actor *actor) {
    s16 dx, dz, dy, d;
    u16 h, r, bh, ah;
    s32 y;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    r = SquareRoot0(dx * dx + dz * dz);
    if (tomba->radius + actor->radius < r) {
        return -1;
    }
    {
        dy = tomba->y - actor->y;
        bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
        if ((u16)(dy + h) > tomba->height + actor->height) {
        fail:
            return -1;
        }
        if (dy < 0) {
            d = -h;
        } else {
            d = (actor->height - bh) + (tomba->height - ah);
        }
        if (d <= 0) {
            if (tomba->airState & 1) {
                goto fail;
            }
            actor->onGround = 1;
            POS_Y(tomba) = (actor->y + d) << 16;
            f_ApplyTombaSupportedContactState(tomba);
            return 2;
        }
        y = actor->y + d;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
        if (tomba->airState == 1 && tomba->velY < 0) {
            tomba->velY = 0;
        }
        return 3;
    }
}

extern s32 D_1F800098;
/* Tomba against the cylinder of one of the actor's model parts. -1 = apart, 3 = pushed below it. */
s32 f_ResolveTombaPartCylinderContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, y;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return -1;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
    if ((u16)(dy + h) > tomba->height + actor->height) {
    fail:
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (actor->height - bh) + (tomba->height - ah);
    }
    ang = ratan2(-dz, dx);
    s = tomba->radius + actor->radius - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k) {
        if (!(tomba->flags & 4)) {
                        e = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                        t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
                        tomba->x = U16_AT(c, 0x2C) + e;
            tomba->z = U16_AT(c, 0x34) - (t >> 12);
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            goto fail;
        }
        actor->onGround = 1;
        POS_Y(tomba) = (S16_AT(c, 0x30) + f) << 16;
        f_ApplyTombaSupportedContactState(tomba);
        return 2;
    }
    if (D_1F800098 == 0) {
        y = S16_AT(c, 0x30) + f;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
        if (tomba->airState == 1 && tomba->velY < 0) {
            tomba->velY = 0;
        }
    }
    return 3;
}

extern u8 g_TimeStopped;
extern u8 D_800BF9FB_u8;
extern u8 g_GameplayPhase;
void f_CheckMineAreaEdges(Tomba *tomba)
{
    u8 *g = g_SceneState_u8Array;
    u8 *g2;
    s32 busy;

    busy = tomba->forceUpdate;
    busy |= (s8)g[5];
    busy |= g[0x31];

    if (tomba->x < 0x2BC) {
        if (busy != 0 || g_TimeStopped != 0) {
            tomba->x = 0x2BC;
        } else if (g[0xE] == 0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            S16_AT(g, 0x32) = 7;
        }
    } else if (tomba->y >= -0x12BF && tomba->z >= 0x4E21) {
        if (busy == 0 && D_800BF9FB_u8 < 3 && g[0xE] != 0) {
            g_GameplayPhase = 2;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            S16_AT(g, 0x32) = 0x300;
        }
    } else if (tomba->zone == 0x10 && tomba->z >= 0x3CBE) {
        if (g_TimeStopped == 0 && tomba->y >= -0x1855 && busy == 0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g2 = g_SceneState_u8Array;
            g2[7] = 2;
            g2[0x31] = 1;
            S16_AT(g2, 0x32) = 0x200;
        }
        tomba->z = 0x3CBE;
        f_ResetTombaControlState(tomba);
    }
}

extern u8 *D_1F800080_u8Ptr;
extern s32 D_1F800084;
extern s32 D_1F80008C;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *f_FindConfiguredItemUseTargetInArea(void)
{
    u8 **p = g_ActorListAPrevious;
    Tomba *tomba;
    Actor *b;
    s32 v;

    D_1F800080_u8Ptr = NULL;
    g_ActorLoopCount = g_ActorListAPreviousCount;
    D_1F800084 = 0x7FFF;
    tomba = g_Tomba;
    while (g_ActorLoopCount != 0) {
        b = *p++;
        g_ActorLoopCount--;
        if (b->flags & 1) {
            if (b->allocClass == 9) {
                if (b->variant == 0x17) {
                    if (f_TestActorCylinderOverlapWithRadius(tomba, b, b->radius * 3 / 2) != 0) {
                        g_ActorLoopCount = 0;
                        D_1F800080_u8Ptr = b;
                        b->hitAngle = 2;
                    }
                }
            } else {
                if (b->variant != 0x19 && b->variant != 0x10) {
                    continue;
                }
                if (b->variant == 0x19) {
                    if (b->unkBF != 0) {
                        continue;
                    }
                } else if (b->behaviour != 0) {
                    continue;
                }
                if (f_TestActorCylinderOverlapWithRadius(tomba, b, b->radius + 0x190) != 0) {
                    if (D_1F80008C < D_1F800084) {
                        D_1F800084 = D_1F80008C;
                        D_1F800080_u8Ptr = b;
                    }
                }
            }
        }
    }
    if (D_1F800080_u8Ptr != NULL) {
        return D_1F800080_u8Ptr;
    }
    p = g_ActorListBPrevious;
    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        b = *p++;
        g_ActorLoopCount--;
        if ((b->flags & 1) && b->variant == 0x32 && f_TestActorCylinderOverlapWithRadius(tomba, b, b->radius) != 0) {
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            b->hitAngle = 2;
        }
    }
    return D_1F800080_u8Ptr;
}

extern s16 g_WarpDestination;
void f_RestartTombaAtLavaCheckpoint(Tomba *tomba) {

    switch (tomba->zone) {
    case 2:
        if (tomba->x < 0x23D6) {
            g_WarpDestination = 0x111;
        } else {
            g_WarpDestination = 0x112;
        }
        break;
    case 6:
    case 7:
        g_WarpDestination = 0x11A;
        break;
    case 10:
        if (tomba->x < 0x4290) {
            g_WarpDestination = 0x114;
        } else {
            g_WarpDestination = 0x115;
        }
        break;
    default:
        g_WarpDestination = 0x113;
        break;
    case 15:
        g_WarpDestination = 0x10F;
        break;
    case 24:
        g_WarpDestination = 0x110;
        break;
    }
    g_ScriptedInteractionMode = 2;
    g_SceneState_u8Array[7] = 2;
    g_SceneState_u8Array[0x31] = 3;
}

void f_CheckTombaFellIntoLava(Tomba *tomba)
{
    u8 *w = g_SceneState_u8Array;
    u8 *g;

    if (*(s8 *)(w + 5) != 0) {
        return;
    }
    g = (u8 *)&g_GameState;
    if (g[1] >= 0xF) {
        return;
    }
    if (U16_AT(g, 0x5E6) & 2) {
        if (w[0x31] != 0) {
            return;
        }
        if (tomba->groundFlags & 0x8000) {
            if ((AS_U16(tomba->groundFlags) & 0xF00) != 0x700) {
                return;
            }
            if (tomba->supportKind == 1) {
                f_RestartTombaAtLavaCheckpoint(tomba);
            } else {
                tomba->flags = 3;
                tomba->state = 2;
                tomba->subState = 5;
                tomba->step = 0;
                tomba->subStep = 0;
            }
        } else {
            if (tomba->y < -0x8FB) {
                return;
            }
            f_RestartTombaAtLavaCheckpoint(tomba);
        }
    } else {
        if (tomba->groundFlags & 0x8000) {
            if ((AS_U16(tomba->groundFlags) & 0xF00) != 0x700) {
                return;
            }
            tomba->flags = 3;
            tomba->state = 2;
            tomba->subState = 5;
            tomba->step = 0;
            tomba->subStep = 0;
        } else {
            if (g[0x4E] == 0xFF) {
                return;
            }
            if (!(tomba->appearanceFlags & 0x20)) {
                return;
            }
            if (tomba->y < -0x1A8F) {
                return;
            }
            if ((u32)(AS_U16(tomba->x) - 0x28B5) >= 0x4B5) {
                return;
            }
            if (tomba->birdClothesState == 0) {
                return;
            }
            tomba->y = AS_U16(tomba->y) + 0x20;
        }
    }
}

void f_HandleMineFloorAndEdges(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    u16 y;

    if (g[0xE] != 0) {
        y = U16_AT(g, 0xA);
        if (g[0xF] == 2) {
            if (tomba->z >= 0x41E7) {
                y += 0x28;
            }
        } else if (g[0xF] == 5 && tomba->x < 0x19DF) {
            tomba->x = 0x19DF;
        }
        if (!(tomba->airState & 1) && tomba->y >= (s16)y - tomba->bodyHeight) {
            tomba->y = y - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->onGround |= 0x80;
        }
    } else if (g_ScriptedInteractionMode == 0) {
        f_CheckTombaFellIntoLava(tomba);
    }
    f_CheckMineAreaEdges(tomba);
}

extern s32 D_1F800094;
/* Collision of Tomba with a flat plank that can be tilted (actor->rotZ): he stands on it, hits it from below
 * or is stopped by its ends. c+0x2C = the centre of the plank. */
void f_LandTombaOnSlopedPartX(Tomba *tomba, Actor *actor, u8 *c)
{
    volatile s16 d[2];
    s16 dx;
    s16 dy;
    s32 sx;
    s16 sy;
    register s32 sx2 __asm__("$21");
    s16 sy2;
    s16 w;
    u16 ww;
    s16 ax;
    s32 kind;
    s16 t;
/* too far in Z, X or Y */

    if ((u16)(AS_U16(tomba->z) - U16_AT(c, 0x34) + 0x258) >= 0x259) {
        return;
    }
    ww = AS_U16(actor->radius);
    ax = ww + (dx = AS_U16(tomba->x) - U16_AT(c, 0x2C));
    if (actor->width < (u16)ax) {
        return;
    }
    ww = ww + (dy = AS_U16(tomba->y) - U16_AT(c, 0x30));
    /* (sx, sy) = the end of the plank */
    if (actor->width < (u16)ww) {
        return;
    }
    sx = (rcos(actor->rotZ) * actor->radius) >> 12;
    sy = -(rsin(actor->rotZ) * actor->radius) >> 12;
    ax = sx;
    sx2 = sx;
    w = sy;
    sy2 = sy;
    if ((s16)sx < 0) {
        ax = -sx;
    }
    if (sy < 0) {
        w = -sy;
    }
    kind = ax < w;
    /* kind: 0 rather flat, 1 rather steep, 2 horizontal, 3 vertical */
    if (ax == 0) {
        kind = 3;
    } else if (w == 0) {
        kind = 2;
    }
    /* the height (or X) of the plank where Tomba is */
    switch (kind) {
    case 0:
        if (dx >= 0) {
            t = dx;
        } else {
            t = -dx;
        }
        if (t > ax) {
            return;
        }
        d[0] = dx * sy2 / (s16)sx2;
        break;
    case 1:
        if (dy >= 0) {
            t = dy;
        } else {
            t = -dy;
        }
        if (t > w) {
            return;
        }
        d[1] = dy * (s16)sx2 / -sy2;
        break;
    case 2:
        d[0] = 0;
        break;
    case 3:
        d[1] = 0;
        break;
    }
    /* flat: from above or below */
    if (!(kind & 1)) {
        s32 cy = S16_AT(c, 0x30);
        s32 ay = tomba->y;

        /* above it */
        if (ay < cy - d[0]) {
            s32 bh = actor->heightOffset;

            if (cy - bh - d[0] > ay + tomba->heightOffset) {
                return;
            }
            /* against its end */
            if (dx > 0 && D_1F800094 != 0 && dy > -bh) {
                tomba->x = U16_AT(c, 0x2C) + sx2;
                return;
            }
            /* He lands on it. */
            if (tomba->airState & 1) {
                return;
            }
            tomba->y = U16_AT(c, 0x30) - AS_U16(actor->heightOffset) - (u16)d[0] - AS_U16(tomba->heightOffset);
            f_ApplyTombaSupportedContactState(tomba);
            tomba->velZ = 0;
            tomba->velX = rcos(actor->rotZ) >> 4;
            tomba->velY = rsin(actor->rotZ) >> 4;
            tomba->targetYaw = AS_U16(actor->rotZ);
            if (tomba->supportKind == 0) {
                actor->onGround = 1;
            }
        } else {
            /* below it: his head hits it, or he is pushed out by the side */
            if (cy + actor->heightOffset - d[0] < ay - (tomba->height - tomba->heightOffset)) {
                return;
            }
            d[0];
            if (dx > 0) {
                s32 m1 = U16_AT(c, 0x2C) + sx2;
                s32 e1 = m1 - AS_U16(tomba->x);
                w = e1 + 8;
                if ((u16)w < 0x39) {
                    tomba->x = m1;
                    return;
                }
            } else {
                s32 m2 = U16_AT(c, 0x2C) - sx2;
                s32 e2 = AS_U16(tomba->x) - m2;
                w = e2 + 8;
                if ((u16)w < 0x39) {
                    tomba->x = m2;
                    return;
                }
            }
            {
                s32 m3 = U16_AT(c, 0x30) + AS_U16(actor->heightOffset);

                D_1F800253 = 4;
                tomba->y = m3 - (u16)d[0] + (AS_U16(tomba->height) - AS_U16(tomba->heightOffset));
            }
            if (tomba->velY < 0) {
                tomba->velY = 0;
            }
        }
    } else {
        /* steep: like a wall */
        s32 cx = S16_AT(c, 0x2C);
        s32 ax2 = tomba->x;

        if (cx + d[1] < ax2) {
            s32 e1 = d[1] + 0x6E;
            s32 e2;
            if (cx + e1 < ax2 - (tomba->width - tomba->radius)) {
                return;
            }
            e2 = (u16)d[1] + 0x6E;
            tomba->x = U16_AT(c, 0x2C) + e2 + (AS_U16(tomba->width) - AS_U16(tomba->radius));
        } else {
            s32 e3 = d[1] - 0x6E;
            s32 e4;
            if (cx + e3 > ax2 + tomba->radius) {
                return;
            }
            e4 = (u16)d[1] - 0x6E;
            tomba->x = U16_AT(c, 0x2C) + e4 - AS_U16(tomba->radius);
        }
    }
}

s32 f_ClassifyPartOffsetSphereContact(Tomba *tomba, Actor *actor, u8 *c, s32 mode)
{
    s16 dx = AS_U16(tomba->x) - (*(u16 *)(c + 0x2C) + AS_U16(actor->unk60));
    s16 dz = AS_U16(tomba->z) - (*(u16 *)(c + 0x34) + AS_U16(actor->unk64));
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 k;
    s16 y0;
    s16 t;

    if ((u16)d > AS_S16(tomba->radius) + 0x5A) {
        return -1;
    }
    dy = AS_U16(tomba->y) - (*(u16 *)(c + 0x30) + AS_U16(actor->unk62));
    h = AS_U16(tomba->heightOffset) + 0x5A;
    if ((u16)(dy + h) > AS_S16(tomba->height) + 0xB4) {
        return -1;
    }
    g_ContactAngle = ratan2(-dz, dx);
    y0 = dy;
    {
        s32 d2 = d - 0x5A;
        e = AS_U16(tomba->radius) - d2;
    }
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (AS_U16(tomba->height) - AS_U16(tomba->heightOffset)) + 0x5A;
    }
    t = h - dy;
    if (y0 < -((k = AS_U16(tomba->heightOffset)) / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    if (mode != 0) {
        return 3;
    }
    {
        u16 h2 = AS_U16(tomba->height);
        D_1F800253 = 4;
        AS_U16(tomba->y) = *(u16 *)(c + 0x30) + ((h2 - k) + 0x5A);
    }
    if (tomba->airState == 1 && AS_S16(tomba->velY) < 0) {
        AS_S16(tomba->velY) = 0;
    }
    return 3;
}

void f_HandleTombaCapperContact(Tomba *tomba, Actor *actor) {
    s32 r;
    s32 t;
    s32 u;

    if (!(tomba->appearanceFlags & 0x200) && tomba->flags < 4) {
        if (actor->subtype & 0x80) {
            if (f_ResolveTombaRadialContactAndSide(tomba, actor) != 0) {
                f_ApplyTombaStatusCommand(tomba, 1);
                if (D_800BFAD6 == 0) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
                }
            }
        } else {
            r = f_ClassifyPartOffsetSphereContact(tomba, actor, actor->parts[3], 0);
            if (r < 0) {
                if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    if (!(tomba->flags & 4)) {
                        t = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
                        u = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
                        tomba->x = AS_U16(actor->x) + t;
                        tomba->z = AS_U16(actor->z) - (u >> 12);
                    }
                    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
                }
            } else if (r < 2 && actor->behaviour == 1 && tomba->unk144 == 1) {
                f_ResolveTombaActorImpactResponse(tomba, actor, r, 2);
            } else {
                tomba->hitAngle = g_ContactAngle >> 4;
                if (!(tomba->flags & 4)) {
                    t = (rcos(g_ContactAngle) * (tomba->radius + 0x96)) >> 12;
                    u = rsin(g_ContactAngle) * (tomba->radius + 0x96);
                    t += U16_AT(actor->parts[3], 0x2C) + AS_U16(actor->unk60);
                    tomba->x = t;
                    {
                        s32 w = u >> 12;
                        tomba->z = (U16_AT(actor->parts[3], 0x34) + AS_U16(actor->unk64)) - w;
                    }
                }
                f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
            }
        }
    }
}

extern u8 D_80134C08[];
void f_HandleAttackOnCapper(Tomba *tomba, Actor *actor) {
    s32 r = 0;
    s32 k;
    u8 v;

    if (D_800BF80D != 0) {
        return;
    }
    if (actor->subtype & 0x80) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        f_ApplyActiveColliderBlockingResponse(tomba, actor, r, 3);
        g_ActorLoopCount = 0;
        return;
    }
    if (f_ClassifyPartOffsetSphereContact(tomba, actor, actor->parts[3], 1) < 0) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        r = 1;
    }
    if (r == 0) {
        k = D_80134C08[tomba->variant];
        switch (tomba->variant) {
        case 0:
            k |= 2;
            break;
        case 1:
        case 4:
        case 7:
        case 10:
            k |= 1;
            break;
        default:
            k = 0;
            break;
        case 3:
            k |= 3;
            break;
        case 5:
        case 6:
            k |= 4;
            break;
        case 8:
        case 9:
            k |= 5;
            break;
        }
        r = k & 0xF;
        if (tomba->behaviour != 0) {
            k |= 8;
            r = k & 0xF;
        }
        if (r == 2) {
            v = actor->behaviour;
            if (v == r) {
                tomba->flags = v;
                tomba->hitAngle = v;
                tomba->state = v;
                tomba->subState = v;
                actor->hitAngle = v;
                AS_PTR(actor->linked) = tomba;
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    f_ApplyActiveColliderImpactResponse(tomba, actor, 0, 0);
    g_ActorLoopCount = 0;
}

static inline void Snap(Actor *actor, Actor *other, u8 *c, s32 f, s16 t)
{
    actor->y = U16_AT(c, 0x30) - t + (actor->height - actor->heightOffset);
    f_ApplyActiveColliderImpactResponse(actor, other, c, f);
}
/* The same as f_LandTombaOnSlopedPartX for an actor instead of Tomba: contact of an actor with a flat plank that can be
 * tilted. When it touches, the actor receives the impact. */
void f_HandleAttackOnSlopedPart(Actor *actor, Actor *other, u8 *c) {
    s16 dx, dz;
    s16 sn, cs;
    u16 ax, az;
    s16 m;
    s16 d;
    s32 x, y;
    s16 t;
    s32 kind;
    s32 q;

    /* too far in Z, X or Y */
    if ((u16)(AS_U16(actor->z) - U16_AT(c, 0x34) + 0x258) >= 0x259) {
        return;
    }
    ax = AS_U16(other->radius) + (dx = AS_U16(actor->x) - U16_AT(c, 0x2C));
    if (other->width < (u16)ax) {
        return;
    }
    az = AS_U16(other->radius) + (dz = AS_U16(actor->y) - U16_AT(c, 0x30));
    /* (sn, cs) = the end of the plank */
    if (other->width < (u16)az) {
        return;
    }
    sn = (rcos(other->rotZ) * other->radius) >> 12;
    cs = -(rsin(other->rotZ) * other->radius) >> 12;
    ax = sn;
    az = cs;
    if (sn < 0) {
        ax = -sn;
    }
    if (cs < 0) {
        az = -cs;
    }
    {
        register s32 sx __asm__("$2") = (s16) ax;
        register s32 sz __asm__("$6");
        kind = az << 16;
        sz = kind >> 16;
        kind = sx < sz;
        if (sx == 0) {
            kind = 3;
        } else if (sz == 0) {
            kind = 2;
        }
    }
    t = 0;
    /* kind: 0 rather flat, 1 rather steep, 2 horizontal, 3 vertical */
    switch (kind) {
    case 0:
        /* the distance to the plank where the actor is */
        if (dx < 0) {
            m = -dx;
        } else {
            m = dx;
        }
        if (m > (s16)ax) {
            return;
        }
        t = (dx * cs) / sn;
        d = AS_U16(actor->y) - (U16_AT(c, 0x30) - t);
        az = AS_U16(actor->heightOffset) + (d + 0x40);
        if (az > actor->height + 0x80) {
            return;
        }
        break;
    case 1:
        if (dz < 0) {
            m = -dz;
        } else {
            m = dz;
        }
        if (m > (s16)az) {
            return;
        }
        q = (dz * sn) / cs;
        d = AS_U16(actor->x) - (U16_AT(c, 0x2C) - q);
        ax = AS_U16(actor->radius) + (d + 0x40);
        if (ax > actor->width + 0x80) {
            return;
        }
        break;
    case 2:
        x = AS_U16(actor->y);
        y = U16_AT(c, 0x30);
        x -= y;
        y = AS_U16(actor->heightOffset);
        x += 0x40;
        az = y + x;
        x = actor->height;
        if (x + 0x80 < az) {
            return;
        }
        break;
    case 3:
        x = AS_U16(actor->x);
        y = U16_AT(c, 0x2C);
        x -= y;
        y = AS_U16(actor->radius);
        x += 0x40;
        ax = y + x;
        x = actor->width;
        if (x + 0x80 < ax) {
            return;
        }
        break;
    }
    /* A creature thrown at it is stuck on it. */
    if (actor->contactSide == 0x10) {
        s32 k = AS_U16(other->rotZ);
        k <<= 4;
        if (actor->x < 0x4B00) {
            if ((s16)k >= -0x7F) {
                Snap(actor, other, c, 0x200, t - 0x40);
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    g_ActorLoopCount = 0;
}

typedef struct { u8 pad[0x44]; s16 h44; } A44;
extern u8 D_800BF848;
extern s32 D_1F800090_s32;
void f_LiftTombaInUpdraft(Tomba *tomba, Actor *actor)
{
    s8 *g = g_SceneState;
    u8 *g2;
    u16 w;
    u16 h;
    s32 d;
    s32 e;
    s32 sum;
    s32 v;
    u8 k;

    if (g[5] != 0) {
        return;
    }
    if (*(u8 *)&g[2] != 0) {
        return;
    }
    if (actor->subtype == 8) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        if (D_1F800094 != 0) {
            return;
        }
        e = AS_U16(tomba->height) - AS_U16(tomba->heightOffset) + (AS_U16(actor->height) - AS_U16(actor->heightOffset)) + (AS_U16(actor->y) - AS_U16(tomba->y));
        tomba->speed -= tomba->speed >> 2;
        POS_Y(tomba) += (s16)e << 12;
        g[0x16] = 0;
        return;
    }
    w = AS_U16(actor->heightOffset);
    h = AS_U16(actor->height);
    if (tomba->interaction == 0) {
        if (tomba->appearanceFlags & 0x40) {
            actor->heightOffset = w + 0x190;
            actor->height += 0x190;
        } else {
            actor->heightOffset = w + 0xC8;
            actor->height += 0xC8;
        }
    }
    if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        g2 = (u8 *)g_SceneState;
        g2[0x16] = 0;
        sum = AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset);
        sum += 0x12C;
        d = sum - (AS_U16(actor->y) - AS_U16(tomba->y));
        if (D_1F800090_s32 != 0) {
            g2[0x40] = D_1F800090_s32;
        } else {
            g2[0x40] = 1;
            if (tomba->interaction == 0) {
                f_PlaySoundEffect(0x25, 0, 0);
            }
        }
        ((A44 *)tomba)->h44 -= ((A44 *)tomba)->h44 >> 2;
        if (D_1F800094 != 0) {
            tomba->unk50 = 0;
            tomba->velY = 0;
            POS_Y(tomba) -= (s16)d << 12;
        } else {
            v = (tomba->velY -= d * 2);
            if (v > 0x280) {
                tomba->velY = 0x280;
            } else if ((s16)d < 0x1F4) {
                if (v < -0x3E00) {
                    tomba->velY = -0x3E00;
                }
            } else {
                if (v < -0x2800) {
                    tomba->velY = -0x2800;
                }
            }
            k = tomba->animation;
            if ((k >= 0x13 && k < 0x16) || k == 0xCA || k == 0xE5 || k == 0xE6) {
                if (D_1F800090_s32 == 0 || tomba->airState != 1) {
                    f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
                } else {
                    D_800BF848 = 4;
                }
            }
        }
    }
    actor->heightOffset = w;
    actor->height = h;
}

void f_LandTombaOnPartCylinder(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k;
    s32 m;
    s32 y;

    dx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return;
    }
    if (tomba->subState == 0xF) {
        m = 0;
    } else if (AS_S16(tomba->appearanceFlags) >= 0) {
        m = 0x48;
    } else {
        m = 0x24;
    }
    dy = AS_U16(tomba->y) - U16_AT(c, 0x30);
    bh = AS_U16(actor->heightOffset); ah = AS_U16(tomba->heightOffset); h = bh + (ah - m);
    if ((u16)(dy + h) > tomba->height - m * 2 + actor->height) {
        return;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (AS_U16(actor->height) - bh) + (AS_U16(tomba->height) - ah) - m;
    }
    ang = ratan2(-dz, dx);
    s = actor->radius + tomba->radius - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(tomba->flags & 4)) {
            e = (rcos((s16)ang) * (tomba->radius + actor->radius)) >> 12;
            t = rsin((s16)ang) * (tomba->radius + actor->radius);
            tomba->x = U16_AT(c, 0x2C) + e;
            tomba->z = U16_AT(c, 0x34) - (t >> 12);
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)ang, tomba->planeYaw, 1) + 2;
        return;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            return;
        }
        f_ApplyTombaSupportedContactState(tomba);
        if (tomba->interaction == 0) {
            if (f_TestWrappedAngleSide((s16)ang, tomba->planeYaw, 0) != 0) {
                tomba->contactAction = 3;
            } else {
                tomba->contactAction = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(tomba, 0, 0);
        }
        POS_Y(tomba) = (S32_AT(c, 0x30) + f - m) << 16;
        return;
    }
    y = S32_AT(c, 0x30) + f;
    D_1F800253 = 4;
    POS_Y(tomba) = y << 16;
    if (tomba->airState == 1 && tomba->velY < 0) {
        tomba->velY = 0;
    }
}

void f_HandleAttackOnChainPart(Actor *actor, Actor *other)
{
    u8 *q = (u8 *)&actor->unk60;
    s32 r;
    s32 s;
    s32 c;

    r = f_ClassifyActiveColliderPartCylinderContact(actor, other, AS_S32(other->parts[0]));
    if (r < 0) {
        return;
    }
    if (actor->contactSide == 0x10) {
        switch (actor->animation >> 1) {
        case 0:
        case 1:
            s = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            c = (rsin(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            actor->x = U16_AT(AS_S32(other->parts[0]), 0x2C) + s;
            actor->z = U16_AT(AS_S32(other->parts[0]), 0x34) - c;
            actor->y = U16_AT(AS_S32(other->parts[0]), 0x30) + (other->height - other->heightOffset);
            break;
        case 2:
            if (r == 1) {
            s = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            c = (rsin(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            actor->x = U16_AT(AS_S32(other->parts[0]), 0x2C) + s;
            actor->z = U16_AT(AS_S32(other->parts[0]), 0x34) - c;
            actor->y = U16_AT(AS_S32(other->parts[0]), 0x30) + (other->height - other->heightOffset);
            } else {
                goto side;
            }
            break;
        case 3:
        side:
            actor->y = actor->heightOffset + (U16_AT(AS_S32(other->parts[0]), 0x30) + (other->height - other->heightOffset));
            break;
        }
    }
    if (f_ApplyActiveColliderImpactResponse(actor, other, AS_S32(other->parts[0]), 0x200) & 0x80) {
        actor->hitAngle = 2;
    }
    other->hitAngle = 1;
    g_ActorLoopCount = 0;
}

void f_BurnTombaByFlame(Tomba *tomba, Actor *actor) {
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
        return;
    }
    if (actor->subtype == 0) {
        f_ApplyTombaStatusCommand(tomba, 1);
        if (D_800BFAD6 == 0) {
            tomba->hitAngle = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        }
    } else if (D_800BFAD6 == 0) {
        switch (actor->behaviour) {
        case 0:
        case 1:
            tomba->hitAngle = tomba->planeYaw >> 4;
            break;
        case 2:
            tomba->hitAngle = g_ContactAngle >> 4;
            break;
        case 3:
        case 4:
            tomba->hitAngle = (tomba->planeYaw + 0x800) >> 4;
            break;
        }
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
    }
}

void f_HandleTombaBurningEnemyContact(Tomba *tomba, Actor *actor) {
    s32 r;
    s32 t;
    s32 u;

    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
    if (r >= 0) {
        if (actor->behaviour != 0) {
            if (!(tomba->appearanceFlags & 0x200)) {
                if (!(tomba->flags & 4)) {
                    t = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
                    u = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
                    tomba->x = actor->x + t;
                    tomba->z = actor->z - (u >> 12);
                }
                f_ApplyTombaStatusCommand(tomba, 1);
                if (D_800BFAD6 == 0) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
                }
            }
        } else {
            f_ResolveTombaActorImpactResponse(tomba, actor, r, 2);
            if (actor->flags == 2) {
                actor->flags = 6;
            }
        }
    }
}

void f_HandleTombaMinePigContact(Tomba *tomba, Actor *actor)
{
    s32 r;
    s32 x;
    s32 z;

    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
    if (r < 0) {
        return;
    }
    if (!(tomba->flags & 4)) {
        x = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
        z = (rsin(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
        tomba->x = actor->x + x;
        tomba->z = actor->z - z;
    }
    if (actor->behaviour == 0) {
        tomba->hitAngle = g_ContactAngle >> 4;
        if (f_TryApplyTombaActorDamage(tomba, actor, 1, 1) != 0) {
            f_ApplyTombaStatusCommand(tomba, 1);
        }
    } else {
        if (tomba->unk144 == 1) {
            if (r < 2) {
                f_StartActorImpactOrTombaRebound(actor, 2, 3, 0x1E);
                return;
            }
        }
        if (!(r & 1)) {
            tomba->unk60 = 1;
            tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        }
    }
}

extern u16 g_ContactAngle_u16;
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C_u16;
typedef struct { u8 pad[0xC0]; u8 *s[8]; } A9628;
#define SLOT9628(i) (*(u8 **)(a + 0xC0 + (i) * 4))
extern u8 g_Tomba_u8;
extern u8 D_80137B48[];
extern u8 D_80137B68[];
extern s16 g_TombaX_s16;
extern s16 g_TombaY_s16;
extern s16 g_TombaZ_s16;
extern u8 D_1F80027A;
void f_HandleTombaPushableContact(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        actor->hitAngle = 1;
        if (g_ScriptedInteractionMode == 0) {
            k = AS_U16(tomba->planeYaw) - 0x400;
            d = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4100;
                D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = AS_U16(tomba->planeYaw) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4200;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (tomba->radius + actor->radius + 0x50 >= D_1F80008C_u16) {
            actor->hitAngle = 2;
            if (tomba->radius + actor->radius >= D_1F80008C_u16 && !(tomba->flags & 4)) {
                s32 x = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                s32 z = rsin(ang) * (tomba->radius + actor->radius);
                tomba->x = actor->x + x;
                tomba->z = actor->z - (z >> 12);
            }
        }
    }
}

void f_HandleTombaPushableContactUnlessHurt(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(tomba->appearanceFlags & 0x200) && f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        actor->hitAngle = 1;
        if (g_ScriptedInteractionMode == 0) {
            k = AS_U16(tomba->planeYaw) - 0x400;
            d = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4101;
                D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = AS_U16(tomba->planeYaw) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4201;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (tomba->radius + actor->radius + 0x50 >= D_1F80008C_u16) {
            actor->hitAngle = 2;
            if (tomba->radius + actor->radius >= D_1F80008C_u16 && !(tomba->flags & 4)) {
                s32 x = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                s32 z = rsin(ang) * (tomba->radius + actor->radius);
                tomba->x = actor->x + x;
                tomba->z = actor->z - (z >> 12);
            }
        }
    }
}

/* The locals are reused as retail reuses their registers: ax also holds the first box sum, w the |sy| and the
 * snap distance, kind the box row. */
void f_LandActorOnSlopedPart(Actor *actor, Actor *other, u8 *c)
{
    volatile s16 d[2];
    s16 dx;
    s16 dy;
    s32 sx;
    s16 sy;
    /* retail keeps this copy of sx in s4 although it crosses no call: not reproduced without the register */
    register s32 sx2 __asm__("$20");
    s16 sy2;
    s16 w;
    u16 ww;
    s16 ax;
    s32 kind;
    s16 t;

    if ((u16)(AS_U16(actor->z) - U16_AT(c, 0x34) + 0x258) >= 0x259) {
        return;
    }
    ww = AS_U16(other->radius);
    ax = ww + (dx = AS_U16(actor->x) - U16_AT(c, 0x2C));
    if (other->width < (u16)ax) {
        return;
    }
    ww = ww + (dy = AS_U16(actor->y) - U16_AT(c, 0x30));
    if (other->width < (u16)ww) {
        return;
    }
    sx = (rcos(other->rotZ) * other->radius) >> 12;
    sy = -(rsin(other->rotZ) * other->radius) >> 12;
    ax = sx;
    sx2 = sx;
    w = sy;
    sy2 = sy;
    if ((s16)sx < 0) {
        ax = -sx;
    }
    if (sy < 0) {
        w = -sy;
    }
    kind = ax < w;
    if (ax == 0) {
        kind = 3;
    } else if (w == 0) {
        kind = 2;
    }
    switch (kind) {
    case 0:
        if (dx >= 0) {
            t = dx;
        } else {
            t = -dx;
        }
        if (t > ax) {
            return;
        }
        d[0] = dx * sy2 / (s16)sx2;
        break;
    case 1:
        if (dy >= 0) {
            t = dy;
        } else {
            t = -dy;
        }
        if (t > w) {
            return;
        }
        d[1] = dy * (s16)sx2 / -sy2;
        break;
    case 2:
        d[0] = 0;
        break;
    case 3:
        d[1] = 0;
        break;
    }
    if (!(kind & 1)) {
        kind = S16_AT(c, 0x30);
        if (actor->y < kind - d[0]) {
            if (kind - other->heightOffset - d[0] > actor->y + actor->height - actor->heightOffset) {
                return;
            }
            actor->y = U16_AT(c, 0x30) - AS_U16(other->heightOffset) - (u16)d[0] - (AS_U16(actor->height) - AS_U16(actor->heightOffset));
        } else {
            if (kind + other->heightOffset - d[0] < actor->y - actor->heightOffset) {
                return;
            }
            d[0];
            if (dx > 0) {
                s32 m1 = U16_AT(c, 0x2C) + sx2;
                s32 e1 = m1 - AS_U16(actor->x);
                w = e1 + 8;
                if ((u16)w < 0x39) {
                    actor->x = m1;
                    return;
                }
            } else {
                s32 m2 = U16_AT(c, 0x2C) - sx2;
                s32 e2 = AS_U16(actor->x) - m2;
                w = e2 + 8;
                if ((u16)w < 0x39) {
                    actor->x = m2;
                    return;
                }
            }
            actor->y = AS_U16(actor->heightOffset) + (U16_AT(c, 0x30) + AS_U16(other->heightOffset) - (u16)d[0]);
        }
    } else {
        if (S16_AT(c, 0x2C) + d[1] < actor->x) {
            s32 e1 = d[1] + 0x6E;
            s32 e2;
            if (S16_AT(c, 0x2C) + e1 < actor->x - actor->radius) {
                return;
            }
            e2 = (u16)d[1] + 0x6E;
            actor->x = AS_U16(actor->radius) + (U16_AT(c, 0x2C) + e2);
        } else {
            s32 e3 = d[1] - 0x6E;
            s32 e4;
            if (S16_AT(c, 0x2C) + e3 > actor->x + actor->radius) {
                return;
            }
            e4 = (u16)d[1] - 0x6E;
            actor->x = U16_AT(c, 0x2C) + e4 - AS_U16(actor->radius);
        }
    }
}

s32 f_ClassifyActorCylinderOverlap(Actor *actor, u8 *b) {
    s16 dx = actor->x - U16_AT(b, 0x2E);
    s16 dz = actor->z - U16_AT(b, 0x36);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    u16 ra;
    u16 rb;
    u16 b84;
    u16 a84;
    u16 b86;
    s16 dy;
    s16 h;
    s16 e;
    s16 f;
    s16 s;

    ra = actor->radius;
    rb = U16_AT(b, 0x80);
    if ((u16)d > actor->radius + S16_AT(b, 0x80)) {
        return -1;
    }
    b84 = U16_AT(b, 0x84);
    a84 = actor->heightOffset;
    b86 = U16_AT(b, 0x86);
    dy = actor->y - U16_AT(b, 0x32);
    h = (b84 + actor->height) - a84;
    if ((u16)(dy + h) > actor->height + S16_AT(b, 0x86)) {
        return -1;
    }
    s = ra + rb - d;
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = a84 + (b86 - b84);
    }
    if (s < (s16)(e - dy)) {
        return 0;
    }
    if (f <= 0) {
        return 2;
    }
    return 3;
}

extern u8 **g_ActorListCPrevious;
extern u8 g_ActorListCPreviousCount;
s32 f_UpdatePoolWaterStreamState1(Actor *actor)
{
    u8 **p = g_ActorListCPrevious;
    u8 *b;
    s32 r;

    g_ActorLoopCount = g_ActorListCPreviousCount;
    while (g_ActorLoopCount != 0) {
        b = *p++;
        g_ActorLoopCount--;
        if (b[0] & 1) {
            switch (b[2]) {
            case 1:
                if (b[3] == 0) {
                    r = f_ClassifyActorCylinderOverlap(actor, b);
                    if (r == 2) {
                        b[0] = 2;
                        b[4] = 2;
                        b[5] = 2;
                        b[6] = 0;
                    }
                    return 1;
                }
                break;
            case 3:
                if ((u32)(b[3] - 3) < 2) {
                    if (f_ClassifyActorCylinderOverlap(actor, b) != 0) {
                        b[0x2B] = 1;
                    }
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}

extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount_u8;
static inline void ActorOnCylinderTop(Actor *actor, u8 *b, u8 *e)
{
    s16 dx;
    s16 dz;
    u16 d;
    u16 dy;
    u16 off;
    u16 h;

    dx = AS_U16(actor->x) - U16_AT(e, 0x2C);
    dz = AS_U16(actor->z) - U16_AT(e, 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (actor->width - actor->radius + S16_AT(b, 0x80) >= d) {
        dy = AS_U16(actor->y) - U16_AT(e, 0x30);
        h = AS_U16(actor->height);
        off = U16_AT(b, 0x84) + (h - AS_U16(actor->heightOffset));
        dy += off;
        if (dy <= (s16)h + S16_AT(b, 0x86)) {
            actor->y = U16_AT(e, 0x30) - off;
            actor->onGround = 1;
        }
    }
}
static inline void ActorUnderRaisedBox(Actor *actor, Actor *other)
{
    u16 h84;
    u16 h86;
    s32 t;

    h84 = AS_U16(other->heightOffset);
    t = h84 + 300;
    other->heightOffset = t;
    t = AS_U16(other->height);
    h86 = t;
    t += 300;
    other->height = t;
    if (f_TestActorPairCylinderOverlap(actor, other)) {
        actor->velY -= 0x800;
        if (actor->velY < -0x2000) {
            actor->velY = -0x2000;
        }
        actor->onGround = 1;
    }
    other->heightOffset = h84;
    other->height = h86;
}
void f_DispatchTombaObjectContacts(Actor *actor)
{
    u8 **l;
    u8 **m;
    u8 *b;
    Actor *c;

    l = g_ActorListB;
    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 0x16:
                ActorOnCylinderTop(actor, b, PTR_AT(b, 0xC0));
                break;
            }
        }
    }
    m = g_ActorListA;
    g_ActorLoopCount = g_ActorListACount_u8;
    while (g_ActorLoopCount != 0) {
        c = *m;
        g_ActorLoopCount--;
        m++;
        if (c->flags & 1) {
            if (c->variant == 8) {
                f_SnapActorOntoCylinderTop(actor, c);
            } else if (c->variant == 0x12) {
                if (c->subtype != 8) {
                    ActorUnderRaisedBox(actor, c);
                }
            }
        }
    }
}

extern u8 g_ActorLoopCount2;
void f_DispatchPickupObjectContacts(void)
{
    u8 **l = g_ActorListA;
    u8 **m;
    Actor *a;
    Actor *b;

    g_ActorLoopCount2 = g_ActorListACount_u8;
    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *l;
        g_ActorLoopCount2--;
        l++;
        if (a->variant == 0x21 || a->flags == 2 || (a->flags & 8)) {
            continue;
        }
        m = g_ActorListB;
        g_ActorLoopCount = g_ActorListBCount;
        while (g_ActorLoopCount != 0) {
            b = *m;
            g_ActorLoopCount--;
            m++;
            if (b->flags & 1) {
                switch (b->variant) {
                case 0x1C:
                case 0x1D:
                    if (a->variant == 0) {
                        f_ResolveActorPairContactMode0(a, b);
                    } else if (f_ResolveActorPairContactMode1(a, b) == 2) {
                        a->onGround = 1;
                    }
                    break;
                case 0x20:
                    if (f_ResolveActorPairContactMode1(a, b) == 2) {
                        a->onGround = 1;
                    }
                    break;
                case 0xC:
                case 0x1F:
                    f_ResolveActorPairContactMode1(a, b);
                    break;
                case 0x16:
                case 0x17:
                    f_PushActorOutsidePartCylinder(a, b, b->parts[0]);
                    break;
                case 0x15:
                    f_LandActorOnSlopedPart(a, b, b->parts[0]);
                    break;
                }
            }
        }
    }
}

void f_DispatchTombaEnemyContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *p;
    s32 r;

    g_ActorLoopCount = g_ActorListACount_u8;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p->flags & 1) {
            if (p->allocClass == 9) {
                if (!(AS_S16(tomba->appearanceFlags) & 0x8200)) {
                    f_HandleTombaPushableContact(tomba, p);
                }
            } else {
                switch (p->variant) {
                case 11:
                    f_HandleTombaPushableContactUnlessHurt(tomba, p);
                    break;
                case 0:
                    r = f_ClassifyTombaActorCylinderContact(tomba, p, 1);
                    if (r >= 0) {
                        if (tomba->supportKind == 0xC) {
                            f_ResolveTombaActorImpactResponse(tomba, p, r, 4);
                        } else if (p->subtype == 3 || p->subtype == 4) {
                            f_ResolveTombaActorImpactResponse(tomba, p, r, 2);
                        } else {
                            f_ResolveTombaActorImpactResponse(tomba, p, r, 1);
                        }
                    }
                    break;
                case 16:
                    f_HandleTombaMinePigContact(tomba, p);
                    break;
                case 8:
                    f_ResolveTombaType8ActorContact(tomba, p);
                    break;
                case 17:
                    f_HandleTombaCapperContact(tomba, p);
                    break;
                case 18:
                    f_LiftTombaInUpdraft(tomba, p);
                    break;
                case 30:
                    if (!(tomba->appearanceFlags & 0x200)) {
                        if (f_ResolveTombaRadialContactAndSide(tomba, p) != 0) {
                            f_ApplyTombaStatusCommand(tomba, 1);
                            if (D_800BFAD6 == 0) {
                                tomba->hitAngle = g_ContactAngle >> 4;
                                f_TryApplyTombaActorDamage(tomba, p, 1, 1);
                            }
                        }
                    }
                    break;
                case 33:
                    f_BurnTombaByFlame(tomba, p);
                    break;
                case 25:
                    f_HandleTombaBurningEnemyContact(tomba, p);
                    break;
                case 86:
                    f_ResolveTombaConfiguredActorContact(tomba, p, 0);
                    break;
                }
            }
        }
    }
}

/* f_LandTombaOnPartAboveLava, inlined */
static inline void inl_801103C0(Tomba *tomba, Actor *actor) {
    if (f_ResolveTombaPartCylinderContact(tomba, actor, actor->parts[0]) == 2 && D_800BF80D == 0 && !(g_PurifiedAreas & 2) &&
        tomba->y >= -0x987) {
        tomba->groundFlags = -0x7900;
    }
}
void f_DispatchTombaSceneryContacts(Tomba *tomba) {
    u8 **l = g_ActorListB;
    Actor *p;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p->flags & 1) {
            switch (p->variant) {
            case 0xE:
            case 0xF:
                f_ArmTombaFacingInteraction44(tomba, p);
                break;
            case 0xC:
                f_ResolveTombaPlaneTransitionActorContact(tomba, p);
                break;
            case 0x17:
                if (p->unk47 == 2) {
                    f_ResolveTombaPartCylinderContact(tomba, p, p->parts[0]);
                } else {
                    f_ResolveActorAgainstPartCylinderContact(tomba, p, p->parts[0]);
                }
                break;
            case 0x18:
                f_TestAndMarkTombaActorCylinderOverlap(tomba, p);
                break;
            case 0x16:
                inl_801103C0(tomba, p);
                break;
            case 0x13:
                f_LandTombaOnPartCylinder(tomba, p, p->parts[1]);
                break;
            case 0x15:
                f_LandTombaOnSlopedPartX(tomba, p, p->parts[0]);
                break;
            case 0x12:
            case 0x19:
            case 0x1A:
            case 0x1D:
            case 0x20:
                f_ResolveTombaType12ActorContact(tomba, p);
                break;
            case 0x1C:
                f_ResolveTombaCylinderVerticalContact(tomba, p);
                break;
            case 0x1F:
                f_MarkActorOnTombaRadialContact(tomba, p);
                break;
            case 0x65:
                f_ResolveTombaType65ActorContact(tomba, p);
                break;
            case 0x32:
            case 0x4B:
                f_ArmTombaFacingInteraction45(tomba, p);
                break;
            }
        }
    }
}

extern s16 g_ActorListACount;
extern u8 *g_ActiveWorldActors;
void f_DispatchAttackObjectContacts(void) {
    Tomba *tomba;
    u8 **p;
    Actor *b;
    s32 r;
    s32 c;
    s32 k;

    if (g_ActorListACount == 0) {
        return;
    }
    for (tomba = g_ActiveWorldActors; tomba != NULL; tomba = tomba->next) {
        if ((tomba->flags & 1) && tomba->hitAngle == 0) {
            p = g_ActorListA;
            g_ActorLoopCount = *(u8 *)&g_ActorListACount;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 0:
                        f_ResolveActiveColliderConfiguredStaticContact(tomba, b, 0);
                        break;
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(tomba, b, 0x100);
                        break;
                    case 16:
                        if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                            if ((u16)(tomba->heightOffset + (tomba->y - b->y + 0x78)) <= tomba->height + 0x78) {
                                if (f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 1) & 0x80) {
                                    tomba->hitAngle = 2;
                                }
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 30:
                        if (b->behaviour != 0) {
                            break;
                        }
                        if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                            if (b->behaviour == 0) {
                                if (f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 2) & 0x80) {
                                    tomba->hitAngle = 2;
                                }
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 25:
                        if (f_TestActorCylinderOverlap(tomba, b) != 0) {
{ u16 d; if (b->heightOffset >= 0xB5) { d = tomba->heightOffset + (tomba->y - b->y + 0xB4); if (d > tomba->height + 0xB4) { break; } } else { d = tomba->y - b->y + (tomba->heightOffset + b->heightOffset); if (d > tomba->height + b->height) { break; } } }
                            if (b->unkBF == 0) {
                                r = f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 3);
                            } else {
                                r = f_ApplyActiveColliderImpactResponse(tomba, b, 0, 0);
                            }
                            if (r & 0x80) {
                                tomba->hitAngle = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 17:
                        f_HandleAttackOnCapper(tomba, b);
                        break;
                    }
                }
            }
        }
    }
}

s32 f_UpdateCapperSpawnAnchorState1(Actor *actor)
{
    Actor *p;
    u8 *g;
    s32 k;
    s32 r;

    for (p = g_ActiveWorldActors; p != 0; p = (u8 *)AS_S32(p->next)) {
        g = (u8 *)&g_GameState;
        if ((p->flags & 1) && p->subtype == 0x82 && g[0x185] < 8 && p->hitAngle == 0 && (p->animation & 8)) {
            if (f_TestActorCylinderOverlap(p, actor) == 0) {
                continue;
            }
            k = D_80134C08[p->variant];
            switch (p->variant) {
            case 0:
                k |= 2;
                break;
            case 1:
            case 4:
            case 7:
            case 10:
                k |= 1;
                break;
            default:
                k = 0;
                break;
            case 3:
                k |= 3;
                break;
            case 5:
            case 6:
                k |= 4;
                break;
            case 8:
            case 9:
                k |= 5;
                break;
            }
            r = k & 0xF;
            if (p->behaviour != 0) {
                k |= 8;
                r = k & 0xF;
            }
            if (r == 2) {
                p->state = 3;
                p->flags = 2;
                p->hitAngle = 2;
                actor->flags = 2;
                actor->state = 2;
                actor->subState = 1;
                actor->step = 0;
                f_SpawnImpactTransientEffect(2, POS(p), 0, (u8 *)&p->unk68);
                f_PlaySoundEffect(0xE, 0, 0);
                return 0;
            }
        } else if (p->flags == 1 && p->hitAngle == 0 && f_TestActorCylinderOverlapWithRadius(p, actor, actor->radius + 0x64) != 0) {
            f_ApplyActiveColliderImpactResponse(p, actor, 0, 0);
            return 1;
        }
    }
    return 0;
}

typedef struct { u8 pad[0x32]; s16 y; u8 pad2[0x158 - 0x34]; u8 *sup; } TombaS;
extern TombaS g_Tomba_TombaS;
extern s16 g_ActorListBCount_s16;
/* f_HandleAttackAndDefeatObjectBelowTomba, inlined */
static inline void inl_80110A94(Actor *actor, Actor *other)
{

    if (other->y >= g_Tomba_TombaS.y - 0x8C && f_TestActorCylinderOverlap(actor, other) != 0) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x80) & 0x80) {
            actor->hitAngle = 2;
            other->flags = 2;
            other->state = 2;
            other->subState = 6;
            other->step = 0;
        }
        other->hitAngle = 1;
        g_ActorLoopCount = 0;
    }
}
void f_DispatchAttackSceneryContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    s32 t;

    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListB;
            g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 12:
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 23:
                        t = a->variant;
                        if (t != 0) {
                            if (b == g_Tomba_TombaS.sup) {
                                break;
                            }
                        }
                        if (b->unk47 == 2) {
                            if (f_TestActorAgainstPartCylinderOverlap(a, b, b->parts[0]) != 0) {
                                if (a->contactSide == 0x10) {
                                    a->y = a->heightOffset + (U16_AT(b->parts[0], 0x30) + (b->height - b->heightOffset));
                                }
                                f_ApplyActiveColliderImpactResponse(a, b, b->parts[0], 0x1200);
                                g_ActorLoopCount = 0;
                            }
                        } else {
                            if (t == 0) {
                                if (b == g_Tomba_TombaS.sup) {
                                    break;
                                }
                            }
                            f_ResolveActiveColliderPartContact(a, b, b->parts[0], 0x1200);
                        }
                        break;
                    case 21:
                        f_HandleAttackOnSlopedPart(a, b, b->parts[0]);
                        break;
                    case 19:
                        f_ResolveActiveColliderPartContact(a, b, b->parts[1], 0);
                        break;
                    case 28:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if ((a->contactSide & 0x80) || (a->animation & 0xC)) {
                                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                                b->hitAngle = 1;
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 25:
                    case 26:
                    case 29:
                        f_ApplyActiveColliderCylinderImpact(a, b);
                        break;
                    case 32:
                        inl_80110A94(a, b);
                        break;
                    case 22:
                        f_HandleAttackOnChainPart(a, b);
                        break;
                    case 101:
                        f_ResolveActiveColliderType65Contact(a, b);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
/* f_DispatchContactsForPlayerActors, inlined */
static inline void inl_80110CB8(void) {
    u8 **list = g_ActorListC;
    Actor *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a->flags & 2)) {
            switch (a->variant) {
            case 1:
                if (a->subtype != 1) {
                    break;
                }
            case 0:
            case 4:
                f_DispatchTombaObjectContacts(a);
                break;
            }
        }
    }
}
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void) {
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    default:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        do {
            f_ResolveTombaClass5ActorContacts(tomba);
        } while (0);
        f_DispatchTombaEnemyContacts(tomba);
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            f_DispatchTombaSceneryContacts(tomba);
        }
    case 0:
    case 6:
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    inl_80110CB8();
    f_DispatchPickupObjectContacts();
    f_HandleMineFloorAndEdges(tomba);
}

extern s16 g_ScriptedButtonsPressed;
extern s16 g_ScriptedButtonsHeld;
/* Looks for an actor that Tomba can hold on to or stand on. */
u8 *f_FindTombaSupportActor(Tomba *tomba)
{
    u8 **p = g_ActorListBPrevious;
    u8 *b;
    s32 w;
    s32 v;

    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        b = *p++;
        g_ActorLoopCount--;
        if (b[0] & 1) {
            switch (b[2]) {
            case 0x17:
                if (b[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
                    b[0x29] = 1;
                    v = U16_AT(b, 0x80);
                    w = AS_U16(tomba->radius);
                    tomba->supportKind = 1;
                    tomba->unk15C = 0;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                    tomba->supportDistance = v + w - 0xC;
                    if (b[3] >= 0xB) {
                        g_ScriptedInteractionMode = 2;
                        tomba->state = 4;
                        g_ScriptedButtonsPressed = 0;
                        g_ScriptedButtonsHeld = 0;
                    }
                }
                break;
            case 0x16:
                if (b[0xBF] != 0 && f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
                    tomba->supportOffsetY = 0x14;
                    v = U16_AT(b, 0x80);
                    w = AS_U16(tomba->radius);
                    tomba->supportKind = 2;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                    tomba->supportDistance = v + w - 0x28;
                }
                break;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

void f_LandTombaOnPartAboveLava(Tomba *tomba, Actor *actor) {
    if (f_ResolveTombaPartCylinderContact(tomba, actor, actor->parts[0]) == 2 && D_800BF80D == 0 && !(g_PurifiedAreas & 2) &&
        tomba->y >= -0x987) {
        tomba->groundFlags = -0x7900;
    }
}

extern u8 *D_800E7FD8;
void f_HandleActiveColliderPartContact(Actor *actor, Actor *other) {
    if (other->unk47 == 2) {
        if (f_TestActorAgainstPartCylinderOverlap(actor, other, other->parts[0]) != 0) {
            if (actor->contactSide == 0x10) {
                actor->y = actor->heightOffset + (U16_AT(other->parts[0], 0x30) + (other->height - other->heightOffset));
            }
            f_ApplyActiveColliderImpactResponse(actor, other, other->parts[0], 0x1200);
            g_ActorLoopCount = 0;
        }
    } else if (actor->variant != 0 || other != D_800E7FD8) {
        f_ResolveActiveColliderPartContact(actor, other, other->parts[0], 0x1200);
    }
}

void f_AttachTombaToSupportPart(Tomba *tomba, u8 *b) {
    s32 k = 2;
    u16 t, u;

    if (b[0x47] != k && f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
        t = U16_AT(b, 0x80);
        b[0x29] = 1;
        u = tomba->radius;
        tomba->supportKind = 1;
        tomba->unk15C = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t + u - 12;
        if (b[3] >= 11) {
            g_ScriptedInteractionMode = k;
            tomba->state = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
    }
}

void f_BlockColliderAboveObject(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if ((u16)(actor->heightOffset + (actor->y - other->y + 0x78)) <= actor->height + 0x78) {
            if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1) & 0x80) {
                actor->hitAngle = 2;
            }
            g_ActorLoopCount = 0;
        }
    }
}

/* Tomba against the actor's first model part. */
void f_ResolveTombaActorPart0Contact(Tomba *tomba, Actor *actor)
{
    if (actor->unk47 == 2) {
        f_ResolveTombaPartCylinderContact(tomba, actor, actor->parts[0]);
    } else {
        f_ResolveActorAgainstPartCylinderContact(tomba, actor, actor->parts[0]);
    }
}

void f_LandActorOnPartTop(u8 *a, u8 *b) {
    u8 *c = PTR_AT(b, 0xC0);
    s16 dx, dz;
    u16 r, cy, ah;
    s32 h, d;

    dx = U16_AT(a, 0x2E) - U16_AT(c, 0x2C);
    dz = U16_AT(a, 0x36) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (S16_AT(a, 0x82) - S16_AT(a, 0x80) + S16_AT(b, 0x80) < r) {
        return;
    }
    d = U16_AT(a, 0x32) - (cy = U16_AT(c, 0x30));
    ah = U16_AT(a, 0x86);
    h = U16_AT(b, 0x84) + (ah - U16_AT(a, 0x84));
    if ((u16)(d + h) > (s16)ah + S16_AT(b, 0x86)) {
        return;
    }
    S16_AT(a, 0x32) = cy - h;
    a[0x29] = 1;
}

void f_SelectNearestItemUseTarget(Actor *actor, Actor *other) {
    u8 v;

    if (other->variant == 0x19) {
        v = other->unkBF;
    } else {
        v = other->behaviour;
    }
    if (v == 0 && f_TestActorCylinderOverlapWithRadius(actor, other, other->radius + 0x190) != 0) {
        if (D_1F80008C < D_1F800084) {
            D_1F800084 = D_1F80008C;
            D_1F800080_u8Ptr = other;
        }
    }
}

void f_ClampTombaInInterior(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    u16 lim = U16_AT(g, 0xA);

    if (g[0xF] == 2) {
        if (tomba->z >= 0x41E7) {
            lim += 0x28;
        }
    } else if (g[0xF] == 5) {
        if (tomba->x < 0x19DF) {
            tomba->x = 0x19DF;
        }
    }
    if (!(tomba->airState & 1) && tomba->y >= (s16)lim - tomba->bodyHeight) {
        tomba->y = lim - tomba->bodyHeight;
        f_ApplyTombaSupportedContactState(tomba);
        tomba->onGround |= 0x80;
    }
}

s32 f_BlockColliderByObject(Actor *actor, Actor *other) {
    if (other->behaviour != 0) {
        return 0;
    }
    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        return 0;
    }
    if (other->behaviour == 0) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 2) & 0x80) {
            actor->hitAngle = 2;
        }
    }
    g_ActorLoopCount = 0;
    return 1;
}

void f_ResolveObjectContact(Actor *actor, Actor *other)
{
    u16 x, y;

    if (other->subtype != 8) {
        x = other->heightOffset;
        y = other->height;
        other->heightOffset += 0x12C;
        other->height += 0x12C;
        if (f_TestActorPairCylinderOverlap(actor, other)) {
            actor->velY -= 0x800;
            if (actor->velY < -0x2000) {
                actor->velY = -0x2000;
            }
            actor->onGround = 1;
        }
        other->heightOffset = x;
        other->height = y;
    }
}

void f_AttachTombaToMovingSupportPart(Tomba *tomba, u8 *b) {
    u16 t;

    if (b[0xBF] != 0 && f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
        tomba->supportOffsetY = 20;
        t = U16_AT(b, 0x80) + tomba->radius;
        tomba->supportKind = 2;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t - 0x28;
    }
}

extern s8 g_ActorLoopCount_u8[];
extern s16 g_Tomba_yInt;
void f_HandleAttackAndDefeatObjectBelowTomba(Actor *actor, Actor *other) {
    if ((other->y >= (g_Tomba_yInt - 0x8C)) && (f_TestActorCylinderOverlap() != 0)) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x80) & 0x80) {
            actor->hitAngle = 2;
            other->flags = 2;
            other->state = 2;
            other->subState = 6;
            other->step = 0;
        }
        other->hitAngle = 1;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void f_HandleTombaEnemyContact(Tomba *tomba, Actor *actor) {
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);

    if (r >= 0) {
        if (tomba->supportKind == 12) {
            f_ResolveTombaActorImpactResponse(tomba, actor, r, 4);
        } else if (actor->subtype == 3 || actor->subtype == 4) {
            f_ResolveTombaActorImpactResponse(tomba, actor, r, 2);
        } else {
            f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
        }
    }
}

void f_HandleAttackContactWithSwitch(Actor *actor, Actor *other)
{
    s32 r;
    u16 d;

    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        return;
    }
    if (other->heightOffset >= 0xB5) {
        d = actor->heightOffset + (actor->y - other->y + 0xB4);
        if (d > actor->height + 0xB4) {
            return;
        }
    } else {
        d = actor->y - other->y + (actor->heightOffset + other->heightOffset);
        if (d > actor->height + other->height) {
            return;
        }
    }
    if (other->unkBF == 0) {
        r = f_ApplyActiveColliderBlockingResponse(actor, other, 0, 3);
    } else {
        r = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
    }
    if (r & 0x80) {
        actor->hitAngle = 2;
    }
    g_ActorLoopCount = 0;
}

typedef struct {
    u8 pad0[0xC0];
    s32 xC0[1];
} S11130C;
typedef struct {
    s16 pad0;
    s16 a;
    s16 pad4;
    s16 b;
    s16 pad8;
    s16 c;
} S13AE38;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
typedef struct { s16 v[5]; } PartInit5;
typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
typedef struct { s16 x, y, z; } AreaVec3s;
typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
typedef struct {
    s16 x, y, w, h;
} RECT16;
typedef struct {
    u8 x[8];
} S8;
typedef struct {
    u8 b[6][4];
} FlickerTbl;
void f_DispatchContactsForPlayerActors(void) {
    u8 **list = g_ActorListC;
    Actor *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a->flags & 2)) {
            switch (a->variant) {
            case 1:
                if (a->subtype != 1) {
                    break;
                }
            case 0:
            case 4:
                f_DispatchTombaObjectContacts(a);
                break;
            }
        }
    }
}

extern u8 g_SceneState_u8Array_8[];
extern u8 g_AreaSection_u8_8;
extern u8 *g_PipeAreaPlacementTablesByScene[];
extern u8 g_PipeAreaLateAreaPlacements[];
void f_CopyPaletteRowInVram(void);
u8 *f_AllocateActor(Actor *a, s32 b, s32 c, s32 d);

static inline u8 *GS01(void)
{
    return (u8 *)&g_GameState;
}

static inline u8 *GB01(void)
{
    return g_SceneState_u8Array_8;
}
/* Walks a sentinel-terminated 16-byte A01 placement table, evaluates area and persistent-progress gates,
 * allocates actors, copies position/reward fields, and installs lifecycle callbacks. */
void f_SpawnPipeAreaSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    /* The sections from 0xF on share one table. */
    if (g_AreaSection_u8_8 >= 0xF) {
        e = g_PipeAreaLateAreaPlacements;
    } else {
        e = g_PipeAreaPlacementTablesByScene[mode];
    }
    S16_AT(actor, 0x8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        /* e[0xB]: 1 only before the area is purified, 2 only when time is not stopped */
        if (e[0xB] == 1 && ((U16_AT(GS01(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS01()[3] != 0) {
            goto next;
        }
        /* 15 actors at most in a scene that is removed later */
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* e[0xA] = the condition; e[3] = the subtype */
        switch (e[0xA]) {

        case 0:
            break;
        case 1: /* not an actor: the place Tomba comes back to */
            if (mode == 6) {
                GB01()[0x45] = 1;
            } else {
                GB01()[0x45] = 0;
            }
            U16_AT(GB01(), 8) = U16_AT(e, 4);
            if (GB01()[0xF] == 2) {
                U16_AT(GB01(), 0xA) = U16_AT(e, 6) - 0xDC;
            } else {
                U16_AT(GB01(), 0xA) = U16_AT(e, 6);
            }
            U16_AT(GB01(), 0xC) = U16_AT(e, 8);
            break;
        case 2: /* a Capper already caught */
            if (GS01()[3] != 0) {
                goto next;
            }
            f_SpawnSteamColumnActor(0, e[3]);
            goto next;
        case 4: /* Gran: in each place only during her part of the story */
            switch (e[3]) {
            case 0:
                if (GS01()[0x51] == 0xFF) {
                    goto next;
                }
                if (GS01()[0x191] & 2) {
                    goto next;
                }
                break;
            case 3:
                if ((u32)(GS01()[0x18A] - 0x15) < 4) {
                    goto spawn;
                }
                goto next;
            }
            break;
        case 6:
            if (GS01()[0x18A] < 0x15) {
                goto next;
            }
            if (GS01()[0x18A] < 0x19) {
                break;
            }
            f_CopyPaletteRowInVram();
            goto next;
        case 7:
            if (e[3] == 1) {
                if (GS01()[0x18D] & 4) {
                    goto next;
                }
            } else {
                if (GS01()[0x18D] & 8) {
                    goto next;
                }
            }
            break;
        case 8:
            if (GS01()[0x18C] & 2) {
                goto next;
            }
            break;
        case 9:
            if (GS01()[0x18C] & 1) {
                goto next;
            }
            break;
        case 10:
            if (e[3] == 0) {
                if (GS01()[0x53] == 0) {
                    break;
                }
                goto next;
            } else if (e[3] == 1) {
                if (GS01()[0x18A] == 0x14) {
                    break;
                }
                goto next;
            }
            break;
        case 12:
            if (GS01()[0x53] == 0) {
                break;
            }
            goto next;
        case 13:
            if (e[3] == 3) {
                if (GS01()[0x18C] & 0x40) {
                    goto next;
                }
            } else if (e[3] == 1) {
                if (GS01()[0x18C] & 0x80) {
                    goto next;
                }
            }
            break;
        case 14:
            if (GS01()[0xA0] != 0xFF) {
                break;
            }
            if (GS01()[0x7F] != 0xFF) {
                break;
            }
            goto next;
        case 15:
            if (GS01()[0x196] & 8) {
                goto next;
            }
            break;
        case 16:
            if (GS01()[3] != 0) {
                goto next;
            }
            if (GS01()[0x18F] == e[3]) {
                break;
            }
            goto next;
        case 17:
            if (((GS01()[0x17C] >> (e[3] * 2)) & 3) < 2) {
                break;
            }
            goto next;
        case 18:
            if (GS01()[3] != 0) {
                goto next;
            }
            if (((GS01()[0x17C] >> ((e[3] & 1) * 2)) & 3) == 2) {
                break;
            }
            goto next;
        case 19:
            if ((GS01()[0x1B3] >> e[3]) & 1) {
                goto next;
            }
            break;
        case 20:
            if (GS01()[0x196] & 0x10) {
                goto next;
            }
            break;
        case 21:
            if (GS01()[0x75] == 0) {
                goto next;
            }
            break;
        case 22:
            if (GS01()[0x196] & 0x20) {
                goto next;
            }
            break;
        case 23:
            if (!(U16_AT(GS01(), 0x5E6) & 2)) {
                goto next;
            }
            break;
        }
    spawn: /* It is wanted: create it with the callback in the table. */
        p = f_AllocateActor(actor, e[0], e[1], e[2]);
        if (p != NULL) {
            POS_X(p) = S16_AT(e, 4) << 16;
            POS_Y(p) = S16_AT(e, 6) << 16;
            POS_Z(p) = S16_AT(e, 8) << 16;
            p->subtype = e[3];
            p->rotX = 0;
            p->rotY = 0;
            p->rotZ = 0;
            AS_S32(p->callback) = *(s32 *)(e + 0xC);
            /* The scene keeps a list of what it created. */
            if (mode != 0) {
                *(u8 **)((u8 *)actor + (S16_AT(actor, 0x8) << 2) + 0xC) = p;
                S16_AT(actor, 0x8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

extern ClutCycle D_801352CC[];
extern s8 D_80138FD0[];
void f_AnimateLavaPalettes(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;
    u8 *g = (u8 *)&g_GameState;

    if (*(u16 *)(g + 0x5E6) & 2) {
        return;
    }

    if (arg0 == 0) {
        s8 *p;
        i = 5;
        p = &D_80138FD0[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    if (g[3]) {
        return;
    }
    e = D_801352CC;
    for (i = 0; i < 6; i++, e++) {
        if (--D_80138FD0[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_80138FD0[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

extern s32 D_80135314;
void f_InitializeLavaPalettes(void);
/* f_SpawnRandomAreaSparks, inlined */
static inline void inl_80111C58(void) {
    u8 buf[16];

    if (g_TimeStopped == 0 && g_InsideWeaponlessInterior == 0) {
        if (--D_80135314 < 0) {
            f_SpawnTransientEffectAtFixedPosition(0x200, buf, 0);
            D_80135314 = (rand() >> 12) + 1;
        }
    }
}
/* Top-level A01 scene controller. Spawns exterior/interior actor tables, persistent pickups and ambient
 * effects, coordinates interior handoff, and prunes retired children. */
void f_UpdatePipeAreaSceneController(Actor *actor) {
    u8 *g;
    Tomba *tomba;
    u8 *g_f;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnPipeAreaSceneActorsFromPlacementTable(actor, 0);
        f_AnimateLavaPalettes(0);
        f_InitializeLavaPalettes();
        f_SpawnPersistentPickupPlacementTable(3, 0);
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == 2) {
            actor->subtype = g[0xF] + 1;
            f_SpawnPipeAreaSceneActorsFromPlacementTable(actor, 3);
            actor->subState = 3;
        }
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnPipeAreaSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        inl_80111C58();
        tomba = g_Tomba;
        g_f = g_SceneState_u8Array;
        if (g_f[0xE] != 0) {
            if (g_f[0xF] == 0) {
                if (tomba->z >= 0x28E7) {
                    POS_Z(tomba) = 0x28E60000;
                    g_TombaZ_s16 = tomba->z;
                }
            } else if (g_f[0xF] == 1) {
                if (tomba->z >= 0x2901) {
                    POS_Z(tomba) = 0x29000000;
                    g_TombaZ_s16 = tomba->z;
                }
            } else if (g_f[0xF] == 4) {
                if (tomba->z >= 0x3F0A) {
                    POS_Z(tomba) = 0x3F090000;
                    g_TombaZ_s16 = tomba->z;
                }
            }
        }
        f_AnimateLavaPalettes(1);
        f_PruneRetiredInteriorSceneChildren(actor);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

typedef struct { u8 state; u8 b1; u8 pad[2]; s32 h; } AmbSlot;
typedef struct { s16 x, y, z, w; } AmbPt;
extern AmbSlot D_80138FE0[];
extern AmbPt D_80135318[];
#define G870 ((u8 *)&g_GameState)
extern s32 f_ApproximateVectorLength2D();
extern s32 f_PlaySoundEffect();
extern s32 f_SetSoundEffectHandleVolume();
extern void f_RefreshSoundEffectHandleLifetime();
extern void f_StopSoundEffectHandle();
extern void f_ConfigureSoundEffectVoicePartitions();
extern void f_SetCommonAudioMixTarget();
extern void f_RetireSceneController();
extern s32 rsin();
extern s32 ratan2();
/* Maintains three looping positional ambience voices for the Pipe Area, including source selection,
 * attenuation, stereo direction, purification, and letterbox muting. */
void f_UpdatePipeAreaAmbientSoundController(Actor *actor)
{
    s32 vol = 0x7FFC;
    u8 *g;
    s16 i;
    AmbSlot *s;
    u32 w;
    s32 l, r;
    AmbPt *p, *q;
    s32 best, d, j, dy, ang, v;
    s16 l2;
    s16 rr;
    s32 k;

    switch (actor->state) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(3);
        for (i = 0; i < 3; i++) {
            D_80138FE0[i].state = 0;
            D_80138FE0[i].b1 = 0;
            D_80138FE0[i].h = 0;
        }
        actor->state = 1;
    case 1:
        /* three sounds: 0 by Tomba's X, 1 by his height, 2 the nearest of several points */
        for (i = 0; i < 3; i++) {
            g = G870;
            s = &D_80138FE0[i];
            if (g[3] != 0 || (s8)g_SceneState_u8Array[5] >= 2 || g_SceneState_u8Array[0xE] != 0) {
                w = 0;
            } else {
                switch (i) {
                case 0: {
                    /* not once the area is purified */
                    if ((*(u16 *)(g + 0x5E6) & 2) && g[1] >= 0xF) {
                        r = 0;
                        l = r;
                    } else {
                        l = 0x60 - ((0x4E20 - g_TombaX_s16) >> 4);
                        r = 0x40 - ((0x4A38 - g_TombaX_s16) >> 3);
                        if (l < 0) {
                            l = 0;
                        } else if (l > 0x3C) {
                            l = 0x3C;
                        }
                        if (r < 0) {
                            r = 0;
                        } else if (r > 0x3C) {
                            r = 0x3C;
                        }
                    }
                    w = (l << 16) | r;
                    break;
                }
                case 1: {
                    /* also only before purification */
                    l = 0;
                    if (!(*(u16 *)(g + 0x5E6) & 2)) {
                        l = 0x216 - ((0xDAC - g_TombaY_s16) >> 4);
                        if (l < 0) {
                            l = 0;
                        } else if (l >= 0x80) {
                            l = 0x7F;
                        }
                    }
                    w = (l << 16) | l;
                    break;
                }
                case 2:
                    /* the nearest of ten points; the ones after the second only if they have been turned on */
                    p = D_80135318;
                    best = f_ApproximateVectorLength2D(g_TombaX_s16 - p->x, g_TombaZ_s16 - p->z);
                    for (j = 1; j < 10; j++) {
                        if (j < 2 || ((g[0x184] >> (j - 2)) & 1)) {
                            q = &D_80135318[j];
                            d = f_ApproximateVectorLength2D(g_TombaX_s16 - q->x, g_TombaZ_s16 - q->z);
                            if (d < best) {
                                best = d;
                                p = q;
                            }
                        }
                    }
                    dy = __builtin_abs((g_TombaY_s16 - p->y) >> 5);
                    /* too far away */
                    if (best > 0x400 || dy > 0x40) {
                        w = 0;
                        break;
                    }
                    /* the angle from the camera, for the stereo */
                    { s16 *cp = g_Camera_s16Array_9; s32 px = p->x; ang = ratan2(p->z - cp[5], px - cp[1]) - cp[0x11]; } ;
                    v = 0x28 - (rsin(best) >> 6);
                    v -= dy >> 1;
                    if (v < 0) {
                        v = 0;
                    }
                    ang &= 0xFFF;
                    if (ang > 0x800) {
                        ang = 0x1000 - ang;
                    }
                    /* straight ahead: the same on both sides */
                    if ((u32)(ang - 0x381) < 0xFF) {
                        l2 = v;
                        rr = v;
                    } else if (ang < 0x400) {
                        /* on the right */
                        rr = v;
                        l2 = (v * rsin(ang)) >> 12;
                        if (l2 >= 0x80) {
                            l2 = 0x7F;
                        } else if (l2 < 0) {
                            l2 = 0;
                        }
                    } else {
                        /* on the left */
                        l2 = v;
                        rr = (v * rsin(ang)) >> 12;
                        if (rr >= 0x80) {
                            rr = 0x7F;
                        } else if (rr < 0) {
                            rr = 0;
                        }
                    }
                    w = (l2 << 16) | rr;
                    break;
                default:
                    w = 0;
                    break;
                }
            }
            /* half as loud during a scene */
            if (g_ScriptedInteractionMode == 1) {
                w >>= 1;
                w &= 0x7FFF7FFF;
            }
            /* start each sound again when it stops */
            switch (s->state) {
            case 0:
                s->state = 1;
                if (s->h != 0) {
                    f_StopSoundEffectHandle(s->h);
                }
                switch (i) {
                case 0:
                    k = 0x86;
                    break;
                case 1:
                    k = 0x87;
                    break;
                case 2:
                    k = 0x85;
                    break;
                default:
                    continue;
                }
                s->h = f_PlaySoundEffect(k, 0, -0x7F);
                break;
            case 1: /* its volume */
                if (f_SetSoundEffectHandleVolume(s->h, w >> 16, w & 0xFFFF) == 0) {
                    s->state = 0;
                } else {
                    f_RefreshSoundEffectHandleLifetime(s->h);
                }
                break;
            }
        }
        vol >>= 2;
        if (vol < 0) {
            vol = 0;
        }
        f_SetCommonAudioMixTarget(vol);
        break;
    case 2:
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

typedef struct {
    s16 x, y, w, h;
} RectA;
extern u8 *g_UiPrimitiveCursor;
extern void *g_RenderOrderingTables_voidPtr;
void f_CopyPaletteRowInVram(void) {
    RectA r;
    u8 *p;

    p = g_UiPrimitiveCursor;
    r.x = 0x3F0;
    r.y = 0xE5;
    r.w = 0x10;
    r.h = 1;
    SetDrawMove(p, &r, 0x3F0, 0xEB);
    AddPrim(g_RenderOrderingTables_voidPtr, p);
    g_UiPrimitiveCursor = (p = p + 0x18);
}

extern u32 *g_RenderOrderingTables;
void f_SpawnRandomAreaSparks(void) {
    u8 buf[16];

    if (g_TimeStopped == 0 && g_InsideWeaponlessInterior == 0) {
        if (--D_80135314 < 0) {
            f_SpawnTransientEffectAtFixedPosition(0x200, buf, 0);
            D_80135314 = (rand() >> 12) + 1;
        }
    }
}

typedef struct {
    s16 lo, hi;
} Range16;
extern Range16 D_80135BA0[];
extern u8 g_TombaZone;
s32 f_IsInsideAreaSectionRange(s32 x) {
    u8 v;
    s32 k;
    s32 i;

    k = -1;
    v = g_TombaZone;
    for (i = 0; i < 6; i++) {
        if (v >= D_80135BA0[i].lo && v <= D_80135BA0[i].hi) {
            k = i;
            break;
        }
    }
    if (k < 0) {
        return 0;
    }
    if (x >= D_80135BA0[k].lo && x <= D_80135BA0[k].hi) {
        return 1;
    }
    return 0;
}

extern u8 g_UsingItem;
void f_UpdateBucketFillHandover(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    Actor *o = actor->unk14;

    switch (actor->subState) {
    case 0:
        {
        u8 *pos;
        if (tomba->subState != 0x12) {
            return;
        }
        pos = POS(tomba);
        actor->subState++;
        {
            s32 x = o->x;
            s32 z = o->z;
            g_ScriptedInteractionMode = 2;
            tomba->facing = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(pos, x, z), tomba->planeYaw, 0);
        }
        }
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        actor->rotY = tomba->rotY;
        return;
    case 1:
        if (f_UpdateItemHandoverSequence(actor, o) == 1) {
            actor->subState++;
            f_SpawnRisingMarkEffect(o);
        }
        break;
    case 2:
        if (f_UpdateItemHandoverSequence(actor, o) == 2) {
            g_UsingItem = 0;
            g_ScriptedInteractionMode = 0;
            actor->state = 3;
        }
        break;
    }
    f_PositionActorFromModelParts(actor, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
    actor->active = 1;
    f_QueueClass5ActorForRender(actor);
}

void f_UpdateBackEquipmentBucketActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (actor->behaviour == 0) {
            f_InitializeBackEquipmentProxyModel(actor);
        }
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        if (actor->behaviour == 0) {
            f_UpdateBucketFillHandover(actor);
            return;
        }
        return;
    case 2:
        f_FillEquippedBucketFromSource(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 g_FileTableEntry10;
extern u8 D_80139294_u8Array[];
extern u8 D_800A3D40[];
void f_InitializePipeAreaQuestPickupActor(Actor *actor)
{
    S16_AT(actor, 0x5C) = 0;
    AS_S32(actor->resource) = g_FileTableEntry10;
    switch (actor->subtype & 0x7F) {
    case 3:
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 6);
        actor->unk68 = 0x7C;
        actor->renderMode = 0;
        break;
    case 4:
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 7);
        actor->unk68 = 0x7D;
        actor->renderMode = 0;
        break;
    case 5:
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 8);
        actor->unk68 = 0x7E;
        actor->renderMode = 1;
        break;
    }
    actor->renderKind = 0x11;
    actor->radius = 0x19;
    actor->width = 0x32;
    actor->heightOffset = 0x32;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->unk5A = 0;
    actor->height = 0x64;
    actor->hitAngle = 0;
    if (actor->subtype & 0x80) {
        actor->flags = 2;
        actor->unk60 = actor->unk68;
        f_InitializeActorScript(actor, 0, D_800A3D40);
        actor->scriptStatus = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        actor->subState = 1;
    } else {
        actor->flags = 1;
    }
    S16_AT(actor, 0x7A) = 0x1600;
    actor->unk7C = 0x1600;
    actor->unk7E = 0x1600;
}

extern u8 D_800BF9FF;
typedef struct { s16 a2; s16 a1; u8 w; u8 h; s16 k; } PickupDef;
extern PickupDef D_800A2A74;
void f_UpdatePipeAreaScenePropActor();
void f_UpdatePipeAreaQuestPickupState1_0(Actor *a);
void f_UpdatePipeAreaQuestPickupState1_1(Actor *arg0);
/* Shared A01 pickup/quest-prop lifecycle dispatcher. Handles hot-water transformations, anemone rewards,
 * persistent item grants, and several area-specific pickup variants.\n\nEvent ownership atlas: completes 0x11
 * Get Bombs!, 0x50 The Best Hash Potatoes!, 0x65 Sea Anemone's Burning Dregs. */
void f_UpdatePipeAreaQuestPickupActor(Actor *actor)
{
    Actor *p;
    PickupDef *t;
    s16 k;
    u8 *q;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        /* build it, by kind */
        switch (actor->subtype) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x18) != 0) {
                break;
            }
actor->flags = 1;
actor->radius = 0x14;
actor->width = 0x28;
actor->heightOffset = 0x14;
actor->height = 0x28;
AS_PTR(actor->linked) = NULL;
/* with a second actor just behind it */
actor->rotY = 0xC00;
            f_SetPickupWhiteTintEnabled(actor, 1);
            p = f_AllocateActor(actor, 0x82, 3, 0x10);
            if (p != NULL) {
AS_PTR(actor->linked) = p;
p->subtype = 0;
p->x = actor->x;
p->y = actor->y;
p->z = actor->z + 0x64;
p->callback = f_UpdatePipeAreaScenePropActor;
            }
            break;
        case 1:
            t = &D_800A2A74;
            if (f_InitializeSinglePartActorModel(actor, t->a1, D_800A2A74.a2) != 0) {
                break;
            }
            actor->flags = 1;
            actor->radius = t->w;
            actor->width = t->w * 2;
            actor->heightOffset = t->h;
            actor->height = t->h * 2;
            k = t->k;
            actor->rotY = 0;
            actor->rotX = 0;
            actor->rotZ = 0xF46;
            AS_PTR(actor->linked) = NULL;
            actor->unk68 = k;
            f_SetPickupWhiteTintEnabled(actor, 1);
            break;
        case 2: /* a sprite on the ground */
            actor->renderKind = 0x11;
            S16_AT(actor, 0x7A) = 0x1C00;
            S16_AT(actor, 0x7C) = 0x1C00;
            S16_AT(actor, 0x7E) = 0x1C00;
            S16_AT(actor, 0x5A) = 0;
            actor->unk47 = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 4);
            actor->flags = 1;
            actor->radius = 0x20;
            actor->width = 0x40;
            actor->heightOffset = 0x20;
            actor->height = 0x40;
            f_SetPickupWhiteTintEnabled(actor, 0);
            break;
        case 3:
        case 4:
        case 5:
        case 0x83:
        case 0x84:
            f_InitializePipeAreaQuestPickupActor(actor);
            break;
        case 6:
        case 7:
            actor->renderKind = 0x11;
            S16_AT(actor, 0x7A) = 0x1C00;
            S16_AT(actor, 0x7C) = 0x1C00;
            S16_AT(actor, 0x7E) = 0x1C00;
            S16_AT(actor, 0x5A) = 0;
            actor->unk47 = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 0xC);
            actor->flags = 1;
            actor->radius = 0x20;
            actor->width = 0x40;
            actor->heightOffset = 0x20;
            actor->height = 0x40;
            break;
        case 8:
            /* only in section 0x1A */
            if (g_AreaSection != 0x1A) {
                actor->state = 3;
                break;
            }
            actor->renderKind = 0x10;
            S16_AT(actor, 0x5A) = 0;
            actor->unk47 = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 0xE);
            actor->flags = 1;
            actor->radius = 0x20;
            actor->width = 0x40;
            actor->heightOffset = 0x20;
            actor->height = 0x40;
            f_SetPickupWhiteTintEnabled(actor, 0);
            actor->unk68 = 0x92;
            break;
        case 9:
            actor->subtype = 0xF;
            f_InitializeSpriteGroundPickupFromRewardSelector(actor);
            f_SetPickupWhiteTintEnabled(actor, 0);
            actor->renderKind = 0x10;
            actor->subtype = 9;
            actor->flags = 1;
            break;
        }
        break;
    case 1: /* waiting to be taken */
        switch (actor->subtype) {
        case 1: /* It goes away when Tomba leaves the building. */
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                break;
            }
        case 0:
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
                f_UpdatePickupBlinkRenderFlag(actor, 1);
            }
            break;
        case 2:
            f_TestAndQueueActorForRender(actor);
            f_UpdatePickupBlinkRenderFlag(actor, 0);
            break;
        case 3:
        case 4:
        case 5:
        case 0x83:
        case 0x84:
            f_TestAndQueueActorForRender(actor);
            f_AdvanceActorTimedFrameSequence(actor);
            switch (actor->subState) {
            case 0:
                f_UpdatePipeAreaQuestPickupState1_0(actor);
                break;
            case 1:
                f_UpdatePipeAreaQuestPickupState1_1(actor);
                break;
            }
            break;
        case 6:
        case 7:
            f_TestAndQueueActorForRender(actor);
            break;
        case 8:
            f_TestAndQueueActorForRender(actor);
            f_UpdatePickupBlinkRenderFlag(actor, 0);
            break;
        case 9:
            actor->active = 1;
            f_QueueClass5ActorForRender(actor);
            f_UpdatePickupBlinkRenderFlag(actor, 0);
            break;
        }
        break;
    case 2: /* taken */
        switch (actor->subtype) {
        case 0: /* the bombs: event 0x11 ends */
            f_AddItemWithMessage(0x2B, 1);
            f_DespawnGrabbedItem(actor);
            f_UpdateEvent(0x11);
actor->state = 3;
if (actor->linked != NULL) {
    actor->linked->state = 3;
}

            g_GameState.pad1[0x18B] |= 2;
            break;
        case 1:
            f_GrantNonGemPickupReward(actor);
            actor->state = 3;
            break;
        case 2:
            f_AddItemWithMessage(0x7F, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
            break;
        case 3:
        case 4:
        case 5:
            if (actor->unk68 != 0x7E || f_UpdateEvent(0x50) >= 0) {
                f_GrantNonGemPickupReward(actor);
                D_800BF9FF = 0;
            }
            actor->state++;
            break;
        case 6:
        case 7:
            if (f_UpdateEvent(0x65) >= 0) {
                f_AddItemWithMessage(0x3E, 1);
                f_DespawnGrabbedItem(actor);
                g_GameState.pad1[0x17B] += 1 << ((actor->subtype & 1) * 2);
            }
            actor->state = 3;
            break;
        case 8:
            f_GrantNonGemPickupReward(actor);
            g_GameState.pad1[0x195] |= 0x10;
            actor->state = 3;
            break;
        case 9:
            if (f_GrantHalfPotOfLifePickup(actor) != 0) {
                g_GameState.pad1[0x195] |= 0x20;
                actor->state = 3;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u16 g_TombaX_u16;
/* Returns true only when Tomba is in the exterior faucet interaction region, is not travelling or in the
 * blocked appearance state, and no item is already under the hot-water faucet. */
s32 f_CanPlaceItemUnderHotWaterFaucet(void) {
    GameState *g = &g_GameState;

    if ((g->pad1[0x10] & 4) || (U16_AT(g, 0x2E) & 0x200) || g->pad1[2] != 0 || g->pad1[0x18E] != 0) {
        return 0;
    }
    if (g_TombaZone != 10) {
        return 0;
    }
    return (u16)(g_TombaX_u16 - 0x50F0) < 0x1F0;
}

void f_UpdatePipeAreaQuestPickupActor();
/* Consumes item 0x7C or 0x7D and spawns its under-faucet transformation actor, recording transformation
 * progress for later recovery. */
void f_PlaceItemUnderHotWaterFaucet(s32 k) {
    Actor *p = f_AllocateActor(NULL, 0, 5, 3);
    u8 *g;

    if (p != NULL) {
        g = g_SceneState_u8Array;
        g[2] = 1;
        g[3] = k;
        f_RemoveItemWithoutMessage(k, 1);
        p->callback = f_UpdatePipeAreaQuestPickupActor;
        switch (k) {
        case 0x7C:
            p->subtype = 0x83;
            D_800BF9FF = 3;
            break;
        case 0x7D:
            p->subtype = 0x84;
            D_800BF9FF = 4;
            break;
        }
    }
}

void f_UpdateRisingMarkEffectActor();
void f_UpdatePipeAreaQuestPickupActor();
void f_UpdatePipeAreaScenePropActor();
void f_UpdateInteractionZoneActor();
u8 *f_SpawnPipeAreaQuestPickupActor(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(actor, 1, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = b;
    p->callback = f_UpdatePipeAreaQuestPickupActor;
    return p;
}

u8 *f_SpawnPipeAreaQuestPickupActorType0(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 1, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 0;
    p->callback = f_UpdatePipeAreaQuestPickupActor;
    return p;
}

void f_UpdatePipeAreaScenePropActor();
void f_UpdatePipeAreaQuestPickupActor();
u8 *f_SpawnPipeAreaQuestPickupActorType2(Actor *a0) {
    Actor *p = f_AllocateActor(a0, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 2;
    p->callback = f_UpdatePipeAreaQuestPickupActor;
    return p;
}

void f_InitializeMudballPickupSprite(Actor *actor) {
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x1C00;
    S16_AT(actor, 0x7C) = 0x1C00;
    S16_AT(actor, 0x7E) = 0x1C00;
    S16_AT(actor, 0x5A) = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 4);
    actor->flags = 1;
    actor->radius = 0x20;
    actor->width = 0x40;
    actor->heightOffset = 0x20;
    actor->height = 0x40;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

void f_QueueBlinkingPickupForRender(Actor *actor) {
    f_TestAndQueueActorForRender();
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}

void f_CollectMudball(Actor *actor) {
    f_AddItemWithMessage(0x7F, 1);
    f_DespawnGrabbedItem(actor);
    actor->state = 3;
}

void f_UpdatePipeAreaQuestPickupState1_0(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle != 0) {
            f_AdvanceHotWaterFaucetItemTransformation(actor);
            actor->step++;
        }
        break;
    case 1:
        if (actor->hitAngle == 0) {
            actor->step = 0;
        }
        break;
    }
    actor->hitAngle = 0;
}

/* Advances the under-faucet item chain from 0x7C to 0x7D or from 0x7D to 0x7E and updates its persistent
 * transformation stage. */
void f_AdvanceHotWaterFaucetItemTransformation(Actor *actor) {
    switch (actor->unk68) {
    case 0x7C:
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 7);
        actor->unk68 = 0x7D;
        actor->subtype = 4;
        D_800BF9FF = 4;
        break;
    case 0x7D:
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 8);
        actor->renderMode = 1;
        actor->unk68 = 0x7E;
        actor->subtype = 5;
        D_800BF9FF = 5;
        break;
    }
}

extern M2C_UNK D_80135628;
void f_UpdatePipeAreaQuestPickupState1_1(Actor *actor) {
    u8 temp_v1;

    f_RunActorScriptInterpreter();
    temp_v1 = actor->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_UpdatePipeAreaQuestPickupState1_1_1(actor);
        if (actor->scriptFlags == 0xFF) {
            f_LoadActorScript(actor, &D_80135628);
            actor->scriptStatus = 1;
            actor->step = (u8) (actor->step + 1);
            return;
        }
        return;
    case 1:
        f_UpdatePipeAreaQuestPickupState1_1_1(actor);
        if (actor->scriptFlags == 0) {
            actor->z = 0x2340;
            actor->scriptStatus = 1;
            actor->step = (u8) (actor->step + 1);
            return;
        }
        break;
    case 2:
        if (actor->scriptFlags == 0xFF) {
            actor->flags = 1;
            actor->subState = 0;
            actor->step = 0U;
            actor->subtype = (u8) (actor->subtype & 0x7F);
            actor->unk68 = (u16) actor->unk60;
        }
        break;
    }
}

extern PairOwner g_Tomba_PairOwner;
void f_UpdatePipeAreaQuestPickupState1_1_1(Actor *actor) {
    PairOwner *g = &g_Tomba_PairOwner;

    S16_AT(actor, 0x2E) = (g->p0[0x2C / 4] + g->p1[0x2C / 4]) / 2;
    actor->y = (g->p0[0x30 / 4] + g->p1[0x30 / 4]) / 2;
    S16_AT(actor, 0x36) = (g->p0[0x34 / 4] + g->p1[0x34 / 4]) / 2;
    S16_AT(actor, 0x2E) += rcos(S16_AT(g, 0x56)) >> 6;
    S16_AT(actor, 0x2E) += rcos(S16_AT(g, 0x56)) >> 8;
    actor->y -= 0x14;
}

extern u8 *g_SpawnedPickup;
extern u8 D_80135C38[];
extern u8 D_80135BE8[];
extern u8 *D_80138FFC_u8Ptr;
extern u8 D_80139000;
s32 f_LowerQuestPickupScriptStep(u8 *a) {
    S16_AT(a, 0x32) += 8;
    if (S16_AT(a, 0x32) >= -0x1AB2) {
        S16_AT(a, 0x32) = -0x1AB2;
        return 1;
    }
    return 0;
}

/* Allocates the quest-pickup actor produced when an Anemone capture completes. The spawned pickup uses
 * subtype 5, the shared Pipe Area quest-pickup lifecycle, and reward variant 6 or 7 selected from the Anemone
 * index parity. */
u8 *f_SpawnAnemoneCaptureQuestPickup(Actor *actor) {
    u8 t;
    Actor *p = f_AllocateActor(actor, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    t = actor->subtype;
    p->callback = f_UpdatePipeAreaQuestPickupActor;
    p->subtype = (t & 1) + 6;
    p->x = actor->x;
    p->y = actor->y;
    p->z = actor->z;
    return p;
}

void f_InitializeQuestPickupSprite(Actor *actor) {
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x1C00;
    S16_AT(actor, 0x7C) = 0x1C00;
    S16_AT(actor, 0x7E) = 0x1C00;
    S16_AT(actor, 0x5A) = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 0xC);
    actor->flags = 1;
    actor->radius = 0x20;
    actor->width = 0x40;
    actor->heightOffset = 0x20;
    actor->height = 0x40;
}

void f_QueueRenderOnly(void) {
    f_TestAndQueueActorForRender();
}

/* Completes event 0x65, grants item 0x3E, despawns the held reward, and advances the indexed anemone progress
 * field.\n\nEvent ownership atlas: completes 0x65 Sea Anemone's Burning Dregs. */
void f_GrantAnemoneQuestReward(Actor *actor) {
    if (f_UpdateEvent(0x65) >= 0) {
        f_AddItemWithMessage(0x3E, 1);
        f_DespawnGrabbedItem(actor);
        g_GameState.pad1[0x17B] += 1 << ((actor->subtype & 1) * 2);
    }
    actor->state = 3;
}

extern M2C_UNK D_80139294;
void f_InitializePickupForSection1A(Actor *actor) {
    if (g_AreaSection != 0x1A) {
        actor->state = 3;
        return;
    }
    actor->renderKind = 0x10;
    S16_AT(actor, 0x5A) = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = (s32) g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, &D_80139294, 0xE);
    actor->flags = 1;
    actor->radius = 0x20;
    actor->width = 0x40;
    actor->heightOffset = 0x20;
    actor->height = 0x40;
    f_SetPickupWhiteTintEnabled(actor, 0);
    actor->unk68 = 0x92;
}

void f_QueueBlinkingPickupForRender2(Actor *actor) {
    f_TestAndQueueActorForRender();
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}

void f_InitializeSpriteQuestReward(Actor *actor) {
    actor->subtype = 0xF;
    f_InitializeSpriteGroundPickupFromRewardSelector();
    f_SetPickupWhiteTintEnabled(actor, 0);
    actor->renderKind = 0x10;
    actor->subtype = 9;
    actor->flags = 1;
}

void f_RenderBlinkingPickupInFront(Actor *actor) {
    actor->active = 1;
    f_QueueClass5ActorForRender();
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}

extern u8 D_8013567C[];
extern u8 D_80135688[];
extern u8 D_80135694[];
extern u8 D_801356A0[];
extern u16 g_TombaY;
extern u16 g_TombaZ_u16;
s32 f_UpdateSceneryRewardCamera(Actor *actor)
{
    s32 pad[4];
    u8 *t = g_CameraState_u8Array;
    s32 r;

    switch (actor->step) {
    case 0:
        f_SetCameraMode(7);
        S16_AT(t, 0x3A) = g_TombaX_u16;
        S16_AT(t, 0x3E) = g_TombaY;
        S16_AT(t, 0x42) = g_TombaZ_u16;
        f_StartCameraTransformInterpolation(t, D_8013567C, 0x20);
        actor->step++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(t) == 1) {
            actor->step++;
        }
        break;
    case 2:
        if (actor->timer != 0) {
            actor->timer--;
            break;
        }
        f_StartCameraTransformInterpolation(t, D_80135688, 0x50);
        actor->subStep = 0;
        actor->step++;
        break;
    case 3:
        r = f_UpdateCameraTransformInterpolation(t);
        if (r == 1) {
            switch (actor->subStep) {
            case 0:
                f_StartCameraTransformInterpolation(t, D_80135694, 0x40);
                actor->subStep++;
                break;
            case 1:
                actor->step++;
                break;
            }
        }
        break;
    case 4:
        if (S16_AT(AS_S32(actor->linked), 0x4A) == 0) {
            actor->timer = 0x30;
            actor->step++;
        }
        break;
    case 5:
        if (actor->timer != 0) {
            actor->timer--;
            break;
        }
        f_StartCameraTransformInterpolation(t, D_801356A0, 0x40);
        actor->step++;
        break;
    case 6:
        if (f_UpdateCameraTransformInterpolation(t) == 1) {
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BFA06;
void f_UpdateSceneryRewardOnPart(Actor *actor) {
    u8 temp_v1;
    void *temp_s1;

    temp_v1 = actor->subState;
    temp_s1 = actor->linked->parts[0];
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BFA06 & 2) {
            actor->subState = 3U;
        } else {
            actor->subState = 1U;
        }
        actor->flags = 1;
        f_SetPickupWhiteTintEnabled(actor, 1);
        actor->scaleX = 0x1800;
        actor->scaleY = 0x1800;
        actor->scaleZ = 0x1800;
        break;
    case 1:
        if (D_800BFA06 & 2) {
            actor->subState = 2U;
            actor->step = 0;
        }
        break;
    case 2:
        if (f_UpdateSceneryRewardCamera(actor) != 0) {
            actor->subState = (u8) (actor->subState + 1);
        }
        break;
    }
    actor->x = (u16) U16_AT(temp_s1, 0x2C);
    actor->y = (s16) (U16_AT(temp_s1, 0x30) - 0x48);
    actor->z = (u16) U16_AT(temp_s1, 0x34);
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorScaledModelTransforms(actor);
        f_UpdatePickupBlinkRenderFlag(actor, 1);
    }
}

void f_FollowOwnerPartAsPickup(Actor *actor) {
    u8 *q = actor->linked->parts[0];

    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->flags = 1;
        f_SetPickupWhiteTintEnabled(actor, 0);
    case 1:
        actor->x = S16_AT(q, 0x2C);
        actor->y = S16_AT(q, 0x30) - 0x48;
        actor->z = S16_AT(q, 0x34);
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdatePickupBlinkRenderFlag(actor, 0);
        }
        break;
    }
}

void f_UpdateFallingPickup(Actor *actor) {
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->flags = 1;
        actor->velY = 0;
    case 1:
        actor->velY += 0x300;
        if (actor->velY > 0x3000) {
            actor->velY = 0x3000;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->onGround == 0) {
            f_ResolveActorAreaPlanePosition(actor);
            f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        }
        break;
    }
    f_TestAndQueueActorForRender(actor);
    actor->onGround = 0;
}

extern u8 g_InteriorTransition;
/* One leaf of an interior door: opens, waits for the room change and closes again. */
void f_RunInteriorDoorPartSequence(u8 *a, u8 *b) {
    u8 *t;

    switch (a[5]) {
    case 0:
        a[5]++;
        S16_AT(b, 0xE) = S16_AT(b, 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a);
        a[0x5E] = 1;
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) >= 0x19 && f_CloseMirroredInteriorDoorPart(a) != 0) {
            a[0x5E] = 0;
            a[5]++;
        }
        break;
    case 3:
        t = g_SceneState_u8Array;
        if (t[0x10] == 3) {
            a[0x5E] = 1;
            a[5]++;
        } else if (t[0x10] == 7) {
            t[0x10] = 0;
            a[5] = 6;
            f_PlaySoundEffect(0x17, 0, 0);
            a[0x5E] = 1;
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(a) != 0) {
            a[5]++;
        }
        break;
    case 6:
        if (f_OpenInteriorDoorPart(a) != 0) {
            S16_AT(a, 0x40) = 0x18;
            a[5]++;
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 8:
        if (f_CloseInteriorDoorPart(a) != 0) {
            a[5] = 3;
            f_PlaySoundEffect(0x18, 0, 0);
            g_InteriorTransition = 0;
        }
        break;
    }
}

#define LP(p) (*(u8 **)((u8 *)(p) + 0xC0))
extern u8 D_80135B24[][2];
extern s16 *D_80135B0C[];
extern s16 g_FreeModelPartCount;
/* Builds and updates the multipart scenery assemblies selected by A01 interior placement records. Reward mode
 * 4 commits event 0x56, The Laughing Door; the other modes select related interior model assemblies.\n\nEvent
 * ownership atlas: completes 0x56 The Laughing Door. */
void f_UpdatePipeAreaInteriorSceneryAssemblyActor(Actor *actor) {
    s32 i;
    s16 *r;
    u8 *pa;
    u8 *q;

    switch (actor->state) {
    case 0:
        actor->partFrame = D_80135B24[actor->subtype][0];
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->state++;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        r = D_80135B0C[actor->subtype];
        i = 0;
        if (actor->partFrame != 0) {
            pa = actor;
        loop:
            i++;
            q = f_AllocateActorModelPart();
            LP(pa) = q;
            S16_AT(q, 6) = *r++;
            S16_AT(LP(pa), 0) = *r++;
            S16_AT(LP(pa), 2) = *r++;
            S16_AT(LP(pa), 4) = *r++;
            S16_AT(LP(pa), 8) = *r++;
            S16_AT(LP(pa), 0xA) = *r++;
            S16_AT(LP(pa), 0xC) = *r++;
            f_SetActorPartModel(LP(pa), 0xC, *r++);
            pa += 4;
            if (i < actor->partFrame) {
                goto loop;
            }
        }
        actor->renderMode |= 4;
        LP((u8 *)actor)[0x3F] = 0x10;
        switch (actor->subtype) {
        case 0:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->behaviour = 0;
            break;
        case 1:
            S16_AT(LP((u8 *)actor), 2) = 0x28A;
            break;
        case 4:
            actor->animation = 1;
            actor->unkBF = 1;
            f_UpdateEvent(0x56);
            break;
        case 5:
            actor->unkBF = 1;
            actor->animation = 0;
            actor->rotY = 0xC00;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
        case 4:
            f_RunInteriorDoorPartSequence(actor, actor->parts[1]);
            S16_AT(actor->parts[2], 0xA) = S16_AT(actor->parts[1], 0xA);
            break;
        case 5:
            f_RunInteriorDoorPartSequence(actor, actor->parts[1]);
            break;
        case 1:
        case 2:
        case 3:
            break;
        }
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateCapperHeadEffectActor(Actor *actor)
{
    u8 *o;
    s32 v;
    s32 x;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        v = g_FileTableEntry10;
        actor->renderMode = 1;
        actor->renderKind = 0x10;
        AS_S32(actor->resource) = v;
        actor->spriteClut = 0;
        actor->unk47 = 0;
        actor->unk5A = 0;
        actor->partFrame = 0xF0;
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 0);
        break;
    case 1:
        o = actor->linked;
        actor->active = o[1];
        if (actor->active != 0) {
            x = (rcos(S16_AT(o, 0x56)) * 150) >> 12;
            v = rsin(S16_AT(o, 0x56));
            actor->x = U16_AT(o, 0x2E) + x;
            actor->y = U16_AT(o, 0x32) - 0x50;
            actor->z = U16_AT(o, 0x36) + (-(v * 150) >> 12);
            f_AdvanceActorTimedFrameSequence(actor);
            if (o[4] >= 2) {
                actor->state = 3;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateRisingMarkEffectActor(Actor *actor)
{
    u8 *o = actor->linked;
    s32 y;
    s32 v;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        v = g_FileTableEntry10;
        actor->renderMode = 1;
        actor->renderKind = 0x10;
        actor->spriteClut = 0;
        actor->unk47 = 0;
        actor->unk5A = 0;
        actor->partFrame = 0xF0;
        actor->speed = 0;
        AS_S32(actor->resource) = v;
        f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, 1);
        if (o[2] == 0x19) {
            if (o[3] != 0) {
                actor->timer = -0xAA;
                actor->timer2 = 4;
            } else {
                actor->timer = -0x82;
                actor->timer2 = 2;
            }
        } else {
            if (o[3] == 1) {
                actor->timer = -0xA0;
                actor->timer2 = 4;
            } else {
                actor->timer = -0x80;
                actor->timer2 = 2;
            }
        }
        break;
    case 1:
        y = U16_AT(o, 0x32) + AS_U16(actor->timer);
        actor->y = AS_U16(actor->speed) + y;
        actor->speed -= AS_U16(actor->timer2);
        actor->x = U16_AT(o, 0x2E);
        actor->z = U16_AT(o, 0x36);
        f_TestAndQueueActorForRender(actor);
        if (f_AdvanceActorTimedFrameSequence(actor) != 0) {
            actor->state = 3;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateCapperHeadEffectActor();
void f_UpdatePipeAreaBridgeActor();
u8 *f_SpawnCapperHeadEffect(Actor *actor) {
    Actor *p = f_AllocateActor((s32)actor, 0, 3, 0xF);

    if (p != NULL) {
        p->callback = f_UpdateCapperHeadEffectActor;
        p->subtype = 0;
    }
    actor->unk14 = p;
    return p;
}

u8 *f_SpawnRisingMarkEffect(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 3, 15);

    if (p != NULL) {
        p->callback = f_UpdateRisingMarkEffectActor;
        p->subtype = 0;
    }
    return p;
}

extern PartInit D_80135B30[];
s32 f_InitializeTwoPartRewardModel(PartsOwner *a) {
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return 0;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 2;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    *(s16 *)(a->pad + 0xB8) = 0x1500;
    *(s16 *)(a->pad + 0xBA) = 0x1500;
    *(s16 *)(a->pad + 0xBC) = 0x1500;
    f_SetPickupWhiteTintEnabled(a, 1);
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80135B30[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80135B30[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80135B30[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80135B30[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        *(s16 *)(a->parts[i] + 0x38) = 0x1000;
        *(s16 *)(a->parts[i] + 0x3A) = 0x1000;
        *(s16 *)(a->parts[i] + 0x3C) = 0x1000;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x16);
    }
    return 1;
}

extern s16 *D_80135B60[];
void f_InitializeTwoPartSceneryProp(Actor *actor) {

    s32 i;
    s32 k;
    s16 *r;
    u8 *q;

    actor->partFrame = 2;
    if (g_FreeModelPartCount < 2) {
        actor->state = 3;
        return;
    }
    k = 0x23;
    { s32 n = 2; actor->partCount = n; }
    actor->renderMode = 4;
    actor->renderKind = 0;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    if (actor->subtype == 1) {
        k = 0x1C;
    }
    r = D_80135B60[actor->subtype - 1];
    for (i = 0; i < actor->partFrame; i++) {
        q = f_AllocateActorModelPart();
        LP((u8 *)actor + i * 4) = q;
        S16_AT(q, 6) = *r++;
        S16_AT(LP((u8 *)actor + i * 4), 0) = *r++;
        S16_AT(LP((u8 *)actor + i * 4), 2) = *r++;
        S16_AT(LP((u8 *)actor + i * 4), 4) = *r++;
        S16_AT(LP((u8 *)actor + i * 4), 8) = 0;
        S16_AT(LP((u8 *)actor + i * 4), 0xA) = 0;
        S16_AT(LP((u8 *)actor + i * 4), 0xC) = 0;
        f_SetActorPartModel(LP((u8 *)actor + i * 4), 0xC, k + i);
    }
    (actor->parts[1])[0x3F] = 0xF0;
}

extern u8 D_800E806E;
/* Runs one Coal Mining Town entrance opening effect: waits for the scripted handoff, emits duplicate
 * debris/sound bursts, then moves and retires the opened entrance piece. */
s32 f_UpdateCoalMiningTownEntranceOpeningEffect(u8 *a) {
    u8 *p;

    switch (a[6]) {
    case 0:
        if (D_800E806E == 3) {
            a[6] = 1;
            S16_AT(a, 0x40) = 0xF;
        }
        S16_AT(*(u8 **)(a + 0xC0), 2) = -((g_FrameCounter & 2) * 6);
        S16_AT(*(u8 **)(a + 0xC0), 0) = ((rand() & 3) - 2) * 6;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            p = a + 0x2C;
            a[6]++;
            f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC4) + 0x40), p, 0x400, 4);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC4) + 0x40), p, 0x400, 4);
            f_PlaySoundEffect(0xC, 0, 0);
            *(s32 *)(*(u8 **)(a + 0xC4) + 0x40) = 0;
        }
        S16_AT(*(u8 **)(a + 0xC0), 2) = -((g_FrameCounter & 2) * 6);
        S16_AT(*(u8 **)(a + 0xC0), 0) = ((rand() & 3) - 2) * 6;
        break;
    case 2:
        a[6]++;
        S16_AT(a, 0x4A) = -0x2000;
        S16_AT(a, 0x50) = 0x200;
        break;
    case 3:
        if (a[1] == 0) {
            return 1;
        }
        S16_AT(a, 0x54) += 0x100;
        S16_AT(a, 0x56) += 0x40;
        S16_AT(a, 0x36) -= 0x10;
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_800BF9FD;
/* Watches the two Pull and Open entrance-unblocked bits, frames each entrance with the camera, runs its
 * opening effect, and records completion in bits 2 or 3. */
void f_UpdateCoalMiningTownEntranceOpeningSequence(Actor *actor) {
    s32 s;
    s32 v;
    s32 one;
    u8 *e;

    f_TestAndQueueActorForRender(actor);
    one = 1;
    s = actor->subState;
    switch (s) {
    case 0:
        if (actor->subtype == one) {
            v = D_800BF9FD & 1;
        } else {
            v = D_800BF9FD & 2;
        }
        if (v != 0) {
            actor->subState = one;
        }
        break;
    case 1:
        actor->subState = 2;
        f_SetCameraMode(one);
        e = g_CameraState_u8Array;
        S16_AT(e, 0x6C) = 0x578;
        S16_AT(e, 0x6E) = 0x100;
        S16_AT(e, 0x70) = 0x400;
        S16_AT(e, 0x3A) = S16_AT(actor, 0x2E);
        S16_AT(e, 0x3E) = S16_AT(actor, 0x32);
        S16_AT(e, 0x42) = S16_AT(actor, 0x36);
    case 2:
        if (f_UpdateCoalMiningTownEntranceOpeningEffect(actor) != 0) {
            actor->subState++;
        }
        break;
    case 3:
        actor->state = s;
        if (actor->subtype == one) {
            g_GameState.pad1[0x18C] |= 4;
        } else {
            g_GameState.pad1[0x18C] |= 8;
        }
        if (((D_800BF9FD >> 2) & 3) != 3) {
            f_EndScriptedInteractionAudio(one);
            f_RestorePreviousCameraMode();
        }
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

extern PartInit5 D_80135B6C[];
/* Initializes the five-part trolley model, selecting the alternate model set when the light-alloy and Quick
 * the Trolley events are both inactive. */
void f_InitializePipeAreaTrolleyActor(PartsOwner *a) {
    s32 i;
    s16 k;
    u8 *q;
    u8 *g;

    a->pad[8] = 5;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 5;
    a->pad[0xD] = 4;
    g = (u8 *)&g_GameState;
    a->pad[0xB] = 0;
    k = 0;
    if (g[0x98] == 0xFF && g[0x97] == 0xFF) {
        k = 0x11;
    }
    a->pad[0x46] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0x400;
    *(s16 *)(a->pad + 0x58) = 0;
    *(s16 *)(a->pad + 0x60) = *(s16 *)(a->pad + 0x36);
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80135B6C[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80135B6C[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80135B6C[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80135B6C[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, D_80135B6C[i].v[4] + k);
        a->parts[i][0x3F] = 0xE;
    }
}

#define GPART(a, i) (*(u8 **)((u8 *)(a) + (i) * 4 + 0xC0))
extern u8 g_EventTurboTrolley;
extern s16 g_Tomba_zInt;
/* f_StopTombaAtAreaEdge, inlined */
static inline s32 lift_ready(Actor *actor, s32 b) {
    Tomba *tomba = g_Tomba;

    if (tomba->z >= 0x4149) {
        tomba->z = 0x4149;
        if (b == 2) {
            if (g_ScriptedInteractionMode == 1) {
                return 1;
            }
            if (g_EventTurboTrolley == 0xFF) {
                g_ScriptedInteractionMode = b;
                return 1;
            }
        }
    }
    return 0;
}
/* Runs the upward trolley camera/motion sequence and starts Turbo Trolley presentation when Tomba reaches the
 * trigger height. */
void f_UpdateTurboTrolleyLiftSequence(u8 *a) {
    s16 h;
    s32 i, k;
    s32 s = a[5];
    u8 *c = g_CameraState_u8Array;
    Tomba *tomba;

    switch (s) {
    case 0:
        if (lift_ready(a, 2) != 0) {
            a[5]++;
        }
        break;
    case 1:
        g_ScriptedButtonsHeld = 0x80;
        tomba = g_Tomba;
        if (MEMBER_AT(s16, a, 0x36) <= tomba->z) {
            tomba->z = S16_AT(a, 0x36);
            g_ScriptedButtonsHeld = 0;
            a[5]++;
            S16_AT(c, 0x6E) = 0x60;
            S16_AT(c, 0x70) = 0x400;
            c[0x64] = s;
            S16_AT(c, 0x6C) = 0x6D6;
            f_SetCameraFocusPosition(a + 0x2C);
            S16_AT(a, 0x42) = s;
        }
        break;
    case 2:
        k = (u16)S16_AT(a, 0x60) - 0xC8;
        h = ((u16)S16_AT(a, 0x36) - k) * 8;
        S16_AT(a, 0x44) = h;
        if (S16_AT(a, 0x36) < 0x5208) {
            S32_AT(a, 0x34) += h << 8;
        }
        for (i = 1; i < a[8]; i++) {
            S16_AT(GPART(a, i), 0xC) -= S16_AT(a, 0x44) >> 3;
        }
        if (--S16_AT(a, 0x42) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
            if (h > 0x2000) {
                h = 0x2000;
            }
            S16_AT(a, 0x42) = (0x3000 - h) >> 8;
        }
        g_Tomba_zInt = S16_AT(a, 0x36);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    }
}

extern u8 g_Camera_u8Array[];
extern u8 g_CameraState_mode;
/* Runs the descending trolley cutscene, including model-part wheel motion, camera tracking, vibration, and
 * handoff to the later trolley state. */
void f_UpdateQuickTrolleyDescentSequence(u8 *a) {
    s16 h;
    s32 i, k;
    u8 *sc;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x36) = 0x4E20;
        S16_AT(a, 0x44) = 0x2000;
        a[5]++;
        g_CameraState_mode = 7;
        {
            u8 *s0 = g_Camera_u8Array;
            S16_AT(s0, 2) = 0x2E61;
            S16_AT(s0, 6) = -0x11D1;
            S16_AT(s0, 0xA) = 0x3EBF;
        }
        S16_AT(a, 0x42) = (0x3000 - S16_AT(a, 0x44)) >> 8;
        break;
    case 1:
        if (--S16_AT(a, 0x42) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
            S16_AT(a, 0x42) = (0x3000 - S16_AT(a, 0x44)) >> 8;
        }
        k = (u16)S16_AT(a, 0x60) - 0xC8;
        h = ((u16)S16_AT(a, 0x36) - k) * 8;
        if (h < 0x2000) {
            S16_AT(a, 0x44) = h;
        }
        S32_AT(a, 0x34) -= S16_AT(a, 0x44) << 8;
        for (i = 1; i < a[8]; i++) {
            S16_AT(GPART(a, i), 0xC) += S16_AT(a, 0x44) >> 3;
        }
        if (S16_AT(a, 0x36) < S16_AT(a, 0x60) + 0x12C) {
            sc = g_Camera_u8Array;
            if ((S16_AT(sc, 2) -= 8) < 0x2D71) {
                S16_AT(sc, 2) = 0x2D71;
            }
            if ((S16_AT(sc, 6) -= 8) < -0x12A9) {
                S16_AT(sc, 6) = -0x12A9;
            }
            if ((S16_AT(sc, 0xA) += 0x10) > 0x409F) {
                S16_AT(sc, 0xA) = 0x409F;
            }
        }
        if (S16_AT(a, 0x36) < S16_AT(a, 0x60)) {
            S16_AT(a, 0x36) = S16_AT(a, 0x60);
            S16_AT(a, 0x40) = 6;
            a[5]++;
        }
        break;
    case 2:
        {
            s32 r2 = rand() & 0xF;
            s32 k2 = (u16)S16_AT(a, 0x60) - 8;
            S16_AT(a, 0x36) = k2 + r2;
        }
        f_StartControllerVibration(0, 0, 0x81, 2);
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x28;
            a[5]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            g_CameraState_mode = 1;
            D_800BF9FB_u8 = 2;
            a[5] = 0;
        }
        break;
    }
    f_SetCameraFocusPosition(a + 0x2C);
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void f_UpdateTrolleyCrashCutscene(u8 *a) {
    s16 h;
    s32 i, k;
    u8 *sc;
    Tomba *tomba;

    switch (a[5]) {
    case 0:
        if (a[0x46] != 0) {
            break;
        }
        f_SetCameraMode(7);
        {
            u8 *s0 = g_Camera_u8Array;
            S16_AT(s0, 2) = 0x2E61;
            S16_AT(s0, 6) = -0x11D1;
            S16_AT(s0, 0xA) = 0x3EBF;
        }
        S16_AT(a, 0x36) = 0x4E20;
        S16_AT(a, 0x42) = 1;
        a[5]++;
    case 1:
        k = (u16)S16_AT(a, 0x60) - 0xC8;
        h = ((u16)S16_AT(a, 0x36) - k) * 8;
        S16_AT(a, 0x44) = h;
        S32_AT(a, 0x34) -= h << 8;
        if (--S16_AT(a, 0x42) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
            if (h > 0x2000) {
                h = 0x2000;
            }
            S16_AT(a, 0x42) = (0x3000 - h) >> 8;
        }
        for (i = 1; i < a[8]; i++) {
            S16_AT(GPART(a, i), 0xC) += S16_AT(a, 0x44) >> 3;
        }
        if (S16_AT(a, 0x36) < S16_AT(a, 0x60) + 0x12C) {
            sc = g_Camera_u8Array;
            if ((S16_AT(sc, 2) -= 8) < 0x2D71) {
                S16_AT(sc, 2) = 0x2D71;
            }
            if ((S16_AT(sc, 6) -= 8) < -0x12A9) {
                S16_AT(sc, 6) = -0x12A9;
            }
            if ((S16_AT(sc, 0xA) += 0x10) > 0x409F) {
                S16_AT(sc, 0xA) = 0x409F;
            }
        }
        if (S16_AT(a, 0x36) < S16_AT(a, 0x60)) {
            S16_AT(a, 0x36) = S16_AT(a, 0x60);
            S16_AT(a, 0x40) = 6;
            a[5]++;
        }
        g_Tomba_zInt = S16_AT(a, 0x36);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        {
            s32 r2 = rand() & 0xF;
            s32 k2 = (u16)S16_AT(a, 0x60) - 8;
            S16_AT(a, 0x36) = k2 + r2;
        }
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[5]++;
        }
        g_Tomba_zInt = S16_AT(a, 0x36);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            g_ScriptedButtonsHeld = 0x20;
            a[5]++;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 4:
        tomba = g_Tomba;
        if (tomba->z < 0x4011) {
            tomba->z = 0x4010;
            g_ScriptedButtonsHeld = 0;
            f_ResetTombaControlState(tomba);
            a[0x46] = 1;
            a[5] = 0;
        }
        break;
    case 5:
        break;
    }
}

/* Dispatches trolley presentation behavior from g_TrolleyCutsceneStuff and restores the normal trolley model
 * set after the sequence. */
void f_UpdatePipeAreaTrolleyCutscene(Actor *actor) {
    Tomba *tomba;

    switch (D_800BF9FB_u8) {
    case 1:
        f_UpdateQuickTrolleyDescentSequence(actor);
    case 0:
        tomba = g_Tomba;
        if (tomba->z >= 0x4149) {
            tomba->z = 0x4149;
        }
        break;
    case 2:
        f_UpdateTurboTrolleyLiftSequence(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        break;
    case 3:
    case 4:
        f_UpdateTrolleyCrashCutscene(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        break;
    case 5:
        f_SetActorPartModel(actor->parts[0], 0xC, 0x31);
        f_SetActorPartModel(actor->parts[1], 0xC, 0x32);
        f_SetActorPartModel(actor->parts[2], 0xC, 0x32);
        f_SetActorPartModel(actor->parts[3], 0xC, 0x33);
        f_SetActorPartModel(actor->parts[4], 0xC, 0x33);
        D_800BF9FB_u8 = 0;
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SV;
#define SPAD ((u8 *)0x1F800000)
extern u8 g_ScratchMatrix0_u8Array[];
extern u16 g_ScratchVectorA_u16Array[];
void f_DrawHeldPropLight(Actor *actor)
{
    SV q[4];
    u8 *s;
    u8 *c;
    s16 n;
    s16 i;
    s32 v;
    s32 w;
    s32 d;
    u16 x;
    u8 *sp = SPAD;

    if (g_TombaZone != 10) {
        return;
    }
    if (U16_AT(actor, 0x4) != 0x101) {
        return;
    }
    g_ScratchVectorA_u16Array[0] = U16_AT(actor->parts[0], 0x2C);
    g_ScratchVectorA_u16Array[1] = U16_AT(actor->parts[0], 0x30) - 0x20;
    g_ScratchVectorA_u16Array[2] = U16_AT(actor->parts[0], 0x34);
    ApplyMatrix(g_Camera_u8Array + 0x28, g_ScratchVectorA_u16Array, g_ScratchMatrix0_u8Array + 0x14);
    s = g_ScratchMatrix0_u8Array;
    c = g_Camera_u8Array;
    S32_AT(s, 0x14) += S32_AT(c, 0x3C);
    S32_AT(s, 0x18) += S32_AT(c, 0x40);
    S32_AT(s, 0x1C) += S32_AT(c, 0x44);
    SetRotMatrix(g_Camera_u8Array + 0x28);
    SetTransMatrix(g_ScratchMatrix0_u8Array);
    sp[7] = 0x2D;
    S16_AT(sp, 0x16) = 0xF;
    S16_AT(sp, 0xE) = 0x3E3F;
    S16_AT(sp, 0xC) = -0x3000;
    S16_AT(sp, 0x14) = -0x2FE8;
    S16_AT(sp, 0x1C) = -0x2800;
    S16_AT(sp, 0x24) = -0x27E8;
    if (actor->step == 0 && (x = g_TombaX_u16, (s16)g_TombaX_u16 >= 0x46E7)) {
        v = AS_U16(actor->x) - x;
    } else {
        v = AS_U16(actor->x) - 0x46E6;
    }
    {
    s32 vs = (s16)v;
    d = 0x18;
    n = vs / d;
    }
    do {
        i = 0;
    } while (0);
    w = 0x18;
    q[0].y = -0xC;
    q[1].y = -0xC;
    q[0].x = 0;
    q[1].x = w;
    q[2].x = 0;
    q[3].x = w;
    q[2].y = 0xC;
    q[3].y = 0xC;
    q[0].z = 0;
    q[1].z = 0;
    q[2].z = 0;
    q[3].z = 0;
    for (; i < n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(sp, q, 0);
        q[0].x -= w;
        q[1].x -= w;
        q[2].x -= w;
        q[3].x -= w;
    }
}

typedef struct { s32 x, y, z; } P3;
typedef struct { u8 pad[0x2C]; P3 pos; } Part;
typedef struct { u8 pad[0xD0]; Part *pD0; u8 pad2[8]; Part *pDC; } Tomba5088;
extern u8 D_800BF9FA;
extern Tomba5088 g_Tomba_Tomba5088;
void f_UpdateHeldPropThrow(Actor *actor)
{
    s32 pad[4];
    Tomba5088 *t;
    u8 *g;
    u8 *p;

    switch (actor->subState) {
    case 0:
        actor->active = 1;
        if (D_800BF9FA == 0x16) {
            t = &g_Tomba_Tomba5088;
            actor->x = (t->pD0->pos.x + t->pDC->pos.x) / 2;
            actor->y = (t->pD0->pos.y + t->pDC->pos.y) / 2;
            actor->z = (t->pD0->pos.z + t->pDC->pos.z) / 2;
        } else {
            POS_X(actor) = 0x4BF60000;
            POS_Y(actor) = 0xE53E0000;
            POS_Z(actor) = 0x23400000;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->step) {
        case 0:
            if (D_800BF9FA != 0x17) {
                actor->step = 1;
            }
            break;
        case 1:
            g = (u8 *)&g_GameState;
            if (g[0x18A] == 0x1A) {
                p = POS(actor);
                f_SpawnEffectTemplateInstances(S32_AT(AS_S32(actor->parts[0]), 0x40), p, 0x800, 8);
                f_SpawnEffectTemplateInstances(S32_AT(AS_S32(actor->parts[0]), 0x40), p, 0x400, 8);
                f_SpawnTransientEffectAtFixedPosition(0x205, p, -0xA);
                g[0x18A] = 0x1B;
                actor->state = 3;
            }
            break;
        }
        if (actor->state != 3) {
            f_DrawHeldPropLight(actor);
        }
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

typedef struct { u16 a, b, c, d; s16 e; } Row5278;
#define PART(a, i) (*(u8 **)((u8 *)(a) + 0xC0 + (i) * 4))
extern Row5278 D_80135BD4[];
void f_InitializeScenePropParts(Actor *actor)
{
    s32 i;
    u16 x;

    actor->partFrame = 2;
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
    } else {
        actor->partCount = 2;
        actor->renderMode = 0;
        actor->renderKind = 0;
        for (i = 0; i < actor->partFrame; i++) {
            PART((u8 *)actor, i) = f_AllocateActorModelPart();
            S16_AT(PART((u8 *)actor, i), 6) = D_80135BD4[i].a;
            S16_AT(PART((u8 *)actor, i), 0) = D_80135BD4[i].b;
            S16_AT(PART((u8 *)actor, i), 2) = D_80135BD4[i].c;
            S16_AT(PART((u8 *)actor, i), 4) = D_80135BD4[i].d;
            S16_AT(PART((u8 *)actor, i), 8) = 0;
            S16_AT(PART((u8 *)actor, i), 0xA) = 0;
            S16_AT(PART((u8 *)actor, i), 0xC) = 0;
            S16_AT(PART((u8 *)actor, i), 0x38) = 0x1000;
            S16_AT(PART((u8 *)actor, i), 0x3C) = 0x1000;
            f_SetActorPartModel(PART((u8 *)actor, i), 0xC, D_80135BD4[i].e);
        }
        S16_AT(actor->parts[0], 0x3A) = 0x800;
        S16_AT(actor->parts[1], 0x3A) = 0x1000;
        x = U16_AT(actor->parts[1], 2);
        actor->x = 0x3664;
        actor->y = -0x7D0;
        actor->z = 0x25C0;
        actor->flags = 1;
        actor->radius = 0x58;
        actor->scaleX = 0x1000;
        actor->scaleY = 0x1000;
        actor->scaleZ = 0x1000;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->width = 0xB0;
        actor->onGround = 0;
        actor->unk60 = x;
    }
}

void f_LaunchTombaOutOfAreaByProp(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[5]) {
    case 0:
        if (a[0xBF] == 0) {
            break;
        }
        if (a[0x29] != 0) {
            a[5] = 1;
            S16_AT(a, 0x40) = 4;
            g_ScriptedInteractionMode = 2;
        } else {
            a[0xBF] = 0;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x4A) = 0x400;
            S16_AT(a, 0x50) = -0x80;
            S16_AT(a, 0x52) = 0;
            a[5]++;
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            tomba->velY = -0x3000;
            f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
            S16_AT(a, 0x40) = 10;
            f_PlaySoundEffect(0x25, 0, 0);
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            u8 *s;
            a[5]++;
            s = g_SceneState_u8Array;
            s[0x31] = 3;
            s[7] = 2;
            S16_AT(s, 0x32) = 0x10E;
        }
    case 3:
        POS_Y(tomba) += tomba->velY << 8;
        tomba->velY += 0x100;
        if (S16_AT(a, 0x4A) != 0) {
            S16_AT(a, 0x4A) += U16_AT(a, 0x50);
            S16_AT(PTR_AT(a, 0xC0), 0x3A) += S16_AT(a, 0x4A);
        } else {
            S16_AT(a, 0x52) += 0x200;
            S16_AT(a, 0x58) = rsin(S16_AT(a, 0x52)) >> 4;
        }
        break;
    }
    S16_AT(PTR_AT(a, 0xC4), 2) = (S16_AT(a, 0x60) * U16_AT(PTR_AT(a, 0xC0), 0x3A)) / 4096;
    S16_AT(a, 0x84) = S16_AT(a, 0x86) = (U16_AT(PTR_AT(a, 0xC0), 0x3A) * 157) / 4096 + 0x44;
    f_UpdateActorScaledModelTransforms(a);
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    a[0x29] = 0;
}

extern s32 rcos();
extern int rcos(int a);
extern int rsin(int a);
extern void (*D_8009D1D4[])(void);
extern void (*D_8009D22C[])(void);
extern void (*D_8009D314[])(u8 *);
extern void (*D_8009D52C[])(u8 *);
extern void (*D_800A4AF8[])(void);
extern void (*D_800A4B50[])(void);
extern void (*D_800A4AA0[])(u8 *);
extern s32 (*g_ScriptCommandCallbacks[])(u8 *);
extern int rand(void);
extern u8 *(*D_800A2444[])(void);
extern void SetDrawMode(void *, s32, s32, s32, s32);
extern s16 D_80135BB8[];
extern s16 g_ScratchVectorA_s16Array[];
/* f_InitializePropInTombaHands, inlined */
static inline void inl_80115DE0(Actor *actor) {
    PairOwner *g;

    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x18) != 0) {
        return;
    }
    g = &g_Tomba_PairOwner;
    actor->x = (g->p0[0x2C / 4] + g->p1[0x2C / 4]) / 2;
    actor->y = (g->p0[0x30 / 4] + g->p1[0x30 / 4]) / 2;
    actor->z = (g->p0[0x34 / 4] + g->p1[0x34 / 4]) / 2;
    actor->y -= 0x20;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    actor->radius = 0x40;
    actor->width = 0x80;
    actor->heightOffset = 0x64;
    actor->height = 0x64;
}
/* f_InitializeMinePropSprite, inlined */
static inline void inl_801160F8(Actor *actor) {
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, rand() % 3 + 0x10);
    actor->renderKind = 0x10;
    actor->x = 0x4C2C;
    actor->y = -0x7EC;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->z = 0x1D60;
}
/* f_ShowPropInSectionRange, inlined */
static inline void inl_80115F08(Actor *actor)
{
    s32 k = D_80135BB8[actor->unk60];
    s32 x = g_TombaZone;

    if (x >= D_80135BA0[k].lo && x <= D_80135BA0[k].hi) {
        actor->active = 1;
    }
}
/* f_UpdateRisingPropSprite, inlined */
static inline void inl_80116194(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
        } else if (a[0x5E] == 1) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
        } else if (a[0x5E] == 2) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
        } else {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x100;
        }
        S16_AT(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[4] = 3;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        break;
    }
    a[1] = 1;
    f_AdvanceActorTimedFrameSequence(a);
}
/* f_HoldPropInHandsUntilReward, inlined */
static inline void inl_80115FEC(Actor *actor) {
    u8 *p = actor->linked;
    s16 *v;
    GameState *g;

    g_ScratchVectorA_s16Array[0] = 0;
    v = g_ScratchVectorA_s16Array;
    v[1] = 0x62;
    v[2] = -0x20;
    f_PositionActorFromModelParts(actor, 2, VOIDP_AT(p, 0xDC), VOIDP_AT(p, 0xD0), v);
    g = &g_GameState;
    if (g->pad1[0x1CD] == 1) {
        actor->state = 3;
        f_AddItemWithoutMessage(0x1C, 1);
        f_AddEvilPigRobePower(g->pad1[0xE]);
        f_QueueResourceMessage(0x70, 0x41);
        f_SpawnEffect1FAtTomba(actor);
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}
/* Lifecycle dispatcher for multiple A01 scene props and attached effects, including trolley presentation,
 * Kainen-door reward presentation, and tower-area scenery. */
void f_UpdatePipeAreaScenePropActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        switch (actor->subtype) {
        case 0:
            f_InitializeTwoPartRewardModel(actor);
            break;
        case 1:
        case 2:
            f_InitializeTwoPartSceneryProp(actor);
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x1F) == 0) {
                actor->rotX = 0;
                actor->rotY = 0;
                actor->rotZ = 0;
            }
            break;
        case 4:
            f_InitializePipeAreaTrolleyActor(actor);
            break;
        case 5:
            inl_80115DE0(actor);
            break;
        case 6:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x44) == 0) {
                actor->unk60 = actor->variant;
                actor->variant = 0x10;
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 7:
            f_InitializeScenePropParts(actor);
            break;
        case 8:
            f_InitializeSinglePartActorModel(actor, 0xC, 0x4A);
            actor->rotX = 0;
            actor->rotY = 0;
            actor->rotZ = 0;
            break;
        case 9:
            inl_801160F8(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorScaledModelTransforms(actor);
                f_UpdatePickupBlinkRenderFlag(actor, 1);
            }
            break;
        case 1:
        case 2:
            f_UpdateCoalMiningTownEntranceOpeningSequence(actor);
            break;
        case 3:
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->active = 1;
            break;
        case 4:
            f_UpdatePipeAreaTrolleyCutscene(actor);
            break;
        case 5:
            f_UpdateHeldPropThrow(actor);
            break;
        case 6:
            inl_80115F08(actor);
            if (actor->active != 0) {
                f_DrawPropGlow(actor);
            }
            break;
        case 7:
            f_LaunchTombaOutOfAreaByProp(actor);
            break;
        case 8:
            inl_80115FEC(actor);
            break;
        case 9:
            inl_80116194(actor);
            break;
        }
        break;
    case 2:
        break;
    default:
        f_DestroyActor(actor);
        break;
    }
}

void f_RenderBlinkingScaledModel(Actor *actor) {
    if (f_TestAndQueueActorForRender() != 0) {
        f_UpdateActorScaledModelTransforms(actor);
        f_UpdatePickupBlinkRenderFlag(actor, 1);
    }
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x1F) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}

void f_ShowUnscaledModel(void *arg0) {
    f_UpdateActorUnscaledModelTransforms();
    S8_AT(arg0, 1) = 1;
}

s32 f_StopTombaAtAreaEdge(u8 *a, s32 b) {
    Tomba *tomba = g_Tomba;

    if (tomba->z >= 0x4149) {
        tomba->z = 0x4149;
        if (b == 2) {
            if (g_ScriptedInteractionMode == 1) {
                return 1;
            }
            if (g_EventTurboTrolley == 0xFF) {
                g_ScriptedInteractionMode = b;
                return 1;
            }
        }
    }
    return 0;
}

extern s8 D_800BF9FB;
void f_SetTrolleyCutsceneModels(void *arg0) {
    f_SetActorPartModel(S32_AT(arg0, 0xC0), 0xC, 0x31);
    f_SetActorPartModel(S32_AT(arg0, 0xC4), 0xC, 0x32);
    f_SetActorPartModel(S32_AT(arg0, 0xC8), 0xC, 0x32);
    f_SetActorPartModel(S32_AT(arg0, 0xCC), 0xC, 0x33);
    f_SetActorPartModel(S32_AT(arg0, 0xD0), 0xC, 0x33);
    D_800BF9FB = 0;
}

void f_UpdateGranLateSequenceDestructionActor();
void f_UpdatePipeAreaQuestSceneryActor();
void f_UpdatePipeAreaGranActor();
void f_UpdatePoolWaterStreamActor();
void f_UpdateCharlesActor();
u8 *f_SpawnPipeAreaScenePropActorType5(Actor *actor) {
    u8 *p = f_AllocateActorRecordByType(1, 3, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 16;
    p[0x3] = 5;
    VOIDP_AT(p, 0x1C) = f_UpdatePipeAreaScenePropActor;
    S32_AT(p, 0x10) = actor;
    return p;
}

void f_InitializePropInTombaHands(Actor *actor) {
    PairOwner *g;

    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x18) != 0) {
        return;
    }
    g = &g_Tomba_PairOwner;
    actor->x = (g->p0[0x2C / 4] + g->p1[0x2C / 4]) / 2;
    actor->y = (g->p0[0x30 / 4] + g->p1[0x30 / 4]) / 2;
    actor->z = (g->p0[0x34 / 4] + g->p1[0x34 / 4]) / 2;
    actor->y -= 0x20;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    actor->radius = 0x40;
    actor->width = 0x80;
    actor->heightOffset = 0x64;
    actor->height = 0x64;
}

void f_InitializeScenePropModel44(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x44) == 0) {
        actor->unk60 = actor->variant;
        actor->variant = 0x10;
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_ShowPropInSectionRange(u8 *a)
{
    s32 k = D_80135BB8[*(s16 *)(a + 0x60)];
    s32 x = g_TombaZone;

    if (x >= D_80135BA0[k].lo && x <= D_80135BA0[k].hi) {
        a[1] = 1;
    }
}

u8 *f_SpawnPipeAreaScenePropActorType7(Actor *a0) {
    Actor *p = f_AllocateActor(a0, 2, 4, 0x12);

    if (p != NULL) {
        p->callback = f_UpdatePipeAreaScenePropActor;
        p->subtype = 7;
    }
    return p;
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor2(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x4A);
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
}

void f_HoldPropInHandsUntilReward(Actor *actor) {
    u8 *p = actor->linked;
    s16 *v;
    GameState *g;

    g_ScratchVectorA_s16Array[0] = 0;
    v = g_ScratchVectorA_s16Array;
    v[1] = 0x62;
    v[2] = -0x20;
    f_PositionActorFromModelParts(actor, 2, VOIDP_AT(p, 0xDC), VOIDP_AT(p, 0xD0), v);
    g = &g_GameState;
    if (g->pad1[0x1CD] == 1) {
        actor->state = 3;
        f_AddItemWithoutMessage(0x1C, 1);
        f_AddEvilPigRobePower(g->pad1[0xE]);
        f_QueueResourceMessage(0x70, 0x41);
        f_SpawnEffect1FAtTomba(actor);
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}

u8 *f_SpawnPipeAreaScenePropActorType9(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(actor, 0, 3, 16);

    if (p != NULL) {
        p->callback = f_UpdatePipeAreaScenePropActor;
        p->subtype = 9;
        p->behaviour = b;
    }
    return p;
}

void f_InitializeMinePropSprite(Actor *actor) {
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139294_u8Array, rand() % 3 + 0x10);
    actor->renderKind = 0x10;
    actor->x = 0x4C2C;
    actor->y = -0x7EC;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->z = 0x1D60;
}

extern s16 D_80135BA0_s16Array[];
void f_UpdateRisingPropSprite(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
        } else if (a[0x5E] == 1) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
        } else if (a[0x5E] == 2) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
        } else {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x100;
        }
        S16_AT(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[4] = 3;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        break;
    }
    a[1] = 1;
    f_AdvanceActorTimedFrameSequence(a);
}

extern u8 g_Tomba_zone;
s32 f_IsTombaOutsideMinePigZone(Actor *actor)
{
    u32 v;

    switch (actor->subtype) {
    case 0:
        v = g_Tomba_zone;
        if (v < 5) {
            return 1;
        }
        if (v < 0xB) {
            break;
        }
        return 1;
    case 1:
        v = g_Tomba_zone;
        if (v < 0xB) {
            return 1;
        }
        if (v < 0x10) {
            break;
        }
        return 1;
    case 2:
        v = g_Tomba_zone;
        if (v < 0xD) {
            return 1;
        }
        if (v >= 0x19) {
            return 1;
        }
        if (v == 0x10) {
            return 1;
        }
        if (g_TombaY_s16 < -0x10FD) {
            break;
        }
        return 1;
    case 3:
        v = g_Tomba_zone;
        if (v >= 8) {
            if (v < 0xB) {
                break;
            }
            return 1;
        }
        return 1;
    case 4:
        v = g_Tomba_zone;
        if (v < 0xB) {
            return 1;
        }
        if (v < 0xE) {
            break;
        }
        return 1;
    }
    return 0;
}

#define SF(p, o) (((struct { u8 pad[o]; s16 v; } *)(p))->v)
extern s8 *g_FileTable[];
extern u8 D_8013597C[];
extern u8 D_80139B24[];
extern u16 g_GroundYaw;
extern s16 g_TombaX;
extern s16 g_TombaZ;
void f_UpdateMinePigMouthSprayActor();
/* f_UpdateMinePigPassedTombaFlag, inlined */
static inline s32 inl_80119BCC(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s32 h = U16_AT(q, 4);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (r) {
        U16_AT(q, 6) |= 1;
    } else {
        U16_AT(q, 6) &= 0xFFFE;
    }
    return r;
}
void f_InitializeKomaPigMineActor(Actor *actor) {
    s8 **t = g_FileTable;
    u8 *q = (u8 *)&actor->unk60;
    Actor *e;
    u16 h;

    if (f_InitializeMultiPartActorModel(actor, 0x12, t[0x6C / 4], D_8013597C) != 0) {
        return;
    }
    *(s8 **)((u8 *)&actor->resource) = t[0x70 / 4];
    f_StartActorSkeletalAnimation(actor, D_80139B24, 0);
    actor->unk4E = 0;
    actor->unk50 = 0;
    switch (actor->subtype) {
    case 0:
        actor->x = 0x3A60;
        actor->y = -0x1B58;
        actor->z = 0x2303;
        break;
    case 1:
        actor->x = 0x304B;
        actor->y = -0x166C;
        actor->z = 0x2460;
        break;
    case 2:
        actor->x = 0x3040;
        actor->y = -0x1A38;
        actor->z = 0x2DA3;
        break;
    case 3:
        actor->x = 0x45BF;
        actor->z = 0x2340;
        actor->y = -0x18FA;
        actor->unk4E = actor->x;
        actor->unk52 = actor->z;
        break;
    case 4:
        actor->x = 0x3040;
        actor->z = 0x1788;
        actor->y = -0x129E;
        actor->unk4E = actor->x;
        actor->unk52 = actor->z;
        break;
    }
    S16_AT(q, 0x14) = actor->x;
    S16_AT(q, 0x16) = actor->z;
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyTerrainProfileOrientationToActor(actor);
    h = g_GroundYaw;
    q[8] = 0;
    SF(q, 6) = 0;
    SF(q, 0x12) = 0;
    SF(q, 4) = h;
    if (inl_80119BCC(actor)) {
        actor->rotY = S16_AT(q, 4) + 0x800;
    } else {
        actor->rotY = S16_AT(q, 4);
    }
    actor->rotX = 0;
    actor->rotZ = 0;
    __asm__ volatile("");
    actor->tintCode &= 0xBF;
    do { /* a barrier in its own loop block: the plain one leaves the a[3] load late */
        __asm__ volatile("");
    } while (0);
    q[0xA] = actor->subtype;
    actor->flags = 1;
    actor->scaleZ = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleX = 0x1000;
    actor->radius = 0x38;
    actor->width = 0x70;
    actor->heightOffset = 0x8C;
    actor->height = 0xF0;
    actor->unk60 = 0;
    actor->unk62 = 0;
    e = f_AllocateActor(actor, 3, 2, 0x22);
    AS_PTR(actor->linked) = e;
    if (e != NULL) {
        e->callback = f_UpdateMinePigMouthSprayActor;
        e->subtype = 0;
        AS_PTR(e->linked) = actor;
    }
}

s32 f_MoveKomaPigAlongPitch(Actor *actor)
{
    u8 *e = (u8 *)&actor->unk60;
    s32 c;
    s32 s;
    s32 t;

    c = (actor->unk4E * rcos(actor->rotZ)) >> 12;
    s = actor->unk4E * rsin(actor->rotZ);
    if (U16_AT(e, 6) & 1) {
        t = rcos(S16_AT(e, 4));
        POS_X(actor) -= t * c;
        t = rsin(S16_AT(e, 4));
        POS_Y(actor) += s;
        POS_Z(actor) += t * c;
    } else {
        t = rcos(S16_AT(e, 4));
        POS_X(actor) += t * c;
        t = rsin(S16_AT(e, 4));
        POS_Y(actor) += s;
        POS_Z(actor) -= t * c;
    }
    return 0;
}

extern u8 *g_FileTableEntry27;
extern s16 g_Tomba_appearanceFlags;
extern u8 D_80135BF8[];
extern u8 D_80135C08[];
extern u8 D_80135C18[];
extern u8 D_80135C28[];
/* f_SetMinePigAnimation, inlined */
static inline void inl_801199DC(Actor *actor, s32 k, s32 f) {
    u8 *b;
    s32 *t;
    s32 s;

    if (actor->animation != k) {
        actor->animation = k;
        b = g_FileTableEntry27;
        t = (s32 *)(b + 4);
        switch (k) {
        case 5:
            s = 0x13;
            break;
        case 0xD:
        case 0xF:
        case 0x11:
            s = 0x12;
            break;
        default:
            s = 1;
            break;
        }
        PTR_AT(actor->parts[1], 0x40) = b + t[s];
        if (!(f & 0xFF)) {
            f_StartActorSkeletalAnimation(actor, D_80139B24, k);
        } else {
            f_StartActorSkeletalAnimationBlend(actor, D_80139B24, k, (u8)f);
        }
    }
}
static inline s32 a01_target_y(Actor *actor) {
    u8 *p = POS(actor);
    s32 v, y;

    switch (actor->subtype) {
    case 0:
        v = S16_AT(p, 2);
        if (v < 0x3A14) {
            y = -0x1BCC;
        } else if (v < 0x3C69) {
            y = (v - 0x3A14) * 0x300 / 597 - 0x1BCC;
        } else {
            y = -0x18CC;
        }
        break;
    case 1:
        y = -0x156F;
        break;
    case 2:
        y = -0x1BD3;
        break;
    case 3:
        y = -0x1401;
        break;
    case 4:
        y = -0x1498;
        break;
    default:
        y = S16_AT(p, 6);
        break;
    }
    return y;
}
s32 f_LevelMinePigFlight(Actor *actor, s32 k, s32 n) {
    s32 r = 0;
    u8 *q = (u8 *)&actor->unk60;
    s32 y;

    switch (actor->subStep) {
    case 0:
        inl_801199DC(actor, k, 4);
        actor->timer2 = n;
        actor->subStep++;
    case 1:
        actor->rotZ += rsin(-actor->rotZ) >> 5;
        actor->unk4E += -actor->unk4E >> 2;
        y = a01_target_y(actor);
        y += rcos(S16_AT(q, 0x10)) >> 5;
        S16_AT(q, 0x10) += rand() >> 9;
        actor->y += (y - actor->y) >> 4;
        if (actor->timer2-- <= 0) {
            r = 1;
        }
        break;
    }
    return r;
}

extern u8 g_Tomba_facing;
s16 f_HoverMinePigWithAnimation();
s32 f_SpawnPigBallPickup(Actor *a);
static inline void SetAnim(Actor *actor, s32 k)
{
    if (actor->animation != k) {
        actor->animation = k;
        S32_AT(AS_S32(actor->parts[1]), 0x40) = (s32)(g_FileTableEntry27 + S32_AT(g_FileTableEntry27, 0x4C));
        f_StartActorSkeletalAnimation(actor, D_80139B24, k);
    }
}
/* What happens to a creature after Tomba touches it (subState): 4 hit and tinted blue for 60 frames, 5 hit
 * and tinted red, 0 / 6 hit, 1 grabbed (it carries Tomba through the air), 11 becomes an ice candy, 10
 * becomes a ball, 2 / 7 / 8 thrown away for good. */
void f_UpdateKomaPigMineState2(Actor *actor)
{
    u16 *m = (u16 *)((u8 *)&actor->unk60);
    s32 r;
    s32 t;
    s16 x;

    switch (actor->subState) {
    case 4: /* tinted blue */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x400) {
            actor->timer2 = 0x3C;
            f_SetActorRenderTint(actor, 0x20, 0x30, 0xFF);
        }
    case 5: /* tinted red */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x500) {
            f_SetActorRenderTint(actor, 0xFF, 0x30, 0x30);
        }
    case 0:
    case 6:
        /* Hit: it spins and recovers. */
        switch (actor->step) {
        case 0:
            f_ResolveActorAreaPlanePosition(actor);
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (!(m[3] & 1)) {
                x = g_GroundYaw;
            } else {
                x = (g_GroundYaw + 0x800) & 0xFFF;
            }
            actor->unk50 = x;
            m[2] = x;
            /* which side the blow came from */
            if ((u32)(((((actor->hitAngle << 4) - 0x800) & 0xFFF) - m[2] + 0x400) & 0xFFF) >= 0x801) {
                m[3] &= 0xFFFE;
            } else {
                m[3] |= 1;
            }
            f_PlaySoundEffect(0x8F, 0, 0);
            actor->subStep = 0;
            actor->step++;
        case 1: /* stars round its head */
            f_SpawnLinkedActorSpriteRingEffect(actor, AS_S32(actor->parts[1]), -0x64, 0);
            do { actor->tintCode |= 0x40; } while (0);
            actor->step++;
            actor->subStep = 0;
            t = (rand() - 0x8000) >> 2;
            actor->unk52 = t;
            if ((s16)t < 0) {
                actor->unk52 = t - 0x1000;
            } else {
                actor->unk52 = t + 0x1000;
            }
        case 2:
            /* the blue tint ends */
            if (actor->subState == 4) {
                if (actor->timer2-- <= 0) {
                    actor->subState = 0;
                    actor->renderMode &= 0xFD;
                }
            }
            f_ProbeActorTerrainAlongFacing(actor, 0, 0x5A);
            actor->rotX += -actor->rotX >> 4;
            actor->rotY = (actor->unk50 + actor->unk52) & 0xFFF;
            actor->unk52 -= actor->unk52 >> 3;
            actor->rotZ += -actor->rotZ >> 4;
            if (actor->subState != 4) {
                if (actor->subtype < 3) {
                    r = f_LevelMinePigFlight(actor, 0xD, 0x78);
                } else {
                    r = ((s32 (*)())f_HoverMinePigWithAnimation)(actor, 0xD, 0x78);
                }
                /* over: back to its normal states */
                if ((s16)r != 0) {
                    actor->flags = 1;
                    actor->renderMode &= 0xFD;
                    do { actor->tintCode &= 0xBF; } while (0);
                    actor->state = 1;
                    actor->subState = 0;
                    actor->hitAngle = 0;
                }
            }
            f_ResolveActorAreaPlanePosition(actor);
            break;
        }
        break;
    case 1:
        /* Grabbed: it flies with Tomba hanging from it. */
        switch (actor->step) {
        case 0:
            S32_AT(actor, 0x54) = 0;
            actor->rotZ = 0;
            f_AddEvilPigRobePower(8);
            SetAnim(actor, 0xF);
            actor->heightOffset = 0x14;
            actor->height = 0x64;
            do { actor->tintCode &= 0xBF; } while (0);
            f_PlaySoundEffect(0x90, 0, 0);
            actor->unk4E = 0x100;
            actor->unk50 = 0;
            actor->flags = 6;
            actor->renderMode &= 0xFD;
            m[8] = 0;
            actor->step = 1;
        case 1:
            f_MoveKomaPigAlongPitch(actor);
            /* It does not leave its part of the area. */
            if (actor->subtype < 3) {
                if (actor->zone == 0xB && actor->z < 0x19C8) {
                    actor->z = 0x19C8;
                }
            }
            if (actor->zone == 0xB) {
                if (actor->z < 0x1450) {
                    actor->z = 0x1450;
                }
            } else if (actor->zone == 0x18) {
                if (actor->x < 0x237A) {
                    actor->x = 0x237A;
                }
            }
            POS_Y(actor) += actor->unk50 << 8;
            POS_Y(actor) += rsin((s16)m[8]) << 7;
            f_ResolveActorAreaPlanePosition(actor);
            f_ApplyAreaPlaneDirectionToActor(actor);
            m[2] = g_GroundYaw;
            f_ResolveActorFacingTerrainContact(actor, actor->radius, 0);
            f_SnapActorToTerrainAlongFacing(actor, 0, -0x5A);
            f_ProbeActorTerrainAlongFacing(actor, 0, 0x5A);
            /* It turns where Tomba looks. */
            if (g_Tomba_facing == 0) {
                m[3] &= 0xFFFE;
                actor->rotY = m[2];
            } else {
                m[3] |= 1;
                actor->rotY = (m[2] - 0x800) & 0xFFF;
            }
            actor->unk4E -= (actor->unk4E - 0x40) >> 4;
            actor->unk50 -= actor->unk50 >> 4;
            if (__builtin_abs(actor->unk50) < 0x20) {
                actor->unk50 = 0;
            }
            m[8] += 0x40;
            g_Tomba_zone = actor->zone;
            break;
        case 2:
            actor->step = 3;
            break;
        }
        break;
    case 11: /* It becomes an ice candy. */
        if (f_SpawnIceCandyPickup(actor, AS_S32(actor->parts[0]), 0) != 0) {
            actor->state = 3;
            return;
        }
        actor->subState = 2;
        goto c2;
    case 10: /* It becomes a ball. */
        if ((s16)f_SpawnPigBallPickup(actor) != 0) {
            actor->state = 3;
            return;
        }
        actor->subState = 2;
    case 8:
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x800) {
            f_SetActorRenderTint(actor, 0xFF, 0x30, 0x30);
        }
    case 7:
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x700) {
            f_SetActorRenderTint(actor, 0x20, 0x30, 0xFF);
        }
    case 2:
    c2:
        /* Thrown away: it falls until it touches something. */
        switch (actor->step) {
        case 0:
            SetAnim(actor, 0x11);
            if (f_TestWrappedAngleSide(actor->hitAngle << 4, (s16)m[2], 0) != 0) {
                m[3] &= 0xFFFE;
            } else {
                m[3] |= 1;
            }
            actor->unk4E = -0x200;
            actor->unk50 = -0x28;
            actor->onGround = 0;
            actor->step = 1;
            do { actor->tintCode &= 0xBF; } while (0);
            f_PlaySoundEffect(0x8F, 0, 0);
            break;
        case 1:
            f_MoveKomaPigAlongPitch(actor);
            actor->y += actor->unk50;
            actor->rotZ += 0xCC;
            if (actor->onGround != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x32, 0x64) != 0) {
                f_SpawnActorImpactEffectPair(POS(actor));
                actor->state = 3;
                return;
            }
            actor->unk50 += 4;
            if (actor->unk50 > 0x3C) {
                actor->unk50 = 0x3C;
            }
            break;
        default:
            actor->state = 3;
            return;
        }
        break;
    }
    if (f_TestAndQueueActorForRenderMode2(actor) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
    actor->onGround = 0;
}

/* f_GetKomaPigPathEndSide, inlined */
static inline s32 Side(s32 k, u8 *b)
{
    s32 v;
    s32 w;

    switch (k) {
    case 0:
        v = S16_AT(b, 2);
        if (v < 0x377B) {
            return 1;
        }
        if (v >= 0x3D7C) {
            return -1;
        }
        break;
    case 1:
        v = S16_AT(b, 0xA);
        if (v < 0x1C04) {
            return -1;
        }
        if (v >= 0x2CED) {
            return 1;
        }
        break;
    case 2:
        w = S16_AT(b, 0xA);
        if (w < 0x2AF8) {
            return -1;
        }
        if (w >= 0x36B1) {
            return 1;
        }
        break;
    }
    return 0;
}
s32 f_GetMinePigTurnAtPathEnd(Actor *actor)
{
    u8 *e = (u8 *)&actor->unk60;
    s16 res = Side(actor->subtype, POS(actor));

    if (res != 0) {
        if (res > 0) {
            res = 0;
            if (U16_AT(e, 6) & 1) {
                res = 3;
            }
        } else {
            res = ((U16_AT(e, 6) & 1) == 0) << 1;
        }
    }
    return res;
}

s32 f_GetMinePigTurnAtPathEnd();
static inline void a01_turn(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s32 v;
    if (!(U16_AT(q, 6) & 1)) { actor->rotY += rsin(S16_AT(q, 4) - actor->rotY) >> 5; } else { v = actor->rotY - 0x800; actor->rotY += rsin(S16_AT(q, 4) - v) >> 5; }
}
s32 f_UpdateMinePigFlyPath(u8 *a) {
    s16 r = 0;
    u8 *q = a + 0x60;
    u8 *t;
    s32 y, old, d;

    switch (a[7]) {
    case 0:
        S16_AT(a, 0x54) = 0;
        inl_801199DC(a, 2, 6);
        a[7]++;
    case 1:
        S16_AT(a, 0x4E) += (0x70 - S16_AT(a, 0x4E)) / 16;
        y = a01_target_y(a);
        y += rcos(S16_AT(q, 0x10)) >> 5;
        old = S16_AT(a, 0x32);
        S16_AT(q, 0x10) += rand() >> 9;
        S16_AT(a, 0x32) += (y - S16_AT(a, 0x32)) / 32;
        S16_AT(a, 0x58) = (S16_AT(a, 0x32) - old) * 16;
        a01_turn(a);
        r = ((s16 (*)(u8 *))f_GetMinePigTurnAtPathEnd)(a);
        if (r != 0) {
            return r;
        }
    default:
        if (--S16_AT(a, 0x42) <= 0) {
            d = f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ);
            if ((g_Tomba_appearanceFlags & 0x8200) || d > 0x640) {
                r = 0;
            } else {
                if (d >= 0x385) {
                    t = D_80135BF8;
                } else if (d >= 0x12D) {
                    t = D_80135C08;
                } else {
                    t = D_80135C18;
                }
                r = t[(rand() >> 8) & 0xF];
            }
            if (r == 0) {
                r = 1;
            } else {
                r = D_80135C28[rand() & 0xF];
            }
        }
        break;
    }
    return r;
}

s32 f_UpdateMinePigLoopTurn(u8 *a) {
    s32 ret = 0;
    u8 *q = a + 0x60;
    u8 *p;
    s32 r, s, t, y, w, v;

    switch (a[7]) {
    case 0:
        S16_AT(a, 0x52) = 0;
        S16_AT(a, 0x40) = 10;
        S16_AT(a, 0x50) = S16_AT(a, 0x4E);
        a[7]++;
    case 1:
        S16_AT(a, 0x58) += rsin(-S16_AT(a, 0x58)) >> 5;
        a01_turn(a);
        if (--S16_AT(a, 0x40) > 0) {
            break;
        }
        a[7]++;
        break;
    case 2:
        S16_AT(a, 0x50) += (0x280 - S16_AT(a, 0x50)) / 16;
        S16_AT(a, 0x56) += 0x44;
        if ((S16_AT(a, 0x52) -= 0x44) < -0x400) {
            S16_AT(a, 0x52) = -0x400;
            S16_AT(a, 0x40) = 0xF;
            S16_AT(q, 4) += 0x800;
            a[7]++;
        }
        break;
    case 3:
        S16_AT(a, 0x50) += (0xA0 - S16_AT(a, 0x50)) / 16;
        if (--S16_AT(a, 0x40) <= 0) {
            S16_AT(a, 0x40) = 0xF;
            a[7]++;
            if (a[5] == 3) {
                U16_AT(q, 6) &= ~1;
            } else {
                U16_AT(q, 6) |= 1;
            }
        }
        break;
    case 4:
        S16_AT(a, 0x50) += (0xA0 - S16_AT(a, 0x50)) / 16;
        S16_AT(a, 0x56) += 0x44;
        S16_AT(a, 0x52) += 0x44;
        if (--S16_AT(a, 0x40) <= 0) {
            S16_AT(a, 0x40) = 0xF;
            S16_AT(a, 0x52) = 0;
            a[7]++;
        }
        break;
    case 5:
        S16_AT(a, 0x50) += (0xA0 - S16_AT(a, 0x50)) / 16;
        if (--S16_AT(a, 0x40) <= 0) {
            ret = 1;
        }
        break;
    }
    r = S16_AT(a, 0x50);
    s = rsin(S16_AT(a, 0x52)) * r;
    t = rcos(S16_AT(a, 0x52)) * r;
    S32_AT(a, 0x30) += s;
    S16_AT(a, 0x58) = -S16_AT(a, 0x58) >> 4;
    S16_AT(a, 0x4E) = t >> 12;
    y = a01_target_y(a);
    y += rcos(S16_AT(q, 0x10)) >> 5;
    S16_AT(q, 0x10) += rand() >> 9;
    S16_AT(a, 0x32) += (y - S16_AT(a, 0x32)) / 16;
    return ret;
}

s32 f_MinePigGlideToHeight(Actor *actor, s16 y) {
    s32 r = 0;
    s32 d;
    u8 *q = (u8 *)&actor->unk60;

    switch (actor->subStep) {
    case 0:
        S16_AT(q, 0x18) = actor->y + (y - actor->y) / 2;
        actor->subStep++;
    case 1:
        d = rsin(-actor->rotZ) >> 5;
        if (d == 0) {
            if (S16_AT(q, 0x18) < actor->y) {
                actor->subStep = 2;
            } else {
                actor->subStep = 3;
            }
        } else {
            actor->rotZ += d;
        }
        break;
    case 2:
        if (actor->y > S16_AT(q, 0x18)) {
            actor->rotZ += rsin(-0x300 - actor->rotZ) >> 5;
        } else {
            actor->subStep = 4;
        }
        break;
    case 3:
        if (actor->y < S16_AT(q, 0x18)) {
            actor->rotZ += rsin(0x300 - actor->rotZ) >> 5;
        } else {
            actor->subStep = 4;
        }
        break;
    case 4:
        d = rsin(-actor->rotZ) >> 5;
        if (d != 0) {
            actor->rotZ += d;
        } else {
            r = 1;
        }
        break;
    }
    a01_turn(actor);
    return r;
}

typedef struct {
    s16 x, y, z;
} SV3;
/* f_SpawnMinePigSpray, inlined */
static inline void inl_80119AAC(Actor *actor) {
    SV3 p;
    SV3 s;

    s.x = (S16_AT(actor->parts[1], 0x18) * 0x5F) >> 4;
    s.y = (S16_AT(actor->parts[1], 0x1E) * 0x5F) >> 4;
    s.z = (S16_AT(actor->parts[1], 0x24) * 0x5F) >> 4;
    p.x = S16_AT(actor->parts[1], 0x2C);
    p.y = S16_AT(actor->parts[1], 0x30);
    p.z = S16_AT(actor->parts[1], 0x34);
    f_SpawnEnemySprayActor(0, actor, &p, &s);
}
s32 f_UpdateMinePigTurnAndSpray(Actor *actor) {
    s32 ret = 0;
    u8 *q = (u8 *)&actor->unk60;
    s32 r, y;

    switch (actor->subStep) {
    case 0:
        actor->timer = S16_AT(q, 4) + 0x400;
        __asm__ volatile("");
        actor->timer2 = 0x28;
        actor->subStep++;
    case 1:
        actor->rotY += rsin(actor->timer - actor->rotY) >> 7;
        if (actor->timer2-- <= 0) {
            actor->timer2 = 0x1E;
            inl_801199DC(actor, 9, 4);
            actor->subStep++;
        }
        break;
    case 2:
        r = rsin(actor->timer - actor->rotY);
        if (r < 0) {
            actor->rotY--;
        } else if (r > 0) {
            actor->rotY++;
        }
        if (actor->timer2-- <= 0) {
            actor->timer2 = 0xB4;
            inl_801199DC(actor, 0xE, 7);
            f_PlaySoundEffect(0x8A, 7, 0);
            actor->subStep++;
        }
        break;
    case 3:
        actor->rotZ += rsin(0x1B8 - actor->rotZ) >> 5;
        inl_80119AAC(actor);
        if (actor->timer2-- <= 0) {
            inl_801199DC(actor, 8, 0x1E);
            actor->timer2 = 0x3C;
            actor->subStep++;
        }
        break;
    case 4:
        actor->rotZ += rsin(-actor->rotZ) >> 5;
        a01_turn(actor);
        if (actor->timer2-- <= 0) {
            ret = 1;
        }
        break;
    }
    y = a01_target_y(actor);
    y += rcos(S16_AT(q, 0x10)) >> 5;
    S16_AT(q, 0x10) += rand() >> 9;
    actor->y += (y - actor->y) / 16;
    return ret;
}

static inline s32 a01_tail(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk60;

    f_MoveKomaPigAlongPitch(actor);
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    S16_AT(q, 4) = g_GroundYaw;
    if (f_SnapActorToTerrainAlongFacing(actor, 0, -0x5A) != 0 || f_ProbeActorTerrainAlongFacing(actor, 0, 0x5A) != 0) {
        actor->subState = 0;
        actor->step = 0;
    }
    actor->onGround = 0;
    return (s16)f_GetMinePigTurnAtPathEnd(actor);
}
/* Normal states of a flying creature (subState): 0 choose one, 1 fly along, 2 / 3 short moves, 4 and 5
 * longer ones, 6 / 7 go to 1-3 by the side it faces, 8 dive below Tomba and climb back, 9 rise above him and
 * drop. After most of them a01_tail() can choose another as Tomba comes near. */
void f_UpdateMinePigFlyingStates(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk60;
    s32 r;
    u8 *t;

    switch (actor->subState) {
    case 0: /* one of the 16 entries of the table at random */
        t = D_80135BE8;
        U16_AT(q, 6) &= 0xFFFB;
        actor->subState = t[(rand() >> 8) & 0xF];
        actor->step = 0;
        return;
    case 6:
        if (U16_AT(q, 6) & 1) {
            actor->subState = 3;
        } else {
            actor->subState = 1;
        }
        actor->step = 0;
        break;
    case 7:
        if (U16_AT(q, 6) & 1) {
            actor->subState = 1;
        } else {
            actor->subState = 2;
        }
        actor->step = 0;
        break;
    case 1:
        switch (actor->step) {
        case 0:
            actor->step++;
            actor->subStep = 0;
            actor->timer2 = 0x5A;
        case 1:
            r = (s16)f_UpdateMinePigFlyPath(actor);
            if (r != 0) {
                actor->subState = r;
                actor->step = 0;
            }
            break;
        }
        r = a01_tail(actor);
        if (r != 0) {
            actor->subState = r;
            actor->step = 0;
        }
        break;
    case 2: /* one animation, then back to flying */
    case 3:
        switch (actor->step) {
        case 0:
            inl_801199DC(actor, 2, 8);
            actor->subStep = 0;
            actor->step++;
        case 1:
            if ((s16)f_UpdateMinePigLoopTurn(actor) != 0) {
                actor->subState = 1;
                actor->step = 0;
            }
            break;
        }
        r = a01_tail(actor);
        if (r != 0 && r != actor->subState) {
            actor->subState = r;
            actor->step = 0;
        }
        break;
    case 5:
        switch (actor->step) {
        case 0:
            actor->step = 1;
            actor->subStep = 0;
        case 1:
            if ((s16)f_LevelMinePigFlight(actor, 5, 0xB4) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 2:
            a01_turn(actor);
            if ((s16)f_LevelMinePigFlight(actor, 7, 0x1E) != 0) {
                actor->subState = 0;
                actor->step = 0;
            }
            break;
        }
        actor->unk4E += (0x20 - actor->unk4E) >> 4;
        r = a01_tail(actor);
        if (r != 0) {
            actor->subState = r;
            actor->step = 0;
        }
        break;
    case 4:
        switch (actor->step) {
        case 0:
            actor->subStep = 0;
            actor->step++;
        case 1:
            if ((s16)f_UpdateMinePigTurnAndSpray(actor) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 2:
            if ((s16)f_LevelMinePigFlight(actor, 8, 0x14) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 3:
            a01_turn(actor);
            if ((s16)f_LevelMinePigFlight(actor, 7, 0x32) != 0) {
                actor->subState = 0;
                actor->step = 0;
            }
            break;
        }
        r = a01_tail(actor);
        if (r != 0) {
            actor->subState = r;
            actor->step = 0;
        }
        break;
    case 8: /* Dive under Tomba and climb on the other side; only when he is lower than the creature. */
        if (actor->subtype == 1) {
            actor->subState = 4;
            actor->step = 0;
            break;
        }
        if (g_TombaY_s16 < actor->y) {
            actor->subState = 1;
            actor->step = 0;
            break;
        }
        switch (actor->step) {
        case 0: /* down to 0xC0 below the target height */
            actor->subStep = 0;
            actor->step++;
            actor->timer = a01_target_y(actor) + 0xC0;
        case 1:
            actor->unk4E += (0x60 - actor->unk4E) >> 4;
            if ((s16)((s32 (*)())f_MinePigGlideToHeight)(actor, actor->timer, 0x44) != 0) {
                inl_801199DC(actor, 4, 4);
                actor->timer = a01_target_y(actor) - 0xC0;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 2: /* up to 0xC0 above it */
            actor->unk4E += (0xC0 - actor->unk4E) >> 4;
            if ((s16)((s32 (*)())f_MinePigGlideToHeight)(actor, actor->timer, 0x28) != 0) {
                inl_801199DC(actor, 3, 4);
                /* towards Tomba's height, 0x258 at most */
                if (__builtin_abs(g_TombaY_s16 - actor->y) < 0x258) {
                    actor->timer = g_TombaY_s16;
                } else if (actor->y < g_TombaY_s16) {
                    actor->timer = actor->y + 0x258;
                } else {
                    actor->timer = actor->y - 0x258;
                }
                actor->unk4E = 0x30;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 3:
            actor->unk4E += (0x140 - actor->unk4E) >> 4;
            if ((s16)((s32 (*)())f_MinePigGlideToHeight)(actor, actor->timer, 0x44) != 0) {
                inl_801199DC(actor, 2, 4);
                actor->timer = a01_target_y(actor);
                actor->unk4E = 0x60;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 4: /* slow down, and fly on */
            actor->unk4E += (0x40 - actor->unk4E) >> 4;
            if ((s16)((s32 (*)())f_MinePigGlideToHeight)(actor, actor->timer, 0x19) != 0) {
                actor->subState = 1;
                actor->step = 0;
            }
            break;
        }
        r = a01_tail(actor);
        if (r != 0) {
            actor->subState = r;
            actor->step = 0;
        }
        break;
    case 9: /* Rise above Tomba, wait half a second, attack. */
        if (g_TombaY_s16 < actor->y) {
            actor->subState = 1;
            actor->step = 0;
            break;
        }
        switch (actor->step) {
        case 0:
            actor->subStep = 0;
            actor->step++;
            if (actor->subtype == 1) {
                actor->timer = -0x14B4;
            } else {
                actor->timer = g_TombaY_s16 - 0xF0;
            }
        case 1:
            actor->unk4E += (0xF0 - actor->unk4E) / 16;
            a01_turn(actor);
            if ((s16)((s32 (*)())f_MinePigGlideToHeight)(actor, actor->timer, 0x44) != 0) {
                actor->timer2 = 0x1E;
                actor->step++;
                actor->subStep = 0;
                inl_801199DC(actor, 0xA, 4);
            }
            break;
        case 2: /* hang there for 30 frames */
            actor->unk4E += (0x80 - actor->unk4E) / 16;
            if (actor->timer2-- <= 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 3: /* the attack: 0x4C frames */
            switch (actor->subStep) {
            case 0:
                inl_801199DC(actor, 0xB, 0x10);
                actor->timer = 0x4C;
                actor->subStep++;
            case 1:
                actor->unk4E += (0x50 - actor->unk4E) / 16;
                a01_turn(actor);
                inl_80119AAC(actor);
                if (actor->timer-- <= 0) {
                    actor->step++;
                }
                break;
            }
            break;
        case 4:
            actor->subState = 1;
            actor->step = 0;
            break;
        }
        r = a01_tail(actor);
        if (r != 0) {
            actor->subState = r;
            actor->step = 0;
        }
        break;
    default:
        actor->subState = 0;
        actor->step = 0;
        break;
    }
}

s16 f_HoverMinePigWithAnimation(Actor *actor, s32 k, s32 f)
{
    u8 *q;
    u8 *b;
    s32 *t;
    s32 s;
    s32 done;
    s32 y;

    done = 0;
    q = (u8 *)&actor->unk60;
    switch (actor->subStep) {
    case 0:
        if (actor->animation != k) {
            actor->animation = k;
            b = g_FileTableEntry27;
            t = (s32 *)(b + 4);
            switch (k) {
            case 5:
                s = 0x13;
                break;
            case 0xD:
            case 0xF:
            case 0x11:
                s = 0x12;
                break;
            default:
                s = 1;
                break;
            }
            PTR_AT(actor->parts[1], 0x40) = b + t[s];
            f_StartActorSkeletalAnimationBlend(actor, D_80139B24, k, 6);
        }
        actor->timer2 = f;
        actor->subStep++;
    case 1:
        S16_AT(q, 0x10) += rand() >> 9;
        y = actor->y;
        y += rcos(S16_AT(q, 0x10)) >> 6;
        y -= actor->y;
        y >>= 5;
        actor->y += y;
        if (actor->timer2-- <= 0) {
            done = 1;
        }
        break;
    }
    return done;
}

s32 f_UpdateMinePigSprayAttack(Actor *actor) {
    s32 r = 0;

    switch (actor->subStep) {
    case 0:
        inl_801199DC(actor, 9, 10);
        actor->timer2 = 0x2D;
        actor->subStep++;
    case 1:
        if (actor->timer2-- <= 0) {
            actor->timer2 = 0x2D;
            inl_801199DC(actor, 0xC, 7);
            actor->subStep++;
        }
        break;
    case 2:
        if (actor->timer2-- <= 0) {
            r = 1;
        } else if (actor->timer2 < 0x28) {
            inl_80119AAC(actor);
        }
        break;
    }
    return r;
}

extern u8 g_EventPullAndOpen;
extern u8 D_800E7FE4;
s16 f_HoverMinePigWithAnimation();
/* f_PickRandomMinePigVerticalAction, inlined */
static inline s32 inl_80119F94(void) {
    return D_80135C38[rand() & 0xF];
}
static inline s16 inl_c(Actor *actor) {
    if (D_800E7FE4 == 1) {
        switch (actor->subtype) {
        case 3:
            if ((u16)(g_TombaX_u16 - 0x42CD) < 0x383) {
                return 1;
            }
            return 0;
        case 4:
            if (g_TombaZ < 0x1A90) {
                return 1;
            }
            return 0;
        }
    } else {
        return 0;
    }
}
/* Normal states of a flying creature that goes round a point (subState): 1 up, 2 down, 3 and 4 longer ones.
 * It is kept between two heights, and attacks when Tomba is near for a second. */
void f_UpdateMinePigVerticalStates(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s16 c;
    s16 lo, hi;
    s32 r;
    s32 s;
    s32 one = 1;

    switch (actor->subState) {
    case 1: /* up or down for an animation */
    case 2:
        switch (actor->step) {
        case 0:
            actor->subStep = 0;
            actor->step++;
        case 1:
            if (f_HoverMinePigWithAnimation(actor, 1, 0x3C) != 0) {
                actor->subState = inl_80119F94();
                actor->step = 0;
            } else {
                switch (actor->subState) {
                case 2:
                    actor->y += 6;
                    break;
                case 1:
                    actor->y -= 6;
                    break;
                }
            }
            break;
        }
        break;
    case 4: /* look, attack, rest */
        switch (actor->step) {
        case 0:
            actor->subStep = 0;
            actor->step++;
        case 1:
            if ((s16)f_UpdateMinePigSprayAttack(actor) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 2:
            if (f_HoverMinePigWithAnimation(actor, 8, 0x5A) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 3:
            if (f_HoverMinePigWithAnimation(actor, 7, 0x78) != 0) {
                actor->subState = inl_80119F94();
                actor->step = 0;
            }
            break;
        }
        break;
    case 3: /* a longer rest */
        switch (actor->step) {
        case 0:
            actor->subStep = 0;
            actor->step++;
        case 1:
            if (f_HoverMinePigWithAnimation(actor, 5, 0x96) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 2:
            if (f_HoverMinePigWithAnimation(actor, 7, 0x3C) != 0) {
                actor->subState = inl_80119F94();
                actor->step = 0;
            }
            break;
        }
        break;
    case 0:
        actor->subState = inl_80119F94();
        actor->step = 0;
        break;
    default:
        actor->subState = 0;
        actor->step = 0;
        break;
    }
    /* lower limit of its height: go up */
    switch (actor->subtype) {
    case 3:
        hi = -0x1401;
        break;
    case 4:
        hi = -0x1280;
        break;
    }
    if (actor->y >= hi) {
        s = 1;
        if (actor->subState != s) {
            actor->subState = s;
            actor->step = 0;
            r = s;
        } else {
            r = 0;
        }
    } else {
        /* upper limit: go down */
        switch (actor->subtype) {
        case 3:
            lo = -0x18FA;
            break;
        case 4:
            lo = -0x1B58;
            /* lower once Pull and Open! is over */
            if (g_EventPullAndOpen == 0xFF) {
                lo = -0x1280;
            }
            break;
        }
        if (actor->y < lo && actor->subState != 2) {
            actor->subState = 2;
            actor->step = 0;
            r = one;
        } else {
            r = 0;
        }
    }
    /* After 60 frames near Tomba, half the times it attacks. */
    if (r == 0) {
        if (actor->subState != 4) {
            if (inl_c(actor) != 0) {
                if (++S16_AT(q, 0x12) < 0x3D) {
                    goto move;
                }
                if (rand() < 0xA000) {
                    actor->subState = 4;
                    actor->step = 0;
                }
            }
        }
        S16_AT(q, 0x12) = 0;
    }
move: /* It goes round its point; the angle grows by a random step. */
    actor->y += rcos(S16_AT(q, 0x10)) >> 9;
    S16_AT(q, 0x10) += rand() >> 11;
    actor->x = S16_AT(q, 0x14) + (rcos(S16_AT(q, 0x10)) >> 8);
    actor->z = S16_AT(q, 0x16) + (rsin(S16_AT(q, 0x10)) >> 8);
}

extern u8 D_800BF9F0;
void f_UpdateKomaPigMineActor(Actor *actor)
{
    u8 *b = (u8 *)&actor->unk60;
    s32 r;
    s32 k;
    u8 *p;

    switch (actor->state) {
    case 0:
        f_InitializeKomaPigMineActor(actor);
        actor->state = 1;
        actor->subState = 0;
    case 1:
        if (g_ScriptedInteractionMode != 0 || g_UsingItem != 0) {
            if (f_IsTombaOutsideMinePigZone(actor) != 0) {
                break;
            }
            if (f_TestAndQueueActorForRenderMode2(actor) == 0) {
                if (actor->subtype != 3 || !(D_800BF9F0 & 2)) {
                    break;
                }
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
            }
            f_UpdateActorScaledOffsetModelTransforms(actor);
            break;
        }
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
            if (g_FrameCounter & 1) {
                actor->rotY += 0x80;
            } else {
                actor->rotY -= 0x80;
            }
            if (f_TestAndQueueActorForRenderMode2(actor) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(actor);
            }
            break;
        }
        if (actor->subtype == 1 && actor->y < -0x16A8) {
            actor->y = -0x16A8;
        }
        if (f_IsTombaOutsideMinePigZone(actor) == 0) {
            r = f_TestAndQueueActorForRender(actor);
            k = actor->subtype;
            if (k < 5) if (k >= 3) {
                f_UpdateMinePigVerticalStates(actor);
                goto done;
            }
            f_UpdateMinePigFlyingStates(actor);
        done:
            if (r != 0) {
                f_AdvanceActorSkeletalAnimation(actor);
            }
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->onGround = 0;
        b[0xB] = 0;
        break;
    case 2:
        f_UpdateKomaPigMineState2(actor);
        if (actor->subState != 4) {
            f_AdvanceActorSkeletalAnimation(actor);
        }
        break;
    case 3:
        actor->flags = 2;
        if (actor->tintCode & 0x40) {
            do {
                actor->tintCode &= ~0x40;
            } while (0);
            break;
        }
        p = actor->linked;
        if (p != NULL) {
            p[4] = 3;
        }
        f_DestroyActor(actor);
        break;
    }
}

void f_SetMinePigAnimation(Actor *actor, s32 k, s32 f) {
    u8 *b;
    s32 *t;
    s32 s;

    if (actor->animation != k) {
        actor->animation = k;
        b = g_FileTableEntry27;
        t = (s32 *)(b + 4);
        switch (k) {
        case 5:
            s = 0x13;
            break;
        case 0xD:
        case 0xF:
        case 0x11:
            s = 0x12;
            break;
        default:
            s = 1;
            break;
        }
        PTR_AT(actor->parts[1], 0x40) = b + t[s];
        if (!(f & 0xFF)) {
            f_StartActorSkeletalAnimation(actor, D_80139B24, k);
        } else {
            f_StartActorSkeletalAnimationBlend(actor, D_80139B24, k, (u8)f);
        }
    }
}

void f_SpawnMinePigSpray(Actor *actor) {
    SV3 p;
    SV3 s;

    s.x = (S16_AT(actor->parts[1], 0x18) * 0x5F) >> 4;
    s.y = (S16_AT(actor->parts[1], 0x1E) * 0x5F) >> 4;
    s.z = (S16_AT(actor->parts[1], 0x24) * 0x5F) >> 4;
    p.x = S16_AT(actor->parts[1], 0x2C);
    p.y = S16_AT(actor->parts[1], 0x30);
    p.z = S16_AT(actor->parts[1], 0x34);
    f_SpawnEnemySprayActor(0, actor, &p, &s);
}

extern s8 g_TombaX_s8Array[];
extern s8 g_TombaZ_s8Array[];
/* Is Tomba outside the arc the actor faces? */
s32 f_IsTombaOutsideFacingArc(s32 arg0, s32 arg1) {
    return (u32) (((arg1 - f_CalculateYawFromPositionToPoint(arg0 + 0x2C, *((s16 *)g_TombaX_s8Array), *((s16 *)g_TombaZ_s8Array))) + 0x400) & 0xFFF) >= 0x801U;
}

s32 f_UpdateMinePigPassedTombaFlag(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = U16_AT(q, 4);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (r) {
        U16_AT(q, 6) |= 1;
    } else {
        U16_AT(q, 6) &= 0xFFFE;
    }
    return r;
}

s32 f_HasTombaPassedKomaPig(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = U16_AT(q, 4);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (U16_AT(q, 6) & 1) {
        if (!r) return 1;
    } else {
        if (r) return 1;
    }
    return 0;
}

s32 f_GetKomaPigPathHeight(u32 k, u8 *b)
{
    s32 v;
    s32 w;

    switch (k) {
    case 0:
        v = S16_AT(b, 2);
        if (v < 0x3A14) {
            return -0x1BCC;
        }
        if (v < 0x3C69) {
            v = (v - 0x3A14) * 0x300 / 0x255;
            return v - 0x1BCC;
        }
        return -0x18CC;
    case 1:
        return -0x156F;
    case 2:
        return -0x1BD3;
    case 3:
        return -0x1401;
    case 4:
        return -0x1498;
    default:
        return S16_AT(b, 6);
    }
}

s32 f_GetKomaPigPathEndSide(s32 k, u8 *b)
{
    s32 v;
    s32 w;

    switch (k) {
    case 0:
        v = S16_AT(b, 2);
        if (v < 0x377B) {
            return 1;
        }
        if (v >= 0x3D7C) {
            return -1;
        }
        break;
    case 1:
        v = S16_AT(b, 0xA);
        if (v < 0x1C04) {
            return -1;
        }
        if (v >= 0x2CED) {
            return 1;
        }
        break;
    case 2:
        w = S16_AT(b, 0xA);
        if (w < 0x2AF8) {
            return -1;
        }
        if (w >= 0x36B1) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_PickRandomKomaPigAction(void) {
    return D_80135BE8[(rand() >> 8) & 0xF];
}

s32 f_PickKomaPigActionByDistance(u8 *a) {
    s32 d = f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ);
    u8 *t;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (d > 0x640) {
        return 0;
    }
    if (d >= 0x385) {
        t = D_80135BF8;
    } else if (d >= 0x12D) {
        t = D_80135C08;
    } else {
        t = D_80135C18;
    }
    return t[(rand() >> 8) & 0xF];
}

void f_MoveKomaPigAndStopAtTerrain(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;

    f_MoveKomaPigAlongPitch(actor);
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    S16_AT(q, 4) = g_GroundYaw;
    if (f_SnapActorToTerrainAlongFacing(actor, 0, -0x5A) != 0 || f_ProbeActorTerrainAlongFacing(actor, 0, 0x5A) != 0) {
        actor->subState = 0;
        actor->step = 0;
    }
    actor->onGround = 0;
}

s32 f_PickRandomMinePigVerticalAction(void) {
    return D_80135C38[rand() & 0xF];
}

s32 f_GetKomaPigLowerHeight(u8 *a) {
    switch (a[3]) {
    case 3:
        return -0x1401;
    case 4:
        return -0x1280;
    }
}

s32 f_GetKomaPigUpperHeight(u8 *a) {
    switch (a[3]) {
    case 3:
        return -0x18FA;
    case 4:
        if (g_EventPullAndOpen == 0xFF) {
            return -0x1280;
        }
        return -0x1B58;
    }
}

s32 f_IsTombaInKomaPigRange(u8 *a) {
    if (D_800E7FE4 != 1) {
        return 0;
    }
    switch (a[3]) {
    case 3:
        return (u16)(g_TombaX_u16 - 0x42CD) < 0x383;
    case 4:
        return g_TombaZ < 0x1A90;
    }
}

s32 f_TurnKomaPigAtHeightLimits(u8 *a, s16 lo, s16 hi) {
    s32 s;

    switch (a[3]) {
    case 3:
        hi = -0x1401;
        break;
    case 4:
        hi = -0x1280;
        break;
    }
    if (S16_AT(a, 0x32) >= hi) {
        s = 1;
        if (a[5] != s) {
            a[5] = s;
            a[6] = 0;
            return 1;
        }
    } else {
        switch (a[3]) {
        case 3:
            lo = -0x18FA;
            break;
        case 4:
            lo = -0x1B58;
            if (g_EventPullAndOpen == 0xFF) {
                lo = -0x1280;
            }
            break;
        }
        if (S16_AT(a, 0x32) < lo) {
            s = 2;
            if (a[5] != s) {
                a[5] = s;
                a[6] = 0;
                return 1;
            }
        }
    }
    return 0;
}

extern u8 D_800BF9EB;
extern M2C_UNK D_80135D20;
void f_UpdateCharlesState1(Actor *actor) {
    u8 temp_s1;
    void *temp_v0;

    temp_s1 = actor->subState;
    switch (temp_s1) {                              /* irregular */
    case 0:
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 1U;
        }
        break;
    case 1:
        temp_v0 = actor->unk14;
        S16_AT(actor, 0x56) = (s16) (ratan2(actor->z - S16_AT(temp_v0, 0x36), S16_AT(temp_v0, 0x2E) - actor->x) & 0xFFF);
        if (D_800BF9EB == temp_s1) {
            f_LoadActorScript(actor, &D_80135D20);
            actor->scriptStatus = 2U;
            actor->subState = (u8) (actor->subState + 1);
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
        }
        break;
    }
    actor->active = 1;
    f_QueueClass2Or9ActorForRender(actor);
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern s32 g_FileTable_s32Array[];
extern u8 D_801356AC[];
extern u8 D_801393C0_u8Array[];
extern u8 D_800A3D18[];
extern u8 D_80135C48[];
void f_UpdateCharlesActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTable_s32Array[0x3C / 4], D_801356AC) != 0) {
            break;
        }
        AS_S32(actor->resource) = g_FileTable_s32Array[0x38 / 4];
        f_InitializeActorScript(actor, D_801393C0_u8Array, D_800A3D18);
        f_SetActorAnimation(actor, 0x14, 0);
        actor->restAnimation = 0x14;
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x80;
        actor->height = 0xF0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        if (actor->subtype == 0) {
            POS_X(actor) = 0x30400000;
            POS_Y(actor) = 0xEF520000;
            POS_Z(actor) = 0x39C30000;
            actor->rotY = 0xC00;
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 8, 0);
            f_LoadActorScript(actor, D_80135C48);
            actor->scriptStatus = 2;
        }
        actor->state++;
        break;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateCharlesState1(actor);
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->onGround = 0;
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnCharlesActor(s32 a, s32 b) {
    u8 *p = f_AllocateActorRecordByType(3, 9, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 1;
    p[0x3] = b;
    VOIDP_AT(p, 0x1C) = f_UpdateCharlesActor;
    S32_AT(p, 0x14) = a;
    p[0x28] = (p[0x28] | 0x80);
    return p;
}

extern u8 D_8013995C[];
extern u8 D_8013603C[];
extern u8 D_80136054[];
extern u8 D_8013606C[];
/* Runs Kainen's completion-count dialogue, excluding four special events from the displayed threshold
 * calculation and selecting scripts for fewer than 100, 100-125, or all 126 counted events. */
s32 f_UpdateKainenCompletionCountDialogue(Actor *actor)
{
    u8 *g;
    s32 n;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        g = (u8 *)&g_GameState;
        n = S16_AT(g, 0x3A);
        if (g[0xC9] == 0xFF) {
            n--;
        }
        if (g[0xCA] == 0xFF) {
            n--;
        }
        if (g[0xCC] == 0xFF) {
            n--;
        }
        if (g[0xCD] == 0xFF) {
            n--;
        }
        if (n == 0x7E) {
            f_InitializeActorScript(actor, D_8013995C, D_8013606C);
        } else if (n < 0x64) {
            f_InitializeActorScript(actor, D_8013995C, D_8013603C);
        } else {
            f_InitializeActorScript(actor, D_8013995C, D_80136054);
        }
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_80135A0C[];
extern u8 D_80135D88[];
extern u8 D_80135F24[];
static inline s32 inl_run1(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8013995C, D_80135D88);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 inl_run2(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8013995C, D_80135F24);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Initializes and updates Kainen at his Pipe Area door, selecting dialogue from Look for the Last Evil Pig,
 * door-unlock progress, interior state, and the completion-count branch. */
void f_UpdateKainenActor(Actor *actor)
{
    s32 *t;

    switch (actor->state) {
    case 0:
        if (g_TimeStopped != 0) {
            if (f_InitializeMultiPartActorModel(actor, 0xD, g_FileTable_s32Array[0x8C / 4], D_80135A0C) != 0) {
                break;
            }
            AS_S32(actor->resource) = g_FileTable_s32Array[0x88 / 4];
            f_StartActorSkeletalAnimation(actor, D_8013995C, 6);
            actor->flags = 2;
        } else {
            if (f_InitializeMultiPartActorModel(actor, 0xD, g_FileTable_s32Array[0x84 / 4], D_80135A0C) != 0) {
                break;
            }
            AS_S32(actor->resource) = g_FileTable_s32Array[0x88 / 4];
            f_StartActorSkeletalAnimation(actor, D_8013995C, 0);
            actor->flags = 9;
        }
        actor->radius = 0x96;
        actor->width = 0x12C;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->rotY = 0x530;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
        if (g_GameState.pad1[0x74] != 0xFF) {
            actor->subState = 0;
        } else if (g_GameState.pad1[0x1CD] < 3) {
            actor->subState = 1;
        } else if (g_GameState.pad1[2] != 0) {
            actor->subState = 3;
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (inl_run1(actor)) {
                actor->subState++;
            }
            break;
        case 1:
            if (inl_run2(actor)) {
                actor->subState++;
            }
            break;
        case 2:
            f_UpdateKainenCompletionCountDialogue(actor);
            break;
        }
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_SpawnPipeAreaScenePropActorType8(Actor *a0) {
    Actor *p = f_AllocateActor(a0, 1, 3, 0x10);

    if (p != NULL) {
        p->callback = f_UpdatePipeAreaScenePropActor;
        p->subtype = 8;
    }
    return 1;
}

/* When Tomba talks to the actor: runs its dialogue script once. Returns 1 when it ends. */
s32 f_RunActorDialogueOnTalk(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8013995C, D_80135D88);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

/* When Tomba talks to the actor: runs its dialogue script once. Returns 1 when it ends. */
s32 f_RunActorDialogueOnTalk2(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8013995C, D_80135F24);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800A3CF0[];
extern u8 D_801360FC[];
extern u8 g_FileTable_u8Array[];
extern u8 D_8001B4DC[];
extern u8 D_80136084[];
/* f_UpdateHiddenVillagerConversation, inlined */
static inline void inl_8011ADA0(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_800A3CF0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0;
                f_LoadActorScript(actor, D_801360FC);
                actor->scriptStatus = 2;
                actor->step = 1;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}
/* Updates the scene-6 interior NPC and its two-stage scripted interaction. The actor identity is not yet
 * proven from code-only evidence. */
void f_UpdatePipeAreaInteriorNpcActor(Actor *actor) {
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0xF, S32_AT(g, 0x3C), D_80136084) == 0) {
            AS_S32(actor->resource) = S32_AT(g, 0x74);
            f_InitializeActorScript(actor, D_8001B4DC, D_800A3D18);
            actor->restAnimation = 5;
            f_SetActorAnimation(actor, 5, 0);
            actor->scaleX = 0x800;
            actor->scaleY = 0x800;
            actor->scaleZ = 0x800;
            actor->rotY = 0x400;
            actor->flags = 9;
            actor->radius = 0x5A;
            actor->width = 0xB4;
            actor->heightOffset = 0x50;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->height = 0x90;
            actor->hitAngle = 0;
            actor->state++;
        }
        break;
    case 1:
        inl_8011ADA0(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateHiddenVillagerConversation(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_800A3CF0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0;
                f_LoadActorScript(actor, D_801360FC);
                actor->scriptStatus = 2;
                actor->step = 1;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

void f_SetCapperModelByHeightAboveTomba(Actor *actor)
{
    s16 d = actor->y - g_TombaY;

    if (d >= 0x1F4) {
        if (actor->behaviour == 0) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x12);
        } else {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x2B);
        }
    } else if (d >= 0x190) {
        if (actor->behaviour == 0) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x11);
        } else {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x2A);
        }
    } else if (d >= 0x12C) {
        if (actor->behaviour == 0) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x10);
        } else {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x29);
        }
    } else if (d >= 0xC8) {
        if (actor->behaviour == 0) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0xF);
        } else {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x28);
        }
    } else if (d >= 0x64) {
        if (actor->behaviour == 0) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0xE);
        } else {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x27);
        }
    } else {
        if (actor->behaviour == 0) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0xD);
        } else {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x26);
        }
    }
}

void f_TurnCapperTowardTomba(Actor *actor) {
    Tomba *tomba;
    s32 v;

    switch (actor->subStep) {
    case 0:
        tomba = g_Tomba;
        if ((u8)(actor->mirrored = f_TestWrappedAngleSide((s16)ratan2(-(s16)(AS_U16(tomba->z) - AS_U16(actor->z)), (s16)(AS_U16(tomba->x) - AS_U16(actor->x))), actor->unk60, 0)) != actor->animation) {
            actor->subStep++;
            actor->unk96 = (AS_U16(actor->rotY) + 0x800) & 0xFFF;
            if (actor->animation == 0) {
                actor->unk92 = 0x80;
            } else {
                actor->unk92 = -0x80;
            }
        }
        break;
    case 1:
        v = (AS_U16(actor->rotY) + AS_U16(actor->unk92)) & 0xFFF;
        actor->rotY = v;
        if (v == actor->unk96) {
            actor->subStep = 0;
            actor->animation = actor->mirrored;
        }
        break;
    }
    f_SetCapperModelByHeightAboveTomba(actor);
}

void f_UpdateCapperState1_0(Actor *actor)
{
    u8 *c;
    u8 *c_f;

    f_TurnCapperTowardTomba(actor);
    if (f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY - actor->y))) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
    switch (actor->step) {
    case 0:
        if (actor->active == 0) {
            break;
        }
        actor->step++;
        if (actor->linked != 0) {
            break;
        }
        if (actor->subtype == 1) {
            c = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);
            if (c == 0) {
                break;
            }
            *(u8 **)(c + 0x10) = actor;
            AS_PTR(actor->linked) = c;
            S16_AT(c, 0x2C) = actor->x;
            S16_AT(c, 0x2E) = actor->y - 0x30;
            S16_AT(c, 0x30) = actor->z;
            c[7] = 1;
        } else {
            c = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);
            if (c == 0) {
                break;
            }
            *(u8 **)(c + 0x10) = actor;
            AS_PTR(actor->linked) = c;
            S16_AT(c, 0x2C) = actor->x;
            S16_AT(c, 0x2E) = actor->y - 0x30;
            S16_AT(c, 0x30) = actor->z;
            c[7] = 0;
        }
        break;
    case 1:
        if (actor->active != 0) {
            break;
        }
        c_f = actor->linked;
        if (c_f != 0) {
            c_f[4] = 3;
            AS_PTR(actor->linked) = 0;
        }
        actor->step = 0;
        break;
    }
}

typedef struct { u16 x, y, z; } Rot6;
extern Rot6 D_8013610C[];
void f_UpdateCapperState2_6(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6] = 1;
        S16_AT(a, 0x40) = 4;
        S16_AT(a, 0xE) = 0;
        f_PlaySoundEffect(0x93, 0, 0);
    case 1:
        S16_AT(a, 0xE) = (S16_AT(a, 0xE) + 1) & 7;
        S16_AT(PTR_AT(a, 0xC0), 0x38) = D_8013610C[S16_AT(a, 0xE)].x;
        S16_AT(PTR_AT(a, 0xC0), 0x3A) = D_8013610C[S16_AT(a, 0xE)].y;
        S16_AT(PTR_AT(a, 0xC0), 0x3C) = D_8013610C[S16_AT(a, 0xE)].z;
        if (S16_AT(a, 0xE) == 0) {
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
            }
        }
        break;
    case 2:
        a[0x5E] = 0;
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        a[0] = 1;
        break;
    }
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U16_AT(a, 0x32))) != 0) {
        f_UpdateActorScaledModelTransforms(a);
    }
}

extern s16 g_Tomba_health;
/* f_UpdateCapperCaptureState4, inlined */
static inline void inl_8011C290(Actor *actor) {
    GameState *g;

    if (g_Tomba_health != 0) {
        g = &g_GameState;
        g->pad1[0x183] |= 1 << actor->subtype;
        g->pad1[0x184]++;
        if (g->pad1[0x4D] != 0xFF && g->pad1[0x184] == 8) {
            f_UpdateEvent(10);
            g->pad1[0x188] = 1;
        }
    }
}
/* Runs the captured Capper presentation, commits its indexed persistent bit/count, and completes Remove All
 * the Cappers when the eighth Capper is recorded.\n\nEvent ownership atlas: completes 0x0A Remove all the
 * Cappers!. */
void f_UpdateCapperCaptureSequence(Actor *actor) {
    u8 *p;

    switch (actor->step) {
    case 2:
        do {
            f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x2C);
        } while (0);
        actor->unk14[0x5E] = 1;
        S32_AT(actor->unk14, 0x14) = f_SpawnSteamColumnActor(0, actor->subtype);
        f_PlaySoundEffect(0x92, 0, 0);
        f_PlaySoundEffect(0x80, 0, 0);
        if (actor->subtype == 6) {
            p = actor->resource;
            if (p != NULL) {
                p[5]++;
                g_GameState.pad1[0x18B] |= 0x20;
            }
        }
    case 0:
        actor->step++;
        break;
    case 4:
        inl_8011C290(actor);
        actor->state = 3;
        break;
    case 1:
    case 3:
        break;
    }
    if (f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY_s16 - actor->y)) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

/* Commits a captured Capper and animates its short falling/retirement phase.\n\nEvent ownership atlas:
 * completes 0x0A Remove all the Cappers!. */
void f_UpdateCapturedCapperFall(Actor *actor) {
    GameState *g;
    s16 t;

    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
    switch (actor->step) {
    case 0:
        if (g_Tomba_health != 0) {
            g = &g_GameState;
            g->pad1[0x183] |= 1 << actor->subtype;
            g->pad1[0x184]++;
            if (g->pad1[0x4D] != 0xFF && g->pad1[0x184] == 8) {
                f_UpdateEvent(10);
                g->pad1[0x188] = 1;
            }
        }
        actor->velY = -0x20;
        actor->step++;
    case 1:
        if (actor->active == 0) {
            actor->state = 3;
            break;
        }
        t = actor->velY;
        actor->rotZ += 0x100;
        actor->y += t;
        actor->velY += 3;
        break;
    }
}

void f_UpdateCapperPutOut(u8 *a)
{
    s16 v[6];

    switch (a[6]) {
    case 0:
        a[6] = 1;
        if (a[0x5E] != 1) {
            f_SpawnTransientEffectAtFixedPosition(0x24, a + 0x2C, -0x32);
            if (a[3] == 1) {
                v[1] = U16_AT(a, 0x2E);
                v[3] = U16_AT(a, 0x32) - 0xC8;
                v[5] = U16_AT(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
                v[3] = U16_AT(a, 0x32) - 0x190;
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
                v[3] = U16_AT(a, 0x32) - 0x258;
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
                v[3] = U16_AT(a, 0x32) - 0x320;
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            }
        }
        a[0x5E] = 1;
        S16_AT(a, 0x40) = 4;
        S16_AT(a, 0xE) = 0;
        f_PlaySoundEffect(0x93, 0, 0);
        f_UpdateEvent(9);
        f_StartEvent(10);
        if (PTR_AT(a, 0x10) != NULL) {
            PTR_AT(a, 0x10)[4] = 3;
            PTR_AT(a, 0x10) = NULL;
        }
        f_SetCapperModelByHeightAboveTomba(a);
    case 1:
        S16_AT(a, 0xE) = (S16_AT(a, 0xE) + 1) & 7;
        S16_AT(PTR_AT(a, 0xC0), 0x38) = D_8013610C[S16_AT(a, 0xE)].x;
        S16_AT(PTR_AT(a, 0xC0), 0x3A) = D_8013610C[S16_AT(a, 0xE)].y;
        S16_AT(PTR_AT(a, 0xC0), 0x3C) = D_8013610C[S16_AT(a, 0xE)].z;
        if (S16_AT(a, 0xE) == 0) {
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
            }
        }
        break;
    case 2:
        a[4] = 1;
        a[5] = 1;
        a[6] = 0;
        a[0] = 1;
        break;
    }
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U16_AT(a, 0x32))) != 0) {
        f_UpdateActorScaledModelTransforms(a);
    }
}

u8 *f_AllocateActor();
void f_UpdateBreakableRockActor(u8 *a);
/* f_SpawnCapperSpawnAnchor, inlined */
static inline void inl_8011C06C(Actor *actor) {
    extern void f_UpdateCapperSpawnAnchor();
    Actor *p = f_AllocateActor((s32)actor, 0, 3, 0x13);

    if (p != NULL) {
        p->callback = f_UpdateCapperSpawnAnchor;
        p->subtype = 0;
        p->unk60 = actor->subtype;
        p->x = actor->x;
        p->y = actor->y;
        p->z = actor->z;
        p->behaviour = 0;
        actor->unk14 = p;
    }
}
static inline void capper_size(Actor *actor) {
    switch (actor->behaviour) {
    case 0:
        if (actor->subtype == 1) {
            actor->heightOffset = 0x320;
        } else {
            actor->heightOffset = 0xA0;
        }
        break;
    case 1:
        actor->heightOffset = 0x78;
        break;
    }
    actor->height = actor->heightOffset;
}
/* Main Capper lifecycle and mode dispatcher. Initializes indexed Cappers, routes capture/fall behavior,
 * creates a spawn anchor, and suppresses Cappers already recorded in persistent state. */
void f_UpdateCapperActor(u8 *a)
{
    GameState *g;
    Actor *p;
    s32 r;

    switch (a[4]) {
    case 0:
        if (g_TimeStopped != 0) {
            a[4] = 3;
            break;
        }
        /* build it */
        if (g_InsideWeaponlessInterior != 0) {
            break;
        }
        S16_AT(a, 0x80) = 0x6E;
        S16_AT(a, 0x82) = 0xDC;
        capper_size(a);
        f_PlaceActorOnTerrainSurface(a, S16_AT(a, 0x86) - S16_AT(a, 0x84), 1, 0);
        S32_AT(a, 0x10) = 0;
        S32_AT(a, 0x14) = 0;
        S32_AT(a, 0x3C) = 0;
        inl_8011C06C(a);
        g = &g_GameState;
        /* already caught: only what stays in its place */
        if ((g->pad1[0x183] >> a[3]) & 1) {
            p = (u8 *)f_SpawnSteamColumnActor(0, a[3]);
            r = (s32)p;
            if (S32_AT(a, 0x14) != 0) {
                S32_AT(S32_AT(a, 0x14), 0x14) = r;
            }
            a[4] = 3;
            break;
        }
        /* number 6 needs a companion until its bit is set */
        if (a[3] == 6 && !(g->pad1[0x18B] & 0x20)) {
            p = f_AllocateActor(a, 1, 4, 0x1C);
            if (p != NULL) {
                p->callback = f_UpdateBreakableRockActor;
                *(u8 **)(a + 0x3C) = p;
            }
        }
        if (a[5] == 2) {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x26) != 0) {
                break;
            }
            a[0x5E] = 1;
        } else {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0xD) != 0) {
                break;
            }
            a[0x5E] = 0;
        }
        a[0] = 1;
        S16_AT(a, 0xBC) = 0x1000;
        S16_AT(a, 0xBA) = 0x1000;
        S16_AT(a, 0xB8) = 0x1000;
        a[4]++;
        a[0xD] = 0;
        a[0x29] = 0;
        a[0x2B] = 0;
        S16_AT(*(u8 **)(a + 0xC0), 0xA) = -0x400;
        f_ApplyActorOrientationToRotation(a, 1);
        a[0x46] = a[0xBE];
        break;
    case 1: /* a[5]: 0 its normal states, 1 / 2 stopped for two seconds */
        switch (a[5]) {
        case 0:
            f_UpdateCapperState1_0(a);
            break;
        case 1: /* stopped, and back to normal */
            switch (a[6]) {
            case 0:
                a[6] = 1;
                S16_AT(a, 0x40) = 0x78;
            case 1:
                if (--S16_AT(a, 0x40) == 0) {
                    a[5] = 0;
                    a[6] = 0;
                    a[0x5E] = 0;
                }
            }
            f_TurnCapperTowardTomba(a);
            if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - *(u16 *)(a + 0x32))) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            switch (a[6]) {
            case 0:
                a[6] = 1;
                S16_AT(a, 0x40) = 0x78;
            case 1:
                if (--S16_AT(a, 0x40) == 0) {
                    a[5] = 0;
                    a[6] = 0;
                    a[0x5E] = 0;
                }
            }
            f_TurnCapperTowardTomba(a);
            if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - *(u16 *)(a + 0x32))) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        }
        capper_size(a);
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2: /* what Tomba has done to it */
        switch (a[5]) {
        case 0:
        case 6:
            f_UpdateCapperState2_6(a);
            break;
        case 1: /* caught */
            f_UpdateCapperCaptureSequence(a);
            break;
        case 2: /* falling after being caught */
            f_UpdateCapturedCapperFall(a);
            break;
        case 3: /* let go */
            a[0] = 1;
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - *(u16 *)(a + 0x32))) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 4:
            f_UpdateCapperPutOut(a);
            break;
        case 5:
            break;
        }
        capper_size(a);
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateCapperActor();
/* Converts a Capper spawn anchor back into an active Capper and clears its persistent captured bit/count
 * during the respawn handoff. */
void f_RespawnCapturedCapper(Actor *actor) {
    s32 k;
    Actor *e;

    if (actor->behaviour == 0) {
        actor->state = 1;
        actor->subState = 0;
        return;
    }
    k = actor->subState;
    switch (k) {
    case 0:
        break;
    case 1:
        e = f_AllocateActor(actor, 1, 2, 0x10);
        if (e != NULL) {
            actor->behaviour = 0;
            AS_PTR(e->callback) = (u8 *)f_UpdateCapperActor;
            e->subtype = U8_AT(actor, 0x60);
            e->x = actor->x;
            e->y = actor->y - 0x64;
            e->z = actor->z;
            e->subState = 2;
            g_GameState.pad1[0x183] &= ~(k << actor->unk60);
            g_GameState.pad1[0x184]--;
            actor->state = 3;
            if (actor->unk14 != NULL) {
                actor->unk14[4] = 2;
                actor->unk14[5] = 0x80;
                actor->unk14[6] = 0;
            }
        }
        break;
    }
}

extern u8 D_800BF9F4;
extern s32 g_SceneState_s32Array[];
/* Invisible Capper spawn anchor. Detects a captured indexed Capper returning to range and recreates its
 * persistent pickup representation once per area load. */
void f_UpdateCapperSpawnAnchor(Actor *actor)
{
    u8 *n;
    s32 *g;
    s32 m;

    switch (actor->state) {
    case 0:
        actor->radius = 0x78;
        actor->width = 0xF0;
        actor->heightOffset = 0xC8;
        actor->height = 0x190;
        actor->flags = 1;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->renderKind = 0;
        actor->state++;
        actor->y += 0x64;
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY - actor->y));
        if ((D_800BF9F4 >> actor->unk60) & 1) {
            g = g_SceneState_s32Array;
            m = 1 << actor->unk60;
            if (!(g[0x48 / 4] & m)) {
                if (f_UpdateCapperSpawnAnchorState1(actor) != 0) {
                    n = (u8 *)f_SpawnAreaIndexedPersistentPickup(actor, actor->unk60 + 3, 0);
                    if (n != 0) {
                        S16_AT(n, 0x2E) = actor->x;
                        S16_AT(n, 0x32) = actor->y - actor->heightOffset;
                        S16_AT(n, 0x36) = actor->z;
                        g[0x48 / 4] |= 1 << actor->unk60;
                    }
                }
            }
        }
        break;
    case 2:
        f_RespawnCapturedCapper(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateCapperSpawnAnchor();
void f_SpawnCapperSpawnAnchor(Actor *actor) {
    Actor *p = f_AllocateActor((s32)actor, 0, 3, 0x13);

    if (p != NULL) {
        p->callback = f_UpdateCapperSpawnAnchor;
        p->subtype = 0;
        p->unk60 = actor->subtype;
        p->x = actor->x;
        p->y = actor->y;
        p->z = actor->z;
        p->behaviour = 0;
        actor->unk14 = p;
    }
}

void f_FindCapperSideTowardTomba(u8 *a) {
    Tomba *tomba = g_Tomba;
    s16 dz = tomba->z - S16_AT(a, 0x36);
    s16 dx = tomba->x - S16_AT(a, 0x2E);

    a[0xBE] = f_TestWrappedAngleSide((s16)ratan2(-dz, dx), S16_AT(a, 0x60), 0);
}

void f_SetCapperHeightBounds(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        if (a[3] == 1) {
            S16_AT(a, 0x84) = 0x320;
        } else {
            S16_AT(a, 0x84) = 0xA0;
        }
        break;
    case 1:
        S16_AT(a, 0x84) = 0x78;
        break;
    }
    S16_AT(a, 0x86) = S16_AT(a, 0x84);
}

void f_SpawnCapperAttachedEffect(u8 *a) {
    u8 *e;

    if (PTR_AT(a, 0x10) != NULL) {
        return;
    }
    if (a[3] == 1) {
        e = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);
        if (e != NULL) {
            PTR_AT(e, 0x10) = a;
            PTR_AT(a, 0x10) = e;
            S16_AT(e, 0x2C) = S16_AT(a, 0x2E);
            S16_AT(e, 0x2E) = S16_AT(a, 0x32) - 0x30;
            S16_AT(e, 0x30) = S16_AT(a, 0x36);
            e[7] = 1;
        }
    } else {
        e = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);
        if (e != NULL) {
            PTR_AT(e, 0x10) = a;
            PTR_AT(a, 0x10) = e;
            S16_AT(e, 0x2C) = S16_AT(a, 0x2E);
            S16_AT(e, 0x2E) = S16_AT(a, 0x32) - 0x30;
            S16_AT(e, 0x30) = S16_AT(a, 0x36);
            e[7] = 0;
        }
    }
}

void f_RemoveCapperLinkedEffect(s32 arg0)
{
  void *temp_v1;
  temp_v1 = *((void **) (((signed char *) arg0) + 0x10));
  if (temp_v1)
  {
  }
  if (temp_v1 != 0)
  {
    *((s8 *) (((signed char *) temp_v1) + 4)) = 3;
    *((void **) (((signed char *) arg0) + 0x10)) = 0;
  }
  return 3;
}

void f_UpdateCapperCaptureState4(u8 *a) {
    GameState *g;

    if (g_Tomba_health != 0) {
        g = &g_GameState;
        g->pad1[0x183] |= 1 << a[3];
        g->pad1[0x184]++;
        if (g->pad1[0x4D] != 0xFF && g->pad1[0x184] == 8) {
            f_UpdateEvent(10);
            g->pad1[0x188] = 1;
        }
    }
}

void f_UpdateCapperRecovery(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        S16_AT(a, 0x40) = 0x78;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
    f_TurnCapperTowardTomba(a);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U16_AT(a, 0x32))) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void f_UpdateCapperRecovery_8011C3C0(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        S16_AT(a, 0x40) = 0x78;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
    f_TurnCapperTowardTomba(a);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U16_AT(a, 0x32))) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void f_ActivateCapper(Actor *actor) {
    actor->flags = 1;
    actor->state = 1;
    actor->subState = 1;
    actor->step = 0;
    if (f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY - actor->y)) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_InitializeAnemoneActor();
s16 f_AdvanceAnemoneAnimationWithPart();
s32 f_TestSeaAnemoneTargetRange();
void f_UpdatePinkSeaAnemoneOpens();
void f_UpdatePinkSeaAnemoneSprays();
void f_UpdateAnemoneCaptureSequence();
void f_UpdateSeaAnemoneMultipartTransforms();
void f_PlaceHeldActorInAnemone();
void f_CompleteAnemoneCapture();
void f_StartAnemoneRewardAnimation();
void f_UpdatePinkSeaAnemoneKnockedAway();
void f_UpdatePinkSeaAnemoneActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeAnemoneActor(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        actor->unk6A = f_AdvanceAnemoneAnimationWithPart(actor, 3);
        if (!(actor->subtype & 0x80)) {
            if (!(actor->behaviour & 2) && (s16)f_TestSeaAnemoneTargetRange(actor) != 0) {
                actor->behaviour = 2;
                actor->subState = 2;
                actor->step = 0;
            }
            switch (actor->subState) {
            case 0:
                f_UpdatePinkSeaAnemoneOpens(actor);
                break;
            case 1:
                f_UpdatePinkSeaAnemoneSprays(actor);
                break;
            case 2:
                f_UpdateAnemoneCaptureSequence(actor);
                break;
            }
        }
        if (actor->active != 0) {
            f_UpdateSeaAnemoneMultipartTransforms(actor);
            if (actor->scriptCommand != 0) {
                f_PlaceHeldActorInAnemone(actor);
            }
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 4:
            f_CompleteAnemoneCapture(actor);
            break;
        case 0:
        case 5:
        case 6:
            actor->unk6A = f_AdvanceAnemoneAnimationWithPart(actor, 3);
            break;
        case 1:
            actor->unk6A = f_AdvanceAnemoneAnimationWithPart(actor, 3);
            f_StartAnemoneRewardAnimation(actor);
            break;
        case 2:
            f_UpdatePinkSeaAnemoneKnockedAway(actor);
            break;
        case 3:
            break;
        }
        if (actor->active != 0) {
            f_UpdateSeaAnemoneMultipartTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80135914_u8Array[];
extern u8 D_80139FE0[];
extern u8 D_800BF9EC;
extern u16 g_GroundPitch_u16;
extern u16 g_GroundHeight_u16;
/* Initializes a five-part anemone actor from indexed progress, selecting dormant or completed animation/state
 * and setting interaction bounds. */
void f_InitializeAnemoneActor(Actor *actor)
{
    s32 *t = g_FileTable_s32Array;
    s32 y, r, q; s32 k; s32 v;

    if (f_InitializeMultiPartActorModel(actor, 5, t[0x4C / 4], D_80135914_u8Array) != 0) {
        return;
    }
    v = t[0x48 / 4];
    AS_S32(actor->linked) = 0;
    AS_S32(actor->resource) = v;
    if ((D_800BF9EC >> (actor->subtype * 2)) & 1) {
        f_StartActorSkeletalAnimation(actor, D_80139FE0, 0xA);
        f_SpawnAnemoneBurningDregsEffect(actor);
        actor->subtype |= 0x80;
    } else {
        f_StartActorSkeletalAnimation(actor, D_80139FE0, 0);
        if (actor->subtype != 0) {
            actor->unk6E = 0x7530;
        } else {
            actor->unk6E = 0x1F4;
        }
    }
    actor->flags = 1;
    k = 0x50; actor->radius = k;
    actor->width = 0xA0;
    actor->heightOffset = 0x50;
    actor->height = 0x96;
    f_ResolveActorAreaPlanePosition(actor);
    f_ResolveAreaPlaneSurfaceAngles(actor);
    y = g_GroundHeight_u16;
    r = g_GroundYaw;
    q = g_GroundPitch_u16;
    S16_AT(actor, 0x62) = 0x3C;
    actor->unk68 = 0xFF;
    actor->unk6C = 0xFF;
    actor->rotX = 0;
    actor->unk60 = 0;
    actor->unk64 = 0;
    actor->behaviour = 0;
    actor->hitAngle = 0;
    actor->unkBF = 0;
    actor->unk66 = 0;
    actor->scriptCommand = 0;
    actor->scriptArg1 = 0;
    actor->y = y - 0x46;
    actor->rotY = r;
    actor->rotZ = q;
    actor->state++;
}

s32 f_UpdatePinkSeaAnemoneState1_0_0(Actor *a);
void f_SetAnemoneAnimationAndTrackedPart();
void f_SetSeaAnemoneMouthTargetOffset(Actor *a, s16 k);
void f_UpdatePinkSeaAnemoneOpens(Actor *actor)
{
    s32 v;

    switch (actor->step) {
    case 0:
        if ((s16)f_UpdatePinkSeaAnemoneState1_0_0(actor) != 0) {
            f_SetAnemoneAnimationAndTrackedPart(actor, 1, 4, 3);
            actor->timer = 1;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 1:
        if (actor->unk6A == 1) {
            actor->timer--;
            if (actor->timer == 0) {
                f_SetAnemoneAnimationAndTrackedPart(actor, 2, 4, 3);
                actor->step++;
            }
        }
        break;
    case 2:
        if (actor->unk6A == 1) {
            f_SetAnemoneAnimationAndTrackedPart(actor, 3, 4, 3);
            actor->step++;
        }
        break;
    case 3:
        v = actor->unk6A;
        if (v == 1) {
            f_SetAnemoneAnimationAndTrackedPart(actor, 4, 8, 3);
            f_SetSeaAnemoneMouthTargetOffset(actor, 2);
            actor->subState = v;
            actor->step = 0;
        }
        break;
    }
}

void f_UpdatePinkSeaAnemoneSprays(u8 *a) {
    SV3 v;
    SV3 w;
    s32 r;
    s16 s;
    s32 k, k3, r1;
    u8 *q;

    switch (a[6]) {
    case 0:
        r = rand() & 0xF;
        if (r < 4) {
            S16_AT(a, 0x40) = 0x3C;
        } else if (r < 0xB) {
            S16_AT(a, 0x40) = 0x5A;
        } else {
            S16_AT(a, 0x40) = 0x96;
        }
        S16_AT(a, 0x42) = 0xA;
        S16_AT(a, 0x70) = S16_AT(a, 0x40);
        f_PlaySoundEffect(0x89, 0, 0);
        f_PlaySoundEffect(0x8A, 0, 0);
        a[6]++;
        break;
    case 1:
        f_UpdateAnemoneTargetRelativeAnimation(a, 0);
        if (--S16_AT(a, 0x42) == 0) {
            v.x = S16_AT(*(u8 **)(a + 0xCC), 0x2C) + S16_AT(a, 0x60) * 2;
            v.y = S16_AT(*(u8 **)(a + 0xCC), 0x30) + S16_AT(a, 0x62) * 2;
            v.z = S16_AT(*(u8 **)(a + 0xCC), 0x34) + S16_AT(a, 0x64) * 2;
            k = U16_AT(a, 0x6C) << 9;
            r1 = rand() & 0x3F;
            k -= 0x1F;
            s = k + r1;
            w.y = -rsin(s) >> 4;
            s = rcos(s) >> 8;
            w.x = (rcos(S16_AT(a, 0x56)) * s) >> 8;
            w.z = (-rsin(S16_AT(a, 0x56)) * s) >> 8;
            w.x *= 32;
            w.y *= 32;
            w.z *= 32;
            q = f_SpawnEnemySprayActor(1, a, &v, &w);
            if (q != NULL) {
                q[0x5E] = a[0x6C];
            }
            S16_AT(a, 0x42) = 4;
        }
        if (!(S16_AT(a, 0x40) & 0x1F)) {
            f_PlaySoundEffect(0x8A, 0, 0);
        }
        if (--S16_AT(a, 0x40) == 0) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0x12, 4, 3);
            a[6]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x6A) == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 1, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        k3 = S16_AT(a, 0x6A);
        if (k3 == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0xF, 0xC, 3);
            a[0x5E] = k3;
            f_SetSeaAnemoneMouthTargetOffset(a, 5);
            S16_AT(a, 0x40) = S16_AT(a, 0x70) + 0x5A;
            a[6]++;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0, 0xC, 3);
            f_SetSeaAnemoneMouthTargetOffset(a, 2);
            a[0x5E] = 0;
            S16_AT(a, 0x6C) = 0xFF;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
}

s16 f_PullCapturedActorTowardAnemonePart();
void f_SpawnAnemoneBurningDregsEffect(Actor *a);
/* Runs the multi-phase anemone interaction/capture sequence, including linked-item handling, animation, event
 * 0x65 startup, and persistent indexed progress.\n\nEvent ownership atlas: starts 0x65 Sea Anemone's Burning
 * Dregs. */
void f_UpdateAnemoneCaptureSequence(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);
    s32 one;

    if (a[0xBF] == 0 && p != NULL && a[0x2B] == 0 && p[0x2B] != 0) {
        *(u8 **)(a + 0x10) = NULL;
        f_SetAnemoneAnimationAndTrackedPart(a, 0, 0xC, 3);
        a[0x5E] = 0;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x62) = 0x3C;
        S16_AT(a, 0x64) = 0;
        a[5] = 0;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        f_UpdateAnemoneTargetRelativeAnimation(a, 1);
        a[6]++;
        break;
    case 1:
        if (S16_AT(a, 0x6A) == 1) {
            a[6]++;
        }
    case 2:
        if (a[0x2B] != 0) {
            a[6] = 3;
            a[0x5E]++;
        }
        break;
    case 3:
        if (f_PullCapturedActorTowardAnemonePart(a) != 0) {
            a[0] = 3;
            S16_AT(a, 0x72) = 1;
            if (S16_AT(a, 0x6C) < 3) {
                f_SetAnemoneAnimationAndTrackedPart(a, 0x10, 4, 3);
            } else {
                f_SetAnemoneAnimationAndTrackedPart(a, 0x11, 4, 3);
            }
            S16_AT(a, 0x40) = 4;
            a[6]++;
        }
        break;
    case 4:
        if (S16_AT(a, 0x6A) == 1 && --S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 9;
            f_SetAnemoneAnimationAndTrackedPart(a, 0x12, 2, 3);
            a[6]++;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x40) == 0) {
            a[0xBF] = 1;
            S16_AT(a, 0x72) = 0;
            p[4] = 3;
            *(u8 **)(a + 0x10) = NULL;
            f_PlaySoundEffect(8, 0x12, 0);
        }
        if (S16_AT(a, 0x6A) == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0x13, 0, 3);
            a[6]++;
        }
        break;
    case 6:
        if ((one = S16_AT(a, 0x6A)) == 1) {
            if (g_InteriorTransitionGate == 0) {
                f_SetAnemoneAnimationAndTrackedPart(a, 0xA, 4, 3);
                if (f_StartEvent(0x65) >= 0) {
                    g_GameState.pad1[0x17B] |= one << (a[3] * 2);
                    a[0] = one;
                    a[3] |= 0x80;
                }
                f_SpawnAnemoneBurningDregsEffect(a);
                a[6]++;
            } else {
                f_SetAnemoneAnimationAndTrackedPart(a, 0, 0x10, 3);
                S16_AT(a, 0x62) = 0x3C;
                S16_AT(a, 0x60) = 0;
                S16_AT(a, 0x64) = 0;
                S16_AT(a, 0x6C) = 0xFF;
                a[0x5E] = 0;
                a[0x2B] = 0;
                a[0xBF] = 0;
                a[5] = 0;
                a[6] = 0;
            }
        }
        break;
    }
}

extern u8 D_8013616C[];
/* Classifies the vertical angle from the Anemone to Tomba or its linked target into animation bands, starts
 * the corresponding blended animation when the band changes, and returns whether a change occurred. */
s32 f_UpdateAnemoneTargetRelativeAnimation(Actor *actor, s32 f) {
    Tomba *tomba;
    s16 dx, dz, dy;
    s16 d, e;
    s32 ang;

    if (f == 0) {
        tomba = g_Tomba;
    } else {
        tomba = actor->linked;
    }
    dx = actor->x - tomba->x;
    dz = actor->z - tomba->z;
    dy = actor->y - tomba->y;
    d = SquareRoot0(dx * dx + dz * dz);
    e = d;
    if (f_TestWrappedAngleSide(actor->rotY, -ratan2(dz, dx) & 0xFFF, 1) != 0) {
        e = -d;
    }
    ang = (ratan2(dy, e) + 0x100) & 0xFFF;
    if (ang > 0xC00) {
        ang = 0;
    } else if (ang > 0x900) {
        ang = 0x900;
    }
    ang >>= 9;
    if (actor->unk6C == ang) {
        return 0;
    }
    f_SetAnemoneAnimationAndTrackedPart(actor, D_8013616C[ang], 8, 3);
    f_SetSeaAnemoneMouthTargetOffset(actor, (s16)ang);
    return 1;
}

void f_UpdatePinkSeaAnemoneKnockedAway(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->behaviour = 0;
        f_SetAnemoneAnimationAndTrackedPart(actor, 9, 0, 3);
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 0) != 0) {
            actor->velX = -rcos(actor->rotY) >> 4;
            actor->velZ = rsin(actor->rotY) >> 4;
        } else {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        actor->step++;
        break;
    case 1:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        f_ResolveActorAreaPlanePosition(actor);
        actor->rotZ += 0x180;
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x46, 0) != 0) {
            if (actor->active != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(POS(actor));
            }
            actor->state = 3;
        } else {
            actor->velY += 0x30;
            if (actor->velY > 0x1000) {
                actor->velY = 0x1000;
            }
        }
        break;
    }
}

s32 f_TestSeaAnemoneTargetRange(Actor *actor) {
    u8 *e = actor->linked;
    s16 dy, dx, dz;

    if (e != NULL) {
        if (e[0x2B] != 0) {
            AS_PTR(actor->linked) = NULL;
            actor->scriptArg1 = 0;
            return 0;
        }
    } else {
        actor->scriptArg1 = 0;
    }
    switch (actor->scriptArg1) {
    case 0:
        e = f_FindSeaAnemoneCaptureTargetActor();
        if (e == NULL) {
            return 0;
        }
        AS_PTR(actor->linked) = e;
        dy = actor->y - (s16)(S16_AT(e, 0x32) - 0x46);
        if (actor->unk6E < (u16)dy) {
            goto fail;
        }
        dx = actor->x - S16_AT(e, 0x2E);
        dz = actor->z - S16_AT(e, 0x36);
        if (e[0x46] == 8) {
            if (dx * dx + dz * dz > 40000) {
                goto fail;
            }
            if (dy < 0x385) {
                return 1;
            }
            actor->scriptArg1++;
            goto ret0;
        }
        if (dy < 0x2A9 && f_TestWrappedAngleSide(S16_AT(e, 0x56), (s16)-ratan2(dz, dx), 1) != 0) {
            if (dx * dx + dz * dz <= 0x9C400) {
                return 1;
            }
            actor->scriptArg1 = 2;
            return 0;
        }
    fail:
        actor->scriptArg1 = -1;
        return 0;
    case 1:
        if ((s16)(actor->y - (s16)(S16_AT(e, 0x32) - 0x46)) >= 0x385) {
            return 0;
        }
        actor->scriptArg1 = 0;
        return 1;
    case 2:
        dx = actor->x - S16_AT(e, 0x2E);
        dz = actor->z - S16_AT(e, 0x36);
        if (dx * dx + dz * dz <= 0x9C400) {
            actor->scriptArg1 = 0;
            return 1;
        }
        return 0;
    }
ret0:
    return 0;
}

/* Moves the Anemone's linked actor toward a position derived from one Anemone model part and stored offsets.
 * It updates linked-actor transforms and shrinks its scale until the target is within 0x32 units, then
 * returns true. */
s16 f_PullCapturedActorTowardAnemonePart(Actor *actor)
{
    u8 *c = actor->parts[3];
    Actor *b = actor->linked;
    s16 dx = (U16_AT(c, 0x2C) + AS_U16(actor->unk60)) - AS_U16(b->x);
    s16 dy = (U16_AT(c, 0x30) + AS_U16(actor->unk62)) - AS_U16(b->y);
    s16 dz = (U16_AT(c, 0x34) + AS_U16(actor->unk64)) - AS_U16(b->z);
    s16 d = SquareRoot0(dx * dx + dy * dy + dz * dz);
    s32 vx, vy, vz;

    if (d < 0x33) {
        return 1;
    }
    vx = (dx * 8) / d;
    vy = (dy * 8) / d;
    vz = (dz * 8) / d;
    b->x += vx;
    b->y += vy;
    b->z += vz;
    b->rotZ = U16_AT(actor->parts[3], 0xC);
    if (b->subtype & 0x80) {
        f_UpdateActorUnscaledModelTransforms(b);
    } else {
        f_UpdateActorScaledOffsetModelTransforms(b);
    }
    if (AS_U16(b->scaleX) > 0xA00) {
        b->scaleX -= 0x80;
        if (AS_U16(b->scaleX) < 0xA00) {
            b->scaleX = 0xA00;
        }
        b->scaleY = AS_U16(b->scaleX);
        b->scaleZ = AS_U16(b->scaleX);
    }
    return 0;
}

void f_PlaceHeldActorInAnemone(Actor *actor)
{
    Actor *o = actor->linked;
    s32 v;

    v = -rcos(S16_AT(actor->parts[3], 0xC));
    actor->unk62 = (u32)(v * 5) >> 8;
    v = rsin(S16_AT(actor->parts[3], 0xC));
    actor->unk60 = (u32)(v * 5) >> 8;
    actor->unk64 = (-rsin(actor->rotY) * actor->unk60) >> 12;
    actor->unk60 = (rcos(actor->rotY) * actor->unk60) >> 12;
    o->x = U16_AT(actor->parts[3], 0x2C) + actor->unk60 * 4;
    o->y = U16_AT(actor->parts[3], 0x30) + actor->unk62 * 2;
    o->z = U16_AT(actor->parts[3], 0x34) + actor->unk64 * 4;
    o->rotZ = U16_AT(actor->parts[3], 0xC);
    if (o->subtype & 0x80) {
        f_UpdateActorUnscaledModelTransforms(o);
    } else {
        f_UpdateActorScaledOffsetModelTransforms(o);
    }
    if (AS_U16(o->scaleX) > 0xA00) {
        o->scaleX -= 0x80;
        if (AS_U16(o->scaleX) < 0xA00) {
            o->scaleX = 0xA00;
        }
        o->scaleY = AS_U16(o->scaleX);
        o->scaleZ = AS_U16(o->scaleX);
    }
}

void f_UpdateSeaAnemoneMultipartTransforms(u8 *a)
{
    s32 m[8];
    s32 i;


    f_UpdateActorScaledOffsetModelTransforms(a);
    for (i = 0; i < a[9]; i++) {
        if (i >= a[8]) {
            break;
        }
        f_SetIdentityMatrix(m);
        RotMatrix(SLOT9628(i) + 8, m);
        if (*(s16 *)(SLOT9628(i) + 6) == -1) {
            MulMatrix0(a + 0x98, m, SLOT9628(i) + 0x18);
        } else {
            MulMatrix0((((A9628 *)a)->s[*(s16 *)(SLOT9628(i) + 6)]) + 0x18, m, SLOT9628(i) + 0x18);
        }
    }
    for (i = 0; i < a[8]; i++) {
        f_SetScaleMatrix(m, *(s16 *)(SLOT9628(i) + 0x38), *(s16 *)(SLOT9628(i) + 0x3A), *(s16 *)(SLOT9628(i) + 0x3C));
        MulMatrix(SLOT9628(i) + 0x18, m);
    }
}

typedef struct { u8 pad[0x38]; u8 *p38; u8 pad2[0x24]; s16 st[48]; u8 *parts[5]; } Obj;
extern u8 *g_FileTableEntry19;
extern u8 *g_FileTableEntry20;
extern u8 *g_FileTableEntry21;
extern u16 D_80135914[][4];
extern u16 D_8013593C[][4];
extern u16 D_80135964[][4];
void f_RefreshSeaAnemonePoseModelParts(Obj *a, s32 idx)
{
    s16 k = U16_AT(a->p38, 4);
    u8 *base;
    u16 (*t)[4];
    u8 *p;
    s32 i;
    s32 *o;

    s32 m = k & 0xF;
    k = m;
    if (m == a->st[idx]) {
        return;
    }
    switch (m) {
    case 0:
        base = g_FileTableEntry19;
        t = D_80135914;
        o = (s32 *)(base + 4);
        for (i = 0; i < 5; i++) {
            p = a->parts[i];
            U16_AT(p, 6) = t[i][0];
            U16_AT(p, 0) = t[i][1];
            U16_AT(p, 2) = t[i][2];
            U16_AT(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 1:
        base = g_FileTableEntry20;
        t = D_8013593C;
        o = (s32 *)(base + 4);
        for (i = 0; i < 5; i++) {
            p = a->parts[i];
            U16_AT(p, 6) = t[i][0];
            U16_AT(p, 0) = t[i][1];
            U16_AT(p, 2) = t[i][2];
            U16_AT(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 2:
        base = g_FileTableEntry21;
        t = D_80135964;
        o = (s32 *)(base + 4);
        for (i = 0; i < 3; i++) {
            p = a->parts[i];
            U16_AT(p, 6) = t[i][0];
            U16_AT(p, 0) = t[i][1];
            U16_AT(p, 2) = t[i][2];
            U16_AT(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    }
    a->st[idx] = k;
}

s32 f_UpdatePinkSeaAnemoneState1_0_0(Actor *actor) {
    s16 dx, dz;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    if (dx * dx + dz * dz > 0x64000) {
        return 0;
    }
    return (u16)(actor->y - g_TombaY) <= actor->unk6E;
}

typedef struct {
    s16 x, y;
} Pair16;
extern Pair16 D_80136174[];
void f_SetSeaAnemoneMouthTargetOffset(Actor *actor, s16 k) {
    s32 t;

    actor->unk60 = D_80136174[k].x;
    actor->unk62 = D_80136174[k].y;
    actor->unk64 = (-rsin(actor->rotY) * actor->unk60) >> 12;
    t = rcos(actor->rotY) * actor->unk60;
    actor->unk6C = k;
    actor->unk60 = t >> 12;
}

void f_StartAnemoneRewardAnimation(Actor *actor) {
    if (actor->step == 0) {
        actor->behaviour = 0;
        f_SetAnemoneAnimationAndTrackedPart(actor, 0xF, 2, 3);
        f_AddEvilPigRobePower(0x10);
        actor->step++;
    }
}

u8 *f_FindSeaAnemoneCaptureTargetActor(void) {
    Actor *p;

    for (p = g_ActiveWorldActors; p != NULL; p = p->next) {
        if ((U32_AT(p, 0x0) & 0xFF00FF) == 1) {
            return p;
        }
    }
    return NULL;
}

typedef struct {
    u8 pad0[0x38];
    u8 *p38;
    u8 pad3C[0x24];
    s16 h60[0x34];
    u8 *pC8;
} ActorDF;
void f_SetAnemonePartModelByScale(ActorDF *a, s32 i) {
    s32 j = i + 1;
    s16 v;

    f_RefreshSeaAnemonePoseModelParts(a, j);
    if (a->h60[j] != 2) {
        a->h60[i] = 0;
    } else {
        v = *(s16 *)(a->p38 + 4) >> 4;
        if (v != a->h60[i]) {
            f_SetActorPartModel(a->pC8, 0x15, v);
            a->h60[i] = v;
        }
    }
}

typedef struct {
    u8 pad[0x60];
    s16 v[8];
} ArrActor60;
/* Starts an immediate or blended Anemone skeletal animation, updates the selected tracking slot, and swaps
 * the tracked mouth/model part when the animation-frame encoded part index changes. */
void f_SetAnemoneAnimationAndTrackedPart(ArrActor60 *a, s32 k, s32 f, s32 i) {
    s16 n;

    if (f == 0) {
        f_StartActorSkeletalAnimation(a, D_80139FE0, k);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_80139FE0, k, (s16)f);
    }
    f_RefreshSeaAnemonePoseModelParts(a, i + 1);
    if (a->v[i + 1] != 2) {
        a->v[i] = 0;
        return;
    }
    n = (s16)U16_AT(PTR_AT(a, 0x38), 4) >> 4;
    if (n != a->v[i]) {
        f_SetActorPartModel(PTR_AT(a, 0xC8), 0x15, n);
        a->v[i] = n;
    }
}

s16 f_AdvanceAnemoneAnimationWithPart(ActorDF *a, s32 i) {
    s32 r = f_AdvanceActorSkeletalAnimation();
    s32 j = i + 1;
    s16 v;

    f_RefreshSeaAnemonePoseModelParts(a, j);
    if (a->h60[j] != 2) {
        a->h60[i] = 0;
    } else {
        v = *(s16 *)(a->p38 + 4) >> 4;
        if (v != a->h60[i]) {
            f_SetActorPartModel(a->pC8, 0x15, v);
            a->h60[i] = v;
        }
    }
    return r;
}

/* Spawns transient effect 0x201 at the Anemone, links the effect and Anemone bidirectionally, clears the
 * effect phase, and offsets it along the local X axis. The effect is present for already-completed captures
 * and after event 0x65 starts. */
void f_SpawnAnemoneBurningDregsEffect(Actor *actor) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x201, POS(actor), 0);

    if (p != NULL) {
        PTR_AT(p, 0x10) = actor;
        AS_PTR(actor->linked) = p;
        p[7] = 0;
        S16_AT(p, 0x2E) -= 0x30;
    }
}

/* Retires the anemone's linked actor, emits the completion effect, advances indexed anemone progress, and
 * retires the actor. */
void f_CompleteAnemoneCapture(Actor *actor) {
    u8 *p = actor->linked;

    if (p != NULL) {
        p[4] = 3;
        AS_PTR(actor->linked) = NULL;
    }
    f_SpawnAnemoneCaptureQuestPickup(actor);
    f_SpawnTransientEffectAtFixedPosition(0x24, POS(actor), -10);
    g_GameState.pad1[0x17B] += 1 << ((actor->subtype & 0x7F) * 2);
    actor->state = 3;
}

extern u8 D_80135724[];
void f_UpdateMinerAtMineEntrance(AreaPartsOwner *a);
void f_UpdateMinerChainsActor(Actor *a);
void f_UpdatePipeAreaTrolleyNpcActor(Actor *a);
void f_UpdateMinerMineEntranceActor(Actor *actor)
{
    s32 *g = g_FileTable_s32Array;
    s32 k;
    s32 m;

    AS_S32(actor->resource) = g[0xE];
    k = 0xF;
    if (actor->subtype & 0x20) {
        k = 0x10;
    }
    if (actor->subtype & 0x40) {
        m = f_InitializeMultiPartActorModel(actor, k, g[0x19], D_80135724);
    } else {
        m = f_InitializeMultiPartActorModel(actor, k, g[0x18], D_80135724);
    }
    if (m == 0) {
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0xC0;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->height = 0x160;
        actor->hitAngle = 0;
        actor->onGround = 0;
    }
    actor->rotY = 0;
    switch (actor->subtype & 0x1F) {
    case 0:
        actor->callback = f_UpdateMinerAtMineEntrance;
        break;
    case 6:
        actor->callback = f_UpdatePipeAreaTrolleyNpcActor;
        break;
    case 10:
        actor->callback = f_UpdateMinerChainsActor;
        break;
    }
}

extern M2C_UNK D_8013618C;
extern M2C_UNK D_801361B4;
extern M2C_UNK D_801393C0;
void f_UpdateMinerMineEntranceState1(Actor *actor) {
    M2C_UNK *var_a2;
    u8 temp_v1;

    if (f_TestAndQueueActorForRender() != 0) {
        temp_v1 = actor->subState;
        switch (temp_v1) {                          /* irregular */
        case 0:
            if (actor->hitAngle == 3) {
                f_BeginScriptedInteractionAudio(1, 1);
                f_ConfigureScriptActorConversation(1, 0, 0x9A);
                if (g_GameState.pad1[0x247] != 0) {
                    var_a2 = &D_8013618C;
                    if (g_GameState.pad1[0x4C] != 0xFF) {
                        actor->dialogue = 0x11;
                    } else if (!(U16_AT(&g_GameState, 0x5E6) & 4)) {
                        actor->dialogue = 0x12;
                    } else {
                        actor->dialogue = 0x13;
                    }
                } else if (g_GameState.pad1[0x4C] != 0) {
                    var_a2 = &D_8013618C;
                    actor->dialogue = 0x10;
                } else {
                    var_a2 = &D_801361B4;
                }
                f_InitializeActorScript(actor, &D_801393C0, var_a2);
                actor->scriptStatus = 2U;
                actor->subState = (u8) (actor->subState + 1);
            }
            f_AdvanceActorSkeletalAnimation(actor);
            return;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                actor->subState = 0U;
            }
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        }
    }
}

void f_UpdateMinerAtMineEntrance(AreaPartsOwner *a) {
    switch (a->pad[4]) {
    case 0:
        S16_AT(a, 0x56) = 0x400;
        a->pad[0x7B] = 1;
        f_SetActorPartModel(a->parts[a->pad[9] - 1], 0x1A, 4);
        f_StartActorSkeletalAnimation(a, D_801393C0_u8Array, 1);
        a->pad[0x2B] = 0;
        a->pad[4]++;
    case 1:
        f_UpdateMinerMineEntranceState1(a);
        if (a->pad[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a->pad[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800A3E58[];
extern u8 D_801363D4[];
void f_UpdatePipeAreaTrolleyNpcState1_0(Actor *a);
void f_ContinueTrolleyOperatorScript(Actor *a);
/* Lifecycle wrapper for the trolley NPC. Selects scripts and behavior from ticket, light-alloy, Quick the
 * Trolley, Turbo Trolley, and cutscene progress. */
void f_UpdatePipeAreaTrolleyNpcActor(Actor *actor)
{
    u8 *g;
    u32 k;

    switch (actor->state) {
    case 0:
        g = (u8 *)&g_GameState;
        k = g[0x18B];
        if (k >= 3) {
            if (g[0x99] == 0xFF) {
                actor->behaviour = 5;
            } else if (g[0x99] != 0) {
                if (k == 4) {
                    actor->behaviour = k;
                } else {
                    actor->behaviour = 3;
                }
            } else if (g[0x97] == 0xFF) {
                actor->behaviour = 2;
            } else if (k == 4) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 0;
            }
            if (actor->behaviour == 5) {
                f_InitializeActorScript(actor, D_801393C0_u8Array, D_800A3E58);
            } else {
                f_InitializeActorScript(actor, D_801393C0_u8Array, D_801363D4);
            }
            actor->subState = 3;
        } else {
            if (g[0x99] == 0xFF) {
                actor->behaviour = 6;
            } else if (g[0x97] == 0xFF) {
                if (g[0x2A5] == 0) {
                    actor->behaviour = 2;
                } else if (g[0x98] == 0xFF) {
                    if (g[0x99] != 0) {
                        actor->behaviour = 3;
                    } else {
                        actor->behaviour = 4;
                    }
                } else {
                    actor->behaviour = 5;
                }
            } else if (g[0x96] == 0xFF) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 0;
            }
            f_InitializeActorScript(actor, D_801393C0_u8Array, D_800A3D40);
        }
        f_SetActorAnimation(actor, 0, 0);
        actor->rotY = 0x800;
        actor->state++;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->subState) {
        case 0:
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdatePipeAreaTrolleyNpcState1_0(actor);
            break;
        case 1:
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_ContinueTrolleyOperatorScript(actor);
            break;
        case 2:
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateTrolleyOperatorConversation(actor);
            break;
        case 3:
            f_UpdatePipeAreaTrolleyNpcDialogue(actor);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_801365B4[];
extern u8 *D_80136798[];
extern u8 *D_801367B4[];
void f_UpdateTrolleyOperatorConversation(Actor *actor)
{
    u8 *g;

    if (actor->scriptFlags == 0xFF) {
        switch (actor->step) {
        case 0:
            if (actor->behaviour == 0) {
                g = (u8 *)&g_GameState;
                if (g[0x96] == 0xFF) {
                    actor->behaviour++;
                } else if (g[0x28A] != 0) {
                    f_LoadActorScript(actor, D_801365B4);
                    actor->scriptStatus = 1;
                    break;
                } else {
                    f_LoadActorScript(actor, D_800A3E58);
                    actor->scriptStatus = 1;
                }
            }
            actor->subState = 0;
            break;
        case 1:
            f_LoadActorScript(actor, D_80136798[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->step++;
            break;
        case 2:
            f_LoadActorScript(actor, D_801367B4[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->step = 0;
            break;
        }
    }
}

extern s32 D_80136584[];
extern s32 D_80136598[];
extern u8 D_801365AC[];
/* Updates the trolley NPC's progression-sensitive dialogue and moves between scripted trolley phases when each
 * script finishes. */
void f_UpdatePipeAreaTrolleyNpcDialogue(Actor *actor)
{
    u8 *g;

    f_AdvanceActorAnimationAndStoreCompletion(actor);
    switch (actor->step) {
    case 0:
        if (g_TombaZ_s16 < 0x4011) {
            actor->scriptStatus = 1;
            if (actor->behaviour == 5) {
                actor->step = 2;
                break;
            }
            if (actor->behaviour == 1 || actor->behaviour == 4) {
                f_BeginScriptedInteractionAudio(1, 3);
            }
            actor->step++;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptFlags == 0xFF) {
            f_LoadActorScript(actor, D_80136584[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->step = D_801365AC[actor->behaviour];
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptFlags == 0xFF) {
            g = (u8 *)&g_GameState;
            if (g[0x99] == 0xFF) {
                actor->behaviour = 6;
            } else if (g[0x97] == 0xFF) {
                if (g[0x98] == 0xFF) {
                    actor->behaviour = 3;
                } else {
                    actor->behaviour = 5;
                }
            } else {
                actor->behaviour = 1;
            }
            actor->subState = 0;
            D_800BF9FB_u8 = 2;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptFlags == 0xFF) {
            f_LoadActorScript(actor, D_80136598[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->step = 2;
        }
        break;
    }
}

void f_UpdatePipeAreaTrolleyNpcState1_0(Actor *actor) {
    if (actor->hitAngle == 3) {
        f_LoadActorScript(actor, D_800A3D40);
        actor->scriptStatus = 1;
        if (actor->behaviour == 4 || actor->behaviour == 6) {
            f_BeginScriptedInteractionAudio(1, 3);
        } else {
            f_BeginScriptedInteractionAudio(1, 1);
        }
        actor->subState = 1;
    }
}

extern void *D_8013677C[];
extern u8 D_801367D0[];
void f_ContinueTrolleyOperatorScript(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_SetActorAnimationIfChanged(actor, 5, 4);
        f_LoadActorScript(actor, D_8013677C[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->subState = 2;
        actor->step = D_801367D0[actor->behaviour];
    }
}

s32 f_SetTrolleyNpcDialogue4ScriptStep(void *arg0) {
    S8_AT(arg0, 5) = 2;
    S8_AT(arg0, 6) = 2;
    S8_AT(arg0, 0x5E) = 4;
    return 1;
}

extern u8 D_800A3D70[];
extern u8 D_801367D8[];
void f_UpdateMinerChainsActor(Actor *actor)
{
    s32 i;

    switch (actor->state) {
    case 0:
        i = actor->partCount - 1;
        f_SetActorPartModel(*(u8 **)((u8 *)actor + (i << 2) + 0xC0), 0x1A, 3);
        f_InitializeActorScript(actor, D_801393C0_u8Array, D_800A3D70);
        actor->restAnimation = 1;
        f_SetActorAnimation(actor, 1, 0);
        actor->zone = 0x10;
        actor->x = 0x35E8;
        actor->y = -0x1803;
        actor->z = 0x3B60;
        actor->rotY = 0;
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            switch (actor->subState) {
            case 0:
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_800A3D70);
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState++;
                }
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    switch (actor->step) {
                    case 0:
                        f_LoadActorScript(actor, D_801367D8);
                        actor->scriptStatus = 2;
                        actor->step++;
                        break;
                    case 1:
                        actor->subState = 0;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(actor);
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s8 g_TombaZone_s8Array[];
extern M2C_UNK D_80136808;
extern M2C_UNK D_8013687C;
/* Handles Gran's Pull and Open interaction and first bridge-cutscene dialogue before returning to the ambient
 * interaction state. */
void f_UpdateGranPullAndOpenDialogue(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (g_EventPullAndOpen != 0) {
            actor->subState = 1U;
        } else if ((actor->active != 0) && (*((u8 *)g_TombaZone_s8Array) == 0x10) && (*((s16 *)g_TombaZ_s8Array) >= 0x399E) && (f_TryPrepareTombaForInteraction() != 0)) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, &D_8013687C);
            actor->scriptStatus = 2U;
            actor->subState = 2U;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        if (g_GameState.pad1[0x4E] == 0xFF) {
            actor->subState = 0U;
            actor->unkBF = 1;
        } else if ((actor->active != 0) && (actor->hitAngle == 3)) {
            f_BeginScriptedInteractionAudio(1, 1);
            if (g_GameState.pad1[0x17F] & 1) {
                actor->dialogue = 1;
            } else {
                g_GameState.pad1[0x17F] |= 1;
                actor->dialogue = 0;
            }
            f_LoadActorScript(actor, &D_80136808);
            actor->scriptStatus = 2U;
            actor->subState = (u8) (actor->subState + 1);
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 1U;
        }
        actor->active = 1U;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 g_EventRemoveAllTheCappers;
extern u8 D_8013694C[];
extern u8 D_80136974[];
extern u8 D_801369BC[];
extern u8 D_80136A1C[];
/* Runs Gran's end-of-Pipe-Area interaction around the Remove All the Cappers event and records the completed
 * cutscene branch. */
void f_UpdateGranRemoveCappersDialogue(Actor *actor) {
    u8 *p;
    u8 k;

    switch (actor->subState) {
    case 0:
        actor->unk14 = f_SpawnInteractionZoneActor(actor, 0);
        actor->subState++;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0 && g_TombaZone == 0x10 && g_TombaZ >= 0x3A34 && f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_8013694C);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, D_80136974);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    case 3:
        k = actor->scriptStatus;
        if (k == 0xFF) {
            if (g_EventRemoveAllTheCappers == k) {
                actor->flags = 2;
                f_LoadActorScript(actor, D_801369BC);
            } else {
                f_LoadActorScript(actor, D_80136A1C);
            }
            actor->scriptStatus = 2;
            actor->subState++;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    case 4:
        k = actor->scriptStatus;
        if (k == 0xFF) {
            p = actor->unk14;
            if (p != NULL) {
                p[4] = 3;
            }
            if (g_GameState.pad1[0x4D] == k) {
                actor->flags = 2;
                actor->state = 3;
                g_GameState.pad1[0x190] |= 2;
            } else {
                actor->subState = 0;
                actor->unkBF = 2;
            }
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013690C[];
extern u8 D_80136A54[];
extern u8 D_80136A7C[];
/* Runs Gran's alternate post-Pipe-Area dialogue branch and records completion of the end-of-area cutscene. */
void f_UpdateGranPostPipeAreaDialogue(Actor *actor) {
    u8 *p;

    switch (actor->subState) {
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            actor->unk14 = f_SpawnInteractionZoneActor(actor, 0);
            actor->subState = 2;
        }
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_ConfigureScriptActorConversation(1, 0, 0x9A);
            f_LoadActorScript(actor, D_80136A54);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            actor->subState--;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor) != 0 && g_TombaZone == 0x10 && g_TombaZ >= 0x3A34 && f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_8013690C);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 3:
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, D_80136A7C);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    case 4:
        if (actor->scriptStatus == 0xFF) {
            p = actor->unk14;
            if (p != NULL) {
                p[4] = 3;
            }
            actor->state = 3;
            g_GameState.pad1[0x190] |= 2;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_800A3E38[];
extern u8 D_800BFADF;
extern u8 D_80136B58[];
extern u8 D_80136BA8[];
extern u8 D_80136BF8[];
extern u8 D_80136C08[];
void f_UpdateMoleConversation(Actor *actor) {
    GameState *g;

    switch (actor->subState) {
    case 0:
        if (g_TombaZone == 0xA && g_TombaX >= 0x4B64 && f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_80136B58);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            g = &g_GameState;
            if (g->pad1[0x189] == 0x15) {
                g->pad1[0x189] = 0x16;
                f_LoadActorScript(actor, D_80136BA8);
                actor->subState = 2;
            } else if (g->itemCounts[0x2B] == 0) {
                f_LoadActorScript(actor, D_80136BF8);
                actor->subState = 3;
            } else {
                f_LoadActorScript(actor, D_80136C08);
                actor->subState = 4;
            }
            actor->scriptStatus = 2;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFADF == 0) {
                f_LoadActorScript(actor, D_800A3E38);
                actor->subState = 3;
            } else {
                f_LoadActorScript(actor, D_80136C08);
                actor->subState = 4;
            }
            actor->scriptStatus = 2;
        }
        break;
    case 3:
        if (actor->scriptStatus == 0xFF && (g_TombaZone != 0xA || g_TombaX < 0x4B64)) {
            actor->subState = 0;
        }
        break;
    case 4:
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 0;
            actor->unkBF = 1;
        }
        break;
    }
    if (actor->subState == 0) {
        f_TestAndQueueActorForRender(actor);
    } else {
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
    }
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern u8 D_80136CE0[];
extern u8 D_80136DA0[];
extern s32 g_CurrentScriptActor_s8Array;
void f_UpdateGranActor(Actor *actor) {
    u8 *p;
    s32 s = actor->subState;
    s32 t;

    switch (s) {
    case 0:
        if (D_800BF9FA == 0x19) {
            f_LoadActorScript(actor, D_80136CE0);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, D_80136DA0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        p = actor->unk14;
        if (p == NULL) {
            break;
        }
        switch (actor->step) {
        case 0:
            if (actor->x < 0x4877) {
                S16_AT(p, 0x60) = 0;
                p[5] = 1;
                S16_AT(p, 0x48) = S16_AT(p, 0x2E);
                S16_AT(p, 0x4A) = S16_AT(p, 0x32);
                actor->step++;
            }
            break;
        case 1:
            if ((S16_AT(p, 0x4A) += 0x1E) >= -0x1B8C) {
                S16_AT(p, 0x4A) = -0x1B8C;
                S16_AT(p, 0x4C) = 0;
                f_PlaySoundEffectWithPitchOffset(0x98, 0);
                actor->step++;
            }
            break;
        case 2:
            S16_AT(p, 0x4A) = -0x1B8C;
            if (!(++S16_AT(p, 0x4C) & 7)) {
                S16_AT(p, 0x4C) = 0;
                actor->step++;
            } else {
                S16_AT(p, 0x4A) -= rand() & 7;
            }
            break;
        case 3:
            S16_AT(p, 0x4C) += 0x20;
            if ((S16_AT(p, 0x58) += S16_AT(p, 0x4C)) >= 0x400) {
                f_PlaySoundEffectWithPitchOffset(0x98, 0);
                f_StartTombaScriptedAnimation(g_Tomba, 0x80B4, 4);
                f_SetActorAnimationIfChanged(g_CurrentScriptActor_s8Array, 4, 4);
                S16_AT(p, 0x58) = 0x400;
                actor->step++;
            }
            break;
        case 4:
            S16_AT(p, 0x4A) = -0x1B8C;
            if (!(++S16_AT(p, 0x4C) & 7)) {
                g_SpawnedPickup = p;
                actor->subState++;
            } else {
                S16_AT(p, 0x4A) -= rand() & 7;
            }
            break;
        }
        S16_AT(p, 0x2E) = S16_AT(p, 0x48) + ((rsin(S16_AT(p, 0x58)) * 0xC0) >> 12);
        t = ((rcos(S16_AT(p, 0x58)) * 0xC0) >> 12) - 0xC0;
        S16_AT(p, 0x32) = S16_AT(p, 0x4A) - t;
        break;
    case 3:
        if (actor->scriptStatus == 0xFF) {
            actor->state = s;
        }
        break;
    }
    actor->active = 1;
    f_QueueClass2Or9ActorForRender(actor);
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern u8 D_801357A4[];
extern u8 D_800A3CD0[];
u8 *f_SpawnAreaLinkedItemPickupActor();
u8 *f_SpawnPipeAreaQuestSceneryActor(void);
/* Main Gran lifecycle wrapper for the Pull and Open, Remove All the Cappers, and later Pipe Area conversation
 * variants. */
void f_UpdatePipeAreaGranActor(Actor *actor)
{
    u8 *g;
    u8 *q;
    Actor *p;
    s32 t;
    s32 k;
    GameState *gs;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        AS_S32(actor->resource) = S32_AT(g, 0x38);
        if (f_InitializeMultiPartActorModel(actor, 0xF, S32_AT(g, 0x58), D_801357A4) != 0) {
            break;
        }
        q = D_801393C0_u8Array;
        actor->renderKind = 0x40;
        actor->radius = 0xA0;
        actor->width = 0x140;
        actor->heightOffset = 0xE0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->height = 0x180;
        actor->hitAngle = 0;
        actor->onGround = 0;
        f_InitializeActorScript(actor, q, D_800A3CD0);
        /* 0 at her house, 3 at the tower */
        switch (t = actor->subtype) {
        case 0:
            actor->flags = 9;
            actor->zone = 0x10;
            actor->x = 0x35E8;
            actor->y = -0x1803;
            actor->z = 0x3B60;
            k = 2;
            actor->restAnimation = k;
            f_StartActorSkeletalAnimation(actor, q, k);
            gs = &g_GameState;
            /* which conversation comes next */
            if (gs->pad1[0x4E] != 0xFF) {
                actor->unkBF = 0;
            } else if (gs->pad1[0x50] == 0) {
                actor->unkBF = 1;
            } else if (!(gs->pad1[0x190] & 2)) {
                actor->unkBF = k;
            } else {
                /* She is no longer here. */
                actor->state = 3;
            }
            break;
        case 3: /* at the tower, with what she carries */
            p = f_SpawnAreaLinkedItemPickupActor(actor, 0x2C);
            AS_S32(actor->unk14) = (s32)p;
            if (p != NULL) {
                p->mirrored = 0;
                p->unk60 = -0x80;
                p->behaviour = t;
                p->contactSide |= 1;
            }
            /* before or after the machine appears */
            if (D_800BF9FA != 0x18) {
                actor->x = 0x4F59;
                actor->unkBF = 0;
            } else {
                f_SpawnPipeAreaScenePropActorType5(actor);
                ((u8 * (*)())f_SpawnPipeAreaQuestSceneryActor)(actor);
                actor->x = 0x526C;
                actor->unkBF = 1;
            }
            actor->flags = 2;
            actor->zone = 0xA;
            actor->y = -0x1B0C;
            actor->z = 0x2340;
            actor->rotY = 0x800;
            actor->restAnimation = 0;
            f_StartActorSkeletalAnimation(actor, D_801393C0_u8Array, 0);
            break;
        }
        actor->subState = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            /* the conversations */
            switch (actor->unkBF) {
            case 0:
                f_UpdateGranPullAndOpenDialogue(actor);
                break;
            case 1:
                f_UpdateGranRemoveCappersDialogue(actor);
                break;
            case 2:
                f_UpdateGranPostPipeAreaDialogue(actor);
                break;
            }
            break;
        case 3:
            switch (actor->unkBF) {
            case 0:
                f_UpdateMoleConversation(actor);
                break;
            case 1:
                f_UpdateGranActor(actor);
                break;
            }
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnPipeAreaGranActor(Actor *actor, s32 b) {
    u8 *p = f_AllocateActorRecordByType(3, 9, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 22;
    p[0x3] = b;
    VOIDP_AT(p, 0x1C) = f_UpdatePipeAreaGranActor;
    return p;
}

extern u8 g_TombaCutsceneControl;
extern s8 D_800BF9FA_s8;
s32 f_GiveMudballToMoleScriptStep(Actor *actor) {
    switch (actor->interaction) {
    case 0:
        f_RemoveItemWithMessage(0x2B, 1);
        f_StartTombaScriptedAnimation(g_Tomba, 0x72, 4);
        f_SpawnPipeAreaScenePropActorType5(actor);
        actor->interaction++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_StartTombaScriptedAnimation(g_Tomba, 0x73, 4);
            actor->interaction++;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl != 0) {
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            D_800BF9FA_s8 = 0x17;
            f_PlaySoundEffectWithPitchOffset(0x96, 0);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

u8 *f_SpawnPipeAreaQuestSceneryActor(void);
s32 f_PlaceQuestSceneryScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0x72, 4);
        ((void (*)(u8 *))f_SpawnPipeAreaQuestSceneryActor)(a);
        a[0x78]++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_StartTombaScriptedAnimation(g_Tomba, 0x73, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl != 0) {
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            D_800BF9FA_s8 = 0x18;
            f_PlaySoundEffectWithPitchOffset(0x96, 0);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_80137124[];
extern u8 D_80137134[];
extern u8 *f_SpawnAreaLinkedItemPickupActor();
/* Handles interaction with the thirsty miner. Accepts used-item IDs 0x62-0x65, selects the response branch,
 * spawns the linked held/drink actor, and starts the corresponding script. */
void f_HandleThirstyMinerInteraction(Actor *actor)
{
    s8 hit;
    u8 *g;
    Actor *n;
    s32 r;
    s32 v;
    u8 *g2;

    hit = 0;
    switch (actor->hitAngle) {
    case 2:
        if (g_Tomba_appearanceFlags & 0x8200) {
            return;
        }
        g = g_SceneState_u8Array;
        if (g[2] == 1) {
            if (g[3] == 0x63 || g[3] == 0x65 || g[3] == 0x62) {
                hit = 1;
                actor->behaviour = 3;
                actor->radius = 0x50;
                actor->width = 0xA0;
            } else if (g[3] == 0x64) {
                hit = 1;
                actor->behaviour = 2;
                actor->unkBF = 0;
            }
        }
        r = hit;
        if (!r) {
            return;
        }
        g2 = g_SceneState_u8Array;
        g_Tomba_zInt = 0x26AC;
        n = f_SpawnAreaLinkedItemPickupActor(actor, g2[3]);
        PTR_AT(g2, 0x3C) = n;
        if (n != NULL) {
            if (actor->behaviour == 2) {
                actor->unk14 = n;
            }
            n->behaviour = 0;
            S16_AT(n->parts[0], 2) += 0x30;
        }
    case 3:
        if (actor->behaviour & 2) {
            f_LoadActorScript(actor, D_80137134);
        } else {
            f_LoadActorScript(actor, D_80137124);
        }
        actor->scriptStatus = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        actor->subState = 1;
        break;
    }
}

u8 *f_SpawnScriptedPresentationActor();
s32 f_GranThrowsObjectScriptStep(u8 *a) {
    u8 *t = g_SpawnedPickup;
    u8 *e;
    u8 *c;
    s16 s;
    s32 k;

    switch (a[0x78]) {
    case 0:
        a[0x7A] = 1;
        *(u8 **)(a + 0x10) = f_SpawnScriptedPresentationActor(6, 1, 0);
        S16_AT(a, 0x4A) = -0x4000;
        S16_AT(a, 0x50) = 0x400;
        a[0xBF] = 0xFF;
        a[0x78]++;
        break;
    case 1:
        if ((S16_AT(a, 0x4A) += S16_AT(a, 0x50)) >= 0x4000) {
            S16_AT(a, 0x4A) = 0x4000;
            a[0x78]++;
        }
    case 2:
        if (t == NULL) {
            return 0;
        }
        S32_AT(t, 0x30) += S16_AT(a, 0x4A) << 8;
        __asm__ volatile("");
        k = g_FrameCounter;
        S16_AT(t, 0x54) += 0x188;
        if (k & 1) {
            e = f_SpawnTransientEffectAtFixedPosition(8, t + 0x2C, -0xA);
            if (e != NULL) {
                e[0x28] |= 0x80;
                S16_AT(e, 0x2E) += 0x30;
                s = rcos(S16_AT(t, 0x54)) >> 6;
                S16_AT(e, 0x2E) -= s + (s >> 1);
                s = rsin(S16_AT(t, 0x54)) >> 6;
                S16_AT(e, 0x30) -= s + (s >> 1);
            }
        }
        if (S16_AT(t, 0x32) < -0x1770) {
            return 0;
        }
        S16_AT(t, 0x32) = -0x1770;
        e = f_SpawnTransientEffect(0x20, 0);
        if (e != NULL) {
            e[0x28] |= 0x80;
            S16_AT(e, 0x50) = S16_AT(t, 0x2E);
            e += 0x50;
            S16_AT(e, 8) = S16_AT(t, 0x2E);
            S16_AT(e, 2) = S16_AT(t, 0x32) + 0x30;
            s = rcos(S16_AT(t, 0x54)) >> 6;
            S16_AT(e, 2) -= s + (s >> 1);
            S16_AT(e, 0xA) = S16_AT(e, 2) + 0x64;
            S16_AT(e, 4) = S16_AT(t, 0x36);
            s = rsin(S16_AT(t, 0x54)) >> 6;
            S16_AT(e, 4) -= s + (s >> 1);
            S16_AT(e, 0xC) = S16_AT(e, 4) - 0x190;
            f_PlaySoundEffect(7, 0, 0);
        }
        f_SetActorPartModel(*(u8 **)(t + 0xC0), 1, 0);
        S16_AT(a, 0x40) = 0;
        a[0x78]++;
        break;
    case 3:
        if (++S16_AT(a, 0x40) < 0x14) {
            return 0;
        }
        *(s32 *)(a + 0x14) = 0;
        a[0x78]++;
        break;
    case 4:
        c = *(u8 **)(a + 0x10);
        if (c != NULL) {
            if (c[4] != 2) {
                return 0;
            }
            c[4] = 3;
            *(u8 **)(a + 0x10) = NULL;
            return 1;
        }
        break;
    }
    return 0;
}

/* Emits periodic transient effects around the item linked to the thirsty miner, using the linked actor
 * rotation and response mode to distribute particles. */
void f_UpdateThirstyMinerLinkedItemEffects(Actor *actor) {
    u8 *p = actor->unk14;
    u8 *e;
    s16 v;

    if (p != NULL && !(g_FrameCounter & 0xF)) {
        e = f_SpawnTransientEffectAtFixedPosition(0x204, p + 0x2C, -0xA);
        if (e != NULL) {
            e[0x28] |= 0x80;
            S16_AT(e, 0x2E) += 0x30;
            v = rcos(S16_AT(p, 0x54)) >> 6;
            S16_AT(e, 0x2E) -= v + (v >> 1);
            S16_AT(e, 0x2E) -= (actor->unkBF >> 4) & rand();
            v = rsin(S16_AT(p, 0x54)) >> 6;
            S16_AT(e, 0x30) -= v + (v >> 1);
            S16_AT(e, 0x30) -= actor->unkBF & rand();
        }
    }
}

void f_InitializeThirstyMinerActor(Actor *a);
void f_AdvanceThirstyMinerResponseScript(Actor *a);
void f_ReturnThirstyMinerToIdleScript(Actor *a);
/* Main thirsty-miner lifecycle wrapper. Dispatches item acceptance, response-script transitions, linked-item
 * effects, animation, rendering, and cleanup. */
void f_UpdateThirstyMinerActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeThirstyMinerActor(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        switch (actor->subState) {
        case 0:
            f_HandleThirstyMinerInteraction(actor);
            break;
        case 1:
            f_AdvanceThirstyMinerResponseScript(actor);
            break;
        case 2:
            f_ReturnThirstyMinerToIdleScript(actor);
            break;
        }
        f_UpdateThirstyMinerLinkedItemEffects(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8013581C[];
extern u8 g_EventImThirsty_u8;
/* Initializes the thirsty miner model, interaction bounds, script state, and idle animation according to the
 * I'm Thirsty event state. */
void f_InitializeThirstyMinerActor(Actor *actor) {
    u8 *g = g_FileTable_u8Array;

    AS_S32(actor->resource) = S32_AT(g, 0x38);
    if (f_InitializeMultiPartActorModel(actor, 0xF, S32_AT(g, 0x3C), D_8013581C) != 0) {
        return;
    }
    f_InitializeActorScript(actor, D_801393C0_u8Array, D_80137124);
    if (g_EventImThirsty_u8 == 0xFF) {
        actor->behaviour = 1;
        f_SetActorAnimation(actor, 0, 0);
    } else {
        actor->behaviour = 0;
        f_SetActorAnimation(actor, 0xD, 0);
    }
    actor->rotY = 0x800;
    actor->flags = 9;
    actor->radius = 0xB4;
    actor->width = 0x168;
    actor->heightOffset = 0x78;
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->renderKind = 0;
    actor->height = 0xF0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    AS_S32(actor->unk14) = 0;
    actor->state++;
}

extern void *D_80137114[];
/* After the first interaction script finishes, loads the response selected by the accepted-item mode and
 * advances the miner to the final response phase. */
void f_AdvanceThirstyMinerResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_80137114[actor->behaviour]);
        actor->subState = 2;
        actor->scriptStatus = 1;
    }
}

extern u8 D_800A3E28[];
/* Returns the thirsty miner from a completed response to the appropriate idle script and normal interaction
 * phase. */
void f_ReturnThirstyMinerToIdleScript(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0 ... 1:
            f_LoadActorScript(actor, D_800A3E38);
            break;
        case 2 ... 3:
            actor->behaviour -= 2;
            f_LoadActorScript(actor, D_800A3E28);
            break;
        }
        actor->scriptStatus = 1;
        actor->subState = 0;
    }
}

s32 f_GranHammeringSoundScriptStep(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x40) = 8;
        a[0x78]++;
        break;
    case 1:
        if (a[0x79] != 1) {
            return 0;
        }
        if (!(a[0x5E] & 1)) {
            return 1;
        }
        f_PlaySoundEffect(0x92, (s8)a[0x40], 0);
        S16_AT(a, 0x40)++;
        if (S16_AT(a, 0x40) < 0x10) {
            return 0;
        }
        if (!(a[0x5E] & 1) && g_SpawnedPickup != 0) {
            f_SetActorPartModel(PTR_AT(g_SpawnedPickup, 0xC0), 1, 0);
        }
        return 1;
    default:
        return 0;
    }
    return 0;
}

s32 f_GranLiftObjectScriptStep(Actor *actor)
{
    u8 *p;

    switch (actor->interaction) {
    case 0:
        f_SetActorAnimationIfChanged(actor, 0xD, 8);
        p = g_SpawnedPickup;
        if (p != 0) {
            p[0x5E] = 2;
            S16_AT(p, 0x54) = 0;
            p[5] = 0;
            S16_AT(p, 0x60) = 0x30;
        }
        actor->interaction++;
        break;
    case 1:
        if (actor->animationDone != 2) {
            f_SetActorAnimationIfChanged(actor, 0xE, 4);
            actor->interaction++;
        }
        break;
    case 2:
        if (actor->animationDone != 2) {
            f_SetActorAnimationIfChanged(actor, 0x11, 2);
            actor->interaction++;
        }
        break;
    case 3:
        if (actor->animationDone != 2) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_GetGranObjectChoiceScriptStep(void) {
    if (S16_AT(g_SpawnedPickup, 0x68) == 0x62) {
        return 3;
    }
    return 2;
}

extern u8 D_80137214_u8Array[];
s32 f_ClampCapperToWalkRange(Actor *actor)
{
    u8 *t = D_80137214_u8Array;
    u8 *l = t + actor->scriptArg1 * 6;
    s32 v;
    s32 w;

    if (l[4] == 0) {
        v = actor->x;
        if (v < S16_AT(l, 0)) {
            actor->x = U16_AT(l, 0);
            return 1;
        }
        if (S16_AT(l, 2) < v) {
            actor->x = U16_AT(l, 2);
            return 1;
        }
    } else {
        w = actor->z;
        if (w < S16_AT(l, 0)) {
            actor->z = U16_AT(l, 0);
            return 1;
        }
        if (S16_AT(l, 2) < w) {
            actor->z = U16_AT(l, 2);
            return 1;
        }
    }
    return 0;
}

typedef struct { s16 x, y, z; } V3_08b4;
extern V3_08b4 D_80137174[];
extern V3_08b4 D_801371A4[];
extern V3_08b4 D_801371D4[];
extern V3_08b4 D_801371F4[];
void f_UpdateCapperSquashAnimation(Actor *actor)
{
    V3_08b4 *v1, *v2, *v3, *v4;
    V3_08b4 *t1, *t2, *t3, *t4;
    s16 i;
    s32 k;

    switch (actor->subtype) {
    case 0:
        t1 = D_80137174;
        v1 = &t1[(actor->unk0E & 0xE) >> 1];
        S16_AT(AS_S32(actor->parts[0]), 0x38) = v1->x;
        S16_AT(AS_S32(actor->parts[0]), 0x3A) = v1->y;
        S16_AT(AS_S32(actor->parts[0]), 0x3C) = v1->z;
        actor->heightOffset = 0x3C;
        actor->height = 0x3C;
        actor->unk0E++;
        break;
    case 1:
        i = actor->unk0E >> 2;
        if (i >= 4) {
            i = 4;
        }
        t2 = D_801371D4;
        v2 = &t2[i];
        S16_AT(AS_S32(actor->parts[0]), 0x38) = v2->x;
        S16_AT(AS_S32(actor->parts[0]), 0x3A) = v2->y;
        S16_AT(AS_S32(actor->parts[0]), 0x3C) = v2->z;
        actor->unk0E++;
        if (actor->behaviour == 1) {
            actor->heightOffset = actor->unk0E * 26 + 0x3C;
            actor->height = actor->unk0E * 26 + 0x3C;
        } else {
            actor->heightOffset = actor->unk0E * 6 + 0x3C;
            actor->height = actor->unk0E * 6 + 0x3C;
        }
        if (actor->unk0E >= 0x14) {
            actor->subtype = 2;
            actor->unk0E = 0;
            if (actor->behaviour == 1) {
                actor->heightOffset = 0x244;
                actor->height = 0x244;
            } else {
                actor->heightOffset = 0xB4;
                actor->height = 0xB4;
            }
        }
        break;
    case 2:
        t3 = D_801371A4;
        v3 = &t3[(actor->unk0E & 0xE) >> 1];
        S16_AT(AS_S32(actor->parts[0]), 0x38) = v3->x;
        S16_AT(AS_S32(actor->parts[0]), 0x3A) = v3->y;
        S16_AT(AS_S32(actor->parts[0]), 0x3C) = v3->z;
        actor->unk0E++;
        if (actor->behaviour == 1) {
            k = 0x244;
            actor->heightOffset = k;
            actor->height = k;
        } else {
            actor->heightOffset = 0xB4;
            actor->height = 0xB4;
        }
        break;
    case 3:
        i = actor->unk0E >> 2;
        if (i >= 4) {
            i = 4;
        }
        t4 = D_801371F4;
        v4 = &t4[i];
        S16_AT(AS_S32(actor->parts[0]), 0x38) = v4->x;
        S16_AT(AS_S32(actor->parts[0]), 0x3A) = v4->y;
        S16_AT(AS_S32(actor->parts[0]), 0x3C) = v4->z;
        actor->unk0E++;
        if (actor->behaviour == 1) {
            actor->heightOffset = 0x244 - actor->unk0E * 26;
            actor->height = 0x244 - actor->unk0E * 26;
        } else {
            actor->heightOffset = 0xB4 - actor->unk0E * 6;
            actor->height = 0xB4 - actor->unk0E * 6;
        }
        if (actor->unk0E >= 0x14) {
            actor->unk0E = 0;
            actor->subtype = 0;
            actor->heightOffset = 0x3C;
            actor->height = 0x3C;
        }
        break;
    }
}

extern u8 D_8013722C[];
/* inl_check (f_UpdateCapperState1_4), inlined */
static inline s32 inl_check_0da0(Actor *actor)
{
    s16 dx, dz, dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    dy = g_TombaY - actor->y;
    d = SquareRoot0(dx * dx + dz * dz + dy * dy);
    if (d > 0x7D0 || (u16)(dy + 0x320) >= 0x44D) {
        return 0;
    }
    if (d >= 0x3E9) {
        return 1;
    }
    return 2;
}
void f_UpdateCapperState1_7(Actor *actor)
{
    u8 *n;

    switch (actor->step) {
    case 0:
        f_SpawnCapperHeadEffect(actor);
        actor->step++;
        break;
    case 1:
        if (((g_FrameCounter + (actor->scriptArg1)) & 7) == 0 && inl_check_0da0(actor) != 0) {
            n = (u8 *)(AS_S32(actor->unk14));
            actor->subState = 2;
            actor->step = 0;
            actor->subStep = 0;
            if (n != 0) {
                n[4] = 3;
            }
        }
        break;
    }
    f_UpdateCapperSquashAnimation(actor);
}

void f_PickCapperNextAction(Actor *actor)
{
    if (actor->unkBF != 0 && inl_check_0da0(actor) != 0) {
        if (!(rand() & 1)) {
            actor->subState = 5;
        } else if (actor->unkBF != 0) {
            actor->subState = 5;
        } else {
            actor->subState = 6;
        }
    } else {
        actor->subState = D_8013722C[rand() & 1];
    }
    actor->step = 0;
    actor->subStep = 0;
    f_UpdateCapperSquashAnimation(actor);
}

void f_UpdateCapperLooksAround(u8 *a) {
    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = (rand() & 3) + 2;
        S16_AT(a, 0x58) = 0;
        if (a[0xBE] == 0) {
            S16_AT(a, 0x64) = (S16_AT(a, 0x60) + 0x200) & 0xFFF;
            S16_AT(a, 0x66) = (S16_AT(a, 0x60) - 0x200) & 0xFFF;
            S16_AT(a, 0x68) = S16_AT(a, 0x60) & 0xFFF;
        } else {
            S16_AT(a, 0x64) = (S16_AT(a, 0x60) + 0xA00) & 0xFFF;
            S16_AT(a, 0x66) = (S16_AT(a, 0x60) + 0x600) & 0xFFF;
            S16_AT(a, 0x68) = (S16_AT(a, 0x60) + 0x800) & 0xFFF;
        }
        a[6]++;
        break;
    case 1:
        if (S16_AT(a, 0x64) == (S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x64), S16_AT(a, 0x56), 0x80))) {
            a[6]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x66) == (S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x66), S16_AT(a, 0x56), 0x80))) {
            a[6]++;
        }
        break;
    case 3:
        if (S16_AT(a, 0x68) == (S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x68), S16_AT(a, 0x56), 0x80))) {
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
            } else {
                a[6] = 1;
            }
        }
        break;
    case 4:
        a[5] = 4;
        a[6] = 0;
        a[7] = 0;
        break;
    }
    f_UpdateCapperSquashAnimation(a);
}

extern s16 g_GroundHeight;
extern u8 D_80137234[];
extern u16 D_80137238[];
/* f_IsCapperAtLedge, inlined */
static inline s32 inl_80122CAC(Actor *actor) {
    if (f_ClassifyActorTerrainAlongFacing(actor, (actor->speed >> 8) + 0x20, (actor->velY * actor->speed) >> 16) == 0 &&
        actor->y - g_GroundHeight < -500) {
        return 1;
    }
    if (actor->zone != 0x10) {
        return 0;
    }
    if (actor->z >= 0x36D9) {
        actor->z = 0x36D8;
        return 1;
    }
    return 0;
}
/* f_TurnCapperAround, inlined */
static inline s32 inl_80122D70(Actor *actor) {
    switch (actor->subStep) {
    case 0:
        actor->rotZ = 0;
        if (actor->mirrored == 0) {
            actor->unk64 = (actor->unk60 + 0x800) & 0xFFF;
        } else {
            actor->unk64 = actor->unk60;
        }
        actor->subStep++;
        break;
    case 1:
        actor->rotY = f_StepWrappedAngleToward(actor->unk64, actor->rotY, 0x100);
        if (actor->unk64 == actor->rotY) {
            actor->mirrored = 1 - actor->mirrored;
            return 1;
        }
        break;
    }
    return 0;
}
/* f_SetCapperWalkSpeed, inlined */
static inline void inl_80122F80(Actor *actor, s32 b) {
    if (actor->mirrored == 0) {
        actor->speed = b;
    } else {
        actor->speed = -b;
    }
    f_ApplyActorOrientationToRotation(actor, 0);
}
void f_UpdateCapperCrawls(u8 *a) {
    u16 v;
    u16 w;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = D_80137234[rand() & 3] << 5;
        v = D_80137238[a[0xBF]];
        if (a[0xBE] != 0) {
            v = -v;
        }
        do { S16_AT(a, 0x44) = v; } while (0);
        f_ApplyActorOrientationToRotation(a, 0);
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        f_AdvanceActorAlongVelocity(a, 2);
        f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x80), -0x5A);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        S16_AT(a, 0x32) += 8;
        f_SettleActorOnTerrain(a, 0, 0);
        if (f_ClampCapperToWalkRange(a) != 0) {
            a[6]++;
            break;
        }
        if (inl_80122CAC(a) != 0) {
            a[6]++;
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 3;
        }
        break;
    case 2:
        if (inl_80122D70(a) != 0) {
            w = D_80137238[a[0xBF]];
            if (a[0xBE] == 0) {
                S16_AT(a, 0x44) = w;
            } else {
                S16_AT(a, 0x44) = -w;
            }
            f_ApplyActorOrientationToRotation(a, 0);
            S16_AT(a, 0x42) = 0xF;
            a[6] = 4;
            a[7] = 0;
        }
        break;
    case 3:
        a[5] = 4;
        a[6] = 0;
        a[7] = 0;
        break;
    case 4:
        f_AdvanceActorAlongVelocity(a, 2);
        f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x80), -0x5A);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        S16_AT(a, 0x32) += 8;
        f_SettleActorOnTerrain(a, 0, 0);
        if (--S16_AT(a, 0x42) == 0) {
            a[6] = 1;
        }
        break;
    }
    f_UpdateCapperSquashAnimation(a);
}

/* f_TestCapperFacesTomba, inlined */
static inline s32 inl_80122E3C(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s16 dz = tomba->z - actor->z;
    s16 dx = tomba->x - actor->x;

    return f_TestWrappedAngleSide((s16)ratan2(-dz, dx), actor->unk60, 0);
}
static inline s32 inl_check(Actor *actor)
{
    s16 dx, dz, dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    dy = g_TombaY - actor->y;
    d = SquareRoot0(dx * dx + dz * dz + dy * dy);
    if (d > 0x7D0 || (u16)(dy + 0x320) >= 0x44D) {
        return 0;
    }
    if (d >= 0x3E9) {
        return 1;
    }
    return 2;
}
void f_UpdateCapperState1_4(Actor *actor)
{
    s32 r;

    switch (actor->step) {
    case 0:
        r = inl_check(actor);
        if (r == 1) {
            actor->subState = 5;
            actor->step = 0;
            actor->subStep = 0;
        } else if (r == 2) {
            if (!(rand() & 1)) {
                if (actor->unkBF != 0) {
                    actor->subState = 5;
                } else {
                    actor->subState = 6;
                }
                actor->step = 0;
                actor->subStep = 0;
            } else if (actor->mirrored == inl_80122E3C(actor)) {
                actor->subState = 3;
                actor->step = 0;
                actor->subStep = 0;
            } else {
                actor->step++;
            }
        } else {
            actor->subState = 0;
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    case 1:
        if (inl_80122D70(actor)) {
            actor->subState = 3;
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    }
    f_UpdateCapperSquashAnimation(actor);
}

extern u16 D_8013723C[];
static inline s32 inl_near(Actor *actor) {
    s16 dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dy = g_TombaY - actor->y;
    d = SquareRoot0((s16)(g_TombaX_u16 - actor->x) * (s16)(g_TombaX_u16 - actor->x) +
                      (s16)(*(u16 *)&g_TombaZ_u16 - actor->z) * (s16)(*(u16 *)&g_TombaZ_u16 - actor->z) + dy * dy);
    if (d >= 0x7D1) {
        return 0;
    }
    if ((u16)(dy + 0x320) >= 0x44D) {
        return 0;
    }
    if (d >= 0x3E9) {
        return 1;
    }
    return 2;
}
void f_UpdateCapperState1_5(u8 *a) {
    Tomba *tomba;
    s32 k;
    u16 w;
    s32 r;
    s16 dy;
    u16 d;

    switch (a[6]) {
    case 0:
        tomba = g_Tomba;
        k = a[0xBE];
        if (k != f_TestWrappedAngleSide((s16)ratan2(-(s16)(tomba->z - *(u16 *)(a + 0x36)), (s16)(tomba->x - *(u16 *)(a + 0x2E))), S16_AT(a, 0x60), 0)) {
            a[6] = 3;
            a[7] = 0;
            break;
        }
        w = D_8013723C[a[0xBF]];
        if (a[0xBE] == 0) {
            S16_AT(a, 0x44) = w;
        } else {
            S16_AT(a, 0x44) = -w;
        }
        f_ApplyActorOrientationToRotation(a, 0);
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        f_AdvanceActorAlongVelocity(a, 2);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        S16_AT(a, 0x32) += 8;
        f_SettleActorOnTerrain(a, 0, 0);
        if (f_ClampCapperToWalkRange(a) != 0) {
            a[6]++;
            break;
        }
        if (inl_80122CAC(a) != 0) {
            a[6]++;
            break;
        }
        r = inl_near(a);
        switch (r) {
        case 0:
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            break;
        case 1:
            a[6] = 0;
            break;
        case 2:
            a[5] = 4;
            a[6] = 0;
            a[7] = 0;
            break;
        }
        break;
    case 2:
        if (inl_80122D70(a) != 0) {
            w = D_8013723C[a[0xBF]];
            if (a[0xBE] == 0) {
                S16_AT(a, 0x44) = w;
            } else {
                S16_AT(a, 0x44) = -w;
            }
            f_ApplyActorOrientationToRotation(a, 0);
            S16_AT(a, 0x42) = 0xF;
            a[6] = 4;
            a[7] = 0;
        }
        break;
    case 3:
        if (inl_80122D70(a) != 0) {
            w = D_8013723C[a[0xBF]];
            if (a[0xBE] == 0) {
                S16_AT(a, 0x44) = w;
            } else {
                S16_AT(a, 0x44) = -w;
            }
            f_ApplyActorOrientationToRotation(a, 0);
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 4:
        f_AdvanceActorAlongVelocity(a, 2);
        f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x80), -0x5A);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        S16_AT(a, 0x32) += 8;
        f_SettleActorOnTerrain(a, 0, 0);
        if (--S16_AT(a, 0x42) == 0) {
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
    f_UpdateCapperSquashAnimation(a);
}

/* tools/dispatch.py draft of f_UpdateCapperInhales (a01, 0x3a8 bytes): 4 inlined bodies
 * register maps (body -> here): 
 *   inl_80122E3C (a01:f_TestCapperFacesTomba, cover 1.00, regs 1.00): s0->s1
 *   inl_80122D70 (a01:f_TurnCapperAround, cover 1.00, regs 0.89): v1->v0, s0->s1, s1->s0
 *   inl_80122B78 (a01:f_UpdateCapperState1_6_4, cover 1.00, regs 1.00): t0->s1
 *   inl_80122C08 (a01:f_UpdateCapperState1_6_6, cover 1.00, regs 1.00): a3->s1, t0->a3
 * notes:
 *   f_TurnCapperAround: the target's helper inl_80122D70
 *   inl_80122E3C: replaces 80121BF0-80121C3C
 *   inl_80122D70: replaces 80121C5C-80121CFC
 *   inl_80122B78: replaces 80121D80-80121E00
 *   inl_80122C08: replaces 80121E78-80121F0C
 * next: fix the draft's types and the helper calls' arguments, then
 *   python3 -I tools/ccheck.py THIS.c --prog a01 --func f_UpdateCapperInhales --sbs
 *   python3 -I tools/install_c.py THIS.c --prog a01 */

/* f_UpdateCapperState1_6_4, inlined */
static inline s32 inl_80122B78(Actor *actor) {
    u8 *p = actor->linked;
    s32 r = 0;
    s16 h;

    if (p != NULL) {
        h = S32_AT(p, 0x34) >> 16;
        h += 0x10;
        if (h > 0x200) {
            h = 0x200;
            r = 1;
        }
        actor->scriptCommand = (0xA0 - h) / 2;
        actor->unk6A = h;
        S32_AT(p, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        actor->scriptCommand = -0xB0;
        actor->unk6A = 0x200;
    }
    return r;
}
/* f_UpdateCapperState1_6_6, inlined */
static inline s32 inl_80122C08(Actor *actor) {
    u8 *p;
    s32 r = 0;
    s16 h;
    s16 d;
    s32 y;

    if (actor->linked != NULL) {
        p = actor->linked;
        y = S16_AT(p, 0x36);
        d = y - 0xA0;
        if (abs(d) <= 0x10) {
            h = 0xA0;
            r = 1;
        } else if (d < 0) {
            h = y + 0x10;
        } else {
            h = y - 0x10;
        }
        actor->scriptCommand = (0xA0 - h) / 2;
        actor->unk6A = h;
        S32_AT(p, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        actor->scriptCommand = 0;
        actor->unk6A = 0xA0;
    }
    return r;
}
void f_UpdateCapperInhales(u8 *a)
{
    u8 b;
    s32 r;

    switch (a[6]) {
    case 0:
        b = a[0xBE];
        if (b == inl_80122E3C(a)) {
            a[6] = 2;
        } else {
            a[6] = a[6] + 1;
        }
        a[7] = 0;
        break;
    case 1:
        if (inl_80122D70(a) != 0) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        a[3] = 0;
        S16_AT(a, 0xE) = 0;
        U16_AT(a, 0x40) = 0x1E;
        a[6]++;
        f_PlaySoundEffect(0x93, 0, 0);
        break;
    case 3:
        f_UpdateCapperSquashAnimation(a);
        f_UpdateCapperSquashAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[3] = 1;
            S16_AT(a, 0xE) = 0;
            a[6]++;
        }
        break;
    case 4:
        r = inl_80122B78(a);
        f_UpdateCapperSquashAnimation(a);
        if (a[3] == 2 && r != 0) {
            U16_AT(a, 0x40) = 0x3C;
            a[6]++;
        }
        break;
    case 5:
        f_UpdateCapperSquashAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[3] = 3;
            S16_AT(a, 0xE) = 0;
            a[6]++;
        }
        break;
    case 6:
        r = inl_80122C08(a);
        f_UpdateCapperSquashAnimation(a);
        if (a[3] == 0 && r != 0) {
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void f_UpdateCapperState2_7(Actor *actor)
{
    u8 *n;
    s16 z;
    s32 v;

    switch (actor->step) {
    case 0:
        actor->flags = 3;
        if (AS_S32(actor->linked) == 0) {
            actor->subState = 0;
            break;
        }
        f_SpawnTransientEffectAtFixedPosition(0x24, POS(actor), -0x32);
        actor->behaviour = 2;
        f_ApplyActorOrientationToRotation(actor, 0);
        actor->step++;
        f_PlaySoundEffect(0x93, 0, 0);
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x2D);
        actor->unk0E = 0;
        switch (actor->subtype) {
        case 0:
        case 3:
            actor->unk0E = 0;
            actor->subtype = 1;
            break;
        }
        break;
    case 1:
        n = (u8 *)AS_S32(actor->linked);
        v = S16_AT(n, 0x36);
        z = v - 0x10;
        if (z < 0x41) {
            n[4] = 3;
            z = 0x40;
            AS_S32(actor->linked) = 0;
            actor->unkBF = 1;
            actor->behaviour = 0;
            actor->step++;
        }
        actor->scriptCommand = (0x40 - z) / 2;
        actor->unk6A = z;
        S32_AT(n, 0x34) = (z << 16) + 0x100;
        f_UpdateCapperSquashAnimation(actor);
        break;
    case 2:
        f_UpdateCapperSquashAnimation(actor);
        if (actor->subtype == 2) {
            actor->step++;
        }
        break;
    case 3:
        f_UpdateCapperSquashAnimation(actor);
        actor->hitAngle = 0;
        actor->flags = 1;
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        actor->subStep = 0;
        break;
    }
}

void f_UpdateCapperState2_3(u8 *a)
{
    u8 *n;
    s32 s;
    s32 c;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0xB8) = S16_AT(a, 0xBA) = S16_AT(a, 0xBC) = 0x1000;
        f_ApplyActorOrientationToRotation(a, 0);
        f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x2F);
        S16_AT(a, 0xE) = 0;
        a[3] = 1;
        S16_AT(a, 0xE) = 0;
        n = (u8 *)S32_AT(a, 0x10);
        if (n != 0) {
            n[4] = 3;
            S32_AT(a, 0x10) = 0;
            a[0x5E] = 0;
        }
        S16_AT(a, 0x40) = 0x50;
        S16_AT(a, 0x4A) = -0x3000;
        S16_AT(a, 0x44) = 0xA00;
        a[6]++;
    case 1:
        f_UpdateCapperSquashAnimation(a);
        S16_AT(a, 0x58) -= 0x200;
        S16_AT(a, 0x4A) += 0x200;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        s = (rcos(a[0x2B] << 4) * S16_AT(a, 0x44)) >> 4;
        c = (rsin(a[0x2B] << 4) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += s;
        S32_AT(a, 0x34) -= c;
        f_ResolveActorAreaPlanePositionAndDirection(a);
        if ((S16_AT(a, 0x4A) > 0 && f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) != 0) || --S16_AT(a, 0x40) == 0) {
            f_PlaySoundEffect(0x1B, 0, 0);
            f_SpawnActorImpactEffectPair(a + 0x2C);
            a[4] = 3;
        }
        break;
    }
}

typedef struct { u8 b[6]; } Ent6;
extern Ent6 D_80137214[];
extern u8 D_80137230[];
extern u8 D_800BF841;
static inline void sync_child(Actor *actor) {
    u8 *p = actor->linked;

    if (p != NULL) {
        S16_AT(p, 0x2C) = actor->x;
        S16_AT(p, 0x2E) = actor->y + actor->scriptCommand;
        S16_AT(p, 0x30) = actor->z;
    }
}
/* Lifecycle of a creature that Tomba can ride (a[5] = behaviour): state 1 its own states 0 to 7, state 2
 * what Tomba does to it (1 ridden, 11 frozen into an ice candy, 2 / 3 and 4 / 7 thrown or hit). */
void f_UpdateCapperMainActor(u8 *a)
{
    u8 *p;
    u16 t;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x14) != 0) {
            break;
        }
        S16_AT(a, 0x80) = 0x78;
        S16_AT(a, 0x82) = 0xF0;
        S16_AT(a, 0x84) = 0x3C;
        S16_AT(a, 0x86) = 0x3C;
        S16_AT(a, 0x6A) = 0xA0;
        S16_AT(a, 0xBC) = 0x1000;
        S16_AT(a, 0xBA) = 0x1000;
        S16_AT(a, 0xB8) = 0x1000;
        S16_AT(a, 0x74) = a[3];
        a[4]++;
        a[3] = 0;
        a[0] = 1;
        a[0x29] = 0;
        a[0x2B] = 0;
        S16_AT(a, 0x72) = 0;
        S16_AT(PTR_AT(a, 0xC0), 0xA) = -0x400;
        S16_AT(a, 0xE) = 0;
        f_PlaceActorOnTerrainSurface(a, 0, D_80137214[S16_AT(a, 0x74)].b[5], 0);
        f_ApplyActorOrientationToRotation(a, 1);
        a[0x5E] = 0;
        a[0xBF] = 0;
        S32_AT(a, 0x10) = 0;
        S32_AT(a, 0x14) = 0;
        a[5] = 7;
        a[0x47] = a[0xBE];
        break;
    case 1:
        if (S16_AT(a, 0x74) == 3 && g_Tomba_zone == 0x10) {
            f_MarkAndQueueActorForRenderByClass(a);
        } else {
            f_TestAndQueueActorForRender(a);
        }
        /* On the screen it has an effect attached to it (+0x10); off it the effect goes away. */
        if (a[1] != 0) {
            if (a[0xBF] == 0 && a[0x5E] == 0) {
                p = f_SpawnTransientEffectAtFixedPosition(0x203, 0, 0);
                if (p != NULL) {
                    PTR_AT(p, 0x10) = a;
                    PTR_AT(a, 0x10) = p;
                    S16_AT(p, 0x2C) = S16_AT(a, 0x2E);
                    S16_AT(p, 0x2E) = S16_AT(a, 0x32) + S16_AT(a, 0x72);
                    S16_AT(p, 0x30) = S16_AT(a, 0x36);
                    S32_AT(p, 0x34) = (S16_AT(a, 0x6A) << 16) + 0x100;
                    a[0x5E] = 1;
                } else {
                    S32_AT(a, 0x10) = 0;
                    a[0x5E] = 0;
                }
            }
            f_UpdateActorScaledModelTransforms(a);
        } else if (a[0xBF] == 0 && a[0x5E] != 0 && PTR_AT(a, 0x10) != NULL) {
            PTR_AT(a, 0x10)[4] = 3;
            S32_AT(a, 0x10) = 0;
            a[0x5E] = 0;
        }
        /* a[0x2B]: frames it stands still */
        if (a[0x2B] == 0) {
            switch (a[5]) {
            case 0:
                f_PickCapperNextAction(a);
                break;
            case 1: /* wait a random time, then go */
                switch (a[6]) {
                case 0:
                    f_SpawnCapperHeadEffect(a);
                    S16_AT(a, 0x40) = D_80137230[rand() & 3] << 6;
                    a[6]++;
                    break;
                case 1:
                    if (--S16_AT(a, 0x40) == 0) {
                        a[5] = 2;
                        a[6] = 0;
                        a[7] = 0;
                        if (PTR_AT(a, 0x14) != NULL) {
                            PTR_AT(a, 0x14)[4] = 3;
                        }
                    }
                    break;
                }
                f_UpdateCapperSquashAnimation(a);
                break;
            case 2:
                f_UpdateCapperLooksAround(a);
                break;
            case 3:
                f_UpdateCapperCrawls(a);
                break;
            case 4:
                f_UpdateCapperState1_4(a);
                break;
            case 5:
                f_UpdateCapperState1_5(a);
                break;
            case 6:
                f_UpdateCapperInhales(a);
                break;
            case 7:
                f_UpdateCapperState1_7(a);
                break;
            }
        } else {
            a[0x2B]--;
        }
        sync_child(a);
        a[0x29] = 0;
        break;
    case 2: /* what Tomba is doing to it */
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 5:
        case 6:
        case 8:
            a[0x2B] = 0;
            a[0] = 1;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            break;
        case 1: /* Tomba rides it: it goes where he looks. */
            switch (a[6]) {
            case 0:
                a[0xBE] = f_TestWrappedAngleSide(S16_AT(a, 0x56), S16_AT(a, 0x60), 0);
                f_ApplyActorOrientationToRotation(a, 0);
                a[3] = 2;
                f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x2D);
                S16_AT(a, 0xE) = 0;
                a[6]++;
                f_AddEvilPigRobePower(4);
                S16_AT(a, 0x50) = 0;
            case 1: /* speed +-0x2400 */
                if (g_ScriptedInteractionMode == 0 && D_800BF841 == 0) {
                    if (g_Tomba_facing == 0) {
                        S16_AT(a, 0x44) = 0x2400;
                        a[0xBE] = 0;
                    } else {
                        S16_AT(a, 0x44) = -0x2400;
                        a[0xBE] = 1;
                    }
                    f_ApplyActorOrientationToRotation(a, 0);
                    f_AdvanceActorAlongVelocity(a, 0);
                    if (S16_AT(a, 0x74) == 3 && S16_AT(a, 0x36) >= 0x3B8F) {
                        S16_AT(a, 0x36) = 0x3B8E;
                    }
                    f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x80), -0x5A);
                    f_ResolveActorAreaPlanePositionAndDirection(a);
                    g_Tomba_zone = a[0x2A];
                    S16_AT(a, 0x32) += 8;
                    f_SettleActorOnTerrain(a, 0, 0);
                    /* falling */
                    if (a[0x29] == 0) {
                        S16_AT(a, 0x4A) = 0;
                        S16_AT(a, 0x50) += 0x300;
                        if (S16_AT(a, 0x50) > 0x3000) {
                            S16_AT(a, 0x50) = 0x3000;
                        }
                        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
                    } else {
                        S16_AT(a, 0x50) = 0;
                    }
                }
                f_UpdateCapperSquashAnimation(a);
                t = ((u32)U16_AT(PTR_AT(a, 0xC0), 0x3A) * 25) >> 10;
                S16_AT(a, 0x84) = t;
                S16_AT(a, 0x86) = t;
                break;
            case 2: /* let go: back to its normal model */
                S16_AT(a, 0xBC) = 0x1000;
                S16_AT(a, 0xBA) = 0x1000;
                S16_AT(a, 0xB8) = 0x1000;
                f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x2F);
                S16_AT(a, 0xE) = 0;
                a[6]++;
                break;
            }
            break;
        case 11: /* It becomes an ice candy. */
            if (f_SpawnIceCandyPickup(a, 0, 0) != 0) {
                if (PTR_AT(a, 0x10) != NULL) {
                    PTR_AT(a, 0x10)[4] = 3;
                    S32_AT(a, 0x10) = 0;
                    a[0x5E] = 0;
                }
                a[4] = 3;
                break;
            }
            a[5] = 2;
        case 2:
        case 3:
            f_UpdateCapperState2_3(a);
            break;
        case 4:
        case 7:
            f_UpdateCapperState2_7(a);
            break;
        case 9:
        case 10:
            break;
        }
        a[0x29] = 0;
        if (a[1] != 0) {
            f_UpdateActorScaledModelTransforms(a);
            sync_child(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_SpawnCapperBreathEffect(u8 *a) {
    u8 *p;

    if (a[0xBF] != 0 || a[0x5E] != 0) {
        return;
    }
    p = f_SpawnTransientEffectAtFixedPosition(0x203, 0, 0);
    if (p != NULL) {
        PTR_AT(p, 0x10) = a;
        PTR_AT(a, 0x10) = p;
        S16_AT(p, 0x2C) = S16_AT(a, 0x2E);
        S16_AT(p, 0x2E) = S16_AT(a, 0x32) + S16_AT(a, 0x72);
        S16_AT(p, 0x30) = S16_AT(a, 0x36);
        S32_AT(p, 0x34) = (S16_AT(a, 0x6A) << 16) + 0x100;
        a[0x5E] = 1;
    } else {
        PTR_AT(a, 0x10) = NULL;
        a[0x5E] = 0;
    }
}

void f_MoveCapperBreathEffect(s32 arg0) {
    void *temp_a1;

    temp_a1 = VOIDP_AT(arg0, 0x10);
    if (temp_a1 != NULL) {
        U16_AT(temp_a1, 0x2C) = (u16) U16_AT(arg0, 0x2E);
        S16_AT(temp_a1, 0x2E) = (s16) (U16_AT(arg0, 0x32) + U16_AT(arg0, 0x72));
        U16_AT(temp_a1, 0x30) = (u16) U16_AT(arg0, 0x36);
    }
}

void f_RemoveCapperBreathEffect(s32 arg0)
{
  void *temp_v1;
  ;
  if ((*((void **) (((signed char *) arg0) + 0x10))) != 0)
  {
    *((s8 *) (((signed char *) (*((void **) (((signed char *) arg0) + 0x10)))) + 4)) = 3;
    *((void **) (((signed char *) arg0) + 0x10)) = 0;
    *((s8 *) (((signed char *) arg0) + 0x5E)) = 0;
  }
  return 3;
}

void f_SetCapperModel(void *arg0, M2C_UNK arg1) {
    f_SetActorPartModel(S32_AT(arg0, 0xC0), 0xC, arg1);
    S16_AT(arg0, 0xE) = 0;
}

s32 f_UpdateCapperState1_6_4(u8 *a) {
    u8 *p = PTR_AT(a, 0x10);
    s32 r = 0;
    s16 h;

    if (p != NULL) {
        h = S32_AT(p, 0x34) >> 16;
        h += 0x10;
        if (h > 0x200) {
            h = 0x200;
            r = 1;
        }
        S16_AT(a, 0x72) = (0xA0 - h) / 2;
        S16_AT(a, 0x6A) = h;
        S32_AT(p, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        S16_AT(a, 0x72) = -0xB0;
        S16_AT(a, 0x6A) = 0x200;
    }
    return r;
}

s32 f_UpdateCapperState1_6_6(u8 *a) {
    u8 *p;
    s32 r = 0;
    s16 h;
    s16 d;
    s32 y;

    if (PTR_AT(a, 0x10) != NULL) {
        p = PTR_AT(a, 0x10);
        y = S16_AT(p, 0x36);
        d = y - 0xA0;
        if (abs(d) <= 0x10) {
            h = 0xA0;
            r = 1;
        } else if (d < 0) {
            h = y + 0x10;
        } else {
            h = y - 0x10;
        }
        S16_AT(a, 0x72) = (0xA0 - h) / 2;
        S16_AT(a, 0x6A) = h;
        S32_AT(p, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        S16_AT(a, 0x72) = 0;
        S16_AT(a, 0x6A) = 0xA0;
    }
    return r;
}

s32 f_IsCapperAtLedge(Actor *actor) {
    if (f_ClassifyActorTerrainAlongFacing(actor, (actor->speed >> 8) + 0x20, (actor->velY * actor->speed) >> 16) == 0 &&
        actor->y - g_GroundHeight < -500) {
        return 1;
    }
    if (actor->zone != 0x10) {
        return 0;
    }
    if (actor->z < 0x36D9) {
        return 0;
    }
    actor->z = 0x36D8;
    return 1;
}

s32 f_IsCapperBlockedAhead(Actor *actor) {
    return f_ResolveActorFacingTerrainContact(actor, actor->radius, -0x5A) != 0;
}

s32 f_TurnCapperAround(u8 *a) {
    switch (a[7]) {
    case 0:
        S16_AT(a, 0x58) = 0;
        if (a[0xBE] == 0) {
            S16_AT(a, 0x64) = (U16_AT(a, 0x60) + 0x800) & 0xFFF;
        } else {
            S16_AT(a, 0x64) = U16_AT(a, 0x60);
        }
        a[7]++;
        break;
    case 1:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x64), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x64) == S16_AT(a, 0x56)) {
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_TestCapperFacesTomba(u8 *a) {
    Tomba *tomba = g_Tomba;
    s16 dz = tomba->z - S16_AT(a, 0x36);
    s16 dx = tomba->x - S16_AT(a, 0x2E);

    return f_TestWrappedAngleSide((s16)ratan2(-dz, dx), S16_AT(a, 0x60), 0);
}

s32 f_GetCapperDistanceLevelToTomba(u8 *a)
{
    s16 dx, dz;
    s32 dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - U16_AT(a, 0x2E);
    dz = g_TombaZ_u16 - U16_AT(a, 0x36);
    dy = g_TombaY - U16_AT(a, 0x32);
    d = SquareRoot0(dx * dx + dz * dz + (s16)dy * (s16)dy);
    if (d > 2000) {
        return 0;
    }
    if ((u16)(dy + 0x320) > 0x44C) {
        return 0;
    }
    if (d > 1000) {
        return 1;
    }
    return 2;
}

void f_SetCapperWalkSpeed(Actor *actor, s32 b) {
    if (actor->mirrored == 0) {
        actor->speed = b;
    } else {
        actor->speed = -b;
    }
    f_ApplyActorOrientationToRotation(actor, 0);
}

void f_UpdateCapperWithHeadEffect(u8 *a) {
    u8 *p;

    switch (a[6]) {
    case 0:
        f_SpawnCapperHeadEffect(a);
        S16_AT(a, 0x40) = D_80137230[rand() & 3] << 6;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            p = PTR_AT(a, 0x14);
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
            if (p != NULL) {
                p[4] = 3;
            }
        }
        break;
    }
    f_UpdateCapperSquashAnimation(a);
}

extern u8 D_80137240[];
void f_UpdateMoleTalk(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0) {
            if (a[0x2B] == 3) {
                f_SetActorAnimation(a, 1, 0xC);
                f_BeginScriptedInteractionAudio(1, 1);
                f_LoadActorScript(a, D_80137240);
                a[0x70] = 2;
                a[5]++;
                break;
            }
            switch (a[6]) {
            case 0:
                if (--S16_AT(a, 0x40) < 0) {
                    f_SetActorAnimation(a, 0x12, 4);
                    S16_AT(a, 0x40) = 0;
                    a[6]++;
                }
                break;
            case 1:
                if (S16_AT(a, 0x40) == 0 && U16_AT(PTR_AT(a, 0x38), 4) != 0) {
                    f_PlaySoundEffect(0x31, -3, -0xA);
                    S16_AT(a, 0x40)++;
                }
                if (a[0x79] == 1) {
                    f_SetActorAnimation(a, 1, 4);
                    S16_AT(a, 0x40) = (rand() & 0x1F) + 0x18;
                    a[6] = 0;
                }
                break;
            }
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            a[5]--;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_801372AC[];
extern u8 D_8013735C[];
extern u8 D_801374A4[];
void f_UpdateMoleGranScene(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (g_TombaZ_s16 >= 0x3D54 && f_TryPrepareTombaForInteraction() != 0) {
            if (actor->unk14 != NULL) {
                actor->unk14[4] = 3;
            }
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_801372AC);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, D_8013735C);
            actor->scriptStatus = 2;
            actor->timer = 0;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            if (actor->timer == 0) {
                f_LoadActorScript(actor, D_801374A4);
                actor->scriptStatus = 2;
                actor->timer++;
            } else {
                f_SpawnGranLateSequenceDestructionActor(actor);
                f_SpawnPipeAreaGranActor(actor, 3);
                actor->state = 2;
            }
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern s32 g_FileTableEntry14;
extern s32 g_FileTableEntry23;
extern u8 D_80135894[];
u8 *f_AllocateActorRecordByType();
u8 *f_SpawnInteractionZoneActor(Actor *a, s32 b);
void f_UpdateMoleActor(Actor *actor)
{
    s32 k;
    u8 *p;
    s32 t;

    switch (actor->state) {
    case 0:
        AS_S32(actor->resource) = g_FileTableEntry14;
        f_InitializeActorScript(actor, D_801393C0_u8Array, D_800A3D18);
        if (actor->subtype == 0) {
            k = 0x10;
            actor->restAnimation = 1;
        } else {
            k = 0xF;
            actor->restAnimation = 0;
        }
        if (f_InitializeMultiPartActorModel(actor, k, g_FileTableEntry23, D_80135894) != 0) {
            break;
        }
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x90;
        actor->height = 0xF0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->state++;
        switch (t = actor->subtype) {
        case 0:
            POS_X(actor) = 0x316A0000;
            POS_Y(actor) = 0xEF520000;
            POS_Z(actor) = 0x3D540000;
            actor->zone = 0xF;
            actor->rotY = 0x400;
            actor->timer = 0;
            f_SetActorPartModel(*(s32 *)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0), 1, 0x12);
            break;
        case 1:
            p = f_AllocateActorRecordByType(1, 5, 0);
            if (p == NULL) {
                actor->state = 2;
                break;
            }
            p[2] = 3;
            S16_AT(p, 0x2E) = 0x2FEE;
            S16_AT(p, 0x32) = -0x1068;
            S16_AT(p, 0x36) = 0x3F16;
            *(void **)(p + 0x1C) = f_UpdatePipeAreaQuestPickupActor;
            p[3] = t;
            p[0x28] |= 0x80;
            actor->flags = 2;
            POS_X(actor) = 0x30700000;
            POS_Y(actor) = 0xEF520000;
            POS_Z(actor) = 0x3A340000;
            actor->zone = 0xF;
            actor->rotY = 0xC00;
            AS_S32(actor->unk14) = f_SpawnInteractionZoneActor(actor, 1);
            break;
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateMoleTalk(actor);
            break;
        case 1:
            f_UpdateMoleGranScene(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_WaitForMysterySceneScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        f_SpawnCharlesActor(a, 0);
        D_800BF9EB = 0;
        a[0x78]++;
        break;
    case 1:
        if (D_800BF9EB == 2) {
            return 1;
        }
        break;
    }
    return 0;
}

/* f_AttachSmallFlameToReward, inlined */
static inline void inl_80123A48(Actor *actor) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);

    if (p != NULL) {
        PTR_AT(p, 0x10) = actor;
        p[7] = 0;
    }
    actor->unk14 = p;
    actor->radius = 0x64;
    actor->width = 0xC8;
    actor->heightOffset = 0x100;
    actor->height = 0x100;
    actor->behaviour = 0;
}
/* f_AttachLargeFlameToReward, inlined */
static inline void inl_80123AAC(Actor *actor) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);

    if (p != NULL) {
        PTR_AT(p, 0x10) = actor;
        S16_AT(p, 0x2C) = actor->x;
        S16_AT(p, 0x2E) = actor->y - 0x30;
        S16_AT(p, 0x30) = actor->z;
        p[7] = 2;
    }
    actor->radius = 0xC8;
    actor->width = 0x190;
    actor->heightOffset = 0x2D0;
    actor->unk14 = p;
    actor->height = 0x310;
    actor->behaviour = 0;
}
/* f_UpdatePipeAreaPersistentSceneryRewardState1, inlined */
static inline void inl_80123B40(Actor *actor) {
    u8 temp_v0;
    void *temp_v1;
    void *temp_v1_2;

    temp_v1 = actor->linked;
    actor->x = (u16) U16_AT(temp_v1, 0x2E);
    actor->y = (u16) U16_AT(temp_v1, 0x32);
    actor->z = (u16) U16_AT(temp_v1, 0x36);
    temp_v0 = U8_AT(temp_v1, 1);
    actor->active = temp_v0;
    if (temp_v0 & 0xFF) {
        f_QueueClass2Or9ActorForRender(actor);
    }
    temp_v1_2 = actor->unk14;
    U16_AT(temp_v1_2, 0x2C) = (u16) actor->x;
    S16_AT(temp_v1_2, 0x2E) = (s16) (actor->y - 0x40);
    U16_AT(temp_v1_2, 0x30) = (u16) actor->z;
}
/* Updates several persistent Pipe Area scenery/effect rewards. Completion commits PipeAreaStuff bits 6 or 7,
 * or PipeAreaStuff2 bit 0, according to the placement mode. */
void f_UpdatePipeAreaPersistentSceneryRewardActor(Actor *actor)
{
    u8 *p;
    s32 k;

    switch (actor->state) {
    case 0:
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 9;
        actor->renderKind = 0;
        actor->onGround = 0;
        actor->state++;
        if (g_GameState.area == 1) {
            switch (actor->subtype) {
            case 0:
                inl_80123A48(actor);
                break;
            case 1:
            case 3:
                inl_80123AAC(actor);
                break;
            }
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            inl_80123B40(actor);
            break;
        case 1:
        case 3:
            f_TestAndQueueActorForRender(actor);
            break;
        }
        break;
    case 2:
        switch (actor->subState) {
        case 0:
            actor->flags = 1;
            actor->state = 1;
            actor->subState = 1;
            break;
        case 1:
        case 5:
        case 6:
            break;
        case 2:
        case 3:
        case 4:
        case 7:
            actor->flags = 2;
            actor->state = 3;
            if (actor->subtype == 3) {
                g_GameState.pad1[0x18B] |= 0x40;
            } else if (actor->subtype == 1) {
                g_GameState.pad1[0x18B] |= 0x80;
            } else if (actor->subtype == 0) {
                p = actor->linked;
                p[0] = 1;
                g_GameState.pad1[0x195] |= 1;
            }
            p = actor->unk14;
            if (p != NULL && p[4] < 2) {
                p[4] = 2;
                actor->unk14 = NULL;
            }
            break;
        }
        break;
    case 3:
        p = actor->unk14;
        if (p != NULL && p[4] < 2) {
            p[4] = 2;
        }
        f_DestroyActor(actor);
        break;
    }
}

void f_AttachSmallFlameToReward(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);

    if (p != NULL) {
        PTR_AT(p, 0x10) = a;
        p[7] = 0;
    }
    PTR_AT(a, 0x14) = p;
    S16_AT(a, 0x80) = 0x64;
    S16_AT(a, 0x82) = 0xC8;
    S16_AT(a, 0x84) = 0x100;
    S16_AT(a, 0x86) = 0x100;
    a[0x5E] = 0;
}

void f_AttachLargeFlameToReward(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);

    if (p != NULL) {
        PTR_AT(p, 0x10) = a;
        S16_AT(p, 0x2C) = S16_AT(a, 0x2E);
        S16_AT(p, 0x2E) = S16_AT(a, 0x32) - 0x30;
        S16_AT(p, 0x30) = S16_AT(a, 0x36);
        p[7] = 2;
    }
    S16_AT(a, 0x80) = 0xC8;
    S16_AT(a, 0x82) = 0x190;
    S16_AT(a, 0x84) = 0x2D0;
    PTR_AT(a, 0x14) = p;
    S16_AT(a, 0x86) = 0x310;
    a[0x5E] = 0;
}

void f_UpdatePipeAreaPersistentSceneryRewardState1(void *arg0) {
    u8 temp_v0;
    void *temp_v1;
    void *temp_v1_2;

    temp_v1 = VOIDP_AT(arg0, 0x10);
    U16_AT(arg0, 0x2E) = (u16) U16_AT(temp_v1, 0x2E);
    U16_AT(arg0, 0x32) = (u16) U16_AT(temp_v1, 0x32);
    U16_AT(arg0, 0x36) = (u16) U16_AT(temp_v1, 0x36);
    temp_v0 = U8_AT(temp_v1, 1);
    U8_AT(arg0, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        f_QueueClass2Or9ActorForRender();
    }
    temp_v1_2 = VOIDP_AT(arg0, 0x14);
    U16_AT(temp_v1_2, 0x2C) = (u16) U16_AT(arg0, 0x2E);
    S16_AT(temp_v1_2, 0x2E) = (s16) (U16_AT(arg0, 0x32) - 0x40);
    U16_AT(temp_v1_2, 0x30) = (u16) U16_AT(arg0, 0x36);
}

void f_QueueRenderOnly_80123BD8(void) {
    f_TestAndQueueActorForRender();
}

void f_UpdateSceneryRewardCollected(u8 *a) {
    u8 *p;
    s32 k;

    switch (a[5]) {
    case 0:
        a[0] = 1;
        a[4] = 1;
        a[5] = 1;
        break;
    case 2:
    case 3:
    case 4:
    case 7:
        a[0] = 2;
        a[4] = 3;
        k = a[3];
        if (k == 3) {
            g_GameState.pad1[0x18B] |= 0x40;
        } else if (k == 1) {
            g_GameState.pad1[0x18B] |= 0x80;
        } else if (k == 0) {
            p = *(u8 **)(a + 0x10);
            *p = 1;
            g_GameState.pad1[0x195] |= 1;
        }
        p = *(u8 **)(a + 0x14);
        if (p != NULL && p[4] < 2) {
            p[4] = 2;
            *(u8 **)(a + 0x14) = NULL;
        }
        break;
    case 1:
    case 5:
    case 6:
        break;
    }
}

extern u8 g_PigBallMinifiedPig;
void f_UpdateMinePigDroppedPickup(u8 *a)
{
    switch (a[4]) {
    case 0: {
        s32 t;
        a[4] = 1;
        t = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        S16_AT(a, 0x5C) = 0;
        a[0x5E] = 1;
        a[3] = 2;
        S32_AT(a, 0x3C) = t;
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 10);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        S16_AT(a, 0x80) = 0x1E;
        S16_AT(a, 0x82) = 0x3C;
        S16_AT(a, 0x84) = 0x3C;
        a[0] = 1;
        S16_AT(a, 0x86) = 0x5A;
        S16_AT(a, 0x4A) = 0;
        a[5] = 1;
        a[6] = 2;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x64) = U16_AT(a, 0x32);
        break;
    }
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        f_ResolveActorAreaPlanePosition(a);
        S16_AT(a, 0x32) = U16_AT(a, 0x64) + (rsin(S16_AT(a, 0x4A)) >> 6);
        S16_AT(a, 0x4A) += 0x40;
        f_TestAndQueueActorForRender(a);
        switch (S16_AT(a, 0x60)) {
        case 0:
            if (a[1] == 0) {
                S16_AT(a, 0x60)++;
                S16_AT(a, 0x62) = 0x5A;
            }
            break;
        case 1:
            if (a[1] != 0) {
                S16_AT(a, 0x60) = 0;
            } else if (--S16_AT(a, 0x62) < 0) {
                g_PigBallMinifiedPig = 0;
                a[4] = 3;
            }
            break;
        }
        break;
    case 2:
        switch (a[5]) {
        case 0 ... 1:
            break;
        case 2 ... 3: {
            u8 *g = (u8 *)&g_GameState;
            g[0x164] = 0;
            g[0xC6] |= 4;
            f_AddItemWithMessage(0x41, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
            break;
        }
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateMinePigDroppedPickup();
/* Spawns the temporary Pig Ball pickup at the source actor when Ball to the Pigs bit 0x02 is clear and no Pig
 * Ball actor is already active. Returns nonzero after a successful spawn. */
s32 f_SpawnPigBallPickup(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    Actor *e;

    if (g[0xC6] & 0x4) {
        goto fail;
    }
    if (g[0x164] != 0) {
        return 0;
    }
    e = f_AllocateActor(actor, 0, 2, 0x56);
    if (e == NULL) {
    fail:
        return 0;
    }
    e->callback = f_UpdateMinePigDroppedPickup;
    e->x = actor->x;
    e->y = actor->y;
    e->z = actor->z;
    e->zone = actor->zone;
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, POS(e), -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

extern u8 g_TransitionDirection_u8;
extern u8 D_800BF9FC;
/* While PipeAreaStuff bit 0 is clear, detects Tomba at the entrance, queues resource message 0x34 from bank
 * A, plays the rejection sound, and updates the contact indicator. Once the bit is set it switches the actor
 * into the obstruction-break behavior. */
void f_UpdatePipeAreaObstructedEntrancePrompt(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 v;

    if (D_800BF9FC & 1) {
        a[0x5E] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        return;
    }
    switch (a[5]) {
    case 0:
        if (tomba->zone == a[0x2A] && tomba->subState == 0) {
            S16_AT(a, 0x42) = 8;
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
            f_QueueResourceMessage(0x34, 0x41);
            f_PlaySoundEffect(0x19, 0, 0);
        }
        break;
    case 1:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
            tomba->state = 4;
            tomba->subState = 0x24;
            tomba->step = 0;
            v = a[0x5F];
            g_ScriptedInteractionMode = 0;
            g_TransitionDirection_u8 = v << 4;
        }
        break;
    case 2:
        if (tomba->zone != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
    f_UpdateEntranceContactIndicator(a, 0x48);
}

/* Updates the scratch camera/plane selector during the Pipe Area entrance obstruction break sequence. Its
 * three phases switch between the two saved selectors as Tomba crosses X 0x1C4D and according to facing
 * direction. */
void f_UpdatePipeAreaEntranceBreakCameraPlane(Actor *actor) {
    Tomba *tomba = g_Tomba;

    if (g_TombaX < 0x19B8) {
        return;
    }
    switch (actor->step) {
    case 0:
        if (tomba->x < 0x1C4D) {
            g_ScriptedButtonsHeld = g_ForwardButton;
            actor->step++;
        }
        break;
    case 1:
        if (tomba->x < 0x1C4D) {
            g_ScriptedButtonsHeld = g_ForwardButton;
        } else {
            g_ScriptedButtonsHeld = g_BackwardButton;
            actor->step++;
        }
        break;
    case 2:
        if (tomba->facing != 0) {
            g_ScriptedButtonsHeld = 0;
            actor->step++;
        } else {
            g_ScriptedButtonsHeld = g_BackwardButton;
        }
        break;
    }
}

typedef struct { s16 x, y; } Ofs4250;
extern Ofs4250 D_801375A4[];
/* Runs the five-phase destruction sequence after PipeAreaStuff bit 0 is set: emits eight effects around the
 * obstruction, delays, launches and rotates the model with sound/effect 0x207, removes the model, ends
 * scripted audio, and switches the entrance to ordinary transition behavior. */
void f_RunPipeAreaEntranceObstructionBreakSequence(u8 *a) {
    s16 v[6];
    u8 *p;

    f_UpdatePipeAreaEntranceBreakCameraPlane(a);
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x42) = 0;
        a[5]++;
    case 1:
        if (!(g_FrameCounter & 3)) {
            v[1] = S16_AT(a, 0x2E) + D_801375A4[S16_AT(a, 0x42)].x;
            v[3] = S16_AT(a, 0x32) + D_801375A4[S16_AT(a, 0x42)].y;
            v[5] = S16_AT(a, 0x36) - 0x64;
            f_SpawnTransientEffectAtFixedPosition(0xE, v, -0xA);
            if (++S16_AT(a, 0x42) >= 8) {
                S16_AT(a, 0x42) = 0x1E;
                a[5]++;
            }
        }
        break;
    case 2:
        if (--S16_AT(a, 0x42) == -1) {
            S16_AT(a, 0x52) = -0x60;
            a[5]++;
            f_SpawnTransientEffect(0x207, -0xA);
            f_PlaySoundEffect(0x99, 0, 0);
        }
        break;
    case 3:
        S16_AT(*(u8 **)(a + 0xC0), 8) += 0x10;
        S16_AT(*(u8 **)(a + 0xC0), 4) += S16_AT(a, 0x52);
        if ((S16_AT(a, 0x52) += 4) >= -7) {
            S16_AT(a, 0x52) = -8;
        }
        if (S16_AT(*(u8 **)(a + 0xC0), 4) < -0x240) {
            S16_AT(a, 0x42) = 0x3C;
            S16_AT(a, 0x50) = -0x40;
            a[5]++;
        }
        break;
    case 4:
        S16_AT(*(u8 **)(a + 0xC0), 8) += 0xA0;
        S16_AT(*(u8 **)(a + 0xC0), 2) += S16_AT(a, 0x50);
        S16_AT(*(u8 **)(a + 0xC0), 4) += S16_AT(a, 0x52);
        S16_AT(a, 0x50) += 4;
        if (--S16_AT(a, 0x42) == -1) {
            a[8] = 0;
            a[5]++;
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
        }
        break;
    case 5:
        f_EndScriptedInteractionAudio();
        a[0x5E] = 2;
        a[0xBF] = 0;
        a[5] = 0;
        a[6] = 0;
        break;
    }
}

/* Dispatches the Pipe Area breakable entrance between its obstructed prompt, destruction sequence, and normal
 * interior-door transition. In the normal state it starts letterbox mode on contact, derives transition
 * direction from the mirrored-side flag, and resets after Tomba leaves. */
void f_UpdatePipeAreaBreakableEntrance(Actor *actor)
{
    Tomba *tomba;

    switch (actor->behaviour) {
    case 0:
        f_UpdatePipeAreaObstructedEntrancePrompt(actor);
        break;
    case 1:
        f_RunPipeAreaEntranceObstructionBreakSequence(actor);
        break;
    case 2:
        tomba = g_Tomba;
        switch (actor->subState) {
        case 0:
            if (tomba->zone == actor->zone && tomba->subState == 0) {
                actor->subState = 1;
                g_ScriptedInteractionMode = 2;
            }
            break;
        case 1:
            actor->subState = 2;
            actor->onGround = 1;
            g_TransitionDirection_u8 = (1 - actor->contactSide) << 4;
        case 2:
            if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
                actor->subState++;
            }
            break;
        case 3:
            if (tomba->zone != actor->zone) {
                actor->subState = 0;
            }
            break;
        }
        if (g_TimeStopped == 0) {
            f_UpdateEntranceContactIndicator(actor, 0x48);
        }
        break;
    }
}

#define F(p, o) (*(void (**)())((u8 *)(p) + (o)))
extern u8 D_800E807E_u8;
extern u8 *f_AllocateActor();
void f_UpdateEntranceHintActor();
/* Lowers the Pull and Open entrance obstruction while moving the camera, completes event 0x0B, spawns the
 * associated child effect actor, waits 16 ticks, restores camera/audio state, and advances the entrance to
 * its completed behavior. */
void f_RunPullAndOpenEntranceCompletionSequence(u8 *a)
{
    u8 *g;
    Actor *n;
    s32 x;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x32) -= 0xA;
        g = g_CameraState_u8Array;
        S16_AT(g, 0x6E) -= 7;
        S16_AT(g, 0x3E) -= 0xB;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x8A)) {
            S16_AT(a, 0x32) = U16_AT(a, 0x8A);
            a[5]++;
            g[0x76] = 1;
            f_PlaySoundEffect(0x8B, 0, 0);
        }
        break;
    case 1:
        f_UpdateEvent(0xB);
        n = f_AllocateActor(a, 0, 4, 0x18);
        if (n != NULL) {
            F((u8 *)n, 0x1C) = f_UpdateEntranceHintActor;
            n->subtype = 0;
            x = U16_AT(a, 0x2E);
            n->y = -0x17C0;
            n->x = x - 0x96;
            n->z = U16_AT(a, 0x36);
        }
        S16_AT(a, 0x42) = 0x10;
        a[5]++;
    case 2:
        if (--S16_AT(a, 0x42) == -1) {
            f_EndScriptedInteractionAudio();
            D_800E807E_u8 = 0;
            f_RestorePreviousCameraMode();
            a[0x5E] = 2;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
}

extern u8 D_800BF81E;
static inline s32 step_47c8(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_QueueResourceMessage(0x51, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (actor->onGround == 0 && (g_Tomba_facing & 1) == actor->contactSide) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Handles The Laughing Door entrance. Contact starts event 0x56 and selects status-dependent
 * message/animation phases; a successful branch queues resource message 0x4F and runs the ordinary interior
 * transition, while the refusal branch queues message 0x51 and waits for the interaction to clear. */
void f_UpdateLaughingDoorEntrance(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g = g_SceneState_u8Array;
    u8 f;

    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
        actor->z = 0x3C14;
    } else {
        actor->z = 0x3B81;
    }
    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            f_StartEvent(0x56);
            g_ScriptedInteractionMode = 2;
            f = tomba->statusFlags;
            if (f & 1) {
                actor->subState = 1;
                tomba->subState = 0x38;
                tomba->step = 2;
            } else if (f & 2) {
                actor->subState = 4;
                tomba->subState = 0x39;
                tomba->step = 2;
            } else {
                actor->subState = 5;
            }
        }
        break;
    case 2:
        actor->onGround = 1;
        actor->subState++;
        f_PlaySoundEffect(0x9A, 0, 0);
        f_QueueResourceMessage(0x4F, 0x41);
    case 3:
        if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
            actor->subState = 0;
        }
        break;
    case 1:
    case 4:
        if (g_TombaCutsceneControl != 0) {
            actor->subState++;
        }
        break;
    case 5:
        if (step_47c8(actor) != 0) {
            actor->subState = 0;
        } else if ((tomba->statusFlags & 1) && (tomba->onGround & 0x80) && tomba->forceUpdate == 0) {
            g_ScriptedInteractionMode = 2;
            D_800BF81E = 0;
            actor->subState = 2;
            actor->step = 0;
        }
        break;
    }
}

extern u8 g_EventMythicalTowerOfCourage;
extern s8 g_TransitionDirection;
static inline void inl_gate(Actor *actor, Tomba *tomba) {
    s32 done = 0;
    u16 f;

    switch (actor->animation) {
    case 0:
        if ((actor->unk50 -= 0x10) < -0x300) {
            actor->unk50 = -0x300;
            done = 1;
        }
        break;
    case 1:
        if ((actor->unk50 += 0x10) > 0x300) {
            actor->unk50 = 0x300;
            done = 1;
        }
        break;
    }
    f = g_FrameCounter;
    actor->rotY = actor->unk5A + actor->unk50;
    if ((f & 0xF) == 0) {
        f_PlaySoundEffect(0xD, -0x1D, 0);
    }
    if (done) {
        actor->subState = 2;
        actor->flags = 2;
        actor->timer = 0xF;
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 0;
        g_TransitionDirection = 0;
    }
}
static inline s32 inl_wait(Actor *actor, Tomba *tomba) {
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_QueueResourceMessage(0x42, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (actor->onGround != 0) {
            return 0;
        }
        if ((tomba->facing & 1) != actor->contactSide) {
            return 0;
        }
        actor->step = 0;
        return 1;
    default:
        return 0;
    }
    return 0;
}
/* Opens/closes and eventually enters the Mythical Tower doorway according to event progress, including
 * letterbox, sound, and warp setup. */
void f_UpdateMythicalTowerEntranceTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;

    switch (actor->subState) {
    case 0:
        if (g_EventMythicalTowerOfCourage >= 3) {
            inl_gate(actor, tomba);
        } else if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->subState = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        if (inl_wait(actor, tomba)) {
            actor->subState = 0;
            break;
        }
        if (g_EventMythicalTowerOfCourage >= 3) {
            inl_gate(actor, tomba);
        }
        break;
    case 2:
        do {
            actor->subState = 3;
        } while (0);
        g_GameplayPhase = 1;
        g_SceneState_u8Array[7] = 2;
        g_SceneState_u8Array[0x31] = 1;
        S16_AT(g_SceneState_u8Array, 0x32) = 0x1000;
        break;
    }
}

/* Runs the opened Mythical Tower doorway transition. It closes and mirrors the door when arriving from
 * current-area byte 0x06, waits for usable contact, slides the door leaf to its endpoint with sound, then
 * requests warp destination 0x1000. */
void f_UpdateOpenedMythicalTowerEntranceTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s32 done;
    u16 t;

    switch (actor->subState) {
    case 0:
        if (g_AreaSection == 6) {
            actor->flags = 2;
            actor->subState = 1;
            actor->unk50 = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        if (f_CloseInteriorEntranceDoor(actor) != 0) {
            actor->flags = 1;
            actor->subState++;
            g_AreaSection = 1;
        }
        break;
    case 2:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->subState = 3;
            g_ScriptedInteractionMode = 2;
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0xD0;
        }
        break;
    case 3:
        done = 0;
        switch (actor->animation) {
        case 0:
            actor->unk50 -= 0x10;
            if (actor->unk50 < -0x300) {
                actor->unk50 = -0x300;
                done = 1;
            }
            break;
        case 1:
            actor->unk50 += 0x10;
            if (actor->unk50 > 0x300) {
                actor->unk50 = 0x300;
                done = 1;
            }
            break;
        }
        t = g_FrameCounter;
        actor->rotY = actor->unk5A + actor->unk50;
        if (!(t & 0xF)) {
            f_PlaySoundEffect(0xD, -0x1D, 0);
        }
        if (done) {
            u8 *s;
            actor->subState++;
            g_GameplayPhase = 1;
            s = g_SceneState_u8Array;
            s[0x31] = 1;
            s[7] = 2;
            S16_AT(s, 0x32) = 0x1000;
        }
        break;
    }
}

/* Runs one of the four persistent doors after its g_UnlockedDoors bit is set. On arrival it delays, closes,
 * waits for Tomba to leave, then on renewed contact opens and requests the destination stored at actor offset
 * 0x7A. Modes 7-10 initialize destinations 0x0508, 0x060E, 0x0702, and 0x0814. */
void f_UpdateUnlockedPersistentDoorTransition(u8 *a) {
    u8 one;
    switch (a[5]) {
    case 0:
        if (g_AreaSection == S16_AT(a, 0x7C)) {
            S16_AT(a, 0x40) = 0xF;
            S16_AT(a, 0x50) = 0x400;
            a[5]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            a[0] = 2;
        } else {
            a[5] = 4;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (g_Tomba_zone != a[0x2A]) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 4:
        if (g_Tomba[0x2A] == a[0x2A] && (g_Tomba[5] == 0 || a[0x29] != 0)) {
            a[0] = 2;
            a[5]++;
            g_ScriptedInteractionMode = 2;
            one = 1;
            g_SceneState[0x31] = one;
            g_SceneState[7] = 2;
            S16_AT(g_SceneState, 0x32) = S16_AT(a, 0x7A);
            g_GameplayPhase = 1;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    case 5:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    }
}

/* Handles contact with persistent door modes 7-10 while their corresponding g_UnlockedDoors bit is clear. It
 * freezes/reset Tomba control, queues resource message 0x2B from bank A, plays the rejection sound, and
 * restores the contact state after Tomba leaves. */
void f_UpdateLockedPersistentDoorPrompt(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s32 t;

    switch (actor->subState) {
    case 0:
        if (tomba->zone == actor->zone) {
            if (tomba->subState == 0 || actor->onGround != 0) {
                actor->timer2 = 8;
                actor->subState = 1;
                g_ScriptedInteractionMode = 2;
                f_ResetTombaControlState(tomba);
                tomba->subState = 0;
                tomba->step = 0;
                tomba->subStep = 0;
                f_QueueResourceMessage(0x2B, 0x41);
                f_PlaySoundEffect(0x19, 0, 0);
            }
        }
        break;
    case 1:
        actor->timer2--;
        if (actor->timer2 == -1) {
            actor->subState++;
            tomba->state = 4;
            tomba->subState = 0x24;
            tomba->step = 0;
            t = actor->contactSide;
            g_ScriptedInteractionMode = 0;
            g_TransitionDirection_u8 = t << 4;
        }
        break;
    case 2:
        if (tomba->zone != actor->zone) {
            actor->subState = 0;
        }
        break;
    }
}

/* Runs paired-area door modes 0x0B-0x0D. It identifies the arrival side using the expected current-area byte
 * at offset 0x7C, waits for Tomba to leave and re-enter the contact region, then requests warp mode 3 to the
 * offset-0x7A destination OR 0x0100. The initialized pairs are 0x16 to 0x17, 0x17 to 0x16, and 0x18 to 0x19. */
void f_UpdatePairedAreaDoorTransition(Actor *actor)
{
    Tomba *tomba;
    u8 *w;
    s32 t;

    switch (actor->subState) {
    case 0:
        if (g_AreaSection == actor->unk7C) {
            actor->subState = 1;
            actor->flags = 2;
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        if (g_Tomba_zone != actor->zone) {
            actor->flags = actor->subState++;
        }
        break;
    case 2:
        tomba = g_Tomba;
        if (tomba->zone == actor->zone) {
            if (tomba->subState == 0) {
                w = g_SceneState_u8Array;
                actor->flags = actor->subState++;
                w[0x31] = 3;
                w[7] = 2;
                S16_AT(w, 0x32) = 0x100;
                t = U16_AT(actor, 0x7A);
                g_ScriptedInteractionMode = 2;
                S16_AT(w, 0x32) = t | 0x100;
            }
        }
        break;
    }
}

/* Runs paired-area door mode 0x0E, initialized as current-area byte 0x19 to raw destination 0x18. After the
 * previous warp state clears, it requires weapon-disabled usable contact and no active warp before requesting
 * warp mode 3 to destination 0x0118. */
void f_UpdateContactGatedPairedAreaDoorTransition(Actor *actor)
{
    Tomba *tomba;
    u8 *w;
    s32 t;

    switch (actor->subState) {
    case 0:
        if (g_AreaSection == actor->unk7C) {
            actor->subState = 1;
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            actor->subState++;
        }
        break;
    case 2:
        tomba = g_Tomba;
        if (tomba->forceUpdate != 0) {
            break;
        }
        w = g_SceneState_u8Array;
        if (*(s8 *)(w + 5) == 0 && w[0x31] == 0 && actor->onGround != 0) {
            if (tomba->onGround == 0) {
                break;
            }
            actor->flags = actor->subState++;
            w[0x31] = 3;
            w[7] = 2;
            S16_AT(w, 0x32) = 0x100;
            t = U16_AT(actor, 0x7A);
            g_ScriptedInteractionMode = 2;
            S16_AT(w, 0x32) = t | 0x100;
        }
        break;
    }
}

extern u8 D_800BFA3E;
/* Runs Kainen's door unlock effect once: spawns three impact effects at fixed coordinates, plays sound 0x2D,
 * swaps the door model to 0x48, waits 30 ticks, writes KainenDoorUnlockingStuff = 3, and returns nonzero on
 * completion. */
s32 f_RunKainenDoorUnlockEffect(Actor *actor)
{
    s16 pos[6];
    s32 z[2];

    z[0] = 0;
    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        pos[1] = 0x4C2C;
        pos[3] = -0x7EC;
        pos[5] = 0x1D60;
        f_SpawnImpactTransientEffect(1, pos, -0x10, z);
        pos[1] = 0x4CC8;
        pos[3] = -0x8C3;
        pos[5] = 0x1D97;
        f_SpawnImpactTransientEffect(1, pos, -0x10, z);
        pos[1] = 0x4C22;
        pos[3] = -0x8A3;
        pos[5] = 0x1CD3;
        f_SpawnImpactTransientEffect(1, pos, -0x10, z);
        f_PlaySoundEffect(0x2D, -0x18, -0x28);
        f_SetActorPartModel(actor->parts[0], 0xC, 0x48);
        actor->timer = 0x1E;
        break;
    case 1:
        actor->timer--;
        if (actor->timer == -1) {
            D_800BFA3E = 3;
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

static inline void f125548_start(Actor *actor) {
    actor->timer = 0xF;
    actor->flags = 2;
    actor->unk50 = 0x400;
    actor->subState++;
    f_ApplyInteriorEntranceDoorMirroredYaw(actor);
}
/* Runs Kainen's door after unlocking. Arriving with current-area byte 0x20 closes the mirrored door and
 * rewrites that byte to 0x1F; usable contact then opens the door and requests warp destination 0x0900. */
void f_UpdateUnlockedKainenDoorTransition(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == 0x20) {
            f125548_start(a);
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
            g_AreaSection = 0x1F;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            a[5]++;
            g_ScriptedInteractionMode = 2;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    case 4:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            g = (u8 *)g_SceneState;
            a[5]++;
            g_GameplayPhase = 0;
            g[0x31] = 1;
            g[7] = 2;
            S16_AT(g, 0x32) = 0x900;
        }
        break;
    }
}

/* Dispatches Kainen's door among locked prompt, unlock effect, and unlocked transition states. Before
 * progress 2 it queues resource message 0x34 from bank A; at progress 2 it runs the unlock effect; after
 * progress 3 it uses the 0x0900 transition path. Contact indicator 0x85 is updated in every state. */
void f_UpdateKainenDoorEntrance(Actor *actor)
{
    Tomba *tomba;

    switch (actor->behaviour) {
    case 0:
        if (D_800BFA3E >= 2) {
            actor->behaviour = 1;
            actor->subState = 0;
            actor->step = 0;
            break;
        }
        tomba = g_Tomba;
        switch (actor->subState) {
        case 0:
            if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
                actor->subState = 1;
                f_QueueResourceMessage(0x34, 0x41);
                f_PlaySoundEffect(0x19, 0, 0xF);
            }
            break;
        case 1:
            if (actor->onGround == 0 && (tomba->facing & 1) == actor->contactSide) {
                actor->subState = 0;
            }
            break;
        }
        break;
    case 1:
        if (f_RunKainenDoorUnlockEffect(actor) != 0) {
            actor->behaviour = 2;
            actor->subState = 0;
            actor->step = 0;
        }
        break;
    case 2:
        f_UpdateUnlockedKainenDoorTransition(actor);
        break;
    }
    f_UpdateEntranceContactIndicator(actor, 0x85);
}

typedef struct { s16 x, y, z; u8 b6; u8 pad7; s16 h8, hA; } DoorPt;
extern u8 D_801374C4[];
extern u8 D_801374D4[];
extern DoorPt D_801374E4[];
extern u8 D_800BF9DB;
extern u8 g_Tomba_statusFlags;
void f_UpdateEntranceHintActor();
/* Shared A01 entrance/door lifecycle dispatcher for interiors, Coal Mining Town, Mythical Tower, locked
 * doors, and Kainen's door.\n\nMode map: 0 ordinary interior; 1 breakable Pipe Area entrance; 2 interior
 * transition with contact 0x52; 3 Pull and Open entrance; 4 Laughing Door; 5 status-gated interior; 6
 * Mythical Tower; 7-10 persistent doors gated by g_UnlockedDoors bits 0x02/0x04/0x08/0x10; 0x0B-0x0D
 * paired-area doors; 0x0E contact-gated paired-area door; 0x0F Kainen's door. Actor offsets 0x7A and 0x7C
 * hold raw destination and expected current-area values. */
void f_UpdatePipeAreaEntranceAndDoorActor(Actor *actor)
{
    u8 v;
    u8 *g;
    u8 *g2;
    Tomba *tomba;
    Actor *p;

    switch (actor->state) {
    case 0: /* build the door, then what is particular to each kind */
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_801374C4[actor->subtype]) != 0) {
            break;
        }
        actor->state++;
        actor->poolFlags |= 0x80;
        v = D_801374D4[actor->subtype];
        if (v != 0) {
            actor->zone = v;
            actor->unk60 = D_801374E4[actor->subtype].x - actor->x;
            actor->unk62 = D_801374E4[actor->subtype].y;
            actor->unk64 = D_801374E4[actor->subtype].z - actor->z;
            actor->contactSide = D_801374E4[actor->subtype].b6;
            actor->width = D_801374E4[actor->subtype].h8;
            actor->radius = actor->width / 2;
            {
                s16 t = D_801374E4[actor->subtype].hA;
                actor->flags = 1;
                actor->height = t;
            }
            actor->heightOffset = actor->height / 2;
        }
        actor->onGround = 0;
        actor->unk50 = 0;
        actor->unk5A = actor->rotY;
        switch (actor->subtype) {
        case 1: /* the breakable entrance: already broken? */
            actor->animation = 1;
            if (!(D_800BF9FC & 1)) {
                actor->unkBF = 1;
                actor->behaviour = 0;
            } else {
                actor->unkBF = 0;
                actor->behaviour = 2;
                actor->partFrame = 0;
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 2:
            g = (u8 *)g_SceneState;
            actor->animation = 1;
            actor->unkBF = 0;
            actor->partFrame = 0;
            if (g[0xE] != 0 && g[0xF] == 2) {
                actor->state = 1;
                actor->subState = 0;
                actor->step = 2;
                f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            }
            break;
        case 3:
            actor->unk8A = -0x19C8;
            /* Before Pull and Open! ends the entrance is shut. */
            if (g_EventPullAndOpen != 0xFF) {
                actor->behaviour = 0;
                break;
            }
            actor->behaviour = 2;
            p = f_AllocateActor(actor, 0, 4, 0x18);
            if (p != NULL) {
                p->callback = f_UpdateEntranceHintActor;
                p->subtype = 0;
                p->x = actor->x - 0x96;
                p->y = -0x17C0;
                p->z = actor->z;
            }
            break;
        case 0:
        case 4:
            actor->animation = 1;
            actor->unkBF = 1;
            break;
        case 5:
            actor->unkBF = 1;
            actor->animation = 0;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x4B);
            }
            break;
        case 6:
            actor->animation = 1;
            actor->unkBF = 1;
            if (g_EventMythicalTowerOfCourage == 0) {
                actor->behaviour = 0;
            } else if (g_EventMythicalTowerOfCourage < 3) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 2;
            }
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x4C);
            }
            break;
        case 7: /* The four locked doors: +0x7A = where it leads, +0x7C = the section it is in. */
            actor->animation = 1;
            actor->unkBF = 1;
            actor->unk7C = 0x1B;
            S16_AT(actor, 0x7A) = 0x508;
            break;
        case 8:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->unk7C = 0x1C;
            S16_AT(actor, 0x7A) = 0x60E;
            break;
        case 9:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->unk7C = 0x1D;
            S16_AT(actor, 0x7A) = 0x702;
            break;
        case 10:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->unk7C = 0x1E;
            S16_AT(actor, 0x7A) = 0x814;
            break;
        case 11: /* The doors in pairs have no model of their own. */
            actor->unk7C = 0x16;
            S16_AT(actor, 0x7A) = 0x17;
            S32_AT(actor->parts[0], 0x40) = 0;
            break;
        case 12:
            actor->unk7C = 0x17;
            S16_AT(actor, 0x7A) = 0x16;
            S32_AT(actor->parts[0], 0x40) = 0;
            break;
        case 13:
            actor->unk7C = 0x18;
            S16_AT(actor, 0x7A) = 0x19;
            S32_AT(actor->parts[0], 0x40) = 0;
            break;
        case 14:
            actor->unk7C = 0x19;
            S16_AT(actor, 0x7A) = 0x18;
            S32_AT(actor->parts[0], 0x40) = 0;
            break;
        case 15: /* Kainen's door: open from step 3 on */
            actor->animation = 1;
            actor->unkBF = 1;
            if (D_800BFA3E < 3) {
                actor->behaviour = 0;
                break;
            }
            actor->behaviour = 2;
            f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x48);
            break;
        }
        break;
    case 1:
        g2 = (u8 *)g_SceneState;
        if (g2[0xE] != 0) {
            if (g2[0xF] == actor->subtype) {
                f_QueueClass4ActorForRender(actor);
            }
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        switch (actor->subtype) {
        case 0: /* It locks the controls once Tomba is through, until he is in the other plane. */
            tomba = g_Tomba;
            switch (actor->subState) {
            case 0:
                if (tomba->zone == actor->zone && tomba->subState == 0) {
                    actor->subState = 1;
                    g_ScriptedInteractionMode = 2;
                }
                break;
            case 1:
                actor->subState = 2;
                actor->onGround = 1;
                g_TransitionDirection = (1 - actor->contactSide) << 4;
            case 2:
                if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
                    actor->subState++;
                }
                break;
            case 3:
                if (tomba->zone != actor->zone) {
                    actor->subState = 0;
                }
                break;
            }
            break;
        case 1:
            f_UpdatePipeAreaBreakableEntrance(actor);
            break;
        case 2:
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x52);
            break;
        case 3: /* behaviour: 0 waits for both gates, 1 the opening scene, 2 open */
            switch (actor->behaviour) {
            case 0:
                if (((D_800BF9FD >> 2) & 3) == 3) {
                    actor->behaviour = 1;
                    actor->subState = 0;
                    actor->step = 0;
                    actor->subStep = 0;
                } else {
                    f_UpdateEntranceContactIndicator(actor, 0x4A);
                }
                break;
            case 1:
                f_RunPullAndOpenEntranceCompletionSequence(actor);
                break;
            case 2:
                if (actor->subState == 0) {
                    actor->subState = 1;
                    actor->y = actor->unk8A;
                }
                break;
            }
            break;
        case 4:
            f_UpdateLaughingDoorEntrance(actor);
            break;
        case 5: /* needs a status of Tomba's */
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(actor);
            }
            f_UpdateEntranceContactIndicator(actor, 0x67);
            break;
        case 6: /* behaviour: 0 not there yet, 1 closed, 2 opened */
            switch (actor->behaviour) {
            case 0:
                switch (actor->subState) {
                case 0: /* The tower appears when the event starts. */
                    if (g_EventMythicalTowerOfCourage == 1) {
                        actor->subState = 1;
                        f_SpawnMovingTransientEffectAtFixedPosition(0x20A, POS(actor), -0x20, (u8 *)&actor->rotX);
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                case 1: /* rumbling until it is done */
                    if (g_EventMythicalTowerOfCourage >= 2) {
                        actor->behaviour = 1;
                        actor->subState = 0;
                    }
                    if (!(g_FrameCounter & 0xF)) {
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                }
                actor->active = 0;
                break;
            case 1:
                f_UpdateMythicalTowerEntranceTransition(actor);
                f_UpdateEntranceContactIndicator(actor, 0x6A);
                break;
            case 2:
                f_UpdateOpenedMythicalTowerEntranceTransition(actor);
                f_UpdateEntranceContactIndicator(actor, 0x6A);
                break;
            }
            break;
        case 7: /* The locked doors: one bit each in D_800BF9DB. */
            if (D_800BF9DB & 2) {
                f_UpdateUnlockedPersistentDoorTransition(actor);
            } else {
                f_UpdateLockedPersistentDoorPrompt(actor);
            }
            break;
        case 8:
            if (D_800BF9DB & 4) {
                f_UpdateUnlockedPersistentDoorTransition(actor);
            } else {
                f_UpdateLockedPersistentDoorPrompt(actor);
            }
            break;
        case 9:
            if (D_800BF9DB & 8) {
                f_UpdateUnlockedPersistentDoorTransition(actor);
            } else {
                f_UpdateLockedPersistentDoorPrompt(actor);
            }
            break;
        case 10:
            if (D_800BF9DB & 0x10) {
                f_UpdateUnlockedPersistentDoorTransition(actor);
            } else {
                f_UpdateLockedPersistentDoorPrompt(actor);
            }
            break;
        case 11:
        case 12:
        case 13:
            f_UpdatePairedAreaDoorTransition(actor);
            break;
        case 14:
            f_UpdateContactGatedPairedAreaDoorTransition(actor);
            break;
        case 15:
            f_UpdateKainenDoorEntrance(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSceneryDoorTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 k = actor->subState;

    switch (k) {
    case 0:
        if (tomba->zone == actor->zone && tomba->subState == 0) {
            actor->subState = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        actor->subState = 2;
        actor->onGround = k;
        g_TransitionDirection = (k - actor->contactSide) * 16;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(actor, tomba) != 0) {
            actor->subState++;
        }
        break;
    case 3:
        if (tomba->zone != actor->zone) {
            actor->subState = 0;
        }
        break;
    }
}

void f_UpdateSceneryDoorTransitionWithMarker(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 k = actor->subState;

    switch (k) {
    case 0:
        if (tomba->zone == actor->zone && tomba->subState == 0) {
            actor->subState = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        actor->subState = 2;
        actor->onGround = k;
        g_TransitionDirection = (k - actor->contactSide) * 16;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(actor, tomba) != 0) {
            actor->subState++;
        }
        break;
    case 3:
        if (tomba->zone != actor->zone) {
            actor->subState = 0;
        }
        break;
    }
    if (g_TimeStopped == 0) {
        f_UpdateEntranceContactIndicator(actor, 0x48);
    }
}

void f_UpdateDoorTransitionWithMarker52(Actor *actor) {
    f_UpdateInteriorEntranceDoorTransition();
    f_UpdateEntranceContactIndicator(actor, 0x52);
}

/* Keeps the Coal Mining Town entrance contact prompt active until both opening sequences have completed, then
 * switches the actor to its opened state. */
void f_UpdateCoalMiningTownEntranceContactState(Actor *actor) {
    if (((D_800BF9FD >> 2) & 3) == 3) {
        actor->behaviour = 1;
        actor->subState = 0;
        actor->step = 0;
        actor->subStep = 0;
    } else {
        f_UpdateEntranceContactIndicator(actor, 0x4A);
    }
}

void f_RestoreEntranceHeightOnce(void *arg0) {
    if (U8_AT(arg0, 5) == 0) {
        U8_AT(arg0, 5) = 1U;
        U16_AT(arg0, 0x32) = (u16) U16_AT(arg0, 0x8A);
    }
}

/* Routes the Coal Mining Town entrance among contact, opened-transition, and interior handoff states after
 * both opening-complete bits are set. */
void f_UpdateCoalMiningTownEntranceInteractionState(Actor *actor) {
    switch (actor->behaviour) {
    case 0:
        if (((D_800BF9FD >> 2) & 3) == 3) {
            actor->behaviour = 1;
            actor->subState = 0;
            actor->step = 0;
            actor->subStep = 0;
        } else {
            f_UpdateEntranceContactIndicator(actor, 0x4A);
        }
        break;
    case 1:
        f_RunPullAndOpenEntranceCompletionSequence(actor);
        break;
    case 2:
        if (actor->subState == 0) {
            actor->subState = 1;
            actor->y = actor->unk8A;
        }
        break;
    }
}

void f_UpdateInteriorEntranceIndicator(Actor *actor) {
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition();
    }
    f_UpdateEntranceContactIndicator(actor, 0x67);
}

/* Updates the Mythical Tower entrance's event-driven visual state and forwards active opening/closing
 * behavior to the doorway transition helpers. */
void f_UpdateMythicalTowerEntranceEffect(Actor *actor) {
    switch (actor->behaviour) {
    case 0:
        switch (actor->subState) {
        case 0:
            if (g_EventMythicalTowerOfCourage == 1) {
                actor->subState = 1;
                f_SpawnMovingTransientEffectAtFixedPosition(0x20A, POS(actor), -0x20, (u8 *)&actor->rotX);
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        case 1:
            if (g_EventMythicalTowerOfCourage >= 2) {
                actor->behaviour = 1;
                actor->subState = 0;
            }
            if (!(g_FrameCounter & 0xF)) {
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        }
        actor->active = 0;
        break;
    case 1:
        f_UpdateMythicalTowerEntranceTransition(actor);
        f_UpdateEntranceContactIndicator(actor, 0x6A);
        break;
    case 2:
        f_UpdateOpenedMythicalTowerEntranceTransition(actor);
        f_UpdateEntranceContactIndicator(actor, 0x6A);
        break;
    }
}

extern u8 *f_AllocateActorRecordByType();
void f_UpdateSecondChainPulleyActor(Actor *a);
void f_UpdateSecondBridgeChainAxleActor(Actor *arg0);
void f_UpdatePipeAreaInteractiveSceneryActor();
void f_SpawnChainPulleyAssembly(Actor *a0)
{
    Actor *a = a0;
    u8 *p;
    u8 *q;
    u8 *r;
    u8 *t;

    if (a->variant == 0x13) {
        p = f_AllocateActorRecordByType(2, 4, 0);
        if (p == NULL) {
            return;
        }
        F(p, 0x1C) = f_UpdateSecondChainPulleyActor;
    } else {
        p = f_AllocateActorRecordByType(2, 3, 1);
        if (p == NULL) {
            return;
        }
        F(p, 0x1C) = f_UpdateSecondBridgeChainAxleActor;
    }
    p[2] = a->variant;
    p[3] = a->subtype;
    p[0x47] = 1;
    p[0x2A] = a->zone;
    q = f_AllocateActorRecordByType(1, 4, 0);
    if (q == NULL) {
        return;
    }
    F(q, 0x1C) = f_UpdatePipeAreaInteractiveSceneryActor;
    q[2] = 0x17;
    q[3] = a->subtype;
    q[0x47] = 0;
    q[0x2A] = a->zone;
    r = f_AllocateActorRecordByType(1, 4, 0);
    if (r == NULL) {
        return;
    }
    F(r, 0x1C) = f_UpdatePipeAreaInteractiveSceneryActor;
    r[2] = 0x17;
    r[3] = a->subtype;
    r[0x47] = 1;
    r[0x2A] = a->zone;
    if (a->subtype == 0 || a->subtype == 4) {
        t = f_AllocateActorRecordByType(1, 4, 0);
    } else {
        t = f_AllocateActorRecordByType(1, 3, 1);
    }
    if (t == NULL) {
        return;
    }
    F(t, 0x1C) = f_UpdatePipeAreaInteractiveSceneryActor;
    t[2] = 0x17;
    t[3] = a->subtype;
    t[0x47] = 2;
    t[0x2A] = a->zone;
    AS_PTR(a->linked) = p;
    PTR_AT(p, 0x10) = a;
    a->unk14 = q;
    PTR_AT(p, 0x14) = r;
    PTR_AT(q, 0x10) = a;
    PTR_AT(r, 0x10) = p;
    PTR_AT(t, 0x10) = r;
    PTR_AT(t, 0x14) = q;
    PTR_AT(t, 0x3C) = p;
    PTR_AT(q, 0x14) = r;
    PTR_AT(q, 0x3C) = t;
    PTR_AT(r, 0x14) = q;
    PTR_AT(r, 0x3C) = t;
}

extern u16 g_CameraYaw;
void f_UpdateChainPulleyRotation(Actor *actor)
{
    s16 v;

    v = S16_AT(actor->unk14, 0x4A);
    switch (actor->subState) {
    case 0:
        if (v != 0) {
            actor->linked->behaviour = 2;
            actor->linked->animation = actor->animation;
            actor->subState = 1;
        } else if (actor->behaviour == 2) {
            actor->subState = 2;
        }
        break;
    case 1:
        if (actor->animation == 0) {
            S16_AT(actor->parts[1], 0xC) += v / 62;
        } else {
            S16_AT(actor->parts[1], 0xC) -= v / 62;
        }
        if (v == 0) {
            actor->subState = 0;
            actor->linked->behaviour = 0;
        } else if (v >= 0x1F00) {
            actor->unk60++;
            if (actor->unk60 >= 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                actor->unk60 = 0;
            }
        } else {
            actor->unk60++;
            if (actor->unk60 >= ((0x1F00 - v) >> 7) + 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                actor->unk60 = 0;
            }
        }
        break;
    case 2:
        if (actor->animation == 0) {
            S16_AT(actor->parts[1], 0xC) += v / 62;
        } else {
            S16_AT(actor->parts[1], 0xC) -= v / 62;
        }
        if (actor->behaviour == 0) {
            actor->subState = 0;
        }
        break;
    }
    if ((u32)(actor->subtype - 7) >= 2 || actor->unk47 == 1) {
        if (f_TestAndQueueActorForRenderMode2(actor)) {
            S16_AT(actor->parts[2], 0xA) = -g_CameraYaw - actor->rotY;
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->onGround = 0;
        }
    }
}

typedef struct { u16 a, b, c, d; s16 e; } Row6A80;
extern Row6A80 D_801375C4[];
extern u8 D_801375E4[][2];
void f_InitializeChainPulleyParts(Actor *actor)
{
    s32 i;

    if (actor->subtype == 2) {
        actor->partFrame = 2;
    } else {
        actor->partFrame = 3;
    }
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
        return;
    }
    actor->partCount = actor->partFrame;
    actor->renderMode = 4;
    actor->flags = 1;
    actor->renderKind = 0;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->behaviour = 0;
    actor->animation = 0;
    actor->state++;
    actor->zone = D_801375E4[actor->subtype][0];
    for (i = 0; i < actor->partFrame; i++) {
        PART((u8 *)actor, i) = f_AllocateActorModelPart();
        S16_AT(PART((u8 *)actor, i), 6) = D_801375C4[i].a;
        S16_AT(PART((u8 *)actor, i), 0) = D_801375C4[i].b;
        S16_AT(PART((u8 *)actor, i), 2) = D_801375C4[i].c;
        S16_AT(PART((u8 *)actor, i), 4) = D_801375C4[i].d;
        S16_AT(PART((u8 *)actor, i), 8) = 0;
        S16_AT(PART((u8 *)actor, i), 0xA) = 0;
        S16_AT(PART((u8 *)actor, i), 0xC) = 0;
        f_SetActorPartModel(PART((u8 *)actor, i), 0xC, D_801375C4[i].e);
        if (i == 2) {
            actor->parts[2][0x3F] = 0x40;
        } else {
            PART((u8 *)actor, i)[0x3F] = 0;
        }
    }
    actor->unk60 = 0;
}

extern s16 D_80137600[];
/* f_InitializeChainPulleyActor, inlined */
static inline void inl_80126EB0(Actor *actor) {
    if (actor->subtype == 1) {
        actor->rotY = 0x180;
    } else if (actor->subtype == 2) {
        actor->rotY = 0xB9A;
    } else if (actor->subtype == 3) {
        actor->rotY = 0xA0;
    }
    actor->unk47 = 0;
    f_SpawnChainPulleyAssembly(actor);
    actor->radius = 0x32;
    actor->width = 0x64;
    actor->heightOffset = D_80137600[actor->subtype] + 0x5A;
    actor->height = D_80137600[actor->subtype] + 0xDC;
}
void f_UpdateChainPulleyActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeChainPulleyParts(actor);
        inl_80126EB0(actor);
        actor->y += 0xAF;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        f_UpdateChainPulleyRotation(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    s16 x, y, z;
} AVec3;
extern AVec3 D_80137614[];
extern s16 D_8013764C[];
/* f_PlaceSecondChainPulley, inlined */
static inline void inl_80126F60(Actor *actor) {
    u8 *p;

    actor->x = D_80137614[actor->subtype].x;
    actor->y = D_80137614[actor->subtype].y;
    actor->z = D_80137614[actor->subtype].z;
    p = actor->linked;
    actor->rotX = S16_AT(p, 0x54);
    actor->rotY = S16_AT(p, 0x56);
    actor->rotZ = S16_AT(p, 0x58);
    actor->radius = 0x32;
    actor->width = 0x64;
    actor->heightOffset = D_8013764C[actor->subtype] + 0x5A;
    actor->height = D_8013764C[actor->subtype] + 0xDC;
}
void f_UpdateSecondChainPulleyActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeChainPulleyParts(actor);
        inl_80126F60(actor);
        actor->y += 0xAF;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        f_UpdateChainPulleyRotation(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_InitializeChainPulleyActor(Actor *actor) {
    if (actor->subtype == 1) {
        actor->rotY = 0x180;
    } else if (actor->subtype == 2) {
        actor->rotY = 0xB9A;
    } else if (actor->subtype == 3) {
        actor->rotY = 0xA0;
    }
    actor->unk47 = 0;
    f_SpawnChainPulleyAssembly(actor);
    actor->radius = 0x32;
    actor->width = 0x64;
    actor->heightOffset = D_80137600[actor->subtype] + 0x5A;
    actor->height = D_80137600[actor->subtype] + 0xDC;
}

void f_PlaceSecondChainPulley(u8 *a) {
    u8 *p;

    S16_AT(a, 0x2E) = D_80137614[a[3]].x;
    S16_AT(a, 0x32) = D_80137614[a[3]].y;
    S16_AT(a, 0x36) = D_80137614[a[3]].z;
    p = PTR_AT(a, 0x10);
    S16_AT(a, 0x54) = S16_AT(p, 0x54);
    S16_AT(a, 0x56) = S16_AT(p, 0x56);
    S16_AT(a, 0x58) = S16_AT(p, 0x58);
    S16_AT(a, 0x80) = 0x32;
    S16_AT(a, 0x82) = 0x64;
    S16_AT(a, 0x84) = D_8013764C[a[3]] + 0x5A;
    S16_AT(a, 0x86) = D_8013764C[a[3]] + 0xDC;
}

void f_UpdateBridgeChainAxleRotation(Actor *actor)
{
    u8 t;

    actor->velY = U16_AT(actor->unk14, 0x4A);
    t = actor->unk14[0x46];
    actor->animation = t;
    switch (actor->subState) {
    case 0:
        if (actor->velY != 0) {
            actor->linked->behaviour = 2;
            actor->linked->animation = actor->animation;
            actor->subState = 1;
        } else if (actor->behaviour == 2) {
            actor->subState = 2;
        }
        break;
    case 1:
        if (t == 0) {
            S16_AT(actor->parts[0], 0xC) += actor->velY / 62;
        } else {
            S16_AT(actor->parts[0], 0xC) -= actor->velY / 62;
        }
        if (actor->velY == 0) {
            actor->subState = 0;
            actor->linked->behaviour = 0;
        } else if (actor->velY >= 0x1F00) {
            actor->unk60++;
            if (actor->unk60 >= 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                actor->unk60 = 0;
            }
        } else {
            actor->unk60++;
            if (actor->unk60 >= ((0x1F00 - actor->velY) >> 7) + 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                actor->unk60 = 0;
            }
        }
        break;
    case 2:
        if (t == 0) {
            S16_AT(actor->parts[0], 0xC) += actor->velY / 62;
        } else {
            S16_AT(actor->parts[0], 0xC) -= actor->velY / 62;
        }
        if (actor->behaviour == 0) {
            actor->subState = 0;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

/* f_InitializeBridgeChainAxle, inlined */
static inline void Step_7298(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 3) == 0) {
        actor->renderKind = 0;
        actor->renderMode |= 4;
        actor->parts[0][0x3F] = 0x40;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->velY = 0;
        actor->unk60 = 0;
        actor->state++;
    }
}
void f_UpdateBridgeChainAxleActor(actor)
    Actor *actor;
{
    Actor *r;

    switch (actor->state) {
    case 0:
        Step_7298(actor);
        actor->unk47 = 0;
        r = f_AllocateActor(actor, 1, 4, 0x15);
        if (r != NULL) {
            r->callback = f_UpdatePipeAreaBridgeActor;
            AS_PTR(actor->resource) = r;
        }
        f_SpawnChainPulleyAssembly(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        f_UpdateBridgeChainAxleRotation(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSecondBridgeChainAxleActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 3) == 0) {
            actor->renderKind = 0;
            actor->renderMode = (u8) (actor->renderMode | 4);
            S8_AT(actor->parts[0], 0x3F) = 0x40;
            actor->onGround = 0;
            actor->hitAngle = 0;
            actor->behaviour = 0;
            actor->velY = 0;
            actor->unk60 = 0;
            actor->state = (u8) (actor->state + 1);
        }
        actor->x = 0x4180;
        actor->y = -0x19F2;
        actor->z = 0x2340;
        f_UpdateActorUnscaledModelTransforms(actor);
        return;
    case 1:
        f_UpdateBridgeChainAxleRotation(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

void f_InitializeBridgeChainAxle(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 3) == 0) {
        actor->renderKind = 0;
        actor->renderMode |= 4;
        actor->parts[0][0x3F] = 0x40;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->velY = 0;
        actor->unk60 = 0;
        actor->state++;
    }
}

void f_SpawnPipeAreaBridgeActor(Actor *actor) {
    Actor *p;

    actor->unk47 = 0;
    p = f_AllocateActor((s32)actor, 1, 4, 0x15);
    if (p != NULL) {
        p->callback = f_UpdatePipeAreaBridgeActor;
        AS_PTR(actor->resource) = p;
    }
    f_SpawnChainPulleyAssembly(actor);
}

void f_PlaceSecondBridgeChainAxle(void *arg0) {
    S16_AT(arg0, 0x2E) = 0x4180;
    S16_AT(arg0, 0x32) = -0x19F2;
    S16_AT(arg0, 0x36) = 0x2340;
}

s32 f_SwingBridgeUntilLevel(Actor *actor)
{
    s32 v;

    switch (actor->subStep) {
    case 0:
        v = actor->rotZ;
        if (v == 0) {
            goto one;
        }
        if (v == -0x400) {
            goto one;
        }
        actor->subStep = 1;
        actor->speed = 0;
    case 1:
        actor->speed += 4;
        if (actor->speed > 0x20) {
            actor->speed = 0x20;
        }
        actor->rotZ += actor->speed;
        if (actor->rotZ > 0) {
            actor->rotZ = 0;
            actor->subStep++;
        } else {
            actor->unkBF = 2;
        }
        break;
    case 2:
        actor->subStep++;
        actor->timer2 = 8;
        D_800E807E_u8 = 1;
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
    case 3:
        S16_AT(actor->parts[0], 2) = ((g_FrameCounter & 3) - 2) * 12;
        actor->timer2--;
        if (actor->timer2 == 0) {
            D_800E807E_u8 = 0;
        one:
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

static inline s32 BridgeShake(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->timer2 = 8;
        actor->subStep = 1;
        actor->unkBF = 2;
        D_800E807E_u8 = 1;
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
    case 1:
        S16_AT(actor->parts[0], 2) = ((g_FrameCounter & 3) - 2) * 12;
        actor->timer2--;
        if (actor->timer2 == 0) {
            D_800E807E_u8 = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Animates the Pipe Area bridge between lowered and raised states, including model displacement, impact
 * shake, vibration flagging, and movement sounds. */
void f_UpdatePipeAreaBridgeMotion(Actor *actor)
{
    u8 *q;
    s32 r;

    q = actor->linked;
    switch (actor->step) {
    case 0:
        if (S16_AT(q, 0x4A) != 0) {
            if (q[0x46] == 0) {
                if (actor->rotZ < -0x2FF) {
                    actor->rotZ += S16_AT(q, 0x4A) >> 9;
                } else {
                    actor->rotZ += S16_AT(q, 0x4A) >> 8;
                    if (actor->rotZ > 0) {
                        actor->rotZ = 0;
                        actor->step = 2;
                        actor->subStep = 0;
                    }
                }
                actor->unkBF = 1;
            } else {
                actor->rotZ -= S16_AT(q, 0x4A) >> 9;
                if (actor->rotZ < -0x400) {
                    actor->rotZ = -0x400;
                } else {
                    actor->unkBF = 1;
                }
            }
        } else if (actor->rotZ >= -0x2FF) {
            actor->step = 1;
            actor->subStep = 0;
        }
        break;
    case 1:
        r = ((s32 (*)())f_SwingBridgeUntilLevel)(actor, q);
        goto chk;
    case 2:
        r = BridgeShake(actor);
    chk:
        if (r) {
            actor->step = 3;
        }
        break;
    case 3:
        if (S16_AT(q, 0x4A) != 0 && q[0x46] == 1) {
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    }
    if ((actor->unkBF == 1 && actor->unk60 >= 0x1F) || (actor->unkBF == 2 && actor->unk60 >= 0xF)) {
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        actor->unk60 = 0;
    }
    if (actor->unkBF) {
        if ((S16_AT(q, 0x4A) >> 10) >= 4) {
            actor->unk60++;
        }
        actor->unkBF = 0;
    }
}

extern u8 D_80137660[];
/* Runs the one-time bridge reveal camera: interpolate to the bridge, wait for bridge motion to stop, pause,
 * restore the prior camera, and finish scripted audio. */
s32 f_UpdatePipeAreaBridgeRevealCamera(Actor *actor) {
    u8 *g = g_CameraState_u8Array;
    s32 pad[4];

    switch (actor->behaviour) {
    case 0:
        f_SetCameraMode(7);
        S16_AT(g, 0x3A) = g_TombaX_u16;
        S16_AT(g, 0x3E) = g_TombaY;
        S16_AT(g, 0x42) = g_TombaZ; 
        f_StartCameraTransformInterpolation(g, D_80137660, 0x40);
        actor->behaviour++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(g) == 1) {
            actor->behaviour++;
        }
        break;
    case 2:
        if (actor->linked->velY == 0) {
            actor->timer = 0x30;
            actor->behaviour++;
        }
        break;
    case 3:
        if (actor->timer != 0) {
            actor->timer--;
        } else {
            f_RestorePreviousCameraMode();
            actor->behaviour++;
        }
        break;
    case 4:
        if (g[0x66] == 3) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

/* Main Pipe Area bridge lifecycle. Initializes its exterior/interior presentation, drives motion from
 * PipeAreaStuff2 bit 2, and runs the first-time reveal cutscene. */
void f_UpdatePipeAreaBridgeActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 4) != 0) {
            break;
        }
        actor->renderMode |= 4;
        (actor->parts[0])[0x3F] = 0x10;
        actor->flags = 1;
        actor->state++;
        if (g_TimeStopped != 0) {
            S16_AT(actor->parts[0], 0) = 0;
            actor->x = 0x4828;
        } else {
            S16_AT(actor->parts[0], 0) = 0x420;
            actor->x = 0x4408;
        }
        actor->radius = 0x470;
        actor->width = 0x8E0;
        actor->heightOffset = 0x28;
        actor->height = 0x50;
        actor->y = -0x1A9A;
        actor->z = 0x2340;
        __asm__ volatile("");
        g = (u8 *)&g_GameState;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->speed = 0;
        actor->velY = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->unkBF = 0;
        actor->unk60 = 0;
        if (g[0x18A] == 0x18 || g[1] == 0xD || g[3] != 0) {
            actor->rotZ = 0;
        } else {
            actor->rotZ = -0x400;
        }
        break;
    case 1:
        g = (u8 *)&g_GameState;
        if ((g[0x18A] == 0x18 || g[3] != 0) && actor->rotZ == 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            break;
        }
        switch (actor->subState) {
        case 0:
            if (D_800BFA06 & 4) {
                actor->subState = 3;
            } else {
                actor->subState = 1;
            }
            break;
        case 1:
            {
            u8 *g1 = (u8 *)&g_GameState;
            if (g1[0x196] & 4) {
                g1[0x180] |= 2;
                actor->behaviour = 0;
                actor->subState++;
            }
            }
            break;
        case 2:
            if (f_UpdatePipeAreaBridgeRevealCamera(actor) != 0) {
                u8 *g2 = (u8 *)&g_GameState;
                g2[0x180] &= 0xFD;
                actor->subState++;
            }
            break;
        }
        f_UpdatePipeAreaBridgeMotion(actor);
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s8 D_800E807E;
s32 f_UpdateBridgeShake(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7]++;
        a[0xBF] = 2;
        S16_AT(a, 0x42) = 8;
        D_800E807E = 1;
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
    case 1:
        S16_AT(PTR_AT(a, 0xC0), 2) = ((g_FrameCounter & 3) - 2) * 12;
        if (--S16_AT(a, 0x42) == 0) {
            D_800E807E = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

typedef struct { s16 h0; s16 h2; u8 b4; u8 pad5; s16 h6; s16 h8; } MudEnt;
extern MudEnt D_8013766C[];
extern u8 D_80040558[];
static inline void mud_sync(Actor *actor) {
    u8 *c = actor->linked->parts[0];

    actor->unk88 = 0;
    actor->unk8A = U16_AT(c, 0x3A) - 0x28;
    actor->unk8C = 0;
    f_TransformPointByModelPart(c, (u8 *)&actor->unk88, (u8 *)&actor->unk90);
    actor->x = actor->unk90;
    actor->y = actor->unk92;
    actor->z = actor->unk94;
    f_UpdateActorUnscaledModelTransforms(actor);
}
/* Keeps persistent pickups attached to moving Pipe Area carriers, recreates indexed rewards when eligible,
 * records mudball surprise bits, and starts event 0x4C, What's Inside the Mud?.\n\nEvent ownership atlas:
 * starts 0x4C What's Inside the Mud?. */
void f_UpdatePipeAreaMudballSurpriseCarrierActor(Actor *actor)
{
    GameState *g;
    MudEnt *t;
    Actor *p;
    s32 r;
    s32 k;
    s32 n;
    Actor *a_p = actor;
    u8 *p_f;
    u8 *p_f_f;

    switch (a_p->state) {
    case 0:
        /* unkBF: 0 carries an ordinary pickup, 1 nothing, 2 a reward, 3 the surprise in the mud. */
        if (f_InitializeSinglePartActorModel(a_p, 0xC, 5) != 0) {
            break;
        }
        a_p->renderMode |= 4;
        a_p->parts[0][0x3F] = 0x10;
        S16_AT(a_p->parts[0], 2) = 0x2C8;
        if (a_p->subtype == 3) {
            a_p->rotY = -0x400;
        } else if (a_p->subtype == 9) {
            a_p->rotY = 0x200;
        } else {
            a_p->rotY = 0;
        }
        a_p->rotX = 0;
        a_p->rotZ = 0;
        a_p->flags = 1;
        a_p->radius = 0x82;
        a_p->width = 0x104;
        a_p->heightOffset = 0x19;
        a_p->onGround = 0;
        a_p->hitAngle = 0;
        a_p->behaviour = 0;
        a_p->height = 0x32;
        a_p->state++;
        __asm__ volatile("");
        g = &g_GameState;
        if (g->pad1[2] != 0) {
            a_p->unkBF = 2;
        } else {
            /* Not taken yet: put its pickup back. */
            t = D_8013766C;
            if (f_TestWorldOrOtherPickupCollectedBit(t[a_p->subtype].h2, 1) == 0) {
                if (a_p->subtype == 2) {
                AS_S32(a_p->unk14) = f_SpawnAreaIndexedPersistentPickupAlternateMode(a_p, 0);
                a_p->unkBF = 2;
            } else if (a_p->subtype == 4) {
                AS_S32(a_p->unk14) = f_SpawnAreaIndexedPersistentPickupAlternateMode(a_p, 1);
                a_p->unkBF = 3;
            } else if (a_p->subtype == 6) {
                AS_S32(a_p->unk14) = f_SpawnAreaIndexedPersistentPickupAlternateMode(a_p, 2);
                a_p->unkBF = 3;
            } else {
                p = f_AllocateActor(a_p, 2, 2, 8);
                if (p != NULL) {
                    AS_PTR(p->callback) = D_80040558;
                    p->unk88 = 0;
                    p->unk8A = 0x2C8;
                    p->unk8C = 0;
                    p->behaviour = 2;
                    p->unk0E = t[a_p->subtype].h2;
                    p->subtype = t[a_p->subtype].b4;
                    p->unk68 = t[a_p->subtype].h6;
                    p->unk60 = t[a_p->subtype].h8;
                    if (p->unk68 == 0) {
                        p->unk62 = 1;
                    } else {
                        p->unk62 = 4;
                    }
                    p->unk64 = 2;
                    p->zone = 0;
                }
                a_p->unk14 = p;
                a_p->unkBF = 0;
            }
            } else {
                g->pad1[0x18B] &= 0xE3;
                a_p->unkBF = 1;
                AS_S32(a_p->unk14) = 0;
            }
        }
        mud_sync(a_p);
        break;
    case 1: /* It moves with the platform it is linked to. */
        a_p->velY = a_p->linked->velY;
        /* subState: 0 free, 1 Tomba or an actor is on it, 2 something pushes it from the side */
        switch (a_p->subState) {
        case 0:
            if (a_p->onGround != 0) {
                a_p->linked->unkBF = 1;
                a_p->subState++;
            } else if (a_p->behaviour != 0) {
                a_p->linked->unkBF = 1;
                a_p->subState = 2;
            }
            break;
        case 1:
            if (a_p->onGround != 0) {
                a_p->linked->unkBF = 1;
                /* Tomba goes down with it. */
                if (a_p->onGround == 1) {
                    Tomba *tomba = g_Tomba;
                    if (tomba->airState == 0) {
                        POS_Y(tomba) += a_p->linked->velY << 8;
                    }
                }
            } else {
                a_p->linked->unkBF = 0;
                a_p->subState = 0;
            }
            break;
        case 2:
            if (a_p->behaviour != 0) {
                a_p->linked->unkBF = 1;
            } else {
                a_p->linked->unkBF = 0;
                a_p->subState = 0;
            }
            break;
        }
        a_p->onGround = 0;
        mud_sync(a_p);
        if (f_TestAndQueueActorForRenderWithYOffset(a_p, 0x2C8) == 0) {
            f_QueueClass4ActorForRender(a_p);
        }
        /* what it carries */
        if ((k = a_p->unkBF) == 0) {
            /* The pickup has been taken. */
            if (f_TestWorldOrOtherPickupCollectedBit(D_8013766C[a_p->subtype].h2, 1) != 0) {
                a_p->unkBF = 1;
                AS_S32(a_p->unk14) = 0;
            }
        } else if (k == 1) {
            /* Empty: when the platform is high enough, a reward appears, once for each carrier. */
            p_f = a_p->linked;
            if (p_f[0x46] != 0 || S16_AT(p_f, 0x4A) == 0) {
                break;
            }
            switch (a_p->subtype) {
            case 1:
                r = 0;
                n = 2;
                if (a_p->y >= -0x7CF) {
                    g = &g_GameState;
                    if (!((g->pad1[0x18B] >> n) & 1)) {
                        r = f_SpawnPipeAreaQuestPickupActorType2(a_p);
                        g->pad1[0x18B] |= 4;
                        a_p->unkBF = 2;
                    }
                }
                AS_S32(a_p->unk14) = r;
                break;
            case 2:
                r = 0;
                n = 3;
                if (a_p->y >= -0x7CF) {
                    g = &g_GameState;
                    if (!((g->pad1[0x18B] >> n) & 1)) {
                        r = f_SpawnPipeAreaQuestPickupActorType2(a_p);
                        g->pad1[0x18B] |= 8;
                        a_p->unkBF = 2;
                    }
                }
                AS_S32(a_p->unk14) = r;
                break;
            case 4:
                r = 0;
                n = 4;
                if (a_p->y >= -0x7CF) {
                    g = &g_GameState;
                    if (!((g->pad1[0x18B] >> n) & 1)) {
                        r = f_SpawnPipeAreaQuestPickupActorType2(a_p);
                        g->pad1[0x18B] |= 0x10;
                        a_p->unkBF = 2;
                    }
                }
                AS_S32(a_p->unk14) = r;
                break;
            }
        } else if (k == 2) {
            /* The reward follows it until it is taken. */
            p_f = a_p->unk14;
            if (p_f == NULL) {
                break;
            }
            /* taken */
            if (p_f[4] == 2) {
                switch (a_p->subtype) {
                case 1:
                    { GameState *g1 = &g_GameState; g1->pad1[0x18B] &= 0xFB; }
                    break;
                case 2:
                    { GameState *g2 = &g_GameState; g2->pad1[0x18B] &= 0xF7; }
                    break;
                case 4:
                    { GameState *g3 = &g_GameState; g3->pad1[0x18B] &= 0xEF; }
                    break;
                }
                a_p->unkBF = 1;
            } else {
                S16_AT(p_f, 0x2E) = a_p->x;
                S16_AT(a_p->unk14, 0x32) = a_p->y + 0x2B8;
                S16_AT(a_p->unk14, 0x36) = a_p->z;
            }
        } else if (k == 3) {
            /* The surprise: taking it starts event 0x4C. */
            p_f_f = a_p->unk14;
            if (p_f_f != NULL && p_f_f[4] == 2) {
                switch (a_p->subtype) {
                case 4:
                    { GameState *g4 = &g_GameState; g4->pad1[0x19E] |= 1; }
                    break;
                case 6:
                    { GameState *g5 = &g_GameState; g5->pad1[0x19E] |= 2; }
                    break;
                }
                f_StartEvent(0x4C);
                a_p->unkBF = 1;
            }
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a_p);
        break;
    }
}

void f_FollowCarrierWithMudballPickup(Actor *actor) {
    s16 *v = g_ScratchVectorA_s16Array;
    u8 *p = actor->linked;

    f_TransformActorLocalPoint(p, (u8 *)&actor->unk88, v);
    actor->x = v[0];
    actor->y = v[1];
    actor->z = v[2];
    actor->rotY = S16_AT(p, 0x56);
    f_UpdateActorUnscaledModelTransforms(actor);
}

typedef struct {
    s16 x, y, z;
} SVec3T;
extern SVec3T g_ScratchVectorA_SVec3T;
void f_UpdatePipeAreaPersistentSceneryRewardActor();
/* Copies a linked carrier transform into an attached pickup/effect and, for the reviewed subtype, creates the
 * persistent scenery reward actor when its PipeAreaStuff2 bit is clear. */
void f_UpdateMudballAttachedPickupActor(Actor *actor) {
    u8 *p = actor->linked;
    Actor *e;

    f_TransformActorLocalPoint(p, (u8 *)&actor->unk88, &g_ScratchVectorA_SVec3T);
    actor->x = g_ScratchVectorA_SVec3T.x;
    actor->y = g_ScratchVectorA_SVec3T.y;
    actor->z = g_ScratchVectorA_SVec3T.z;
    actor->rotY = S16_AT(p, 0x56);
    f_UpdateActorUnscaledModelTransforms(actor);
    if (actor->unk0E == 5 && !(D_800BFA06 & 1)) {
        e = f_AllocateActor(actor, 0, 2, 0x1E);
        if (e != NULL) {
            e->callback = f_UpdatePipeAreaPersistentSceneryRewardActor;
            e->subtype = 0;
            actor->flags = 3;
        }
    }
}

/* Spawns an indexed persistent pickup from a carrier when it is above the height threshold and its
 * PipeAreaStuff bit is clear, then records that bit. */
s32 f_SpawnPipeAreaPersistentPickupFromCarrier(Actor *actor, s32 arg1) {
    s32 var_a0;

    var_a0 = 0;
    if ((actor->y >= -0x7CF) && !(((s32) g_GameState.pad1[0x18B] >> arg1) & 1)) {
        var_a0 = f_SpawnPipeAreaQuestPickupActorType2(actor);
        g_GameState.pad1[0x18B] |= 1 << arg1;
        actor->unkBF = 2;
    }
    return var_a0;
}

s32 f_GetChainColorByHeight(u8 *a, s16 b, u8 *p) {
    u8 *g = (u8 *)&g_GameState;
    s16 y = b;
    s32 r1, g1, b1, r2, g2, b2;
    s32 d;

    if (!(U16_AT(g, 0x5E6) & 2) && g[1] < 0xF) {
        y = b + S16_AT(a, 0x40);
        if (y < -0xBFC) {
            r1 = 0x80; g1 = 0x80; b1 = 0x80;
            r2 = 0x80; g2 = 0x80; b2 = 0x80;
        } else if (y < -0xAF8) {
            r1 = 0x80; g1 = 0x80; b1 = 0x80;
            r2 = 0xA0; g2 = 0x60; b2 = 0x50;
        } else if (y < -0xAA8) {
            r1 = 0xA0; g1 = 0x60; b1 = 0x50;
            r2 = 0xA0; g2 = 0x40; b2 = 0x20;
        } else if (y < -0x968) {
            r1 = 0xA0; g1 = 0x40; b1 = 0x20;
            r2 = 0xA0; g2 = 0x40; b2 = 0x20;
        } else if (y < -0x918) {
            r1 = 0xA0; g1 = 0x40; b1 = 0x20;
            r2 = 0xF0; g2 = 0x40; b2 = 0x20;
        } else if (y < -0x828) {
            r1 = 0xF0; g1 = 0x40; b1 = 0x20;
            r2 = 0xF0; g2 = 0x40; b2 = 0x20;
        } else if (y < -0x7D8) {
            r1 = 0xF0; g1 = 0x40; b1 = 0x20;
            r2 = 0xF0; g2 = 0x60; b2 = 0x0;
        } else if (y < -0x6E8) {
            r1 = 0xF0; g1 = 0x60; b1 = 0x0;
            r2 = 0xF0; g2 = 0x60; b2 = 0x0;
        } else if (y < -0x698) {
            r1 = 0xF0; g1 = 0x60; b1 = 0x0;
            r2 = 0xF0; g2 = 0xA0; b2 = 0x0;
        } else {
            r1 = 0xF0; g1 = 0xA0; b1 = 0x0;
            r2 = 0xF0; g2 = 0xA0; b2 = 0x0;
        }
        if (y >= -0x917) {
            if ((g_FrameCounter & 3) == 0) {
                if (S16_AT(a, 0x42) == 0) {
                    S16_AT(a, 0x40)--;
                } else {
                    S16_AT(a, 0x40)++;
                }
                if (S16_AT(a, 0x40) >= 0) {
                    S16_AT(a, 0x42) = 1 - S16_AT(a, 0x42);
                } else if (S16_AT(a, 0x40) < -0x9F) {
                    S16_AT(a, 0x42) = 1 - S16_AT(a, 0x42);
                }
            }
            d = S16_AT(a, 0x40) >> 2;
            g1 += d;
            g2 += d;
        }
        p[4] = r1;
        p[5] = g1;
        p[6] = b1;
        p[0x10] = r1;
        p[0x11] = g1;
        p[0x12] = b1;
        p[0x1C] = r2;
        p[0x1D] = g2;
        p[0x1E] = b2;
        p[0x28] = r2;
        p[0x29] = g2;
        p[0x2A] = b2;
    } else {
        p[4] = 0x80;
        p[5] = 0x80;
        p[6] = 0x80;
        p[0x10] = 0x80;
        p[0x11] = 0x80;
        p[0x12] = 0x80;
        p[0x1C] = 0x80;
        p[0x1D] = 0x80;
        p[0x1E] = 0x80;
        p[0x28] = 0x80;
        p[0x29] = 0x80;
        p[0x2A] = 0x80;
    }
    if (a[3] == 4) {
        if (y < -0x1996) {
            return 0x5C;
        }
        return 0;
    }
    if (a[3] >= 0xB) {
        return -0xA;
    }
    return 0;
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u16 uv1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u16 uv2;
    u16 pad1;
    u8 r3, g3, b3, p3;
    s16 x3, y3;
    u16 uv3;
    u16 pad2;
} SprGT4_8B08;
typedef struct { s16 vx, vy, vz, pad; } SVec_8B08;
s32 f_DrawClippedGt4WithDepthOffset(u8 *poly, u8 *v, s32 dz);
#define B8(o) (((u8 *)PP)[o])
/* Draw a rope of variable length as quads of 80 units from bottom to top (0x1F800034 = its
 * corners, 0x1F800000 = the primitive). */
void f_DrawHangingChainSegments(u8 *a)
{
    SVec_8B08 *VV = (SVec_8B08 *)0x1F800034;
    SprGT4_8B08 *PP = (SprGT4_8B08 *)0x1F800000;
    s32 hit = 0;
    u8 *o;
    s32 h;
    s32 i;
    s32 nh;
    s32 n;
    s32 dz;
    u16 t0, t1;
    u16 u0, u1, u2, u3;

    h = S16_AT(a, 0x6C);
    h = h / 2;
    o = *(u8 **)(a + 0xC0);
    nh = -h;
    VV[0].vx = nh;
    VV[1].vx = h;
    VV[2].vx = nh;
    VV[3].vx = h;
    /* its lower end */
    if (a[0x47] != 2) {
        PP->code = 0x3C;
        PP->tpage = U16_AT(a, 0x60);
        PP->clut = U16_AT(a, 0x62);
        t0 = U16_AT(a, 0x68);
        t1 = U16_AT(a, 0x6A);
        PP->uv0 = t0;
        PP->uv1 = t1;
        B8(0x24) = B8(0xC);
        B8(0x30) = B8(0x18);
        B8(0x25) = B8(0xD) + 10;
        B8(0x31) = B8(0x19) + 10;
        VV[0].vy = U16_AT(o, 0x3A);
        VV[0].vz = 0;
        VV[1].vy = U16_AT(o, 0x3A);
        VV[1].vz = 0;
        VV[2].vy = U16_AT(o, 0x3A) + 0x32;
        VV[2].vz = 0x14;
        VV[3].vy = U16_AT(o, 0x3A) + 0x32;
        VV[3].vz = 0x14;
        dz = f_GetChainColorByHeight(a, U16_AT(o, 0x30) + VV[0].vy, (u8 *)PP);
        if (a[3] >= 0xB) {
            dz = 0x20;
        }
        f_DrawClippedGt4WithDepthOffset((u8 *)0x1F800000, (u8 *)0x1F800034, (s16)dz);
        u0 = U16_AT(a, 0x64);
        u1 = U16_AT(a, 0x66);
        u2 = U16_AT(a, 0x68);
        u3 = U16_AT(a, 0x6A);
        VV[2].vz = 0;
        VV[3].vz = 0;
        VV[0].vy = U16_AT(o, 0x3A) - 0x50;
        VV[1].vy = U16_AT(o, 0x3A) - 0x50;
        VV[2].vy = U16_AT(o, 0x3A);
        VV[3].vy = U16_AT(o, 0x3A);
        n = (u16)(U16_AT(o, 0x3A) / 80);
        PP->uv0 = u0;
        PP->uv1 = u1;
        PP->uv2 = u2;
        /* the body, a bit at a time */
        PP->uv3 = u3;
        for (i = 0; i <= n + 2; i++) {
            /* It swings: the sideways offset of each bit follows a sine. */
            if (S16_AT(a, 0x7E) != 0) {
                s32 r, q;
                s32 nh2;
                r = (S16_AT(a, 0x7E) * rsin(S16_AT(a, 0x7C))) >> 12;
                q = ((s16)r * rsin(((i + 1) << 11) / (n + 1))) >> 12;
                nh2 = -h;
                VV[0].vx = q + nh2;
                VV[1].vx = q + h;
                r = ((s16)r * rsin((i << 11) / (n + 1))) >> 12;
                VV[2].vx = r + nh2;
                VV[3].vx = r + h;
                /* Tomba is hanging from it: he moves with the bit he holds. */
                if (a[0x29] != 0) {
                    s32 y = *(s32 *)(o + 0x30);
                    s32 py = g_TombaY_s16;
                    if (py >= y + VV[0].vy && py < y + VV[2].vy) {
                        if (!(g_Tomba[0x147] & 1)) {
                            S16_AT(g_Tomba, 0x152) = U16_AT(a, 0x82) - (U16_AT(a, 0x80) + r);
                        } else {
                            S16_AT(g_Tomba, 0x152) = U16_AT(a, 0x80) + r;
                        }
                    }
                }
            }
            dz = f_GetChainColorByHeight(a, U16_AT(o, 0x30) + VV[0].vy, (u8 *)PP);
            /* The first one off the screen: skip one. */
            if (a[3] >= 0xB) {
                dz = 0x20;
            }
            hit = f_DrawClippedGt4WithDepthOffset((u8 *)PP, (u8 *)VV, (s16)dz);
            if (hit) {
                i++;
                VV[0].vy -= 0xA0;
                VV[1].vy -= 0xA0;
                VV[2].vy -= 0xA0;
                VV[3].vy -= 0xA0;
            } else {
                VV[0].vy -= 0x50;
                VV[1].vy -= 0x50;
                VV[2].vy -= 0x50;
                VV[3].vy -= 0x50;
            }
        }
        /* the upper end */
        if (!hit) {
            f_DrawClippedGt4WithDepthOffset((u8 *)PP, (u8 *)VV, (s16)dz);
        }
    } else {
        /* the other variant hangs from its middle and does not swing */
        u16 w0, w1, w2, w3;
        u32 r1, r2;
        if (a[3] == 1) {
            dz = 0x10;
        } else if (a[3] == 4) {
            dz = 0x5C;
        } else {
            dz = 0;
        }
        PP->code = 0x3D;
        PP->tpage = U16_AT(a, 0x60);
        PP->clut = U16_AT(a, 0x62);
        w0 = U16_AT(a, 0x64);
        w1 = U16_AT(a, 0x66);
        w2 = U16_AT(a, 0x68);
        w3 = U16_AT(a, 0x6A);
        r1 = U16_AT(o, 0x3A);
        VV[0].vz = 0;
        VV[0].vy = (r1 >> 1) - 0x50;
        r2 = U16_AT(o, 0x3A);
        VV[1].vz = 0;
        VV[2].vz = 0;
        VV[3].vz = 0;
        VV[1].vy = (r2 >> 1) - 0x50;
        VV[2].vy = VV[0].vy + 0x50;
        VV[3].vy = VV[1].vy + 0x50;
        n = (u16)(U16_AT(o, 0x3A) / 80);
        PP->uv0 = w0;
        PP->uv1 = w1;
        PP->uv2 = w2;
        PP->uv3 = w3;
        for (i = 0; i < n; i++) {
            hit = f_DrawClippedGt4WithDepthOffset((u8 *)PP, (u8 *)VV, (s16)dz);
            if (hit) {
                i++;
                VV[0].vy -= 0xA0;
                VV[1].vy -= 0xA0;
                VV[2].vy -= 0xA0;
                VV[3].vy -= 0xA0;
            } else {
                VV[0].vy -= 0x50;
                VV[1].vy -= 0x50;
                VV[2].vy -= 0x50;
                VV[3].vy -= 0x50;
            }
        }
    }
}

extern AreaSVec g_ScratchVectorA;
extern AreaScratchD0 g_Camera;
extern AreaMatrix g_ScratchMatrix0;
/* Draws the actor with the matrix of its first model part times the camera's. */
void f_DrawActorWithPart0Transform(u8 *a) {
    g_ScratchVectorA.x = S16_AT(PTR_AT(a, 0xC0), 0x2C);
    g_ScratchVectorA.y = S16_AT(PTR_AT(a, 0xC0), 0x30);
    g_ScratchVectorA.z = S16_AT(PTR_AT(a, 0xC0), 0x34);
    MulMatrix0(&g_Camera.m, PTR_AT(a, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    f_DrawHangingChainSegments(a);
}

extern u16 D_1F8000F0;
void f_TransformMineInteractiveScenery(Actor *actor)
{
    u8 *e;

    switch (actor->unk47) {
    case 0:
    case 1:
        e = actor->linked;
        actor->rotY = -U16_AT(e, 0x56) - g_CameraYaw;
        RotMatrix_gte((u8 *)&actor->rotX, (u8 *)actor->matrix);
        break;
    case 2:
        e = actor->resource;
        if (actor->subtype == 2) {
            actor->rotY = U16_AT(e, 0x56) + g_CameraYaw;
            f_SetIdentityMatrix((u8 *)actor->matrix);
            RotMatrixX(actor->rotX, (u8 *)actor->matrix);
            RotMatrixY(actor->rotY, (u8 *)actor->matrix);
            RotMatrixZ(actor->rotZ, (u8 *)actor->matrix);
        } else if ((u8)(actor->subtype - 7) < 2) {
            RotMatrix_gte((u8 *)&actor->rotX, (u8 *)actor->matrix);
        } else {
            actor->rotX = -D_1F8000F0;
            RotMatrix_gte((u8 *)&actor->rotX, (u8 *)actor->matrix);
        }
        break;
    case 3:
        actor->rotY = -g_CameraYaw;
        f_UpdateActorUnscaledModelTransforms(actor);
        return;
    }
    f_TransformActorLocalPoint(e, (u8 *)&actor->unk88, (u8 *)&actor->unk90);
    actor->x = actor->unk90;
    actor->y = actor->unk92;
    actor->z = actor->unk94;
    actor->matrixT[0] = actor->x;
    actor->matrixT[1] = actor->y;
    actor->matrixT[2] = actor->z;
    MulMatrix2(e + 0x98, (u8 *)actor->matrix);
    f_UpdateActorUnscaledPartTransforms(actor);
}

extern u16 *D_80137924[];
u8 *f_AllocateActorModelPart();
/* f_SpawnPipeAreaMudballSurpriseCarrierActor, inlined */
static inline void spawn_9394(Actor *actor)
{
    u8 t;
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p != NULL) {
        *(void **)(p + 0x1C) = f_UpdatePipeAreaMudballSurpriseCarrierActor;
        p[0x2] = 22;
        t = actor->subtype;
        *(u8 **)(p + 0x10) = actor;
        p[0x3] = t;
        p[0x2A] = actor->zone;
    }
}
/* Build one of the ropes of the Pull and Open gates from its table (one of up to three variants, unk47):
 * texture, position, rotation, length and size. */
void f_InitializePipeAreaInteractiveSceneryActor(Actor *actor) {
    u16 *p;
    u8 *q;
    s32 k;

    actor->partFrame = 1;
    k = 1;
    if (g_FreeModelPartCount <= 0) {
        actor->state = 3;
        return;
    }
    actor->renderKind = 2;
    actor->partCount = k;
    actor->flags = k;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->behaviour = 0;
    actor->unkBF = 0;
    actor->unk60 = 0xF;
    if ((u32)(actor->subtype - 7) < 2) {
        actor->unk62 = 0x3F7F;
    } else {
        actor->unk62 = 0x3FBF;
    }
    actor->unk64 = -0x1C00;
    actor->unk66 = -0x1BF0;
    actor->unk68 = -0xC00;
    actor->unk6A = -0xBF0;
    actor->unk6C = 0x50;
    actor->unk6E = 0;
    actor->unk7C = 0;
    actor->unk7E = 0;
    S16_AT(actor, 0x7A) = 0;
    actor->timer = 0;
    actor->timer2 = 0;
    actor->unk0E = 0;
    p = D_80137924[actor->subtype];
    /* a row of 11 values for each variant */
    if (actor->unk47 != 3) {
        p += actor->unk47 * 11;
    }
    q = f_AllocateActorModelPart();
    actor->parts[0] = q;
    S16_AT(q, 6) = -1;
    S16_AT(actor->parts[0], 0) = 0;
    S16_AT(actor->parts[0], 4) = 0;
    /* the table: position, rotation, length, size */
    S16_AT(actor->parts[0], 8) = 0;
    S16_AT(actor->parts[0], 0xA) = 0;
    S16_AT(actor->parts[0], 0xC) = 0;
    S32_AT(actor->parts[0], 0x40) = 0;
    actor->unk88 = p[0];
    actor->unk8A = p[1];
    actor->unk8C = p[2];
    actor->rotX = p[3];
    actor->rotY = p[4];
    actor->rotZ = p[5];
    S16_AT(actor->parts[0], 0x3A) = p[6];
    actor->radius = p[7];
    actor->width = p[8];
    actor->heightOffset = p[9];
    actor->height = p[10];
    /* the variant says which end is its origin */
    if (actor->unk47 == 2) {
        S16_AT(actor->parts[0], 2) = U16_AT(actor->parts[0], 0x3A) >> 1;
        if (actor->width == 0) {
            actor->flags = 2;
        }
    } else if (actor->unk47 == 0) {
        S16_AT(actor->parts[0], 2) = 0x140;
        S16_AT(actor, 0x70) = U16_AT(actor->parts[0], 0x3A) + p[17];
    } else if (actor->unk47 == 1) {
        S16_AT(actor->parts[0], 2) = 0x140;
        S16_AT(actor, 0x70) = U16_AT(actor->parts[0], 0x3A) + p[-5];
    } else {
        S16_AT(actor->parts[0], 2) = 0x140;
    }
    actor->velY = 0;
    actor->unk50 = 0x200;
    S16_AT(actor->parts[0], 0x16) = U16_AT(actor->parts[0], 0x3A);
    S16_AT(actor->parts[0], 0x12) = 0;
    /* Some ropes go on in another section (scriptArg2 = 1): scriptArg1 / scriptCommand = the sections. */
    switch (actor->subtype) {
    case 0:
        if (actor->unk47 == 0) {
            spawn_9394(actor);
        }
        actor->scriptArg2 = 0;
        break;
    case 1:
        if (actor->unk47 == 1) {
            spawn_9394(actor);
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 9;
            actor->scriptCommand = 0xB;
        } else if (actor->unk47 == 0) {
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 0xB;
            actor->scriptCommand = 9;
        } else {
            actor->scriptArg2 = 0;
        }
        break;
    case 2:
        if (actor->unk47 == 0) {
            spawn_9394(actor);
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 8;
            actor->scriptCommand = 0xA;
        } else if (actor->unk47 == 1) {
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 0xA;
            actor->scriptCommand = 8;
        } else {
            actor->scriptArg2 = 0;
        }
        break;
    case 3:
        if (actor->unk47 == 0) {
            spawn_9394(actor);
            actor->scriptArg2 = 1;
            actor->scriptArg1 = -1;
            actor->scriptCommand = 7;
        } else if (actor->unk47 == 1) {
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 7;
            actor->scriptCommand = -1;
        } else {
            actor->scriptArg2 = 0;
        }
        break;
    case 4:
        if (actor->unk47 == 1) {
            spawn_9394(actor);
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 0xC;
            actor->scriptCommand = 0xD;
        } else if (actor->unk47 == 0) {
            actor->scriptArg2 = 1;
            actor->scriptArg1 = 0xD;
            actor->scriptCommand = 0xC;
        } else {
            actor->scriptArg2 = 0;
        }
        break;
    case 5:
    case 6:
    case 9:
        actor->unk47 = 3;
        actor->y -= U16_AT(actor->parts[0], 0x3A);
        spawn_9394(actor);
        actor->scriptArg2 = 0;
        break;
    case 7:
    case 8:
        actor->scriptArg2 = 0;
        break;
    case 10:
        actor->unk47 = 3;
        actor->y -= U16_AT(actor->parts[0], 0x3A);
        actor->scriptArg2 = 0;
        break;
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        {
            u16 s;
            actor->unk47 = 3;
            s = U16_AT(actor->parts[0], 0x3A);
            actor->scriptArg2 = 1;
            actor->scriptArg1 = actor->subtype + 4;
            actor->y -= s;
        }
        break;
    }
    S16_AT(actor, 0x78) = U16_AT(actor->parts[0], 2);
    f_TransformMineInteractiveScenery(actor);
}

extern u16 D_8013796C[][2];
/* Updates one linked Pull and Open gate segment's model displacement, direction, vibration contribution, and
 * completion handoff. */
void f_UpdatePullAndOpenGateSegmentTransform(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *p;
    u16 y;
    u16 *t;

    switch (actor->animation) {
    case 0:
        switch (actor->unk47) {
        case 0:
            p = actor->parts[0];
            y = U16_AT(p, 0x3A);
            if (y >= (s16)D_8013796C[actor->subtype][0]) {
                S16_AT(p, 0x3A) = D_8013796C[actor->subtype][0];
                actor->behaviour = 2;
                actor->linked->behaviour = 0;
                actor->unk14[0x5E] = 2;
                AS_PTR(actor->resource)[0x5E] = 2;
                return;
            }
            S16_AT(p, 0x3A) = y + (actor->velY >> 8);
            actor->height = U16_AT(actor->parts[0], 0x3A) + actor->heightOffset;
            if (actor->subtype == 4 && g_ScriptedInteractionMode != 0 && tomba->y >= -0x1194) {
                return;
            }
            if (actor->onGround != 0) {
                tomba->supportOffsetY += actor->velY >> 8;
            }
            return;
        case 1:
            S16_AT(actor->parts[0], 0x3A) = U16_AT(actor, 0x70) - U16_AT(PTR_AT(actor->unk14, 0xC0), 0x3A);
            actor->height = U16_AT(actor->parts[0], 0x3A) + actor->heightOffset;
            return;
        case 2:
            S16_AT(actor->parts[0], 0x12) += actor->velY >> 8;
            p = actor->parts[0];
            if (S16_AT(p, 0x12) >= 0x50) {
                S16_AT(p, 0x12) = U16_AT(p, 0x12) - 0x50;
            }
            break;
        default:
            return;
        }
        break;
    case 1:
        switch (actor->unk47) {
        case 0:
            S16_AT(actor->parts[0], 0x3A) = U16_AT(actor, 0x70) - U16_AT(PTR_AT(actor->unk14, 0xC0), 0x3A);
            actor->height = U16_AT(actor->parts[0], 0x3A) + actor->heightOffset;
            return;
        case 1:
            p = actor->parts[0];
            y = U16_AT(p, 0x3A);
            if (y >= (s16)D_8013796C[actor->subtype][1]) {
                S16_AT(p, 0x3A) = D_8013796C[actor->subtype][1];
                actor->behaviour = 2;
                actor->linked->behaviour = 0;
                actor->unk14[0x5E] = 2;
                AS_PTR(actor->resource)[0x5E] = 2;
                return;
            }
            S16_AT(p, 0x3A) = y + (actor->velY >> 8);
            actor->height = U16_AT(actor->parts[0], 0x3A) + actor->heightOffset;
            if (actor->subtype == 2 && g_ScriptedInteractionMode != 0 && tomba->y >= -0x1A2C) {
                return;
            }
            if (actor->onGround != 0) {
                tomba->supportOffsetY += actor->velY >> 8;
            }
            return;
        case 2:
            S16_AT(actor->parts[0], 0x12) -= actor->velY >> 8;
            p = actor->parts[0];
            if (S16_AT(p, 0x12) <= 0x50) {
                S16_AT(p, 0x12) = U16_AT(p, 0x12) + 0x50;
            }
            break;
        default:
            return;
        }
        break;
    default:
        return;
    }
    {
        u8 *q = actor->parts[0];
        S16_AT(q, 0x3A) = U16_AT(q, 0x12) + U16_AT(q, 0x16);
    }
}

#define C0 (*(u8 **)(a + 0xC0))
/* Runs one Pull and Open gate segment state machine, starts event 0x0B, accelerates and brakes the segment,
 * and records entrance-unblocked bit 0 or 1.\n\nEvent ownership atlas: starts 0x0B Pull and Open!. */
void f_UpdatePullAndOpenGateSegment(u8 *a) {
    s32 n;

    /* It has got to the end: stop, with a noise if it was fast. */
    if (a[0x5E] == 2) {
        if (S16_AT(a, 0x4A) >= 0xF80) {
            a[7] = 1;
        }
        if (S16_AT(a, 0x4A) > S16_AT(a, 0x50)) {
            f_PlaySoundEffect(0x8B, 0, 0);
        }
        S16_AT(a, 0x4A) = 0;
        a[0x5E] = 0;
        a[6] = 0;
        /* The two gates of the entrance: one bit each. */
        if (a[3] == 7 && !(g_GameState.pad1[0x18C] & 1)) {
            g_GameState.pad1[0x18C] |= 1;
        } else if (a[3] == 8 && !(g_GameState.pad1[0x18C] & 2)) {
            g_GameState.pad1[0x18C] |= 2;
        }
        return;
    }
    switch (a[6]) {
    case 0:
        /* a[7]: shaking for a few frames after it hits the end */
        switch (a[7]) {
        case 0:
            break;
        case 1:
            a[7] = 2;
            S16_AT(a, 0x7A) = 8;
            n = *(u16 *)(C0 + 0x3A) / 320;
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            S16_AT(a, 0x7C) = 0;
            S16_AT(a, 0x7E) = n * 8;
            if (S16_AT(a, 0x7E) != 0) {
                S16_AT(a, 0x7E) = n * 8 - 8;
            }
        case 2:
            S16_AT(C0, 2) = S16_AT(a, 0x78) + (g_FrameCounter & 1) * 20;
            if (--S16_AT(a, 0x7A) == 0) {
                a[7] = 0;
            }
            break;
        }
        /* pulled */
        if (a[0x5E] == 1) {
            S16_AT(C0, 2) = S16_AT(a, 0x78);
            /* The first time for each of the two, a scene, and event 0x0B starts. */
            if (a[3] == 7 && !(D_800BF9FD & 1)) {
                if (f_TryPrepareTombaForInteraction() == 0) {
                    break;
                }
                f_BeginScriptedInteractionAudio(1, 1);
                f_StartEvent(0xB);
                a[6]++;
            } else if (a[3] == 8 && !(D_800BF9FD & 2)) {
                if (f_TryPrepareTombaForInteraction() == 0) {
                    break;
                }
                f_BeginScriptedInteractionAudio(1, 1);
                f_StartEvent(0xB);
                a[6]++;
            } else {
                a[6]++;
            }
        }
        break;
    case 1: /* it starts slowly */
        S16_AT(a, 0x4A) = 4;
        a[6]++;
    case 2: /* twice as fast each frame */
        if ((S16_AT(a, 0x4A) *= 2) >= S16_AT(a, 0x50)) {
            a[6]++;
        }
        break;
    case 3: /* at full speed */
        if ((S16_AT(a, 0x4A) += S16_AT(a, 0x50)) >= 0x1F00) {
            S16_AT(a, 0x4A) = 0x1F00;
            a[6]++;
        }
        if (a[0x5E] == 0) {
            a[6] = 5;
        }
        break;
    case 4: /* let go */
        if (a[0x5E] == 0) {
            a[6]++;
        }
        break;
    case 5: /* it brakes; pulled again, it goes on */
        if ((S16_AT(a, 0x4A) -= S16_AT(a, 0x50) / 2) <= 0) {
            S16_AT(a, 0x4A) = 0;
            a[6] = 0;
        }
        if (a[0x5E] == 1) {
            a[6] = 3;
        }
        break;
    }
    if (S16_AT(a, 0x4A) != 0) {
        f_UpdatePullAndOpenGateSegmentTransform(a);
    }
}

/* Synchronizes the four linked Pull and Open gate segments, propagates direction and activity state, records
 * first-use PipeAreaStuff2 bits, and forwards each segment update. */
void f_SynchronizePullAndOpenGateAssembly(Actor *actor)
{
    u8 m = actor->unk47;
    s32 k;

    /* the ones not in a pair */
    if (m == 3) {
        switch (actor->subState) {
        case 0:
            /* pulled */
            if (actor->onGround == 0) {
                return;
            }
            actor->subState = 1;
            k = (u16)(U16_AT(actor->parts[0], 0x3A) / 320);
            /* the time by its length: 1 to 4 steps of 8 */
            if (k == 0) {
                k = 1;
            } else if (k >= 5) {
                k = 4;
            }
            actor->unk7C = 0;
            actor->unk7E = k * 8;
            f_PlaySoundEffect(0x81, 0, 0);
            if (actor->subtype >= 0xB) {
                actor->state = 6;
            }
            return;
        case 1:
            if (actor->onGround == 0) {
                actor->subState = 0;
            }
            return;
        }
        return;
    }
    /* subState: 0 still, 1 pulled here, 2 moved by another of them */
    switch (actor->subState) {
    case 0:
        /* The first time each gate is pulled a short scene locks the controls. */
        if (actor->onGround != 0) {
            if (actor->subtype == 2) {
                u8 *g = (u8 *)&g_GameState;
                if (!(g[0x196] & 2)) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    g[0x196] |= 2;
                }
            } else if (actor->subtype == 4 && m == 0) {
                u8 *g = (u8 *)&g_GameState;
                if (!(g[0x196] & 4)) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    g[0x196] |= 4;
                }
            }
            actor->subState++;
            k = (u16)(U16_AT(actor->parts[0], 0x3A) / 320);
            if (k == 0) {
                k = 1;
            } else if (k >= 5) {
                k = 4;
            }
            actor->unk7C = 0;
            actor->unk7E = k * 8;
            /* Tell the linked ones which way to go. */
            switch (actor->unk47) {
            case 0:
                actor->behaviour = 1;
                actor->animation = 0;
                actor->linked->behaviour = 1;
                actor->linked->animation = 0;
                actor->unk14[0x5E] = 1;
                actor->unk14[0x46] = 0;
                AS_PTR(actor->resource)[0x5E] = 1;
                AS_PTR(actor->resource)[0x46] = 0;
                break;
            case 1:
                actor->behaviour = 1;
                actor->animation = 1;
                actor->linked->behaviour = 1;
                actor->linked->animation = 1;
                actor->unk14[0x5E] = 1;
                actor->unk14[0x46] = 1;
                AS_PTR(actor->resource)[0x5E] = 1;
                AS_PTR(actor->resource)[0x46] = 1;
                break;
            case 2:
                break;
            }
            f_PlaySoundEffect(0x81, 0, 0);
        } else if (actor->unkBF != 0) {
            /* another one was pulled */
            actor->subState = 2;
            switch (actor->unk47) {
            case 0:
                actor->behaviour = 1;
                actor->animation = 0;
                actor->linked->behaviour = 1;
                actor->linked->animation = 0;
                actor->unk14[0x5E] = 1;
                actor->unk14[0x46] = 0;
                AS_PTR(actor->resource)[0x5E] = 1;
                AS_PTR(actor->resource)[0x46] = 0;
                break;
            case 1:
                actor->behaviour = 1;
                actor->animation = 1;
                actor->linked->behaviour = 1;
                actor->linked->animation = 1;
                actor->unk14[0x5E] = 1;
                actor->unk14[0x46] = 1;
                AS_PTR(actor->resource)[0x5E] = 1;
                AS_PTR(actor->resource)[0x46] = 1;
                break;
            case 2:
                break;
            }
        }
        break;
    case 1:
        /* let go: all of them stop */
        if (actor->onGround == 0) {
            actor->subState = 0;
            switch (actor->unk47) {
            case 0:
                actor->behaviour = 0;
                actor->linked->behaviour = 0;
                actor->unk14[0x5E] = 0;
                AS_PTR(actor->resource)[0x5E] = 0;
                break;
            case 1:
                actor->behaviour = 0;
                actor->linked->behaviour = 0;
                actor->unk14[0x5E] = 0;
                AS_PTR(actor->resource)[0x5E] = 0;
                break;
            case 2:
                break;
            }
        }
        break;
    case 2:
        if (actor->unkBF == 0) {
            actor->subState = 0;
            switch (actor->unk47) {
            case 0:
                actor->behaviour = 0;
                actor->linked->behaviour = 0;
                actor->unk14[0x5E] = 0;
                AS_PTR(actor->resource)[0x5E] = 0;
                break;
            case 1:
                actor->behaviour = 0;
                actor->linked->behaviour = 0;
                actor->unk14[0x5E] = 0;
                AS_PTR(actor->resource)[0x5E] = 0;
                break;
            case 2:
                break;
            }
        }
        break;
    }
    f_UpdatePullAndOpenGateSegment(actor);
}

typedef struct {
    u8 f0;
    u16 f2;
    u16 f4;
} PipeEnt;
extern PipeEnt D_801379B4[];
extern PipeEnt D_801379E0[];
extern s16 D_80137A0C[];
extern u16 D_1F8000E2;
/* Large shared lifecycle for interactive Pipe Area scenery, including linked gate assemblies, grabbed-side
 * state, render gating, area-specific placement transforms, and late-area warps. */
void f_UpdatePipeAreaInteractiveSceneryActor(u8 *a) {
    Tomba *tomba = g_Tomba;
    s32 k;

    switch (a[4]) {
    case 0: {
        /* k holds the game-state pointer first, then its byte 1 */
        f_InitializePipeAreaInteractiveSceneryActor(a);
        if (a[0x47] == 2) {
            if (a[3] != 0 && a[3] != 4) {
                a[0xB] = 6;
            }
        }
        k = (s32)&g_GameState;
        if (((u8 *)k)[1] < 0xF) {
            if (S16_AT(a, 0x76) == 0) {
                a[4] = 1;
                break;
            }
            k = ((u8 *)k)[1];
            if (k == S16_AT(a, 0x74)) {
                k -= 7;
                a[0x29] = 1;
                a[5] = 1;
                a[0x46] = D_801379B4[k].f0;
                S16_AT(PTR_AT(a, 0xC0), 0x3A) = D_801379B4[k].f2;
                S16_AT(a, 0x86) = D_801379B4[k].f4;
                f_TransformMineInteractiveScenery(a);
                a[4] = 4;
                a[0x29] = 1;
                tomba->supportTarget = a;
                {
                    u8 *q = PTR_AT(a, 0xC0);
                    s32 f = tomba->facing;
                    tomba->subState = 4;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->unk15C = 0;
                    tomba->supportKind = 1;
                    AS_PTR(tomba->linked) = q;
                    tomba->directionInput = f | 2;
                }
                tomba->supportDistance = U16_AT(a, 0x80) + tomba->radius - 0xC;
                tomba->supportOffsetY = tomba->y - U16_AT(PTR_AT(a, 0xC0), 0x30);
                break;
            }
            if (k == S16_AT(a, 0x72)) {
                k -= 7;
                a[0x29] = 0;
                a[5] = 0;
                a[0x46] = D_801379E0[k].f0;
                S16_AT(PTR_AT(a, 0xC0), 0x3A) = D_801379E0[k].f2;
                S16_AT(a, 0x86) = D_801379E0[k].f4;
                f_TransformMineInteractiveScenery(a);
            }
            a[4] = 1;
            break;
        }
        if (S16_AT(a, 0x76) != 0 && ((u8 *)k)[1] == S16_AT(a, 0x74)) {
            a[4] = 5;
            a[5] = 1;
            a[0x29] = 1;
            tomba->supportTarget = a;
            {
                u8 *q = PTR_AT(a, 0xC0);
                s32 f = tomba->facing;
                tomba->subState = 4;
                tomba->step = 0;
                tomba->subStep = 0;
                tomba->unk15C = 0;
                tomba->supportKind = 1;
                AS_PTR(tomba->linked) = q;
                tomba->directionInput = f | 2;
            }
            tomba->supportDistance = U16_AT(a, 0x80) + tomba->radius - 0xC;
            tomba->supportOffsetY = tomba->y - U16_AT(PTR_AT(a, 0xC0), 0x30);
            break;
        }
        a[4] = 1;
        break;
    }
    case 1:
        if (D_1F80027A == 0) {
            if (a[3] == 7) {
                if (D_800BF9FC & 0x40) {
                    a[0] = 1;
                } else {
                    a[0] = 2;
                }
            }
            if (a[0x47] != 2) {
                if (a[0x2B] != 0) {
                    s32 v = (u16)(U16_AT(PTR_AT(a, 0xC0), 0x3A) / 320);
                    if (v == 0) {
                        v = 1;
                    } else if (v >= 5) {
                        v = 4;
                    }
                    S16_AT(a, 0x7C) = 0;
                    S16_AT(a, 0x7E) = v << 3;
                    f_PlaySoundEffect(0x81, 0, 0);
                } else {
                    S16_AT(a, 0x7C) = (U16_AT(a, 0x7C) + 0x1E0) & 0xFFF;
                    if (S16_AT(a, 0x7C) < 0x1E0) {
                        if (S16_AT(a, 0x7E) != 0) {
                            S16_AT(a, 0x7E) -= 8;
                        }
                    }
                }
            }
            f_SynchronizePullAndOpenGateAssembly(a);
        }
        if (a[3] >= 0xB) {
            s32 i = D_80137A0C[a[3] - 0xB];
            if (*(u8 *)g_TombaZone_s8Array < D_80135BA0[i].lo || D_80135BA0[i].hi < *(u8 *)g_TombaZone_s8Array) {
                goto clear;
            }
            f_TransformMineInteractiveScenery(a);
            goto set1;
        }
        f_TransformMineInteractiveScenery(a);
        if (a[0x47] == 3) {
            goto face;
        }
        if (a[0x47] == 2) {
            a[1] = PTR_AT(a, 0x10)[1];
            a[1] |= PTR_AT(a, 0x14)[1];
            if (a[1] == 0) {
                goto clear;
            }
            if (a[3] == 0 || a[3] == 4) {
                goto shown;
            }
            a[0x2B] = 0;
            break;
        }
        k = a[3];
        if ((u32)(k - 7) < 2) {
            if (a[0x47] == 0) {
                a[1] = 0;
                goto clear;
            }
            if (g_ScriptedInteractionMode != 0) {
                goto set1;
            }
            if (g_Tomba_zone != 0x10) {
                goto face;
            }
            if (*(s16 *)g_TombaX_s8Array >= 0x34BD) {
                goto set1;
            }
            goto face;
        }
        if ((k & 0xFF) != 2) {
            goto face;
        }
        if (g_ScriptedInteractionMode == 0) {
            goto face;
        }
    set1:
        a[1] = 1;
    shown:
        f_QueueClass4ActorForRender(a);
        a[0x2B] = 0;
        break;
    face:
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U16_AT(a, 0x32)));
    clear:
        __asm__ volatile("");
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    case 4:
        switch (a[6]) {
        case 0:
            g_ScriptedButtonsHeld = 0x10;
            a[6]++;
            break;
        case 1:
            if (g_InteriorTransitionGate == 0) {
                g_ScriptedInteractionMode = 0;
                a[4] = 1;
                a[6] = 0;
            }
            break;
        }
        f_TransformMineInteractiveScenery(a);
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U16_AT(a, 0x32)));
        break;
    case 5:
        switch (a[6]) {
        case 0:
            if (tomba->subState != 4) {
                a[6] = 1;
                S16_AT(a, 0x40) = 0x10;
                if (tomba->facing & 1) {
                    g_ScriptedButtonsHeld = 0x20;
                } else {
                    g_ScriptedButtonsHeld = 0x80;
                }
            } else {
                g_ScriptedButtonsHeld = 0x40;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                g_ScriptedInteractionMode = 0;
                a[4] = 1;
                a[6] = 0;
            }
            break;
        }
        f_TransformMineInteractiveScenery(a);
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U16_AT(a, 0x32)));
        break;
    case 6:
        switch (a[6]) {
        case 0:
            a[6]++;
            g_ScriptedButtonsHeld = 0x10;
            break;
        case 1:
            if (S16_AT(a, 0x32) + 0x258 >= (s16)g_TombaY) {
                u8 *w = (u8 *)g_SceneState;
                w[7] = 2;
                w[0x31] = 3;
                S16_AT(w, 0x32) = 0x100;
                S16_AT(w, 0x32) = (U16_AT(a, 0x74) - 8) | 0x100;
                a[6]++;
            }
            break;
        }
        f_SynchronizePullAndOpenGateAssembly(a);
        f_TransformMineInteractiveScenery(a);
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U16_AT(a, 0x32)));
        break;
    }
}

void f_UpdatePipeAreaMudballSurpriseCarrierActor();
void f_SpawnPipeAreaMudballSurpriseCarrierActor(u8 *a) {
    u8 t;
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p != NULL) {
        VOIDP_AT(p, 0x1C) = f_UpdatePipeAreaMudballSurpriseCarrierActor;
        p[0x2] = 22;
        t = a[3];
        PTR_AT(p, 0x10) = a;
        p[0x3] = t;
        p[0x2A] = a[0x2A];
    }
}

void f_UpdateHangingChainSway(u8 *a) {
    s32 n;
    s32 x;

    if (a[0x47] == 2) {
        return;
    }
    if (a[0x2B] != 0) {
        n = (u16)(U16_AT(PTR_AT(a, 0xC0), 0x3A) / 320);
        if (n == 0) {
            n = 1;
        } else if (n >= 5) {
            n = 4;
        }
        S16_AT(a, 0x7C) = 0;
        S16_AT(a, 0x7E) = n * 8;
        f_PlaySoundEffect(0x81, 0, 0);
        return;
    }
    x = (U16_AT(a, 0x7C) + 0x1E0) & 0xFFF;
    S16_AT(a, 0x7C) = x;
    if (x < 0x1E0 && S16_AT(a, 0x7E) != 0) {
        S16_AT(a, 0x7E) -= 8;
    }
}

void f_UpdateBreakableRockActor(u8 *a) {
    s32 i, k, n;
    u8 *e;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0) == 0) {
            S16_AT(a, 0x80) = 0x160;
            S16_AT(a, 0x82) = 0x2C0;
            S16_AT(a, 0x84) = 0xA2;
            S16_AT(a, 0x86) = 0x144;
            S16_AT(a, 0x2E) = 0x3040;
            S16_AT(a, 0x32) = -0x17DF;
            a[0] = 1;
            a[0x29] = 0;
            S16_AT(a, 0x36) = 0x2A00;
            a[3] = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x58) = 0;
            a[4]++;
            f_UpdateActorUnscaledModelTransforms(a);
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            break;
        case 1:
            if (--S16_AT(a, 0x40) != -1) {
                break;
            }
            a[5]++;
            break;
        case 6:
            a[4] = 3;
        case 2:
        case 4:
            a[5]++;
            i = 0;
            n = f_CountEffectTemplates(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40));
            for (; i < n; i++) {
                if (i >= 8) {
                    break;
                }
                e = f_AllocateTemplateEffectSlot();
                if (e != NULL) {
                    e[1] = 0;
                    e[2] = (*(u8 *)&g_FrameCounter + i) & 7;
                    S16_AT(e, 0xC) = 0x2000;
                    S16_AT(e, 0x1E) = S16_AT(a, 0x2E);
                    S16_AT(e, 0x22) = S16_AT(a, 0x32) + 0xA0;
                    S16_AT(e, 0x26) = S16_AT(a, 0x36) + (i - 4) * 0x32;
                    f_InitializeEffectSlotFromTemplateIndex(e, *(s32 *)(*(u8 **)(a + 0xC0) + 0x40), i);
                }
            }
            f_PlaySoundEffect(0xC, 0, 0);
            break;
        case 3:
        case 5:
            a[5]++;
            break;
        }
        if (g_TombaZone == 0xF || g_TombaZone == 0x11) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        } else {
            f_TestAndQueueActorForRenderMode1(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s32 x, y, z; } V3W;
typedef union { V3W w; s16 h[6]; } V3U;
/* Runs a late GranProgress2 destruction sequence for model 0x15, emitting staged debris and transient effects
 * while advancing progress from 0x1B onward. */
void f_UpdateGranLateSequenceDestructionActor(u8 *a) {
    V3U v;
    s32 r, r1, r2, k, k1;
    s32 one = 1;
    s32 n;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x15) == 0) {
            S16_AT(a, 0x2E) = 0x4DAB;
            S16_AT(a, 0x32) = -0x1A40;
            S16_AT(a, 0x36) = 0x2342;
            S16_AT(a, 0x80) = 0x118;
            S16_AT(a, 0x82) = 0x230;
            S16_AT(a, 0x84) = 0xBB8;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x54) = 0;
            a[0] = one;
            a[0x29] = 0;
            a[0x2B] = 0;
            S16_AT(a, 0x86) = 0xC26;
            a[4]++;
        }
        break;
    case 1:
        /* a[5]: 0 waits for step 0x1B of the story, 1 to 3 shakes and breaks, 4 gone */
        switch (a[5]) {
        case 0:
            f_TestAndQueueActorForRenderMode1(a);
            if (D_800BF9FA == 0x1B) {
                v.w = *(V3W *)(a + 0x2C);
                v.h[3] -= 0xC8;
                f_SpawnTransientEffectAtFixedPosition(0x208, a + 0x2C, -0x32);
                S16_AT(a, 0x42) = 0;
                S16_AT(a, 0x40) = 0;
                S16_AT(a, 0x60) = 0;
                f_SpawnSignalWaitActor(a + 0x62);
                a[5]++;
            }
            break;
        case 1:
        case 2:
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        case 3: /* For nine frames it changes its size, and dust rises. */
            if (S16_AT(a, 0x60) < 9) {
                if (S16_AT(a, 0x60) < 5) {
                    S16_AT(a, 0x62) = 0xFF - (S16_AT(a, 0x60) >> 1);
                } else {
                    S16_AT(a, 0x62) = -1;
                }
                if (!(U16_AT(a, 0x60) & 3)) {
                    v.h[1] = S16_AT(a, 0x2E);
                    k1 = U16_AT(a, 0x32) - 0x64;
                    k1 -= (S16_AT(a, 0x60) >> 2) * 0x46;
                    v.h[3] = k1;
                    v.h[5] = S16_AT(a, 0x36);
                    f_SpawnTransientEffectAtFixedPosition(0x206, &v, -0xA);
                }
                S16_AT(a, 0x60)++;
            }
            /* every few frames, some pieces fly off */
            if (--S16_AT(a, 0x40) <= 0) {
                r = rand() & 3;
                k = (a[5] >> 1) + 2;
                n = r + k;
                while (n != 0) {
                    r1 = f_RandomCenteredOffset(0x80) - 0x12C;
                    v.h[1] = S16_AT(a, 0x2E) + r1;
                    r2 = (rand() & 0x1FF) - 0x64;
                    v.h[3] = S16_AT(a, 0x32) - r2;
                    n--;
                    v.h[5] = S16_AT(a, 0x36) + f_RandomCenteredOffset(0x200);
                    f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), &v, (rand() & 0x3FF) | 0x800, 8);
                    f_SpawnTransientEffectAtFixedPosition(0x205, &v, -0xA);
                }
                S16_AT(a, 0x40) = (rand() & 3) + 2;
                /* After 16 of them, the next step of the story. */
                if (!(++S16_AT(a, 0x42) & 0xF)) {
                    S16_AT(a, 0x42) = 0;
                    S16_AT(a, 0x40) = 0;
                    S16_AT(a, 0x60) = 0;
                    D_800BF9FA = a[5] + 0x1B;
                    /* the last one: it breaks down */
                    if (++a[5] == 3) {
                        v.w = *(V3W *)(a + 0x2C);
                        v.h[3] -= 0xC8;
                        f_SpawnTransientEffectAtFixedPosition(0x208, &v, -0x32);
                        f_CopyPaletteRowInVram();
                    }
                }
            }
            break;
        case 4:
            S16_AT(a, 0x62) = -2;
            a[4] = 3;
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 *f_SpawnGranLateSequenceDestructionActor(void) {
    u8 *p = f_AllocateActorRecordByType(1, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 29;
    p[0x3] = 0;
    VOIDP_AT(p, 0x1C) = f_UpdateGranLateSequenceDestructionActor;
    return p;
}

extern u8 *f_SpawnMovementHintActor();
void f_UpdateEntranceHintActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->radius = 0xC8;
        actor->width = 0x190;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->onGround = 0;
        actor->heightOffset = 0x1F4;
        actor->height = 0x1F4;
        actor->state++;
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (actor->onGround != 0) {
                actor->unk14 = f_SpawnMovementHintActor(0x4A, 2);
                if (actor->unk14 != NULL) {
                    actor->subState++;
                }
            }
            break;
        case 1:
            if (actor->onGround == 0) {
                if (actor->unk14[4] < 2) {
                    actor->unk14[4] = 2;
                }
                actor->subState = 0;
            }
            break;
        }
        f_TestAndQueueActorForRender(actor);
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateInteractionZoneActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->behaviour = 0;
        actor->onGround = 0;
        actor->state++;
        switch (actor->subtype) {
        case 0:
            actor->radius = 0x12C;
            actor->width = 0x258;
            actor->heightOffset = 0x1F4;
            actor->height = 0x3E8;
            actor->zone = 0x10;
            POS_X(actor) = 0x37400000;
            POS_Y(actor) = 0xE6E70000;
            POS_Z(actor) = 0x3D540000;
            break;
        case 1:
            actor->radius = 0xC8;
            actor->width = 0x190;
            actor->heightOffset = 0x284;
            actor->height = 0x508;
            actor->zone = 0xF;
            POS_X(actor) = 0x30400000;
            POS_Y(actor) = 0xED9C0000;
            POS_Z(actor) = 0x3F160000;
            break;
        }
        actor->unk60 = actor->subtype;
        actor->subtype = 2;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        if (actor->unk60 == 1 && g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_PlaceInteractionZone0(void *arg0) {
    S16_AT(arg0, 0x80) = 0x12C;
    S16_AT(arg0, 0x82) = 0x258;
    S16_AT(arg0, 0x84) = 0x1F4;
    S16_AT(arg0, 0x86) = 0x3E8;
    S8_AT(arg0, 0x2A) = 0x10;
    S32_AT(arg0, 0x2C) = 0x37400000;
    S32_AT(arg0, 0x30) = 0xE6E70000;
    S32_AT(arg0, 0x34) = 0x3D540000;
}

void f_PlaceInteractionZone1(void *arg0) {
    S16_AT(arg0, 0x80) = 0xC8;
    S16_AT(arg0, 0x82) = 0x190;
    S16_AT(arg0, 0x84) = 0x284;
    S16_AT(arg0, 0x86) = 0x508;
    S8_AT(arg0, 0x2A) = 0xF;
    S32_AT(arg0, 0x2C) = 0x30400000;
    S32_AT(arg0, 0x30) = 0xED9C0000;
    S32_AT(arg0, 0x34) = 0x3F160000;
}

u8 *f_SpawnInteractionZoneActor(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(0, 1, 4, 31);

    if (p == NULL) {
        return NULL;
    }
    p->callback = f_UpdateInteractionZoneActor;
    p->subtype = b;
    p->rotZ = 0;
    p->rotY = 0;
    p->rotX = 0;
    AS_S32(p->linked) = actor;
    p->poolFlags = (p->poolFlags | 0x80);
    return p;
}

void f_UpdateFlameDousedByWater(Actor *actor)
{
    s32 v;

    if (g_TimeStopped != 0) {
        actor->flags = 1;
        actor->state = 1;
        return;
    }
    if (D_1F80027A != 0) {
        return;
    }
    switch (actor->subState) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        actor->flags = 1;
        actor->state = 1;
        break;
    case 6:
        switch (actor->step) {
        case 0:
            actor->step = 1;
            if (AS_U16(actor->scaleY) >= 0x901) {
                f_SpawnPoolWaterStreamActor(actor);
                actor->timer = 0x5A;
            }
            actor->flags = 1;
        case 1:
            if (AS_U16(actor->scaleY) > 0x200) {
                actor->scaleY -= 0x200;
            } else {
                actor->flags = 2;
                actor->step++;
            }
            break;
        case 2:
            if (actor->timer == 0) {
                actor->step = 3;
                actor->flags = 1;
            } else {
                actor->timer--;
            }
            break;
        case 3:
            actor->scaleY += 0x200;
            if (AS_U16(actor->scaleY) >= 0x1000) {
                actor->scaleY = 0x1000;
                actor->state = 1;
            }
            break;
        }
        v = (actor->unk60 * AS_U16(actor->scaleY)) / 4096;
        actor->height = v;
        actor->heightOffset = v;
        f_UpdateActorScaledModelTransforms(actor);
        break;
    }
}

void f_UpdateSceneryShrinkAndBreak(u8 *a)
{
    u8 *g = (u8 *)&g_GameState;
    u8 *t;
    u8 *t2;
    s32 v;

    if (g[3] != 0) {
        goto set;
    }
    switch (a[5]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    set:
        a[0] = 1;
        a[4] = 1;
        break;
    case 6:
        switch (a[6]) {
        case 0:
            a[0] = 2;
            g_ScriptedInteractionMode = 2;
            a[6]++;
        case 1:
            U16_AT(S32_AT(a, 0xC0), 0x3A) -= 0x400;
            if (U16_AT(S32_AT(a, 0xC0), 0x3A) < 0x400) {
                f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC0), 0x40), a + 0x2C, 0x400, 0xC);
                f_PlaySoundEffect(0xC, 0, 0);
                f_PlaySoundEffect(0x97, 0, 0);
                S32_AT(S32_AT(a, 0xC0), 0x40) = 0;
                t = g_CameraState_u8Array;
                a[6]++;
                t[0x64] = 8;
                S16_AT(t, 0x3A) = 0x2CDC;
                S16_AT(t, 0x3E) = -0x1B2B;
                S16_AT(t, 0x42) = 0x35A3;
            }
            break;
        case 2:
            t2 = g_CameraState_u8Array;
            v = U16_AT(t2, 0x3E) - 0x64;
            S16_AT(t2, 0x3E) = v;
            if ((s16)v < -0x1FA4) {
                g[0x196] |= 8;
                a[6]++;
                S16_AT(a, 0x40) = 0x5A;
            }
            break;
        case 3:
            if (--S16_AT(a, 0x40) == 0) {
                a[4] = 3;
                g_ScriptedInteractionMode = 0;
                g_CameraState_mode = 0;
            }
            break;
        }
        f_UpdateActorScaledModelTransforms(a);
        break;
    }
}

void f_UpdateScenerySquashAndRegrow(Actor *actor)
{
    u32 v;
    s32 t;

    if (D_1F80027A == 0) {
        if (actor->subState == 6) {
        switch (actor->step) {
        case 0:
            actor->step = 1;
            actor->flags = 1;
            actor->linked->unkBF = 1;
        case 1:
            v = AS_U16(actor->scaleY);
            if (v < 0x200) {
                actor->timer = 0x10;
                actor->step++;
            } else {
                actor->scaleY = v - 0x200;
            }
            break;
        case 2:
            if (actor->timer == 0) {
                actor->step = 3;
            } else {
                AS_U16(actor->timer)--;
            }
            break;
        case 3:
            AS_U16(actor->scaleY) += 0x200;
            if (AS_U16(actor->scaleY) >= 0x1000) {
                actor->scaleY = 0x1000;
                actor->state = 1;
            }
            break;
        }
        t = (actor->unk60 * AS_U16(actor->scaleY)) / 0x1000;
        actor->height = t;
        actor->heightOffset = t;
        f_UpdateActorScaledModelTransforms(actor);
        } else {
            actor->flags = 1;
            actor->state = 1;
        }
    }
}

typedef struct { u8 pad[0xD0]; s32 *p0; u8 pad2[8]; s32 *p1; } MidOwner;
#define FPV(p, o) (*(u8 * volatile *)((u8 *)(p) + (o)))
extern u8 g_StreamedAudioSeekHold_s8Array;
static inline void MID(Actor *actor)
{
    MidOwner *e = (MidOwner *)g_Tomba; actor->x = (e->p0[0xB] + e->p1[0xB]) / 2; actor->y = (e->p0[0xC] + e->p1[0xC]) / 2; actor->z = (e->p0[0xD] + e->p1[0xD]) / 2;
}
/* f_UpdateSceneryShrinkOnDefeat, inlined */
static inline void f_UpdateSceneryShrinkOnDefeat_inl(Actor *actor)
{
    u8 *c;

    switch (actor->subState) {
    case 0 ... 5:
        actor->flags = 1;
        actor->state = 1;
        break;
    case 6:
        switch (actor->step) {
        case 0:
            actor->flags = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            actor->step++;
        case 1:
            c = actor->parts[0];
            U16_AT(c, 0x3A) -= 0x400;
            if (U16_AT(actor->parts[0], 0x3A) < 0x400) {
                g_GameState.pad1[0x18B] |= 1;
                f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0x400, 0xC);
                f_PlaySoundEffect(0xC, 0, 0);
                actor->state = 3;
                f_PlaySoundEffect(0x97, 0, 0);
            }
            break;
        }
        f_UpdateActorScaledModelTransforms(actor);
        break;
    }
}
/* f_UpdatePipeAreaQuestSceneryState1, inlined */
static inline void f_UpdatePipeAreaQuestSceneryState1_inl(Actor *actor) {
    Tomba *tomba;

    switch (actor->subState) {
    case 0:
        if (D_800BF9FA == 0x17) {
            actor->flags = 2;
            tomba = g_Tomba;
            actor->x = (S32_AT(FPV((u8 *)tomba, 0xD0), 0x2C) + S32_AT(FPV((u8 *)tomba, 0xDC), 0x2C)) / 2;
            actor->y = (S32_AT(FPV((u8 *)tomba, 0xD0), 0x30) + S32_AT(FPV((u8 *)tomba, 0xDC), 0x30)) / 2;
            actor->z = (S32_AT(FPV((u8 *)tomba, 0xD0), 0x34) + S32_AT(FPV((u8 *)tomba, 0xDC), 0x34)) / 2;
        } else {
            actor->flags = 1;
            POS_X(actor) = 0x46E60000;
            POS_Y(actor) = 0xE53E0000;
            POS_Z(actor) = 0x23400000;
            actor->subState++;
        }
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    }
}
/* f_UpdateSceneryBreakCutscene, inlined */
static inline void f_UpdateSceneryBreakCutscene_inl(Actor *actor) {
    switch (actor->subState) {
    case 0 ... 5:
        actor->flags = 1;
        actor->state = 1;
        break;
    case 6:
        f_StartControllerVibration(0, 1, 0xC0, 4);
        D_800BF9FA = 0x19;
        f_BeginScriptedInteractionAudio(1, 1);
        f_ResetTombaControlState(g_Tomba);
        f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0x600, 8);
        f_PlaySoundEffect(0xC, 0, 0);
        f_PlaySoundEffectWithPitchOffset(0x97, 0);
        f_SetSharedScriptControlFlag(1);
        *(volatile u8 *)&g_StreamedAudioSeekHold_s8Array = 1;
        f_PlayOrStopVoiceLine(1);
        actor->state = 3;
        break;
    }
}
/* Shared lifecycle for five Pipe Area quest-scenery modes. The reviewed branches commit PipeAreaStuff
 * progress and advance GranProgress2 to 0x19 with effects and scripted control. */
void f_UpdatePipeAreaQuestSceneryActor(Actor *actor)
{
    u8 *e;
    GameState *g;

    switch (actor->state) {
    case 0:
        /* build it, by kind */
        switch (actor->subtype) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x19) != 0) {
                return;
            }
            actor->radius = 0x40;
            actor->width = 0xA4;
            actor->heightOffset = 0x8A;
            actor->height = 0x8A;
            actor->unk60 = actor->heightOffset;
            break;
        case 1:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x1E) != 0) {
                return;
            }
            actor->radius = 0x69;
            actor->width = 0xD2;
            actor->heightOffset = 0x92;
            actor->height = 0x92;
            break;
        case 2: /* It starts black and semi-transparent. */
            if (f_InitializeTwoPartRewardModel(actor) == 0) {
                return;
            }
            actor->tintB = 0;
            actor->tintG = 0;
            actor->tintR = 0;
            actor->renderMode &= 0xFD;
            MID(actor);
            actor->radius = 0x40;
            actor->width = 0x80;
            actor->heightOffset = 0x8C;
            actor->height = 0x8C;
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x30) != 0) {
                return;
            }
            actor->radius = 0x5A;
            actor->width = 0xB4;
            actor->heightOffset = 0xA0;
            actor->height = 0xCF;
            break;
        case 4: /* only in section 0x1A */
            if (g_AreaSection != 0x1A) {
                actor->state = 3;
                return;
            }
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x47) != 0) {
                return;
            }
            actor->radius = 0x64;
            actor->width = 0xC8;
            actor->heightOffset = 0x82;
            actor->height = 0x82;
            actor->unk60 = actor->heightOffset;
            AS_S32(actor->linked) = (s32)f_SpawnPipeAreaScenePropActorType7(actor);
            break;
        }
        actor->flags = 1;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1: /* nobody touches it */
        switch (actor->subtype) {
        case 0:
        case 1:
        case 3:
        case 4:
            f_TestAndQueueActorForRender(actor);
            break;
        case 2:
            f_UpdatePipeAreaQuestSceneryState1_inl(actor);
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2: /* touched */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subtype) {
        case 0:
            f_UpdateFlameDousedByWater(actor);
            actor->hitAngle = 0;
            return;
        case 1:
            f_UpdateSceneryShrinkOnDefeat_inl(actor);
            break;
        case 2:
            f_UpdateSceneryBreakCutscene_inl(actor);
            break;
        case 3:
            f_UpdateSceneryShrinkAndBreak(actor);
            actor->hitAngle = 0;
            return;
        case 4:
            f_UpdateScenerySquashAndRegrow(actor);
            actor->hitAngle = 0;
            return;
        }
        actor->hitAngle = 0;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSceneryShrinkOnDefeat(Actor *actor)
{
    u8 *c;

    switch (actor->subState) {
    case 0 ... 5:
        actor->flags = 1;
        actor->state = 1;
        break;
    case 6:
        switch (actor->step) {
        case 0:
            actor->flags = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            actor->step++;
        case 1:
            c = actor->parts[0];
            U16_AT(c, 0x3A) -= 0x400;
            if (U16_AT(actor->parts[0], 0x3A) < 0x400) {
                g_GameState.pad1[0x18B] |= 1;
                f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0x400, 0xC);
                f_PlaySoundEffect(0xC, 0, 0);
                actor->state = 3;
                f_PlaySoundEffect(0x97, 0, 0);
            }
            break;
        }
        f_UpdateActorScaledModelTransforms(actor);
        break;
    }
}

u8 *f_SpawnPipeAreaQuestSceneryActor(void) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 32;
    p[0x3] = 2;
    VOIDP_AT(p, 0x1C) = f_UpdatePipeAreaQuestSceneryActor;
    return p;
}

void f_UpdatePipeAreaQuestSceneryState1(Actor *actor) {
    Tomba *tomba;

    switch (actor->subState) {
    case 0:
        if (D_800BF9FA == 0x17) {
            actor->flags = 2;
            tomba = g_Tomba;
            actor->x = (S32_AT(FPV((u8 *)tomba, 0xD0), 0x2C) + S32_AT(FPV((u8 *)tomba, 0xDC), 0x2C)) / 2;
            actor->y = (S32_AT(FPV((u8 *)tomba, 0xD0), 0x30) + S32_AT(FPV((u8 *)tomba, 0xDC), 0x30)) / 2;
            actor->z = (S32_AT(FPV((u8 *)tomba, 0xD0), 0x34) + S32_AT(FPV((u8 *)tomba, 0xDC), 0x34)) / 2;
        } else {
            actor->flags = 1;
            POS_X(actor) = 0x46E60000;
            POS_Y(actor) = 0xE53E0000;
            POS_Z(actor) = 0x23400000;
            actor->subState++;
        }
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    }
}

void f_UpdateSceneryBreakCutscene(u8 *a) {
    switch (a[5]) {
    case 0 ... 5:
        a[0] = 1;
        a[4] = 1;
        break;
    case 6:
        f_StartControllerVibration(0, 1, 0xC0, 4);
        D_800BF9FA = 0x19;
        f_BeginScriptedInteractionAudio(1, 1);
        f_ResetTombaControlState(g_Tomba);
        f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), a + 0x2C, 0x600, 8);
        f_PlaySoundEffect(0xC, 0, 0);
        f_PlaySoundEffectWithPitchOffset(0x97, 0);
        f_SetSharedScriptControlFlag(1);
        *(volatile u8 *)&g_StreamedAudioSeekHold_s8Array = 1;
        f_PlayOrStopVoiceLine(1);
        a[4] = 3;
        break;
    }
}

extern PartPose D_80137A1C[3];
extern PartPose D_80137A34[3];
/* Configures the Magic Flower's three model parts from one of two coordinate/model-index tables and records
 * whether the watered model state is active. */
void f_SetMagicFlowerModelState(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            f_SetActorPartModel(a->parts[i], c, i);
            a->parts[i][0] = D_80137A1C[i].x;
            a->parts[i][1] = D_80137A1C[i].y;
            a->parts[i][2] = D_80137A1C[i].z;
        } else {
            f_SetActorPartModel(a->parts[i], c, i + 3);
            a->parts[i][0] = D_80137A34[i].x;
            a->parts[i][1] = D_80137A34[i].y;
            a->parts[i][2] = D_80137A34[i].z;
        }
    }
    a->pose = b;
}

extern u8 D_8001B7B0[];
void D_8004C930();
/* Runs a Magic Flower watering and bloom sequence. It records the flower bit in g_MagicFlowersWatered, shows
 * message 0x5B, changes the three-part model, spawns water/bloom effects, and handles the later contact
 * animation. */
void f_UpdateMagicFlowerWateringSequence(Actor *actor, s32 b) {
    u16 v;
    Actor *p;

    switch (actor->subState) {
    case 0:
        if (actor->onGround == 1) {
            actor->subState++;
            f_SetMagicFlowerModelState(actor, 0, b);
            f_StartActorSkeletalAnimation(actor, D_8001B7B0, 0);
            g_GameState.pad1[0x1A2] |= 1 << actor->subtype;
            f_QueueResourceMessage(0x5B, 0x41);
        }
        break;
    case 1:
        if (actor->onGround == 2) {
            actor->unk50 = 0;
            actor->subState++;
            f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x20);
        }
        break;
    case 2:
        v = (actor->unk50 + 0x100) & 0xFFF;
        actor->unk50 = v;
        if (v == 0) {
            actor->scaleY = 0x1000;
            actor->subState++;
            break;
        }
        if (v == 0xC00) {
            p = f_AllocateActor(actor, 0, 5, 4);
            if (p != NULL) {
                p->callback = D_8004C930;
                p->x = actor->x;
                p->y = actor->y - 0x78;
                p->z = actor->z;
                p->subtype = 0xC;
            }
            AS_PTR(actor->linked) = p;
        }
        actor->scaleY += (rsin(actor->unk50) << 8) >> 12;
        break;
    case 3:
        if (actor->linked->state == 3) {
            g_ScriptedInteractionMode = 0;
            actor->subState++;
        }
        break;
    case 4:
        if (actor->onGround == 1) {
            actor->unk52 = 0;
            actor->speed = 0x200;
            actor->subState++;
        }
        break;
    case 5:
        actor->unk52 = (actor->unk52 + 0x200) & 0xFFF;
        actor->rotZ = (rsin(actor->unk52) * actor->speed) >> 12;
        if (actor->unk52 == 0) {
            actor->subState++;
            actor->speed -= 0x80;
            f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x20);
        }
        break;
    case 6:
        actor->unk52 = (actor->unk52 + 0x200) & 0xFFF;
        actor->rotZ = (rsin(actor->unk52) * actor->speed) >> 12;
        if (actor->unk52 == 0) {
            actor->subState++;
        }
        break;
    case 7:
        if (actor->onGround == 2) {
            g_ScriptedInteractionMode = 0;
            actor->subState = 4;
        }
        break;
    }
}

extern u8 D_80137A1C_u8Array[];
void f_UpdateFlowerActor(u8 *a)
{
    s32 s = a[4];
    u8 *g;

    switch (s) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 3, *(s32 *)(g + 0x78), D_80137A1C_u8Array) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x7C);
            {
                u8 *st = (u8 *)&g_GameState;
                if (st[3] != 0) {
                    a[4] = 3;
                    goto dbl;
                }
                if ((st[0x1A3] >> a[3]) & 1) {
                    a[0x5E] = 0;
                    f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
                } else {
                    f_SetMagicFlowerModelState(a, 1, 0x1E);
                    f_StartActorSkeletalAnimation(a, D_8001B7B0, 1);
                }
            }
            a[0] = 1;
            *(s16 *)(a + 0x80) = 0x190;
            *(s16 *)(a + 0x82) = 0x320;
            *(s16 *)(a + 0x84) = 0xB4;
            *(s16 *)(a + 0x86) = 0xB4;
            a[0x29] = 0;
            a[0x2B] = 0;
            a[4]++;
            if (a[0x5E] == 0) {
                a[5] = 4;
            }
        dbl:
            *(s16 *)(a + 0x84) = *(s16 *)(a + 0x84) * 2;
            *(s16 *)(a + 0x86) = *(s16 *)(a + 0x86) * 2;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            switch (a[6]) {
            case 2:
                a[0] = s;
                a[6] = 0;
                g_UsingItem = 0;
            case 0:
                if (a[0x2B] == 3) {
                    *(s16 *)(a + 0x40) = 0x1E;
                    a[6]++;
                    if (a[0x5E] == 0) {
                        f_QueueResourceMessage(0x62, 0x41);
                    } else {
                        f_QueueResourceMessage(0x61, 0x41);
                    }
                    g_UsingItem = 1;
                }
                break;
            case 1:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 2;
                    a[6]++;
                }
                break;
            }
            f_UpdateMagicFlowerWateringSequence(a, 0x1E);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s16 g_GroundYaw_s16;
extern s16 g_GroundPitch;
typedef struct {
    u8 b[0x56];
    s16 h56;
    u8 pad58[8];
    s16 h60;
    s16 h62;
    u8 pad64[0x5C];
    u8 *parts[3];
} DoorActor;
/* Allocates and initializes the Evil Pig door's three model-part records, collision bounds, scale, color, and
 * orientation from its placement/model table. Returns nonzero when insufficient model slots are available. */
s32 f_InitializeEvilPigDoorActor(DoorActor *a, s16 *d) {
    s32 i;
    s32 n;
    s16 x, y;

    a->b[8] = 3;
    if (g_FreeModelPartCount < 3) {
        return 1;
    }
    n = 3;
    a->b[9] = n;
    a->b[0xD] = 4;
    S16_AT(a->b, 0x80) = 0x80;
    S16_AT(a->b, 0x82) = 0x100;
    S16_AT(a->b, 0x84) = 0xDC;
    S16_AT(a->b, 0x86) = 0x1C2;
    a->b[0xB] = 0;
    S16_AT(a->b, 0xB8) = 0x1000;
    S16_AT(a->b, 0xBA) = 0x1000;
    S16_AT(a->b, 0xBC) = 0x1000;
    for (i = 0; i < a->b[8]; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        S16_AT(a->parts[i], 6) = *d++;
        S16_AT(a->parts[i], 0) = *d++;
        S16_AT(a->parts[i], 2) = *d++;
        S16_AT(a->parts[i], 4) = *d++;
        S16_AT(a->parts[i], 8) = 0;
        S16_AT(a->parts[i], 0xA) = 0;
        S16_AT(a->parts[i], 0xC) = 0;
        S16_AT(a->parts[i], 0x38) = 0x1000;
        S16_AT(a->parts[i], 0x3A) = 0x1000;
        S16_AT(a->parts[i], 0x3C) = 0x1000;
        f_SetActorPartModel(a->parts[i], 0xC, *d++);
    }
    a->parts[0][0x3F] = 0x20;
    a->parts[1][0x3F] = 0xF0;
    a->parts[2][0x3F] = 0xF0;
    a->b[0x29] = 0;
    a->b[0x2B] = 0;
    f_ResolveActorAreaPlanePosition(a->b);
    f_ResolveActorTerrainSurfaceOrientation(a->b);
    x = g_GroundYaw_s16;
    y = g_GroundPitch;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    S16_AT(a->parts[0], 0xA) = S16_AT(a->b, 0x7C);
    return 0;
}

void f_InitializeEvilPigDoorState(Actor *actor, s32 b) {
    s32 i;
    s32 found;

    for (i = 0; i < g_GameState.pad1[0x12]; i++) {
        if ((g_GameState.pad1[0x13 + i] & 0x7F) == actor->unk7E) {
            found = 1;
            goto done;
        }
    }
    found = 0;
done:
    if (found == 0) {
        goto dead;
    }
    if ((g_GameState.pad1[0x1A8] >> actor->subtype) & 1) {
        actor->state = 3;
        return;
    }
    if (f_InitializeEvilPigDoorActor(actor, b) != 0) {
    dead:
        actor->state = 3;
        return;
    }
    if (g_GameState.pad1[0] == S16_AT(actor, 0x7A)) {
        S16_AT(actor->parts[1], 0xA) = 0x800;
        S16_AT(actor->parts[2], 0xA) = 0x800;
        actor->state = 1;
        actor->subState = 0;
        actor->behaviour = 2;
    } else if ((g_GameState.pad1[0x1A6] >> actor->subtype) & 1) {
        S16_AT(actor->parts[1], 0xA) = 0x800;
        S16_AT(actor->parts[2], 0xA) = 0x800;
        actor->flags = 1;
        actor->state = 1;
        actor->subState = 0;
        actor->behaviour = 1;
    } else {
        actor->subState++;
    }
}

extern u16 D_1F8000D6;
/* Runs the Evil Pig door opening transition: locks scene control, faces the door toward Tomba, rotates its two
 * leaves apart, waits, sets the persistent opened bit, and restores scene control. */
void f_OpenEvilPigDoor(u8 *a) {
    Tomba *tomba;

    switch (a[5]) {
    case 0:
        g_ScriptedInteractionMode = 2;
        D_800BF841 = 1;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(a + 0x2C);
        D_1F8000D6 = U16_AT(a, 0x32);
        a[5]++;
        break;
    case 1:
        if ((D_800E806E & 3) == 3) {
            tomba = g_Tomba;
            a[5]++;
            a[0x46] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(U16_AT(a, 0x36) - tomba->z), (s16)(U16_AT(a, 0x2E) - tomba->x)), S16_AT(a, 0x60), 0);
            f_PlaySoundEffect(0x17, -0x12, 0x1E);
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            S16_AT(PTR_AT(a, 0xC4), 0xA) -= 0x40;
            S16_AT(PTR_AT(a, 0xC8), 0xA) += 0x40;
            if (S16_AT(PTR_AT(a, 0xC4), 0xA) < -0x7FF) {
                a[5]++;
            }
        } else {
            S16_AT(PTR_AT(a, 0xC4), 0xA) += 0x40;
            S16_AT(PTR_AT(a, 0xC8), 0xA) -= 0x40;
            if (S16_AT(PTR_AT(a, 0xC4), 0xA) >= 0x800) {
                a[5]++;
            }
        }
        break;
    case 3:
        S16_AT(a, 0x40) = 30;
        a[5]++;
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            g_ScriptedInteractionMode = 0;
            D_800BF841 = 0;
            f_RestorePreviousCameraMode();
            g_GameState.pad1[0x1A6] |= 1 << a[3];
            a[0x5E] = 1;
            a[0] = 1;
            a[5] = 0;
        }
        break;
    }
}

/* Moves and fades Tomba into an open Evil Pig door after contact, then starts the door's table-selected warp
 * destination. */
void f_EnterEvilPigDoor(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 v;

    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0) {
            actor->subState = 1;
            v = f_TestWrappedAngleSide((s16)ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))), actor->unk60, 0);
            actor->animation = v;
            if (v == 0) {
                S16_AT(actor, 0x44) = 0x800;
            } else {
                S16_AT(actor, 0x44) = -0x800;
            }
        }
        break;
    case 1:
        if (tomba->y > actor->y) {
            tomba->y = AS_U16(tomba->y) - 20;
            if (tomba->y < actor->y) {
                tomba->y = AS_U16(actor->y);
            }
        } else if (tomba->y < actor->y) {
            tomba->y = AS_U16(tomba->y) + 20;
            if (tomba->y > actor->y) {
                tomba->y = AS_U16(actor->y);
            }
        }
        POS_X(tomba) += S16_AT(actor, 0x44) * tomba->velX;
        POS_Z(tomba) += S16_AT(actor, 0x44) * tomba->velZ;
        f_ResolveActorAreaPlanePosition(tomba);
        f_ResolveActorTerrainSurfaceOrientation(tomba);
        tomba->scaleX -= 0x80;
        tomba->scaleY -= 0x80;
        tomba->scaleZ -= 0x80;
        if (AS_U16(tomba->scaleX) < 0x101) {
            actor->subState++;
        }
        break;
    case 2:
        actor->subState = 3;
        g_GameplayPhase = 7;
        g_SceneState_u8Array[0x31] = 1;
        S16_AT(g_SceneState_u8Array, 0x32) = actor->unkBF << 4;
        break;
    }
}

extern u16 g_Camera_u16Array[];
extern u16 g_CameraState_u16Array[];
/* Runs the Evil Pig door destruction cutscene. It sets the persistent destroyed bit, locks camera/player state,
 * shakes and bursts all three model parts into effects, then removes the door and restores scene control. */
void f_DestroyEvilPigDoor(u8 *a, u16 *b) {
    s16 v[8];
    u8 *p;
    u8 *q;
    u16 t;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0x3C;
        a[5]++;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[5]++;
            g_ScriptedInteractionMode = 2;
            g_GameState.pad1[0x1A8] |= 1 << a[3];
            f_SetCameraMode(8);
            g_Camera_u16Array[1] = b[0];
            g_Camera_u16Array[3] = b[1];
            g_Camera_u16Array[5] = b[2];
            g_CameraState_u16Array[0x1D] = b[3];
            g_CameraState_u16Array[0x1F] = b[4];
            t = b[5];
            g_Tomba[4] = 4;
            g_Tomba[5] = 0x21;
            g_Tomba[6] = 0;
            g_CameraState_u16Array[0x21] = t;
        }
        break;
    case 2:
        if (D_800E806E == 3) {
            a[5]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x3C;
            a[5]++;
            v[1] = U16_AT(a, 0x2E);
            v[3] = U16_AT(a, 0x32) + 0x80;
            v[5] = U16_AT(a, 0x36);
            p = f_SpawnTransientEffectAtFixedPosition(0x15, v, -0x32);
            p[0x28] |= 0x80;
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(PTR_AT(a, 0xC0) + 0x40), v, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            q = a + 0x2C;
            f_SpawnEffectTemplateInstances(*(s32 *)(PTR_AT(a, 0xC0) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = U16_AT(PTR_AT(a, 0xC4), 0x2C);
            v[1] = U16_AT(PTR_AT(a, 0xC4), 0x30) + 0x80;
            v[1] = U16_AT(PTR_AT(a, 0xC4), 0x34);
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(PTR_AT(a, 0xC4) + 0x40), q, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(PTR_AT(a, 0xC4) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = U16_AT(PTR_AT(a, 0xC8), 0x2C);
            v[1] = U16_AT(PTR_AT(a, 0xC8), 0x30) + 0x80;
            v[1] = U16_AT(PTR_AT(a, 0xCC), 0x34);
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(PTR_AT(a, 0xC8) + 0x40), q, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(PTR_AT(a, 0xC8) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
        } else {
            S16_AT(PTR_AT(a, 0xC0), 2) = (g_FrameCounter & 1) * 6;
            S16_AT(PTR_AT(a, 0xC0), 0) = ((rand() & 3) - 2) * 6;
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == -1) {
            a[4] = 3;
            g_ScriptedInteractionMode = 0;
            f_RestorePreviousCameraMode();
        }
        a[1] = 0;
        break;
    }
}

extern ClutCycle D_80137B3C[];
extern s8 D_80138FF8[];
/* Initializes or advances the compact animated-texture stream used by the Evil Pig door scene and uploads its
 * selected frame. */
void f_UpdateEvilPigDoorAnimatedTexture(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_80138FF8[i] = 0;
        }
        return;
    }
    e = D_80137B3C;
    for (i = 0; i < 1; i++, e++) {
        if (--D_80138FF8[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_80138FF8[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Full Evil Pig Door lifecycle callback. It initializes the door from persistent travel state, updates its
 * animated texture, and routes open, enter, and destruction behavior. */
void f_HandleEvilPigDoorActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            f_UpdateEvilPigDoorAnimatedTexture(0);
            actor->unkBF = 0xC0;
            actor->unk7E = 0x19;
            actor->unk7C = 0x400;
            S16_AT(actor, 0x7A) = 0x5;
            S16_AT(actor, 0x78) = 0x22;
            actor->subState++;
        case 1:
            f_InitializeEvilPigDoorState(actor, D_80137B48);
            break;
        case 2:
            if (f_ApproximateVectorLength3D(g_TombaX_s16 - actor->x, g_TombaY_s16 - actor->y, g_TombaZ_s16 - actor->z) <= 1000
                && D_1F80027A == 0 && g_Tomba_u8 != 6 && D_800BF80D == 0) {
                actor->state = 1;
                actor->subState = 0;
                actor->behaviour = 0;
            }
            break;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateEvilPigDoorAnimatedTexture(1);
            f_UpdateActorScaledModelTransforms(actor);
        }
        switch (actor->behaviour) {
        case 0:
            f_OpenEvilPigDoor(actor);
            actor->onGround = 0;
            break;
        case 1:
            f_EnterEvilPigDoor(actor);
            actor->onGround = 0;
            break;
        case 2:
            f_DestroyEvilPigDoor(actor, D_80137B68);
            actor->onGround = 0;
            break;
        default:
            actor->onGround = 0;
            break;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    u32 tag;
    u32 rgb0;
    u16 x0, y0;
    u32 uv0;
    u32 rgb1;
    u16 x1, y1;
    u32 uv1;
    u32 rgb2;
    u16 x2, y2;
    u32 uv2;
    u32 rgb3;
    u16 x3, y3;
    u32 uv3;
} T2PolyGT4;
typedef struct { s16 vx, vy, vz, pad; } T2SVec;
typedef struct { s32 vx, vy, vz, pad; } T2Vec;
typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern u8 D_800BFA55;
#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
extern u32 *g_RenderOrderingTables_u32Ptr;
extern Mat g_ScratchMatrix0_Mat_2;
extern Mat g_ViewMatrix_Mat_2;
extern s32 D_1F800014[];
extern CamT g_Camera_CamT;
extern u8 D_80137E24[];
extern T2PolyGT4 *g_UiPrimitiveCursor_T2PolyGT4Ptr;
extern s32 D_1F800088;
extern s32 D_1F800080_s32;
extern s32 D_801387A8[];
extern s32 D_80138790[];
extern s32 D_8011587C[];
extern s32 D_80115864[];
extern s32 SquareRoot0();
extern s32 f_ProjectPointToScreen();
extern s32 atoi();
/* Draw the column of f_UpdateSteamColumnActor: the quads of D_80137E24 with its own scale and rotation, the texture
 * moved sideways by the frame of the animation, and one more sprite at its top (or bottom). */
void f_DrawOverlayGt4Batch(u8 *a)
{
    T2SVec v[4];
    T2Vec sc;
    T2SVec pos;
    s32 flg;
    s32 otz;
    T2PolyGT4 *p = g_UiPrimitiveCursor_T2PolyGT4Ptr;
    u8 *z = a + 0x60;
    s32 k = 8;
    s32 sh = (s8)(U16_AT(a, 0x40) >> 8) << 5;
    Mat *m;
    u8 *q;
    s32 w;
    s32 uv;
    s32 t;
    u32 *ot;

    m = &g_ScratchMatrix0_Mat_2;
    /* its matrix, times the camera's */
    RotMatrix_gte(a + 0x54, m);
    sc.vx = S16_AT(z, 8);
    sc.vy = S16_AT(z, 0xA);
    sc.vz = S16_AT(z, 0xC);
    ScaleMatrix(m, &sc);
    gte_MulMatrix0(&g_ViewMatrix_Mat_2, &g_ScratchMatrix0_Mat_2, &g_ScratchMatrix0_Mat_2);
    pos.vx = U16_AT(a, 0x2E);
    pos.vy = U16_AT(a, 0x32);
    pos.vz = U16_AT(a, 0x36);
    gte_ldv0(&pos);
    gte_rtv0();
    gte_stlvnl(D_1F800014);
    m->t[0] += g_Camera_CamT.x;
    m->t[1] += g_Camera_CamT.y;
    m->t[2] += g_Camera_CamT.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    q = D_80137E24;
    /* one quad at a time; the coordinates are bytes, times 8 */
    do {
        w = S32_AT(q, 4);
        v[0].vx = (s8)q[0x1C] * k;
        v[0].vy = (s8)q[0x1E] * k;
        v[0].vz = (s8)q[0xF] * k;
        v[1].vx = (s8)q[0x1D] * k;
        v[1].vy = (s8)q[0x1F] * k;
        v[1].vz = (s8)q[0x13] * k;
        v[2].vx = (s8)q[0x20] * k;
        v[2].vy = (s8)q[0x22] * k;
        v[2].vz = (s8)q[0x17] * k;
        v[3].vx = (s8)q[0x21] * k;
        v[3].vy = (s8)q[0x23] * k;
        v[3].vz = (s8)q[0x1B] * k;
        gte_ldv3(&v[0], &v[1], &v[2]);
        T2_rtpt4();
        gte_stflg(&flg);
        if (flg >= 0) {
            gte_stsxy3_gt4(p);
            gte_ldv0(&v[3]);
            T2_rtps4();
            gte_stflg(&flg);
            if (flg >= 0) {
                gte_stsxy(&p->x3);
                T2_avsz4n();
                gte_stotz(&otz);
                t = otz >> 10;
                otz = (otz >> t) + (t << 9);
                if ((u32)(otz - 4) >= 0x7FC) {
                    otz = -1;
                }
                if (otz >= 0) {
                    otz -= 100;
                    /* semi-transparent */
                    if (otz < 4) {
                        otz = 4;
                    }
                    p->rgb0 = (S32_AT(q, 0xC) & 0xFFFFFF) | 0x3E000000;
                    p->uv0 = S32_AT(q, 0);
                    p->uv1 = w & 0x7FFFFF;
                    uv = S32_AT(q, 8);
                    p->uv2 = uv;
                    p->uv3 = uv >> 16;
                    /* the frame of the animation: 32 texels each */
                    p->rgb1 = S32_AT(q, 0x10);
                    p->rgb2 = S32_AT(q, 0x14);
                    p->rgb3 = S32_AT(q, 0x18);
                    ((u8 *)&p->uv0)[0] += sh;
                    ((u8 *)&p->uv1)[0] += sh;
                    ((u8 *)&p->uv2)[0] += sh;
                    ((u8 *)&p->uv3)[0] += sh;
                    do {
                        u32 *e = g_RenderOrderingTables_u32Ptr;
                        e += otz;
                        p->tag = *e | 0x0C000000;
                        *e = (u32)p;
                    } while (0);
                    p++;
                }
            }
        }
        q += 0x24;
    } while (w > 0);
    g_UiPrimitiveCursor_T2PolyGT4Ptr = p;
    {
        u8 *z2 = a + 0x60;
        s32 n = (s8)(U16_AT(a, 0x40) >> 8);
        s32 *sc1 = &D_1F800080_s32;
        s32 *sc2 = &D_1F800084;

        f_SetEffectProjectionTransform(6);
        gte_ldv0(z2);
        /* the sprite at its end, by distance */
        if (f_ProjectEffectPointToScreenAndDepth(0) != 0) {
            return;
        }
        *sc1 -= 100;
        if (*sc1 < 4) {
            *sc1 = 4;
        }
        *sc2 = (*sc2 * S16_AT(z2, 0x10)) >> 11;
        D_1F800088 = *sc2;
        if (a[3] == 8) {
            f_DrawEffectPrimitiveListWithoutDepthCue(D_801387A8[n]);
        } else {
            f_DrawEffectPrimitiveListWithoutDepthCue(D_80138790[n]);
        }
    }
}

extern u8 D_801387C0[];
extern u8 D_80138160[];
void f_UpdateAreaEffect00(Actor *actor)
{
    u8 *p;
    u8 *s;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x40) = D_801387C0;
        AS_PTR(actor->resource) = D_801387C0;
        PTR_AT(actor, 0x50) = D_80138160;
        actor->state = 1;
        actor->subState = 0;
        actor->xFrac = (rand() >> 5) + 0x4E0A;
        actor->yFrac = (rand() >> 4) + 0x1F40;
        actor->x = -0x1770;
        actor->onGround = 0;
        actor->y = 0xA0;
    case 1:
        switch (actor->subState) {
        case 0:
            if (actor->x < -0x1A0E) {
                actor->subState = 1;
            } else {
                actor->x -= 0x1A;
                AS_S16(actor->xFrac) += -0x10 + (rand() >> 11);
                AS_S16(actor->yFrac) += -0x10 + (rand() >> 11);
            }
            break;
        case 1:
            p = PTR_AT(actor, 0x40);
            AS_PTR(actor->resource) = p;
            if (p == NULL) {
                actor->state = 2;
            }
            break;
        }
        if (f_TestEffectVisibility(actor) == 0) {
            f_ResolveEffectFourByteStreamPayload(actor);
            break;
        }
        s = g_Camera_u8Array;
        S16_AT(actor, 0x48) = -S16_AT(s, 0x20);
        S16_AT(actor, 0x4A) = -S16_AT(s, 0x22);
        actor->velZ = -S16_AT(s, 0x24);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_801387DC[];
extern u8 D_801387FC[];
extern u8 D_8013881C[];
void f_UpdateAreaEffect01(Actor *actor)
{
    u8 *o = actor->linked;
    register s32 v __asm__("$17");
    s32 w;
    s32 k;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x40) = D_8013881C;
        k = actor->subStep;
        if (k < 3 && k != 0) {
            PTR_AT(actor, 0x50) = D_801387FC;
        } else {
            PTR_AT(actor, 0x50) = D_801387DC;
        }
        actor->state = 1;
        actor->y = -0x32;
    case 1:
        AS_PTR(actor->resource) = PTR_AT(actor, 0x40);
        if (actor->resource == NULL) {
            PTR_AT(actor, 0x40) = D_8013881C;
            AS_PTR(actor->resource) = D_8013881C;
        }
        actor->active = o[1];
        if (actor->active != 0 && actor->subtype != 0x83) {
            switch (actor->subStep) {
            case 0:
                v = 0x1000100;
                break;
            case 1:
                v = 0x1800100;
                break;
            case 2:
                v = 0x2000100;
                break;
            case 3:
                v = 0x1000100;
                break;
            default:
                v = 0x2000100;
                break;
            }
            v += (rand() & 0x2F) << 16;
            POS_Z(actor) = v;
        }
        break;
    case 2:
        AS_PTR(actor->resource) = PTR_AT(actor, 0x40);
        if (actor->resource == NULL) {
            PTR_AT(actor, 0x40) = D_8013881C;
            AS_PTR(actor->resource) = D_8013881C;
        }
        w = actor->z;
        w -= 0x20;
        actor->active = 1;
        if (w < 0x61) {
            w = 0x60;
            actor->state = 3;
        }
        POS_Z(actor) = (w << 16) + 0x100;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80138184[];
extern u8 D_801382C8[];
void f_UpdateAreaEffect07(Actor *actor)
{
    u32 c;

    switch (actor->state) {
    case 0:
        U32_AT(actor, 0x50) = (u32)D_801382C8;
        U32_AT(actor, 0x58) = 0xC0000;
        U32_AT(actor, 0x5C) = 0x7F;
        AS_U32(actor->resource) = (u32)((u8 *)&actor->rotX);
        actor->y = -0x8C;
        actor->xFrac = 0x1ABF;
        actor->x = -0x1A47;
        U32_AT(actor, 0x54) = 0x22020;
        actor->velX = 0;
        actor->velY = 0;
        actor->velZ = 0;
        actor->onGround = 0;
        actor->yFrac = 0x24A4;
        actor->state = 1;
    case 1:
        c = U32_AT(actor, 0x54);
        if ((c & 0xFFFFFF) > 0x1FFFFF) {
            actor->state = 2;
            break;
        }
        actor->active = 1;
        U32_AT(actor, 0x54) = (c + U32_AT(actor, 0x58)) & 0xFFFFFF;
        U32_AT(actor, 0x54) |= U32_AT(actor, 0x5C) << 24;
        U32_AT(actor, 0x5C) -= 0x12;
        if (U32_AT(actor, 0x58) > 0x6FFFF) {
            U32_AT(actor, 0x58) += 0xFFFD0000;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_DrawPropGlow(Actor *actor)
{
    s16 v[4];
    s32 r;

    if (g_TimeStopped != 0) {
        return;
    }
    v[0] = actor->x;
    v[1] = actor->y;
    v[2] = actor->z;
    v[0] -= (S16_AT(actor->parts[0], 0x1C) * 0x80) >> 12;
    v[1] -= (S16_AT(actor->parts[0], 0x22) * 0x80) >> 12;
    v[2] -= (S16_AT(actor->parts[0], 0x28) * 0x80) >> 12;
    v[0] += (S16_AT(actor->parts[0], 0x1A) * 0x80) >> 12;
    v[1] += (S16_AT(actor->parts[0], 0x20) * 0x80) >> 12;
    v[2] += (S16_AT(actor->parts[0], 0x26) * 0x80) >> 12;
    f_SetEffectProjectionTransform(6);
    gte_ldv0(v);
    if (f_ProjectEffectPointToScreenAndDepth(-0x20) != 0) {
        return;
    }
    D_1F800088 = D_1F800084;
    r = (rand() & 0x3F) + 0x40;
    f_DrawGradientEllipseRing(0, 0x30, r | (r << 8), 0);
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
typedef struct {
    s16 x, y, z, pad;
} SVecE;
void f_DrawPoolWaterStream(Actor *actor) {
    SVecE v;
    s32 t;
    Actor *q = actor;

    f_SetEffectProjectionTransform(6);
    v.x = actor->x;
    v.y = actor->y;
    v.z = actor->z;
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(0) != 0) {
        f_ResolveEffectEightByteStreamPayload(actor);
    } else {
        t = *(volatile s32 *)&D_1F800084;
        *(volatile s32 *)&D_1F800090_s32 = 0;
        D_1F800088 = t;
        S32_AT(q, 0x64) = f_DrawProjectedSpriteDefinitionStream(S32_AT(q, 0x60), S32_AT(q, 0x70));
    }
}

void f_UpdateAreaEffect04(Actor *actor) {
    u8 *p;

    switch (actor->state) {
    case 0:
        actor->state = 1;
    case 1:
        actor->x -= 4;
        p = actor->sequence;
        AS_PTR(actor->zFrac) = p;
        if (p == NULL) {
            actor->state = 2;
            break;
        }
        if (f_TestEffectVisibility(actor) == 0) {
            f_ResolveEffectEightByteStreamPayload(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAreaEffect06(Actor *actor)
{
    u32 c;

    switch (actor->state) {
    case 0:
        U32_AT(actor, 0x50) = (u32)D_80138184;
        U32_AT(actor, 0x5C) = 0x7F;
        AS_U32(actor->resource) = (u32)((u8 *)&actor->rotX);
        U32_AT(actor, 0x54) = 0;
        U32_AT(actor, 0x58) = 0x101010;
        actor->velX = 0;
        actor->velY = 0;
        actor->velZ = 0;
        actor->onGround = 0;
        actor->y = -0x8C;
        actor->state = 1;
    case 1:
        c = U32_AT(actor, 0x54);
        if ((c & 0xFFFFFF) > 0x80807F) {
            actor->state = 2;
            break;
        }
        actor->active = 1;
        U32_AT(actor, 0x54) = (c + U32_AT(actor, 0x58)) & 0xFFFFFF;
        U32_AT(actor, 0x54) |= U32_AT(actor, 0x5C) << 24;
        U32_AT(actor, 0x58) += 0xFFFEFEFF;
        U32_AT(actor, 0x5C) -= 5;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_DrawEnemySpray(u8 *a) {
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    SVecE v;
    u8 *q = a + 0x60;
    u8 *s = PTR_AT(q, 4);
    u32 sc = U32_AT(a, 0x60);
    u8 k;
    s32 t, x;
    u32 m2, m1;

    if (s != NULL) {
        k = *s;
        if (k & 0x80) {
            PTR_AT(q, 8) = NULL;
            k &= 0x7F;
        } else {
            PTR_AT(q, 8) = s + 1;
        }
        v.x = S16_AT(a, 0x2E);
        v.y = S16_AT(a, 0x32);
        v.z = S16_AT(a, 0x36);
        AREA_gte_ldv0(&v);
        f_SetEffectProjectionTransform(6);
        if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
            t = *p84;
            m1 = t * (sc >> 16);
            m2 = t * (sc & 0xFFFF);
            x = M2C_FIELD(q, s32 **, 0xC)[k];
            *p88 = m1 >> 8;
            *p84 = m2 >> 8;
            f_DrawEffectPrimitiveListWithoutDepthCue(x);
        }
    }
}

void f_DrawEnemySprayParticles(u8 *a) {
    SVecE v;
    s32 *sp = &D_1F800084;
        u8 *q = a + 0x60;
        s32 m = S32_AT(a, 0x60);
        u32 sc = U32_AT(q, 0x10);
        s32 t, x;
        s32 *pp;
        u32 m1, m2, y;

    if (m != 0) {
        v.x = S16_AT(a, 0x2E);
        v.y = S16_AT(a, 0x32);
        v.z = S16_AT(a, 0x36);
        AREA_gte_ldv0(&v);
        f_SetEffectProjectionTransform(6);
        if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
            t = *sp;
            m1 = t * (sc >> 16);
            m2 = t * (sc & 0xFFFF);
            y = m1 >> 8;
            D_1F800088 = y;
            *sp = m2 >> 8;
            __asm__ volatile("ctc2 %0, $21; ctc2 %1, $22; ctc2 %2, $23" : : "r"(0), "r"(0), "r"(0));
            x = S32_AT(q, 0xC);
            pp = M2C_FIELD(q, s32 **, 8);
            D_1F800090_s32 = x;
            S32_AT(q, 4) = f_DrawProjectedSpriteDefinitionStream(m, *pp);
        }
    }
}

void f_UpdateAreaEffect08(Actor *actor) {
    u8 *p;

    switch (actor->state) {
    case 0:
        actor->state = 1;
    case 1:
        actor->x -= 0x12;
        p = actor->sequence;
        AS_PTR(actor->zFrac) = p;
        if (p == NULL) {
            actor->state = 2;
            break;
        }
        if (f_TestEffectVisibility(actor) == 0) {
            f_ResolveEffectEightByteStreamPayload(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateMythicalTowerOpeningEffect(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        S32_AT(a, 0x50) = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x32) = -50;
    case 1:
        if (g_FrameCounter & 1) {
            if (++S16_AT(a, 0x4E) == 25) {
                g_EventMythicalTowerOfCourage = 2;
                a[4] = 2;
            }
        }
        a[1] = 1;
        break;
    case 2:
        U32_AT(a, 0x50) += 0xCC;
        if (U32_AT(a, 0x50) >= 0x1000) {
            a[4] = 3;
        }
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090[];
extern u8 D_800A1CD4[];
extern u8 D_80137D94[];
extern s16 D_801388EC;
extern s16 D_801388EE;
extern s16 D_80139004;
extern s16 D_801388F0;
extern u8 D_80138AC0[];
void f_DrawMythicalTowerOpeningEffect(u8 *p) {
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = S32_AT(p, 0x50);
    f_SetEffectRenderTransform(p + 0x2C, D_800A1CD4, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_80137D94, S16_AT(p, 0x4E), S16_AT(p, 0x32), 0);
}

typedef struct { s32 a, b; } PairEC;
typedef struct { PairEC p[14]; } TblEC;
extern TblEC D_80109E00;
void f_UpdateAreaEffect11(u8 *a) {
    TblEC t = D_80109E00;

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x4C) = 0x400;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x4E) = 0;
        a[4] = 1;
        a[7] = 0xFF;
    case 1:
        if (++a[7] >= 14) {
            a[4] = 2;
            break;
        }
        { PairEC *q = &t.p[a[7]]; S32_AT(a, 0x3C) = q->a; S32_AT(a, 0x50) = q->b; }
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_DrawFourfoldRotatedEffect(u8 *p) {
    s32 *d = D_1F800090;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransformSpinX(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(S32_AT(p, 0x3C), 0, S16_AT(p, 0x32), 0);
        S16_AT(p, 0x4E) += 0x400;
    }
}

typedef struct {
    s32 vx, vy;
} T2Pt32;
typedef struct {
    u8 pad0[2];
    s16 x;
    u8 pad4[6];
    s16 y;
    u8 padC[0x14];
    s16 rx;
    u16 ry;
} T2CamD0;
extern T2CamD0 g_Camera_T2CamD0;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
extern u8 *g_FileTableEntry32;
extern u8 *g_FileTableEntry8;
extern u8 D_801388BC[];
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    s32 ang, r, dx, dz;
    u16 t;
    u8 *m;

    if (g_AreaSection >= 0xF) {
        PTR_AT(a, 0xC) = g_FileTableEntry32;
        D_80139000 = D_801388BC[g_Tomba_zone - 0x1B];
    } else {
        D_80139000 = 0;
        PTR_AT(a, 0xC) = g_FileTableEntry8;
    }
    c = &g_Camera_T2CamD0;
    {
        u16 v;
        u16 *mm = M2C_FIELD(a, u16 **, 0xC);
        v = mm[0];
        S16_AT(a, 8) = v;
        D_800A3F90 = 0x5780;
        v = mm[1];
        S16_AT(a, 0xA) = v;
    }
    t = c->ry;
    D_800A3F94 = 0x12C;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v0.vx = c->x;
    v0.vy = c->y;
    v1.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    v0.vx -= (rsin(-(s16)c->ry) * 0x3C0) >> 12;
    v0.vy -= (rcos(-(s16)c->ry) * 0x3C0) >> 12;
    r = abs(rsin(c->rx));
    dx = (rsin(-(s16)c->ry) * r) >> 12;
    dz = (rcos(-(s16)c->ry) * r) >> 12;
    dx = (dx * D_800A3F90 * 5) >> 16;
    dz = (dz * D_800A3F90 * 5) >> 16;
    v1.vx -= dx;
    v1.vy -= dz;
    v2.vx -= dx;
    v0.vx -= dx;
    v2.vy -= dz;
    v0.vy -= dz;
    v0.vx /= 640;
    v0.vy /= 640;
    v1.vx /= 640;
    v1.vy /= 640;
    v2.vx /= 640;
    v2.vy /= 640;
    a[6] = 0;
    f_MarkMineCellsInTriangle(a, &v0, &v1, &v2);
}

typedef struct { u8 pad[0x10]; s16 list[1]; } T2Grid;
s32 f_IsMineCellVisible(s32 x, s32 y);
static inline void row(u8 *a, s32 y, s32 xe, s32 l)
{
    s32 xs;
    s16 *p;
    u8 *g;
    u8 n;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (xe >= S16_AT(a, 8)) {
            xe = S16_AT(a, 8) - 1;
        }
        xs = l;
        if (xs < 0) {
            xs = 0;
        }
        g = (u8 *)&g_GameState;
        if (g[1] == 0x15 && xs < 0x1B) {
            xs = 0x1B;
        }
        p = *(s16 **)(a + 0xC);
        p += 2;
        p += xs * S16_AT(a, 0xA) + y;
        for (; xs <= xe; xs++) {
            if (*p != -1) {
                if (D_80139000 == 0 || (s16)f_IsMineCellVisible(xs, y) != 0) {
                    n = a[6];
                    if (n < 0xFE) {
                        a[6] = n + 1;
                        ((T2Grid *)a)->list[n] = *p;
                    }
                }
            }
            p += S16_AT(a, 0xA);
        }
    }
}
void f_MarkMineCellsInTriangle(u8 *a, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
{
    s32 x0, y0, x1, y1, x2, y2, t;
    s32 dx1, dx2, dy1, dy2;
    s32 l, r;
    s32 sl1, sl2, sl3;
    s32 y;

    x0 = p0->vx;
    y0 = p0->vy;
    x1 = p1->vx;
    y1 = p1->vy;
    x2 = p2->vx;
    y2 = p2->vy;
    if (y1 == y0 && y1 == y2) {
        return;
    }
    if (y1 < y0) {
        s32 t1 = x0; x0 = x1; x1 = t1;
        t1 = y0; y0 = y1; y1 = t1;
    }
    if (y2 < y0) {
        s32 t2 = x0; x0 = x2; x2 = t2;
        t2 = y0; y0 = y2; y2 = t2;
    }
    if (y2 < y1) {
        s32 t3 = x1; x1 = x2; x2 = t3;
        t3 = y1; y1 = y2; y2 = t3;
    }
    dx1 = x1 - x0;
    dx2 = x2 - x0;
    dy1 = y1 - y0;
    dy2 = y2 - y0;
    if (y1 == y0) {
        if (x0 < x1) {
            l = x0 << 16;
            r = x1 << 16;
        } else {
            l = x1 << 16;
            r = x0 << 16;
        }
        sl1 = 0;
    } else {
        r = x0 << 16;
        l = r;
        sl1 = (dx1 << 16) / dy1;
    }
    r += 0x10000;
    if (y1 == y2) {
        sl2 = 0;
    } else {
        sl2 = ((x2 - x1) << 16) / (y2 - y1);
    }
    sl3 = (dx2 << 16) / dy2;
    if (-dy2 * dx1 + dx2 * dy1 > 0) {
        for (y = y0; y < y1; y++) {
            row(a, y, r >> 16, l >> 16);
            l += sl1;
            r += sl3;
        }
        for (; y <= y2; y++) {
            row(a, y, r >> 16, l >> 16);
            l += sl2;
            r += sl3;
        }
    } else {
        for (y = y0; y < y1; y++) {
            row(a, y, r >> 16, l >> 16);
            r += sl1;
            l += sl3;
        }
        for (; y <= y2; y++) {
            row(a, y, r >> 16, l >> 16);
            l += sl3;
            r += sl2;
        }
    }
}

s32 f_IsMineCellVisible(s32 x, s32 y) {
    return D_80138FFC_u8Ptr[y * 52 + x] & D_80139000;
}

extern s8 *D_80138FFC;
/* Reads the size of the area's mesh grid from its header. */
void f_InitializeMeshCellGrid(u8 *a)
{
    s8 **t = g_FileTable;
    u16 *p = (u16 *)t[8];
    u16 v;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    v = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = v;
    D_80138FFC = t[9];
}

typedef struct {
    u32 tag;
    u32 rgb0;
    u16 x0, y0;
    u32 uv0;
    u32 rgb1;
    u16 x1, y1;
    u32 uv1;
    u32 rgb2;
    u16 x2, y2;
    u16 uv2;
    u16 pad;
} T2PolyGT3;
extern void *g_UiPrimitiveCursor_voidPtr;
extern u8 D_801388EC_u8;
extern u8 D_801388EE_u8;
/* Triangle version of f_DrawOverlayGt4Batch_8013000C: draw a batch of textured triangles with a depth cue. Mode bits: 0-1
 * depth by the furthest / nearest corner, 8 the corners move like water, 0x40 hidden while g_ContactAngle is
 * set, 4 random flicker, 0x10 scrolling texture. */
u32 *f_DrawOverlayGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 b, e;
    u32 *o;
    u32 *q;
    u32 *r;

    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt3(p);
                /* only if a corner is inside the screen */
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    mode = c >> 24;
                    T2_stsz1(&D_1F800084);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C);
                    /* the depth to sort by */
                    switch (mode & 3) {
                    case 1:
                        if (D_1F800084 > D_1F800088) {
                            b = D_1F80008C;
                            if (b < D_1F800084) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C;
                            if (b < D_1F800088) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        if (D_1F800084 < D_1F800088) {
                            b = D_1F80008C;
                            if (D_1F800084 < b) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C;
                            if (D_1F800088 < b) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    default:
                        T2_avsz3();
                        T2_stotz(otz);
                        break;
                    }
                    e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        /* Moving like water: each corner goes round on its own phase. */
                        if (mode & 8) {
                            if (((u16 *)f)[10] & 1) {
                                p->x0 += rcos(D_80139004 + ((s16 *)f)[8]) >> 9;
                            } else {
                                p->x0 -= rcos(D_80139004 + ((s16 *)f)[8]) >> 9;
                            }
                            if (((u16 *)f)[11] & 1) {
                                p->x1 += rcos(D_80139004 + ((s16 *)f)[12]) >> 9;
                            } else {
                                p->x1 -= rcos(D_80139004 + ((s16 *)f)[12]) >> 9;
                            }
                            if (((u16 *)f)[16] & 1) {
                                p->x2 += rcos(D_80139004 + ((s16 *)f)[14]) >> 9;
                            } else {
                                p->x2 -= rcos(D_80139004 + ((s16 *)f)[14]) >> 9;
                            }
                            p->y0 += rsin(D_80139004 + ((s16 *)f)[10]) >> 9;
                            p->y1 += rsin(D_80139004 + ((s16 *)f)[11]) >> 9;
                            p->y2 += rsin(D_80139004 + ((s16 *)f)[16]) >> 9;
                            *otz += 150;
                            if (*otz >= 2048) {
                                *otz = 2047;
                            }
                        } else if (mode & 0x40) {
                            if (g_ContactAngle != 0) {
                                goto next;
                            }
                        } else if (mode & 4) {
                            /* each corner flickers */
                            q = &p->rgb0;
                            D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                            T2_lddp(D_1F800084 / 4 + ((u32)D_1F800080_s32 >> 22));
                            T2_ldrgb(p->rgb0);
                            T2_dpcs();
                            T2_strgb(q);
                            q = &p->rgb1;
                            D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                            T2_lddp(D_1F800088 / 4 + ((u32)D_1F800080_s32 >> 22));
                            T2_ldrgb(p->rgb1);
                            T2_dpcs();
                            T2_strgb(q);
                            q = &p->rgb2;
                            D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                            T2_lddp(D_1F80008C / 4 + ((u32)D_1F800080_s32 >> 22));
                            T2_ldrgb(p->rgb2);
                            T2_dpcs();
                            T2_strgb(q);
                        } else {
                            /* the ordinary depth cue */
                            r = &p->rgb0;
                            T2_lddp(D_1F800084 >> 2);
                            T2_ldrgb(p->rgb0);
                            T2_dpcs();
                            T2_strgb(r);
                            r = &p->rgb1;
                            T2_lddp(D_1F800088 >> 2);
                            T2_ldrgb(p->rgb1);
                            T2_dpcs();
                            T2_strgb(r);
                            r = &p->rgb2;
                            T2_lddp(D_1F80008C >> 2);
                            T2_ldrgb(p->rgb2);
                            T2_dpcs();
                            T2_strgb(r);
                        }
                        /* The texture scrolls. */
                        if (mode & 0x10) {
                            ((u8 *)&p->uv0)[0] += D_801388EC_u8;
                            ((u8 *)&p->uv0)[1] += D_801388EE_u8;
                            ((u8 *)&p->uv1)[0] += D_801388EC_u8;
                            ((u8 *)&p->uv1)[1] += D_801388EE_u8;
                            ((u8 *)&p->uv2)[0] += D_801388EC_u8;
                            ((u8 *)&p->uv2)[1] += D_801388EE_u8;
                        }
                        do {
                            o = ot + *otz;
                            p->tag = *o | 0x09000000;
                            *o = (u32)p;
                        } while (0);
                        do {
                            p++;
                        } while (0);
                    }
                }
            }
        }
    next:
        f += 9;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

/* Draw a batch of textured quads with a depth cue. The top byte of the second colour is the mode: bits 0-1
 * depth by the furthest (1) or the nearest (2) corner instead of the average; 0x80 with 8 / 0x10 / 0x20 /
 * 0x40 makes that corner flicker, 4 all of them; 0x40 alone hides the quad while g_ContactAngle is set; 0x10
 * alone scrolls the texture. */
u32 *f_DrawOverlayGt4Batch_8013000C(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 w;
    u32 mode;
    s32 a, a2, b, v;
    u32 *o;
    u32 *q;
    u32 *r;

    T2_ldrgb(0x3C808080);
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c & 0xF0F0F0;
                T2_rtps();
                p->rgb3 = (c << 4) & 0xF0F0F0;
                p->uv1 = f[3];
                T2_stflg(flg);
                if (*flg >= 0) {
                    T2_stsxy(&p->x3);
                    /* only if a corner is inside the screen */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        T2_stsz0(&D_1F800084);
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C);
                        T2_stsz3(&D_1F800090_s32);
                        switch (mode & 3) {
                        case 1: /* the furthest corner */
                            a = D_1F800084 > D_1F800088 ? D_1F800084 : D_1F800088;
                            b = D_1F80008C > D_1F800090_s32 ? D_1F80008C : D_1F800090_s32;
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2: /* the nearest one */
                            a2 = D_1F800084 < D_1F800088 ? D_1F800084 : D_1F800088;
                            b = D_1F80008C < D_1F800090_s32 ? D_1F80008C : D_1F800090_s32;
                            if (a2 < b) {
                                b = a2;
                            }
                            *otz = b >> 2;
                            break;
                        default: /* The ordering table gets coarser with the distance. */
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        b = *otz >> 10;
                        *otz = (*otz >> b) + (b << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* one bit for each corner that flickers */
                            if (mode & 0x80) {
                                if (mode & 8) {
                                    q = &p->rgb0;
                                    D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                    T2_lddp(D_1F800084 / 4 + ((u32)D_1F800080_s32 >> 22));
                                    T2_ldrgb(p->rgb0);
                                    T2_dpcs();
                                    T2_strgb(q);
                                }
                                if (mode & 0x10) {
                                    q = &p->rgb1;
                                    D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                    T2_lddp(D_1F800088 / 4 + ((u32)D_1F800080_s32 >> 22));
                                    T2_ldrgb(p->rgb1);
                                    T2_dpcs();
                                    T2_strgb(q);
                                }
                                if (mode & 0x20) {
                                    q = &p->rgb2;
                                    D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                    T2_lddp(D_1F80008C / 4 + ((u32)D_1F800080_s32 >> 22));
                                    T2_ldrgb(p->rgb2);
                                    T2_dpcs();
                                    T2_strgb(q);
                                }
                                if (mode & 0x40) {
                                    q = &p->rgb3;
                                    D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                    T2_lddp(D_1F800090_s32 / 4 + ((u32)D_1F800080_s32 >> 22));
                                    T2_ldrgb(p->rgb3);
                                    T2_dpcs();
                                    T2_strgb(q);
                                }
                                goto link;
                            } else if (mode & 0x40) {
                                if (g_ContactAngle != 0) {
                                    goto next;
                                }
                            } else if (mode & 4) {
                                q = &p->rgb0;
                                D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                T2_lddp(D_1F800084 / 4 + ((u32)D_1F800080_s32 >> 22));
                                T2_ldrgb(p->rgb0);
                                T2_dpcs();
                                T2_strgb(q);
                                q = &p->rgb1;
                                D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                T2_lddp(D_1F800088 / 4 + ((u32)D_1F800080_s32 >> 22));
                                T2_ldrgb(p->rgb1);
                                T2_dpcs();
                                T2_strgb(q);
                                q = &p->rgb2;
                                D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                T2_lddp(D_1F80008C / 4 + ((u32)D_1F800080_s32 >> 22));
                                T2_ldrgb(p->rgb2);
                                T2_dpcs();
                                T2_strgb(q);
                                q = &p->rgb3;
                                D_1F800080_s32 = D_1F800080_s32 * 0x41C64E6D + 0x3039;
                                T2_lddp(D_1F800090_s32 / 4 + ((u32)D_1F800080_s32 >> 22));
                                T2_ldrgb(p->rgb3);
                                T2_dpcs();
                                T2_strgb(q);
                            } else {
                                r = &p->rgb0;
                                T2_lddp(D_1F800084 >> 2);
                                T2_ldrgb(p->rgb0);
                                T2_dpcs();
                                T2_strgb(r);
                                r = &p->rgb1;
                                T2_lddp(D_1F800088 >> 2);
                                T2_ldrgb(p->rgb1);
                                T2_dpcs();
                                T2_strgb(r);
                                r = &p->rgb2;
                                T2_lddp(D_1F80008C >> 2);
                                T2_ldrgb(p->rgb2);
                                T2_dpcs();
                                T2_strgb(r);
                                r = &p->rgb3;
                                T2_lddp(D_1F800090_s32 >> 2);
                                T2_ldrgb(p->rgb3);
                                T2_dpcs();
                                T2_strgb(r);
                            }
                            if (mode & 0x10) {
                                ((u8 *)&p->uv0)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv0)[1] += D_801388EE_u8;
                                ((u8 *)&p->uv1)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv1)[1] += D_801388EE_u8;
                                ((u8 *)&p->uv2)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv2)[1] += D_801388EE_u8;
                                ((u8 *)&p->uv3)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv3)[1] += D_801388EE_u8;
                            }
                        link:
                            do {
                                o = ot + *otz;
                                p->tag = *o | 0x0C000000;
                                *o = (u32)p;
                            } while (0);
                            p++;
                        }
                    }
                }
            }
        }
    next:
        f += 11;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

extern s32 D_1F80008C_s32;
extern s32 D_1F800084_s32;
/* Draw a batch of textured triangles without depth cue. Mode bits: 0-1 depth by the furthest / nearest
 * corner, 8 the corners move like water, 0x40 hidden while g_ContactAngle is set, 0x10 scrolling texture. */
u32 *f_DrawOverlayGt3Batch_80130838(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, b, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt3(p);
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    T2_stsz1(&D_1F800084_s32);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C_s32);
                    mode = c >> 24;
                    /* hidden while g_ContactAngle is set */
                    if ((mode & 0x40) && g_ContactAngle != 0) {
                        goto next;
                    }
                    /* the depth to sort by */
                    switch (mode & 3) {
                    case 1:
                        if (D_1F800084_s32 > D_1F800088) {
                            b = D_1F80008C_s32;
                            if (b < D_1F800084_s32) {
                                b = D_1F800084_s32;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_s32;
                            if (b < D_1F800088) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        if (D_1F800084_s32 < D_1F800088) {
                            b = D_1F80008C_s32;
                            if (D_1F800084_s32 < b) {
                                b = D_1F800084_s32;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_s32;
                            if (D_1F800088 < b) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    default:
                        T2_avsz3();
                        T2_stotz(otz);
                        break;
                    }
                    e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        /* Moving like water: each corner goes round on its own phase. */
                        if (mode & 8) {
                            if (((u16 *)f)[10] & 1) {
                                p->x0 += rcos(D_80139004 + ((s16 *)f)[8]) >> 9;
                            } else {
                                p->x0 -= rcos(D_80139004 + ((s16 *)f)[8]) >> 9;
                            }
                            if (((u16 *)f)[11] & 1) {
                                p->x1 += rcos(D_80139004 + ((s16 *)f)[12]) >> 9;
                            } else {
                                p->x1 -= rcos(D_80139004 + ((s16 *)f)[12]) >> 9;
                            }
                            if (((u16 *)f)[16] & 1) {
                                p->x2 += rcos(D_80139004 + ((s16 *)f)[14]) >> 9;
                            } else {
                                p->x2 -= rcos(D_80139004 + ((s16 *)f)[14]) >> 9;
                            }
                            p->y0 += rsin(D_80139004 + ((s16 *)f)[10]) >> 9;
                            p->y1 += rsin(D_80139004 + ((s16 *)f)[11]) >> 9;
                            p->y2 += rsin(D_80139004 + ((s16 *)f)[16]) >> 9;
                            *otz += 128;
                            if (*otz >= 2048) {
                                *otz = 2047;
                            }
                        } else if (mode & 0x10) {
                            /* The texture scrolls. */
                            ((u8 *)&p->uv0)[0] += D_801388EC_u8;
                            ((u8 *)&p->uv0)[1] += D_801388EE_u8;
                            ((u8 *)&p->uv1)[0] += D_801388EC_u8;
                            ((u8 *)&p->uv1)[1] += D_801388EE_u8;
                            ((u8 *)&p->uv2)[0] += D_801388EC_u8;
                            ((u8 *)&p->uv2)[1] += D_801388EE_u8;
                        }
                        do {
                            o = ot + *otz;
                            p->tag = *o | 0x09000000;
                            *o = (u32)p;
                        } while (0);
                        p++;
                    }
                }
            }
        }
    next:
        f += 9;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

u32 *f_DrawOverlayGt4Batch_80130D9C(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 w;
    u32 mode;
    s32 a, a2, b, v;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c & 0xF0F0F0;
                T2_rtps();
                p->rgb3 = (c << 4) & 0xF0F0F0;
                p->uv1 = f[3];
                T2_stflg(flg);
                if (*flg >= 0) {
                    T2_stsxy(&p->x3);
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        if ((mode & 0x40) && g_ContactAngle != 0) {
                            goto next;
                        }
                        T2_stsz0(&D_1F800084_s32);
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C_s32);
                        T2_stsz3(&D_1F800090_s32);
                        switch (mode & 3) {
                        case 1:
a = D_1F800084_s32 > D_1F800088 ? D_1F800084_s32 : D_1F800088;
b = D_1F80008C_s32 > D_1F800090_s32 ? D_1F80008C_s32 : D_1F800090_s32;
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
a2 = D_1F800084_s32 < D_1F800088 ? D_1F800084_s32 : D_1F800088;
b = D_1F80008C_s32 < D_1F800090_s32 ? D_1F80008C_s32 : D_1F800090_s32;
                            if (a2 < b) {
                                b = a2;
                            }
                            *otz = b >> 2;
                            break;
                        default:
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        b = *otz >> 10;
                        *otz = (*otz >> b) + (b << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            if (mode & 0x10) {
                                ((u8 *)&p->uv0)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv0)[1] += D_801388EE_u8;
                                ((u8 *)&p->uv1)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv1)[1] += D_801388EE_u8;
                                ((u8 *)&p->uv2)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv2)[1] += D_801388EE_u8;
                                ((u8 *)&p->uv3)[0] += D_801388EC_u8;
                                ((u8 *)&p->uv3)[1] += D_801388EE_u8;
                            }
                            do {
                                o = ot + *otz;
                                p->tag = *o | 0x0C000000;
                                *o = (u32)p;
                            } while (0);
                            p++;
                        }
                    }
                }
            }
        }
    next:
        f += 11;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

typedef struct { s16 x, y, w, h; } Rect311FC;
typedef struct { s16 vx, vy, vz, pad; } SVec311FC;
typedef struct { u16 x, z; } Base311FC;
typedef struct { u8 a, b, c, d, fl; } Face311FC;
typedef struct { u32 tag, rgb0; u16 x0, y0; u32 uv0, rgb1; u16 x1, y1; u32 uv1, rgb2; u16 x2, y2; u32 uv2, rgb3; u16 x3, y3; u32 uv3; } Gt4_311FC;
extern u16 D_80138ABC;
extern u16 D_80139014[];
extern SVec311FC D_80139094[];
extern Base311FC D_801388F4[];
extern Face311FC D_801389E0[];
#define TW_CODE_311FC(r) (0xE2000000 | (((u8)(r).y >> 3) << 15) | (((u8)(r).x >> 3) << 10) | ((((-(r).h) & 0xFF) >> 3) << 5) | (((-(r).w) & 0xFF) >> 3))
#define CPW_311FC(src, dst) __asm__ volatile("lw $11, %0; nop; sw $11, %1" : : "m"(src), "m"(dst) : "$11", "memory")
#define LDV3_311FC(a, b, c) __asm__ volatile("lwc2 $0, 0(%0); lwc2 $1, 4(%0); lwc2 $2, 0(%1); lwc2 $3, 4(%1); lwc2 $4, 0(%2); lwc2 $5, 4(%2)" : : "r"(a), "r"(b), "r"(c))
#define LDV0_311FC(a) __asm__ volatile("lwc2 $0, 0(%0); lwc2 $1, 4(%0)" : : "r"(a))
#define STSXY3_311FC(p) __asm__ volatile("swc2 $12, 8(%0); swc2 $13, 20(%0); swc2 $14, 32(%0)" : : "r"(p) : "memory")
#define STSXY_311FC(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")

/* Water-surface mesh: 59 animated vertices, 44 textured quads between two texture-window primitives.
 * The do-while(0) wraps and the statement order reproduce retail's scheduling. */
void f_DrawLavaSurfaceStrip(void)
{
    Rect311FC r;
    u32 c[3];
    u32 c3;
    Gt4_311FC *p;
    u32 *ot;
    s32 i;
    s32 cnt, bx;
    s32 a, sn, cs;
    u8 fl;
    Face311FC *f;
    u8 *p0;
    s32 t, u, bx2, u2, w0;
    u32 tw;

    /* The texture scrolls down through a 64 x 64 window: the first primitive sets it. */
    p0 = g_UiPrimitiveCursor;
    cnt = D_80138ABC;
    r.x = 0;
    r.y = 0;
    r.w = 0;
    r.h = 0;
    cnt++;
    cnt &= 0x3F;
    D_80138ABC = cnt;
    ot = g_RenderOrderingTables;
    bx = D_801388EC;
    p0[3] = 2;
    tw = TW_CODE_311FC(r);
    *(u32 *)(p0 + 8) = 0;
    do {
        u = cnt << 8;
        t = bx | 0x30730000;
        w0 = u | t;
    } while (0);
    bx2 = bx + 0x3F;
    do {
        *(u32 *)(p0 + 4) = tw;
        c[0] = w0;
    } while (0);
    t = bx2 | 0xC0000;
    c[1] = u | t;
    u2 = (cnt + 0x3F) << 8;
    c[2] = u2 | bx;
    c3 = u2 | bx2;
    do {
        *(u32 *)p0 = ot[0x7FF] | 0x02000000;
        ot[0x7FF] = (u32)p0;
    } while (0);
    p0 += 0xC;
    g_UiPrimitiveCursor = p0;
    p = (Gt4_311FC *)p0;
    /* The surface: each vertex goes round its place on its own phase. */
    for (i = 0; i < 0x3B; i++) {
        a = (s16)D_80139014[i];
        sn = rcos(a) >> 4;
        cs = rsin(a) >> 4;
        t = rcos(a >> 2);
        D_80139094[i].vx = D_801388F4[i].x + sn;
        D_80139094[i].vz = D_801388F4[i].z + cs;
        D_80139094[i].vy = (t >> 6) - 0x7D0;
        /* odd and even vertices go opposite ways, at random speeds */
        if (i & 1) {
            s32 rv = rand();
            s32 x = D_80139014[i] + 0x10;
            D_80139014[i] = x + (rv >> 10);
        } else {
            s32 rv = rand();
            s32 x = D_80139014[i] - 0x10;
            D_80139014[i] = x - (rv >> 10);
        }
    }
    i = 0;
    /* the quads */
    for (; i < 0x2C; i++) {
        f = &D_801389E0[i];
        LDV3_311FC(&D_80139094[f->a], &D_80139094[f->b], &D_80139094[f->c]);
        CPW_311FC(c[0], p->uv0);
        __asm__ volatile(".word 0x4A280030");
        CPW_311FC(c[1], p->uv1);
        STSXY3_311FC(p);
        LDV0_311FC(&D_80139094[f->d]);
        CPW_311FC(c[2], p->uv2);
        __asm__ volatile(".word 0x4A180001");
        p->uv3 = c3;
        STSXY_311FC(&p->x3);
        if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
            (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
            fl = f->fl;
            /* one bit for each corner: lit or black */
            if (fl & 1) p->rgb3 = 0x808080; else p->rgb3 = 0;
            if (fl & 2) p->rgb2 = 0x808080; else p->rgb2 = 0;
            if (fl & 4) p->rgb1 = 0x808080; else p->rgb1 = 0;
            if (fl & 8) p->rgb0 = 0x3C808080; else p->rgb0 = 0x3C000000;
            do {
                p->tag = ot[0x7FF] | 0x0C000000;
                ot[0x7FF] = (u32)p;
            } while (0);
            p++;
        }
    }
    g_UiPrimitiveCursor = (u8 *)p;
    r.w = 0x40; r.h = 0x40;
    r.x = D_801388EC; r.y = D_801388EE;
    ((u8 *)p)[3] = 2;
    *(u32 *)((u8 *)p + 4) = TW_CODE_311FC(r);
    /* the second primitive puts the texture window back */
    *(u32 *)((u8 *)p + 8) = 0;
    do {
    *(u32 *)p = ot[0x7FF] | 0x02000000;
    ot[0x7FF] = (u32)p;
    } while (0);
    g_UiPrimitiveCursor = (u8 *)p + 0xC;
}

/* Triangle version of f_DrawOverlayFoggedGt4Batch: textured triangles that get dark with the distance to Tomba; dp != 0 =
 * one darkness for all of it. */
u32 *f_DrawOverlayFoggedGt3Batch(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *otz = (s32 *)0x1F800004;
    u32 c;
    u32 mode;
    s32 b;
    s32 d0, d1, d2;
    u32 *o;

    rgb = 0x34808080;
    T2_ldrgb(&rgb);
    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        if (!(*(s32 *)0x1F800000 & 0x80000000)) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz((s32 *)0x1F800000);
            if (*(s32 *)0x1F800000 > 0) {
                T2_stsxy3_gt3(p);
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    T2_stsz1(&D_1F800084_s32);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C_s32);
                    mode = c >> 24;
                    /* hidden while g_ContactAngle is set */
                    if ((mode & 0x40) && g_ContactAngle != 0) {
                        goto next;
                    }
                    /* the depth to sort by */
                    switch (mode & 3) {
                    case 1:
                    case 3:
                        if (D_1F800084_s32 > D_1F800088) {
                            b = D_1F80008C_s32;
                            if (b < D_1F800084_s32) {
                                b = D_1F800084_s32;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_s32;
                            if (b < D_1F800088) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        if (D_1F800084_s32 < D_1F800088) {
                            b = D_1F80008C_s32;
                            if (D_1F800084_s32 < b) {
                                b = D_1F800084_s32;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_s32;
                            if (D_1F800088 < b) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    default:
                        T2_avsz3();
                        T2_stotz(otz);
                        break;
                    }
                    /* a little behind */
                    if (mode & 8) {
                        *otz += 128;
                        if (*otz >= 2048) {
                            *otz = 2047;
                        }
                    }
                    b = *otz >> 10;
                    *otz = (*otz >> b) + (b << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        /* the distance from Tomba to each corner */
                        if (dp != 0) {
                            d0 = d1 = d2 = dp;
                        } else {
                            d0 = f_ApproximateVectorLength3D(((s16 *)f)[8] - g_TombaX, ((s16 *)f)[9] - g_TombaY_s16, ((s16 *)f)[10] - g_TombaZ) * 2;
                            d1 = f_ApproximateVectorLength3D(((s16 *)f)[12] - g_TombaX, ((s16 *)f)[13] - g_TombaY_s16, ((s16 *)f)[11] - g_TombaZ) * 2;
                            d2 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX, ((s16 *)f)[15] - g_TombaY_s16, ((s16 *)f)[16] - g_TombaZ) * 2;
                            if (d0 > 0x4000) {
                                d0 = 0x4000;
                            }
                            if (d1 > 0x4000) {
                                d1 = 0x4000;
                            }
                            if (d2 > 0x4000) {
                                d2 = 0x4000;
                            }
                        }
                        T2_lddp(d0);
                        T2_ldrgb(p->rgb0);
                        T2_dpcs();
                        T2_strgb(&p->rgb0);
                        T2_lddp(d1);
                        T2_ldrgb(p->rgb1);
                        T2_dpcs();
                        T2_strgb(&p->rgb1);
                        T2_lddp(d2);
                        T2_ldrgb(p->rgb2);
                        T2_dpcs();
                        T2_strgb(&p->rgb2);
                        do {
                            o = ot + *otz;
                            p->tag = *o | 0x09000000;
                            *o = (u32)p;
                        } while (0);
                        p++;
                    }
                }
            }
        }
    next:
        f += 9;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

/* Draw a batch of textured quads that get dark with the distance to Tomba (not to the camera); dp != 0 = one
 * darkness for all of it. */
u32 *f_DrawOverlayFoggedGt4Batch(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *otz = (s32 *)0x1F800004;
    u32 c;
    u32 w;
    u32 mode;
    s32 a, b, v;
    s32 d0, d1, d2, d3;
    u32 *o;

    rgb = 0x3C808080;
    T2_ldrgb(&rgb);
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        if (*(s32 *)0x1F800000 >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz((s32 *)0x1F800000);
            if (*(s32 *)0x1F800000 > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c & 0xF0F0F0;
                T2_rtps();
                p->rgb3 = (c << 4) & 0xF0F0F0;
                p->uv1 = f[3];
                T2_stflg((s32 *)0x1F800000);
                if (*(s32 *)0x1F800000 >= 0) {
                    T2_stsxy(&p->x3);
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        /* hidden while g_ContactAngle is set */
                        if ((mode & 0x40) && g_ContactAngle != 0) {
                            goto next;
                        }
                        T2_stsz0(&D_1F800084_s32);
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C_s32);
                        T2_stsz3(&D_1F800090_s32);
                        /* the depth to sort by */
                        switch (mode & 3) {
                        case 1:
                        case 3:
                            a = D_1F800088;
                            if (a < D_1F800084_s32) {
                                a = D_1F800084_s32;
                            }
                            b = D_1F800090_s32;
                            if (b < D_1F80008C_s32) {
                                b = D_1F80008C_s32;
                            }
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
                            a = D_1F800088;
                            if (D_1F800084_s32 < a) {
                                a = D_1F800084_s32;
                            }
                            b = D_1F800090_s32;
                            if (D_1F80008C_s32 < b) {
                                b = D_1F80008C_s32;
                            }
                            if (a < b) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        default:
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        /* a little behind */
                        if (mode & 8) {
                            *otz += 128;
                            if (*otz >= 2048) {
                                *otz = 2047;
                            }
                        }
                        b = *otz >> 10;
                        *otz = (*otz >> b) + (b << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* the distance from Tomba to each corner */
                            if (dp != 0) {
                                d0 = d1 = d2 = d3 = dp;
                            } else {
                                d0 = f_ApproximateVectorLength3D(((s16 *)f)[10] - g_TombaX, ((s16 *)f)[11] - g_TombaY_s16, ((s16 *)f)[12] - g_TombaZ) * 2;
                                d1 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX, ((s16 *)f)[15] - g_TombaY_s16, ((s16 *)f)[13] - g_TombaZ) * 2;
                                d2 = f_ApproximateVectorLength3D(((s16 *)f)[16] - g_TombaX, ((s16 *)f)[17] - g_TombaY_s16, ((s16 *)f)[18] - g_TombaZ) * 2;
                                d3 = f_ApproximateVectorLength3D(((s16 *)f)[20] - g_TombaX, ((s16 *)f)[21] - g_TombaY_s16, ((s16 *)f)[19] - g_TombaZ) * 2;
                                if (d0 > 0x4000) {
                                    d0 = 0x4000;
                                }
                                if (d1 > 0x4000) {
                                    d1 = 0x4000;
                                }
                                if (d2 > 0x4000) {
                                    d2 = 0x4000;
                                }
                                if (d3 > 0x4000) {
                                    d3 = 0x4000;
                                }
                            }
                            T2_lddp(d0);
                            T2_ldrgb(p->rgb0);
                            T2_dpcs();
                            T2_strgb(&p->rgb0);
                            T2_lddp(d1);
                            T2_ldrgb(p->rgb1);
                            T2_dpcs();
                            T2_strgb(&p->rgb1);
                            T2_lddp(d2);
                            T2_ldrgb(p->rgb2);
                            T2_dpcs();
                            T2_strgb(&p->rgb2);
                            T2_lddp(d3);
                            T2_ldrgb(p->rgb3);
                            T2_dpcs();
                            T2_strgb(&p->rgb3);
                            do {
                                o = ot + *otz;
                                p->tag = *o | 0x0C000000;
                                *o = (u32)p;
                            } while (0);
                            p++;
                        }
                    }
                }
            }
        }
    next:
        f += 11;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

/* Turns the palettes in a VRAM rectangle grey, 16 colours at a time. */
void f_ConvertVramRectToGrayscale(RECT16 *a) {
    RECT16 r;
    u16 buf[16];
    s32 i, j, k;
    u16 c;
    u16 g;
    s32 cr, cg, cb;

    r.w = 16;
    r.h = 1;
    for (i = 0; i < a->w; i += 16) {
        r.x = a->x + i;
        r.y = a->y;
        for (j = 0; j < a->h; j++) {
            StoreImage(&r, buf);
            DrawSync(0);
            for (k = 0; k < 16; k++) {
                c = buf[k];
                cg = c >> 5;
                cb = c >> 10;
                cr = c & 0x1F;
                g = cr * 77 + (cg & 0x1F) * 150 + (cb & 0x1F) * 29;
                g >>= 8;
                c &= 0x8000;
                if (g >= 32) {
                    g = 31;
                }
                buf[k] = c | (g << 10) | (g << 5) | g;
            }
            LoadImage(&r, buf);
            DrawSync(0);
            r.y++;
        }
    }
}

typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} RpPartList;
extern u8 g_ViewMatrix[];
/* Renders A01 environment batches with separate exterior purified/unpurified and interior paths, including
 * the Mythical Tower-dependent exterior effect flag. */
void f_RenderPipeAreaEnvironment(RpPartList *a)
{
    s32 x;
    if (a->count == 0) {
        return;
    }
    if (g_EventMythicalTowerOfCourage >= 2) {
        g_ContactAngle = 1;
    } else {
        g_ContactAngle = 0;
    }
    D_80139004 += 0x20 + (rand() >> 12);
    x = rand();
    D_1F800080_u8Ptr = (u8 *)((x << 16) | rand());
    gte_SetRotMatrix(g_ViewMatrix);
    gte_SetTransMatrix(g_ViewMatrix);
    if (g_TimeStopped != 0) {
u16 *p;
    u16 *end;
    void *ot;
    u32 *tbl;
    u32 *e;
    u32 v;
    void *r;
        p = a->list;
        end = &a->list[a->count];
        ot = g_RenderOrderingTables_voidPtr;
        tbl = a->tbl;
        gte_ldfcdir(0, 0, 0);
        for (; p < end; p++) {
            e = &tbl[*p];
            v = *e;
            r = f_DrawOverlayFoggedGt3Batch(e + 1, ot, v & 0xFFFF, 0);
            f_DrawOverlayFoggedGt4Batch(r, ot, v >> 16, 0);
        }
    } else {
        if (--D_801388F0 <= 0) {
            D_801388EC += 0x40;
            if (D_801388EC >= 0x100) {
                D_801388EC = 0;
                D_801388EE = (D_801388EE + 0x40) & 0x7F;
            }
            D_801388F0 = 3;
        }
        if (g_PurifiedAreas & 2) {
u16 *p;
    u16 *end;
    void *ot;
    u32 *tbl;
    u32 *e;
    u32 v;
    void *r;
            p = a->list;
            end = &a->list[a->count];
            ot = g_RenderOrderingTables_voidPtr;
            tbl = a->tbl;
            for (; p < end; p++) {
                e = &tbl[*p];
                v = *e;
                r = f_DrawOverlayGt3Batch_80130838(e + 1, ot, v & 0xFFFF);
                f_DrawOverlayGt4Batch_80130D9C(r, ot, v >> 16);
            }
        } else {
u16 *p;
    u16 *end;
    void *ot;
    u32 *tbl;
    u32 *e;
    u32 v;
    void *r;
            gte_ldfcdir(0x500, 0, 0);
            p = a->list;
            end = &a->list[a->count];
            ot = g_RenderOrderingTables_voidPtr;
            tbl = a->tbl;
            for (; p < end; p++) {
                e = &tbl[*p];
                v = *e;
                r = f_DrawOverlayGt3Batch(e + 1, ot, v & 0xFFFF);
                f_DrawOverlayGt4Batch_8013000C(r, ot, v >> 16);
            }
            if (g_AreaSection < 0xF) {
                f_DrawLavaSurfaceStrip();
            }
        }
    }
}

#define K_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define K_ldrgb(r0) __asm__ volatile("lw $24, %0;" "nop;" "mtc2 $24, $6" : : "m"(*(r0)) : "$24")
#define K_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define K_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
static inline void K_depth2(s32 z, u32 *c)
{
    K_lddp(z >> 2);
    K_ldrgb(c);
    K_dpcs();
    K_strgb2(c);
}
u32 *f_DrawOverlayGt3Batch_80132690(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
    u32 m = 0xFFF0F0F0;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, b, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->rgb1 = c & m;
            T2_stopz(flg);
            if (*flg > 0) {
                do {
                    T2_stsxy3_gt3(p);
                } while (0);
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    p->rgb2 = (c << 4) & m;
                    T2_stsz1(&sz[0]);
                    T2_stsz2(&sz[1]);
                    T2_stsz3(&sz[2]);
                    mode = c >> 24;
                    switch (mode) {
                    case 1:
                        a = sz[0];
                        b = sz[1];
                        if (b < a) {
                            e = sz[2];
                            if (e < a) {
                                e = a;
                            }
                            *otz = e >> 2;
                        } else {
                            e = sz[2];
                            if (e < b) {
                                e = b;
                            }
                            *otz = e >> 2;
                        }
                        break;
                    case 2:
                        a = sz[0];
                        b = sz[1];
                        if (a < b) {
                            e = sz[2];
                            if (a < e) {
                                e = a;
                            }
                            *otz = e >> 2;
                        } else {
                            e = sz[2];
                            if (b < e) {
                                e = b;
                            }
                            *otz = e >> 2;
                        }
                        break;
                    default:
                        T2_avsz3();
                        T2_stotz(otz);
                        break;
                    }
                    e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        K_depth2(sz[0], &p->rgb0);
                        K_depth2(sz[1], &p->rgb1);
                        K_depth2(sz[2], &p->rgb2);
                        p->uv2 = ((u16 *)f)[0x11];
                        do {
                            o = ot + *otz;
                            p->tag = *o | 0x09000000;
                            *o = (u32)p;
                        } while (0);
                        p++;
                    }
                }
            }
        }
        f += 9;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

/* Draw a batch of textured quads with a depth cue. Mode: 1 depth by the furthest corner, 2 by the nearest,
 * else the average. */
u32 *f_DrawOverlayGt4Batch_801329C4(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
    u32 m = 0xFFF0F0F0;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, b, v, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3p(f);
        c = f[0];
        p->rgb0 = c & m;
        T2_rtpt();
        p->rgb1 = (c << 4) & m;
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c & m;
                T2_rtps();
                p->rgb3 = (c << 4) & m;
                p->uv1 = f[3];
                T2_stflg(flg);
                if (*flg >= 0) {
                    T2_stsxy(&p->x3);
                    /* only if a corner is inside the screen */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        p->uv1 = f[3];
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
                        mode = c >> 24;
                        switch (mode) {
                        case 1: /* the furthest corner */
                            a = sz[1];
                            if (a < sz[0]) {
                                a = sz[0];
                            }
                            b = sz[3];
                            if (b < sz[2]) {
                                do {
                                    b = sz[2];
                                } while (0);
                            }
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2: /* the nearest one */
                            a = sz[1];
                            if (sz[0] < a) {
                                a = sz[0];
                            }
                            b = sz[3];
                            if (sz[2] < b) {
                                b = sz[2];
                            }
                            if (a < b) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        default:
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        /* the depth cue of each corner */
                        if (*otz >= 0) {
                            K_depth2(sz[0], &p->rgb0);
                            K_depth2(sz[1], &p->rgb1);
                            K_depth2(sz[2], &p->rgb2);
                            K_depth2(sz[3], &p->rgb3);
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            do {
                                o = ot + *otz;
                                p->tag = *o | 0x0C000000;
                                *o = (u32)p;
                            } while (0);
                            p++;
                        }
                    }
                }
            }
        }
        f += 11;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

extern s16 *D_1F80028C;
u32 *f_DrawOverlayGt3Batch_80132690();
u32 *f_DrawOverlayGt4Batch_801329C4();
/* Draws a model with the drawing routines of this area. */
void f_DrawAreaModelBatches(u32 *a0, void *a1)
{
    u32 *s1;
    s32 s0;
    u32 w;
    s16 *o;

    s1 = a0;
    if (g_TimeStopped) {
        o = (s16 *)D_1F80028C;
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = f_ApproximateVectorLength3D(x - g_TombaX_s16, y - g_TombaY_s16, z - g_TombaZ_s16) << 1; }
        a0 += 4;
        gte_ldfcdir(0, 0, 0);
        w = *s1;
        f_DrawOverlayFoggedGt4Batch(f_DrawOverlayFoggedGt3Batch(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        gte_ldfcdir(0x500, 0, 0);
        if (g_InsideWeaponlessInterior != 0) {
            f_DrawModelPrimitiveBatches(a0, a1);
        } else {
            a0 += 4;
            do {
                w = *s1;
            } while (0);
            f_DrawOverlayGt4Batch_801329C4(f_DrawOverlayGt3Batch_80132690(a0, a1, w & 0xFFFF), a1, w >> 16);
        }
    }
}

#define AREA_gte_lddp(r0) __asm__ volatile("mtc2	%0, $8" : : "r"(r0))
#define AREA_gte_ldrgb_r(r0) __asm__ volatile("mtc2	%0, $6" : : "r"(r0))
#define AREA_gte_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define AREA_gte_strgb(r0) __asm__ volatile("swc2	$22, 0( %0 )" : : "r"(r0) : "memory")
extern u32 D_1F800080;
void f_AddRandomDepthCueToColor(u32 *p, s32 b) {
    u32 s = D_1F800080 * 0x41C64E6D + 0x3039;

    D_1F800080 = s;
    AREA_gte_lddp(b / 4 + (s >> 22));
    AREA_gte_ldrgb_r(*p);
    AREA_gte_dpcs();
    AREA_gte_strgb(p);
}

void f_InitializeLavaPalettes(void) {
    u32 i;
    u8 *p;

    D_801388EC = 0;
    D_801388EE = 0;
    D_80139004 = 0;
    D_801388F0 = 0;
    if (g_TimeStopped != 0) {
        for (i = 0, p = D_80138AC0; i < 6; i++, p += 8) {
            f_ConvertVramRectToGrayscale(p);
        }
    }
}

void f_DrawOverlayGt4Batch();
/* A column of steam or light that grows and shrinks (timer2 = its size, up to 0x100): subState 0 off, 1
 * grows, 2 on, 3 shrinks, 0x20 goes away for good. */
void f_UpdateSteamColumnActor(Actor *actor) {
    u8 *b = (u8 *)&actor->unk60;
    s32 y;
    s32 x;
    s32 v;
    u8 t;

    switch (actor->state) {
    case 0:
        actor->renderKind = 0x20;
        S32_AT(actor, 0x18) = (s32)f_DrawOverlayGt4Batch;
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->flags = 2;
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        actor->subStep = 0;
        actor->timer = 0;
        /* 23 grow, stay, shrink */
        actor->timer2 = 0;
        actor->onGround = 0;
        actor->speed = 0;
    case 1:
        switch (actor->subState) {
        case 0:
            t = actor->subStep;
            actor->subStep += 0xFF;
            if (t == 0) {
                actor->subState = 1;
                actor->flags = 1;
            }
            break;
        case 1:
            actor->timer2 += 0xC;
            if (actor->timer2 >= 0x100) {
                actor->timer2 = 0x100;
                actor->subState = 2;
                actor->subStep = 0x28;
            }
            break;
        case 2:
            actor->subStep += 0xFF;
            break;
        case 3:
            actor->timer2 -= 0xC;
            if (actor->timer2 <= 0) {
                actor->timer2 = 0;
                actor->subState = 0;
                actor->subStep = 0x28;
            }
            break;
        case 0x20:
            actor->timer2 -= 0xC;
            if (actor->timer2 <= 0) {
                actor->timer2 = 0;
                actor->subState++;
            }
            break;
        case 0x21: /* the animation, six frames */
            actor->state = 3;
            break;
        }
        actor->timer += 0x100;
        /* the bigger one of subtype 7 once the progress bit is set */
        if (actor->timer >= 0x600) {
            actor->timer -= 0x600;
        }
        if (actor->subtype == 7 && (D_800BFA06 & 8) && actor->timer2 < 0x180) {
            actor->timer2 += 4;
        }
        y = actor->timer2 * 24;
        x = actor->timer2 * 704;
        S16_AT(b, 8) = S16_AT(b, 0xC) = y / 32;
        /* its size */
        if (S16_AT(b, 8) < 0x1000) {
            S16_AT(b, 8) = S16_AT(b, 0xC) = 0x1000;
        }
        do {
        switch (actor->subtype) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
        case 7:
            S16_AT(b, 0xA) = x / 32;
            break;
        case 4:
            S16_AT(b, 0xA) = x / 45;
            break;
        case 8:
            S16_AT(b, 0xA) = -x / 45;
            break;
        case 6:
            S16_AT(b, 0xA) = x / 45;
            break;
        case 9:
            S16_AT(b, 0xA) = x / 32;
            break;
        }
        } while (0);
        S16_AT(b, 0) = AS_U16(actor->x);
        S16_AT(b, 4) = AS_U16(actor->z);
        /* its place: most grow upwards, subtype 8 downwards */
        switch (actor->subtype) {
        case 4:
            S16_AT(b, 2) = AS_U16(actor->y) - (actor->timer2 * 504) / 256;
            break;
        case 8:
            S16_AT(b, 2) = AS_U16(actor->y) + (actor->timer2 * 504) / 256;
            break;
        case 6:
            S16_AT(b, 2) = AS_U16(actor->y) - (actor->timer2 * 504) / 256;
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
        case 7:
        case 9:
            S16_AT(b, 2) = AS_U16(actor->y) - (actor->timer2 * 896) / 256;
            break;
        }
        S16_AT(b, 0x10) = actor->timer2 * 16;
        /* the box to touch it */
        if (actor->subtype != 8) {
            actor->heightOffset = actor->height = AS_U16(actor->y) - U16_AT(b, 2) + 0xC8;
        } else {
            s32 t;
            actor->heightOffset = 0;
            t = actor->y - S16_AT(b, 2);
            t = abs(t);
            actor->height = t + 0xC8;
        }
        actor->radius = 0x64;
        actor->width = 0xC8;
        S16_AT(actor, 0x54) = 0;
        actor->rotY = -g_CameraYaw;
        actor->rotZ = 0;
        /* speed grows at random while something is in it, and goes down when it is empty. */
        if (actor->onGround != 0) {
            switch (rand() & 3) {
            case 0:
                v = 0x20;
                break;
            case 1:
                v = 0x18;
                break;
            case 2:
                v = 0x40;
                break;
            default:
                v = 0x10;
                break;
            }
            actor->speed += v;
            if (actor->speed > 0x1000) {
                actor->speed = 0x1000;
            }
        } else {
            actor->speed -= 0x10;
            if (actor->speed < 0) {
                actor->speed = 0;
            }
        }
        f_MarkAndQueueActorForRenderByClass(actor);
        actor->onGround = 0;
        break;
    case 2:
        /* told to go away */
        if (actor->subState == 0x80) {
            actor->subState = 0x20;
            actor->flags = 2;
            actor->state = 1;
            f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(D_1F8000E2 - AS_U16(actor->y)));
            break;
        }
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSteamColumnActor();
extern s16 D_80138AF0[][3];
u8 *f_SpawnSteamColumnActor(u8 *owner, s16 k) {
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = f_UpdateSteamColumnActor;
    p[2] = 0x12;
    *(u8 **)(p + 0x10) = owner;
    p[3] = k;
    *(s16 *)(p + 0x2E) = D_80138AF0[k][0];
    *(s16 *)(p + 0x32) = D_80138AF0[k][1];
    *(s16 *)(p + 0x36) = D_80138AF0[k][2];
    return p;
}

extern s16 D_80137C2C[];
void f_DrawPoolWaterStream();
static inline u8 *SpawnNext_362c(u8 *owner)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = f_UpdatePoolWaterStreamActor;
    PTR_AT(p, 0x10) = owner;
    p[2] = 0x1A;
    p[3] = 0;
    return p;
}
void f_UpdatePoolWaterStreamActor(Actor *actor)
{
    s32 vec[4];
    s16 *t;
    u8 *q;
    s32 v;
    u16 x;

    switch (actor->state) {
    case 0:
        actor->renderKind = 0x20;
        VOIDP_AT(actor, 0x18) = f_DrawPoolWaterStream;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0xC8;
        actor->state = 1;
        actor->flags = 1;
        t = D_80137C2C;
        x = t[0];
        actor->height = 0x190;
        actor->timer = 0;
        S16_AT(actor, 0x70) = x;
        actor->scriptCommand = t[1];
        S32_AT(actor, 0x60) = (s32)(t + 2);
        S32_AT(actor, 0x64) = (s32)(t + 2);
        actor->x = 0x5238;
        actor->y = -0x1C8B;
        actor->z = 0x2340;
        actor->unk68 = AS_U16(actor->x) + 0x40 - (rand() & 0x7F);
        v = (rand() & 0x7F) + 0x100;
        actor->unk6A = AS_U16(actor->y) + v;
        actor->unk6C = AS_U16(actor->z) + 0x10 - (rand() & 0x1F);
        actor->unk6E = 0;
    case 1:
        actor->timer++;
        if (actor->timer == 7 && actor->subtype < 0xC) {
            q = SpawnNext_362c(actor->linked);
            q[3] = actor->subtype + 1;
        }
        if (actor->timer >= 0x10 || (S32_AT(actor, 0x60) = S32_AT(actor, 0x64)) == 0 || actor->y >= -0x1770) {
            actor->state = 2;
        } else if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdatePoolWaterStreamState1(actor);
            if (((g_FrameCounter + actor->subtype) & 7) == 0) {
                ((s16 *)vec)[1] = AS_U16(actor->unk68);
                ((s16 *)vec)[3] = AS_U16(actor->unk6A);
                ((s16 *)vec)[5] = AS_U16(actor->unk6C);
                actor->unk68 = AS_U16(actor->unk68) + 0x80 - (rand() & 0xFF);
                actor->unk6A = AS_U16(actor->unk6A) - 0x64;
                actor->unk6C = AS_U16(actor->unk6C) + 0x40 - (rand() & 0x7F);
                f_SpawnTransientEffectAtFixedPosition(0xD, vec, -0x1E);
            }
            actor->unk6E--;
            if (actor->unk6E <= 0) {
                f_PlaySoundEffect(2, -0xE, 0);
                actor->unk6E = 9;
            }
        }
        actor->y = AS_U16(actor->y) + 0x10;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnPoolWaterStreamActor(Actor *actor) {
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_UpdatePoolWaterStreamActor;
    S32_AT(p, 0x10) = actor;
    p[0x2] = 26;
    p[0x3] = 0;
    return p;
}

extern u8 D_80138B8C[];
extern u8 D_80138B6C[];
extern u8 D_80137BE8[];
void f_DrawEnemySpray();
void f_DrawEnemySprayParticles();
static inline void ApplyVelocity_3958(Actor *actor)
{
    POS_X(actor) += actor->unk4E << 8;
    POS_Y(actor) += actor->unk50 << 8;
    POS_Z(actor) += actor->unk52 << 8;
    f_TestAndQueueActorForRender(actor);
}
/* A short-lived sprite: subtype 0 a puff that rises for five frames, 1 a drop or a bubble that goes round
 * while it moves, for up to 0x140 frames or until it touches the ground. */
void f_UpdateEnemySprayActor(Actor *actor)
{
    s32 *q = (s32 *)((u8 *)&actor->unk60);
    s32 k;
    s32 v;
    u8 c;

    switch (actor->state) {
    case 0:
        actor->radius = 0x38;
        actor->width = 0x70;
        actor->heightOffset = 0x8C;
        actor->height = 0xF0;
        actor->flags = 1;
        actor->renderKind = 0x20;
        /* build it */
        switch (actor->subtype) {
        case 0:
            VOIDP_AT(actor, 0x18) = f_DrawEnemySpray;
            S32_AT(actor, 0x60) = 0;
            v = (s32)(D_80138B8C + (rand() & 7));
            q[2] = v;
            q[1] = v;
            q[3] = (s32)D_80138B6C;
            actor->step = 5;
            actor->subStep = 0;
            break;
        case 1:
            VOIDP_AT(actor, 0x18) = f_DrawEnemySprayParticles;
            actor->speed = 0x800;
            q[2] = (s32)D_80137BE8;
            q[1] = (s32)(D_80137BE8 + 4);
            S32_AT(actor, 0x60) = (s32)(D_80137BE8 + 4);
            q[3] = 0;
            actor->step = 0x10;
            actor->subState = 0;
            actor->timer = 0x140;
            actor->timer2 = 0;
            break;
        }
        actor->state = 1;
        actor->subState = 0;
    case 1:
        /* It is still during a scene. */
        if (g_ScriptedInteractionMode != 0) {
            f_TestAndQueueActorForRender(actor);
            break;
        }
        c = actor->step--;
        if (c == 0) {
            actor->state = 2;
            break;
        }
        k = actor->subtype;
        switch (k) {
        case 0: /* the animation starts again at its end */
            v = q[2];
            q[1] = v;
            if (v == 0) {
                q[2] = (s32)D_80138B8C;
                q[1] = (s32)D_80138B8C;
            }
            actor->y = actor->y - (actor->step << 3);
            q[0] += 0x190019;
            actor->subStep++;
            break;
        case 1: /* It touches the ground: it disappears. */
            f_ResolveActorAreaPlanePosition(actor);
            if (f_ProbeActorSlopeAheadByYaw(actor, 0, -0x8C) != 0) {
                actor->flags = 2;
                actor->state = 2;
                return;
            }
            v = q[1];
            q[0] = v;
            /* the animation again */
            if (v == 0) {
                v = q[2] + 4;
                q[1] = v;
                q[0] = v;
            }
            S16_AT(actor, 0x70) = actor->timer + (rcos(actor->timer2) >> 6);
            actor->scriptCommand = actor->timer + (rsin(actor->timer2) >> 6);
            actor->timer = actor->timer + 0xC;
            actor->timer2 = actor->timer2 + (rand() & 0xFF);
            /* It grows to its size. */
            switch (actor->subState) {
            case 0:
                if (actor->step < 4) {
                    actor->flags = 2;
                    actor->subState = 1;
                }
                break;
            case 1:
                q[3] += (u32)(0x1000 - q[3]) >> 3;
                break;
            }
            break;
        }
        ApplyVelocity_3958(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateEnemySprayActor();
u8 *f_SpawnEnemySprayActor(s16 kind, Actor *owner, u16 *pos, u16 *vel) {
    u8 *p = f_AllocateActorRecordByType(3, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = f_UpdateEnemySprayActor;
    *(u8 **)(p + 0x10) = owner;
    p[2] = 0x21;
    p[3] = kind;
    *(s16 *)(p + 0x2E) = pos[0];
    *(s16 *)(p + 0x32) = pos[1];
    *(s16 *)(p + 0x36) = pos[2];
    *(s16 *)(p + 0x4E) = vel[0];
    *(s16 *)(p + 0x50) = vel[1];
    *(s16 *)(p + 0x52) = vel[2];
    return p;
}

extern u8 D_80138BB4[];
extern u8 D_80138B94[];
void f_UpdateMinePigMouthSprayActor(Actor *actor)
{
    u8 *o = actor->linked;
    s32 *q = (s32 *)((u8 *)&actor->unk60);
    s32 v;

    switch (actor->state) {
    case 0:
        actor->flags = 3;
        actor->radius = 0x38;
        actor->width = 0x70;
        actor->heightOffset = 0x8C;
        actor->height = 0xF0;
        actor->renderKind = 0x20;
        VOIDP_AT(actor, 0x18) = f_DrawEnemySpray;
        S32_AT(actor, 0x60) = 0x800030;
        q[2] = (s32)D_80138BB4;
        q[1] = (s32)D_80138BB4;
        q[3] = (s32)D_80138B94;
        actor->state = 1;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        v = q[2];
        q[1] = v;
        if (v == 0) {
            q[2] = (s32)D_80138BB4;
            q[1] = (s32)D_80138BB4;
        }
        actor->x = U16_AT(PTR_AT(o, 0xD8), 0x2C);
        actor->y = U16_AT(PTR_AT(o, 0xD8), 0x30);
        actor->z = U16_AT(PTR_AT(o, 0xD8), 0x34);
        actor->x = actor->x + ((S16_AT(PTR_AT(o, 0xD8), 0x18) * 0x40) >> 12);
        actor->y = actor->y + ((S16_AT(PTR_AT(o, 0xD8), 0x1E) * 0x40) >> 12);
        actor->z = actor->z + ((S16_AT(PTR_AT(o, 0xD8), 0x24) * 0x40) >> 12);
        if (o[4] != 1) {
            break;
        }
        actor->active = o[1];
        if (actor->active != 0) {
            f_QueueClass2Or9ActorForRender(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

#define GTE_RTPT() __asm__ volatile("nop;" "nop;" ".word 0x4A280030")
#define GTE_RTPS() __asm__ volatile("nop;" "nop;" ".word 0x4A180001")
#define GTE_NCLIP() __asm__ volatile("nop;" "nop;" ".word 0x4B400006")
#define GTE_AVSZ4() __asm__ volatile("nop;" "nop;" ".word 0x4B68002E")
/* f_ProjectGt4AndGetDepth_ffa0, inlined */
static inline s32 f_ProjectGt4AndGetDepth_ffa0(u8 *poly, u8 *v, s32 *flag) {
    s32 otz;
    s32 n;

    gte_ldv3c(v);
    GTE_RTPT();
    gte_stflg(flag);
    if (*flag < 0) {
        return -1;
    }
    gte_stsxy3_gt3(poly);
    GTE_NCLIP();
    gte_stopz(flag);
    n = *flag;
    if (n < 0) {
        n = -n;
    }
    if (n < 8) {
        return -1;
    }
    gte_ldv0(v + 0x18);
    GTE_RTPS();
    gte_stflg(flag);
    if (*flag < 0) {
        return -1;
    }
    gte_stsxy(poly + 0x2C);
    GTE_AVSZ4();
    gte_stotz(&otz);
    return otz;
}
s32 f_DrawClippedGt4WithDepthOffset(u8 *poly, u8 *v, s32 dz)
{
    s32 flag;
    s32 z;
    s32 *zp;
    u32 *ot;
    u32 *p;

    z = f_ProjectGt4AndGetDepth_ffa0(poly, v, &flag);
    zp = &z;
    if (*zp < 0) {
        goto rs_ret;
    }
    *zp += dz;
    if (*zp < 0) {
        goto rs_ret;
    }
    *zp = (*zp >> (*zp >> 10)) + ((*zp >> 10) << 9);
    if ((u32)(*zp - 4) >= 0x7FC) {
        *zp = -1;
    }
    if (*zp < 0) {
rs_ret:
        return 1;
    }
    if ((*(u16 *)(poly + 0x8) < 0x140 || *(u16 *)(poly + 0x14) < 0x140 || *(u16 *)(poly + 0x20) < 0x140 ||
         *(u16 *)(poly + 0x2C) < 0x140) &&
        (*(u16 *)(poly + 0xA) < 0xF0 || *(u16 *)(poly + 0x16) < 0xF0 || *(u16 *)(poly + 0x22) < 0xF0 ||
         *(u16 *)(poly + 0x2E) < 0xF0)) {
        p = (u32 *)g_UiPrimitiveCursor;
        do {
            ot = g_RenderOrderingTables + z;
            *p = *ot | 0xC000000;
        } while (0);
        *ot = (u32)p;
        p++;
        *p = S32_AT(poly, 0x4); p++;
        *p = S32_AT(poly, 0x8); p++;
        *p = S32_AT(poly, 0xC); p++;
        *p = S32_AT(poly, 0x10); p++;
        *p = S32_AT(poly, 0x14); p++;
        *p = S32_AT(poly, 0x18); p++;
        *p = S32_AT(poly, 0x1C); p++;
        *p = S32_AT(poly, 0x20); p++;
        *p = S32_AT(poly, 0x24); p++;
        *p = S32_AT(poly, 0x28); p++;
        *p = S32_AT(poly, 0x2C); p++;
        *p = S32_AT(poly, 0x30); p++;
        g_UiPrimitiveCursor = (u8 *)p;
        return 0;
    }
    goto rs_ret;
}

s32 f_ProjectGt4AndGetDepth(u8 *poly, u8 *v, s32 *flag) {
    s32 otz;
    s32 n;

    gte_ldv3c(v);
    GTE_RTPT();
    gte_stflg(flag);
    if (*flag < 0) {
        return -1;
    }
    gte_stsxy3_gt3(poly);
    GTE_NCLIP();
    gte_stopz(flag);
    n = *flag;
    if (n < 0) {
        n = -n;
    }
    if (n < 8) {
        return -1;
    }
    gte_ldv0(v + 0x18);
    GTE_RTPS();
    gte_stflg(flag);
    if (*flag < 0) {
        return -1;
    }
    gte_stsxy(poly + 0x2C);
    GTE_AVSZ4();
    gte_stotz(&otz);
    return otz;
}

typedef struct { u16 a, b; } Range;
extern Range D_80138C94[];
extern Range D_80138CAC[];
extern Range D_80138D1C[];
extern Range D_80138D28[];
extern Range D_80138D6C[];
extern Range D_80138DB0[];
extern Range D_80138E50[];
extern Range D_80138E8C[];
extern Range D_80138ED0[];
extern Range D_80138EE8[];
extern Range D_80138F3C[];
extern Range D_80138F48[];
extern Range D_80138F58[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80138C94;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_80138CAC;
        n = 0x1B;
        base = 0;
        break;
    case 2:
        t = D_80138D1C;
        n = 0x5;
        base = 0x30D;
        break;
    case 3:
        t = D_80138D28;
        n = 0x1B;
        base = 0x1E0;
        break;
    case 4:
        t = D_80138D6C;
        n = 0x14;
        base = 0x65;
        break;
    case 5:
        t = D_80138DB0;
        n = 0xF;
        base = 0;
        break;
    case 6:
        t = D_80138E50;
        n = 0x7;
        base = 0x3D;
        break;
    case 7:
        t = D_80138E8C;
        n = 0x10;
        base = 0x22C;
        break;
    case 8:
        t = D_80138ED0;
        n = 0x15;
        base = 0x8;
        break;
    case 9:
        t = D_80138EE8;
        n = 0x14;
        base = 0x18E;
        break;
    case 10:
        t = D_80138F3C;
        n = 0x9;
        base = 0x14E;
        break;
    case 11:
        t = D_80138F48;
        n = 0xA;
        base = 0xE5;
        break;
    case 12:
        t = D_80138F58;
        n = 0x9;
        base = 0x272;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

/* Turns Tomba and walks to X or Z (+0x74) coordinate +0x76. Returns 1 on arrival. */
s32 f_WalkTombaToPlaneCoordinate(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 *pos;
    s16 dz;
    s16 dx;
    s32 c;
    s32 z;

    if (S16_AT(a, 0x74) == 0) {
        pos = (s32 *)(POS(tomba));
    } else {
        pos = (s32 *)((u8 *)&tomba->zFrac);
    }
    switch (a[0x78]) {
    case 0:
        if (S16_AT(a, 0x72) == 2) {
            if (S16_AT(a, 0x74) == 0) {
                dz = 0;
                dx = U16_AT(a, 0x76) - tomba->x;
            } else {
                dx = 0;
                dz = U16_AT(a, 0x76) - tomba->z;
            }
            S16_AT(a, 0x72) = f_TestWrappedAngleSide((s16)ratan2(-dz, dx), tomba->planeYaw, 0);
        }
        S16_AT(a, 0x64) = U16_AT(a, 0x76) - U16_AT(pos, 2);
        if (S16_AT(a, 0x64) == 0) {
            return 1;
        }
        tomba->subState = 0x21;
        tomba->step = 0;
        if (S16_AT(a, 0x72) != tomba->facing) {
            a[0x78] = 1;
        } else {
            a[0x78] = 2;
        }
        break;
    case 1:
        if (S16_AT(a, 0x72) == 0) {
            dx = tomba->planeYaw;
        } else {
            dx = (tomba->planeYaw - 0x800) & 0xFFF;
        }
        if (f_StepActorYawTowardAngle(tomba, dx, 0x100) != 0) {
            tomba->facing = a[0x72];
            a[0x78]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x72) == 0) {
            tomba->speed = 0xC00;
        } else {
            tomba->speed = -0xC00;
        }
        f_SetTombaAnimationIfChanged(tomba, 0xCE, 4);
        a[0x78]++;
    case 3:
        if (S16_AT(a, 0x64) > 0) {
            z = S16_AT(a, 0x76);
            if (S16_AT(pos, 2) < z) {
                goto skip;
            }
        } else {
            if (S16_AT(pos, 2) > S16_AT(a, 0x76)) {
                goto skip;
            }
            z = S16_AT(a, 0x76);
        }
        *pos = z << 16;
        tomba->speed = 0;
    skip:
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        if (tomba->speed == 0) {
            f_ResetTombaControlState(tomba);
            return 1;
        }
        break;
    }
    return 0;
}
