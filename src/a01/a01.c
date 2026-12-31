#include "common.h"
#include "game.h"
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
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 g_SceneState_u8Array[];
extern u8 g_ScriptedInteractionMode;
extern u8 *g_CurrentCooperativeWorker;
extern s32 D_1F800184;
extern s16 D_1F800210;

void func_80109F7C(u8 *a)
{
    u8 *g;
    u8 *e;
    s32 v;
    u8 *p;
    u8 k;
    u8 t;

    f_SpawnTombaMovementHintController(a);
    a[1] = 1;
    g = g_SceneState_u8Array;
    if (g[0xE] != 0 && (k = g[0xF]) == 2) {
        f_BeginScriptedInteractionAudio(1, 1);
        D_1F800184 = 0;
        a[0x16B] = 8;
        ((TS_6cff *)a)->h140 = 0x400;
        D_1F800210 = 0x400;
        ((TS_6cff *)a)->h142 = 0;
        ((TS_6cff *)a)->h58 = 0;
        H(g_CurrentCooperativeWorker, 0x4C) = 3;
        H(g_CurrentCooperativeWorker, 0x4E) = 1;
        g[0x10] = k;
        f_ResetTombaControlState(a);
        f_ApplyTombaFacingYaw(a);
        f_SetTombaAnimationIfChanged(a, 2, 0);
    } else {
        f_UpdateTombaMovementOrientation(a);
        H(a, 0x142) = 0;
        H(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        f_ApplyTombaFacingYaw(a);
        f_SetTombaAnimationIfChanged(a, 2, 0);
        e = (u8 *)&g_GameState;
        if (U(e, 0x5E6) & 2) {
            t = e[1];
            if ((u32)(t - 7) < 7 || (u32)(t - 0xF) < 7) {
                g_ScriptedInteractionMode = 2;
            }
            a[4] = 4;
            a[5] = 0x21;
            a[6] = 0;
        }
    }
    f_SpawnLinkedActorShadow(a);
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 g_ButtonsHeld;
extern u16 g_JumpButton;
s32 func_8010A0F0(u8 *a, u8 *b)
{
    u8 *e = *(u8 **)(a + 0x10);

    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (f_ResolveTombaGroundTerrainContact(a) & 1) {
        H(a, 0x4A) = 0;
        H(a, 0x50) = 0;
        a[0x148] = 0;
        b[0x29] = 0;
        a[0x164] = 0;
        *(s32 *)(a + 0x158) = 0;
        a[5] = 0;
        a[6] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 3);
        return 0;
    }
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        s32 s = (rcos(H(a, 0x56)) * H(a, 0x152)) >> 12;
        s32 c = rsin(H(a, 0x56)) * H(a, 0x152);
        H(a, 0x2E) = U(e, 0x2C) - s;
        H(a, 0x36) = U(e, 0x34) + (c >> 12);
        H(a, 0x32) = U(a, 0x64) + (U(e, 0x30) + U(a, 0x156));
        return g_ButtonsHeld;
    } else {
        s32 s = (rcos(H(a, 0x56)) * H(a, 0x152)) >> 12;
        s32 c = rsin(H(a, 0x56)) * H(a, 0x152);
        s16 r;
        s32 s2, c2;
        H(a, 0x2E) = U(e, 0x2C) - s;
        H(a, 0x36) = U(e, 0x34) + (c >> 12);
        r = (rsin(H(a, 0x58)) * H(a, 0x64)) >> 12;
        s2 = (rcos(H(a, 0x56)) * r) >> 12;
        c2 = rsin(H(a, 0x56)) * r;
        H(a, 0x2E) = U(a, 0x2E) - s2;
        H(a, 0x36) = U(a, 0x36) + (c2 >> 12);
        H(a, 0x32) = U(e, 0x30) + U(a, 0x156);
        H(a, 0x32) = U(a, 0x32) + ((rcos(H(a, 0x58)) * H(a, 0x64)) >> 12);
    }
    return 0;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_800BF840;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_8010A32C(u8 *a, u8 *b) {
    if (++H(a, 0x42) >= 6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            H(a, 0x154) = 0;
            H(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x37, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            H(a, 0x154) = 0;
            H(a, 0x42) = 0;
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
    } else if (g_ButtonsHeld & 0x10) {
        a[7] = 5;
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        f_UpdateTombaClingVerticalMotion(a, b, 0);
    } else if (g_ButtonsHeld & 0x40) {
        a[7] = 5;
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        f_UpdateTombaClingVerticalMotion(a, b, 1);
    } else {
        if (H(a, 0x42) >= 0x97) {
            D_800BF840 = 0x48;
        }
        if (g_ScriptedInteractionMode == 0) {
            f_UpdateTombaClingVerticalMotion(a, b, 3);
        }
    }
}

extern u16 g_FrameCounter;
extern u16 g_PurifiedAreas;
s32 func_8010A530(u8 *a, u8 *b, s32 skip) {
    u8 *p;
    s16 ang;

    a[0x160] = 0;
    if (skip == 0) {
        switch (a[7]) {
        case 0:
            f_AccelerateTombaClingTurn(a);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 1:
            f_DecelerateTombaClingTurn(a);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 2:
            a[0x5E] = 0;
            H(a, 0x42) = 0;
            f_SetTombaAnimationIfChanged(a, 0x29, 4);
            H(a, 0x40) = 0x5A;
            a[7]++;
        case 3:
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 0x5A;
                a[7]++;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x28, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x27, 0);
                }
            }
            func_8010A32C(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 4:
            if (--H(a, 0x40) == 0) {
                a[7]--;
                H(a, 0x40) = ((rand() & 3) + 3) * 30;
                if (H(a, 0x42) < 8) {
                    H(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
            }
            func_8010A32C(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ButtonsHeld & 0x10) {
                if (!(g_FrameCounter & 3)) {
                    f_PlaySoundEffect(0x27, -5, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x34, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 0);
            } else if (g_ButtonsHeld & 0x40) {
                if (!(g_FrameCounter & 3)) {
                    f_PlaySoundEffect(0x27, -3, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 1);
            } else {
                a[7] = 3;
                H(a, 0x42) = 8;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                H(a, 0x40) = 0x5A;
                f_UpdateTombaClingVerticalMotion(a, b, 3);
            }
            break;
        case 6:
            if (g_ButtonsHeld & 0xF0) {
                if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                    a[7] = 0;
                    H(a, 0x154) = 0;
                    H(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x37, 0);
                } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                    a[7] = 0;
                    H(a, 0x154) = 0;
                    H(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x37, 0);
                } else if (g_ButtonsHeld & 0x10) {
                    a[7] = 5;
                    f_SetTombaAnimationIfChanged(a, 0x34, 0);
                    f_UpdateTombaClingVerticalMotion(a, b, 0);
                } else if (g_ButtonsHeld & 0x40) {
                    a[7] = 5;
                    f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                    f_UpdateTombaClingVerticalMotion(a, b, 1);
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                    f_UpdateTombaClingVerticalMotion(a, b, 3);
                }
            } else {
                H(a, 0x40) = 0x5A;
                H(a, 0x42) = 8;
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
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
        H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
        if ((a[5] == 4 && a[7] >= 2) || a[5] == 9) {
            if (!(g_PurifiedAreas & 2) && H(a, 0x32) >= -0xB7B) {
                a[5] = 4;
                a[6] = 3;
                a[7] = 0;
                return 1;
            }
        }
        return 0;
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
    return 1;
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 D_800BFAD6;
void func_8010AA20(u8 *a)
{
    u8 *b = P(a, 0x158);
    s16 v[6];

    switch (a[7]) {
    case 0:
        a[0x146] = 0;
        f_ApplyTombaStatusCommand(a, 1);
        if (D_800BFAD6 == 0 && a[0] == 1) {
            a[0] |= 6;
            f_ApplyTombaEnvironmentalDamage(a, 1);
            if (H(a, 0x16E) <= 0) {
                H(a, 0x16E) = 0;
                a[0] = 3;
                a[0x164] = 0;
                a[0x2B] = (H(a, 0x56) + 0x800) >> 4;
            }
        }
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        H(a, 0x40) = 0x28;
        a[7]++;
        v[1] = U(a, 0x2E);
        v[3] = U(a, 0x32) + U(a, 0x62);
        v[5] = U(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0xE, v, -0x50);
        break;
    case 1: {
        s16 ang;
        u8 *c;
        u16 t;

        f_UpdateTombaClingVerticalMotion(a, b, 2);
        ang = U(a, 0x56) + 0x800;
        c = P(a, 0x10);
        H(a, 0x2E) = U(c, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = U(c, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
        t = g_FrameCounter;
        H(a, 0x32) = U(c, 0x30) + U(a, 0x156);
        if (!(t & 3)) {
            v[1] = U(a, 0x2E);
            v[3] = U(a, 0x32) + U(a, 0x62);
            v[5] = U(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0xE, v, -0x50);
        }
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            a[6] = 0;
            a[7] = 0;
            a[0] &= 3;
        }
        break;
    }
    }
}

s32 func_8010AC3C(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x158);
    s32 r;

    if (p[0xC] == 4 && p[2] == 0x16) {
        r = func_8010A0F0(a, p);
        if (M2C_FIELD(a, s16 *, 0x32) >= -0xB7B) {
            M2C_FIELD(a, s16 *, 0x16E) = 0;
            func_800232F4(a);
        }
        return r;
    }
    return 0;
}

s32 func_8010ACB8(s32 arg0, s32 arg1) {
    s32 var_a3;
    void *temp_a1;

    temp_a1 = M2C_FIELD(arg0, void **, 0x158);
    var_a3 = 0;
    if ((M2C_FIELD(temp_a1, u8 *, 0xC) == 4) && (M2C_FIELD(temp_a1, u8 *, 2) == 0x17)) {
        var_a3 = func_8010A530(arg0, (s32) temp_a1, arg1);
    }
    return var_a3;
}

typedef struct { u8 pad[0x140]; u16 h140; } TS;
extern u8 g_Tomba[];
extern u8 g_CameraState_u8Array[];
extern u8 D_1F80019C;
void func_8010BAA4(void);
void func_8010AD08(void)
{
    u8 *t = g_Tomba;
    u8 *c = g_CameraState_u8Array;
    u16 x;

    f_ResetTombaControlState(t);
    t[5] = 0x24;
    t[6] = 0;
    g_SceneState_u8Array[0xE] = 1;
    switch (g_SceneState_u8Array[0xF]) {
    case 0:
        c[0x64] = 0x80;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_8010BAA4, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        f_UnlockWarpDestinationAndAreaDoor(*(u8 *)&g_GameState, 3);
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_8010BAA4, 0x16, 0, 3);
        D_1F80019C = 0;
        break;
    case 5:
        t[6] = 5;
        c[0x64] = 0x80;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_8010BAA4, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    default:
        c[0x64] = 0x80;
        break;
    }
    x = ((TS *)t)->h140;
    D_1F800184 = 0;
    t[0x16B] = 8;
    D_1F800210 = x;
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosAE30;
typedef struct { s16 x, y, z; } V3AE30;
extern s16 g_Camera_s16Array_9[];
extern u8 g_SceneState_u8Array_7[];
extern u8 g_Tomba_x[];
extern V3AE30 D_80134BFC[];
s32 func_8010AE30(u8 *a)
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
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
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
void func_8010AF6C(u8 *a, u8 *b)
{
    a[0x72] = 0;
    a[0x64] &= 0x7F;
    switch (a[3]) {
    case 0:
        g_CameraDistance_s16_7 = -0x802;
        a[3]++;
    case 1:
        switch (b[0x2A]) {
        case 27:
            if (H(b, 0x2E) < 0x21E8) {
                a[0x72] = 2;
            }
            break;
        case 36:
            if (H(b, 0x2E) >= 0x2EB4) {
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
        case 47:
        case 48:
            a[0x64] |= 0x80;
            {
                s16 *c = g_Camera_s16Array_7;

                c[1] = 0x40E7;
                c[3] = -0x963;
                c[5] = 0x31DC;
            }
            H(a, 0xA) = 0x3B54;
            H(a, 0xE) = -0x80C;
            H(a, 0x12) = 0x2C8F;
            f_SnapCameraPositionAndRebuildView(a, a + 8);
            break;
        case 49:
            if (H(b, 0x2E) < 0x259E) {
                a[0x72] = 3;
            }
            break;
        case 50:
            SETCAF6C(0x2910, -0x9FE, 0x1A1B);
            COPYAF6C();
            POSAF6C(0x2910, -0x9FE, 0x1A1B);
            a[0x66] = 3;
            break;
        case 55:
        case 56:
        case 57:
            COPYAF6C();
            POSAF6C(0x36AE, U(b, 0x32) - 0x15A, 0x1C8B);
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
            POSAF6C(0x3977, U(b, 0x32) - 0x21C, 0x1DB7);
            a[0x66] = 3;
            break;
        case 69:
            if (H(b, 0x2E) < 0x4480) {
                a[0x72] = 3;
            }
            f_UnlockWarpDestinationAndAreaDoor(1, 0x1F);
            break;
        case 73:
            if (H(b, 0x2E) >= 0x4971) {
                a[0x72] = 2;
            }
            break;
        case 74:
            a[0x64] |= 0x80;
            {
                s16 *c = g_Camera_s16Array_7;

                c[1] = 0x3768;
                c[3] = -0x96A;
                c[5] = 0x1F5E;
            }
            H(a, 0xA) = U(b, 0x2E);
            H(a, 0xE) = U(b, 0x32);
            H(a, 0x12) = U(b, 0x36);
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
void func_8010B604(u8 *a)
{
    u8 *b = g_Tomba;
    u8 k;

    if (g_InsideWeaponlessInterior != 0 && func_8010AE30(a) != 0) {
        return;
    }
    a[0x72] = 0;
    if (g_AreaSection >= 0xF) {
        func_8010AF6C(a, b);
        return;
    }
    switch (a[3]) {
    case 0:
        a[3]++;
    case 1:
        H(a, 0x26) = -0x200;
        if (b[0x2A] < 3) {
            s16 *c = g_Camera_s16Array_4;

            if (c[1] < 0xA28) {
                a[0x66] |= 1;
                c[1] = 0xA28;
                break;
            }
            if (H(b, 0x2E) < 0x1AEF && H(b, 0x32) >= -0x176F) {
                H(a, 0x26) = -0x578;
            }
            break;
        }
        a[3]++;
        break;
    case 2:
        H(a, 0x26) = -0x200;
        {
            s32 j = b[0x2A];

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
    case 3:
        H(a, 0x52) = 0x400;
        H(a, 0x26) = -0x200;
        k = b[0x2A];
        if (k < 3) {
            a[3]--;
        } else if (k == 10) {
            if (H(b, 0x32) >= -0x1A8F && H(b, 0x2E) >= 0x4A78) {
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
                if (g_InsideWeaponlessInterior != 0) {
                    s16 *c = g_Camera_s16Array_4;

                    H(a, 0x26) = 0;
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
            if (H(b, 0x32) < -0x17D4 && (u16)(U(g_Camera_s16Array_4, 0xA) - 0x1F04) < 0xA29) {
                H(a, 0x26) = 0x100;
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
            H(a, 0x52) = 0;
        } else if (k == 0x1A) {
            H(a, 0x52) = 0x800;
        }
        break;
    case 4:
        H(a, 0x26) = -0x200;
        if (b[0x2A] == 0x10) {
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
    if (g_InsideWeaponlessInterior == 0) {
        if (g_PurifiedAreas & 2) {
            s16 *c = g_Camera_s16Array_4;

            if (c[3] >= -0x1388) {
                a[0x74] = 2;
                c[3] = -0x1388;
                H(a, 0x4A) = -0x1388;
            } else if (c[3] < -0x29D7) {
                a[0x74] = 8;
                c[3] = -0x29D8;
                H(a, 0x4A) = -0x29D8;
            } else {
                a[0x74] = 0;
            }
        } else {
            s16 *c = g_Camera_s16Array_4;

            if (c[3] >= -0x15E0) {
                a[0x74] = 2;
                c[3] = -0x15E0;
                H(a, 0x4A) = -0x15E0;
            } else if (c[3] < -0x29D7) {
                a[0x74] = 8;
                c[3] = -0x29D8;
                H(a, 0x4A) = -0x29D8;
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
void func_8010BAA4(void) {
    f_LoadResourceChunkIntoGroup(M2C_FIELD(*((volatile void **)g_CurrentCooperativeWorker_s8Array), u8 *, 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

extern u8 g_CurrentInterior;
void func_8010BAE4(void) {
    u8 *g = g_CameraState_u8Array;
    u8 *t = g_Tomba;

    f_ResetTombaControlState(t);
    t[5] = 0x24;
    if (g_CurrentInterior == 4) {
        t[6] = 6;
    } else if (g_CurrentInterior == 5) {
        t[6] = 5;
    } else {
        t[6] = 0;
    }
    t[0x16B] = 0;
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
void func_8010BB74(u8 *a, u8 *b) {
    s32 t, u;

    if (g_ScriptedInteractionMode != 0 || g_SceneState[5] != 0) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, 0x20) != 0) {
            if (!(a[0] & 4)) {
                t = (rcos(g_ContactAngle + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20)) >> 12;
                u = rsin(g_ContactAngle + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20);
                M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(b, s16 *, 0x2E) + t;
                M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(b, s16 *, 0x36) - (u >> 12);
            }
            M2C_FIELD(a, s8 *, 0x5F) = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), M2C_FIELD(a, s16 *, 0x140), 1) + 2;
        }
    } else if (f_TestActorCylinderOverlap(a, b) != 0) {
        b[0x29] = 1;
        g_ScriptedInteractionMode = 2;
        g_SceneState[0x39] = 1;
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern s8 D_800BF80D;
extern u8 g_ActorLoopCount;
void func_8010BCC8(u8 *a, u8 *b) {
    u8 *q = a + 0x60;
    u32 k;
    s32 s;
    s32 c;

    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (D_800BF80D != 0) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, 0x50) == 0) {
        return;
    }
    if (a[0x5F] == 0x10) {
        if ((u16)(FU16(a, 0x84) + (FU16(a, 0x32) - (FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84))) + 20)) <= F16(a, 0x86) + 40) {
            k = a[0x46] >> 1;
            if ((s32)k >= 0) {
                if ((s32)k < 2) {
                    s = (rcos(F16(q, 8) + 0x800) * (F16(a, 0x80) + 0x20)) >> 12;
                    c = rsin(F16(q, 8) + 0x800) * (F16(a, 0x80) + 0x20);
                    F16(a, 0x2E) = FU16(b, 0x2E) + s;
                    F16(a, 0x36) = FU16(b, 0x36) - (c >> 12);
                    F16(a, 0x32) = FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84));
                } else if ((s32)k < 4) {
                    F16(a, 0x32) = FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84));
                    F16(a, 0x2E) = FU16(b, 0x2E);
                    F16(a, 0x36) = FU16(b, 0x36);
                }
            }
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0x100);
        } else {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        }
        g_ActorLoopCount = 0;
    } else if (!(f_ApplyActiveColliderImpactResponse(a, b, 0, 0) & 0x80)) {
        g_ActorLoopCount = 0;
    }
}

extern u8 D_1F800253;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
s32 func_8010BE94(u8 *a, u8 *b) {
    s16 dx, dz, dy, d;
    u16 h, r, bh, ah;
    s32 y;

    dx = F16(a, 0x2E) - F16(b, 0x2E);
    dz = F16(a, 0x36) - F16(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (F16(a, 0x80) + F16(b, 0x80) < r) {
        return -1;
    }
    {
        dy = FU16(a, 0x32) - FU16(b, 0x32);
        bh = FU16(b, 0x84); ah = FU16(a, 0x84); h = bh + ah;
        if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        fail:
            return -1;
        }
        if (dy < 0) {
            d = -h;
        } else {
            d = (F16(b, 0x86) - bh) + (F16(a, 0x86) - ah);
        }
        if (d <= 0) {
            if (a[0x145] & 1) {
                goto fail;
            }
            b[0x29] = 1;
            M2C_FIELD(a, s32 *, 0x30) = (F16(b, 0x32) + d) << 16;
            f_ApplyTombaSupportedContactState(a);
            return 2;
        }
        y = F16(b, 0x32) + d;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (a[0x145] == 1 && F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
        return 3;
    }
}

extern s32 D_1F800098;
s32 func_8010C008(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, y;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return -1;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    bh = FU16(b, 0x84); ah = FU16(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
    fail:
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (FU16(b, 0x86) - bh) + (FU16(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k) {
        if (!(a[0] & 4)) {
                        e = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
                        t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
                        F16(a, 0x2E) = FU16(c, 0x2C) + e;
            F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] = 1;
        M2C_FIELD(a, s32 *, 0x30) = (F16(c, 0x30) + f) << 16;
        f_ApplyTombaSupportedContactState(a);
        return 2;
    }
    if (D_1F800098 == 0) {
        y = F16(c, 0x30) + f;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (a[0x145] == 1 && F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
    }
    return 3;
}

extern u8 g_TimeStopped;
extern u8 D_800BF9FB_u8;
extern u8 g_GameplayPhase;
void func_8010C2EC(u8 *a)
{
    u8 *g = g_SceneState_u8Array;
    u8 *g2;
    s32 busy;

    busy = a[0x17B];
    busy |= (s8)g[5];
    busy |= g[0x31];

    if (H(a, 0x2E) < 0x2BC) {
        if (busy != 0 || g_TimeStopped != 0) {
            H(a, 0x2E) = 0x2BC;
        } else if (g[0xE] == 0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            H(g, 0x32) = 7;
        }
    } else if (H(a, 0x32) >= -0x12BF && H(a, 0x36) >= 0x4E21) {
        if (busy == 0 && D_800BF9FB_u8 < 3 && g[0xE] != 0) {
            g_GameplayPhase = 2;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            H(g, 0x32) = 0x300;
        }
    } else if (a[0x2A] == 0x10 && H(a, 0x36) >= 0x3CBE) {
        if (g_TimeStopped == 0 && H(a, 0x32) >= -0x1855 && busy == 0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g2 = g_SceneState_u8Array;
            g2[7] = 2;
            g2[0x31] = 1;
            H(g2, 0x32) = 0x200;
        }
        H(a, 0x36) = 0x3CBE;
        f_ResetTombaControlState(a);
    }
}

extern u8 *D_1F800080_u8Ptr;
extern s32 D_1F800084;
extern s32 D_1F80008C;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *func_8010C498(void)
{
    u8 **p = g_ActorListAPrevious;
    u8 *g;
    u8 *b;
    s32 v;

    D_1F800080_u8Ptr = NULL;
    g_ActorLoopCount = g_ActorListAPreviousCount;
    D_1F800084 = 0x7FFF;
    g = g_Tomba;
    while (g_ActorLoopCount != 0) {
        b = *p++;
        g_ActorLoopCount--;
        if (b[0] & 1) {
            if (b[0xC] == 9) {
                if (b[2] == 0x17) {
                    if (f_TestActorCylinderOverlapWithRadius(g, b, H(b, 0x80) * 3 / 2) != 0) {
                        g_ActorLoopCount = 0;
                        D_1F800080_u8Ptr = b;
                        b[0x2B] = 2;
                    }
                }
            } else {
                if (b[2] != 0x19 && b[2] != 0x10) {
                    continue;
                }
                if (b[2] == 0x19) {
                    if (b[0xBF] != 0) {
                        continue;
                    }
                } else if (b[0x5E] != 0) {
                    continue;
                }
                if (f_TestActorCylinderOverlapWithRadius(g, b, H(b, 0x80) + 0x190) != 0) {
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
        if ((b[0] & 1) && b[2] == 0x32 && f_TestActorCylinderOverlapWithRadius(g, b, H(b, 0x80)) != 0) {
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            b[0x2B] = 2;
        }
    }
    return D_1F800080_u8Ptr;
}

extern s16 g_WarpDestination;
void func_8010C6EC(u8 *a) {

    switch (a[0x2A]) {
    case 2:
        if (M2C_FIELD(a, s16 *, 0x2E) < 0x23D6) {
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
        if (M2C_FIELD(a, s16 *, 0x2E) < 0x4290) {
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

void func_8010C7BC(u8 *a)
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
    if (U(g, 0x5E6) & 2) {
        if (w[0x31] != 0) {
            return;
        }
        if (H(a, 0x6A) & 0x8000) {
            if ((U(a, 0x6A) & 0xF00) != 0x700) {
                return;
            }
            if (a[0x164] == 1) {
                func_8010C6EC(a);
            } else {
                a[0] = 3;
                a[4] = 2;
                a[5] = 5;
                a[6] = 0;
                a[7] = 0;
            }
        } else {
            if (H(a, 0x32) < -0x8FB) {
                return;
            }
            func_8010C6EC(a);
        }
    } else {
        if (H(a, 0x6A) & 0x8000) {
            if ((U(a, 0x6A) & 0xF00) != 0x700) {
                return;
            }
            a[0] = 3;
            a[4] = 2;
            a[5] = 5;
            a[6] = 0;
            a[7] = 0;
        } else {
            if (g[0x4E] == 0xFF) {
                return;
            }
            if (!(U(a, 0x17E) & 0x20)) {
                return;
            }
            if (H(a, 0x32) < -0x1A8F) {
                return;
            }
            if ((u32)(U(a, 0x2E) - 0x28B5) >= 0x4B5) {
                return;
            }
            if (a[0x179] == 0) {
                return;
            }
            H(a, 0x32) = U(a, 0x32) + 0x20;
        }
    }
}

void func_8010C928(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u16 y;

    if (g[0xE] != 0) {
        y = FU16(g, 0xA);
        if (g[0xF] == 2) {
            if (F16(a, 0x36) >= 0x41E7) {
                y += 0x28;
            }
        } else if (g[0xF] == 5 && F16(a, 0x2E) < 0x19DF) {
            F16(a, 0x2E) = 0x19DF;
        }
        if (!(a[0x145] & 1) && F16(a, 0x32) >= (s16)y - F16(a, 0x62)) {
            F16(a, 0x32) = y - FU16(a, 0x62);
            f_ApplyTombaSupportedContactState(a);
            a[0x29] |= 0x80;
        }
    } else if (g_ScriptedInteractionMode == 0) {
        func_8010C7BC(a);
    }
    func_8010C2EC(a);
}

extern s32 D_1F800094;
void func_8010CA24(u8 *a, u8 *b, u8 *c)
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

    if ((u16)(U(a, 0x36) - U(c, 0x34) + 0x258) >= 0x259) {
        return;
    }
    ww = U(b, 0x80);
    ax = ww + (dx = U(a, 0x2E) - U(c, 0x2C));
    if (H(b, 0x82) < (u16)ax) {
        return;
    }
    ww = ww + (dy = U(a, 0x32) - U(c, 0x30));
    if (H(b, 0x82) < (u16)ww) {
        return;
    }
    sx = (rcos(H(b, 0x58)) * H(b, 0x80)) >> 12;
    sy = -(rsin(H(b, 0x58)) * H(b, 0x80)) >> 12;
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
        s32 cy = H(c, 0x30);
        s32 ay = H(a, 0x32);

        if (ay < cy - d[0]) {
            s32 bh = H(b, 0x84);

            if (cy - bh - d[0] > ay + H(a, 0x84)) {
                return;
            }
            if (dx > 0 && D_1F800094 != 0 && dy > -bh) {
                U(a, 0x2E) = U(c, 0x2C) + sx2;
                return;
            }
            if (a[0x145] & 1) {
                return;
            }
            U(a, 0x32) = U(c, 0x30) - U(b, 0x84) - (u16)d[0] - U(a, 0x84);
            f_ApplyTombaSupportedContactState(a);
            H(a, 0x4C) = 0;
            H(a, 0x48) = rcos(H(b, 0x58)) >> 4;
            H(a, 0x4A) = rsin(H(b, 0x58)) >> 4;
            U(a, 0x142) = U(b, 0x58);
            if (a[0x164] == 0) {
                b[0x29] = 1;
            }
        } else {
            if (cy + H(b, 0x84) - d[0] < ay - (H(a, 0x86) - H(a, 0x84))) {
                return;
            }
            d[0];
            if (dx > 0) {
                s32 m1 = U(c, 0x2C) + sx2;
                s32 e1 = m1 - U(a, 0x2E);
                w = e1 + 8;
                if ((u16)w < 0x39) {
                    U(a, 0x2E) = m1;
                    return;
                }
            } else {
                s32 m2 = U(c, 0x2C) - sx2;
                s32 e2 = U(a, 0x2E) - m2;
                w = e2 + 8;
                if ((u16)w < 0x39) {
                    U(a, 0x2E) = m2;
                    return;
                }
            }
            {
                s32 m3 = U(c, 0x30) + U(b, 0x84);

                D_1F800253 = 4;
                U(a, 0x32) = m3 - (u16)d[0] + (U(a, 0x86) - U(a, 0x84));
            }
            if (H(a, 0x4A) < 0) {
                H(a, 0x4A) = 0;
            }
        }
    } else {
        s32 cx = H(c, 0x2C);
        s32 ax2 = H(a, 0x2E);

        if (cx + d[1] < ax2) {
            s32 e1 = d[1] + 0x6E;
            s32 e2;
            if (cx + e1 < ax2 - (H(a, 0x82) - H(a, 0x80))) {
                return;
            }
            e2 = (u16)d[1] + 0x6E;
            U(a, 0x2E) = U(c, 0x2C) + e2 + (U(a, 0x82) - U(a, 0x80));
        } else {
            s32 e3 = d[1] - 0x6E;
            s32 e4;
            if (cx + e3 > ax2 + H(a, 0x80)) {
                return;
            }
            e4 = (u16)d[1] - 0x6E;
            U(a, 0x2E) = U(c, 0x2C) + e4 - U(a, 0x80);
        }
    }
}

s32 func_8010CF68(u8 *a, u8 *b, u8 *c, s32 mode)
{
    s16 dx = *(u16 *)(a + 0x2E) - (*(u16 *)(c + 0x2C) + *(u16 *)(b + 0x60));
    s16 dz = *(u16 *)(a + 0x36) - (*(u16 *)(c + 0x34) + *(u16 *)(b + 0x64));
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 k;
    s16 y0;
    s16 t;

    if ((u16)d > *(s16 *)(a + 0x80) + 0x5A) {
        return -1;
    }
    dy = *(u16 *)(a + 0x32) - (*(u16 *)(c + 0x30) + *(u16 *)(b + 0x62));
    h = *(u16 *)(a + 0x84) + 0x5A;
    if ((u16)(dy + h) > *(s16 *)(a + 0x86) + 0xB4) {
        return -1;
    }
    g_ContactAngle = ratan2(-dz, dx);
    y0 = dy;
    {
        s32 d2 = d - 0x5A;
        e = *(u16 *)(a + 0x80) - d2;
    }
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)) + 0x5A;
    }
    t = h - dy;
    if (y0 < -((k = *(u16 *)(a + 0x84)) / 2)) {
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
        u16 h2 = *(u16 *)(a + 0x86);
        D_1F800253 = 4;
        *(u16 *)(a + 0x32) = *(u16 *)(c + 0x30) + ((h2 - k) + 0x5A);
    }
    if (a[0x145] == 1 && *(s16 *)(a + 0x4A) < 0) {
        *(s16 *)(a + 0x4A) = 0;
    }
    return 3;
}

#define FP(p, o) M2C_FIELD(p, u8 **, o)
void func_8010D188(u8 *a, u8 *b) {
    s32 r;
    s32 t;
    s32 u;

    if (!(FU16(a, 0x17E) & 0x200) && a[0] < 4) {
        if (b[3] & 0x80) {
            if (f_ResolveTombaRadialContactAndSide(a, b) != 0) {
                f_ApplyTombaStatusCommand(a, 1);
                if (D_800BFAD6 == 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, b, 1, 0);
                }
            }
        } else {
            r = func_8010CF68(a, b, FP(b, 0xCC), 0);
            if (r < 0) {
                if (f_TestActorCylinderOverlap(a, b) != 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    if (!(a[0] & 4)) {
                        t = (rcos(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
                        u = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
                        F16(a, 0x2E) = FU16(b, 0x2E) + t;
                        F16(a, 0x36) = FU16(b, 0x36) - (u >> 12);
                    }
                    f_TryApplyTombaActorDamage(a, b, 1, 0);
                }
            } else if (r < 2 && b[0x5E] == 1 && a[0x144] == 1) {
                f_ResolveTombaActorImpactResponse(a, b, r, 2);
            } else {
                a[0x2B] = g_ContactAngle >> 4;
                if (!(a[0] & 4)) {
                    t = (rcos(g_ContactAngle) * (F16(a, 0x80) + 0x96)) >> 12;
                    u = rsin(g_ContactAngle) * (F16(a, 0x80) + 0x96);
                    t += FU16(FP(b, 0xCC), 0x2C) + FU16(b, 0x60);
                    F16(a, 0x2E) = t;
                    {
                        s32 w = u >> 12;
                        F16(a, 0x36) = (FU16(FP(b, 0xCC), 0x34) + FU16(b, 0x64)) - w;
                    }
                }
                f_TryApplyTombaActorDamage(a, b, 1, 0);
            }
        }
    }
}

extern u8 D_80134C08[];
void func_8010D3E0(u8 *a, u8 *b) {
    s32 r = 0;
    s32 k;
    u8 v;

    if (D_800BF80D != 0) {
        return;
    }
    if (b[3] & 0x80) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        f_ApplyActiveColliderBlockingResponse(a, b, r, 3);
        g_ActorLoopCount = 0;
        return;
    }
    if (func_8010CF68(a, b, *(u8 **)(b + 0xCC), 1) < 0) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        r = 1;
    }
    if (r == 0) {
        k = D_80134C08[a[2]];
        switch (a[2]) {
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
        if (a[0x5E] != 0) {
            k |= 8;
            r = k & 0xF;
        }
        if (r == 2) {
            v = b[0x5E];
            if (v == r) {
                a[0] = v;
                a[0x2B] = v;
                a[4] = v;
                a[5] = v;
                b[0x2B] = v;
                *(u8 **)(b + 0x10) = a;
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
    g_ActorLoopCount = 0;
}

static inline void Snap(u8 *a, u8 *b, u8 *c, s32 f, s16 t)
{
    H(a, 0x32) = U(c, 0x30) - t + (U(a, 0x86) - U(a, 0x84));
    f_ApplyActiveColliderImpactResponse(a, b, c, f);
}
void func_8010D568(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz;
    s16 sn, cs;
    u16 ax, az;
    s16 m;
    s16 d;
    s32 x, y;
    s16 t;
    s32 kind;
    s32 q;

    if ((u16)(U(a, 0x36) - U(c, 0x34) + 0x258) >= 0x259) {
        return;
    }
    ax = U(b, 0x80) + (dx = U(a, 0x2E) - U(c, 0x2C));
    if (H(b, 0x82) < (u16)ax) {
        return;
    }
    az = U(b, 0x80) + (dz = U(a, 0x32) - U(c, 0x30));
    if (H(b, 0x82) < (u16)az) {
        return;
    }
    sn = (rcos(H(b, 0x58)) * H(b, 0x80)) >> 12;
    cs = -(rsin(H(b, 0x58)) * H(b, 0x80)) >> 12;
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
    switch (kind) {
    case 0:
        if (dx < 0) {
            m = -dx;
        } else {
            m = dx;
        }
        if (m > (s16)ax) {
            return;
        }
        t = (dx * cs) / sn;
        d = U(a, 0x32) - (U(c, 0x30) - t);
        az = U(a, 0x84) + (d + 0x40);
        if (az > H(a, 0x86) + 0x80) {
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
        d = U(a, 0x2E) - (U(c, 0x2C) - q);
        ax = U(a, 0x80) + (d + 0x40);
        if (ax > H(a, 0x82) + 0x80) {
            return;
        }
        break;
    case 2:
        x = U(a, 0x32);
        y = U(c, 0x30);
        x -= y;
        y = U(a, 0x84);
        x += 0x40;
        az = y + x;
        x = H(a, 0x86);
        if (x + 0x80 < az) {
            return;
        }
        break;
    case 3:
        x = U(a, 0x2E);
        y = U(c, 0x2C);
        x -= y;
        y = U(a, 0x80);
        x += 0x40;
        ax = y + x;
        x = H(a, 0x82);
        if (x + 0x80 < ax) {
            return;
        }
        break;
    }
    if (a[0x5F] == 0x10) {
        s32 k = U(b, 0x58);
        k <<= 4;
        if (H(a, 0x2E) < 0x4B00) {
            if ((s16)k >= -0x7F) {
                Snap(a, b, c, 0x200, t - 0x40);
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    g_ActorLoopCount = 0;
}

typedef struct { u8 pad[0x44]; s16 h44; } A44;
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_800BF848;
extern s32 D_1F800090_s32;
void func_8010D90C(u8 *a, u8 *b)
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
    if (b[3] == 8) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        if (D_1F800094 != 0) {
            return;
        }
        e = U(a, 0x86) - U(a, 0x84) + (U(b, 0x86) - U(b, 0x84)) + (U(b, 0x32) - U(a, 0x32));
        H(a, 0x44) -= H(a, 0x44) >> 2;
        W(a, 0x30) += (s16)e << 12;
        g[0x16] = 0;
        return;
    }
    w = U(b, 0x84);
    h = U(b, 0x86);
    if (a[0x78] == 0) {
        if (U(a, 0x17E) & 0x40) {
            H(b, 0x84) = w + 0x190;
            H(b, 0x86) += 0x190;
        } else {
            H(b, 0x84) = w + 0xC8;
            H(b, 0x86) += 0xC8;
        }
    }
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        g2 = (u8 *)g_SceneState;
        g2[0x16] = 0;
        sum = U(a, 0x84) + U(b, 0x84);
        sum += 0x12C;
        d = sum - (U(b, 0x32) - U(a, 0x32));
        if (D_1F800090_s32 != 0) {
            g2[0x40] = D_1F800090_s32;
        } else {
            g2[0x40] = 1;
            if (a[0x78] == 0) {
                f_PlaySoundEffect(0x25, 0, 0);
            }
        }
        ((A44 *)a)->h44 -= ((A44 *)a)->h44 >> 2;
        if (D_1F800094 != 0) {
            H(a, 0x50) = 0;
            H(a, 0x4A) = 0;
            W(a, 0x30) -= (s16)d << 12;
        } else {
            v = (H(a, 0x4A) -= d * 2);
            if (v > 0x280) {
                H(a, 0x4A) = 0x280;
            } else if ((s16)d < 0x1F4) {
                if (v < -0x3E00) {
                    H(a, 0x4A) = -0x3E00;
                }
            } else {
                if (v < -0x2800) {
                    H(a, 0x4A) = -0x2800;
                }
            }
            k = a[0x46];
            if ((k >= 0x13 && k < 0x16) || k == 0xCA || k == 0xE5 || k == 0xE6) {
                if (D_1F800090_s32 == 0 || a[0x145] != 1) {
                    f_SetTombaAnimationIfChanged(a, 0x12, 4);
                } else {
                    D_800BF848 = 4;
                }
            }
        }
    }
    H(b, 0x84) = w;
    H(b, 0x86) = h;
}

void func_8010DBEC(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k;
    s32 m;
    s32 y;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H(a, 0x80) + H(b, 0x80)) {
        return;
    }
    if (a[5] == 0xF) {
        m = 0;
    } else if (H(a, 0x17E) >= 0) {
        m = 0x48;
    } else {
        m = 0x24;
    }
    dy = U(a, 0x32) - U(c, 0x30);
    bh = U(b, 0x84); ah = U(a, 0x84); h = bh + (ah - m);
    if ((u16)(dy + h) > H(a, 0x86) - m * 2 + H(b, 0x86)) {
        return;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (U(b, 0x86) - bh) + (U(a, 0x86) - ah) - m;
    }
    ang = ratan2(-dz, dx);
    s = H(b, 0x80) + H(a, 0x80) - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(a[0] & 4)) {
            e = (rcos((s16)ang) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            t = rsin((s16)ang) * (H(a, 0x80) + H(b, 0x80));
            H(a, 0x2E) = U(c, 0x2C) + e;
            H(a, 0x36) = U(c, 0x34) - (t >> 12);
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)ang, H(a, 0x140), 1) + 2;
        return;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide((s16)ang, H(a, 0x140), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
        }
        W(a, 0x30) = (W(c, 0x30) + f - m) << 16;
        return;
    }
    y = W(c, 0x30) + f;
    D_1F800253 = 4;
    W(a, 0x30) = y << 16;
    if (a[0x145] == 1 && H(a, 0x4A) < 0) {
        H(a, 0x4A) = 0;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010DF24(u8 *a, u8 *b)
{
    u8 *q = a + 0x60;
    s32 r;
    s32 s;
    s32 c;

    r = f_ClassifyActiveColliderPartCylinderContact(a, b, W(b, 0xC0));
    if (r < 0) {
        return;
    }
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1:
            s = (rcos(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            c = (rsin(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            H(a, 0x2E) = U(W(b, 0xC0), 0x2C) + s;
            H(a, 0x36) = U(W(b, 0xC0), 0x34) - c;
            H(a, 0x32) = U(W(b, 0xC0), 0x30) + (U(b, 0x86) - U(b, 0x84));
            break;
        case 2:
            if (r == 1) {
            s = (rcos(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            c = (rsin(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            H(a, 0x2E) = U(W(b, 0xC0), 0x2C) + s;
            H(a, 0x36) = U(W(b, 0xC0), 0x34) - c;
            H(a, 0x32) = U(W(b, 0xC0), 0x30) + (U(b, 0x86) - U(b, 0x84));
            } else {
                goto side;
            }
            break;
        case 3:
        side:
            H(a, 0x32) = U(a, 0x84) + (U(W(b, 0xC0), 0x30) + (U(b, 0x86) - U(b, 0x84)));
            break;
        }
    }
    if (f_ApplyActiveColliderImpactResponse(a, b, W(b, 0xC0), 0x200) & 0x80) {
        a[0x2B] = 2;
    }
    b[0x2B] = 1;
    g_ActorLoopCount = 0;
}

void func_8010E0C4(u8 *a, u8 *b) {
    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlap(a, b) == 0) {
        return;
    }
    if (b[3] == 0) {
        f_ApplyTombaStatusCommand(a, 1);
        if (D_800BFAD6 == 0) {
            a[0x2B] = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 0);
        }
    } else if (D_800BFAD6 == 0) {
        switch (b[0x5E]) {
        case 0:
        case 1:
            a[0x2B] = *(u16 *)(a + 0x140) >> 4;
            break;
        case 2:
            a[0x2B] = g_ContactAngle >> 4;
            break;
        case 3:
        case 4:
            a[0x2B] = (*(s16 *)(a + 0x140) + 0x800) >> 4;
            break;
        }
        f_TryApplyTombaActorDamage(a, b, 1, 0);
    }
}

void func_8010E1E8(u8 *a, u8 *b) {
    s32 r;
    s32 t;
    s32 u;

    r = f_ClassifyTombaActorCylinderContact(a, b, 0);
    if (r >= 0) {
        if (b[0x5E] != 0) {
            if (!(FU16(a, 0x17E) & 0x200)) {
                if (!(a[0] & 4)) {
                    t = (rcos(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
                    u = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
                    F16(a, 0x2E) = FU16(b, 0x2E) + t;
                    F16(a, 0x36) = FU16(b, 0x36) - (u >> 12);
                }
                f_ApplyTombaStatusCommand(a, 1);
                if (D_800BFAD6 == 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, b, 1, 0);
                }
            }
        } else {
            f_ResolveTombaActorImpactResponse(a, b, r, 2);
            if (b[0] == 2) {
                b[0] = 6;
            }
        }
    }
}

void func_8010E338(u8 *a, u8 *b)
{
    s32 r;
    s32 x;
    s32 z;

    r = f_ClassifyTombaActorCylinderContact(a, b, 0);
    if (r < 0) {
        return;
    }
    if (!(a[0] & 4)) {
        x = (rcos(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        z = (rsin(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        H(a, 0x2E) = U(b, 0x2E) + x;
        H(a, 0x36) = U(b, 0x36) - z;
    }
    if (b[0x5E] == 0) {
        a[0x2B] = g_ContactAngle >> 4;
        if (f_TryApplyTombaActorDamage(a, b, 1, 1) != 0) {
            f_ApplyTombaStatusCommand(a, 1);
        }
    } else {
        if (a[0x144] == 1) {
            if (r < 2) {
                f_StartActorImpactOrTombaRebound(b, 2, 3, 0x1E);
                return;
            }
        }
        if (!(r & 1)) {
            a[0x60] = 1;
            a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, H(a, 0x140), 1) + 2;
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
void func_8010E4B0(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        b[0x2B] = 1;
        if (g_ScriptedInteractionMode == 0) {
            k = *(u16 *)(a + 0x140) - 0x400;
            d = ratan2(-(s16)(*(u16 *)(b + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4100;
                D_1F80018C = *(u16 *)(a + 0x140) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = *(u16 *)(a + 0x140) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4200;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x50 >= D_1F80008C_u16) {
            b[0x2B] = 2;
            if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C_u16 && !(a[0] & 4)) {
                s32 x = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
                s32 z = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
                *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E) + x;
                *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36) - (z >> 12);
            }
        }
    }
}

void func_8010E6BC(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(*(u16 *)(a + 0x17E) & 0x200) && f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        b[0x2B] = 1;
        if (g_ScriptedInteractionMode == 0) {
            k = *(u16 *)(a + 0x140) - 0x400;
            d = ratan2(-(s16)(*(u16 *)(b + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4101;
                D_1F80018C = *(u16 *)(a + 0x140) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = *(u16 *)(a + 0x140) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4201;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x50 >= D_1F80008C_u16) {
            b[0x2B] = 2;
            if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C_u16 && !(a[0] & 4)) {
                s32 x = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
                s32 z = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
                *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E) + x;
                *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36) - (z >> 12);
            }
        }
    }
}

/* The locals are reused as retail reuses their registers: ax also holds the first box sum, w the |sy| and the
 * snap distance, kind the box row. */
void func_8010E8D8(u8 *a, u8 *b, u8 *c)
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

    if ((u16)(U(a, 0x36) - U(c, 0x34) + 0x258) >= 0x259) {
        return;
    }
    ww = U(b, 0x80);
    ax = ww + (dx = U(a, 0x2E) - U(c, 0x2C));
    if (H(b, 0x82) < (u16)ax) {
        return;
    }
    ww = ww + (dy = U(a, 0x32) - U(c, 0x30));
    if (H(b, 0x82) < (u16)ww) {
        return;
    }
    sx = (rcos(H(b, 0x58)) * H(b, 0x80)) >> 12;
    sy = -(rsin(H(b, 0x58)) * H(b, 0x80)) >> 12;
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
        kind = H(c, 0x30);
        if (H(a, 0x32) < kind - d[0]) {
            if (kind - H(b, 0x84) - d[0] > H(a, 0x32) + H(a, 0x86) - H(a, 0x84)) {
                return;
            }
            U(a, 0x32) = U(c, 0x30) - U(b, 0x84) - (u16)d[0] - (U(a, 0x86) - U(a, 0x84));
        } else {
            if (kind + H(b, 0x84) - d[0] < H(a, 0x32) - H(a, 0x84)) {
                return;
            }
            d[0];
            if (dx > 0) {
                s32 m1 = U(c, 0x2C) + sx2;
                s32 e1 = m1 - U(a, 0x2E);
                w = e1 + 8;
                if ((u16)w < 0x39) {
                    U(a, 0x2E) = m1;
                    return;
                }
            } else {
                s32 m2 = U(c, 0x2C) - sx2;
                s32 e2 = U(a, 0x2E) - m2;
                w = e2 + 8;
                if ((u16)w < 0x39) {
                    U(a, 0x2E) = m2;
                    return;
                }
            }
            U(a, 0x32) = U(a, 0x84) + (U(c, 0x30) + U(b, 0x84) - (u16)d[0]);
        }
    } else {
        if (H(c, 0x2C) + d[1] < H(a, 0x2E)) {
            s32 e1 = d[1] + 0x6E;
            s32 e2;
            if (H(c, 0x2C) + e1 < H(a, 0x2E) - H(a, 0x80)) {
                return;
            }
            e2 = (u16)d[1] + 0x6E;
            U(a, 0x2E) = U(a, 0x80) + (U(c, 0x2C) + e2);
        } else {
            s32 e3 = d[1] - 0x6E;
            s32 e4;
            if (H(c, 0x2C) + e3 > H(a, 0x2E) + H(a, 0x80)) {
                return;
            }
            e4 = (u16)d[1] - 0x6E;
            U(a, 0x2E) = U(c, 0x2C) + e4 - U(a, 0x80);
        }
    }
}

s32 func_8010ED60(u8 *a, u8 *b) {
    s16 dx = FU16(a, 0x2E) - FU16(b, 0x2E);
    s16 dz = FU16(a, 0x36) - FU16(b, 0x36);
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

    ra = FU16(a, 0x80);
    rb = FU16(b, 0x80);
    if ((u16)d > F16(a, 0x80) + F16(b, 0x80)) {
        return -1;
    }
    b84 = FU16(b, 0x84);
    a84 = FU16(a, 0x84);
    b86 = FU16(b, 0x86);
    dy = FU16(a, 0x32) - FU16(b, 0x32);
    h = (b84 + FU16(a, 0x86)) - a84;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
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
s32 func_8010EEA8(u8 *a)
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
                    r = func_8010ED60(a, b);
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
                    if (func_8010ED60(a, b) != 0) {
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

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount_u8;
static inline void ActorOnCylinderTop(u8 *a, u8 *b, u8 *e)
{
    s16 dx;
    s16 dz;
    u16 d;
    u16 dy;
    u16 off;
    u16 h;

    dx = U(a, 0x2E) - U(e, 0x2C);
    dz = U(a, 0x36) - U(e, 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (H(a, 0x82) - H(a, 0x80) + H(b, 0x80) >= d) {
        dy = U(a, 0x32) - U(e, 0x30);
        h = U(a, 0x86);
        off = U(b, 0x84) + (h - U(a, 0x84));
        dy += off;
        if (dy <= (s16)h + H(b, 0x86)) {
            H(a, 0x32) = U(e, 0x30) - off;
            a[0x29] = 1;
        }
    }
}
static inline void ActorUnderRaisedBox(u8 *a, u8 *b)
{
    u16 h84;
    u16 h86;
    s32 t;

    h84 = U(b, 0x84);
    t = h84 + 300;
    H(b, 0x84) = t;
    t = U(b, 0x86);
    h86 = t;
    t += 300;
    H(b, 0x86) = t;
    if (func_800240FC(a, b)) {
        H(a, 0x4A) -= 0x800;
        if (H(a, 0x4A) < -0x2000) {
            H(a, 0x4A) = -0x2000;
        }
        a[0x29] = 1;
    }
    H(b, 0x84) = h84;
    H(b, 0x86) = h86;
}
void func_8010EFBC(u8 *a)
{
    u8 **l;
    u8 **m;
    u8 *b;
    u8 *c;

    l = g_ActorListB;
    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 0x16:
                ActorOnCylinderTop(a, b, P(b, 0xC0));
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
        if (c[0] & 1) {
            if (c[2] == 8) {
                f_SnapActorOntoCylinderTop(a, c);
            } else if (c[2] == 0x12) {
                if (c[3] != 8) {
                    ActorUnderRaisedBox(a, c);
                }
            }
        }
    }
}

extern u8 g_ActorLoopCount2;
void func_8010F240(void)
{
    u8 **l = g_ActorListA;
    u8 **m;
    u8 *a;
    u8 *b;

    g_ActorLoopCount2 = g_ActorListACount_u8;
    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *l;
        g_ActorLoopCount2--;
        l++;
        if (a[2] == 0x21 || a[0] == 2 || (a[0] & 8)) {
            continue;
        }
        m = g_ActorListB;
        g_ActorLoopCount = g_ActorListBCount;
        while (g_ActorLoopCount != 0) {
            b = *m;
            g_ActorLoopCount--;
            m++;
            if (b[0] & 1) {
                switch (b[2]) {
                case 0x1C:
                case 0x1D:
                    if (a[2] == 0) {
                        func_800241FC(a, b);
                    } else if (func_8002421C(a, b) == 2) {
                        a[0x29] = 1;
                    }
                    break;
                case 0x20:
                    if (func_8002421C(a, b) == 2) {
                        a[0x29] = 1;
                    }
                    break;
                case 0xC:
                case 0x1F:
                    func_8002421C(a, b);
                    break;
                case 0x16:
                case 0x17:
                    f_PushActorOutsidePartCylinder(a, b, *(u8 **)(b + 0xC0));
                    break;
                case 0x15:
                    func_8010E8D8(a, b, *(u8 **)(b + 0xC0));
                    break;
                }
            }
        }
    }
}

void func_8010F40C(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;
    s32 r;

    g_ActorLoopCount = g_ActorListACount_u8;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            if (p[0xC] == 9) {
                if (!(H(a, 0x17E) & 0x8200)) {
                    func_8010E4B0(a, p);
                }
            } else {
                switch (p[2]) {
                case 11:
                    func_8010E6BC(a, p);
                    break;
                case 0:
                    r = f_ClassifyTombaActorCylinderContact(a, p, 1);
                    if (r >= 0) {
                        if (a[0x164] == 0xC) {
                            f_ResolveTombaActorImpactResponse(a, p, r, 4);
                        } else if (p[3] == 3 || p[3] == 4) {
                            f_ResolveTombaActorImpactResponse(a, p, r, 2);
                        } else {
                            f_ResolveTombaActorImpactResponse(a, p, r, 1);
                        }
                    }
                    break;
                case 16:
                    func_8010E338(a, p);
                    break;
                case 8:
                    f_ResolveTombaType8ActorContact(a, p);
                    break;
                case 17:
                    func_8010D188(a, p);
                    break;
                case 18:
                    func_8010D90C(a, p);
                    break;
                case 30:
                    if (!(U(a, 0x17E) & 0x200)) {
                        if (f_ResolveTombaRadialContactAndSide(a, p) != 0) {
                            f_ApplyTombaStatusCommand(a, 1);
                            if (D_800BFAD6 == 0) {
                                a[0x2B] = g_ContactAngle >> 4;
                                f_TryApplyTombaActorDamage(a, p, 1, 1);
                            }
                        }
                    }
                    break;
                case 33:
                    func_8010E0C4(a, p);
                    break;
                case 25:
                    func_8010E1E8(a, p);
                    break;
                case 86:
                    f_ResolveTombaConfiguredActorContact(a, p, 0);
                    break;
                }
            }
        }
    }
}

/* func_801103C0, inlined */
static inline void inl_801103C0(u8 *a, u8 *b) {
    if (func_8010C008(a, b, M2C_FIELD(b, u8 **, 0xC0)) == 2 && D_800BF80D == 0 && !(g_PurifiedAreas & 2) &&
        M2C_FIELD(a, s16 *, 0x32) >= -0x987) {
        M2C_FIELD(a, s16 *, 0x6A) = -0x7900;
    }
}
void func_8010F690(u8 *a) {
    u8 **l = g_ActorListB;
    u8 *p;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0xE:
            case 0xF:
                f_ArmTombaFacingInteraction44(a, p);
                break;
            case 0xC:
                f_ResolveTombaPlaneTransitionActorContact(a, p);
                break;
            case 0x17:
                if (p[0x47] == 2) {
                    func_8010C008(a, p, M2C_FIELD(p, u8 **, 0xC0));
                } else {
                    f_ResolveActorAgainstPartCylinderContact(a, p, M2C_FIELD(p, u8 **, 0xC0));
                }
                break;
            case 0x18:
                f_TestAndMarkTombaActorCylinderOverlap(a, p);
                break;
            case 0x16:
                inl_801103C0(a, p);
                break;
            case 0x13:
                func_8010DBEC(a, p, M2C_FIELD(p, u8 **, 0xC4));
                break;
            case 0x15:
                func_8010CA24(a, p, M2C_FIELD(p, u8 **, 0xC0));
                break;
            case 0x12:
            case 0x19:
            case 0x1A:
            case 0x1D:
            case 0x20:
                f_ResolveTombaType12ActorContact(a, p);
                break;
            case 0x1C:
                func_8010BE94(a, p);
                break;
            case 0x1F:
                func_80023764(a, p);
                break;
            case 0x65:
                func_8010BB74(a, p);
                break;
            case 0x32:
            case 0x4B:
                f_ArmTombaFacingInteraction45(a, p);
                break;
            }
        }
    }
}

extern s16 g_ActorListACount;
extern u8 *g_ActiveWorldActors;
void func_8010F87C(void) {
    u8 *a;
    u8 **p;
    u8 *b;
    s32 r;
    s32 c;
    s32 k;

    if (g_ActorListACount == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListA;
            g_ActorLoopCount = *(u8 *)&g_ActorListACount;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 0:
                        f_ResolveActiveColliderConfiguredStaticContact(a, b, 0);
                        break;
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                        break;
                    case 16:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if ((u16)(FU16(a, 0x84) + (FU16(a, 0x32) - FU16(b, 0x32) + 0x78)) <= F16(a, 0x86) + 0x78) {
                                if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80) {
                                    a[0x2B] = 2;
                                }
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 30:
                        if (b[0x5E] != 0) {
                            break;
                        }
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (b[0x5E] == 0) {
                                if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 2) & 0x80) {
                                    a[0x2B] = 2;
                                }
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 25:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
{ u16 d; if (F16(b, 0x84) >= 0xB5) { d = FU16(a, 0x84) + (FU16(a, 0x32) - FU16(b, 0x32) + 0xB4); if (d > F16(a, 0x86) + 0xB4) { break; } } else { d = FU16(a, 0x32) - FU16(b, 0x32) + (FU16(a, 0x84) + FU16(b, 0x84)); if (d > F16(a, 0x86) + F16(b, 0x86)) { break; } } }
                            if (b[0xBF] == 0) {
                                r = f_ApplyActiveColliderBlockingResponse(a, b, 0, 3);
                            } else {
                                r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                            }
                            if (r & 0x80) {
                                a[0x2B] = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 17:
                        func_8010D3E0(a, b);
                        break;
                    }
                }
            }
        }
    }
}

s32 func_8010FB64(u8 *a)
{
    u8 *p;
    u8 *g;
    s32 k;
    s32 r;

    for (p = g_ActiveWorldActors; p != 0; p = (u8 *)W(p, 0x24)) {
        g = (u8 *)&g_GameState;
        if ((p[0] & 1) && p[3] == 0x82 && g[0x185] < 8 && p[0x2B] == 0 && (p[0x46] & 8)) {
            if (f_TestActorCylinderOverlap(p, a) == 0) {
                continue;
            }
            k = D_80134C08[p[2]];
            switch (p[2]) {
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
            if (p[0x5E] != 0) {
                k |= 8;
                r = k & 0xF;
            }
            if (r == 2) {
                p[4] = 3;
                p[0] = 2;
                p[0x2B] = 2;
                a[0] = 2;
                a[4] = 2;
                a[5] = 1;
                a[6] = 0;
                f_SpawnImpactTransientEffect(2, p + 0x2C, 0, p + 0x68);
                f_PlaySoundEffect(0xE, 0, 0);
                return 0;
            }
        } else if (p[0] == 1 && p[0x2B] == 0 && f_TestActorCylinderOverlapWithRadius(p, a, H(a, 0x80) + 0x64) != 0) {
            f_ApplyActiveColliderImpactResponse(p, a, 0, 0);
            return 1;
        }
    }
    return 0;
}

typedef struct { u8 pad[0x32]; s16 y; u8 pad2[0x158 - 0x34]; u8 *sup; } TombaS;
extern TombaS g_Tomba_TombaS;
extern s16 g_ActorListBCount_s16;
/* func_80110A94, inlined */
static inline void inl_80110A94(u8 *a, u8 *b)
{

    if (H(b, 0x32) >= g_Tomba_TombaS.y - 0x8C && f_TestActorCylinderOverlap(a, b) != 0) {
        if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x80) & 0x80) {
            a[0x2B] = 2;
            b[0] = 2;
            b[4] = 2;
            b[5] = 6;
            b[6] = 0;
        }
        b[0x2B] = 1;
        g_ActorLoopCount = 0;
    }
}
void func_8010FD5C(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    s32 t;

    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = P(a, 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListB;
            g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 12:
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 23:
                        t = a[2];
                        if (t != 0) {
                            if (b == g_Tomba_TombaS.sup) {
                                break;
                            }
                        }
                        if (b[0x47] == 2) {
                            if (f_TestActorAgainstPartCylinderOverlap(a, b, P(b, 0xC0)) != 0) {
                                if (a[0x5F] == 0x10) {
                                    H(a, 0x32) = U(a, 0x84) + (U(P(b, 0xC0), 0x30) + (U(b, 0x86) - U(b, 0x84)));
                                }
                                f_ApplyActiveColliderImpactResponse(a, b, P(b, 0xC0), 0x1200);
                                g_ActorLoopCount = 0;
                            }
                        } else {
                            if (t == 0) {
                                if (b == g_Tomba_TombaS.sup) {
                                    break;
                                }
                            }
                            f_ResolveActiveColliderPartContact(a, b, P(b, 0xC0), 0x1200);
                        }
                        break;
                    case 21:
                        func_8010D568(a, b, P(b, 0xC0));
                        break;
                    case 19:
                        f_ResolveActiveColliderPartContact(a, b, P(b, 0xC4), 0);
                        break;
                    case 28:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if ((a[0x5F] & 0x80) || (a[0x46] & 0xC)) {
                                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                                b[0x2B] = 1;
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 25:
                    case 26:
                    case 29:
                        func_80021800(a, b);
                        break;
                    case 32:
                        inl_80110A94(a, b);
                        break;
                    case 22:
                        func_8010DF24(a, b);
                        break;
                    case 101:
                        func_8010BCC8(a, b);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
/* func_80110CB8, inlined */
static inline void inl_80110CB8(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 1:
                if (a[3] != 1) {
                    break;
                }
            case 0:
            case 4:
                func_8010EFBC(a);
                break;
            }
        }
    }
}
void func_801100A8(void) {
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    default:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        do {
            f_ResolveTombaClass5ActorContacts(g);
        } while (0);
        func_8010F40C(g);
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            func_8010F690(g);
        }
    case 0:
    case 6:
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    func_8010F87C();
    func_8010FD5C();
    inl_80110CB8();
    func_8010F240();
    func_8010C928(g);
}

extern s16 g_ScriptedButtonsPressed;
extern s16 g_ScriptedButtonsHeld;
u8 *func_80110214(u8 *a)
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
                if (b[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(a, b, P(b, 0xC0)) != 0) {
                    b[0x29] = 1;
                    v = U(b, 0x80);
                    w = U(a, 0x80);
                    a[0x164] = 1;
                    a[0x15C] = 0;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                    H(a, 0x152) = v + w - 0xC;
                    if (b[3] >= 0xB) {
                        g_ScriptedInteractionMode = 2;
                        a[4] = 4;
                        g_ScriptedButtonsPressed = 0;
                        g_ScriptedButtonsHeld = 0;
                    }
                }
                break;
            case 0x16:
                if (b[0xBF] != 0 && f_TestTombaSupportPointAgainstPartBounds(a, b, P(b, 0xC0)) != 0) {
                    H(a, 0x156) = 0x14;
                    v = U(b, 0x80);
                    w = U(a, 0x80);
                    a[0x164] = 2;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                    H(a, 0x152) = v + w - 0x28;
                }
                break;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

void func_801103C0(u8 *a, u8 *b) {
    if (func_8010C008(a, b, M2C_FIELD(b, u8 **, 0xC0)) == 2 && D_800BF80D == 0 && !(g_PurifiedAreas & 2) &&
        M2C_FIELD(a, s16 *, 0x32) >= -0x987) {
        M2C_FIELD(a, s16 *, 0x6A) = -0x7900;
    }
}

#define FP(p, o) M2C_FIELD(p, u8 **, o)
extern u8 *D_800E7FD8;
void func_80110430(u8 *a, u8 *b) {
    if (b[0x47] == 2) {
        if (f_TestActorAgainstPartCylinderOverlap(a, b, FP(b, 0xC0)) != 0) {
            if (a[0x5F] == 0x10) {
                F16(a, 0x32) = FU16(a, 0x84) + (FU16(FP(b, 0xC0), 0x30) + (FU16(b, 0x86) - FU16(b, 0x84)));
            }
            f_ApplyActiveColliderImpactResponse(a, b, FP(b, 0xC0), 0x1200);
            g_ActorLoopCount = 0;
        }
    } else if (a[2] != 0 || b != D_800E7FD8) {
        f_ResolveActiveColliderPartContact(a, b, FP(b, 0xC0), 0x1200);
    }
}

void func_80110504(u8 *a, u8 *b) {
    s32 k = 2;
    u16 t, u;

    if (b[0x47] != k && f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC0)) != 0) {
        t = M2C_FIELD(b, u16 *, 0x80);
        b[0x29] = 1;
        u = M2C_FIELD(a, u16 *, 0x80);
        a[0x164] = 1;
        a[0x15C] = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        M2C_FIELD(a, s16 *, 0x152) = t + u - 12;
        if (b[3] >= 11) {
            g_ScriptedInteractionMode = k;
            a[4] = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
    }
}

void func_801105B8(u8 *a, u8 *b) {
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if ((u16)(M2C_FIELD(a, u16 *, 0x84) + (M2C_FIELD(a, u16 *, 0x32) - M2C_FIELD(b, u16 *, 0x32) + 0x78)) <= M2C_FIELD(a, s16 *, 0x86) + 0x78) {
            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80) {
                a[0x2B] = 2;
            }
            g_ActorLoopCount = 0;
        }
    }
}

void func_8011064C(void *a, u8 *b)
{
    if (b[0x47] == 2) {
        func_8010C008(a, b, *(void **)(b + 0xC0));
    } else {
        f_ResolveActorAgainstPartCylinderContact(a, b, *(void **)(b + 0xC0));
    }
}

void func_80110694(u8 *a, u8 *b) {
    u8 *c = FP(b, 0xC0);
    s16 dx, dz;
    u16 r, cy, ah;
    s32 h, d;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (F16(a, 0x82) - F16(a, 0x80) + F16(b, 0x80) < r) {
        return;
    }
    d = FU16(a, 0x32) - (cy = FU16(c, 0x30));
    ah = FU16(a, 0x86);
    h = FU16(b, 0x84) + (ah - FU16(a, 0x84));
    if ((u16)(d + h) > (s16)ah + F16(b, 0x86)) {
        return;
    }
    F16(a, 0x32) = cy - h;
    a[0x29] = 1;
}

void func_80110788(u8 *a, u8 *b) {
    u8 v;

    if (b[2] == 0x19) {
        v = b[0xBF];
    } else {
        v = b[0x5E];
    }
    if (v == 0 && f_TestActorCylinderOverlapWithRadius(a, b, M2C_FIELD(b, s16 *, 0x80) + 0x190) != 0) {
        if (D_1F80008C < D_1F800084) {
            D_1F800084 = D_1F80008C;
            D_1F800080_u8Ptr = b;
        }
    }
}

void func_8011080C(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u16 lim = M2C_FIELD(g, u16 *, 0xA);

    if (g[0xF] == 2) {
        if (M2C_FIELD(a, s16 *, 0x36) >= 0x41E7) {
            lim += 0x28;
        }
    } else if (g[0xF] == 5) {
        if (M2C_FIELD(a, s16 *, 0x2E) < 0x19DF) {
            M2C_FIELD(a, s16 *, 0x2E) = 0x19DF;
        }
    }
    if (!(a[0x145] & 1) && M2C_FIELD(a, s16 *, 0x32) >= (s16)lim - M2C_FIELD(a, s16 *, 0x62)) {
        M2C_FIELD(a, s16 *, 0x32) = lim - M2C_FIELD(a, u16 *, 0x62);
        f_ApplyTombaSupportedContactState(a);
        a[0x29] |= 0x80;
    }
}

s32 func_801108D4(u8 *a, u8 *b) {
    if (b[0x5E] != 0) {
        return 0;
    }
    if (f_TestActorCylinderOverlap(a, b) == 0) {
        return 0;
    }
    if (b[0x5E] == 0) {
        if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 2) & 0x80) {
            a[0x2B] = 2;
        }
    }
    g_ActorLoopCount = 0;
    return 1;
}

void func_80110968(u8 *a, u8 *b)
{
    u16 x, y;

    if (b[3] != 8) {
        x = H(b, 0x84);
        y = H(b, 0x86);
        H(b, 0x84) += 0x12C;
        H(b, 0x86) += 0x12C;
        if (func_800240FC(a, b)) {
            H(a, 0x4A) -= 0x800;
            if (H(a, 0x4A) < -0x2000) {
                H(a, 0x4A) = -0x2000;
            }
            a[0x29] = 1;
        }
        U(b, 0x84) = x;
        U(b, 0x86) = y;
    }
}

void func_80110A18(u8 *a, u8 *b) {
    u16 t;

    if (b[0xBF] != 0 && f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC0)) != 0) {
        M2C_FIELD(a, s16 *, 0x156) = 20;
        t = M2C_FIELD(b, u16 *, 0x80) + M2C_FIELD(a, u16 *, 0x80);
        a[0x164] = 2;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        M2C_FIELD(a, s16 *, 0x152) = t - 0x28;
    }
}

extern s8 g_ActorLoopCount_u8[];
extern s16 g_Tomba_yInt;
void func_80110A94(void *arg0, void *arg1) {
    if ((M2C_FIELD(arg1, s16 *, 0x32) >= (g_Tomba_yInt - 0x8C)) && (f_TestActorCylinderOverlap() != 0)) {
        if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 0x80) & 0x80) {
            M2C_FIELD(arg0, s8 *, 0x2B) = 2;
            M2C_FIELD(arg1, s8 *, 0) = 2;
            M2C_FIELD(arg1, s8 *, 4) = 2;
            M2C_FIELD(arg1, s8 *, 5) = 6;
            M2C_FIELD(arg1, s8 *, 6) = 0;
        }
        M2C_FIELD(arg1, s8 *, 0x2B) = 1;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void func_80110B2C(u8 *a, u8 *b) {
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);

    if (r >= 0) {
        if (a[0x164] == 12) {
            f_ResolveTombaActorImpactResponse(a, b, r, 4);
        } else if (b[3] == 3 || b[3] == 4) {
            f_ResolveTombaActorImpactResponse(a, b, r, 2);
        } else {
            f_ResolveTombaActorImpactResponse(a, b, r, 1);
        }
    }
}

void func_80110BB8(u8 *a, u8 *b)
{
    s32 r;
    u16 d;

    if (f_TestActorCylinderOverlap(a, b) == 0) {
        return;
    }
    if (H(b, 0x84) >= 0xB5) {
        d = U(a, 0x84) + (U(a, 0x32) - U(b, 0x32) + 0xB4);
        if (d > H(a, 0x86) + 0xB4) {
            return;
        }
    } else {
        d = U(a, 0x32) - U(b, 0x32) + (U(a, 0x84) + U(b, 0x84));
        if (d > H(a, 0x86) + H(b, 0x86)) {
            return;
        }
    }
    if (b[0xBF] == 0) {
        r = f_ApplyActiveColliderBlockingResponse(a, b, 0, 3);
    } else {
        r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
    }
    if (r & 0x80) {
        a[0x2B] = 2;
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
void func_80110CB8(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 1:
                if (a[3] != 1) {
                    break;
                }
            case 0:
            case 4:
                func_8010EFBC(a);
                break;
            }
        }
    }
}

extern u8 g_SceneState_u8Array_8[];
extern u8 g_AreaSection_u8_8;
extern u8 *g_PipeAreaPlacementTablesByScene[];
extern u8 g_PipeAreaLateAreaPlacements[];
void func_80111BE0(void);
u8 *f_AllocateActor(u8 *a, s32 b, s32 c, s32 d);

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
void f_SpawnPipeAreaSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    if (g_AreaSection_u8_8 >= 0xF) {
        e = g_PipeAreaLateAreaPlacements;
    } else {
        e = g_PipeAreaPlacementTablesByScene[mode];
    }
    H(a, 8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (e[0xB] == 1 && ((U(GS01(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS01()[3] != 0) {
            goto next;
        }
        if (mode != 0 && H(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {

        case 0:
            break;
        case 1:
            if (mode == 6) {
                GB01()[0x45] = 1;
            } else {
                GB01()[0x45] = 0;
            }
            U(GB01(), 8) = U(e, 4);
            if (GB01()[0xF] == 2) {
                U(GB01(), 0xA) = U(e, 6) - 0xDC;
            } else {
                U(GB01(), 0xA) = U(e, 6);
            }
            U(GB01(), 0xC) = U(e, 8);
            break;
        case 2:
            if (GS01()[3] != 0) {
                goto next;
            }
            func_80133574(0, e[3]);
            goto next;
        case 4:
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
            func_80111BE0();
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
            if (!(U(GS01(), 0x5E6) & 2)) {
                goto next;
            }
            break;
        }
    spawn:
        p = f_AllocateActor(a, e[0], e[1], e[2]);
        if (p != NULL) {
            *(s32 *)(p + 0x2C) = H(e, 4) << 16;
            *(s32 *)(p + 0x30) = H(e, 6) << 16;
            *(s32 *)(p + 0x34) = H(e, 8) << 16;
            p[3] = e[3];
            H(p, 0x54) = 0;
            H(p, 0x56) = 0;
            H(p, 0x58) = 0;
            *(s32 *)(p + 0x1C) = *(s32 *)(e + 0xC);
            if (mode != 0) {
                *(u8 **)(a + (H(a, 8) << 2) + 0xC) = p;
                H(a, 8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

extern ClutCycle D_801352CC[];
extern s8 D_80138FD0[];
void func_801112C0(s32 arg0) {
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
void func_80132F5C(void);
/* func_80111C58, inlined */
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
void f_UpdatePipeAreaSceneController(u8 *a) {
    u8 *g;
    u8 *e;
    u8 *g_f;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnPipeAreaSceneActorsFromPlacementTable(a, 0);
        func_801112C0(0);
        func_80132F5C();
        f_SpawnPersistentPickupPlacementTable(3, 0);
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == 2) {
            a[3] = g[0xF] + 1;
            f_SpawnPipeAreaSceneActorsFromPlacementTable(a, 3);
            a[5] = 3;
        }
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(a) != 0) {
            f_SpawnPipeAreaSceneActorsFromPlacementTable(a, a[3]);
        }
        inl_80111C58();
        e = g_Tomba;
        g_f = g_SceneState_u8Array;
        if (g_f[0xE] != 0) {
            if (g_f[0xF] == 0) {
                if (M2C_FIELD(e, s16 *, 0x36) >= 0x28E7) {
                    M2C_FIELD(e, s32 *, 0x34) = 0x28E60000;
                    g_TombaZ_s16 = M2C_FIELD(e, u16 *, 0x36);
                }
            } else if (g_f[0xF] == 1) {
                if (M2C_FIELD(e, s16 *, 0x36) >= 0x2901) {
                    M2C_FIELD(e, s32 *, 0x34) = 0x29000000;
                    g_TombaZ_s16 = M2C_FIELD(e, u16 *, 0x36);
                }
            } else if (g_f[0xF] == 4) {
                if (M2C_FIELD(e, s16 *, 0x36) >= 0x3F0A) {
                    M2C_FIELD(e, s32 *, 0x34) = 0x3F090000;
                    g_TombaZ_s16 = M2C_FIELD(e, u16 *, 0x36);
                }
            }
        }
        func_801112C0(1);
        f_PruneRetiredInteriorSceneChildren(a);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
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
void f_UpdatePipeAreaAmbientSoundController(u8 *a)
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

    switch (a[4]) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(3);
        for (i = 0; i < 3; i++) {
            D_80138FE0[i].state = 0;
            D_80138FE0[i].b1 = 0;
            D_80138FE0[i].h = 0;
        }
        a[4] = 1;
    case 1:
        for (i = 0; i < 3; i++) {
            g = G870;
            s = &D_80138FE0[i];
            if (g[3] != 0 || (s8)g_SceneState_u8Array[5] >= 2 || g_SceneState_u8Array[0xE] != 0) {
                w = 0;
            } else {
                switch (i) {
                case 0: {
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
                    if (best > 0x400 || dy > 0x40) {
                        w = 0;
                        break;
                    }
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
                    if ((u32)(ang - 0x381) < 0xFF) {
                        l2 = v;
                        rr = v;
                    } else if (ang < 0x400) {
                        rr = v;
                        l2 = (v * rsin(ang)) >> 12;
                        if (l2 >= 0x80) {
                            l2 = 0x7F;
                        } else if (l2 < 0) {
                            l2 = 0;
                        }
                    } else {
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
            if (g_ScriptedInteractionMode == 1) {
                w >>= 1;
                w &= 0x7FFF7FFF;
            }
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
            case 1:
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
        f_RetireSceneController(a);
        break;
    }
}

typedef struct {
    s16 x, y, w, h;
} RectA;
extern u8 *g_UiPrimitiveCursor;
extern void *g_RenderOrderingTables_voidPtr;
void func_80111BE0(void) {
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
void func_80111C58(void) {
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
s32 func_80111CCC(s32 x) {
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
void func_80111D74(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *o = P(a, 0x14);

    switch (a[5]) {
    case 0:
        {
        u8 *pos;
        if (t[5] != 0x12) {
            return;
        }
        pos = t + 0x2C;
        a[5]++;
        {
            s32 x = H(o, 0x2E);
            s32 z = H(o, 0x36);
            g_ScriptedInteractionMode = 2;
            t[0x147] = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(pos, x, z), H(t, 0x140), 0);
        }
        }
        f_ResetTombaControlState(t);
        f_ApplyTombaFacingYaw(t);
        H(a, 0x56) = U(t, 0x56);
        return;
    case 1:
        if (func_8004B528(a, o) == 1) {
            a[5]++;
            func_80113D04(o);
        }
        break;
    case 2:
        if (func_8004B528(a, o) == 2) {
            g_UsingItem = 0;
            g_ScriptedInteractionMode = 0;
            a[4] = 3;
        }
        break;
    }
    f_PositionActorFromModelParts(a, 0, W(t, 0xDC), W(t, 0xD0), 0);
    a[1] = 1;
    f_QueueClass5ActorForRender(a);
}

void func_80111ECC(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
            f_InitializeBackEquipmentProxyModel(arg0);
        }
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
            func_80111D74(arg0);
            return;
        }
        return;
    case 2:
        f_FillEquippedBucketFromSource(arg0);
        return;
    case 3:
        f_DestroyActor(arg0);
        break;
    }
}

extern s32 g_FileTableEntry10;
extern u8 D_80139294_u8Array[];
extern u8 D_800A3D40[];
void func_80111F94(u8 *a)
{
    F16(a, 0x5C) = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    switch (a[3] & 0x7F) {
    case 3:
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 6);
        F16(a, 0x68) = 0x7C;
        a[0xD] = 0;
        break;
    case 4:
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 7);
        F16(a, 0x68) = 0x7D;
        a[0xD] = 0;
        break;
    case 5:
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 8);
        F16(a, 0x68) = 0x7E;
        a[0xD] = 1;
        break;
    }
    a[0xB] = 0x11;
    F16(a, 0x80) = 0x19;
    F16(a, 0x82) = 0x32;
    F16(a, 0x84) = 0x32;
    a[0x47] = 0;
    a[8] = 0;
    F16(a, 0x5A) = 0;
    F16(a, 0x86) = 0x64;
    a[0x2B] = 0;
    if (a[3] & 0x80) {
        a[0] = 2;
        F16(a, 0x60) = F16(a, 0x68);
        f_InitializeActorScript(a, 0, D_800A3D40);
        a[0x70] = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        a[5] = 1;
    } else {
        a[0] = 1;
    }
    F16(a, 0x7A) = 0x1600;
    F16(a, 0x7C) = 0x1600;
    F16(a, 0x7E) = 0x1600;
}

extern u8 D_800BF9FF;
typedef struct { s16 a2; s16 a1; u8 w; u8 h; s16 k; } PickupDef;
extern PickupDef D_800A2A74;
void f_UpdatePipeAreaScenePropActor();
void func_80112A8C(u8 *a);
void func_80112BB8(void *arg0);
/* Shared A01 pickup/quest-prop lifecycle dispatcher. Handles hot-water transformations, anemone rewards,
 * persistent item grants, and several area-specific pickup variants.\n\nEvent ownership atlas: completes 0x11
 * Get Bombs!, 0x50 The Best Hash Potatoes!, 0x65 Sea Anemone's Burning Dregs. */
void f_UpdatePipeAreaQuestPickupActor(u8 *a)
{
    u8 *p;
    PickupDef *t;
    s16 k;
    u8 *q;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x18) != 0) {
                break;
            }
a[0] = 1;
F16(a, 0x80) = 0x14;
F16(a, 0x82) = 0x28;
F16(a, 0x84) = 0x14;
F16(a, 0x86) = 0x28;
FP(a, 0x10) = NULL;
F16(a, 0x56) = 0xC00;
            f_SetPickupWhiteTintEnabled(a, 1);
            p = f_AllocateActor(a, 0x82, 3, 0x10);
            if (p != NULL) {
FP(a, 0x10) = p;
p[3] = 0;
F16(p, 0x2E) = F16(a, 0x2E);
F16(p, 0x32) = F16(a, 0x32);
F16(p, 0x36) = F16(a, 0x36) + 0x64;
M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaScenePropActor;
            }
            break;
        case 1:
            t = &D_800A2A74;
            if (f_InitializeSinglePartActorModel(a, t->a1, D_800A2A74.a2) != 0) {
                break;
            }
            a[0] = 1;
            F16(a, 0x80) = t->w;
            F16(a, 0x82) = t->w * 2;
            F16(a, 0x84) = t->h;
            F16(a, 0x86) = t->h * 2;
            k = t->k;
            F16(a, 0x56) = 0;
            F16(a, 0x54) = 0;
            F16(a, 0x58) = 0xF46;
            FP(a, 0x10) = NULL;
            F16(a, 0x68) = k;
            f_SetPickupWhiteTintEnabled(a, 1);
            break;
        case 2:
            a[0xB] = 0x11;
            F16(a, 0x7A) = 0x1C00;
            F16(a, 0x7C) = 0x1C00;
            F16(a, 0x7E) = 0x1C00;
            F16(a, 0x5A) = 0;
            a[0x47] = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 4);
            a[0] = 1;
            F16(a, 0x80) = 0x20;
            F16(a, 0x82) = 0x40;
            F16(a, 0x84) = 0x20;
            F16(a, 0x86) = 0x40;
            f_SetPickupWhiteTintEnabled(a, 0);
            break;
        case 3:
        case 4:
        case 5:
        case 0x83:
        case 0x84:
            func_80111F94(a);
            break;
        case 6:
        case 7:
            a[0xB] = 0x11;
            F16(a, 0x7A) = 0x1C00;
            F16(a, 0x7C) = 0x1C00;
            F16(a, 0x7E) = 0x1C00;
            F16(a, 0x5A) = 0;
            a[0x47] = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 0xC);
            a[0] = 1;
            F16(a, 0x80) = 0x20;
            F16(a, 0x82) = 0x40;
            F16(a, 0x84) = 0x20;
            F16(a, 0x86) = 0x40;
            break;
        case 8:
            if (g_AreaSection != 0x1A) {
                a[4] = 3;
                break;
            }
            a[0xB] = 0x10;
            F16(a, 0x5A) = 0;
            a[0x47] = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 0xE);
            a[0] = 1;
            F16(a, 0x80) = 0x20;
            F16(a, 0x82) = 0x40;
            F16(a, 0x84) = 0x20;
            F16(a, 0x86) = 0x40;
            f_SetPickupWhiteTintEnabled(a, 0);
            F16(a, 0x68) = 0x92;
            break;
        case 9:
            a[3] = 0xF;
            f_InitializeSpriteGroundPickupFromRewardSelector(a);
            f_SetPickupWhiteTintEnabled(a, 0);
            a[0xB] = 0x10;
            a[3] = 9;
            a[0] = 1;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                break;
            }
        case 0:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
                f_UpdatePickupBlinkRenderFlag(a, 1);
            }
            break;
        case 2:
            f_TestAndQueueActorForRender(a);
            f_UpdatePickupBlinkRenderFlag(a, 0);
            break;
        case 3:
        case 4:
        case 5:
        case 0x83:
        case 0x84:
            f_TestAndQueueActorForRender(a);
            f_AdvanceActorTimedFrameSequence(a);
            switch (a[5]) {
            case 0:
                func_80112A8C(a);
                break;
            case 1:
                func_80112BB8(a);
                break;
            }
            break;
        case 6:
        case 7:
            f_TestAndQueueActorForRender(a);
            break;
        case 8:
            f_TestAndQueueActorForRender(a);
            f_UpdatePickupBlinkRenderFlag(a, 0);
            break;
        case 9:
            a[1] = 1;
            f_QueueClass5ActorForRender(a);
            f_UpdatePickupBlinkRenderFlag(a, 0);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            f_AddItemWithMessage(0x2B, 1);
            f_DespawnGrabbedItem(a);
            f_UpdateEvent(0x11);
a[4] = 3;
if (FP(a, 0x10) != NULL) {
    FP(a, 0x10)[4] = 3;
}

            g_GameState.pad1[0x18B] |= 2;
            break;
        case 1:
            f_GrantNonGemPickupReward(a);
            a[4] = 3;
            break;
        case 2:
            f_AddItemWithMessage(0x7F, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
            break;
        case 3:
        case 4:
        case 5:
            if (F16(a, 0x68) != 0x7E || f_UpdateEvent(0x50) >= 0) {
                f_GrantNonGemPickupReward(a);
                D_800BF9FF = 0;
            }
            a[4]++;
            break;
        case 6:
        case 7:
            if (f_UpdateEvent(0x65) >= 0) {
                f_AddItemWithMessage(0x3E, 1);
                f_DespawnGrabbedItem(a);
                g_GameState.pad1[0x17B] += 1 << ((a[3] & 1) * 2);
            }
            a[4] = 3;
            break;
        case 8:
            f_GrantNonGemPickupReward(a);
            g_GameState.pad1[0x195] |= 0x10;
            a[4] = 3;
            break;
        case 9:
            if (f_GrantHalfPotOfLifePickup(a) != 0) {
                g_GameState.pad1[0x195] |= 0x20;
                a[4] = 3;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u16 g_TombaX_u16;
/* Returns true only when Tomba is in the exterior faucet interaction region, is not travelling or in the
 * blocked appearance state, and no item is already under the hot-water faucet. */
s32 f_CanPlaceItemUnderHotWaterFaucet(void) {
    GameState *g = &g_GameState;

    if ((g->pad1[0x10] & 4) || (M2C_FIELD(g, u16 *, 0x2E) & 0x200) || g->pad1[2] != 0 || g->pad1[0x18E] != 0) {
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
    u8 *p = f_AllocateActor(NULL, 0, 5, 3);
    u8 *g;

    if (p != NULL) {
        g = g_SceneState_u8Array;
        g[2] = 1;
        g[3] = k;
        f_RemoveItemWithoutMessage(k, 1);
        M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaQuestPickupActor;
        switch (k) {
        case 0x7C:
            p[3] = 0x83;
            D_800BF9FF = 3;
            break;
        case 0x7D:
            p[3] = 0x84;
            D_800BF9FF = 4;
            break;
        }
    }
}

void func_80113B40();
void f_UpdatePipeAreaQuestPickupActor();
void f_UpdatePipeAreaScenePropActor();
void func_8012B464();
u8 *func_801128B8(s32 a, s32 b) {
    u8 *p = f_AllocateActor(a, 1, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = b;
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaQuestPickupActor;
    return p;
}

u8 *func_80112904(s32 a) {
    u8 *p = f_AllocateActor(a, 1, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = 0;
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaQuestPickupActor;
    return p;
}

void f_UpdatePipeAreaScenePropActor();
void f_UpdatePipeAreaQuestPickupActor();
u8 *func_80112948(s32 a0) {
    u8 *p = f_AllocateActor(a0, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p[3] = 2;
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaQuestPickupActor;
    return p;
}

void func_80112990(u8 *a) {
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 4);
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x20;
    M2C_FIELD(a, s16 *, 0x82) = 0x40;
    M2C_FIELD(a, s16 *, 0x84) = 0x20;
    M2C_FIELD(a, s16 *, 0x86) = 0x40;
    f_SetPickupWhiteTintEnabled(a, 0);
}

void func_80112A20(s32 arg0) {
    f_TestAndQueueActorForRender();
    f_UpdatePickupBlinkRenderFlag(arg0, 0);
}

void func_80112A50(void *arg0) {
    f_AddItemWithMessage(0x7F, 1);
    f_DespawnGrabbedItem(arg0);
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_80112A8C(u8 *a) {
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 0) {
            f_AdvanceHotWaterFaucetItemTransformation(a);
            a[6]++;
        }
        break;
    case 1:
        if (a[0x2B] == 0) {
            a[6] = 0;
        }
        break;
    }
    a[0x2B] = 0;
}

/* Advances the under-faucet item chain from 0x7C to 0x7D or from 0x7D to 0x7E and updates its persistent
 * transformation stage. */
void f_AdvanceHotWaterFaucetItemTransformation(u8 *a) {
    switch (M2C_FIELD(a, s16 *, 0x68)) {
    case 0x7C:
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 7);
        M2C_FIELD(a, s16 *, 0x68) = 0x7D;
        a[3] = 4;
        D_800BF9FF = 4;
        break;
    case 0x7D:
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 8);
        a[0xD] = 1;
        M2C_FIELD(a, s16 *, 0x68) = 0x7E;
        a[3] = 5;
        D_800BF9FF = 5;
        break;
    }
}

extern M2C_UNK D_80135628;
void func_80112BB8(void *arg0) {
    u8 temp_v1;

    f_RunActorScriptInterpreter();
    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        func_80112CB8(arg0);
        if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
            f_LoadActorScript(arg0, &D_80135628);
            M2C_FIELD(arg0, s8 *, 0x70) = 1;
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
            return;
        }
        return;
    case 1:
        func_80112CB8(arg0);
        if (M2C_FIELD(arg0, u8 *, 0x71) == 0) {
            M2C_FIELD(arg0, s16 *, 0x36) = 0x2340;
            M2C_FIELD(arg0, s8 *, 0x70) = 1;
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
            return;
        }
        break;
    case 2:
        if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s8 *, 5) = 0;
            M2C_FIELD(arg0, u8 *, 6) = 0U;
            M2C_FIELD(arg0, u8 *, 3) = (u8) (M2C_FIELD(arg0, u8 *, 3) & 0x7F);
            M2C_FIELD(arg0, u16 *, 0x68) = (u16) M2C_FIELD(arg0, u16 *, 0x60);
        }
        break;
    }
}

extern PairOwner g_Tomba_PairOwner;
void func_80112CB8(u8 *a) {
    PairOwner *g = &g_Tomba_PairOwner;

    M2C_FIELD(a, s16 *, 0x2E) = (g->p0[0x2C / 4] + g->p1[0x2C / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x32) = (g->p0[0x30 / 4] + g->p1[0x30 / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x36) = (g->p0[0x34 / 4] + g->p1[0x34 / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x2E) += rcos(M2C_FIELD(g, s16 *, 0x56)) >> 6;
    M2C_FIELD(a, s16 *, 0x2E) += rcos(M2C_FIELD(g, s16 *, 0x56)) >> 8;
    M2C_FIELD(a, s16 *, 0x32) -= 0x14;
}

extern u8 *g_SpawnedPickup;
extern u8 D_80135C38[];
extern u8 D_80135BE8[];
extern u8 *D_80138FFC_u8Ptr;
extern u8 D_80139000;
s32 func_80112DA0(u8 *a) {
    M2C_FIELD(a, s16 *, 0x32) += 8;
    if (M2C_FIELD(a, s16 *, 0x32) >= -0x1AB2) {
        M2C_FIELD(a, s16 *, 0x32) = -0x1AB2;
        return 1;
    }
    return 0;
}

/* Allocates the quest-pickup actor produced when an Anemone capture completes. The spawned pickup uses
 * subtype 5, the shared Pipe Area quest-pickup lifecycle, and reward variant 6 or 7 selected from the Anemone
 * index parity. */
u8 *f_SpawnAnemoneCaptureQuestPickup(u8 *a) {
    u8 t;
    u8 *p = f_AllocateActor(a, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    t = a[3];
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaQuestPickupActor;
    p[0x3] = (t & 1) + 6;
    M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
    M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, u16 *, 0x32);
    M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
    return p;
}

void func_80112E58(u8 *a) {
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 0xC);
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x20;
    M2C_FIELD(a, s16 *, 0x82) = 0x40;
    M2C_FIELD(a, s16 *, 0x84) = 0x20;
    M2C_FIELD(a, s16 *, 0x86) = 0x40;
}

void func_80112EDC(void) {
    f_TestAndQueueActorForRender();
}

/* Completes event 0x65, grants item 0x3E, despawns the held reward, and advances the indexed anemone progress
 * field.\n\nEvent ownership atlas: completes 0x65 Sea Anemone's Burning Dregs. */
void f_GrantAnemoneQuestReward(void *arg0) {
    if (f_UpdateEvent(0x65) >= 0) {
        f_AddItemWithMessage(0x3E, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0x17B] += 1 << ((M2C_FIELD(arg0, u8 *, 3) & 1) * 2);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

extern M2C_UNK D_80139294;
void func_80112F6C(void *arg0) {
    if (g_AreaSection != 0x1A) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    M2C_FIELD(arg0, s8 *, 0xB) = 0x10;
    M2C_FIELD(arg0, s16 *, 0x5A) = 0;
    M2C_FIELD(arg0, s8 *, 0x47) = 0;
    M2C_FIELD(arg0, s16 *, 0x5C) = 0;
    M2C_FIELD(arg0, s8 *, 0xD) = 0;
    M2C_FIELD(arg0, s32 *, 0x3C) = (s32) g_FileTableEntry10;
    f_StartActorTimedFrameSequence(arg0, &D_80139294, 0xE);
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s16 *, 0x80) = 0x20;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x40;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x20;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x40;
    f_SetPickupWhiteTintEnabled(arg0, 0);
    M2C_FIELD(arg0, s16 *, 0x68) = 0x92;
}

void func_80113014(s32 arg0) {
    f_TestAndQueueActorForRender();
    f_UpdatePickupBlinkRenderFlag(arg0, 0);
}

void func_80113044(void *arg0) {
    M2C_FIELD(arg0, s8 *, 3) = 0xF;
    f_InitializeSpriteGroundPickupFromRewardSelector();
    f_SetPickupWhiteTintEnabled(arg0, 0);
    M2C_FIELD(arg0, s8 *, 0xB) = 0x10;
    M2C_FIELD(arg0, s8 *, 3) = 9;
    M2C_FIELD(arg0, s8 *, 0) = 1;
}

void func_80113094(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_QueueClass5ActorForRender();
    f_UpdatePickupBlinkRenderFlag(arg0, 0);
}

extern u8 D_8013567C[];
extern u8 D_80135688[];
extern u8 D_80135694[];
extern u8 D_801356A0[];
extern u16 g_TombaY;
extern u16 g_TombaZ_u16;
s32 func_801130CC(u8 *a)
{
    s32 pad[4];
    u8 *t = g_CameraState_u8Array;
    s32 r;

    switch (a[6]) {
    case 0:
        f_SetCameraMode(7);
        H(t, 0x3A) = g_TombaX_u16;
        H(t, 0x3E) = g_TombaY;
        H(t, 0x42) = g_TombaZ_u16;
        f_StartCameraTransformInterpolation(t, D_8013567C, 0x20);
        a[6]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(t) == 1) {
            a[6]++;
        }
        break;
    case 2:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
            break;
        }
        f_StartCameraTransformInterpolation(t, D_80135688, 0x50);
        a[7] = 0;
        a[6]++;
        break;
    case 3:
        r = f_UpdateCameraTransformInterpolation(t);
        if (r == 1) {
            switch (a[7]) {
            case 0:
                f_StartCameraTransformInterpolation(t, D_80135694, 0x40);
                a[7]++;
                break;
            case 1:
                a[6]++;
                break;
            }
        }
        break;
    case 4:
        if (H(W(a, 0x10), 0x4A) == 0) {
            H(a, 0x40) = 0x30;
            a[6]++;
        }
        break;
    case 5:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
            break;
        }
        f_StartCameraTransformInterpolation(t, D_801356A0, 0x40);
        a[6]++;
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
void func_801132B8(void *arg0) {
    u8 temp_v1;
    void *temp_s1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    temp_s1 = M2C_FIELD(M2C_FIELD(arg0, void **, 0x10), void **, 0xC0);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BFA06 & 2) {
            M2C_FIELD(arg0, u8 *, 5) = 3U;
        } else {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
        }
        M2C_FIELD(arg0, s8 *, 0) = 1;
        f_SetPickupWhiteTintEnabled(arg0, 1);
        M2C_FIELD(arg0, s16 *, 0xB8) = 0x1800;
        M2C_FIELD(arg0, s16 *, 0xBA) = 0x1800;
        M2C_FIELD(arg0, s16 *, 0xBC) = 0x1800;
        break;
    case 1:
        if (D_800BFA06 & 2) {
            M2C_FIELD(arg0, u8 *, 5) = 2U;
            M2C_FIELD(arg0, s8 *, 6) = 0;
        }
        break;
    case 2:
        if (func_801130CC(arg0) != 0) {
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        break;
    }
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) M2C_FIELD(temp_s1, u16 *, 0x2C);
    M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x30) - 0x48);
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) M2C_FIELD(temp_s1, u16 *, 0x34);
    if (f_TestAndQueueActorForRender(arg0) != 0) {
        f_UpdateActorScaledModelTransforms(arg0);
        f_UpdatePickupBlinkRenderFlag(arg0, 1);
    }
}

void func_801133F4(u8 *a) {
    u8 *q = M2C_FIELD(M2C_FIELD(a, u8 **, 0x10), u8 **, 0xC0);

    switch (a[5]) {
    case 0:
        a[5]++;
        a[0] = 1;
        f_SetPickupWhiteTintEnabled(a, 0);
    case 1:
        M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(q, s16 *, 0x2C);
        M2C_FIELD(a, s16 *, 0x32) = M2C_FIELD(q, s16 *, 0x30) - 0x48;
        M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(q, s16 *, 0x34);
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdatePickupBlinkRenderFlag(a, 0);
        }
        break;
    }
}

void func_80113490(u8 *a) {
    switch (a[5]) {
    case 0:
        a[5]++;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x4A) = 0;
    case 1:
        M2C_FIELD(a, s16 *, 0x4A) += 0x300;
        if (M2C_FIELD(a, s16 *, 0x4A) > 0x3000) {
            M2C_FIELD(a, s16 *, 0x4A) = 0x3000;
        }
        M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x4A) << 8;
        if (a[0x29] == 0) {
            f_ResolveActorAreaPlanePosition(a);
            f_ProbeActorTerrainAlongFacing(a, 0, (s16)(M2C_FIELD(a, u16 *, 0x86) - M2C_FIELD(a, u16 *, 0x84)));
        }
        break;
    }
    f_TestAndQueueActorForRender(a);
    a[0x29] = 0;
}

extern u8 g_InteriorTransition;
void func_80113554(u8 *a, u8 *b) {
    u8 *t;

    switch (a[5]) {
    case 0:
        a[5]++;
        F16(b, 0xE) = F16(b, 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a);
        a[0x5E] = 1;
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            F16(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++F16(a, 0x40) >= 0x19 && f_CloseMirroredInteriorDoorPart(a) != 0) {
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
            F16(a, 0x40) = 0x18;
            a[5]++;
        }
        break;
    case 7:
        if (--F16(a, 0x40) == 0) {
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

#define LH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define LP(p) (*(u8 **)((u8 *)(p) + 0xC0))
extern u8 D_80135B24[][2];
extern s16 *D_80135B0C[];
extern s16 g_FreeModelPartCount;
/* Builds and updates the multipart scenery assemblies selected by A01 interior placement records. Reward mode
 * 4 commits event 0x56, The Laughing Door; the other modes select related interior model assemblies.\n\nEvent
 * ownership atlas: completes 0x56 The Laughing Door. */
void f_UpdatePipeAreaInteriorSceneryAssemblyActor(u8 *a) {
    s32 i;
    s16 *r;
    u8 *pa;
    u8 *q;

    switch (a[4]) {
    case 0:
        a[8] = D_80135B24[a[3]][0];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        LH(a, 0x54) = 0;
        LH(a, 0x56) = 0;
        LH(a, 0x58) = 0;
        r = D_80135B0C[a[3]];
        i = 0;
        if (a[8] != 0) {
            pa = a;
        loop:
            i++;
            q = f_AllocateActorModelPart();
            LP(pa) = q;
            LH(q, 6) = *r++;
            LH(LP(pa), 0) = *r++;
            LH(LP(pa), 2) = *r++;
            LH(LP(pa), 4) = *r++;
            LH(LP(pa), 8) = *r++;
            LH(LP(pa), 0xA) = *r++;
            LH(LP(pa), 0xC) = *r++;
            f_SetActorPartModel(LP(pa), 0xC, *r++);
            pa += 4;
            if (i < a[8]) {
                goto loop;
            }
        }
        a[0xD] |= 4;
        LP(a)[0x3F] = 0x10;
        switch (a[3]) {
        case 0:
            a[0x46] = 1;
            a[0xBF] = 1;
            a[0x5E] = 0;
            break;
        case 1:
            LH(LP(a), 2) = 0x28A;
            break;
        case 4:
            a[0x46] = 1;
            a[0xBF] = 1;
            f_UpdateEvent(0x56);
            break;
        case 5:
            a[0xBF] = 1;
            a[0x46] = 0;
            LH(a, 0x56) = 0xC00;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
        case 4:
            func_80113554(a, *(u8 **)(a + 0xC4));
            LH(*(u8 **)(a + 0xC8), 0xA) = LH(*(u8 **)(a + 0xC4), 0xA);
            break;
        case 5:
            func_80113554(a, *(u8 **)(a + 0xC4));
            break;
        case 1:
        case 2:
        case 3:
            break;
        }
        a[1] = 1;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801139D4(u8 *a)
{
    u8 *o;
    s32 v;
    s32 x;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        v = g_FileTableEntry10;
        a[0xD] = 1;
        a[0xB] = 0x10;
        W(a, 0x3C) = v;
        H(a, 0x5C) = 0;
        a[0x47] = 0;
        H(a, 0x5A) = 0;
        a[8] = 0xF0;
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 0);
        break;
    case 1:
        o = P(a, 0x10);
        a[1] = o[1];
        if (a[1] != 0) {
            x = (rcos(H(o, 0x56)) * 150) >> 12;
            v = rsin(H(o, 0x56));
            H(a, 0x2E) = U(o, 0x2E) + x;
            H(a, 0x32) = U(o, 0x32) - 0x50;
            H(a, 0x36) = U(o, 0x36) + (-(v * 150) >> 12);
            f_AdvanceActorTimedFrameSequence(a);
            if (o[4] >= 2) {
                a[4] = 3;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80113B40(u8 *a)
{
    u8 *o = P(a, 0x10);
    s32 y;
    s32 v;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        v = g_FileTableEntry10;
        a[0xD] = 1;
        a[0xB] = 0x10;
        H(a, 0x5C) = 0;
        a[0x47] = 0;
        H(a, 0x5A) = 0;
        a[8] = 0xF0;
        H(a, 0x44) = 0;
        W(a, 0x3C) = v;
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 1);
        if (o[2] == 0x19) {
            if (o[3] != 0) {
                H(a, 0x40) = -0xAA;
                H(a, 0x42) = 4;
            } else {
                H(a, 0x40) = -0x82;
                H(a, 0x42) = 2;
            }
        } else {
            if (o[3] == 1) {
                H(a, 0x40) = -0xA0;
                H(a, 0x42) = 4;
            } else {
                H(a, 0x40) = -0x80;
                H(a, 0x42) = 2;
            }
        }
        break;
    case 1:
        y = U(o, 0x32) + U(a, 0x40);
        H(a, 0x32) = U(a, 0x44) + y;
        H(a, 0x44) -= U(a, 0x42);
        H(a, 0x2E) = U(o, 0x2E);
        H(a, 0x36) = U(o, 0x36);
        f_TestAndQueueActorForRender(a);
        if (f_AdvanceActorTimedFrameSequence(a) != 0) {
            a[4] = 3;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801139D4();
void f_UpdatePipeAreaBridgeActor();
u8 *func_80113CB4(u8 *a) {
    u8 *p = f_AllocateActor((s32)a, 0, 3, 0xF);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = func_801139D4;
        p[3] = 0;
    }
    M2C_FIELD(a, u8 **, 0x14) = p;
    return p;
}

u8 *func_80113D04(s32 a) {
    u8 *p = f_AllocateActor(a, 0, 3, 15);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = func_80113B40;
        p[0x3] = 0;
    }
    return p;
}

extern PartInit D_80135B30[];
s32 func_80113D44(PartsOwner *a) {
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
void func_80113EB8(u8 *a) {

    s32 i;
    s32 k;
    s16 *r;
    u8 *q;

    a[8] = 2;
    if (g_FreeModelPartCount < 2) {
        a[4] = 3;
        return;
    }
    k = 0x23;
    { s32 n = 2; a[9] = n; }
    a[0xD] = 4;
    a[0xB] = 0;
    LH(a, 0x54) = 0;
    LH(a, 0x56) = 0;
    LH(a, 0x58) = 0;
    if (a[3] == 1) {
        k = 0x1C;
    }
    r = D_80135B60[a[3] - 1];
    for (i = 0; i < a[8]; i++) {
        q = f_AllocateActorModelPart();
        LP(a + i * 4) = q;
        LH(q, 6) = *r++;
        LH(LP(a + i * 4), 0) = *r++;
        LH(LP(a + i * 4), 2) = *r++;
        LH(LP(a + i * 4), 4) = *r++;
        LH(LP(a + i * 4), 8) = 0;
        LH(LP(a + i * 4), 0xA) = 0;
        LH(LP(a + i * 4), 0xC) = 0;
        f_SetActorPartModel(LP(a + i * 4), 0xC, k + i);
    }
    (*(u8 **)(a + 0xC4))[0x3F] = 0xF0;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_800E806E;
/* Runs one Coal Mining Town entrance opening effect: waits for the scripted handoff, emits duplicate
 * debris/sound bursts, then moves and retires the opened entrance piece. */
s32 f_UpdateCoalMiningTownEntranceOpeningEffect(u8 *a) {
    u8 *p;

    switch (a[6]) {
    case 0:
        if (D_800E806E == 3) {
            a[6] = 1;
            H(a, 0x40) = 0xF;
        }
        H(*(u8 **)(a + 0xC0), 2) = -((g_FrameCounter & 2) * 6);
        H(*(u8 **)(a + 0xC0), 0) = ((rand() & 3) - 2) * 6;
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            p = a + 0x2C;
            a[6]++;
            f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC4) + 0x40), p, 0x400, 4);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC4) + 0x40), p, 0x400, 4);
            f_PlaySoundEffect(0xC, 0, 0);
            *(s32 *)(*(u8 **)(a + 0xC4) + 0x40) = 0;
        }
        H(*(u8 **)(a + 0xC0), 2) = -((g_FrameCounter & 2) * 6);
        H(*(u8 **)(a + 0xC0), 0) = ((rand() & 3) - 2) * 6;
        break;
    case 2:
        a[6]++;
        H(a, 0x4A) = -0x2000;
        H(a, 0x50) = 0x200;
        break;
    case 3:
        if (a[1] == 0) {
            return 1;
        }
        H(a, 0x54) += 0x100;
        H(a, 0x56) += 0x40;
        H(a, 0x36) -= 0x10;
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        H(a, 0x4A) += H(a, 0x50);
        break;
    default:
        return 0;
    }
    return 0;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_800BF9FD;
/* Watches the two Pull and Open entrance-unblocked bits, frames each entrance with the camera, runs its
 * opening effect, and records completion in bits 2 or 3. */
void f_UpdateCoalMiningTownEntranceOpeningSequence(u8 *a) {
    s32 s;
    s32 v;
    s32 one;
    u8 *e;

    f_TestAndQueueActorForRender(a);
    one = 1;
    s = a[5];
    switch (s) {
    case 0:
        if (a[3] == one) {
            v = D_800BF9FD & 1;
        } else {
            v = D_800BF9FD & 2;
        }
        if (v != 0) {
            a[5] = one;
        }
        break;
    case 1:
        a[5] = 2;
        f_SetCameraMode(one);
        e = g_CameraState_u8Array;
        H(e, 0x6C) = 0x578;
        H(e, 0x6E) = 0x100;
        H(e, 0x70) = 0x400;
        H(e, 0x3A) = H(a, 0x2E);
        H(e, 0x3E) = H(a, 0x32);
        H(e, 0x42) = H(a, 0x36);
    case 2:
        if (f_UpdateCoalMiningTownEntranceOpeningEffect(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        a[4] = s;
        if (a[3] == one) {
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
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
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

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define GW(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define GPART(a, i) (*(u8 **)((u8 *)(a) + (i) * 4 + 0xC0))
extern u8 g_EventTurboTrolley;
extern s16 g_Tomba_zInt;
/* func_80115CA0, inlined */
static inline s32 lift_ready(u8 *a, s32 b) {
    u8 *t = g_Tomba;

    if (*(s16 *)(t + 0x36) >= 0x4149) {
        *(s16 *)(t + 0x36) = 0x4149;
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
    u8 *t;

    switch (s) {
    case 0:
        if (lift_ready(a, 2) != 0) {
            a[5]++;
        }
        break;
    case 1:
        g_ScriptedButtonsHeld = 0x80;
        t = g_Tomba;
        if (MEMBER_AT(s16, a, 0x36) <= GH(t, 0x36)) {
            GH(t, 0x36) = GH(a, 0x36);
            g_ScriptedButtonsHeld = 0;
            a[5]++;
            GH(c, 0x6E) = 0x60;
            GH(c, 0x70) = 0x400;
            c[0x64] = s;
            GH(c, 0x6C) = 0x6D6;
            f_SetCameraFocusPosition(a + 0x2C);
            GH(a, 0x42) = s;
        }
        break;
    case 2:
        k = (u16)GH(a, 0x60) - 0xC8;
        h = ((u16)GH(a, 0x36) - k) * 8;
        GH(a, 0x44) = h;
        if (GH(a, 0x36) < 0x5208) {
            GW(a, 0x34) += h << 8;
        }
        for (i = 1; i < a[8]; i++) {
            GH(GPART(a, i), 0xC) -= GH(a, 0x44) >> 3;
        }
        if (--GH(a, 0x42) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
            if (h > 0x2000) {
                h = 0x2000;
            }
            GH(a, 0x42) = (0x3000 - h) >> 8;
        }
        g_Tomba_zInt = GH(a, 0x36);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    }
}

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define GW(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define GPART(a, i) (*(u8 **)((u8 *)(a) + (i) * 4 + 0xC0))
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
        GH(a, 0x36) = 0x4E20;
        GH(a, 0x44) = 0x2000;
        a[5]++;
        g_CameraState_mode = 7;
        {
            u8 *s0 = g_Camera_u8Array;
            GH(s0, 2) = 0x2E61;
            GH(s0, 6) = -0x11D1;
            GH(s0, 0xA) = 0x3EBF;
        }
        GH(a, 0x42) = (0x3000 - GH(a, 0x44)) >> 8;
        break;
    case 1:
        if (--GH(a, 0x42) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
            GH(a, 0x42) = (0x3000 - GH(a, 0x44)) >> 8;
        }
        k = (u16)GH(a, 0x60) - 0xC8;
        h = ((u16)GH(a, 0x36) - k) * 8;
        if (h < 0x2000) {
            GH(a, 0x44) = h;
        }
        GW(a, 0x34) -= GH(a, 0x44) << 8;
        for (i = 1; i < a[8]; i++) {
            GH(GPART(a, i), 0xC) += GH(a, 0x44) >> 3;
        }
        if (GH(a, 0x36) < GH(a, 0x60) + 0x12C) {
            sc = g_Camera_u8Array;
            if ((GH(sc, 2) -= 8) < 0x2D71) {
                GH(sc, 2) = 0x2D71;
            }
            if ((GH(sc, 6) -= 8) < -0x12A9) {
                GH(sc, 6) = -0x12A9;
            }
            if ((GH(sc, 0xA) += 0x10) > 0x409F) {
                GH(sc, 0xA) = 0x409F;
            }
        }
        if (GH(a, 0x36) < GH(a, 0x60)) {
            GH(a, 0x36) = GH(a, 0x60);
            GH(a, 0x40) = 6;
            a[5]++;
        }
        break;
    case 2:
        {
            s32 r2 = rand() & 0xF;
            s32 k2 = (u16)GH(a, 0x60) - 8;
            GH(a, 0x36) = k2 + r2;
        }
        f_StartControllerVibration(0, 0, 0x81, 2);
        if (--GH(a, 0x40) == 0) {
            GH(a, 0x40) = 0x28;
            a[5]++;
        }
        break;
    case 3:
        if (--GH(a, 0x40) == 0) {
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

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define GW(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define GPART(a, i) (*(u8 **)((u8 *)(a) + (i) * 4 + 0xC0))
void func_80114A28(u8 *a) {
    s16 h;
    s32 i, k;
    u8 *sc;
    u8 *t;

    switch (a[5]) {
    case 0:
        if (a[0x46] != 0) {
            break;
        }
        f_SetCameraMode(7);
        {
            u8 *s0 = g_Camera_u8Array;
            GH(s0, 2) = 0x2E61;
            GH(s0, 6) = -0x11D1;
            GH(s0, 0xA) = 0x3EBF;
        }
        GH(a, 0x36) = 0x4E20;
        GH(a, 0x42) = 1;
        a[5]++;
    case 1:
        k = (u16)GH(a, 0x60) - 0xC8;
        h = ((u16)GH(a, 0x36) - k) * 8;
        GH(a, 0x44) = h;
        GW(a, 0x34) -= h << 8;
        if (--GH(a, 0x42) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
            if (h > 0x2000) {
                h = 0x2000;
            }
            GH(a, 0x42) = (0x3000 - h) >> 8;
        }
        for (i = 1; i < a[8]; i++) {
            GH(GPART(a, i), 0xC) += GH(a, 0x44) >> 3;
        }
        if (GH(a, 0x36) < GH(a, 0x60) + 0x12C) {
            sc = g_Camera_u8Array;
            if ((GH(sc, 2) -= 8) < 0x2D71) {
                GH(sc, 2) = 0x2D71;
            }
            if ((GH(sc, 6) -= 8) < -0x12A9) {
                GH(sc, 6) = -0x12A9;
            }
            if ((GH(sc, 0xA) += 0x10) > 0x409F) {
                GH(sc, 0xA) = 0x409F;
            }
        }
        if (GH(a, 0x36) < GH(a, 0x60)) {
            GH(a, 0x36) = GH(a, 0x60);
            GH(a, 0x40) = 6;
            a[5]++;
        }
        g_Tomba_zInt = GH(a, 0x36);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        {
            s32 r2 = rand() & 0xF;
            s32 k2 = (u16)GH(a, 0x60) - 8;
            GH(a, 0x36) = k2 + r2;
        }
        if (--GH(a, 0x40) == 0) {
            GH(a, 0x40) = 0x1E;
            a[5]++;
        }
        g_Tomba_zInt = GH(a, 0x36);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 3:
        if (--GH(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            g_ScriptedButtonsHeld = 0x20;
            a[5]++;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 4:
        t = g_Tomba;
        if (GH(t, 0x36) < 0x4011) {
            GH(t, 0x36) = 0x4010;
            g_ScriptedButtonsHeld = 0;
            f_ResetTombaControlState(t);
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
void f_UpdatePipeAreaTrolleyCutscene(u8 *a) {
    u8 *t;

    switch (D_800BF9FB_u8) {
    case 1:
        f_UpdateQuickTrolleyDescentSequence(a);
    case 0:
        t = g_Tomba;
        if (F16(t, 0x36) >= 0x4149) {
            F16(t, 0x36) = 0x4149;
        }
        break;
    case 2:
        f_UpdateTurboTrolleyLiftSequence(a);
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = 1;
        break;
    case 3:
    case 4:
        func_80114A28(a);
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = 1;
        break;
    case 5:
        f_SetActorPartModel(FP(a, 0xC0), 0xC, 0x31);
        f_SetActorPartModel(FP(a, 0xC4), 0xC, 0x32);
        f_SetActorPartModel(FP(a, 0xC8), 0xC, 0x32);
        f_SetActorPartModel(FP(a, 0xCC), 0xC, 0x33);
        f_SetActorPartModel(FP(a, 0xD0), 0xC, 0x33);
        D_800BF9FB_u8 = 0;
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SV;
#define SPAD ((u8 *)0x1F800000)
extern u8 g_ScratchMatrix0_u8Array[];
extern u16 g_ScratchVectorA_u16Array[];
void func_80114E50(u8 *a)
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
    if (U(a, 4) != 0x101) {
        return;
    }
    g_ScratchVectorA_u16Array[0] = U(P(a, 0xC0), 0x2C);
    g_ScratchVectorA_u16Array[1] = U(P(a, 0xC0), 0x30) - 0x20;
    g_ScratchVectorA_u16Array[2] = U(P(a, 0xC0), 0x34);
    ApplyMatrix(g_Camera_u8Array + 0x28, g_ScratchVectorA_u16Array, g_ScratchMatrix0_u8Array + 0x14);
    s = g_ScratchMatrix0_u8Array;
    c = g_Camera_u8Array;
    W(s, 0x14) += W(c, 0x3C);
    W(s, 0x18) += W(c, 0x40);
    W(s, 0x1C) += W(c, 0x44);
    SetRotMatrix(g_Camera_u8Array + 0x28);
    SetTransMatrix(g_ScratchMatrix0_u8Array);
    sp[7] = 0x2D;
    H(sp, 0x16) = 0xF;
    H(sp, 0xE) = 0x3E3F;
    H(sp, 0xC) = -0x3000;
    H(sp, 0x14) = -0x2FE8;
    H(sp, 0x1C) = -0x2800;
    H(sp, 0x24) = -0x27E8;
    if (a[6] == 0 && (x = g_TombaX_u16, (s16)g_TombaX_u16 >= 0x46E7)) {
        v = U(a, 0x2E) - x;
    } else {
        v = U(a, 0x2E) - 0x46E6;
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
void func_80115088(u8 *a)
{
    s32 pad[4];
    Tomba5088 *t;
    u8 *g;
    u8 *p;

    switch (a[5]) {
    case 0:
        a[1] = 1;
        if (D_800BF9FA == 0x16) {
            t = &g_Tomba_Tomba5088;
            H(a, 0x2E) = (t->pD0->pos.x + t->pDC->pos.x) / 2;
            H(a, 0x32) = (t->pD0->pos.y + t->pDC->pos.y) / 2;
            H(a, 0x36) = (t->pD0->pos.z + t->pDC->pos.z) / 2;
        } else {
            W(a, 0x2C) = 0x4BF60000;
            W(a, 0x30) = 0xE53E0000;
            W(a, 0x34) = 0x23400000;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[6]) {
        case 0:
            if (D_800BF9FA != 0x17) {
                a[6] = 1;
            }
            break;
        case 1:
            g = (u8 *)&g_GameState;
            if (g[0x18A] == 0x1A) {
                p = a + 0x2C;
                f_SpawnEffectTemplateInstances(W(W(a, 0xC0), 0x40), p, 0x800, 8);
                f_SpawnEffectTemplateInstances(W(W(a, 0xC0), 0x40), p, 0x400, 8);
                f_SpawnTransientEffectAtFixedPosition(0x205, p, -0xA);
                g[0x18A] = 0x1B;
                a[4] = 3;
            }
            break;
        }
        if (a[4] != 3) {
            func_80114E50(a);
        }
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

typedef struct { u16 a, b, c, d; s16 e; } Row5278;
#define PART(a, i) (*(u8 **)((u8 *)(a) + 0xC0 + (i) * 4))
extern Row5278 D_80135BD4[];
void func_80115278(u8 *a)
{
    s32 i;
    u16 x;

    a[8] = 2;
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
    } else {
        a[9] = 2;
        a[0xD] = 0;
        a[0xB] = 0;
        for (i = 0; i < a[8]; i++) {
            PART(a, i) = f_AllocateActorModelPart();
            H(PART(a, i), 6) = D_80135BD4[i].a;
            H(PART(a, i), 0) = D_80135BD4[i].b;
            H(PART(a, i), 2) = D_80135BD4[i].c;
            H(PART(a, i), 4) = D_80135BD4[i].d;
            H(PART(a, i), 8) = 0;
            H(PART(a, i), 0xA) = 0;
            H(PART(a, i), 0xC) = 0;
            H(PART(a, i), 0x38) = 0x1000;
            H(PART(a, i), 0x3C) = 0x1000;
            f_SetActorPartModel(PART(a, i), 0xC, D_80135BD4[i].e);
        }
        H(P(a, 0xC0), 0x3A) = 0x800;
        H(P(a, 0xC4), 0x3A) = 0x1000;
        x = U(P(a, 0xC4), 2);
        H(a, 0x2E) = 0x3664;
        H(a, 0x32) = -0x7D0;
        H(a, 0x36) = 0x25C0;
        a[0] = 1;
        H(a, 0x80) = 0x58;
        H(a, 0xB8) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xBC) = 0x1000;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0;
        H(a, 0x58) = 0;
        H(a, 0x82) = 0xB0;
        a[0x29] = 0;
        H(a, 0x60) = x;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_80115428(u8 *a)
{
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (a[0xBF] == 0) {
            break;
        }
        if (a[0x29] != 0) {
            a[5] = 1;
            H(a, 0x40) = 4;
            g_ScriptedInteractionMode = 2;
        } else {
            a[0xBF] = 0;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            H(a, 0x4A) = 0x400;
            H(a, 0x50) = -0x80;
            H(a, 0x52) = 0;
            a[5]++;
            g[4] = 4;
            g[5] = 0x21;
            g[6] = 0;
            H(g, 0x4A) = -0x3000;
            f_SetTombaAnimationIfChanged(g, 0x12, 4);
            H(a, 0x40) = 10;
            f_PlaySoundEffect(0x25, 0, 0);
        }
        break;
    case 2:
        if (--H(a, 0x40) == -1) {
            u8 *s;
            a[5]++;
            s = g_SceneState_u8Array;
            s[0x31] = 3;
            s[7] = 2;
            H(s, 0x32) = 0x10E;
        }
    case 3:
        W(g, 0x30) += H(g, 0x4A) << 8;
        H(g, 0x4A) += 0x100;
        if (H(a, 0x4A) != 0) {
            H(a, 0x4A) += U(a, 0x50);
            H(P(a, 0xC0), 0x3A) += H(a, 0x4A);
        } else {
            H(a, 0x52) += 0x200;
            H(a, 0x58) = rsin(H(a, 0x52)) >> 4;
        }
        break;
    }
    H(P(a, 0xC4), 2) = (H(a, 0x60) * U(P(a, 0xC0), 0x3A)) / 4096;
    H(a, 0x84) = H(a, 0x86) = (U(P(a, 0xC0), 0x3A) * 157) / 4096 + 0x44;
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
/* func_80115DE0, inlined */
static inline void inl_80115DE0(u8 *a) {
    PairOwner *g;

    if (f_InitializeSinglePartActorModel(a, 0xC, 0x18) != 0) {
        return;
    }
    g = &g_Tomba_PairOwner;
    M2C_FIELD(a, s16 *, 0x2E) = (g->p0[0x2C / 4] + g->p1[0x2C / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x32) = (g->p0[0x30 / 4] + g->p1[0x30 / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x36) = (g->p0[0x34 / 4] + g->p1[0x34 / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x32) -= 0x20;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x80) = 0x40;
    M2C_FIELD(a, s16 *, 0x82) = 0x80;
    M2C_FIELD(a, s16 *, 0x84) = 0x64;
    M2C_FIELD(a, s16 *, 0x86) = 0x64;
}
/* func_801160F8, inlined */
static inline void inl_801160F8(u8 *a) {
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139294_u8Array, rand() % 3 + 0x10);
    a[0xB] = 0x10;
    M2C_FIELD(a, s16 *, 0x2E) = 0x4C2C;
    M2C_FIELD(a, s16 *, 0x32) = -0x7EC;
    a[0xD] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
    M2C_FIELD(a, s16 *, 0x36) = 0x1D60;
}
/* func_80115F08, inlined */
static inline void inl_80115F08(u8 *a)
{
    s32 k = D_80135BB8[*(s16 *)(a + 0x60)];
    s32 x = g_TombaZone;

    if (x >= D_80135BA0[k].lo && x <= D_80135BA0[k].hi) {
        a[1] = 1;
    }
}
/* func_80116194, inlined */
static inline void inl_80116194(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x200;
        } else if (a[0x5E] == 1) {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x200;
        } else if (a[0x5E] == 2) {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x200;
        } else {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x100;
        }
        M2C_FIELD(a, s16 *, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[4] = 3;
        }
        M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x4A) << 8;
        M2C_FIELD(a, s16 *, 0x4A) += M2C_FIELD(a, s16 *, 0x50);
        break;
    }
    a[1] = 1;
    f_AdvanceActorTimedFrameSequence(a);
}
/* func_80115FEC, inlined */
static inline void inl_80115FEC(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);
    s16 *v;
    GameState *g;

    g_ScratchVectorA_s16Array[0] = 0;
    v = g_ScratchVectorA_s16Array;
    v[1] = 0x62;
    v[2] = -0x20;
    f_PositionActorFromModelParts(a, 2, M2C_FIELD(p, void **, 0xDC), M2C_FIELD(p, void **, 0xD0), v);
    g = &g_GameState;
    if (g->pad1[0x1CD] == 1) {
        a[4] = 3;
        f_AddItemWithoutMessage(0x1C, 1);
        f_AddEvilPigRobePower(g->pad1[0xE]);
        f_QueueResourceMessage(0x70, 0x41);
        func_8004B2E8(a);
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}
/* Lifecycle dispatcher for multiple A01 scene props and attached effects, including trolley presentation,
 * Kainen-door reward presentation, and tower-area scenery. */
void f_UpdatePipeAreaScenePropActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            func_80113D44(a);
            break;
        case 1:
        case 2:
            func_80113EB8(a);
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x1F) == 0) {
                M2C_FIELD(a, s16 *, 0x54) = 0;
                M2C_FIELD(a, s16 *, 0x56) = 0;
                M2C_FIELD(a, s16 *, 0x58) = 0;
            }
            break;
        case 4:
            f_InitializePipeAreaTrolleyActor(a);
            break;
        case 5:
            inl_80115DE0(a);
            break;
        case 6:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x44) == 0) {
                M2C_FIELD(a, s16 *, 0x60) = a[2];
                a[2] = 0x10;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 7:
            func_80115278(a);
            break;
        case 8:
            f_InitializeSinglePartActorModel(a, 0xC, 0x4A);
            M2C_FIELD(a, s16 *, 0x54) = 0;
            M2C_FIELD(a, s16 *, 0x56) = 0;
            M2C_FIELD(a, s16 *, 0x58) = 0;
            break;
        case 9:
            inl_801160F8(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorScaledModelTransforms(a);
                f_UpdatePickupBlinkRenderFlag(a, 1);
            }
            break;
        case 1:
        case 2:
            f_UpdateCoalMiningTownEntranceOpeningSequence(a);
            break;
        case 3:
            f_UpdateActorUnscaledModelTransforms(a);
            a[1] = 1;
            break;
        case 4:
            f_UpdatePipeAreaTrolleyCutscene(a);
            break;
        case 5:
            func_80115088(a);
            break;
        case 6:
            inl_80115F08(a);
            if (a[1] != 0) {
                func_8012E4B4(a);
            }
            break;
        case 7:
            func_80115428(a);
            break;
        case 8:
            inl_80115FEC(a);
            break;
        case 9:
            inl_80116194(a);
            break;
        }
        break;
    case 2:
        break;
    default:
        f_DestroyActor(a);
        break;
    }
}

void func_80115BF4(s32 arg0) {
    if (f_TestAndQueueActorForRender() != 0) {
        f_UpdateActorScaledModelTransforms(arg0);
        f_UpdatePickupBlinkRenderFlag(arg0, 1);
    }
}

void func_80115C34(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x1F) == 0) {
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
    }
}

void func_80115C74(void *arg0) {
    f_UpdateActorUnscaledModelTransforms();
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

s32 func_80115CA0(u8 *a, s32 b) {
    u8 *t = g_Tomba;

    if (*(s16 *)(t + 0x36) >= 0x4149) {
        *(s16 *)(t + 0x36) = 0x4149;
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
void func_80115D0C(void *arg0) {
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x31);
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC4), 0xC, 0x32);
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC8), 0xC, 0x32);
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xCC), 0xC, 0x33);
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xD0), 0xC, 0x33);
    D_800BF9FB = 0;
}

void f_UpdateGranLateSequenceDestructionActor();
void f_UpdatePipeAreaQuestSceneryActor();
void f_UpdatePipeAreaGranActor();
void func_8013362C();
void func_8011A27C();
u8 *func_80115D84(s32 a) {
    u8 *p = f_AllocateActorRecordByType(1, 3, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 16;
    p[0x3] = 5;
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaScenePropActor;
    M2C_FIELD(p, s32 *, 0x10) = a;
    return p;
}

void func_80115DE0(u8 *a) {
    PairOwner *g;

    if (f_InitializeSinglePartActorModel(a, 0xC, 0x18) != 0) {
        return;
    }
    g = &g_Tomba_PairOwner;
    M2C_FIELD(a, s16 *, 0x2E) = (g->p0[0x2C / 4] + g->p1[0x2C / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x32) = (g->p0[0x30 / 4] + g->p1[0x30 / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x36) = (g->p0[0x34 / 4] + g->p1[0x34 / 4]) / 2;
    M2C_FIELD(a, s16 *, 0x32) -= 0x20;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x80) = 0x40;
    M2C_FIELD(a, s16 *, 0x82) = 0x80;
    M2C_FIELD(a, s16 *, 0x84) = 0x64;
    M2C_FIELD(a, s16 *, 0x86) = 0x64;
}

void func_80115EC0(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x44) == 0) {
        M2C_FIELD(a, s16 *, 0x60) = a[2];
        a[2] = 0x10;
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_80115F08(u8 *a)
{
    s32 k = D_80135BB8[*(s16 *)(a + 0x60)];
    s32 x = g_TombaZone;

    if (x >= D_80135BA0[k].lo && x <= D_80135BA0[k].hi) {
        a[1] = 1;
    }
}

u8 *func_80115F70(s32 a0) {
    u8 *p = f_AllocateActor(a0, 2, 4, 0x12);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaScenePropActor;
        p[3] = 7;
    }
    return p;
}

void func_80115FB4(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0x4A);
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
}

void func_80115FEC(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);
    s16 *v;
    GameState *g;

    g_ScratchVectorA_s16Array[0] = 0;
    v = g_ScratchVectorA_s16Array;
    v[1] = 0x62;
    v[2] = -0x20;
    f_PositionActorFromModelParts(a, 2, M2C_FIELD(p, void **, 0xDC), M2C_FIELD(p, void **, 0xD0), v);
    g = &g_GameState;
    if (g->pad1[0x1CD] == 1) {
        a[4] = 3;
        f_AddItemWithoutMessage(0x1C, 1);
        f_AddEvilPigRobePower(g->pad1[0xE]);
        f_QueueResourceMessage(0x70, 0x41);
        func_8004B2E8(a);
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

u8 *func_801160A4(s32 a, s32 b) {
    u8 *p = f_AllocateActor(a, 0, 3, 16);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaScenePropActor;
        p[0x3] = 9;
        p[0x5E] = b;
    }
    return p;
}

void func_801160F8(u8 *a) {
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139294_u8Array, rand() % 3 + 0x10);
    a[0xB] = 0x10;
    M2C_FIELD(a, s16 *, 0x2E) = 0x4C2C;
    M2C_FIELD(a, s16 *, 0x32) = -0x7EC;
    a[0xD] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
    M2C_FIELD(a, s16 *, 0x36) = 0x1D60;
}

extern s16 D_80135BA0_s16Array[];
void func_80116194(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x200;
        } else if (a[0x5E] == 1) {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x200;
        } else if (a[0x5E] == 2) {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x200;
        } else {
            M2C_FIELD(a, s16 *, 0x4A) = -0x2000;
            M2C_FIELD(a, s16 *, 0x50) = 0x100;
        }
        M2C_FIELD(a, s16 *, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[4] = 3;
        }
        M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x4A) << 8;
        M2C_FIELD(a, s16 *, 0x4A) += M2C_FIELD(a, s16 *, 0x50);
        break;
    }
    a[1] = 1;
    f_AdvanceActorTimedFrameSequence(a);
}

extern u8 g_Tomba_zone;
s32 func_80116294(u8 *a)
{
    u32 v;

    switch (a[3]) {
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

#define FH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define SF(p, o) (((struct { u8 pad[o]; s16 v; } *)(p))->v)
extern s8 *g_FileTable[];
extern u8 D_8013597C[];
extern u8 D_80139B24[];
extern u16 g_GroundYaw;
extern s16 g_TombaX;
extern s16 g_TombaZ;
void func_80133D74();
/* func_80119BCC, inlined */
static inline s32 inl_80119BCC(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = M2C_FIELD(q, u16 *, 4);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (r) {
        M2C_FIELD(q, u16 *, 6) |= 1;
    } else {
        M2C_FIELD(q, u16 *, 6) &= 0xFFFE;
    }
    return r;
}
void func_8011638C(u8 *a) {
    s8 **t = g_FileTable;
    u8 *q = a + 0x60;
    u8 *e;
    u16 h;

    if (f_InitializeMultiPartActorModel(a, 0x12, t[0x6C / 4], D_8013597C) != 0) {
        return;
    }
    *(s8 **)(a + 0x3C) = t[0x70 / 4];
    f_StartActorSkeletalAnimation(a, D_80139B24, 0);
    FH(a, 0x4E) = 0;
    FH(a, 0x50) = 0;
    switch (a[3]) {
    case 0:
        FH(a, 0x2E) = 0x3A60;
        FH(a, 0x32) = -0x1B58;
        FH(a, 0x36) = 0x2303;
        break;
    case 1:
        FH(a, 0x2E) = 0x304B;
        FH(a, 0x32) = -0x166C;
        FH(a, 0x36) = 0x2460;
        break;
    case 2:
        FH(a, 0x2E) = 0x3040;
        FH(a, 0x32) = -0x1A38;
        FH(a, 0x36) = 0x2DA3;
        break;
    case 3:
        FH(a, 0x2E) = 0x45BF;
        FH(a, 0x36) = 0x2340;
        FH(a, 0x32) = -0x18FA;
        FH(a, 0x4E) = FH(a, 0x2E);
        FH(a, 0x52) = FH(a, 0x36);
        break;
    case 4:
        FH(a, 0x2E) = 0x3040;
        FH(a, 0x36) = 0x1788;
        FH(a, 0x32) = -0x129E;
        FH(a, 0x4E) = FH(a, 0x2E);
        FH(a, 0x52) = FH(a, 0x36);
        break;
    }
    FH(q, 0x14) = FH(a, 0x2E);
    FH(q, 0x16) = FH(a, 0x36);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyTerrainProfileOrientationToActor(a);
    h = g_GroundYaw;
    q[8] = 0;
    SF(q, 6) = 0;
    SF(q, 0x12) = 0;
    SF(q, 4) = h;
    if (inl_80119BCC(a)) {
        FH(a, 0x56) = FH(q, 4) + 0x800;
    } else {
        FH(a, 0x56) = FH(q, 4);
    }
    FH(a, 0x54) = 0;
    FH(a, 0x58) = 0;
    __asm__ volatile("");
    a[0x1B] &= 0xBF;
    do { /* a barrier in its own loop block: the plain one leaves the a[3] load late */
        __asm__ volatile("");
    } while (0);
    q[0xA] = a[3];
    a[0] = 1;
    FH(a, 0xBC) = 0x1000;
    FH(a, 0xBA) = 0x1000;
    FH(a, 0xB8) = 0x1000;
    FH(a, 0x80) = 0x38;
    FH(a, 0x82) = 0x70;
    FH(a, 0x84) = 0x8C;
    FH(a, 0x86) = 0xF0;
    FH(a, 0x60) = 0;
    FH(a, 0x62) = 0;
    e = f_AllocateActor(a, 3, 2, 0x22);
    *(u8 **)(a + 0x10) = e;
    if (e != NULL) {
        *(void **)(e + 0x1C) = func_80133D74;
        e[3] = 0;
        *(u8 **)(e + 0x10) = a;
    }
}

s32 func_80116620(u8 *a)
{
    u8 *e = a + 0x60;
    s32 c;
    s32 s;
    s32 t;

    c = (H(a, 0x4E) * rcos(H(a, 0x58))) >> 12;
    s = H(a, 0x4E) * rsin(H(a, 0x58));
    if (U(e, 6) & 1) {
        t = rcos(H(e, 4));
        W(a, 0x2C) -= t * c;
        t = rsin(H(e, 4));
        W(a, 0x30) += s;
        W(a, 0x34) += t * c;
    } else {
        t = rcos(H(e, 4));
        W(a, 0x2C) += t * c;
        t = rsin(H(e, 4));
        W(a, 0x30) += s;
        W(a, 0x34) -= t * c;
    }
    return 0;
}

#define FH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define FU(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 *g_FileTableEntry27;
extern s16 g_Tomba_appearanceFlags;
extern u8 D_80135BF8[];
extern u8 D_80135C08[];
extern u8 D_80135C18[];
extern u8 D_80135C28[];
/* func_801199DC, inlined */
static inline void inl_801199DC(u8 *a, s32 k, s32 f) {
    u8 *b;
    s32 *t;
    s32 s;

    if (a[0x46] != k) {
        a[0x46] = k;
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
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), u8 **, 0x40) = b + t[s];
        if (!(f & 0xFF)) {
            f_StartActorSkeletalAnimation(a, D_80139B24, k);
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_80139B24, k, (u8)f);
        }
    }
}
static inline s32 a01_target_y(u8 *a) {
    u8 *p = a + 0x2C;
    s32 v, y;

    switch (a[3]) {
    case 0:
        v = FH(p, 2);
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
        y = FH(p, 6);
        break;
    }
    return y;
}
s32 func_80116740(u8 *a, s32 k, s32 n) {
    s32 r = 0;
    u8 *q = a + 0x60;
    s32 y;

    switch (a[7]) {
    case 0:
        inl_801199DC(a, k, 4);
        FH(a, 0x42) = n;
        a[7]++;
    case 1:
        FH(a, 0x58) += rsin(-FH(a, 0x58)) >> 5;
        FH(a, 0x4E) += -FH(a, 0x4E) >> 2;
        y = a01_target_y(a);
        y += rcos(FH(q, 0x10)) >> 5;
        FH(q, 0x10) += rand() >> 9;
        FH(a, 0x32) += (y - FH(a, 0x32)) >> 4;
        if (FH(a, 0x42)-- <= 0) {
            r = 1;
        }
        break;
    }
    return r;
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define WW(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 g_Tomba_facing;
s16 func_80118F90();
s32 func_80123F28(u8 *a);
static inline void SetAnim(u8 *a, s32 k)
{
    if (a[0x46] != k) {
        a[0x46] = k;
        WW(WW(a, 0xC4), 0x40) = (s32)(g_FileTableEntry27 + WW(g_FileTableEntry27, 0x4C));
        f_StartActorSkeletalAnimation(a, D_80139B24, k);
    }
}
void func_80116994(u8 *a)
{
    u16 *m = (u16 *)(a + 0x60);
    s32 r;
    s32 t;
    s16 x;

    switch (a[5]) {
    case 4:
        if ((WW(a, 4) & 0xFFFF00) == 0x400) {
            H(a, 0x42) = 0x3C;
            f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
        }
    case 5:
        if ((WW(a, 4) & 0xFFFF00) == 0x500) {
            f_SetActorRenderTint(a, 0xFF, 0x30, 0x30);
        }
    case 0:
    case 6:
        switch (a[6]) {
        case 0:
            f_ResolveActorAreaPlanePosition(a);
            f_ApplyTerrainProfileOrientationToActor(a);
            if (!(m[3] & 1)) {
                x = g_GroundYaw;
            } else {
                x = (g_GroundYaw + 0x800) & 0xFFF;
            }
            H(a, 0x50) = x;
            m[2] = x;
            if ((u32)(((((a[0x2B] << 4) - 0x800) & 0xFFF) - m[2] + 0x400) & 0xFFF) >= 0x801) {
                m[3] &= 0xFFFE;
            } else {
                m[3] |= 1;
            }
            f_PlaySoundEffect(0x8F, 0, 0);
            a[7] = 0;
            a[6]++;
        case 1:
            f_SpawnLinkedActorSpriteRingEffect(a, WW(a, 0xC4), -0x64, 0);
            do { a[0x1B] |= 0x40; } while (0);
            a[6]++;
            a[7] = 0;
            t = (rand() - 0x8000) >> 2;
            H(a, 0x52) = t;
            if ((s16)t < 0) {
                H(a, 0x52) = t - 0x1000;
            } else {
                H(a, 0x52) = t + 0x1000;
            }
        case 2:
            if (a[5] == 4) {
                if (H(a, 0x42)-- <= 0) {
                    a[5] = 0;
                    a[0xD] &= 0xFD;
                }
            }
            f_ProbeActorTerrainAlongFacing(a, 0, 0x5A);
            H(a, 0x54) += -H(a, 0x54) >> 4;
            H(a, 0x56) = (UH(a, 0x50) + UH(a, 0x52)) & 0xFFF;
            H(a, 0x52) -= H(a, 0x52) >> 3;
            H(a, 0x58) += -H(a, 0x58) >> 4;
            if (a[5] != 4) {
                if (a[3] < 3) {
                    r = func_80116740(a, 0xD, 0x78);
                } else {
                    r = ((s32 (*)())func_80118F90)(a, 0xD, 0x78);
                }
                if ((s16)r != 0) {
                    a[0] = 1;
                    a[0xD] &= 0xFD;
                    do { a[0x1B] &= 0xBF; } while (0);
                    a[4] = 1;
                    a[5] = 0;
                    a[0x2B] = 0;
                }
            }
            f_ResolveActorAreaPlanePosition(a);
            break;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            WW(a, 0x54) = 0;
            H(a, 0x58) = 0;
            f_AddEvilPigRobePower(8);
            SetAnim(a, 0xF);
            H(a, 0x84) = 0x14;
            H(a, 0x86) = 0x64;
            do { a[0x1B] &= 0xBF; } while (0);
            f_PlaySoundEffect(0x90, 0, 0);
            H(a, 0x4E) = 0x100;
            H(a, 0x50) = 0;
            a[0] = 6;
            a[0xD] &= 0xFD;
            m[8] = 0;
            a[6] = 1;
        case 1:
            func_80116620(a);
            if (a[3] < 3) {
                if (a[0x2A] == 0xB && H(a, 0x36) < 0x19C8) {
                    H(a, 0x36) = 0x19C8;
                }
            }
            if (a[0x2A] == 0xB) {
                if (H(a, 0x36) < 0x1450) {
                    H(a, 0x36) = 0x1450;
                }
            } else if (a[0x2A] == 0x18) {
                if (H(a, 0x2E) < 0x237A) {
                    H(a, 0x2E) = 0x237A;
                }
            }
            WW(a, 0x30) += H(a, 0x50) << 8;
            WW(a, 0x30) += rsin((s16)m[8]) << 7;
            f_ResolveActorAreaPlanePosition(a);
            f_ApplyAreaPlaneDirectionToActor(a);
            m[2] = g_GroundYaw;
            f_ResolveActorFacingTerrainContact(a, H(a, 0x80), 0);
            func_800493E8(a, 0, -0x5A);
            f_ProbeActorTerrainAlongFacing(a, 0, 0x5A);
            if (g_Tomba_facing == 0) {
                m[3] &= 0xFFFE;
                H(a, 0x56) = m[2];
            } else {
                m[3] |= 1;
                H(a, 0x56) = (m[2] - 0x800) & 0xFFF;
            }
            H(a, 0x4E) -= (H(a, 0x4E) - 0x40) >> 4;
            H(a, 0x50) -= H(a, 0x50) >> 4;
            if (__builtin_abs(H(a, 0x50)) < 0x20) {
                H(a, 0x50) = 0;
            }
            m[8] += 0x40;
            g_Tomba_zone = a[0x2A];
            break;
        case 2:
            a[6] = 3;
            break;
        }
        break;
    case 11:
        if (f_SpawnIceCandyPickup(a, WW(a, 0xC0), 0) != 0) {
            a[4] = 3;
            return;
        }
        a[5] = 2;
        goto c2;
    case 10:
        if ((s16)func_80123F28(a) != 0) {
            a[4] = 3;
            return;
        }
        a[5] = 2;
    case 8:
        if ((WW(a, 4) & 0xFFFF00) == 0x800) {
            f_SetActorRenderTint(a, 0xFF, 0x30, 0x30);
        }
    case 7:
        if ((WW(a, 4) & 0xFFFF00) == 0x700) {
            f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
        }
    case 2:
    c2:
        switch (a[6]) {
        case 0:
            SetAnim(a, 0x11);
            if (f_TestWrappedAngleSide(a[0x2B] << 4, (s16)m[2], 0) != 0) {
                m[3] &= 0xFFFE;
            } else {
                m[3] |= 1;
            }
            H(a, 0x4E) = -0x200;
            H(a, 0x50) = -0x28;
            a[0x29] = 0;
            a[6] = 1;
            do { a[0x1B] &= 0xBF; } while (0);
            f_PlaySoundEffect(0x8F, 0, 0);
            break;
        case 1:
            func_80116620(a);
            UH(a, 0x32) += UH(a, 0x50);
            UH(a, 0x58) += 0xCC;
            if (a[0x29] != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x32, 0x64) != 0) {
                f_SpawnActorImpactEffectPair(a + 0x2C);
                a[4] = 3;
                return;
            }
            H(a, 0x50) += 4;
            if (H(a, 0x50) > 0x3C) {
                H(a, 0x50) = 0x3C;
            }
            break;
        default:
            a[4] = 3;
            return;
        }
        break;
    }
    if (f_TestAndQueueActorForRenderMode2(a) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
    a[0x29] = 0;
}

/* func_80119D84, inlined */
static inline s32 Side(s32 k, u8 *b)
{
    s32 v;
    s32 w;

    switch (k) {
    case 0:
        v = H(b, 2);
        if (v < 0x377B) {
            return 1;
        }
        if (v >= 0x3D7C) {
            return -1;
        }
        break;
    case 1:
        v = H(b, 0xA);
        if (v < 0x1C04) {
            return -1;
        }
        if (v >= 0x2CED) {
            return 1;
        }
        break;
    case 2:
        w = H(b, 0xA);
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
s32 func_80117188(u8 *a)
{
    u8 *e = a + 0x60;
    s16 res = Side(a[3], a + 0x2C);

    if (res != 0) {
        if (res > 0) {
            res = 0;
            if (U(e, 6) & 1) {
                res = 3;
            }
        } else {
            res = ((U(e, 6) & 1) == 0) << 1;
        }
    }
    return res;
}

#define FH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define FU(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_80117188();
static inline void a01_turn(u8 *a) {
    u8 *q = a + 0x60;
    s32 v;
    if (!(FU(q, 6) & 1)) { FH(a, 0x56) += rsin(FH(q, 4) - FH(a, 0x56)) >> 5; } else { v = FH(a, 0x56) - 0x800; FH(a, 0x56) += rsin(FH(q, 4) - v) >> 5; }
}
s32 func_80117290(u8 *a) {
    s16 r = 0;
    u8 *q = a + 0x60;
    u8 *t;
    s32 y, old, d;

    switch (a[7]) {
    case 0:
        FH(a, 0x54) = 0;
        inl_801199DC(a, 2, 6);
        a[7]++;
    case 1:
        FH(a, 0x4E) += (0x70 - FH(a, 0x4E)) / 16;
        y = a01_target_y(a);
        y += rcos(FH(q, 0x10)) >> 5;
        old = FH(a, 0x32);
        FH(q, 0x10) += rand() >> 9;
        FH(a, 0x32) += (y - FH(a, 0x32)) / 32;
        FH(a, 0x58) = (FH(a, 0x32) - old) * 16;
        a01_turn(a);
        r = ((s16 (*)(u8 *))func_80117188)(a);
        if (r != 0) {
            return r;
        }
    default:
        if (--FH(a, 0x42) <= 0) {
            d = f_ApproximateVectorLength2D(FH(a, 0x2E) - g_TombaX, FH(a, 0x36) - g_TombaZ);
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

#define FH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define FU(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define FW(p, o) (*(s32 *)((u8 *)(p) + (o)))
s32 func_801175D0(u8 *a) {
    s32 ret = 0;
    u8 *q = a + 0x60;
    u8 *p;
    s32 r, s, t, y, w, v;

    switch (a[7]) {
    case 0:
        FH(a, 0x52) = 0;
        FH(a, 0x40) = 10;
        FH(a, 0x50) = FH(a, 0x4E);
        a[7]++;
    case 1:
        FH(a, 0x58) += rsin(-FH(a, 0x58)) >> 5;
        a01_turn(a);
        if (--FH(a, 0x40) > 0) {
            break;
        }
        a[7]++;
        break;
    case 2:
        FH(a, 0x50) += (0x280 - FH(a, 0x50)) / 16;
        FH(a, 0x56) += 0x44;
        if ((FH(a, 0x52) -= 0x44) < -0x400) {
            FH(a, 0x52) = -0x400;
            FH(a, 0x40) = 0xF;
            FH(q, 4) += 0x800;
            a[7]++;
        }
        break;
    case 3:
        FH(a, 0x50) += (0xA0 - FH(a, 0x50)) / 16;
        if (--FH(a, 0x40) <= 0) {
            FH(a, 0x40) = 0xF;
            a[7]++;
            if (a[5] == 3) {
                FU(q, 6) &= ~1;
            } else {
                FU(q, 6) |= 1;
            }
        }
        break;
    case 4:
        FH(a, 0x50) += (0xA0 - FH(a, 0x50)) / 16;
        FH(a, 0x56) += 0x44;
        FH(a, 0x52) += 0x44;
        if (--FH(a, 0x40) <= 0) {
            FH(a, 0x40) = 0xF;
            FH(a, 0x52) = 0;
            a[7]++;
        }
        break;
    case 5:
        FH(a, 0x50) += (0xA0 - FH(a, 0x50)) / 16;
        if (--FH(a, 0x40) <= 0) {
            ret = 1;
        }
        break;
    }
    r = FH(a, 0x50);
    s = rsin(FH(a, 0x52)) * r;
    t = rcos(FH(a, 0x52)) * r;
    FW(a, 0x30) += s;
    FH(a, 0x58) = -FH(a, 0x58) >> 4;
    FH(a, 0x4E) = t >> 12;
    y = a01_target_y(a);
    y += rcos(FH(q, 0x10)) >> 5;
    FH(q, 0x10) += rand() >> 9;
    FH(a, 0x32) += (y - FH(a, 0x32)) / 16;
    return ret;
}

s32 func_80117A00(u8 *a, s16 y) {
    s32 r = 0;
    s32 d;
    u8 *q = a + 0x60;

    switch (a[7]) {
    case 0:
        FH(q, 0x18) = FH(a, 0x32) + (y - FH(a, 0x32)) / 2;
        a[7]++;
    case 1:
        d = rsin(-FH(a, 0x58)) >> 5;
        if (d == 0) {
            if (FH(q, 0x18) < FH(a, 0x32)) {
                a[7] = 2;
            } else {
                a[7] = 3;
            }
        } else {
            FH(a, 0x58) += d;
        }
        break;
    case 2:
        if (FH(a, 0x32) > FH(q, 0x18)) {
            FH(a, 0x58) += rsin(-0x300 - FH(a, 0x58)) >> 5;
        } else {
            a[7] = 4;
        }
        break;
    case 3:
        if (FH(a, 0x32) < FH(q, 0x18)) {
            FH(a, 0x58) += rsin(0x300 - FH(a, 0x58)) >> 5;
        } else {
            a[7] = 4;
        }
        break;
    case 4:
        d = rsin(-FH(a, 0x58)) >> 5;
        if (d != 0) {
            FH(a, 0x58) += d;
        } else {
            r = 1;
        }
        break;
    }
    a01_turn(a);
    return r;
}

typedef struct {
    s16 x, y, z;
} SV3;
/* func_80119AAC, inlined */
static inline void inl_80119AAC(u8 *a) {
    SV3 p;
    SV3 s;

    s.x = (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x18) * 0x5F) >> 4;
    s.y = (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x1E) * 0x5F) >> 4;
    s.z = (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x24) * 0x5F) >> 4;
    p.x = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x2C);
    p.y = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x30);
    p.z = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x34);
    func_80133CAC(0, a, &p, &s);
}
s32 func_80117BCC(u8 *a) {
    s32 ret = 0;
    u8 *q = a + 0x60;
    s32 r, y;

    switch (a[7]) {
    case 0:
        FH(a, 0x40) = FH(q, 4) + 0x400;
        __asm__ volatile("");
        FH(a, 0x42) = 0x28;
        a[7]++;
    case 1:
        FH(a, 0x56) += rsin(FH(a, 0x40) - FH(a, 0x56)) >> 7;
        if (FH(a, 0x42)-- <= 0) {
            FH(a, 0x42) = 0x1E;
            inl_801199DC(a, 9, 4);
            a[7]++;
        }
        break;
    case 2:
        r = rsin(FH(a, 0x40) - FH(a, 0x56));
        if (r < 0) {
            FH(a, 0x56)--;
        } else if (r > 0) {
            FH(a, 0x56)++;
        }
        if (FH(a, 0x42)-- <= 0) {
            FH(a, 0x42) = 0xB4;
            inl_801199DC(a, 0xE, 7);
            f_PlaySoundEffect(0x8A, 7, 0);
            a[7]++;
        }
        break;
    case 3:
        FH(a, 0x58) += rsin(0x1B8 - FH(a, 0x58)) >> 5;
        inl_80119AAC(a);
        if (FH(a, 0x42)-- <= 0) {
            inl_801199DC(a, 8, 0x1E);
            FH(a, 0x42) = 0x3C;
            a[7]++;
        }
        break;
    case 4:
        FH(a, 0x58) += rsin(-FH(a, 0x58)) >> 5;
        a01_turn(a);
        if (FH(a, 0x42)-- <= 0) {
            ret = 1;
        }
        break;
    }
    y = a01_target_y(a);
    y += rcos(FH(q, 0x10)) >> 5;
    FH(q, 0x10) += rand() >> 9;
    FH(a, 0x32) += (y - FH(a, 0x32)) / 16;
    return ret;
}

static inline s32 a01_tail(u8 *a)
{
    u8 *q = a + 0x60;

    func_80116620(a);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    FH(q, 4) = g_GroundYaw;
    if (func_800493E8(a, 0, -0x5A) != 0 || f_ProbeActorTerrainAlongFacing(a, 0, 0x5A) != 0) {
        a[5] = 0;
        a[6] = 0;
    }
    a[0x29] = 0;
    return (s16)func_80117188(a);
}
void func_80118070(u8 *a)
{
    u8 *q = a + 0x60;
    s32 r;
    u8 *t;

    switch (a[5]) {
    case 0:
        t = D_80135BE8;
        FU(q, 6) &= 0xFFFB;
        a[5] = t[(rand() >> 8) & 0xF];
        a[6] = 0;
        return;
    case 6:
        if (FU(q, 6) & 1) {
            a[5] = 3;
        } else {
            a[5] = 1;
        }
        a[6] = 0;
        break;
    case 7:
        if (FU(q, 6) & 1) {
            a[5] = 1;
        } else {
            a[5] = 2;
        }
        a[6] = 0;
        break;
    case 1:
        switch (a[6]) {
        case 0:
            a[6]++;
            a[7] = 0;
            FH(a, 0x42) = 0x5A;
        case 1:
            r = (s16)func_80117290(a);
            if (r != 0) {
                a[5] = r;
                a[6] = 0;
            }
            break;
        }
        r = a01_tail(a);
        if (r != 0) {
            a[5] = r;
            a[6] = 0;
        }
        break;
    case 2:
    case 3:
        switch (a[6]) {
        case 0:
            inl_801199DC(a, 2, 8);
            a[7] = 0;
            a[6]++;
        case 1:
            if ((s16)func_801175D0(a) != 0) {
                a[5] = 1;
                a[6] = 0;
            }
            break;
        }
        r = a01_tail(a);
        if (r != 0 && r != a[5]) {
            a[5] = r;
            a[6] = 0;
        }
        break;
    case 5:
        switch (a[6]) {
        case 0:
            a[6] = 1;
            a[7] = 0;
        case 1:
            if ((s16)func_80116740(a, 5, 0xB4) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            a01_turn(a);
            if ((s16)func_80116740(a, 7, 0x1E) != 0) {
                a[5] = 0;
                a[6] = 0;
            }
            break;
        }
        FH(a, 0x4E) += (0x20 - FH(a, 0x4E)) >> 4;
        r = a01_tail(a);
        if (r != 0) {
            a[5] = r;
            a[6] = 0;
        }
        break;
    case 4:
        switch (a[6]) {
        case 0:
            a[7] = 0;
            a[6]++;
        case 1:
            if ((s16)func_80117BCC(a) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            if ((s16)func_80116740(a, 8, 0x14) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 3:
            a01_turn(a);
            if ((s16)func_80116740(a, 7, 0x32) != 0) {
                a[5] = 0;
                a[6] = 0;
            }
            break;
        }
        r = a01_tail(a);
        if (r != 0) {
            a[5] = r;
            a[6] = 0;
        }
        break;
    case 8:
        if (a[3] == 1) {
            a[5] = 4;
            a[6] = 0;
            break;
        }
        if (g_TombaY_s16 < FH(a, 0x32)) {
            a[5] = 1;
            a[6] = 0;
            break;
        }
        switch (a[6]) {
        case 0:
            a[7] = 0;
            a[6]++;
            FH(a, 0x40) = a01_target_y(a) + 0xC0;
        case 1:
            FH(a, 0x4E) += (0x60 - FH(a, 0x4E)) >> 4;
            if ((s16)((s32 (*)())func_80117A00)(a, FH(a, 0x40), 0x44) != 0) {
                inl_801199DC(a, 4, 4);
                FH(a, 0x40) = a01_target_y(a) - 0xC0;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            FH(a, 0x4E) += (0xC0 - FH(a, 0x4E)) >> 4;
            if ((s16)((s32 (*)())func_80117A00)(a, FH(a, 0x40), 0x28) != 0) {
                inl_801199DC(a, 3, 4);
                if (__builtin_abs(g_TombaY_s16 - FH(a, 0x32)) < 0x258) {
                    FH(a, 0x40) = g_TombaY_s16;
                } else if (FH(a, 0x32) < g_TombaY_s16) {
                    FH(a, 0x40) = FH(a, 0x32) + 0x258;
                } else {
                    FH(a, 0x40) = FH(a, 0x32) - 0x258;
                }
                FH(a, 0x4E) = 0x30;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 3:
            FH(a, 0x4E) += (0x140 - FH(a, 0x4E)) >> 4;
            if ((s16)((s32 (*)())func_80117A00)(a, FH(a, 0x40), 0x44) != 0) {
                inl_801199DC(a, 2, 4);
                FH(a, 0x40) = a01_target_y(a);
                FH(a, 0x4E) = 0x60;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 4:
            FH(a, 0x4E) += (0x40 - FH(a, 0x4E)) >> 4;
            if ((s16)((s32 (*)())func_80117A00)(a, FH(a, 0x40), 0x19) != 0) {
                a[5] = 1;
                a[6] = 0;
            }
            break;
        }
        r = a01_tail(a);
        if (r != 0) {
            a[5] = r;
            a[6] = 0;
        }
        break;
    case 9:
        if (g_TombaY_s16 < FH(a, 0x32)) {
            a[5] = 1;
            a[6] = 0;
            break;
        }
        switch (a[6]) {
        case 0:
            a[7] = 0;
            a[6]++;
            if (a[3] == 1) {
                FH(a, 0x40) = -0x14B4;
            } else {
                FH(a, 0x40) = g_TombaY_s16 - 0xF0;
            }
        case 1:
            FH(a, 0x4E) += (0xF0 - FH(a, 0x4E)) / 16;
            a01_turn(a);
            if ((s16)((s32 (*)())func_80117A00)(a, FH(a, 0x40), 0x44) != 0) {
                FH(a, 0x42) = 0x1E;
                a[6]++;
                a[7] = 0;
                inl_801199DC(a, 0xA, 4);
            }
            break;
        case 2:
            FH(a, 0x4E) += (0x80 - FH(a, 0x4E)) / 16;
            if (FH(a, 0x42)-- <= 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 3:
            switch (a[7]) {
            case 0:
                inl_801199DC(a, 0xB, 0x10);
                FH(a, 0x40) = 0x4C;
                a[7]++;
            case 1:
                FH(a, 0x4E) += (0x50 - FH(a, 0x4E)) / 16;
                a01_turn(a);
                inl_80119AAC(a);
                if (FH(a, 0x40)-- <= 0) {
                    a[6]++;
                }
                break;
            }
            break;
        case 4:
            a[5] = 1;
            a[6] = 0;
            break;
        }
        r = a01_tail(a);
        if (r != 0) {
            a[5] = r;
            a[6] = 0;
        }
        break;
    default:
        a[5] = 0;
        a[6] = 0;
        break;
    }
}

s16 func_80118F90(u8 *a, s32 k, s32 f)
{
    u8 *q;
    u8 *b;
    s32 *t;
    s32 s;
    s32 done;
    s32 y;

    done = 0;
    q = a + 0x60;
    switch (a[7]) {
    case 0:
        if (a[0x46] != k) {
            a[0x46] = k;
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
            P(P(a, 0xC4), 0x40) = b + t[s];
            f_StartActorSkeletalAnimationBlend(a, D_80139B24, k, 6);
        }
        H(a, 0x42) = f;
        a[7]++;
    case 1:
        H(q, 0x10) += rand() >> 9;
        y = H(a, 0x32);
        y += rcos(H(q, 0x10)) >> 6;
        y -= H(a, 0x32);
        y >>= 5;
        H(a, 0x32) += y;
        if (H(a, 0x42)-- <= 0) {
            done = 1;
        }
        break;
    }
    return done;
}

s32 func_80119104(u8 *a) {
    s32 r = 0;

    switch (a[7]) {
    case 0:
        inl_801199DC(a, 9, 10);
        F16(a, 0x42) = 0x2D;
        a[7]++;
    case 1:
        if (F16(a, 0x42)-- <= 0) {
            F16(a, 0x42) = 0x2D;
            inl_801199DC(a, 0xC, 7);
            a[7]++;
        }
        break;
    case 2:
        if (F16(a, 0x42)-- <= 0) {
            r = 1;
        } else if (F16(a, 0x42) < 0x28) {
            inl_80119AAC(a);
        }
        break;
    }
    return r;
}

extern u8 g_EventPullAndOpen;
extern u8 D_800E7FE4;
s16 func_80118F90();
/* func_80119F94, inlined */
static inline s32 inl_80119F94(void) {
    return D_80135C38[rand() & 0xF];
}
static inline s16 inl_c(u8 *a) {
    if (D_800E7FE4 == 1) {
        switch (a[3]) {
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
void func_80119320(u8 *a) {
    u8 *q = a + 0x60;
    s16 c;
    s16 lo, hi;
    s32 r;
    s32 s;
    s32 one = 1;

    switch (a[5]) {
    case 1:
    case 2:
        switch (a[6]) {
        case 0:
            a[7] = 0;
            a[6]++;
        case 1:
            if (func_80118F90(a, 1, 0x3C) != 0) {
                a[5] = inl_80119F94();
                a[6] = 0;
            } else {
                switch (a[5]) {
                case 2:
                    H(a, 0x32) += 6;
                    break;
                case 1:
                    H(a, 0x32) -= 6;
                    break;
                }
            }
            break;
        }
        break;
    case 4:
        switch (a[6]) {
        case 0:
            a[7] = 0;
            a[6]++;
        case 1:
            if ((s16)func_80119104(a) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            if (func_80118F90(a, 8, 0x5A) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 3:
            if (func_80118F90(a, 7, 0x78) != 0) {
                a[5] = inl_80119F94();
                a[6] = 0;
            }
            break;
        }
        break;
    case 3:
        switch (a[6]) {
        case 0:
            a[7] = 0;
            a[6]++;
        case 1:
            if (func_80118F90(a, 5, 0x96) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            if (func_80118F90(a, 7, 0x3C) != 0) {
                a[5] = inl_80119F94();
                a[6] = 0;
            }
            break;
        }
        break;
    case 0:
        a[5] = inl_80119F94();
        a[6] = 0;
        break;
    default:
        a[5] = 0;
        a[6] = 0;
        break;
    }
    switch (a[3]) {
    case 3:
        hi = -0x1401;
        break;
    case 4:
        hi = -0x1280;
        break;
    }
    if (H(a, 0x32) >= hi) {
        s = 1;
        if (a[5] != s) {
            a[5] = s;
            a[6] = 0;
            r = s;
        } else {
            r = 0;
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
        if (H(a, 0x32) < lo && a[5] != 2) {
            a[5] = 2;
            a[6] = 0;
            r = one;
        } else {
            r = 0;
        }
    }
    if (r == 0) {
        if (a[5] != 4) {
            if (inl_c(a) != 0) {
                if (++H(q, 0x12) < 0x3D) {
                    goto move;
                }
                if (rand() < 0xA000) {
                    a[5] = 4;
                    a[6] = 0;
                }
            }
        }
        H(q, 0x12) = 0;
    }
move:
    H(a, 0x32) += rcos(H(q, 0x10)) >> 9;
    H(q, 0x10) += rand() >> 11;
    H(a, 0x2E) = H(q, 0x14) + (rcos(H(q, 0x10)) >> 8);
    H(a, 0x36) = H(q, 0x16) + (rsin(H(q, 0x10)) >> 8);
}

extern u8 D_800BF9F0;
void func_80119778(u8 *a)
{
    u8 *b = a + 0x60;
    s32 r;
    s32 k;
    u8 *p;

    switch (a[4]) {
    case 0:
        func_8011638C(a);
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (g_ScriptedInteractionMode != 0 || g_UsingItem != 0) {
            if (func_80116294(a) != 0) {
                break;
            }
            if (f_TestAndQueueActorForRenderMode2(a) == 0) {
                if (a[3] != 3 || !(D_800BF9F0 & 2)) {
                    break;
                }
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
            }
            f_UpdateActorScaledOffsetModelTransforms(a);
            break;
        }
        if (a[0x2B] != 0) {
            a[0x2B]--;
            if (g_FrameCounter & 1) {
                M2C_FIELD(a, s16 *, 0x56) += 0x80;
            } else {
                M2C_FIELD(a, s16 *, 0x56) -= 0x80;
            }
            if (f_TestAndQueueActorForRenderMode2(a) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(a);
            }
            break;
        }
        if (a[3] == 1 && M2C_FIELD(a, s16 *, 0x32) < -0x16A8) {
            M2C_FIELD(a, s16 *, 0x32) = -0x16A8;
        }
        if (func_80116294(a) == 0) {
            r = f_TestAndQueueActorForRender(a);
            k = a[3];
            if (k < 5) if (k >= 3) {
                func_80119320(a);
                goto done;
            }
            func_80118070(a);
        done:
            if (r != 0) {
                f_AdvanceActorSkeletalAnimation(a);
            }
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        b[0xB] = 0;
        break;
    case 2:
        func_80116994(a);
        if (a[5] != 4) {
            f_AdvanceActorSkeletalAnimation(a);
        }
        break;
    case 3:
        a[0] = 2;
        if (a[0x1B] & 0x40) {
            do {
                a[0x1B] &= ~0x40;
            } while (0);
            break;
        }
        p = M2C_FIELD(a, u8 **, 0x10);
        if (p != NULL) {
            p[4] = 3;
        }
        f_DestroyActor(a);
        break;
    }
}

void func_801199DC(u8 *a, s32 k, s32 f) {
    u8 *b;
    s32 *t;
    s32 s;

    if (a[0x46] != k) {
        a[0x46] = k;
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
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), u8 **, 0x40) = b + t[s];
        if (!(f & 0xFF)) {
            f_StartActorSkeletalAnimation(a, D_80139B24, k);
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_80139B24, k, (u8)f);
        }
    }
}

void func_80119AAC(u8 *a) {
    SV3 p;
    SV3 s;

    s.x = (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x18) * 0x5F) >> 4;
    s.y = (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x1E) * 0x5F) >> 4;
    s.z = (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x24) * 0x5F) >> 4;
    p.x = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x2C);
    p.y = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x30);
    p.z = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0x34);
    func_80133CAC(0, a, &p, &s);
}

extern s8 g_TombaX_s8Array[];
extern s8 g_TombaZ_s8Array[];
s32 func_80119B80(s32 arg0, s32 arg1) {
    return (u32) (((arg1 - f_CalculateYawFromPositionToPoint(arg0 + 0x2C, *((s16 *)g_TombaX_s8Array), *((s16 *)g_TombaZ_s8Array))) + 0x400) & 0xFFF) >= 0x801U;
}

s32 func_80119BCC(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = M2C_FIELD(q, u16 *, 4);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (r) {
        M2C_FIELD(q, u16 *, 6) |= 1;
    } else {
        M2C_FIELD(q, u16 *, 6) &= 0xFFFE;
    }
    return r;
}

s32 func_80119C4C(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = M2C_FIELD(q, u16 *, 4);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (M2C_FIELD(q, u16 *, 6) & 1) {
        if (!r) return 1;
    } else {
        if (r) return 1;
    }
    return 0;
}

s32 func_80119CD4(u32 k, u8 *b)
{
    s32 v;
    s32 w;

    switch (k) {
    case 0:
        v = H(b, 2);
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
        return H(b, 6);
    }
}

s32 func_80119D84(s32 k, u8 *b)
{
    s32 v;
    s32 w;

    switch (k) {
    case 0:
        v = H(b, 2);
        if (v < 0x377B) {
            return 1;
        }
        if (v >= 0x3D7C) {
            return -1;
        }
        break;
    case 1:
        v = H(b, 0xA);
        if (v < 0x1C04) {
            return -1;
        }
        if (v >= 0x2CED) {
            return 1;
        }
        break;
    case 2:
        w = H(b, 0xA);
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

s32 func_80119E28(void) {
    return D_80135BE8[(rand() >> 8) & 0xF];
}

s32 func_80119E60(u8 *a) {
    s32 d = f_ApproximateVectorLength2D(M2C_FIELD(a, s16 *, 0x2E) - g_TombaX, M2C_FIELD(a, s16 *, 0x36) - g_TombaZ);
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

void func_80119F10(u8 *a) {
    u8 *q = a + 0x60;

    func_80116620(a);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    M2C_FIELD(q, s16 *, 4) = g_GroundYaw;
    if (func_800493E8(a, 0, -0x5A) != 0 || f_ProbeActorTerrainAlongFacing(a, 0, 0x5A) != 0) {
        a[5] = 0;
        a[6] = 0;
    }
    a[0x29] = 0;
}

s32 func_80119F94(void) {
    return D_80135C38[rand() & 0xF];
}

s32 func_80119FC8(u8 *a) {
    switch (a[3]) {
    case 3:
        return -0x1401;
    case 4:
        return -0x1280;
    }
}

s32 func_80119FF8(u8 *a) {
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

s32 func_8011A03C(u8 *a) {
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

s32 func_8011A0A0(u8 *a, s16 lo, s16 hi) {
    s32 s;

    switch (a[3]) {
    case 3:
        hi = -0x1401;
        break;
    case 4:
        hi = -0x1280;
        break;
    }
    if (M2C_FIELD(a, s16 *, 0x32) >= hi) {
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
        if (M2C_FIELD(a, s16 *, 0x32) < lo) {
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
void func_8011A168(void *arg0) {
    u8 temp_s1;
    void *temp_v0;

    temp_s1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_s1) {                              /* irregular */
    case 0:
        if (M2C_FIELD(arg0, u8 *, 0x70) == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
        }
        break;
    case 1:
        temp_v0 = M2C_FIELD(arg0, void **, 0x14);
        M2C_FIELD(arg0, s16 *, 0x56) = (s16) (ratan2(M2C_FIELD(arg0, s16 *, 0x36) - M2C_FIELD(temp_v0, s16 *, 0x36), M2C_FIELD(temp_v0, s16 *, 0x2E) - M2C_FIELD(arg0, s16 *, 0x2E)) & 0xFFF);
        if (D_800BF9EB == temp_s1) {
            f_LoadActorScript(arg0, &D_80135D20);
            M2C_FIELD(arg0, u8 *, 0x70) = 2U;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        break;
    case 2:
        if (M2C_FIELD(arg0, u8 *, 0x70) == 0xFF) {
            M2C_FIELD(arg0, s8 *, 4) = 3;
        }
        break;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_QueueClass2Or9ActorForRender(arg0);
    f_RunActorScriptInterpreter(arg0);
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
}

extern s32 g_FileTable_s32Array[];
extern u8 D_801356AC[];
extern u8 D_801393C0_u8Array[];
extern u8 D_800A3D18[];
extern u8 D_80135C48[];
void func_8011A27C(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTable_s32Array[0x3C / 4], D_801356AC) != 0) {
            break;
        }
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTable_s32Array[0x38 / 4];
        f_InitializeActorScript(a, D_801393C0_u8Array, D_800A3D18);
        f_SetActorAnimation(a, 0x14, 0);
        a[0x7B] = 0x14;
        a[0xB] = 0x40;
        a[0] = 9;
        M2C_FIELD(a, s16 *, 0x80) = 0xAA;
        M2C_FIELD(a, s16 *, 0x82) = 0x154;
        M2C_FIELD(a, s16 *, 0x84) = 0x80;
        M2C_FIELD(a, s16 *, 0x86) = 0xF0;
        a[0x2B] = 0;
        a[0x29] = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        if (a[3] == 0) {
            M2C_FIELD(a, s32 *, 0x2C) = 0x30400000;
            M2C_FIELD(a, s32 *, 0x30) = 0xEF520000;
            M2C_FIELD(a, s32 *, 0x34) = 0x39C30000;
            M2C_FIELD(a, s16 *, 0x56) = 0xC00;
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 8, 0);
            f_LoadActorScript(a, D_80135C48);
            a[0x70] = 2;
        }
        a[4]++;
        break;
    case 1:
        if (a[3] == 0) {
            func_8011A168(a);
        }
        if (a[1] != 0) {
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

u8 *func_8011A43C(s32 a, s32 b) {
    u8 *p = f_AllocateActorRecordByType(3, 9, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 1;
    p[0x3] = b;
    M2C_FIELD(p, void **, 0x1C) = func_8011A27C;
    M2C_FIELD(p, s32 *, 0x14) = a;
    p[0x28] = (p[0x28] | 0x80);
    return p;
}

extern u8 D_8013995C[];
extern u8 D_8013603C[];
extern u8 D_80136054[];
extern u8 D_8013606C[];
/* Runs Kainen's completion-count dialogue, excluding four special events from the displayed threshold
 * calculation and selecting scripts for fewer than 100, 100-125, or all 126 counted events. */
s32 f_UpdateKainenCompletionCountDialogue(u8 *a)
{
    u8 *g;
    s32 n;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        a[6] = 2;
        g = (u8 *)&g_GameState;
        n = H(g, 0x3A);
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
            f_InitializeActorScript(a, D_8013995C, D_8013606C);
        } else if (n < 0x64) {
            f_InitializeActorScript(a, D_8013995C, D_8013603C);
        } else {
            f_InitializeActorScript(a, D_8013995C, D_80136054);
        }
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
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
static inline s32 inl_run1(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, D_8013995C, D_80135D88);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 inl_run2(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, D_8013995C, D_80135F24);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Initializes and updates Kainen at his Pipe Area door, selecting dialogue from Look for the Last Evil Pig,
 * door-unlock progress, interior state, and the completion-count branch. */
void f_UpdateKainenActor(u8 *a)
{
    s32 *t;

    switch (a[4]) {
    case 0:
        if (g_TimeStopped != 0) {
            if (f_InitializeMultiPartActorModel(a, 0xD, g_FileTable_s32Array[0x8C / 4], D_80135A0C) != 0) {
                break;
            }
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTable_s32Array[0x88 / 4];
            f_StartActorSkeletalAnimation(a, D_8013995C, 6);
            a[0] = 2;
        } else {
            if (f_InitializeMultiPartActorModel(a, 0xD, g_FileTable_s32Array[0x84 / 4], D_80135A0C) != 0) {
                break;
            }
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTable_s32Array[0x88 / 4];
            f_StartActorSkeletalAnimation(a, D_8013995C, 0);
            a[0] = 9;
        }
        M2C_FIELD(a, s16 *, 0x80) = 0x96;
        M2C_FIELD(a, s16 *, 0x82) = 0x12C;
        M2C_FIELD(a, s16 *, 0x84) = 0x80;
        M2C_FIELD(a, s16 *, 0x86) = 0x100;
        M2C_FIELD(a, s16 *, 0x56) = 0x530;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        if (g_GameState.pad1[0x74] != 0xFF) {
            a[5] = 0;
        } else if (g_GameState.pad1[0x1CD] < 3) {
            a[5] = 1;
        } else if (g_GameState.pad1[2] != 0) {
            a[5] = 3;
        } else {
            a[5] = 2;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (inl_run1(a)) {
                a[5]++;
            }
            break;
        case 1:
            if (inl_run2(a)) {
                a[5]++;
            }
            break;
        case 2:
            f_UpdateKainenCompletionCountDialogue(a);
            break;
        }
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8011A984(s32 a0) {
    u8 *p = f_AllocateActor(a0, 1, 3, 0x10);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaScenePropActor;
        p[3] = 8;
    }
    return 1;
}

s32 func_8011A9C8(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, D_8013995C, D_80135D88);
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8011AAA4(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, D_8013995C, D_80135F24);
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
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
/* func_8011ADA0, inlined */
static inline void inl_8011ADA0(u8 *a) {
    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_800A3CF0);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0;
                f_LoadActorScript(a, D_801360FC);
                a[0x70] = 2;
                a[6] = 1;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}
/* Updates the scene-6 interior NPC and its two-stage scripted interaction. The actor identity is not yet
 * proven from code-only evidence. */
void f_UpdatePipeAreaInteriorNpcActor(u8 *a) {
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0xF, M2C_FIELD(g, s32 *, 0x3C), D_80136084) == 0) {
            M2C_FIELD(a, s32 *, 0x3C) = M2C_FIELD(g, s32 *, 0x74);
            f_InitializeActorScript(a, D_8001B4DC, D_800A3D18);
            a[0x7B] = 5;
            f_SetActorAnimation(a, 5, 0);
            M2C_FIELD(a, s16 *, 0xB8) = 0x800;
            M2C_FIELD(a, s16 *, 0xBA) = 0x800;
            M2C_FIELD(a, s16 *, 0xBC) = 0x800;
            M2C_FIELD(a, s16 *, 0x56) = 0x400;
            a[0] = 9;
            M2C_FIELD(a, s16 *, 0x80) = 0x5A;
            M2C_FIELD(a, s16 *, 0x82) = 0xB4;
            M2C_FIELD(a, s16 *, 0x84) = 0x50;
            M2C_FIELD(a, s16 *, 0x54) = 0;
            M2C_FIELD(a, s16 *, 0x58) = 0;
            M2C_FIELD(a, s16 *, 0x86) = 0x90;
            a[0x2B] = 0;
            a[4]++;
        }
        break;
    case 1:
        inl_8011ADA0(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011ADA0(u8 *a) {
    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_800A3CF0);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0;
                f_LoadActorScript(a, D_801360FC);
                a[0x70] = 2;
                a[6] = 1;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_8011AE9C(u8 *a)
{
    s16 d = U(a, 0x32) - g_TombaY;

    if (d >= 0x1F4) {
        if (a[0x5E] == 0) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x12);
        } else {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x2B);
        }
    } else if (d >= 0x190) {
        if (a[0x5E] == 0) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x11);
        } else {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x2A);
        }
    } else if (d >= 0x12C) {
        if (a[0x5E] == 0) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x10);
        } else {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x29);
        }
    } else if (d >= 0xC8) {
        if (a[0x5E] == 0) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0xF);
        } else {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x28);
        }
    } else if (d >= 0x64) {
        if (a[0x5E] == 0) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0xE);
        } else {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x27);
        }
    } else {
        if (a[0x5E] == 0) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0xD);
        } else {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x26);
        }
    }
}

void func_8011AFF0(u8 *a) {
    u8 *e;
    s32 v;

    switch (a[7]) {
    case 0:
        e = g_Tomba;
        if ((u8)(a[0xBE] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(FU16(e, 0x36) - FU16(a, 0x36)), (s16)(FU16(e, 0x2E) - FU16(a, 0x2E))), F16(a, 0x60), 0)) != a[0x46]) {
            a[7]++;
            F16(a, 0x96) = (FU16(a, 0x56) + 0x800) & 0xFFF;
            if (a[0x46] == 0) {
                F16(a, 0x92) = 0x80;
            } else {
                F16(a, 0x92) = -0x80;
            }
        }
        break;
    case 1:
        v = (FU16(a, 0x56) + FU16(a, 0x92)) & 0xFFF;
        F16(a, 0x56) = v;
        if (v == F16(a, 0x96)) {
            a[7] = 0;
            a[0x46] = a[0xBE];
        }
        break;
    }
    func_8011AE9C(a);
}

void func_8011B100(u8 *a)
{
    u8 *c;
    u8 *c_f;

    func_8011AFF0(a);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U(a, 0x32)))) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
    switch (a[6]) {
    case 0:
        if (a[1] == 0) {
            break;
        }
        a[6]++;
        if (*(u8 **)(a + 0x10) != 0) {
            break;
        }
        if (a[3] == 1) {
            c = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);
            if (c == 0) {
                break;
            }
            *(u8 **)(c + 0x10) = a;
            *(u8 **)(a + 0x10) = c;
            H(c, 0x2C) = U(a, 0x2E);
            H(c, 0x2E) = U(a, 0x32) - 0x30;
            H(c, 0x30) = U(a, 0x36);
            c[7] = 1;
        } else {
            c = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);
            if (c == 0) {
                break;
            }
            *(u8 **)(c + 0x10) = a;
            *(u8 **)(a + 0x10) = c;
            H(c, 0x2C) = U(a, 0x2E);
            H(c, 0x2E) = U(a, 0x32) - 0x30;
            H(c, 0x30) = U(a, 0x36);
            c[7] = 0;
        }
        break;
    case 1:
        if (a[1] != 0) {
            break;
        }
        c_f = *(u8 **)(a + 0x10);
        if (c_f != 0) {
            c_f[4] = 3;
            *(u8 **)(a + 0x10) = 0;
        }
        a[6] = 0;
        break;
    }
}

typedef struct { u16 x, y, z; } Rot6;
extern Rot6 D_8013610C[];
void func_8011B268(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6] = 1;
        H(a, 0x40) = 4;
        H(a, 0xE) = 0;
        f_PlaySoundEffect(0x93, 0, 0);
    case 1:
        H(a, 0xE) = (H(a, 0xE) + 1) & 7;
        H(P(a, 0xC0), 0x38) = D_8013610C[H(a, 0xE)].x;
        H(P(a, 0xC0), 0x3A) = D_8013610C[H(a, 0xE)].y;
        H(P(a, 0xC0), 0x3C) = D_8013610C[H(a, 0xE)].z;
        if (H(a, 0xE) == 0) {
            if (--H(a, 0x40) == 0) {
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
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U(a, 0x32))) != 0) {
        f_UpdateActorScaledModelTransforms(a);
    }
}

extern s16 g_Tomba_health;
/* func_8011C290, inlined */
static inline void inl_8011C290(u8 *a) {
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
/* Runs the captured Capper presentation, commits its indexed persistent bit/count, and completes Remove All
 * the Cappers when the eighth Capper is recorded.\n\nEvent ownership atlas: completes 0x0A Remove all the
 * Cappers!. */
void f_UpdateCapperCaptureSequence(u8 *a) {
    u8 *p;

    switch (a[6]) {
    case 2:
        do {
            f_SetActorPartModel(M2C_FIELD(a, s32 *, 0xC0), 0xC, 0x2C);
        } while (0);
        M2C_FIELD(a, u8 **, 0x14)[0x5E] = 1;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0x14), s32 *, 0x14) = func_80133574(0, a[3]);
        f_PlaySoundEffect(0x92, 0, 0);
        f_PlaySoundEffect(0x80, 0, 0);
        if (a[3] == 6) {
            p = M2C_FIELD(a, u8 **, 0x3C);
            if (p != NULL) {
                p[5]++;
                g_GameState.pad1[0x18B] |= 0x20;
            }
        }
    case 0:
        a[6]++;
        break;
    case 4:
        inl_8011C290(a);
        a[4] = 3;
        break;
    case 1:
    case 3:
        break;
    }
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_s16 - M2C_FIELD(a, u16 *, 0x32))) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* Commits a captured Capper and animates its short falling/retirement phase.\n\nEvent ownership atlas:
 * completes 0x0A Remove all the Cappers!. */
void f_UpdateCapturedCapperFall(u8 *a) {
    GameState *g;
    s16 t;

    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
    switch (a[6]) {
    case 0:
        if (g_Tomba_health != 0) {
            g = &g_GameState;
            g->pad1[0x183] |= 1 << a[3];
            g->pad1[0x184]++;
            if (g->pad1[0x4D] != 0xFF && g->pad1[0x184] == 8) {
                f_UpdateEvent(10);
                g->pad1[0x188] = 1;
            }
        }
        M2C_FIELD(a, s16 *, 0x4A) = -0x20;
        a[6]++;
    case 1:
        if (a[1] == 0) {
            a[4] = 3;
            break;
        }
        t = M2C_FIELD(a, s16 *, 0x4A);
        M2C_FIELD(a, s16 *, 0x58) += 0x100;
        M2C_FIELD(a, s16 *, 0x32) += t;
        M2C_FIELD(a, s16 *, 0x4A) += 3;
        break;
    }
}

void func_8011B6B0(u8 *a)
{
    s16 v[6];

    switch (a[6]) {
    case 0:
        a[6] = 1;
        if (a[0x5E] != 1) {
            f_SpawnTransientEffectAtFixedPosition(0x24, a + 0x2C, -0x32);
            if (a[3] == 1) {
                v[1] = U(a, 0x2E);
                v[3] = U(a, 0x32) - 0xC8;
                v[5] = U(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
                v[3] = U(a, 0x32) - 0x190;
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
                v[3] = U(a, 0x32) - 0x258;
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
                v[3] = U(a, 0x32) - 0x320;
                f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            }
        }
        a[0x5E] = 1;
        H(a, 0x40) = 4;
        H(a, 0xE) = 0;
        f_PlaySoundEffect(0x93, 0, 0);
        f_UpdateEvent(9);
        f_StartEvent(10);
        if (P(a, 0x10) != NULL) {
            P(a, 0x10)[4] = 3;
            P(a, 0x10) = NULL;
        }
        func_8011AE9C(a);
    case 1:
        H(a, 0xE) = (H(a, 0xE) + 1) & 7;
        H(P(a, 0xC0), 0x38) = D_8013610C[H(a, 0xE)].x;
        H(P(a, 0xC0), 0x3A) = D_8013610C[H(a, 0xE)].y;
        H(P(a, 0xC0), 0x3C) = D_8013610C[H(a, 0xE)].z;
        if (H(a, 0xE) == 0) {
            if (--H(a, 0x40) == 0) {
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
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U(a, 0x32))) != 0) {
        f_UpdateActorScaledModelTransforms(a);
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
u8 *f_AllocateActor();
void func_8012AC84(u8 *a);
/* func_8011C06C, inlined */
static inline void inl_8011C06C(u8 *a) {
    extern void f_UpdateCapperSpawnAnchor();
    u8 *p = f_AllocateActor((s32)a, 0, 3, 0x13);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdateCapperSpawnAnchor;
        p[3] = 0;
        M2C_FIELD(p, s16 *, 0x60) = a[3];
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
        p[0x5E] = 0;
        M2C_FIELD(a, u8 **, 0x14) = p;
    }
}
static inline void capper_size(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        if (a[3] == 1) {
            H(a, 0x84) = 0x320;
        } else {
            H(a, 0x84) = 0xA0;
        }
        break;
    case 1:
        H(a, 0x84) = 0x78;
        break;
    }
    H(a, 0x86) = H(a, 0x84);
}
/* Main Capper lifecycle and mode dispatcher. Initializes indexed Cappers, routes capture/fall behavior,
 * creates a spawn anchor, and suppresses Cappers already recorded in persistent state. */
void f_UpdateCapperActor(u8 *a)
{
    GameState *g;
    u8 *p;
    s32 r;

    switch (a[4]) {
    case 0:
        if (g_TimeStopped != 0) {
            a[4] = 3;
            break;
        }
        if (g_InsideWeaponlessInterior != 0) {
            break;
        }
        H(a, 0x80) = 0x6E;
        H(a, 0x82) = 0xDC;
        capper_size(a);
        f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 1, 0);
        W(a, 0x10) = 0;
        W(a, 0x14) = 0;
        W(a, 0x3C) = 0;
        inl_8011C06C(a);
        g = &g_GameState;
        if ((g->pad1[0x183] >> a[3]) & 1) {
            p = (u8 *)func_80133574(0, a[3]);
            r = (s32)p;
            if (W(a, 0x14) != 0) {
                W(W(a, 0x14), 0x14) = r;
            }
            a[4] = 3;
            break;
        }
        if (a[3] == 6 && !(g->pad1[0x18B] & 0x20)) {
            p = f_AllocateActor(a, 1, 4, 0x1C);
            if (p != NULL) {
                *(void **)(p + 0x1C) = func_8012AC84;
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
        H(a, 0xBC) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xB8) = 0x1000;
        a[4]++;
        a[0xD] = 0;
        a[0x29] = 0;
        a[0x2B] = 0;
        H(*(u8 **)(a + 0xC0), 0xA) = -0x400;
        f_ApplyActorOrientationToRotation(a, 1);
        a[0x46] = a[0xBE];
        break;
    case 1:
        switch (a[5]) {
        case 0:
            func_8011B100(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                a[6] = 1;
                H(a, 0x40) = 0x78;
            case 1:
                if (--H(a, 0x40) == 0) {
                    a[5] = 0;
                    a[6] = 0;
                    a[0x5E] = 0;
                }
            }
            func_8011AFF0(a);
            if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - *(u16 *)(a + 0x32))) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            switch (a[6]) {
            case 0:
                a[6] = 1;
                H(a, 0x40) = 0x78;
            case 1:
                if (--H(a, 0x40) == 0) {
                    a[5] = 0;
                    a[6] = 0;
                    a[0x5E] = 0;
                }
            }
            func_8011AFF0(a);
            if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - *(u16 *)(a + 0x32))) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        }
        capper_size(a);
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 6:
            func_8011B268(a);
            break;
        case 1:
            f_UpdateCapperCaptureSequence(a);
            break;
        case 2:
            f_UpdateCapturedCapperFall(a);
            break;
        case 3:
            a[0] = 1;
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - *(u16 *)(a + 0x32))) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 4:
            func_8011B6B0(a);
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
void f_RespawnCapturedCapper(u8 *a) {
    s32 k;
    u8 *e;

    if (a[0x5E] == 0) {
        a[4] = 1;
        a[5] = 0;
        return;
    }
    k = a[5];
    switch (k) {
    case 0:
        break;
    case 1:
        e = f_AllocateActor(a, 1, 2, 0x10);
        if (e != NULL) {
            a[0x5E] = 0;
            FP(e, 0x1C) = (u8 *)f_UpdateCapperActor;
            e[3] = a[0x60];
            F16(e, 0x2E) = FU16(a, 0x2E);
            F16(e, 0x32) = FU16(a, 0x32) - 0x64;
            F16(e, 0x36) = FU16(a, 0x36);
            e[5] = 2;
            g_GameState.pad1[0x183] &= ~(k << F16(a, 0x60));
            g_GameState.pad1[0x184]--;
            a[4] = 3;
            if (FP(a, 0x14) != NULL) {
                FP(a, 0x14)[4] = 2;
                FP(a, 0x14)[5] = 0x80;
                FP(a, 0x14)[6] = 0;
            }
        }
        break;
    }
}

extern u8 D_800BF9F4;
extern s32 g_SceneState_s32Array[];
/* Invisible Capper spawn anchor. Detects a captured indexed Capper returning to range and recreates its
 * persistent pickup representation once per area load. */
void f_UpdateCapperSpawnAnchor(u8 *a)
{
    u8 *n;
    s32 *g;
    s32 m;

    switch (a[4]) {
    case 0:
        H(a, 0x80) = 0x78;
        H(a, 0x82) = 0xF0;
        H(a, 0x84) = 0xC8;
        H(a, 0x86) = 0x190;
        a[0] = 1;
        a[8] = 0;
        a[9] = 0;
        a[0xB] = 0;
        a[4]++;
        H(a, 0x32) += 0x64;
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - U(a, 0x32)));
        if ((D_800BF9F4 >> H(a, 0x60)) & 1) {
            g = g_SceneState_s32Array;
            m = 1 << H(a, 0x60);
            if (!(g[0x48 / 4] & m)) {
                if (func_8010FB64(a) != 0) {
                    n = (u8 *)f_SpawnAreaIndexedPersistentPickup(a, H(a, 0x60) + 3, 0);
                    if (n != 0) {
                        H(n, 0x2E) = H(a, 0x2E);
                        H(n, 0x32) = U(a, 0x32) - U(a, 0x84);
                        H(n, 0x36) = H(a, 0x36);
                        g[0x48 / 4] |= 1 << H(a, 0x60);
                    }
                }
            }
        }
        break;
    case 2:
        f_RespawnCapturedCapper(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateCapperSpawnAnchor();
void func_8011C06C(u8 *a) {
    u8 *p = f_AllocateActor((s32)a, 0, 3, 0x13);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdateCapperSpawnAnchor;
        p[3] = 0;
        M2C_FIELD(p, s16 *, 0x60) = a[3];
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
        p[0x5E] = 0;
        M2C_FIELD(a, u8 **, 0x14) = p;
    }
}

void func_8011C0E8(u8 *a) {
    u8 *g = g_Tomba;
    s16 dz = M2C_FIELD(g, s16 *, 0x36) - M2C_FIELD(a, s16 *, 0x36);
    s16 dx = M2C_FIELD(g, s16 *, 0x2E) - M2C_FIELD(a, s16 *, 0x2E);

    a[0xBE] = f_TestWrappedAngleSide((s16)ratan2(-dz, dx), M2C_FIELD(a, s16 *, 0x60), 0);
}

void func_8011C158(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        if (a[3] == 1) {
            M2C_FIELD(a, s16 *, 0x84) = 0x320;
        } else {
            M2C_FIELD(a, s16 *, 0x84) = 0xA0;
        }
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x84) = 0x78;
        break;
    }
    M2C_FIELD(a, s16 *, 0x86) = M2C_FIELD(a, s16 *, 0x84);
}

void func_8011C19C(u8 *a) {
    u8 *e;

    if (M2C_FIELD(a, u8 **, 0x10) != NULL) {
        return;
    }
    if (a[3] == 1) {
        e = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);
        if (e != NULL) {
            M2C_FIELD(e, u8 **, 0x10) = a;
            M2C_FIELD(a, u8 **, 0x10) = e;
            M2C_FIELD(e, s16 *, 0x2C) = M2C_FIELD(a, s16 *, 0x2E);
            M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x32) - 0x30;
            M2C_FIELD(e, s16 *, 0x30) = M2C_FIELD(a, s16 *, 0x36);
            e[7] = 1;
        }
    } else {
        e = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);
        if (e != NULL) {
            M2C_FIELD(e, u8 **, 0x10) = a;
            M2C_FIELD(a, u8 **, 0x10) = e;
            M2C_FIELD(e, s16 *, 0x2C) = M2C_FIELD(a, s16 *, 0x2E);
            M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x32) - 0x30;
            M2C_FIELD(e, s16 *, 0x30) = M2C_FIELD(a, s16 *, 0x36);
            e[7] = 0;
        }
    }
}

void func_8011C270(s32 arg0)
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

void func_8011C290(u8 *a) {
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

void func_8011C314(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        M2C_FIELD(a, s16 *, 0x40) = 0x78;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
    func_8011AFF0(a);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - M2C_FIELD(a, u16 *, 0x32))) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_8011C3C0(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        M2C_FIELD(a, s16 *, 0x40) = 0x78;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
    func_8011AFF0(a);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - M2C_FIELD(a, u16 *, 0x32))) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_8011C46C(u8 *a) {
    a[0] = 1;
    a[4] = 1;
    a[5] = 1;
    a[6] = 0;
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY - M2C_FIELD(a, u16 *, 0x32))) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void f_InitializeAnemoneActor();
s16 func_8011DF24();
s32 func_8011D2C4();
void func_8011C854();
void func_8011C998();
void f_UpdateAnemoneCaptureSequence();
void func_8011D8C8();
void func_8011D754();
void f_CompleteAnemoneCapture();
void func_8011DCE0();
void func_8011D104();
void func_8011C4D0(u8 *a) {
    switch (a[4]) {
    case 0:
        f_InitializeAnemoneActor(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        M2C_FIELD(a, s16 *, 0x6A) = func_8011DF24(a, 3);
        if (!(a[3] & 0x80)) {
            if (!(a[0x5E] & 2) && (s16)func_8011D2C4(a) != 0) {
                a[0x5E] = 2;
                a[5] = 2;
                a[6] = 0;
            }
            switch (a[5]) {
            case 0:
                func_8011C854(a);
                break;
            case 1:
                func_8011C998(a);
                break;
            case 2:
                f_UpdateAnemoneCaptureSequence(a);
                break;
            }
        }
        if (a[1] != 0) {
            func_8011D8C8(a);
            if (M2C_FIELD(a, s16 *, 0x72) != 0) {
                func_8011D754(a);
            }
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 4:
            f_CompleteAnemoneCapture(a);
            break;
        case 0:
        case 5:
        case 6:
            M2C_FIELD(a, s16 *, 0x6A) = func_8011DF24(a, 3);
            break;
        case 1:
            M2C_FIELD(a, s16 *, 0x6A) = func_8011DF24(a, 3);
            func_8011DCE0(a);
            break;
        case 2:
            func_8011D104(a);
            break;
        case 3:
            break;
        }
        if (a[1] != 0) {
            func_8011D8C8(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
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
void f_InitializeAnemoneActor(u8 *a)
{
    s32 *t = g_FileTable_s32Array;
    s32 y, r, q; s32 k; s32 v;

    if (f_InitializeMultiPartActorModel(a, 5, t[0x4C / 4], D_80135914_u8Array) != 0) {
        return;
    }
    v = t[0x48 / 4];
    W(a, 0x10) = 0;
    W(a, 0x3C) = v;
    if ((D_800BF9EC >> (a[3] * 2)) & 1) {
        f_StartActorSkeletalAnimation(a, D_80139FE0, 0xA);
        f_SpawnAnemoneBurningDregsEffect(a);
        a[3] |= 0x80;
    } else {
        f_StartActorSkeletalAnimation(a, D_80139FE0, 0);
        if (a[3] != 0) {
            H(a, 0x6E) = 0x7530;
        } else {
            H(a, 0x6E) = 0x1F4;
        }
    }
    a[0] = 1;
    k = 0x50; H(a, 0x80) = k;
    H(a, 0x82) = 0xA0;
    H(a, 0x84) = 0x50;
    H(a, 0x86) = 0x96;
    f_ResolveActorAreaPlanePosition(a);
    func_80048894(a);
    y = g_GroundHeight_u16;
    r = g_GroundYaw;
    q = g_GroundPitch_u16;
    H(a, 0x62) = 0x3C;
    H(a, 0x68) = 0xFF;
    H(a, 0x6C) = 0xFF;
    H(a, 0x54) = 0;
    H(a, 0x60) = 0;
    H(a, 0x64) = 0;
    a[0x5E] = 0;
    a[0x2B] = 0;
    a[0xBF] = 0;
    H(a, 0x66) = 0;
    H(a, 0x72) = 0;
    H(a, 0x74) = 0;
    H(a, 0x32) = y - 0x46;
    H(a, 0x56) = r;
    H(a, 0x58) = q;
    a[4]++;
}

s32 func_8011DBA4(u8 *a);
void f_SetAnemoneAnimationAndTrackedPart();
void func_8011DC4C(u8 *a, s16 k);
void func_8011C854(u8 *a)
{
    s32 v;

    switch (a[6]) {
    case 0:
        if ((s16)func_8011DBA4(a) != 0) {
            f_SetAnemoneAnimationAndTrackedPart(a, 1, 4, 3);
            H(a, 0x40) = 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (H(a, 0x6A) == 1) {
            H(a, 0x40)--;
            if (H(a, 0x40) == 0) {
                f_SetAnemoneAnimationAndTrackedPart(a, 2, 4, 3);
                a[6]++;
            }
        }
        break;
    case 2:
        if (H(a, 0x6A) == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 3, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        v = H(a, 0x6A);
        if (v == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 4, 8, 3);
            func_8011DC4C(a, 2);
            a[5] = v;
            a[6] = 0;
        }
        break;
    }
}

#define QH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define QU(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8011C998(u8 *a) {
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
            QH(a, 0x40) = 0x3C;
        } else if (r < 0xB) {
            QH(a, 0x40) = 0x5A;
        } else {
            QH(a, 0x40) = 0x96;
        }
        QH(a, 0x42) = 0xA;
        QH(a, 0x70) = QH(a, 0x40);
        f_PlaySoundEffect(0x89, 0, 0);
        f_PlaySoundEffect(0x8A, 0, 0);
        a[6]++;
        break;
    case 1:
        f_UpdateAnemoneTargetRelativeAnimation(a, 0);
        if (--QH(a, 0x42) == 0) {
            v.x = QH(*(u8 **)(a + 0xCC), 0x2C) + QH(a, 0x60) * 2;
            v.y = QH(*(u8 **)(a + 0xCC), 0x30) + QH(a, 0x62) * 2;
            v.z = QH(*(u8 **)(a + 0xCC), 0x34) + QH(a, 0x64) * 2;
            k = QU(a, 0x6C) << 9;
            r1 = rand() & 0x3F;
            k -= 0x1F;
            s = k + r1;
            w.y = -rsin(s) >> 4;
            s = rcos(s) >> 8;
            w.x = (rcos(QH(a, 0x56)) * s) >> 8;
            w.z = (-rsin(QH(a, 0x56)) * s) >> 8;
            w.x *= 32;
            w.y *= 32;
            w.z *= 32;
            q = func_80133CAC(1, a, &v, &w);
            if (q != NULL) {
                q[0x5E] = a[0x6C];
            }
            QH(a, 0x42) = 4;
        }
        if (!(QH(a, 0x40) & 0x1F)) {
            f_PlaySoundEffect(0x8A, 0, 0);
        }
        if (--QH(a, 0x40) == 0) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0x12, 4, 3);
            a[6]++;
        }
        break;
    case 2:
        if (QH(a, 0x6A) == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 1, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        k3 = QH(a, 0x6A);
        if (k3 == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0xF, 0xC, 3);
            a[0x5E] = k3;
            func_8011DC4C(a, 5);
            QH(a, 0x40) = QH(a, 0x70) + 0x5A;
            a[6]++;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--QH(a, 0x40) == 0) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0, 0xC, 3);
            func_8011DC4C(a, 2);
            a[0x5E] = 0;
            QH(a, 0x6C) = 0xFF;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
}

s16 f_PullCapturedActorTowardAnemonePart();
void f_SpawnAnemoneBurningDregsEffect(u8 *a);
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
        QH(a, 0x60) = 0;
        QH(a, 0x62) = 0x3C;
        QH(a, 0x64) = 0;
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
        if (QH(a, 0x6A) == 1) {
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
            QH(a, 0x72) = 1;
            if (QH(a, 0x6C) < 3) {
                f_SetAnemoneAnimationAndTrackedPart(a, 0x10, 4, 3);
            } else {
                f_SetAnemoneAnimationAndTrackedPart(a, 0x11, 4, 3);
            }
            QH(a, 0x40) = 4;
            a[6]++;
        }
        break;
    case 4:
        if (QH(a, 0x6A) == 1 && --QH(a, 0x40) == 0) {
            QH(a, 0x40) = 9;
            f_SetAnemoneAnimationAndTrackedPart(a, 0x12, 2, 3);
            a[6]++;
        }
        break;
    case 5:
        if (--QH(a, 0x40) == 0) {
            a[0xBF] = 1;
            QH(a, 0x72) = 0;
            p[4] = 3;
            *(u8 **)(a + 0x10) = NULL;
            f_PlaySoundEffect(8, 0x12, 0);
        }
        if (QH(a, 0x6A) == 1) {
            f_SetAnemoneAnimationAndTrackedPart(a, 0x13, 0, 3);
            a[6]++;
        }
        break;
    case 6:
        if ((one = QH(a, 0x6A)) == 1) {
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
                QH(a, 0x62) = 0x3C;
                QH(a, 0x60) = 0;
                QH(a, 0x64) = 0;
                QH(a, 0x6C) = 0xFF;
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

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 D_8013616C[];
/* Classifies the vertical angle from the Anemone to Tomba or its linked target into animation bands, starts
 * the corresponding blended animation when the band changes, and returns whether a change occurred. */
s32 f_UpdateAnemoneTargetRelativeAnimation(u8 *a, s32 f) {
    u8 *t;
    s16 dx, dz, dy;
    s16 d, e;
    s32 ang;

    if (f == 0) {
        t = g_Tomba;
    } else {
        t = *(u8 **)(a + 0x10);
    }
    dx = U(a, 0x2E) - U(t, 0x2E);
    dz = U(a, 0x36) - U(t, 0x36);
    dy = U(a, 0x32) - U(t, 0x32);
    d = SquareRoot0(dx * dx + dz * dz);
    e = d;
    if (f_TestWrappedAngleSide(H(a, 0x56), -ratan2(dz, dx) & 0xFFF, 1) != 0) {
        e = -d;
    }
    ang = (ratan2(dy, e) + 0x100) & 0xFFF;
    if (ang > 0xC00) {
        ang = 0;
    } else if (ang > 0x900) {
        ang = 0x900;
    }
    ang >>= 9;
    if (H(a, 0x6C) == ang) {
        return 0;
    }
    f_SetAnemoneAnimationAndTrackedPart(a, D_8013616C[ang], 8, 3);
    func_8011DC4C(a, (s16)ang);
    return 1;
}

void func_8011D104(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[0x5E] = 0;
        f_SetAnemoneAnimationAndTrackedPart(a, 9, 0, 3);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, H(a, 0x56), 0) != 0) {
            H(a, 0x48) = -rcos(H(a, 0x56)) >> 4;
            H(a, 0x4C) = rsin(H(a, 0x56)) >> 4;
        } else {
            H(a, 0x48) = rcos(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -rsin(H(a, 0x56)) >> 4;
        }
        H(a, 0x4A) = -0x200;
        H(a, 0x44) = 0x1000;
        a[6]++;
        break;
    case 1:
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W(a, 0x30) += H(a, 0x4A) * H(a, 0x44);
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        f_ResolveActorAreaPlanePosition(a);
        H(a, 0x58) += 0x180;
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x46, 0) != 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(a + 0x2C);
            }
            a[4] = 3;
        } else {
            H(a, 0x4A) += 0x30;
            if (H(a, 0x4A) > 0x1000) {
                H(a, 0x4A) = 0x1000;
            }
        }
        break;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
s32 func_8011D2C4(u8 *a) {
    u8 *e = *(u8 **)(a + 0x10);
    s16 dy, dx, dz;

    if (e != NULL) {
        if (e[0x2B] != 0) {
            *(u8 **)(a + 0x10) = NULL;
            H(a, 0x74) = 0;
            return 0;
        }
    } else {
        H(a, 0x74) = 0;
    }
    switch (H(a, 0x74)) {
    case 0:
        e = func_8011DD38();
        if (e == NULL) {
            return 0;
        }
        *(u8 **)(a + 0x10) = e;
        dy = H(a, 0x32) - (s16)(H(e, 0x32) - 0x46);
        if (H(a, 0x6E) < (u16)dy) {
            goto fail;
        }
        dx = H(a, 0x2E) - H(e, 0x2E);
        dz = H(a, 0x36) - H(e, 0x36);
        if (e[0x46] == 8) {
            if (dx * dx + dz * dz > 40000) {
                goto fail;
            }
            if (dy < 0x385) {
                return 1;
            }
            H(a, 0x74)++;
            goto ret0;
        }
        if (dy < 0x2A9 && f_TestWrappedAngleSide(H(e, 0x56), (s16)-ratan2(dz, dx), 1) != 0) {
            if (dx * dx + dz * dz <= 0x9C400) {
                return 1;
            }
            H(a, 0x74) = 2;
            return 0;
        }
    fail:
        H(a, 0x74) = -1;
        return 0;
    case 1:
        if ((s16)(H(a, 0x32) - (s16)(H(e, 0x32) - 0x46)) >= 0x385) {
            return 0;
        }
        H(a, 0x74) = 0;
        return 1;
    case 2:
        dx = H(a, 0x2E) - H(e, 0x2E);
        dz = H(a, 0x36) - H(e, 0x36);
        if (dx * dx + dz * dz <= 0x9C400) {
            H(a, 0x74) = 0;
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
s16 f_PullCapturedActorTowardAnemonePart(u8 *a)
{
    u8 *c = P(a, 0xCC);
    u8 *b = P(a, 0x10);
    s16 dx = (U(c, 0x2C) + U(a, 0x60)) - U(b, 0x2E);
    s16 dy = (U(c, 0x30) + U(a, 0x62)) - U(b, 0x32);
    s16 dz = (U(c, 0x34) + U(a, 0x64)) - U(b, 0x36);
    s16 d = SquareRoot0(dx * dx + dy * dy + dz * dz);
    s32 vx, vy, vz;

    if (d < 0x33) {
        return 1;
    }
    vx = (dx * 8) / d;
    vy = (dy * 8) / d;
    vz = (dz * 8) / d;
    H(b, 0x2E) += vx;
    H(b, 0x32) += vy;
    H(b, 0x36) += vz;
    H(b, 0x58) = U(P(a, 0xCC), 0xC);
    if (b[3] & 0x80) {
        f_UpdateActorUnscaledModelTransforms(b);
    } else {
        f_UpdateActorScaledOffsetModelTransforms(b);
    }
    if (U(b, 0xB8) > 0xA00) {
        H(b, 0xB8) -= 0x80;
        if (U(b, 0xB8) < 0xA00) {
            H(b, 0xB8) = 0xA00;
        }
        H(b, 0xBA) = U(b, 0xB8);
        H(b, 0xBC) = U(b, 0xB8);
    }
    return 0;
}

void func_8011D754(u8 *a)
{
    u8 *o = P(a, 0x10);
    s32 v;

    v = -rcos(H(P(a, 0xCC), 0xC));
    H(a, 0x62) = (u32)(v * 5) >> 8;
    v = rsin(H(P(a, 0xCC), 0xC));
    H(a, 0x60) = (u32)(v * 5) >> 8;
    H(a, 0x64) = (-rsin(H(a, 0x56)) * H(a, 0x60)) >> 12;
    H(a, 0x60) = (rcos(H(a, 0x56)) * H(a, 0x60)) >> 12;
    H(o, 0x2E) = U(P(a, 0xCC), 0x2C) + H(a, 0x60) * 4;
    H(o, 0x32) = U(P(a, 0xCC), 0x30) + H(a, 0x62) * 2;
    H(o, 0x36) = U(P(a, 0xCC), 0x34) + H(a, 0x64) * 4;
    H(o, 0x58) = U(P(a, 0xCC), 0xC);
    if (o[3] & 0x80) {
        f_UpdateActorUnscaledModelTransforms(o);
    } else {
        f_UpdateActorScaledOffsetModelTransforms(o);
    }
    if (U(o, 0xB8) > 0xA00) {
        H(o, 0xB8) -= 0x80;
        if (U(o, 0xB8) < 0xA00) {
            H(o, 0xB8) = 0xA00;
        }
        H(o, 0xBA) = U(o, 0xB8);
        H(o, 0xBC) = U(o, 0xB8);
    }
}

void func_8011D8C8(u8 *a)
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
void func_8011D9E4(Obj *a, s32 idx)
{
    s16 k = U(a->p38, 4);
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
            U(p, 6) = t[i][0];
            U(p, 0) = t[i][1];
            U(p, 2) = t[i][2];
            U(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 1:
        base = g_FileTableEntry20;
        t = D_8013593C;
        o = (s32 *)(base + 4);
        for (i = 0; i < 5; i++) {
            p = a->parts[i];
            U(p, 6) = t[i][0];
            U(p, 0) = t[i][1];
            U(p, 2) = t[i][2];
            U(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 2:
        base = g_FileTableEntry21;
        t = D_80135964;
        o = (s32 *)(base + 4);
        for (i = 0; i < 3; i++) {
            p = a->parts[i];
            U(p, 6) = t[i][0];
            U(p, 0) = t[i][1];
            U(p, 2) = t[i][2];
            U(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    }
    a->st[idx] = k;
}

s32 func_8011DBA4(u8 *a) {
    s16 dx, dz;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - M2C_FIELD(a, u16 *, 0x2E);
    dz = g_TombaZ_u16 - M2C_FIELD(a, u16 *, 0x36);
    if (dx * dx + dz * dz > 0x64000) {
        return 0;
    }
    return (u16)(M2C_FIELD(a, u16 *, 0x32) - g_TombaY) <= M2C_FIELD(a, s16 *, 0x6E);
}

typedef struct {
    s16 x, y;
} Pair16;
extern Pair16 D_80136174[];
void func_8011DC4C(u8 *a, s16 k) {
    s32 t;

    M2C_FIELD(a, s16 *, 0x60) = D_80136174[k].x;
    M2C_FIELD(a, s16 *, 0x62) = D_80136174[k].y;
    M2C_FIELD(a, s16 *, 0x64) = (-rsin(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x60)) >> 12;
    t = rcos(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x60);
    M2C_FIELD(a, s16 *, 0x6C) = k;
    M2C_FIELD(a, s16 *, 0x60) = t >> 12;
}

void func_8011DCE0(u8 *a) {
    if (a[6] == 0) {
        a[0x5E] = 0;
        f_SetAnemoneAnimationAndTrackedPart(a, 0xF, 2, 3);
        f_AddEvilPigRobePower(0x10);
        a[6]++;
    }
}

u8 *func_8011DD38(void) {
    u8 *p;

    for (p = g_ActiveWorldActors; p != NULL; p = M2C_FIELD(p, u8 **, 0x24)) {
        if ((M2C_FIELD(p, u32 *, 0) & 0xFF00FF) == 1) {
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
void func_8011DD88(ActorDF *a, s32 i) {
    s32 j = i + 1;
    s16 v;

    func_8011D9E4(a, j);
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
    func_8011D9E4(a, i + 1);
    if (a->v[i + 1] != 2) {
        a->v[i] = 0;
        return;
    }
    n = (s16)M2C_FIELD(M2C_FIELD(a, u8 **, 0x38), u16 *, 4) >> 4;
    if (n != a->v[i]) {
        f_SetActorPartModel(M2C_FIELD(a, u8 **, 0xC8), 0x15, n);
        a->v[i] = n;
    }
}

s16 func_8011DF24(ActorDF *a, s32 i) {
    s32 r = f_AdvanceActorSkeletalAnimation();
    s32 j = i + 1;
    s16 v;

    func_8011D9E4(a, j);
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
void f_SpawnAnemoneBurningDregsEffect(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x201, a + 0x2C, 0);

    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        M2C_FIELD(a, u8 **, 0x10) = p;
        p[7] = 0;
        M2C_FIELD(p, s16 *, 0x2E) -= 0x30;
    }
}

/* Retires the anemone's linked actor, emits the completion effect, advances indexed anemone progress, and
 * retires the actor. */
void f_CompleteAnemoneCapture(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    if (p != NULL) {
        p[4] = 3;
        M2C_FIELD(a, u8 **, 0x10) = NULL;
    }
    f_SpawnAnemoneCaptureQuestPickup(a);
    f_SpawnTransientEffectAtFixedPosition(0x24, a + 0x2C, -10);
    g_GameState.pad1[0x17B] += 1 << ((a[3] & 0x7F) * 2);
    a[4] = 3;
}

extern u8 D_80135724[];
void func_8011E324(AreaPartsOwner *a);
void func_8011EB00(u8 *a);
void f_UpdatePipeAreaTrolleyNpcActor(u8 *a);
void func_8011E0C0(u8 *a)
{
    s32 *g = g_FileTable_s32Array;
    s32 k;
    s32 m;

    W(a, 0x3C) = g[0xE];
    k = 0xF;
    if (a[3] & 0x20) {
        k = 0x10;
    }
    if (a[3] & 0x40) {
        m = f_InitializeMultiPartActorModel(a, k, g[0x19], D_80135724);
    } else {
        m = f_InitializeMultiPartActorModel(a, k, g[0x18], D_80135724);
    }
    if (m == 0) {
        a[0xB] = 0x40;
        a[0] = 9;
        H(a, 0x80) = 0xAA;
        H(a, 0x82) = 0x154;
        H(a, 0x84) = 0xC0;
        H(a, 0x58) = 0;
        H(a, 0x54) = 0;
        H(a, 0x86) = 0x160;
        a[0x2B] = 0;
        a[0x29] = 0;
    }
    H(a, 0x56) = 0;
    switch (a[3] & 0x1F) {
    case 0:
        *(void **)(a + 0x1C) = func_8011E324;
        break;
    case 6:
        *(void **)(a + 0x1C) = f_UpdatePipeAreaTrolleyNpcActor;
        break;
    case 10:
        *(void **)(a + 0x1C) = func_8011EB00;
        break;
    }
}

extern M2C_UNK D_8013618C;
extern M2C_UNK D_801361B4;
extern M2C_UNK D_801393C0;
void func_8011E1D4(void *arg0) {
    M2C_UNK *var_a2;
    u8 temp_v1;

    if (f_TestAndQueueActorForRender() != 0) {
        temp_v1 = M2C_FIELD(arg0, u8 *, 5);
        switch (temp_v1) {                          /* irregular */
        case 0:
            if (M2C_FIELD(arg0, u8 *, 0x2B) == 3) {
                f_BeginScriptedInteractionAudio(1, 1);
                f_ConfigureScriptActorConversation(1, 0, 0x9A);
                if (g_GameState.pad1[0x247] != 0) {
                    var_a2 = &D_8013618C;
                    if (g_GameState.pad1[0x4C] != 0xFF) {
                        M2C_FIELD(arg0, s8 *, 0x7A) = 0x11;
                    } else if (!(M2C_FIELD(&g_GameState, u16 *, 0x5E6) & 4)) {
                        M2C_FIELD(arg0, s8 *, 0x7A) = 0x12;
                    } else {
                        M2C_FIELD(arg0, s8 *, 0x7A) = 0x13;
                    }
                } else if (g_GameState.pad1[0x4C] != 0) {
                    var_a2 = &D_8013618C;
                    M2C_FIELD(arg0, s8 *, 0x7A) = 0x10;
                } else {
                    var_a2 = &D_801361B4;
                }
                f_InitializeActorScript(arg0, &D_801393C0, var_a2);
                M2C_FIELD(arg0, u8 *, 0x70) = 2U;
                M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
            }
            f_AdvanceActorSkeletalAnimation(arg0);
            return;
        case 1:
            if (M2C_FIELD(arg0, u8 *, 0x70) == 0xFF) {
                M2C_FIELD(arg0, u8 *, 5) = 0U;
            }
            f_RunActorScriptInterpreter(arg0);
            f_AdvanceActorAnimationAndStoreCompletion(arg0);
            break;
        }
    }
}

void func_8011E324(AreaPartsOwner *a) {
    switch (a->pad[4]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x56) = 0x400;
        a->pad[0x7B] = 1;
        f_SetActorPartModel(a->parts[a->pad[9] - 1], 0x1A, 4);
        f_StartActorSkeletalAnimation(a, D_801393C0_u8Array, 1);
        a->pad[0x2B] = 0;
        a->pad[4]++;
    case 1:
        func_8011E1D4(a);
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
void func_8011E9E8(u8 *a);
void func_8011EA60(u8 *a);
/* Lifecycle wrapper for the trolley NPC. Selects scripts and behavior from ticket, light-alloy, Quick the
 * Trolley, Turbo Trolley, and cutscene progress. */
void f_UpdatePipeAreaTrolleyNpcActor(u8 *a)
{
    u8 *g;
    u32 k;

    switch (a[4]) {
    case 0:
        g = (u8 *)&g_GameState;
        k = g[0x18B];
        if (k >= 3) {
            if (g[0x99] == 0xFF) {
                a[0x5E] = 5;
            } else if (g[0x99] != 0) {
                if (k == 4) {
                    a[0x5E] = k;
                } else {
                    a[0x5E] = 3;
                }
            } else if (g[0x97] == 0xFF) {
                a[0x5E] = 2;
            } else if (k == 4) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 0;
            }
            if (a[0x5E] == 5) {
                f_InitializeActorScript(a, D_801393C0_u8Array, D_800A3E58);
            } else {
                f_InitializeActorScript(a, D_801393C0_u8Array, D_801363D4);
            }
            a[5] = 3;
        } else {
            if (g[0x99] == 0xFF) {
                a[0x5E] = 6;
            } else if (g[0x97] == 0xFF) {
                if (g[0x2A5] == 0) {
                    a[0x5E] = 2;
                } else if (g[0x98] == 0xFF) {
                    if (g[0x99] != 0) {
                        a[0x5E] = 3;
                    } else {
                        a[0x5E] = 4;
                    }
                } else {
                    a[0x5E] = 5;
                }
            } else if (g[0x96] == 0xFF) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 0;
            }
            f_InitializeActorScript(a, D_801393C0_u8Array, D_800A3D40);
        }
        f_SetActorAnimation(a, 0, 0);
        M2C_FIELD(a, s16 *, 0x56) = 0x800;
        a[4]++;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[5]) {
        case 0:
            f_RunActorScriptInterpreter(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            func_8011E9E8(a);
            break;
        case 1:
            f_RunActorScriptInterpreter(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            func_8011EA60(a);
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            func_8011E6D0(a);
            break;
        case 3:
            func_8011E804(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_801365B4[];
extern u8 *D_80136798[];
extern u8 *D_801367B4[];
void func_8011E6D0(u8 *a)
{
    u8 *g;

    if (a[0x71] == 0xFF) {
        switch (a[6]) {
        case 0:
            if (a[0x5E] == 0) {
                g = (u8 *)&g_GameState;
                if (g[0x96] == 0xFF) {
                    a[0x5E]++;
                } else if (g[0x28A] != 0) {
                    f_LoadActorScript(a, D_801365B4);
                    a[0x70] = 1;
                    break;
                } else {
                    f_LoadActorScript(a, D_800A3E58);
                    a[0x70] = 1;
                }
            }
            a[5] = 0;
            break;
        case 1:
            f_LoadActorScript(a, D_80136798[a[0x5E]]);
            a[0x70] = 1;
            a[6]++;
            break;
        case 2:
            f_LoadActorScript(a, D_801367B4[a[0x5E]]);
            a[0x70] = 1;
            a[6] = 0;
            break;
        }
    }
}

extern s32 D_80136584[];
extern s32 D_80136598[];
extern u8 D_801365AC[];
/* Updates the trolley NPC's progression-sensitive dialogue and moves between scripted trolley phases when
 * each script finishes. */
void func_8011E804(u8 *a)
{
    u8 *g;

    f_AdvanceActorAnimationAndStoreCompletion(a);
    switch (a[6]) {
    case 0:
        if (g_TombaZ_s16 < 0x4011) {
            a[0x70] = 1;
            if (a[0x5E] == 5) {
                a[6] = 2;
                break;
            }
            if (a[0x5E] == 1 || a[0x5E] == 4) {
                f_BeginScriptedInteractionAudio(1, 3);
            }
            a[6]++;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x71] == 0xFF) {
            f_LoadActorScript(a, D_80136584[a[0x5E]]);
            a[0x70] = 1;
            a[6] = D_801365AC[a[0x5E]];
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x71] == 0xFF) {
            g = (u8 *)&g_GameState;
            if (g[0x99] == 0xFF) {
                a[0x5E] = 6;
            } else if (g[0x97] == 0xFF) {
                if (g[0x98] == 0xFF) {
                    a[0x5E] = 3;
                } else {
                    a[0x5E] = 5;
                }
            } else {
                a[0x5E] = 1;
            }
            a[5] = 0;
            D_800BF9FB_u8 = 2;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x71] == 0xFF) {
            f_LoadActorScript(a, D_80136598[a[0x5E]]);
            a[0x70] = 1;
            a[6] = 2;
        }
        break;
    }
}

void func_8011E9E8(u8 *a) {
    if (a[0x2B] == 3) {
        f_LoadActorScript(a, D_800A3D40);
        a[0x70] = 1;
        if (a[0x5E] == 4 || a[0x5E] == 6) {
            f_BeginScriptedInteractionAudio(1, 3);
        } else {
            f_BeginScriptedInteractionAudio(1, 1);
        }
        a[5] = 1;
    }
}

extern void *D_8013677C[];
extern u8 D_801367D0[];
void func_8011EA60(u8 *a) {
    if (a[0x71] == 0xFF) {
        f_SetActorAnimationIfChanged(a, 5, 4);
        f_LoadActorScript(a, D_8013677C[a[0x5E]]);
        a[0x70] = 1;
        a[5] = 2;
        a[6] = D_801367D0[a[0x5E]];
    }
}

s32 func_8011EAE4(void *arg0) {
    M2C_FIELD(arg0, s8 *, 5) = 2;
    M2C_FIELD(arg0, s8 *, 6) = 2;
    M2C_FIELD(arg0, s8 *, 0x5E) = 4;
    return 1;
}

extern u8 D_800A3D70[];
extern u8 D_801367D8[];
void func_8011EB00(u8 *a)
{
    s32 i;

    switch (a[4]) {
    case 0:
        i = a[9] - 1;
        f_SetActorPartModel(*(u8 **)(a + (i << 2) + 0xC0), 0x1A, 3);
        f_InitializeActorScript(a, D_801393C0_u8Array, D_800A3D70);
        a[0x7B] = 1;
        f_SetActorAnimation(a, 1, 0);
        a[0x2A] = 0x10;
        M2C_FIELD(a, s16 *, 0x2E) = 0x35E8;
        M2C_FIELD(a, s16 *, 0x32) = -0x1803;
        M2C_FIELD(a, s16 *, 0x36) = 0x3B60;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            switch (a[5]) {
            case 0:
                if (a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_800A3D70);
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5]++;
                }
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    switch (a[6]) {
                    case 0:
                        f_LoadActorScript(a, D_801367D8);
                        a[0x70] = 2;
                        a[6]++;
                        break;
                    case 1:
                        a[5] = 0;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(a);
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s8 g_TombaZ_s8Array[];
extern s8 g_TombaZone_s8Array[];
extern M2C_UNK D_80136808;
extern M2C_UNK D_8013687C;
/* Handles Gran's Pull and Open interaction and first bridge-cutscene dialogue before returning to the ambient
 * interaction state. */
void f_UpdateGranPullAndOpenDialogue(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_TestAndQueueActorForRender(arg0);
        if (g_EventPullAndOpen != 0) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
        } else if ((M2C_FIELD(arg0, u8 *, 1) != 0) && (*((u8 *)g_TombaZone_s8Array) == 0x10) && (*((s16 *)g_TombaZ_s8Array) >= 0x399E) && (f_TryPrepareTombaForInteraction() != 0)) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(arg0, &D_8013687C);
            M2C_FIELD(arg0, u8 *, 0x70) = 2U;
            M2C_FIELD(arg0, u8 *, 5) = 2U;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(arg0);
        if (g_GameState.pad1[0x4E] == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 0U;
            M2C_FIELD(arg0, s8 *, 0xBF) = 1;
        } else if ((M2C_FIELD(arg0, u8 *, 1) != 0) && (M2C_FIELD(arg0, u8 *, 0x2B) == 3)) {
            f_BeginScriptedInteractionAudio(1, 1);
            if (g_GameState.pad1[0x17F] & 1) {
                M2C_FIELD(arg0, s8 *, 0x7A) = 1;
            } else {
                g_GameState.pad1[0x17F] |= 1;
                M2C_FIELD(arg0, s8 *, 0x7A) = 0;
            }
            f_LoadActorScript(arg0, &D_80136808);
            M2C_FIELD(arg0, u8 *, 0x70) = 2U;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        break;
    case 2:
        if (M2C_FIELD(arg0, u8 *, 0x70) == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
        }
        M2C_FIELD(arg0, u8 *, 1) = 1U;
        f_QueueClass2Or9ActorForRender(arg0);
        break;
    }
    f_RunActorScriptInterpreter(arg0);
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
}

extern u8 g_EventRemoveAllTheCappers;
extern u8 D_8013694C[];
extern u8 D_80136974[];
extern u8 D_801369BC[];
extern u8 D_80136A1C[];
/* Runs Gran's end-of-Pipe-Area interaction around the Remove All the Cappers event and records the completed
 * cutscene branch. */
void f_UpdateGranRemoveCappersDialogue(u8 *a) {
    u8 *p;
    u8 k;

    switch (a[5]) {
    case 0:
        *(u8 **)(a + 0x14) = func_8012B654(a, 0);
        a[5]++;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0 && g_TombaZone == 0x10 && g_TombaZ >= 0x3A34 && f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_8013694C);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, D_80136974);
            a[0x70] = 2;
            a[5]++;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 3:
        k = a[0x70];
        if (k == 0xFF) {
            if (g_EventRemoveAllTheCappers == k) {
                a[0] = 2;
                f_LoadActorScript(a, D_801369BC);
            } else {
                f_LoadActorScript(a, D_80136A1C);
            }
            a[0x70] = 2;
            a[5]++;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 4:
        k = a[0x70];
        if (k == 0xFF) {
            p = *(u8 **)(a + 0x14);
            if (p != NULL) {
                p[4] = 3;
            }
            if (g_GameState.pad1[0x4D] == k) {
                a[0] = 2;
                a[4] = 3;
                g_GameState.pad1[0x190] |= 2;
            } else {
                a[5] = 0;
                a[0xBF] = 2;
            }
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013690C[];
extern u8 D_80136A54[];
extern u8 D_80136A7C[];
/* Runs Gran's alternate post-Pipe-Area dialogue branch and records completion of the end-of-area cutscene. */
void f_UpdateGranPostPipeAreaDialogue(u8 *a) {
    u8 *p;

    switch (a[5]) {
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            *(u8 **)(a + 0x14) = func_8012B654(a, 0);
            a[5] = 2;
        }
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_ConfigureScriptActorConversation(1, 0, 0x9A);
            f_LoadActorScript(a, D_80136A54);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            a[5]--;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0 && g_TombaZone == 0x10 && g_TombaZ >= 0x3A34 && f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_8013690C);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 3:
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, D_80136A7C);
            a[0x70] = 2;
            a[5]++;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 4:
        if (a[0x70] == 0xFF) {
            p = *(u8 **)(a + 0x14);
            if (p != NULL) {
                p[4] = 3;
            }
            a[4] = 3;
            g_GameState.pad1[0x190] |= 2;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_800A3E38[];
extern u8 D_800BFADF;
extern u8 D_80136B58[];
extern u8 D_80136BA8[];
extern u8 D_80136BF8[];
extern u8 D_80136C08[];
void func_8011F2A4(u8 *a) {
    GameState *g;

    switch (a[5]) {
    case 0:
        if (g_TombaZone == 0xA && g_TombaX >= 0x4B64 && f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_80136B58);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            g = &g_GameState;
            if (g->pad1[0x189] == 0x15) {
                g->pad1[0x189] = 0x16;
                f_LoadActorScript(a, D_80136BA8);
                a[5] = 2;
            } else if (g->itemCounts[0x2B] == 0) {
                f_LoadActorScript(a, D_80136BF8);
                a[5] = 3;
            } else {
                f_LoadActorScript(a, D_80136C08);
                a[5] = 4;
            }
            a[0x70] = 2;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            if (D_800BFADF == 0) {
                f_LoadActorScript(a, D_800A3E38);
                a[5] = 3;
            } else {
                f_LoadActorScript(a, D_80136C08);
                a[5] = 4;
            }
            a[0x70] = 2;
        }
        break;
    case 3:
        if (a[0x70] == 0xFF && (g_TombaZone != 0xA || g_TombaX < 0x4B64)) {
            a[5] = 0;
        }
        break;
    case 4:
        if (a[0x70] == 0xFF) {
            a[5] = 0;
            a[0xBF] = 1;
        }
        break;
    }
    if (a[5] == 0) {
        f_TestAndQueueActorForRender(a);
    } else {
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
    }
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

#define FH(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_80136CE0[];
extern u8 D_80136DA0[];
extern s32 g_CurrentScriptActor_s8Array;
void func_8011F4B8(u8 *a) {
    u8 *p;
    s32 s = a[5];
    s32 t;

    switch (s) {
    case 0:
        if (D_800BF9FA == 0x19) {
            f_LoadActorScript(a, D_80136CE0);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, D_80136DA0);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        p = *(u8 **)(a + 0x14);
        if (p == NULL) {
            break;
        }
        switch (a[6]) {
        case 0:
            if (FH(a, 0x2E) < 0x4877) {
                FH(p, 0x60) = 0;
                p[5] = 1;
                FH(p, 0x48) = FH(p, 0x2E);
                FH(p, 0x4A) = FH(p, 0x32);
                a[6]++;
            }
            break;
        case 1:
            if ((FH(p, 0x4A) += 0x1E) >= -0x1B8C) {
                FH(p, 0x4A) = -0x1B8C;
                FH(p, 0x4C) = 0;
                f_PlaySoundEffectWithPitchOffset(0x98, 0);
                a[6]++;
            }
            break;
        case 2:
            FH(p, 0x4A) = -0x1B8C;
            if (!(++FH(p, 0x4C) & 7)) {
                FH(p, 0x4C) = 0;
                a[6]++;
            } else {
                FH(p, 0x4A) -= rand() & 7;
            }
            break;
        case 3:
            FH(p, 0x4C) += 0x20;
            if ((FH(p, 0x58) += FH(p, 0x4C)) >= 0x400) {
                f_PlaySoundEffectWithPitchOffset(0x98, 0);
                f_StartTombaScriptedAnimation(g_Tomba, 0x80B4, 4);
                f_SetActorAnimationIfChanged(g_CurrentScriptActor_s8Array, 4, 4);
                FH(p, 0x58) = 0x400;
                a[6]++;
            }
            break;
        case 4:
            FH(p, 0x4A) = -0x1B8C;
            if (!(++FH(p, 0x4C) & 7)) {
                g_SpawnedPickup = p;
                a[5]++;
            } else {
                FH(p, 0x4A) -= rand() & 7;
            }
            break;
        }
        FH(p, 0x2E) = FH(p, 0x48) + ((rsin(FH(p, 0x58)) * 0xC0) >> 12);
        t = ((rcos(FH(p, 0x58)) * 0xC0) >> 12) - 0xC0;
        FH(p, 0x32) = FH(p, 0x4A) - t;
        break;
    case 3:
        if (a[0x70] == 0xFF) {
            a[4] = s;
        }
        break;
    }
    a[1] = 1;
    f_QueueClass2Or9ActorForRender(a);
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_801357A4[];
extern u8 D_800A3CD0[];
u8 *f_SpawnAreaLinkedItemPickupActor();
u8 *func_8012C2B4(void);
/* Main Gran lifecycle wrapper for the Pull and Open, Remove All the Cappers, and later Pipe Area conversation
 * variants. */
void f_UpdatePipeAreaGranActor(u8 *a)
{
    u8 *g;
    u8 *q;
    u8 *p;
    s32 t;
    s32 k;
    GameState *gs;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        W(a, 0x3C) = W(g, 0x38);
        if (f_InitializeMultiPartActorModel(a, 0xF, W(g, 0x58), D_801357A4) != 0) {
            break;
        }
        q = D_801393C0_u8Array;
        a[0xB] = 0x40;
        H(a, 0x80) = 0xA0;
        H(a, 0x82) = 0x140;
        H(a, 0x84) = 0xE0;
        H(a, 0x58) = 0;
        H(a, 0x56) = 0;
        H(a, 0x54) = 0;
        H(a, 0x86) = 0x180;
        a[0x2B] = 0;
        a[0x29] = 0;
        f_InitializeActorScript(a, q, D_800A3CD0);
        switch (t = a[3]) {
        case 0:
            a[0] = 9;
            a[0x2A] = 0x10;
            H(a, 0x2E) = 0x35E8;
            H(a, 0x32) = -0x1803;
            H(a, 0x36) = 0x3B60;
            k = 2;
            a[0x7B] = k;
            f_StartActorSkeletalAnimation(a, q, k);
            gs = &g_GameState;
            if (gs->pad1[0x4E] != 0xFF) {
                a[0xBF] = 0;
            } else if (gs->pad1[0x50] == 0) {
                a[0xBF] = 1;
            } else if (!(gs->pad1[0x190] & 2)) {
                a[0xBF] = k;
            } else {
                a[4] = 3;
            }
            break;
        case 3:
            p = f_SpawnAreaLinkedItemPickupActor(a, 0x2C);
            W(a, 0x14) = (s32)p;
            if (p != NULL) {
                p[0xBE] = 0;
                H(p, 0x60) = -0x80;
                p[0x5E] = t;
                p[0x5F] |= 1;
            }
            if (D_800BF9FA != 0x18) {
                H(a, 0x2E) = 0x4F59;
                a[0xBF] = 0;
            } else {
                func_80115D84(a);
                ((u8 * (*)())func_8012C2B4)(a);
                H(a, 0x2E) = 0x526C;
                a[0xBF] = 1;
            }
            a[0] = 2;
            a[0x2A] = 0xA;
            H(a, 0x32) = -0x1B0C;
            H(a, 0x36) = 0x2340;
            H(a, 0x56) = 0x800;
            a[0x7B] = 0;
            f_StartActorSkeletalAnimation(a, D_801393C0_u8Array, 0);
            break;
        }
        a[5] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            switch (a[0xBF]) {
            case 0:
                f_UpdateGranPullAndOpenDialogue(a);
                break;
            case 1:
                f_UpdateGranRemoveCappersDialogue(a);
                break;
            case 2:
                f_UpdateGranPostPipeAreaDialogue(a);
                break;
            }
            break;
        case 3:
            switch (a[0xBF]) {
            case 0:
                func_8011F2A4(a);
                break;
            case 1:
                func_8011F4B8(a);
                break;
            }
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 *func_8011FB2C(s32 a, s32 b) {
    u8 *p = f_AllocateActorRecordByType(3, 9, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 22;
    p[0x3] = b;
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaGranActor;
    return p;
}

extern u8 g_TombaCutsceneControl;
extern s8 D_800BF9FA_s8;
s32 func_8011FB80(u8 *a) {
    switch (a[0x78]) {
    case 0:
        f_RemoveItemWithMessage(0x2B, 1);
        f_StartTombaScriptedAnimation(g_Tomba, 0x72, 4);
        func_80115D84(a);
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

u8 *func_8012C2B4(void);
s32 func_8011FC88(u8 *a) {
    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0x72, 4);
        ((void (*)(u8 *))func_8012C2B4)(a);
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
void f_HandleThirstyMinerInteraction(u8 *a)
{
    s8 hit;
    u8 *g;
    u8 *n;
    s32 r;
    s32 v;
    u8 *g2;

    hit = 0;
    switch (a[0x2B]) {
    case 2:
        if (g_Tomba_appearanceFlags & 0x8200) {
            return;
        }
        g = g_SceneState_u8Array;
        if (g[2] == 1) {
            if (g[3] == 0x63 || g[3] == 0x65 || g[3] == 0x62) {
                hit = 1;
                a[0x5E] = 3;
                H(a, 0x80) = 0x50;
                H(a, 0x82) = 0xA0;
            } else if (g[3] == 0x64) {
                hit = 1;
                a[0x5E] = 2;
                a[0xBF] = 0;
            }
        }
        r = hit;
        if (!r) {
            return;
        }
        g2 = g_SceneState_u8Array;
        g_Tomba_zInt = 0x26AC;
        n = f_SpawnAreaLinkedItemPickupActor(a, g2[3]);
        P(g2, 0x3C) = n;
        if (n != NULL) {
            if (a[0x5E] == 2) {
                P(a, 0x14) = n;
            }
            n[0x5E] = 0;
            H(P(n, 0xC0), 2) += 0x30;
        }
    case 3:
        if (a[0x5E] & 2) {
            f_LoadActorScript(a, D_80137134);
        } else {
            f_LoadActorScript(a, D_80137124);
        }
        a[0x70] = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        a[5] = 1;
        break;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
u8 *f_SpawnScriptedPresentationActor();
s32 func_8011FEF8(u8 *a) {
    u8 *t = g_SpawnedPickup;
    u8 *e;
    u8 *c;
    s16 s;
    s32 k;

    switch (a[0x78]) {
    case 0:
        a[0x7A] = 1;
        *(u8 **)(a + 0x10) = f_SpawnScriptedPresentationActor(6, 1, 0);
        H(a, 0x4A) = -0x4000;
        H(a, 0x50) = 0x400;
        a[0xBF] = 0xFF;
        a[0x78]++;
        break;
    case 1:
        if ((H(a, 0x4A) += H(a, 0x50)) >= 0x4000) {
            H(a, 0x4A) = 0x4000;
            a[0x78]++;
        }
    case 2:
        if (t == NULL) {
            return 0;
        }
        W(t, 0x30) += H(a, 0x4A) << 8;
        __asm__ volatile("");
        k = g_FrameCounter;
        H(t, 0x54) += 0x188;
        if (k & 1) {
            e = f_SpawnTransientEffectAtFixedPosition(8, t + 0x2C, -0xA);
            if (e != NULL) {
                e[0x28] |= 0x80;
                H(e, 0x2E) += 0x30;
                s = rcos(H(t, 0x54)) >> 6;
                H(e, 0x2E) -= s + (s >> 1);
                s = rsin(H(t, 0x54)) >> 6;
                H(e, 0x30) -= s + (s >> 1);
            }
        }
        if (H(t, 0x32) < -0x1770) {
            return 0;
        }
        H(t, 0x32) = -0x1770;
        e = f_SpawnTransientEffect(0x20, 0);
        if (e != NULL) {
            e[0x28] |= 0x80;
            H(e, 0x50) = H(t, 0x2E);
            e += 0x50;
            H(e, 8) = H(t, 0x2E);
            H(e, 2) = H(t, 0x32) + 0x30;
            s = rcos(H(t, 0x54)) >> 6;
            H(e, 2) -= s + (s >> 1);
            H(e, 0xA) = H(e, 2) + 0x64;
            H(e, 4) = H(t, 0x36);
            s = rsin(H(t, 0x54)) >> 6;
            H(e, 4) -= s + (s >> 1);
            H(e, 0xC) = H(e, 4) - 0x190;
            f_PlaySoundEffect(7, 0, 0);
        }
        f_SetActorPartModel(*(u8 **)(t + 0xC0), 1, 0);
        H(a, 0x40) = 0;
        a[0x78]++;
        break;
    case 3:
        if (++H(a, 0x40) < 0x14) {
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
void f_UpdateThirstyMinerLinkedItemEffects(u8 *a) {
    u8 *p = FP(a, 0x14);
    u8 *e;
    s16 v;

    if (p != NULL && !(g_FrameCounter & 0xF)) {
        e = f_SpawnTransientEffectAtFixedPosition(0x204, p + 0x2C, -0xA);
        if (e != NULL) {
            e[0x28] |= 0x80;
            F16(e, 0x2E) += 0x30;
            v = rcos(F16(p, 0x54)) >> 6;
            F16(e, 0x2E) -= v + (v >> 1);
            F16(e, 0x2E) -= (a[0xBF] >> 4) & rand();
            v = rsin(F16(p, 0x54)) >> 6;
            F16(e, 0x30) -= v + (v >> 1);
            F16(e, 0x30) -= a[0xBF] & rand();
        }
    }
}

void f_InitializeThirstyMinerActor(u8 *a);
void f_AdvanceThirstyMinerResponseScript(u8 *a);
void f_ReturnThirstyMinerToIdleScript(u8 *a);
/* Main thirsty-miner lifecycle wrapper. Dispatches item acceptance, response-script transitions, linked-item
 * effects, animation, rendering, and cleanup. */
void f_UpdateThirstyMinerActor(u8 *a) {
    switch (a[4]) {
    case 0:
        f_InitializeThirstyMinerActor(a);
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        switch (a[5]) {
        case 0:
            f_HandleThirstyMinerInteraction(a);
            break;
        case 1:
            f_AdvanceThirstyMinerResponseScript(a);
            break;
        case 2:
            f_ReturnThirstyMinerToIdleScript(a);
            break;
        }
        f_UpdateThirstyMinerLinkedItemEffects(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8013581C[];
extern u8 g_EventImThirsty_u8;
/* Initializes the thirsty miner model, interaction bounds, script state, and idle animation according to the
 * I'm Thirsty event state. */
void f_InitializeThirstyMinerActor(u8 *a) {
    u8 *g = g_FileTable_u8Array;

    M2C_FIELD(a, s32 *, 0x3C) = M2C_FIELD(g, s32 *, 0x38);
    if (f_InitializeMultiPartActorModel(a, 0xF, M2C_FIELD(g, s32 *, 0x3C), D_8013581C) != 0) {
        return;
    }
    f_InitializeActorScript(a, D_801393C0_u8Array, D_80137124);
    if (g_EventImThirsty_u8 == 0xFF) {
        a[0x5E] = 1;
        f_SetActorAnimation(a, 0, 0);
    } else {
        a[0x5E] = 0;
        f_SetActorAnimation(a, 0xD, 0);
    }
    M2C_FIELD(a, s16 *, 0x56) = 0x800;
    a[0] = 9;
    M2C_FIELD(a, s16 *, 0x80) = 0xB4;
    M2C_FIELD(a, s16 *, 0x82) = 0x168;
    M2C_FIELD(a, s16 *, 0x84) = 0x78;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    a[0xB] = 0;
    M2C_FIELD(a, s16 *, 0x86) = 0xF0;
    a[0x2B] = 0;
    a[0x29] = 0;
    M2C_FIELD(a, s32 *, 0x14) = 0;
    a[4]++;
}

extern void *D_80137114[];
/* After the first interaction script finishes, loads the response selected by the accepted-item mode and
 * advances the miner to the final response phase. */
void f_AdvanceThirstyMinerResponseScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_80137114[a[0x5E]]);
        a[5] = 2;
        a[0x70] = 1;
    }
}

extern u8 D_800A3E28[];
/* Returns the thirsty miner from a completed response to the appropriate idle script and normal interaction
 * phase. */
void f_ReturnThirstyMinerToIdleScript(u8 *a) {
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0 ... 1:
            f_LoadActorScript(a, D_800A3E38);
            break;
        case 2 ... 3:
            a[0x5E] -= 2;
            f_LoadActorScript(a, D_800A3E28);
            break;
        }
        a[0x70] = 1;
        a[5] = 0;
    }
}

s32 func_801205E4(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        H(a, 0x40) = 8;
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
        H(a, 0x40)++;
        if (H(a, 0x40) < 0x10) {
            return 0;
        }
        if (!(a[0x5E] & 1) && g_SpawnedPickup != 0) {
            f_SetActorPartModel(P(g_SpawnedPickup, 0xC0), 1, 0);
        }
        return 1;
    default:
        return 0;
    }
    return 0;
}

s32 func_801206D8(u8 *a)
{
    u8 *p;

    switch (a[0x78]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 0xD, 8);
        p = g_SpawnedPickup;
        if (p != 0) {
            p[0x5E] = 2;
            H(p, 0x54) = 0;
            p[5] = 0;
            H(p, 0x60) = 0x30;
        }
        a[0x78]++;
        break;
    case 1:
        if (a[0x79] != 2) {
            f_SetActorAnimationIfChanged(a, 0xE, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if (a[0x79] != 2) {
            f_SetActorAnimationIfChanged(a, 0x11, 2);
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] != 2) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_801207DC(void) {
    if (M2C_FIELD(g_SpawnedPickup, s16 *, 0x68) == 0x62) {
        return 3;
    }
    return 2;
}

extern u8 D_80137214_u8Array[];
s32 func_80120804(u8 *a)
{
    u8 *t = D_80137214_u8Array;
    u8 *l = t + H(a, 0x74) * 6;
    s32 v;
    s32 w;

    if (l[4] == 0) {
        v = H(a, 0x2E);
        if (v < H(l, 0)) {
            H(a, 0x2E) = U(l, 0);
            return 1;
        }
        if (H(l, 2) < v) {
            H(a, 0x2E) = U(l, 2);
            return 1;
        }
    } else {
        w = H(a, 0x36);
        if (w < H(l, 0)) {
            H(a, 0x36) = U(l, 0);
            return 1;
        }
        if (H(l, 2) < w) {
            H(a, 0x36) = U(l, 2);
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
void func_801208B4(u8 *a)
{
    V3_08b4 *v1, *v2, *v3, *v4;
    V3_08b4 *t1, *t2, *t3, *t4;
    s16 i;
    s32 k;

    switch (a[3]) {
    case 0:
        t1 = D_80137174;
        v1 = &t1[(U(a, 0xE) & 0xE) >> 1];
        H(W(a, 0xC0), 0x38) = v1->x;
        H(W(a, 0xC0), 0x3A) = v1->y;
        H(W(a, 0xC0), 0x3C) = v1->z;
        H(a, 0x84) = 0x3C;
        H(a, 0x86) = 0x3C;
        H(a, 0xE)++;
        break;
    case 1:
        i = H(a, 0xE) >> 2;
        if (i >= 4) {
            i = 4;
        }
        t2 = D_801371D4;
        v2 = &t2[i];
        H(W(a, 0xC0), 0x38) = v2->x;
        H(W(a, 0xC0), 0x3A) = v2->y;
        H(W(a, 0xC0), 0x3C) = v2->z;
        H(a, 0xE)++;
        if (a[0x5E] == 1) {
            H(a, 0x84) = H(a, 0xE) * 26 + 0x3C;
            H(a, 0x86) = H(a, 0xE) * 26 + 0x3C;
        } else {
            H(a, 0x84) = H(a, 0xE) * 6 + 0x3C;
            H(a, 0x86) = H(a, 0xE) * 6 + 0x3C;
        }
        if (H(a, 0xE) >= 0x14) {
            a[3] = 2;
            H(a, 0xE) = 0;
            if (a[0x5E] == 1) {
                H(a, 0x84) = 0x244;
                H(a, 0x86) = 0x244;
            } else {
                H(a, 0x84) = 0xB4;
                H(a, 0x86) = 0xB4;
            }
        }
        break;
    case 2:
        t3 = D_801371A4;
        v3 = &t3[(U(a, 0xE) & 0xE) >> 1];
        H(W(a, 0xC0), 0x38) = v3->x;
        H(W(a, 0xC0), 0x3A) = v3->y;
        H(W(a, 0xC0), 0x3C) = v3->z;
        H(a, 0xE)++;
        if (a[0x5E] == 1) {
            k = 0x244;
            H(a, 0x84) = k;
            H(a, 0x86) = k;
        } else {
            H(a, 0x84) = 0xB4;
            H(a, 0x86) = 0xB4;
        }
        break;
    case 3:
        i = H(a, 0xE) >> 2;
        if (i >= 4) {
            i = 4;
        }
        t4 = D_801371F4;
        v4 = &t4[i];
        H(W(a, 0xC0), 0x38) = v4->x;
        H(W(a, 0xC0), 0x3A) = v4->y;
        H(W(a, 0xC0), 0x3C) = v4->z;
        H(a, 0xE)++;
        if (a[0x5E] == 1) {
            H(a, 0x84) = 0x244 - H(a, 0xE) * 26;
            H(a, 0x86) = 0x244 - H(a, 0xE) * 26;
        } else {
            H(a, 0x84) = 0xB4 - H(a, 0xE) * 6;
            H(a, 0x86) = 0xB4 - H(a, 0xE) * 6;
        }
        if (H(a, 0xE) >= 0x14) {
            H(a, 0xE) = 0;
            a[3] = 0;
            H(a, 0x84) = 0x3C;
            H(a, 0x86) = 0x3C;
        }
        break;
    }
}

extern s16 g_Tomba_appearanceFlags;
extern u8 D_8013722C[];
extern u16 g_TombaY;
extern u16 g_TombaX_u16;
extern u16 g_TombaZ_u16;
/* inl_check (func_801213F4), inlined */
static inline s32 inl_check_0da0(u8 *a)
{
    s16 dx, dz, dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - M2C_FIELD(a, u16 *, 0x2E);
    dz = g_TombaZ_u16 - M2C_FIELD(a, u16 *, 0x36);
    dy = g_TombaY - M2C_FIELD(a, u16 *, 0x32);
    d = SquareRoot0(dx * dx + dz * dz + dy * dy);
    if (d > 0x7D0 || (u16)(dy + 0x320) >= 0x44D) {
        return 0;
    }
    if (d >= 0x3E9) {
        return 1;
    }
    return 2;
}
void func_80120C34(u8 *a)
{
    u8 *n;

    switch (a[6]) {
    case 0:
        func_80113CB4(a);
        a[6]++;
        break;
    case 1:
        if (((g_FrameCounter + (*(s16 *)(a + 0x74))) & 7) == 0 && inl_check_0da0(a) != 0) {
            n = (u8 *)(*(s32 *)(a + 0x14));
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
            if (n != 0) {
                n[4] = 3;
            }
        }
        break;
    }
    func_801208B4(a);
}

void func_80120DA0(u8 *a)
{
    if (a[0xBF] != 0 && inl_check_0da0(a) != 0) {
        if (!(rand() & 1)) {
            a[5] = 5;
        } else if (a[0xBF] != 0) {
            a[5] = 5;
        } else {
            a[5] = 6;
        }
    } else {
        a[5] = D_8013722C[rand() & 1];
    }
    a[6] = 0;
    a[7] = 0;
    func_801208B4(a);
}

#define RH(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_80120F00(u8 *a) {
    switch (a[6]) {
    case 0:
        RH(a, 0x40) = (rand() & 3) + 2;
        RH(a, 0x58) = 0;
        if (a[0xBE] == 0) {
            RH(a, 0x64) = (RH(a, 0x60) + 0x200) & 0xFFF;
            RH(a, 0x66) = (RH(a, 0x60) - 0x200) & 0xFFF;
            RH(a, 0x68) = RH(a, 0x60) & 0xFFF;
        } else {
            RH(a, 0x64) = (RH(a, 0x60) + 0xA00) & 0xFFF;
            RH(a, 0x66) = (RH(a, 0x60) + 0x600) & 0xFFF;
            RH(a, 0x68) = (RH(a, 0x60) + 0x800) & 0xFFF;
        }
        a[6]++;
        break;
    case 1:
        if (RH(a, 0x64) == (RH(a, 0x56) = f_StepWrappedAngleToward(RH(a, 0x64), RH(a, 0x56), 0x80))) {
            a[6]++;
        }
        break;
    case 2:
        if (RH(a, 0x66) == (RH(a, 0x56) = f_StepWrappedAngleToward(RH(a, 0x66), RH(a, 0x56), 0x80))) {
            a[6]++;
        }
        break;
    case 3:
        if (RH(a, 0x68) == (RH(a, 0x56) = f_StepWrappedAngleToward(RH(a, 0x68), RH(a, 0x56), 0x80))) {
            if (--RH(a, 0x40) == 0) {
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
    func_801208B4(a);
}

extern s16 g_GroundHeight;
extern u8 D_80137234[];
extern u16 D_80137238[];
/* func_80122CAC, inlined */
static inline s32 inl_80122CAC(u8 *a) {
    if (f_ClassifyActorTerrainAlongFacing(a, (M2C_FIELD(a, s16 *, 0x44) >> 8) + 0x20, (M2C_FIELD(a, s16 *, 0x4A) * M2C_FIELD(a, s16 *, 0x44)) >> 16) == 0 &&
        M2C_FIELD(a, s16 *, 0x32) - g_GroundHeight < -500) {
        return 1;
    }
    if (a[0x2A] != 0x10) {
        return 0;
    }
    if (M2C_FIELD(a, s16 *, 0x36) >= 0x36D9) {
        M2C_FIELD(a, s16 *, 0x36) = 0x36D8;
        return 1;
    }
    return 0;
}
/* func_80122D70, inlined */
static inline s32 inl_80122D70(u8 *a) {
    switch (a[7]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x58) = 0;
        if (a[0xBE] == 0) {
            M2C_FIELD(a, s16 *, 0x64) = (M2C_FIELD(a, u16 *, 0x60) + 0x800) & 0xFFF;
        } else {
            M2C_FIELD(a, s16 *, 0x64) = M2C_FIELD(a, u16 *, 0x60);
        }
        a[7]++;
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x56) = f_StepWrappedAngleToward(M2C_FIELD(a, s16 *, 0x64), M2C_FIELD(a, s16 *, 0x56), 0x100);
        if (M2C_FIELD(a, s16 *, 0x64) == M2C_FIELD(a, s16 *, 0x56)) {
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        break;
    }
    return 0;
}
/* func_80122F80, inlined */
static inline void inl_80122F80(u8 *a, s32 b) {
    if (a[0xBE] == 0) {
        M2C_FIELD(a, s16 *, 0x44) = b;
    } else {
        M2C_FIELD(a, s16 *, 0x44) = -b;
    }
    f_ApplyActorOrientationToRotation(a, 0);
}
void func_801210A4(u8 *a) {
    u16 v;
    u16 w;

    switch (a[6]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x40) = D_80137234[rand() & 3] << 5;
        v = D_80137238[a[0xBF]];
        if (a[0xBE] != 0) {
            v = -v;
        }
        do { M2C_FIELD(a, s16 *, 0x44) = v; } while (0);
        f_ApplyActorOrientationToRotation(a, 0);
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        func_80041A1C(a, 2);
        f_ResolveActorFacingTerrainContact(a, M2C_FIELD(a, s16 *, 0x80), -0x5A);
        func_80041AC0(a);
        M2C_FIELD(a, s16 *, 0x32) += 8;
        func_80041938(a, 0, 0);
        if (func_80120804(a) != 0) {
            a[6]++;
            break;
        }
        if (inl_80122CAC(a) != 0) {
            a[6]++;
            break;
        }
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[6] = 3;
        }
        break;
    case 2:
        if (inl_80122D70(a) != 0) {
            w = D_80137238[a[0xBF]];
            if (a[0xBE] == 0) {
                M2C_FIELD(a, s16 *, 0x44) = w;
            } else {
                M2C_FIELD(a, s16 *, 0x44) = -w;
            }
            f_ApplyActorOrientationToRotation(a, 0);
            M2C_FIELD(a, s16 *, 0x42) = 0xF;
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
        func_80041A1C(a, 2);
        f_ResolveActorFacingTerrainContact(a, M2C_FIELD(a, s16 *, 0x80), -0x5A);
        func_80041AC0(a);
        M2C_FIELD(a, s16 *, 0x32) += 8;
        func_80041938(a, 0, 0);
        if (--M2C_FIELD(a, s16 *, 0x42) == 0) {
            a[6] = 1;
        }
        break;
    }
    func_801208B4(a);
}

extern u8 g_Tomba[];
/* func_80122E3C, inlined */
static inline s32 inl_80122E3C(u8 *a) {
    u8 *g = g_Tomba;
    s16 dz = M2C_FIELD(g, s16 *, 0x36) - M2C_FIELD(a, s16 *, 0x36);
    s16 dx = M2C_FIELD(g, s16 *, 0x2E) - M2C_FIELD(a, s16 *, 0x2E);

    return f_TestWrappedAngleSide((s16)ratan2(-dz, dx), M2C_FIELD(a, s16 *, 0x60), 0);
}
extern u16 g_TombaY;
extern u16 g_TombaX_u16;
extern u16 g_TombaZ_u16;
static inline s32 inl_check(u8 *a)
{
    s16 dx, dz, dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - M2C_FIELD(a, u16 *, 0x2E);
    dz = g_TombaZ_u16 - M2C_FIELD(a, u16 *, 0x36);
    dy = g_TombaY - M2C_FIELD(a, u16 *, 0x32);
    d = SquareRoot0(dx * dx + dz * dz + dy * dy);
    if (d > 0x7D0 || (u16)(dy + 0x320) >= 0x44D) {
        return 0;
    }
    if (d >= 0x3E9) {
        return 1;
    }
    return 2;
}
void func_801213F4(u8 *a)
{
    s32 r;

    switch (a[6]) {
    case 0:
        r = inl_check(a);
        if (r == 1) {
            a[5] = 5;
            a[6] = 0;
            a[7] = 0;
        } else if (r == 2) {
            if (!(rand() & 1)) {
                if (a[0xBF] != 0) {
                    a[5] = 5;
                } else {
                    a[5] = 6;
                }
                a[6] = 0;
                a[7] = 0;
            } else if (a[0xBE] == inl_80122E3C(a)) {
                a[5] = 3;
                a[6] = 0;
                a[7] = 0;
            } else {
                a[6]++;
            }
        } else {
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 1:
        if (inl_80122D70(a)) {
            a[5] = 3;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
    func_801208B4(a);
}

extern u16 D_8013723C[];
static inline s32 inl_near(u8 *a) {
    s16 dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dy = g_TombaY - H(a, 0x32);
    d = SquareRoot0((s16)(g_TombaX_u16 - H(a, 0x2E)) * (s16)(g_TombaX_u16 - H(a, 0x2E)) +
                      (s16)(*(u16 *)&g_TombaZ_u16 - H(a, 0x36)) * (s16)(*(u16 *)&g_TombaZ_u16 - H(a, 0x36)) + dy * dy);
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
void func_80121678(u8 *a) {
    u8 *t;
    s32 k;
    u16 w;
    s32 r;
    s16 dy;
    u16 d;

    switch (a[6]) {
    case 0:
        t = g_Tomba;
        k = a[0xBE];
        if (k != f_TestWrappedAngleSide((s16)ratan2(-(s16)(*(u16 *)(t + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(t + 0x2E) - *(u16 *)(a + 0x2E))), H(a, 0x60), 0)) {
            a[6] = 3;
            a[7] = 0;
            break;
        }
        w = D_8013723C[a[0xBF]];
        if (a[0xBE] == 0) {
            H(a, 0x44) = w;
        } else {
            H(a, 0x44) = -w;
        }
        f_ApplyActorOrientationToRotation(a, 0);
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        func_80041A1C(a, 2);
        func_80041AC0(a);
        H(a, 0x32) += 8;
        func_80041938(a, 0, 0);
        if (func_80120804(a) != 0) {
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
                H(a, 0x44) = w;
            } else {
                H(a, 0x44) = -w;
            }
            f_ApplyActorOrientationToRotation(a, 0);
            H(a, 0x42) = 0xF;
            a[6] = 4;
            a[7] = 0;
        }
        break;
    case 3:
        if (inl_80122D70(a) != 0) {
            w = D_8013723C[a[0xBF]];
            if (a[0xBE] == 0) {
                H(a, 0x44) = w;
            } else {
                H(a, 0x44) = -w;
            }
            f_ApplyActorOrientationToRotation(a, 0);
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 4:
        func_80041A1C(a, 2);
        f_ResolveActorFacingTerrainContact(a, H(a, 0x80), -0x5A);
        func_80041AC0(a);
        H(a, 0x32) += 8;
        func_80041938(a, 0, 0);
        if (--H(a, 0x42) == 0) {
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
    func_801208B4(a);
}

/* tools/dispatch.py draft of func_80121BAC (a01, 0x3a8 bytes): 4 inlined bodies
 * register maps (body -> here): 
 *   inl_80122E3C (a01:func_80122E3C, cover 1.00, regs 1.00): s0->s1
 *   inl_80122D70 (a01:func_80122D70, cover 1.00, regs 0.89): v1->v0, s0->s1, s1->s0
 *   inl_80122B78 (a01:func_80122B78, cover 1.00, regs 1.00): t0->s1
 *   inl_80122C08 (a01:func_80122C08, cover 1.00, regs 1.00): a3->s1, t0->a3
 * notes:
 *   func_80122D70: the target's helper inl_80122D70
 *   inl_80122E3C: replaces 80121BF0-80121C3C
 *   inl_80122D70: replaces 80121C5C-80121CFC
 *   inl_80122B78: replaces 80121D80-80121E00
 *   inl_80122C08: replaces 80121E78-80121F0C
 * next: fix the draft's types and the helper calls' arguments, then
 *   python3 -I tools/ccheck.py THIS.c --prog a01 --func func_80121BAC --sbs
 *   python3 -I tools/install_c.py THIS.c --prog a01 */

/* func_80122B78, inlined */
static inline s32 inl_80122B78(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);
    s32 r = 0;
    s16 h;

    if (p != NULL) {
        h = M2C_FIELD(p, s32 *, 0x34) >> 16;
        h += 0x10;
        if (h > 0x200) {
            h = 0x200;
            r = 1;
        }
        M2C_FIELD(a, s16 *, 0x72) = (0xA0 - h) / 2;
        M2C_FIELD(a, s16 *, 0x6A) = h;
        M2C_FIELD(p, s32 *, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        M2C_FIELD(a, s16 *, 0x72) = -0xB0;
        M2C_FIELD(a, s16 *, 0x6A) = 0x200;
    }
    return r;
}
/* func_80122C08, inlined */
static inline s32 inl_80122C08(u8 *a) {
    u8 *p;
    s32 r = 0;
    s16 h;
    s16 d;
    s32 y;

    if (M2C_FIELD(a, u8 **, 0x10) != NULL) {
        p = M2C_FIELD(a, u8 **, 0x10);
        y = M2C_FIELD(p, s16 *, 0x36);
        d = y - 0xA0;
        if (abs(d) <= 0x10) {
            h = 0xA0;
            r = 1;
        } else if (d < 0) {
            h = y + 0x10;
        } else {
            h = y - 0x10;
        }
        M2C_FIELD(a, s16 *, 0x72) = (0xA0 - h) / 2;
        M2C_FIELD(a, s16 *, 0x6A) = h;
        M2C_FIELD(p, s32 *, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        M2C_FIELD(a, s16 *, 0x72) = 0;
        M2C_FIELD(a, s16 *, 0x6A) = 0xA0;
    }
    return r;
}
void func_80121BAC(u8 *a)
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
        M2C_FIELD(a, s16 *, 0xE) = 0;
        M2C_FIELD(a, u16 *, 0x40) = 0x1E;
        a[6]++;
        f_PlaySoundEffect(0x93, 0, 0);
        break;
    case 3:
        func_801208B4(a);
        func_801208B4(a);
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[3] = 1;
            M2C_FIELD(a, s16 *, 0xE) = 0;
            a[6]++;
        }
        break;
    case 4:
        r = inl_80122B78(a);
        func_801208B4(a);
        if (a[3] == 2 && r != 0) {
            M2C_FIELD(a, u16 *, 0x40) = 0x3C;
            a[6]++;
        }
        break;
    case 5:
        func_801208B4(a);
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            a[3] = 3;
            M2C_FIELD(a, s16 *, 0xE) = 0;
            a[6]++;
        }
        break;
    case 6:
        r = inl_80122C08(a);
        func_801208B4(a);
        if (a[3] == 0 && r != 0) {
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void func_80121F54(u8 *a)
{
    u8 *n;
    s16 z;
    s32 v;

    switch (a[6]) {
    case 0:
        a[0] = 3;
        if (W(a, 0x10) == 0) {
            a[5] = 0;
            break;
        }
        f_SpawnTransientEffectAtFixedPosition(0x24, a + 0x2C, -0x32);
        a[0x5E] = 2;
        f_ApplyActorOrientationToRotation(a, 0);
        a[6]++;
        f_PlaySoundEffect(0x93, 0, 0);
        f_SetActorPartModel(W(a, 0xC0), 0xC, 0x2D);
        H(a, 0xE) = 0;
        switch (a[3]) {
        case 0:
        case 3:
            H(a, 0xE) = 0;
            a[3] = 1;
            break;
        }
        break;
    case 1:
        n = (u8 *)W(a, 0x10);
        v = H(n, 0x36);
        z = v - 0x10;
        if (z < 0x41) {
            n[4] = 3;
            z = 0x40;
            W(a, 0x10) = 0;
            a[0xBF] = 1;
            a[0x5E] = 0;
            a[6]++;
        }
        H(a, 0x72) = (0x40 - z) / 2;
        H(a, 0x6A) = z;
        W(n, 0x34) = (z << 16) + 0x100;
        func_801208B4(a);
        break;
    case 2:
        func_801208B4(a);
        if (a[3] == 2) {
            a[6]++;
        }
        break;
    case 3:
        func_801208B4(a);
        a[0x2B] = 0;
        a[0] = 1;
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        break;
    }
}

void func_8012212C(u8 *a)
{
    u8 *n;
    s32 s;
    s32 c;

    switch (a[6]) {
    case 0:
        H(a, 0xB8) = H(a, 0xBA) = H(a, 0xBC) = 0x1000;
        f_ApplyActorOrientationToRotation(a, 0);
        f_SetActorPartModel(W(a, 0xC0), 0xC, 0x2F);
        H(a, 0xE) = 0;
        a[3] = 1;
        H(a, 0xE) = 0;
        n = (u8 *)W(a, 0x10);
        if (n != 0) {
            n[4] = 3;
            W(a, 0x10) = 0;
            a[0x5E] = 0;
        }
        H(a, 0x40) = 0x50;
        H(a, 0x4A) = -0x3000;
        H(a, 0x44) = 0xA00;
        a[6]++;
    case 1:
        func_801208B4(a);
        H(a, 0x58) -= 0x200;
        H(a, 0x4A) += 0x200;
        if (H(a, 0x4A) > 0x3000) {
            H(a, 0x4A) = 0x3000;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        s = (rcos(a[0x2B] << 4) * H(a, 0x44)) >> 4;
        c = (rsin(a[0x2B] << 4) * H(a, 0x44)) >> 4;
        W(a, 0x2C) += s;
        W(a, 0x34) -= c;
        func_80041AC0(a);
        if ((H(a, 0x4A) > 0 && f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) != 0) || --H(a, 0x40) == 0) {
            f_PlaySoundEffect(0x1B, 0, 0);
            f_SpawnActorImpactEffectPair(a + 0x2C);
            a[4] = 3;
        }
        break;
    }
}

typedef struct { u8 b[6]; } Ent6;
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern Ent6 D_80137214[];
extern u8 D_80137230[];
extern u8 D_800BF841;
static inline void sync_child(u8 *a) {
    u8 *p = P(a, 0x10);

    if (p != NULL) {
        H(p, 0x2C) = H(a, 0x2E);
        H(p, 0x2E) = H(a, 0x32) + H(a, 0x72);
        H(p, 0x30) = H(a, 0x36);
    }
}
void func_801222FC(u8 *a)
{
    u8 *p;
    u16 t;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x14) != 0) {
            break;
        }
        H(a, 0x80) = 0x78;
        H(a, 0x82) = 0xF0;
        H(a, 0x84) = 0x3C;
        H(a, 0x86) = 0x3C;
        H(a, 0x6A) = 0xA0;
        H(a, 0xBC) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xB8) = 0x1000;
        H(a, 0x74) = a[3];
        a[4]++;
        a[3] = 0;
        a[0] = 1;
        a[0x29] = 0;
        a[0x2B] = 0;
        H(a, 0x72) = 0;
        H(P(a, 0xC0), 0xA) = -0x400;
        H(a, 0xE) = 0;
        f_PlaceActorOnTerrainSurface(a, 0, D_80137214[H(a, 0x74)].b[5], 0);
        f_ApplyActorOrientationToRotation(a, 1);
        a[0x5E] = 0;
        a[0xBF] = 0;
        W(a, 0x10) = 0;
        W(a, 0x14) = 0;
        a[5] = 7;
        a[0x47] = a[0xBE];
        break;
    case 1:
        if (H(a, 0x74) == 3 && g_Tomba_zone == 0x10) {
            f_MarkAndQueueActorForRenderByClass(a);
        } else {
            f_TestAndQueueActorForRender(a);
        }
        if (a[1] != 0) {
            if (a[0xBF] == 0 && a[0x5E] == 0) {
                p = f_SpawnTransientEffectAtFixedPosition(0x203, 0, 0);
                if (p != NULL) {
                    P(p, 0x10) = a;
                    P(a, 0x10) = p;
                    H(p, 0x2C) = H(a, 0x2E);
                    H(p, 0x2E) = H(a, 0x32) + H(a, 0x72);
                    H(p, 0x30) = H(a, 0x36);
                    W(p, 0x34) = (H(a, 0x6A) << 16) + 0x100;
                    a[0x5E] = 1;
                } else {
                    W(a, 0x10) = 0;
                    a[0x5E] = 0;
                }
            }
            f_UpdateActorScaledModelTransforms(a);
        } else if (a[0xBF] == 0 && a[0x5E] != 0 && P(a, 0x10) != NULL) {
            P(a, 0x10)[4] = 3;
            W(a, 0x10) = 0;
            a[0x5E] = 0;
        }
        if (a[0x2B] == 0) {
            switch (a[5]) {
            case 0:
                func_80120DA0(a);
                break;
            case 1:
                switch (a[6]) {
                case 0:
                    func_80113CB4(a);
                    H(a, 0x40) = D_80137230[rand() & 3] << 6;
                    a[6]++;
                    break;
                case 1:
                    if (--H(a, 0x40) == 0) {
                        a[5] = 2;
                        a[6] = 0;
                        a[7] = 0;
                        if (P(a, 0x14) != NULL) {
                            P(a, 0x14)[4] = 3;
                        }
                    }
                    break;
                }
                func_801208B4(a);
                break;
            case 2:
                func_80120F00(a);
                break;
            case 3:
                func_801210A4(a);
                break;
            case 4:
                func_801213F4(a);
                break;
            case 5:
                func_80121678(a);
                break;
            case 6:
                func_80121BAC(a);
                break;
            case 7:
                func_80120C34(a);
                break;
            }
        } else {
            a[0x2B]--;
        }
        sync_child(a);
        a[0x29] = 0;
        break;
    case 2:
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
        case 1:
            switch (a[6]) {
            case 0:
                a[0xBE] = f_TestWrappedAngleSide(H(a, 0x56), H(a, 0x60), 0);
                f_ApplyActorOrientationToRotation(a, 0);
                a[3] = 2;
                f_SetActorPartModel(W(a, 0xC0), 0xC, 0x2D);
                H(a, 0xE) = 0;
                a[6]++;
                f_AddEvilPigRobePower(4);
                H(a, 0x50) = 0;
            case 1:
                if (g_ScriptedInteractionMode == 0 && D_800BF841 == 0) {
                    if (g_Tomba_facing == 0) {
                        H(a, 0x44) = 0x2400;
                        a[0xBE] = 0;
                    } else {
                        H(a, 0x44) = -0x2400;
                        a[0xBE] = 1;
                    }
                    f_ApplyActorOrientationToRotation(a, 0);
                    func_80041A1C(a, 0);
                    if (H(a, 0x74) == 3 && H(a, 0x36) >= 0x3B8F) {
                        H(a, 0x36) = 0x3B8E;
                    }
                    f_ResolveActorFacingTerrainContact(a, H(a, 0x80), -0x5A);
                    func_80041AC0(a);
                    g_Tomba_zone = a[0x2A];
                    H(a, 0x32) += 8;
                    func_80041938(a, 0, 0);
                    if (a[0x29] == 0) {
                        H(a, 0x4A) = 0;
                        H(a, 0x50) += 0x300;
                        if (H(a, 0x50) > 0x3000) {
                            H(a, 0x50) = 0x3000;
                        }
                        W(a, 0x30) += H(a, 0x50) << 8;
                    } else {
                        H(a, 0x50) = 0;
                    }
                }
                func_801208B4(a);
                t = ((u32)U(P(a, 0xC0), 0x3A) * 25) >> 10;
                H(a, 0x84) = t;
                H(a, 0x86) = t;
                break;
            case 2:
                H(a, 0xBC) = 0x1000;
                H(a, 0xBA) = 0x1000;
                H(a, 0xB8) = 0x1000;
                f_SetActorPartModel(W(a, 0xC0), 0xC, 0x2F);
                H(a, 0xE) = 0;
                a[6]++;
                break;
            }
            break;
        case 11:
            if (f_SpawnIceCandyPickup(a, 0, 0) != 0) {
                if (P(a, 0x10) != NULL) {
                    P(a, 0x10)[4] = 3;
                    W(a, 0x10) = 0;
                    a[0x5E] = 0;
                }
                a[4] = 3;
                break;
            }
            a[5] = 2;
        case 2:
        case 3:
            func_8012212C(a);
            break;
        case 4:
        case 7:
            func_80121F54(a);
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

void func_80122A2C(u8 *a) {
    u8 *p;

    if (a[0xBF] != 0 || a[0x5E] != 0) {
        return;
    }
    p = f_SpawnTransientEffectAtFixedPosition(0x203, 0, 0);
    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        M2C_FIELD(a, u8 **, 0x10) = p;
        M2C_FIELD(p, s16 *, 0x2C) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x32) + M2C_FIELD(a, s16 *, 0x72);
        M2C_FIELD(p, s16 *, 0x30) = M2C_FIELD(a, s16 *, 0x36);
        M2C_FIELD(p, s32 *, 0x34) = (M2C_FIELD(a, s16 *, 0x6A) << 16) + 0x100;
        a[0x5E] = 1;
    } else {
        M2C_FIELD(a, u8 **, 0x10) = NULL;
        a[0x5E] = 0;
    }
}

void func_80122ADC(s32 arg0) {
    void *temp_a1;

    temp_a1 = M2C_FIELD(arg0, void **, 0x10);
    if (temp_a1 != NULL) {
        M2C_FIELD(temp_a1, u16 *, 0x2C) = (u16) M2C_FIELD(arg0, u16 *, 0x2E);
        M2C_FIELD(temp_a1, s16 *, 0x2E) = (s16) (M2C_FIELD(arg0, u16 *, 0x32) + M2C_FIELD(arg0, u16 *, 0x72));
        M2C_FIELD(temp_a1, u16 *, 0x30) = (u16) M2C_FIELD(arg0, u16 *, 0x36);
    }
}

void func_80122B20(s32 arg0)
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

void func_80122B44(void *arg0, M2C_UNK arg1) {
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, arg1);
    M2C_FIELD(arg0, s16 *, 0xE) = 0;
}

s32 func_80122B78(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);
    s32 r = 0;
    s16 h;

    if (p != NULL) {
        h = M2C_FIELD(p, s32 *, 0x34) >> 16;
        h += 0x10;
        if (h > 0x200) {
            h = 0x200;
            r = 1;
        }
        M2C_FIELD(a, s16 *, 0x72) = (0xA0 - h) / 2;
        M2C_FIELD(a, s16 *, 0x6A) = h;
        M2C_FIELD(p, s32 *, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        M2C_FIELD(a, s16 *, 0x72) = -0xB0;
        M2C_FIELD(a, s16 *, 0x6A) = 0x200;
    }
    return r;
}

s32 func_80122C08(u8 *a) {
    u8 *p;
    s32 r = 0;
    s16 h;
    s16 d;
    s32 y;

    if (M2C_FIELD(a, u8 **, 0x10) != NULL) {
        p = M2C_FIELD(a, u8 **, 0x10);
        y = M2C_FIELD(p, s16 *, 0x36);
        d = y - 0xA0;
        if (abs(d) <= 0x10) {
            h = 0xA0;
            r = 1;
        } else if (d < 0) {
            h = y + 0x10;
        } else {
            h = y - 0x10;
        }
        M2C_FIELD(a, s16 *, 0x72) = (0xA0 - h) / 2;
        M2C_FIELD(a, s16 *, 0x6A) = h;
        M2C_FIELD(p, s32 *, 0x34) = (h << 16) + 0x100;
    } else {
        r = 1;
        M2C_FIELD(a, s16 *, 0x72) = 0;
        M2C_FIELD(a, s16 *, 0x6A) = 0xA0;
    }
    return r;
}

s32 func_80122CAC(u8 *a) {
    if (f_ClassifyActorTerrainAlongFacing(a, (M2C_FIELD(a, s16 *, 0x44) >> 8) + 0x20, (M2C_FIELD(a, s16 *, 0x4A) * M2C_FIELD(a, s16 *, 0x44)) >> 16) == 0 &&
        M2C_FIELD(a, s16 *, 0x32) - g_GroundHeight < -500) {
        return 1;
    }
    if (a[0x2A] != 0x10) {
        return 0;
    }
    if (M2C_FIELD(a, s16 *, 0x36) < 0x36D9) {
        return 0;
    }
    M2C_FIELD(a, s16 *, 0x36) = 0x36D8;
    return 1;
}

s32 func_80122D4C(u8 *a) {
    return f_ResolveActorFacingTerrainContact(a, M2C_FIELD(a, s16 *, 0x80), -0x5A) != 0;
}

s32 func_80122D70(u8 *a) {
    switch (a[7]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x58) = 0;
        if (a[0xBE] == 0) {
            M2C_FIELD(a, s16 *, 0x64) = (M2C_FIELD(a, u16 *, 0x60) + 0x800) & 0xFFF;
        } else {
            M2C_FIELD(a, s16 *, 0x64) = M2C_FIELD(a, u16 *, 0x60);
        }
        a[7]++;
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x56) = f_StepWrappedAngleToward(M2C_FIELD(a, s16 *, 0x64), M2C_FIELD(a, s16 *, 0x56), 0x100);
        if (M2C_FIELD(a, s16 *, 0x64) == M2C_FIELD(a, s16 *, 0x56)) {
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80122E3C(u8 *a) {
    u8 *g = g_Tomba;
    s16 dz = M2C_FIELD(g, s16 *, 0x36) - M2C_FIELD(a, s16 *, 0x36);
    s16 dx = M2C_FIELD(g, s16 *, 0x2E) - M2C_FIELD(a, s16 *, 0x2E);

    return f_TestWrappedAngleSide((s16)ratan2(-dz, dx), M2C_FIELD(a, s16 *, 0x60), 0);
}

s32 func_80122EA8(u8 *a)
{
    s16 dx, dz;
    s32 dy;
    u16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = g_TombaX_u16 - U(a, 0x2E);
    dz = g_TombaZ_u16 - U(a, 0x36);
    dy = g_TombaY - U(a, 0x32);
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

void func_80122F80(u8 *a, s32 b) {
    if (a[0xBE] == 0) {
        M2C_FIELD(a, s16 *, 0x44) = b;
    } else {
        M2C_FIELD(a, s16 *, 0x44) = -b;
    }
    f_ApplyActorOrientationToRotation(a, 0);
}

void func_80122FBC(u8 *a) {
    u8 *p;

    switch (a[6]) {
    case 0:
        func_80113CB4(a);
        M2C_FIELD(a, s16 *, 0x40) = D_80137230[rand() & 3] << 6;
        a[6]++;
        break;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
            p = M2C_FIELD(a, u8 **, 0x14);
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
            if (p != NULL) {
                p[4] = 3;
            }
        }
        break;
    }
    func_801208B4(a);
}

extern u8 D_80137240[];
void func_80123078(u8 *a)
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
                if (--H(a, 0x40) < 0) {
                    f_SetActorAnimation(a, 0x12, 4);
                    H(a, 0x40) = 0;
                    a[6]++;
                }
                break;
            case 1:
                if (H(a, 0x40) == 0 && U(P(a, 0x38), 4) != 0) {
                    f_PlaySoundEffect(0x31, -3, -0xA);
                    H(a, 0x40)++;
                }
                if (a[0x79] == 1) {
                    f_SetActorAnimation(a, 1, 4);
                    H(a, 0x40) = (rand() & 0x1F) + 0x18;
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
void func_8012322C(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (g_TombaZ_s16 >= 0x3D54 && f_TryPrepareTombaForInteraction() != 0) {
            if (P(a, 0x14) != NULL) {
                P(a, 0x14)[4] = 3;
            }
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_801372AC);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, D_8013735C);
            a[0x70] = 2;
            H(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            if (H(a, 0x40) == 0) {
                f_LoadActorScript(a, D_801374A4);
                a[0x70] = 2;
                H(a, 0x40)++;
            } else {
                func_8012B2D8(a);
                func_8011FB2C(a, 3);
                a[4] = 2;
            }
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern s32 g_FileTableEntry14;
extern s32 g_FileTableEntry23;
extern u8 D_80135894[];
u8 *f_AllocateActorRecordByType();
u8 *func_8012B654(s32 a, s32 b);
void func_801233A8(u8 *a)
{
    s32 k;
    u8 *p;
    s32 t;

    switch (a[4]) {
    case 0:
        W(a, 0x3C) = g_FileTableEntry14;
        f_InitializeActorScript(a, D_801393C0_u8Array, D_800A3D18);
        if (a[3] == 0) {
            k = 0x10;
            a[0x7B] = 1;
        } else {
            k = 0xF;
            a[0x7B] = 0;
        }
        if (f_InitializeMultiPartActorModel(a, k, g_FileTableEntry23, D_80135894) != 0) {
            break;
        }
        a[0xB] = 0x40;
        a[0] = 9;
        H(a, 0x80) = 0xAA;
        H(a, 0x82) = 0x154;
        H(a, 0x84) = 0x90;
        H(a, 0x86) = 0xF0;
        a[0x2B] = 0;
        a[0x29] = 0;
        H(a, 0x58) = 0;
        H(a, 0x56) = 0;
        H(a, 0x54) = 0;
        a[4]++;
        switch (t = a[3]) {
        case 0:
            W(a, 0x2C) = 0x316A0000;
            W(a, 0x30) = 0xEF520000;
            W(a, 0x34) = 0x3D540000;
            a[0x2A] = 0xF;
            H(a, 0x56) = 0x400;
            H(a, 0x40) = 0;
            f_SetActorPartModel(*(s32 *)(a + ((a[9] - 1) << 2) + 0xC0), 1, 0x12);
            break;
        case 1:
            p = f_AllocateActorRecordByType(1, 5, 0);
            if (p == NULL) {
                a[4] = 2;
                break;
            }
            p[2] = 3;
            H(p, 0x2E) = 0x2FEE;
            H(p, 0x32) = -0x1068;
            H(p, 0x36) = 0x3F16;
            *(void **)(p + 0x1C) = f_UpdatePipeAreaQuestPickupActor;
            p[3] = t;
            p[0x28] |= 0x80;
            a[0] = 2;
            W(a, 0x2C) = 0x30700000;
            W(a, 0x30) = 0xEF520000;
            W(a, 0x34) = 0x3A340000;
            a[0x2A] = 0xF;
            H(a, 0x56) = 0xC00;
            W(a, 0x14) = func_8012B654(a, 1);
            break;
        }
        f_SetActorAnimation(a, a[0x7B], 0);
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_80123078(a);
            break;
        case 1:
            func_8012322C(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8012364C(u8 *a) {
    switch (a[0x78]) {
    case 0:
        func_8011A43C(a, 0);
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

/* func_80123A48, inlined */
static inline void inl_80123A48(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);

    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        p[7] = 0;
    }
    M2C_FIELD(a, u8 **, 0x14) = p;
    M2C_FIELD(a, s16 *, 0x80) = 0x64;
    M2C_FIELD(a, s16 *, 0x82) = 0xC8;
    M2C_FIELD(a, s16 *, 0x84) = 0x100;
    M2C_FIELD(a, s16 *, 0x86) = 0x100;
    a[0x5E] = 0;
}
/* func_80123AAC, inlined */
static inline void inl_80123AAC(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);

    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        M2C_FIELD(p, s16 *, 0x2C) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x32) - 0x30;
        M2C_FIELD(p, s16 *, 0x30) = M2C_FIELD(a, s16 *, 0x36);
        p[7] = 2;
    }
    M2C_FIELD(a, s16 *, 0x80) = 0xC8;
    M2C_FIELD(a, s16 *, 0x82) = 0x190;
    M2C_FIELD(a, s16 *, 0x84) = 0x2D0;
    M2C_FIELD(a, u8 **, 0x14) = p;
    M2C_FIELD(a, s16 *, 0x86) = 0x310;
    a[0x5E] = 0;
}
/* func_80123B40, inlined */
static inline void inl_80123B40(void *arg0) {
    u8 temp_v0;
    void *temp_v1;
    void *temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) M2C_FIELD(temp_v1, u16 *, 0x2E);
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(temp_v1, u16 *, 0x32);
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) M2C_FIELD(temp_v1, u16 *, 0x36);
    temp_v0 = M2C_FIELD(temp_v1, u8 *, 1);
    M2C_FIELD(arg0, u8 *, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        f_QueueClass2Or9ActorForRender(arg0);
    }
    temp_v1_2 = M2C_FIELD(arg0, void **, 0x14);
    M2C_FIELD(temp_v1_2, u16 *, 0x2C) = (u16) M2C_FIELD(arg0, u16 *, 0x2E);
    M2C_FIELD(temp_v1_2, s16 *, 0x2E) = (s16) (M2C_FIELD(arg0, u16 *, 0x32) - 0x40);
    M2C_FIELD(temp_v1_2, u16 *, 0x30) = (u16) M2C_FIELD(arg0, u16 *, 0x36);
}
/* Updates several persistent Pipe Area scenery/effect rewards. Completion commits PipeAreaStuff bits 6 or 7,
 * or PipeAreaStuff2 bit 0, according to the placement mode. */
void f_UpdatePipeAreaPersistentSceneryRewardActor(u8 *a)
{
    u8 *p;
    s32 k;

    switch (a[4]) {
    case 0:
        a[8] = 0;
        a[9] = 0;
        a[0] = 9;
        a[0xB] = 0;
        a[0x29] = 0;
        a[4]++;
        if (g_GameState.area == 1) {
            switch (a[3]) {
            case 0:
                inl_80123A48(a);
                break;
            case 1:
            case 3:
                inl_80123AAC(a);
                break;
            }
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            inl_80123B40(a);
            break;
        case 1:
        case 3:
            f_TestAndQueueActorForRender(a);
            break;
        }
        break;
    case 2:
        switch (a[5]) {
        case 0:
            a[0] = 1;
            a[4] = 1;
            a[5] = 1;
            break;
        case 1:
        case 5:
        case 6:
            break;
        case 2:
        case 3:
        case 4:
        case 7:
            a[0] = 2;
            a[4] = 3;
            if (a[3] == 3) {
                g_GameState.pad1[0x18B] |= 0x40;
            } else if (a[3] == 1) {
                g_GameState.pad1[0x18B] |= 0x80;
            } else if (a[3] == 0) {
                p = M2C_FIELD(a, u8 **, 0x10);
                p[0] = 1;
                g_GameState.pad1[0x195] |= 1;
            }
            p = M2C_FIELD(a, u8 **, 0x14);
            if (p != NULL && p[4] < 2) {
                p[4] = 2;
                M2C_FIELD(a, u8 **, 0x14) = NULL;
            }
            break;
        }
        break;
    case 3:
        p = M2C_FIELD(a, u8 **, 0x14);
        if (p != NULL && p[4] < 2) {
            p[4] = 2;
        }
        f_DestroyActor(a);
        break;
    }
}

void func_80123A48(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x201, 0, 0);

    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        p[7] = 0;
    }
    M2C_FIELD(a, u8 **, 0x14) = p;
    M2C_FIELD(a, s16 *, 0x80) = 0x64;
    M2C_FIELD(a, s16 *, 0x82) = 0xC8;
    M2C_FIELD(a, s16 *, 0x84) = 0x100;
    M2C_FIELD(a, s16 *, 0x86) = 0x100;
    a[0x5E] = 0;
}

void func_80123AAC(u8 *a) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(0x202, 0, 0);

    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        M2C_FIELD(p, s16 *, 0x2C) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x32) - 0x30;
        M2C_FIELD(p, s16 *, 0x30) = M2C_FIELD(a, s16 *, 0x36);
        p[7] = 2;
    }
    M2C_FIELD(a, s16 *, 0x80) = 0xC8;
    M2C_FIELD(a, s16 *, 0x82) = 0x190;
    M2C_FIELD(a, s16 *, 0x84) = 0x2D0;
    M2C_FIELD(a, u8 **, 0x14) = p;
    M2C_FIELD(a, s16 *, 0x86) = 0x310;
    a[0x5E] = 0;
}

void func_80123B40(void *arg0) {
    u8 temp_v0;
    void *temp_v1;
    void *temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) M2C_FIELD(temp_v1, u16 *, 0x2E);
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(temp_v1, u16 *, 0x32);
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) M2C_FIELD(temp_v1, u16 *, 0x36);
    temp_v0 = M2C_FIELD(temp_v1, u8 *, 1);
    M2C_FIELD(arg0, u8 *, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        f_QueueClass2Or9ActorForRender();
    }
    temp_v1_2 = M2C_FIELD(arg0, void **, 0x14);
    M2C_FIELD(temp_v1_2, u16 *, 0x2C) = (u16) M2C_FIELD(arg0, u16 *, 0x2E);
    M2C_FIELD(temp_v1_2, s16 *, 0x2E) = (s16) (M2C_FIELD(arg0, u16 *, 0x32) - 0x40);
    M2C_FIELD(temp_v1_2, u16 *, 0x30) = (u16) M2C_FIELD(arg0, u16 *, 0x36);
}

void func_80123BD8(void) {
    f_TestAndQueueActorForRender();
}

void func_80123BF8(u8 *a) {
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
void func_80123CFC(u8 *a)
{
    switch (a[4]) {
    case 0: {
        s32 t;
        a[4] = 1;
        t = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        a[8] = 0;
        H(a, 0x5C) = 0;
        a[0x5E] = 1;
        a[3] = 2;
        W(a, 0x3C) = t;
        f_StartActorTimedFrameSequence(a, D_80139294_u8Array, 10);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        H(a, 0x80) = 0x1E;
        H(a, 0x82) = 0x3C;
        H(a, 0x84) = 0x3C;
        a[0] = 1;
        H(a, 0x86) = 0x5A;
        H(a, 0x4A) = 0;
        a[5] = 1;
        a[6] = 2;
        H(a, 0x60) = 0;
        H(a, 0x64) = U(a, 0x32);
        break;
    }
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        f_ResolveActorAreaPlanePosition(a);
        H(a, 0x32) = U(a, 0x64) + (rsin(H(a, 0x4A)) >> 6);
        H(a, 0x4A) += 0x40;
        f_TestAndQueueActorForRender(a);
        switch (H(a, 0x60)) {
        case 0:
            if (a[1] == 0) {
                H(a, 0x60)++;
                H(a, 0x62) = 0x5A;
            }
            break;
        case 1:
            if (a[1] != 0) {
                H(a, 0x60) = 0;
            } else if (--H(a, 0x62) < 0) {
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

void func_80123CFC();
s32 func_80123F28(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 *e;

    if (g[0xC6] & 0x4) {
        goto fail;
    }
    if (g[0x164] != 0) {
        return 0;
    }
    e = f_AllocateActor(a, 0, 2, 0x56);
    if (e == NULL) {
    fail:
        return 0;
    }
    M2C_FIELD(e, void **, 0x1C) = func_80123CFC;
    M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(e, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(e, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    e[0x2A] = a[0x2A];
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, e + 0x2C, -0xA);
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
    u8 *t = g_Tomba;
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
        if (t[0x2A] == a[0x2A] && t[5] == 0) {
            H(a, 0x42) = 8;
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
            f_QueueResourceMessage(0x34, 0x41);
            f_PlaySoundEffect(0x19, 0, 0);
        }
        break;
    case 1:
        if (--H(a, 0x42) == -1) {
            a[5]++;
            t[4] = 4;
            t[5] = 0x24;
            t[6] = 0;
            v = a[0x5F];
            g_ScriptedInteractionMode = 0;
            g_TransitionDirection_u8 = v << 4;
        }
        break;
    case 2:
        if (t[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
    f_UpdateEntranceContactIndicator(a, 0x48);
}

/* Updates the scratch camera/plane selector during the Pipe Area entrance obstruction break sequence. Its
 * three phases switch between the two saved selectors as Tomba crosses X 0x1C4D and according to facing
 * direction. */
void f_UpdatePipeAreaEntranceBreakCameraPlane(u8 *a) {
    u8 *g = g_Tomba;

    if (g_TombaX < 0x19B8) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (M2C_FIELD(g, s16 *, 0x2E) < 0x1C4D) {
            g_ScriptedButtonsHeld = g_ForwardButton;
            a[6]++;
        }
        break;
    case 1:
        if (M2C_FIELD(g, s16 *, 0x2E) < 0x1C4D) {
            g_ScriptedButtonsHeld = g_ForwardButton;
        } else {
            g_ScriptedButtonsHeld = g_BackwardButton;
            a[6]++;
        }
        break;
    case 2:
        if (g[0x147] != 0) {
            g_ScriptedButtonsHeld = 0;
            a[6]++;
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
        H(a, 0x42) = 0;
        a[5]++;
    case 1:
        if (!(g_FrameCounter & 3)) {
            v[1] = H(a, 0x2E) + D_801375A4[H(a, 0x42)].x;
            v[3] = H(a, 0x32) + D_801375A4[H(a, 0x42)].y;
            v[5] = H(a, 0x36) - 0x64;
            f_SpawnTransientEffectAtFixedPosition(0xE, v, -0xA);
            if (++H(a, 0x42) >= 8) {
                H(a, 0x42) = 0x1E;
                a[5]++;
            }
        }
        break;
    case 2:
        if (--H(a, 0x42) == -1) {
            H(a, 0x52) = -0x60;
            a[5]++;
            f_SpawnTransientEffect(0x207, -0xA);
            f_PlaySoundEffect(0x99, 0, 0);
        }
        break;
    case 3:
        H(*(u8 **)(a + 0xC0), 8) += 0x10;
        H(*(u8 **)(a + 0xC0), 4) += H(a, 0x52);
        if ((H(a, 0x52) += 4) >= -7) {
            H(a, 0x52) = -8;
        }
        if (H(*(u8 **)(a + 0xC0), 4) < -0x240) {
            H(a, 0x42) = 0x3C;
            H(a, 0x50) = -0x40;
            a[5]++;
        }
        break;
    case 4:
        H(*(u8 **)(a + 0xC0), 8) += 0xA0;
        H(*(u8 **)(a + 0xC0), 2) += H(a, 0x50);
        H(*(u8 **)(a + 0xC0), 4) += H(a, 0x52);
        H(a, 0x50) += 4;
        if (--H(a, 0x42) == -1) {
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
void f_UpdatePipeAreaBreakableEntrance(u8 *a)
{
    u8 *t;

    switch (a[0x5E]) {
    case 0:
        f_UpdatePipeAreaObstructedEntrancePrompt(a);
        break;
    case 1:
        f_RunPipeAreaEntranceObstructionBreakSequence(a);
        break;
    case 2:
        t = g_Tomba;
        switch (a[5]) {
        case 0:
            if (t[0x2A] == a[0x2A] && t[5] == 0) {
                a[5] = 1;
                g_ScriptedInteractionMode = 2;
            }
            break;
        case 1:
            a[5] = 2;
            a[0x29] = 1;
            g_TransitionDirection_u8 = (1 - a[0x5F]) << 4;
        case 2:
            if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
                a[5]++;
            }
            break;
        case 3:
            if (t[0x2A] != a[0x2A]) {
                a[5] = 0;
            }
            break;
        }
        if (g_TimeStopped == 0) {
            f_UpdateEntranceContactIndicator(a, 0x48);
        }
        break;
    }
}

#define F(p, o) (*(void (**)())((u8 *)(p) + (o)))
extern u8 D_800E807E_u8;
extern u8 *f_AllocateActor();
void func_8012B324();
/* Lowers the Pull and Open entrance obstruction while moving the camera, completes event 0x0B, spawns the
 * associated child effect actor, waits 16 ticks, restores camera/audio state, and advances the entrance to
 * its completed behavior. */
void f_RunPullAndOpenEntranceCompletionSequence(u8 *a)
{
    u8 *g;
    u8 *n;
    s32 x;

    switch (a[5]) {
    case 0:
        H(a, 0x32) -= 0xA;
        g = g_CameraState_u8Array;
        H(g, 0x6E) -= 7;
        H(g, 0x3E) -= 0xB;
        if (H(a, 0x32) < H(a, 0x8A)) {
            H(a, 0x32) = U(a, 0x8A);
            a[5]++;
            g[0x76] = 1;
            f_PlaySoundEffect(0x8B, 0, 0);
        }
        break;
    case 1:
        f_UpdateEvent(0xB);
        n = f_AllocateActor(a, 0, 4, 0x18);
        if (n != NULL) {
            F(n, 0x1C) = func_8012B324;
            n[3] = 0;
            x = U(a, 0x2E);
            H(n, 0x32) = -0x17C0;
            H(n, 0x2E) = x - 0x96;
            H(n, 0x36) = U(a, 0x36);
        }
        H(a, 0x42) = 0x10;
        a[5]++;
    case 2:
        if (--H(a, 0x42) == -1) {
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
static inline s32 step_47c8(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        f_QueueResourceMessage(0x51, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (a[0x29] == 0 && (g_Tomba_facing & 1) == a[0x5F]) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Handles The Laughing Door entrance. Contact starts event 0x56 and selects status-dependent
 * message/animation phases; a successful branch queues resource message 0x4F and runs the ordinary interior
 * transition, while the refusal branch queues message 0x51 and waits for the interaction to clear. */
void f_UpdateLaughingDoorEntrance(u8 *a)
{
    u8 *e = g_Tomba;
    u8 *g = g_SceneState_u8Array;
    u8 f;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        H(a, 0x36) = 0x3C14;
    } else {
        H(a, 0x36) = 0x3B81;
    }
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && e[0x29] != 0 && e[0x17B] == 0) {
            f_StartEvent(0x56);
            g_ScriptedInteractionMode = 2;
            f = e[0x174];
            if (f & 1) {
                a[5] = 1;
                e[5] = 0x38;
                e[6] = 2;
            } else if (f & 2) {
                a[5] = 4;
                e[5] = 0x39;
                e[6] = 2;
            } else {
                a[5] = 5;
            }
        }
        break;
    case 2:
        a[0x29] = 1;
        a[5]++;
        f_PlaySoundEffect(0x9A, 0, 0);
        f_QueueResourceMessage(0x4F, 0x41);
    case 3:
        if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
            a[5] = 0;
        }
        break;
    case 1:
    case 4:
        if (g_TombaCutsceneControl != 0) {
            a[5]++;
        }
        break;
    case 5:
        if (step_47c8(a) != 0) {
            a[5] = 0;
        } else if ((e[0x174] & 1) && (e[0x29] & 0x80) && e[0x17B] == 0) {
            g_ScriptedInteractionMode = 2;
            D_800BF81E = 0;
            a[5] = 2;
            a[6] = 0;
        }
        break;
    }
}

#define HU(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 g_EventMythicalTowerOfCourage;
extern s8 g_TransitionDirection;
static inline void inl_gate(u8 *a, u8 *g) {
    s32 done = 0;
    u16 f;

    switch (a[0x46]) {
    case 0:
        if ((H(a, 0x50) -= 0x10) < -0x300) {
            H(a, 0x50) = -0x300;
            done = 1;
        }
        break;
    case 1:
        if ((H(a, 0x50) += 0x10) > 0x300) {
            H(a, 0x50) = 0x300;
            done = 1;
        }
        break;
    }
    f = g_FrameCounter;
    H(a, 0x56) = H(a, 0x5A) + H(a, 0x50);
    if ((f & 0xF) == 0) {
        f_PlaySoundEffect(0xD, -0x1D, 0);
    }
    if (done) {
        a[5] = 2;
        a[0] = 2;
        H(a, 0x40) = 0xF;
        g[4] = 4;
        g[5] = 0x24;
        g[6] = 0;
        g_TransitionDirection = 0;
    }
}
static inline s32 inl_wait(u8 *a, u8 *g) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_QueueResourceMessage(0x42, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (a[0x29] != 0) {
            return 0;
        }
        if ((g[0x147] & 1) != a[0x5F]) {
            return 0;
        }
        a[6] = 0;
        return 1;
    default:
        return 0;
    }
    return 0;
}
/* Opens/closes and eventually enters the Mythical Tower doorway according to event progress, including
 * letterbox, sound, and warp setup. */
void f_UpdateMythicalTowerEntranceTransition(u8 *a) {
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (g_EventMythicalTowerOfCourage >= 3) {
            inl_gate(a, g);
        } else if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        if (inl_wait(a, g)) {
            a[5] = 0;
            break;
        }
        if (g_EventMythicalTowerOfCourage >= 3) {
            inl_gate(a, g);
        }
        break;
    case 2:
        do {
            a[5] = 3;
        } while (0);
        g_GameplayPhase = 1;
        g_SceneState_u8Array[7] = 2;
        g_SceneState_u8Array[0x31] = 1;
        H(g_SceneState_u8Array, 0x32) = 0x1000;
        break;
    }
}

/* Runs the opened Mythical Tower doorway transition. It closes and mirrors the door when arriving from
 * current-area byte 0x06, waits for usable contact, slides the door leaf to its endpoint with sound, then
 * requests warp destination 0x1000. */
void f_UpdateOpenedMythicalTowerEntranceTransition(u8 *a)
{
    u8 *g = g_Tomba;
    s32 done;
    u16 t;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == 6) {
            a[0] = 2;
            a[5] = 1;
            H(a, 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[5] = 2;
        }
        break;
    case 1:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
            g_AreaSection = 1;
        }
        break;
    case 2:
        if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            a[5] = 3;
            g_ScriptedInteractionMode = 2;
            a[0xD] |= 4;
            P(a, 0xC0)[0x3F] = 0xD0;
        }
        break;
    case 3:
        done = 0;
        switch (a[0x46]) {
        case 0:
            H(a, 0x50) -= 0x10;
            if (H(a, 0x50) < -0x300) {
                H(a, 0x50) = -0x300;
                done = 1;
            }
            break;
        case 1:
            H(a, 0x50) += 0x10;
            if (H(a, 0x50) > 0x300) {
                H(a, 0x50) = 0x300;
                done = 1;
            }
            break;
        }
        t = g_FrameCounter;
        H(a, 0x56) = U(a, 0x5A) + U(a, 0x50);
        if (!(t & 0xF)) {
            f_PlaySoundEffect(0xD, -0x1D, 0);
        }
        if (done) {
            u8 *s;
            a[5]++;
            g_GameplayPhase = 1;
            s = g_SceneState_u8Array;
            s[0x31] = 1;
            s[7] = 2;
            H(s, 0x32) = 0x1000;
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
        if (g_AreaSection == H(a, 0x7C)) {
            H(a, 0x40) = 0xF;
            H(a, 0x50) = 0x400;
            a[5]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            a[0] = 2;
        } else {
            a[5] = 4;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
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
            H(g_SceneState, 0x32) = H(a, 0x7A);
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
void f_UpdateLockedPersistentDoorPrompt(u8 *a)
{
    u8 *g = g_Tomba;
    s32 t;

    switch (a[5]) {
    case 0:
        if (g[0x2A] == a[0x2A]) {
            if (g[5] == 0 || a[0x29] != 0) {
                H(a, 0x42) = 8;
                a[5] = 1;
                g_ScriptedInteractionMode = 2;
                f_ResetTombaControlState(g);
                g[5] = 0;
                g[6] = 0;
                g[7] = 0;
                f_QueueResourceMessage(0x2B, 0x41);
                f_PlaySoundEffect(0x19, 0, 0);
            }
        }
        break;
    case 1:
        H(a, 0x42)--;
        if (H(a, 0x42) == -1) {
            a[5]++;
            g[4] = 4;
            g[5] = 0x24;
            g[6] = 0;
            t = a[0x5F];
            g_ScriptedInteractionMode = 0;
            g_TransitionDirection_u8 = t << 4;
        }
        break;
    case 2:
        if (g[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
}

/* Runs paired-area door modes 0x0B-0x0D. It identifies the arrival side using the expected current-area byte
 * at offset 0x7C, waits for Tomba to leave and re-enter the contact region, then requests warp mode 3 to the
 * offset-0x7A destination OR 0x0100. The initialized pairs are 0x16 to 0x17, 0x17 to 0x16, and 0x18 to 0x19. */
void f_UpdatePairedAreaDoorTransition(u8 *a)
{
    u8 *g;
    u8 *w;
    s32 t;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == H(a, 0x7C)) {
            a[5] = 1;
            a[0] = 2;
        } else {
            a[5] = 2;
        }
        break;
    case 1:
        if (g_Tomba_zone != a[0x2A]) {
            a[0] = a[5]++;
        }
        break;
    case 2:
        g = g_Tomba;
        if (g[0x2A] == a[0x2A]) {
            if (g[5] == 0) {
                w = g_SceneState_u8Array;
                a[0] = a[5]++;
                w[0x31] = 3;
                w[7] = 2;
                H(w, 0x32) = 0x100;
                t = U(a, 0x7A);
                g_ScriptedInteractionMode = 2;
                H(w, 0x32) = t | 0x100;
            }
        }
        break;
    }
}

/* Runs paired-area door mode 0x0E, initialized as current-area byte 0x19 to raw destination 0x18. After the
 * previous warp state clears, it requires weapon-disabled usable contact and no active warp before requesting
 * warp mode 3 to destination 0x0118. */
void f_UpdateContactGatedPairedAreaDoorTransition(u8 *a)
{
    u8 *g;
    u8 *w;
    s32 t;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == H(a, 0x7C)) {
            a[5] = 1;
        } else {
            a[5] = 2;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[5]++;
        }
        break;
    case 2:
        g = g_Tomba;
        if (g[0x17B] != 0) {
            break;
        }
        w = g_SceneState_u8Array;
        if (*(s8 *)(w + 5) == 0 && w[0x31] == 0 && a[0x29] != 0) {
            if (g[0x29] == 0) {
                break;
            }
            a[0] = a[5]++;
            w[0x31] = 3;
            w[7] = 2;
            H(w, 0x32) = 0x100;
            t = U(a, 0x7A);
            g_ScriptedInteractionMode = 2;
            H(w, 0x32) = t | 0x100;
        }
        break;
    }
}

extern u8 D_800BFA3E;
/* Runs Kainen's door unlock effect once: spawns three impact effects at fixed coordinates, plays sound 0x2D,
 * swaps the door model to 0x48, waits 30 ticks, writes KainenDoorUnlockingStuff = 3, and returns nonzero on
 * completion. */
s32 f_RunKainenDoorUnlockEffect(u8 *a)
{
    s16 pos[6];
    s32 z[2];

    z[0] = 0;
    switch (a[5]) {
    case 0:
        a[5] = 1;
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
        f_SetActorPartModel(P(a, 0xC0), 0xC, 0x48);
        H(a, 0x40) = 0x1E;
        break;
    case 1:
        H(a, 0x40)--;
        if (H(a, 0x40) == -1) {
            D_800BFA3E = 3;
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

#define TH(p, o) (*(s16 *)((u8 *)(p) + (o)))
static inline void f125548_start(u8 *p) {
    TH(p, 0x40) = 0xF;
    p[0] = 2;
    TH(p, 0x50) = 0x400;
    p[5]++;
    f_ApplyInteriorEntranceDoorMirroredYaw(p);
}
/* Runs Kainen's door after unlocking. Arriving with current-area byte 0x20 closes the mirrored door and
 * rewrites that byte to 0x1F; usable contact then opens the door and requests warp destination 0x0900. */
void f_UpdateUnlockedKainenDoorTransition(u8 *a) {
    u8 *t = g_Tomba;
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
        if (--TH(a, 0x40) == -1) {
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
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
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
            TH(g, 0x32) = 0x900;
        }
        break;
    }
}

/* Dispatches Kainen's door among locked prompt, unlock effect, and unlocked transition states. Before
 * progress 2 it queues resource message 0x34 from bank A; at progress 2 it runs the unlock effect; after
 * progress 3 it uses the 0x0900 transition path. Contact indicator 0x85 is updated in every state. */
void f_UpdateKainenDoorEntrance(u8 *a)
{
    u8 *t;

    switch (a[0x5E]) {
    case 0:
        if (D_800BFA3E >= 2) {
            a[0x5E] = 1;
            a[5] = 0;
            a[6] = 0;
            break;
        }
        t = g_Tomba;
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
                a[5] = 1;
                f_QueueResourceMessage(0x34, 0x41);
                f_PlaySoundEffect(0x19, 0, 0xF);
            }
            break;
        case 1:
            if (a[0x29] == 0 && (t[0x147] & 1) == a[0x5F]) {
                a[5] = 0;
            }
            break;
        }
        break;
    case 1:
        if (f_RunKainenDoorUnlockEffect(a) != 0) {
            a[0x5E] = 2;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    case 2:
        f_UpdateUnlockedKainenDoorTransition(a);
        break;
    }
    f_UpdateEntranceContactIndicator(a, 0x85);
}

typedef struct { s16 x, y, z; u8 b6; u8 pad7; s16 h8, hA; } DoorPt;
extern u8 D_801374C4[];
extern u8 D_801374D4[];
extern DoorPt D_801374E4[];
extern u8 D_800BF9DB;
extern u8 g_Tomba_statusFlags;
void func_8012B324();
/* Shared A01 entrance/door lifecycle dispatcher for interiors, Coal Mining Town, Mythical Tower, locked
 * doors, and Kainen's door.\n\nMode map: 0 ordinary interior; 1 breakable Pipe Area entrance; 2 interior
 * transition with contact 0x52; 3 Pull and Open entrance; 4 Laughing Door; 5 status-gated interior; 6
 * Mythical Tower; 7-10 persistent doors gated by g_UnlockedDoors bits 0x02/0x04/0x08/0x10; 0x0B-0x0D
 * paired-area doors; 0x0E contact-gated paired-area door; 0x0F Kainen's door. Actor offsets 0x7A and 0x7C
 * hold raw destination and expected current-area values. */
void f_UpdatePipeAreaEntranceAndDoorActor(u8 *a)
{
    u8 v;
    u8 *g;
    u8 *g2;
    u8 *e;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_801374C4[a[3]]) != 0) {
            break;
        }
        a[4]++;
        a[0x28] |= 0x80;
        v = D_801374D4[a[3]];
        if (v != 0) {
            a[0x2A] = v;
            H(a, 0x60) = D_801374E4[a[3]].x - H(a, 0x2E);
            H(a, 0x62) = D_801374E4[a[3]].y;
            H(a, 0x64) = D_801374E4[a[3]].z - H(a, 0x36);
            a[0x5F] = D_801374E4[a[3]].b6;
            H(a, 0x82) = D_801374E4[a[3]].h8;
            H(a, 0x80) = H(a, 0x82) / 2;
            {
                s16 t = D_801374E4[a[3]].hA;
                a[0] = 1;
                H(a, 0x86) = t;
            }
            H(a, 0x84) = H(a, 0x86) / 2;
        }
        a[0x29] = 0;
        H(a, 0x50) = 0;
        H(a, 0x5A) = H(a, 0x56);
        switch (a[3]) {
        case 1:
            a[0x46] = 1;
            if (!(D_800BF9FC & 1)) {
                a[0xBF] = 1;
                a[0x5E] = 0;
            } else {
                a[0xBF] = 0;
                a[0x5E] = 2;
                a[8] = 0;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            g = (u8 *)g_SceneState;
            a[0x46] = 1;
            a[0xBF] = 0;
            a[8] = 0;
            if (g[0xE] != 0 && g[0xF] == 2) {
                a[4] = 1;
                a[5] = 0;
                a[6] = 2;
                f_ApplyInteriorEntranceDoorMirroredYaw(a);
            }
            break;
        case 3:
            H(a, 0x8A) = -0x19C8;
            if (g_EventPullAndOpen != 0xFF) {
                a[0x5E] = 0;
                break;
            }
            a[0x5E] = 2;
            p = f_AllocateActor(a, 0, 4, 0x18);
            if (p != NULL) {
                *(void **)(p + 0x1C) = func_8012B324;
                p[3] = 0;
                H(p, 0x2E) = H(a, 0x2E) - 0x96;
                H(p, 0x32) = -0x17C0;
                H(p, 0x36) = H(a, 0x36);
            }
            break;
        case 0:
        case 4:
            a[0x46] = 1;
            a[0xBF] = 1;
            break;
        case 5:
            a[0xBF] = 1;
            a[0x46] = 0;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(W(a, 0xC0), 0xC, 0x4B);
            }
            break;
        case 6:
            a[0x46] = 1;
            a[0xBF] = 1;
            if (g_EventMythicalTowerOfCourage == 0) {
                a[0x5E] = 0;
            } else if (g_EventMythicalTowerOfCourage < 3) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 2;
            }
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(W(a, 0xC0), 0xC, 0x4C);
            }
            break;
        case 7:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x7C) = 0x1B;
            H(a, 0x7A) = 0x508;
            break;
        case 8:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x7C) = 0x1C;
            H(a, 0x7A) = 0x60E;
            break;
        case 9:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x7C) = 0x1D;
            H(a, 0x7A) = 0x702;
            break;
        case 10:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x7C) = 0x1E;
            H(a, 0x7A) = 0x814;
            break;
        case 11:
            H(a, 0x7C) = 0x16;
            H(a, 0x7A) = 0x17;
            W(P(a, 0xC0), 0x40) = 0;
            break;
        case 12:
            H(a, 0x7C) = 0x17;
            H(a, 0x7A) = 0x16;
            W(P(a, 0xC0), 0x40) = 0;
            break;
        case 13:
            H(a, 0x7C) = 0x18;
            H(a, 0x7A) = 0x19;
            W(P(a, 0xC0), 0x40) = 0;
            break;
        case 14:
            H(a, 0x7C) = 0x19;
            H(a, 0x7A) = 0x18;
            W(P(a, 0xC0), 0x40) = 0;
            break;
        case 15:
            a[0x46] = 1;
            a[0xBF] = 1;
            if (D_800BFA3E < 3) {
                a[0x5E] = 0;
                break;
            }
            a[0x5E] = 2;
            f_SetActorPartModel(W(a, 0xC0), 0xC, 0x48);
            break;
        }
        break;
    case 1:
        g2 = (u8 *)g_SceneState;
        if (g2[0xE] != 0) {
            if (g2[0xF] == a[3]) {
                f_QueueClass4ActorForRender(a);
            }
        } else {
            f_TestAndQueueActorForRender(a);
        }
        switch (a[3]) {
        case 0:
            e = g_Tomba;
            switch (a[5]) {
            case 0:
                if (e[0x2A] == a[0x2A] && e[5] == 0) {
                    a[5] = 1;
                    g_ScriptedInteractionMode = 2;
                }
                break;
            case 1:
                a[5] = 2;
                a[0x29] = 1;
                g_TransitionDirection = (1 - a[0x5F]) << 4;
            case 2:
                if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
                    a[5]++;
                }
                break;
            case 3:
                if (e[0x2A] != a[0x2A]) {
                    a[5] = 0;
                }
                break;
            }
            break;
        case 1:
            f_UpdatePipeAreaBreakableEntrance(a);
            break;
        case 2:
            f_UpdateInteriorEntranceDoorTransition(a);
            f_UpdateEntranceContactIndicator(a, 0x52);
            break;
        case 3:
            switch (a[0x5E]) {
            case 0:
                if (((D_800BF9FD >> 2) & 3) == 3) {
                    a[0x5E] = 1;
                    a[5] = 0;
                    a[6] = 0;
                    a[7] = 0;
                } else {
                    f_UpdateEntranceContactIndicator(a, 0x4A);
                }
                break;
            case 1:
                f_RunPullAndOpenEntranceCompletionSequence(a);
                break;
            case 2:
                if (a[5] == 0) {
                    a[5] = 1;
                    H(a, 0x32) = H(a, 0x8A);
                }
                break;
            }
            break;
        case 4:
            f_UpdateLaughingDoorEntrance(a);
            break;
        case 5:
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(a);
            }
            f_UpdateEntranceContactIndicator(a, 0x67);
            break;
        case 6:
            switch (a[0x5E]) {
            case 0:
                switch (a[5]) {
                case 0:
                    if (g_EventMythicalTowerOfCourage == 1) {
                        a[5] = 1;
                        f_SpawnMovingTransientEffectAtFixedPosition(0x20A, a + 0x2C, -0x20, a + 0x54);
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                case 1:
                    if (g_EventMythicalTowerOfCourage >= 2) {
                        a[0x5E] = 1;
                        a[5] = 0;
                    }
                    if (!(g_FrameCounter & 0xF)) {
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                }
                a[1] = 0;
                break;
            case 1:
                f_UpdateMythicalTowerEntranceTransition(a);
                f_UpdateEntranceContactIndicator(a, 0x6A);
                break;
            case 2:
                f_UpdateOpenedMythicalTowerEntranceTransition(a);
                f_UpdateEntranceContactIndicator(a, 0x6A);
                break;
            }
            break;
        case 7:
            if (D_800BF9DB & 2) {
                f_UpdateUnlockedPersistentDoorTransition(a);
            } else {
                f_UpdateLockedPersistentDoorPrompt(a);
            }
            break;
        case 8:
            if (D_800BF9DB & 4) {
                f_UpdateUnlockedPersistentDoorTransition(a);
            } else {
                f_UpdateLockedPersistentDoorPrompt(a);
            }
            break;
        case 9:
            if (D_800BF9DB & 8) {
                f_UpdateUnlockedPersistentDoorTransition(a);
            } else {
                f_UpdateLockedPersistentDoorPrompt(a);
            }
            break;
        case 10:
            if (D_800BF9DB & 0x10) {
                f_UpdateUnlockedPersistentDoorTransition(a);
            } else {
                f_UpdateLockedPersistentDoorPrompt(a);
            }
            break;
        case 11:
        case 12:
        case 13:
            f_UpdatePairedAreaDoorTransition(a);
            break;
        case 14:
            f_UpdateContactGatedPairedAreaDoorTransition(a);
            break;
        case 15:
            f_UpdateKainenDoorEntrance(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80126140(u8 *a) {
    u8 *e = g_Tomba;
    s32 k = a[5];

    switch (k) {
    case 0:
        if (e[0x2A] == a[0x2A] && e[5] == 0) {
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        a[5] = 2;
        a[0x29] = k;
        g_TransitionDirection = (k - a[0x5F]) * 16;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(a, e) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (e[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
}

void func_8012623C(u8 *a) {
    u8 *e = g_Tomba;
    s32 k = a[5];

    switch (k) {
    case 0:
        if (e[0x2A] == a[0x2A] && e[5] == 0) {
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        a[5] = 2;
        a[0x29] = k;
        g_TransitionDirection = (k - a[0x5F]) * 16;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(a, e) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (e[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
    if (g_TimeStopped == 0) {
        f_UpdateEntranceContactIndicator(a, 0x48);
    }
}

void func_80126354(s32 arg0) {
    f_UpdateInteriorEntranceDoorTransition();
    f_UpdateEntranceContactIndicator(arg0, 0x52);
}

/* Keeps the Coal Mining Town entrance contact prompt active until both opening sequences have completed, then
 * switches the actor to its opened state. */
void f_UpdateCoalMiningTownEntranceContactState(u8 *a) {
    if (((D_800BF9FD >> 2) & 3) == 3) {
        a[0x5E] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
    } else {
        f_UpdateEntranceContactIndicator(a, 0x4A);
    }
}

void func_801263D4(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        M2C_FIELD(arg0, u8 *, 5) = 1U;
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(arg0, u16 *, 0x8A);
    }
}

/* Routes the Coal Mining Town entrance among contact, opened-transition, and interior handoff states after
 * both opening-complete bits are set. */
void f_UpdateCoalMiningTownEntranceInteractionState(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        if (((D_800BF9FD >> 2) & 3) == 3) {
            a[0x5E] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        } else {
            f_UpdateEntranceContactIndicator(a, 0x4A);
        }
        break;
    case 1:
        f_RunPullAndOpenEntranceCompletionSequence(a);
        break;
    case 2:
        if (a[5] == 0) {
            a[5] = 1;
            M2C_FIELD(a, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x8A);
        }
        break;
    }
}

void func_801264B4(s32 arg0) {
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition();
    }
    f_UpdateEntranceContactIndicator(arg0, 0x67);
}

/* Updates the Mythical Tower entrance's event-driven visual state and forwards active opening/closing
 * behavior to the doorway transition helpers. */
void f_UpdateMythicalTowerEntranceEffect(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (g_EventMythicalTowerOfCourage == 1) {
                a[5] = 1;
                f_SpawnMovingTransientEffectAtFixedPosition(0x20A, a + 0x2C, -0x20, a + 0x54);
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        case 1:
            if (g_EventMythicalTowerOfCourage >= 2) {
                a[0x5E] = 1;
                a[5] = 0;
            }
            if (!(g_FrameCounter & 0xF)) {
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        }
        a[1] = 0;
        break;
    case 1:
        f_UpdateMythicalTowerEntranceTransition(a);
        f_UpdateEntranceContactIndicator(a, 0x6A);
        break;
    case 2:
        f_UpdateOpenedMythicalTowerEntranceTransition(a);
        f_UpdateEntranceContactIndicator(a, 0x6A);
        break;
    }
}

#define F(p, o) (*(void (**)())((u8 *)(p) + (o)))
extern u8 *f_AllocateActorRecordByType();
void func_80126D50(u8 *a);
void func_801273AC(void *arg0);
void f_UpdatePipeAreaInteractiveSceneryActor();
void func_80126608(u8 *a0)
{
    u8 *a = a0;
    u8 *p;
    u8 *q;
    u8 *r;
    u8 *t;

    if (a[2] == 0x13) {
        p = f_AllocateActorRecordByType(2, 4, 0);
        if (p == NULL) {
            return;
        }
        F(p, 0x1C) = func_80126D50;
    } else {
        p = f_AllocateActorRecordByType(2, 3, 1);
        if (p == NULL) {
            return;
        }
        F(p, 0x1C) = func_801273AC;
    }
    p[2] = a[2];
    p[3] = a[3];
    p[0x47] = 1;
    p[0x2A] = a[0x2A];
    q = f_AllocateActorRecordByType(1, 4, 0);
    if (q == NULL) {
        return;
    }
    F(q, 0x1C) = f_UpdatePipeAreaInteractiveSceneryActor;
    q[2] = 0x17;
    q[3] = a[3];
    q[0x47] = 0;
    q[0x2A] = a[0x2A];
    r = f_AllocateActorRecordByType(1, 4, 0);
    if (r == NULL) {
        return;
    }
    F(r, 0x1C) = f_UpdatePipeAreaInteractiveSceneryActor;
    r[2] = 0x17;
    r[3] = a[3];
    r[0x47] = 1;
    r[0x2A] = a[0x2A];
    if (a[3] == 0 || a[3] == 4) {
        t = f_AllocateActorRecordByType(1, 4, 0);
    } else {
        t = f_AllocateActorRecordByType(1, 3, 1);
    }
    if (t == NULL) {
        return;
    }
    F(t, 0x1C) = f_UpdatePipeAreaInteractiveSceneryActor;
    t[2] = 0x17;
    t[3] = a[3];
    t[0x47] = 2;
    t[0x2A] = a[0x2A];
    P(a, 0x10) = p;
    P(p, 0x10) = a;
    P(a, 0x14) = q;
    P(p, 0x14) = r;
    P(q, 0x10) = a;
    P(r, 0x10) = p;
    P(t, 0x10) = r;
    P(t, 0x14) = q;
    P(t, 0x3C) = p;
    P(q, 0x14) = r;
    P(q, 0x3C) = t;
    P(r, 0x14) = q;
    P(r, 0x3C) = t;
}

extern u16 g_CameraYaw;
void func_801267E8(u8 *a)
{
    s16 v;

    v = H(P(a, 0x14), 0x4A);
    switch (a[5]) {
    case 0:
        if (v != 0) {
            P(a, 0x10)[0x5E] = 2;
            P(a, 0x10)[0x46] = a[0x46];
            a[5] = 1;
        } else if (a[0x5E] == 2) {
            a[5] = 2;
        }
        break;
    case 1:
        if (a[0x46] == 0) {
            H(P(a, 0xC4), 0xC) += v / 62;
        } else {
            H(P(a, 0xC4), 0xC) -= v / 62;
        }
        if (v == 0) {
            a[5] = 0;
            P(a, 0x10)[0x5E] = 0;
        } else if (v >= 0x1F00) {
            H(a, 0x60)++;
            if (H(a, 0x60) >= 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                H(a, 0x60) = 0;
            }
        } else {
            H(a, 0x60)++;
            if (H(a, 0x60) >= ((0x1F00 - v) >> 7) + 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                H(a, 0x60) = 0;
            }
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            H(P(a, 0xC4), 0xC) += v / 62;
        } else {
            H(P(a, 0xC4), 0xC) -= v / 62;
        }
        if (a[0x5E] == 0) {
            a[5] = 0;
        }
        break;
    }
    if ((u32)(a[3] - 7) >= 2 || a[0x47] == 1) {
        if (f_TestAndQueueActorForRenderMode2(a)) {
            H(P(a, 0xC8), 0xA) = -g_CameraYaw - U(a, 0x56);
            f_UpdateActorUnscaledModelTransforms(a);
            a[0x29] = 0;
        }
    }
}

typedef struct { u16 a, b, c, d; s16 e; } Row6A80;
extern Row6A80 D_801375C4[];
extern u8 D_801375E4[][2];
void func_80126A80(u8 *a)
{
    s32 i;

    if (a[3] == 2) {
        a[8] = 2;
    } else {
        a[8] = 3;
    }
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = a[8];
    a[0xD] = 4;
    a[0] = 1;
    a[0xB] = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0x46] = 0;
    a[4]++;
    a[0x2A] = D_801375E4[a[3]][0];
    for (i = 0; i < a[8]; i++) {
        PART(a, i) = f_AllocateActorModelPart();
        H(PART(a, i), 6) = D_801375C4[i].a;
        H(PART(a, i), 0) = D_801375C4[i].b;
        H(PART(a, i), 2) = D_801375C4[i].c;
        H(PART(a, i), 4) = D_801375C4[i].d;
        H(PART(a, i), 8) = 0;
        H(PART(a, i), 0xA) = 0;
        H(PART(a, i), 0xC) = 0;
        f_SetActorPartModel(PART(a, i), 0xC, D_801375C4[i].e);
        if (i == 2) {
            P(a, 0xC8)[0x3F] = 0x40;
        } else {
            PART(a, i)[0x3F] = 0;
        }
    }
    H(a, 0x60) = 0;
}

extern s16 D_80137600[];
/* func_80126EB0, inlined */
static inline void inl_80126EB0(u8 *a) {
    if (a[3] == 1) {
        M2C_FIELD(a, s16 *, 0x56) = 0x180;
    } else if (a[3] == 2) {
        M2C_FIELD(a, s16 *, 0x56) = 0xB9A;
    } else if (a[3] == 3) {
        M2C_FIELD(a, s16 *, 0x56) = 0xA0;
    }
    a[0x47] = 0;
    func_80126608(a);
    M2C_FIELD(a, s16 *, 0x80) = 0x32;
    M2C_FIELD(a, s16 *, 0x82) = 0x64;
    M2C_FIELD(a, s16 *, 0x84) = D_80137600[a[3]] + 0x5A;
    M2C_FIELD(a, s16 *, 0x86) = D_80137600[a[3]] + 0xDC;
}
void func_80126C1C(u8 *a) {
    switch (a[4]) {
    case 0:
        func_80126A80(a);
        inl_80126EB0(a);
        M2C_FIELD(a, s16 *, 0x32) += 0xAF;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        func_801267E8(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    s16 x, y, z;
} AVec3;
extern AVec3 D_80137614[];
extern s16 D_8013764C[];
/* func_80126F60, inlined */
static inline void inl_80126F60(u8 *a) {
    u8 *p;

    M2C_FIELD(a, s16 *, 0x2E) = D_80137614[a[3]].x;
    M2C_FIELD(a, s16 *, 0x32) = D_80137614[a[3]].y;
    M2C_FIELD(a, s16 *, 0x36) = D_80137614[a[3]].z;
    p = M2C_FIELD(a, u8 **, 0x10);
    M2C_FIELD(a, s16 *, 0x54) = M2C_FIELD(p, s16 *, 0x54);
    M2C_FIELD(a, s16 *, 0x56) = M2C_FIELD(p, s16 *, 0x56);
    M2C_FIELD(a, s16 *, 0x58) = M2C_FIELD(p, s16 *, 0x58);
    M2C_FIELD(a, s16 *, 0x80) = 0x32;
    M2C_FIELD(a, s16 *, 0x82) = 0x64;
    M2C_FIELD(a, s16 *, 0x84) = D_8013764C[a[3]] + 0x5A;
    M2C_FIELD(a, s16 *, 0x86) = D_8013764C[a[3]] + 0xDC;
}
void func_80126D50(u8 *a) {
    switch (a[4]) {
    case 0:
        func_80126A80(a);
        inl_80126F60(a);
        M2C_FIELD(a, s16 *, 0x32) += 0xAF;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        func_801267E8(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80126EB0(u8 *a) {
    if (a[3] == 1) {
        M2C_FIELD(a, s16 *, 0x56) = 0x180;
    } else if (a[3] == 2) {
        M2C_FIELD(a, s16 *, 0x56) = 0xB9A;
    } else if (a[3] == 3) {
        M2C_FIELD(a, s16 *, 0x56) = 0xA0;
    }
    a[0x47] = 0;
    func_80126608(a);
    M2C_FIELD(a, s16 *, 0x80) = 0x32;
    M2C_FIELD(a, s16 *, 0x82) = 0x64;
    M2C_FIELD(a, s16 *, 0x84) = D_80137600[a[3]] + 0x5A;
    M2C_FIELD(a, s16 *, 0x86) = D_80137600[a[3]] + 0xDC;
}

void func_80126F60(u8 *a) {
    u8 *p;

    M2C_FIELD(a, s16 *, 0x2E) = D_80137614[a[3]].x;
    M2C_FIELD(a, s16 *, 0x32) = D_80137614[a[3]].y;
    M2C_FIELD(a, s16 *, 0x36) = D_80137614[a[3]].z;
    p = M2C_FIELD(a, u8 **, 0x10);
    M2C_FIELD(a, s16 *, 0x54) = M2C_FIELD(p, s16 *, 0x54);
    M2C_FIELD(a, s16 *, 0x56) = M2C_FIELD(p, s16 *, 0x56);
    M2C_FIELD(a, s16 *, 0x58) = M2C_FIELD(p, s16 *, 0x58);
    M2C_FIELD(a, s16 *, 0x80) = 0x32;
    M2C_FIELD(a, s16 *, 0x82) = 0x64;
    M2C_FIELD(a, s16 *, 0x84) = D_8013764C[a[3]] + 0x5A;
    M2C_FIELD(a, s16 *, 0x86) = D_8013764C[a[3]] + 0xDC;
}

void func_8012702C(u8 *a)
{
    u8 t;

    U(a, 0x4A) = U(P(a, 0x14), 0x4A);
    t = P(a, 0x14)[0x46];
    a[0x46] = t;
    switch (a[5]) {
    case 0:
        if (H(a, 0x4A) != 0) {
            P(a, 0x10)[0x5E] = 2;
            P(a, 0x10)[0x46] = a[0x46];
            a[5] = 1;
        } else if (a[0x5E] == 2) {
            a[5] = 2;
        }
        break;
    case 1:
        if (t == 0) {
            H(P(a, 0xC0), 0xC) += H(a, 0x4A) / 62;
        } else {
            H(P(a, 0xC0), 0xC) -= H(a, 0x4A) / 62;
        }
        if (H(a, 0x4A) == 0) {
            a[5] = 0;
            P(a, 0x10)[0x5E] = 0;
        } else if (H(a, 0x4A) >= 0x1F00) {
            H(a, 0x60)++;
            if (H(a, 0x60) >= 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                H(a, 0x60) = 0;
            }
        } else {
            H(a, 0x60)++;
            if (H(a, 0x60) >= ((0x1F00 - H(a, 0x4A)) >> 7) + 7) {
                f_PlaySoundEffect(0x82, 0, 0);
                H(a, 0x60) = 0;
            }
        }
        break;
    case 2:
        if (t == 0) {
            H(P(a, 0xC0), 0xC) += H(a, 0x4A) / 62;
        } else {
            H(P(a, 0xC0), 0xC) -= H(a, 0x4A) / 62;
        }
        if (a[0x5E] == 0) {
            a[5] = 0;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* func_8012749C, inlined */
static inline void Step_7298(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 3) == 0) {
        a[0xB] = 0;
        a[0xD] |= 4;
        M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0x40;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        M2C_FIELD(a, s16 *, 0x4A) = 0;
        M2C_FIELD(a, s16 *, 0x60) = 0;
        a[4]++;
    }
}
void func_80127298(a)
    u8 *a;
{
    u8 *r;

    switch (a[4]) {
    case 0:
        Step_7298(a);
        a[0x47] = 0;
        r = f_AllocateActor(a, 1, 4, 0x15);
        if (r != NULL) {
            *(void **)(r + 0x1C) = f_UpdatePipeAreaBridgeActor;
            *(u8 **)(a + 0x3C) = r;
        }
        func_80126608(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        func_8012702C(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801273AC(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 3) == 0) {
            M2C_FIELD(arg0, s8 *, 0xB) = 0;
            M2C_FIELD(arg0, u8 *, 0xD) = (u8) (M2C_FIELD(arg0, u8 *, 0xD) | 4);
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s8 *, 0x3F) = 0x40;
            M2C_FIELD(arg0, s8 *, 0x29) = 0;
            M2C_FIELD(arg0, s8 *, 0x2B) = 0;
            M2C_FIELD(arg0, s8 *, 0x5E) = 0;
            M2C_FIELD(arg0, s16 *, 0x4A) = 0;
            M2C_FIELD(arg0, s16 *, 0x60) = 0;
            M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        }
        M2C_FIELD(arg0, s16 *, 0x2E) = 0x4180;
        M2C_FIELD(arg0, s16 *, 0x32) = -0x19F2;
        M2C_FIELD(arg0, s16 *, 0x36) = 0x2340;
        f_UpdateActorUnscaledModelTransforms(arg0);
        return;
    case 1:
        func_8012702C(arg0);
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

void func_8012749C(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 3) == 0) {
        a[0xB] = 0;
        a[0xD] |= 4;
        M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0x40;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        M2C_FIELD(a, s16 *, 0x4A) = 0;
        M2C_FIELD(a, s16 *, 0x60) = 0;
        a[4]++;
    }
}

void func_8012750C(u8 *a) {
    u8 *p;

    a[0x47] = 0;
    p = f_AllocateActor((s32)a, 1, 4, 0x15);
    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaBridgeActor;
        M2C_FIELD(a, u8 **, 0x3C) = p;
    }
    func_80126608(a);
}

void func_80127560(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x2E) = 0x4180;
    M2C_FIELD(arg0, s16 *, 0x32) = -0x19F2;
    M2C_FIELD(arg0, s16 *, 0x36) = 0x2340;
}

s32 func_8012757C(u8 *a)
{
    s32 v;

    switch (a[7]) {
    case 0:
        v = H(a, 0x58);
        if (v == 0) {
            goto one;
        }
        if (v == -0x400) {
            goto one;
        }
        a[7] = 1;
        H(a, 0x44) = 0;
    case 1:
        H(a, 0x44) += 4;
        if (H(a, 0x44) > 0x20) {
            H(a, 0x44) = 0x20;
        }
        H(a, 0x58) += H(a, 0x44);
        if (H(a, 0x58) > 0) {
            H(a, 0x58) = 0;
            a[7]++;
        } else {
            a[0xBF] = 2;
        }
        break;
    case 2:
        a[7]++;
        H(a, 0x42) = 8;
        D_800E807E_u8 = 1;
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
    case 3:
        H(P(a, 0xC0), 2) = ((g_FrameCounter & 3) - 2) * 12;
        H(a, 0x42)--;
        if (H(a, 0x42) == 0) {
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

static inline s32 BridgeShake(u8 *a)
{
    switch (a[7]) {
    case 0:
        H(a, 0x42) = 8;
        a[7] = 1;
        a[0xBF] = 2;
        D_800E807E_u8 = 1;
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
    case 1:
        H(P(a, 0xC0), 2) = ((g_FrameCounter & 3) - 2) * 12;
        H(a, 0x42)--;
        if (H(a, 0x42) == 0) {
            D_800E807E_u8 = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Animates the Pipe Area bridge between lowered and raised states, including model displacement, impact
 * shake, vibration flagging, and movement sounds. */
void f_UpdatePipeAreaBridgeMotion(u8 *a)
{
    u8 *q;
    s32 r;

    q = P(a, 0x10);
    switch (a[6]) {
    case 0:
        if (H(q, 0x4A) != 0) {
            if (q[0x46] == 0) {
                if (H(a, 0x58) < -0x2FF) {
                    H(a, 0x58) += H(q, 0x4A) >> 9;
                } else {
                    H(a, 0x58) += H(q, 0x4A) >> 8;
                    if (H(a, 0x58) > 0) {
                        H(a, 0x58) = 0;
                        a[6] = 2;
                        a[7] = 0;
                    }
                }
                a[0xBF] = 1;
            } else {
                H(a, 0x58) -= H(q, 0x4A) >> 9;
                if (H(a, 0x58) < -0x400) {
                    H(a, 0x58) = -0x400;
                } else {
                    a[0xBF] = 1;
                }
            }
        } else if (H(a, 0x58) >= -0x2FF) {
            a[6] = 1;
            a[7] = 0;
        }
        break;
    case 1:
        r = ((s32 (*)())func_8012757C)(a, q);
        goto chk;
    case 2:
        r = BridgeShake(a);
    chk:
        if (r) {
            a[6] = 3;
        }
        break;
    case 3:
        if (H(q, 0x4A) != 0 && q[0x46] == 1) {
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
    if ((a[0xBF] == 1 && H(a, 0x60) >= 0x1F) || (a[0xBF] == 2 && H(a, 0x60) >= 0xF)) {
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        H(a, 0x60) = 0;
    }
    if (a[0xBF]) {
        if ((H(q, 0x4A) >> 10) >= 4) {
            H(a, 0x60)++;
        }
        a[0xBF] = 0;
    }
}

extern u8 D_80137660[];
/* Runs the one-time bridge reveal camera: interpolate to the bridge, wait for bridge motion to stop, pause,
 * restore the prior camera, and finish scripted audio. */
s32 f_UpdatePipeAreaBridgeRevealCamera(u8 *a) {
    u8 *g = g_CameraState_u8Array;
    s32 pad[4];

    switch (a[0x5E]) {
    case 0:
        f_SetCameraMode(7);
        H(g, 0x3A) = g_TombaX_u16;
        H(g, 0x3E) = g_TombaY;
        H(g, 0x42) = g_TombaZ; 
        f_StartCameraTransformInterpolation(g, D_80137660, 0x40);
        a[0x5E]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(g) == 1) {
            a[0x5E]++;
        }
        break;
    case 2:
        if (H(*(u8 **)(a + 0x10), 0x4A) == 0) {
            H(a, 0x40) = 0x30;
            a[0x5E]++;
        }
        break;
    case 3:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
        } else {
            f_RestorePreviousCameraMode();
            a[0x5E]++;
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
void f_UpdatePipeAreaBridgeActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 4) != 0) {
            break;
        }
        a[0xD] |= 4;
        (*(u8 **)(a + 0xC0))[0x3F] = 0x10;
        a[0] = 1;
        a[4]++;
        if (g_TimeStopped != 0) {
            H(*(u8 **)(a + 0xC0), 0) = 0;
            H(a, 0x2E) = 0x4828;
        } else {
            H(*(u8 **)(a + 0xC0), 0) = 0x420;
            H(a, 0x2E) = 0x4408;
        }
        H(a, 0x80) = 0x470;
        H(a, 0x82) = 0x8E0;
        H(a, 0x84) = 0x28;
        H(a, 0x86) = 0x50;
        H(a, 0x32) = -0x1A9A;
        H(a, 0x36) = 0x2340;
        __asm__ volatile("");
        g = (u8 *)&g_GameState;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        H(a, 0x44) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0;
        a[0xBF] = 0;
        H(a, 0x60) = 0;
        if (g[0x18A] == 0x18 || g[1] == 0xD || g[3] != 0) {
            H(a, 0x58) = 0;
        } else {
            H(a, 0x58) = -0x400;
        }
        break;
    case 1:
        g = (u8 *)&g_GameState;
        if ((g[0x18A] == 0x18 || g[3] != 0) && H(a, 0x58) == 0) {
            f_UpdateActorUnscaledModelTransforms(a);
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            break;
        }
        switch (a[5]) {
        case 0:
            if (D_800BFA06 & 4) {
                a[5] = 3;
            } else {
                a[5] = 1;
            }
            break;
        case 1:
            {
            u8 *g1 = (u8 *)&g_GameState;
            if (g1[0x196] & 4) {
                g1[0x180] |= 2;
                a[0x5E] = 0;
                a[5]++;
            }
            }
            break;
        case 2:
            if (f_UpdatePipeAreaBridgeRevealCamera(a) != 0) {
                u8 *g2 = (u8 *)&g_GameState;
                g2[0x180] &= 0xFD;
                a[5]++;
            }
            break;
        }
        f_UpdatePipeAreaBridgeMotion(a);
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s8 D_800E807E;
s32 func_80127DC4(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7]++;
        a[0xBF] = 2;
        M2C_FIELD(a, s16 *, 0x42) = 8;
        D_800E807E = 1;
        if (g_InteriorTransitionGate == 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
    case 1:
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 2) = ((g_FrameCounter & 3) - 2) * 12;
        if (--M2C_FIELD(a, s16 *, 0x42) == 0) {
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
static inline void mud_sync(u8 *a) {
    u8 *c = P(P(a, 0x10), 0xC0);

    H(a, 0x88) = 0;
    H(a, 0x8A) = U(c, 0x3A) - 0x28;
    H(a, 0x8C) = 0;
    f_TransformPointByModelPart(c, a + 0x88, a + 0x90);
    H(a, 0x2E) = H(a, 0x90);
    H(a, 0x32) = H(a, 0x92);
    H(a, 0x36) = H(a, 0x94);
    f_UpdateActorUnscaledModelTransforms(a);
}
/* Keeps persistent pickups attached to moving Pipe Area carriers, recreates indexed rewards when eligible,
 * records mudball surprise bits, and starts event 0x4C, What's Inside the Mud?.\n\nEvent ownership atlas:
 * starts 0x4C What's Inside the Mud?. */
void f_UpdatePipeAreaMudballSurpriseCarrierActor(u8 *a)
{
    GameState *g;
    MudEnt *t;
    u8 *p;
    s32 r;
    s32 k;
    s32 n;
    u8 *a_p = a;
    u8 *p_f;
    u8 *p_f_f;

    switch (a_p[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a_p, 0xC, 5) != 0) {
            break;
        }
        a_p[0xD] |= 4;
        P(a_p, 0xC0)[0x3F] = 0x10;
        H(P(a_p, 0xC0), 2) = 0x2C8;
        if (a_p[3] == 3) {
            H(a_p, 0x56) = -0x400;
        } else if (a_p[3] == 9) {
            H(a_p, 0x56) = 0x200;
        } else {
            H(a_p, 0x56) = 0;
        }
        H(a_p, 0x54) = 0;
        H(a_p, 0x58) = 0;
        a_p[0] = 1;
        H(a_p, 0x80) = 0x82;
        H(a_p, 0x82) = 0x104;
        H(a_p, 0x84) = 0x19;
        a_p[0x29] = 0;
        a_p[0x2B] = 0;
        a_p[0x5E] = 0;
        H(a_p, 0x86) = 0x32;
        a_p[4]++;
        __asm__ volatile("");
        g = &g_GameState;
        if (g->pad1[2] != 0) {
            a_p[0xBF] = 2;
        } else {
            t = D_8013766C;
            if (f_TestWorldOrOtherPickupCollectedBit(t[a_p[3]].h2, 1) == 0) {
                if (a_p[3] == 2) {
                W(a_p, 0x14) = f_SpawnAreaIndexedPersistentPickupAlternateMode(a_p, 0);
                a_p[0xBF] = 2;
            } else if (a_p[3] == 4) {
                W(a_p, 0x14) = f_SpawnAreaIndexedPersistentPickupAlternateMode(a_p, 1);
                a_p[0xBF] = 3;
            } else if (a_p[3] == 6) {
                W(a_p, 0x14) = f_SpawnAreaIndexedPersistentPickupAlternateMode(a_p, 2);
                a_p[0xBF] = 3;
            } else {
                p = f_AllocateActor(a_p, 2, 2, 8);
                if (p != NULL) {
                    P(p, 0x1C) = D_80040558;
                    H(p, 0x88) = 0;
                    H(p, 0x8A) = 0x2C8;
                    H(p, 0x8C) = 0;
                    p[0x5E] = 2;
                    H(p, 0xE) = t[a_p[3]].h2;
                    p[3] = t[a_p[3]].b4;
                    H(p, 0x68) = t[a_p[3]].h6;
                    H(p, 0x60) = t[a_p[3]].h8;
                    if (H(p, 0x68) == 0) {
                        H(p, 0x62) = 1;
                    } else {
                        H(p, 0x62) = 4;
                    }
                    H(p, 0x64) = 2;
                    p[0x2A] = 0;
                }
                P(a_p, 0x14) = p;
                a_p[0xBF] = 0;
            }
            } else {
                g->pad1[0x18B] &= 0xE3;
                a_p[0xBF] = 1;
                W(a_p, 0x14) = 0;
            }
        }
        mud_sync(a_p);
        break;
    case 1:
        H(a_p, 0x4A) = H(P(a_p, 0x10), 0x4A);
        switch (a_p[5]) {
        case 0:
            if (a_p[0x29] != 0) {
                P(a_p, 0x10)[0xBF] = 1;
                a_p[5]++;
            } else if (a_p[0x5E] != 0) {
                P(a_p, 0x10)[0xBF] = 1;
                a_p[5] = 2;
            }
            break;
        case 1:
            if (a_p[0x29] != 0) {
                P(a_p, 0x10)[0xBF] = 1;
                if (a_p[0x29] == 1) {
                    u8 *e = g_Tomba;
                    if (e[0x145] == 0) {
                        W(e, 0x30) += H(P(a_p, 0x10), 0x4A) << 8;
                    }
                }
            } else {
                P(a_p, 0x10)[0xBF] = 0;
                a_p[5] = 0;
            }
            break;
        case 2:
            if (a_p[0x5E] != 0) {
                P(a_p, 0x10)[0xBF] = 1;
            } else {
                P(a_p, 0x10)[0xBF] = 0;
                a_p[5] = 0;
            }
            break;
        }
        a_p[0x29] = 0;
        mud_sync(a_p);
        if (f_TestAndQueueActorForRenderWithYOffset(a_p, 0x2C8) == 0) {
            f_QueueClass4ActorForRender(a_p);
        }
        if ((k = a_p[0xBF]) == 0) {
            if (f_TestWorldOrOtherPickupCollectedBit(D_8013766C[a_p[3]].h2, 1) != 0) {
                a_p[0xBF] = 1;
                W(a_p, 0x14) = 0;
            }
        } else if (k == 1) {
            p_f = P(a_p, 0x10);
            if (p_f[0x46] != 0 || H(p_f, 0x4A) == 0) {
                break;
            }
            switch (a_p[3]) {
            case 1:
                r = 0;
                n = 2;
                if (H(a_p, 0x32) >= -0x7CF) {
                    g = &g_GameState;
                    if (!((g->pad1[0x18B] >> n) & 1)) {
                        r = func_80112948(a_p);
                        g->pad1[0x18B] |= 4;
                        a_p[0xBF] = 2;
                    }
                }
                W(a_p, 0x14) = r;
                break;
            case 2:
                r = 0;
                n = 3;
                if (H(a_p, 0x32) >= -0x7CF) {
                    g = &g_GameState;
                    if (!((g->pad1[0x18B] >> n) & 1)) {
                        r = func_80112948(a_p);
                        g->pad1[0x18B] |= 8;
                        a_p[0xBF] = 2;
                    }
                }
                W(a_p, 0x14) = r;
                break;
            case 4:
                r = 0;
                n = 4;
                if (H(a_p, 0x32) >= -0x7CF) {
                    g = &g_GameState;
                    if (!((g->pad1[0x18B] >> n) & 1)) {
                        r = func_80112948(a_p);
                        g->pad1[0x18B] |= 0x10;
                        a_p[0xBF] = 2;
                    }
                }
                W(a_p, 0x14) = r;
                break;
            }
        } else if (k == 2) {
            p_f = P(a_p, 0x14);
            if (p_f == NULL) {
                break;
            }
            if (p_f[4] == 2) {
                switch (a_p[3]) {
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
                a_p[0xBF] = 1;
            } else {
                H(p_f, 0x2E) = H(a_p, 0x2E);
                H(P(a_p, 0x14), 0x32) = H(a_p, 0x32) + 0x2B8;
                H(P(a_p, 0x14), 0x36) = H(a_p, 0x36);
            }
        } else if (k == 3) {
            p_f_f = P(a_p, 0x14);
            if (p_f_f != NULL && p_f_f[4] == 2) {
                switch (a_p[3]) {
                case 4:
                    { GameState *g4 = &g_GameState; g4->pad1[0x19E] |= 1; }
                    break;
                case 6:
                    { GameState *g5 = &g_GameState; g5->pad1[0x19E] |= 2; }
                    break;
                }
                f_StartEvent(0x4C);
                a_p[0xBF] = 1;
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

void func_8012866C(u8 *a) {
    s16 *v = g_ScratchVectorA_s16Array;
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    func_80051D20(p, a + 0x88, v);
    M2C_FIELD(a, s16 *, 0x2E) = v[0];
    M2C_FIELD(a, s16 *, 0x32) = v[1];
    M2C_FIELD(a, s16 *, 0x36) = v[2];
    M2C_FIELD(a, s16 *, 0x56) = M2C_FIELD(p, s16 *, 0x56);
    f_UpdateActorUnscaledModelTransforms(a);
}

typedef struct {
    s16 x, y, z;
} SVec3T;
extern SVec3T g_ScratchVectorA_SVec3T;
void f_UpdatePipeAreaPersistentSceneryRewardActor();
/* Copies a linked carrier transform into an attached pickup/effect and, for the reviewed subtype, creates the
 * persistent scenery reward actor when its PipeAreaStuff2 bit is clear. */
void f_UpdateMudballAttachedPickupActor(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);
    u8 *e;

    func_80051D20(p, a + 0x88, &g_ScratchVectorA_SVec3T);
    M2C_FIELD(a, s16 *, 0x2E) = g_ScratchVectorA_SVec3T.x;
    M2C_FIELD(a, s16 *, 0x32) = g_ScratchVectorA_SVec3T.y;
    M2C_FIELD(a, s16 *, 0x36) = g_ScratchVectorA_SVec3T.z;
    M2C_FIELD(a, s16 *, 0x56) = M2C_FIELD(p, s16 *, 0x56);
    f_UpdateActorUnscaledModelTransforms(a);
    if (M2C_FIELD(a, s16 *, 0xE) == 5 && !(D_800BFA06 & 1)) {
        e = f_AllocateActor(a, 0, 2, 0x1E);
        if (e != NULL) {
            M2C_FIELD(e, void **, 0x1C) = f_UpdatePipeAreaPersistentSceneryRewardActor;
            e[3] = 0;
            a[0] = 3;
        }
    }
}

/* Spawns an indexed persistent pickup from a carrier when it is above the height threshold and its
 * PipeAreaStuff bit is clear, then records that bit. */
s32 f_SpawnPipeAreaPersistentPickupFromCarrier(void *arg0, s32 arg1) {
    s32 var_a0;

    var_a0 = 0;
    if ((M2C_FIELD(arg0, s16 *, 0x32) >= -0x7CF) && !(((s32) g_GameState.pad1[0x18B] >> arg1) & 1)) {
        var_a0 = func_80112948(arg0);
        g_GameState.pad1[0x18B] |= 1 << arg1;
        M2C_FIELD(arg0, s8 *, 0xBF) = 2;
    }
    return var_a0;
}

s32 func_80128864(u8 *a, s16 b, u8 *p) {
    u8 *g = (u8 *)&g_GameState;
    s16 y = b;
    s32 r1, g1, b1, r2, g2, b2;
    s32 d;

    if (!(HU(g, 0x5E6) & 2) && g[1] < 0xF) {
        y = b + H(a, 0x40);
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
                if (H(a, 0x42) == 0) {
                    H(a, 0x40)--;
                } else {
                    H(a, 0x40)++;
                }
                if (H(a, 0x40) >= 0) {
                    H(a, 0x42) = 1 - H(a, 0x42);
                } else if (H(a, 0x40) < -0x9F) {
                    H(a, 0x42) = 1 - H(a, 0x42);
                }
            }
            d = H(a, 0x40) >> 2;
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
s32 func_80133F38(u8 *poly, u8 *v, s32 dz);
#define H8(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define UH8(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define B8(o) (((u8 *)PP)[o])
void func_80128B08(u8 *a)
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

    h = H8(a, 0x6C);
    h = h / 2;
    o = *(u8 **)(a + 0xC0);
    nh = -h;
    VV[0].vx = nh;
    VV[1].vx = h;
    VV[2].vx = nh;
    VV[3].vx = h;
    if (a[0x47] != 2) {
        PP->code = 0x3C;
        PP->tpage = UH8(a, 0x60);
        PP->clut = UH8(a, 0x62);
        t0 = UH8(a, 0x68);
        t1 = UH8(a, 0x6A);
        PP->uv0 = t0;
        PP->uv1 = t1;
        B8(0x24) = B8(0xC);
        B8(0x30) = B8(0x18);
        B8(0x25) = B8(0xD) + 10;
        B8(0x31) = B8(0x19) + 10;
        VV[0].vy = UH8(o, 0x3A);
        VV[0].vz = 0;
        VV[1].vy = UH8(o, 0x3A);
        VV[1].vz = 0;
        VV[2].vy = UH8(o, 0x3A) + 0x32;
        VV[2].vz = 0x14;
        VV[3].vy = UH8(o, 0x3A) + 0x32;
        VV[3].vz = 0x14;
        dz = func_80128864(a, UH8(o, 0x30) + VV[0].vy, (u8 *)PP);
        if (a[3] >= 0xB) {
            dz = 0x20;
        }
        func_80133F38((u8 *)0x1F800000, (u8 *)0x1F800034, (s16)dz);
        u0 = UH8(a, 0x64);
        u1 = UH8(a, 0x66);
        u2 = UH8(a, 0x68);
        u3 = UH8(a, 0x6A);
        VV[2].vz = 0;
        VV[3].vz = 0;
        VV[0].vy = UH8(o, 0x3A) - 0x50;
        VV[1].vy = UH8(o, 0x3A) - 0x50;
        VV[2].vy = UH8(o, 0x3A);
        VV[3].vy = UH8(o, 0x3A);
        n = (u16)(UH8(o, 0x3A) / 80);
        PP->uv0 = u0;
        PP->uv1 = u1;
        PP->uv2 = u2;
        PP->uv3 = u3;
        for (i = 0; i <= n + 2; i++) {
            if (H8(a, 0x7E) != 0) {
                s32 r, q;
                s32 nh2;
                r = (H8(a, 0x7E) * rsin(H8(a, 0x7C))) >> 12;
                q = ((s16)r * rsin(((i + 1) << 11) / (n + 1))) >> 12;
                nh2 = -h;
                VV[0].vx = q + nh2;
                VV[1].vx = q + h;
                r = ((s16)r * rsin((i << 11) / (n + 1))) >> 12;
                VV[2].vx = r + nh2;
                VV[3].vx = r + h;
                if (a[0x29] != 0) {
                    s32 y = *(s32 *)(o + 0x30);
                    s32 py = g_TombaY_s16;
                    if (py >= y + VV[0].vy && py < y + VV[2].vy) {
                        if (!(g_Tomba[0x147] & 1)) {
                            H8(g_Tomba, 0x152) = UH8(a, 0x82) - (UH8(a, 0x80) + r);
                        } else {
                            H8(g_Tomba, 0x152) = UH8(a, 0x80) + r;
                        }
                    }
                }
            }
            dz = func_80128864(a, UH8(o, 0x30) + VV[0].vy, (u8 *)PP);
            if (a[3] >= 0xB) {
                dz = 0x20;
            }
            hit = func_80133F38((u8 *)PP, (u8 *)VV, (s16)dz);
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
        if (!hit) {
            func_80133F38((u8 *)PP, (u8 *)VV, (s16)dz);
        }
    } else {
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
        PP->tpage = UH8(a, 0x60);
        PP->clut = UH8(a, 0x62);
        w0 = UH8(a, 0x64);
        w1 = UH8(a, 0x66);
        w2 = UH8(a, 0x68);
        w3 = UH8(a, 0x6A);
        r1 = UH8(o, 0x3A);
        VV[0].vz = 0;
        VV[0].vy = (r1 >> 1) - 0x50;
        r2 = UH8(o, 0x3A);
        VV[1].vz = 0;
        VV[2].vz = 0;
        VV[3].vz = 0;
        VV[1].vy = (r2 >> 1) - 0x50;
        VV[2].vy = VV[0].vy + 0x50;
        VV[3].vy = VV[1].vy + 0x50;
        n = (u16)(UH8(o, 0x3A) / 80);
        PP->uv0 = w0;
        PP->uv1 = w1;
        PP->uv2 = w2;
        PP->uv3 = w3;
        for (i = 0; i < n; i++) {
            hit = func_80133F38((u8 *)PP, (u8 *)VV, (s16)dz);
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
void func_80129114(u8 *a) {
    g_ScratchVectorA.x = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x2C);
    g_ScratchVectorA.y = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x30);
    g_ScratchVectorA.z = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x34);
    MulMatrix0(&g_Camera.m, M2C_FIELD(a, u8 **, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    func_80128B08(a);
}

extern u16 D_1F8000F0;
void func_801291F4(u8 *a)
{
    u8 *e;

    switch (a[0x47]) {
    case 0:
    case 1:
        e = *(u8 **)(a + 0x10);
        H(a, 0x56) = -U(e, 0x56) - g_CameraYaw;
        RotMatrix_gte(a + 0x54, a + 0x98);
        break;
    case 2:
        e = *(u8 **)(a + 0x3C);
        if (a[3] == 2) {
            H(a, 0x56) = U(e, 0x56) + g_CameraYaw;
            f_SetIdentityMatrix(a + 0x98);
            RotMatrixX(H(a, 0x54), a + 0x98);
            RotMatrixY(H(a, 0x56), a + 0x98);
            RotMatrixZ(H(a, 0x58), a + 0x98);
        } else if ((u8)(a[3] - 7) < 2) {
            RotMatrix_gte(a + 0x54, a + 0x98);
        } else {
            H(a, 0x54) = -D_1F8000F0;
            RotMatrix_gte(a + 0x54, a + 0x98);
        }
        break;
    case 3:
        H(a, 0x56) = -g_CameraYaw;
        f_UpdateActorUnscaledModelTransforms(a);
        return;
    }
    func_80051D20(e, a + 0x88, a + 0x90);
    H(a, 0x2E) = U(a, 0x90);
    H(a, 0x32) = U(a, 0x92);
    H(a, 0x36) = U(a, 0x94);
    W(a, 0xAC) = H(a, 0x2E);
    W(a, 0xB0) = H(a, 0x32);
    W(a, 0xB4) = H(a, 0x36);
    MulMatrix2(e + 0x98, a + 0x98);
    f_UpdateActorUnscaledPartTransforms(a);
}

#define Q(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u16 *D_80137924[];
u8 *f_AllocateActorModelPart();
/* func_8012AB50, inlined */
static inline void spawn_9394(u8 *a)
{
    u8 t;
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p != NULL) {
        *(void **)(p + 0x1C) = f_UpdatePipeAreaMudballSurpriseCarrierActor;
        p[0x2] = 22;
        t = a[3];
        *(u8 **)(p + 0x10) = a;
        p[0x3] = t;
        p[0x2A] = a[0x2A];
    }
}
void func_80129394(u8 *a) {
    u16 *p;
    u8 *q;
    s32 k;

    a[8] = 1;
    k = 1;
    if (g_FreeModelPartCount <= 0) {
        a[4] = 3;
        return;
    }
    a[0xB] = 2;
    a[9] = k;
    a[0] = k;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0xBF] = 0;
    H(a, 0x60) = 0xF;
    if ((u32)(a[3] - 7) < 2) {
        H(a, 0x62) = 0x3F7F;
    } else {
        H(a, 0x62) = 0x3FBF;
    }
    H(a, 0x64) = -0x1C00;
    H(a, 0x66) = -0x1BF0;
    H(a, 0x68) = -0xC00;
    H(a, 0x6A) = -0xBF0;
    H(a, 0x6C) = 0x50;
    H(a, 0x6E) = 0;
    H(a, 0x7C) = 0;
    H(a, 0x7E) = 0;
    H(a, 0x7A) = 0;
    H(a, 0x40) = 0;
    H(a, 0x42) = 0;
    H(a, 0xE) = 0;
    p = D_80137924[a[3]];
    if (a[0x47] != 3) {
        p += a[0x47] * 11;
    }
    q = f_AllocateActorModelPart();
    Q(a, 0xC0) = q;
    H(q, 6) = -1;
    H(Q(a, 0xC0), 0) = 0;
    H(Q(a, 0xC0), 4) = 0;
    H(Q(a, 0xC0), 8) = 0;
    H(Q(a, 0xC0), 0xA) = 0;
    H(Q(a, 0xC0), 0xC) = 0;
    W(Q(a, 0xC0), 0x40) = 0;
    H(a, 0x88) = p[0];
    H(a, 0x8A) = p[1];
    H(a, 0x8C) = p[2];
    H(a, 0x54) = p[3];
    H(a, 0x56) = p[4];
    H(a, 0x58) = p[5];
    H(Q(a, 0xC0), 0x3A) = p[6];
    H(a, 0x80) = p[7];
    H(a, 0x82) = p[8];
    H(a, 0x84) = p[9];
    H(a, 0x86) = p[10];
    if (a[0x47] == 2) {
        H(Q(a, 0xC0), 2) = U(Q(a, 0xC0), 0x3A) >> 1;
        if (H(a, 0x82) == 0) {
            a[0] = 2;
        }
    } else if (a[0x47] == 0) {
        H(Q(a, 0xC0), 2) = 0x140;
        H(a, 0x70) = U(Q(a, 0xC0), 0x3A) + p[17];
    } else if (a[0x47] == 1) {
        H(Q(a, 0xC0), 2) = 0x140;
        H(a, 0x70) = U(Q(a, 0xC0), 0x3A) + p[-5];
    } else {
        H(Q(a, 0xC0), 2) = 0x140;
    }
    H(a, 0x4A) = 0;
    H(a, 0x50) = 0x200;
    H(Q(a, 0xC0), 0x16) = U(Q(a, 0xC0), 0x3A);
    H(Q(a, 0xC0), 0x12) = 0;
    switch (a[3]) {
    case 0:
        if (a[0x47] == 0) {
            spawn_9394(a);
        }
        H(a, 0x76) = 0;
        break;
    case 1:
        if (a[0x47] == 1) {
            spawn_9394(a);
            H(a, 0x76) = 1;
            H(a, 0x74) = 9;
            H(a, 0x72) = 0xB;
        } else if (a[0x47] == 0) {
            H(a, 0x76) = 1;
            H(a, 0x74) = 0xB;
            H(a, 0x72) = 9;
        } else {
            H(a, 0x76) = 0;
        }
        break;
    case 2:
        if (a[0x47] == 0) {
            spawn_9394(a);
            H(a, 0x76) = 1;
            H(a, 0x74) = 8;
            H(a, 0x72) = 0xA;
        } else if (a[0x47] == 1) {
            H(a, 0x76) = 1;
            H(a, 0x74) = 0xA;
            H(a, 0x72) = 8;
        } else {
            H(a, 0x76) = 0;
        }
        break;
    case 3:
        if (a[0x47] == 0) {
            spawn_9394(a);
            H(a, 0x76) = 1;
            H(a, 0x74) = -1;
            H(a, 0x72) = 7;
        } else if (a[0x47] == 1) {
            H(a, 0x76) = 1;
            H(a, 0x74) = 7;
            H(a, 0x72) = -1;
        } else {
            H(a, 0x76) = 0;
        }
        break;
    case 4:
        if (a[0x47] == 1) {
            spawn_9394(a);
            H(a, 0x76) = 1;
            H(a, 0x74) = 0xC;
            H(a, 0x72) = 0xD;
        } else if (a[0x47] == 0) {
            H(a, 0x76) = 1;
            H(a, 0x74) = 0xD;
            H(a, 0x72) = 0xC;
        } else {
            H(a, 0x76) = 0;
        }
        break;
    case 5:
    case 6:
    case 9:
        a[0x47] = 3;
        H(a, 0x32) -= U(Q(a, 0xC0), 0x3A);
        spawn_9394(a);
        H(a, 0x76) = 0;
        break;
    case 7:
    case 8:
        H(a, 0x76) = 0;
        break;
    case 10:
        a[0x47] = 3;
        H(a, 0x32) -= U(Q(a, 0xC0), 0x3A);
        H(a, 0x76) = 0;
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
            a[0x47] = 3;
            s = U(Q(a, 0xC0), 0x3A);
            H(a, 0x76) = 1;
            H(a, 0x74) = a[3] + 4;
            H(a, 0x32) -= s;
        }
        break;
    }
    H(a, 0x78) = U(Q(a, 0xC0), 2);
    func_801291F4(a);
}

extern u16 D_8013796C[][2];
/* Updates one linked Pull and Open gate segment's model displacement, direction, vibration contribution, and
 * completion handoff. */
void f_UpdatePullAndOpenGateSegmentTransform(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *p;
    u16 y;
    u16 *t;

    switch (a[0x46]) {
    case 0:
        switch (a[0x47]) {
        case 0:
            p = P(a, 0xC0);
            y = U(p, 0x3A);
            if (y >= (s16)D_8013796C[a[3]][0]) {
                H(p, 0x3A) = D_8013796C[a[3]][0];
                a[0x5E] = 2;
                P(a, 0x10)[0x5E] = 0;
                P(a, 0x14)[0x5E] = 2;
                P(a, 0x3C)[0x5E] = 2;
                return;
            }
            H(p, 0x3A) = y + (H(a, 0x4A) >> 8);
            H(a, 0x86) = U(P(a, 0xC0), 0x3A) + U(a, 0x84);
            if (a[3] == 4 && g_ScriptedInteractionMode != 0 && H(g, 0x32) >= -0x1194) {
                return;
            }
            if (a[0x29] != 0) {
                H(g, 0x156) += H(a, 0x4A) >> 8;
            }
            return;
        case 1:
            H(P(a, 0xC0), 0x3A) = U(a, 0x70) - U(P(P(a, 0x14), 0xC0), 0x3A);
            H(a, 0x86) = U(P(a, 0xC0), 0x3A) + U(a, 0x84);
            return;
        case 2:
            H(P(a, 0xC0), 0x12) += H(a, 0x4A) >> 8;
            p = P(a, 0xC0);
            if (H(p, 0x12) >= 0x50) {
                H(p, 0x12) = U(p, 0x12) - 0x50;
            }
            break;
        default:
            return;
        }
        break;
    case 1:
        switch (a[0x47]) {
        case 0:
            H(P(a, 0xC0), 0x3A) = U(a, 0x70) - U(P(P(a, 0x14), 0xC0), 0x3A);
            H(a, 0x86) = U(P(a, 0xC0), 0x3A) + U(a, 0x84);
            return;
        case 1:
            p = P(a, 0xC0);
            y = U(p, 0x3A);
            if (y >= (s16)D_8013796C[a[3]][1]) {
                H(p, 0x3A) = D_8013796C[a[3]][1];
                a[0x5E] = 2;
                P(a, 0x10)[0x5E] = 0;
                P(a, 0x14)[0x5E] = 2;
                P(a, 0x3C)[0x5E] = 2;
                return;
            }
            H(p, 0x3A) = y + (H(a, 0x4A) >> 8);
            H(a, 0x86) = U(P(a, 0xC0), 0x3A) + U(a, 0x84);
            if (a[3] == 2 && g_ScriptedInteractionMode != 0 && H(g, 0x32) >= -0x1A2C) {
                return;
            }
            if (a[0x29] != 0) {
                H(g, 0x156) += H(a, 0x4A) >> 8;
            }
            return;
        case 2:
            H(P(a, 0xC0), 0x12) -= H(a, 0x4A) >> 8;
            p = P(a, 0xC0);
            if (H(p, 0x12) <= 0x50) {
                H(p, 0x12) = U(p, 0x12) + 0x50;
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
        u8 *q = P(a, 0xC0);
        H(q, 0x3A) = U(q, 0x12) + U(q, 0x16);
    }
}

#define C0 (*(u8 **)(a + 0xC0))
/* Runs one Pull and Open gate segment state machine, starts event 0x0B, accelerates and brakes the segment,
 * and records entrance-unblocked bit 0 or 1.\n\nEvent ownership atlas: starts 0x0B Pull and Open!. */
void f_UpdatePullAndOpenGateSegment(u8 *a) {
    s32 n;

    if (a[0x5E] == 2) {
        if (H(a, 0x4A) >= 0xF80) {
            a[7] = 1;
        }
        if (H(a, 0x4A) > H(a, 0x50)) {
            f_PlaySoundEffect(0x8B, 0, 0);
        }
        H(a, 0x4A) = 0;
        a[0x5E] = 0;
        a[6] = 0;
        if (a[3] == 7 && !(g_GameState.pad1[0x18C] & 1)) {
            g_GameState.pad1[0x18C] |= 1;
        } else if (a[3] == 8 && !(g_GameState.pad1[0x18C] & 2)) {
            g_GameState.pad1[0x18C] |= 2;
        }
        return;
    }
    switch (a[6]) {
    case 0:
        switch (a[7]) {
        case 0:
            break;
        case 1:
            a[7] = 2;
            H(a, 0x7A) = 8;
            n = *(u16 *)(C0 + 0x3A) / 320;
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            H(a, 0x7C) = 0;
            H(a, 0x7E) = n * 8;
            if (H(a, 0x7E) != 0) {
                H(a, 0x7E) = n * 8 - 8;
            }
        case 2:
            H(C0, 2) = H(a, 0x78) + (g_FrameCounter & 1) * 20;
            if (--H(a, 0x7A) == 0) {
                a[7] = 0;
            }
            break;
        }
        if (a[0x5E] == 1) {
            H(C0, 2) = H(a, 0x78);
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
    case 1:
        H(a, 0x4A) = 4;
        a[6]++;
    case 2:
        if ((H(a, 0x4A) *= 2) >= H(a, 0x50)) {
            a[6]++;
        }
        break;
    case 3:
        if ((H(a, 0x4A) += H(a, 0x50)) >= 0x1F00) {
            H(a, 0x4A) = 0x1F00;
            a[6]++;
        }
        if (a[0x5E] == 0) {
            a[6] = 5;
        }
        break;
    case 4:
        if (a[0x5E] == 0) {
            a[6]++;
        }
        break;
    case 5:
        if ((H(a, 0x4A) -= H(a, 0x50) / 2) <= 0) {
            H(a, 0x4A) = 0;
            a[6] = 0;
        }
        if (a[0x5E] == 1) {
            a[6] = 3;
        }
        break;
    }
    if (H(a, 0x4A) != 0) {
        f_UpdatePullAndOpenGateSegmentTransform(a);
    }
}

/* Synchronizes the four linked Pull and Open gate segments, propagates direction and activity state, records
 * first-use PipeAreaStuff2 bits, and forwards each segment update. */
void f_SynchronizePullAndOpenGateAssembly(u8 *a)
{
    u8 m = a[0x47];
    s32 k;

    if (m == 3) {
        switch (a[5]) {
        case 0:
            if (a[0x29] == 0) {
                return;
            }
            a[5] = 1;
            k = (u16)(U(P(a, 0xC0), 0x3A) / 320);
            if (k == 0) {
                k = 1;
            } else if (k >= 5) {
                k = 4;
            }
            H(a, 0x7C) = 0;
            H(a, 0x7E) = k * 8;
            f_PlaySoundEffect(0x81, 0, 0);
            if (a[3] >= 0xB) {
                a[4] = 6;
            }
            return;
        case 1:
            if (a[0x29] == 0) {
                a[5] = 0;
            }
            return;
        }
        return;
    }
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            if (a[3] == 2) {
                u8 *g = (u8 *)&g_GameState;
                if (!(g[0x196] & 2)) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    g[0x196] |= 2;
                }
            } else if (a[3] == 4 && m == 0) {
                u8 *g = (u8 *)&g_GameState;
                if (!(g[0x196] & 4)) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    g[0x196] |= 4;
                }
            }
            a[5]++;
            k = (u16)(U(P(a, 0xC0), 0x3A) / 320);
            if (k == 0) {
                k = 1;
            } else if (k >= 5) {
                k = 4;
            }
            H(a, 0x7C) = 0;
            H(a, 0x7E) = k * 8;
            switch (a[0x47]) {
            case 0:
                a[0x5E] = 1;
                a[0x46] = 0;
                P(a, 0x10)[0x5E] = 1;
                P(a, 0x10)[0x46] = 0;
                P(a, 0x14)[0x5E] = 1;
                P(a, 0x14)[0x46] = 0;
                P(a, 0x3C)[0x5E] = 1;
                P(a, 0x3C)[0x46] = 0;
                break;
            case 1:
                a[0x5E] = 1;
                a[0x46] = 1;
                P(a, 0x10)[0x5E] = 1;
                P(a, 0x10)[0x46] = 1;
                P(a, 0x14)[0x5E] = 1;
                P(a, 0x14)[0x46] = 1;
                P(a, 0x3C)[0x5E] = 1;
                P(a, 0x3C)[0x46] = 1;
                break;
            case 2:
                break;
            }
            f_PlaySoundEffect(0x81, 0, 0);
        } else if (a[0xBF] != 0) {
            a[5] = 2;
            switch (a[0x47]) {
            case 0:
                a[0x5E] = 1;
                a[0x46] = 0;
                P(a, 0x10)[0x5E] = 1;
                P(a, 0x10)[0x46] = 0;
                P(a, 0x14)[0x5E] = 1;
                P(a, 0x14)[0x46] = 0;
                P(a, 0x3C)[0x5E] = 1;
                P(a, 0x3C)[0x46] = 0;
                break;
            case 1:
                a[0x5E] = 1;
                a[0x46] = 1;
                P(a, 0x10)[0x5E] = 1;
                P(a, 0x10)[0x46] = 1;
                P(a, 0x14)[0x5E] = 1;
                P(a, 0x14)[0x46] = 1;
                P(a, 0x3C)[0x5E] = 1;
                P(a, 0x3C)[0x46] = 1;
                break;
            case 2:
                break;
            }
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            a[5] = 0;
            switch (a[0x47]) {
            case 0:
                a[0x5E] = 0;
                P(a, 0x10)[0x5E] = 0;
                P(a, 0x14)[0x5E] = 0;
                P(a, 0x3C)[0x5E] = 0;
                break;
            case 1:
                a[0x5E] = 0;
                P(a, 0x10)[0x5E] = 0;
                P(a, 0x14)[0x5E] = 0;
                P(a, 0x3C)[0x5E] = 0;
                break;
            case 2:
                break;
            }
        }
        break;
    case 2:
        if (a[0xBF] == 0) {
            a[5] = 0;
            switch (a[0x47]) {
            case 0:
                a[0x5E] = 0;
                P(a, 0x10)[0x5E] = 0;
                P(a, 0x14)[0x5E] = 0;
                P(a, 0x3C)[0x5E] = 0;
                break;
            case 1:
                a[0x5E] = 0;
                P(a, 0x10)[0x5E] = 0;
                P(a, 0x14)[0x5E] = 0;
                P(a, 0x3C)[0x5E] = 0;
                break;
            case 2:
                break;
            }
        }
        break;
    }
    f_UpdatePullAndOpenGateSegment(a);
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
    u8 *t = g_Tomba;
    s32 k;

    switch (a[4]) {
    case 0: {
        /* k holds the game-state pointer first, then its byte 1 */
        func_80129394(a);
        if (a[0x47] == 2) {
            if (a[3] != 0 && a[3] != 4) {
                a[0xB] = 6;
            }
        }
        k = (s32)&g_GameState;
        if (((u8 *)k)[1] < 0xF) {
            if (H(a, 0x76) == 0) {
                a[4] = 1;
                break;
            }
            k = ((u8 *)k)[1];
            if (k == H(a, 0x74)) {
                k -= 7;
                a[0x29] = 1;
                a[5] = 1;
                a[0x46] = D_801379B4[k].f0;
                H(Q(a, 0xC0), 0x3A) = D_801379B4[k].f2;
                H(a, 0x86) = D_801379B4[k].f4;
                func_801291F4(a);
                a[4] = 4;
                a[0x29] = 1;
                Q(t, 0x158) = a;
                {
                    u8 *q = Q(a, 0xC0);
                    s32 f = t[0x147];
                    t[5] = 4;
                    t[6] = 0;
                    t[7] = 0;
                    t[0x15C] = 0;
                    t[0x164] = 1;
                    Q(t, 0x10) = q;
                    t[0x14A] = f | 2;
                }
                H(t, 0x152) = U(a, 0x80) + U(t, 0x80) - 0xC;
                H(t, 0x156) = U(t, 0x32) - U(Q(a, 0xC0), 0x30);
                break;
            }
            if (k == H(a, 0x72)) {
                k -= 7;
                a[0x29] = 0;
                a[5] = 0;
                a[0x46] = D_801379E0[k].f0;
                H(Q(a, 0xC0), 0x3A) = D_801379E0[k].f2;
                H(a, 0x86) = D_801379E0[k].f4;
                func_801291F4(a);
            }
            a[4] = 1;
            break;
        }
        if (H(a, 0x76) != 0 && ((u8 *)k)[1] == H(a, 0x74)) {
            a[4] = 5;
            a[5] = 1;
            a[0x29] = 1;
            Q(t, 0x158) = a;
            {
                u8 *q = Q(a, 0xC0);
                s32 f = t[0x147];
                t[5] = 4;
                t[6] = 0;
                t[7] = 0;
                t[0x15C] = 0;
                t[0x164] = 1;
                Q(t, 0x10) = q;
                t[0x14A] = f | 2;
            }
            H(t, 0x152) = U(a, 0x80) + U(t, 0x80) - 0xC;
            H(t, 0x156) = U(t, 0x32) - U(Q(a, 0xC0), 0x30);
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
                    s32 v = (u16)(U(Q(a, 0xC0), 0x3A) / 320);
                    if (v == 0) {
                        v = 1;
                    } else if (v >= 5) {
                        v = 4;
                    }
                    H(a, 0x7C) = 0;
                    H(a, 0x7E) = v << 3;
                    f_PlaySoundEffect(0x81, 0, 0);
                } else {
                    H(a, 0x7C) = (U(a, 0x7C) + 0x1E0) & 0xFFF;
                    if (H(a, 0x7C) < 0x1E0) {
                        if (H(a, 0x7E) != 0) {
                            H(a, 0x7E) -= 8;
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
            func_801291F4(a);
            goto set1;
        }
        func_801291F4(a);
        if (a[0x47] == 3) {
            goto face;
        }
        if (a[0x47] == 2) {
            a[1] = Q(a, 0x10)[1];
            a[1] |= Q(a, 0x14)[1];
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
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U(a, 0x32)));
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
        func_801291F4(a);
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U(a, 0x32)));
        break;
    case 5:
        switch (a[6]) {
        case 0:
            if (t[5] != 4) {
                a[6] = 1;
                H(a, 0x40) = 0x10;
                if (t[0x147] & 1) {
                    g_ScriptedButtonsHeld = 0x20;
                } else {
                    g_ScriptedButtonsHeld = 0x80;
                }
            } else {
                g_ScriptedButtonsHeld = 0x40;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                g_ScriptedInteractionMode = 0;
                a[4] = 1;
                a[6] = 0;
            }
            break;
        }
        func_801291F4(a);
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U(a, 0x32)));
        break;
    case 6:
        switch (a[6]) {
        case 0:
            a[6]++;
            g_ScriptedButtonsHeld = 0x10;
            break;
        case 1:
            if (H(a, 0x32) + 0x258 >= (s16)g_TombaY) {
                u8 *w = (u8 *)g_SceneState;
                w[7] = 2;
                w[0x31] = 3;
                H(w, 0x32) = 0x100;
                H(w, 0x32) = (U(a, 0x74) - 8) | 0x100;
                a[6]++;
            }
            break;
        }
        f_SynchronizePullAndOpenGateAssembly(a);
        func_801291F4(a);
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U(a, 0x32)));
        break;
    }
}

void f_UpdatePipeAreaMudballSurpriseCarrierActor();
void func_8012AB50(u8 *a) {
    u8 t;
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaMudballSurpriseCarrierActor;
        p[0x2] = 22;
        t = a[3];
        M2C_FIELD(p, u8 **, 0x10) = a;
        p[0x3] = t;
        p[0x2A] = a[0x2A];
    }
}

void func_8012ABB4(u8 *a) {
    s32 n;
    s32 x;

    if (a[0x47] == 2) {
        return;
    }
    if (a[0x2B] != 0) {
        n = (u16)(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x3A) / 320);
        if (n == 0) {
            n = 1;
        } else if (n >= 5) {
            n = 4;
        }
        M2C_FIELD(a, s16 *, 0x7C) = 0;
        M2C_FIELD(a, s16 *, 0x7E) = n * 8;
        f_PlaySoundEffect(0x81, 0, 0);
        return;
    }
    x = (M2C_FIELD(a, u16 *, 0x7C) + 0x1E0) & 0xFFF;
    M2C_FIELD(a, s16 *, 0x7C) = x;
    if (x < 0x1E0 && M2C_FIELD(a, s16 *, 0x7E) != 0) {
        M2C_FIELD(a, s16 *, 0x7E) -= 8;
    }
}

void func_8012AC84(u8 *a) {
    s32 i, k, n;
    u8 *e;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0) == 0) {
            FH(a, 0x80) = 0x160;
            FH(a, 0x82) = 0x2C0;
            FH(a, 0x84) = 0xA2;
            FH(a, 0x86) = 0x144;
            FH(a, 0x2E) = 0x3040;
            FH(a, 0x32) = -0x17DF;
            a[0] = 1;
            a[0x29] = 0;
            FH(a, 0x36) = 0x2A00;
            a[3] = 0;
            FH(a, 0x54) = 0;
            FH(a, 0x56) = 0;
            FH(a, 0x58) = 0;
            a[4]++;
            f_UpdateActorUnscaledModelTransforms(a);
            FH(a, 0x40) = 0x1E;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            break;
        case 1:
            if (--FH(a, 0x40) != -1) {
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
                    FH(e, 0xC) = 0x2000;
                    FH(e, 0x1E) = FH(a, 0x2E);
                    FH(e, 0x22) = FH(a, 0x32) + 0xA0;
                    FH(e, 0x26) = FH(a, 0x36) + (i - 4) * 0x32;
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

#define FH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define FU(p, o) (*(u16 *)((u8 *)(p) + (o)))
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
            FH(a, 0x2E) = 0x4DAB;
            FH(a, 0x32) = -0x1A40;
            FH(a, 0x36) = 0x2342;
            FH(a, 0x80) = 0x118;
            FH(a, 0x82) = 0x230;
            FH(a, 0x84) = 0xBB8;
            FH(a, 0x58) = 0;
            FH(a, 0x56) = 0;
            FH(a, 0x54) = 0;
            a[0] = one;
            a[0x29] = 0;
            a[0x2B] = 0;
            FH(a, 0x86) = 0xC26;
            a[4]++;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            f_TestAndQueueActorForRenderMode1(a);
            if (D_800BF9FA == 0x1B) {
                v.w = *(V3W *)(a + 0x2C);
                v.h[3] -= 0xC8;
                f_SpawnTransientEffectAtFixedPosition(0x208, a + 0x2C, -0x32);
                FH(a, 0x42) = 0;
                FH(a, 0x40) = 0;
                FH(a, 0x60) = 0;
                func_800725D4(a + 0x62);
                a[5]++;
            }
            break;
        case 1:
        case 2:
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        case 3:
            if (FH(a, 0x60) < 9) {
                if (FH(a, 0x60) < 5) {
                    FH(a, 0x62) = 0xFF - (FH(a, 0x60) >> 1);
                } else {
                    FH(a, 0x62) = -1;
                }
                if (!(FU(a, 0x60) & 3)) {
                    v.h[1] = FH(a, 0x2E);
                    k1 = FU(a, 0x32) - 0x64;
                    k1 -= (FH(a, 0x60) >> 2) * 0x46;
                    v.h[3] = k1;
                    v.h[5] = FH(a, 0x36);
                    f_SpawnTransientEffectAtFixedPosition(0x206, &v, -0xA);
                }
                FH(a, 0x60)++;
            }
            if (--FH(a, 0x40) <= 0) {
                r = rand() & 3;
                k = (a[5] >> 1) + 2;
                n = r + k;
                while (n != 0) {
                    r1 = func_80070698(0x80) - 0x12C;
                    v.h[1] = FH(a, 0x2E) + r1;
                    r2 = (rand() & 0x1FF) - 0x64;
                    v.h[3] = FH(a, 0x32) - r2;
                    n--;
                    v.h[5] = FH(a, 0x36) + func_80070698(0x200);
                    f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), &v, (rand() & 0x3FF) | 0x800, 8);
                    f_SpawnTransientEffectAtFixedPosition(0x205, &v, -0xA);
                }
                FH(a, 0x40) = (rand() & 3) + 2;
                if (!(++FH(a, 0x42) & 0xF)) {
                    FH(a, 0x42) = 0;
                    FH(a, 0x40) = 0;
                    FH(a, 0x60) = 0;
                    D_800BF9FA = a[5] + 0x1B;
                    if (++a[5] == 3) {
                        v.w = *(V3W *)(a + 0x2C);
                        v.h[3] -= 0xC8;
                        f_SpawnTransientEffectAtFixedPosition(0x208, &v, -0x32);
                        func_80111BE0();
                    }
                }
            }
            break;
        case 4:
            FH(a, 0x62) = -2;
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

u8 *func_8012B2D8(void) {
    u8 *p = f_AllocateActorRecordByType(1, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 29;
    p[0x3] = 0;
    M2C_FIELD(p, void **, 0x1C) = f_UpdateGranLateSequenceDestructionActor;
    return p;
}

extern u8 *f_SpawnMovementHintActor();
void func_8012B324(u8 *a)
{
    switch (a[4]) {
    case 0:
        H(a, 0x80) = 0xC8;
        H(a, 0x82) = 0x190;
        a[8] = 0;
        a[9] = 0;
        a[0] = 1;
        a[0xB] = 0;
        a[0x29] = 0;
        H(a, 0x84) = 0x1F4;
        H(a, 0x86) = 0x1F4;
        a[4]++;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0) {
                P(a, 0x14) = f_SpawnMovementHintActor(0x4A, 2);
                if (P(a, 0x14) != NULL) {
                    a[5]++;
                }
            }
            break;
        case 1:
            if (a[0x29] == 0) {
                if (P(a, 0x14)[4] < 2) {
                    P(a, 0x14)[4] = 2;
                }
                a[5] = 0;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012B464(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[8] = 0;
        a[9] = 0;
        a[0] = 1;
        a[0xB] = 0;
        a[0x5E] = 0;
        a[0x29] = 0;
        a[4]++;
        switch (a[3]) {
        case 0:
            H(a, 0x80) = 0x12C;
            H(a, 0x82) = 0x258;
            H(a, 0x84) = 0x1F4;
            H(a, 0x86) = 0x3E8;
            a[0x2A] = 0x10;
            W(a, 0x2C) = 0x37400000;
            W(a, 0x30) = 0xE6E70000;
            W(a, 0x34) = 0x3D540000;
            break;
        case 1:
            H(a, 0x80) = 0xC8;
            H(a, 0x82) = 0x190;
            H(a, 0x84) = 0x284;
            H(a, 0x86) = 0x508;
            a[0x2A] = 0xF;
            W(a, 0x2C) = 0x30400000;
            W(a, 0x30) = 0xED9C0000;
            W(a, 0x34) = 0x3F160000;
            break;
        }
        H(a, 0x60) = a[3];
        a[3] = 2;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        if (H(a, 0x60) == 1 && g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
        } else {
            f_TestAndQueueActorForRender(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012B5CC(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0x12C;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x258;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x1F4;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x3E8;
    M2C_FIELD(arg0, s8 *, 0x2A) = 0x10;
    M2C_FIELD(arg0, s32 *, 0x2C) = 0x37400000;
    M2C_FIELD(arg0, s32 *, 0x30) = 0xE6E70000;
    M2C_FIELD(arg0, s32 *, 0x34) = 0x3D540000;
}

void func_8012B610(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0xC8;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x190;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x284;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x508;
    M2C_FIELD(arg0, s8 *, 0x2A) = 0xF;
    M2C_FIELD(arg0, s32 *, 0x2C) = 0x30400000;
    M2C_FIELD(arg0, s32 *, 0x30) = 0xED9C0000;
    M2C_FIELD(arg0, s32 *, 0x34) = 0x3F160000;
}

u8 *func_8012B654(s32 a, s32 b) {
    u8 *p = f_AllocateActor(0, 1, 4, 31);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = func_8012B464;
    p[0x3] = b;
    M2C_FIELD(p, s16 *, 0x58) = 0;
    M2C_FIELD(p, s16 *, 0x56) = 0;
    M2C_FIELD(p, s16 *, 0x54) = 0;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x28] = (p[0x28] | 0x80);
    return p;
}

void func_8012B6CC(u8 *a)
{
    s32 v;

    if (g_TimeStopped != 0) {
        a[0] = 1;
        a[4] = 1;
        return;
    }
    if (D_1F80027A != 0) {
        return;
    }
    switch (a[5]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        a[0] = 1;
        a[4] = 1;
        break;
    case 6:
        switch (a[6]) {
        case 0:
            a[6] = 1;
            if (U(a, 0xBA) >= 0x901) {
                func_80133900(a);
                H(a, 0x40) = 0x5A;
            }
            a[0] = 1;
        case 1:
            if (U(a, 0xBA) > 0x200) {
                H(a, 0xBA) -= 0x200;
            } else {
                a[0] = 2;
                a[6]++;
            }
            break;
        case 2:
            if (H(a, 0x40) == 0) {
                a[6] = 3;
                a[0] = 1;
            } else {
                H(a, 0x40)--;
            }
            break;
        case 3:
            H(a, 0xBA) += 0x200;
            if (U(a, 0xBA) >= 0x1000) {
                H(a, 0xBA) = 0x1000;
                a[4] = 1;
            }
            break;
        }
        v = (H(a, 0x60) * U(a, 0xBA)) / 4096;
        H(a, 0x86) = v;
        H(a, 0x84) = v;
        f_UpdateActorScaledModelTransforms(a);
        break;
    }
}

void func_8012B86C(u8 *a)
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
            U(W(a, 0xC0), 0x3A) -= 0x400;
            if (U(W(a, 0xC0), 0x3A) < 0x400) {
                f_SpawnEffectTemplateInstances(W(W(a, 0xC0), 0x40), a + 0x2C, 0x400, 0xC);
                f_PlaySoundEffect(0xC, 0, 0);
                f_PlaySoundEffect(0x97, 0, 0);
                W(W(a, 0xC0), 0x40) = 0;
                t = g_CameraState_u8Array;
                a[6]++;
                t[0x64] = 8;
                H(t, 0x3A) = 0x2CDC;
                H(t, 0x3E) = -0x1B2B;
                H(t, 0x42) = 0x35A3;
            }
            break;
        case 2:
            t2 = g_CameraState_u8Array;
            v = U(t2, 0x3E) - 0x64;
            H(t2, 0x3E) = v;
            if ((s16)v < -0x1FA4) {
                g[0x196] |= 8;
                a[6]++;
                H(a, 0x40) = 0x5A;
            }
            break;
        case 3:
            if (--H(a, 0x40) == 0) {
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

void func_8012BA60(u8 *a)
{
    u32 v;
    s32 t;

    if (D_1F80027A == 0) {
        if (a[5] == 6) {
        switch (a[6]) {
        case 0:
            a[6] = 1;
            a[0] = 1;
            P(a, 0x10)[0xBF] = 1;
        case 1:
            v = U(a, 0xBA);
            if (v < 0x200) {
                H(a, 0x40) = 0x10;
                a[6]++;
            } else {
                U(a, 0xBA) = v - 0x200;
            }
            break;
        case 2:
            if (H(a, 0x40) == 0) {
                a[6] = 3;
            } else {
                U(a, 0x40)--;
            }
            break;
        case 3:
            U(a, 0xBA) += 0x200;
            if (U(a, 0xBA) >= 0x1000) {
                U(a, 0xBA) = 0x1000;
                a[4] = 1;
            }
            break;
        }
        t = (H(a, 0x60) * U(a, 0xBA)) / 0x1000;
        H(a, 0x86) = t;
        H(a, 0x84) = t;
        f_UpdateActorScaledModelTransforms(a);
        } else {
            a[0] = 1;
            a[4] = 1;
        }
    }
}

typedef struct { u8 pad[0xD0]; s32 *p0; u8 pad2[8]; s32 *p1; } MidOwner;
#define FPV(p, o) (*(u8 * volatile *)((u8 *)(p) + (o)))
#define F32(p, o) M2C_FIELD(p, s32 *, o)
extern u8 g_StreamedAudioSeekHold_s8Array;
static inline void MID(u8 *a)
{
    MidOwner *e = (MidOwner *)g_Tomba; H(a, 0x2E) = (e->p0[0xB] + e->p1[0xB]) / 2; H(a, 0x32) = (e->p0[0xC] + e->p1[0xC]) / 2; H(a, 0x36) = (e->p0[0xD] + e->p1[0xD]) / 2;
}
/* func_8012C18C, inlined */
static inline void func_8012C18C_inl(u8 *a)
{
    u8 *c;

    switch (a[5]) {
    case 0 ... 5:
        a[0] = 1;
        a[4] = 1;
        break;
    case 6:
        switch (a[6]) {
        case 0:
            a[0] = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            a[6]++;
        case 1:
            c = M2C_FIELD(a, u8 **, 0xC0);
            M2C_FIELD(c, u16 *, 0x3A) -= 0x400;
            if (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x3A) < 0x400) {
                g_GameState.pad1[0x18B] |= 1;
                f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0x400, 0xC);
                f_PlaySoundEffect(0xC, 0, 0);
                a[4] = 3;
                f_PlaySoundEffect(0x97, 0, 0);
            }
            break;
        }
        f_UpdateActorScaledModelTransforms(a);
        break;
    }
}
/* func_8012C304, inlined */
static inline void func_8012C304_inl(u8 *a) {
    u8 *e;

    switch (a[5]) {
    case 0:
        if (D_800BF9FA == 0x17) {
            a[0] = 2;
            e = g_Tomba;
            F16(a, 0x2E) = (F32(FPV(e, 0xD0), 0x2C) + F32(FPV(e, 0xDC), 0x2C)) / 2;
            F16(a, 0x32) = (F32(FPV(e, 0xD0), 0x30) + F32(FPV(e, 0xDC), 0x30)) / 2;
            F16(a, 0x36) = (F32(FPV(e, 0xD0), 0x34) + F32(FPV(e, 0xDC), 0x34)) / 2;
        } else {
            a[0] = 1;
            F32(a, 0x2C) = 0x46E60000;
            F32(a, 0x30) = 0xE53E0000;
            F32(a, 0x34) = 0x23400000;
            a[5]++;
        }
    case 1:
        f_TestAndQueueActorForRender(a);
        break;
    }
}
/* func_8012C410, inlined */
static inline void func_8012C410_inl(u8 *a) {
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
        f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0x600, 8);
        f_PlaySoundEffect(0xC, 0, 0);
        f_PlaySoundEffectWithPitchOffset(0x97, 0);
        f_SetSharedScriptControlFlag(1);
        *(volatile u8 *)&g_StreamedAudioSeekHold_s8Array = 1;
        f_PlayOrStopVoiceLine(1);
        a[4] = 3;
        break;
    }
}
/* Shared lifecycle for five Pipe Area quest-scenery modes. The reviewed branches commit PipeAreaStuff
 * progress and advance GranProgress2 to 0x19 with effects and scripted control. */
void f_UpdatePipeAreaQuestSceneryActor(u8 *a)
{
    u8 *e;
    GameState *g;

    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x19) != 0) {
                return;
            }
            H(a, 0x80) = 0x40;
            H(a, 0x82) = 0xA4;
            H(a, 0x84) = 0x8A;
            H(a, 0x86) = 0x8A;
            H(a, 0x60) = H(a, 0x84);
            break;
        case 1:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x1E) != 0) {
                return;
            }
            H(a, 0x80) = 0x69;
            H(a, 0x82) = 0xD2;
            H(a, 0x84) = 0x92;
            H(a, 0x86) = 0x92;
            break;
        case 2:
            if (func_80113D44(a) == 0) {
                return;
            }
            a[0x1A] = 0;
            a[0x19] = 0;
            a[0x18] = 0;
            a[0xD] &= 0xFD;
            MID(a);
            H(a, 0x80) = 0x40;
            H(a, 0x82) = 0x80;
            H(a, 0x84) = 0x8C;
            H(a, 0x86) = 0x8C;
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x30) != 0) {
                return;
            }
            H(a, 0x80) = 0x5A;
            H(a, 0x82) = 0xB4;
            H(a, 0x84) = 0xA0;
            H(a, 0x86) = 0xCF;
            break;
        case 4:
            if (g_AreaSection != 0x1A) {
                a[4] = 3;
                return;
            }
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x47) != 0) {
                return;
            }
            H(a, 0x80) = 0x64;
            H(a, 0x82) = 0xC8;
            H(a, 0x84) = 0x82;
            H(a, 0x86) = 0x82;
            H(a, 0x60) = H(a, 0x84);
            W(a, 0x10) = (s32)func_80115F70(a);
            break;
        }
        a[0] = 1;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
        case 1:
        case 3:
        case 4:
            f_TestAndQueueActorForRender(a);
            break;
        case 2:
            func_8012C304_inl(a);
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[3]) {
        case 0:
            func_8012B6CC(a);
            a[0x2B] = 0;
            return;
        case 1:
            func_8012C18C_inl(a);
            break;
        case 2:
            func_8012C410_inl(a);
            break;
        case 3:
            func_8012B86C(a);
            a[0x2B] = 0;
            return;
        case 4:
            func_8012BA60(a);
            a[0x2B] = 0;
            return;
        }
        a[0x2B] = 0;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012C18C(u8 *a)
{
    u8 *c;

    switch (a[5]) {
    case 0 ... 5:
        a[0] = 1;
        a[4] = 1;
        break;
    case 6:
        switch (a[6]) {
        case 0:
            a[0] = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            a[6]++;
        case 1:
            c = M2C_FIELD(a, u8 **, 0xC0);
            M2C_FIELD(c, u16 *, 0x3A) -= 0x400;
            if (M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x3A) < 0x400) {
                g_GameState.pad1[0x18B] |= 1;
                f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0x400, 0xC);
                f_PlaySoundEffect(0xC, 0, 0);
                a[4] = 3;
                f_PlaySoundEffect(0x97, 0, 0);
            }
            break;
        }
        f_UpdateActorScaledModelTransforms(a);
        break;
    }
}

u8 *func_8012C2B4(void) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 32;
    p[0x3] = 2;
    M2C_FIELD(p, void **, 0x1C) = f_UpdatePipeAreaQuestSceneryActor;
    return p;
}

#define FPV(p, o) (*(u8 * volatile *)((u8 *)(p) + (o)))
#define F32(p, o) M2C_FIELD(p, s32 *, o)
void func_8012C304(u8 *a) {
    u8 *e;

    switch (a[5]) {
    case 0:
        if (D_800BF9FA == 0x17) {
            a[0] = 2;
            e = g_Tomba;
            F16(a, 0x2E) = (F32(FPV(e, 0xD0), 0x2C) + F32(FPV(e, 0xDC), 0x2C)) / 2;
            F16(a, 0x32) = (F32(FPV(e, 0xD0), 0x30) + F32(FPV(e, 0xDC), 0x30)) / 2;
            F16(a, 0x36) = (F32(FPV(e, 0xD0), 0x34) + F32(FPV(e, 0xDC), 0x34)) / 2;
        } else {
            a[0] = 1;
            F32(a, 0x2C) = 0x46E60000;
            F32(a, 0x30) = 0xE53E0000;
            F32(a, 0x34) = 0x23400000;
            a[5]++;
        }
    case 1:
        f_TestAndQueueActorForRender(a);
        break;
    }
}

void func_8012C410(u8 *a) {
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
        f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0x600, 8);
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
void func_8012C4F4(PosedActor *a, s32 b, s32 c) {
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
void func_8012C600(u8 *a, s32 b) {
    u16 v;
    u8 *p;

    switch (a[5]) {
    case 0:
        if (a[0x29] == 1) {
            a[5]++;
            func_8012C4F4(a, 0, b);
            f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
            g_GameState.pad1[0x1A2] |= 1 << a[3];
            f_QueueResourceMessage(0x5B, 0x41);
        }
        break;
    case 1:
        if (a[0x29] == 2) {
            F16(a, 0x50) = 0;
            a[5]++;
            f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x20);
        }
        break;
    case 2:
        v = (F16(a, 0x50) + 0x100) & 0xFFF;
        F16(a, 0x50) = v;
        if (v == 0) {
            F16(a, 0xBA) = 0x1000;
            a[5]++;
            break;
        }
        if (v == 0xC00) {
            p = f_AllocateActor(a, 0, 5, 4);
            if (p != NULL) {
                M2C_FIELD(p, void **, 0x1C) = D_8004C930;
                F16(p, 0x2E) = F16(a, 0x2E);
                F16(p, 0x32) = F16(a, 0x32) - 0x78;
                F16(p, 0x36) = F16(a, 0x36);
                p[3] = 0xC;
            }
            M2C_FIELD(a, u8 **, 0x10) = p;
        }
        F16(a, 0xBA) += (rsin(F16(a, 0x50)) << 8) >> 12;
        break;
    case 3:
        if (M2C_FIELD(a, u8 **, 0x10)[4] == 3) {
            g_ScriptedInteractionMode = 0;
            a[5]++;
        }
        break;
    case 4:
        if (a[0x29] == 1) {
            F16(a, 0x52) = 0;
            F16(a, 0x44) = 0x200;
            a[5]++;
        }
        break;
    case 5:
        F16(a, 0x52) = (F16(a, 0x52) + 0x200) & 0xFFF;
        F16(a, 0x58) = (rsin(F16(a, 0x52)) * F16(a, 0x44)) >> 12;
        if (F16(a, 0x52) == 0) {
            a[5]++;
            F16(a, 0x44) -= 0x80;
            f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x20);
        }
        break;
    case 6:
        F16(a, 0x52) = (F16(a, 0x52) + 0x200) & 0xFFF;
        F16(a, 0x58) = (rsin(F16(a, 0x52)) * F16(a, 0x44)) >> 12;
        if (F16(a, 0x52) == 0) {
            a[5]++;
        }
        break;
    case 7:
        if (a[0x29] == 2) {
            g_ScriptedInteractionMode = 0;
            a[5] = 4;
        }
        break;
    }
}

extern u8 D_80137A1C_u8Array[];
void func_8012C8C0(u8 *a)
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
                    func_8012C4F4(a, 1, 0x1E);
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
            func_8012C600(a, 0x1E);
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
s32 func_8012CB28(DoorActor *a, s16 *d) {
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
    M2C_FIELD(a->b, s16 *, 0x80) = 0x80;
    M2C_FIELD(a->b, s16 *, 0x82) = 0x100;
    M2C_FIELD(a->b, s16 *, 0x84) = 0xDC;
    M2C_FIELD(a->b, s16 *, 0x86) = 0x1C2;
    a->b[0xB] = 0;
    M2C_FIELD(a->b, s16 *, 0xB8) = 0x1000;
    M2C_FIELD(a->b, s16 *, 0xBA) = 0x1000;
    M2C_FIELD(a->b, s16 *, 0xBC) = 0x1000;
    for (i = 0; i < a->b[8]; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        M2C_FIELD(a->parts[i], s16 *, 6) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 0) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 2) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 4) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 8) = 0;
        M2C_FIELD(a->parts[i], s16 *, 0xA) = 0;
        M2C_FIELD(a->parts[i], s16 *, 0xC) = 0;
        M2C_FIELD(a->parts[i], s16 *, 0x38) = 0x1000;
        M2C_FIELD(a->parts[i], s16 *, 0x3A) = 0x1000;
        M2C_FIELD(a->parts[i], s16 *, 0x3C) = 0x1000;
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
    M2C_FIELD(a->parts[0], s16 *, 0xA) = M2C_FIELD(a->b, s16 *, 0x7C);
    return 0;
}

void func_8012CD00(u8 *a, s32 b) {
    s32 i;
    s32 found;

    for (i = 0; i < g_GameState.pad1[0x12]; i++) {
        if ((g_GameState.pad1[0x13 + i] & 0x7F) == M2C_FIELD(a, s16 *, 0x7E)) {
            found = 1;
            goto done;
        }
    }
    found = 0;
done:
    if (found == 0) {
        goto dead;
    }
    if ((g_GameState.pad1[0x1A8] >> a[3]) & 1) {
        a[4] = 3;
        return;
    }
    if (func_8012CB28(a, b) != 0) {
    dead:
        a[4] = 3;
        return;
    }
    if (g_GameState.pad1[0] == M2C_FIELD(a, s16 *, 0x7A)) {
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0xA) = 0x800;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC8), s16 *, 0xA) = 0x800;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 2;
    } else if ((g_GameState.pad1[0x1A6] >> a[3]) & 1) {
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0xA) = 0x800;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC8), s16 *, 0xA) = 0x800;
        a[0] = 1;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 1;
    } else {
        a[5]++;
    }
}

extern u16 D_1F8000D6;
void func_8012CE5C(u8 *a) {
    u8 *t;

    switch (a[5]) {
    case 0:
        g_ScriptedInteractionMode = 2;
        D_800BF841 = 1;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(a + 0x2C);
        D_1F8000D6 = FU16(a, 0x32);
        a[5]++;
        break;
    case 1:
        if ((D_800E806E & 3) == 3) {
            t = g_Tomba;
            a[5]++;
            a[0x46] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(FU16(a, 0x36) - FU16(t, 0x36)), (s16)(FU16(a, 0x2E) - FU16(t, 0x2E))), F16(a, 0x60), 0);
            f_PlaySoundEffect(0x17, -0x12, 0x1E);
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) -= 0x40;
            F16(M2C_FIELD(a, u8 **, 0xC8), 0xA) += 0x40;
            if (F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) < -0x7FF) {
                a[5]++;
            }
        } else {
            F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) += 0x40;
            F16(M2C_FIELD(a, u8 **, 0xC8), 0xA) -= 0x40;
            if (F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) >= 0x800) {
                a[5]++;
            }
        }
        break;
    case 3:
        F16(a, 0x40) = 30;
        a[5]++;
        break;
    case 4:
        if (--F16(a, 0x40) == 0) {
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

void func_8012D0A4(u8 *a) {
    u8 *t = g_Tomba;
    u8 v;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            v = f_TestWrappedAngleSide((s16)ratan2(-(s16)(FU16(a, 0x36) - FU16(t, 0x36)), (s16)(FU16(a, 0x2E) - FU16(t, 0x2E))), F16(a, 0x60), 0);
            a[0x46] = v;
            if (v == 0) {
                F16(a, 0x44) = 0x800;
            } else {
                F16(a, 0x44) = -0x800;
            }
        }
        break;
    case 1:
        if (F16(t, 0x32) > F16(a, 0x32)) {
            F16(t, 0x32) = FU16(t, 0x32) - 20;
            if (F16(t, 0x32) < F16(a, 0x32)) {
                F16(t, 0x32) = FU16(a, 0x32);
            }
        } else if (F16(t, 0x32) < F16(a, 0x32)) {
            F16(t, 0x32) = FU16(t, 0x32) + 20;
            if (F16(t, 0x32) > F16(a, 0x32)) {
                F16(t, 0x32) = FU16(a, 0x32);
            }
        }
        M2C_FIELD(t, s32 *, 0x2C) += F16(a, 0x44) * F16(t, 0x48);
        M2C_FIELD(t, s32 *, 0x34) += F16(a, 0x44) * F16(t, 0x4C);
        f_ResolveActorAreaPlanePosition(t);
        f_ResolveActorTerrainSurfaceOrientation(t);
        F16(t, 0xB8) -= 0x80;
        F16(t, 0xBA) -= 0x80;
        F16(t, 0xBC) -= 0x80;
        if (FU16(t, 0xB8) < 0x101) {
            a[5]++;
        }
        break;
    case 2:
        a[5] = 3;
        g_GameplayPhase = 7;
        g_SceneState_u8Array[0x31] = 1;
        F16(g_SceneState_u8Array, 0x32) = a[0xBF] << 4;
        break;
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u16 g_Camera_u16Array[];
extern u16 g_CameraState_u16Array[];
void func_8012D2BC(u8 *a, u16 *b) {
    s16 v[8];
    u8 *p;
    u8 *q;
    u16 t;

    switch (a[5]) {
    case 0:
        H(a, 0x40) = 0x3C;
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
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 0x3C;
            a[5]++;
            v[1] = U(a, 0x2E);
            v[3] = U(a, 0x32) + 0x80;
            v[5] = U(a, 0x36);
            p = f_SpawnTransientEffectAtFixedPosition(0x15, v, -0x32);
            p[0x28] |= 0x80;
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC0) + 0x40), v, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            q = a + 0x2C;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC0) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = U(P_7be1(a, 0xC4), 0x2C);
            v[1] = U(P_7be1(a, 0xC4), 0x30) + 0x80;
            v[1] = U(P_7be1(a, 0xC4), 0x34);
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC4) + 0x40), q, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC4) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = U(P_7be1(a, 0xC8), 0x2C);
            v[1] = U(P_7be1(a, 0xC8), 0x30) + 0x80;
            v[1] = U(P_7be1(a, 0xCC), 0x34);
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC8) + 0x40), q, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC8) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
        } else {
            H(P_7be1(a, 0xC0), 2) = (g_FrameCounter & 1) * 6;
            H(P_7be1(a, 0xC0), 0) = ((rand() & 3) - 2) * 6;
        }
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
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
void func_8012D6B0(s32 arg0) {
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

void func_8012D7D0(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            func_8012D6B0(0);
            a[0xBF] = 0xC0;
            *(s16 *)(a + 0x7E) = 0x19;
            *(s16 *)(a + 0x7C) = 0x400;
            *(s16 *)(a + 0x7A) = 0x5;
            *(s16 *)(a + 0x78) = 0x22;
            a[5]++;
        case 1:
            func_8012CD00(a, D_80137B48);
            break;
        case 2:
            if (f_ApproximateVectorLength3D(g_TombaX_s16 - *(s16 *)(a + 0x2E), g_TombaY_s16 - *(s16 *)(a + 0x32), g_TombaZ_s16 - *(s16 *)(a + 0x36)) <= 1000
                && D_1F80027A == 0 && g_Tomba_u8 != 6 && D_800BF80D == 0) {
                a[4] = 1;
                a[5] = 0;
                a[0x5E] = 0;
            }
            break;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            func_8012D6B0(1);
            f_UpdateActorScaledModelTransforms(a);
        }
        switch (a[0x5E]) {
        case 0:
            func_8012CE5C(a);
            a[0x29] = 0;
            break;
        case 1:
            func_8012D0A4(a);
            a[0x29] = 0;
            break;
        case 2:
            func_8012D2BC(a, D_80137B68);
            a[0x29] = 0;
            break;
        default:
            a[0x29] = 0;
            break;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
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
#define T2_rtpt4() __asm__ volatile("nop;nop;nop;nop;.word 0x4A280030;nop;nop;nop;nop")
#define T2_rtps4() __asm__ volatile("nop;nop;nop;nop;.word 0x4A180001;nop;nop;nop;nop")
#define T2_avsz4n() __asm__ volatile("nop;nop;nop;.word 0x4B68002E")
extern s32 SquareRoot0();
extern u8 D_800BFA55;
extern u8 D_800BFA55;
extern s32 func_8003F7A0();
extern s32 atoi();
void func_8012D9E8(u8 *a)
{
    T2SVec v[4];
    T2Vec sc;
    T2SVec pos;
    s32 flg;
    s32 otz;
    T2PolyGT4 *p = g_UiPrimitiveCursor_T2PolyGT4Ptr;
    u8 *z = a + 0x60;
    s32 k = 8;
    s32 sh = (s8)(UH(a, 0x40) >> 8) << 5;
    Mat *m;
    u8 *q;
    s32 w;
    s32 uv;
    s32 t;
    u32 *ot;

    m = &g_ScratchMatrix0_Mat_2;
    RotMatrix_gte(a + 0x54, m);
    sc.vx = H(z, 8);
    sc.vy = H(z, 0xA);
    sc.vz = H(z, 0xC);
    ScaleMatrix(m, &sc);
    gte_MulMatrix0(&g_ViewMatrix_Mat_2, &g_ScratchMatrix0_Mat_2, &g_ScratchMatrix0_Mat_2);
    pos.vx = UH(a, 0x2E);
    pos.vy = UH(a, 0x32);
    pos.vz = UH(a, 0x36);
    gte_ldv0(&pos);
    gte_rtv0();
    gte_stlvnl(D_1F800014);
    m->t[0] += g_Camera_CamT.x;
    m->t[1] += g_Camera_CamT.y;
    m->t[2] += g_Camera_CamT.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    q = D_80137E24;
    do {
        w = W(q, 4);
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
                    if (otz < 4) {
                        otz = 4;
                    }
                    p->rgb0 = (W(q, 0xC) & 0xFFFFFF) | 0x3E000000;
                    p->uv0 = W(q, 0);
                    p->uv1 = w & 0x7FFFFF;
                    uv = W(q, 8);
                    p->uv2 = uv;
                    p->uv3 = uv >> 16;
                    p->rgb1 = W(q, 0x10);
                    p->rgb2 = W(q, 0x14);
                    p->rgb3 = W(q, 0x18);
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
        s32 n = (s8)(UH(a, 0x40) >> 8);
        s32 *sc1 = &D_1F800080_s32;
        s32 *sc2 = &D_1F800084;

        f_SetEffectProjectionTransform(6);
        gte_ldv0(z2);
        if (f_ProjectEffectPointToScreenAndDepth(0) != 0) {
            return;
        }
        *sc1 -= 100;
        if (*sc1 < 4) {
            *sc1 = 4;
        }
        *sc2 = (*sc2 * H(z2, 0x10)) >> 11;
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
void func_8012E014(u8 *a)
{
    u8 *p;
    u8 *s;

    switch (a[4]) {
    case 0:
        M2C_FIELD(a, u8 **, 0x40) = D_801387C0;
        M2C_FIELD(a, u8 **, 0x3C) = D_801387C0;
        M2C_FIELD(a, u8 **, 0x50) = D_80138160;
        a[4] = 1;
        a[5] = 0;
        M2C_FIELD(a, s16 *, 0x2C) = (rand() >> 5) + 0x4E0A;
        M2C_FIELD(a, s16 *, 0x30) = (rand() >> 4) + 0x1F40;
        M2C_FIELD(a, s16 *, 0x2E) = -0x1770;
        a[0x29] = 0;
        M2C_FIELD(a, s16 *, 0x32) = 0xA0;
    case 1:
        switch (a[5]) {
        case 0:
            if (M2C_FIELD(a, s16 *, 0x2E) < -0x1A0E) {
                a[5] = 1;
            } else {
                M2C_FIELD(a, s16 *, 0x2E) -= 0x1A;
                M2C_FIELD(a, s16 *, 0x2C) += -0x10 + (rand() >> 11);
                M2C_FIELD(a, s16 *, 0x30) += -0x10 + (rand() >> 11);
            }
            break;
        case 1:
            p = M2C_FIELD(a, u8 **, 0x40);
            M2C_FIELD(a, u8 **, 0x3C) = p;
            if (p == NULL) {
                a[4] = 2;
            }
            break;
        }
        if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectFourByteStreamPayload(a);
            break;
        }
        s = g_Camera_u8Array;
        M2C_FIELD(a, s16 *, 0x48) = -M2C_FIELD(s, s16 *, 0x20);
        M2C_FIELD(a, s16 *, 0x4A) = -M2C_FIELD(s, s16 *, 0x22);
        M2C_FIELD(a, s16 *, 0x4C) = -M2C_FIELD(s, s16 *, 0x24);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_801387DC[];
extern u8 D_801387FC[];
extern u8 D_8013881C[];
void func_8012E1B4(u8 *a)
{
    u8 *o = P(a, 0x10);
    register s32 v __asm__("$17");
    s32 w;
    s32 k;

    switch (a[4]) {
    case 0:
        P(a, 0x40) = D_8013881C;
        k = a[7];
        if (k < 3 && k != 0) {
            P(a, 0x50) = D_801387FC;
        } else {
            P(a, 0x50) = D_801387DC;
        }
        a[4] = 1;
        H(a, 0x32) = -0x32;
    case 1:
        P(a, 0x3C) = P(a, 0x40);
        if (P(a, 0x3C) == NULL) {
            P(a, 0x40) = D_8013881C;
            P(a, 0x3C) = D_8013881C;
        }
        a[1] = o[1];
        if (a[1] != 0 && a[3] != 0x83) {
            switch (a[7]) {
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
            W(a, 0x34) = v;
        }
        break;
    case 2:
        P(a, 0x3C) = P(a, 0x40);
        if (P(a, 0x3C) == NULL) {
            P(a, 0x40) = D_8013881C;
            P(a, 0x3C) = D_8013881C;
        }
        w = H(a, 0x36);
        w -= 0x20;
        a[1] = 1;
        if (w < 0x61) {
            w = 0x60;
            a[4] = 3;
        }
        W(a, 0x34) = (w << 16) + 0x100;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define W_211f(p, o) (*(u32 *)((u8 *)(p) + (o)))
extern u8 D_80138184[];
extern u8 D_801382C8[];
void func_8012E370(u8 *a)
{
    u32 c;

    switch (a[4]) {
    case 0:
        W_211f(a, 0x50) = (u32)D_801382C8;
        W_211f(a, 0x58) = 0xC0000;
        W_211f(a, 0x5C) = 0x7F;
        W_211f(a, 0x3C) = (u32)(a + 0x54);
        H(a, 0x32) = -0x8C;
        H(a, 0x2C) = 0x1ABF;
        H(a, 0x2E) = -0x1A47;
        W_211f(a, 0x54) = 0x22020;
        H(a, 0x48) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x4C) = 0;
        a[0x29] = 0;
        H(a, 0x30) = 0x24A4;
        a[4] = 1;
    case 1:
        c = W_211f(a, 0x54);
        if ((c & 0xFFFFFF) > 0x1FFFFF) {
            a[4] = 2;
            break;
        }
        a[1] = 1;
        W_211f(a, 0x54) = (c + W_211f(a, 0x58)) & 0xFFFFFF;
        W_211f(a, 0x54) |= W_211f(a, 0x5C) << 24;
        W_211f(a, 0x5C) -= 0x12;
        if (W_211f(a, 0x58) > 0x6FFFF) {
            W_211f(a, 0x58) += 0xFFFD0000;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012E4B4(u8 *a)
{
    s16 v[4];
    s32 r;

    if (g_TimeStopped != 0) {
        return;
    }
    v[0] = U(a, 0x2E);
    v[1] = U(a, 0x32);
    v[2] = U(a, 0x36);
    v[0] -= (H(P(a, 0xC0), 0x1C) * 0x80) >> 12;
    v[1] -= (H(P(a, 0xC0), 0x22) * 0x80) >> 12;
    v[2] -= (H(P(a, 0xC0), 0x28) * 0x80) >> 12;
    v[0] += (H(P(a, 0xC0), 0x1A) * 0x80) >> 12;
    v[1] += (H(P(a, 0xC0), 0x20) * 0x80) >> 12;
    v[2] += (H(P(a, 0xC0), 0x26) * 0x80) >> 12;
    f_SetEffectProjectionTransform(6);
    gte_ldv0(v);
    if (f_ProjectEffectPointToScreenAndDepth(-0x20) != 0) {
        return;
    }
    D_1F800088 = D_1F800084;
    r = (rand() & 0x3F) + 0x40;
    func_8002E680(0, 0x30, r | (r << 8), 0);
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
typedef struct {
    s16 x, y, z, pad;
} SVecE;
void func_8012E5F8(u8 *a) {
    SVecE v;
    s32 t;
    u8 *q = a;

    f_SetEffectProjectionTransform(6);
    v.x = M2C_FIELD(a, s16 *, 0x2E);
    v.y = M2C_FIELD(a, s16 *, 0x32);
    v.z = M2C_FIELD(a, s16 *, 0x36);
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(0) != 0) {
        f_ResolveEffectEightByteStreamPayload(a);
    } else {
        t = *(volatile s32 *)&D_1F800084;
        *(volatile s32 *)&D_1F800090_s32 = 0;
        D_1F800088 = t;
        M2C_FIELD(q, s32 *, 0x64) = f_DrawProjectedSpriteDefinitionStream(M2C_FIELD(q, s32 *, 0x60), M2C_FIELD(q, s32 *, 0x70));
    }
}

void func_8012E6A0(u8 *a) {
    u8 *p;

    switch (a[4]) {
    case 0:
        a[4] = 1;
    case 1:
        M2C_FIELD(a, s16 *, 0x2E) -= 4;
        p = M2C_FIELD(a, u8 **, 0x38);
        M2C_FIELD(a, u8 **, 0x34) = p;
        if (p == NULL) {
            a[4] = 2;
            break;
        }
        if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012E74C(u8 *a)
{
    u32 c;

    switch (a[4]) {
    case 0:
        W_211f(a, 0x50) = (u32)D_80138184;
        W_211f(a, 0x5C) = 0x7F;
        W_211f(a, 0x3C) = (u32)(a + 0x54);
        W_211f(a, 0x54) = 0;
        W_211f(a, 0x58) = 0x101010;
        H(a, 0x48) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x4C) = 0;
        a[0x29] = 0;
        H(a, 0x32) = -0x8C;
        a[4] = 1;
    case 1:
        c = W_211f(a, 0x54);
        if ((c & 0xFFFFFF) > 0x80807F) {
            a[4] = 2;
            break;
        }
        a[1] = 1;
        W_211f(a, 0x54) = (c + W_211f(a, 0x58)) & 0xFFFFFF;
        W_211f(a, 0x54) |= W_211f(a, 0x5C) << 24;
        W_211f(a, 0x58) += 0xFFFEFEFF;
        W_211f(a, 0x5C) -= 5;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012E868(u8 *a) {
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    SVecE v;
    u8 *q = a + 0x60;
    u8 *s = M2C_FIELD(q, u8 **, 4);
    u32 sc = M2C_FIELD(a, u32 *, 0x60);
    u8 k;
    s32 t, x;
    u32 m2, m1;

    if (s != NULL) {
        k = *s;
        if (k & 0x80) {
            M2C_FIELD(q, u8 **, 8) = NULL;
            k &= 0x7F;
        } else {
            M2C_FIELD(q, u8 **, 8) = s + 1;
        }
        v.x = M2C_FIELD(a, s16 *, 0x2E);
        v.y = M2C_FIELD(a, s16 *, 0x32);
        v.z = M2C_FIELD(a, s16 *, 0x36);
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

void func_8012E974(u8 *a) {
    SVecE v;
    s32 *sp = &D_1F800084;
        u8 *q = a + 0x60;
        s32 m = M2C_FIELD(a, s32 *, 0x60);
        u32 sc = M2C_FIELD(q, u32 *, 0x10);
        s32 t, x;
        s32 *pp;
        u32 m1, m2, y;

    if (m != 0) {
        v.x = M2C_FIELD(a, s16 *, 0x2E);
        v.y = M2C_FIELD(a, s16 *, 0x32);
        v.z = M2C_FIELD(a, s16 *, 0x36);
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
            x = M2C_FIELD(q, s32 *, 0xC);
            pp = M2C_FIELD(q, s32 **, 8);
            D_1F800090_s32 = x;
            M2C_FIELD(q, s32 *, 4) = f_DrawProjectedSpriteDefinitionStream(m, *pp);
        }
    }
}

void func_8012EA70(u8 *a) {
    u8 *p;

    switch (a[4]) {
    case 0:
        a[4] = 1;
    case 1:
        M2C_FIELD(a, s16 *, 0x2E) -= 0x12;
        p = M2C_FIELD(a, u8 **, 0x38);
        M2C_FIELD(a, u8 **, 0x34) = p;
        if (p == NULL) {
            a[4] = 2;
            break;
        }
        if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012EB1C(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        M2C_FIELD(a, s32 *, 0x50) = 0;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
        M2C_FIELD(a, s16 *, 0x32) = -50;
    case 1:
        if (g_FrameCounter & 1) {
            if (++M2C_FIELD(a, s16 *, 0x4E) == 25) {
                g_EventMythicalTowerOfCourage = 2;
                a[4] = 2;
            }
        }
        a[1] = 1;
        break;
    case 2:
        M2C_FIELD(a, u32 *, 0x50) += 0xCC;
        if (M2C_FIELD(a, u32 *, 0x50) >= 0x1000) {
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
void func_8012EC08(u8 *p) {
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = M2C_FIELD(p, s32 *, 0x50);
    f_SetEffectRenderTransform(p + 0x2C, D_800A1CD4, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_80137D94, M2C_FIELD(p, s16 *, 0x4E), M2C_FIELD(p, s16 *, 0x32), 0);
}

typedef struct { s32 a, b; } PairEC;
typedef struct { PairEC p[14]; } TblEC;
extern TblEC D_80109E00;
void func_8012EC78(u8 *a) {
    TblEC t = D_80109E00;

    switch (a[4]) {
    case 0:
        F16(a, 0x4C) = 0x400;
        F16(a, 0x48) = 0;
        F16(a, 0x4A) = 0;
        F16(a, 0x4E) = 0;
        a[4] = 1;
        a[7] = 0xFF;
    case 1:
        if (++a[7] >= 14) {
            a[4] = 2;
            break;
        }
        { PairEC *q = &t.p[a[7]]; M2C_FIELD(a, s32 *, 0x3C) = q->a; M2C_FIELD(a, s32 *, 0x50) = q->b; }
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
void func_8012ED88(u8 *p) {
    s32 *d = D_1F800090;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        func_80031AC4(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(M2C_FIELD(p, s32 *, 0x3C), 0, M2C_FIELD(p, s16 *, 0x32), 0);
        M2C_FIELD(p, s16 *, 0x4E) += 0x400;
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
void func_8012EE14(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    s32 ang, r, dx, dz;
    u16 t;
    u8 *m;

    if (g_AreaSection >= 0xF) {
        M2C_FIELD(a, u8 **, 0xC) = g_FileTableEntry32;
        D_80139000 = D_801388BC[g_Tomba_zone - 0x1B];
    } else {
        D_80139000 = 0;
        M2C_FIELD(a, u8 **, 0xC) = g_FileTableEntry8;
    }
    c = &g_Camera_T2CamD0;
    {
        u16 v;
        u16 *mm = M2C_FIELD(a, u16 **, 0xC);
        v = mm[0];
        M2C_FIELD(a, s16 *, 8) = v;
        D_800A3F90 = 0x5780;
        v = mm[1];
        M2C_FIELD(a, s16 *, 0xA) = v;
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
    func_8012F188(a, &v0, &v1, &v2);
}

typedef struct { u8 pad[0x10]; s16 list[1]; } T2Grid;
s32 func_8012F864(s32 x, s32 y);
static inline void row(u8 *a, s32 y, s32 xe, s32 l)
{
    s32 xs;
    s16 *p;
    u8 *g;
    u8 n;

    if (y >= 0 && y < H(a, 0xA)) {
        if (xe >= H(a, 8)) {
            xe = H(a, 8) - 1;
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
        p += xs * H(a, 0xA) + y;
        for (; xs <= xe; xs++) {
            if (*p != -1) {
                if (D_80139000 == 0 || (s16)func_8012F864(xs, y) != 0) {
                    n = a[6];
                    if (n < 0xFE) {
                        a[6] = n + 1;
                        ((T2Grid *)a)->list[n] = *p;
                    }
                }
            }
            p += H(a, 0xA);
        }
    }
}
void func_8012F188(u8 *a, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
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

s32 func_8012F864(s32 x, s32 y) {
    return D_80138FFC_u8Ptr[y * 52 + x] & D_80139000;
}

extern s8 *D_80138FFC;
void func_8012F89C(u8 *a)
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
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor_voidPtr;
extern u8 D_801388EC_u8;
extern u8 D_801388EE_u8;
u32 *func_8012F8D8(u32 *f, u32 *ot, s32 n)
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
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    mode = c >> 24;
                    T2_stsz1(&D_1F800084);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C);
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

#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_8013000C(u32 *f, u32 *ot, s32 n)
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
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        T2_stsz0(&D_1F800084);
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C);
                        T2_stsz3(&D_1F800090_s32);
                        switch (mode & 3) {
                        case 1:
                            a = D_1F800084 > D_1F800088 ? D_1F800084 : D_1F800088;
                            b = D_1F80008C > D_1F800090_s32 ? D_1F80008C : D_1F800090_s32;
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
                            a2 = D_1F800084 < D_1F800088 ? D_1F800084 : D_1F800088;
                            b = D_1F80008C < D_1F800090_s32 ? D_1F80008C : D_1F800090_s32;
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

#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor_voidPtr;
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor_voidPtr;
extern s32 D_1F80008C_s32;
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern s32 D_1F800084_s32;
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_80130838(u32 *f, u32 *ot, s32 n)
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
                    if ((mode & 0x40) && g_ContactAngle != 0) {
                        goto next;
                    }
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

#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_80130D9C(u32 *f, u32 *ot, s32 n)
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
void func_801311FC(void)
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
    for (i = 0; i < 0x3B; i++) {
        a = (s16)D_80139014[i];
        sn = rcos(a) >> 4;
        cs = rsin(a) >> 4;
        t = rcos(a >> 2);
        D_80139094[i].vx = D_801388F4[i].x + sn;
        D_80139094[i].vz = D_801388F4[i].z + cs;
        D_80139094[i].vy = (t >> 6) - 0x7D0;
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
    *(u32 *)((u8 *)p + 8) = 0;
    do {
    *(u32 *)p = ot[0x7FF] | 0x02000000;
    ot[0x7FF] = (u32)p;
    } while (0);
    g_UiPrimitiveCursor = (u8 *)p + 0xC;
}

#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_801316A8(u32 *f, u32 *ot, s32 n, s32 dp)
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
                    if ((mode & 0x40) && g_ContactAngle != 0) {
                        goto next;
                    }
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

#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_80131BB0(u32 *f, u32 *ot, s32 n, s32 dp)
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
                        if ((mode & 0x40) && g_ContactAngle != 0) {
                            goto next;
                        }
                        T2_stsz0(&D_1F800084_s32);
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C_s32);
                        T2_stsz3(&D_1F800090_s32);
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

void func_801321C4(RECT16 *a) {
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
#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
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
            r = func_801316A8(e + 1, ot, v & 0xFFFF, 0);
            func_80131BB0(r, ot, v >> 16, 0);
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
                r = func_80130838(e + 1, ot, v & 0xFFFF);
                func_80130D9C(r, ot, v >> 16);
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
                r = func_8012F8D8(e + 1, ot, v & 0xFFFF);
                func_8013000C(r, ot, v >> 16);
            }
            if (g_AreaSection < 0xF) {
                func_801311FC();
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
u32 *func_80132690(u32 *f, u32 *ot, s32 n)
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

u32 *func_801329C4(u32 *f, u32 *ot, s32 n)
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
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        p->uv1 = f[3];
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
                        mode = c >> 24;
                        switch (mode) {
                        case 1:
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
                        case 2:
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
u32 *func_80132690();
u32 *func_801329C4();
void func_80132DC0(u32 *a0, void *a1)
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
        func_80131BB0(func_801316A8(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        gte_ldfcdir(0x500, 0, 0);
        if (g_InsideWeaponlessInterior != 0) {
            func_800803DC(a0, a1);
        } else {
            a0 += 4;
            do {
                w = *s1;
            } while (0);
            func_801329C4(func_80132690(a0, a1, w & 0xFFFF), a1, w >> 16);
        }
    }
}

#define AREA_gte_lddp(r0) __asm__ volatile("mtc2	%0, $8" : : "r"(r0))
#define AREA_gte_ldrgb_r(r0) __asm__ volatile("mtc2	%0, $6" : : "r"(r0))
#define AREA_gte_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define AREA_gte_strgb(r0) __asm__ volatile("swc2	$22, 0( %0 )" : : "r"(r0) : "memory")
extern u32 D_1F800080;
void func_80132EFC(u32 *p, s32 b) {
    u32 s = D_1F800080 * 0x41C64E6D + 0x3039;

    D_1F800080 = s;
    AREA_gte_lddp(b / 4 + (s >> 22));
    AREA_gte_ldrgb_r(*p);
    AREA_gte_dpcs();
    AREA_gte_strgb(p);
}

void func_80132F5C(void) {
    u32 i;
    u8 *p;

    D_801388EC = 0;
    D_801388EE = 0;
    D_80139004 = 0;
    D_801388F0 = 0;
    if (g_TimeStopped != 0) {
        for (i = 0, p = D_80138AC0; i < 6; i++, p += 8) {
            func_801321C4(p);
        }
    }
}

void func_8012D9E8();
void func_80132FD0(u8 *a) {
    u8 *b = a + 0x60;
    s32 y;
    s32 x;
    s32 v;
    u8 t;

    switch (a[4]) {
    case 0:
        a[0xB] = 0x20;
        W(a, 0x18) = (s32)func_8012D9E8;
        H(a, 0x80) = 0x46;
        H(a, 0x82) = 0x8C;
        a[0] = 2;
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        H(a, 0x40) = 0;
        H(a, 0x42) = 0;
        a[0x29] = 0;
        H(a, 0x44) = 0;
    case 1:
        switch (a[5]) {
        case 0:
            t = a[7];
            a[7] += 0xFF;
            if (t == 0) {
                a[5] = 1;
                a[0] = 1;
            }
            break;
        case 1:
            H(a, 0x42) += 0xC;
            if (H(a, 0x42) >= 0x100) {
                H(a, 0x42) = 0x100;
                a[5] = 2;
                a[7] = 0x28;
            }
            break;
        case 2:
            a[7] += 0xFF;
            break;
        case 3:
            H(a, 0x42) -= 0xC;
            if (H(a, 0x42) <= 0) {
                H(a, 0x42) = 0;
                a[5] = 0;
                a[7] = 0x28;
            }
            break;
        case 0x20:
            H(a, 0x42) -= 0xC;
            if (H(a, 0x42) <= 0) {
                H(a, 0x42) = 0;
                a[5]++;
            }
            break;
        case 0x21:
            a[4] = 3;
            break;
        }
        H(a, 0x40) += 0x100;
        if (H(a, 0x40) >= 0x600) {
            H(a, 0x40) -= 0x600;
        }
        if (a[3] == 7 && (D_800BFA06 & 8) && H(a, 0x42) < 0x180) {
            H(a, 0x42) += 4;
        }
        y = H(a, 0x42) * 24;
        x = H(a, 0x42) * 704;
        H(b, 8) = H(b, 0xC) = y / 32;
        if (H(b, 8) < 0x1000) {
            H(b, 8) = H(b, 0xC) = 0x1000;
        }
        do {
        switch (a[3]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
        case 7:
            H(b, 0xA) = x / 32;
            break;
        case 4:
            H(b, 0xA) = x / 45;
            break;
        case 8:
            H(b, 0xA) = -x / 45;
            break;
        case 6:
            H(b, 0xA) = x / 45;
            break;
        case 9:
            H(b, 0xA) = x / 32;
            break;
        }
        } while (0);
        H(b, 0) = U(a, 0x2E);
        H(b, 4) = U(a, 0x36);
        switch (a[3]) {
        case 4:
            H(b, 2) = U(a, 0x32) - (H(a, 0x42) * 504) / 256;
            break;
        case 8:
            H(b, 2) = U(a, 0x32) + (H(a, 0x42) * 504) / 256;
            break;
        case 6:
            H(b, 2) = U(a, 0x32) - (H(a, 0x42) * 504) / 256;
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
        case 7:
        case 9:
            H(b, 2) = U(a, 0x32) - (H(a, 0x42) * 896) / 256;
            break;
        }
        H(b, 0x10) = H(a, 0x42) * 16;
        if (a[3] != 8) {
            H(a, 0x84) = H(a, 0x86) = U(a, 0x32) - U(b, 2) + 0xC8;
        } else {
            s32 t;
            H(a, 0x84) = 0;
            t = H(a, 0x32) - H(b, 2);
            t = abs(t);
            H(a, 0x86) = t + 0xC8;
        }
        H(a, 0x80) = 0x64;
        H(a, 0x82) = 0xC8;
        H(a, 0x54) = 0;
        H(a, 0x56) = -g_CameraYaw;
        H(a, 0x58) = 0;
        if (a[0x29] != 0) {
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
            H(a, 0x44) += v;
            if (H(a, 0x44) > 0x1000) {
                H(a, 0x44) = 0x1000;
            }
        } else {
            H(a, 0x44) -= 0x10;
            if (H(a, 0x44) < 0) {
                H(a, 0x44) = 0;
            }
        }
        f_MarkAndQueueActorForRenderByClass(a);
        a[0x29] = 0;
        break;
    case 2:
        if (a[5] == 0x80) {
            a[5] = 0x20;
            a[0] = 2;
            a[4] = 1;
            f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U(a, 0x32)));
            break;
        }
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80132FD0();
extern s16 D_80138AF0[][3];
u8 *func_80133574(u8 *owner, s16 k) {
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = func_80132FD0;
    p[2] = 0x12;
    *(u8 **)(p + 0x10) = owner;
    p[3] = k;
    *(s16 *)(p + 0x2E) = D_80138AF0[k][0];
    *(s16 *)(p + 0x32) = D_80138AF0[k][1];
    *(s16 *)(p + 0x36) = D_80138AF0[k][2];
    return p;
}

extern s16 D_80137C2C[];
void func_8012E5F8();
static inline u8 *SpawnNext_362c(u8 *owner)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = func_8013362C;
    P(p, 0x10) = owner;
    p[2] = 0x1A;
    p[3] = 0;
    return p;
}
void func_8013362C(u8 *a)
{
    s32 vec[4];
    s16 *t;
    u8 *q;
    s32 v;
    u16 x;

    switch (a[4]) {
    case 0:
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = func_8012E5F8;
        H(a, 0x80) = 0x64;
        H(a, 0x82) = 0xC8;
        H(a, 0x84) = 0xC8;
        a[4] = 1;
        a[0] = 1;
        t = D_80137C2C;
        x = t[0];
        H(a, 0x86) = 0x190;
        H(a, 0x40) = 0;
        H(a, 0x70) = x;
        H(a, 0x72) = t[1];
        W(a, 0x60) = (s32)(t + 2);
        W(a, 0x64) = (s32)(t + 2);
        H(a, 0x2E) = 0x5238;
        H(a, 0x32) = -0x1C8B;
        H(a, 0x36) = 0x2340;
        H(a, 0x68) = U(a, 0x2E) + 0x40 - (rand() & 0x7F);
        v = (rand() & 0x7F) + 0x100;
        H(a, 0x6A) = U(a, 0x32) + v;
        H(a, 0x6C) = U(a, 0x36) + 0x10 - (rand() & 0x1F);
        H(a, 0x6E) = 0;
    case 1:
        H(a, 0x40)++;
        if (H(a, 0x40) == 7 && a[3] < 0xC) {
            q = SpawnNext_362c(P(a, 0x10));
            q[3] = a[3] + 1;
        }
        if (H(a, 0x40) >= 0x10 || (W(a, 0x60) = W(a, 0x64)) == 0 || H(a, 0x32) >= -0x1770) {
            a[4] = 2;
        } else if (f_TestAndQueueActorForRender(a) != 0) {
            func_8010EEA8(a);
            if (((g_FrameCounter + a[3]) & 7) == 0) {
                ((s16 *)vec)[1] = U(a, 0x68);
                ((s16 *)vec)[3] = U(a, 0x6A);
                ((s16 *)vec)[5] = U(a, 0x6C);
                H(a, 0x68) = U(a, 0x68) + 0x80 - (rand() & 0xFF);
                H(a, 0x6A) = U(a, 0x6A) - 0x64;
                H(a, 0x6C) = U(a, 0x6C) + 0x40 - (rand() & 0x7F);
                f_SpawnTransientEffectAtFixedPosition(0xD, vec, -0x1E);
            }
            H(a, 0x6E)--;
            if (H(a, 0x6E) <= 0) {
                f_PlaySoundEffect(2, -0xE, 0);
                H(a, 0x6E) = 9;
            }
        }
        H(a, 0x32) = U(a, 0x32) + 0x10;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 *func_80133900(s32 a) {
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = func_8013362C;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x2] = 26;
    p[0x3] = 0;
    return p;
}

extern u8 D_80138B8C[];
extern u8 D_80138B6C[];
extern u8 D_80137BE8[];
void func_8012E868();
void func_8012E974();
static inline void ApplyVelocity_3958(u8 *a)
{
    W(a, 0x2C) += H(a, 0x4E) << 8;
    W(a, 0x30) += H(a, 0x50) << 8;
    W(a, 0x34) += H(a, 0x52) << 8;
    f_TestAndQueueActorForRender(a);
}
void func_80133958(u8 *a)
{
    s32 *q = (s32 *)(a + 0x60);
    s32 k;
    s32 v;
    u8 c;

    switch (a[4]) {
    case 0:
        H(a, 0x80) = 0x38;
        H(a, 0x82) = 0x70;
        H(a, 0x84) = 0x8C;
        H(a, 0x86) = 0xF0;
        a[0] = 1;
        a[0xB] = 0x20;
        switch (a[3]) {
        case 0:
            *(void **)(a + 0x18) = func_8012E868;
            W(a, 0x60) = 0;
            v = (s32)(D_80138B8C + (rand() & 7));
            q[2] = v;
            q[1] = v;
            q[3] = (s32)D_80138B6C;
            a[6] = 5;
            a[7] = 0;
            break;
        case 1:
            *(void **)(a + 0x18) = func_8012E974;
            H(a, 0x44) = 0x800;
            q[2] = (s32)D_80137BE8;
            q[1] = (s32)(D_80137BE8 + 4);
            W(a, 0x60) = (s32)(D_80137BE8 + 4);
            q[3] = 0;
            a[6] = 0x10;
            a[5] = 0;
            H(a, 0x40) = 0x140;
            H(a, 0x42) = 0;
            break;
        }
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            f_TestAndQueueActorForRender(a);
            break;
        }
        c = a[6]--;
        if (c == 0) {
            a[4] = 2;
            break;
        }
        k = a[3];
        switch (k) {
        case 0:
            v = q[2];
            q[1] = v;
            if (v == 0) {
                q[2] = (s32)D_80138B8C;
                q[1] = (s32)D_80138B8C;
            }
            H(a, 0x32) = U(a, 0x32) - (a[6] << 3);
            q[0] += 0x190019;
            a[7]++;
            break;
        case 1:
            f_ResolveActorAreaPlanePosition(a);
            if (func_8004951C(a, 0, -0x8C) != 0) {
                a[0] = 2;
                a[4] = 2;
                return;
            }
            v = q[1];
            q[0] = v;
            if (v == 0) {
                v = q[2] + 4;
                q[1] = v;
                q[0] = v;
            }
            H(a, 0x70) = U(a, 0x40) + (rcos(H(a, 0x42)) >> 6);
            H(a, 0x72) = U(a, 0x40) + (rsin(H(a, 0x42)) >> 6);
            H(a, 0x40) = U(a, 0x40) + 0xC;
            H(a, 0x42) = U(a, 0x42) + (rand() & 0xFF);
            switch (a[5]) {
            case 0:
                if (a[6] < 4) {
                    a[0] = 2;
                    a[5] = 1;
                }
                break;
            case 1:
                q[3] += (u32)(0x1000 - q[3]) >> 3;
                break;
            }
            break;
        }
        ApplyVelocity_3958(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80133958();
u8 *func_80133CAC(s16 kind, u8 *owner, u16 *pos, u16 *vel) {
    u8 *p = f_AllocateActorRecordByType(3, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = func_80133958;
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
void func_80133D74(u8 *a)
{
    u8 *o = P(a, 0x10);
    s32 *q = (s32 *)(a + 0x60);
    s32 v;

    switch (a[4]) {
    case 0:
        a[0] = 3;
        H(a, 0x80) = 0x38;
        H(a, 0x82) = 0x70;
        H(a, 0x84) = 0x8C;
        H(a, 0x86) = 0xF0;
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = func_8012E868;
        W(a, 0x60) = 0x800030;
        q[2] = (s32)D_80138BB4;
        q[1] = (s32)D_80138BB4;
        q[3] = (s32)D_80138B94;
        a[4] = 1;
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
        H(a, 0x2E) = U(P(o, 0xD8), 0x2C);
        H(a, 0x32) = U(P(o, 0xD8), 0x30);
        H(a, 0x36) = U(P(o, 0xD8), 0x34);
        H(a, 0x2E) = U(a, 0x2E) + ((H(P(o, 0xD8), 0x18) * 0x40) >> 12);
        H(a, 0x32) = U(a, 0x32) + ((H(P(o, 0xD8), 0x1E) * 0x40) >> 12);
        H(a, 0x36) = U(a, 0x36) + ((H(P(o, 0xD8), 0x24) * 0x40) >> 12);
        if (o[4] != 1) {
            break;
        }
        a[1] = o[1];
        if (a[1] != 0) {
            f_QueueClass2Or9ActorForRender(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define GTE_RTPT() __asm__ volatile("nop;" "nop;" ".word 0x4A280030")
#define GTE_RTPS() __asm__ volatile("nop;" "nop;" ".word 0x4A180001")
#define GTE_NCLIP() __asm__ volatile("nop;" "nop;" ".word 0x4B400006")
#define GTE_AVSZ4() __asm__ volatile("nop;" "nop;" ".word 0x4B68002E")
/* func_801341E8_ffa0, inlined */
static inline s32 func_801341E8_ffa0(u8 *poly, u8 *v, s32 *flag) {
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
s32 func_80133F38(u8 *poly, u8 *v, s32 dz)
{
    s32 flag;
    s32 z;
    s32 *zp;
    u32 *ot;
    u32 *p;

    z = func_801341E8_ffa0(poly, v, &flag);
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
        *p = W(poly, 0x4); p++;
        *p = W(poly, 0x8); p++;
        *p = W(poly, 0xC); p++;
        *p = W(poly, 0x10); p++;
        *p = W(poly, 0x14); p++;
        *p = W(poly, 0x18); p++;
        *p = W(poly, 0x1C); p++;
        *p = W(poly, 0x20); p++;
        *p = W(poly, 0x24); p++;
        *p = W(poly, 0x28); p++;
        *p = W(poly, 0x2C); p++;
        *p = W(poly, 0x30); p++;
        g_UiPrimitiveCursor = (u8 *)p;
        return 0;
    }
    goto rs_ret;
}

#define GTE_RTPT() __asm__ volatile("nop;" "nop;" ".word 0x4A280030")
#define GTE_RTPS() __asm__ volatile("nop;" "nop;" ".word 0x4A180001")
#define GTE_NCLIP() __asm__ volatile("nop;" "nop;" ".word 0x4B400006")
#define GTE_AVSZ4() __asm__ volatile("nop;" "nop;" ".word 0x4B68002E")
s32 func_801341E8(u8 *poly, u8 *v, s32 *flag) {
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
void func_801342C8(s16 kind, s16 idx)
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

s32 f_UpdatePipeAreaTrolleyNpcDialogue(u8 *a)
{
    u8 *t = g_Tomba;
    s32 *pos;
    s16 dz;
    s16 dx;
    s32 c;
    s32 z;

    if (H(a, 0x74) == 0) {
        pos = (s32 *)(t + 0x2C);
    } else {
        pos = (s32 *)(t + 0x34);
    }
    switch (a[0x78]) {
    case 0:
        if (H(a, 0x72) == 2) {
            if (H(a, 0x74) == 0) {
                dz = 0;
                dx = U(a, 0x76) - U(t, 0x2E);
            } else {
                dx = 0;
                dz = U(a, 0x76) - U(t, 0x36);
            }
            H(a, 0x72) = f_TestWrappedAngleSide((s16)ratan2(-dz, dx), H(t, 0x140), 0);
        }
        H(a, 0x64) = U(a, 0x76) - U(pos, 2);
        if (H(a, 0x64) == 0) {
            return 1;
        }
        t[5] = 0x21;
        t[6] = 0;
        if (H(a, 0x72) != t[0x147]) {
            a[0x78] = 1;
        } else {
            a[0x78] = 2;
        }
        break;
    case 1:
        if (H(a, 0x72) == 0) {
            dx = U(t, 0x140);
        } else {
            dx = (U(t, 0x140) - 0x800) & 0xFFF;
        }
        if (f_StepActorYawTowardAngle(t, dx, 0x100) != 0) {
            t[0x147] = a[0x72];
            a[0x78]++;
        }
        break;
    case 2:
        if (H(a, 0x72) == 0) {
            H(t, 0x44) = 0xC00;
        } else {
            H(t, 0x44) = -0xC00;
        }
        f_SetTombaAnimationIfChanged(t, 0xCE, 4);
        a[0x78]++;
    case 3:
        if (H(a, 0x64) > 0) {
            z = H(a, 0x76);
            if (H(pos, 2) < z) {
                goto skip;
            }
        } else {
            if (H(pos, 2) > H(a, 0x76)) {
                goto skip;
            }
            z = H(a, 0x76);
        }
        *pos = z << 16;
        H(t, 0x44) = 0;
    skip:
        f_AdvanceTombaAlongMovementVector(t, 0);
        f_UpdateTombaMovementOrientation(t);
        if (H(t, 0x44) == 0) {
            f_ResetTombaControlState(t);
            return 1;
        }
        break;
    }
    return 0;
}
