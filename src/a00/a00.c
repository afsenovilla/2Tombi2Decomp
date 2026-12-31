#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s16 g_WaterHeight;
extern u16 g_FrameCounter_u16;
#define SP19E g_WaterHeight

/* Updates Tomba's vertical motion around the A00 water surface, including entry rise/fall phases, buoyancy
 * oscillation, waterline clamping, area-specific splash effects, and the above-water flag at +0x148. */

void f_UpdateA00TombaWaterSurfaceMotion(u8 *a, s32 mode) {
    s16 v[6];
    s16 dy;
    s16 t;

    if (a[0x145] & 1) {
        return;
    }
    dy = -0x14;
    if (H(a, 0x17E) < 0) {
        dy = -0xA;
    }
    switch (a[7]) {
    case 0:
        f_ApplyTombaStatusCommand(a, 2);
        t = U(a, 0x4A) - 0x3200;
        if (t < 0) {
            H(a, 0x50) = 0x1400;
        } else {
            if (t > 0xC00) {
                t = 0xC00;
            }
            H(a, 0x50) = t / 2 + 0x1400;
        }
        a[7]++;
    case 1:
        W(a, 0x30) += H(a, 0x50) << 8;
        if ((s16)(H(a, 0x50) -= 0x180) <= 0) {
            a[7]++;
        }
        break;
    case 2:
        if (g_GameState.area == 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x10E, a + 0x2C, -0xA);
        } else if (g_GameState.area == 6) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x70E, a + 0x2C, -0xA);
        } else if (g_GameState.area == 0xE) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0xF0D, a + 0x2C, -0xA);
        }
        a[7]++;
    case 3:
    case 4:
        W(a, 0x30) -= H(a, 0x50) << 8;
        if (a[7] == 3) {
            H(a, 0x50) += 0x180;
        } else {
            H(a, 0x50) += 0x80;
        }
        if (H(a, 0x50) >= 0x1000) {
            H(a, 0x50) = 0x1000;
        }
        if (SP19E + dy >= H(a, 0x32)) {
            H(a, 0x32) = SP19E;
            if (g_GameState.area == 0) {
                f_SpawnTransientEffectAtFixedPosition(0x10D, a + 0x2C, -0xA);
            } else if (g_GameState.area == 6) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, a + 0x2C, -0xA);
            } else if (g_GameState.area == 0xE) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, a + 0x2C, -0xA);
            }
            H(a, 0x32) += dy;
            if (a[0x146] == 0 && !(a[0x14A] & 2)) {
                a[7] = 6;
            } else {
                a[7] = 5;
            }
            H(a, 0x50) = 0;
        }
        break;
    case 5:
        W(a, 0x30) += H(a, 0x50) << 8;
        if ((s16)(H(a, 0x50) += 0x80) >= 0x600) {
            H(a, 0x50) = 0;
            a[7]--;
        }
        break;
    case 6:
        if (SP19E + dy < H(a, 0x32)) {
            W(a, 0x30) -= H(a, 0x50) << 8;
            if ((s16)(H(a, 0x50) += 0x100) >= 0x1000) {
                H(a, 0x50) = 0x1000;
            }
            if (SP19E + dy >= H(a, 0x32)) {
                H(a, 0x32) = SP19E;
                if (g_GameState.area == 0) {
                    f_SpawnTransientEffectAtFixedPosition(0x10D, a + 0x2C, -0xA);
                } else if (g_GameState.area == 6) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, a + 0x2C, -0xA);
                } else if (g_GameState.area == 0xE) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, a + 0x2C, -0xA);
                }
                H(a, 0x50) = 0;
                H(a, 0x32) += dy;
            }
        } else if (a[0x146] != 0 || (a[0x14A] & 2)) {
            a[7] = 5;
        }
        if (mode != 0) {
            mode = 7;
        } else {
            mode = 3;
        }
        if (!(g_FrameCounter_u16 & mode)) {
            v[1] = U(a, 0x2E) + ((rcos(H(a, 0x56) + 0x800) * 100) >> 12);
            v[3] = SP19E + 0x1E;
            v[5] = U(a, 0x36) - ((rsin(H(a, 0x56) + 0x800) * 100) >> 12);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        break;
    }
    if (SP19E + H(a, 0x62) / 2 < H(a, 0x32)) {
        a[0x148] = 1;
    } else {
        a[0x148] = 0;
    }
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_DashButton;
extern u16 g_GroundFlags;
extern u16 D_1F8001A8;
/* A00 swimming state machine. It initializes water movement, selects normal/dash swim animations from
 * directional state, updates horizontal and water-surface motion, probes terrain, and emits periodic swim
 * sounds. */
void f_UpdateA00TombaSwimming(u8 *a) {
    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        a[0x16A] = 0;
        H_f12c(a, 0x50) = 0;
        a[0x17B] = 1;
        H_f12c(a, 0x58) = 0;
        a[0x145] = 0;
        f_ClearTombaInteractionState(a);
        a[0x181] = 1;
        a[0x146] = 0;
        a[7] = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDC, 4);
    case 1:
        f_ReadTombaDirectionalInput(a, 1);
        if (!(a[0x14A] & 2)) {
            a[6]++;
        } else if (a[0x149] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDD, 6);
        }
        f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_UpdateA00TombaWaterSurfaceMotion(a, 0);
        f_ProcessTombaActionAndJumpInput(a);
        H_f12c(a, 0x16C) = 0;
        H_f12c(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, H_f12c(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            H_f12c(a, 0x6A) = p;
            H_f12c(a, 0x16C) = q;
        }
        break;
    case 2:
        f_ReadTombaDirectionalInput(a, 1);
        if (a[0x14A] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            a[6]--;
            f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        } else {
            f_SetTombaAnimationIfChanged(a, 0xDB, 6);
            if (g_ButtonsPressedThisFrame & g_DashButton) {
                H_f12c(a, 0x40) = 8;
                H_f12c(a, 0x42) = 1;
                a[6]++;
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 1);
            } else {
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
            }
        }
        f_UpdateA00TombaWaterSurfaceMotion(a, 0);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_ProcessTombaActionAndJumpInput(a);
        H_f12c(a, 0x16C) = 0;
        H_f12c(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, H_f12c(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            H_f12c(a, 0x6A) = p;
            H_f12c(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 15) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        f_ReadTombaDirectionalInput(a, 1);
        if (a[0x14A] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            a[6] = 1;
            f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        } else {
            if (g_ButtonsPressedThisFrame & g_DashButton) {
                H_f12c(a, 0x40) = 8;
                H_f12c(a, 0x42)++;
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], H_f12c(a, 0x42));
            } else {
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
            }
            if (--H_f12c(a, 0x40) == 0) {
                a[6]--;
            }
        }
        f_UpdateA00TombaWaterSurfaceMotion(a, 1);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_ProcessTombaActionAndJumpInput(a);
        H_f12c(a, 0x16C) = 0;
        H_f12c(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, H_f12c(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            H_f12c(a, 0x6A) = p;
            H_f12c(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    }
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 g_GameState_u8Array_2[];
extern u8 g_SceneState_u8Array[];
extern u8 g_CameraState_mode;
extern s32 D_1F800184;
extern u8 *g_CurrentCooperativeWorker;
extern u8 D_1F80019C;
void func_8010C740(void);
/* Runs Tomba's weaponless-interior entry sequence. It selects the entry animation, records transition
 * direction/interior, prepares camera and player state, and starts the fade callback at 0x8010C748. */
void f_UpdateTombaInteriorEntry(u8 *a)
{
    u8 *g;
    u8 k;
    s32 m;
    u8 *p;

    f_SpawnTombaMovementHintController(a);
    if (g_GameState_u8Array_2[0x2C] == 2) {
        a[1] = 0;
        a[4] = 5;
        f_SetTombaAnimationIfChanged(a, 0xA7, 0);
        return;
    }
    a[1] = 1;
    f_UpdateTombaMovementOrientation(a);
    H_f12c(a, 0x142) = 0;
    H_f12c(a, 0x58) = 0;
    f_ResetTombaControlState(a);
    f_ApplyTombaFacingYaw(a);
    f_SetTombaAnimationIfChanged(a, 2, 0);
    f_SpawnLinkedActorShadow(a);
    g = g_SceneState_u8Array;
    if (g[0xE] != 0 && (k = g[0xF]) == 2) {
        g[0x17] = a[0x147] << 4;
        a[5] = 0x24;
        a[6] = 0;
        g_CameraState_mode = 0x80;
        D_1F800184 = 0;
        p = g_CurrentCooperativeWorker;
        m = 3;
        D_1F80019C = m;
        H_f12c(p, 0x4C) = m;
        H_f12c(p, 0x4E) = 1;
        g[0x10] = k;
        f_StopVoicePlayback(p);
        f_StartCooperativeWorker(func_8010C740, 0x1C, 0, 3);
        D_1F80019C = 0;
        f_PlayAreaBackgroundTrack(g_GameState_u8Array_2[0]);
    }
}

/* Reconstructs Tomba's world position from an attached actor's position and pitch plus Tomba's stored radial,
 * vertical, and model offsets. The resident support-transform dispatcher uses this for several area-0
 * category-4 actor subtypes. */
void f_UpdateA00TombaAttachedActorTransform(void *arg0, void *arg1) {
    s32 temp_lo;
    s32 temp_s0;
    s32 temp_s0_2;
    s32 temp_s2_2;
    s32 temp_s3;
    void *temp_s2;

    temp_s2 = M2C_FIELD(arg0, void **, 0x10);
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(temp_s2, u16 *, 0x30) + ((s32) (rcos(M2C_FIELD(temp_s2, s16 *, 0xC)) * M2C_FIELD(arg0, s16 *, 0x156)) >> 0xC));
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x58)) * M2C_FIELD(arg0, s16 *, 0x64)) >> 0xC));
    temp_s0 = (s32) (rsin(M2C_FIELD(temp_s2, s16 *, 0xC)) * M2C_FIELD(arg0, s16 *, 0x156)) >> 0xC;
    temp_s3 = (s32) (rsin(M2C_FIELD(arg1, s16 *, 0x56)) * (s16) temp_s0) >> 0xC;
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) (M2C_FIELD(temp_s2, u16 *, 0x2C) - ((s32) (rcos(M2C_FIELD(arg1, s16 *, 0x56)) * (s16) temp_s0) >> 0xC));
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(temp_s2, u16 *, 0x34) + temp_s3);
    temp_s0_2 = (s32) (rsin(M2C_FIELD(arg0, s16 *, 0x58)) * M2C_FIELD(arg0, s16 *, 0x64)) >> 0xC;
    temp_s2_2 = (s32) (rsin(M2C_FIELD(arg0, s16 *, 0x56)) * (s16) temp_s0_2) >> 0xC;
    temp_lo = rcos(M2C_FIELD(arg0, s16 *, 0x56)) * (s16) temp_s0_2;
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(arg0, u16 *, 0x36) + temp_s2_2);
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) (M2C_FIELD(arg0, u16 *, 0x2E) - (temp_lo >> 0xC));
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
extern u16 g_ButtonsHeld;
/* Area-0 vertical-climb state handler. Up/down input selects animations 0x41/0x43 around idle 0x40, advances
 * along the climbable contact, and detaches into the common airborne state when the movement probe exits the
 * surface. */
void f_UpdateA00TombaVerticalClimb(u8 *a) {
    s32 k;

    switch (a[6]) {
    case 0:
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0x40, 0);
        a[7] = 0;
        a[6]++;
    case 1:
        if (g_ButtonsHeld & 0x10) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(0x97, 0, -0x1E);
            }
            k = 0;
            f_SetTombaAnimationIfChanged(a, 0x41, 0);
            f_AdvanceActorSkeletalAnimation(a);
        } else if (g_ButtonsHeld & 0x40) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(0x97, 0, -0x1E);
            }
            k = 1;
            f_SetTombaAnimationIfChanged(a, 0x43, 0);
            f_AdvanceActorSkeletalAnimation(a);
        } else {
            f_AdvanceActorSkeletalAnimation(a);
            f_SetTombaAnimationIfChanged(a, 0x40, 4);
            k = 2;
        }
        if (f_UpdateTombaVerticalClimbTraversal(a, k) != 0 && f_IsJumpButtonPressed() != 0) {
            a[5] = 4;
            a[6] = 2;
            a[0x164] = 0;
            M2C_FIELD(a, s32 *, 0x158) = 0;
            a[7] = 0;
            F16(a, 0x58) = 0;
            F16(a, 0x40) = 8;
            f_PlaySoundEffect(0x1D, 0, 0);
            f_ReadTombaDirectionalInput(a, 0);
            a[0x149] = (a[0x14A] & 1) + 2;
            f_SetTombaAnimationIfChanged(a, 0x14, 0);
        }
        break;
    }
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern u8 D_800A4708[];
s32 f_ResolveTombaOrientedPlatformContact();
/* Moves Tomba along the currently attached rotating support using a mode-indexed speed, support orientation,
 * and stored offsets. It revalidates oriented-platform contact and returns nonzero while attachment remains
 * valid. */
s32 f_MoveTombaAlongA00RotatingSupport(u8 *a, s32 n)
{
    u8 *p;
    u8 *q;
    u32 ang;
    s16 dy;
    s16 t;

    p = (u8 *)W_d1fb(a, 0x158);
    q = (u8 *)W_d1fb(a, 0x10);
    do {
        if (a[0x165]) {
            n += 3;
        }
        H_f12c(a, 0x44) = -((s8)D_800A4708[n] << 8);
    } while (0);
    ang = U(q, 0xC);
    if (ang > 0x800) {
        U(a, 0x142) = (ang + 0x400) & 0xFFF;
        if (a[0x147] == 0) {
            ang = (ang + 0x400) & 0xFFF;
        } else {
            ang = (ang - 0x400) & 0xFFF;
        }
    } else {
        U(a, 0x142) = (ang - 0x400) & 0xFFF;
        if (a[0x147] == 1) {
            ang = (ang + 0x400) & 0xFFF;
        } else {
            ang = (ang - 0x400) & 0xFFF;
        }
        H_f12c(a, 0x44) = -H_f12c(a, 0x44);
    }
    f_ApplyTombaMirroredTargetYaw(a);
    H_f12c(a, 0x36) += (rcos((s16)ang) << 5) >> 12;
    W_d1fb(a, 0x34) += H_f12c(a, 0x4C) * H_f12c(a, 0x44);
    W_d1fb(a, 0x30) += H_f12c(a, 0x4A) * H_f12c(a, 0x44);
    dy = U(a, 0x32) - U(q, 0x30);
    t = (rsin(H_f12c(q, 0xC)) * (H_f12c(p, 0x80) - 100)) >> 12;
    if (t > 0) {
        t = -t;
    }
    if (dy < 0 && t >= dy) {
        H_f12c(a, 0x32) = U(q, 0x30) + t;
    }
    f_UpdateTombaForwardContactProbe(a);
    if (!f_ResolveTombaOrientedPlatformContact(a, p, q)) {
        a[0x164] = 0;
        W_d1fb(a, 0x158) = 0;
        H_f12c(a, 0x44) = 0;
        H_f12c(a, 0x32) += 0x10;
        f_DetachTombaFromSupport(a, 0);
        return 0;
    }
    H_f12c(a, 0x36) = U(q, 0x34) + U(a, 0x152);
    H_f12c(a, 0x32) = U(q, 0x30) + U(a, 0x156);
    return 1;
}

/* Updates Tomba's actor-relative transform for an A00 category-4, collision-subtype-5 support. It maintains
 * contact ownership and returns the pressed detach/jump input mask when applicable. */
s32 f_UpdateTombaOnA00Type5Support(u8 *a, u8 *b)
{
    u8 *q;
    s16 t;
    s32 u;
    s32 x;

    q = (u8 *)W_d1fb(a, 0x10);
    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (*(u16 *)0x1F800172 | 0x50))) {
        H_f12c(a, 0x2E) = U(q, 0x2C) + U(a, 0x152);
        H_f12c(a, 0x32) = U(a, 0x64) + (U(q, 0x30) + U(a, 0x156));
        return g_ButtonsHeld;
    }
    H_f12c(a, 0x2E) = U(q, 0x2C) + U(a, 0x152) + 0x28;
    t = (rsin(H_f12c(a, 0x58)) * H_f12c(a, 0x64)) >> 12;
    u = (rsin(H_f12c(a, 0x56)) * t) >> 12;
    x = rcos(H_f12c(a, 0x56)) * t;
    H_f12c(a, 0x36) += u;
    H_f12c(a, 0x2E) -= x >> 12;
    H_f12c(a, 0x32) = ((rsin(H_f12c(q, 0xC)) * H_f12c(a, 0x152)) >> 12) + (U(q, 0x30) + U(a, 0x156));
    H_f12c(a, 0x32) += (rcos(H_f12c(a, 0x58)) * H_f12c(a, 0x64)) >> 12;
    return 0;
}

extern u8 g_FileTable_u8Array[];
extern u8 D_8001B7B0[];
extern u8 g_UsingItem;
extern u8 D_8014AABC_u8Array[];
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 *g_FileTableEntry11;
extern s16 D_1F8000F0;
extern s16 g_CameraYaw;
typedef struct { s16 x, y, z, pad; } SVecDD58;
extern SVecDD58 g_ScratchVectorA_SVecDD58;
extern u8 g_ScratchMatrix0[];
extern u8 g_Camera_u8Array[];
extern s8 D_800BF80D;
extern u8 g_Tomba_u8;
extern u8 D_8014ABE8[];
extern u8 D_8014AC08[];
extern s16 g_TombaX;
extern s16 g_TombaY;
extern s16 g_TombaZ;
extern u8 D_1F80027A;
/* Transforms Tomba's stored radial and vertical offsets through a rotated support actor's pitch/yaw to
 * produce world X/Y/Z. */
void f_UpdateTombaOnA00RotatedSupport(u8 *a, u8 *b)
{
    u8 *p = *(u8 **)(a + 0x10);
    s32 t, u, s;
    s16 r;
    s16 x;
    s16 z;

    t = (rcos(H(p, 0xC)) * H(a, 0x156)) >> 12;
    u = rsin(H(p, 0xC)) * H(a, 0x152);
    H(a, 0x32) = t + (H(p, 0x30) + (-u >> 12));
    r = (rcos(H(p, 0xC) + 0x400) * H(a, 0x156)) >> 12;
    s = (rcos(H(p, 0xA)) * r) >> 12;
    u = rsin(H(p, 0xA)) * r;
    x = H(p, 0x2C) - (u >> 12);
    z = H(p, 0x34) + s;
    r = (rcos(H(p, 0xC)) * H(a, 0x152)) >> 12;
    u = rsin(H(b, 0x56)) * r;
    H(a, 0x2E) = x;
    H(a, 0x36) = z + (u >> 12);
    r = (rsin(H(a, 0x58)) * H(a, 0x64)) >> 12;
    z = (rsin(H(a, 0x56)) * r) >> 12;
    u = rcos(H(a, 0x56)) * r;
    H(a, 0x36) += z;
    H(a, 0x2E) -= u >> 12;
    H(a, 0x32) += (rcos(H(a, 0x58)) * H(a, 0x64)) >> 12;
}

/* Area-0 support-attachment dispatcher used by the resident attached-player state. It handles category-4
 * collision subtypes 5 and 8, maintains actor contact flags and transforms, and returns the detach input
 * mask. */
s32 f_UpdateA00TombaSupportAttachment(s32 arg0) {
    u8 temp_v1;
    void *temp_s1;

    temp_s1 = M2C_FIELD(arg0, void **, 0x158);
    if (M2C_FIELD(temp_s1, u8 *, 0xC) == 4) {
        temp_v1 = M2C_FIELD(temp_s1, u8 *, 2);
        if (temp_v1 == 5) {
            return f_UpdateTombaOnA00Type5Support(arg0, (s32) temp_s1);
        }
        if (temp_v1 == 8) {
            M2C_FIELD(temp_s1, s8 *, 0x29) = 1;
            M2C_FIELD(temp_s1, s16 *, 0x60) = (s16) -(s16) M2C_FIELD(arg0, u16 *, 0x152);
            f_UpdateTombaSupportSwingMotion(arg0, 1);
            f_AdvanceActorSkeletalAnimation(arg0);
            if ((M2C_FIELD(arg0, u8 *, 0x169) == 0) && (g_ButtonsHeld & (*(u16 *)0x1F800172 | 0x50))) {
                M2C_FIELD(arg0, s16 *, 0x58) = 0;
                f_UpdateTombaOnA00RotatedSupport(arg0, (s32) temp_s1);
                return (s32) g_ButtonsHeld;
            }
            f_UpdateTombaOnA00RotatedSupport(arg0, (s32) temp_s1);
            if (f_ClassifyActorTerrainAlongFacing(arg0, 0, M2C_FIELD(arg0, s16 *, 0x62)) != 0) {
                M2C_FIELD(arg0, s8 *, 0x29) = 1;
                M2C_FIELD(arg0, u16 *, 0x6A) = (u16) *(u16 *)0x1F8001A6;
                f_ApplyTerrainProfileOrientationToActor(arg0);
                M2C_FIELD(arg0, u16 *, 0x142) = (u16) *(u16 *)0x1F8001A2;
                M2C_FIELD(temp_s1, s8 *, 0x29) = 0;
                M2C_FIELD(arg0, s8 *, 0x164) = 0;
                M2C_FIELD(arg0, void **, 0x158) = NULL;
                f_ResetTombaControlState(arg0);
                M2C_FIELD(arg0, s8 *, 5) = 0;
                M2C_FIELD(arg0, s8 *, 6) = 0;
                M2C_FIELD(arg0, s8 *, 7) = 0;
                f_SetTombaAnimationIfChanged(arg0, 2, 4);
            }
            /* Duplicate return node #10. Try simplifying control flow for better match */
            return 0;
        }
        /* Duplicate return node #10. Try simplifying control flow for better match */
        return 0;
    }
    return 0;
}

extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
extern u8 D_800BF840;
/* Input and idle-transition helper for cling orientation 0. It selects vertical movement, side-release, and
 * turn animations using camera-relative directional masks. */
void f_UpdateA00TombaClingOrientation0Input(u8 *a, u8 *b) {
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
    } else if (H(a, 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

/* State machine for Tomba clinging to orientation-0 area-0 supports. It owns idle variants, vertical
 * movement, camera-relative side release, and actor-relative positioning. */
void f_UpdateA00TombaClingOrientation0(u8 *a, u8 *b, s32 f) {
    u8 *p;
    s16 ang;

    a[0x160] = 0;
    if (f == 0) {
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
            f_UpdateA00TombaClingOrientation0Input(a, b);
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
            f_UpdateA00TombaClingOrientation0Input(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ButtonsHeld & 0x10) {
                if (!(g_FrameCounter_u16 & 3)) {
                    f_PlaySoundEffect(0x27, -5, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x34, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 0);
            } else if (g_ButtonsHeld & 0x40) {
                if (!(g_FrameCounter_u16 & 3)) {
                    f_PlaySoundEffect(0x27, -3, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 1);
            } else {
                a[7] = 3;
                H(a, 0x42) = 8;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                H(a, 0x40) = 0x5A;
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
                }
            } else {
                H(a, 0x40) = 0x5A;
                H(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xA9, 0);
            }
            break;
        }
    }
    p = *(u8 **)(a + 0x10);
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
}

/* Input and idle-transition helper for cling orientation 1. It handles camera-relative side release and turn
 * animation 0xAA. */
void f_UpdateA00TombaClingOrientation1Input(u8 *a, u8 *b) {
    if (++H(a, 0x42) >= 6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            H(a, 0x154) = 0;
            H(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x38, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            H(a, 0x154) = 0;
            H(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x38, 0);
            return;
        }
    }
    if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 1) {
        a[7] = 6;
        f_SetTombaAnimationIfChanged(a, 0xAA, 0);
    } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 0) {
        a[7] = 6;
        f_SetTombaAnimationIfChanged(a, 0xAA, 0);
    } else if (H(a, 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

/* State machine for Tomba clinging to orientation-1 area-0 supports. It owns idle/reaction variants, side
 * release, and actor-relative positioning; support+0x5E can force a reaction. */
void f_UpdateA00TombaClingOrientation1(u8 *a, u8 *b, s32 f) {
    u8 *p;
    s16 ang;

    a[0x160] = 1;
    if (f == 0) {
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
            f_SetTombaAnimationIfChanged(a, 0x31, 4);
            H(a, 0x40) = 0x5A;
            a[7]++;
        case 3:
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 0x5A;
                a[7]++;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x30, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x2E, 0);
                }
            }
            if (b[0x5E] == 1) {
                a[7] = 5;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x32, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x2D, 0);
                }
            } else {
                f_UpdateA00TombaClingOrientation1Input(a, b);
                f_AdvanceActorSkeletalAnimation(a);
            }
            break;
        case 4:
            if (--H(a, 0x40) == 0) {
                a[7]--;
                if (H(a, 0x42) < 8) {
                    H(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                H(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            f_UpdateA00TombaClingOrientation1Input(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                a[7] = 3;
                if (H(a, 0x42) < 8) {
                    H(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                H(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            f_UpdateA00TombaClingOrientation1Input(a, b);
            break;
        case 6:
            if (g_ButtonsHeld & 0xA0) {
                if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                    a[7] = 0;
                    H(a, 0x154) = 0;
                    H(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x38, 0);
                } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                    a[7] = 0;
                    H(a, 0x154) = 0;
                    H(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x38, 0);
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                }
            } else {
                H(a, 0x40) = 0x5A;
                H(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xAB, 0);
            }
            break;
        }
    }
    p = *(u8 **)(a + 0x10);
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
}

/* f_UpdateA00TombaSimpleActorCling, inlined */
static inline void inl_8010C9F8(u8 *a, u8 *b, s32 f) {
    s16 ang;

    a[0x160] = 0;
    if (f == 0) {
        f_SetTombaAnimationIfChanged(a, 0x29, 4);
    }
    a[7] = 0;
    f_AdvanceActorSkeletalAnimation(a);
    ang = M2C_FIELD(a, s16 *, 0x56) + 0x800;
    M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(b, s16 *, 0x2E) + ((rcos(ang) * M2C_FIELD(a, s16 *, 0x152)) >> 12);
    M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(b, s16 *, 0x36) - ((rsin(ang) * M2C_FIELD(a, s16 *, 0x152)) >> 12);
    M2C_FIELD(a, s16 *, 0x32) = M2C_FIELD(b, s16 *, 0x32) + M2C_FIELD(a, s16 *, 0x156);
    if (b[0x5E] == 2) {
        M2C_FIELD(a, s32 *, 0x158) = 0;
        a[0x164] = 0;
        M2C_FIELD(a, s16 *, 0x40) = 8;
        f_DetachTombaFromSupport(a, 0);
    }
}
/* Area-0 cling dispatcher selected by the resident player support-state router. Category-4 collision subtypes
 * 0/1 select the two orientation state machines; category-5 subtype 2 uses the simple actor-relative cling
 * path. */
void f_UpdateA00TombaClingAttachment(u8 *a, s32 f) {
    u8 *b = M2C_FIELD(a, u8 **, 0x158);

    switch (b[0xC]) {
    case 4:
        switch (b[2]) {
        case 0:
            f_UpdateA00TombaClingOrientation1(a, b, f);
            break;
        case 1:
            f_UpdateA00TombaClingOrientation0(a, b, f);
            break;
        }
        break;
    case 5:
        if (b[2] == 2) {
            inl_8010C9F8(a, b, f);
        }
        break;
    }
}

extern u16 g_WaterHeight_u16;
extern s16 g_GroundHeight_s16;
/* Classifies A00 Tomba surface contact from the terrain/material nibble at Tomba+0x6A and emits the
 * corresponding dust, splash, or hard-landing effect at the helper actor position. Returns effect state 0
 * through 4. */
s32 f_ClassifyA00TombaSurfaceContactEffect(u8 *a, u8 *b) {
    s16 v[8];

    switch ((U(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v[1] = U(a, 0x2E);
        v[3] = g_WaterHeight_u16;
        v[5] = U(a, 0x36);
        if (b[0x145] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0x10D, v, -0xA);
            v[3] += 0x50;
            f_SpawnTransientEffectAtFixedPosition(0x107, v, -0xA);
            f_PlaySoundEffect(7, 0, 0);
            return 2;
        }
        f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        return 1;
    case 2:
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) == 0) {
            return 0;
        }
        if (H(b, 0x32) + H(b, 0x84) - g_GroundHeight_s16 < 0x15) {
            return 4;
        }
        v[1] = U(a, 0x2E);
        v[3] = g_GroundHeight_s16;
        v[5] = U(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0x10D, v, -0xA);
        if ((s16)abs(H(b, 0x44)) > 0x1000) {
            v[1] = U(a, 0x2E);
            v[3] = g_GroundHeight_s16;
            v[5] = U(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        return 3;
    }
    return 0;
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_80146ED0[];
/* Area-0 callback for the resident Tomba contact-effect helper. It invokes the A00 material classifier,
 * selects a lifetime from landing velocity, and suppresses duplicate effects until the surface condition
 * changes. */
void f_UpdateA00TombaSurfaceContactEffectActor(u8 *a, u8 *b) {
    u8 k;
    s32 r;
    s32 v;
    s16 w;

    switch (a[5]) {
    case 0:
        k = b[0x181];
        if (k == 0 || a[0x5F] == 0) {
            a[0x5F] = k;
            r = f_ClassifyA00TombaSurfaceContactEffect(a, b);
            if (r != 0) {
                a[5] = r;
                if (r == 2) {
                    H_f12c(a, 0xE) = 10;
                    return;
                }
                w = abs(H_f12c(b, 0x44));
                if (w > 0x3800) {
                    w = 0x3800;
                }
                H_f12c(a, 0xE) = D_80146ED0[w >> 11];
                if (w > 0x800) {
                    a[6] = 0;
                    return;
                }
                a[6] = 1;
                return;
            }
        }
        break;
    case 1:
    case 3:
        if (--H_f12c(a, 0xE) == 0) {
            goto reset;
        }
        if (a[6] != 0) {
            v = H_f12c(b, 0x44);
            if (v < 0) {
                v = -v;
            }
            if (v > 0x800) {
                goto reset;
            }
            if (b[0x145] != 0) {
                a[5] = 0;
            }
        }
        break;
    case 2:
        if (--H_f12c(a, 0xE) == 0) {
    case 4:
        reset:
            a[5] = 0;
        }
        break;
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void func_8010C740(void) {
    f_LoadResourceChunkIntoGroup(M2C_FIELD(*((volatile void **)g_CurrentCooperativeWorker_s8Array), u8 *, 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
void func_8010C780(u8 *a) {
    s32 k;

    if (g_ButtonsHeld & 0x10) {
        k = 0;
        f_SetTombaAnimationIfChanged(a, 0x41, 0);
        f_AdvanceActorSkeletalAnimation(a);
    } else if (g_ButtonsHeld & 0x40) {
        k = 1;
        f_SetTombaAnimationIfChanged(a, 0x43, 0);
        f_AdvanceActorSkeletalAnimation(a);
    } else {
        k = 2;
    }
    if (f_MoveTombaAlongA00RotatingSupport(a, k) != 0 && f_IsJumpButtonPressed() != 0) {
        a[5] = 4;
        a[6] = 2;
        F16(a, 0x44) = 0;
        a[0x164] = 0;
        M2C_FIELD(a, s32 *, 0x158) = 0;
        a[7] = 0;
        F16(a, 0x58) = 0;
        F16(a, 0x40) = 8;
        f_PlaySoundEffect(0x1D, 0, 0);
        f_ReadTombaDirectionalInput(a, 0);
        a[0x149] = (a[0x14A] & 1) + 2;
        f_SetTombaAnimationIfChanged(a, 0x14, 0);
    }
}

/* Resident player-state callback for area 0. It delegates the entire state update to
 * f_UpdateA00TombaSwimming. */
void f_HandleA00TombaSwimmingState(void) {
    ((void (*)())f_UpdateA00TombaSwimming)();
}

/* Area-0 airborne-state helper that performs movement setup, updates water-surface motion, then resolves the
 * common terrain and position bookkeeping. Resident jump/fall handlers call it while crossing the waterline. */
void f_UpdateA00TombaAirborneWaterMotion(void *a, void *b)
{
    f_AdvanceTombaAlongMovementVector(a, 1);
    f_UpdateA00TombaWaterSurfaceMotion(a, b);
    f_UpdateTombaMovementOrientation(a);
}

extern u16 g_JumpButton;
extern u16 g_GroundPitch;
/* Maintains Tomba on a rotated area-0 support, including actor contact ownership, transform update, collision
 * recovery, and detach input reporting. */
s32 f_UpdateA00TombaRotatedSupportAttachment(u8 *a, u8 *b) {
    b[0x29] = 1;
    M2C_FIELD(b, s16 *, 0x60) = -M2C_FIELD(a, s16 *, 0x152);
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        M2C_FIELD(a, s16 *, 0x58) = 0;
        f_UpdateTombaOnA00RotatedSupport(a, b);
        return g_ButtonsHeld;
    }
    f_UpdateTombaOnA00RotatedSupport(a, b);
    if (f_ClassifyActorTerrainAlongFacing(a, 0, M2C_FIELD(a, s16 *, 0x62)) != 0) {
        a[0x29] = 1;
        M2C_FIELD(a, s16 *, 0x6A) = g_GroundFlags;
        f_ApplyTerrainProfileOrientationToActor(a);
        M2C_FIELD(a, s16 *, 0x142) = g_GroundPitch;
        b[0x29] = 0;
        a[0x164] = 0;
        M2C_FIELD(a, s32 *, 0x158) = 0;
        f_ResetTombaControlState(a);
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 4);
    }
    return 0;
}

/* Simple actor-relative cling path for area-0 category-5 subtype 2. It installs idle animation 0x29 on entry,
 * follows the actor, and detaches when support state +0x5E reaches 2. */
void f_UpdateA00TombaSimpleActorCling(u8 *a, u8 *b, s32 f) {
    s16 ang;

    a[0x160] = 0;
    if (f == 0) {
        f_SetTombaAnimationIfChanged(a, 0x29, 4);
    }
    a[7] = 0;
    f_AdvanceActorSkeletalAnimation(a);
    ang = M2C_FIELD(a, s16 *, 0x56) + 0x800;
    M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(b, s16 *, 0x2E) + ((rcos(ang) * M2C_FIELD(a, s16 *, 0x152)) >> 12);
    M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(b, s16 *, 0x36) - ((rsin(ang) * M2C_FIELD(a, s16 *, 0x152)) >> 12);
    M2C_FIELD(a, s16 *, 0x32) = M2C_FIELD(b, s16 *, 0x32) + M2C_FIELD(a, s16 *, 0x156);
    if (b[0x5E] == 2) {
        M2C_FIELD(a, s32 *, 0x158) = 0;
        a[0x164] = 0;
        M2C_FIELD(a, s16 *, 0x40) = 8;
        f_DetachTombaFromSupport(a, 0);
    }
}

extern u16 g_GroundHeight;
/* Spawns the area-0 two-part water-entry effect at Tomba's X/Z and the active water surface, then plays
 * splash sound 7. Resident landing and contact-resolution paths both call it. */
void f_SpawnA00TombaWaterEntryEffects(u8 *a)
{
    s16 v[8];

    v[1] = *(u16 *)(a + 0x2E);
    v[3] = g_GroundHeight;
    v[5] = *(u16 *)(a + 0x36);
    f_SpawnTransientEffectAtFixedPosition(0x10D, v, -0xA);
    v[3] += 0x50;
    f_SpawnTransientEffectAtFixedPosition(0x107, v, -0xA);
    f_PlaySoundEffect(7, 0, 0);
}

typedef struct {
    u8 pad[0x140];
    u16 f140;
} TombaFacing;
extern u8 g_CameraState_u8Array[];
extern u8 g_Tomba[];
extern u8 g_EventWinsWindmill;
extern u16 D_1F800210;
void func_8010DA70(void);
#define F140(p) (((TombaFacing *)(p))->f140)
/* Initializes weaponless-interior state, area/camera values, seesaw axis, player facing and transition
 * direction. Interior 2 uses the Windmill-specific camera/position setup. */
void f_InitializeA00InteriorState(void)
{
    u8 *g = g_SceneState_u8Array;
    u8 *e;
    u8 *t;

    g[0xE] = 1;
    e = g_CameraState_u8Array;
    e[0x64] = 0x80;
    D_1F800184 = 0;
    t = g_Tomba;
    switch (g[0xF]) {
    case 0:
    default:
        t[0x16B] = 8;
        D_1F800210 = F140(t);
        break;
    case 1:
        t[0x16B] = 8;
        D_1F80019C = 3;
        D_1F800210 = F140(t);
        f_StartCooperativeWorker(func_8010DA70, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        H_f12c(e, 6) = 0;
        t[0x2A] = 0x26;
        if (g_EventWinsWindmill != 0xFF) {
            t[0x16B] = 8;
            D_1F800210 = F140(t);
        } else {
            t[0x147] = 0;
            g[0x17] = 0;
            F140(t) = (F140(t) + 0x800) & 0xFFF;
            D_1F800210 = F140(t);
        }
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_8010DA70, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    }
    f_ResetTombaControlState(t);
    t[5] = 0x24;
    t[6] = 0;
    f_PlayAreaBackgroundTrack(g_GameState_u8Array_2[0]);
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosCC90;
typedef struct { s16 x, y, z; } V3CC90;
extern s16 g_Camera_s16Array_8[];
extern u8 g_TombaZone_u8;
extern u8 g_SceneState_u8Array_5[];
extern u8 g_Tomba_x[];
extern V3CC90 D_80146ED8[];
/* Updates the A00 camera while inside weaponless interiors. Interiors 0/1 use table-defined targets; Windmill
 * interior 2 selects progress and approximate-location targets and smoothly adjusts orbit speed. */
void f_UpdateA00InteriorCamera(u8 *a)
{
    u8 *g = g_SceneState_u8Array_5;
    PosCC90 pos;

    switch (g[0xF]) {
    case 0:
    case 1:
        f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x);
        pos.x = D_80146ED8[g[0xF]].x;
        pos.y = D_80146ED8[g[0xF]].y;
        pos.z = D_80146ED8[g[0xF]].z;
        f_ApproachFixedPosition3D(g_Camera_s16Array_8, &pos, 0);
        a[0x66] = 3;
        break;
    case 2:
        if (g_EventWinsWindmill == 0xFF) {
            u8 *p = g_Tomba_x;
            s32 t;
            u8 k;

            f_SnapCameraPositionAndRebuildView(a, p);
            k = g_TombaZone_u8;
            if (k < 0x28) {
                t = 0x190;
                pos.x = 0x4D90;
                pos.y = U(p, 6) - 0x64;
                pos.z = 0x1800;
            } else if (k >= 0x31) {
                t = 0x190;
                pos.x = 0x4B70;
                pos.y = U(p, 6) - 0x64;
                pos.z = 0x1770;
            } else {
                t = 0x2F8;
                pos.x = 0x4F00;
                pos.y = U(p, 6) - 0x12C;
                pos.z = 0x1800;
            }
            f_ApproachFixedPosition3D(g_Camera_s16Array_8, &pos, 0);
            if (H_f12c(a, 6) != t) {
                if (H_f12c(a, 6) < t) {
                    H_f12c(a, 6) += 0x14;
                } else {
                    H_f12c(a, 6) -= 0x14;
                }
            }
            {
                s16 *c = g_Camera_s16Array_8;

                *(s32 *)(c + 0x22) += H_f12c(a, 6);
            }
            a[0x66] = 3;
        } else {
            f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x);
            pos.x = D_80146ED8[2].x;
            pos.y = D_80146ED8[2].y;
            pos.z = D_80146ED8[2].z;
            f_ApproachFixedPosition3D(g_Camera_s16Array_8, &pos, 0);
            a[0x66] = 3;
        }
        break;
    }
}

/* Maps Tomba's X coordinate through piecewise Fishermen's Town ranges to camera pitch field +0x26, including
 * two short linear transition bands. */
void f_UpdateA00CameraPitchByTombaX(u8 *a) {
    s16 x = g_TombaX;
    s32 d;

    if (x < 0x1451) {
        M2C_FIELD(a, s32 *, 0x28) = 0;
        M2C_FIELD(a, s16 *, 0x26) = 0;
    } else if (x < 0x1E79) {
        M2C_FIELD(a, s32 *, 0x28) = 0;
        M2C_FIELD(a, s16 *, 0x26) = -800;
    } else if (x < 0x20D1) {
        d = x - 0x1E78;
        M2C_FIELD(a, s16 *, 0x26) = ((d * 0x32000) / 600 >> 8) - 800;
    } else if (x < 0x2969) {
        M2C_FIELD(a, s16 *, 0x26) = 0;
    } else if (x < 0x2AF9) {
        d = x - 0x2968;
        M2C_FIELD(a, s16 *, 0x26) = (d * 3) >> 2;
    } else {
        M2C_FIELD(a, s16 *, 0x26) = 300;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosCFA0;
#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s16 g_Camera[];
extern s16 g_CameraDistance_s16;
extern s16 g_Tomba_appearanceFlags;
extern u8 g_InsideWeaponlessInterior;
extern u8 g_CameraUp;
extern u8 D_800BF9DF;
#define COPYCFA0() \
    a[0x64] |= 0x80; \
    H_f12c(a, 0xA) = U(b, 0x2E); \
    H_f12c(a, 0xE) = U(b, 0x32); \
    H_f12c(a, 0x12) = U(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
/* func_8010DBE4, inlined */
static inline void inl_8010DBE4(u8 *a)
{
    s32 d;

    if (g_Tomba_appearanceFlags & 0x8000) {
        H_f12c(a, 0x26) = 0;
        return;
    }
    if (g_CameraUp != 0) {
        H_f12c(a, 0x26) = -600;
        return;
    }
    if (g_TombaX < 0x364D) {
        d = g_TombaX - 0x2D50;
        H_f12c(a, 0x26) = 0;
        if (d > 0) {
            H_f12c(a, 0x26) = ((d * 0x7800) / 2300) >> 8;
        }
    }
}
/* func_8010DC74, inlined */
static inline void inl_8010DC74(u8 *a, s32 target, s32 step)
{
    s32 v = W_d1fb(a, 0x28);

    if (v == target) {
        return;
    }
    if (v < target) {
        W_d1fb(a, 0x28) = v + step;
        if (target < v + step) {
            W_d1fb(a, 0x28) = target;
        }
    } else {
        W_d1fb(a, 0x28) = v - step;
        if (v - step < target) {
            W_d1fb(a, 0x28) = target;
        }
    }
}
/* Main Fishermen's Town camera state machine. It switches among area-specific tracking, fixed targets,
 * pitch/yaw limits and cutscene modes for areas 1 through 0x26, delegating to the interior camera while
 * weaponless interiors are active. */
void f_UpdateFishermensTownCamera(u8 *a)
{
    u8 *b = g_Tomba;
    PosCFA0 pos;
    u8 k;

    if (g_InsideWeaponlessInterior != 0) {
        f_UpdateA00InteriorCamera(a);
        return;
    }
    switch (a[3]) {
    case 0:
        H_f12c(a, 0x52) = 0x400;
        a[0x72] = 0;
        inl_8010DC74(a, 0, 4);
        if (b[0x16B] != 0) {
            H_f12c(a, 0x26) = 0;
            a[3]++;
            break;
        }
        k = b[0x2A];
        if (k == 1) {
            {
                s16 *c = g_Camera;

                if (c[1] < 0xBB8) {
                    a[0x66] |= 1;
                    c[1] = 0xBB8;
                } else if (c[1] >= 0x32C9) {
                    a[0x72] = 0x40;
                    a[0x66] |= 1;
                    c[1] = 0x32C8;
                }
            }
            inl_8010DBE4(a);
            if (g_Camera[1] >= 0x2EE1) {
                inl_8010DC74(a, -0x80, 8);
            }
        } else if (k == 2) {
            H_f12c(a, 0x52) = 0;
            a[0x72] = 0x82;
        } else if (k == 4) {
            f_ResetFishermensTownCameraOrbit(a);
            a[3] = 3;
        } else if (k == 0x1F) {
            a[3] = 0xE;
        } else if (k >= 0xC) {
            a[3] = 2;
            W_d1fb(a, 0x28) = 0;
        }
        break;
    case 1:
        g_CameraDistance_s16 = -0x514;
        H_f12c(a, 0x26) = -0x258;
        H_f12c(a, 0x56) = 0;
        k = b[0x2A];
        if (k == 1) {
            f_ResetFishermensTownCameraOrbit(a);
            a[3]--;
        } else if (k == 10) {
            f_ResetFishermensTownCameraOrbit(a);
            a[3] = 3;
        }
        break;
    case 2:
        W_d1fb(a, 0x28) = 0;
        H_f12c(a, 0x26) = 0;
        k = b[0x2A];
        if (k == 0x25) {
            a[3] = 9;
        } else if (k == 1) {
            a[3] = 0;
        } else if (k == 0x14) {
            a[3] = 10;
        }
        break;
    case 3:
        f_UpdateA00CameraPitchByTombaX(a);
        k = b[0x2A];
        if (k == 0xB) {
            a[3] = 6;
        } else if (k == 1 || b[0x16B] != 0) {
            a[3] = 1;
        } else if (H_f12c(b, 0x2E) < 0x1518) {
            a[0x64] |= 0x80;
            a[3]++;
        }
        break;
    case 4:
        if (H_f12c(b, 0x2E) >= 0x1518) {
            a[3]--;
            a[0x64] &= 0x3F;
            break;
        }
        if (b[0x2A] == 3) {
            a[3]++;
            break;
        }
        COPYCFA0();
        pos.x = 0x189C;
        pos.y = -0xA19;
        pos.z = 0x1054;
        f_ApproachFixedPosition3D(g_Camera, &pos, 0xE0);
        break;
    case 5:
        if (b[0x2A] == 10) {
            a[3]--;
            break;
        }
        COPYCFA0();
        pos.x = 0x1768;
        pos.z = 0x15C6;
        if (H_f12c(b, 0x32) < -0x8FC) {
            pos.y = -0xE74;
        } else if (H_f12c(b, 0x32) < -0x76C) {
            pos.y = -0xA46;
        } else {
            pos.y = -0x691;
        }
        f_ApproachFixedPosition3D(g_Camera, &pos, 0xE0);
        break;
    case 6:
        g_CameraDistance_s16 = -0x3E8;
        H_f12c(a, 0x26) = -0x44C;
        if (b[0x2A] == 10) {
            a[3] = 3;
            f_ResetFishermensTownCameraOrbit(a);
        }
        break;
    case 9:
        a[0x64] &= 0x3F;
        if (b[0x2A] != 0x25) {
            a[3] = 2;
            break;
        }
        COPYCFA0();
        pos.x = 0x354F;
        pos.y = -0xF8D;
        pos.z = 0x1BFD;
        f_ApproachFixedPosition3D(g_Camera, &pos, 0xE0);
        break;
    case 10:
        a[0x77] = 0;
        g_CameraDistance_s16 = -0x7CE;
        H_f12c(a, 0x26) = -0x3E0;
        H_f12c(a, 0x56) = 0;
        k = b[0x2A];
        if (k < 0x14) {
            a[3] = 2;
            f_ResetFishermensTownCameraOrbit(a);
        } else if (k >= 0x17) {
            a[3]++;
        }
        break;
    case 11:
        k = b[0x2A];
        if (k < 0x17) {
            a[3]--;
        } else if (k >= 0x1C) {
            a[0x74] = 2;
            H_f12c(a, 0x4A) = -0xBB8;
            a[3]++;
        } else {
            a[0x77] = 1;
            a[0x74] = 0;
            H_f12c(a, 0x26) = 0;
            g_CameraDistance_s16 = -0x6D6;
        }
        break;
    case 12:
        k = b[0x2A];
        if (k < 0x1C) {
            a[0x74] = 0;
            a[3]--;
        } else if (k >= 0x20) {
            a[0x74] = 0;
            a[3] = 0xF;
        } else if (k >= 0x1E) {
            a[3]++;
        } else {
            a[0x74] = 2;
            H_f12c(a, 0x4A) = -0xBB8;
            H_f12c(a, 0x56) = 0x80;
            if (b[0x145] == 0) {
                if (D_800BF9DF != 0 && b[0x2A] == 0x1D && H_f12c(b, 0x32) >= -0x8FB) {
                    H_f12c(a, 0x26) = -0x578;
                    g_CameraDistance_s16 = -0x258;
                } else {
                    g_CameraDistance_s16 = -0x6D6;
                    H_f12c(a, 0x26) = 0;
                }
            }
        }
        break;
    case 13:
        k = b[0x2A];
        if (k < 0x1E) {
            a[3]--;
        } else if (k >= 0x1F) {
            a[3]++;
        } else {
            H_f12c(a, 0x26) = -0xE0;
            g_CameraDistance_s16 = -0x816;
            H_f12c(a, 0x56) = -0x100;
        }
        break;
    case 14:
        a[0x72] = 0;
        k = b[0x2A];
        if (k == 0x26) {
            a[3] = 0x10;
        } else if (k == 0x22) {
            a[3]++;
        } else if (k < 0x1F) {
            a[3]--;
        } else {
            s16 *c = g_Camera;

            if (c[5] < 0x1C35) {
                a[0x72] = 3;
            }
            H_f12c(a, 0x56) = 0;
            if (b[0x145] == 0) {
                if (D_800BF9DF != 0 && H_f12c(b, 0x32) >= -0x8FB) {
                    H_f12c(a, 0x26) = -0x578;
                    c[0xF] = -0x258;
                } else {
                    H_f12c(a, 0x26) = -0xE0;
                    g_CameraDistance_s16 = -0x816;
                }
            }
        }
        break;
    case 15:
        k = b[0x2A];
        if (k < 0x20) {
            a[3] = 0xC;
            break;
        }
        if (k == 0x23) {
            a[3]--;
            break;
        }
        {
            s16 *c = g_Camera;
            s16 d;

            c[0xF] = -0x708;
            d = c[9] + 0x532;
            if (d > 0) {
                d *= 2;
            } else {
                d = 0;
            }
            {
                s16 *c = g_Camera;

                c[0xF] += d;
                if (c[0xF] > -0x320) {
                    c[0xF] = -0x320;
                }
                H_f12c(a, 0x26) = -0x320;
            }
        }
        H_f12c(a, 0x56) = 0x100;
        break;
    case 16:
        g_CameraDistance_s16 = -0x6A4;
        H_f12c(a, 0x56) = -0x100;
        if (b[0x2A] < 0x26) {
            a[3] = 0xE;
        }
        break;
    }
}

extern u8 D_800BF9DD;
/* Four-stage camera path used while the Net Bridge cutscene advances to stage 0x0F. It installs successive
 * fixed targets, tracks interpolation, then releases the camera controller. */
void f_UpdateNetBridgeCutsceneCamera(u8 *a) {

    switch (a[4]) {
    case 0:
        H_f12c(a, 0x68) = 0x28;
        a[4]++;

        g_Camera[7] = 0x34FD;
        g_Camera[9] = -0xD52;
        g_Camera[11] = 0x1332;
        g_Camera[1] = 0x3207;
        g_Camera[3] = -0x12F3;
        g_Camera[5] = 0x1290;
        f_RebuildCameraViewTransform(a);
        break;
    case 1:
        if (--H_f12c(a, 0x68) == 0) {
            a[4]++;
            g_Camera[1] = 0x3BDC;
            g_Camera[3] = -0x6F7;
            g_Camera[5] = 0x1283;
        }
        break;
    case 2:
        f_SnapCameraPositionAndRebuildView(a, a + 0x38);

        if (g_Camera[9] < -0x334) {
            a[4]++;
            g_Camera[1] = 0x34FB;
            g_Camera[5] = 0x1608;
            g_Camera[3] = -0x4B0;
        }
        break;
    case 3:
        if (D_800BF9DD == 0xF) {
            a[4]++;
        }

        if (g_Camera[9] < -0x37A) {
            if ((g_Camera[3] += 0x10) >= -0xC7) {
                g_Camera[3] = -0xC8;
            }
        }
        f_SnapCameraPositionAndRebuildView(a, a + 0x38);
        break;
    case 4:
        *(s32 *)(a + 0x58) = 0;
        a[0x67] = 0;
        a[0x64] = 6;
        break;
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void func_8010DA70(void) {
    f_LoadResourceChunkIntoGroup(M2C_FIELD(*((volatile void **)g_CurrentCooperativeWorker_s8Array), u8 *, 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

/* Clears weaponless-interior and seesaw state on exit, restores the outside camera/player configuration, and
 * applies the Windmill-specific return position for interior 2. */
void f_ClearA00InteriorState(void) {
    u8 *t = g_Tomba;
    u8 *g = g_SceneState_u8Array;
    u8 *e = g_CameraState_u8Array;
    s16 *v;

    t[0x16B] = 0;
    g[0xE] = 0;
    e[0x64] = 0;
    D_1F800184 = 0;
    if (g[0xF] == 2) {
        t[0x2A] = 0x1F;
        v = g_Camera;
        M2C_FIELD(e, s16 *, 0xA) = 0x4F00;
        M2C_FIELD(e, s16 *, 0x12) = 0x1AEE;
        v[0xB] = 0x1AEE;
        v[1] = 0x5716;
        v[7] = 0x4F00;
        v[5] = 0x1BE1;
        t[0x147] = 0;
        g[0x17] = 0;
    }
    f_ResetTombaControlState(t);
    t[5] = 0x24;
    t[6] = 0;
}

extern u8 D_80146EEC[];
extern u8 g_AreaSection;
/* Initializes the camera controller's area-group mode from a table, installs the special fixed camera for
 * group 9, and delegates each active update to f_UpdateFishermensTownCamera. */
void f_HandleA00CameraController(u8 *a) {
    s16 *v;

    switch (a[2]) {
    case 0:
        a[2]++;
        if ((a[3] = D_80146EEC[g_AreaSection]) == 9) {
            v = g_Camera;
            v[1] = 0x354F;
            v[3] = -0xF8D;
            v[5] = 0x1BFD;
        }
    case 1:
        ((void (*)())f_UpdateFishermensTownCamera)();
        break;
    }
}

void func_8010DBE4(u8 *a) {
    s32 d;

    if (g_Tomba_appearanceFlags & 0x8000) {
        M2C_FIELD(a, s16 *, 0x26) = 0;
        return;
    }
    if (g_CameraUp != 0) {
        M2C_FIELD(a, s16 *, 0x26) = -600;
        return;
    }
    if (g_TombaX < 0x364D) {
        d = g_TombaX - 0x2D50;
        M2C_FIELD(a, s16 *, 0x26) = 0;
        if (d > 0) {
            M2C_FIELD(a, s16 *, 0x26) = ((d * 0x7800) / 2300) >> 8;
        }
    }
}

void func_8010DC74(u8 *a, s32 target, s32 step) {
    s32 v = M2C_FIELD(a, s32 *, 0x28);

    if (v == target) {
        return;
    }
    if (v < target) {
        M2C_FIELD(a, s32 *, 0x28) = v + step;
        if (target < v + step) {
            M2C_FIELD(a, s32 *, 0x28) = target;
        }
    } else {
        M2C_FIELD(a, s32 *, 0x28) = v - step;
        if (v - step < target) {
            M2C_FIELD(a, s32 *, 0x28) = target;
        }
    }
}

extern s8 g_SceneState[];
extern u8 g_ScriptedInteractionMode;
extern s32 g_ContactAngle;
/* Handles Tomba contact with A00 actor type 0x65. Normal contact sets the actor hit flag and global
 * interaction state; alternate Tomba state repositions against the actor and records a facing contact class. */
void f_ResolveTombaType65ActorContact(u8 *a, u8 *b) {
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
extern u8 g_ActorLoopCount;
/* Handles an active collider against actor type 0x65. It tests the expanded contact volume, optionally snaps
 * the collider to the actor according to collider orientation, applies impact, and stops the candidate scan. */
void f_ResolveActiveColliderType65Contact(u8 *a, u8 *b) {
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

extern s32 D_1F800098;
extern u8 D_1F800253;
extern s32 rsin();
extern s32 rcos();
extern s32 SquareRoot0();
extern s32 ratan2();
/* Classifies overlap between two vertical cylinders, accounting for the target's rotated center offset. It
 * stores contact angle and may snap the moving actor to the top surface. Returns -1 for no contact and
 * contact classes 0..3 otherwise. */
s32 func_8010DFD8(u8 *a, u8 *b, s32 mode)
{
    s32 ox = (rcos(H_f12c(b, 0x56)) * H_f12c(b, 0x7C)) >> 12;
    s32 oz = (rsin(H_f12c(b, 0x56)) * H_f12c(b, 0x7C)) >> 12;
    s16 dx = U(a, 0x2E) - (ox += U(b, 0x2E));
    s16 dz = U(a, 0x36) - (U(b, 0x36) - oz);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 k;
    s16 y0;
    s16 t;
    s32 ang;
    s32 bt;

    if ((u16)d > H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
        return -1;
    }
    dy = U(a, 0x32) - (U(b, 0x32) + U(b, 0x7E));
    h = U(b, 0x84) + U(a, 0x84);
    if ((u16)(dy + h) > H_f12c(a, 0x86) + H_f12c(b, 0x86)) {
        return -1;
    }
    ang = ratan2(-dz, dx);
    e = U(a, 0x80) + U(b, 0x80) - d;
    y0 = dy;
    g_ContactAngle = ang;
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (U(b, 0x86) - U(b, 0x84)) + (U(a, 0x86) - U(a, 0x84));
    }
    t = h - dy;
    if (y0 < -((k = U(a, 0x84)) / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    if (U(a, 0x17E) & 0x200) {
        return 3;
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    if (mode != 0) {
        return 3;
    }
    bt = U(b, 0x86) - U(b, 0x84);
    D_1F800253 = 4;
    U(a, 0x32) = U(b, 0x32) + bt + (U(a, 0x86) - k);
    if (a[0x145] == 1 && H_f12c(a, 0x4A) < 0) {
        H_f12c(a, 0x4A) = 0;
    }
    return 3;
}

static inline s32 TestSpecialCylinderPart(u8 *a, u8 *c)
{
    s16 dx, dz;
    u16 d;
    s16 dy, hh;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (H_f12c(a, 0x80) + 0x64 < d) {
        return 0;
    }
    dy = U(a, 0x32) - U(c, 0x30);
    hh = U(a, 0x84) + 0x32;
    if ((u16)(dy + hh) > H_f12c(a, 0x86) + 0x64) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
/* Uses the shared cylinder classifier for a special actor contact, routes accepted classes through the engine
 * resolver, and falls back to an optional attached-part volume when the main cylinder does not overlap. */
void f_ResolveTombaSpecialCylinderContact(u8 *a, u8 *b)
{
    s32 r;

    r = func_8010DFD8(a, b, 1);
    if (r < 0) {
        if (U(a, 0x17E) & 0x200) {
            return;
        }
        if (!(U(b, 0x62) & 8)) {
            return;
        }
        if (TestSpecialCylinderPart(a, *(u8 **)(b + 0xFC))) {
            a[0x2B] = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 0);
        }
    } else {
        f_ResolveTombaActorImpactResponse(a, b, r, 1);
        if (b[4] == 1 && b[3] == 0x81) {
            s32 t;

            b[0] = 3;
            t = g_ContactAngle;
            b[4] = 2;
            b[5] = 0;
            b[6] = 0;
            b[0x2B] = (t + 0x800) >> 4;
        }
    }
}

extern u16 D_80146EF8[];
extern u8 g_StartingBeachWarpCoordinates[];
extern u8 g_TombaSupportTransitionClass;
extern s32 D_1F800080_s32;
/* Handles Fishermen's Town terrain hazards and area-specific world bounds. It interprets collision material
 * bits, redirects Tomba into damage/fall states, clamps the Fishhook-side water bounds, performs special
 * contact near actor type 0x1C, and spawns waterline effects. */
void f_HandleFishermensTownTombaHazardsAndBounds(u8 *a)
{
    s16 v[8];
    s8 *g = (s8 *)g_SceneState_u8Array;
    s32 hi;
    s32 kind;
    s16 dx, dz;
    s32 k;
    u8 *p;
    s32 t;
    s16 y;
    s16 k2;

    if (g[5] != 0) {
        return;
    }
    hi = U(a, 0x6A) & 0xF00;
    kind = (H_f12c(a, 0x6A) >> 12) & 7;
    if (H_f12c(a, 0x6A) & 0x8000) {
        s16 h2 = hi;
        g[0x16] = 0;
        if (h2 != 0x100 && h2 != 0x200) {
            return;
        }
        if (a[4] >= 2) {
            return;
        }
        if (U(a, 0x17E) & 0x100) {
            if (a[0x181] != 0) {
                return;
            }
            if (a[0x146] == 4 && g_TombaSupportTransitionClass != 0) {
                return;
            }
            H_f12c(a, 0x6A) = 0;
            if (a[5] == 6) {
                a[5] = 0x32;
                a[0x149] = (a[0x149] & 1) | 2;
            } else {
                a[5] = 0x1D;
                a[6] = 0;
            }
            a[4] = 1;
            a[7] = 0;
            if (a[0x144] == 1) {
                a[0x144] = 0;
            }
            return;
        }
        k2 = kind;
        a[4] = 2;
        H_f12c(a, 0x6A) = 0;
        a[6] = 0;
        a[7] = 0;
        switch (k2) {
        case 2:
        case 3:
            a[0] = 5;
            a[0x147] = 0;
            a[5] = 3;
            if (a[0x2A] == 0x1D || a[0x2A] == 0x1F) {
                k = 3;
                if (a[0x2A] == 0x1D) {
                    k = 0;
                }
                H_f12c(a, 0x7A) = D_80146EF8[k];
                H_f12c(a, 0x7C) = D_80146EF8[k + 1];
                H_f12c(a, 0x7E) = D_80146EF8[k + 2];
            } else {
                p = g_StartingBeachWarpCoordinates;
                H_f12c(a, 0x7A) = U(p, 0x10);
                H_f12c(a, 0x7C) = U(p, 0x12);
                H_f12c(a, 0x7E) = U(p, 0x14);
                a[0x2A] = p[0x16];
            }
            break;
        case 4:
        case 5:
            a[0] = 3;
            a[5] = 4;
            break;
        }
        return;
    }
    if (a[0x2A] == 0x1C) {
        dx = U(a, 0x2E) - 0x3CC0;
        dz = U(a, 0x36) - 0x2CB2;
        if ((u16)SquareRoot0(dx * dx + dz * dz) > H_f12c(a, 0x80) + 0x28) {
            return;
        }
        y = U(a, 0x32) + 0xBE6;
        if ((u16)(U(a, 0x84) + y) > H_f12c(a, 0x86) + 0xA0) {
            return;
        }
        if (H_f12c(a, 0x4A) >= 0) {
            return;
        }
        t = ratan2(-dz, dx);
        D_1F800080_s32 = t;
        a[0x2B] = t >> 4;
        if (f_CanTombaTakeDamage(a) != 0) {
            f_ApplyTombaEnvironmentalDamage(a, 1);
        }
        return;
    }
    if (D_800BF9DF != 0) {
        return;
    }
    if (a[4] >= 2) {
        return;
    }
    if (a[0x181] != 0) {
        return;
    }
    if (a[0x145] & 1) {
        return;
    }
    if (a[0x2A] == 0x1D) {
        if (H_f12c(a, 0x32) < -0x7E3) {
            return;
        }
        H_f12c(a, 0x32) = -0x7E4;
        if (H_f12c(a, 0x2E) < 0x413C) {
            H_f12c(a, 0x2E) = 0x41A0;
        }
        g[0x16] = 0;
        if (U(a, 0x17E) & 0x100) {
            H_f12c(a, 0x6A) = 0;
            if (a[5] == 6) {
                a[5] = 0x32;
                a[7] = 0;
                a[0x149] = (a[0x149] & 1) | 2;
            } else {
                a[5] = 0x1D;
                a[6] = 0;
                a[7] = 0;
            }
            g_WaterHeight_u16 = U(a, 0x32);
        } else {
            a[0] = 7;
            a[4] = 2;
            a[5] = 3;
            H_f12c(a, 0x7A) = 0x4097;
            H_f12c(a, 0x7C) = -0xA42;
            a[0x147] = 0;
            H_f12c(a, 0x7E) = 0x2BC0;
            a[6] = 0;
            a[7] = 0;
        }
    } else if (a[0x2A] == 0x1F) {
        if (H_f12c(a, 0x32) < -0x7E3) {
            return;
        }
        H_f12c(a, 0x32) = -0x7E4;
        if (H_f12c(a, 0x36) >= 0x2803) {
            H_f12c(a, 0x36) = 0x2802;
        }
        g[0x16] = 0;
        if (U(a, 0x17E) & 0x100) {
            H_f12c(a, 0x6A) = 0;
            if (a[5] == 6) {
                a[5] = 0x32;
                a[7] = 0;
                a[0x149] = (a[0x149] & 1) | 2;
            } else {
                a[5] = 0x1D;
                a[6] = 0;
                a[7] = 0;
            }
            g_WaterHeight_u16 = U(a, 0x32);
        } else {
            a[0] = 7;
            a[4] = 2;
            a[5] = 3;
            H_f12c(a, 0x7A) = 0x4F00;
            H_f12c(a, 0x7C) = -0xA42;
            a[0x147] = 0;
            H_f12c(a, 0x7E) = 0x2923;
            a[6] = 0;
            a[7] = 0;
        }
    } else {
        return;
    }
    v[1] = U(a, 0x2E);
    v[3] = U(a, 0x32) + 0x82;
    v[5] = U(a, 0x36);
    f_SpawnTransientEffectAtFixedPosition(0x107, v, -0xA);
    f_PlaySoundEffect(7, 0, 0);
}

typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[6]; u8 unkE; u8 unkF; u8 pad10[0x21]; u8 unk31; s16 unk32; } AreaState808_E;
extern AreaState808_E g_SceneState_AreaState808_E;
extern u8 g_GameplayPhase;
extern u8 g_SeesawMovementAxis;
/* func_80114CD0, inlined */
static inline void inl_80114CD0(u8 *a) {
    AreaState808_E *g = &g_SceneState_AreaState808_E;

    if (g->unkE != 0 && g->unkF == 2 && M2C_FIELD(a, s16 *, 0x32) < -0xE74 && M2C_FIELD(a, s16 *, 0x36) < 0x1451) {
        g_ScriptedInteractionMode = 2;
        g->unk7 = 2;
        g->unk31 = 1;
        g->unk32 = 0x100;
        g_GameplayPhase = 1;
    }
}
/* f_ClampA00TombaToInteriorFloor, inlined */
static inline void inl_80114D48(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u16 lim = M2C_FIELD(g, u16 *, 0xA);

    switch (g[0xF]) {
    case 2:
        if (g_SeesawMovementAxis != 8) {
            break;
        }
        if (M2C_FIELD(a, s16 *, 0x36) < 0x1A05) {
            M2C_FIELD(a, s16 *, 0x36) = 0x1A04;
        }
    case 0:
    case 1:
        if (!(a[0x145] & 1) && M2C_FIELD(a, s16 *, 0x32) >= (s16)lim - M2C_FIELD(a, s16 *, 0x62)) {
            M2C_FIELD(a, s16 *, 0x32) = lim - M2C_FIELD(a, u16 *, 0x62);
            f_ApplyTombaSupportedContactState(a);
        }
        break;
    }
}
/* Top-level area-0 Tomba boundary handler. Outside interiors it delegates to Fishermen's Town hazards; inside
 * it enforces the interior floor and Windmill movement bound, and it starts the Windmill interior exit warp
 * when Tomba crosses the exit region. */
void f_EnforceA00TombaBoundsAndInteriorExit(u8 *a) {
    if (g_SceneState_u8Array[0xE] != 0) {
        inl_80114D48(a);
    } else if (g_ScriptedInteractionMode == 0) {
        f_HandleFishermensTownTombaHazardsAndBounds(a);
    }
    if (a[0x17B] == 0) {
        AreaState808_E *g = &g_SceneState_AreaState808_E;
        if ((s8)g->pad0[5] == 0 && g->unk31 == 0) {
            inl_80114CD0(a);
        }
    }
}

extern u8 D_800BF841;
/* Handles Tomba contact with actor type 0x13. Depending on actor state it pushes Tomba out, applies the
 * type-specific impact response, or starts Tomba's hit sequence facing the contact. */
void f_ResolveTombaType13ActorContact(u8 *a, u8 *b)
{
    s32 r;
    s32 t, u;

    if (U(a, 0x17E) & 0x200) {
        return;
    }
    if (D_800BF841 != 0) {
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r < 0) {
        return;
    }
    g_ActorLoopCount = 0;
    if (b[0] == 1) {
        if (a[0x144] == 1 && r < 2) {
            if (H_f12c(a, 0x17E) & 0x8000) {
                f_ResolveTombaRadialContactAndSide(a, b);
            } else {
                f_StartActorImpactOrTombaRebound(b, -0x7FFE, 3, 0x20);
            }
        } else {
            t = (rcos(g_ContactAngle) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            u = rsin(g_ContactAngle) * (H_f12c(a, 0x80) + H_f12c(b, 0x80));
            U(a, 0x2E) = U(b, 0x2E) + t;
            U(a, 0x36) = U(b, 0x36) - (u >> 12);
        }
    } else {
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        if (a[0] & 6) {
            return;
        }
        if (a[0x144] >= 2) {
            return;
        }
        if (f_TestWrappedAngleSide(H_f12c(a, 0x56), (s16)g_ContactAngle, 0) != 0) {
            a[0x2B] = g_ContactAngle >> 4;
        } else {
            a[0x2B] = (g_ContactAngle + 0x800) >> 4;
        }
        a[4] = 2;
        a[5] = 2;
        a[0] = 3;
        a[6] = 0;
        H_f12c(a, 0x172) = 0x78;
    }
}

/* Resolves Tomba against a cylinder centered on a rotated part offset. It separates side, underside, and top
 * contacts, pushes Tomba to the accepted boundary, and returns contact class 1, 2, or 3; 0 means no contact. */
s32 f_ResolveTombaRotatedPartContact(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;
    s16 rad;
    s16 cx, cz, cy;
    s32 sx, sz;

    rad = (rsin(H_f12c(c, 0xC)) * 110) >> 12;
    sx = (rcos(H_f12c(b, 0x56)) * rad) >> 12;
    sz = (rsin(H_f12c(b, 0x56)) * rad) >> 12;
    cx = U(c, 0x2C) - sx;
    dx = U(a, 0x2E) - cx;
    cz = U(c, 0x34) + sz;
    dz = U(a, 0x36) - cz;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
        return 0;
    }
    k = 0;
    if (a[5] != 0xF) {
        k = 0x24;
        if (H_f12c(a, 0x17E) >= 0) {
            k = 0x48;
        }
    }
    {
    s32 t = U(c, 0x30) + ((rcos(H_f12c(c, 0xC)) * 110) >> 12);
    dy = U(a, 0x32) - t;
    {
    u16 ah = U(a, 0x84);
    u16 bh = U(b, 0x84);
    hh = bh + (ah - k);
    {
    u16 q = dy + hh;
    cy = t;
    if (q > H_f12c(a, 0x86) - k * 2 + H_f12c(b, 0x86)) {
        return 0;
    }
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (U(b, 0x86) - bh) + (U(a, 0x86) - ah) - k;
    }
    }
    }
    dz = ratan2(-dz, dx);
    if ((s16)r > H_f12c(b, 0x80) + H_f12c(a, 0x80) - 0x14) {
        if (f_TestWrappedAngleSide(dz, H_f12c(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = cx + dx;
        U(a, 0x36) = cz - dz;
        H_f12c(a, 0x44) = 0;
        return 1;
    }
    if (oy <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide(dz, H_f12c(b, 0x56), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
            if (b[2] == 4) {
                b[0x46] = 0x1E;
            }
            if (a[5] != 0xF) {
                k = 0x37;
                if (H_f12c(a, 0x17E) >= 0) {
                    k = 0x6E;
                }
                U(a, 0x32) = cy - (k + U(b, 0x84));
            } else {
                U(a, 0x32) = cy + oy;
            }
        } else {
            U(a, 0x32) = cy + oy - k;
        }
        return 2;
    }
    U(a, 0x32) = cy + oy;
    D_1F800253 = 4;
    if (a[0x145] == 1 && H_f12c(a, 0x4A) < 0) {
        H_f12c(a, 0x4A) = 0;
    }
    return 3;
}

/* Centered-part counterpart to the rotated contact solver. It resolves radial, underside, and top overlap and
 * returns contact class 1, 2, or 3; 0 means no contact. */
s32 f_ResolveTombaCircularPartContact(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
        return 0;
    }
    k = 0;
    if (a[5] != 0xF) {
        k = 0x24;
        if (H_f12c(a, 0x17E) >= 0) {
            k = 0x48;
        }
    }
    dy = U(a, 0x32) - U(c, 0x30);
    {
    u16 ah = U(a, 0x84);
    u16 bh = U(b, 0x84);
    hh = bh + (ah - k);
    if ((u16)(dy + hh) > H_f12c(a, 0x86) - k * 2 + H_f12c(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (U(b, 0x86) - bh) + (U(a, 0x86) - ah) - k;
    }
    }
    dz = ratan2(-dz, dx);
    if ((s16)r > H_f12c(b, 0x80) + H_f12c(a, 0x80) - 0x14) {
        if (f_TestWrappedAngleSide(dz, H_f12c(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = U(c, 0x2C) + dx;
        U(a, 0x36) = U(c, 0x34) - dz;
        H_f12c(a, 0x44) = 0;
        return 1;
    }
    if (oy <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide(dz, H_f12c(b, 0x56), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
            if (a[5] != 0xF) {
                k = 0x37;
                if (H_f12c(a, 0x17E) >= 0) {
                    k = 0x6E;
                }
                U(a, 0x32) = U(c, 0x30) - (k + U(b, 0x84));
            } else {
                U(a, 0x32) = U(c, 0x30) + oy;
            }
        } else {
            U(a, 0x32) = U(c, 0x30) + oy - k;
        }
        return 2;
    }
    {
        u16 y = U(c, 0x30);
        D_1F800253 = 4;
        U(a, 0x32) = y + oy;
    }
    if (a[0x145] == 1 && H_f12c(a, 0x4A) < 0) {
        H_f12c(a, 0x4A) = 0;
    }
    return 3;
}

#define TAIL \
    if (oy <= 0) { \
        u8 *t; \
        if (a[0x145] & 1) { \
            return 0; \
        } \
        t = a; \
        W_d1fb(t, 0x30) = (W_d1fb(c, 0x30) + k + oy) << 16; \
        f_ApplyTombaSupportedContactState(t); \
        return 2; \
    } \
    { s32 y = W_d1fb(c, 0x30); \
    D_1F800253 = 4; \
    W_d1fb(a, 0x30) = (y + oy) << 16; } \
    if (a[0x145] == 1 && H_f12c(a, 0x4A) < 0) { \
        H_f12c(a, 0x4A) = 0; \
    } \
    return 3;
/* Resolves Tomba against an axis-aligned actor-part box. The final flag selects horizontal-first versus
 * vertical-first correction; returns side, underside, or top contact classes 1..3. */
s32 f_ResolveTombaBoxPartContact(u8 *a, u8 *b, u8 *c, s32 flag)
{
    s16 dx, w, adx, lx, ox;
    s16 dy, ly, oy, k;
    s32 m;

    dx = U(a, 0x2E) - U(c, 0x2C);
    w = U(b, 0x80) + U(a, 0x80);
    adx = dx;
    if ((u16)(dx + w) > H_f12c(a, 0x82) + H_f12c(b, 0x82)) {
        return 0;
    }
    m = rsin(H_f12c(c, 0xC)) * dx;
    oy = U(a, 0x84) + U(b, 0x84);
    k = m >> 12;
    dy = U(a, 0x32) - (U(c, 0x30) + k);
    if ((u16)(dy + oy) > H_f12c(a, 0x86) + H_f12c(b, 0x86)) {
        return 0;
    }
    if (dx < 0) {
        lx = w;
        adx = -dx;
        ox = -w;
    } else {
        lx = U(b, 0x82) - U(b, 0x80) + (U(a, 0x82) - U(a, 0x80));
        ox = lx;
    }
    if (dy < 0) {
        ly = oy;
        dy = -dy;
        oy = -oy;
    } else {
        ly = U(b, 0x86) - U(b, 0x84) + (U(a, 0x86) - U(a, 0x84));
        oy = ly;
    }
    if (flag != 0) {
        if (lx - adx < ly - dy) {
            U(a, 0x2E) = U(c, 0x2C) + ox;
            return 1;
        }
        TAIL
    } else {
        TAIL
    }
}

extern s32 D_1F800094;
extern void f_ApplyTombaSupportedContactState();
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
/* Projects Tomba onto an oriented wall/platform rectangle, resolves the nearest face, sets ground normal and
 * movement basis when standing on it, or shifts Tomba laterally/vertically to clear the contacted face. */
void f_ResolveTombaOrientedWallContact(u8 *a, u8 *b, u8 *c)
{
    volatile u16 off[2];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s32 mode;
    s16 v;
    s32 t, t2, ts, tc, lim, r;

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    t = UH(a, 0x36) - UH(c, 0x34);
    ac = UH(b, 0x80);
    lim = H_f12c(b, 0x82);
    as = ac + t;
    dx = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = UH(a, 0x32) - UH(c, 0x30);
    ac = ac + t2;
    dy = t2;
    if ((u16)ac > lim) {
        return;
    }
    ts = (rcos(H_f12c(c, 0xC)) * H_f12c(b, 0x80)) >> 12;
    s = ts;
    tc = -(rsin(H_f12c(c, 0xC)) * H_f12c(b, 0x80)) >> 12;
    mode = 0;
    as = ts;
    ac = tc;
    cs = tc;
    if ((s16)ts < 0) {
        as = -ts;
    }
    if ((s16)tc < 0) {
        ac = -tc;
    }
    if ((s16)as < (s16)ac) {
        mode = 1;
    }
    if ((s16)as == 0) {
        mode = 3;
    } else if ((s16)ac == 0) {
        mode = 2;
    }
    switch (mode) {
    case 0:
        if ((s16)dx < 0) {
            do {
                v = -dx;
            } while (0);
        } else {
            v = dx;
        }
        if ((s16)v > (s16)as) {
            return;
        }
        off[0] = ((s16)dx * (s16)cs) / (s16)s;
        break;
    case 1:
        if ((s16)dy < 0) {
            v = -dy;
        } else {
            v = dy;
        }
        if ((s16)v > (s16)ac) {
            return;
        }
        off[1] = ((s16)dy * (s16)s) / -(s16)cs;
        break;
    case 2:
        off[0] = 0;
        break;
    case 3:
        v = ts;
        v = tc;
        off[1] = 0;
        break;
    }
    if (!(mode & 1)) {
        s32 ay = H_f12c(a, 0x32);
        s32 cy = H_f12c(c, 0x30);
        u16 uay = UH(a, 0x32);
        u16 ucy = UH(c, 0x30);
        if (ay < cy - (s16)off[0]) {
            s32 k = (s16)off[0] + 0x40;
            u16 uh = UH(a, 0x84);
            s32 k2;
            if (cy - k > ay + H_f12c(a, 0x84)) {
                return;
            }
            if (D_1F800094 != 0) {
                if ((s16)dx > 0) {
                    H_f12c(a, 0x36) = UH(c, 0x34) + s;
                } else {
                    H_f12c(a, 0x36) = UH(c, 0x34) - s;
                }
                return;
            }
            if (a[0x145] & 1) {
                return;
            }
            k2 = off[0] + 0x40;
            H_f12c(a, 0x32) = ucy - k2 - uh;
            H_f12c(b, 0x60) = dx;
            f_ApplyTombaSupportedContactState(a);
            H_f12c(a, 0x48) = 0;
            H_f12c(a, 0x4C) = rcos(H_f12c(c, 0xC)) >> 4;
            H_f12c(a, 0x4A) = rsin(H_f12c(c, 0xC)) >> 4;
            if (a[0x164] != 0) {
                return;
            }
            H_f12c(a, 0x142) = UH(c, 0xC);
            b[0x29] = 1;
        } else {
            s32 k = (s16)off[0] - 0x40;
            u16 ug = UH(a, 0x86);
            u16 uh = UH(a, 0x84);
            s32 k2;
            if (cy - k < ay - (H_f12c(a, 0x86) - H_f12c(a, 0x84))) {
                return;
            }
            if (D_1F800094 != 0) {
                s16 dd;
                s32 k3;
                u16 az;
                s32 nz;
                k3 = off[0] - 0x40;
                dd = uay - (ucy - k3 + (ug - uh));
                if ((s16)dx > 0) {
                    nz = UH(c, 0x34) + s;
                    az = UH(a, 0x36);
                    ac = nz - az + 8;
                    if ((u16)ac < 0x39) {
                        H_f12c(a, 0x36) = nz;
                    } else {
                        H_f12c(a, 0x36) = az + dd;
                    }
                } else {
                    nz = UH(c, 0x34) - s;
                    az = UH(a, 0x36);
                    ac = az - nz + 8;
                    if ((u16)ac < 0x39) {
                        H_f12c(a, 0x36) = nz;
                    } else {
                        H_f12c(a, 0x36) = az - dd;
                    }
                }
                return;
            }
            D_1F800253 = 4;
            k2 = off[0] - 0x40;
            H_f12c(a, 0x32) = ucy - k2 + (ug - uh);
            if (H_f12c(a, 0x4A) < 0) {
                H_f12c(a, 0x4A) = 0;
            }
        }
    } else {
        s32 cx = H_f12c(c, 0x34);
        s32 ax = H_f12c(a, 0x36);
        u16 ucx = UH(c, 0x34);
        v = ts;
        if (cx + (s16)off[1] < ax) {
            s32 k = (s16)off[1] + 0x60;
            u16 ug = UH(a, 0x82);
            u16 uh = UH(a, 0x80);
            s32 k2;
            if (cx + k < ax - (H_f12c(a, 0x82) - H_f12c(a, 0x80))) {
                return;
            }
            k2 = off[1] + 0x60;
            H_f12c(a, 0x36) = ucx + k2 + (ug - uh);
        } else {
            s32 k = (s16)off[1] - 0x60;
            u16 uh = UH(a, 0x80);
            s32 k2;
            if (cx + k > ax + H_f12c(a, 0x80)) {
                return;
            }
            k2 = off[1] - 0x60;
            H_f12c(a, 0x36) = ucx + k2 - uh;
        }
    }
}

extern u8 g_Tomba_zone;
extern u8 D_80146F04[];
/* Active-collider counterpart to the oriented wall solver. It tests the projected face, derives impact
 * direction and signed knockback, optionally corrects vertical overlap, then applies the shared impact
 * response. */
void f_ResolveActiveColliderOrientedWallContact(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dy;
    s16 vx, vy;
    s16 t, ay;
    s32 mode;
    s32 flag;
    s32 m;
    s32 dir;
    s32 sp;
    s32 v;
    s32 d;
    s32 d1, d2, g, lim, tt;

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = UH(a, 0x36);
    v = UH(c, 0x34);
    d -= v;
    g = UH(b, 0x80);
    lim = H_f12c(b, 0x82);
    t = g + d;
    dx = d;
    if (lim < (u16)t) {
        return;
    }
    d = UH(a, 0x32);
    v = UH(c, 0x30);
    d -= v;
    g += d;
    dy = d;
    if (lim < (u16)g) {
        return;
    }
    flag = 0;
    vx = (rcos(H_f12c(c, 0xC)) * H_f12c(b, 0x80)) >> 12;
    vy = -(rsin(H_f12c(c, 0xC)) * H_f12c(b, 0x80)) >> 12;
    mode = 0;
    t = vx;
    ay = vy;
    if (vx < 0) {
        t = -vx;
    }
    if (vy < 0) {
        ay = -vy;
    }
    lim = t;
    v = ay;
    if (lim < v) {
        mode = 1;
    }
    if (lim == 0) {
        mode = 3;
    } else if (v == 0) {
        mode = 2;
    }
    v = mode;
    switch (v) {
    case 0:
        {
            s16 t2 = dx;
            s32 q;
            s32 cy, py, r, e, uf;
            if (dx < 0) {
                t2 = -dx;
            }
            if (t2 > t) {
                return;
            }
            q = (dx * vy) / vx;
            cy = UH(c, 0x30);
            py = UH(a, 0x32);
            r = UH(a, 0x84);
            e = py - (cy - q) + 0x40;
            g = r + e;
            uf = (u16)g;
            g = UH(a, 0x86);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            if (a[0x5F] == 0x10) {
                if ((s16)py > (s16)cy - (s16)q) {
                    H_f12c(a, 0x32) = cy - (q - 0x40) + (g - r);
                    flag = 1;
                }
            }
        }
        break;
    case 1:
        {
            s16 t2 = dy;
            s32 e, q;
            if (dy < 0) {
                t2 = -dy;
            }
            if (t2 > ay) {
                return;
            }
            q = (dy * vx) / vy;
            e = UH(a, 0x36) - (UH(c, 0x34) - q) + 0x40;
            t = UH(a, 0x80) + e;
            goto chk;
        }
    case 2:
        {
            s32 cy, py, r, e, uf;
            py = UH(a, 0x32);
            cy = UH(c, 0x30);
            r = UH(a, 0x84);
            e = py - cy + 0x40;
            g = r + e;
            uf = (u16)g;
            g = UH(a, 0x86);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            if (a[0x5F] == 0x10) {
                if ((s16)py > (s16)cy) {
                    e = g - r + 0x40;
                    H_f12c(a, 0x32) = cy + e;
                    flag = 1;
                }
            }
        }
        break;
    case 3:
        {
            s32 e;
            e = UH(a, 0x36) - UH(c, 0x34) + 0x40;
            t = UH(a, 0x80) + e;
        }
    chk:
        if (H_f12c(a, 0x82) + 0x80 < (u16)t) {
            return;
        }
        break;
    }
    v = (UH(c, 0xC) >> 4) & 0xFF;
    dir = v;
    if (mode & 1) {
        if (vy > 0) {
            if (dy > 0) {
                dir = (v + 0x80) & 0xFF;
            }
        } else if (dy < 0) {
            dir = (v + 0x80) & 0xFF;
        }
    } else if (dx < 0) {
        dir = (v + 0x80) & 0xFF;
    }
    if (a[0x46] & 8) {
        v = 0x40;
    } else {
        v = D_80146F04[a[0x46] & 7];
    }
    v = (v - dir) & 0xFF;
    if (a[0x5E] != 0) {
        sp = 0xE00;
    } else {
        sp = 0xA00;
    }
    if ((u32)v < 0x80) {
        H_f12c(b, 0x44) = sp;
    } else {
        H_f12c(b, 0x44) = -sp;
    }
    if (flag) {
        f_ApplyActiveColliderImpactResponse(a, b, c, 0x200);
    } else {
        f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    }
    g_ActorLoopCount = 0;
}

/* Tests an active collider against a rotated-offset cylindrical part. On overlap it snaps special collider
 * orientations or marks the target contact direction, applies impact, and stops the scan. */
void f_ResolveActiveColliderRotatedPartContact(u8 *a, u8 *b, u8 *c) {
    u8 *q = a + 0x60;
    s32 r;
    s32 s1;
    u16 x;
    u16 z;
    u16 y;
    s16 dx;
    s16 dz;
    s32 t;
    s32 u;

    r = (rsin(F16(c, 0xC)) * 0x6E) >> 12;
    s1 = (rsin(F16(b, 0x56)) * (s16)r) >> 12;
    x = FU16(c, 0x2C) - ((rcos(F16(b, 0x56)) * (s16)r) >> 12);
    dx = FU16(a, 0x2E) - x;
    z = FU16(c, 0x34) + s1;
    dz = FU16(a, 0x36) - z;
    if ((u16)SquareRoot0(dx * dx + dz * dz) > F16(a, 0x80) + F16(b, 0x80)) {
        return;
    }
    y = FU16(c, 0x30) + ((rcos(F16(c, 0xC)) * 0x6E) >> 12);
    if ((u16)((FU16(a, 0x32) - y) + (FU16(a, 0x84) + FU16(b, 0x84))) > F16(a, 0x86) + F16(b, 0x86)) {
        return;
    }
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1:
            t = (rcos(F16(q, 8) + 0x800) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            u = rsin(F16(q, 8) + 0x800) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = x + t;
            F16(a, 0x32) = y;
            F16(a, 0x36) = z - (u >> 12);
            break;
        case 2:
        case 3:
            F16(a, 0x2E) = x;
            F16(a, 0x36) = z;
            F16(a, 0x32) = FU16(a, 0x84) + (y + (FU16(b, 0x86) - FU16(b, 0x84)));
            break;
        }
    } else {
        b[0x2B] = 1;
        b[0x5F] = FU16(a, 0x56) >> 4;
    }
    f_ApplyActiveColliderImpactResponse(a, b, c, 0x200);
    g_ActorLoopCount = 0;
}

extern s8 g_ActorLoopCount_u8[];
/* Tests an active collider against the two primary parts of a compound actor. The accepted part supplies snap
 * coordinates for special collider orientations before impact is applied. */
void f_ResolveActiveColliderCompoundPartContact(void *arg0, void *arg1) {
    s32 temp_lo;
    s32 temp_s0_2;
    u32 temp_v1;
    void *temp_s0;
    void *var_s1;

    temp_s0 = arg0 + 0x60;
    var_s1 = arg1;
loop_1:
    if (f_TestActorAgainstPartCylinderOverlap(arg0, arg1, M2C_FIELD(var_s1, void **, 0xC0)) != 0) {
        if (M2C_FIELD(arg0, u8 *, 0x5F) == 0x10) {
            temp_v1 = (u8) M2C_FIELD(arg0, u8 *, 0x46) >> 1;
            if ((s32) temp_v1 >= 0) {
                if ((s32) temp_v1 < 2) {
                    temp_s0_2 = (s32) (rcos(M2C_FIELD(temp_s0, s16 *, 8) + 0x800) * (M2C_FIELD(arg0, s16 *, 0x80) + M2C_FIELD(arg1, s16 *, 0x80))) >> 0xC;
                    temp_lo = rsin(M2C_FIELD(temp_s0, s16 *, 8) + 0x800) * (M2C_FIELD(arg0, s16 *, 0x80) + M2C_FIELD(arg1, s16 *, 0x80));
                    M2C_FIELD(arg0, s16 *, 0x2E) = (s16) (M2C_FIELD(M2C_FIELD(var_s1, void **, 0xC0), u16 *, 0x2C) + temp_s0_2);
                    M2C_FIELD(arg0, s16 *, 0x36) = (s16) (M2C_FIELD(M2C_FIELD(var_s1, void **, 0xC0), u16 *, 0x34) - (temp_lo >> 0xC));
                    M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(M2C_FIELD(var_s1, void **, 0xC0), u16 *, 0x30);
                } else if ((s32) temp_v1 < 4) {
                    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x84) + (M2C_FIELD(M2C_FIELD(var_s1, void **, 0xC0), u16 *, 0x30) + M2C_FIELD(arg1, u16 *, 0x84)));
                }
            }
        }
        f_ApplyActiveColliderImpactResponse(arg0, arg1, M2C_FIELD(var_s1, void **, 0xC0), 0x200);
        *((s8 *)g_ActorLoopCount_u8) = 0;
        return;
    }
    var_s1 += 4;
    if ((s32) var_s1 >= (s32) (arg1 + 8)) {
        return;
    }
    goto loop_1;
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern s32 D_1F800088;
extern u8 *D_1F800084;
/* Tests Tomba's contact point against an actor part whose center is offset along its rotation. It checks
 * radial and vertical bounds, stores the contacted part, and sets a 0x6E vertical correction. */
s32 f_CheckTombaRotatedCircularContact(u8 *a, u8 *b, u8 *c) {
    s16 rad, ox, oz, dx, dz;
    u16 r, ah, ay;
    s32 h;

    rad = (rsin(F16(c, 0xC)) * 110) >> 12;
    ox = (rsin(F16(b, 0x56)) * rad) >> 12;
    oz = (rcos(F16(b, 0x56)) * rad) >> 12;
    dx = FU16(a, 0x14C) - (FU16(c, 0x2C) - oz);
    dz = FU16(a, 0x150) - (FU16(c, 0x34) + ox);
    r = SquareRoot0(dx * dx + dz * dz);
    if (F16(b, 0x80) + D_1F800088 < r) {
        return 0;
    }
    h = ((rcos(F16(c, 0xC)) * 110) >> 12) + FU16(c, 0x30);
    ay = FU16(a, 0x14E);
    ah = FU16(a, 0x68);
    if ((u16)(ay - h + (FU16(b, 0x84) + ah)) > F16(b, 0x86) + ((s16)ah << 1)) {
        return 0;
    }
    F16(a, 0x156) = 110;
    D_1F800084 = c;
    return 1;
}

extern u8 *D_1F800080_u8Ptr;
/* Resolves Tomba against a rotated platform/collision part. It projects onto the part axes, distinguishes
 * side and top/bottom contacts, stores correction vectors and contact state 6 or 8, and stops the current
 * candidate scan on success. */
s32 f_ResolveTombaOrientedPlatformContact(u8 *a, u8 *b, u8 *c)
{
    volatile u16 w[3];
    s16 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s16 mode;
    s32 t, t2, ts, tc, lim, r;

    if ((u16)(UH(a, 0x14C) - UH(c, 0x2C) + 0x258) > 0x258) {
        ret0:
        return 0;
    }
    t = UH(a, 0x150) - UH(c, 0x34);
    r = UH(b, 0x80);
    lim = H_f12c(b, 0x82);
    dx = t;
    as = r + t;
    if ((u16)as > lim) {
        goto ret0;
    }
    t2 = UH(a, 0x14E) - UH(c, 0x30);
    dy = t2;
    ac = r + t2;
    if ((u16)ac > lim) {
        goto ret0;
    }
    ts = (rcos(H_f12c(c, 0xC)) * H_f12c(b, 0x80)) >> 12;
    s = ts;
    tc = -(rsin(H_f12c(c, 0xC)) * H_f12c(b, 0x80)) >> 12;
    mode = 0;
    as = ts;
    ac = tc;
    cs = tc;
    if ((s16)ts < 0) {
        as = -ts;
    }
    if ((s16)tc < 0) {
        ac = -tc;
    }
    if ((s16)as < (s16)ac) {
        mode = 1;
    }
    if ((s16)as == 0) {
        mode = 3;
    } else if ((s16)ac == 0) {
        mode = 2;
    }
    switch (mode) {
    case 0:
        if ((s16)dx < 0) {
            w[0] = -dx;
        } else {
            w[0] = dx;
        }
        if ((s16)w[0] > (s16)as) {
            goto ret0;
        }
        w[2] = ((s16)dx * (s16)cs) / (s16)s;
        break;
    case 1:
        if ((s16)dy < 0) {
            w[0] = -dy;
        } else {
            w[0] = dy;
        }
        if ((s16)w[0] > (s16)ac) {
            goto ret0;
        }
        w[1] = ((s16)dy * (s16)s) / -(s16)cs;
        break;
    case 2:
        if ((s16)dx < 0) {
            w[0] = -dx;
        } else {
            w[0] = dx;
        }
        if ((s16)w[0] > (s16)as) {
            goto ret0;
        }
        w[2] = 0;
        break;
    case 3:
        t = ts;
        t = tc;
        if ((s16)dy < 0) {
            w[0] = -dy;
        } else {
            w[0] = dy;
        }
        if ((s16)w[0] > (s16)ac) {
            goto ret0;
        }
        w[1] = 0;
        break;
    }
    if (!(mode & 1)) {
        if (a[0x164] == 6) {
            goto ret0;
        }
        ac = UH(a, 0x14E) - (UH(c, 0x30) - w[2]) + 0x40;
        if ((u16)ac > 0x80) {
            goto ret0;
        }
        w[0] = as - w[0];
        if (w[0] >= 0x55) {
            return 0;
        }
        if ((s16)dx < 0) {
            if (a[0x147] & 1) {
                return 0;
            }
        } else {
            if (!(a[0x147] & 1)) {
                return 0;
            }
        }
        b[0x29] = 1;
        H_f12c(b, 0x60) = dx;
        H_f12c(a, 0x156) = -0x20;
        if ((s16)dx > 0) {
            H_f12c(a, 0x152) = -UH(b, 0x80);
        } else {
            H_f12c(a, 0x152) = UH(b, 0x80);
        }
        D_1F800084 = c;
        D_1F800080_u8Ptr = b;
        a[0x164] = 8;
        g_ActorLoopCount = 0;
        return 1;
    } else {
        s16 v;
        s32 q;
        s32 u;
        s32 cx;
        u16 ucx;
        s16 e;
        s16 n;

        if (a[0x147] & 1) {
            as = 0x60;
        } else {
            as = -0x60;
        }
        q = H_f12c(a, 0x36) + as;
        cx = H_f12c(c, 0x34);
        ucx = UH(c, 0x34);
        if (cx + (s16)w[1] < q) {
            as = UH(a, 0x150) - (ucx + w[1]) + 0x80;
            if ((u16)as > 0x100) {
                return 0;
            }
            w[0] = ac - w[0];
            if (w[0] < 0x20) {
                return 0;
            }
            q = UH(a, 0x32);
            q -= UH(c, 0x30);
            w[1] = ((s16)q * (s16)s) / -(s16)cs;
            dy = q;
            H_f12c(a, 0x152) = w[1] + 0x60;
        } else {
            as = UH(a, 0x150) - (ucx + w[1]) + 0x80;
            if ((u16)as > 0x100) {
                return 0;
            }
            w[0] = ac - w[0];
            if (w[0] < 0x20) {
                return 0;
            }
            q = UH(a, 0x32);
            q -= UH(c, 0x30);
            w[1] = ((s16)q * (s16)s) / -(s16)cs;
            dy = q;
            H_f12c(a, 0x152) = w[1] - 0x60;
        }
        t = ts;
        t = tc;
        H_f12c(a, 0x156) = dy;
        u = UH(c, 0xC) & 0xFFF;
        dx = 0;
        if (u < 0x480) {
            goto side;
        }
        if (u > 0xB80) {
        side:
            if (a[0x147] == 0) {
                dx = 0x3C;
            } else {
                dx = -0x3C;
            }
        }
        H_f12c(b, 0x60) = dx;
        b[0x29] = 1;
        H_f12c(a, 0x48) = 0;
        H_f12c(a, 0x4C) = rcos(H_f12c(c, 0xC)) >> 4;
        H_f12c(a, 0x4A) = rsin(H_f12c(c, 0xC)) >> 4;
        e = UH(a, 0x32) - UH(c, 0x30);
        n = (rsin(H_f12c(c, 0xC)) * (H_f12c(b, 0x80) - 0x64)) >> 12;
        v = n;
        if (n > 0) {
            v = -n;
        }
        if (e < 0 && v >= e) {
            H_f12c(a, 0x156) = v;
        }
        if (a[0x164] == 6) {
            return 1;
        }
        a[0x164] = 6;
        D_1F800084 = c;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        return 1;
    }
}

/* Classifies overlap between two actor cylinders from their horizontal radii and vertical extents. Returns -1
 * for no overlap, 0 for side overlap, 2 for lower vertical overlap, or 3 for upper vertical overlap. */
s32 f_ClassifyA00ActorCylinderOverlap(u8 *a, u8 *b) {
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
/* Scans the prepared auxiliary actor list for an active type-1 target with subtype 0. A lower vertical
 * cylinder overlap moves both the launched town child and target into their paired contact states; returns
 * nonzero when processing is blocked or a contact is accepted. */
s32 f_ResolveLaunchedTownChildActorContact(u8 *a) {
    s8 r;
    u8 **l;
    u8 *e;
    s32 k;
    u8 t;

    r = D_800BF80D;
    if (r != 0) {
        return r;
    }
    l = g_ActorListCPrevious;
    g_ActorLoopCount = *(u8 *)0x1F80015E;
    while (g_ActorLoopCount != 0) {
        e = *l;
        (g_ActorLoopCount)--;
        l++;
        if ((e[0] & 1) && (t = e[2]) == 1 && e[3] == 0) {
            k = f_ClassifyA00ActorCylinderOverlap(a, e);
            if (k == 2) {
                a[0] = k;
                a[4] = k;
                a[5] = 0;
                a[6] = 0;
                e[0] = k;
                e[4] = k;
                e[5] = t;
                e[6] = 0;
            }
            return 1;
        }
    }
    return 0;
}

/* Resolves a carried chick against its selected terrain/model part. It follows the part's pitch/yaw, clamps
 * lateral travel, sets the chick's supported Y position, and returns nonzero when the chick lands on the
 * surface. */
s32 f_ResolveCarriedChickSurfaceContact(u8 *a, s32 unused)
{
    u8 *q;
    u8 *e;
    s16 dz;
    s16 lim;
    s32 t;
    s32 u;
    s32 k;
    s32 side;
    s16 y;

    q = (u8 *)W_d1fb(a, 0x10);
    k = 3;
    e = PARTS(q)[1];
    dz = U(a, 0x36) - U(e, 0x34);
    side = 2;
    if (a[0x5E] & 1) {
        if (a[0x5E] == 3) {
            lim = (u32)(rcos(H_f12c(e, 0xA)) * 425) >> 11;
        } else {
            lim = (u32)(rcos(H_f12c(e, 0xA)) * 145) >> 10;
        }
        if (dz < 0) {
            lim = -lim;
            k = 2;
        }
        {
        s32 t = (rcos(H_f12c(e, 8)) * lim) >> 12;

        if (dz >= 0) {
            if ((s16)t < dz) {
                dz = t;
                H_f12c(a, 0x36) = U(e, 0x34) + t;
                side = 1;
            }
        } else {
            if (dz < (s16)t) {
                dz = t;
                H_f12c(a, 0x36) = U(e, 0x34) + t;
                side = 0;
            }
        }
        }
    }
    t = (rsin(H_f12c(e, 0xA)) * dz) >> 12;
    u = (rsin(H_f12c(e, 8)) * dz) >> 12;
    H_f12c(a, 0x2E) = U(e, 0x2C) + t;
    if (a[0x5E] == 3) {
        y = U(PARTS(q)[k], 0x30) - (U(a, 0x86) - U(a, 0x84)) - U(q, 0x84);
    } else {
        s32 v = U(e, 0x30) - u; s32 w = U(a, 0x86) - U(a, 0x84) + 100;  y = v - w;
    }
    if (H_f12c(a, 0x32) < y) {
        return 0;
    }
    if (a[0xBF] & 1) {
        return 0;
    }
    H_f12c(a, 0x32) = y;
    if (a[0x5E] == 1) {
        if (side == a[0x5F]) {
            a[0x5E] = 3;
        }
        __asm__ volatile("");
    }
    return 1;
}

extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
/* Searches the active collision lists for actor types 6, 0x10, or 0x32 that overlap Tomba, records
 * type-specific contact state on the actor, and returns the first matching actor. */
u8 *f_FindTombaSpecialContactActor(void)
{
    u8 **l = g_ActorListAPrevious;
    u8 *a;
    u8 **m;
    u8 *p;

    g_ActorLoopCount = g_ActorListAPreviousCount;
    D_1F800080_u8Ptr = 0;
    a = g_Tomba;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            if (p[0xC] == 9 && p[2] == 6) {
                if (f_TestActorCylinderOverlapWithRadius(a, p, H_f12c(p, 0x80) * 4) != 0) {
                    D_1F800080_u8Ptr = p;
                    g_ActorLoopCount = 0;
                    p[0x2B] = 2;
                }
            }
        }
    }
    if (D_1F800080_u8Ptr != 0) {
        return D_1F800080_u8Ptr;
    }
    m = g_ActorListBPrevious;
    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        p = *m;
        g_ActorLoopCount--;
        m++;
        if (p[0] & 1) {
            if (p[2] == 0x10) {
                if (f_TestActorCylinderOverlapWithRadius(a, p, H_f12c(p, 0x80) * 3) != 0) {
                    g_ActorLoopCount = 0;
                    D_1F800080_u8Ptr = p;
                }
            } else if (p[2] == 0x32) {
                if (f_TestActorCylinderOverlapWithRadius(a, p, H_f12c(p, 0x80)) != 0) {
                    g_ActorLoopCount = 0;
                    D_1F800080_u8Ptr = p;
                    p[0x2B] = 2;
                }
            }
        }
    }
    return D_1F800080_u8Ptr;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 D_1F80018E_u16;
extern u16 D_1F80018C;
extern u16 D_1F80008C;
/* Handles a wide-radius plane-switch actor. It chooses front/back plane transition state from the contact
 * angle, marks the actor, and pushes Tomba outside the inner radius when necessary. */
void f_ResolveTombaPlaneSwitchActorContact(u8 *a, u8 *b)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (f_TestActorCylinderOverlapWithRadius(a, b, H(b, 0x80) * 4) == 0) {
        return;
    }
    b[0x2B] = 1;
    if (g_ScriptedInteractionMode == 0) {
        m = U(a, 0x140) - 0x400;
        g = ratan2(-(s16)(U(b, 0x36) - U(a, 0x36)), (s16)(U(b, 0x2E) - U(a, 0x2E))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E_u16 = 0x4100;
            D_1F80018C = U(a, 0x140) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = U(a, 0x140) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C = c;
                D_1F80018E_u16 = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (H(a, 0x80) + H(b, 0x80) + 60 < D_1F80008C) {
        return;
    }
    b[0x2B] = 2;
    if (H(a, 0x80) + H(b, 0x80) < D_1F80008C) {
        return;
    }
    x = (rcos(g_ContactAngle + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    y = (rsin(g_ContactAngle + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    U(a, 0x2E) = U(b, 0x2E) + x;
    U(a, 0x36) = U(b, 0x36) - y;
}

/* Pair-list wrapper for target type 0. It tests one or two target parts and, for supported moving-actor
 * variants, starts the moving actor's contact response facing the collision. */
void f_ResolveActorPairType0Contact(u8 *a, u8 *b)
{
    s32 k = 3;
    s32 t;
    s32 m = a[2] == 3;

    if (f_ResolveActorPartCylinderContactClass(a, b, *(s32 *)(b + 0xC8), m) != 0) {
        if (a[2] == k && a[3] != 0x80 && b[0x5E] >= 2) {
            a[0] = k;
            a[0x2B] = g_ContactAngle >> 4;
            a[4] = 2;
            a[5] = 0;
            a[6] = 0;
        }
        g_ActorLoopCount = 0;
    } else if (*(u16 *)(b + 0x60) & 2) {
        if (f_ResolveActorPartCylinderContactClass(a, b, *(s32 *)(b + 0xCC), m) != 0) {
            if ((t = a[2]) == k && a[3] != 0x80 && b[0x5E] >= 2) {
                a[0] = t;
                a[0x2B] = g_ContactAngle >> 4;
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
            }
            g_ActorLoopCount = 0;
        }
    }
}

typedef struct { u8 pad[0x80]; s16 f80; s16 f82; s16 f84; s16 f86; } SA;
/* Resolves a moving actor against a type-3 cylindrical part. The flag optionally offsets the moving actor
 * center by its facing basis; returns side, underside, or top contact class 1..3. */
s32 f_ResolveActorPairType3Contact(u8 *a, u8 *b, u8 *c, s32 flag)
{
    s16 ox;
    s16 oz;
    s16 off;
    s16 dx;
    s16 dz;
    s32 dy;
    s16 h;
    s16 top;
    s32 yo;
    s32 cy;
    s32 at;
    s32 at0;
    s32 d;
    s32 x, z;
    s32 bh;
    s32 py;

    off = 0;
    if (b[3] == 5) {
        off = -0x46;
    }
    yo = 0;
    if (flag & 1) {
        ox = (rcos(H_f12c(a, 0x56)) * H_f12c(a, 0x7C)) >> 12;
        oz = (rsin(H_f12c(a, 0x56)) * H_f12c(a, 0x7C)) >> 12;
        dx = U(a, 0x2E) + ox - (U(c, 0x2C) + off);
        dz = U(a, 0x36) - oz - U(c, 0x34);
        d = SquareRoot0(dx * dx + dz * dz);
        if ((u16)d > H_f12c(a, 0x82) - H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
            return 0;
        }
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        __asm__ volatile("");
        yo = U(a, 0x7E);
        py = U(a, 0x32);
        cy = U(c, 0x30);
        at0 = U(a, 0x86);
        bh = U(b, 0x84);
        py += yo;
    } else {
        dx = U(a, 0x2E) - (U(c, 0x2C) + off);
        dz = U(a, 0x36) - U(c, 0x34);
        ox = 0;
        oz = 0;
        d = SquareRoot0(dx * dx + dz * dz);
        if ((u16)d > H_f12c(a, 0x82) - H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
            return 0;
        }
        py = U(a, 0x32);
        cy = U(c, 0x30);
        at0 = U(a, 0x86);
        bh = U(b, 0x84);
    }
    py -= cy;
    __asm__ volatile("");
    __asm__("" : "=r"(at) : "0"(at0));
    __asm__ volatile("");
    bh += at - U(a, 0x84);
    h = bh;
    {
        s32 t = bh;
        bh = py + t;
    }
    if ((u16)bh > (s16)at + H_f12c(b, 0x86)) {
        __asm__ volatile("");
        return 0;
    }
    dy = py;
    top = h;
    if ((s16)dy < 0) {
        dy = -dy;
        h = -h;
    } else {
        __asm__ volatile("" : : : "memory");
        top = U(a, 0x84) + (U(b, 0x86) - U(b, 0x84));
        h = top;
        __asm__("" : : "r"(h), "r"(h));
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (((SA *)a)->f82 - H_f12c(a, 0x80) + H_f12c(b, 0x80) - (s16)d < (s16)top - (s16)dy) {
        if (a[0xC] == 2) {
            a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, H_f12c(a, 0x60), 1) + 2;
        }
        x = (rcos(g_ContactAngle) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        z = (rsin(g_ContactAngle) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        U(a, 0x2E) = x + (U(c, 0x2C) + off) - ox;
        U(a, 0x36) = U(c, 0x34) - z - oz;
        return 1;
    }
    if ((s16)h <= 0) {
        s32 t = W_d1fb(c, 0x30);
        a[0x29] = 1;
        W_d1fb(a, 0x30) = (t + (s16)h - (s16)yo) << 16;
        return 2;
    }
    W_d1fb(a, 0x30) = (W_d1fb(c, 0x30) + (s16)h - (s16)yo) << 16;
    return 3;
}

/* Tests Tomba against a circular actor part using horizontal radius and vertical range, stores the contacted
 * part and correction offsets, and terminates the current scan on success. */
s32 f_CheckTombaCircularPlatformContact(u8 *a, u8 *b, u8 *c)
{
    s16 dx = *(u16 *)(a + 0x14C) - *(u16 *)(c + 0x2C);
    s16 dz = *(u16 *)(a + 0x150) - *(u16 *)(c + 0x34);
    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 cy;
    s16 t;
    u16 h;

    if (*(s16 *)(b + 0x80) + D_1F800088 < d) {
        return 0;
    }
    {
        s32 k = *(u16 *)(a + 0x14E);
        cy = *(u16 *)(c + 0x30);
        k = k - cy + 0x64;
        h = *(volatile u16 *)(a + 0x68);
        k = (u16)(h + k);
        if ((s16)h + 0xC8 < k) {
            return 0;
        }
    }
    t = *(u16 *)(a + 0x32) - cy;
    if ((u16)(t + 0x3C) >= 0x51) {
        if (t < 0) {
            *(s16 *)(a + 0x156) = -0x3C;
        } else {
            *(s16 *)(a + 0x156) = 0x14;
        }
    } else {
        *(s16 *)(a + 0x156) = t;
    }
    D_1F800084 = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        *(s16 *)(a + 0x152) = w + 0x1E;
    }
    return 1;
}

#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern s16 D_1F800196;
/* Maintains Tomba contact with a previously selected compound actor part. It follows the part's rotated
 * surface, updates support angle and actor force, and may start the attached interaction sequence. */
s32 f_ResolveTombaSelectedCompoundContact(u8 *a, u8 *b, u8 *c)
{
    s32 idx;
    s32 side;
    s16 dz;
    s16 lim;
    s16 t;
    s16 sx;
    s16 y;
    s32 sy;
    s32 ang;

    idx = 3;
    dz = U(a, 0x36) - U(c, 0x34);
    side = 2;
    if (a[0x16B] & 1) {
        if (a[0x16B] == 3) {
            lim = (u32)(rcos(H_f12c(c, 0xA)) * 425) >> 11;
        } else {
            lim = (u32)(rcos(H_f12c(c, 0xA)) * 145) >> 10;
        }
        if (dz < 0) {
            lim = -lim;
            idx = 2;
        }
        t = (rcos(H_f12c(c, 8)) * lim) >> 12;
        if (dz >= 0) {
            if (t < dz) {
                dz = t;
                side = 1;
                U(a, 0x36) = U(c, 0x34) + t;
            }
        } else {
            if (dz < t) {
                dz = t;
                side = 0;
                U(a, 0x36) = U(c, 0x34) + t;
            }
        }
    }
    sx = (rsin(H_f12c(c, 0xA)) * dz) >> 12;
    sy = (rsin(H_f12c(c, 8)) * dz) >> 12;
    U(a, 0x2E) = U(c, 0x2C) + sx;
    if (a[0x16B] == 3) {
        y = U(PARTS(b)[idx], 0x30) - U(a, 0x62) - U(b, 0x84);
    } else {
        y = U(c, 0x30) - sy - (U(a, 0x62) + 0x64);
    }
    if (H_f12c(a, 0x32) < y) {
        return;
    }
    if (a[0x145] & 1) {
        return 0;
    }
    if (a[0x16B] == 1) {
        D_800BF840 = 0x46;
    }
    H_f12c(a, 0x32) = y;
    f_ApplyTombaSupportedContactState(a);
    ang = U(c, 8);
    if ((ang & 0xFFF) > 0x800) {
        H_f12c(a, 0x142) = ang - 0x1000;
    } else {
        H_f12c(a, 0x142) = ang;
    }
    b[0x29] = 4;
    {
        s32 f = g_ScriptedInteractionMode;
        H_f12c(b, 0x44) = -dz;
        if (f != 0) {
            return;
        }
    }
    if (a[0x16B] != 1) {
        return;
    }
    if (a[0x78] != 0) {
        return;
    }
    if (a[0x46] == 0x14) {
        return;
    }
    if (side != a[0x147]) {
        return;
    }
    D_1F800196 = U(a, 0x140);
    a[0x61] = 0x41;
    a[4] = 1;
    a[5] = 0xE;
    a[6] = 0;
    a[7] = 0;
    a[0x146] = 0;
    a[0] |= 4;
}

extern s16 D_1F80018C_s16;
extern s16 D_1F80018E_s16;
extern u8 *D_1F800184_u8Ptr;
extern s16 D_1F800188;
extern s16 D_1F80018A;
static inline void land_inl(u8 *p, s32 y)
{
    M2C_FIELD(p, s32 *, 0x30) = y << 16;
    f_ApplyTombaSupportedContactState(p);
}
/* Primary Tomba-versus-type-0 cylinder solver. It resolves radial, underside, and top overlap, updates
 * facing/contact state, and arms plane switching when Tomba stands near an alternate part. */
s32 f_ResolveTombaActorCylinderContact(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, m;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return 0;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    ah = FU16(a, 0x84); bh = FU16(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return 0;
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
    if (s < k || s < 3) {
        m = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = FU16(c, 0x2C) + m;
        F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
        if (b[0x5E] >= 2 && a[4] == 1 && a[5] != 0x13) {
            s32 d = g_ContactAngle;
            a[5] = 0x13;
            a[6] = 0;
            a[7] = 0;
            a[0x2B] = d >> 4;
        }
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        land_inl(a, M2C_FIELD(c, s32 *, 0x30) + f);
        if ((FU16(b, 0x60) & 2) && (s16)r < 0x51) {
            s16 v;
            u8 *q;
            u16 x;
            do {
                D_1F80018E_s16 = 1;
            } while (0);
            x = MEMBER_AT(u16, c, 0x2C);
            q = *(u8 **)(b + 0xC4);
            D_1F800184_u8Ptr = b;
            D_1F800188 = x;
            D_1F80018A = FU16(c, 0x34);
            D_1F800196 = D_1F80018C_s16 = (FU16(q, 0xA) + 0x400) & 0xFFF;
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        s32 y = M2C_FIELD(c, s32 *, 0x30) + f;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
    }
    return 3;
}

extern s32 g_ContactAngle_s32_2;
/* Tomba-versus-type-3 cylinder solver with interaction effects. It pushes side contacts, starts
 * hit/interaction animations when applicable, or establishes standing contact and actor force on top overlap. */
s32 f_ResolveTombaInteractiveCylinderContact(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;
    s32 o;

    o = 0;
    if (b[3] == 5) {
        o = -70;
    }
    dx = FU16(a, 0x2E) - (FU16(c, 0x2C) + o);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return 0;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    ah = FU16(a, 0x84); bh = FU16(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return 0;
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
    g_ContactAngle_s32_2 = ang;
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle_s32_2) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = m + (FU16(c, 0x2C) + o);
        MEMBER_AT(s16, a, 0x36) = FU16(c, 0x34) - (t >> 12);
        a[0x60] = 1;
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32_2, F16(a, 0x140), 1) + 2;
        if (f_TestWrappedAngleSide(F16(a, 0x56), (s16)g_ContactAngle_s32_2, 0) != 0) {
            if (b[0x5F] == 1) {
                if (a[4] == 1 && a[5] != 0x13) {
                    s32 d = g_ContactAngle_s32_2;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d >> 4;
                }
            } else if (a[0x165] != 0) {
                if (D_1F800098 != 1) {
                    goto ret1;
                }
                if (F16(a, 0x44) < 0) {
                    dx = -F16(a, 0x44);
                } else {
                    dx = F16(a, 0x44);
                }
                if (dx <= 0x1A00) {
                    goto ret1;
                }
                if (a[4] != 1) {
                    goto ret1;
                }
                if (a[5] != 0x13) {
                    s32 d2 = g_ContactAngle_s32_2;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d2 >> 4;
                    g_ContactAngle_s32_2 = (g_ContactAngle_s32_2 - 0x400) & 0xFFF;
                    if (g_ContactAngle_s32_2 < 0x800) {
                        b[0x2B] = 2;
                    } else {
                        b[0x2B] = 3;
                    }
                }
            }
        }
    ret1:
        return 1;
    }
    if (a[0x145] & 1) {
        return 0;
    }
    a[0x29] = 1;
    M2C_FIELD(a, s32 *, 0x30) = (M2C_FIELD(c, s32 *, 0x30) + f) << 16;
    F16(b, 0x44) = F16(a, 0x44);
    b[0x29] = 1;
    if (F16(b, 0x62) != 0 && !(a[0] & 4) && a[0x145] == 2 && a[4] < 2) {
        if (f_IsJumpButtonHeld() != 0) {
            a[0x145] = 0;
            b[0x5E] = 2;
            a[0x148] = 0;
            F16(a, 0x50) = 0;
            a[5] = 0x17;
            a[6] = 0;
            a[7] = 0;
            goto done;
        }
        if (a[5] != 0x17 || F16(a, 0x4A) > 0x2C00) {
            a[0x145] = 0;
            b[0x5E] = 1;
            a[0x148] = 0;
            F16(a, 0x50) = 0;
            a[5] = 0x17;
            a[6] = 0;
            a[7] = 0;
            goto done;
        }
    }
    f_ApplyTombaSupportedContactState(a);
    b[0x5E] = 0;
done:
    return 2;
}

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } T;
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 f_ClassifyActiveColliderPartCylinderContact();
static inline s32 seesaw(u8 *a, u8 *b)
{
    u8 *c = P(b, 0xC4);
    s16 dx = UH(a, 0x2E) - UH(c, 0x2C);
    s16 dz = UH(a, 0x36) - UH(c, 0x34);
    s32 sp;

    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > H_f12c(a, 0x80) + 0x244) {
        return 0;
    }
    if (H_f12c(a, 0x32) < (s16)(UH(c, 0x30) - ((rsin(H_f12c(c, 8)) * dz) >> 12) - (UH(a, 0x84) + 0x50))) {
        return 0;
    }
    if (H_f12c(b, 0x78) != 0) {
        return 1;
    }
    b[0x29] = 4;
    if (a[0x5E] != 0) {
        sp = 0x1200;
    } else {
        sp = 0x800;
    }
    if (dz > 0) {
        H_f12c(b, 0x48) = -sp;
    } else {
        H_f12c(b, 0x48) = sp;
    }
    return 1;
}
/* Resolves an active collider against a type-0 actor's primary or alternate part. It includes seesaw-specific
 * impulse handling, derives type-specific hit codes, applies impact and sound, and stops the scan. */
void f_ResolveActiveColliderType0Contact(u8 *a, u8 *b)
{
    u8 *q = a + 0x60;
    s32 idx;
    s32 r;

    if (g_SeesawMovementAxis != 0 && D_1F800184_u8Ptr == b) {
        if (seesaw(a, b)) {
            f_PlaySoundEffect(0x82, 0, 0);
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
            goto end;
        }
    }
    idx = 2;
    r = f_ClassifyActiveColliderPartCylinderContact(a, b, P(b, 0xC8));
    if (r < 0) {
        if (!(UH(b, 0x60) & idx)) {
            return;
        }
        idx = 3;
        r = f_ClassifyActiveColliderPartCylinderContact(a, b, P(b, 0xCC));
        if (r < 0) {
            return;
        }
    }
    if (g_SeesawMovementAxis != 0) {
        f_ApplyActiveColliderImpactResponse(a, b, ((T *)b)->parts[idx], 0);
    } else {
        if (a[0x5F] == 0x10) {
            switch ((s32)(a[0x46] >> 1)) {
            case 2:
            case 3:
                if (r == 3) {
                    u8 *p = b + idx * 4;
                    H_f12c(a, 0x2E) = UH(P(p, 0xC0), 0x2C);
                    H_f12c(a, 0x36) = UH(P(p, 0xC0), 0x34);
                    H_f12c(a, 0x32) = UH(a, 0x84) + (UH(P(p, 0xC0), 0x30) + (UH(b, 0x86) - UH(b, 0x84)));
                    break;
                }
            case 0:
            case 1:
                {
                    s32 x = (rcos(H_f12c(q, 8) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
                    s32 z = rsin(H_f12c(q, 8) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80));
                    u8 *p = b + idx * 4;
                    H_f12c(a, 0x2E) = UH(P(p, 0xC0), 0x2C) + x;
                    H_f12c(a, 0x36) = UH(P(p, 0xC0), 0x34) - (z >> 12);
                }
                break;
            }
        } else {
            switch (a[0x46]) {
            case 0:
            case 1:
            case 2:
            case 3:
                r = 1;
                break;
            case 6:
            case 7:
                r = 3;
                break;
            case 8:
                r = 2;
                break;
            }
            switch (r) {
            case 1:
                {
                    s32 d = UH(a, 0x32) - UH(((T *)b)->parts[idx], 0x30);
                    s16 ad;
                    s16 sd;
                    s32 v;
                    sd = d;
                    ad = d;
                    if (sd < 0) {
                        ad = -d;
                    }
                    if (ad < (s16)UH(b, 0x84) >> 2) {
                        b[0x47] = 5;
                    } else if (sd < 0) {
                        b[0x47] = 7;
                    } else {
                        b[0x47] = 6;
                    }
                    b[0x46] = g_ContactAngle >> 4;
                }
                break;
            case 2:
                b[0x47] = 3;
                break;
            case 3:
                b[0x47] = 2;
                break;
            }
            if (a[0x5E] != 0) {
                b[0x47] |= 0x80;
            }
            b[0x2B] = idx;
        }
        f_ApplyActiveColliderImpactResponse(a, b, ((T *)b)->parts[idx], 0x1200);
    }
    f_PlaySoundEffect(0x82, 0, 0);
end:
    g_ActorLoopCount = 0;
}

extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
/* func_80111710, inlined */
static inline void inl_80111710(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;
    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p[0] & 1) && p[2] == 8) {
            f_SnapActorOntoCylinderTop(a, p);
        }
    }
}
/* Resolves one candidate actor against the active A00 collision lists. Type-3 entries use the shared contact
 * helper, type-0 entries test one or two model parts, and type-8 entries receive the secondary collision
 * update. */
void f_ResolveActorAgainstA00CollisionLists(u8 *a) {
    u8 **l = g_ActorListB;
    u8 *p;
    s32 r;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            if (p[2] == 3) {
                f_SnapActorOntoCylinderTop(a, p);
            } else if (p[2] == 0) {
                switch (f_ResolveActorPartCylinderContactClass(a, p, *(s32 *)(p + 0xC8), 0)) {
                case 0:
                    if (*(u16 *)(p + 0x60) & 2) {
                        if (f_ResolveActorPartCylinderContactClass(a, p, *(s32 *)(p + 0xCC), 0) == 2) {
                            goto hit;
                        }
                    }
                    break;
                case 2:
                hit:
                    a[0x5F] = p[0x5E];
                    g_ActorLoopCount = 0;
                    break;
                default:
                    g_ActorLoopCount = 0;
                    break;
                }
            }
        }
    }
    inl_80111710(a);
}

typedef struct { u8 pad[0xC0]; u8 *part[1]; } PairParts;
extern u8 g_ActorLoopCount2;
#define PART_992a(x, i) (((PairParts *)(x))->part[i])
/* Nested actor-pair collision pass over the two prepared A00 actor lists. It dispatches by collision type,
 * including type-0 parts, type-3 actors, compound type-0x10 actors, and Net Bridge contacts. */
void f_ResolveA00ActorPairContacts(void) {
    u8 **la = g_ActorListA;
    u8 **lb;
    u8 *a;
    u8 *b;
    s32 i;
    u8 *p;
    s32 n; s32 m; u8 *c;
    s32 k;
    s32 j;
    u8 *q;
    s32 t;

    g_ActorLoopCount2 = g_ActorListACount;
    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *la++;
        g_ActorLoopCount2--;
        if (a[0] != 2 && !(a[0] & 8)) {
            lb = g_ActorListB;
            for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
                b = *lb++;
                g_ActorLoopCount--;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 0:
                        f_ResolveActorPairType0Contact(a, b);
                        break;
                    case 1:
                        if (f_PushActorOutsidePartCylinder(a, b, M2C_FIELD(b, s32 *, 0xC0)) != 0) {
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 3:
                        m = 0; if (a[2] == 3) { m = 1; } if (f_ResolveActorPairType3Contact(a, b, M2C_FIELD(b, s32 *, 0xC0), m) != 0) {
                            if (a[2] == 3 && b[0x5F] == 1) {
                                a[0] = 3;
                                t = g_ContactAngle;
                                a[4] = 2;
                                a[5] = 0;
                                a[6] = 0;
                                a[0x2B] = t >> 4;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 5:
                        for (j = 0; j < 2; j++) {
                            if (f_ResolveActorPartCylinderContactClass(a, b, PART_992a(b, j), 0) != 0) {
                                g_ActorLoopCount = 0;
                                break;
                            }
                        }
                        break;
                    case 6:
                        f_ResolveActorOnNetBridge(a, b);
                        break;
                    case 16:
                        for (i = 2; i < b[8] - 1; i++) {
                            c = PART_992a(b, i);
                            if (M2C_FIELD(c, s16 *, 0x16) == 2) {
                                break;
                            }
                            if (i == b[8] - 2 && M2C_FIELD(PART_992a(b, b[8] - 1), s16 *, 0x16) == 0) {
                                m = 0; if (a[2] == 3) { m = 1; } if (f_ResolveActorPartCylinderContactClass(a, b, c, m) != 0) {
                                    b[0x29] = 1;
                                    b[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, M2C_FIELD(a, s16 *, 0x56), 1);
                                    break;
                                }
                            } else if (f_PushActorOutsidePartCylinder(a, b, c) != 0) {
                                break;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
}

/* Checks unique pairs in the prepared platform list. Only the supported type-3/type-7 against type-8
 * combinations reach the shared platform-pair contact resolver. */
void f_ResolveA00PlatformPairContacts(void)
{
    u8 **l;
    u8 **m;
    u8 *a;
    u8 *b;

    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorLoopCount2 >= 2) {
        l = g_ActorListA;
        for (g_ActorLoopCount2--; g_ActorLoopCount2 != 0; g_ActorLoopCount2--) {
            a = *l++;
            if (a[0] != 2 && a[0] != 7) {
                g_ActorLoopCount = g_ActorLoopCount2;
                m = l;
                while (g_ActorLoopCount != 0) {
                    b = *m;
                    g_ActorLoopCount--;
                    m++;
                    if (b[0] != 2 && b[0] != 7) {
                        switch (a[2]) {
                        case 3:
                        case 7:
                            if (b[2] == 8) {
                                f_ResolveActorPairCylinderContactClass(a, b, 0);
                            }
                            break;
                        case 8:
                            switch (b[2]) {
                            case 3:
                            case 7:
                                f_ResolveActorPairCylinderContactClass(b, a, 0);
                                break;
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
}

/* f_ResolveTombaGoldenCrabContact, inlined */
static inline void inl_GoldenCrab(u8 *a, u8 *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    s32 v;

    if (r < 0) {
        return;
    }
    g_ActorLoopCount = 0;
    if (g_GameState_u8Array_2[0x175] == 6 && a[0x144] == 1) {
        if (r < 2) {
            f_StartActorImpactOrTombaRebound(b, -0x7FFF, 0x10, 0x20);
            return;
        }
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (a[0] & 6) {
        return;
    }
    if (a[0x144] >= 2) {
        return;
    }
    if (a[0x164] != 0) {
        return;
    }
    if (g_GameState_u8Array_2[0x175] != 6) {
        f_QueueResourceMessage(0x2A, 0x41);
    }
    v = g_ContactAngle;
    a[4] = 2;
    a[5] = 2;
    a[0] = 3;
    a[6] = 0;
    *(s16 *)(a + 0x172) = 0x78;
    a[0x2B] = v >> 4;
}
/* Scans Tomba against special A00 actor types not handled by the normal contact pass. It includes the Golden
 * Crab interaction and custom message, plus type-specific handlers for quest, hazard, and compound actors. */
void f_ResolveTombaQuestAndSpecialContacts(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            if (p[0xC] == 9) {
                if (!(H_f12c(a, 0x17E) & 0x8200)) {
                    f_ResolveTombaPlaneSwitchActorContact(a, p);
                }
            } else {
                switch (p[2]) {
                case 3:
                    f_ResolveTombaSpecialCylinderContact(a, p);
                    break;
                case 7:
                    f_ResolveTombaType7ActorContact(a, p);
                    break;
                case 4:
                    inl_GoldenCrab(a, p);
                    break;
                case 0xF:
                case 0x14:
                case 0x56:
                    f_ResolveTombaConfiguredActorContact(a, p, 0);
                    break;
                case 8:
                    f_ResolveTombaType8ActorContact(a, p);
                    break;
                case 0x13:
                    f_ResolveTombaType13ActorContact(a, p);
                    break;
                case 0x2F:
                    f_ResolveTombaConfiguredActorContact(a, p, 2);
                    break;
                }
            }
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
extern s16 D_1F80018E;
/* f_ResolveTombaPlaneSwitcherCylinderContact, inlined */
static inline void inl_80114F94(u8 *a, u8 *b) {
    b[0x29] = 0;
    if (a[0x16B] != 0) {
        if (D_1F800184_u8Ptr == b) {
            f_ResolveTombaSelectedCompoundContact(a, b, M2C_FIELD(b, u8 **, 0xC4));
        }
        return;
    }
    switch (f_ResolveTombaActorCylinderContact(a, b, M2C_FIELD(b, u8 **, 0xC8))) {
    case 2:
        b[0x29] = 1;
        if (D_1F80018E != 0) {
            D_1F80018E = 0x10;
        }
        break;
    case 0:
        if ((M2C_FIELD(b, u16 *, 0x60) & 2) && f_ResolveTombaActorCylinderContact(a, b, M2C_FIELD(b, u8 **, 0xCC)) == 2) {
            b[0x29] = 0x81;
            if (D_1F80018E != 0) {
                D_1F80018E = 0x20;
            }
        }
        break;
    }
}
/* f_ResolveTombaDualBoxPartContact, inlined */
static inline void inl_80114664(u8 *a, u8 *b) {
    b[0x29] = 0;
    switch (f_ResolveTombaBoxPartContact(a, b, M2C_FIELD(b, u8 **, 0xC4), 1)) {
    case 0:
        break;
    case 2:
        goto hit;
    }
    switch (f_ResolveTombaBoxPartContact(a, b, M2C_FIELD(b, u8 **, 0xC0), 0)) {
    case 0:
        break;
    case 2:
    hit:
        b[0x29] = 1;
        break;
    }
}
/* f_ResolveTombaMultipartActorContact, inlined */
static inline void inl_ResolveTombaMultipartActorContact(u8 *a, PartsOwner *b) {
    s32 i;

    for (i = 2; i < b->pad[8] - 1; i++) {
        if (F16(b->parts[i], 0x16) == 2) {
            return;
        }
        if (i == b->pad[8] - 2 && F16(b->parts[b->pad[8] - 1], 0x16) == 0) {
            if (f_TestActorAgainstPartCylinderOverlap(a, b, b->parts[i]) != 0) {
                b->pad[0x29] = 1;
                b->pad[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x56), 1);
                return;
            }
        } else if (f_ResolveActorAgainstPartCylinderContact(a, b, b->parts[i]) != 0) {
            return;
        }
    }
}
/* Primary Tomba-to-actor collision dispatcher for the prepared active actor list. It routes actor types
 * through ordinary, compound, moving-platform, plane-switch, bridge, and special A00 contact helpers. */
void f_ResolveTombaActorContacts(u8 *a) {
    u8 **p;
    u8 *b;

    p = g_ActorListB;
    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *p;
        g_ActorLoopCount--;
        p++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 0:
                inl_80114F94(a, b);
                break;
            case 1:
                f_ResolveActorAgainstPartCylinderContact(a, b, M2C_FIELD(b, u8 **, 0xC0));
                break;
            case 2:
            case 4:
            case 7:
                f_ResolveTombaRotatedPartContact(a, b, M2C_FIELD(b, u8 **, 0xC0));
                break;
            case 3:
                f_ResolveTombaInteractiveCylinderContact(a, b, M2C_FIELD(b, u8 **, 0xC0));
                break;
            case 5:
                do {
                    do {
                        inl_80114664(a, b);
                    } while (0);
                } while (0);
                break;
            case 6:
                f_ResolveTombaOnNetBridge(a, b);
                break;
            case 8:
                f_ResolveTombaOrientedWallContact(a, b, M2C_FIELD(b, u8 **, 0xC0));
                break;
            case 14:
            case 15:
                f_ArmTombaFacingInteraction44(a, b);
                break;
            case 16:
                inl_ResolveTombaMultipartActorContact(a, (PartsOwner *)b);
                break;
            case 17:
                f_ResolveTombaCircularPartContact(a, b, M2C_FIELD(b, u8 **, 0xC4));
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(a, b);
                break;
            case 18:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 24:
            case 44:
                f_TestAndMarkTombaActorCylinderOverlap(a, b);
                break;
            case 101:
                f_ResolveTombaType65ActorContact(a, b);
                break;
            case 9:
            case 50:
            case 75:
                f_ArmTombaFacingInteraction45(a, b);
                break;
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
/* Walks the linked list at g_ActiveWorldActors and resolves each enabled active collider against the prepared
 * static/platform actor list. Successful blocking contacts stop the current candidate scan. */
void f_ResolveActiveColliderStaticContacts(void) {
    u8 *a;
    u8 *b;
    u8 **lb;

    if (*(s16 *)&g_ActorListACount == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = M2C_FIELD(a, u8 **, 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            lb = g_ActorListA;
            for (g_ActorLoopCount = g_ActorListACount; g_ActorLoopCount != 0;) {
                b = *lb++;
                g_ActorLoopCount--;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 0:
                    case 3:
                        f_ResolveActiveColliderStaticActorContact(a, b, 0);
                        break;
                    case 7:
                        f_ResolveActiveColliderConfiguredStaticContact(a, b, 1);
                        break;
                    case 4:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                        break;
                    case 15:
                    case 47:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    case 19:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            b[0x2B] = 1;
                            b[0x46] = M2C_FIELD(a, u16 *, 0x56) >> 4;
                            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                            g_ActorLoopCount = 0;
                        }
                        break;
                    }
                }
            }
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *part[2]; } ColParts;
#define CPART_225d(x, i) (((ColParts *)(x))->part[i])
/* accessor of the player actor: the address is one loop movable in its callers */
static inline u8 *GetTombaActor(void) {
    return g_Tomba;
}
/* Walks the linked list at g_ActiveWorldActors and dispatches each enabled active collider against the
 * prepared dynamic actor list, applying type-specific impact, sound, state, and compound-part handling. */
void f_ResolveActiveColliderActorContacts(void) {
    u8 *a;
    u8 *b;
    u8 **lb;
    s32 i;
    u8 *c;
    s32 t;

    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = M2C_FIELD(a, u8 **, 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            lb = g_ActorListB;
            for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
                b = *lb++;
                g_ActorLoopCount--;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 0:
                        if (a[2] == 0 || b != M2C_FIELD(GetTombaActor(), u8 **, 0x158)) {
                            f_ResolveActiveColliderType0Contact(a, b);
                        }
                        break;
                    case 1:
                        if (a[2] == 0 || b != M2C_FIELD(GetTombaActor(), u8 **, 0x158)) {
                            f_ResolveActiveColliderPartContact(a, b, CPART_225d(b, 0), 0x1200);
                        }
                        break;
                    case 2:
                    case 4:
                    case 7:
                        f_ResolveActiveColliderRotatedPartContact(a, b, CPART_225d(b, 0));
                        break;
                    case 6:
                        f_CheckNetBridgeImpact(a, b);
                        break;
                    case 17:
                        f_ResolveActiveColliderConfiguredPartContact(a, b, CPART_225d(b, 1), 0x200);
                        break;
                    case 3:
                        if (f_TestActorAgainstPartCylinderBounds(a, b, CPART_225d(b, 0)) != 0) {
                            f_ApplyActiveColliderImpactResponse(a, b, CPART_225d(b, 0), 0x400);
                            t = g_ContactAngle;
                            b[0x2B] = 1;
                            b[0x46] = t >> 4;
                            if (a[0x5E] != 0) {
                                b[0x2B] = 0x81;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 5:
                        f_ResolveActiveColliderCompoundPartContact(a, b);
                        break;
                    case 8:
                        f_ResolveActiveColliderOrientedWallContact(a, b, CPART_225d(b, 0));
                        break;
                    case 16:
                        for (i = 2; i < b[8]; i++) {
                            c = CPART_225d(b, i);
                            if (M2C_FIELD(c, s16 *, 0x16) == 2) {
                                break;
                            }
                            if (f_TestActorAgainstPartCylinderOverlap(a, b, c) != 0) {
                                f_ApplyActiveColliderImpactResponse(a, b, CPART_225d(b, i), 0);
                                f_PlaySoundEffect(0x8D, 0, 0);
                                g_ActorLoopCount = 0;
                                break;
                            }
                        }
                        break;
                    case 12:
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    case 44:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            b[0] = 2;
                            b[4] = 2;
                            b[5] = 0;
                            g_ActorLoopCount = 0;
                        }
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
/* f_ResolveA00ActiveActorCollisionCandidates, inlined */
static inline void inl_ResolveA00ActiveActorCollisionCandidates(void) {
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
            case 7:
                f_ResolveActorAgainstA00CollisionLists(a);
                break;
            }
        }
    }
}
/* Top-level shared A00 collision pass. It selects Tomba contact dispatch according to equipped state,
 * resolves active colliders, processes environment candidates, actor pairs, platform pairs, and final Tomba
 * support contact. */
void f_UpdateA00CollisionInteractions(void) {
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
        f_ResolveTombaQuestAndSpecialContacts(g);
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            f_ResolveTombaActorContacts(g);
        }
    case 0:
    case 6:
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    f_ResolveActiveColliderStaticContacts();
    f_ResolveActiveColliderActorContacts();
    inl_ResolveA00ActiveActorCollisionCandidates();
    f_ResolveA00ActorPairContacts();
    f_ResolveA00PlatformPairContacts();
    f_EnforceA00TombaBoundsAndInteriorExit(g);
}

/* f_ResolveTombaPrimaryCircularSupportContact, inlined */
static inline void inl_PrimaryCircularSupportContact(u8 *a, u8 *b) {
    s16 t;

    if (f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC0)) != 0) {
        b[0x29] = 1;
        t = M2C_FIELD(b, s16 *, 0x80) + M2C_FIELD(a, s16 *, 0x80);
        a[0x164] = 1;
        a[0x15C] = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        M2C_FIELD(a, s16 *, 0x152) = t - 0xC;
    }
}
/* f_ResolveTombaDualCircularSupportContact, inlined */
static inline void inl_DualCircularSupportContact(u8 *a, u8 *b) {
    if (f_CheckTombaCircularPlatformContact(a, b, M2C_FIELD(b, u8 **, 0xC8)) != 0) {
        D_1F800080_u8Ptr = b;
        a[0x15C] = 0;
        a[0x164] = 1;
        b[0x29] = 1;
    } else if ((M2C_FIELD(b, u16 *, 0x60) & 2) && f_CheckTombaCircularPlatformContact(a, b, M2C_FIELD(b, u8 **, 0xCC)) != 0) {
        D_1F800080_u8Ptr = b;
        a[0x15C] = 1;
        a[0x164] = 1;
        b[0x29] = 0x81;
    }
}
/* f_ResolveTombaSecondaryPartSideContact, inlined */
static inline void inl_SecondaryPartSideContact(u8 *a, u8 *b) {
    u16 t, u;

    if (f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC4)) != 0 && a[0x147] == 0) {
        if (M2C_FIELD(M2C_FIELD(b, u8 **, 0xC4), s32 *, 0x2C) - M2C_FIELD(b, s16 *, 0x80) >= M2C_FIELD(a, s16 *, 0x2E)) {
            M2C_FIELD(a, s16 *, 0x156) = 20;
            t = M2C_FIELD(b, u16 *, 0x80);
            u = M2C_FIELD(a, u16 *, 0x80);
            a[0x164] = 2;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            M2C_FIELD(a, s16 *, 0x152) = -(t + u);
        }
    }
}
/* f_ResolveTombaRotatedCircularSupportContact, inlined */
static inline void inl_RotatedCircularSupportContact(u8 *a, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(a, b, *(void **)(b + 0xC0)) != 0) {
        a[0x164] = 3;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}
/* f_ResolveTombaMultipartSupportContact, inlined */
static inline s32 inl_MultipartSupportContact(u8 *a, u8 *b) {
    s32 i;

    for (i = 2; i < b[8] - 1; i++) {
        if (*(s16 *)(((u8 **)(b + 0xC0))[i] + 0x16) > 0) {
            return 0;
        }
        if (f_TestTombaSupportPointAgainstPartBounds(a, b, ((u8 **)(b + 0xC0))[i]) != 0) {
            a[0x164] = 5;
            a[0x15C] = 1;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            return 1;
        }
    }
    return 0;
}
/* f_ResolveTombaSecondaryCircularSupportContact, inlined */
static inline void inl_SecondaryCircularSupportContact(u8 *a, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC4)) != 0) {
        b[0x29] = 1;
        a[0x164] = 3;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}
/* Scans the prepared dynamic actor list for a platform or compound part supporting/overlapping Tomba. It
 * records the actor, contact part, correction offsets and contact-state code, then stops on the first
 * accepted support. */
u8 *f_FindTombaSupportActor(u8 *a)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;

    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0:
                inl_DualCircularSupportContact(a, p);
                break;
            case 1:
                inl_PrimaryCircularSupportContact(a, p);
                break;
            case 2:
            case 4:
            case 7:
                inl_RotatedCircularSupportContact(a, p);
                break;
            case 0x11:
                inl_SecondaryCircularSupportContact(a, p);
                break;
            case 5:
                inl_SecondaryPartSideContact(a, p);
                break;
            case 8:
                f_ResolveTombaOrientedPlatformContact(a, p, M2C_FIELD(p, u8 **, 0xC0));
                break;
            case 0x10:
                inl_MultipartSupportContact(a, p);
                break;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern s8 g_TombaSupportTransitionClass_s8Array[];
void func_801140D0(void *arg0) {
    if ((M2C_FIELD(arg0, u8 *, 0x181) == 0) && ((M2C_FIELD(arg0, u8 *, 0x146) != 4) || (*((u8 *)g_TombaSupportTransitionClass_s8Array) == 0))) {
        M2C_FIELD(arg0, s16 *, 0x6A) = 0;
        if (M2C_FIELD(arg0, u8 *, 5) == 6) {
            M2C_FIELD(arg0, u8 *, 5) = 0x32U;
            M2C_FIELD(arg0, u8 *, 0x149) = (u8) ((M2C_FIELD(arg0, u8 *, 0x149) & 1) | 2);
        } else {
            M2C_FIELD(arg0, u8 *, 5) = 0x1DU;
            M2C_FIELD(arg0, s8 *, 6) = 0;
        }
        M2C_FIELD(arg0, s8 *, 4) = 1;
        M2C_FIELD(arg0, s8 *, 7) = 0;
        if (M2C_FIELD(arg0, u8 *, 0x144) == 1) {
            M2C_FIELD(arg0, u8 *, 0x144) = 0U;
        }
    }
}

extern u8 g_InteriorTransition;
extern u8 D_8014A258[];
/* Tests Tomba against the actor's primary circular support part. On contact it records support class 1, part
 * index 0, radial offset, and the accepted actor. */
void f_ResolveTombaPrimaryCircularSupportContact(u8 *a, u8 *b) {
    s16 t;

    if (f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC0)) != 0) {
        b[0x29] = 1;
        t = M2C_FIELD(b, s16 *, 0x80) + M2C_FIELD(a, s16 *, 0x80);
        a[0x164] = 1;
        a[0x15C] = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        M2C_FIELD(a, s16 *, 0x152) = t - 0xC;
    }
}

extern s16 g_ContactAngle_s16;
/* Scans active actors for contact with the Rare Fish pickup and records the collision side in pickup+0x2B. */
void f_ResolveRareFishCollision(u8 *a) {
    u8 *p;
    s32 r;

    for (p = g_ActiveWorldActors; p != NULL; p = M2C_FIELD(p, u8 **, 0x24)) {
        if ((p[0] & 1) && p[0x2B] == 0) {
            if (f_TestActorCylinderOverlap(p, a) != 0) {
                if (f_TestWrappedAngleSide(0, g_ContactAngle_s16, 0) != 0) {
                    a[0x2B] = 4;
                } else {
                    a[0x2B] = 2;
                }
                f_ApplyActiveColliderImpactResponse(p, a, 0, 0);
                r = 1;
            } else {
                r = 0;
            }
            if (r != 0) {
                break;
            }
        }
    }
}

/* Tests the primary and optional secondary circular support parts. It records the selected part index and
 * marks the actor with contact flag 1 or 0x81. */
void f_ResolveTombaDualCircularSupportContact(u8 *a, u8 *b) {
    if (f_CheckTombaCircularPlatformContact(a, b, M2C_FIELD(b, u8 **, 0xC8)) != 0) {
        D_1F800080_u8Ptr = b;
        a[0x15C] = 0;
        a[0x164] = 1;
        b[0x29] = 1;
    } else if ((M2C_FIELD(b, u16 *, 0x60) & 2) && f_CheckTombaCircularPlatformContact(a, b, M2C_FIELD(b, u8 **, 0xCC)) != 0) {
        D_1F800080_u8Ptr = b;
        a[0x15C] = 1;
        a[0x164] = 1;
        b[0x29] = 0x81;
    }
}

/* Uses a resident special-contact test, then records support class 1, an actor-variant vertical offset,
 * radial offset, and the accepted actor. The resident solver's exact shape is unresolved. */
void f_ResolveTombaSpecialSupportContact(u8 *a, u8 *b) {
    if (f_TestTombaSupportPointAgainstActorBounds(a, b) != 0) {
        if (b[3] == 1) {
            M2C_FIELD(a, s16 *, 0x156) = -0x58;
        } else {
            M2C_FIELD(a, s16 *, 0x156) = -0x1E;
        }
        M2C_FIELD(a, s16 *, 0x152) = M2C_FIELD(b, u16 *, 0x80) + M2C_FIELD(a, u16 *, 0x80) - 12;
        b[0x5E] = 1;
        a[0x164] = 1;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}

typedef struct { u8 pad[0x60]; s32 unk60; s32 unk64; } AreaStateF58;
extern s8 *g_FileTable[];
extern u8 D_8014C0BC[];
extern u8 D_8014DE54[];
/* Runs the resident basic actor-overlap test for an active collider. A hit records contact class 1, copies
 * collider facing to the actor, applies the shared impact response, and stops the scan. */
void f_ResolveActiveColliderBasicActorContact(u8 *a, u8 *b) {
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        b[0x2B] = 1;
        b[0x46] = M2C_FIELD(a, u16 *, 0x56) >> 4;
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        g_ActorLoopCount = 0;
    }
}

extern u8 D_800BF9E5_u8;
/* Handles Tomba contact with the Golden Crab actor. Completed progress bounces the actor; otherwise valid
 * contact shows message 0x2A and starts Tomba's timed grabbed/damage state. */
void f_ResolveTombaGoldenCrabContact(u8 *a, u8 *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    s32 v;

    if (r < 0) {
        return;
    }
    g_ActorLoopCount = 0;
    if (D_800BF9E5_u8 == 6 && a[0x144] == 1) {
        if (r < 2) {
            f_StartActorImpactOrTombaRebound(b, -0x7FFF, 0x10, 0x20);
            return;
        }
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (a[0] & 6) {
        return;
    }
    if (a[0x144] >= 2) {
        return;
    }
    if (a[0x164] != 0) {
        return;
    }
    if (D_800BF9E5_u8 != 6) {
        f_QueueResourceMessage(0x2A, 0x41);
    }
    v = g_ContactAngle;
    a[4] = 2;
    a[5] = 2;
    a[0] = 3;
    a[6] = 0;
    *(s16 *)(a + 0x172) = 0x78;
    a[0x2B] = v >> 4;
}

/* Thin callback adapter that resolves Tomba against the actor's primary rotated cylindrical part. */
s32 f_ResolveTombaRotatedPartContactAdapter(s32 arg0, s32 arg1) {
    return f_ResolveTombaRotatedPartContact(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

/* Walks the interior parts of a multipart actor. Ordinary parts use the resident Tomba-part solver; the final
 * enabled part uses the basic overlap test and records contact side. */
void f_ResolveTombaMultipartActorContact(u8 *a, PartsOwner *b) {
    s32 i;

    for (i = 2; i < b->pad[8] - 1; i++) {
        if (F16(b->parts[i], 0x16) == 2) {
            return;
        }
        if (i == b->pad[8] - 2 && F16(b->parts[b->pad[8] - 1], 0x16) == 0) {
            if (f_TestActorAgainstPartCylinderOverlap(a, b, b->parts[i]) != 0) {
                b->pad[0x29] = 1;
                b->pad[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x56), 1);
                return;
            }
        } else if (f_ResolveActorAgainstPartCylinderContact(a, b, b->parts[i]) != 0) {
            return;
        }
    }
}

/* Thin callback adapter that resolves Tomba against the actor's primary centered circular part. */
s32 f_ResolveTombaCircularPartContactAdapter(s32 arg0, s32 arg1) {
    return f_ResolveTombaCircularPartContact(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC4));
}

/* Tests two actor box parts with opposite correction preference. An underside-class contact marks the actor
 * as contacted. */
void f_ResolveTombaDualBoxPartContact(u8 *a, u8 *b) {

    b[0x29] = 0;
    switch (f_ResolveTombaBoxPartContact(a, b, M2C_FIELD(b, u8 **, 0xC4), 1)) {
    case 0:
        break;
    case 2:
        goto hit;
    }
    switch (f_ResolveTombaBoxPartContact(a, b, M2C_FIELD(b, u8 **, 0xC0), 0)) {
    case 0:
        break;
    case 2:
    hit:
        b[0x29] = 1;
        break;
    }
}

/* Tests an active collider against each enabled part of a multipart actor. The first hit applies impact,
 * plays sound 0x8D, and stops the current candidate scan. */
void f_ResolveActiveColliderMultipartActorContact(u8 *a, u8 *b) {
    s32 i;

    for (i = 2; i < b[8]; i++) {
        if (F16(((u8 **)(b + 0xC0))[i], 0x16) == 2) {
            return;
        }
        if (f_TestActorAgainstPartCylinderOverlap(a, b, ((u8 **)(b + 0xC0))[i]) != 0) {
            f_ApplyActiveColliderImpactResponse(a, b, ((u8 **)(b + 0xC0))[i], 0);
            f_PlaySoundEffect(0x8D, 0, 0);
            g_ActorLoopCount = 0;
            return;
        }
    }
}

extern s8 g_ActorLoopCount_u8[];
/* Runs the resident basic overlap test, applies the shared impact response with no explicit part, and stops
 * the candidate scan. */
void f_ResolveActiveColliderBasicContact(s32 arg0, M2C_UNK arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        f_ApplyActiveColliderImpactResponse(arg0, arg1, 0, 0);
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

/* Tests the actor's secondary support part and accepts only contact from its negative horizontal side. It
 * records support class 2 and the corresponding negative radial offset. */
void f_ResolveTombaSecondaryPartSideContact(u8 *a, u8 *b) {
    u16 t, u;

    if (f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC4)) != 0 && a[0x147] == 0) {
        if (M2C_FIELD(M2C_FIELD(b, u8 **, 0xC4), s32 *, 0x2C) - M2C_FIELD(b, s16 *, 0x80) >= M2C_FIELD(a, s16 *, 0x2E)) {
            M2C_FIELD(a, s16 *, 0x156) = 20;
            t = M2C_FIELD(b, u16 *, 0x80);
            u = M2C_FIELD(a, u16 *, 0x80);
            a[0x164] = 2;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            M2C_FIELD(a, s16 *, 0x152) = -(t + u);
        }
    }
}

extern void *D_1F800080;
/* Tests the actor's primary rotated circular part and records support class 3 and the accepted actor on
 * contact. */
void f_ResolveTombaRotatedCircularSupportContact(u8 *a, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(a, b, *(void **)(b + 0xC0)) != 0) {
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

/* Scans the enabled interior parts of a multipart actor for Tomba support. It records support class 5 and
 * part index 1, returning one on the first accepted part. */
s32 f_ResolveTombaMultipartSupportContact(u8 *a, u8 *b) {
    s32 i;

    for (i = 2; i < b[8] - 1; i++) {
        if (*(s16 *)(((u8 **)(b + 0xC0))[i] + 0x16) > 0) {
            return 0;
        }
        if (f_TestTombaSupportPointAgainstPartBounds(a, b, ((u8 **)(b + 0xC0))[i]) != 0) {
            a[0x164] = 5;
            a[0x15C] = 1;
            D_1F800080_s32 = (s32)b;
            g_ActorLoopCount = 0;
            return 1;
        }
    }
    return 0;
}

extern void *D_1F800080;
extern u8 g_ActorLoopCount;
/* Tests Tomba against the actor's secondary circular support part. A hit marks the actor and records support
 * class 3. */
void f_ResolveTombaSecondaryCircularSupportContact(u8 *a, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC4)) != 0) {
        b[0x29] = 1;
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

/* Walks a multipart target for actor-pair collision. Ordinary parts use the resident pair solver; the final
 * enabled part uses the type-3 solver and records target contact side. */
void f_ResolveActorPairMultipartContact(u8 *a, PartsOwner *b) {
    s32 i;

    for (i = 2; i < b->pad[8] - 1; i++) {
        if (F16(b->parts[i], 0x16) == 2) {
            return;
        }
        if (i == b->pad[8] - 2 && F16(b->parts[b->pad[8] - 1], 0x16) == 0) {
            if (f_ResolveActorPartCylinderContactClass(a, b, b->parts[i], a[2] == 3) != 0) {
                b->pad[0x29] = 1;
                b->pad[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x56), 1);
                return;
            }
        } else if (f_PushActorOutsidePartCylinder(a, b, b->parts[i]) != 0) {
            return;
        }
    }
}

/* Tests a moving actor against the target's primary and optional secondary parts. A top-contact class copies
 * the target's surface state to the moving actor and stops the scan. */
void f_ResolveActorPairDualPartTopContact(u8 *a, u8 *b) {
    s32 r = f_ResolveActorPartCylinderContactClass(a, b, M2C_FIELD(b, u8 **, 0xC8), 0);

    if (r != 0) {
        if (r == 2) {
            a[0x5F] = b[0x5E];
        }
        g_ActorLoopCount = 0;
    } else if (M2C_FIELD(b, u16 *, 0x60) & 2) {
        if (f_ResolveActorPartCylinderContactClass(a, b, M2C_FIELD(b, u8 **, 0xCC), 0) == 2) {
            a[0x5F] = b[0x5E];
            g_ActorLoopCount = 0;
        }
    }
}

extern u8 *D_8014C804_u8Ptr;
extern u16 D_8014C800;
/* Thin actor-pair callback that tests the target's primary part and stops the candidate scan on contact. */
void f_ResolveActorPairPrimaryPartContact(u8 *a, u8 *b) {
    if (f_PushActorOutsidePartCylinder(a, b, M2C_FIELD(b, u8 **, 0xC0)) != 0) {
        g_ActorLoopCount = 0;
    }
}

/* Uses the type-3 cylindrical pair solver. Supported moving actors enter their contact-reaction lifecycle
 * facing the target, then the candidate scan stops. */
void f_ResolveActorPairInteractiveCylinderContact(u8 *a, u8 *b) {
    s32 k = 3;

    if (f_ResolveActorPairType3Contact(a, b, M2C_FIELD(b, u8 **, 0xC0), a[2] == k) != 0) {
        if (a[2] == k && b[0x5F] == 1) {
            a[0] = k;
            a[0x2B] = g_ContactAngle >> 4;
            a[4] = 2;
            a[5] = 0;
            a[6] = 0;
        }
        g_ActorLoopCount = 0;
    }
}

void func_80114C5C(u8 *a, s32 b) {
    if (b == 0) {
        g_AreaSection = 0;
        return;
    }
    if (a[0x2A] >= 0x16 && a[0x2A] < 0x19) {
        g_AreaSection = 8;
        return;
    }
    if (a[0x2A] == 0x22) {
        if (M2C_FIELD(a, s16 *, 0x2E) >= 0x4753) {
            g_AreaSection = 3;
            return;
        }
        g_AreaSection = 2;
    }
}

extern s8 D_800BF9E5;
void func_80114CD0(u8 *a) {
    AreaState808_E *g = &g_SceneState_AreaState808_E;

    if (g->unkE != 0 && g->unkF == 2 && M2C_FIELD(a, s16 *, 0x32) < -0xE74 && M2C_FIELD(a, s16 *, 0x36) < 0x1451) {
        g_ScriptedInteractionMode = 2;
        g->unk7 = 2;
        g->unk31 = 1;
        g->unk32 = 0x100;
        g_GameplayPhase = 1;
    }
}

/* Clamps Tomba's vertical position to the active A00 floor limit when not exempted by movement flags.
 * Interior 2 additionally enforces the windmill-axis lower bound before ground resolution. */
void f_ClampA00TombaToInteriorFloor(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u16 lim = M2C_FIELD(g, u16 *, 0xA);

    switch (g[0xF]) {
    case 2:
        if (g_SeesawMovementAxis != 8) {
            break;
        }
        if (M2C_FIELD(a, s16 *, 0x36) < 0x1A05) {
            M2C_FIELD(a, s16 *, 0x36) = 0x1A04;
        }
    case 0:
    case 1:
        if (!(a[0x145] & 1) && M2C_FIELD(a, s16 *, 0x32) >= (s16)lim - M2C_FIELD(a, s16 *, 0x62)) {
            M2C_FIELD(a, s16 *, 0x32) = lim - M2C_FIELD(a, u16 *, 0x62);
            f_ApplyTombaSupportedContactState(a);
        }
        break;
    }
}

/* Runs the resident basic actor-overlap test, records target contact class 2 or 4 from the current contact
 * angle, applies impact, and returns one on contact. */
s32 f_ResolveActorPairDirectionalContact(u8 *a, u8 *b) {
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (f_TestWrappedAngleSide(0, g_ContactAngle_s16, 0) != 0) {
            b[0x2B] = 4;
        } else {
            b[0x2B] = 2;
        }
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        return 1;
    }
    return 0;
}

/* Starts actor lifecycle state 2 after basic contact with Tomba, unless Tomba is already in matching
 * support-class-5 contact with the same actor variant. */
void f_StartActorContactReactionAgainstTomba(u8 *a, u8 *b) {
    if (a[0x164] != 5 || a[0x147] != b[0x47]) {
        if (f_TestActorCylinderOverlap(a, b) != 0) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 0;
            b[6] = 0;
        }
    }
}

/* Tests a moving actor against two consecutive target part pointers with the resident actor-pair solver and
 * stops on the first hit. */
void f_ResolveActorPairDualPartContact(u8 *a, u8 *b) {
    s32 i;

    for (i = 0; i < 2; i++) {
        if (f_ResolveActorPartCylinderContactClass(a, b, ((u8 **)(b + 0xC0))[i], 0) != 0) {
            g_ActorLoopCount = 0;
            return;
        }
    }
}

extern s8 g_ActorLoopCount_u8[];
/* Runs the resident basic overlap test and starts the target actor's lifecycle state 2 on contact, then stops
 * the candidate scan. */
void f_StartTargetActorOnBasicContact(s32 arg0, void *arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        M2C_FIELD(arg1, s8 *, 0) = 2;
        M2C_FIELD(arg1, s8 *, 4) = 2;
        M2C_FIELD(arg1, s8 *, 5) = 0;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

/* Resolves Tomba against the primary and optional secondary cylinder of a plane-switch actor. It records
 * front/back contact flags and arms plane-switch state 0x10 or 0x20. */
void f_ResolveTombaPlaneSwitcherCylinderContact(u8 *a, u8 *b) {
    b[0x29] = 0;
    if (a[0x16B] != 0) {
        if (D_1F800184_u8Ptr == b) {
            f_ResolveTombaSelectedCompoundContact(a, b, M2C_FIELD(b, u8 **, 0xC4));
        }
        return;
    }
    switch (f_ResolveTombaActorCylinderContact(a, b, M2C_FIELD(b, u8 **, 0xC8))) {
    case 2:
        b[0x29] = 1;
        if (D_1F80018E != 0) {
            D_1F80018E = 0x10;
        }
        break;
    case 0:
        if ((M2C_FIELD(b, u16 *, 0x60) & 2) && f_ResolveTombaActorCylinderContact(a, b, M2C_FIELD(b, u8 **, 0xCC)) == 2) {
            b[0x29] = 0x81;
            if (D_1F80018E != 0) {
                D_1F80018E = 0x20;
            }
        }
        break;
    }
}

/* Thin callback adapter that passes the actor's primary part to a resident Tomba-contact solver whose exact
 * shape remains unnamed. */
s32 f_ResolveTombaPrimaryPartContactAdapter(s32 arg0, s32 arg1) {
    return f_ResolveActorAgainstPartCylinderContact(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

/* Thin callback adapter for the actor's primary interactive cylinder. */
s32 f_ResolveTombaInteractiveCylinderContactAdapter(s32 arg0, s32 arg1) {
    return f_ResolveTombaInteractiveCylinderContact(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

/* Tests broad radial and projected vertical proximity to a reference part. An accepted idle target receives
 * contact state 4 and a signed turn impulse; returns one when within the broad volume. */
s32 f_ApplyA00ActorPairProximityTurn(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz;
    s16 y;
    s32 t;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > H_f12c(a, 0x80) + 0x244) {
        return 0;
    }
    y = U(c, 0x30) - ((rsin(H_f12c(c, 8)) * dz) >> 12) - (U(a, 0x84) + 0x50);
    if (H_f12c(a, 0x32) < y) {
        return 0;
    }
    if (H_f12c(b, 0x78) != 0) {
        return 1;
    }
    b[0x29] = 4;
    t = 0x800;
    if (a[0x5E] != 0) {
        t = 0x1200;
    }
    if (dz > 0) {
        H_f12c(b, 0x48) = -t;
    } else {
        H_f12c(b, 0x48) = t;
    }
    return 1;
}

/* Tests the target's primary part with the resident impact solver. On contact it applies impact, records
 * target facing and front/back contact class, and stops the candidate scan. */
void f_ResolveActorPairImpactContact(u8 *a, u8 *b)
{
    s32 v;

    if (f_TestActorAgainstPartCylinderBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        f_ApplyActiveColliderImpactResponse(a, b, *(void **)(b + 0xC0), 0x400);
        v = g_ContactAngle;
        b[0x2B] = 1;
        b[0x46] = v >> 4;
        if (a[0x5E] != 0) {
            b[0x2B] = 0x81;
        }
        g_ActorLoopCount = 0;
    }
}

/* Walks the prepared active-actor candidate array and forwards eligible type 0, selected type 1, type 4, and
 * type 7 actors to the shared A00 collision-list resolver. */
void f_ResolveA00ActiveActorCollisionCandidates(void) {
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
            case 7:
                f_ResolveActorAgainstA00CollisionLists(a);
                break;
            }
        }
    }
}

void func_8011534C(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
    s32 x, y;
    u16 n;

    switch (a[0]) {
    case 0:
        a[0] = 1;
        a[3] = 0;
        *(u16 *)(a + 4) = *(u16 *)(p + 0);
        *(u16 *)(a + 6) = *(u16 *)(p + 2);
        *(u16 *)(a + 8) = *(u16 *)(p + 4);
        *(u16 *)(a + 0xA) = *(u16 *)(p + 6);
        *(u16 *)(a + 0xC) = *(u16 *)(p + 8);
        *(u16 *)(a + 0xE) = *(u16 *)(p + 0xA);
        a[0x10] = p[0xC];
        a[0x11] = p[0xD];
        {
            u16 l1 = *(u16 *)(p + 0xE);
            u16 l0 = *(u16 *)(p + 0x10);
        *(u16 *)(a + 0x2C) = 0x900;
        *(u16 *)(a + 0x2E) = 0x8E8;
        {
            u8 *b0 = p + 0x14;
            u8 *b1 = b0 + l0;
            u8 *b2 = b1 + l1;
        *(u8 **)(a + 0x1C) = b2;
        *(u8 **)(a + 0x18) = b0;
        *(u8 **)(a + 0x14) = b1;
        }
        }
        *(u8 **)(a + 0x34) = *(u8 **)(a + 0x1C);
        *(u16 *)(a + 0x30) = (*(u16 *)(a + 0x2C) * a[0x10]) / 144;
        *(u16 *)(a + 0x32) = (*(u16 *)(a + 0x2E) * a[0x11]) / 144;
        a[0x38] = 1;
        break;
    case 2: break;
    case 1:
        { s32 k = g_CameraYaw; u16 w = *(u16 *)(a + 0x2C); x = ((w + 0x140) >> 1) - ((k * w) >> 12); }
        while (x < 0) {
            x += *(u16 *)(a + 0x30);
        }
        while (x >= *(u16 *)(a + 0x30)) {
            x -= *(u16 *)(a + 0x30);
        }
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 - 0x20;
        while (y < 0) {
            y += *(u16 *)(a + 0x32);
        }
        while (y >= *(u16 *)(a + 0x32)) {
            y -= *(u16 *)(a + 0x32);
        }
        if (--*(s8 *)(a + 0x38) <= 0) {
            a[3] = 1;
        }
        *(s16 *)(a + 0x28) = x;
        *(s16 *)(a + 0x2A) = y;
        break;
    }
}

extern u32 *g_RenderOrderingTables_u32Ptr;
typedef struct {
    u32 tag;
    u32 rgbc;
    u32 xy;
    u16 uv;
    u16 clut;
} T2Sprt16;
extern T2Sprt16 *g_UiPrimitiveCursor_T2Sprt16Ptr;
/* Draws a screen-filling 16x16 tile layer with wrapping horizontal and vertical scroll. Each map entry
 * supplies texture-page, CLUT, and UV fields for a submitted sprite primitive. */
void f_DrawA00WrappedTilemapLayer(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U(a, 0x28);
    u16 sy = U(a, 0x2A);
    s16 x0 = sx - 160;
    s16 y0 = sy - 120;
    s16 row, col, x, y, c;
    T2Sprt16 *p, *start, *last, *q;
    u16 t;
    u16 k;
    s32 yy;

    last = NULL;

    row = y0 >> 4;
    if (row < 0) {
        do {
            row += a[0x11];
        } while (row < 0);
    }
    while (row >= a[0x11]) {
        row -= a[0x11];
    }
    sx = -sx + 0x98;
    sy = -sy + 0x70;
    row *= w2;
    col = x0 >> 4;
    if (col < 0) {
        do {
            col += a[0x10];
        } while (col < 0);
    }
    while (col >= a[0x10]) {
        col -= a[0x10];
    }
    col <<= 1;
    p = g_UiPrimitiveCursor_T2Sprt16Ptr;
    start = p;
    for (y = y0; y < y0 + 0x100; y += 16) {
        c = col;
        yy = (y & 0xFFF0) + (s16)sy;
        for (x = x0; x < x0 + 0x160;) {
            t = *(u16 *)(*(u8 **)(a + 0x14) + (row + c));
            c += 2;
            last = p;
            if (c >= w2) {
                c = 0;
            }
            p->xy = (((x & 0xFFF0) + (s16)sx) & 0xFFFF) | (yy << 16);
            p->uv = ((t << 4) & 0xF0) | (((t & 0xF0) + 8) << 8);
            k = U(a, 6);
            p->rgbc = 0x7D808080;
            ((u8 *)p)[3] = 3;
            ((u8 *)p)[7] = 0x7C;
            p->clut = k + ((t & 0xF00) >> 2);
            p++;
            x += 16;
            last->tag = (u32)p | 0x03000000;
        }
        row += w2;
        if (row >= size) {
            row -= size;
        }
    }
    last->tag = (last->tag & 0xFF000000) | g_RenderOrderingTables_u32Ptr[0x7FF];
    SetDrawMode(p, 0, 0, U(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    q = p;
    p = (T2Sprt16 *)((u32 *)p + 3);
    *(T2Sprt16 **)&g_RenderOrderingTables_u32Ptr[0x7FF] = q;
    g_UiPrimitiveCursor_T2Sprt16Ptr = p;
}

typedef struct { s16 k, kind, arg; u16 x, y, z; } SpawnRow58e0;
extern SpawnRow58e0 D_80146F0C[];
extern u8 D_800BF9E0;
u8 *f_SpawnTransientEffect();
/* Scene callback that advances a Kainen-house placement table until progress 0x1C, then periodically emits
 * randomized particles while the damaged-house state remains active. */
void f_UpdateKainenHouseSceneSpawner(u8 *a)
{
    s32 vec[4];
    s32 i;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (D_800BF9E0 >= 0x1C) {
            a[4] = 3;
            break;
        }
        for (i = 0; D_80146F0C[i].k >= 0; i++) {
            if (D_80146F0C[i].k == a[5]) {
                ((s16 *)vec)[1] = D_80146F0C[i].x;
                ((s16 *)vec)[3] = D_80146F0C[i].y;
                ((s16 *)vec)[5] = D_80146F0C[i].z;
                p = f_SpawnTransientEffectAtFixedPosition(D_80146F0C[i].kind, vec, D_80146F0C[i].arg);
                if (p != NULL) {
                    if (D_80146F0C[i].kind == 0x100) {
                        p[3] = i;
                    } else if (D_80146F0C[i].arg & 1) {
                        p[3] = 1;
                    } else {
                        p[3] = 0;
                    }
                }
            }
        }
        if (a[5] >= 0x1E) {
            p = f_SpawnTransientEffect(0x106, -0xB);
            p[3] = 1;
            p = f_SpawnTransientEffect(0x106, -0xA);
            p[3] = 2;
            p = f_SpawnTransientEffect(0x106, -0x1F);
            p[3] = 3;
            p = f_SpawnTransientEffect(0x106, -0x1E);
            p[3] = 4;
            p = f_SpawnTransientEffect(0x106, -0x1E);
            p[3] = 5;
            p = f_SpawnTransientEffect(0x106, -0x1E);
            p[3] = 6;
            a[4] = 1;
            H_f12c(a, 0xA) = 5;
        }
        a[5]++;
        break;
    case 1:
        if (D_800BF9E0 >= 0x10) {
            a[4] = 3;
            break;
        }
        if (g_InsideWeaponlessInterior != 0) {
            break;
        }
        if (g_SeesawMovementAxis == 1) {
            break;
        }
        H_f12c(a, 0xA)--;
        if (H_f12c(a, 0xA) != 0) {
            break;
        }
        ((s16 *)vec)[1] = (rand() & 0x7F) + 0x2731;
        ((s16 *)vec)[3] = -0x831 - (rand() & 0x7F);
        ((s16 *)vec)[5] = 0x17C3 - (rand() & 0x7F);
        f_SpawnTransientEffectAtFixedPosition(0x101, vec, -0x14);
        H_f12c(a, 0xA) = (rand() & 7) + 2;
        break;
    case 2:
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

typedef struct { s16 x, y, w, h; } ClutRect;
typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;

extern ClutCycle D_80147D84[];
extern s8 D_8014C4F0[];
extern u8 g_TimeStopped;
/* Initializes or advances twelve Fishermen's Town animated-texture streams. Each stream decodes a compact
 * frame/delay sequence and uploads the selected 0x20-byte frame through the shared texture update helper. */
void f_UpdateFishermensTownAnimatedTextures(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 11;
        p = &D_8014C4F0[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    e = D_80147D84;
    for (i = 0; i < 12; i++, e++) {
        if (--D_8014C4F0[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_8014C4F0[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

extern u8 g_SceneState_u8Array_6[];
extern u8 *g_FishermensTownPlacementTablesByScene[];
static inline u8 *GS00(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB00(void)
{
    return g_SceneState_u8Array_6;
}
/* Walks the selected Fishermen's Town 16-byte placement table, applies scene/progression gates, allocates
 * enabled actors, copies subtype and position fields, and installs record +0x0C as actor lifecycle callback
 * +0x1C. Optionally stores spawned actor pointers on the scene controller. */
void f_SpawnFishermensTownActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    H_f12c(a, 8) = 0;
    e = g_FishermensTownPlacementTablesByScene[mode];
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (mode != 0 && H_f12c(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
            U(GB00(), 8) = U(e, 4);
            U(GB00(), 0xA) = U(e, 6);
            U(GB00(), 0xC) = U(e, 8);
            break;
        case 2:
            if (GS00()[0x2C] == 2) {
                break;
            }
            goto next;
        case 5:
            if (GS00()[0x4C] == 0xFF) {
                goto next;
            }
            if ((GS00()[0x173] >> (e[3] - 3)) & 1) {
                break;
            }
            goto next;
        case 6:
            if (e[3] == 0 && GS00()[0x17F] != 0) {
                goto next;
            }
            if (e[3] == 1 && GS00()[0x17F] != 1) {
                goto next;
            }
            break;
        case 7:
            switch (e[3]) {
            case 0 ... 1:
                if (GS00()[0x175] < 2) {
                    goto next;
                }
                if ((GS00()[0x173] >> e[3]) & 1) {
                    goto next;
                }
                break;
            case 20:
                if (GS00()[0x170] < 0x11) {
                    goto spawn;
                }
                goto next;
            }
            break;
        case 8:
            if ((GS00()[0x16F] & 0x30) == 0x10) {
                break;
            }
            goto next;
        case 9:
            if (GS00()[0x268] != 0) {
                break;
            }
            goto next;
        case 11:
            if (GS00()[0x175] == 4) {
                break;
            }
            goto next;
        case 13:
            if (GS00()[0x175] == 2) {
                break;
            }
            goto next;
        case 14:
            switch (e[3]) {
            case 0:
                if (GS00()[0x48] != 0xFF) {
                    break;
                }
                goto next;
            case 1:
                if (GS00()[0x48] != 0xFF) {
                    goto next;
                }
                if (GS00()[0x16E] != 0) {
                    goto next;
                }
                break;
            }
            break;
        case 15:
            if (GS00()[0x87] != 0xFF) {
                break;
            }
            goto next;
        case 16:
            if ((GS00()[0x1B3] >> e[3]) & 1) {
                goto next;
            }
            break;
        case 17:
            switch (e[3]) {
            case 0:
                if (GS00()[0x4C] != 0xFF) {
                    break;
                }
                goto next;
            case 1:
                if (GS00()[0x4D] != 0) {
                    goto spawn;
                }
                goto next;
            }
            break;
        case 18:
            if (GS00()[0x17E] & 2) {
                goto next;
            }
            break;
        }
    spawn:
        p = f_AllocateActor(a, e[0], e[1], e[2]);
        if (p != NULL) {
            *(s32 *)(p + 0x2C) = H_f12c(e, 4) << 16;
            *(s32 *)(p + 0x30) = H_f12c(e, 6) << 16;
            *(s32 *)(p + 0x34) = H_f12c(e, 8) << 16;
            p[3] = e[3];
            H_f12c(p, 0x54) = 0;
            H_f12c(p, 0x56) = 0;
            H_f12c(p, 0x58) = 0;
            *(s32 *)(p + 0x1C) = *(s32 *)(e + 0xC);
            if (mode != 0) {
                *(u8 **)(a + (H_f12c(a, 8) << 2) + 0xC) = p;
                H_f12c(a, 8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

#define GS1(o) (g1[o])
#define GS2(o) (g2[o])
#define GS3(o) (g3[o])
#define GS4(o) (g4[o])
#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_1F800230;
extern u8 g_DemoInputPlaybackActive;
extern u8 D_800BF830;
extern u8 g_InteriorTransitionGate;
/* Updates Fishermen's Town progression triggers. It starts the Gold Fishhook recovery when the barrel state
 * and interaction conditions match, starts the waterfall transition, starts the burning-house event, and
 * clamps two interior boundaries.\n\nEvent ownership atlas: starts 0x02 Go to the Burning House!. */
void f_UpdateFishermensTownProgressTriggers(u8 *a) {
    u8 *t = g_Tomba;
    u8 *s = g_SceneState_u8Array;
    u8 *g1;
    u8 *g2;
    u8 *g3;
    u8 *g4;

    if (s[0xE] == 0) {
        g1 = (u8 *)&g_GameState;
        if (GS1(0x16F) == 0 && (GS1(0x162) == 0 || GS1(0x162) == 0xFF)) {
            if (f_TryPrepareTombaForInteraction() != 0 && s[0x28] == 0xFF) {
                if (t[0x164] == 0) {
                    t[4] = 4;
                    t[5] = 0x21;
                    t[6] = 0;
                    f_SetTombaAnimationIfChanged(t, 2, 6);
                }
                f_BeginScriptedInteractionAudio(1, 3);
                GS1(0x16F) = 0x41;
                f_ConfigureScriptActorConversation(0xE, 4, 0x19);
            }
        }
        g2 = (u8 *)&g_GameState;
        if (GS2(0x16F) & 0x40) {
            if (g_ScriptedInteractionMode == 0) {
                GS2(0x16F) &= 0xBF;
            }
            D_1F800230 = 1;
        }
        g3 = (u8 *)&g_GameState;
        if (GS3(0x85) == 0 && GS3(0x179) == 0 && t[0x2A] == 0x1F && H_f12c(t, 0x36) < 0x1ACD && H_f12c(t, 0x32) < -0xF9F) {
            if (f_TryPrepareTombaForInteraction() != 0 && D_800BF830 == 0xFF) {
                f_BeginScriptedInteractionAudio(1, 2);
                GS3(0x179) = 1;
                f_ConfigureScriptActorConversation(0, 5, 9);
            } else {
                H_f12c(t, 0x36) = 0x1ACC;
            }
        }
        g4 = (u8 *)&g_GameState;
        if (GS4(0x46) == 0 && g_DemoInputPlaybackActive != 1 && GS4(0x2C) >= 4 && g_InteriorTransitionGate == 0) {
            f_StartEvent(2);
        }
    } else if (s[0xF] == 0) {
        if (H_f12c(t, 0x36) >= 0x140B) {
            W_d1fb(t, 0x34) = 0x140A0000;
            g_TombaZ = H_f12c(t, 0x36);
        }
    } else if (s[0xF] == 1) {
        if (H_f12c(t, 0x36) < 0x226) {
            W_d1fb(t, 0x34) = 0x2260000;
            g_TombaZ = H_f12c(t, 0x36);
        }
    }
}

typedef struct {
    u16 x, y, z;
    s16 range;
    s16 shift;
    s16 base;
    s16 weight;
    u8 state;
    u8 fF;
    s32 handle;
    u8 lo;
    u8 hi;
    u8 pad[2];
} AmbSrc;
extern AmbSrc D_80148074[];
extern s32 D_801480EC;
extern s32 D_801480F0;
extern u16 g_TombaX_u16;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16_2;
/* Maintains five distance-attenuated, direction-panned ambient sound sources plus the town water ambience.
 * Lost-and-Found, Kainen-house, interior, area, and pause state gate individual sources. */
void f_UpdateFishermensTownAmbientAudio(u8 *a)
{
    s16 i;
    u8 area;
    s32 vol;
    AmbSrc *e;
    u32 pan;
    s32 v;
    s16 dx, dz, dy;
    u32 d;
    s32 lv;
    s32 k;
    s32 id;
    u8 *g;

    area = g_Tomba_zone;
    vol = 0x7FFC;
    switch (a[4]) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(6);
        i = 0;
        do {
            D_80148074[i].state = 0;
            D_80148074[i].fF = 0;
            i++;
        } while ((u16)i < 5);
        a[4] = 1;
    case 1:
        if ((u8)(area - 0x12) < 9) {
            if (--D_801480EC < 0) {
                if (D_801480F0 != 0) {
                    f_StopSoundEffectHandle(D_801480F0);
                }
                id = rand();
                k = 0x96;
                if (id >= 9) {
                    k = 0x97;
                }
                D_801480EC = k;
                D_801480F0 = f_PlaySoundEffect(0x9D, 0, 0);
            }
        }
        v = ((s16)g_TombaY_u16 + 0x1B58) >> 6;
        if (v < 0) {
            v = 0;
        } else if (v >= 0x80) {
            v = 0x7F;
        }
        f_SetSoundEffectHandleVolume(D_801480F0, v, v);
        g = (u8 *)&g_GameState;
        for (i = 0; (u16)i < 5; i++) {
            e = &D_80148074[i];
            if (area < e->lo || area > e->hi || g_InsideWeaponlessInterior != 0) {
                goto zero;
            }
            {
                dx = e->x - g_TombaX_u16;
                dy = e->y - g_TombaY_u16;
                dz = e->z - g_TombaZ_u16_2;
                d = f_ApproximateVectorLength3D(dx, dy, dz);
                if (d < e->range) {
                    lv = e->base - (d >> e->shift);
                    if (lv < 0) {
                        pan = 0;
                        lv = pan;
                    } else {
                        if (lv >= 0x80) {
                            lv = 0x7F;
                        }
                        pan = f_ComputeDirectionalStereoVolume(lv, ratan2(dz, dx));
                    }
                    switch (i) {
                    case 0:
                        break;
                    case 1:
                    case 2:
                        if (g[0x87] != 0) {
                            pan = 0;
                            lv = pan;
                        }
                        break;
                    case 4:
                        if (g[0x170] >= 0x10) {
                            pan = 0;
                            lv = pan;
                        }
                        break;
                    }
                    vol -= (e->weight * lv) >> 7;
                } else {
                zero:
                    pan = 0;
                }
            }
            if (g_ScriptedInteractionMode == 1) {
                pan >>= 1;
                pan &= 0x7FFF7FFF;
            }
            switch (e->state) {
            case 0:
                e->state = 1;
                if (e->handle != 0) {
                    f_StopSoundEffectHandle(e->handle);
                }
                switch (i) {
                case 0:
                    e->handle = f_PlaySoundEffect(0x86, 0, -0x7F);
                    break;
                case 1:
                    e->handle = f_PlaySoundEffect(0x86, 0, -0x7F);
                    break;
                case 2:
                    e->handle = f_PlaySoundEffect(0x86, 0, -0x7F);
                    break;
                case 3:
                    e->handle = f_PlaySoundEffect(0x80, 0, -0x7F);
                    break;
                case 4:
                    if (g[0x170] < 0x10) {
                        e->handle = f_PlaySoundEffect(0x93, 0, -0x7F);
                    }
                    break;
                }
                break;
            case 1:
                if (f_SetSoundEffectHandleVolume(e->handle, pan >> 16, pan & 0xFFFF) == 0) {
                    e->state = 0;
                } else {
                    f_RefreshSoundEffectHandleLifetime(e->handle);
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

/* Top-level A00 scene callback. It spawns placement-table actors, updates town progress triggers and animated
 * textures, handles interior-specific placement, and initializes the spatial grid lookup used by town
 * effects. */
void f_UpdateFishermensTownSceneController(u8 *a) {
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnFishermensTownActorsFromPlacementTable(a, 0);
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == 2) {
            a[3] = g[0xF] + 1;
            f_SpawnFishermensTownActorsFromPlacementTable(a, 3);
            a[5] = 3;
        }
        f_SpawnPersistentPickupPlacementTable(0, 0);
        f_UpdateFishermensTownAnimatedTextures(0);
        f_InitializeA00UnitCircleLookup();
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(a) != 0) {
            f_SpawnFishermensTownActorsFromPlacementTable(a, a[3]);
        }
        f_UpdateFishermensTownProgressTriggers(a);
        f_PruneRetiredInteriorSceneChildren(a);
        f_UpdateFishermensTownAnimatedTextures(1);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
/* Runs the primary Golden Crab reward presentation: it follows the linked source, enables the item-use
 * cutscene, flies to the fixed reward position, then transitions into the settled display. */
void f_UpdateCrabBasketRewardFlight(u8 *a)
{
    u8 *b = P(a, 0x10);
    u8 *src = P(b, 0xE4);
    s32 dx;
    s32 dy;
    s32 dz;

    switch (a[6]) {
    case 0:
        H_f12c(a, 0x2E) = U(src, 0x2C);
        H_f12c(a, 0x32) = U(src, 0x30);
        H_f12c(a, 0x36) = U(src, 0x34);
        H_f12c(a, 0xB8) = 0x1800;
        H_f12c(a, 0xBA) = 0x2000;
        H_f12c(a, 0xBC) = 0x1800;
        H_f12c(P(a, 0xC0), 0x38) = 0x1000;
        H_f12c(P(a, 0xC0), 0x3A) = 0x1000;
        H_f12c(P(a, 0xC0), 0x3C) = 0x1000;
        f_UpdateActorScaledModelTransforms(a);
        if ((a[1] = b[1]) != 0) {
            f_QueueClass5ActorForRender(a);
        }
        if (b[4] >= 2) {
            D_800BF9E5_u8 = 4;
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(a + 0x2C);
            g_SceneState_u8Array[0x39] = 1;
            g_SceneState_u8Array[1] = 1;
        }
        break;
    case 1:
        H_f12c(a, 0x88) = 0x39E0;
        H_f12c(a, 0x8A) = -0xD5C;
        H_f12c(a, 0x40) = 0x5F;
        H_f12c(a, 0x4E) = (H_f12c(a, 0x88) - H_f12c(a, 0x2E)) / H_f12c(a, 0x40);
        H_f12c(a, 0x50) = (H_f12c(a, 0x8A) - H_f12c(a, 0x32)) / H_f12c(a, 0x40);
        a[0x29] = 0;
        a[6] = 2;
        H_f12c(a, 0x8C) = 0x20E0;
        H_f12c(a, 0x52) = (H_f12c(a, 0x8C) - H_f12c(a, 0x36)) / H_f12c(a, 0x40);
        H_f12c(a, 0x4A) = -0x3000;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        if (a[0x29] != 0 || H_f12c(a, 0x40) == 0) {
            H_f12c(a, 0x40) = 0xF;
            H_f12c(a, 0x4A) = 0;
            a[6]++;
            f_ResolveActorAreaPlanePosition(a);
        } else {
            H_f12c(a, 0x40)--;
            U(a, 0x2E) += U(a, 0x4E);
            U(a, 0x32) += U(a, 0x50);
            U(a, 0x36) += U(a, 0x52);
            if (H_f12c(a, 0x40) == 0x3C) {
                a[0] = 1;
            }
            H_f12c(a, 0x4A) += 0x100;
            if (H_f12c(a, 0x4A) > 0x3000) {
                H_f12c(a, 0x4A) = 0x3000;
            }
            W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
            U(a, 0x58) += 0x40;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 3:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
            if (a[0x29] == 0) {
                H_f12c(a, 0x4A) += 0x100;
                if (H_f12c(a, 0x4A) > 0x2000) {
                    H_f12c(a, 0x4A) = 0x2000;
                }
                W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
                f_ResolveActorAreaPlanePosition(a);
            } else {
                H_f12c(a, 0x4A) = 0;
            }
        }
        if (--H_f12c(a, 0x40) == 0) {
            a[0x5E] = 1;
            a[6] = 0;
            g_SceneState_u8Array[0x39] = 0;
            g_SceneState_u8Array[1] = 0;
            f_EndScriptedInteractionAudio();
            f_RestorePreviousCameraMode();
        }
        break;
    }
    a[0x29] = 0;
}

#define HU(p, o) (*(u16 *)((u8 *)(p) + (o)))
/* Runs the alternate Crab Basket reward presentation from its fixed spawn point, applying downward motion
 * until it reaches the configured vertical boundary. */
void f_UpdateCrabBasketRewardDrop(u8 *a) {
    switch (a[6]) {
    case 0:
        H_f12c(a, 0x2E) = 0x39E0;
        H_f12c(a, 0x32) = -0xD7A;
        H_f12c(a, 0x36) = 0x20E0;
        H_f12c(a, 0xB8) = 0x1800;
        H_f12c(a, 0xBA) = 0x2000;
        H_f12c(a, 0xBC) = 0x1800;
        a[6] = 1;
        a[0] = 1;
        H_f12c(a, 0x58) = 0;
        H_f12c(a, 0x4A) = 0;
        H_f12c(*(u8 **)(a + 0xC0), 0x38) = 0x1000;
        H_f12c(*(u8 **)(a + 0xC0), 0x3A) = 0x1000;
        H_f12c(*(u8 **)(a + 0xC0), 0x3C) = 0x1000;
        f_ResolveActorAreaPlanePosition(a);
    case 1:
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorScaledModelTransforms(a);
            if (a[0x29] == 0) {
                if ((H_f12c(a, 0x4A) += 0x100) > 0x3000) {
                    H_f12c(a, 0x4A) = 0x3000;
                }
                W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
                f_ResolveActorAreaPlanePosition(a);
            } else {
                H_f12c(a, 0x4A) = 0;
            }
        }
        if (H_f12c(a, 0x32) >= -0x55E) {
            H_f12c(a, 0x32) = -0x55F;
            a[6]++;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    }
    a[0x29] = 0;
}

typedef struct { s16 x, y, z; } SVec3T;
extern SVec3T g_ScratchVectorA_SVec3T;
/* Dispatches Crab Basket reward subtypes 0/1 to their flight/drop presentations; subtype 2 displays the
 * reward model until Golden Crab progress reaches stage 10. */
void f_UpdateCrabBasketRewardActor(u8 *a) {
    s32 n;
    u8 *g;

    switch (a[0x5E]) {
    case 0:
        f_UpdateCrabBasketRewardFlight(a);
        break;
    case 1:
        f_UpdateCrabBasketRewardDrop(a);
        break;
    case 2:
        *(s16 *)(a + 0x54) = 0x800;
        g = g_Tomba;
        n = 3;
        if (g[0x145] == 0 || g[0x146] != 0) {
            g_ScratchVectorA_SVec3T.x = 6;
            g_ScratchVectorA_SVec3T.y = 0xA;
            g_ScratchVectorA_SVec3T.z = 0x1C;
        } else {
            n = 4;
            g_ScratchVectorA_SVec3T.x = 0x3C;
            g_ScratchVectorA_SVec3T.y = 8;
            g_ScratchVectorA_SVec3T.z = 0x48;
        }
        if (D_800BF9E5_u8 == 7) {
            a[4] = 3;
            break;
        }
        f_AttachActorToTombaModelPart(a, &g_ScratchVectorA_SVec3T, n, 0);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        break;
    }
}

#define PT_cd5f(p, o) (*(u8 **)((u8 *)(p) + (o)))
/* Kainen's House quest-item actor. Synchronizes with rescue progress, handles the internal bucket transition,
 * and ultimately grants item 0x61. */
void f_HandleKainenHouseQuestItemActor(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *p;
    u8 *gs;
    s32 v;
    u8 *q;

    switch (a[5]) {
    case 0:
        H_f12c(a, 0x88) = 0;
        H_f12c(a, 0x8A) = 0x60;
        H_f12c(a, 0x8C) = 0;
        a[5]++;
    case 1:
        f_PositionActorFromModelParts(a, 1, W_d1fb(g, 0xDC), W_d1fb(g, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        p = g_SceneState_u8Array;
        if (p[2] != 0 && p[3] == 0x63) {
            break;
        }
        a[5]++;
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, W_d1fb(g, 0xDC), W_d1fb(g, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        gs = g_GameState_u8Array_2;
        v = gs[0x170];
        if ((v & 0xFF) == 2 || (v & 0xFF) == 0xC) {
            q = g_SceneState_u8Array;
            gs[0x170] = v + 1;
            PT_cd5f(a, 0x10) = PT_cd5f(q, 0x58);
            W_d1fb(q, 0x58) = 0;
            a[5]++;
        }
        break;
    case 3:
        v = W_d1fb(a, 0x10);
        f_PositionActorFromModelParts(a, 1, W_d1fb(v, 0xDC), W_d1fb(v, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        if (D_800BF9E0 == 7) {
            f_SetActorPartModel(W_d1fb(a, 0xC0), 1, 0);
            a[5]++;
        } else if (D_800BF9E0 == 0x11) {
            f_SetActorPartModel(W_d1fb(a, 0xC0), 1, 0);
            a[5] = 5;
        }
        break;
    case 4:
        v = W_d1fb(a, 0x10);
        f_PositionActorFromModelParts(a, 1, W_d1fb(v, 0xDC), W_d1fb(v, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        if (D_800BF9E0 == 0xA) {
            f_AddItemWithoutMessage(0x28, 1);
            v = f_SpawnBackEquipmentProxyActor(a, 0, 0);
            if (v != 0) {
                f_SetEquippedBackItemActor(0x28, v);
                a[4] = 3;
            }
        }
        break;
    case 5:
        if (D_800BF9E0 == 0x14) {
            a[5]++;
        }
        break;
    case 6:
        v = W_d1fb(a, 0x10);
        f_PositionActorFromModelParts(a, 1, W_d1fb(v, 0xDC), W_d1fb(v, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        if (D_800BF9E0 == 0x15) {
            f_DespawnGrabbedItem(a);
            a[5]++;
        }
        break;
    case 7:
        f_AddItemWithMessage(0x61, 1);
        a[4] = 3;
        break;
    }
}

/* f_InitializeCrabBasketRewardActor, inlined */
static inline void inl_80117460(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 1, 2) == 0) {
        M2C_FIELD(a, s16 *, 0x80) = 0x28;
        M2C_FIELD(a, s16 *, 0x82) = 0x50;
        M2C_FIELD(a, s16 *, 0x84) = 0x4B;
        M2C_FIELD(a, s16 *, 0x86) = 0x73;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x29] = 0;
        if (*(u8 *)&D_800BF9E5 == 4) {
            a[0x5E] = 1;
        }
    }
}
/* Shared quest-item callback. Variant 0 delegates to the Kainen's House quest-item path; variant 1 runs the
 * Golden Crab reward and grants Crab Basket item 0x29 after event 6 completes.\n\nEvent ownership atlas:
 * starts 0x07 Collect the Golden Crabs!; completes 0x06 The Crab Basket!. */
void f_HandleKainenOrCrabBasketQuestItemActor(u8 *a) {
    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            f_InitializeBackEquipmentProxyModel(a);
            break;
        case 1:
            inl_80117460(a);
            break;
        }
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            if (a[0x5E] == 0) {
                f_HandleKainenHouseQuestItemActor(a);
            }
            break;
        case 1:
            f_UpdateCrabBasketRewardActor(a);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            break;
        case 1:
            if (a[5] == 0 && f_UpdateEvent(6) >= 0) {
                f_StartEvent(7);
                f_AddItemWithMessage(0x29, 1);
                f_DespawnGrabbedItem(a);
                a[0x5E] = 2;
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
                D_800BF9E5 = 6;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_HandleBeachQuestPickup();
void f_HandleTownQuestRewardVisualActor();
void f_HandleKainenOrCrabBasketQuestItemActor();
void f_HandleFeedChicksSceneActor();
void f_HandleTownCreatureActor();
/* Spawns quest-item callback variant 1 and stores the requested Crab Basket presentation subtype in field
 * +0x5E. */
u8 *f_SpawnCrabBasketRewardActor(s32 a, s32 b) {
    u8 *p = f_AllocateActor(a, 129, 5, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = 1;
    p[0x5E] = b;
    M2C_FIELD(p, void **, 0x1C) = f_HandleKainenOrCrabBasketQuestItemActor;
    return p;
}

/* Initializes the Crab Basket reward actor's collision dimensions, rotation, and contact fields. Golden Crab
 * progress stage 4 selects the alternate presentation behavior. */
void f_InitializeCrabBasketRewardActor(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 1, 2) == 0) {
        M2C_FIELD(a, s16 *, 0x80) = 0x28;
        M2C_FIELD(a, s16 *, 0x82) = 0x50;
        M2C_FIELD(a, s16 *, 0x84) = 0x4B;
        M2C_FIELD(a, s16 *, 0x86) = 0x73;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x29] = 0;
        if (*(u8 *)&D_800BF9E5 == 4) {
            a[0x5E] = 1;
        }
    }
}

/* Selects the Crab Basket presentation profile from the current scene state, installs the engine
 * reward-motion callback, and retires the actor when Golden Crab progress reaches stage 7. */
void f_StartCrabBasketRewardPresentation(u8 *a) {
    s32 n;
    u8 *g;

    M2C_FIELD(a, s16 *, 0x54) = 0x800;
    g = g_Tomba;
    n = 3;
    if (g[0x145] == 0 || g[0x146] != 0) {
        g_ScratchVectorA_SVec3T.x = 6;
        g_ScratchVectorA_SVec3T.y = 0xA;
        g_ScratchVectorA_SVec3T.z = 0x1C;
    } else {
        n = 4;
        g_ScratchVectorA_SVec3T.x = 0x3C;
        g_ScratchVectorA_SVec3T.y = 8;
        g_ScratchVectorA_SVec3T.z = 0x48;
    }
    if (D_800BF9E5_u8 == 7) {
        a[4] = 3;
        return;
    }
    f_AttachActorToTombaModelPart(a, &g_ScratchVectorA_SVec3T, n, 0);
    a[1] = 1;
    f_QueueClass5ActorForRender(a);
}

/* Completes Golden Crab event 6, starts event 7, grants Crab Basket item 0x29 with its native message,
 * despawns the held reward, and advances Golden Crab progress to stage 6.\n\nEvent ownership atlas: starts
 * 0x07 Collect the Golden Crabs!; completes 0x06 The Crab Basket!. */
void f_CompleteCrabBasketRewardEvent(void *arg0) {
    if ((M2C_FIELD(arg0, u8 *, 5) == 0) && (f_UpdateEvent(6) >= 0)) {
        f_StartEvent(7);
        f_AddItemWithMessage(0x29, 1);
        f_DespawnGrabbedItem(arg0);
        M2C_FIELD(arg0, s8 *, 0x5E) = 2;
        M2C_FIELD(arg0, s8 *, 4) = 1;
        M2C_FIELD(arg0, u8 *, 5) = 0U;
        M2C_FIELD(arg0, s8 *, 6) = 0;
        D_800BF9E5 = 6;
    }
}

/* Delegates behavior-zero updates of the shared quest-item actor to the Kainen-house quest-item handler. */
void f_UpdateKainenQuestItemBehaviorAdapter(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        ((void (*)())f_HandleKainenHouseQuestItemActor)();
    }
}

#define FP(p, o) M2C_FIELD(p, u8 **, o)
extern s32 g_FileTableEntry10;
extern u8 D_8014C808[];
extern u8 D_80148574[];
extern u8 g_TombaZone;
/* f_InitializeRareFishPickup, inlined */
static inline void inl_80117D7C(u8 *a, u8 *p) {

    a[0xB] = 0x10;
    a[8] = 0xF8;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8014C808, 1);
    M2C_FIELD(a, s32 *, 0x2C) = 0x13D20000;
    M2C_FIELD(a, s32 *, 0x30) = 0xF7E00000;
    M2C_FIELD(a, s32 *, 0x34) = 0x15AA0000;
    M2C_FIELD(a, s16 *, 0x80) = 0x3C;
    M2C_FIELD(a, s16 *, 0x82) = 0x78;
    M2C_FIELD(a, s16 *, 0x84) = 0x50;
    M2C_FIELD(a, s16 *, 0x86) = 0xA0;
    a[0] = 4;
    M2C_FIELD(p, s16 *, 6) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(p, s16 *, 8) = M2C_FIELD(a, s16 *, 0x32) - 0x1A4;
    M2C_FIELD(p, s16 *, 0xA) = M2C_FIELD(a, s16 *, 0x36);
    M2C_FIELD(p, s16 *, 0x16) = 0x1E;
    a[4]++;
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* f_GrantRareFishPickup, inlined */
static inline void inl_80117E5C(u8 *a) {
    f_AddItemWithMessage(0x3A, 1);
    f_DespawnGrabbedItem(a);
    a[4] = 3;
}
/* f_UpdateRareFishPickupAttachment, inlined */
static inline void inl_80117E98(u8 *a) {
    s16 *q = M2C_FIELD(a, s16 **, 0x10);
    s16 x, y, z;

    if (f_TestAndQueueActorForRender(a) != 0) {
        if (a[5] == 2) {
            x = g_TombaX;
            y = g_TombaY;
            z = g_TombaZ;
            M2C_FIELD(a, s16 *, 0x2E) = x;
            M2C_FIELD(a, s16 *, 0x32) = y;
            M2C_FIELD(a, s16 *, 0x36) = z;
        } else {
            M2C_FIELD(a, s16 *, 0x2E) = q[0] - 0x20;
            M2C_FIELD(a, s16 *, 0x32) = q[1] + 0x50;
        }
        f_AdvanceActorTimedFrameSequence(a);
        f_UpdatePickupBlinkRenderFlag(a, 0);
    }
}
/* f_AdvanceBlueBucketReward, inlined */
static inline void inl_80117FAC(u8 *a) {
    s32 r;

    switch (a[5]) {
    case 0:
        f_AddItemWithoutMessage(0x28, 1);
        f_QueueResourceMessage(0x2D, 0x42);
        f_DespawnGrabbedItem(a);
        r = f_SpawnBackEquipmentProxyActor(a, 0, 0);
        if (r != 0) {
            f_SetEquippedBackItemActor(0x28, r);
            f_BeginScriptedInteractionAudio(1, 1);
            g_GameState.pad1[0x16B] |= 1;
        }
        a[5]++;
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction() != 0) {
            f_InitializeActorScript(a, 0, D_80148574);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[4] = 3;
        } else {
            f_RunActorScriptInterpreter(a);
        }
        break;
    }
}
/* func_801180CC, inlined */
static inline void inl_801180CC(u8 *a) {
    u8 *p = FP(a, 0x10);

    if (g_TombaZone < 5 && f_TestAndQueueActorForRender(a) != 0) {
        if (a[5] == 2) {
            u16 x = g_TombaX;
            u16 y = g_TombaY;
            u16 z = g_TombaZ;
            F16(a, 0x2E) = x;
            F16(a, 0x32) = y;
            F16(a, 0x36) = z;
        } else {
            F16(a, 0x2E) = FU16(p, 0) + ((F16(FP(a, 0xC0), 0x1A) * 9) >> 8);
            F16(a, 0x32) = FU16(p, 2) + ((F16(FP(a, 0xC0), 0x20) * 9) >> 8);
            F16(a, 0x58) = -FU16(p, 0xC);
        }
        f_UpdateActorUnscaledModelTransforms(a);
        f_UpdatePickupBlinkRenderFlag(a, 1);
    }
}
/* func_801181BC, inlined */
static inline void inl_801181BC(void *arg0, void *arg1) {
    if (M2C_FIELD(arg0, u8 *, 0x2B) == 2) {
        M2C_FIELD(arg1, s16 *, 0x14) = 0x2000;
        return;
    }
    M2C_FIELD(arg1, s16 *, 0x14) = -0x2000;
}
/* func_801181E0, inlined */
static inline void inl_801181E0(u8 *a, u8 *b) {
    if (a[0x2B] == 2) {
        if (M2C_FIELD(b, s16 *, 0xE) < 0x800) {
            M2C_FIELD(b, s16 *, 0xE) -= 0x1000;
        } else {
            M2C_FIELD(b, s16 *, 0xE) = -M2C_FIELD(b, s16 *, 0xE);
        }
        M2C_FIELD(b, s16 *, 0x14) = 0xC00;
    } else {
        if (M2C_FIELD(b, s16 *, 0xE) < -0x7FF) {
            M2C_FIELD(b, s16 *, 0xE) = -M2C_FIELD(b, s16 *, 0xE);
        } else {
            M2C_FIELD(b, s16 *, 0xE) += 0x1000;
        }
        M2C_FIELD(b, s16 *, 0x14) = -0xC00;
    }
}
/* Shared pickup actor. Variant 0 grants Rare Fish (0x3A); variant 1 runs the Blue Bucket interaction and
 * grants internal item 0x28 with custom message 0x2D. */
void f_HandleRareFishOrBlueBucketPickup(u8 *a)
{
    u8 st = a[4];
    u8 *s = FP(a, 0x10);
    s32 r;
    s32 t;

    switch (st) {
    case 0:
        switch (a[3]) {
        case 0:
            inl_80117D7C(a, s);
            break;
        case 1:
            a[0] = 4;
            a[0x5E] = 0;
            if (f_InitializeSinglePartActorModel(a, 1, 0) == 0) {
                M2C_FIELD(a, s32 *, 0x2C) = 0x28D20000;
                M2C_FIELD(a, s32 *, 0x30) = 0xF9E80000;
                M2C_FIELD(a, s32 *, 0x34) = 0x0F800000;
                M2C_FIELD(a, s16 *, 0x80) = 0x46;
                M2C_FIELD(a, s16 *, 0x82) = 0x8C;
                M2C_FIELD(a, s16 *, 0x84) = 0x8C;
                M2C_FIELD(a, s16 *, 0x86) = 0x8C;
                M2C_FIELD(s, s16 *, 6) = M2C_FIELD(a, s16 *, 0x2E);
                M2C_FIELD(s, s16 *, 8) = M2C_FIELD(a, s16 *, 0x32) - 0x190;
                M2C_FIELD(s, s16 *, 0xA) = M2C_FIELD(a, s16 *, 0x36);
                M2C_FIELD(s, s16 *, 0xC) = 0x52;
                a[4]++;
                f_SetPickupWhiteTintEnabled(a, 1);
            }
            break;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (a[0x5E] == 1) {
                f_PlaySoundEffect(0x92, 0, 0);
                F16(s, 0x18) = 0x24;
                F16(s, 0x1A) = 0x580;
                F16(s, 0x14) = 0x2800;
                a[5]++;
            } else if (a[3] == 0) {
                if (F16(s, 0x14) == 0) {
                    if (--F16(s, 0x16) < 0) {
r = rand();
F16(s, 0x16) = (r & 3) * 0x1E + (s16)((rand() >> 11) + 0x1E);
                        F16(s, 0x14) = (-((rand() & 7) + 10)) << 8;
                    }
                }
            } else {
                a[0x2B] = 0;
                f_ResolveRareFishCollision(a);
                if (a[0x2B] != 0) {
                    switch (a[3]) {
                    case 0:
                        inl_801181BC(a, s);
                        break;
                    case 1:
                        inl_801181E0(a, s);
                        break;
                    }
                }
            }
            break;
        case 1:
            if (F16(s, 0x18) == 0 || a[0x5E] == 0) {
                F16(s, 0x14) = -0x2800;
                F16(s, 0x1A) = 0x200;
                switch (a[3]) {
                case 0:
                    F16(a, 0x36) = 0x1590;
                    break;
                case 1:
                    F16(a, 0x36) = 0xF80;
                    break;
                }
                a[0] = 1;
                a[0x5E] = 2;
                a[5]++;
            } else {
                F16(s, 0x18)--;
            }
            break;
        }
        switch (a[3]) {
        case 0:
            inl_80117E98(a);
            break;
        case 1:
            inl_801180CC(a);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            inl_80117E5C(a);
            break;
        case 1:
            inl_80117FAC(a);
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_HandleRareFishOrBlueBucketPickup();
/* Spawns variant 0 of f_HandleRareFishOrBlueBucketPickup when Rare Fish is not owned and its delivery
 * progress does not suppress it. */
u8 *f_SpawnRareFishPickup(u8 *a) {
    GameState *g = &g_GameState;
    u8 *p;

    if (g->pad1[0x27D] == 0) {
        if (g->pad1[0x14F] & 1) {
            return NULL;
        }
        p = f_AllocateActorRecordByType(0, 5, 0);
        if (p != NULL) {
            M2C_FIELD(p, void **, 0x1C) = f_HandleRareFishOrBlueBucketPickup;
            M2C_FIELD(p, u8 **, 0x10) = a + 0x60;
            p[2] = 2;
            p[3] = 0;
            return p;
        }
    }
    return NULL;
}

/* Standalone Rare Fish pickup initializer. Its body matches the variant-0 initialization path but no direct
 * reference is currently defined. */
void f_InitializeRareFishPickup(u8 *a) {
    u8 *p;

    a[0xB] = 0x10;
    a[8] = 0xF8;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0xD] = 0;
    p = M2C_FIELD(a, u8 **, 0x10);
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8014C808, 1);
    M2C_FIELD(a, s32 *, 0x2C) = 0x13D20000;
    M2C_FIELD(a, s32 *, 0x30) = 0xF7E00000;
    M2C_FIELD(a, s32 *, 0x34) = 0x15AA0000;
    M2C_FIELD(a, s16 *, 0x80) = 0x3C;
    M2C_FIELD(a, s16 *, 0x82) = 0x78;
    M2C_FIELD(a, s16 *, 0x84) = 0x50;
    M2C_FIELD(a, s16 *, 0x86) = 0xA0;
    a[0] = 4;
    M2C_FIELD(p, s16 *, 6) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(p, s16 *, 8) = M2C_FIELD(a, s16 *, 0x32) - 0x1A4;
    M2C_FIELD(p, s16 *, 0xA) = M2C_FIELD(a, s16 *, 0x36);
    M2C_FIELD(p, s16 *, 0x16) = 0x1E;
    a[4]++;
    f_SetPickupWhiteTintEnabled(a, 0);
}

/* Native Rare Fish completion helper. It grants item 0x3A with the standard acquired message, despawns the
 * held pickup, and retires the actor. */
void f_GrantRareFishPickup(void *arg0) {
    f_AddItemWithMessage(0x3A, 1);
    f_DespawnGrabbedItem(arg0);
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

/* Updates the Rare Fish presentation pose from Tomba or its linked suspension point, then refreshes the
 * pickup transform and model. */
void f_UpdateRareFishPickupAttachment(u8 *a) {
    s16 *q = M2C_FIELD(a, s16 **, 0x10);
    s16 x, y, z;

    if (f_TestAndQueueActorForRender(a) != 0) {
        if (a[5] == 2) {
            x = g_TombaX;
            y = g_TombaY;
            z = g_TombaZ;
            M2C_FIELD(a, s16 *, 0x2E) = x;
            M2C_FIELD(a, s16 *, 0x32) = y;
            M2C_FIELD(a, s16 *, 0x36) = z;
        } else {
            M2C_FIELD(a, s16 *, 0x2E) = q[0] - 0x20;
            M2C_FIELD(a, s16 *, 0x32) = q[1] + 0x50;
        }
        f_AdvanceActorTimedFrameSequence(a);
        f_UpdatePickupBlinkRenderFlag(a, 0);
    }
}

extern u8 D_800BF9DC;
void f_HandleRareFishOrBlueBucketPickup();
/* Spawns variant 1 of f_HandleRareFishOrBlueBucketPickup while the Starting Beach bucket flag is clear. */
u8 *f_SpawnBlueBucketPickup(u8 *a) {
    u8 *p;

    if (!(D_800BF9DC & 1)) {
        p = f_AllocateActorRecordByType(1, 5, 0);
        if (p != NULL) {
            M2C_FIELD(p, void **, 0x1C) = f_HandleRareFishOrBlueBucketPickup;
            M2C_FIELD(p, u8 **, 0x10) = a + 0x60;
            p[2] = 2;
            p[3] = 1;
            return p;
        }
    }
    return NULL;
}

/* Standalone Blue Bucket reward/cutscene state machine. It grants internal item 0x28, queues custom message
 * 0x2D, and sets the bucket flag. */
void f_AdvanceBlueBucketReward(u8 *a) {
    s32 r;

    switch (a[5]) {
    case 0:
        f_AddItemWithoutMessage(0x28, 1);
        f_QueueResourceMessage(0x2D, 0x42);
        f_DespawnGrabbedItem(a);
        r = f_SpawnBackEquipmentProxyActor(a, 0, 0);
        if (r != 0) {
            f_SetEquippedBackItemActor(0x28, r);
            f_BeginScriptedInteractionAudio(1, 1);
            g_GameState.pad1[0x16B] |= 1;
        }
        a[5]++;
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction() != 0) {
            f_InitializeActorScript(a, 0, D_80148574);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[4] = 3;
        } else {
            f_RunActorScriptInterpreter(a);
        }
        break;
    }
}

#define FP(p, o) M2C_FIELD(p, u8 **, o)
void func_801180CC(u8 *a) {
    u8 *p = FP(a, 0x10);
    u8 *c;

    if (*(u8 *)0x1F800207 < 5 && f_TestAndQueueActorForRender() != 0) {
        if (a[5] == 2) {
            u16 x = g_TombaX;
            u16 y = g_TombaY;
            u16 z = g_TombaZ;
            F16(a, 0x2E) = x;
            F16(a, 0x32) = y;
            F16(a, 0x36) = z;
        } else {
            F16(a, 0x2E) = FU16(p, 0) + ((F16(FP(a, 0xC0), 0x1A) * 9) >> 8);
            F16(a, 0x32) = FU16(p, 2) + ((F16(FP(a, 0xC0), 0x20) * 9) >> 8);
            F16(a, 0x58) = -FU16(p, 0xC);
        }
        f_UpdateActorUnscaledModelTransforms(a);
        f_UpdatePickupBlinkRenderFlag(a, 1);
    }
}

void func_801181BC(void *arg0, void *arg1) {
    if (M2C_FIELD(arg0, u8 *, 0x2B) == 2) {
        M2C_FIELD(arg1, s16 *, 0x14) = 0x2000;
        return;
    }
    M2C_FIELD(arg1, s16 *, 0x14) = -0x2000;
}

void func_801181E0(u8 *a, u8 *b) {
    if (a[0x2B] == 2) {
        if (M2C_FIELD(b, s16 *, 0xE) < 0x800) {
            M2C_FIELD(b, s16 *, 0xE) -= 0x1000;
        } else {
            M2C_FIELD(b, s16 *, 0xE) = -M2C_FIELD(b, s16 *, 0xE);
        }
        M2C_FIELD(b, s16 *, 0x14) = 0xC00;
    } else {
        if (M2C_FIELD(b, s16 *, 0xE) < -0x7FF) {
            M2C_FIELD(b, s16 *, 0xE) = -M2C_FIELD(b, s16 *, 0xE);
        } else {
            M2C_FIELD(b, s16 *, 0xE) += 0x1000;
        }
        M2C_FIELD(b, s16 *, 0x14) = -0xC00;
    }
}

extern s32 g_FileTable_s32;
extern u8 D_80017334[];
extern u8 D_800BFAF9;
extern s16 g_ScratchVectorA[];
/* f_GrantDriedFishPickup, inlined */
static inline void inl_801188A0(u8 *a) {
    a[4] = 3;
    f_AddItemWithMessage(0x78, 1);
    f_DespawnGrabbedItem(a);
    g_GameState.pad1[0x179] &= ~(1 << M2C_FIELD(a, s16 *, 0x60));
    g_GameState.pad1[0x179] &= ~(1 << (M2C_FIELD(a, s16 *, 0x60) + 4));
    f_UpdateEvent(0x4E);
}
/* Shared Starting Beach quest-pickup actor. Variant 0 grants Star-shaped Cog, 1 Gold Fishhook, 2 Dried Fish,
 * and 3 Spoon.\n\nEvent ownership atlas: starts 0x05 Wind it Up!; completes 0x4E Let's Make Dried Fish. */
void f_HandleBeachQuestPickup(u8 *a)
{
    u8 *p;
    u8 *g;
    s16 *v;
    u8 *q;
    s16 *w;

    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            a[0xB] = 0x10;
            a[0x47] = 0;
            F16(a, 0x5A) = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xF);
            F16(a, 0x80) = 0x14;
            F16(a, 0x82) = 0x28;
            F16(a, 0x84) = 0x14;
            F16(a, 0x86) = 0x28;
            f_SetPickupWhiteTintEnabled(a, 0);
            break;
        case 1:
            a[0xB] = 0x10;
            a[0x47] = 0;
            F16(a, 0x5A) = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0);
            F16(a, 0x2E) = 0x436C;
            F16(a, 0x32) = -0x76C;
            F16(a, 0x36) = 0x2BC0;
            F16(a, 0x80) = 0x1E;
            F16(a, 0x82) = 0x28;
            F16(a, 0x84) = 0x10;
            F16(a, 0x86) = 0x20;
            break;
        case 2:
            a[0xB] = 0x12;
            F16(a, 0x56) = -0x180;
            F16(a, 0x58) = 0x700;
            a[0x47] = 0;
            F16(a, 0x54) = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTable_s32;
            f_StartActorTimedFrameSequence(a, D_80017334, 2);
            F16(a, 0x80) = 0x1E;
            F16(a, 0x82) = 0x28;
            F16(a, 0x84) = 0x10;
            F16(a, 0x86) = 0x20;
            break;
        case 3:
            a[0xB] = 0x10;
            a[0x47] = 0;
            F16(a, 0x5A) = 0;
            F16(a, 0x5C) = 0;
            a[0xD] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0x1A);
            F16(a, 0x80) = 0x20;
            F16(a, 0x82) = 0x40;
            F16(a, 0x84) = 0x14;
            a[0] = 1;
            F16(a, 0x86) = 0x28;
            f_SetPickupWhiteTintEnabled(a, 0);
            break;
        }
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            q = FP(a, 0x10);
            switch (a[5]) {
            case 0:
                a[5] = 1;
                F16(a, 0x60) = -0x3C;
                F16(a, 0x62) = 0;
                F16(a, 0x64) = 0;
            case 1:
                if (q[0x3F] != 0) {
                    a[1] = 1;
                    f_QueueClass5ActorForRender(a);
                    if (F16(q, 0x16) == 2) {
                        a[0] = 2;
                    } else {
                        a[0] = 1;
                    }
                    w = g_ScratchVectorA;
                    f_TransformPointByModelPart(q, a + 0x60, w);
                    F16(a, 0x2E) = g_ScratchVectorA[0];
                    F16(a, 0x32) = w[1];
                    F16(a, 0x36) = w[2];
                    f_UpdatePickupBlinkRenderFlag(a, 0);
                }
                break;
            }
            break;
        case 1:
            g = g_Tomba;
            switch (a[0x5E]) {
            case 0:
                switch (a[5]) {
                case 0:
                    a[5] = 1;
                    a[0] = 1;
                    break;
                case 1:
                    f_TestAndQueueActorForRender(a);
                    f_AdvanceActorTimedFrameSequence(a);
                    break;
                }
                break;
            case 1:
                switch (a[5]) {
                case 0:
                    a[5] = 1;
                    a[0x47] = 1;
                    F16(a, 0x60) = 0;
                    F16(a, 0x62) = 0;
                    F16(a, 0x64) = 0;
                    a[8] = 0xF0;
                    break;
                case 1:
                    if (D_800BFAF9 == 0) {
                        a[4] = 3;
                        break;
                    }
                    f_PositionActorFromModelParts(a, 1, FP(g, 0xDC), 0, a + 0x60);
                    f_TestAndQueueActorForRender(a);
                    f_AdvanceActorTimedFrameSequence(a);
                    break;
                }
                break;
            }
            break;
        case 2:
            p = FP(a, 0x10);
            switch (a[5]) {
            case 0:
                F16(a, 0x64) = 0x36;
                a[5] = 1;
                F16(a, 0x66) = 0x50;
                F16(a, 0x68) = 0;
                f_SetPickupWhiteTintEnabled(a, 0);
                break;
            case 1:
                if (p[0x3F] != 0) {
                    a[1] = 1;
                    f_QueueClass5ActorForRender(a);
                    if (F16(p, 0x16) == 2) {
                        a[0] = 2;
                    } else {
                        a[0] = 1;
                    }
                    v = g_ScratchVectorA;
                    f_TransformPointByModelPart(FP(a, 0x10), a + 0x64, v);
                    F16(a, 0x2E) = g_ScratchVectorA[0];
                    F16(a, 0x32) = v[1];
                    F16(a, 0x36) = v[2];
                    f_UpdatePickupBlinkRenderFlag(a, 0);
                }
                break;
            }
            break;
        case 3:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdatePickupBlinkRenderFlag(a, 0);
            }
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            if (f_StartEvent(5) >= 0) {
                f_AddItemWithMessage(0x24, 1);
                f_DespawnGrabbedItem(a);
            }
            a[4] = 3;
            break;
        case 1:
            f_AddItemWithMessage(0x45, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
            g_GameState.pad1[0x16E] |= 0x20;
            break;
        case 2:
            inl_801188A0(a);
            break;
        case 3:
            f_AddItemWithMessage(0x53, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
            g_GameState.pad1[0x17D] |= 2;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Spawns variant 2 of f_HandleBeachQuestPickup for one drying-rack slot and stores that slot at pickup+0x60. */
u8 *f_SpawnDriedFishPickup(s32 a, s32 b) {
    u8 *p = f_AllocateActor(a, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = 2;
    M2C_FIELD(p, s16 *, 0x60) = b;
    M2C_FIELD(p, void **, 0x1C) = f_HandleBeachQuestPickup;
    return p;
}

/* Standalone Dried Fish reward path. Grants item 0x78, clears the rack slot's present/ready bits, and updates
 * event 0x4E.\n\nEvent ownership atlas: completes 0x4E Let's Make Dried Fish. */
void f_GrantDriedFishPickup(u8 *a) {
    a[4] = 3;
    f_AddItemWithMessage(0x78, 1);
    f_DespawnGrabbedItem(a);
    g_GameState.pad1[0x179] &= ~(1 << M2C_FIELD(a, s16 *, 0x60));
    g_GameState.pad1[0x179] &= ~(1 << (M2C_FIELD(a, s16 *, 0x60) + 4));
    f_UpdateEvent(0x4E);
}

/* Spawns variant 1 of f_HandleBeachQuestPickup and stores its presentation mode at pickup+0x5E. */
u8 *f_SpawnGoldFishhookPickup(s32 a, s32 b) {
    u8 *p = f_AllocateActor(a, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = 1;
    p[0x5E] = b;
    M2C_FIELD(p, void **, 0x1C) = f_HandleBeachQuestPickup;
    return p;
}

/* Spawns variant 0 of f_HandleBeachQuestPickup for the Star-shaped Cog reward. */
u8 *f_SpawnStarShapedCogPickup(s32 a) {
    u8 *p = f_AllocateActor(a, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = 0;
    M2C_FIELD(p, void **, 0x1C) = f_HandleBeachQuestPickup;
    return p;
}

/* Updates arc motion, spin, gravity, and collision for a thrown Starting Beach pickup actor. */
void f_UpdateThrownBeachPickup(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6] = 1;
        if (a[0x47] == 2) {
            H_f12c(a, 0x44) = 0x100;
        } else {
            H_f12c(a, 0x44) = -0x100;
        }
        H_f12c(a, 0x4A) = 0x1000;
        H_f12c(a, 0x50) = 0x200;
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        break;
    case 1:
        if (a[0x47] == 2) {
            H_f12c(a, 0x44) -= 4;
        } else {
            H_f12c(a, 0x44) += 4;
        }
        W_d1fb(a, 0x2C) += (H_f12c(a, 0x48) * H_f12c(a, 0x44)) << 4;
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        W_d1fb(a, 0x34) += (H_f12c(a, 0x4C) * H_f12c(a, 0x44)) << 4;
        U(a, 0x4A) += U(a, 0x50);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U(a, 0x86) - U(a, 0x84))) != 0) {
            a[6]++;
        }
        break;
    case 2:
        break;
    }
}

/* A00 implementation of resident pickup-dispatch case 6. It follows one of two linked parent parts, performs
 * a vertical bounce, enters the shared thrown-pickup motion, and retires on contact class 2. */
void f_UpdateA00PickupHandlerCase6(u8 *a)
{
    u8 *m;
    u8 *t;
    s32 w;

    m = *(u8 **)(a + 0x10);
    w = H_f12c(a, 0x62);
    if (w == 0xC8) {
        t = *(u8 **)(m + 0xCC);
    } else {
        t = *(u8 **)(m + 0xC8);
    }
    switch (a[5]) {
    case 0:
        a[0] = 1;
        a[5]++;
        if (H_f12c(a, 0x62) == 0xC8) {
            a[0x2A] = 0xA;
            a[0x18] = 3;
        } else if (H_f12c(a, 0x62) == 0xCC) {
            a[0x2A] = 1;
            a[0x18] = 2;
        }
        break;
    case 1:
        if ((a[1] = m[1]) != 0) {
            if (m[0x5E] == 1) {
                a[5] = 2;
                a[6] = 0;
            } else if ((u8)(m[0x5E] - 2) < 2) {
                if (H_f12c(m, 0x6C) == a[0x18]) {
                    a[5] = 3;
                    a[6] = 0;
                    a[0x47] = m[0x5E];
                }
            }
            U(a, 0x2E) = U(t, 0x2C);
            U(a, 0x32) = U(t, 0x30) - 0x8C;
            U(a, 0x36) = U(t, 0x34);
            f_QueueClass5ActorForRender(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[6]) {
        case 0:
            H_f12c(a, 0x4A) = -0x800;
            a[6] = 1;
            H_f12c(a, 0x50) = 0x180;
        case 1:
            W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
            H_f12c(a, 0x4A) += U(a, 0x50);
            if (W_d1fb(t, 0x30) - 0x8C < H_f12c(a, 0x32)) {
                H_f12c(a, 0x4A) = -0x800;
                H_f12c(a, 0x50) = 0x300;
                a[6]++;
            }
            break;
        case 2:
            W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
            H_f12c(a, 0x4A) += U(a, 0x50);
            if (W_d1fb(t, 0x30) - 0x8C < H_f12c(a, 0x32)) {
                a[5] = 1;
                a[6] = 0;
            }
            break;
        }
        break;
    case 3:
        f_TestAndQueueActorForRender(a);
        ((void (*)())f_UpdateThrownBeachPickup)(a, m, t);
        break;
    case 4:
        f_TestAndQueueActorForRender(a);
        break;
    }
    w = a[0x2B];
    if (w == 2) {
        a[5] = 4;
    }
}

extern u8 D_801485F0[];
/* f_UpdateA00PickupVerticalRiseMotion, inlined */
static inline void inl_80119254(u8 *a) {
    u8 *p = FP(a, 0x10);
    u16 t;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        a[0x2A] = D_801485F0[F16(a, 0x40)];
        F16(a, 0x2E) = FU16(p, 0x2C);
        F16(a, 0x32) = FU16(p, 0x30) + 0xF0;
        t = FU16(p, 0x34);
        F16(a, 0x4A) = 0x1000;
        F16(a, 0x50) = 0x200;
        F16(a, 0x36) = t;
        break;
    case 1:
        M2C_FIELD(a, s32 *, 0x30) += F16(a, 0x4A) << 8;
        F16(a, 0x4A) += FU16(a, 0x50);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(FU16(a, 0x86) - FU16(a, 0x84))) != 0) {
            a[6]++;
        }
        break;
    case 2: break;
    }
}
/* A00 implementation of resident pickup-dispatch case 7. It waits for a linked parent gate, selects a parent
 * part, rises with gravity and collision checks, then displays the pickup. */
void f_UpdateA00PickupHandlerCase7(u8 *a) {
    u8 *p;

    switch (a[5]) {
    case 0:
        p = FP(a, 0x10);
        a[5] = 1;
        a[0x47] = p[0x5E];
        break;
    case 1:
        p = FP(a, 0x10);
        if (p[0x5E] == 0) {
            a[5] = 2;
            a[0] = 1;
            FP(a, 0x10) = *(u8 **)(p + (F16(p, 0x6C) << 2) + 0xC0);
        }
        break;
    case 2:
        inl_80119254(a);
        f_TestAndQueueActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_AdvanceActorTimedFrameSequence(a);
    }
}

/* A00 implementation of resident pickup-dispatch case 9. It launches the pickup from its parent along parent
 * yaw, integrates three-axis ballistic motion, resolves landing, and updates visibility. */
void f_UpdateA00PickupHandlerCase9(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[5]) {
    case 0:
        H_f12c(a, 0x2E) = U(o, 0x2E);
        H_f12c(a, 0x32) = U(o, 0x32) - 0xA0;
        H_f12c(a, 0x36) = U(o, 0x36);
        if (H_f12c(a, 0x78) > 0) {
            H_f12c(a, 0x48) = rcos(H_f12c(o, 0x56)) >> 4;
            H_f12c(a, 0x4C) = -rsin(H_f12c(o, 0x56)) >> 4;
        } else {
            H_f12c(a, 0x48) = -rcos(H_f12c(o, 0x56)) >> 4;
            H_f12c(a, 0x4C) = rsin(H_f12c(o, 0x56)) >> 4;
        }
        H_f12c(a, 0x4A) = -0x200;
        H_f12c(a, 0x44) = 0x1000;
        a[0x29] = 0;
        f_ResolveActorAreaPlanePosition(a);
        a[5]++;
        break;
    case 1:
        if (H_f12c(a, 0x4A) >= 0) {
            a[0] = 1;
            a[5]++;
        }
    case 2:
    case 3:
        W_d1fb(a, 0x2C) += H_f12c(a, 0x44) * H_f12c(a, 0x48);
        W_d1fb(a, 0x30) += H_f12c(a, 0x44) * H_f12c(a, 0x4A);
        W_d1fb(a, 0x34) += H_f12c(a, 0x44) * H_f12c(a, 0x4C);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, 0x32) == 1) {
            H_f12c(a, 0x4A) = -0x100;
            a[5]++;
            H_f12c(a, 0x44) = H_f12c(a, 0x44) >> 1;
        } else {
            H_f12c(a, 0x4A) += 0x30;
            if (H_f12c(a, 0x4A) > 0x1000) {
                H_f12c(a, 0x4A) = 0x1000;
            }
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_AdvanceActorTimedFrameSequence(a);
    }
}

void func_80119160(void *arg0, s32 arg1, void *arg2) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s16 *, 0x4A) = -0x800;
        M2C_FIELD(arg0, u8 *, 6) = 1U;
        M2C_FIELD(arg0, u16 *, 0x50) = 0x180U;
        /* fallthrough */
    case 1:
        M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x4A) << 8));
        M2C_FIELD(arg0, s16 *, 0x4A) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x4A) + M2C_FIELD(arg0, u16 *, 0x50));
        if ((M2C_FIELD(arg2, s32 *, 0x30) - 0x8C) < M2C_FIELD(arg0, s16 *, 0x32)) {
            M2C_FIELD(arg0, s16 *, 0x4A) = -0x800;
            M2C_FIELD(arg0, u16 *, 0x50) = 0x300U;
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
            return;
        }
        return;
    case 2:
        M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x4A) << 8));
        M2C_FIELD(arg0, s16 *, 0x4A) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x4A) + M2C_FIELD(arg0, u16 *, 0x50));
        if ((M2C_FIELD(arg2, s32 *, 0x30) - 0x8C) < M2C_FIELD(arg0, s16 *, 0x32)) {
            M2C_FIELD(arg0, s8 *, 5) = 1;
            M2C_FIELD(arg0, u8 *, 6) = 0U;
        }
        return;
    }
}

/* Initializes and advances the vertical rise used by A00 pickup handler case 7, including model selection,
 * acceleration, and collision-height termination. */
void f_UpdateA00PickupVerticalRiseMotion(u8 *a) {
    u8 *p = FP(a, 0x10);
    u16 t;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        a[0x2A] = D_801485F0[F16(a, 0x40)];
        F16(a, 0x2E) = FU16(p, 0x2C);
        F16(a, 0x32) = FU16(p, 0x30) + 0xF0;
        t = FU16(p, 0x34);
        F16(a, 0x4A) = 0x1000;
        F16(a, 0x50) = 0x200;
        F16(a, 0x36) = t;
        break;
    case 1:
        M2C_FIELD(a, s32 *, 0x30) += F16(a, 0x4A) << 8;
        F16(a, 0x4A) += FU16(a, 0x50);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(FU16(a, 0x86) - FU16(a, 0x84))) != 0) {
            a[6]++;
        }
        break;
    case 2: break;
    }
}

/* A00 implementation of resident pickup-dispatch case 8. It initializes model-anchor offsets, follows a
 * visible linked actor part, and mirrors the parent's active collision state. */
void f_UpdateA00PickupHandlerCase8(u8 *a) {
    u8 *p = FP(a, 0x10);
    s32 t;

    switch (a[5]) {
    case 0:
        a[5]++;
        a[0xB] = 0x10;
        a[0x47] = 1;
        F16(a, 0x5A) = 0x200;
        a[8] = 0xFC;
        F16(a, 0x88) = -0x38;
        F16(a, 0x8A) = 0x20;
        F16(a, 0x8C) = 0;
    case 1:
        t = F16(FP(a, 0x10), 0x16);
        if (t == 2) {
            a[0] = t;
        } else {
            a[0] = 1;
        }
        if (p[0x3F] != 0) {
            a[1] = 1;
            f_QueueClass5ActorForRender(a);
            f_TransformPointByModelPart(p, a + 0x88, g_ScratchVectorA);
            F16(a, 0x2E) = g_ScratchVectorA[0];
            F16(a, 0x32) = g_ScratchVectorA[1];
            F16(a, 0x36) = g_ScratchVectorA[2];
        }
        break;
    }
}

/* A00 implementation of resident pickup-dispatch case 10. It follows the linked parent's position with a
 * fixed vertical offset, rotates the pickup, and updates its active model state. */
void f_UpdateA00PickupHandlerCase10(u8 *a) {
    u8 *q = M2C_FIELD(a, u8 **, 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x54) = 0xC00;
        M2C_FIELD(a, s16 *, 0x56) = 0x200;
        f_SetPickupWhiteTintEnabled(a, 1);
    case 1:
        M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(q, s16 *, 0x2C);
        M2C_FIELD(a, s16 *, 0x32) = M2C_FIELD(q, s16 *, 0x30) - 0x14;
        M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(q, s16 *, 0x34);
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
            f_UpdatePickupBlinkRenderFlag(a, 1);
        }
        break;
    }
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
u8 *f_SpawnRedKeyRewardVisualActor(s32 a);
/* Timed four-stage reward-prop handoff. It spawns town reward visual variant 2, swaps presentation state
 * before and after display, retires the prop, and returns one after the final delay. */
s32 f_RunA00RewardPropHandoffSequence(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *c;

    switch (a[0x78]) {
    case 0:
        c = f_SpawnRedKeyRewardVisualActor(a);
        if (c != 0) {
            P(a, 0x14) = c;
            H_f12c(a, 0x40) = 0x14;
            a[0x78]++;
        }
        break;
    case 1:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) == 0) {
            a[0x78]++;
            f_SetTombaAnimationIfChanged(g, 0xCF, 2);
            H_f12c(a, 0x40) = 0x1E;
        }
        break;
    case 2:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) == 0) {
            c = P(a, 0x14);
            c[4] = 2;
            c[5] = 0;
            a[0x78]++;
            f_SetTombaAnimationIfChanged(g, 2, 8);
            f_SetActorAnimationIfChanged(a, 0, 4);
            H_f12c(a, 0x40) = 0x3C;
        }
        break;
    case 3:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) == 0) {
            return 1;
        }
    }
    return 0;
}

static inline s32 gc_submit(u8 *a) {
    s32 i;
    s32 k;
    u8 *e;

    i = 0;
    do {
        if ((a[0x5F] >> i) & 1) {
            k = i + 4;
            e = f_SpawnGoldenCrabOrWindmillActor(a, k);
            if (e != NULL) {
                e[0x28] |= 0x80;
                g_GameState.pad1[0x172] |= 1 << k;
                a[0x5F] -= 1 << i;
                f_RemoveItemWithMessage(0x2A, 1);
                return 1;
            }
        }
        i++;
    } while (i < 3);
    return 0;
}
/* Submits one pending Golden Crab at a time. Pending bits at win_actor+0x5F become delivered bits 4..6 in
 * g_GoldenCrabsProgress; each submission removes item 0x2A. */
s32 f_SubmitPendingGoldenCrabs(u8 *a) {
    u8 *t = g_Tomba;
    s16 r;

    switch (a[7]) {
    case 0:
        if ((s8)a[0x70] <= 0) {
            a[7]++;
        }
        break;
    case 1:
        if (gc_submit(a) != 0) {
            H_f12c(a, 0x40) = 0x48;
            a[7]++;
        } else {
            a[7] = 3;
        }
        break;
    case 2:
        if (--H_f12c(a, 0x40) == 0) {
            a[7]--;
        }
        break;
    case 3:
        f_SetCameraFocusPosition(t + 0x2C);
        a[7]++;
        H_f12c(a, 0x42) = f_CalculateYawFromPositionToPoint(t + 0x2C, H_f12c(a, 0x2E), H_f12c(a, 0x36)) & 0xFFF;
    case 4:
        r = f_StepWrappedAngleToward(H_f12c(a, 0x42), H_f12c(t, 0x56), 0x100);
        H_f12c(t, 0x56) = r;
        if (r == H_f12c(a, 0x42)) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 g_TombaCutsceneControl;
extern u8 D_80148680[];
extern u8 D_801486F0[];
extern u8 D_801486F8[];
extern u8 D_80148708[];
extern u8 D_80148718[];
extern u8 D_80148720[];
/* func_8011AC5C, inlined */
static inline s32 inl_8011AC5C(u8 *a) {
    s32 i;

    a[0x5F] = 0;
    if (g_GameState.pad1[0x172] == 0) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        if (((g_GameState.pad1[0x172] >> i) & 1) && !((g_GameState.pad1[0x172] >> (i + 4)) & 1)) {
            a[0x5F] |= 1 << i;
        }
    }
    return a[0x5F];
}
/* Starts Win's interaction and derives the three pending-crab bits from collected bits 0..2 and delivered
 * bits 4..6. */
void f_BeginWinInteraction(u8 *a) {
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_80148680);
            a[0x70] = 1;
            a[6]++;
        } else {
            M2C_FIELD(a, s16 *, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
        }
        break;
    case 1:
        if (a[0x71] == 0xFF && g_TombaCutsceneControl != 0) {
            if (g_GameState.pad1[0x16D] == 0) {
                g_GameState.pad1[0x16D] = 1;
                if (inl_8011AC5C(a) != 0) {
                    g_Tomba[5] = 0x26;
                    g_Tomba[6] = 0;
                    if (a[0x5F] & 4) {
                        f_LoadActorScript(a, D_80148708);
                        a[5] = 3;
                    } else {
                        f_LoadActorScript(a, D_801486F8);
                        a[5] = 2;
                    }
                } else {
                    f_LoadActorScript(a, D_801486F0);
                    a[5] = 1;
                }
            } else if (inl_8011AC5C(a) != 0) {
                g_Tomba[5] = 0x26;
                g_Tomba[6] = 0;
                f_LoadActorScript(a, D_80148720);
                a[5] = 5;
            } else {
                f_LoadActorScript(a, D_80148718);
                a[5] = 4;
            }
            a[6] = 0;
        }
        break;
    }
}

extern u8 g_ConversationProgress;
extern u8 D_800BF9E3;
extern u8 D_80148698[];
/* Conversation branch that waits for dialogue, submits pending Golden Crabs, and selects the complete or
 * incomplete response. */
void f_HandleGoldenCrabDialogueFirstVisit(u8 *a) {
    switch (a[6]) {
    case 0:
        f_ConfigureScriptActorConversation(1, 0, 0x63);
        f_LoadCurrentScriptActorScript(D_80148698);
        a[6]++;
        break;
    case 1:
        if (g_ConversationProgress == 1 && f_TryStartCurrentScriptActorAnimation2() != 0) {
            a[6]++;
        }
        break;
    case 2:
        if (f_TrySetCurrentScriptActorAnimation0() != 0) {
            a[0x70] = 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 3:
        if (f_SubmitPendingGoldenCrabs(a) != 0) {
            if ((D_800BF9E3 & 0x70) == 0x70) {
                a[5] = 7;
                a[6] = 0;
            } else {
                a[0x70] = 1;
                a[6]++;
            }
        }
        break;
    case 4:
        if ((s8)a[0x70] <= 0) {
            a[6]++;
        }
        break;
    case 5:
        f_StartCurrentScriptActorConversation();
        a[5] = 6;
        a[6] = 0;
        break;
    }
}

extern u8 D_801486A0[];
/* Alternate Win conversation branch for later visits. It submits pending Golden Crabs before choosing the
 * completion response. */
void f_HandleGoldenCrabDialogueRepeatVisit(u8 *a) {
    s32 n;

    switch (a[6]) {
    case 0:
        n = 1;
        a[0x70] = n;
        a[6] += n;
        f_ConfigureScriptActorConversation(n, 0, 0x63);
        f_LoadCurrentScriptActorScript(D_801486A0);
        break;
    case 1:
        if (g_ConversationProgress == 1 && (s8)a[0x70] <= 0) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        if (f_SubmitPendingGoldenCrabs(a) != 0) {
            if ((D_800BF9E3 & 0x70) == 0x70) {
                a[5] = 7;
                a[6] = 0;
            } else {
                a[6]++;
            }
        }
        break;
    case 3:
        if (g_ConversationProgress == 1 && f_TryStartCurrentScriptActorAnimation2() != 0) {
            a[6]++;
        }
        break;
    case 4:
        if (f_TrySetCurrentScriptActorAnimation0() != 0) {
            f_StartCurrentScriptActorConversation();
            a[5] = 6;
            a[6] = 0;
        }
        break;
    }
}

#define STH(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_8014886C[];
typedef struct { u8 pad[0x12]; s16 a; s16 b; s16 c; } StgT;
extern StgT D_8014886C_StgT;
/* Stages an actor for the Windmill cutscene: changes animation, turns toward the fixed Windmill position, and
 * advances actor state. */
void f_StageWindmillCutsceneActor(u8 *a) {

    switch (a[7]) {
    case 0:
        a[0x70] = 1;
        f_InitializeActorFixedStepMotion(a, (u8 *)&D_8014886C_StgT.a, 0xF);
        STH(a, 0x42) = f_CalculateYawFromPositionToPoint(a + 0x2C, D_8014886C_StgT.a, D_8014886C_StgT.c);
        a[7]++;
        break;
    case 1:
        if (a[0x70] == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (f_StepActorYawTowardAngle(a, STH(a, 0x42), 0x80) != 0) {
            a[7]++;
            f_SetActorAnimation(a, 2, 2);
        }
        break;
    case 3:
        if (f_AdvanceActorFixedStepMotion(a) != 0) {
            f_SetActorAnimation(a, 0, 2);
            if (a[0x70] == 0) {
                a[0x70] = 1;
                a[7]++;
            }
        }
        break;
    case 4:
        if (a[0x70] == 0) {
            f_SetActorAnimation(a, 5, 0);
            a[7]++;
        }
        break;
    case 5:
        if (a[0x79] == 1) {
            f_PlaySoundEffect(0x32, 0, 0);
            a[7] = 0;
            a[6]++;
        }
        break;
    }
}

#define WH(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 *g_CurrentScriptActor_s8Array;
#define SP214 g_CurrentScriptActor_s8Array
extern u8 D_800BF9DE;
/* Applies one-time actor, Tomba, camera, and animation changes when g_WindmillCutscene changes. Returns
 * nonzero at wait boundaries. */
s32 f_ApplyWindmillCutsceneTransition(u8 *a) {
    u8 *t = g_Tomba;
    u8 st = D_800BF9DE;
    s32 k;
    u8 *d;

    if (a[7] == st) {
        return 0;
    }
    a[7] = st;
    switch (st) {
    case 4:
        f_SetTombaAnimationIfChanged(t, 0xB4, 0);
        f_SetActorAnimationIfChanged(SP214, 4, 0);
        return 0;
    case 5:
        k = 0xA00;
        WH(t, 0x56) = k;
        f_SetTombaAnimationIfChanged(t, 0xB9, 0);
        f_SetActorAnimationIfChanged(SP214, 8, 0);
        WH(SP214, 0x56) = k;
        break;
    case 7:
        WH(t, 0x56) = 0x400;
        WH(SP214, 0x56) = 0x400;
        WH(SP214, 0x52) = WH(t, 0x36) + 10;
        f_SetTombaAnimation(t, 0xB4, 0);
        return 0;
    case 9:
    case 11:
        f_SetActorAnimation(SP214, 4, 0);
        f_SetTombaAnimation(t, 0xB4, 0);
        return 0;
    case 12:
        f_SetCurrentScriptActorMode(1);
        f_SetActorAnimationIfChanged(SP214, 8, 0);
        return 1;
    case 13:
        f_SetActorAnimationIfChanged(a, 8, 0);
        f_TrySetCurrentScriptActorStateActive();
        return 1;
    case 16:
        f_SetCurrentScriptActorMode(2);
        WH(a, 0x4A) = 0;
        f_SetActorAnimationIfChanged(a, 9, 2);
        if (f_GetCurrentScriptActorControlState() <= 0) {
            f_TrySetCurrentScriptActorStateActive();
        }
        return 1;
    case 18:
        d = D_8014886C;
        WH(a, 0x2E) = WH(d, 0xC);
        WH(a, 0x32) = WH(d, 0xE);
        WH(a, 0x36) = WH(d, 0x10);
        WH(a, 0x56) = 0;
        WH(t, 0x2E) = 0x4FC2;
        WH(t, 0x32) = -0xA4C;
        WH(t, 0x36) = 0x1A00;
        WH(t, 0x56) = 0x400;
        break;
    case 19:
        WH(SP214, 0x56) = 0x400;
        break;
    case 20:
        WH(t, 0x56) = 0x800;
        WH(SP214, 0x56) = 0x800;
        WH(SP214, 0x52) = WH(t, 0x36) + 0x5A;
        f_SetActorAnimation(a, 4, 0);
        f_SetActorAnimation(SP214, 3, 0);
        f_SetTombaAnimationIfChanged(t, 0xC1, 0);
        f_SetCameraFocusPosition(t + 0x2C);
        g_CameraState_u8Array[0x64] = 1;
        WH(g_CameraState_u8Array, 0x6E) = 0x180;
        WH(g_CameraState_u8Array, 0x70) = 0x240;
        break;
    case 21:
        f_PlaySoundEffect(0x72, 0, 0);
        a[0x70] = 1;
        return 1;
    }
    return 0;
}

extern s16 D_8014886C_s16Array[];
extern u16 D_8014886E;
extern u8 D_80148728[];
extern u8 D_801486A8[];
extern u8 D_801487A0[];
#define WUH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define WW(p, o) (*(s32 *)((u8 *)(p) + (o)))
s32 f_InitializeKainenNpcActor(u8 *a);
void f_AdvanceWindmillCollapseEffectPoint(s16 *p, s32 flag, s32 sh);
s16 f_GetWindmillControllerBearing(u8 *a);
/* Top-level Win's Windmill completion cutscene. Coordinates dialogue, actors, camera state, event 8, and
 * stages 2 through 0x17.\n\nEvent ownership atlas: completes 0x08 Win's Windmill!. */
void f_RunWinsWindmillCutscene(u8 *a)
{
    u8 *g = g_Tomba;
    s16 *w;
    s16 *q;

    switch (a[6]) {
    case 0:
        WH(a, 0x32) = D_8014886E;
        a[0] = 2;
        f_LoadActorScript(a, D_80148728);
        f_LoadCurrentScriptActorScript(D_801486A8);
        D_800BF9DE = 2;
        a[0x70] = 1;
        f_SetActorAnimation(a, 6, 2);
        a[6]++;
        g[0x16B] = 0;
        break;
    case 1:
        if ((s8)a[0x70] <= 0) {
            if (f_TryStartCurrentScriptActorAnimation2() != 0) {
                f_SetActorAnimation(a, 0, 2);
                a[6]++;
            }
        }
        break;
    case 2:
        if (f_TrySetCurrentScriptActorAnimation0() != 0) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 3:
        f_StageWindmillCutsceneActor(a);
        break;
    case 4:
        a[6]++;
        break;
    case 5:
        q = D_8014886C_s16Array;
        WH(a, 0x2E) = q[3];
        WH(a, 0x32) = q[4];
        WH(a, 0x36) = q[5];
        D_800BF9DE = 3;
        WH(g, 0x56) = 0x800;
        WH(g, 0x2E) = 0x4EE8;
        WH(g, 0x36) = 0x19CD;
        a[7] = 0;
        a[6]++;
        break;
    case 6:
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        break;
    case 7:
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        {
            u8 *t = g_CurrentScriptActor_s8Array;
            u8 *p = t + 0x2C;
            u8 *q2;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)p, 0, 1);
            WH(t, 0x56) = f_GetWindmillControllerBearing(p);
            q2 = a + 0x2C;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)q2, 0, 2);
            WH(a, 0x56) = f_GetWindmillControllerBearing(q2);
        }
        break;
    case 8:
        {
            u8 *t = g_CurrentScriptActor_s8Array;
            u8 *p = t + 0x2C;
            u8 *q2;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)p, 0, 1);
            WH(t, 0x56) = f_GetWindmillControllerBearing(p);
            q2 = a + 0x2C;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)q2, 0, 2);
            WH(a, 0x56) = f_GetWindmillControllerBearing(q2);
        }
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        break;
    case 9:
        WH(a, 0x4A) += 0x100;
        if (WH(a, 0x4A) > 0x3000) {
            WH(a, 0x4A) = 0x3000;
        }
        WW(a, 0x30) += WH(a, 0x4A) << 8;
        w = D_8014886C_s16Array;
        if (WH(a, 0x32) > w[4]) {
            f_SetActorAnimationIfChanged(a, 10, 2);
            a[6]++;
            WH(a, 0x32) = w[4];
        }
        break;
    case 10:
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        break;
    case 11:
    case 13:
        if (a[0x70] == 0) {
            f_TryStartCurrentScriptActorAnimation2();
            a[6]++;
        }
        break;
    case 12:
    case 14:
        if (f_TrySetCurrentScriptActorAnimation0() != 0) {
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 15:
        f_SetActorAnimation(g_CurrentScriptActor_s8Array, 0, 4);
        f_SetTombaAnimationIfChanged(g, 2, 4);
        a[6]++;
        break;
    case 16:
        if ((s8)a[0x70] <= 0) {
            a[6]++;
            f_ReleaseActorModelParts(a);
            f_InitializeKainenNpcActor(a);
            f_LoadActorScript(a, D_801487A0);
            f_UpdateEvent(8);
            WH(a, 0x40) = 0x3C;
        }
        break;
    case 17:
        if (--WH(a, 0x40) == 0) {
            a[0x70] = 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 18:
        switch (a[7]) {
        case 0:
            if ((s8)a[0x70] <= 0) {
                if (a[0x70] == 0xFF) {
                    a[7] = 0;
                    a[6]++;
                    D_800BF9DE = 0x16;
                } else {
                    f_TryStartCurrentScriptActorAnimation2();
                    a[7]++;
                }
            }
            break;
        case 1:
            if (f_TrySetCurrentScriptActorAnimation0() != 0) {
                a[0x70] = 1;
                a[7]--;
            }
            break;
        }
        break;
    case 19:
        D_800BF9DE = 0x17;
        f_StartCurrentScriptActorConversation();
        f_EndScriptedInteractionAudio();
        g[0x16B] = 0;
        f_RestorePreviousCameraMode();
        a[4] = 3;
        break;
    }
}

#define FH(o) M2C_FIELD(a, s16 *, o)
/* Dispatches Win's normal conversation, Golden Crab submission branches, idle reset, and the Windmill
 * completion cutscene. */
void f_HandleWinConversationState(u8 *a) {
    f_RunActorScriptInterpreter();
    f_AdvanceActorAnimationAndStoreCompletion(a);
    switch (a[5]) {
    case 0:
        f_BeginWinInteraction(a);
        break;
    case 1:
        switch (a[6]) {
        case 0:
            a[0x70] = 1;
            a[6]++;
            break;
        case 1:
            a[5] = 6;
            a[6] = 0;
            break;
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            a[0x70] = 1;
            a[6]++;
            break;
        case 1:
            if ((s8)a[0x70] <= 0) {
                a[6] = 2;
                a[7] = 0;
            }
            break;
        case 2:
            if (f_SubmitPendingGoldenCrabs(a) != 0) {
                a[0x70] = 1;
                a[5] = 6;
                a[6] = 0;
            }
            break;
        }
        break;
    case 3:
        f_HandleGoldenCrabDialogueFirstVisit(a);
        break;
    case 4:
        switch (a[6]) {
        case 0:
            a[0x70] = 1;
            a[6]++;
            break;
        case 1:
            a[5] = 6;
            a[6] = 0;
            break;
        }
        break;
    case 5:
        f_HandleGoldenCrabDialogueRepeatVisit(a);
        break;
    case 6:
        switch (a[6]) {
        case 0:
            if (a[0x71] == 0xFF) {
                a[6] = 1;
            }
            break;
        case 1:
            f_EndScriptedInteractionAudio();
            f_RestorePreviousCameraMode();
            f_SetActorAnimation(a, 1, 0);
            FH(0x2E) = D_8014886C_s16Array[0];
            FH(0x32) = D_8014886C_s16Array[1];
            FH(0x36) = D_8014886C_s16Array[2];
            a[5] = 0;
            a[6] = 0;
            break;
        }
        break;
    case 7:
        f_RunWinsWindmillCutscene(a);
        break;
    }
}

extern u8 g_EventStaticExplosion;
extern u8 D_80148884[];
/* Handles the secondary NPC interaction in Windmill interior 2. At approximate location 0x2A it selects
 * dialogue resource 0x25/0x26 from Static Explosion event state, presents it, and returns the NPC to idle
 * after closure. */
void f_HandleWindmillInteriorNpcInteraction(u8 *a)
{
    u8 *g;

    switch (a[5]) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == 2) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            if (a[0x2B] == 3 && g_TombaZone == 0x2A) {
                f_BeginScriptedInteractionAudio(1, 1);
                if (g_EventStaticExplosion == 0xFF) {
                    a[0x7A] = 0x26;
                } else {
                    a[0x7A] = 0x25;
                }
                f_LoadActorScript(a, D_80148884);
                a[0x70] = 2;
                a[6] = 0;
                a[5]++;
            }
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[5] = 0;
        }
        break;
    }
    if (a[1] != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

extern s32 g_FileTable_s32Array[];
extern u8 D_801485F8[];
extern u8 D_8014C9C0[];
/* Shared NPC actor callback. Variant 0 dispatches Win's Windmill interaction; variant 1 dispatches a nearby
 * interior dialogue path. */
void f_HandleWindmillNpcActor(u8 *a)
{
    s32 *t;
    s32 v;
    switch (a[4]) {
    case 0:
        t = g_FileTable_s32Array;
        if (f_InitializeMultiPartActorModel(a, 0x11, t[0x3C / 4], D_801485F8) != 0) {
            break;
        }
        v = t[0x50 / 4];
        a[0xB] = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        a[0xBE] = 0;
        M2C_FIELD(a, s32 *, 0x3C) = v;
        f_InitializeActorScript(a, D_8014C9C0, D_80148680);
        if (a[3] == 0) {
            M2C_FIELD(a, s16 *, 0x80) = 0xC8;
            a[0] = 1;
            M2C_FIELD(a, s16 *, 0x82) = 0x190;
            a[0x7B] = 1;
        } else {
            M2C_FIELD(a, s16 *, 0x56) = 0x800;
            a[0] = 9;
            M2C_FIELD(a, s16 *, 0x80) = 0x50;
            M2C_FIELD(a, s16 *, 0x82) = 0xA0;
            a[0x7B] = 0;
        }
        M2C_FIELD(a, s16 *, 0x84) = 0x80;
        M2C_FIELD(a, s16 *, 0x86) = 0x120;
        f_SetActorAnimation(a, a[0x7B], 0);
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_HandleWinConversationState(a);
            if (D_800BF9DE < 0x16 && f_TestAndQueueActorForRenderMode3(a) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(a);
            }
            break;
        case 1:
            f_HandleWindmillInteriorNpcInteraction(a);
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

/* Computes the bearing from the staged Windmill cutscene actor at g_CurrentScriptActor to the target, then
 * turns the staged actor toward it at step 0x100. Returns the engine turn-completion result. */
s32 f_TurnWindmillCutsceneActorTowardTarget(u8 *a) {
    u8 *t = g_CurrentScriptActor_s8Array;

    switch (a[0x78]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x42) = f_CalculateYawFromPositionToPoint(t + 0x2C, M2C_FIELD(a, s16 *, 0x2E), M2C_FIELD(a, s16 *, 0x36)) & 0xFFF;
        a[0x78]++;
        break;
    case 1:
        return f_StepActorYawTowardAngle(t, M2C_FIELD(a, s16 *, 0x42), 0x100);
    }
    return 0;
}

s32 func_8011AB84(u8 *a) {
    switch (a[0x78]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x42) = 15;
        a[0x78]++;
        g_InteriorTransition = 8;
        goto end;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x42) == 0) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

s32 func_8011ABF0(u8 *a) {
    switch (a[0x78]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x42) = 18;
        a[0x78]++;
        g_InteriorTransition = 9;
        goto end;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x42) == 0) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

s32 func_8011AC5C(u8 *a) {
    s32 i;

    a[0x5F] = 0;
    if (g_GameState.pad1[0x172] == 0) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        if (((g_GameState.pad1[0x172] >> i) & 1) && !((g_GameState.pad1[0x172] >> (i + 4)) & 1)) {
            a[0x5F] |= 1 << i;
        }
    }
    return a[0x5F];
}

/* Finds the first pending Golden Crab bit, spawns its delivered variant, sets the corresponding
 * delivered-progress bit, removes one item 0x2A with message, and returns one. */
s32 f_SubmitOnePendingGoldenCrab(u8 *a) {
    s32 i;
    s32 k;
    u8 *e;
    GameState *g;
    s32 one;

    i = 0;
    g = &g_GameState;
    one = 1;
    do {
        if ((a[0x5F] >> i) & 1) {
            k = i + 4;
            e = f_SpawnGoldenCrabOrWindmillActor(a, k);
            if (e != NULL) {
                e[0x28] |= 0x80;
                g->pad1[0x172] |= one << k;
                a[0x5F] -= one << i;
                f_RemoveItemWithMessage(0x2A, 1);
                return 1;
            }
        }
        i++;
    } while (i < 3);
    return 0;
}

typedef struct {
    s16 x, z;
} DebrisStart;
typedef struct {
    s16 x, z, r;
} DebrisFall;
extern DebrisStart D_801488C4[];
extern DebrisFall D_801488D4[];
/* Updates Windmill debris variants 10..13 through their shake, spin, fall, impact, and post-collapse states. */
void f_UpdateWindmillExplosionDebris(u8 *a) {
    switch (a[6]) {
    case 0:
        f_StartActorTimedFrameSequence(a, D_8014C808, 8);
        H_f12c(a, 0x2E) = D_801488C4[a[3] - 0xA].x;
        H_f12c(a, 0x36) = D_801488C4[a[3] - 0xA].z;
        H_f12c(a, 0x32) = -0x9CE;
        H_f12c(a, 0x5A) = 0;
        a[6]++;
        H_f12c(a, 0x40) = 0x32;
        break;
    case 1:
        if (--H_f12c(a, 0x40) == 0) {
            a[6]++;
        }
        switch (a[3] - 0xA) {
        case 0:
            H_f12c(a, 0x2E) -= 5;
            H_f12c(a, 0x36) += 5;
            break;
        case 1:
            H_f12c(a, 0x2E) -= 5;
            H_f12c(a, 0x36) -= 5;
            break;
        case 2:
            {
                u16 t = g_FrameCounter_u16;
                H_f12c(a, 0x2E) += 5;
                __asm__ volatile("");
                H_f12c(a, 0x36) -= 5;
                if (!(t & 7)) {
                    f_PlaySoundEffect(0, 5, -0xF);
                }
            }
            break;
        case 3:
            H_f12c(a, 0x2E) += 5;
            H_f12c(a, 0x36) += 5;
            break;
        }
        break;
    case 2:
        a[8] = 0xD8;
        if (a[3] >= 0xC) {
            H_f12c(a, 0x5A) = (H_f12c(a, 0x5A) - 0x80) & 0xFFF;
            if (H_f12c(a, 0x5A) < 0xC00) {
                H_f12c(a, 0x5A) = 0xC00;
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
            }
        } else {
            H_f12c(a, 0x5A) += 0x80;
            if (H_f12c(a, 0x5A) > 0x400) {
                H_f12c(a, 0x5A) = 0x400;
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
            }
        }
        break;
    case 3:
        if (a[3] == 0xA && !(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0, 5, -0xF);
        }
        H_f12c(a, 0x32) -= 0x18;
        if (D_800BF9DE == 7) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 7);
            H_f12c(a, 0x2E) = D_801488D4[a[3] - 0xA].x;
            H_f12c(a, 0x36) = D_801488D4[a[3] - 0xA].z;
            H_f12c(a, 0x5A) = D_801488D4[a[3] - 0xA].r;
            H_f12c(a, 0x32) = -0x1340;
            a[6]++;
            H_f12c(a, 0x40) = 0x1E;
        }
        break;
    case 4:
        if (--H_f12c(a, 0x40) == 0) {
            if (a[3] == 0xA) {
                D_800BF9DE = 8;
                f_PlaySoundEffect(0x8F, 5, 0);
            }
            H_f12c(a, 0x4A) = 0;
            H_f12c(a, 0x40) = a[3] * 2 - 0xA;
            a[6]++;
        }
        break;
    case 5:
        if (H_f12c(a, 0x40) != 0) {
            H_f12c(a, 0x40)--;
            break;
        }
        if (a[3] & 1) {
            H_f12c(a, 0x5A) -= 0x10;
        } else {
            H_f12c(a, 0x5A) += 0x30;
        }
        H_f12c(a, 0x5A) &= 0xFFF;
        H_f12c(a, 0x4A) += 0x100;
        if (H_f12c(a, 0x4A) > 0x2E00) {
            H_f12c(a, 0x4A) = 0x2E00;
        }
        *(s32 *)(a + 0x30) += H_f12c(a, 0x4A) << 8;
        if (H_f12c(a, 0x32) > -0x9CE) {
            H_f12c(a, 0x32) = -0x9CE;
            switch (a[3] - 0xA) {
            case 0:
                H_f12c(a, 0x2E) -= 0x96;
                H_f12c(a, 0x36) += 0x96;
                break;
            case 1:
                H_f12c(a, 0x2E) -= 0x96;
                H_f12c(a, 0x36) -= 0x96;
                break;
            case 2:
                H_f12c(a, 0x2E) += 0x96;
                H_f12c(a, 0x36) -= 0x96;
                break;
            case 3:
                H_f12c(a, 0x2E) += 0x96;
                H_f12c(a, 0x36) += 0x96;
                break;
            }
            a[6]++;
        }
        break;
    case 6:
        if (D_800BF9DE == 0xC) {
            a[6]++;
        }
        break;
    case 7:
        if (D_800BF9DE >= 0x10) {
            a[4] = 3;
        } else {
            u8 *p = a + 0x2C;
            H_f12c(a, 0x5A) = f_GetWindmillControllerBearing(p) + 0x20;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)p, 0, a[3] & 1);
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a)) {
        f_AdvanceActorTimedFrameSequence(a);
    }
}

/* Updates Windmill scene variants 3 and 7..9 before and during the collapse, including randomized falling and
 * landing motion. */
void f_UpdateWindmillFallingActor(u8 *a) {
    u32 st = D_800BF9DE;
    s32 t;

    if (st >= 4) {
        switch (a[7]) {
        case 0:
            H(a, 0x40) = 0x1E;
            a[7]++;
            break;
        case 1:
            if ((H(a, 0x32) += 8) >= -0x95B) {
                H(a, 0x32) = -0x95C;
            }
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
                switch (a[3]) {
                case 3:
                    U(a, 0x2E) -= 6;
                    U(a, 0x36) += 6;
                    break;
                case 7:
                    U(a, 0x2E) -= 6;
                    U(a, 0x36) -= 6;
                    break;
                case 8:
                    U(a, 0x2E) += 6;
                    U(a, 0x36) -= 6;
                    break;
                case 9:
                    U(a, 0x2E) += 6;
                    U(a, 0x36) += 6;
                    break;
                }
            } else {
                a[7]++;
            }
            break;
        case 2:
            if (st >= 5) {
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
                if (a[3] == 3) {
                    a[3] = 0xA;
                } else {
                    a[3] += 4;
                }
            }
            break;
        }
    } else {
        switch (a[6]) {
        case 0:
            f_StartActorTimedFrameSequence(a, D_8014C808, 8);
            H(a, 0x60) = H(a, 0x32);
            a[6]++;
            if (a[3] & 1) {
                H(a, 0x40) = 0xF;
            } else {
                H(a, 0x40) = 1;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                if (rand(st) & 1) {
                    a[6] = 2;
                    H(a, 0x4C) = 0x200;
                    H(a, 0x52) = -8;
                } else {
                    a[6] = 5;
                    H(a, 0x4C) = -0x200;
                    H(a, 0x52) = 8;
                }
            }
            break;
        case 2:
            U(a, 0x5A) = (U(a, 0x5A) - 0x10) & 0xFFF;
            W(a, 0x30) += -0x14000;
            W(a, 0x34) += H(a, 0x4C) << 8;
            if ((H(a, 0x4C) += H(a, 0x52)) < -0x200) {
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
                a[6]++;
            }
            break;
        case 3:
        case 6:
            W(a, 0x30) += 0x28000;
            if (H(a, 0x32) >= H(a, 0x60)) {
                W(a, 0x30) = H(a, 0x60) << 16;
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 8);
            }
            break;
        case 4:
            t = (U(a, 0x5A) - 0x40) & 0xFFF;
            U(a, 0x5A) = t;
            if (t < 0x40) {
                H(a, 0x4C) = -0x200;
                U(a, 0x5A) = 0;
                H(a, 0x52) = 8;
                a[6]++;
            }
            break;
        case 5:
            U(a, 0x5A) = (U(a, 0x5A) + 0x10) & 0xFFF;
            W(a, 0x30) += -0x14000;
            W(a, 0x34) += H(a, 0x4C) << 8;
            if ((H(a, 0x4C) += H(a, 0x52)) > 0x200) {
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
                a[6]++;
            }
            break;
        case 7:
            t = (U(a, 0x5A) + 0x40) & 0xFFF;
            U(a, 0x5A) = t;
            if (t >= 0xFC0) {
                H(a, 0x40) = 1;
                a[6] = 1;
                U(a, 0x5A) = 0;
            }
            break;
        }
    }
}

typedef struct { u16 x, y, z; } GcPos;
extern GcPos D_801488EC[];
extern GcPos D_80148900[];
static inline void GcSetMove(u8 *a, s32 x, s32 y, s32 z, s16 n)
{
    WH(a, 0x40) = n;
    WH(a, 0x48) = ((s16)(x - WUH(a, 0x2E)) << 8) / n;
    WH(a, 0x50) = -0x3000;
    WH(a, 0x52) = 0x300;
    WH(a, 0x4A) = ((s16)(y - WUH(a, 0x32)) << 8) / WH(a, 0x40);
    WH(a, 0x4C) = ((s16)(z - WUH(a, 0x36)) << 8) / WH(a, 0x40);
}
static inline void GcSetPos(u8 *a, s32 x, s32 y, s32 z)
{
    WUH(a, 0x2E) = x;
    WUH(a, 0x32) = y;
    WUH(a, 0x36) = z;
}
/* Animates Golden Crab submission variants 4..6 from Tomba to Win, then converts them to their
 * post-submission actor variants. */
void f_UpdateGoldenCrabSubmissionActor(u8 *a)
{
    u8 *g;
    u8 *p;
    u8 *c;
    GcPos *t;
    s32 dx, dy, dz;
    s16 r;

    a[1] = 1;
    g = g_Tomba;
    switch (a[5]) {
    case 0:
        WUH(a, 0x2E) = D_801488EC[a[3] - 4].x;
        WUH(a, 0x36) = D_801488EC[a[3] - 4].z;
        WH(a, 0x56) = f_CalculateYawFromPositionToPoint(g + 0x2C, WH(a, 0x2E), WH(a, 0x36));
        a[5]++;
        g_CameraState_mode = 8;
        GcSetPos(a, g_TombaX_u16, g_TombaY_u16, g_TombaZ_u16_2);
        f_SetCameraFocusPosition(a + 0x2C);
    case 1:
        r = f_StepWrappedAngleToward(WH(a, 0x56), WH(g, 0x56), 0x100);
        WH(g, 0x56) = r;
        if (r == WH(a, 0x56)) {
            a[5]++;
        }
        break;
    case 2:
        f_SetTombaAnimation(g, 0x98, 0);
        WH(a, 0x40) = 0xF;
        a[5]++;
        break;
    case 3:
        if (--WH(a, 0x40) == 0) {
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, WW(g, 0xDC), WW(g, 0xD0), 0);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 4:
        a[5]++;
        GcSetMove(a, D_801488EC[a[3] - 4].x, D_801488EC[a[3] - 4].y, D_801488EC[a[3] - 4].z, 0x20);
    case 5:
        WUH(a, 0x5A) = (WUH(a, 0x5A) - 0x100) & 0xFFF;
        WW(a, 0x2C) += WH(a, 0x48) << 8;
        WW(a, 0x30) += WH(a, 0x4A) << 8;
        WW(a, 0x34) += WH(a, 0x4C) << 8;
        dx = WH(a, 0x50);
        WUH(a, 0x50) += WUH(a, 0x52);
        WW(a, 0x30) += dx << 8;
        p = a + 0x2C;
        f_SetCameraFocusPosition(p);
        if (--WH(a, 0x40) == 0) {
            a[5]++;
            c = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x107, p, -0xA);
            if (c != 0) {
                c[0x28] |= 0x80;
            }
            f_PlaySoundEffect(7, 0, 0);
        }
        break;
    case 6:
        a[5]++;
        WH(a, 0x5A) = 0;
        WH(a, 0x40) = 0x14;
        a[1] = 0;
        WUH(a, 0x2E) = D_80148900[a[3] - 4].x;
        WUH(a, 0x32) = D_80148900[a[3] - 4].y;
        WUH(a, 0x36) = D_80148900[a[3] - 4].z;
        break;
    case 7:
        a[1] = 0;
        if (--WH(a, 0x40) == 0) {
            WH(a, 0x40) = 0xF;
            a[5]++;
        }
        break;
    case 8:
        WH(a, 0x32) -= 4;
        if (--WH(a, 0x40) == 0) {
            a[6] = 0;
            a[7] = 0;
            a[5]++;
        }
        break;
    case 9:
        if (g_InsideWeaponlessInterior == 0) {
            a[1] = 0;
            a[4] = 3;
        } else {
            f_UpdateWindmillFallingActor(a);
            if (D_800BF9DE == 2) {
                WH(a, 0x5A) = 0;
                a[3] += 3;
            }
        }
        break;
    }
    f_AdvanceActorTimedFrameSequence(a);
    if (a[1] != 0) {
        f_QueueClass2Or9ActorForRender(a);
    }
}

#define KSH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define KSW(p, o) (*(s32 *)((u8 *)(p) + (o)))
/* Runs the Golden Crab's short idle-hop behavior. It waits for an animation boundary, launches with
 * randomized vertical speed, lands through the common terrain probe, plays impact sound 3, and returns to the
 * normal actor phase. */
void f_UpdateGoldenCrabHopBehavior(u8 *a) {
    s32 r;
    s32 c;

    r = f_AdvanceActorTimedFrameSequence(a);
    switch (a[7]) {
    case 0:
        f_StartActorTimedFrameSequence(a, D_8014C808, 0xB);
        a[7]++;
        break;
    case 1:
        if (r != 0) {
            f_PlaySoundEffect(5, 0, 0);
            a[0x5F] = 0;
            a[0x29] = 0;
            KSH(a, 0x4A) = -((rand() & 0x7FF) + 0x2600);
            a[7]++;
        }
        break;
    case 2:
        KSW(a, 0x30) += KSH(a, 0x4A) << 8;
        if ((KSH(a, 0x4A) += 0x400) > 0x3000) {
            KSH(a, 0x4A) = 0x3000;
        }
        f_ResolveActorAreaPlanePosition(a);
        if ((c = f_ProbeActorTerrainAlongFacing(a, 0, 0x14)) == 1) {
            KSH(a, 0x4A) = 0;
            a[0x29] = c;
        }
        if (a[0x29] != 0) {
            f_PlaySoundEffect(3, 3, -0xA);
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xA);
            a[7]++;
        }
        break;
    case 3:
        if (r != 0) {
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

/* Alternate Golden Crab hop behavior used by a fixed-floor scene variant. It waits for animation, launches
 * upward, clamps to the fixed floor, changes animation, and resets its substate. */
void f_UpdateGoldenCrabFixedFloorHopBehavior(u8 *a) {
    s32 r;

    r = f_AdvanceActorTimedFrameSequence(a);
    r |= f_AdvanceActorTimedFrameSequence(a);
    switch (a[7]) {
    case 0:
        f_StartActorTimedFrameSequence(a, D_8014C808, 0xB);
        a[7]++;
        break;
    case 1:
        if (r != 0) {
            KSH(a, 0x4A) = -((rand() & 0x7FF) + 0x2600);
            a[7]++;
        }
        break;
    case 2:
        KSW(a, 0x30) += KSH(a, 0x4A) << 8;
        if ((KSH(a, 0x4A) += 0x400) > 0x3000) {
            KSH(a, 0x4A) = 0x3000;
        }
        if (KSH(a, 0x32) >= -0x7BC) {
            KSH(a, 0x32) = -0x7BC;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xA);
            a[7]++;
        }
        break;
    case 3:
        if (r != 0) {
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

#define KSH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define KSW(p, o) (*(s32 *)((u8 *)(p) + (o)))
/* Updates a Kainen's House scene actor through falling, impact, idle, and removal states keyed to rescue
 * progress 0x11 and 0x12. */
void f_UpdateKainenHouseSceneActor(u8 *a) {
    s32 r;

    if (f_TestAndQueueActorForRender(a) == 0) {
        return;
    }
    r = f_AdvanceActorTimedFrameSequence(a);
    switch (a[5]) {
    case 0:
        f_StartActorTimedFrameSequence(a, D_8014C808, 0xB);
        a[5]++;
        break;
    case 1:
        if (r != 0) {
            KSH(a, 0x4A) = -((rand() & 0x7FF) + 0x2600);
            a[5]++;
        }
        break;
    case 2:
        KSW(a, 0x30) += KSH(a, 0x4A) << 8;
        KSH(a, 0x4A) += 0x400;
        if (KSH(a, 0x32) >= -0x7BC) {
            KSH(a, 0x32) = -0x7BC;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xA);
            a[5]++;
        }
        break;
    case 3:
        if (r != 0) {
            KSH(a, 0x40) = rand() & 0x1F;
            a[5]++;
        }
        break;
    case 4:
        if (D_800BF9E0 >= 0x11) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 7);
            a[5]++;
        } else if (--KSH(a, 0x40) <= 0) {
            a[5] = 0;
        }
        break;
    }
    if (D_800BF9E0 >= 0x12) {
        a[4] = 3;
    }
}

/* Collects one Golden Crab: queues the count message, adds item 0x2A, sets its collected bit, and starts
 * event 8 after all three.\n\nEvent ownership atlas: starts 0x08 Win's Windmill!; completes 0x07 Collect the
 * Golden Crabs!. */
void f_CollectGoldenCrab(u8 *a) {
    GameState *g;
    u8 v;

    if (D_800BF80D == 0) {
        g = &g_GameState;
        v = g->pad1[0x172];
        f_QueueResourceMessage((v & 1) + ((v >> 1) & 1) + ((v >> 2) & 1) + 0x26, 0x42);
        f_DespawnGrabbedItem(a);
        f_AddItemWithoutMessage(0x2A, 1);
        v = g->pad1[0x172] |= 1 << a[3];
        if ((v & 3) == 3) {
            g->pad1[0x174] = 7;
        }
        if ((v & 7) == 7) {
            f_UpdateEvent(7);
            f_StartEvent(8);
        }
    }
    a[4] = 3;
}

typedef struct {
    s16 x, y, z;
    u8 b;
    u8 pad;
} GCrabPos;
extern GCrabPos D_80148914[];
typedef struct {
    s16 x, y, z, pad;
} GCrabVec;
static inline void gcrab_idle(u8 *a) {
    s32 r;

    if (g_Tomba_zone >= 0x1A && f_TestAndQueueActorForRenderMode1(a) != 0) {
        switch (a[6]) {
        case 0:
            r = rand() & 7;
            if (r == 0) {
                a[6] = 2;
            } else if (r < 5) {
                a[6] = 1;
            }
            a[7] = 0;
            break;
        case 1:
            f_UpdateGoldenCrabHopBehavior(a);
            break;
        case 2:
            f_AdvanceActorTimedFrameSequence(a);
            switch (a[7]) {
            case 0:
                f_StartActorTimedFrameSequence(a, D_8014C808, 7);
                H_f12c(a, 0x40) = (rand() & 0x1F) + 0x20;
                a[7]++;
                break;
            case 1:
                if (--H_f12c(a, 0x40) == 0) {
                    a[6] = 0;
                    a[7] = 0;
                }
                break;
            }
            break;
        }
    }
}
/* Shared callback for Golden Crab pickup and Windmill scene actor variants. Routes variants 0..13 to
 * collection, submission, and collapse animation handlers. */
void f_HandleGoldenCrabAndWindmillActor(u8 *a) {
    GCrabVec v;
    GCrabPos *e;
    s32 k;
    u8 *p;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        *(s32 *)(a + 0x3C) = g_FileTableEntry10;
        a[0xD] = 0;
        H_f12c(a, 0x5C) = 0;
        a[0xB] = 0x10;
        a[0x47] = 0;
        H_f12c(a, 0x5A) = 0;
        f_StartActorTimedFrameSequence(a, D_8014C808, 8);
        H_f12c(a, 0x80) = 0x32;
        H_f12c(a, 0x82) = 0x64;
        H_f12c(a, 0x84) = 0x46;
        H_f12c(a, 0x86) = 0x64;
        a[0x29] = 0;
        H_f12c(a, 0x60) = 0;
        H_f12c(a, 0x62) = 0;
        k = a[3];
        switch (k) {
        case 0:
        case 1:
            e = &D_80148914[k];
            a[0] = 1;
            H_f12c(a, 0x2E) = e->x;
            H_f12c(a, 0x32) = e->y;
            H_f12c(a, 0x36) = e->z;
            a[0x2A] = e->b;
            break;
        case 3:
            if (g_EventWinsWindmill == 0xFF) {
                a[4] = k;
            }
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            gcrab_idle(a);
            break;
        case 1:
            gcrab_idle(a);
            break;
        case 2:
            p = *(u8 **)(a + 0x10);
            v.x = -2;
            v.y = 0;
            v.z = -0x16;
            f_PositionActorFromModelParts(a, 1, *(s32 *)(p + 0xDC), *(s32 *)(p + 0xDC), &v);
            f_AdvanceActorTimedFrameSequence(a);
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            break;
        case 3:
        case 7:
        case 8:
        case 9:
            f_UpdateWindmillFallingActor(a);
            f_AdvanceActorTimedFrameSequence(a);
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            break;
        case 4:
        case 5:
        case 6:
            f_UpdateGoldenCrabSubmissionActor(a);
            break;
        case 10:
        case 11:
        case 12:
        case 13:
            f_UpdateWindmillExplosionDebris(a);
            break;
        case 20:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateKainenHouseSceneActor(a);
            }
            break;
        }
        a[0x29] = 0;
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[5]) {
        case 0:
        case 2:
            f_CollectGoldenCrab(a);
            break;
        case 1:
            if (a[6] == 0) {
                a[6] = 1;
                H_f12c(a, 0x5A) = 0;
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_HandleGoldenCrabAndWindmillActor();
void f_HandleRopeSwingActor();
void f_HandleCurvedSupportContactActor();
void f_HandleCurvedSupportSceneryActor();
/* Spawns f_HandleGoldenCrabAndWindmillActor with the requested variant. Variants 0..2 are Golden Crab pickups
 * and 4..6 are used for their submission animation. */
u8 *f_SpawnGoldenCrabOrWindmillActor(s32 a, u8 b) {
    u8 *p = f_AllocateActorRecordByType(0, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = f_HandleGoldenCrabAndWindmillActor;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x2] = 4;
    p[0x3] = b;
    return p;
}

#define NH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define NW(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s8 D_800BF9EB;
extern u8 *D_800BF860;
extern u8 D_80148924[];
extern u8 D_80148974[];
extern u8 D_801489A4[];
extern u8 D_8014DC2C[];
/* Handles the Star-shaped Cog conversation that raises the town net bridge. On completion it spawns two
 * Golden Crab actors, sets g_GoldenCrabsProgress2 to 2, and sets g_NetBridgeRaised. */
void f_HandleNetBridgeRaiseNpcInteraction(u8 *a) {
    u8 *g;
    u8 *p;
    s32 n;
    u8 *e;

    switch (a[5]) {
    case 0:
        D_800BF9EB = 0;
        a[0] = 9;
        NW(a, 0x2C) = 0x3A340000;
        NW(a, 0x30) = 0xF5E20000;
        NW(a, 0x34) = 0x03840000;
        a[0x2A] = 0xC;
        NH(a, 0x56) = 0;
        a[0x46] = 6;
        f_StartActorSkeletalAnimation(a, D_8014DC2C, 6);
        a[5]++;
        break;
    case 1:
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 1 && f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            g_GameState.pad1[0x17A] = 0;
            if (g_GameState.itemCounts[0x24] != 0) {
                f_BeginScriptedInteractionAudio(1, 1);
            } else {
                f_BeginScriptedInteractionAudio(1, 3);
            }
            D_800BF860 = a;
            if (g_GameState.pad1[0x170] == 0) {
                f_InitializeActorScript(a, D_8014DC2C, D_80148924);
                g_GameState.pad1[0x170] = 1;
                n = 2;
            } else if (g_GameState.itemCounts[0x24] != 0) {
                e = g_CameraState_u8Array;
                f_SetCameraMode(1);
                NW(e, 0x38) = 0x393A0000;
                NW(e, 0x3C) = 0xF5740000;
                NW(e, 0x40) = 0x02EE0000;
                NH(e, 0x6E) = 0x10E;
                NH(e, 0x70) = 0x9C4;
                NH(e, 0x6C) = 0x420;
                e[0x66] = 0;
                f_ConfigureScriptActorConversation(0xD, 8, 0x8B);
                a[0] = 2;
                f_InitializeActorScript(a, D_8014DC2C, D_801489A4);
                n = 0xA;
                a[0x70] = 2;
            } else {
                f_InitializeActorScript(a, D_8014DC2C, D_80148974);
                n = 2;
            }
            a[5] = n;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            if (g_GameState.itemCounts[0x24] != 0) {
                a[0] = 2;
                f_InitializeActorScript(a, D_8014DC2C, D_801489A4);
                a[0x70] = 2;
                a[5] = 0xA;
            } else {
                f_RestorePreviousCameraMode();
                g_GameState.pad1[0x17A] = 2;
                a[5] = 3;
            }
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (D_800BF830 == 0xFF) {
            f_EndScriptedInteractionAudio();
            a[5] = 1;
        }
        break;
    case 10:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            p = f_AllocateActor(0, 3, 2, 3);
            if (p != NULL) {
                *(void **)(p + 0x1C) = f_HandleTownCreatureActor;
                p[3] = 0x81;
                NH(p, 0x2E) = 0x385A;
                NH(p, 0x32) = -0x98C;
                NH(p, 0x36) = 0x1801;
            }
            f_SpawnGoldenCrabOrWindmillActor(0, 0);
            f_SpawnGoldenCrabOrWindmillActor(0, 1);
            g_GameState.pad1[0x174] = 2;
            g_GameState.pad1[0x17E] = 1;
            a[4] = 2;
        }
        break;
    }
    if (a[5] >= 2) {
        f_RunActorScriptInterpreter(a);
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_800BF9EB_u8;
extern u8 D_80148C7C[];
extern u8 D_80148CC4[];
/* Handles the companion Fishermen's Town dialogue branch. Its responses depend on Small Fish, drying-fish,
 * Windmill, Crab Basket, and Golden Crab quest state. */
void f_HandleFishermanQuestDialogue(u8 *a)
{
    u8 *g;
    u8 *tbl;
    u8 v;

    switch (a[5]) {
    case 0:
        D_800BF9EB_u8 = 0;
        a[0] = 9;
        W_d1fb(a, 0x2C) = 0x3A340000;
        W_d1fb(a, 0x30) = 0xF5E20000;
        W_d1fb(a, 0x34) = 0x03840000;
        H_f12c(a, 0x56) = 0x800;
        a[0x2A] = 0xC;
        a[0x46] = 0;
        f_StartActorSkeletalAnimation(a, D_8014DC2C, 0);
        a[5]++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            g = g_GameState_u8Array_2;
            if (g[0x4C] != 0xFF) {
                if (g[0x4A] != 0xFF) {
                    v = 0x11;
                } else if (g[0x4B] != 0xFF) {
                    v = 0x12;
                } else {
                    v = 0x13;
                }
                tbl = D_80148C7C;
            } else {
                if (g[0x92] == 0) {
                    v = g[0x2BB] != 0;
                } else if (g[0x92] == 0xFF) {
                    v = 3;
                } else if (g[0x17A] == 0) {
                    v = 1;
                } else {
                    v = 2;
                }
                tbl = D_80148CC4;
            }
            a[0x7A] = v;
            f_InitializeActorScript(a, D_8014DC2C, tbl);
            a[0x70] = 2;
            a[5] = 2;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[5] = 1;
        } else {
            f_RunActorScriptInterpreter(a);
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 g_IntroCutscene;
extern s32 g_FileTableEntry19;
void f_UpdateFishermanNpcModel(u8 *a);
/* Shared lifecycle callback for two Fishermen's Town NPC variants. Variant 0 runs the net-bridge-raising
 * interaction and variant 1 runs the related town quest dialogue. */
void f_HandleFishermanNpcActor(u8 *a)
{
    s32 v;

    switch (a[4]) {
    case 0:
        if (g_IntroCutscene >= 4) {
            v = g_FileTableEntry19;
            a[0xB] = 0x40;
            M2C_FIELD(a, s16 *, 0x80) = 0x64;
            M2C_FIELD(a, s16 *, 0x82) = 0xC8;
            M2C_FIELD(a, s16 *, 0x84) = 0xC0;
            M2C_FIELD(a, s16 *, 0x58) = 0;
            M2C_FIELD(a, s16 *, 0x56) = 0;
            M2C_FIELD(a, s16 *, 0x54) = 0;
            a[0] = 1;
            a[0x2B] = 0;
            M2C_FIELD(a, s16 *, 0x86) = 0x150;
            a[5] = 0;
            M2C_FIELD(a, s32 *, 0x3C) = v;
            a[4]++;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_HandleNetBridgeRaiseNpcInteraction(a);
            break;
        case 1:
            f_HandleFishermanQuestDialogue(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        f_UpdateFishermanNpcModel(a);
        break;
    case 2:
        a[4]++;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern void *g_FileTableEntry15;
extern u8 D_8014BFB4[];
/* Loads the Fishermen's Town NPC model while the actor is active and releases it when the actor becomes
 * inactive. */
void f_UpdateFishermanNpcModel(u8 *a) {
    switch (a[7]) {
    case 0:
        if (a[1] != 0 && f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry15, D_8014BFB4) == 0) {
            a[7]++;
        }
        break;
    case 1:
        if (a[1] == 0) {
            f_ReleaseActorModelParts(a);
            a[7]--;
        }
        break;
    }
}

s32 func_8011CDB8(u8 *a) {
    switch (a[0x78]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x72) = 5;
        a[0x78]++;
        break;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x72) == 0) {
            g_InteriorTransition = 7;
            M2C_FIELD(a, s16 *, 0x72) = 20;
            a[0x78]++;
        }
        break;
    case 2:
        if (--M2C_FIELD(a, s16 *, 0x72) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Starts event 0x4E when actor field +0x7A reports ready, then returns one for the owning callback
 * sequence.\n\nEvent ownership atlas: starts 0x4E Let's Make Dried Fish. */
s32 f_StartDryingFishEventIfActorReady(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x7A) == 1) {
        f_StartEvent(0x4E);
    }
    return 1;
}

/* Advances one of the two Kainen rescue dialogue/animation passes. The passes set progress 2 or 0x0C and wait
 * for 3 or 0x0D. */
void f_AdvanceKainenHouseRescueSequence(u8 *a, s32 f) {
    s16 v[6];
    u8 *p;
    s32 ok;
    s32 n;
    u8 *g;
    u8 c;

    switch (a[7]) {
    case 0:
        if (a[0x70] == 0 && (g = (u8 *)g_SceneState, g[2] == 0)) {
            *(u8 **)(g + 0x58) = a;
            a[0x70] = 2;
            a[7]++;
        }
        break;
    case 1:
        if (a[0x70] == 0) {
            if ((s16)f == 0) {
                D_800BF9E0 = 2;
            } else {
                D_800BF9E0 = 0xC;
            }
            a[7]++;
        }
        break;
    case 2:
        ok = 0;
        if ((s16)f == 0) {
            ok = D_800BF9E0 == 3;
        } else if (D_800BF9E0 == 0xD) {
            ok = 1;
        }
        if (ok) {
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            a[0x70] = 2;
            a[7]++;
        }
        break;
    case 3:
        if (a[0x70] == 0) {
            a[0x47] = 0;
            a[0x70] = 2;
            a[7]++;
        }
        break;
    case 4:
        if (a[0x70] == 0) {
            a[0x47] = 1;
            a[0x70] = 2;
            a[7]++;
        }
        break;
    case 5:
        if (a[0x70] == 0) {
            H_f12c(a, 0x40) = 5;
            a[7]++;
        }
        break;
    case 6:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
                p = *(u8 **)(a + 0xDC);
            } else {
                p = *(u8 **)(a + 0xD0);
            }
            v[1] = H_f12c(p, 0x2C);
            v[3] = H_f12c(p, 0x30);
            v[5] = H_f12c(p, 0x34);
            f_SpawnTransientEffectAtFixedPosition(0xE, v, 0);
        }
        if (--H_f12c(a, 0x40) == 0) {
            c = a[0x18];
            if ((s16)f == 0) {
                n = c + 8;
            } else {
                n = c + 0xC;
            }
            a[0x1A] = n;
            a[0x18] = a[0x19] = *(volatile u8 *)(a + 0x1A);
            if ((s8)a[0x18] < 0) {
                a[0x1A] = 0x7F;
                a[0x19] = 0x7F;
                a[0x18] = 0x7F;
                a[0x70] = 2;
                a[0xD] &= 0xFD;
                a[7]++;
                return;
            }
            H_f12c(a, 0x40) = 5;
        }
        break;
    }
}

typedef struct { u8 b[4]; } Ki4;
extern Ki4 D_80109954;
extern s16 D_1F8000D2;
extern s32 g_SceneState_s32;
extern u8 D_80149174[];
extern u8 D_8014932C[];
extern u8 D_8014924C[];
extern u8 D_801491D4[];
extern u8 D_80149204[];
extern u8 D_801491AC[];
extern u8 D_80148D74[];
extern u8 D_80148EC4[];
#define KH40(a) (*(s16 *)((a) + 0x40))
#define KP14(a) (*(u8 **)((a) + 0x14))
/* Main Kainen interaction state machine for the burning-house rescue, including approach dialogue, bucket
 * checks, and both rescue passes.\n\nEvent ownership atlas: script completes 0x02 Go to the Burning House!. */
void f_HandleKainenInteraction(u8 *a)
{
    Ki4 tb = D_80109954;
    s32 s;
    u8 *g;

    s = a[5];
    switch (s) {
    case 0:
        if (g_IntroCutscene == 2 || g_TombaZone != 10 || D_1F8000D2 >= 0x1B58) {
            if (f_TestAndQueueActorForRender(a) != 0) {
                if (a[0x2B] == 3) {
                    if (g_TombaZone == 10) {
                        s = 1;
                        goto got;
                    }
                } else if ((g_SceneState_s32 & 0xFFFF0000) == 0x63010000) {
                    s = 2;
                    goto got;
                }
                s = 0;
            got:
                if (s != 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                    switch (s) {
                    case 1:
                        f_LoadActorScript(a, D_80149174);
                        a[6] = 0;
                        break;
                    case 2:
                        f_LoadActorScript(a, D_8014932C);
                        a[6] = 1;
                        break;
                    }
                    a[0x70] = 2;
                    a[5] = 1;
                } else {
                    if (--KH40(a) <= 0) {
                        f_SetActorAnimationIfChanged(a, tb.b[rand() & 3], 4);
                        KH40(a) = (rand() & 0x1F) + 0x10;
                    }
                }
            }
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            g = g_GameState_u8Array_2;
            if (g[0x170] < 10) {
                if (g[0x2A7] == 0) {
                    if (g[0x46] != 0xFF) {
                        f_LoadActorScript(a, D_8014924C);
                    } else {
                        f_LoadActorScript(a, D_801491D4);
                    }
                } else {
                    f_LoadActorScript(a, D_80149204);
                }
                a[6] = 10;
            } else {
                a[0x7A] = 5;
                f_LoadActorScript(a, D_801491AC);
                a[6] = 10;
            }
            a[0x70] = 2;
            break;
        case 1:
            if (D_800BF9E0 == 0) {
                f_LoadActorScript(a, D_80148D74);
                a[5] = 2;
            } else {
                f_LoadActorScript(a, D_80148EC4);
                a[5] = 3;
            }
            a[0x70] = 2;
            a[7] = 0;
            a[0x47] = 1;
            break;
        case 10:
            KH40(a) = 0x20;
            a[5] = 0;
            break;
        }
        break;
    case 2:
        switch (a[7]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            f_AdvanceKainenHouseRescueSequence(a, 0);
            break;
        case 7:
            if (a[0x70] == 0xFF) {
                KH40(a) = 0x1E;
                a[5] = 0;
            }
            break;
        }
        goto tail;
    case 3:
        switch (a[7]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            f_AdvanceKainenHouseRescueSequence(a, 1);
            break;
        case 7:
            if (a[0x70] == 0) {
                KP14(a) = f_SpawnGoldenCrabOrWindmillActor((s32)a, 2);
                a[0x70] = 2;
                a[7]++;
            }
            break;
        case 8:
            if (a[0x70] == 0) {
                f_SetActorAnimationIfChanged(a, 0, 4);
                KP14(a)[4] = 2;
                KP14(a)[5] = 2;
                KP14(a) = 0;
                a[0x70] = 2;
                a[7]++;
            }
            break;
        case 9:
            if (a[0x70] == 0xFF) {
                a[5] = 0;
                a[3] = 1;
            }
            break;
        }
    tail:
        if (a[0x47] != 0) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80148D2C[];
static inline s32 f_InitializeKainenNpcActor_inl(u8 *a) {
    AreaStateF58 *g = (AreaStateF58 *)g_FileTable;
    s32 t;

    if (f_InitializeMultiPartActorModel(a, 0xD, g->unk60, D_8014C0BC) == 0) {
        t = g->unk64;
        M2C_FIELD(a, u8 **, 0x7C) = D_8014DE54;
        M2C_FIELD(a, s32 *, 0x3C) = t;
        return 1;
    }
    return 0;
}
/* Shared Kainen NPC callback. Variant 0 dispatches the rescue interaction; variant 1 handles the nearby
 * post-Windmill dialogue actor. */
void f_HandleKainenNpcActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeKainenNpcActor_inl(a) == 0) {
            break;
        }
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x50;
        *(s16 *)(a + 0x82) = 0xA0;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x86) = 0x120;
        *(s32 *)(a + 0x2C) = 0x26DE0000;
        *(s32 *)(a + 0x30) = 0xFC040000;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s32 *)(a + 0x34) = 0x16440000;
        switch (a[3]) {
        case 0:
            *(s16 *)(a + 0x56) = 0xC00;
            a[0x7B] = 7;
            break;
        case 1:
            *(s16 *)(a + 0x56) = 0x400;
            a[0x7B] = 0;
            break;
        }
        f_SetActorAnimation(a, a[0x7B], 0);
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_HandleKainenInteraction(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (g_TombaZone == 10 && g_TombaX < 0x1F40) {
                    break;
                }
                if (f_TestAndQueueActorForRender(a) == 0) {
                    if (g_EventWinsWindmill == 0xFF) {
                        a[4] = 3;
                    }
                } else if (a[0x2B] == 3) {
                    a[0x7A] = 0x14;
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_80148D2C);
                    a[0x70] = 2;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
                if (a[0x70] == 0xFF) {
                    a[5]--;
                }
                break;
            }
            f_RunActorScriptInterpreter(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
            f_UpdateKainenNpcModelParts(a);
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

extern u8 *g_FileTableEntry24;
extern u8 D_8014934C[];
/* Selects Kainen model-part pointers from the current animation frame table and assigns them to the actor's
 * two child models. */
void f_UpdateKainenNpcModelParts(u8 *a) {
    u8 *base = g_FileTableEntry24;
    s32 *t = (s32 *)(base + 4);
    s32 v;

    switch (D_8014934C[a[0x46]]) {
    case 0:
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xD0), u8 **, 0x40) = base + t[4];
        v = t[7];
        break;
    case 1:
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xD0), u8 **, 0x40) = base + t[13];
        v = t[14];
        break;
    default:
        return;
    }
    M2C_FIELD(M2C_FIELD(a, u8 **, 0xDC), u8 **, 0x40) = base + v;
}

/* Loads and attaches the Kainen NPC model resources. Returns nonzero when initialization succeeds. */
s32 f_InitializeKainenNpcActor(u8 *a) {
    AreaStateF58 *g = (AreaStateF58 *)g_FileTable;
    s32 t;

    if (f_InitializeMultiPartActorModel(a, 0xD, g->unk60, D_8014C0BC) == 0) {
        t = g->unk64;
        M2C_FIELD(a, u8 **, 0x7C) = D_8014DE54;
        M2C_FIELD(a, s32 *, 0x3C) = t;
        return 1;
    }
    return 0;
}

void f_HandleKainenNpcActor();
/* Allocates a Kainen NPC actor, installs the shared Kainen callback, stores the requested variant, and links
 * variant 0 to the parent's embedded position record. */
u8 *f_SpawnKainenNpcActor(u8 *a0, s32 a1) {
    u8 *r;

    if ((r = f_AllocateActorRecordByType(3, 9, 0)) == NULL) {
        return NULL;
    }
    r[2] = 6;
    r[3] = a1;
    *(void **)(r + 0x1C) = f_HandleKainenNpcActor;
    if (r[3] == 0) {
        *(void **)(r + 0x10) = a0 + 0x60;
    }
    return r;
}

void f_ApplyFeedChicksSceneActorOwnerCommand(void *arg0);
void f_UpdateFeedChicksSceneActorPhase1(u8 *a);
void f_UpdateFeedChicksActorCollisionType(u8 *a);
/* Shared lifecycle callback used by the Feed the Chicks controller. Variants 0/1/3 are area-selected quest
 * NPC forms, variant 5 handles the Nishiki Wing branch, and variant 6 is a restored fed-chick nest visual. */
void f_HandleFeedChicksSceneActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        f_InitializeFeedChicksSceneActor(a);
        return;
    case 1:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            switch (a[5]) {
            case 0:
                f_AdvanceActorSkeletalAnimation(a);
                if (a[3] == 3 || (g_UsingItem == 0 && g_ScriptedInteractionMode == 0)) {
                    if (a[3] & 1) {
                        f_UpdateFeedChicksActorEndpointTransit(a);
                    } else {
                        f_UpdateFeedChicksActorSplinePatrol(a);
                    }
                    f_ApplyFeedChicksSceneActorOwnerCommand(a);
                }
                break;
            case 1:
                if (a[3] == 3) {
                    f_UpdateFeedChicksNetBridgeActorSequence(a);
                    f_ApplyFeedChicksSceneActorOwnerCommand(a);
                } else if (g_UsingItem == 0 && g_ScriptedInteractionMode == 0) {
                    f_UpdateFeedChicksActorRoaming(a);
                    f_ApplyFeedChicksSceneActorOwnerCommand(a);
                }
                break;
            case 2:
                if (g_UsingItem == 0) {
                    f_UpdateFeedChicksActorTombaReaction(a);
                }
                break;
            case 3:
                if (a[3] == 3 || (g_UsingItem == 0 && g_ScriptedInteractionMode == 0)) {
                    f_UpdateFeedChicksActorRecoveryOrExit(a);
                    f_AdvanceActorSkeletalAnimation(a);
                    f_AdvanceActorSkeletalAnimation(a);
                    f_AdvanceActorSkeletalAnimation(a);
                }
                break;
            case 4:
                f_UpdateFeedChicksActorAmbientAnimation(a);
                f_ApplyFeedChicksSceneActorOwnerCommand(a);
                break;
            case 5:
                f_AdvanceActorSkeletalAnimation(a);
                f_UpdateNishikiWingNestSequence(a);
                break;
            }
        }
        a[0x29] = 0;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode == 0) {
                f_UpdateFeedChicksActorLaunchAndReset(a);
            }
            break;
        case 1:
            f_UpdateFeedChicksSceneActorPhase1(a);
            break;
        case 11:
            f_UpdateFeedChicksActorCollisionType(a);
            if (f_SpawnIceCandyPickup(a, 0, 0) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
            f_UpdateFeedChicksActorKnockbackAndDespawn(a);
            break;
        case 3:
        case 9:
        case 10:
            break;
        }
        a[0x29] = 0;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        if (a[0x1B] & 0x40) {
            a[0x1B] &= ~0x40;
        } else {
            M2C_FIELD(M2C_FIELD(a, u8 **, 0x10), s32 *, 0xC) = 0;
            f_DestroyActor(a);
        }
        break;
    }
}

extern u8 D_8014E1A4[];
extern u8 D_80149358[];
extern s16 *D_80149460_s16PtrArray[];
#define FH(o) M2C_FIELD(a, s16 *, o)
/* Loads the shared model resources and initializes position, animation, scale, color, and starting phase for
 * Feed the Chicks scene-actor variants 0, 1, 3, 5, and 6. */
void f_InitializeFeedChicksSceneActor(u8 *a) {
    s32 *g = g_FileTable_s32Array;
    s16 *p;
    u8 *b;
    s32 t;

    if (f_InitializeMultiPartActorModel(a, 0xF, g[0x68 / 4], D_80149358) != 0) {
        return;
    }
    t = g[0x6C / 4];
    a[0] = 1;
    FH(0x80) = 0x78;
    FH(0x82) = 0xF0;
    FH(0x84) = 0x28;
    FH(0x86) = 0x50;
    FH(0xBC) = 0x1000;
    FH(0xBA) = 0x1000;
    FH(0xB8) = 0x1000;
    a[0xB] = 0;
    FH(0x70) = 0;
    M2C_FIELD(a, s32 *, 0x3C) = t;
    a[4]++;
    switch (a[3]) {
    case 0:
        switch (FH(0x6C)) {
        case 13:
            FH(0x70) = 1;
        case 9:
            FH(0x6E) = 0x101;
            break;
        case 4:
        case 17:
            FH(0x6E) = 0xA0A;
            break;
        }
        p = D_80149460_s16PtrArray[a[3]];
        p += 0x21;
        FH(0x2E) = *p++;
        FH(0x32) = p[0];
        FH(0x36) = p[1];
        FH(0x60) = 0xB;
        FH(0x62) = 0;
        FH(0x64) = 4;
        FH(0x40) = (rand() & 7) + 3;
        FH(0x56) = f_ResolveFeedChicksActorFacingAngle(a, 1) & 0xFFF;
        f_StartActorSkeletalAnimation(a, D_8014E1A4, 1);
        break;
    case 1:
    case 3:
        p = D_80149460_s16PtrArray[a[3]];
        FH(0x2E) = *p++;
        FH(0x32) = p[0];
        FH(0x36) = p[1];
        FH(0x60) = 0;
        FH(0x6E) = 0x1110;
        FH(0x56) = f_ResolveFeedChicksActorFacingAngle(a, 1) & 0xFFF;
        f_StartActorSkeletalAnimation(a, D_8014E1A4, 1);
        break;
    case 5:
        a[0] = 2;
        FH(0x2E) = 0x1040;
        FH(0x32) = -0xB40;
        FH(0x36) = 0x1C20;
        a[0x2A] = 3;
        FH(0x56) = 0x400;
        FH(0x40) = 0x78;
        f_StartActorSkeletalAnimation(a, D_8014E1A4, 5);
        a[5] = 4;
        break;
    case 6:
        a[0] = 2;
        a[0x2A] = 3;
        FH(0x2E) = 0x1040;
        FH(0x32) = -0xABC;
        if (FH(0x68) != 0) { s32 q = 0x1B41; FH(0x36) = q; } else { FH(0x36) = 0x1BD1; }
        if (a[0x5E] == 0) {
            f_SetActorRenderTint(a, 0x40, 0x80, 0x8A);
        } else {
            f_SetActorRenderTint(a, 0x8A, 0x60, 0x50);
        }
        FH(0x56) = 0xC00;
        FH(0xBC) = 0x800;
        FH(0xBA) = 0x800;
        FH(0xB8) = 0x800;
        f_StartActorSkeletalAnimation(a, D_8014E1A4, 5);
        a[5] = 5;
        break;
    }
    b = a;
    M2C_FIELD(b, s16 *, 0x54) = 0;
    M2C_FIELD(b, s16 *, 0x58) = 0;
    M2C_FIELD(b, s16 *, 0x4E) = 0;
    b[0x2B] = 0;
    f_UpdateActorScaledOffsetModelTransforms(b);
}

#define FU(o) M2C_FIELD(a, u16 *, o)
/* Runs active phase 0 for even Feed Chicks scene-actor variants. It advances the twenty-point spline, turns
 * at configured route boundaries, alternates route indices 4/9/13/17, and transitions to roaming when a
 * spline lap reaches its handoff state. */
void f_UpdateFeedChicksActorSplinePatrol(u8 *a) {
    s32 r;

    r = f_AdvanceFeedChicksActorSpline(a);
    if ((s16)r != 0) {
        if (--FH(0x40) == 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x95, 0, 0);
            }
            FH(0x40) = (rand() & 7) + 5;
        }
        switch (FH(0x60)) {
        case 3:
        case 8:
        case 12:
        case 16:
            a[0] = 1;
            break;
        case 5:
        case 10:
        case 14:
        case 18:
            a[0] = 2;
            break;
        }
    }
    switch (a[6]) {
    case 0:
        f_UpdateFeedChicksActorTilt(a, (s16)r, 0);
        if (FH(0x60) == FH(0x6C) - 1 && FH(0x62) == 0) {
            if (FH(0x70) != 0) {
                FH(0x70) = 0;
                break;
            }
            switch (FH(0x6C)) {
            case 9:
            case 13:
                a[0x2A] = 1;
                FH(0x6E) = 0x101;
                break;
            case 4:
            case 17:
                a[0x2A] = 0xA;
                FH(0x6E) = 0xA0A;
                break;
            }
            FH(0x66) = f_ResolveFeedChicksActorFacingAngle(a, 0);
            FH(0x50) = f_GetFeedChicksActorTurnStep(a, 2);
            a[6]++;
        }
        break;
    case 1:
        f_UpdateFeedChicksActorTilt(a, (s16)r, 1);
        if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
            FU(0x66) &= 0xFFF;
            FU(0x56) = FU(0x66);
            a[6]++;
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateFeedChicksActorTilt(a, (s16)r, 2);
        if (FH(0x60) == FH(0x6C) && FH(0x62) == 0) {
            a[5] = 1;
            a[6] = 0;
        }
        break;
    case 3:
        if (FH(0x42) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorSkeletalAnimation(a);
        }
        if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 1, 8);
            FU(0x66) &= 0xFFF;
            FU(0x56) = FU(0x66);
            switch (FH(0x6C)) {
            case 4:
                FH(0x6C) = 0xD;
                break;
            case 9:
                FH(0x6C) = 0x11;
                break;
            case 13:
                FH(0x6C) = 4;
                break;
            case 17:
                FH(0x6C) = 9;
                break;
            }
            FH(0x40) = (rand() & 7) + 3;
            a[6] = 0;
        }
        break;
    }
}

#define FU(o) M2C_FIELD(a, u16 *, o)
/* Runs active phase 0 for odd actor variants. It builds normalized motion between the variant's two table
 * endpoints, turns before each transit, and either returns to roaming or retires after the configured pass. */
void f_UpdateFeedChicksActorEndpointTransit(u8 *a) {
    s16 dx, dy, dz;
    s16 *p;
    s32 len;

    switch (a[6]) {
    case 0:
        switch (a[7]) {
        case 0:
            p = D_80149460_s16PtrArray[a[3]];
            p += 3;
            dx = *p++;
            dy = p[0];
            dz = p[1];
            FH(0x44) = 0x2000;
            a[7] = 0;
            a[6]++;
            dx -= FU(0x2E);
            dy -= FU(0x32);
            dz -= FU(0x36);
            break;
        case 1:
            p = D_80149460_s16PtrArray[a[3]];
            dx = *p++;
            dy = p[0];
            dz = p[1];
            a[6] = 2;
            FH(0x44) = 0x1000;
            dx -= FU(0x2E);
            dy -= FU(0x32);
            dz -= FU(0x36);
            break;
        }
        len = SquareRoot0(dx * dx + dy * dy + dz * dz);
        dx = (dx << 8) / len;
        dy = (dy << 8) / len;
        dz = (dz << 8) / len;
        FH(0x40) = len;
        FH(0x48) = dx;
        FH(0x4A) = dy;
        FH(0x4C) = dz;
        FH(0x42) = rand() & 0x5F;
        break;
    case 1:
        f_AdvanceFeedChicksActorMotion(a, 2);
        FU(0x40) -= FH(0x44) >> 8;
        if (--FH(0x42) == 0 && a[1] != 0) {
            f_PlaySoundEffect(0x95, 0, 0);
        }
        switch (a[7]) {
        case 0:
            if (FH(0x40) < (FH(0x44) >> 8) * 20) {
                FH(0x66) = f_ResolveFeedChicksActorFacingAngle(a, 0);
                FH(0x50) = f_GetFeedChicksActorTurnStep(a, 2);
                FH(0x44) = 0x1000;
                a[0x2A] = 0x11;
                a[7]++;
            }
            break;
        case 1:
            if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
                f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
                FU(0x66) &= 0xFFF;
                FU(0x56) = FU(0x66);
                a[7]++;
            }
            break;
        case 2:
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorSkeletalAnimation(a);
            if (FH(0x40) < 0) {
                p = D_80149460_s16PtrArray[a[3]];
                p += 3;
                FH(0x2E) = *p++;
                FH(0x32) = p[0];
                FH(0x36) = p[1];
                a[5] = 1;
                a[6] = 0;
            }
            break;
        }
        break;
    case 2:
        f_AdvanceFeedChicksActorMotion(a, 2);
        FU(0x40) -= FH(0x44) >> 8;
        if (--FH(0x42) == 0 && a[1] != 0) {
            f_PlaySoundEffect(0x95, 0, 0);
        }
        if (FH(0x40) < 0) {
            a[4] = 3;
            break;
        }
        if (FH(0x42) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorSkeletalAnimation(a);
        }
        if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
            a[0] = 2;
            FH(0x44) = 0x2000;
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 1, 8);
            FU(0x66) &= 0xFFF;
            FU(0x56) = FU(0x66);
            a[7]++;
        }
        break;
    }
}

#define H_3360(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
/* Interpolates the actor along its closed twenty-point route using four cubic basis weights. It advances the
 * route point every 0x80 substeps and returns 1/2 for the vertical direction change at the crossed point, or
 * 0 when unchanged. */
s32 f_AdvanceFeedChicksActorSpline(u8 *a) {
    s32 w[4];
    s16 *p;
    s16 *q;
    s16 r;
    s16 j;
    s16 i;
    s32 t;
    s16 n;
    s16 **tab = D_80149460_s16PtrArray;

    n = 0x13;
    r = 0;
    p = tab[a[3]];
    H_3360(a, 0x62) += H_3360(a, 0x64);
    p += H_3360(a, 0x60) * 3;
    if (H_3360(a, 0x62) >= 0x80) {
        s32 lim = 0x130000; /* n << 16, loaded before the stores */
        u16 c;

        __asm__("" : "+r"(lim));
        H_3360(a, 0x62) -= 0x80;
        c = U(a, 0x60);
        __asm__ volatile("");
        r = p[1];
        p += 3;
        H_3360(a, 0x60) = c + 1;
        if ((s32)(H_3360(a, 0x60) << 16) > lim) {
            __asm__("" : : "r"(lim));
            H_3360(a, 0x60) = 0;
            p = tab[a[3]];
        }
        r -= p[1];
    }
    t = H_3360(a, 0x62);
    w[0] = (-t * (t - 0x80) * (t - 0x100) >> 5) / 6;
    w[1] = (t + 0x80) * (t - 0x80) * (t - 0x100) >> 6;
    w[2] = -t * (t + 0x80) * (t - 0x100) >> 6;
    w[3] = (t * (t + 0x80) * (t - 0x80) >> 5) / 6;
    if (H_3360(a, 0x60) == 0) {
        i = n;
    } else {
        i = H_3360(a, 0x60) - 1;
    }
    q = D_80149460_s16PtrArray[a[3]];
    q += i * 3;
    W_bd21(a, 0x2C) = w[0] * *q++;
    W_bd21(a, 0x30) = w[0] * *q++;
    W_bd21(a, 0x34) = w[0] * *q++;
    for (j = 1; j < 4; j++) {
        i++;
        if (i > n) {
            i = 0;
            q = D_80149460_s16PtrArray[a[3]];
        }
        do {
            W_bd21(a, 0x2C) += w[j] * *q++;
        } while (0);
        W_bd21(a, 0x30) += w[j] * *q++;
        W_bd21(a, 0x34) += w[j] * *q++;
    }
    return r > 0 ? 1 : (r < 0 ? 2 : 0);
}

extern s16 g_GroundYaw;
s32 f_ResolveFeedChicksActorFacingAngle(u8 *a, s16 mode);
#define FACE16 ((s16 (*)(u8 *, s32))f_ResolveFeedChicksActorFacingAngle)
#define RSP16(x) (*(s16 *)(x))
#define RUP16(x) (*(u16 *)(x))
/* Runs the normal active phase-1 roaming state machine. It selects idle durations, turns toward Tomba or
 * route points, randomly changes among three route lanes, reacts probabilistically to nearby Tomba, and
 * returns to spline/endpoint travel. */
void f_UpdateFeedChicksActorRoaming(u8 *a) {
    s32 r;
    s32 w;
    s32 v;
    s16 *p;
    s16 dx, dz;
    s32 t;
    s32 g;
    s16 fa;
    u32 hi;

    r = f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        FH(0x40) = f_SelectFeedChicksActorIdleDuration(a);
        f_ResolveActorTerrainSurfaceOrientation(a);
        fa = FACE16(a, 1);
        t = g_GroundYaw;
        FH(0x66) = fa;
        if (f_TestWrappedAngleSide(t, fa, 1) != 0) {
            FH(0x66) = *(u16 *)&g_GroundYaw;
        } else {
            FH(0x66) = (*(u16 *)&g_GroundYaw + 0x800) & 0xFFF;
        }
        FH(0x50) = f_GetFeedChicksActorTurnStep(a, 4);
        FH(0x44) = 0x800;
        FH(0x42) = 1;
        FH(0x68) = 0;
        a[6] = 2;
        break;
    case 1:
        if (--FH(0x40) <= 0) {
            g = g_Tomba_zone;
            hi = FU(0x6E) >> 8;
            if (g >= (FU(0x6E) & 0xFF) && (s32)hi >= g) {
                p = D_80149460_s16PtrArray[a[3]];
                p += FH(0x6C) * 3;
                dx = *(u16 *)&g_TombaX - p[0];
                dz = *(u16 *)&g_TombaZ - p[2];
                if (dx * dx + dz * dz <= 0x225510 && (rand() & 0xF) < 4) {
                    FH(0x40) = f_SelectFeedChicksActorIdleDuration(a);
                    break;
                }
            }
            a[6] = 5;
            a[7] = 0;
        } else {
            fa = FACE16(a, 1);
            FH(0x66) = fa;
            if (((fa - FH(0x56) - 0x400) & 0xFFF) < 0x800) {
                if (rand() & 1) {
                    FH(0x50) = 0x80;
                    FH(0x66) = FU(0x56) + 0x800;
                } else {
                    FH(0x50) = -0x80;
                    FH(0x66) = FU(0x56) - 0x800;
                }
                FH(0x42) = 0;
                a[6]++;
            } else if (f_TryStartFeedChicksActorTombaReaction(a) != 0) {
                a[5] = 2;
                a[6] = 0;
            } else {
                a[6] = f_SelectFeedChicksActorRouteLane(a);
            }
        }
        break;
    case 2:
        FH(0x40)--;
        if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
            FU(0x66) &= 0xFFF;
            FU(0x56) = FU(0x66);
            if (FH(0x42) == 0 && f_TryStartFeedChicksActorTombaReaction(a) != 0) {
                a[5] = 2;
                a[6] = 0;
            } else {
                a[6] = f_SelectFeedChicksActorRouteLane(a);
            }
        }
        break;
    case 3:
        FH(0x40)--;
        if (--FH(0x42) < 0) {
            a[6] = 1;
        }
        break;
    case 4:
        FH(0x40)--;
        if ((s16)r != 0) {
            FH(0x4A) = FH(0x48);
        } else {
            FH(0x4A) -= FH(0x4C);
        }
        w = FU(0x42);
        v = FH(0x4A) >> 8;
        if (v * (s16)(w - v) < 0) {
            FH(0x32) += w;
            FH(0x42) = 0;
            a[6] = 1;
        } else {
            FH(0x32) += v;
            FH(0x42) -= v;
        }
        break;
    case 5:
        switch (a[7]) {
        case 0:
            p = D_80149460_s16PtrArray[a[3]];
            p += FH(0x6C) * 3 + 1;
            FH(0x40) = FU(0x32) - *p;
            if (FH(0x40) < 0) {
                FH(0x4A) = -0xC00;
            } else {
                FH(0x4A) = 0xC00;
            }
            FH(0x42) = 0;
            fa = FACE16(a, 0);
            FH(0x66) = fa;
            if (a[3] != 0) {
                if (fa == 0x600) {
                    FH(0x66) = 0x200;
                } else {
                    FH(0x66) = 0xE00;
                }
            }
            FH(0x50) = f_GetFeedChicksActorTurnStep(a, 4);
            a[7]++;
            break;
        case 1:
            if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
                FU(0x66) &= 0xFFF;
                FU(0x56) = FU(0x66);
                FH(0x42) = 1;
                a[7]++;
            }
        case 2:
            FH(0x32) -= FH(0x4A) >> 8;
            FH(0x40) -= FH(0x4A) >> 8;
            if (FH(0x4A) == 0 && FH(0x42) != 0) {
                FH(0x66) = f_ResolveFeedChicksActorFacingAngle(a, 4);
                FH(0x50) = f_GetFeedChicksActorTurnStep(a, 1);
                a[5] = 0;
                if (a[3] != 0) {
                    a[6] = 0;
                    a[7] = 1;
                } else {
                    a[6] = 3;
                    a[7] = 0;
                }
            } else if (FH(0x40) * FH(0x4A) <= 0) {
                FH(0x4A) = 0;
                p = D_80149460_s16PtrArray[a[3]];
                p += FH(0x6C) * 3 + 1;
                g = *(u16 *)p;
                FH(0x40) = 1;
                FH(0x32) = g;
            }
            break;
        }
        break;
    case 6:
        break;
    }
}

s32 f_ResolveFeedChicksActorFacingAngle(u8 *a, s16 mode);
/* Runs active phase 1 for actor variant 3. It turns toward Tomba, moves with a bouncing vertical component
 * until Net Bridge stage 0x0E, waits 90 frames, then signals its linked controller and enters recovery phase
 * 3. */
void f_UpdateFeedChicksNetBridgeActorSequence(u8 *a) {
    s16 fa;
    s32 t;
    u8 *o;

    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        a[0x2A] = 0x11;
        f_ResolveActorTerrainSurfaceOrientation(a);
        fa = FACE16(a, 1);
        t = g_GroundYaw;
        FH(0x66) = fa;
        if (f_TestWrappedAngleSide(t, fa, 1) != 0) {
            FH(0x66) = *(u16 *)&g_GroundYaw;
        } else {
            FH(0x66) = (*(u16 *)&g_GroundYaw + 0x800) & 0xFFF;
        }
        FH(0x50) = f_GetFeedChicksActorTurnStep(a, 4);
        a[6]++;
        break;
    case 1:
        if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
            FH(0x4A) = -0x80;
            FH(0x50) = -0x10;
            FH(0x48) = 0;
            FH(0x4C) = 0;
            FH(0x44) = 0xC00;
            FU(0x66) &= 0xFFF;
            FU(0x56) = FU(0x66);
            f_StartActorSkeletalAnimation(a, D_8014E1A4, 4);
            a[6]++;
        }
        break;
    case 2:
        FH(0x4A) -= FH(0x50); if ((u16)(FH(0x4A) + 0x80) > 0x100) { FH(0x50) = -FH(0x50); }
        f_AdvanceFeedChicksActorMotion(a, 4);
        if (D_800BF9DD >= 0xE) {
            FH(0x40) = 0x5A;
            a[6]++;
        }
        break;
    case 3:
        if (--FH(0x40) == 0) {
            a[5] = 3;
            a[6] = 0;
            a[7] = 1;
            M2C_FIELD(M2C_FIELD(a, u8 **, 0x10), u8 *, 3) = 1;
            M2C_FIELD(M2C_FIELD(a, u8 **, 0x10), s32 *, 0x10) = 0x546;
        }
        break;
    }
}

/* Runs active phase 2 after a successful Tomba-proximity reaction. It approaches, bounces and turns around
 * Tomba, then follows a multi-stage return path to the current route point before resuming roaming. */
void f_UpdateFeedChicksActorTombaReaction(u8 *a) {
    s32 i;
    s32 t;
    s32 w;
    s16 *p;

    switch (a[6]) {
    case 0:
        w = FU(0x32);
        t = g_TombaY;
        w += 0x10;
        FH(0x32) = w;
        if ((s16)w >= t - 0x1F4) {
            a[6]++;
        }
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 1:
        f_AdvanceFeedChicksActorMotion(a, 1);
        if (FH(0x4A) <= 0) {
            FH(0x42) += (FH(0x44) * 2) >> 8;
        } else {
            FH(0x42) -= (FH(0x44) / 2) >> 8;
        }
        FH(0x58) -= 4;
        FH(0x6A) += 4;
        for (i = 0; i < 2; i++) {
            if (f_AdvanceActorSkeletalAnimation(a) == 1 && --FH(0x40) == 0) {
                f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 3, 4);
                if (a[1] != 0) {
                    f_PlaySoundEffect(0x98, 0, 0);
                }
                FH(0x40) = FH(0x6A);
                if (FH(0x40) > 0) {
                    FH(0x52) = 0x20;
                } else if (FH(0x40) < 0) {
                    FH(0x52) = -0x20;
                } else {
                    FH(0x52) = 0x20;
                    FH(0x58) = 0;
                }
                FH(0x44) = 0x2000;
                a[7] = 0;
                a[0x5E] = 1;
                a[6]++;
                return;
            }
        }
        return;
    case 2:
        f_AdvanceFeedChicksActorMotion(a, 0);
        switch (a[7]) {
        case 0:
            if (FH(0x58) != FH(0x6A)) {
                FU(0x40) -= FU(0x52);
                if (FH(0x40) * FH(0x52) < 0) {
                    FH(0x58) = FH(0x6A);
                    a[7]++;
                } else {
                    FH(0x58) += FH(0x52);
                }
            }
        case 1:
            if (FH(0x44) < 0x4000) {
                FH(0x44) += 0x200;
            }
            FH(0x42) -= FH(0x44) >> 8;
            if (FH(0x42) < 0) {
                if (FH(0x52) < 0) {
                    FH(0x52) = -FH(0x52);
                }
                a[7]++;
            }
            break;
        case 2:
            FH(0x58) -= FH(0x52);
            if (FH(0x44) > 0x800) {
                FH(0x44) -= 0x400;
            }
            if (FH(0x58) < -0x180) {
                FH(0x58) = -0x180;
                FH(0x40) = 3;
                a[6] = 4;
                a[7] = 0;
                a[0x5E] = 0;
                f_StartActorSkeletalAnimation(a, D_8014E1A4, 2);
            }
            FH(0x4A) = rsin(FH(0x58)) >> 4;
            break;
        }
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 4:
        f_AdvanceFeedChicksActorMotion(a, 0);
        switch (a[7]) {
        case 0:
            if (FH(0x44) > 0x800) {
                FH(0x44) -= 0x400;
            }
            for (i = 0; i < 3; i++) {
                if (f_AdvanceActorSkeletalAnimation(a) != 0 && --FH(0x40) == 0) {
                    a[7]++;
                }
            }
            return;
        case 1:
            if (FH(0x44) > 0x800) {
                FH(0x44) -= 0x400;
            }
            FH(0x58) += FH(0x52);
            FH(0x4A) = rsin(FH(0x58)) >> 4;
            if (FH(0x58) > 0) {
                FH(0x58) = 0;
                if (rand() & 1) {
                    FH(0x50) = 0x80;
                    FH(0x66) = FU(0x56) + 0x800;
                } else {
                    FH(0x50) = -0x80;
                    FH(0x66) = FU(0x56) - 0x800;
                }
                FH(0x4E) = -0x80;
                FH(0x52) = -0x10;
                FH(0x48) = rcos(FH(0x56)) >> 4;
                FH(0x4A) = 0;
                FH(0x4C) = -rsin(FH(0x56)) >> 4;
                FH(0x44) = 0xC00;
                FH(0x40) = 0x1E;
                a[7]++;
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 2:
            FH(0x44) += FH(0x52);
            FH(0x48) = rcos(FH(0x56)) >> 4;
            FH(0x4C) = -rsin(FH(0x56)) >> 4;
            if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
                FU(0x66) &= 0xFFF;
                FU(0x56) = FU(0x66);
                f_CheckFeedChicksActorRoutePointDistance(a, 3, 0);
                FH(0x44) = 0xC00;
                a[7]++;
            }
        case 3:
            FU(0x4E) -= FU(0x52);
            if ((u16)(FU(0x4E) + 0x80) > 0x100) {
                FU(0x52) = -FU(0x52);
            }
            M2C_FIELD(a, s32 *, 0x30) += FH(0x4E) * FH(0x44);
            if (--FH(0x40) < 0) {
                i = 3;
                FH(0x40) = 0x1E;
            } else {
                i = 1;
            }
            if (f_CheckFeedChicksActorRoutePointDistance(a, i, 0xC8) != 0) {
                f_CheckFeedChicksActorRoutePointDistance(a, 2, 0);
                a[7]++;
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 4:
            FH(0x58) += 0x18;
            if (FH(0x58) >= -0xFF) {
                FH(0x58) = -0x100;
            }
            if (f_CheckFeedChicksActorRoutePointDistance(a, 2, 0x14) != 0) {
                p = D_80149460_s16PtrArray[a[3]];
                p += FH(0x6C) * 3;
                FH(0x2E) = *p++;
                FH(0x32) = p[0];
                FH(0x36) = p[1];
                FH(0x44) = 0x800;
                FH(0x58) = 0;
                FH(0x68) = 0;
                a[5] = 1;
                if (rand() & 1) {
                    a[6] = 0;
                } else {
                    a[6] = 5;
                    a[7] = 0;
                }
            }
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        }
        break;
    }
}

#define H_6102(o) M2C_FIELD(a, s16 *, o)
#define UH_8b03(o) M2C_FIELD(a, u16 *, o)
/* Runs active phase 3. It turns and moves using the stored recovery vector; one branch returns through the
 * phase-2 route recovery, while the scripted branch retires the actor after its timer. */
void f_UpdateFeedChicksActorRecoveryOrExit(u8 *a) {
    s32 d;

    switch (a[6]) {
    case 0:
        UH_8b03(0x56) &= 0xFFF;
        switch (a[7]) {
        case 0:
            if (f_TestWrappedAngleSide((s16)f_ResolveFeedChicksActorFacingAngle(a, 3), H_6102(0x66), 0) != 0) {
                UH_8b03(0x66) = (UH_8b03(0x66) + 0x800) & 0xFFF;
            }
            H_6102(0x40) = 0x1E;
            H_6102(0x44) = 0x800;
            break;
        case 1:
            if (a[3] == 3) {
                f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
                H_6102(0x66) = 0x100;
            } else {
                H_6102(0x66) = f_ResolveFeedChicksActorFacingAngle(a, 3);
            }
            H_6102(0x40) = 0x3C;
            H_6102(0x44) = 0x2000;
            break;
        }
        H_6102(0x50) = f_GetFeedChicksActorTurnStep(a, 2);
        H_6102(0x48) = rcos(H_6102(0x66)) >> 4;
        H_6102(0x4C) = -rsin(H_6102(0x66)) >> 4;
        H_6102(0x4A) = -0x100;
        UH_8b03(0x58) &= 0xFFF;
        a[6]++;
        if (H_6102(0x58) == 0) {
            H_6102(0x42) = 1;
            break;
        }
        if (H_6102(0x58) < 0x800) {
            H_6102(0x52) = 0x100;
        } else {
            UH_8b03(0x58) -= 0x1000;
            H_6102(0x52) = -0x100;
        }
        H_6102(0x42) = 0;
        break;
    case 1:
        if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
            UH_8b03(0x66) &= 0xFFF;
            UH_8b03(0x56) = UH_8b03(0x66);
            a[6]++;
        }
    case 2:
        if (H_6102(0x42) == 0) {
            d = UH_8b03(0x58) - UH_8b03(0x52);
            if (a[7] != 0) {
                a[0] = 2;
            }
            if (H_6102(0x58) * (s16)d <= 0) {
                H_6102(0x58) = 0;
                H_6102(0x42) = 1;
            } else {
                H_6102(0x58) = d;
            }
        }
        f_AdvanceFeedChicksActorMotion(a, 2);
        if ((s16)--UH_8b03(0x40) < 0) {
            if (a[7] != 0) {
                a[4] = 3;
                break;
            }
            a[5] = 2;
            a[6] = 4;
            H_6102(0x40) = 0x1E;
            if (H_6102(0x56) == (s16)f_ResolveFeedChicksActorFacingAngle(a, 2)) {
                a[7] = 3;
                f_CheckFeedChicksActorRoutePointDistance(a, 3, 0);
                H_6102(0x44) = 0x800;
            } else {
                a[7] = 1;
                H_6102(0x58) = 1;
                H_6102(0x52) = 0;
            }
        }
        break;
    }
}

/* Runs active phase 4. At randomized intervals it can play sound 0x95 and animation 6 for one to four cycles,
 * then restores animation 5. */
void f_UpdateFeedChicksActorAmbientAnimation(u8 *a)
{
    s16 r = f_AdvanceActorSkeletalAnimation(a);
    u32 k;

    switch (a[6]) {
    case 0:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) < 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x95, 0, 0);
            }
            k = rand() & 0xFF;
            if (!(k & 3)) {
                f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 6, 8);
                H_f12c(a, 0x42) = ((k >> 2) & 3) + 1;
                a[6]++;
            }
            H_f12c(a, 0x40) = k + 0x78;
        }
        break;
    case 1:
        if (r == 1) {
            H_f12c(a, 0x42)--;
            if (H_f12c(a, 0x42) <= 0) {
                f_StartActorSkeletalAnimation(a, D_8014E1A4, 5);
                a[6] = 0;
            }
        }
        break;
    }
}

/* Resolves a facing angle for the Feed Chicks scene actor. Modes select fixed variant/route-facing
 * directions, the angle toward Tomba, the angle toward the current route point, or the reverse Tomba-facing
 * direction. */
s32 f_ResolveFeedChicksActorFacingAngle(u8 *a, s16 mode) {
    s16 *rp;
    s16 x;
    s32 t, r, c;
    u16 h;

    switch (mode) {
    case 0:
        t = M2C_FIELD(a, u16 *, 0x56);
        if (a[3] != 0) {
            t <<= 16;
            t >>= 16;
            t = t < 0x800;
            r = 0x600;
        } else {
            t = (t + 0x400) & 0xFFF;
            if (M2C_FIELD(a, s16 *, 0x6C) < 0xD) {
                if (t < 0x800) {
                    return 0x200;
                }
                return 0x600;
            }
            r = -0x200;
            t = t < 0x800;
        }
        if (t) {
            return r;
        }
        return 0xA00;
    case 1:
        if (g_Tomba_appearanceFlags & 0x8200) {
            return M2C_FIELD(a, s16 *, 0x56);
        }
        rp = D_80149460_s16PtrArray[a[3]];
        rp += M2C_FIELD(a, s16 *, 0x6C) * 3;
        t = *(u16 *)rp;
        rp++;
        return -ratan2(g_TombaZ - rp[1], g_TombaX - (s16)t) & 0xFFF;
    case 2:
        rp = D_80149460_s16PtrArray[a[3]];
        rp += M2C_FIELD(a, s16 *, 0x6C) * 3;
        t = *(u16 *)rp;
        rp++;
        return -ratan2(rp[1] - M2C_FIELD(a, s16 *, 0x36), (s16)t - M2C_FIELD(a, s16 *, 0x2E)) & 0xFFF;
    case 3:
        return -ratan2(M2C_FIELD(a, s16 *, 0x36) - g_TombaZ, M2C_FIELD(a, s16 *, 0x2E) - g_TombaX) & 0xFFF;
    case 4:
        h = M2C_FIELD(a, u16 *, 0x56);
        if (a[3] != 0) {
            if ((s16)h < 0x800) {
                return 0x400;
            }
            return 0xC00;
        }
        return (((h + 0x400) & 0xFFF) >= 0x800) << 11;
    }
}

/* Updates and clamps the actor's signed tilt field to -0x100..0x100. Direction chooses the sign; mode 1
 * mirrors it and mode 2 damps the tilt back to zero. */
void f_UpdateFeedChicksActorTilt(u8 *a, s16 dir, s16 mode)
{
    switch (mode) {
    case 1:
        if (dir == 1) {
            dir = 2;
        } else if (dir == 2) {
            dir = 1;
        }
    case 0:
        if (dir != 0) {
            if (H_f12c(a, 0x56) == 0) {
                H_f12c(a, 0x4E) = -0x10;
            } else if (H_f12c(a, 0x56) == 0x800) {
                H_f12c(a, 0x4E) = 0x10;
            } else {
                H_f12c(a, 0x4E) = 0;
            }
            if (dir == 2) {
                H_f12c(a, 0x4E) = -H_f12c(a, 0x4E);
            }
        }
        H_f12c(a, 0x54) += H_f12c(a, 0x4E);
        if (H_f12c(a, 0x54) >= 0x100) {
            H_f12c(a, 0x54) = 0x100;
        } else if (H_f12c(a, 0x54) < -0xFF) {
            H_f12c(a, 0x54) = -0x100;
        }
        break;
    case 2:
        if (H_f12c(a, 0x54) > 0) {
            H_f12c(a, 0x54) -= 0x30;
            if (H_f12c(a, 0x54) < 0) {
                H_f12c(a, 0x54) = 0;
            }
        } else if (H_f12c(a, 0x54) < 0) {
            H_f12c(a, 0x54) += 0x30;
            if (H_f12c(a, 0x54) > 0) {
                H_f12c(a, 0x54) = 0;
            }
        }
        break;
    }
}

extern u16 g_Tomba_yaw_u16;
extern u16 D_80149474[];
/* Checks area bounds, route configuration, Tomba distance and relative height, then applies a distance-banded
 * random chance. On success it stores a normalized direction toward Tomba and starts the four-frame reaction. */
s32 f_TryStartFeedChicksActorTombaReaction(u8 *a) {
    u8 *g = g_Tomba;
    s16 dx, dy, dz;
    s16 dist;
    s16 lim;
    s32 sum;
    s32 c;
    s32 ang;
    u16 *q;
    s32 hi;
    s32 y;
    s32 d, l;
    s16 len;

    if (M2C_FIELD(g, s16 *, 0x17E) & 0x8200) {
        goto ret0;
    }
    c = g[0x2A];
    hi = FU(0x6E) >> 8;
    if (c < (FU(0x6E) & 0xFF)) {
        goto ret0;
    }
    if (hi < c) {
        goto ret0;
    }
    if (FH(0x68) != 0) {
        goto body;
    }
ret0:
    return 0;
body:
    dx = *(u16 *)&g_TombaX - FU(0x2E);
    dz = *(u16 *)&g_TombaZ - FU(0x36);
    sum = dx * dx + dz * dz;
    dist = SquareRoot0(sum);
    dy = g_TombaY_u16 - FU(0x32);
    if (dist < FH(0x82) && dy < 0) {
        goto ret0;
    }
    switch (a[3]) {
    case 0:
        ang = (g_Tomba_yaw_u16 - FU(0x56) + 0x400) & 0xFFF;
        lim = ang;
        switch (FH(0x6C)) {
        case 4:
            lim = 0xD2;
            if (ang >= 0x800) {
                lim = 0x118;
                if (FH(0x56) < 0x800) {
                    lim = 0x168;
                }
            }
            break;
        case 9:
            lim = 0xAA;
            goto chk;
        case 13:
            lim = 0x82;
        chk:
            if (ang >= 0x800) {
                lim = 0x168;
            }
            break;
        case 17:
            lim = 0;
            if (g_TombaY < -0x7CF) {
                lim = 0xA0;
                if (ang >= 0x800) {
                    lim = 0x190;
                }
            }
            break;
        }
        break;
    case 1:
        lim = 0xBE;
        break;
    }
    d = dist;
    l = lim;
    if (d < l) {
        q = D_80149474; lim = (q + FH(0x68))[0];
    } else if (d < l * 2) {
        q = D_80149474; lim = (q + FH(0x68))[3];
    } else if (d < l * 3) {
        q = D_80149474; lim = (q + FH(0x68))[6];
    } else {
        goto ret0;
    }
    if ((rand() & 0xF) >= lim) {
        goto ret0;
    }
    y = dy;
    FH(0x6A) = ratan2(y, dist);
    len = SquareRoot0(sum + y * y);
    FH(0x40) = 4;
    FH(0x42) = len;
    FH(0x48) = (dx << 8) / len;
    FH(0x4A) = (y << 8) / len;
    FH(0x4C) = (dz << 8) / len;
    return 1;
}

/* Advances the actor's fixed-point position along its normalized motion vector. Flags select forward versus
 * half-speed reverse motion and whether ground/wall collision helpers run; it returns nonzero on the optional
 * collision test. */
s32 f_AdvanceFeedChicksActorMotion(u8 *a, u8 f)
{
    if (!(f & 1)) {
        W_d1fb(a, 0x2C) += H_f12c(a, 0x48) * H_f12c(a, 0x44);
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) * H_f12c(a, 0x44);
        W_d1fb(a, 0x34) += H_f12c(a, 0x4C) * H_f12c(a, 0x44);
    } else {
        W_d1fb(a, 0x2C) -= (H_f12c(a, 0x48) * H_f12c(a, 0x44)) / 2;
        W_d1fb(a, 0x30) -= (H_f12c(a, 0x4A) * H_f12c(a, 0x44)) / 2;
        W_d1fb(a, 0x34) -= (H_f12c(a, 0x4C) * H_f12c(a, 0x44)) / 2;
    }
    if (!(f & 2)) {
        f_ResolveActorAreaPlanePosition(a);
        f_ProbeActorTerrainAlongFacing(a, 0, 0xC8);
        if (!(f & 4)) {
            return f_ResolveActorFacingTerrainContact(a, 0x64, 0) != 0;
        }
    }
    return 0;
}

extern u8 *D_80149460[];
/* Randomly selects route lane 1, 2, or 3. If the lane changes, it sets signed motion toward that lane's
 * height/depth offset and returns phase 4; otherwise it clears vertical motion and returns phase 3. */
s32 f_SelectFeedChicksActorRouteLane(u8 *a) {
    u8 *t;
    s16 r;
    s16 k;
    s32 y;
    s16 d;

    t = D_80149460[a[3]];
    t += F16(a, 0x6C) * 6 + 2;
    r = rand() & 0xF;
    k = 1;
    if (r >= 6) {
        k = 3;
        if (r < 11) {
            k = 2;
        }
    }
    if (F16(a, 0x68) == k) {
        F16(a, 0x42) = r;
        r = 3;
        F16(a, 0x4A) = 0;
    } else {
        y = *(u16 *)t + k * 0x96 - 0x32;
                d = y - FU16(a, 0x32);
        F16(a, 0x42) = d;
        if (d > 0) {
            F16(a, 0x48) = 0x800;
            F16(a, 0x4A) = 0x800;
            F16(a, 0x4C) = 0x40;
        } else {
            F16(a, 0x48) = -0x800;
            F16(a, 0x4A) = -0x800;
            F16(a, 0x4C) = -0x40;
        }
        r = 4;
    }
    F16(a, 0x68) = k;
    return r;
}

/* Handles lifecycle-2 phases 0/4/5/6. It starts a 100-frame launch with variant color/animation settings,
 * applies spin and vertical motion with collision handling, then restores active lifecycle phase 3 and the
 * actor's route-facing state. */
void f_UpdateFeedChicksActorLaunchAndReset(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[0x2B] = 0;
        a[0x5E] = 0;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x99, 0, 0);
        }
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, W_d1fb(a, 0xC4), -0x32, 0);
            a[0x1B] |= 0x40;
        }
        H_f12c(a, 0x42) = 0x64;
        a[6]++;
        if (H_f12c(a, 0x58) > 0) {
            H_f12c(a, 0x58) &= 0xFFF;
        }
        f_UpdateFeedChicksActorCollisionType(a);
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, 0x96) != 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 9, 4);
            a[0] = 7;
            a[7] = 1;
        } else {
            f_StartActorSkeletalAnimation(a, D_8014E1A4, 10);
            H_f12c(a, 0x84) = 0x96;
            a[7] = 0;
            H_f12c(a, 0x86) = 0x12C;
            if (rand() & 1) {
                H_f12c(a, 0x50) = 0x100;
            } else {
                H_f12c(a, 0x50) = -0x100;
            }
        }
        switch (a[5]) {
        default:
            H_f12c(a, 0x72) = 0;
            break;
        case 4:
            H_f12c(a, 0x72) = 1;
            H_f12c(a, 0x50) = 0;
            f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
            break;
        case 5:
            f_SetActorRenderTint(a, 0xF0, 0x40, 0x40);
            H_f12c(a, 0x72) = 0;
            break;
        }
        break;
    case 1:
        if (--H_f12c(a, 0x42) == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
            H_f12c(a, 0x84) = 0x28;
            H_f12c(a, 0x86) = 0x50;
            a[5] = 3;
            a[0] = 1;
            a[4] = 1;
            a[0xD] = 0;
            H_f12c(a, 0x72) = 0;
            a[6] = 0;
            a[0x1B] &= 0xBF;
            if (H_f12c(a, 0x60) == H_f12c(a, 0x6C) && H_f12c(a, 0x62) == 0) {
                a[7] = 0;
            } else {
                a[7] = 1;
            }
        } else {
            H_f12c(a, 0x58) -= 0x100;
            f_ResolveActorAreaPlanePosition(a);
            H_f12c(a, 0x32) += 0x10;
            switch (a[7]) {
            case 0:
                if (H_f12c(a, 0x58) < -0x400) {
                    H_f12c(a, 0x56) += H_f12c(a, 0x50);
                    if (H_f12c(a, 0x58) < -0xBFF) {
                        H_f12c(a, 0x58) = -0xC00;
                    }
                }
                if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, 0x96) != 0) {
                    f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 9, 4);
                    a[0] = 7;
                    H_f12c(a, 0x84) = 0x28;
                    H_f12c(a, 0x86) = 0x50;
                    H_f12c(a, 0x58) &= 0xFFF;
                    a[7]++;
                }
                break;
            case 1:
                if (H_f12c(a, 0x58) < -0x17F) {
                    H_f12c(a, 0x58) = -0x180;
                }
                f_ProbeActorTerrainAlongFacing(a, 0, 0x64);
                break;
            }
        }
        break;
    }
    if (H_f12c(a, 0x72) == 0) {
        f_AdvanceActorSkeletalAnimation(a);
    }
}

/* Handles lifecycle-2 phases 2/7/8. It initializes a directional knockback, advances ballistic motion and
 * rotation, plays impact effects on collision, and retires the actor. */
void f_UpdateFeedChicksActorKnockbackAndDespawn(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[0x5E] = 0;
        a[0x1B] &= 0xBF;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x99, 0, 0);
        }
        f_StartActorSkeletalAnimation(a, D_8014E1A4, 8);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, H_f12c(a, 0x56), 0) != 0) {
            H_f12c(a, 0x48) = -rcos(H_f12c(a, 0x56)) >> 4;
            H_f12c(a, 0x4C) = rsin(H_f12c(a, 0x56)) >> 4;
        } else {
            H_f12c(a, 0x48) = rcos(H_f12c(a, 0x56)) >> 4;
            H_f12c(a, 0x4C) = -rsin(H_f12c(a, 0x56)) >> 4;
        }
        H_f12c(a, 0x4A) = -0x200;
        H_f12c(a, 0x44) = 0x1000;
        a[6]++;
        f_UpdateFeedChicksActorCollisionType(a);
        switch (a[5]) {
        case 7:
            f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
            break;
        case 8:
            f_SetActorRenderTint(a, 0xF0, 0x40, 0x40);
            break;
        }
        break;
    case 1:
        f_AdvanceFeedChicksActorMotion(a, 2);
        f_ResolveActorAreaPlanePosition(a);
        H_f12c(a, 0x58) += 0x180;
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x32, 0) != 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(a + 0x2C);
            }
            a[4] = 3;
        } else {
            H_f12c(a, 0x4A) += 0x30;
            if (H_f12c(a, 0x4A) > 0x1000) {
                H_f12c(a, 0x4A) = 0x1000;
            }
        }
        break;
    }
}

typedef struct {
    u8 pad[0x56];
    s16 f56;
} NishikiWingActor;
extern u8 g_NishikiWingCutscene;
/* Runs the Nishiki Wing/fed-chick nest sequence. It waits for the shared cutscene flag, animates the actor
 * away from the nest, and for nest index 0 configures warp destination 0x0810. */
void f_UpdateNishikiWingNestSequence(u8 *a)
{
    u8 *g;
    u8 *p;

    switch (a[6]) {
    case 0:
        if (g_NishikiWingCutscene == 1) {
            H_f12c(a, 0x40) = 0x1E - (U(a, 0x68) & 1) * 0x14;
            a[6]++;
            break;
        }
        if (g_Tomba_zone != 3) {
            if (g_Tomba_zone == 0xA && g_TombaX < 0x170D) {
                break;
            }
            a[4] = 3;
            break;
        }
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) > 0) {
            break;
        }
        if (a[1] != 0 && (rand() & 1)) {
            f_PlaySoundEffect(0x98, 0x12, 0);
        }
        H_f12c(a, 0x40) = rand() & 0x1F;
        break;
    case 1:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) > 0) {
            break;
        }
        f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
        if (!(U(a, 0x68) & 1)) {
            H_f12c(a, 0x4C) = 4;
        } else {
            H_f12c(a, 0x4C) = 6;
        }
        H_f12c(a, 0x50) = 0;
        H_f12c(a, 0x40) = 0x3C;
        a[6]++;
        break;
    case 2:
        H_f12c(a, 0x56) += 0x80;
        if (H_f12c(a, 0x56) >= 0x1400) {
            H_f12c(a, 0x56) = 0x400;
            a[6]++;
        }
    case 3:
        H_f12c(a, 0x32) -= 2;
        H_f12c(a, 0x36) -= U(a, 0x4C);
        H_f12c(a, 0x50) += 0x80;
        H_f12c(a, 0x32) -= rsin(H_f12c(a, 0x50)) >> 10;
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) <= 0) {
            a[6] = 4;
        }
        break;
    case 4:
        H_f12c(a, 0x50) += 0x80;
        H_f12c(a, 0x32) -= rsin(H_f12c(a, 0x50)) >> 10;
        H_f12c(a, 0x56) -= 0x80;
        if (H_f12c(a, 0x56) > 0) {
            break;
        }
        ((NishikiWingActor *)a)->f56 = 0;
        H_f12c(a, 0x50) = H_f12c(a, 0x32) - g_TombaY_u16;
        if (!(U(a, 0x68) & 1)) {
            g_NishikiWingCutscene = 0x80;
            g = g_Tomba;
            g[5] = 0x12;
            g[6] = 0;
            g[7] = 0;
            p = g_SceneState_u8Array;
            p[2] = 3;
            H_f12c(p, 0x32) = 0x810;
        }
        a[6]++;
        break;
    case 5:
        H_f12c(a, 0x32) = g_TombaY_u16 + U(a, 0x50);
        break;
    }
}

typedef struct {
    u8 pad[0xC];
    s32 slots[9];
} FeedChicksController;
/* Top-level Feed the Chicks controller. Handles inventory use, area-dependent NPC spawning, nest actors, and
 * interaction cooldowns. */
void f_HandleFeedTheChicksController(u8 *a)
{
    s16 i;

    switch (a[4]) {
    case 0:
        a[3] = 0xFF;
        H_f12c(a, 8) = -1;
        for (i = 0; i < 9; i++) {
            ((FeedChicksController *)a)->slots[i] = 0;
        }
        a[4]++;
        break;
    case 1:
        f_UpdateFeedChicksTriggerEffect(a);
        if (W_d1fb(a, 0x18) == 0 && W_d1fb(a, 0x1C) != 0 && W_d1fb(a, 0x24) == 0) {
            W_d1fb(a, 0x1C) = 0;
            f_EndScriptedInteractionAudio();
        }
        if (W_d1fb(a, 0x24) == 0 || --W_d1fb(a, 0x24) == 0) {
            if ((s16)f_HandleFeedChicksInventoryUse(a) != 0) {
                W_d1fb(a, 0x18)++;
                if (W_d1fb(a, 0x1C) == 0) {
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                W_d1fb(a, 0x1C) = 1;
            }
        }
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        if (W_d1fb(a, 0xC) != 0) {
            f_UpdateFeedChicksNpcPresence(a);
        } else if (f_SelectFeedChicksNpcSpawn(a) != 0) {
            f_SpawnFeedChicksNpc(a);
        }
        break;
    case 2:
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

extern u8 D_800BF9F3;
/* Selects an area-dependent Feed the Chicks NPC variant and dialogue index. Returns nonzero when the selected
 * variant changes. */
s32 f_SelectFeedChicksNpcSpawn(u8 *a)
{
    s32 v;
    s32 k;
    s32 idx;

    v = g_Tomba_zone;
    if ((v & 0xFF) == 1) {
        if (g_TombaX >= 0x34BD && D_800BF9DD < 0xF) {
            v = 3;
            idx = 1;
        } else if (D_800BF9F3 & 2) {
            v = 0xFF;
            idx = -1;
        } else if (g_TombaX < 0x20D0) {
            idx = 0xD;
            v = 0;
        } else if (g_TombaX < 0x2AF8) {
            v = 0;
            idx = 9;
        } else {
            v = 0xFF;
            idx = -1;
        }
    } else if ((v & 0xFF) == 0xA) {
        if (D_800BF9F3 & 2) {
            if (g_TombaX < 0x170D) {
                v = 5;
                idx = -1;
            } else {
                v = 0xFF;
                idx = -1;
            }
        } else if (g_TombaX < 0x1EF5) {
            v = 0;
            idx = 0x11;
        } else {
            v = 0;
            idx = 4;
        }
    } else if ((v & 0xFF) == 3) {
        if (W_d1fb(a, 0x14) == 0 && (D_800BF9F3 & 2)) {
            v = 5;
            idx = -1;
        } else {
            v = 0xFF;
            idx = -1;
        }
    } else if ((u32)(v - 0xD) < 7) {
        if (D_800BF9DD < 0xF) {
            v = 3;
        } else {
            v = 1;
        }
        idx = 1;
    } else {
        v = 0xFF;
        idx = -1;
    }
    W_d1fb(a, 0x10)--;
    if (W_d1fb(a, 0x10) == 0) {
        W_d1fb(a, 0x10) = 0;
        a[3] = v;
        H_f12c(a, 8) = idx;
        return v != 0xFF;
    }
    k = v & 0xFF;
    if (k == 0xFF) {
        return 0;
    }
    if (a[3] != k) {
        a[3] = v;
        H_f12c(a, 8) = idx;
        W_d1fb(a, 0x10) = 0;
        return 1;
    }
    return 0;
}

/* Updates whether the current Feed the Chicks NPC should remain present as Tomba crosses area and position
 * boundaries. */
void f_UpdateFeedChicksNpcPresence(u8 *a) {
    u8 x;

    F16(a, 0xA) = 0;
    x = g_Tomba_zone;
    switch (a[3]) {
    case 0:
        if (g_TombaX < 0x3265) {
            if (D_800BF9F3 & 2) {
                F16(a, 0xA) = 1;
            }
        } else {
            F16(a, 0xA) = 1;
        }
        break;
    case 1:
        if (!((u8)(x - 12) < 10)) {
            F16(a, 0xA) = 2;
        }
        break;
    case 3:
        if (g_TombaX < 0x34BC || !((u8)x < 18)) {
            F16(a, 0xA) = 2;
        }
        break;
    case 5:
        if ((u8)x != 3 && ((u8)x != 10 || g_TombaX >= 0x170D)) {
            F16(a, 0xA) = 1;
        }
        break;
    }
    if (F16(a, 0xA) != 0) {
        M2C_FIELD(a, s32 *, 0x10) = 0x1E;
    }
}

extern u8 g_Tomba_onGround;
/* Creates and retires the short-lived interaction effect used near the chicks' nest trigger. */
void f_UpdateFeedChicksTriggerEffect(u8 *a)
{
    if ((u32)W_d1fb(a, 0x2C) > 0x64) {
        if (g_Tomba_onGround == 0x81) {
            W_d1fb(a, 0x2C) = 0;
        }
        return;
    }
    if (W_d1fb(a, 0x28) == 0) {
        if (g_Tomba[0x2A] == 3 && g_ScriptedInteractionMode == 0 && (u16)(g_TombaY + 0x9C3) <= 0x3E8 &&
            U(g_Tomba, 4) == 0x1401) {
            W_d1fb(a, 0x28) = f_SpawnMovementHintActor(0x66, 2);
            W_d1fb(a, 0x2C) = 0x46;
        }
    } else {
        if (g_TombaY < -0x9C3) {
            W_d1fb(a, 0x2C) = 0;
        }
        if (g_Tomba_onGround == 0x81) {
            W_d1fb(a, 0x2C) = 0;
        }
        W_d1fb(a, 0x2C)--;
        if ((u32)W_d1fb(a, 0x2C) > 0x64) {
            (*(u8 **)(a + 0x28))[4] = 2;
            W_d1fb(a, 0x28) = 0;
        }
    }
}

/* Compares current and target yaw on the 0x1000-unit circle, normalizes the target across wraparound, and
 * returns a signed turn step of turn_speed times 0x20. */
s16 f_GetFeedChicksActorTurnStep(u8 *a, s16 k) {
    s32 m = k << 5;

    if (((M2C_FIELD(a, s16 *, 0x66) - M2C_FIELD(a, s16 *, 0x56)) & 0xFFF) < 0x800) {
        if (M2C_FIELD(a, s16 *, 0x66) < M2C_FIELD(a, s16 *, 0x56)) {
            M2C_FIELD(a, s16 *, 0x66) += 0x1000;
        }
        return m;
    }
    if (M2C_FIELD(a, s16 *, 0x56) < M2C_FIELD(a, s16 *, 0x66)) {
        M2C_FIELD(a, s16 *, 0x66) -= 0x1000;
    }
    return -m;
}

extern s16 D_8014A240[];
/* Adds the signed turn step to current yaw and returns nonzero when the target yaw has been reached or
 * crossed. */
s32 f_AdvanceFeedChicksActorTurn(u8 *a) {
    M2C_FIELD(a, s16 *, 0x56) += M2C_FIELD(a, s16 *, 0x50);
    if ((M2C_FIELD(a, s16 *, 0x50) > 0 && M2C_FIELD(a, s16 *, 0x56) >= M2C_FIELD(a, s16 *, 0x66)) ||
        (M2C_FIELD(a, s16 *, 0x50) < 0 && M2C_FIELD(a, s16 *, 0x56) <= M2C_FIELD(a, s16 *, 0x66))) {
        return 1;
    }
    return 0;
}

/* Selects an idle duration of 90, 150, or 210 frames from the low four random bits. */
s32 f_SelectFeedChicksActorIdleDuration(void) {
    s32 r = rand() & 0xF;

    if (r < 5) {
        return 0x5A;
    }
    if (r < 11) {
        return 0x96;
    }
    return 0xD2;
}

extern u16 *D_80149460_u16PtrArray[];
/* Measures 3D distance to the current table-defined route point. Flags optionally lower the target by 200 and
 * store a normalized direction vector; returns nonzero below distance_limit. */
s32 f_CheckFeedChicksActorRoutePointDistance(u8 *a, s32 flags, s32 limit)
{
    u16 *t;
    s16 dx, dy, dz;
    s32 d;
    s16 ty;

    t = D_80149460_u16PtrArray[a[3]];
    t += H_f12c(a, 0x6C) * 3;
    dx = *t++;
    dy = t[0];
    dz = t[1];
    ty = dy - U(a, 0x32);
    dy = ty;
    dx -= U(a, 0x2E);
    dz -= U(a, 0x36);
    if (flags & 1) {
        dy = ty - 0xC8;
    }
    d = SquareRoot0(dx * dx + dy * dy + dz * dz);
    if (flags & 2) {
        H_f12c(a, 0x48) = (dx << 8) / d;
        H_f12c(a, 0x4A) = (dy << 8) / d;
        H_f12c(a, 0x4C) = (dz << 8) / d;
    }
    return d < limit;
}

/* Initializes scene-actor phase 1 with animation 7, sound 0x99, standard collision bounds, and model state;
 * while field +0x72 is clear it continues the common actor update. */
void f_UpdateFeedChicksSceneActorPhase1(u8 *a) {
    if (a[6] == 0) {
        a[0x5E] = 0;
        a[0x1B] &= 0xBF;
        f_StartActorSkeletalAnimation(a, D_8014E1A4, 7);
        f_AddEvilPigRobePower(6);
        f_PlaySoundEffect(0x99, 0, 0);
        M2C_FIELD(a, s16 *, 0x84) = 0x28;
        M2C_FIELD(a, s16 *, 0x86) = 0x50;
        a[6]++;
    }
    if (M2C_FIELD(a, s16 *, 0x72) == 0) {
        f_AdvanceActorSkeletalAnimation(a);
    }
}

extern s16 g_Tomba_yaw;
/* For actor variant 0, selects collision type 10 or 1 from the current route index ranges. */
void f_UpdateFeedChicksActorCollisionType(u8 *a) {
    if (a[3] == 0) {
        switch (M2C_FIELD(a, s16 *, 0x60)) {
        case 8:
        case 9:
        case 10:
        case 12:
        case 13:
        case 14:
            a[0x2A] = 1;
            return;
        case 3:
        case 4:
        case 5:
        case 16:
        case 17:
        case 18:
            a[0x2A] = 0xA;
            break;
        }
    }
}

/* Consumes the linked controller's short command at +0x0A: command 1 retires the actor and command 2 moves it
 * into phase 3. */
void f_ApplyFeedChicksSceneActorOwnerCommand(void *arg0) {
    s16 temp_v1;

    temp_v1 = M2C_FIELD(M2C_FIELD(arg0, void **, 0x10), s16 *, 0xA);
    switch (temp_v1) {                              /* irregular */
    case 1:
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    case 2:
        M2C_FIELD(arg0, s8 *, 5) = 3;
        M2C_FIELD(arg0, s8 *, 6) = 0;
        M2C_FIELD(arg0, s8 *, 7) = 1;
        return;
    }
}

/* Spawns the selected Feed the Chicks NPC variant and stores it in the controller with its dialogue index. */
void f_SpawnFeedChicksNpc(u8 *a) {
    u8 *p = f_AllocateActor((s32)a, 3, 2, 7);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleFeedChicksSceneActor;
        p[3] = a[3];
        M2C_FIELD(p, s16 *, 0x6C) = M2C_FIELD(a, s16 *, 0x8);
        M2C_FIELD(a, u8 **, 0xC) = p;
        if (a[3] == 3) {
            M2C_FIELD(a, s32 *, 0x10) = 0x1E;
        } else {
            M2C_FIELD(a, s32 *, 0x10) = 0x546;
        }
    }
}

/* Spawns a persistent chick visual at one of the two nests after progress indicates that chick is already
 * delivered. */
void f_SpawnFedChickNestActor(s32 a, s32 b, s32 c) {
    u8 *p = f_AllocateActor(a, 3, 2, 7);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleFeedChicksSceneActor;
        p[0x3] = 6;
        M2C_FIELD(p, s16 *, 0x68) = b;
        p[0x5E] = c;
    }
}

extern u8 D_8014C02C[];
extern u8 D_8014E4EC[];
void f_UpdateFishermensTownQuestActorVariant1(u8 *a);
void f_HandleFishermensTownQuestActorVariant60(u8 *a);
void f_HandleFishermensTownQuestActorVariant61(u8 *a);
void f_UpdateWindItUpQuestActor(u8 *a);
void f_UpdateFishermensTownQuestActorModelAnchor(u8 *a);
/* Shared Fishermen's Town quest-actor callback. Variant 0 starts the net bridge cutscene; variants 1 and
 * 0x5F..0x63 dispatch other town interactions including Stuck Fishhook and Wind It Up. */
void f_HandleFishermensTownQuestActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x12, *(s32 *)(g + 0x74), D_8014C02C) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x78);
        f_StartActorSkeletalAnimation(a, D_8014E4EC, 0);
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0x100;
        a[0xB] = 0;
        a[0x2B] = 0;
        *(s16 *)(a + 0x44) = 0x180;
        a[0x47] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_HandleNetBridgeCutsceneTrigger(a);
            break;
        case 1:
            f_UpdateFishermensTownQuestActorVariant1(a);
            break;
        case 2:
            break;
        case 0x5F:
            f_HandleStuckFishhookQuestNpc(a);
            break;
        case 0x60:
            f_HandleFishermensTownQuestActorVariant60(a);
            break;
        case 0x61:
            f_HandleFishermensTownQuestActorVariant61(a);
            break;
        case 0x62:
            f_UpdateWindItUpQuestActor(a);
            break;
        case 0x63:
            func_8018BF08(a);
            break;
        }
        f_UpdateFishermensTownQuestActorModelAnchor(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_801494B0[];
/* Interaction state machine for Fishermen's Town quest actor variant 0x60. It presents one of two dialogue
 * resources according to Static Explosion event state and animates the actor's transition before returning to
 * idle. */
void f_HandleFishermensTownQuestActorVariant60(u8 *a) {
    u8 k;

    switch (a[5]) {
    case 0:
        a[0] = 9;
        H_f12c(a, 0x80) = 0x50;
        H_f12c(a, 0x82) = 0xA0;
        H_f12c(a, 0x84) = 0x80;
        H_f12c(a, 0x86) = 0xE0;
        a[0xB] = 0;
        a[5]++;
        f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 4, 4);
        H_f12c(a, 0x56) = 0xC00;
        a[0x5E] = 0;
        break;
    case 1:
        k = a[0x2B];
        if (k == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            if (a[0x5E] == 0) {
                a[5]++;
                f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 9, 4);
                a[0x5E] = 1;
            } else {
                a[5] = k;
            }
        }
        break;
    case 2:
        H_f12c(a, 0x32) += 0x50;
        H_f12c(a, 0x36) += 0x50;
        if (a[0x79] != 0) {
            a[5]++;
        }
        break;
    case 3:
        a[5]++;
        f_InitializeActorScript(a, D_8014E4EC, D_801494B0);
        a[0x70] = 1;
        break;
    case 4:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[5] = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
    f_TestAndQueueActorForRender(a);
    f_UpdateActorScaledOffsetModelTransforms(a);
}

extern u8 D_801494D0[];
/* Interaction state machine for Fishermen's Town quest actor variant 0x61. It waits for contact, starts its
 * fixed dialogue resource, and returns to the idle interaction state after the message closes. */
void f_HandleFishermensTownQuestActorVariant61(u8 *a)
{
    switch (a[5]) {
    case 0:
        a[0] = 9;
        M2C_FIELD(a, s16 *, 0x80) = 0x50;
        M2C_FIELD(a, s16 *, 0x82) = 0xA0;
        M2C_FIELD(a, s16 *, 0x84) = 0x80;
        a[5] = 1;
        M2C_FIELD(a, s16 *, 0x86) = 0xE0;
        a[0xB] = 0;
        f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 0, 4);
        break;
    case 1:
        if (a[0x2B] == 3) {
            a[5] = 2;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 2:
        a[5]++;
        f_InitializeActorScript(a, D_8014E4EC, D_801494D0);
        a[0x70] = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[5] = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
    f_TestAndQueueActorForRender(a);
    f_UpdateActorScaledOffsetModelTransforms(a);
}

extern u8 D_8014959C[];
extern u8 D_8014967C[];
extern u8 D_80149684[];
extern u8 D_800BF9B5;
/* Waits for g_StuckFishhookProgress stage 4, presents the completion dialogue selected by Gold Fishhook
 * ownership, restores control/camera state, and returns nonzero when finished. */
s32 f_FinishStuckFishhookLineSequence(u8 *a) {
    switch (a[6]) {
    case 0:
        H_f12c(a, 0x40) = 0x41;
        a[6]++;
    case 1:
        if (--H_f12c(a, 0x40) == -1) {
            f_StartActorSkeletalAnimation(a, D_8014E4EC, 7);
            a[6]++;
        }
        break;
    case 2:
        if (D_800BF9B5 == 4 && a[0x79] != 0) {
            a[0x47] = 0;
            a[6]++;
        }
        break;
    case 3:
        a[6]++;
        f_InitializeActorScript(a, D_8014E4EC, D_8014959C);
        a[0x70] = 1;
        break;
    case 4:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            if (D_800BFAF9 == 0) {
                f_InitializeActorScript(a, D_8014E4EC, D_8014967C);
            } else {
                f_InitializeActorScript(a, D_8014E4EC, D_80149684);
            }
            a[0x70] = 1;
        }
        break;
    case 5:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            g_CameraState_mode = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_80149754[];
extern u8 D_80149774[];
extern u8 D_8014977C[];
/* Handles later Stuck Fishhook NPC interactions. Dialogue depends on Gold Fishhook ownership and Lost and
 * Found event state; returns nonzero after the dialogue closes. */
s32 f_HandleStuckFishhookLaterDialogue(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        if (g_GameState.itemCounts[0x45] != 0) {
            f_InitializeActorScript(p, D_8014E4EC, D_80149754);
        } else if (g_GameState.pad1[0x86] != 0xFF) {
            f_InitializeActorScript(p, D_8014E4EC, D_80149774);
        } else {
            f_InitializeActorScript(p, D_8014E4EC, D_8014977C);
        }
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 D_801494FC[];
extern u8 D_80149564[];
extern u8 *D_800BF868;
extern u8 g_EventTheStuckFishhookLine;
extern u8 g_EventLostAndFound;
extern s32 g_FileTableEntry29;
u8 *f_AllocateActor();
void f_HandleStuckFishhookLineActor();
/* f_StartStuckFishhookRecoveryEvent, inlined */
static inline s32 f_StartStuckFishhookRecoveryEvent_inl(u8 *a) {
    s32 one = 1;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = one;
            f_BeginScriptedInteractionAudio(1, 1);
            g_GameState.pad1[0x144] = one;
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, D_8014E4EC, D_801494FC);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            f_StartEvent(0x42);
            g_GameState.pad1[0x144] = 2;
            return 1;
        }
        break;
    }
    return 0;
}
/* f_RunStuckFishhookFollowupDialogue, inlined */
static inline s32 f_RunStuckFishhookFollowupDialogue_inl(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, D_8014E4EC, D_80149564);
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Main Stuck Fishhook quest NPC state machine. It spawns the line actor, starts event 0x42, advances progress
 * through stages 1 and 2, waits for the actor's stages 3 and 4, and routes later dialogue.\n\nEvent ownership
 * atlas: starts 0x42 The Stuck Fishhook Line. */
void f_HandleStuckFishhookQuestNpc(u8 *a)
{
    u8 *e = g_Tomba;
    GameState *g;
    GameState *g2;
    u8 *p;
    s32 r;
    s32 r2;

    switch (a[5]) {
    case 0:
        a[0] = 9;
        H_f12c(a, 0x80) = 0x50;
        H_f12c(a, 0x82) = 0xA0;
        H_f12c(a, 0x84) = 0x80;
        H_f12c(a, 0x86) = 0xE0;
        H_f12c(a, 0x56) = -0x400;
        a[0xB] = 1;
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x58) = 0;
        a[0x47] = 3;
        a[5]++;
        f_ReleaseActorModelParts(a);
        break;
    case 1:
        g = &g_GameState;
        if (g->pad1[0x85] == 0xFF) {
            a[5] = 5;
            a[0x47] = 0;
            break;
        }
        p = f_AllocateActor(a, 1, 2, 0x2F);
        *(void **)(p + 0x1C) = f_HandleStuckFishhookLineActor;
        if (p == NULL) {
            break;
        }
        D_800BF868 = p;
        if (g->pad1[0x144] == 0) {
            a[5] = 2;
        } else {
            a[5] = 3;
        }
        break;
    case 2:
        g2 = &g_GameState;
        if (g2->pad1[0x144] == 3) {
            a[5] = 4;
            a[6] = 0;
            break;
        }
        r = f_StartStuckFishhookRecoveryEvent_inl(a);
        if (r != 0) {
            a[5]++;
            a[6] = 0;
        }
        break;
    case 3:
        if (D_800BF9B5 == 3) {
            a[5] = 4;
            a[6] = 0;
            break;
        }
        r = f_RunStuckFishhookFollowupDialogue_inl(a);
        if (r != 0) {
            a[6] = 0;
        }
        break;
    case 4:
        r = f_FinishStuckFishhookLineSequence(a);
        if (r != 0) {
            a[5]++;
            a[6] = 0;
        }
        break;
    case 5:
        r = f_HandleStuckFishhookLaterDialogue(a);
        if (r != 0) {
            a[6] = 0;
        }
        break;
    }
    switch (a[7]) {
    case 0:
        if (g_TombaZone < 0x19) {
            r2 = 0;
            break;
        }
        if (f_InitializeMultiPartActorModel(a, 0x12, g_FileTableEntry29, D_8014C02C) != 0) {
            r2 = 1;
            break;
        }
        a[7]++;
        if (g_EventTheStuckFishhookLine == 0xFF) {
            f_StartActorSkeletalAnimation(a, D_8014E4EC, 4);
        } else {
            f_StartActorSkeletalAnimation(a, D_8014E4EC, 0xF);
        }
        r2 = 1;
        break;
    case 1:
        r2 = 1;
        if (g_TombaZone < 0x19) {
            f_ReleaseActorModelParts(a);
            r2 = 0;
            a[7]--;
        }
        break;
    }
    if (r2 == 0) {
        if (g_EventLostAndFound == 0xFF) {
            a[4] = 3;
        }
        return;
    }
    if (g_ScriptedInteractionMode != 0 || (u8)(e[0x2A] - 0x20) < 4) {
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
    } else if (a[0x47] == 3 && g_TombaY < -0xCE3) {
        a[1] = 2;
        f_QueueClass2Or9ActorForRender(a);
    }
    if (a[1] != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

extern u8 D_80149794[];
extern u8 D_80149854[];
extern u16 D_800BF830_u16;
/* f_StartNetBridgeQuestCutsceneDialogue, inlined */
static inline s32 f_StartNetBridgeQuestCutsceneDialogue_inl(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_InitializeActorScript(a, D_8014E4EC, D_80149794);
        a[0x70] = 1;
        g_GameState.pad1[0x17A] = 0;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 2:
        if (D_800BF830_u16 == 0xFFFF) {
            a[6] = 3;
            g_GameState.pad1[0x16C] = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 3:
        a[6] = 0;
        return 1;
    }
    return 0;
}
/* f_RunFishermensTownQuestDialogue, inlined */
static inline s32 f_RunFishermensTownQuestDialogue_inl(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_InitializeActorScript(a, D_8014E4EC, D_80149854);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 2:
        a[6] = 0;
        return 1;
    }
    return 0;
}
/* Runs the interaction at the intact net bridge. It constrains Tomba near the trigger, presents the opening
 * dialogue, and sets g_NetBridgeCutscene to stage 1. */
void f_HandleNetBridgeCutsceneTrigger(u8 *a)
{
    u8 *e = g_Tomba;
    GameState *g = &g_GameState;
    u8 f = g->pad1[0x16C];
    u8 k;

    if (f >= 2) {
        a[3] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        return;
    }
    switch (a[5]) {
    case 0:
        H_f12c(a, 0x80) = 0x3C;
        H_f12c(a, 0x82) = 0x78;
        H_f12c(a, 0x84) = 0x80;
        a[5] = 1;
        H_f12c(a, 0x86) = 0xE0;
        if (g->pad1[0x16C] == 0) {
            a[0] = 2;
        } else {
            a[0] = 9;
        }
        H_f12c(a, 0x2E) = 0x3958;
        H_f12c(a, 0x32) = -0x822;
        H_f12c(a, 0x36) = 0x10CC;
        H_f12c(a, 0x56) = 0xC00;
        a[0x2A] = 0x10;
        a[0x2B] = 0;
        f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 4, 4);
        a[0xB] = 1;
        a[0x47] = 0;
        break;
    case 1:
        if (f == 0) {
            if ((u8)(e[0x2A] - 0x10) < 2 && H_f12c(e, 0x36) >= 0x1109) {
                H_f12c(e, 0x36) = 0x1108;
                if (e[0x29] != 0) {
                    f_ResetTombaControlState(e);
                    a[5] = 2;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
            }
        } else if ((u8)(e[0x2A] - 0x10) < 2 && H_f12c(e, 0x36) >= 0x111D) {
            H_f12c(e, 0x36) = 0x111C;
        } else if ((k = a[0x2B]) == 3 && e[0x29] != 0) {
            f_ResetTombaControlState(e);
            a[5] = k;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 2:
        if (f_StartNetBridgeQuestCutsceneDialogue_inl(a) != 0) {
            a[5] = 1;
            a[0] = 9;
        }
        break;
    case 3:
        if (f_RunFishermensTownQuestDialogue_inl(a) != 0) {
            a[5] = 1;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

typedef struct { s16 vx, vy, vz, pad; } QSV;
void f_DrawA00GouraudRibbonSegment();
/* Draws the Fishermen's Town quest ribbon from actor fields +0x4E through +0x52. Variant 0 draws vertically,
 * 1 reaches Tomba, 2 uses a fixed offset, and 3 emits eight segments to the Fishhook actor. */
void f_DrawFishermensTownQuestRibbon(u8 *a)
{
    QSV v0;
    QSV v1;
    QSV w0;
    QSV w1;
    u8 *g = g_Tomba;
    u8 *q;
    s32 i;

    if (a[1] == 1) {
        f_DrawActorModelByRenderMode();
    }
    v0.vx = U(a, 0x4E);
    v0.vy = U(a, 0x50);
    v0.vz = U(a, 0x52);
    if (a[0x47] == 0) {
        v1.vx = v0.vx;
        v1.vy = v0.vy + 0x190;
        v1.vz = v0.vz;
        f_DrawA00GouraudRibbonSegment(&v0, &v1);
    } else if (a[0x47] == 1) {
        v1.vx = U(g, 0x2E);
        v1.vy = U(g, 0x32);
        v1.vz = U(g, 0x36);
        f_DrawA00GouraudRibbonSegment(&v0, &v1);
    } else if (a[0x47] == 2) {
        v1.vx = v0.vx + U(a, 0x80);
        v1.vy = U(a, 0x84) + 0x64;
        v1.vz = v0.vz;
        f_DrawA00GouraudRibbonSegment(&v0, &v1);
    } else if (a[0x47] == 3) {
        q = D_800BF868;
        v1.vx = U(q, 0x2E);
        v1.vy = U(q, 0x32);
        v1.vz = U(q, 0x36);
        w0.vx = v0.vx;
        w1.vx = v0.vx + (v1.vx - v0.vx) / 8;
        w0.vy = v0.vy;
        w1.vy = v0.vy + (v1.vy - v0.vy) / 8;
        w0.vz = v0.vz;
        w1.vz = v0.vz + (v1.vz - v0.vz) / 8;
        for (i = 0; i < 8; i++) {
            f_DrawA00GouraudRibbonSegment(&w0, &w1);
            w0.vx = w1.vx;
            w0.vy = w1.vy;
            w0.vz = w1.vz;
            w1.vx = v0.vx + ((v1.vx - v0.vx) * (i + 2)) / 8;
            w1.vy = v0.vy + ((v1.vy - v0.vy) * (i + 2)) / 8;
            w1.vz = v0.vz + ((v1.vz - v0.vz) * (i + 2)) / 8;
        }
    }
}

extern s16 g_ScratchVectorB[];
/* When the quest actor uses model mode 1, transforms a fixed local offset through the active model matrix and
 * stores the resulting world anchor at actor+0x4E..0x52. */
void f_UpdateFishermensTownQuestActorModelAnchor(u8 *a) {
    u8 *p;
    s16 *v;
    s16 *w;

    if (a[0xB] == 1) {
        p = M2C_FIELD(a, u8 **, 0xE8);
        v = g_ScratchVectorA;
        v[0] = 0;
        v[1] = -0x77;
        v[2] = 0;
        w = g_ScratchVectorB;
        ApplyMatrixSV(p + 0x18, v, w);
        M2C_FIELD(a, s16 *, 0x4E) = w[0] + M2C_FIELD(p, s16 *, 0x2C);
        M2C_FIELD(a, s16 *, 0x50) = w[1] + M2C_FIELD(p, s16 *, 0x30);
        M2C_FIELD(a, s16 *, 0x52) = w[2] + M2C_FIELD(p, s16 *, 0x34);
    }
}

extern u8 g_EventWindItUp;
/* Maintains Fishermen's Town quest actor variant 0x62 while the Wind It Up event is incomplete. It
 * initializes the visible model and idle update, then retires the actor after the event has been completed. */
void f_UpdateWindItUpQuestActor(u8 *a) {
    if (g_EventWindItUp != 0xFF) {
        a[4] = 3;
        return;
    }
    switch (a[6]) {
    case 0:
        a[6]++;
        a[0] = 2;
        M2C_FIELD(a, s16 *, 0x56) = 0x400;
        a[0xB] = 0;
        M2C_FIELD(a, s16 *, 0x40) = 8;
        f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 4, 4);
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(a);
    f_TestAndQueueActorForRender(a);
}

/* Initializes and updates the fixed-position Fishermen's Town quest actor variant 1, including its model,
 * orientation, and common collision/render processing. */
void f_UpdateFishermensTownQuestActorVariant1(u8 *a) {
    switch (a[5]) {
    case 0:
        a[5]++;
        a[0] = 2;
        a[0xB] = 1;
        M2C_FIELD(a, s16 *, 0x2E) = 0x3900;
        M2C_FIELD(a, s16 *, 0x32) = -0xAE0;
        M2C_FIELD(a, s16 *, 0x36) = 0x240;
        M2C_FIELD(a, s16 *, 0x56) = 0x400;
        f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 4, 4);
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

extern u8 D_801494F0[];
extern u8 D_800E806E;
/* Four-stage town quest transition: starts transition mode 7, waits for the scripted camera/state block,
 * delays 30 frames, closes the transition, and returns one when global state reaches 3. */
s32 f_RunFishermensTownQuestTransition(u8 *a)
{
    s32 pad[4];
    s32 s = a[0x78];

    switch (s) {
    case 0:
        f_SetCameraMode(7);
        f_SetCameraFocusPosition(g_Tomba_x);
        f_StartCameraTransformInterpolation(g_CameraState_u8Array, D_801494F0, 0x40);
        a[0x78]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(g_CameraState_u8Array) != s) {
            return 0;
        }
        H_f12c(a, 0x40) = 0x1E;
        a[0x78]++;
        break;
    case 2:
        if (--H_f12c(a, 0x40) != -1) {
            return 0;
        }
        a[0x78]++;
        f_RestorePreviousCameraMode();
        return 0;
    case 3:
        if (D_800E806E == s) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Spawns town quest reward-visual variant 6, whose completion path grants Bird Clothes item 0x0E. */
s32 f_SpawnBirdClothesRewardVisualActor(s32 a) {
    u8 *p = f_AllocateActor(a, 0, 3, 16);

    if (p == NULL) {
        return 0;
    }
    p[0x3] = 6;
    M2C_FIELD(p, void **, 0x1C) = f_HandleTownQuestRewardVisualActor;
    return 1;
}

/* Spawns town quest reward-visual variant 7, whose completion path grants Mermaid Scale item 0x23. */
s32 f_SpawnMermaidScaleRewardVisualActor(s32 a) {
    u8 *p = f_AllocateActor(a, 0, 3, 16);

    if (p == NULL) {
        return 0;
    }
    p[0x3] = 7;
    M2C_FIELD(p, void **, 0x1C) = f_HandleTownQuestRewardVisualActor;
    return 1;
}

/* Starts the initial Stuck Fishhook interaction on contact class 3, runs its dialogue, starts event 0x42, and
 * advances g_StuckFishhookProgress from 1 to 2.\n\nEvent ownership atlas: starts 0x42 The Stuck Fishhook
 * Line. */
s32 f_StartStuckFishhookRecoveryEvent(u8 *a) {
    s32 one = 1;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = one;
            f_BeginScriptedInteractionAudio(1, 1);
            D_800BF9B5 = one;
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, D_8014E4EC, D_801494FC);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            f_StartEvent(0x42);
            D_800BF9B5 = 2;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs the follow-up Stuck Fishhook dialogue after contact class 3 and returns one when the dialogue actor
 * has completed. */
s32 f_RunStuckFishhookFollowupDialogue(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, D_8014E4EC, D_80149564);
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

/* Spawns Gold Fishhook pickup presentation subtype 1, stores it as the parent's linked reward actor, and
 * returns one. */
s32 f_SpawnReturnedGoldFishhookPickup(s32 arg0) {
    M2C_FIELD(arg0, s32 *, 0x14) = f_SpawnGoldFishhookPickup(arg0, 1);
    return 1;
}

/* Removes one Gold Fishhook item 0x45 without the normal removal message, queues message mode 4 for the item,
 * and returns one. */
s32 f_RemoveGoldFishhookForQuest(void) {
    f_RemoveItemWithoutMessage(0x45, 1);
    f_QueueItemMessage(0x45, 4);
    return 1;
}

/* Loads and displays the Stuck Fishhook quest actor beyond area location 0x18, selecting its model state from
 * event completion, and unloads it when the player leaves that area range. */
s32 f_UpdateStuckFishhookActorAreaVisibility(u8 *a, s32 r) {
    switch (a[7]) {
    case 0:
        if (g_TombaZone < 0x19) {
            r = 0;
            break;
        }
        if (f_InitializeMultiPartActorModel(a, 0x12, g_FileTableEntry29, D_8014C02C) != 0) {
            r = 1;
            break;
        }
        a[7]++;
        if (g_EventTheStuckFishhookLine == 0xFF) {
            f_StartActorSkeletalAnimation(a, D_8014E4EC, 4);
        } else {
            f_StartActorSkeletalAnimation(a, D_8014E4EC, 0xF);
        }
        r = 1;
        break;
    case 1:
        r = 1;
        if (g_TombaZone < 0x19) {
            f_ReleaseActorModelParts(a, 1);
            r = 0;
            a[7]--;
        }
        break;
    }
    return r;
}

extern s8 D_800BF9DD_s8;
/* Runs the quest dialogue, waits for global dialogue teardown, starts Net Bridge cutscene stage 1, resets
 * Mystery progress, and returns one after its final state. */
s32 f_StartNetBridgeQuestCutsceneDialogue(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_InitializeActorScript(a, D_8014E4EC, D_80149794);
        a[0x70] = 1;
        D_800BF9EB = 0;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 2:
        if (D_800BF830_u16 == 0xFFFF) {
            a[6] = 3;
            D_800BF9DD_s8 = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 3:
        a[6] = 0;
        return 1;
    }
    return 0;
}

/* Runs a compact two-stage Fishermen's Town quest dialogue and returns one after the dialogue actor finishes. */
s32 f_RunFishermensTownQuestDialogue(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_InitializeActorScript(a, D_8014E4EC, D_80149854);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 2:
        a[6] = 0;
        return 1;
    }
    return 0;
}

typedef struct {
    s16 vx, vy, vz, pad;
} LSV;
typedef struct {
    s32 vx, vy, vz, pad;
} LV;
typedef struct {
    s16 p0, x, p1, y, p2, z;
} LPos;
extern s16 D_80149890[];
extern s16 D_8014989C[];
extern s16 D_801498A8[];
void f_DrawLaunchedTownActorChildEffect(u8 *a);
static inline s32 LLerp(s32 t, s32 p, s32 q, s32 n)
{
    p *= t;
    q *= n - t;
    p += q;
    return p / n;
}
static inline void LAttach(u8 *a)
{
    LSV sv;
    LV v;
    u8 *o = *(u8 **)(a + 0x10);
    u8 *m = PARTS(o)[o[8] - 1] + 0x18;
    s32 t = H_f12c(a, 0x64);

    if (t < 0) {
        t = 0;
    } else if (t > 0x14) {
        t = 0x14;
    }
    sv.vx = 0;
    sv.vy = LLerp(t, -0x92, 0x19, 0x14);
    sv.vz = LLerp(t, 0x1B, -0xA3, 0x14);
    ApplyMatrix(m, &sv, &v);
    v.vx += *(s32 *)(m + 0x14);
    v.vy += *(s32 *)(m + 0x18);
    v.vz += *(s32 *)(m + 0x1C);
    H_f12c(a, 0x2E) = v.vx;
    H_f12c(a, 0x32) = v.vy;
    H_f12c(a, 0x36) = v.vz;
    if (H_f12c(a, 0x64) > 0) {
        H_f12c(a, 0x64)--;
    }
    H_f12c(a, 0x60) = 0;
    if (H_f12c(a, 0x62) <= 0x100) {
        H_f12c(a, 0x62) += 0xC;
    }
    H_f12c(a, 0x62) += rcos(H_f12c(a, 0x42)) >> 8;
    H_f12c(a, 0x42) += 0x199;
}
static inline s16 *LPick(u8 v, s8 k)
{
    s16 *p;
    switch (v) {
    case 1:
        p = D_80149890 + k * 2;
        break;
    case 2:
        p = D_8014989C + k * 2;
        break;
    case 3:
        p = D_801498A8 + k * 2;
        break;
    }
    return p;
}
/* Lifecycle callback for the child emitted from the final model part of the segmented town actor. It
 * initially follows that part, then launches under its own motion and emits variant-specific effects. The
 * child's canonical object identity remains unresolved. */
void f_HandleLaunchedTownActorChild(u8 *a) {
    u8 *o = *(u8 **)(a + 0x10);
    s16 *p;
    s32 c, k;

    switch (a[4]) {
    case 0:
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = f_DrawLaunchedTownActorChildEffect;
        a[0] = 2;
        H_f12c(a, 0x80) = 0x64;
        H_f12c(a, 0x82) = 0xC8;
        H_f12c(a, 0x84) = 0x50;
        a[4] = 1;
        H_f12c(a, 0x86) = 0xA0;
        H_f12c(a, 0x40) = 0;
        c = o[3];
        k = o[0x46];
        a[3] = c;
        p = LPick(c, k);
        H_f12c(a, 0x88) = p[0];
        H_f12c(a, 0x8C) = p[1];
        H_f12c(a, 0x62) = 0;
        H_f12c(a, 0x64) = 0x14;
        H_f12c(a, 0x42) = 0;
        break;
    case 1:
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x56) = -*(u16 *)&g_CameraYaw;
        H_f12c(a, 0x58) = 0;
        switch (a[5]) {
        case 0:
            if (o[0x2B] != 0) {
                a[5] = 1;
            }
            LAttach(a);
            break;
        case 1:
            LAttach(a);
            if (o[0x2B] >= 2) {
                a[5]++;
                H_f12c(a, 0x48) = U(a, 0x2E);
                H_f12c(a, 0x4A) = U(a, 0x32);
                H_f12c(a, 0x4C) = U(a, 0x36);
            }
            break;
        case 2:
            {
                s16 ang = H_f12c(a, 0x40);
                s32 t, u, x, y, z, s, d, base;
                s16 w, e; s32 c, dd;

                H_f12c(a, 0x62) += rcos(H_f12c(a, 0x42)) >> 8;
                H_f12c(a, 0x42) += 0x199;
                t = H_f12c(a, 0x40) >> 8;
                u = t + 2;
                base = H_f12c(a, 0x4A);
                if (u < 0) {
                    u = 0;
                }
                y = 0x3200;
                y *= (u - 0x20) * (u - 0x20);
                y -= 0xC80000;
                y >>= 16;
                y += base;
                if (u < 0x40) {
                    u -= 0x40;
                    u = -((u * u) << 16) / 0x1000;
                    u += 0x10000;
                } else {
                    u = 0x10000;
                }
                x = (((H_f12c(a, 0x88) - H_f12c(a, 0x48)) * u) >> 16) + H_f12c(a, 0x48);
                z = (((H_f12c(a, 0x8C) - H_f12c(a, 0x4C)) * u) >> 16) + H_f12c(a, 0x4C);
                if (t < 0x20) {
                    do {
                        s = 0;
                    } while (0);
                } else {
                    s = (t - 0x20) / 4;
                    if (s >= 6) {
                        s = 5;
                    } else if (s < 0) {
                        s = 0;
                    }
                }
                w = __builtin_abs(ang - 0x2000);
                do {
                    c = (w >> 3) + 0x100;
                    d = (s16)c;
                } while (0);
                dd = c <= 0x300;
                H_f12c(a, 0x60) = s;
                H_f12c(a, 0x2E) = x;
                H_f12c(a, 0x32) = y;
                H_f12c(a, 0x36) = z;
                if (!dd) {
                    d = 0x300;
                }
                ang += d;
                if (ang >= 0x6400) {
                    f_SpawnTransientEffectAtFixedPosition(0x107, a + 0x2C, -0x3C);
                    a[4] = 3;
                } else if (ang > 0x2000 && !f_ResolveLaunchedTownChildActorContact(a) && f_TestActorCylinderOverlap(g_Tomba, a)) {
                    LPos pos;
                    a[4] = 3;
                    pos.x = U(a, 0x2E);
                    pos.y = U(a, 0x32);
                    pos.z = U(a, 0x36);
                    f_SpawnTransientEffectAtFixedPosition(0x103, &pos, -4);
                } else {
                    H_f12c(a, 0x40) = ang;
                }
            }
            break;
        }
        if (a[3] != 1 || g_Tomba_zone < 4) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
        }
        break;
    case 2:
        {
            LPos pos;
            pos.x = U(a, 0x2E);
            pos.y = U(a, 0x32);
            pos.z = U(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x103, &pos, -4);
        }
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define PT_cd5f(p, o) (*(u8 **)((u8 *)(p) + (o)))
/* Updates a Small Fish while attached to a linked animated object. It follows the object's transform and
 * oscillates a local offset; returns nonzero while attachment motion is active. */
s32 f_UpdateSmallFishAttachmentMotion(u8 *a)
{
    u8 *o;

    switch (a[6]) {
    case 0:
        o = PT_cd5f(a, 0x10);
        if (o[0x5F] == 0) {
            return 0;
        }
        if (H_f12c(o, 0x62) == 0) {
            return 0;
        }
        H_f12c(a, 0x92) = 0x2000;
        a[6] = 1;
        H_f12c(a, 0x42) = 0;
        H_f12c(a, 0x96) = -0x800;
        f_TransformPointByModelPart(W_d1fb(o, 0xC0), a + 0x64, g_ScratchVectorA);
        H_f12c(a, 0x2E) = g_ScratchVectorA[0];
        H_f12c(a, 0x32) = g_ScratchVectorA[1];
        H_f12c(a, 0x36) = g_ScratchVectorA[2];
        W_d1fb(a, 0x30) += H_f12c(a, 0x6C) << 8;
        return 1;
    case 1:
        if (PT_cd5f(a, 0x10)[0x5F] != 0) {
            H_f12c(a, 0x6C) += U(a, 0x92);
            H_f12c(a, 0x92) += U(a, 0x96);
            if (H_f12c(a, 0x92) < -0x2000) {
                H_f12c(a, 0x92) = 0x2000;
                H_f12c(a, 0x96) = -0x800;
            }
            f_TransformPointByModelPart(W_d1fb(PT_cd5f(a, 0x10), 0xC0), a + 0x64, g_ScratchVectorA);
            H_f12c(a, 0x2E) = g_ScratchVectorA[0];
            H_f12c(a, 0x32) = g_ScratchVectorA[1];
            H_f12c(a, 0x36) = g_ScratchVectorA[2];
            W_d1fb(a, 0x30) += H_f12c(a, 0x6C) << 8;
        } else {
            a[6] = 2;
        }
        return 1;
    case 2:
        H_f12c(a, 0x6C) += U(a, 0x92);
        H_f12c(a, 0x92) += U(a, 0x96);
        if (H_f12c(a, 0x92) >= -0x2000) {
            f_TransformPointByModelPart(W_d1fb(PT_cd5f(a, 0x10), 0xC0), a + 0x64, g_ScratchVectorA);
            H_f12c(a, 0x2E) = g_ScratchVectorA[0];
            H_f12c(a, 0x32) = g_ScratchVectorA[1];
            H_f12c(a, 0x36) = g_ScratchVectorA[2];
            W_d1fb(a, 0x30) += H_f12c(a, 0x6C) << 8;
            return 1;
        }
        a[6] = 0;
        H_f12c(a, 0x6C) = 0;
        break;
    }
    return 0;
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
/* Applies the repeating vertical and rotational motion used by suspended Small Fish variants, including
 * aquatic-plant and Windmill placements. */
void f_AnimateSmallFishSuspendedMotion(u8 *a) {
    switch (a[5]) {
    case 0:
        a[5]++;
        f_StartActorTimedFrameSequence(a, D_8014C808, 3);
        H_f12c(a, 0x40) = 0x5A;
        H_f12c(a, 0x48) = 0x10;
        H_f12c(a, 0x4E) = -2;
        H_f12c(a, 0x64) = 0;
        H_f12c(a, 0x68) = 0;
    case 1:
    case 3:
        if (--H_f12c(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 2:
        H_f12c(a, 0x64) += H_f12c(a, 0x48);
        H_f12c(a, 0x48) += H_f12c(a, 0x4E);
        if ((H_f12c(a, 0x56) += 0x80) == 0x800) {
            H_f12c(a, 0x40) = 0x5A;
            H_f12c(a, 0x48) = -0x10;
            H_f12c(a, 0x4E) = 2;
            a[5]++;
        }
        break;
    case 4:
        H_f12c(a, 0x64) += H_f12c(a, 0x48);
        H_f12c(a, 0x48) += H_f12c(a, 0x4E);
        if ((H_f12c(a, 0x56) -= 0x80) == 0) {
            a[5] = 1;
            H_f12c(a, 0x40) = 0x5A;
            H_f12c(a, 0x48) = 0x10;
            H_f12c(a, 0x4E) = -2;
        }
        break;
    }
    f_AdvanceActorTimedFrameSequence(a);
}

/* Animates a released Small Fish through alternating launch arcs, gravity, collision, impact sound, and
 * rotation. */
void f_AnimateReleasedSmallFishBounce(u8 *a)
{
    s32 one;

    if (f_TestAndQueueActorForRender(a) == 0) {
        return;
    }
    one = 1;
    switch (a[5]) {
    case 0:
        a[5] = one;
        f_StartActorTimedFrameSequence(a, D_8014C808, 4);
        a[0] = one;
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x56) = 0;
        H_f12c(a, 0x58) = 0;
        break;
    case 1:
        a[5] = 2;
        if (rand() % 3 == 0) {
            H_f12c(a, 0x4A) = -0x1400;
            H_f12c(a, 0x50) = 0x180;
        } else {
            H_f12c(a, 0x4A) = -0xC00;
            H_f12c(a, 0x50) = 0x200;
        }
    case 2:
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (H_f12c(a, 0x4A) > 0) {
            a[5]++;
        }
        break;
    case 3:
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        H_f12c(a, 0x4A) += U(a, 0x50);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U(a, 0x86) - U(a, 0x84))) != 0) {
            f_PlaySoundEffect(0x8F, 0, 0);
            f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0xA);
            a[5] = one;
            H_f12c(a, 0x56) += 0x800;
        }
        break;
    }
    f_AdvanceActorTimedFrameSequence(a);
}

extern u8 D_800BF9CC;
/* Keeps a Small Fish attached to an aquatic plant until that plant's persistent destroyed bit is set, then
 * transitions the fish to its released bounce behavior. */
void f_UpdateAquaticPlantSmallFish(u8 *a)
{
    u8 *o;

    switch (a[0x5E]) {
    case 0:
        o = PT_cd5f(a, 0x10);
        if ((D_800BF9CC >> o[3]) & 1) {
            H_f12c(a, 0x2E) = H_f12c(o, 0x2E);
            H_f12c(a, 0x32) = H_f12c(o, 0x32);
            H_f12c(a, 0x36) = H_f12c(o, 0x36);
            a[0x5E] = 1;
            a[5] = 0;
            a[6] = 0;
            a[0] = 1;
            break;
        }
        a[1] = o[1];
        if (a[1] == 0) {
            break;
        }
        f_QueueClass2Or9ActorForRender(a);
        if (f_UpdateSmallFishAttachmentMotion(a) != 0) {
            break;
        }
        H_f12c(a, 0x66) = -(H_f12c(PT_cd5f(a, 0x10), 0x84) / 2);
        f_AnimateSmallFishSuspendedMotion(a);
        f_TransformPointByModelPart(W_d1fb(PT_cd5f(a, 0x10), 0xC0), a + 0x64, g_ScratchVectorA);
        H_f12c(a, 0x2E) = g_ScratchVectorA[0];
        H_f12c(a, 0x32) = g_ScratchVectorA[1];
        H_f12c(a, 0x36) = g_ScratchVectorA[2];
        W_d1fb(a, 0x30) += H_f12c(a, 0x6C) << 8;
        break;
    case 1:
        f_AnimateReleasedSmallFishBounce(a);
        break;
    }
}

/* Applies the repeating lateral, vertical, and rotational idle motion used by Small Fish attached around the
 * intact net bridge. */
void f_AnimateNetBridgeFishIdle(u8 *a)
{
    switch (a[6]) {
    case 0:
        H_f12c(a, 0x48) = 0x1000;
        H_f12c(a, 0x4E) = -0x200;
        a[6]++;
        if (U(a, 0x60) & 1) {
            s32 v = 0x400;
            H_f12c(a, 0x44) = v;
        } else {
            H_f12c(a, 0x44) = 0xC00;
        }
        H_f12c(a, 0x52) = -0x40;
    case 1:
        W_d1fb(a, 0x2C) += H_f12c(a, 0x44) << 8;
        H_f12c(a, 0x44) += U(a, 0x52);
        if (H_f12c(a, 0x44) == 0) {
            H_f12c(a, 0x44) = -0xC00;
            H_f12c(a, 0x52) = 0x40;
            a[6]++;
        }
        break;
    case 2:
        W_d1fb(a, 0x2C) += H_f12c(a, 0x48) << 8;
        H_f12c(a, 0x48) += U(a, 0x4E);
        H_f12c(a, 0x56) += 0x80;
        if (H_f12c(a, 0x56) == 0x800) {
            H_f12c(a, 0x40) = 0x5A;
            H_f12c(a, 0x48) = -0x1000;
            H_f12c(a, 0x4E) = 0x200;
            a[6]++;
        }
        break;
    case 3:
        W_d1fb(a, 0x2C) += H_f12c(a, 0x44) << 8;
        H_f12c(a, 0x44) += U(a, 0x52);
        if (H_f12c(a, 0x44) == 0) {
            H_f12c(a, 0x44) = 0xC00;
            H_f12c(a, 0x52) = -0x40;
            a[6]++;
        }
        break;
    case 4:
        W_d1fb(a, 0x2C) += H_f12c(a, 0x48) << 8;
        H_f12c(a, 0x48) += U(a, 0x4E);
        H_f12c(a, 0x56) -= 0x80;
        if (H_f12c(a, 0x56) == 0) {
            a[6] = 1;
            H_f12c(a, 0x40) = 0x5A;
            H_f12c(a, 0x48) = 0x1000;
            H_f12c(a, 0x4E) = -0x200;
        }
        break;
    }
}

typedef struct {
    s16 x, y, z;
} SmallFishSpot;
extern SmallFishSpot D_801498B0[];
extern u8 g_ViewMatrix[];
/* Positions a bridge Small Fish from either its linked bridge record or a fixed placement table. Before
 * cutscene stage 0x0E it runs idle motion; at stage 0x0E it releases the fish. */
void f_UpdateNetBridgeFishBeforeCollapse(u8 *a, s32 fixed)
{
    u8 *o;
    SmallFishSpot *p;
    s32 k;
    SmallFishSpot *t;
    s32 st;

    o = PT_cd5f(a, 0x10);
    st = a[5];
    switch (st) {
    case 0:
        a[5]++;
        if (fixed == 0) {
            H_f12c(a, 0x2E) = U(o, 0x2C) - 0x14;
            H_f12c(a, 0x32) = U(o, 0x30) - 0xC8;
            H_f12c(a, 0x36) = U(o, 0x34);
        } else {
            t = D_801498B0;
            k = H_f12c(a, 0x60) - 2;
            p = &t[k];
            H_f12c(a, 0x2E) = p->x;
            H_f12c(a, 0x32) = p->y;
            H_f12c(a, 0x36) = p->z;
        }
        a[0xB] = 0x13;
        H_f12c(a, 0x54) = 0x100;
        f_StartActorTimedFrameSequence(a, D_8014C808, 3);
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_SetIdentityMatrix(a + 0x98);
            RotMatrix(a + 0x54, a + 0x98);
            MulMatrix2(g_ViewMatrix, a + 0x98);
            f_AdvanceActorTimedFrameSequence(a);
        }
        if (D_800BF9DD == 0xE) {
            if ((rand() & 0x3F) == 0) {
                f_SpawnTransientEffectAtFixedPosition(0x107, a + 0x2C, -0xA);
            }
            H_f12c(a, 0x2E) = U(o, 0x2C) + ((rand() & 3) - 1) * 0x28;
            H_f12c(a, 0x32) = U(o, 0x30);
            H_f12c(a, 0x36) = U(o, 0x34);
            a[0x5E] = st;
            a[5] = 0;
            a[6] = 0;
        } else if (D_800BF9DD < 0xE) {
            f_AnimateNetBridgeFishIdle(a);
        }
        break;
    }
}

typedef struct {
    s16 v[5];
} SmallFishBridgeOffsets;
extern SmallFishBridgeOffsets D_80109B44;
/* Updates bridge Small Fish after the collapse begins. Fish follow the moving bridge before stage 0x0F, then
 * enter repeated collision-driven jump arcs. */
void f_UpdateNetBridgeFishAfterCollapse(u8 *a)
{
    SmallFishBridgeOffsets tbl = D_80109B44;
    SmallFishBridgeOffsets *t;
    u8 *o;
    s32 k;
    s32 n;

    if (PT_cd5f(a, 0x14)[1] == 0) {
        return;
    }
    t = &tbl;
    o = PT_cd5f(a, 0x10);
    switch (a[5]) {
    case 0:
        a[5] = 1;
        a[0] = 1;
        a[0xB] = 0x10;
        H_f12c(a, 0x5A) = 0;
        a[0x47] = 0;
        a[0x46] = a[0x60] & 3;
        f_SpawnTransientEffectAtFixedPosition(0x107, a + 0x2C, -0xA);
        H_f12c(a, 0x2E) = U(o, 0x2C) + t->v[H_f12c(a, 0x60)];
        H_f12c(a, 0x32) = U(o, 0x30) - 0x20;
        H_f12c(a, 0x36) = U(o, 0x34);
        f_StartActorTimedFrameSequence(a, D_8014C808, 4);
    case 1:
        if (D_800BF9DD >= 0xF) {
            a[5]++;
            break;
        }
        if (H_f12c(a, 0x32) >= W_d1fb(o, 0x30)) {
            if ((rand() & 0xF) == 0) {
                f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x50);
            }
            H_f12c(a, 0x2E) = U(o, 0x2C) + tbl.v[H_f12c(a, 0x60)];
            H_f12c(a, 0x32) = U(o, 0x30) - 0x20;
            H_f12c(a, 0x36) = U(o, 0x34);
        }
        f_AdvanceActorTimedFrameSequence(a);
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        n = 3;
        k = a[0x46] & n;
        a[5] = n;
        if (k == 0 || k == 2) {
            H_f12c(a, 0x4A) = -0x1800;
            H_f12c(a, 0x4C) = 0;
            H_f12c(a, 0x50) = 0x180;
        } else {
            if (k == 1) {
                H_f12c(a, 0x4C) = 0x400;
            } else {
                H_f12c(a, 0x4C) = -0x400;
            }
            H_f12c(a, 0x4A) = -0x1000;
            H_f12c(a, 0x50) = 0x200;
        }
    case 3:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        W_d1fb(a, 0x34) += H_f12c(a, 0x4C) << 8;
        if (H_f12c(a, 0x36) < W_d1fb(o, 0x34) - 0x40) {
            H_f12c(a, 0x36) = U(o, 0x34) - 0x40;
        } else if (W_d1fb(o, 0x34) + 0x40 < H_f12c(a, 0x36)) {
            H_f12c(a, 0x36) = U(o, 0x34) + 0x40;
        }
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        H_f12c(a, 0x4A) += U(a, 0x50);
        f_AdvanceActorTimedFrameSequence(a);
        if (a[0x29] != 0) {
            a[5] = 2;
            a[0x47] = 1 - a[0x47];
            a[0x46]++;
            H_f12c(a, 0x32) -= 8;
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        break;
    }
}

typedef struct {
    s16 v[3];
} SmallFishDropCounts;
extern SmallFishDropCounts D_80109B50;
/* Runs the multi-bounce drop sequence for fixed bridge Small Fish placements and advances them to their
 * post-collapse behavior. */
void f_AnimateNetBridgeFishDropSequence(u8 *a)
{
    SmallFishDropCounts tbl = D_80109B50;
    u8 *o = PT_cd5f(a, 0x10);
    u16 n;

    switch (a[5]) {
    case 0:
        if (H_f12c(a, 0x32) >= W_d1fb(o, 0x30)) {
            n = tbl.v[H_f12c(a, 0x60) - 2];
            a[5]++;
            H_f12c(a, 0x5A) = 0;
            a[0] = 1;
            a[0xB] = 0x10;
            a[0x47] = 0;
            a[0x46] = a[0x60] & 1;
            H_f12c(a, 0x40) = n;
            f_StartActorTimedFrameSequence(a, D_8014C808, 4);
        }
        break;
    case 1:
    case 5:
        H_f12c(a, 0x4A) = -0x1800;
        H_f12c(a, 0x50) = 0x400;
        a[5]++;
        break;
    case 2:
    case 4:
    case 6:
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (a[0x46] != 0) {
            W_d1fb(a, 0x2C) += 0x80000;
        } else {
            W_d1fb(a, 0x2C) -= 0x80000;
        }
        if (H_f12c(a, 0x32) >= W_d1fb(o, 0x30)) {
            W_d1fb(a, 0x30) = W_d1fb(o, 0x30) << 16;
            H_f12c(a, 0x40)--;
            if (H_f12c(a, 0x40) == 0) {
                H_f12c(a, 0x40) = 1;
                a[5]++;
            } else {
                a[5]--;
            }
            a[0x47] = 1 - a[0x47];
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        break;
    case 3:
    case 7:
        H_f12c(a, 0x4A) = -0x2000;
        H_f12c(a, 0x50) = 0x200;
        a[0] = 2;
        a[5]++;
        break;
    case 8:
        if (a[0x46] != 0) {
            W_d1fb(a, 0x2C) += 0x80000;
        } else {
            W_d1fb(a, 0x2C) -= 0x80000;
        }
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        H_f12c(a, 0x4A) += U(a, 0x50);
        break;
    }
    if ((rand() & 0x3F) == 0) {
        f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x50);
    }
    f_TestAndQueueActorForRender(a);
    f_AdvanceActorTimedFrameSequence(a);
    if (a[5] == 8 && a[1] == 0) {
        a[0x5E] = 2;
        a[5] = 0;
        a[6] = 0;
    }
}

typedef struct {
    s16 v[6];
} SmallFishSpots;
extern SmallFishSpots D_80109B7C;
/* Animates fixed Small Fish placements through alternating horizontal directions and repeated gravity-driven
 * hops. */
void f_AnimateFixedSmallFishHops(u8 *a)
{
    SmallFishSpots tbl = D_80109B7C;
    u8 k = a[0x60] - 2;
    s16 *p = &tbl.v[k * 3];

    switch (a[5]) {
    case 0:
        a[5] = 1;
        a[0] = 1;
        a[0xB] = 0x10;
        H_f12c(a, 0x5A) = 0;
        a[0x46] = k;
        a[0x47] = k;
        H_f12c(a, 0x2E) = p[0];
        H_f12c(a, 0x32) = p[1];
        H_f12c(a, 0x36) = p[2];
        f_StartActorTimedFrameSequence(a, D_8014C808, 4);
        break;
    case 1:
        a[5] = 2;
        H_f12c(a, 0x48) = -(a[0x46] << 10);
        H_f12c(a, 0x4A) = (a[0x46] << 11) - 0x1800;
        H_f12c(a, 0x50) = (a[0x46] << 5) + 0x180;
    case 2:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        W_d1fb(a, 0x2C) += H_f12c(a, 0x48) << 8;
        if (H_f12c(a, 0x2E) < p[0] - 0x40) {
            H_f12c(a, 0x2E) = p[0] - 0x40;
        } else if (p[0] + 0x40 < H_f12c(a, 0x2E)) {
            H_f12c(a, 0x2E) = p[0] + 0x40;
        }
        W_d1fb(a, 0x30) += H_f12c(a, 0x4A) << 8;
        H_f12c(a, 0x4A) += U(a, 0x50);
        f_AdvanceActorTimedFrameSequence(a);
        if (p[1] <= H_f12c(a, 0x32)) {
            a[5] = 1;
            a[0x46] = 1 - a[0x46];
            a[0x47] = a[0x46];
            H_f12c(a, 0x32) -= 8;
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        break;
    }
}

/* Shared Small Fish callback. Variants cover aquatic plants, net bridge placements, generic linked objects,
 * and Windmill fish. Collection grants item 0x77 and records mapped persistent bits. */
void f_HandleSmallFishActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        W_d1fb(a, 0x3C) = g_FileTableEntry10;
        a[0xB] = 0x12;
        H_f12c(a, 0x80) = 0x1E;
        H_f12c(a, 0x82) = 0x28;
        H_f12c(a, 0x84) = 0x10;
        H_f12c(a, 0x5C) = 0;
        a[0x46] = 0;
        a[0x47] = 0;
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x56) = 0;
        H_f12c(a, 0x58) = 0;
        H_f12c(a, 0x86) = 0x20;
        a[0x29] = 0;
        H_f12c(a, 0x6C) = 0;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateAquaticPlantSmallFish(a);
            break;
        case 1:
            if (D_800BF9DD >= 0xF) {
                a[0x5E] = 1;
            }
            switch (a[0x5E]) {
            case 0:
                f_UpdateNetBridgeFishBeforeCollapse(a, 0);
                break;
            case 1:
                f_UpdateNetBridgeFishAfterCollapse(a);
                break;
            }
            break;
        case 2: {
            u8 *b = P(a, 0x10);
            u8 *p = a;

            switch (p[6]) {
            case 0:
                p[6] = 1;
                f_StartActorTimedFrameSequence(p, D_8014C808, 4);
                p[0xB] = 0x10;
                H_f12c(p, 0x5A) = 0xA00;
                p[8] = 0xFC;
                H_f12c(p, 0x88) = 0x18;
                p[0x47] = 0;
                H_f12c(p, 0x8A) = 0x50;
                H_f12c(p, 0x8C) = 0;
            case 1:
                if (b[0x3F] != 0) {
                    p[1] = 1;
                    f_QueueClass2Or9ActorForRender(p);
                    f_TransformPointByModelPart(b, p + 0x88, g_ScratchVectorA);
                    H_f12c(p, 0x2E) = g_ScratchVectorA[0];
                    H_f12c(p, 0x32) = g_ScratchVectorA[1];
                    H_f12c(p, 0x36) = g_ScratchVectorA[2];
                    f_AdvanceActorTimedFrameSequence(p);
                }
                break;
            }
            break;
        }
        case 3:
            switch (a[6]) {
            case 0:
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 4);
                break;
            case 1:
                if (f_UpdateUsedItemAttachmentPresentation(a) != 0) {
                    a[4] = 3;
                }
                break;
            }
            break;
        case 4:
            if (D_800BF9DD >= 0xF) {
                a[0x5E] = 2;
            }
            switch (a[0x5E]) {
            case 0:
                f_UpdateNetBridgeFishBeforeCollapse(a, 0);
                break;
            case 1:
                f_AnimateNetBridgeFishDropSequence(a);
                break;
            case 2:
                f_UpdateNetBridgeFishBeforeCollapse(a, 1);
                break;
            }
            break;
        case 5:
            f_AnimateFixedSmallFishHops(a);
            break;
        case 6:
            switch (a[6]) {
            case 0:
                if (g_EventWinsWindmill == 0xFF) {
                    a[6] = 1;
                    a[0] = 1;
                    U(a, 0x7E) = U(a, 0x2E);
                }
                break;
            case 1:
                if (f_TestAndQueueActorForRender(a) != 0) {
                    f_AnimateSmallFishSuspendedMotion(a);
                    H_f12c(a, 0x2E) = U(a, 0x7E) + U(a, 0x64);
                }
                break;
            }
            break;
        }
        a[0x29] = 0;
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            f_AddItemWithMessage(0x77, 1);
            f_DespawnGrabbedItem(a);
            f_PlaySoundEffect(0x11, 0, 0);
            a[4] = 3;
            if (a[3] == 0) {
                g_GameState_u8Array_2[0x177] |= 1 << H_f12c(a, 0x60);
            } else if (a[3] == 1 || a[3] == 5) {
                g_GameState_u8Array_2[0x178] |= 1 << H_f12c(a, 0x60);
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800BF9E7;
extern u8 D_800BF9E8;
void f_HandleSmallFishActor();
/* Spawns f_HandleSmallFishActor for the requested variant and slot, suppressing persistent aquatic-plant and
 * town fish that were already collected. */
u8 *f_SpawnSmallFishActor(u8 *a, u8 kind, u8 bit)
{
    u8 *p;

    switch (kind) {
    case 0:
        if ((D_800BF9E7 >> bit) & 1) {
            return NULL;
        }
        break;
    case 1:
    case 5:
        if ((D_800BF9E8 >> bit) & 1) {
            return NULL;
        }
        break;
    }
    p = f_AllocateActor(a, 1, 2, 0xF);
    if (p != NULL) {
        *(void **)(p + 0x1C) = f_HandleSmallFishActor;
        *(s16 *)(p + 0x60) = bit;
        p[3] = kind;
        p[0x5E] = 0;
        if (kind == 0) {
            if (!((D_800BF9CC >> a[3]) & 1)) {
                return p;
            }
            *(s16 *)(p + 0x2E) = *(u16 *)(a + 0x2E);
            *(s16 *)(p + 0x32) = *(u16 *)(a + 0x32);
            *(s16 *)(p + 0x36) = *(u16 *)(a + 0x36);
            p[0x5E] = 1;
        }
    }
    return p;
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } ChickParts;
#define W_5ed0(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define PT_81b1(p, i) (((ChickParts *)(p))->parts[i])
extern s16 g_FreeModelPartCount;
/* Initializes a carried/loose chick actor and its two child model records from the owning controller. */
void f_InitializeCarriedChickActor(u8 *a)
{
    u8 *o;
    u8 *c;
    u8 *q;
    s32 i;

    a[8] = 2;
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = a[8];
    a[0xD] = 4;
    a[0] = 1;
    H_f12c(a, 0x80) = 0x50;
    H_f12c(a, 0x82) = 0xA0;
    H_f12c(a, 0x84) = 0xC8;
    H_f12c(a, 0x86) = 0xDC;
    a[0xB] = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[4]++;
    o = W_5ed0(a, 0x10);
    H_f12c(a, 0x2E) = U(W_5ed0(o, 0xC4), 0x2C);
    H_f12c(a, 0x32) = U(W_5ed0(o, 0xC4), 0x30) - 0x3C;
    H_f12c(a, 0x36) = U(W_5ed0(o, 0xC4), 0x34);
    H_f12c(a, 0x56) = U(W_5ed0(o, 0xC4), 0xA) + 0x400;
    H_f12c(a, 0xB8) = 0x1000;
    H_f12c(a, 0xBA) = 0x1000;
    H_f12c(a, 0xBC) = 0x1000;
    for (i = 0; i < a[8]; i++) {
        c = f_AllocateActorModelPart();
        PT_81b1(a, i) = c;
        H_f12c(c, 6) = -1;
        H_f12c(PT_81b1(a, i), 0) = 0;
        q = PT_81b1(a, i);
        if (i == 0) {
            H_f12c(q, 2) = -0x7A;
        } else {
            H_f12c(q, 2) = 0;
        }
        H_f12c(PT_81b1(a, i), 4) = 0;
        H_f12c(PT_81b1(a, i), 8) = 0;
        H_f12c(PT_81b1(a, i), 0xA) = 0;
        H_f12c(PT_81b1(a, i), 0xC) = 0;
        H_f12c(PT_81b1(a, i), 0x38) = 0x1000;
        H_f12c(PT_81b1(a, i), 0x3A) = 0x1000;
        H_f12c(PT_81b1(a, i), 0x3C) = 0x1000;
        PT_81b1(a, i)[0x3F] = 0;
        f_SetActorPartModel(PT_81b1(a, i), 0xC, i + 0x50);
    }
    a[0x5E] = 0;
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[4];
} ChickParent;
#define PAR(p) (*(ChickParent **)((u8 *)(p) + 0x10))
s32 f_UpdateCarriedChickCollision(u8 *a);
/* Updates a chick's free-flight motion, collision response, facing, and child-model wing movement before
 * delivery. */
void f_UpdateCarriedChickFlight(u8 *a)
{
    s32 r;
    s32 ang;
    u8 *c;
    ChickParent *b;
    s32 i;

    f_UpdateCarriedChickMotion(a);
    r = ((s32 (*)())f_ResolveCarriedChickSurfaceContact)(a);
    a[0x29] = r;
    if (a[0x5E] == 3) {
        H_f12c(P(a, 0xC0), 2) = 0;
        i = a[0x5F] + 2;
        b = PAR(a);
        c = b->parts[i];
        c[0x3E] |= 0x40;
        a[5] = 2;
        goto clear;
    }
    if (a[0x2B] != 0) {
        f_InitializeCarriedChickFlightVelocity(a);
    clear:
        a[6] = 0;
        a[7] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        if (f_UpdateCarriedChickCollision(a) != 0) {
            b = PAR(a);
            H_f12c(a, 0x4A) = rsin(H_f12c(b->parts[1], 8)) >> 4;
            a[6]++;
        }
        break;
    case 1:
        if (r & 0xFF) {
            b = PAR(a);
            ang = H_f12c(b->parts[1], 8);
            H_f12c(a, 0x4A) = rsin(ang) >> 4;
            if (ang < 0x800) {
                H_f12c(a, 0x44) += 0x100;
                if (H_f12c(a, 0x44) > 0x1000) {
                    H_f12c(a, 0x44) = 0x1000;
                }
            } else {
                H_f12c(a, 0x44) -= 0x100;
                if (H_f12c(a, 0x44) < -0x1000) {
                    H_f12c(a, 0x44) = -0x1000;
                }
            }
            if (H_f12c(a, 0x44) > 0) {
                a[0x5F] = 0;
            } else if (H_f12c(a, 0x44) < 0) {
                a[0x5F] = 1;
            }
        }
        break;
    }
    if ((u32)(U(a, 0x54) - 0x400) > 0x800) {
        H_f12c(P(a, 0xC0), 2) = 0;
    } else {
        H_f12c(P(a, 0xC0), 2) = (u32)(rcos(H_f12c(a, 0x54)) * 5) >> 9;
        if (H_f12c(P(a, 0xC0), 2) < 0) {
            H_f12c(P(a, 0xC0), 2) = -H_f12c(P(a, 0xC0), 2);
        }
    }
    if (H_f12c(a, 0x60) != 0) {
        f_SetCameraFocusPosition(a + 0x2C);
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[8];
} ChickNest;
s32 f_UpdateCarriedChickCollision(u8 *a);
/* Moves a captured chick to its nest slot and records color/nest bits in g_ChickProgress. When the chick owns
 * the first-capture sequence, delivery starts event 0x3C (Chick from an Egg): success sets
 * g_ChickFromAnEggEventState to 0xFF, while failure resets it to zero so a later capture can retry.\n\nEvent
 * ownership atlas: starts 0x3C Chick from an Egg. */
void f_DeliverCarriedChickToNest(u8 *a)
{
    ChickNest *b;
    s16 v;
    s16 t;
    u8 st;
    s32 ang;

    st = a[6];
    b = *(ChickNest **)(a + 0x10);
    switch (st) {
    case 0:
        v = H_f12c(b->parts[1], 8);
        if (v >= 0x801) {
            v |= 0xF000;
        }
        v <<= 3;
        if (a[0x5F] != 0) {
            H_f12c(a, 0x44) = -0x1000;
            H_f12c(a, 0x4A) = -0x1A00 - v;
        } else {
            H_f12c(a, 0x44) = 0x1000;
            H_f12c(a, 0x4A) = v - 0x1A00;
        }
        a[0xBF] = 1;
        H_f12c(a, 0x80) = 0x1E;
        H_f12c(a, 0x82) = 0x3C;
        a[6]++;
        break;
    case 1:
        f_UpdateCarriedChickMotion(a);
        a[0x29] = ((s32 (*)())f_ResolveCarriedChickSurfaceContact)(a);
        if (f_UpdateCarriedChickCollision(a) != 0) {
            a[0xBF] = 2;
            a[0x5E] = 0;
            a[0x29] = 0;
            P(a, 0xC0)[0x3F] = 0xF;
            H_f12c((u8 *)b, 0x7A) = (a[0x5F] += 2);
            H_f12c(a, 0x48) = U(b->parts[a[0x5F]], 0x2C) - U(a, 0x2E);
            H_f12c(a, 0x4C) = U(b->parts[a[0x5F]], 0x34) - U(a, 0x36);
            H_f12c(a, 0x48) >>= 3;
            H_f12c(a, 0x4C) >>= 3;
            H_f12c(a, 0x40) = 8;
            if ((((u8 *)b)[0x5E] & 2) && H_f12c((u8 *)b, 0x6C) == H_f12c((u8 *)b, 0x7A)) {
                ang = U((u8 *)b, 0x6E) & 0xFFF;
            } else {
                ang = U(b->parts[a[0x5F]], 0xC);
            }
            if ((s16)ang == 0x800) {
                U((u8 *)b, 0x7A) |= 4;
            }
            a[6]++;
        }
        H_f12c(a, 0x84) = (H_f12c(a, 0x4A) >> 5) + 0x64;
        H_f12c(a, 0x86) = H_f12c(a, 0x84) * 2;
        break;
    case 2:
        if (!(U((u8 *)b, 0x7A) & 2)) {
            u8 *g;

            if (H_f12c(b->parts[a[0x5F]], 0xC) == 0x800) {
                a[0x5F] |= 4;
            }
            if (a[3] == 1) {
                a[0x5F] <<= 4;
            }
            g = g_GameState_u8Array_2;
            g[0x182] |= a[0x5F];
            if (H_f12c(a, 0x60) != 0) {
                if (f_StartEvent(0x3C) >= 0) {
                    g[0x1A2] = 0xFF;
                } else {
                    g[0x1A2] = 0;
                }
                H_f12c(a, 0x40) = 0x2D;
                a[6]++;
            } else {
                a[4] = 3;
            }
        } else {
            if (--H_f12c(a, 0x40) > 0) {
                U(a, 0x2E) += U(a, 0x48);
                U(a, 0x36) += U(a, 0x4C);
            } else {
                ang = U(b->parts[a[0x5F]], 0x2C);
                U(a, 0x2E) = ang;
                U(a, 0x36) = U(b->parts[a[0x5F]], 0x34);
            }
            H_f12c(a, 0x32) += H_f12c(a, 0x4A) >> 8;
            U(a, 0x54) = (U(a, 0x54) + (H_f12c(a, 0x44) >> 4)) & 0xFFF;
            f_UpdateCarriedChickCollision(a);
            U(a, 0xB8) -= 0x40;
            U(a, 0xBA) -= 0x40;
            U(a, 0xBC) -= 0x40;
        }
        break;
    case 3:
        if (--H_f12c(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            H_f12c(a, 0x60) = 0;
            D_800BF841 = 0;
            a[4] = 3;
        }
        break;
    }
    if (H_f12c(a, 0x60) != 0) {
        f_SetCameraFocusPosition(a + 0x2C);
    }
}

#define W_5ed0(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 **D_800E7E74;
/* Converts a loose chick into its captured/carried flight state. When g_ChickFromAnEggEventState is zero,
 * stores 1 << reward_type to identify the triggering chick variant, starts tracked sequence 8, and marks this
 * chick to start event 0x3C (Chick from an Egg) on nest delivery. Later captures skip that one-time
 * presentation. */
void f_CaptureLooseChickActor(u8 *a)
{
    s16 v[8];
    u8 *g;
    s32 k;
    u8 **p;
    u8 *q;

    v[1] = U(W_5ed0(a, 0xC4), 0x2C);
    v[3] = U(W_5ed0(a, 0xC4), 0x30);
    v[5] = U(W_5ed0(a, 0xC4), 0x34);
    f_SpawnEffectTemplateInstances(W_5ed0(W_5ed0(a, 0xC4), 0x40), v, 0x400, 4);
    f_PlaySoundEffect(0xC, 0, 0);
    g_FreeModelPartCount++;
    p = D_800E7E74;
    q = W_5ed0(a, 0xC4);
    D_800E7E74 = p - 1;
    p[-1] = q;
    a[8]--;
    a[9] = a[8];
    H_f12c(a, 0x32) += U(W_5ed0(a, 0xC0), 2);
    H_f12c(W_5ed0(a, 0xC0), 2) = 0;
    H_f12c(a, 0x84) = 0x50;
    H_f12c(a, 0x86) = 0xA0;
    if (f_TestWrappedAngleSide(a[0x46] << 4, H_f12c(a, 0x56), 0) != 0) {
        H_f12c(a, 0x44) = -0x800;
        a[0x5F] = 1;
    } else {
        H_f12c(a, 0x44) = 0x800;
        a[0x5F] = 0;
    }
    H_f12c(a, 0x4A) = -0x1800;
    a[0xBF] = 1;
    a[0x2B] = 0;
    H_f12c(a, 0x48) = rcos(H_f12c(a, 0x56)) >> 4;
    H_f12c(a, 0x4C) = -rsin(H_f12c(a, 0x56)) >> 4;
    a[0] = 9;
    a[0x29] = 0;
    a[0x5E] = 1;
    a[5] = 1;
    a[6] = 0;
    a[7] = 0;
    g = g_GameState_u8Array_2;
    if (g[0x1A2] == 0) {
        k = 1 << a[3];
        D_800BF841 = 1;
        g[0x1A2] = k;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(a + 0x2C);
        H_f12c(a, 0x60) = 1;
    } else {
        H_f12c(a, 0x60) = 0;
    }
}

void f_UpdateLooseChickPickup(u8 *a);
void f_DetachCarriedChickActor(u8 *a);
/* Shared callback for the carried chick actor. Dispatches initialization, flight, capture, nest delivery, and
 * cleanup. */
void f_HandleCarriedChickActor(u8 *a) {
    switch (a[4]) {
    case 0:
        f_InitializeCarriedChickActor(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_UpdateLooseChickPickup(a);
            break;
        case 1:
            f_UpdateCarriedChickFlight(a);
            break;
        case 2:
            f_DeliverCarriedChickToNest(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0 ... 1:
            break;
        case 2 ... 3:
            f_DetachCarriedChickActor(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800BF9F2;
void f_HandleCarriedChickActor();
/* Returns the current nest's g_ChickProgress nibble and spawns a carried chick callback when that nibble is
 * empty. */
s32 f_EnsureCarriedChickActor(u8 *a) {
    s32 n;
    u8 *p;

    if (a[3] == 0) {
        n = D_800BF9F2 & 0xF;
    } else {
        n = D_800BF9F2 >> 4;
    }
    if (n == 0) {
        p = f_AllocateActor(a, 2, 2, 0x13);
        if (p != NULL) {
            M2C_FIELD(p, void **, 0x1C) = f_HandleCarriedChickActor;
            p[3] = a[3];
        }
    }
    return n;
}

/* Updates a loose chick's model pitch from its linked part and calls f_CaptureLooseChickActor when its
 * contact flag becomes nonzero. */
void f_UpdateLooseChickPickup(u8 *a) {
    s16 v = M2C_FIELD(M2C_FIELD(M2C_FIELD(a, u8 **, 0x10), u8 **, 0xC4), s16 *, 0x8);

    if (v > 0x800) {
        v |= 0xF000;
    }
    M2C_FIELD(a, s16 *, 0x54) = v >> 1;
    if (a[0x2B] != 0) {
        f_CaptureLooseChickActor(a);
    }
}

/* Advances the chick's vertical collision phase and returns nonzero when its contact flag is set. */
s32 f_UpdateCarriedChickCollision(u8 *a) {
    switch (a[7]) {
    case 0:
        if (M2C_FIELD(a, s16 *, 0x4A) >= 0) {
            a[0xBF] = 2;
            a[7]++;
        }
    case 1:
        M2C_FIELD(a, s16 *, 0x4A) += 0x200;
        if (M2C_FIELD(a, s16 *, 0x4A) > 0x2000) {
            M2C_FIELD(a, s16 *, 0x4A) = 0x2000;
        }
        if (a[0x29] != 0) {
            a[0xBF] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

/* Initializes a captured chick's horizontal facing, upward velocity, airborne flag, and collision state
 * before free flight. */
void f_InitializeCarriedChickFlightVelocity(void *arg0) {
    if (f_TestWrappedAngleSide(M2C_FIELD(arg0, u8 *, 0x46) * 0x10, M2C_FIELD(arg0, s16 *, 0x56), 0) != 0) {
        M2C_FIELD(arg0, s16 *, 0x44) = -0x800;
        M2C_FIELD(arg0, s8 *, 0x5F) = 1;
    } else {
        M2C_FIELD(arg0, s16 *, 0x44) = 0x800;
        M2C_FIELD(arg0, s8 *, 0x5F) = 0;
    }
    M2C_FIELD(arg0, s16 *, 0x4A) = -0x1800;
    M2C_FIELD(arg0, s8 *, 0xBF) = 1;
    M2C_FIELD(arg0, s8 *, 0x2B) = 0;
}

/* Applies the carried chick's horizontal, vertical, and rotational motion from its velocity fields. */
void f_UpdateCarriedChickMotion(void *arg0) {
    s16 temp_v1;

    temp_v1 = M2C_FIELD(arg0, s16 *, 0x44);
    M2C_FIELD(arg0, s32 *, 0x2C) = (s32) (M2C_FIELD(arg0, s32 *, 0x2C) + (temp_v1 * M2C_FIELD(arg0, s16 *, 0x48)));
    M2C_FIELD(arg0, s32 *, 0x34) = (s32) (M2C_FIELD(arg0, s32 *, 0x34) + (temp_v1 * M2C_FIELD(arg0, s16 *, 0x4C)));
    if (M2C_FIELD(arg0, u8 *, 0xBF) == 0) {
        if (M2C_FIELD(arg0, u8 *, 0x29) != 0) {
            M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x44) * M2C_FIELD(arg0, s16 *, 0x4A)));
        } else {
            M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + 8);
        }
    } else {
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + ((s32) ((u16) M2C_FIELD(arg0, s16 *, 0x4A) << 0x10) >> 0x18));
    }
    M2C_FIELD(arg0, u16 *, 0x54) = (u16) ((M2C_FIELD(arg0, u16 *, 0x54) + ((s32) ((u16) M2C_FIELD(arg0, s16 *, 0x44) << 0x10) >> 0x14)) & 0xFFF);
}

/* Returns a carried chick to active actor state, derives facing from Tomba, and resumes its collision
 * behavior. */
void f_DetachCarriedChickActor(u8 *a) {
    a[4] = 1;
    if (f_TestWrappedAngleSide(g_Tomba_yaw, M2C_FIELD(a, s16 *, 0x56), 0) != 0) {
        a[0x46] = (u32)(M2C_FIELD(a, s16 *, 0x56) + 0x800) >> 4;
    } else {
        a[0x46] = M2C_FIELD(a, u16 *, 0x56) >> 4;
    }
    f_CaptureLooseChickActor(a);
}

extern u8 g_EventWhereIsTheBirdsNest;
void f_BeginNestChickIdle(void *arg0);
/* Shared nest-chick callback. Handles delivered chick items 0x38 and 0x39, feeding, persistent restoration,
 * and world cleanup.\n\nEvent ownership atlas: starts 0x3D Where is the Bird's Nest?; completes 0x3C Chick
 * from an Egg. */
void f_HandleNestChickActor(u8 *a)
{
    s32 r;
    s32 k;

    switch (a[4]) {
    case 0:
        f_InitializeNestChickActor(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_BeginNestChickIdle(a);
            break;
        case 1:
            f_UpdateNestChickLanding(a);
            break;
        case 2:
            f_UpdateNestChickIdle(a);
            break;
        case 3:
            f_UpdateNestChickQuestState(a);
            break;
        }
        f_AdvanceActorTimedFrameSequence(a);
        break;
    case 2:
        k = a[5];
        if (k < 4) if (k >= 2) {
            if (g_EventWhereIsTheBirdsNest == 0) {
                r = f_StartEvent(0x3D);
            } else {
                r = f_UpdateEvent(0x3C);
            }
            if (r >= 0) {
                f_AddItemWithMessage(a[0x5E] == 0 ? 0x39 : 0x38, 1);
                f_DespawnGrabbedItem(a);
                a[0x5E] |= 8;
                if (a[3] == 1) {
                    a[0x5E] <<= 4;
                    g_GameState.pad1[0x181] &= 0xF;
                } else {
                    g_GameState.pad1[0x181] &= 0xF0;
                }
                g_GameState.pad1[0x181] |= a[0x5E];
            }
            a[4] = 3;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[2]; } NestParent;
/* Initializes nest chick variants, positions, animation, collision, and movement fields for loose, delivered,
 * or feeding states. */
void f_InitializeNestChickActor(u8 *a) {
    NestParent *l;
    s32 m = a[3];
    s32 b;

    a[4]++;
    b = g_FileTableEntry10;
    a[0xB] = 0x10;
    a[0xD] = 0;
    H_f12c(a, 0x5A) = 0;
    a[8] = 0;
    *(s32 *)(a + 0x3C) = b;
    switch (m) {
    case 0:
    case 1:
        f_StartActorTimedFrameSequence(a, D_8014C808, 0x16);
        l = *(NestParent **)(a + 0x10);
        a[0x47] = 0;
        H_f12c(a, 0x2E) = H_f12c(l->parts[H_f12c(a, 0x60)], 0x2C);
        H_f12c(a, 0x32) = H_f12c(l->parts[H_f12c(a, 0x60)], 0x30);
        H_f12c(a, 0x36) = H_f12c(l->parts[H_f12c(a, 0x60)], 0x34);
        if (H_f12c(a, 0x60) & 1) {
            a[0x2A] = 0xA;
        } else {
            a[0x2A] = 1;
        }
        break;
    case 2:
    case 4:
    case 5:
        if (a[3] & 1) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 0x1B);
            H_f12c(a, 0x40) = 1;
        } else if (a[3] & 2) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 0x17);
            H_f12c(a, 0x40) = 4;
        } else {
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xD);
            H_f12c(a, 0x40) = 1;
        }
        a[0x47] = 1;
        H_f12c(a, 0x2E) = 0x1040;
        H_f12c(a, 0x32) = -0xA8C;
        H_f12c(a, 0x36) = 0x1A41;
        if (a[3] & 1) {
            H_f12c(a, 0x4A) = -0x1600;
        } else if (H_f12c(a, 0x68) == 0) {
            H_f12c(a, 0x4A) = -0x1A00;
        } else {
            H_f12c(a, 0x4A) = -0x1200;
        }
        H_f12c(a, 0x50) = 0x100;
        H_f12c(a, 0x44) = 0x800;
        H_f12c(a, 0x64) = 1;
        a[0x2A] = 3;
        a[5] = 3;
        break;
    case 3:
        f_StartActorTimedFrameSequence(a, D_8014C808, 0x17);
        H_f12c(a, 0x2E) = 0x1040;
        H_f12c(a, 0x32) = -0xABC;
        if (H_f12c(a, 0x68) & 1) {
            H_f12c(a, 0x36) = 0x1B41;
        } else {
            H_f12c(a, 0x36) = 0x1BD1;
        }
        H_f12c(a, 0x44) = 0;
        H_f12c(a, 0x40) = 1;
        H_f12c(a, 0x64) = 0;
        a[0x2A] = 3;
        a[0x47] = 1;
        a[5] = 3;
        a[6] = 1;
        break;
    }
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
}

/* Updates the chick's falling and landing animation before entering its nest idle state. */
void f_UpdateNestChickLanding(u8 *a)
{
    s32 r;

    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) < 0) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 0x17);
            a[6]++;
        }
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        U(a, 0x32) += U(a, 0x4A);
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x1E);
        if (r != 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x98, 0x12, 0);
            }
            if (r & 1) {
                f_ApplyTerrainProfileOrientationToActor(a);
                H_f12c(a, 0x64) = 0;
            } else {
                f_ApplyAreaPlaneDirectionToActor(a);
                H_f12c(a, 0x64) = 4;
            }
            f_StartActorTimedFrameSequence(a, D_8014C808, 0x17);
            H_f12c(a, 0x44) = 0x800;
            a[0] = 1;
            H_f12c(a, 0x80) = 0x1E;
            H_f12c(a, 0x82) = 0x3C;
            H_f12c(a, 0x84) = 0x3C;
            H_f12c(a, 0x86) = 0x5A;
            a[5] = 2;
            a[6] = 4;
        }
        break;
    }
}

s32 f_UpdateChickGroundMotion(u8 *a);
s32 f_GetChickNestHorizontalDirection(u8 *a);
/* Randomizes a nest chick's idle, hop, turn, and grounded movement while keeping it near its assigned nest
 * slot. */
void f_UpdateNestChickIdle(u8 *a)
{
    s16 dir;
    s32 r;

    f_AdvanceActorTimedFrameSequence(a);
    dir = f_GetChickNestHorizontalDirection(a);
    if (a[1] != 0 && (g_FrameCounter_u16 & 0x1F) == 0 && (rand() & 1)) {
        f_PlaySoundEffect(0x98, 0x12, 0);
    }
    switch (a[6]) {
    case 0:
        if (dir < 0 && (rand() & 1)) {
            a[0x47] = 1 - a[0x47];
        }
        r = rand() & 0xF;
        if (r < 4) {
            a[6]++;
            H_f12c(a, 0x40) = rand() & 0x1F;
        } else if (r < 10) {
            a[6] = 2;
            H_f12c(a, 0x40) = rand() & 0x3F;
        } else {
            a[6] = 3;
            H_f12c(a, 0x64) = 1;
            if (rand() & 1) {
                H_f12c(a, 0x4A) = -0x1000;
                H_f12c(a, 0x50) = 0x200;
            } else {
                H_f12c(a, 0x4A) = -0x1400;
                H_f12c(a, 0x50) = 0x100;
            }
        }
        break;
    case 2:
        if (dir >= 0 && dir != a[0x47]) {
            a[0x47] = 1 - a[0x47];
        }
        f_UpdateChickGroundMotion(a);
    case 1:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) < 0) {
            a[6] = 0;
        }
        break;
    case 3:
        f_ApplyChickVerticalAcceleration(a);
        if ((s16)f_UpdateChickGroundMotion(a) != 0) {
            if (dir >= 0 && dir != a[0x47]) {
                a[0x47] = 1 - a[0x47];
            }
            H_f12c(a, 0x44) = 0x400;
            a[6] = 0;
        }
        break;
    case 4:
        if (dir < 0) {
            H_f12c(a, 0x4A) = -0x1000;
            H_f12c(a, 0x50) = 0x200;
            H_f12c(a, 0x44) = 0;
            H_f12c(a, 0x64) = 1;
            a[6]++;
        } else {
            f_UpdateChickGroundMotion(a);
        }
        break;
    case 5:
        f_ApplyChickVerticalAcceleration(a);
        if ((s16)f_UpdateChickGroundMotion(a) != 0) {
            a[6] = 3;
            H_f12c(a, 0x64) = 1;
            H_f12c(a, 0x4A) = -0x1000;
        }
        break;
    }
}

/* Applies chick ground motion and collision response. Returns the engine collision result. */
s32 f_UpdateChickGroundMotion(u8 *a)
{
    s16 v;

    if (a[0x47] == 0) {
        v = -U(a, 0x44);
    } else {
        v = U(a, 0x44);
    }
    W_d1fb(a, 0x2C) += v * H_f12c(a, 0x48);
    W_d1fb(a, 0x34) += v * H_f12c(a, 0x4C);
    if (H_f12c(a, 0x64) == 0) {
        U(a, 0x32) += 0xA;
        W_d1fb(a, 0x30) += v * H_f12c(a, 0x4A);
    } else if (U(a, 0x64) & 3) {
        U(a, 0x32) += H_f12c(a, 0x4A) >> 8;
    }
    f_ResolveActorAreaPlanePosition(a);
    if (H_f12c(a, 0x64) != 1) {
        v = f_ProbeActorTerrainAlongFacing(a, 0, 0x1E);
        if (v & 1) {
            f_ApplyTerrainProfileOrientationToActor(a);
            H_f12c(a, 0x64) = 0;
        } else if (v & 2) {
            f_ApplyAreaPlaneDirectionToActor(a);
            H_f12c(a, 0x64) = 4;
        }
        return v;
    }
    return 0;
}

s32 f_RestoreFedChicksFromProgress(u8 *a);
s32 f_UseNishikiWingsAtNest(u8 *a);
/* Routes Red Chick 0x38, Blue Chick 0x39, Chick Food 0x4D, and Nishiki Wings 0x54 from inventory into the
 * appropriate nest action. */
s32 f_HandleFeedChicksInventoryUse(s32 *a)
{
    u8 *g;
    u8 *gs;
    s32 r;
    s32 b;
    u8 x;
    u8 y;
    u8 z;

    if (g_Tomba_zone != 3) {
        if (g_Tomba_zone != 0xA || g_TombaX >= 0x170D) {
            a[5] = 0;
            return 0;
        }
    }
    if (a[5] == 0) {
        a[8] = (s16)f_RestoreFedChicksFromProgress(a);
        a[5] = 1;
    }
    g = g_Tomba;
    if (g[0x2A] != 3) {
        return 0;
    }
    if (g_TombaY >= -0x9C3) {
        return 0;
    }
    if (a[7] == 0) {
        if (U(g, 4) != 0x1401) {
            return 0;
        }
    }
    gs = g_GameState_u8Array_2;
    r = gs[0x27C];
    b = gs[0x27D];
    x = r;
    y = b;
    switch (x + y) {
    case 0:
        r = gs[0x291];
        z = r;
        switch (z) {
        case 0:
            if (gs[0x82] != 0xFF) {
                return 0;
            }
            if (!(g_Tomba_appearanceFlags & 0x8000)) {
                return 0;
            }
            if (gs[0x298] == 0) {
                return 0;
            }
            return (s16)f_UseNishikiWingsAtNest(a);
        case 1:
            if ((gs[0x183] >> 4) == 0) {
                return 0;
            }
            break;
        case 2:
            if ((gs[0x183] & 0xF) == 0) {
                return 0;
            }
            break;
        }
        f_FeedChicksAtNest(a);
        return r;
    case 1:
        if (y != 0) {
            f_DeliverChickItemToNest(a, 0x39);
        } else {
            f_DeliverChickItemToNest(a, 0x38);
        }
        break;
    case 2:
        if (y != 0) {
            if (x != 0) {
                if (gs[0x182] & 4) {
                    f_DeliverChickItemToNest(a, 0x38);
                } else {
                    f_DeliverChickItemToNest(a, 0x39);
                }
            } else {
                f_DeliverChickItemToNest(a, 0x39);
            }
        } else {
            f_DeliverChickItemToNest(a, 0x38);
        }
        break;
    }
    return r + b;
}

void f_HandleNestChickActor();
/* Restores delivered or fed chick actors for both nests from the low and high nibbles of
 * g_ChicksBroughtToNestAndFedProgress. */
s32 f_RestoreFedChicksFromProgress(u8 *a)
{
    u8 *g = (u8 *)&g_GameState;
    s16 i;
    s16 n;
    s32 v;
    u8 *c;

    if (g[0x84] == 0xFF) {
        return 0;
    }
    for (i = 0, n = 2; i < 2; i++) {
        u8 *q = (u8 *)&g_GameState;

        if (i == 0) {
            v = q[0x183] & 0xF;
        } else {
            v = q[0x183] >> 4;
        }
        if (v & 2) {
            n--;
            if (v & 8) {
                f_SpawnFedChickNestActor(a, i, v & 4);
            } else {
                c = f_AllocateActor(a, 0, 2, 0x14);
                if (c != 0) {
                    c[3] = 3;
                    H_f12c(c, 0x68) = i | 2;
                    *(void **)(c + 0x1C) = f_HandleNestChickActor;
                    if (v & 4) {
                        H_f12c(c, 0x5C) = 0x343F;
                        c[0x5E] = 4;
                    } else {
                        H_f12c(c, 0x5C) = 0x347F;
                        c[0x5E] = 0;
                    }
                }
            }
        }
    }
    return n;
}

/* Commits chick delivery and feeding bits, starts related events, and retires a nest chick after its quest
 * animation. */
void f_UpdateNestChickQuestState(u8 *a)
{
    s32 m;
    s16 k;
    u8 *g1;
    u8 *g3;
    u8 *b;

    switch (a[6]) {
    case 0:
        f_AdvanceActorTimedFrameSequence(a);
        k = H_f12c(a, 0x64);
        switch (k) {
        case 1:
            if (H_f12c(a, 0x4A) >= 0) {
                H_f12c(a, 0x64)++;
            }
        case 2:
            H_f12c(a, 0x4A) += U(a, 0x50);
            if (H_f12c(a, 0x4A) > 0x2000) {
                H_f12c(a, 0x4A) = 0x2000;
            }
            break;
        }
        if ((s16)f_UpdateChickGroundMotion(a) != 0) {
            H_f12c(a, 0x4A) = -0x1000;
            H_f12c(a, 0x50) = 0x200;
            H_f12c(a, 0x48) = 0;
            H_f12c(a, 0x4C) = 0;
            H_f12c(a, 0x64) = 1;
            if (--H_f12c(a, 0x40) == 0) {
                if (a[3] == 2) {
                    b = P(a, 0x10);
                    W_d1fb(b, 0x18)--;
                    a[3]++;
                    if (H_f12c(a, 0x68) == 0) {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x183] |= 2;
                    } else {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x183] |= 0x20;
                    }
                    U(a, 0x68) |= 2;
                } else if (a[3] == 4) {
                    if (H_f12c(a, 0x68) == 0) {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x82] |= 2;
                    } else {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x82] |= 0x20;
                    }
                    a[6] = 3;
                    return;
                } else if (a[3] == 5) {
                    g_NishikiWingCutscene = 1;
                    a[4] = 3;
                    return;
                }
                H_f12c(a, 0x40) = (rand() & 0x3F) + 1;
                a[6]++;
            }
        }
        break;
    case 1:
        m = 0x20;
        if (!(U(a, 0x68) & 1)) {
            m = 2;
        }
        g1 = g_GameState_u8Array_2;
        if (g1[0x82] & m) {
            g1[0x82] |= m << 1;
            g1[0x183] |= m << 2;
            f_SpawnTransientEffectAtFixedPosition(0x10F, a + 0x2C, -0xA);
            H_f12c(a, 0x40) = 2;
            a[6]++;
        } else if (g_Tomba_zone != 3) {
            if (g_Tomba_zone != 0xA || g_TombaX >= 0x170D) {
                a[4] = 3;
            }
        } else if (--H_f12c(a, 0x40) == 0) {
            if (a[1] != 0) {
                if (rand() & 1) {
                    f_PlaySoundEffect(0x98, 0x12, 0);
                }
            }
            H_f12c(a, 0x40) = 1;
            a[6] = 0;
        }
        break;
    case 2:
        if (--H_f12c(a, 0x40) == 0) {
            f_SpawnFedChickNestActor(P(a, 0x10), U(a, 0x68) & 1, a[0x5E]);
            a[4] = 3;
        }
        break;
    case 3:
        m = 0x40;
        if (H_f12c(a, 0x68) == 0) {
            m = 4;
        }
        g3 = g_GameState_u8Array_2;
        if (g3[0x82] & m) {
            if (H_f12c(a, 0x68) != 0) {
                f_UpdateEvent(0x3E);
                if ((g_Tomba_appearanceFlags & 0x8000) && g3[0x298] != 0) {
                    W_d1fb(P(a, 0x10), 0x24) = 0x78;
                }
            }
            W_d1fb(P(a, 0x10), 0x18)--;
            a[4] = 3;
        }
        break;
    }
}

void f_HandleNestChickActor();
/* Spawns a nest chick using the parent's variant, color, and nest slot fields. Returns nonzero on success. */
s32 f_SpawnNestChickFromParent(u8 *a) {
    u8 *p = f_AllocateActor(a, 0, 2, 0x14);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleNestChickActor;
        p[3] = a[3];
        if (M2C_FIELD(a, u16 *, 0x7A) & 0x40) {
            M2C_FIELD(p, s16 *, 0x5C) = 0x343F;
            p[0x5E] = 4;
        } else {
            M2C_FIELD(p, s16 *, 0x5C) = 0x347F;
            p[0x5E] = 0;
        }
        M2C_FIELD(p, s16 *, 0x60) = (M2C_FIELD(a, u16 *, 0x7A) >> 4) & 3;
        return 1;
    }
    return 0;
}

/* Starts a nest chick's idle state after its owning controller signals that initial movement is complete. */
void f_BeginNestChickIdle(void *arg0) {
    if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x10), u8 *, 0x5E) == 0) {
        M2C_FIELD(arg0, s16 *, 0x40) = 0x14;
        M2C_FIELD(arg0, s16 *, 0x4A) = 0x14;
        M2C_FIELD(arg0, s8 *, 5) = 1;
    }
}

/* Applies the two-phase vertical acceleration used by chick hops and caps the downward velocity. */
void f_ApplyChickVerticalAcceleration(u8 *a) {
    switch (M2C_FIELD(a, s16 *, 0x64)) {
    case 1:
        if (M2C_FIELD(a, s16 *, 0x4A) >= 0) {
            M2C_FIELD(a, s16 *, 0x64)++;
        }
    case 2:
        M2C_FIELD(a, s16 *, 0x4A) += M2C_FIELD(a, s16 *, 0x50);
        if (M2C_FIELD(a, s16 *, 0x4A) > 0x2000) {
            M2C_FIELD(a, s16 *, 0x4A) = 0x2000;
        }
        break;
    }
}

extern u8 *D_1F800218;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;
/* Compares a chick with its assigned nest slot and returns left, center, or right as -1, 0, or 1. */
s32 f_GetChickNestHorizontalDirection(u8 *a) {
    s16 d;

    d = M2C_FIELD(M2C_FIELD(a, AreaPartsOwner **, 0x10)->parts[M2C_FIELD(a, s16 *, 0x60)], s16 *, 0x2C) - M2C_FIELD(a, s16 *, 0x2E);
    if (d >= 0x259) {
        return 1;
    }
    if (d >= 0xFB) {
        return -1;
    }
    return 0;
}

/* Consumes Red Chick 0x38 or Blue Chick 0x39, spawns its nest actor, queues the item message, and records
 * delivery progress. */
s32 f_DeliverChickItemToNest(u8 *a, s32 item)
{
    u8 m = 1;
    s32 t;
    u8 *p = f_AllocateActor(a, 0, 2, 0x14);

    if (p == NULL) {
        goto fail;
    }
    f_RemoveItemWithoutMessage(item, 1);
    f_QueueItemMessage(item, 5);
    *(void **)(p + 0x1C) = f_HandleNestChickActor;
    p[3] = 2;
    if (item == 0x39) {
        u8 *g = (u8 *)&g_GameState;

        *(s16 *)(p + 0x5C) = 0x347F;
        p[0x5E] = 0;
        g[0x1D8]++;
    } else {
        *(s16 *)(p + 0x5C) = 0x343F;
        p[0x5E] = 4;
    }
    m |= p[0x5E];
    if (D_800BF9F3 == 0) {
        t = 0x1E;
        *(s16 *)(p + 0x68) = 0;
    } else {
        f_UpdateEvent(0x3D);
        m <<= 4;
        *(s16 *)(p + 0x68) = 1;
        t = 0x78;
    }
    do {
        *(s32 *)(a + 0x24) = t;
    } while (0);
    {
        u8 *g2 = (u8 *)&g_GameState;

        g2[0x183] |= m;
    }
    return 1;
fail:
    return 0;
}

/* Consumes Chick Food 0x4D, selects the active nest, starts its feeding actor, and queues the corresponding
 * custom message. */
s32 f_FeedChicksAtNest(u8 *a) {
    u8 *e;
    u8 *g;

    e = f_AllocateActor(a, 0, 2, 0x14);
    if (e != NULL) {
        f_RemoveItemWithoutMessage(0x4D, 1);
        M2C_FIELD(e, void **, 0x1C) = f_HandleNestChickActor;
        e[3] = 4;
        g = (u8 *)&g_GameState;
        M2C_FIELD(e, s16 *, 0x5C) = 0;
        if (g[0x82] == 1) {
            M2C_FIELD(e, s16 *, 0x68) = 0;
            g[0x82] |= 0x10;
            e[0x5E] = g[0x183] & 4;
        } else {
            M2C_FIELD(e, s16 *, 0x68) = 1;
            e[0x5E] = (g[0x183] >> 4) & 4;
        }
        f_QueueResourceMessage(e[0x5E] ? 0x4D : 0x4E, 0x41);
        M2C_FIELD(a, s32 *, 0x24) = 0x1E;
        return 1;
    }
    return 0;
}

void f_HandleNestChickActor();
/* Consumes Nishiki Wings 0x54 and spawns the nest actor variant that starts the Nishiki Wing cutscene.
 * Returns nonzero on success. */
s32 f_UseNishikiWingsAtNest(u8 *a) {
    u8 *p = f_AllocateActor(a, 0, 2, 0x14);

    if (p != NULL) {
        f_RemoveItemWithMessage(0x54, 1);
        M2C_FIELD(p, void **, 0x1C) = f_HandleNestChickActor;
        p[3] = 5;
        M2C_FIELD(p, s16 *, 0x5C) = 0;
        M2C_FIELD(a, s32 *, 0x24) = 0x1E;
        return 1;
    }
    return 0;
}

typedef struct {
    s16 x, y, z;
} SVec3Q;
#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define C0 (*(u8 **)(a + 0xC0))
extern s16 D_800E8078;
extern SVec3Q g_ScratchVectorA_SVec3Q;
/* Stuck Fishhook line/cutscene actor. It loads the line model, commits progress stage 3, equips the scripted
 * line action, moves Tomba to the fixed endpoint, then commits progress stage 4.\n\nEvent ownership atlas:
 * starts 0x42 The Stuck Fishhook Line. */
void f_HandleStuckFishhookLineActor(u8 *a) {
    u8 *t;
    u8 *e;
    s16 dx, dz;
    s32 dy;
    s32 x, y, z;
    s32 ang;
    s16 n;
    s32 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x52) != 0) {
            return;
        }
        H_f12c(a, 0x2E) = 0x4F00;
        H_f12c(a, 0x32) = -0x12A2;
        H_f12c(a, 0x36) = 0x2A6C;
        a[0] = 1;
        a[0x29] = 0;
        H_f12c(a, 0x58) = -0xE3;
        a[4]++;
        H_f12c(C0, 0x38) = 0x1000;
        H_f12c(C0, 0x3A) = 0x1000;
        H_f12c(C0, 0x3C) = 0x1000;
        H_f12c(a, 0xB8) = 0x1400;
        H_f12c(a, 0xBA) = 0x1400;
        H_f12c(a, 0xBC) = 0x1400;
        H_f12c(a, 0x80) = 0x30;
        H_f12c(a, 0x82) = 0x60;
        H_f12c(a, 0x84) = 0x40;
        H_f12c(a, 0x86) = 0x40;
        a[0x2A] = 0x1D;
        f_PlaceActorOnTerrainSurface(a, 0, 0, 0);
        break;
    case 1:
        if ((u8)(g_TombaZone - 0x1D) < 3 || D_800BF9B5 == 1) {
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorScaledModelTransforms(a);
            }
        }
        break;
    case 2:
        t = g_Tomba;
        switch (a[5]) {
        case 1:
            if (t[0x147] != 0) {
                H_f12c(a, 0x58) = H_f12c(a, 0x62);
            } else {
                H_f12c(a, 0x58) = (0x1000 - H_f12c(a, 0x62)) & 0xFFF;
            }
            break;
        case 2:
            a[0] = 1;
            a[4] = 1;
            a[5] = 0;
            H_f12c(a, 0x58) = 0xE3;
            break;
        case 3:
            switch (a[6]) {
            case 0:
                D_800BF9B5 = 3;
                f_BeginScriptedInteractionAudio(1, 1);
                f_StartEvent(0x42);
                a[6]++;
                break;
            case 1:
                if (t[0x29] != 0) {
                    H_f12c(a, 0x40) = 6;
                    a[6]++;
                }
                break;
            case 2:
                if (--H_f12c(a, 0x40) == 0) {
                    t[4] = 4;
                    t[5] = 0x21;
                    t[6] = 0;
                    t[0x29] = 0;
                    t[0x147] = 1;
                    f_ResetTombaControlState(t);
                    f_SetTombaAnimationIfChanged(t, 0x71, 8);
                    a[6]++;
                    dz = 0x204C - H_f12c(t, 0x36);
                    dx = 0x49B3 - H_f12c(t, 0x2E);
                    dy = -0x56C - *(u16 *)(t + 0x32);
                    ang = ratan2(-dz, dx);
                    n = 0x40;
                    H_f12c(t, 0x56) = (ang + 0x800) & 0xFFF;
                    H_f12c(a, 0x40) = 0x40;
                    x = (dx << 8) / n;
                    y = ((s16)dy << 8) / n;
                    z = (dz << 8) / n;
                    H_f12c(a, 0x4A) = -0x3000;
                    H_f12c(a, 0x4E) = x;
                    H_f12c(a, 0x50) = y;
                    H_f12c(a, 0x52) = z;
                    e = g_CameraState_u8Array;
                    H_f12c(e, 0x6E) = -0x100;
                    e[0x64] = 1;
                    H_f12c(e, 0x70) = 0;
                    H_f12c(e, 0x6C) = -0x578;
                    f_PlaySoundEffect(0x25, 0, 0);
                }
                break;
            case 3:
                if (H_f12c(a, 0x40) != 0) {
                    H_f12c(a, 0x40)--;
                    W_d1fb(t, 0x2C) += H_f12c(a, 0x4E) << 8;
                    W_d1fb(t, 0x30) += H_f12c(a, 0x50) << 8;
                    W_d1fb(t, 0x34) += H_f12c(a, 0x52) << 8;
                    t[0x29] = 0;
                } else {
                    a[6]++;
                    D_800E8078 = 0x800;
                }
                if ((H_f12c(a, 0x4A) += 0x180) > 0x3000) {
                    H_f12c(a, 0x4A) = 0x3000;
                }
                W_d1fb(t, 0x30) += H_f12c(a, 0x4A) << 8;
                break;
            case 4:
                D_800BF9B5 = 4;
                H_f12c(t, 0x2E) = 0x49B3;
                H_f12c(t, 0x32) = -0x56C;
                H_f12c(t, 0x36) = 0x204C;
                t[0x29] = 1;
                t[0x2A] = 0x22;
                g_TombaZone = 0x22;
                a[4]++;
                break;
            }
            g_ScratchVectorA_SVec3Q.x = 0;
            k = W_d1fb(t, 0xDC);
            g_ScratchVectorA_SVec3Q.y = 0;
            g_ScratchVectorA_SVec3Q.z = 0;
            f_PositionActorFromModelParts(a, 0, k, k, &g_ScratchVectorA_SVec3Q);
            f_SetCameraFocusPosition(t + 0x2C);
            break;
        }
        f_UpdateActorScaledModelTransforms(a);
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_PigBallMinifiedPig;
/* Pig Ball world-pickup callback. It initializes and animates the temporary ball actor; collection clears the
 * minified-pig guard, sets Ball to the Pigs bit 0x02, grants item 0x40, and despawns the grabbed object. */
void f_HandlePigBallPickupActor(u8 *a)
{
    s32 r;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        W_d1fb(a, 0x3C) = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        H_f12c(a, 0x5A) = 0;
        a[8] = 0;
        H_f12c(a, 0x5C) = 0;
        a[0x5E] = 0;
        a[3] = 1;
        f_StartActorTimedFrameSequence(a, D_8014C808, 0x18);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        H_f12c(a, 0x80) = 0x1E;
        H_f12c(a, 0x82) = 0x3C;
        H_f12c(a, 0x84) = 0x3C;
        H_f12c(a, 0x86) = 0x5A;
        H_f12c(a, 0x50) = 0x100;
        a[0] = 1;
        H_f12c(a, 0x4A) = 0;
        a[5] = 2;
        a[6] = 1;
        H_f12c(a, 0x60) = 0;
        H_f12c(a, 0x64) = 0;
        H_f12c(a, 0x66) = 0;
        a[0x29] = 0;
        break;
    case 1:
        if (H_f12c(a, 0x66) != 0) {
            f_AdvanceActorTimedFrameSequence(a);
            if (H_f12c(a, 0xE) == 7) {
                U(a, 0x64) ^= 1;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        switch (a[5]) {
        case 0:
            if (--H_f12c(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 1:
            if (H_f12c(a, 0x64) != 0) {
                a[5] = 2;
                H_f12c(a, 0x4A) = -0x1400;
                a[6] = 0;
                H_f12c(a, 0x50) = 0x100;
                H_f12c(a, 0x66) = U(a, 0xE) - 1;
            }
            break;
        case 2:
            H_f12c(a, 0x32) += H_f12c(a, 0x4A) >> 8;
            H_f12c(a, 0x4A) += U(a, 0x50);
            if (H_f12c(a, 0x66) != 0) {
                H_f12c(a, 0x66)--;
            }
            switch (a[6]) {
            case 0:
                if (H_f12c(a, 0x4A) >= 0) {
                    a[6] = 1;
                }
                break;
            case 1:
                if (a[0x29] != 0) {
                    r = 1;
                } else {
                    r = f_ProbeActorTerrainAlongFacing(a, 0, 0x1E);
                }
                if (r == 1) {
                    a[5] = 0;
                    H_f12c(a, 0x40) = (rand() & 0x3F) + 0x1E;
                    H_f12c(a, 0x66) = r;
                } else if (H_f12c(a, 0x32) > 0) {
                    g_PigBallMinifiedPig = 0;
                    a[4] = 3;
                }
                if (H_f12c(a, 0x4A) > 0x2000) {
                    H_f12c(a, 0x4A) = 0x2000;
                }
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        switch (H_f12c(a, 0x60)) {
        case 0:
            if (a[1] == 0) {
                H_f12c(a, 0x60)++;
                H_f12c(a, 0x62) = 0x5A;
            }
            break;
        case 1:
            if (a[1] != 0) {
                H_f12c(a, 0x60) = 0;
            } else if (--H_f12c(a, 0x62) < 0) {
                g_PigBallMinifiedPig = 0;
                a[4] = 3;
            }
            break;
        }
        a[0x29] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            g = g_GameState_u8Array_2;
            g[0x164] = 0;
            g[0xC6] |= 2;
            f_AddItemWithMessage(0x40, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
            break;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_HandlePigBallPickupActor();
/* Spawns the temporary Pig Ball pickup at the source actor when Ball to the Pigs bit 0x02 is clear and no Pig
 * Ball actor is already active. Returns nonzero after a successful spawn. */
s32 f_SpawnPigBallPickup(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 *e;

    if (g[0xC6] & 2) {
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
    M2C_FIELD(e, void **, 0x1C) = f_HandlePigBallPickupActor;
    M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(e, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(e, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    e[0x2A] = a[0x2A];
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, e + 0x2C, -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

#define SL(i) (*(u8 **)(a + 0xC0 + (i) * 4))
void f_ResolveSuspendedPickupChainEndpoint(u8 *a);
/* Updates the Rare Fish or Blue Bucket suspension chain: resolves the endpoint, damps the chain angle,
 * updates the anchor, and positions each allocated chain segment. */
s32 f_UpdateSuspendedPickupChainGeometry(u8 *a)
{
    u8 *p;
    s32 k;
    s32 i;

    f_ResolveSuspendedPickupChainEndpoint(a);
    p = a + 0x60;
    H_f12c(p, 0x14) += U(p, 0x1A);
    if (H_f12c(p, 0x12) > H_f12c(p, 0x1C)) {
        H_f12c(p, 0x14) -= (H_f12c(p, 0x12) - H_f12c(p, 0x1C)) * 6;
    }
    if (H_f12c(p, 0x14) < 0) {
        if ((s16)(H_f12c(p, 0x14) += 0x64) > 0) {
            H_f12c(p, 0x14) = 0;
        }
    } else {
        if ((s16)(H_f12c(p, 0x14) -= 0x64) < 0) {
            H_f12c(p, 0x14) = 0;
        }
    }
    if (H_f12c(p, 0x14) < -0x3C00) {
        H_f12c(p, 0x14) = -0x3C00;
    } else if (H_f12c(p, 0x14) > 0x3C00) {
        H_f12c(p, 0x14) = 0x3C00;
    }
    H_f12c(p, 0x12) += H_f12c(p, 0x14) >> 8;
    U(p, 0) = U(p, 6);
    U(p, 2) = U(p, 8) + U(p, 0x1C);
    k = ((H_f12c(p, 0x12) * 5) >> 4) + 0x19;
    for (i = 0; i < a[8]; i++) {
        H_f12c(SL(i), 0xC) = ((k * (i + 2)) >> 4) - (k >> 5);
    }
}

extern u16 D_801498C4[];
void f_DrawSuspendedPickupChainSegment(u8 *a);
/* Allocates the controller's child records and spawns either the Rare Fish or Blue Bucket pickup according to
 * controller variant. */
void f_InitializeRareFishOrBucketController(u8 *a)
{
    s32 i;
    u8 *c;
    u8 *p;

    a[8] = 0xD;
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = a[8];
    for (i = 0; i < a[8]; i++) {
        c = f_AllocateActorModelPart();
        *(u8 **)(a + i * 4 + 0xC0) = c;
        H_f12c(c, 6) = i - 1;
        H_f12c(c, 0) = 0;
        H_f12c(c, 2) = D_801498C4[i];
        H_f12c(c, 4) = 0;
        H_f12c(c, 8) = 0;
        H_f12c(c, 0xA) = 0;
        H_f12c(c, 0xC) = 0;
        f_SetActorPartModel(c, 0xC, i + 0x18);
    }
    a[0xB] = 0x20;
    a[0xD] = 0;
    W_d1fb(a, 0x18) = (s32)f_DrawSuspendedPickupChainSegment;
    a[8]--;
    for (i = 0xF; i >= 0; i--) {
        ((s16 *)(a + 0x60))[i] = 0;
    }
    p = a + 0x60;
    switch (a[3]) {
    case 0:
        H_f12c(a, 0x56) = 0xD28;
        *(u8 **)(a + 0x10) = f_SpawnRareFishPickup(a);
        H_f12c(p, 0x18) = 0;
        H_f12c(p, 0x12) = 0x1A4;
        H_f12c(p, 0x14) = 0;
        H_f12c(p, 0x1A) = 0x280;
        H_f12c(p, 0x1C) = 0x1A4;
        H_f12c(p, 0x1E) = 0;
        break;
    case 1:
        H_f12c(a, 0x56) = 0x6A4;
        *(u8 **)(a + 0x10) = f_SpawnBlueBucketPickup(a);
        H_f12c(p, 0x18) = 0;
        H_f12c(p, 0x12) = 0x190;
        H_f12c(p, 0x14) = 0;
        H_f12c(p, 0x1A) = 0x280;
        H_f12c(p, 0x1C) = 0x190;
        H_f12c(p, 0x1E) = 0;
        break;
    }
    if (W_d1fb(a, 0x10) == 0) {
        a[0xB] = 0;
        H_f12c(p, 0x1A) = 0x200;
    }
    a[4]++;
}

/* Detects when the suspended pickup has reached or left its chain endpoint, extends the visible chain by one
 * segment, and records the linked pickup position as the controller's terminal anchor. */
void f_ResolveSuspendedPickupChainEndpoint(u8 *a)
{
    s16 *q = (s16 *)(a + 0x60);
    u8 *o = P(a, 0x10);
    u8 *p = P(a, 0xF0);
    u8 *r = P(a, 0xC0);

    s16 dx = (W_d1fb(p, 0x2C) - W_d1fb(r, 0x2C)) >> 1;
    s16 dy = (W_d1fb(p, 0x30) - W_d1fb(r, 0x30)) >> 1;
    s16 dz = (W_d1fb(p, 0x34) - W_d1fb(r, 0x34)) >> 1;

    if (f_TestAndQueueActorForRenderWithXYZOffset(a, dx, dy, dz) == 0) {
        if (o == NULL) {
            return;
        }
        if (o[1] == 0) {
            return;
        }
    }
    a[1] = 1;
    a[8]++;
    f_UpdateActorUnscaledModelTransforms(a);
    if (o != NULL) {
        H_f12c(o, 0x36) = U(P(a, 0xF0), 0x34);
        H_f12c(a, 0x4E) = U(a, 0x60);
        H_f12c(a, 0x50) = q[1];
        H_f12c(a, 0x52) = U(o, 0x36);
        P(a, 0x14) = a + 0x66;
        q[3] = U(P(a, 0xF0), 0x2C);
        q[4] = U(P(a, 0xF0), 0x30);
        q[5] = U(P(a, 0xF0), 0x34);
    }
    a[8]--;
}

/* Integrates and clamps the Blue Bucket suspension angle and angular velocity, then derives the chain anchor
 * position with sine and cosine. */
s32 f_UpdateBlueBucketPendulumMotion(u8 *a)
{
    u8 *p = a + 0x60;
    s16 c;

    if (abs(H_f12c(p, 0xC)) >= 0x3D) {
        if (H_f12c(p, 0xE) > 0) {
            H_f12c(p, 0xE) -= 0x80;
        } else {
            H_f12c(p, 0xE) += 0x80;
        }
    }
    if (H_f12c(p, 0xC) > 0) {
        if (H_f12c(p, 0xC) >= 0x10F) {
            H_f12c(p, 0xE) -= 0x400;
        } else {
            H_f12c(p, 0xE) -= 0x200;
        }
    } else if (H_f12c(p, 0xC) < -0x10E) {
        H_f12c(p, 0xE) += 0x400;
    } else {
        H_f12c(p, 0xE) += 0x200;
    }
    if (H_f12c(p, 0xE) > 0x3200) {
        H_f12c(p, 0xE) = 0x3200;
    } else if (H_f12c(p, 0xE) < -0x3200) {
        H_f12c(p, 0xE) = -0x3200;
    }
    c = H_f12c(p, 0xC) += H_f12c(p, 0xE) >> 8;
    if (c != 0) {
        if (c >= 0x12C) {
            H_f12c(p, 0xC) = 0x12C;
        } else if (c < -0x12B) {
            H_f12c(p, 0xC) = -0x12C;
        }
    }
    H_f12c(p, 0) = U(p, 6) + ((rsin(H_f12c(p, 0xC)) * H_f12c(p, 0x1C)) >> 12);
    H_f12c(p, 2) = U(p, 8) + ((rcos(H_f12c(p, 0xC)) * H_f12c(p, 0x1C)) >> 12);
}

extern s8 g_TombaZone_s8Array[];
/* f_UpdateBlueBucketSuspension, inlined */
static inline s32 inl_8012894C(s32 arg0) {
    s32 var_v0;
    u8 temp_v1;
    void *temp_v0;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = M2C_FIELD(arg0, void **, 0x10);
        if ((temp_v0 == NULL) || (M2C_FIELD(temp_v0, u8 *, 0x5E) == 2)) {
            M2C_FIELD(arg0, s8 *, 0xB) = 0;
            M2C_FIELD(arg0, void **, 0x10) = NULL;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        var_v0 = (u8) *((u8 *)g_TombaZone_s8Array) < 6U;
        if (var_v0 != 0) {
            f_UpdateSuspendedPickupChainGeometry(arg0);
            return f_UpdateBlueBucketPendulumMotion(arg0);
        }
        return var_v0;
    case 1:
        var_v0 = f_UpdateSuspendedPickupChainGeometry(arg0);
        return var_v0;
    default:
        return 1;
    }
}
/* Lifecycle callback for the shared Rare Fish and Blue Bucket suspension controller. Variant 0 updates the
 * static chain; variant 1 adds pendulum motion while the pickup remains linked. */
void f_HandleRareFishOrBucketSuspension(u8 *a) {
    u8 *p;

    switch (a[4]) {
    case 0:
        f_InitializeRareFishOrBucketController(a);
        break;
    case 1:
        switch (a[3]) {
        case 0:
            switch (a[5]) {
            case 0:
                p = M2C_FIELD(a, u8 **, 0x10);
                if (p == NULL || p[0x5E] == 2) {
                    a[0xB] = 0;
                    M2C_FIELD(a, u8 **, 0x10) = NULL;
                    a[5]++;
                }
            case 1:
                f_UpdateSuspendedPickupChainGeometry(a);
                break;
            }
            break;
        case 1:
            inl_8012894C((s32)a);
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

/* Updates the static Rare Fish suspension state, detaching the linked pickup after its pickup behavior
 * reaches state 2 and continuing to update the chain geometry. */
s32 f_UpdateRareFishSuspension(s32 arg0) {
    u8 temp_v1;
    void *temp_v0;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = M2C_FIELD(arg0, void **, 0x10);
        if ((temp_v0 == NULL) || (M2C_FIELD(temp_v0, u8 *, 0x5E) == 2)) {
            M2C_FIELD(arg0, s8 *, 0xB) = 0;
            M2C_FIELD(arg0, void **, 0x10) = NULL;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        /* fallthrough */
    case 1:
        return f_UpdateSuspendedPickupChainGeometry(arg0);
    default:
        return 1;
    }
}

/* Updates the Blue Bucket suspension state. Before detachment it runs both chain geometry and pendulum motion
 * in supported areas; after detachment it keeps only the chain geometry active. */
s32 f_UpdateBlueBucketSuspension(s32 arg0) {
    s32 var_v0;
    u8 temp_v1;
    void *temp_v0;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = M2C_FIELD(arg0, void **, 0x10);
        if ((temp_v0 == NULL) || (M2C_FIELD(temp_v0, u8 *, 0x5E) == 2)) {
            M2C_FIELD(arg0, s8 *, 0xB) = 0;
            M2C_FIELD(arg0, void **, 0x10) = NULL;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        var_v0 = (u8) *((u8 *)g_TombaZone_s8Array) < 6U;
        if (var_v0 != 0) {
            f_UpdateSuspendedPickupChainGeometry(arg0);
            return f_UpdateBlueBucketPendulumMotion(arg0);
        }
        return var_v0;
    case 1:
        var_v0 = f_UpdateSuspendedPickupChainGeometry(arg0);
        /* Duplicate return node #9. Try simplifying control flow for better match */
        return var_v0;
    default:
        return 1;
    }
}

extern u8 D_8001B860[];
extern u8 *D_80149E50[];
extern u8 *D_800E7EB8;
/* Runs the A00 table-selected event-4 item-use cutscene. It manages dialogue, two presentation-state swaps,
 * Tomba animation timing, sound, event completion, and dialogue teardown.\n\nEvent ownership atlas: completes
 * 0x04 Save the Crab!. */
void f_RunA00Event4ItemUseCutscene(u8 *a) {
    switch (a[6]) {
    case 0:
        f_InitializeActorScript(a, D_8001B860, D_80149E50[D_800BF830]);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0) {
            *(u8 **)(a + 0x10) = NULL;
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 2:
        if (*(u8 **)(a + 0x10) != NULL) {
            f_StartTombaScriptedAnimation(g_Tomba, 0xBD, 4);
            H_f12c(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 3:
        if (--H_f12c(a, 0x40) == 0) {
            f_UpdateEvent(4);
            f_StartTombaScriptedAnimation(g_Tomba, 0xBE, 4);
            a[6]++;
        }
        break;
    case 4:
        if (D_800E7EB8[4] == 2) {
            f_PlaySoundEffectWithPitchOffset(3, 0);
            a[6]++;
        }
    case 5:
        if (g_TombaCutsceneControl != 0) {
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            a[0x70] = 2;
            a[6] = 6;
        }
        break;
    case 6:
        if (a[0x70] == 0xFF) {
            f_StartCurrentScriptActorConversation();
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_UpdateActorOrbitAroundAnchor(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

#define CGH(p, o) (*(s16 *)((u8 *)(p) + (o)))
/* Runs the Star-shaped Cog installation cutscene: removes item 0x24 with its alternate message, advances Net
 * Bridge cutscene stage 9, sets camera targets, and closes dialogue. */
void f_RunNetBridgeCogInstallationCutscene(u8 *a) {
    u8 *g;

    switch (a[6]) {
    case 0:
        f_InitializeActorScript(a, D_8001B860, D_80149E50[D_800BF830]);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0) {
            f_RemoveItemWithAltMessage(0x24, 1);
            D_800BF9DD = 9;
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 2:
        if (a[0x70] == 0) {
            g = (u8 *)g_SceneState;
            CGH(g, 0x22) = 0xB4;
            CGH(g, 0x1E) = 0;
            CGH(g, 0x26) = 0xFA;
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 3:
        if (f_UpdateScriptedInteractionApproach(a, 0) != 0 && a[0x70] == 0) {
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 4:
        if (a[0x70] == 0xFF) {
            f_StartCurrentScriptActorConversation();
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_UpdateActorOrbitAroundAnchor(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern s16 D_800BF82A;
/* Gold Fishhook recovery sequence. Animates the hook, spawns its variant-1 pickup, advances
 * GoldFishhookProgress, and restores control. */
void f_HandleGoldFishhookRecovery(u8 *a) {
    u8 *g = g_CameraState_u8Array;

    switch (a[6]) {
    case 0:
        *(s32 *)(a + 0x80) = f_PlaySoundEffect(0x9D, -0xD, 0x28);
        f_InitializeActorScript(a, D_8001B860, D_80149E50[D_800BF830]);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] != 0) {
            break;
        }
        H_f12c(a, 0x4A) = -8;
        a[6]++;
        break;
    case 2:
        H_f12c(a, 0x4A) -= 2;
        if (H_f12c(a, 0x4A) < -0x4F) {
            H_f12c(a, 0x4A) = -0x50;
        }
        H_f12c(a, 0x50) += H_f12c(a, 0x4A);
        if (H_f12c(a, 0x50) > D_800BF82A - 0x500) {
            break;
        }
        f_StopSoundEffectHandle(*(s32 *)(a + 0x80));
        a[0x70] = 2;
        a[6]++;
        break;
    case 3:
        if (a[0x70] != 0) {
            break;
        }
        f_SpawnGoldFishhookPickup(a, 0);
        g_GameState.pad1[0x16E] |= 0x12;
        f_PlaySoundEffect(0x90, -0x17, 0x38);
        a[6]++;
        break;
    case 4:
        if ((D_800BF9DF & 0xF) != 0xF) {
            break;
        }
        f_SpawnSmallFishActor(a, 5, 2);
        f_SpawnSmallFishActor(a, 5, 3);
        a[0x70] = 2;
        a[6]++;
        break;
    case 5:
        if (a[0x70] != 0) {
            break;
        }
        f_UpdateCameraFollowTomba();
        g[0x64] = 0;
        H_f12c(a, 0x56) = ratan2(H_f12c(a, 0x36) - g_TombaZ, g_TombaX - H_f12c(a, 0x2E)) & 0xFFF;
        g_InteriorTransitionGate = 3;
        f_SetActorAnimationIfChanged(a, 0, 4);
        a[6]++;
        break;
    case 6:
        if (g_InteriorTransitionGate != 0) {
            break;
        }
        H_f12c(a, 0x4A) = 0x48;
        a[6]++;
        break;
    case 7:
        H_f12c(a, 0x4A) -= 2;
        if (H_f12c(a, 0x4A) < 8) {
            H_f12c(a, 0x4A) = 8;
        }
        H_f12c(a, 0x50) += H_f12c(a, 0x4A);
        if (H_f12c(a, 0x50) >= D_800BF82A) {
            H_f12c(a, 0x50) = D_800BF82A;
            a[0x70] = 2;
            a[6]++;
        }
    case 8:
        if (a[0x70] == 0xFF) {
            f_StartCurrentScriptActorConversation();
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_UpdateActorOrbitAroundAnchor(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 *D_80149E70;
extern u8 D_800BFAD8;
/* Runs the area-selected dialogue and either closes it when Tomba lacks the Star-shaped Cog or loops into the
 * Cog-specific response while the item is owned. */
void f_RunStarShapedCogRequirementDialogue(u8 *a) {
    switch (a[6]) {
    case 0:
        f_InitializeActorScript(a, D_8001B860, D_80149E50[D_800BF830]);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            if (D_800BFAD8 != 0) {
                f_InitializeActorScript(a, D_8001B860, D_80149E70);
                a[0x70] = 2;
                a[0xBF] = 0xD;
                a[6] = 1;
            } else {
                f_StartCurrentScriptActorConversation();
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_UpdateActorOrbitAroundAnchor(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

s32 func_80129100(u8 *a) {
    if (((M2C_FIELD(a, u16 *, 0x72) - M2C_FIELD(a, u16 *, 0x58)) & 0xFFF) < 0x800) {
        M2C_FIELD(a, s16 *, 0x58) += 0x3C;
    } else {
        M2C_FIELD(a, s16 *, 0x58) -= 0x3C;
    }
    if (((M2C_FIELD(a, s16 *, 0x72) - M2C_FIELD(a, s16 *, 0x58)) & 0xFFF) < 0x3C) {
        M2C_FIELD(a, s16 *, 0x58) = M2C_FIELD(a, s16 *, 0x72);
        return 1;
    }
    return 0;
}

/* Changes a Kainen's House child model's rotation speed as rescue progress crosses 6, 7, and 0x10. */
void f_UpdateKainenHouseRotatingEffect(u8 *a) {
    u8 *p;
    s32 d;

    if (f_TestAndQueueActorForRender(a) != 0) {
        switch (a[5]) {
        case 0:
            if (g_GameState.pad1[0x47] == 0xFF) {
                a[5] = 5;
                H_f12c(a, 0x94) = 0x40;
            } else if (g_GameState.pad1[0x16F] >= 7) {
                a[5] = 3;
                H_f12c(a, 0x94) = 0x100;
            } else {
                a[5] = 1;
                H_f12c(a, 0x94) = 0x200;
            }
            break;
        case 1:
            if (D_800BF9E0 >= 6) {
                a[5]++;
            }
            break;
        case 2:
            if ((H_f12c(a, 0x94) -= 0x20) <= 0x100) {
                H_f12c(a, 0x94) = 0x100;
                a[5]++;
            }
            break;
        case 3:
            if (D_800BF9E0 >= 0x10) {
                a[5]++;
            }
            break;
        case 4:
            if ((H_f12c(a, 0x94) -= 8) <= 0x40) {
                H_f12c(a, 0x94) = 0x40;
                a[5]++;
            }
            break;
        case 5:
            break;
        }
        p = *(u8 **)(a + 0xC0);
        d = *(u16 *)(a + 0x94);
        H_f12c(p, 0xC) += d;
        f_UpdateActorUnscaledModelTransforms(a, d);
    }
}

extern u8 *f_AllocateActor();
void f_HandleInteriorEffectActor(u8 *a);
#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
/* Updates a Windmill interior child effect during cutscene stages 8, 9, and 0x0F; removes it outside the
 * Windmill interior. */
void f_UpdateWindmillInteriorEffect(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x10);
    u8 *g;
    u8 *c;
    s32 i;

    if (g_InsideWeaponlessInterior == 0 || (g = (u8 *)&g_GameState, g[0x4C] == 0xFF)) {
        a[4] = 3;
        return;
    }
    switch (a[5]) {
    case 0:
        if (g[0x16E] == 8) {
            c = f_AllocateActor(a, 0x82, 3, 7);
            if (c != NULL) {
                *(void **)(c + 0x1C) = f_HandleInteriorEffectActor;
                c[3] = 4;
                H_f12c(c, 0x2E) = H_f12c(a, 0x2E);
                H_f12c(c, 0x32) = H_f12c(a, 0x32);
                H_f12c(c, 0x36) = H_f12c(a, 0x36);
                H_f12c(c, 0x54) = H_f12c(a, 0x54);
                H_f12c(c, 0x56) = H_f12c(a, 0x56);
                H_f12c(c, 0x58) = H_f12c(a, 0x58);
            }
            for (i = 0; i < a[8]; i++) {
                H_f12c(PARTS(a)[i], 0x3A) = 0x96;
            }
            a[5]++;
        }
        break;
    case 1:
        for (i = 0; i < a[8]; i++) {
            u8 *p = PARTS(a)[i];
            if (H_f12c(p, 8) < 0x540) {
                H_f12c(p, 8) += 0x40;
            }
        }
        if (D_800BF9DE == 9) {
            H_f12c(a, 0x40) = 8;
            a[5]++;
        }
        break;
    case 2:
        if (H_f12c(a, 0x40) != 0) {
            H_f12c(a, 0x40)--;
            break;
        }
        for (i = 0; i < a[8]; i++) {
            u8 *p = PARTS(a)[i];
            if (H_f12c(p, 8) >= 0x2C1) {
                H_f12c(p, 8) -= 0x40;
            }
        }
        if (D_800BF9DE == 0xF) {
            a[5]++;
        }
        break;
    case 3:
        for (i = 0; i < a[8]; i++) {
            u8 *p = PARTS(a)[i];
            if (H_f12c(p, 8) >= 0xC1) {
                H_f12c(p, 8) -= 0x40;
            }
        }
        break;
    }
    H_f12c(a, 0x56) = H_f12c(b, 0xA);
    H_f12c(a, 0x2E) = H_f12c(b, 0x2C);
    H_f12c(a, 0x32) = H_f12c(b, 0x30);
    H_f12c(a, 0x36) = H_f12c(b, 0x34);
    a[1] = 1;
    f_UpdateActorSequentialAxisModelTransforms(a);
}

/* Resident-called render callback that transforms every actor part at +0xC0 onward and draws its repeated
 * primitive column. */
void f_DrawA00RepeatedPrimitiveActorParts(u8 *a)
{
    s32 i;
    u8 *o;

    for (i = 0; i < a[8]; i++) {
        o = ((u8 **)(a + 0xC0))[i];
        g_ScratchVectorA_SVecDD58.x = *(s16 *)(o + 0x2C);
        g_ScratchVectorA_SVecDD58.y = *(s16 *)(o + 0x30);
        g_ScratchVectorA_SVecDD58.z = *(s16 *)(o + 0x34);
        MulMatrix0(&g_Camera_u8Array[0x28], o + 0x18, g_ScratchMatrix0);
        ApplyRotMatrix(&g_ScratchVectorA_SVecDD58, g_ScratchMatrix0 + 0x14);
        { u8 *d = g_Camera_u8Array;
        *(s32 *)(g_ScratchMatrix0 + 0x14) += *(s32 *)(d + 0x3C);
        *(s32 *)(g_ScratchMatrix0 + 0x18) += *(s32 *)(d + 0x40);
        *(s32 *)(g_ScratchMatrix0 + 0x1C) += *(s32 *)(d + 0x44); }
        SetRotMatrix(g_ScratchMatrix0);
        SetTransMatrix(g_ScratchMatrix0);
        f_DrawA00RepeatedPrimitiveColumn(a, o);
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[8]; } PO;
#define PT_ff7a(p, i) (((PO *)(p))->parts[i])
extern s16 *D_80149EBC[];
/* Initializes interior-effect variants 0 through 2 from a local placement/model table. Variants 0/1 allocate
 * four model records; variant 2 allocates the single Kainen's House rotating record. */
void f_InitializeTableDrivenInteriorEffect(u8 *a)
{
    u8 *q;
    s16 *t;
    s32 i;

    if (a[3] < 2) {
        a[8] = 4;
    } else {
        a[8] = 1;
    }
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = a[8];
    a[4]++;
    a[0xD] = 0;
    a[0xB] = 0;
    t = D_80149EBC[a[3] >> 1];
    for (i = 0; i < a[8]; i++) {
        q = f_AllocateActorModelPart();
        PT_ff7a(a, i) = q;
        H_f12c(q, 6) = *t++;
        H_f12c(PT_ff7a(a, i), 0) = 0;
        H_f12c(PT_ff7a(a, i), 2) = 0;
        H_f12c(PT_ff7a(a, i), 4) = 0;
        H_f12c(PT_ff7a(a, i), 8) = *t++;
        H_f12c(PT_ff7a(a, i), 0xA) = *t++;
        H_f12c(PT_ff7a(a, i), 0xC) = *t++;
        f_SetActorPartModel(PT_ff7a(a, i), 0xC, *t++);
    }
}

#define PT(p, i) (((AreaPartsOwner *)(p))->parts[i])
/* Initializes interior-effect variant 3 with four quarter-turn records and the fixed scene bounds used by the
 * Windmill interior cutscene effect. */
void f_InitializeWindmillInteriorRotorEffect(u8 *a)
{
    u8 *q;
    s32 i;
    s32 n;

    n = 4;
    a[8] = n;
    if (g_FreeModelPartCount < 4) {
        a[4] = 3;
        return;
    }
    a[9] = 4;
    a[0xB] = 5;
    a[0xD] = 0;
    a[4]++;
    for (i = 0; i < a[8]; i++) {
        q = f_AllocateActorModelPart();
        PT(a, i) = q;
        H_f12c(q, 6) = -1;
        H_f12c(PT(a, i), 0) = 0;
        H_f12c(PT(a, i), 2) = 0x40;
        H_f12c(PT(a, i), 4) = 0;
        H_f12c(PT(a, i), 8) = 0x400;
        H_f12c(PT(a, i), 0xA) = i << 10;
        H_f12c(PT(a, i), 0xC) = 0;
        W_d1fb(PT(a, i), 0x40) = 0;
        H_f12c(PT(a, i), 0x3A) = 0x369;
    }
    H_f12c(a, 0x60) = 0xD;
    H_f12c(a, 0x62) = 0x3CF7;
    H_f12c(a, 0x64) = -0x7728;
    H_f12c(a, 0x66) = -0x7721;
    H_f12c(a, 0x68) = -0x6828;
    H_f12c(a, 0x6A) = -0x6821;
    H_f12c(a, 0x6C) = 0x28;
    H_f12c(a, 0x6E) = 0x50;
    H_f12c(a, 0x70) = -8;
}

#define PT(p, i) (((AreaPartsOwner *)(p))->parts[i])
/* Initializes interior-effect variant 4 by cloning four transforms from its linked actor, reversing X
 * rotation, and offsetting each record along the linked transform. */
void f_InitializeLinkedWindmillInteriorEffect(u8 *a)
{
    u8 *o;
    u8 *q;
    s32 i;
    s32 n;

    n = 4;
    a[8] = n;
    o = P(a, 0x10);
    if (g_FreeModelPartCount < 4) {
        a[4] = 3;
        return;
    }
    a[9] = 4;
    a[0xB] = 5;
    a[0xD] = 0;
    a[4]++;
    for (i = 0; i < a[8]; i++) {
        q = f_AllocateActorModelPart();
        PT(a, i) = q;
        H_f12c(q, 6) = -1;
        H_f12c(PT(a, i), 0x3A) = 0x2D3;
        H_f12c(PT(a, i), 0) = U(PT(o, i), 0);
        H_f12c(PT(a, i), 2) = U(PT(o, i), 2);
        H_f12c(PT(a, i), 4) = U(PT(o, i), 4);
        H_f12c(PT(a, i), 8) = -U(PT(o, i), 8);
        H_f12c(PT(a, i), 0xA) = U(PT(o, i), 0xA);
        H_f12c(PT(a, i), 0xC) = U(PT(o, i), 0xC);
        W_d1fb(PT(a, i), 0x40) = 0;
        f_SetIdentityMatrix(g_ScratchMatrix0);
        RotMatrixX(H_f12c(PT(o, i), 8), g_ScratchMatrix0);
        RotMatrixY(H_f12c(PT(o, i), 0xA), g_ScratchMatrix0);
        RotMatrixZ(H_f12c(PT(o, i), 0xC), g_ScratchMatrix0);
        g_ScratchVectorA[0] = 0;
        g_ScratchVectorA[1] = 0x369;
        g_ScratchVectorA[2] = 0;
        ApplyMatrixSV(g_ScratchMatrix0, g_ScratchVectorA, g_ScratchVectorB);
        H_f12c(PT(a, i), 0) = U(PT(a, i), 0) + g_ScratchVectorB[0];
        H_f12c(PT(a, i), 2) = U(PT(a, i), 2) + g_ScratchVectorB[1];
        H_f12c(PT(a, i), 4) = U(PT(a, i), 4) + g_ScratchVectorB[2];
    }
    H_f12c(a, 0x60) = 0xD;
    H_f12c(a, 0x62) = 0x3CF7;
    H_f12c(a, 0x64) = -0x7728;
    H_f12c(a, 0x66) = -0x7721;
    H_f12c(a, 0x68) = -0x6828;
    H_f12c(a, 0x6A) = -0x6821;
    H_f12c(a, 0x6C) = 0x28;
    H_f12c(a, 0x6E) = 0x50;
    H_f12c(a, 0x70) = -8;
}

/* Shared lifecycle callback for five interior visual variants. Variants 0/1 rotate table-driven records,
 * variant 2 updates the Kainen's House effect, and variants 3/4 update Windmill interior effects. */
void f_HandleInteriorEffectActor(u8 *a)
{
    u8 *g;
    u8 *c;
    s32 i;
    u8 *p;
    u8 *g_f;

    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0 ... 2:
            f_InitializeTableDrivenInteriorEffect(a);
            break;
        case 3:
            f_InitializeWindmillInteriorRotorEffect(a);
            break;
        case 4:
            f_InitializeLinkedWindmillInteriorEffect(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            g = g_Tomba;
            if (g[0x2A] == 0x1F) {
                if (M2C_FIELD(g, s16 *, 0x36) < 0x2206) {
                    a[1] = 1;
                }
            } else if ((u8)(g[0x2A] - 0x1A) < 5 && g[0x147] == 1) {
                a[1] = g[0x147];
            } else {
                f_TestAndQueueActorForRender(a);
            }
            if (a[1] != 0) {
                c = M2C_FIELD(a, u8 **, 0xC0);
                M2C_FIELD(c, s16 *, 0xC) += 0x10;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 1:
            g_f = g_Tomba;
            if ((u32)(g_f[0x2A] - 0x17) < 5 && g_f[0x147] == 1) {
                a[1] = g_f[0x147];
                c = M2C_FIELD(a, u8 **, 0xC0);
                M2C_FIELD(c, s16 *, 0xC) += 0x10;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            f_UpdateKainenHouseRotatingEffect(a);
            break;
        case 3:
            f_UpdateWindmillInteriorEffect(a);
            break;
        case 4:
            if (g_InsideWeaponlessInterior == 0 || g_EventWinsWindmill == 0xFF) {
                a[4] = 3;
                break;
            }
            if (a[5] == 0) {
                for (i = 0; i < a[8]; i++) {
                    p = *(u8 **)(a + i * 4 + 0xC0);
                    if (M2C_FIELD(p, s16 *, 8) < -0x7F) {
                        M2C_FIELD(p, s16 *, 8) += 0x10;
                    }
                }
            }
            a[1] = 1;
            f_UpdateActorSequentialAxisModelTransforms(a);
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
    s16 v[5];
} CurvedSupportEnds;
typedef struct {
    u8 pad[0x60];
    s16 pts[16];
} CurvedSupport;
extern CurvedSupportEnds D_80149EC4[];
/* Rebuilds the curved support's eight control points between its table-driven endpoints. It distributes
 * horizontal/depth positions symmetrically and applies a sine-derived vertical sag. */
void f_UpdateCurvedSupportGeometry(u8 *a)
{
    s16 x0;
    s16 x1;
    s16 dy;
    s16 d0;
    s16 d1;
    s32 i;
    s32 xa;
    s32 xb;
    s32 y;

    switch (a[3]) {
    case 0:
        x0 = D_80149EC4[0].v[1];
        x1 = D_80149EC4[0].v[3];
        dy = U(a, 0x50) - U(a, 0x32);
        d0 = U(a, 0x4E) - x0;
        d1 = (x1 - x0) - d0;
        break;
    case 1:
    case 2:
        x0 = D_80149EC4[a[3]].v[2];
        x1 = D_80149EC4[a[3]].v[4];
        dy = U(a, 0x50) - U(a, 0x32);
        d0 = U(a, 0x52) - x0;
        d1 = (x1 - x0) - d0;
        break;
    }
    switch (a[3]) {
    case 0:
    case 1:
        dy -= 0x80;
        break;
    }
    if (d0 < 0) {
        d0 = 0;
    }
    if (d1 < 0) {
        d1 = 0;
    }
    for (i = 0; i < 4; i++) {
        xa = x0 + (i * d0) / 3;
        xb = x1 - (d1 * i) / 3;
        y = rsin((i << 10) / 3);
        y = H_f12c(a, 0x32) + ((dy * y) >> 12);
        ((CurvedSupport *)a)->pts[i * 2] = xa;
        ((CurvedSupport *)a)->pts[i * 2 + 1] = y;
        ((CurvedSupport *)a)->pts[(7 - i) * 2] = xb;
        ((CurvedSupport *)a)->pts[(7 - i) * 2 + 1] = y;
    }
}

void f_DrawCurvedSupportSegments();
/* Lifecycle callback for the curved support controller. It installs the segment renderer, spawns rope swings
 * and contact children for variants 0/1 or a combined scenery child for later variants, initializes
 * endpoints, and updates visible geometry. */
void f_HandleCurvedSupportController(u8 *a)
{
    s32 i;
    s32 st;

    st = a[4];
    switch (st) {
    case 0:
        a[0xB] = 0x20;
        a[4] = 1;
        a[8] = 0;
        a[9] = 0;
        W_d1fb(a, 0x18) = (s32)f_DrawCurvedSupportSegments;
        if (a[3] < 2) {
            f_SpawnRopeSwingActor(a, a[3]);
            for (i = 0; i < 2; i++) {
                f_SpawnCurvedSupportContactActor(a, i);
            }
        } else {
            f_SpawnCurvedSupportSceneryActor(a, a[3]);
        }
        H_f12c(a, 0x80) = D_80149EC4[a[3]].v[1];
        H_f12c(a, 0x82) = D_80149EC4[a[3]].v[3];
        H_f12c(a, 0x84) = D_80149EC4[a[3]].v[2];
        H_f12c(a, 0x86) = D_80149EC4[a[3]].v[4];
        H_f12c(a, 0x2E) = (D_80149EC4[a[3]].v[1] + D_80149EC4[a[3]].v[3]) / 2;
        H_f12c(a, 0x32) = D_80149EC4[a[3]].v[0];
        H_f12c(a, 0x36) = (D_80149EC4[a[3]].v[2] + D_80149EC4[a[3]].v[4]) / 2;
        H_f12c(a, 0x4E) = H_f12c(a, 0x2E);
        H_f12c(a, 0x50) = H_f12c(a, 0x32);
        H_f12c(a, 0x52) = H_f12c(a, 0x32);
        f_UpdateCurvedSupportGeometry(a);
        break;
    case 1:
        if (g_TombaZone < 0x20) {
            if (g_TombaZone < 0x19) {
                break;
            }
            f_UpdateCurvedSupportGeometry(a);
            a[1] = 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv0;
    u16 clut;
    s16 x1, y1;
    u16 uv1;
    u16 tpage;
    s16 x2, y2;
    u16 uv2;
    u16 pad2;
    s16 x3, y3;
    u16 uv3;
    u16 pad3;
} ColumnPrim;
typedef struct {
    s16 vx, vy, vz, pad;
} ColumnVec;
/* Builds and submits a repeated four-vertex primitive strip from a template. The repeat count is derived from
 * span+0x3A divided by template+0x6E, and each row advances by the configured step. */
void f_DrawA00RepeatedPrimitiveColumn(u8 *a, u8 *b)
{
    ColumnPrim p;
    ColumnVec v[4];
    s32 h;
    s32 i;
    s32 n;
    s32 w;
    u16 t0, t1, t2, t3;

    w = H_f12c(a, 0x6C) / 2;
    v[0].vx = -w;
    v[1].vx = w;
    v[2].vx = -w;
    v[3].vx = w;
    h = H_f12c(a, 0x6E);
    p.code = 0x2D;
    p.tpage = U(a, 0x60);
    p.clut = U(a, 0x62);
    t0 = U(a, 0x64);
    t1 = U(a, 0x66);
    t2 = U(a, 0x68);
    t3 = U(a, 0x6A);
    p.r0 = 0x80;
    p.g0 = 0x80;
    p.b0 = 0x80;
    v[0].vy = 0;
    v[0].vz = 0;
    v[1].vy = 0;
    v[1].vz = 0;
    v[2].vy = h;
    v[2].vz = 0;
    v[3].vy = h;
    v[3].vz = 0;
    n = U(b, 0x3A) / h;
    p.uv0 = t0;
    p.uv1 = t1;
    p.uv2 = t2;
    p.uv3 = t3;
    for (i = 0; i <= n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(&p, v, H_f12c(a, 0x70));
        v[0].vy += h;
        v[1].vy += h;
        v[2].vy += h;
        v[3].vy += h;
    }
}

/* Resident-called render callback for only the actor's final part. It preserves the part count around common
 * draw setup, transforms the selected part, and emits its repeated primitive column. */
void f_DrawA00RepeatedPrimitiveFinalPart(u8 *a) {
    u8 *p;
    u8 *s;
    u8 *c;

    a[8]--;
    f_DrawActorModelByRenderMode();
    a[8]++;
    p = ((PartsOwner *)a)->parts[a[8] - 1];
    g_ScratchVectorA[0] = FU16(p, 0x2C);
    g_ScratchVectorA[1] = FU16(p, 0x30);
    g_ScratchVectorA[2] = FU16(p, 0x34);
    MulMatrix0(g_Camera_u8Array + 0x28, p + 0x18, g_ScratchMatrix0);
    ApplyRotMatrix(g_ScratchVectorA, g_ScratchMatrix0 + 0x14);
    s = g_ScratchMatrix0;
    c = g_Camera_u8Array;
    M2C_FIELD(s, s32 *, 0x14) += M2C_FIELD(c, s32 *, 0x3C);
    M2C_FIELD(s, s32 *, 0x18) += M2C_FIELD(c, s32 *, 0x40);
    M2C_FIELD(s, s32 *, 0x1C) += M2C_FIELD(c, s32 *, 0x44);
    SetRotMatrix(s);
    SetTransMatrix(s);
    f_DrawA00RepeatedPrimitiveColumn(a, p);
}

extern s16 D_8014A242;
extern s16 D_8014A244;
extern u16 D_8014A248[];
/* spawn of the Windmill collapse particles, inlined */
static inline void inl_8012A54C(s32 kind, s16 *v, s32 parent)
{
    u8 *n = f_SpawnTransientEffectAtFixedPosition(kind, v, -0x64);

    if (n != 0) {
        W_d1fb(n, 0x10) = parent;
        n[0x28] |= 0x80;
    }
}
/* Emits Windmill-collapse particle effects around the controller. Dense mode emits the primary effect every
 * call; normal mode also cycles four offset positions and emits a secondary effect every eight frames. */
void f_EmitWindmillCollapseParticles(u8 *a, s32 dense)
{
    s16 v[8];

    if (dense != 0 || !(g_FrameCounter_u16 & 0x1F)) {
        v[1] = U(a, 0x2E);
        v[3] = U(a, 0x32) + U(W_d1fb(a, 0xC0), 2);
        v[5] = U(a, 0x36);
        inl_8012A54C(D_8014A244, v, W_d1fb(a, 0xC0));
    }
    if (dense == 0 && !(g_FrameCounter_u16 & 7)) {
        v[1] = U(a, 0x2E) + D_8014A248[((g_FrameCounter_u16 & 0x18) >> 2)];
        v[3] = U(a, 0x32) + U(W_d1fb(a, 0xC0), 2) + 0x64;
        v[5] = U(a, 0x36) + D_8014A248[((g_FrameCounter_u16 & 0x18) >> 2) + 1];
        inl_8012A54C(D_8014A242, v, W_d1fb(a, 0xC0));
    }
}

u8 *f_AllocateTemplateEffectSlot();
/* Spawns up to eight Windmill-collapse model pieces along a source part's rotated edge, assigns model slices
 * and transforms, and emits a final collapse effect at the edge endpoint. */
void f_SpawnWindmillCollapseDebrisPieces(u8 *a, u8 *b, s32 n)
{
    s16 v[8];
    s16 ang;
    s16 dx, dz;
    s32 i;
    u8 *c;
    u8 *e;

    a += H_f12c(b, 6) * 4;
    ang = U(W_d1fb(a, 0xC0), 0xA) - 0x100;
    i = 0;
    dx = (rcos(ang) * 100) >> 12;
    dz = -(rsin(ang) * 100) >> 12;
    for (; i < 8; i++) {
        if (i >= n) {
            break;
        }
        c = f_AllocateTemplateEffectSlot();
        if (c == 0) {
            break;
        }
        c[1] = 0;
        c[2] = i;
        H_f12c(c, 0x1E) = U(b, 0x2C) + dx - 0x78 + i * 0x1E;
        H_f12c(c, 0x22) = U(b, 0x30);
        H_f12c(c, 0x26) = U(b, 0x34) + dz - 0x78 + i * 0x1E;
        H_f12c(c, 0xC) = 0xA00;
        f_InitializeEffectSlotFromTemplateIndex(c, W_d1fb(b, 0x40), i);
    }
    v[1] = U(b, 0x2C) + dx;
    v[3] = U(b, 0x30);
    v[5] = U(b, 0x34) + dz;
    e = f_SpawnTransientEffectAtFixedPosition(0x107, v, -0xA);
    if (e != 0) {
        e[0x28] |= 0x80;
    }
}

/* Advances a Windmill-collapse effect point around the active controller, rotating its horizontal bearing by
 * a shifted table value, increasing radial distance, lowering Y to a floor, and optionally marking the shared
 * effect active. */
void f_AdvanceWindmillCollapseEffectPoint(s16 *p, s32 flag, s32 sh) {
    u8 *g = D_1F800218;
    s16 dx, dz;
    s32 ang, r, x, z;

    dz = p[5] - M2C_FIELD(g, s16 *, 0x36);
    dx = p[1] - M2C_FIELD(g, s16 *, 0x2E);
    ang = (ratan2(-dz, dx) + (M2C_FIELD(M2C_FIELD(g, u8 **, 0xC0), s16 *, 0x16) >> sh)) & 0xFFF;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r < 0x262) {
        r += 4;
    }
    x = (rcos(ang) * r) >> 12;
    z = (rsin(ang) * r) >> 12;
    p[1] = M2C_FIELD(g, s16 *, 0x2E) + x;
    p[5] = M2C_FIELD(g, s16 *, 0x36) - z;
    p[3] -= M2C_FIELD(M2C_FIELD(g, u8 **, 0xC0), s16 *, 0x16) >> 6;
    if (p[3] < M2C_FIELD(g, s16 *, 0x32) + M2C_FIELD(M2C_FIELD(g, u8 **, 0xC0), s16 *, 2) - 0x12C) {
        p[3] = M2C_FIELD(g, s16 *, 0x32) + M2C_FIELD(M2C_FIELD(g, u8 **, 0xC0), s16 *, 2) - 0x12C;
    }
    if (flag != 0) {
        D_1F800184 = 1;
    }
}

typedef struct { s16 h0, h2, h4, h6, h8, hA, hC, hE; } WoEnt;
extern u8 D_8014A1B0[];
extern u8 D_8014A1E0[];
extern u8 D_8014A1BC[];
extern WoEnt D_8014A070[];
#define PART_caa0(a, i) (((s16 **)((u8 *)(a) + 0xC0))[i])
/* Animates the opening collapse sequence and advances g_WindmillCutscene from stage 3 through stage 7. */
void f_AnimateWindmillCollapseOpening(u8 *a)
{
    u8 *e = g_CameraState_u8Array;
    s32 i;

    switch (a[5]) {
    case 0:
        a[5]++;
        break;
    case 1:
        if (D_800BF9DE == 3) {
            a[5]++;
            e[0x64] = 7;
            f_SetCameraTransform(e, D_8014A1B0);
            WH(a, 0x40) = 0x1E;
        }
        break;
    case 2:
        if (--WH(a, 0x40) == 0) {
            a[5]++;
            D_800BF9DE = 4;
        }
        break;
    case 3:
        for (i = 0; i < 4; i++) {
            PART_caa0(a, i)[1] -= 0x10;
            if (PART_caa0(a, i)[1] < 0x5B) {
                PART_caa0(a, i)[1] = 0x5A;
            }
        }
        if (PART_caa0(a, 0)[1] < 0x5B) {
            f_PlaySoundEffect(0x36, -5, 0);
            a[5]++;
            WH(WW(a + (i << 2), 0xC0), 0xE) = 0;
        }
        break;
    case 4:
        for (i = 4; i < 8; i++) {
            s16 *p = PART_caa0(a, i);

            p[7] += 8;
            if (p[7] > 0x20) {
                PART_caa0(a, i)[7] = 0x20;
            }
            PART_caa0(a, i)[4] += PART_caa0(a, i)[7];
            if (PART_caa0(a, i)[4] >= 0x2E0) {
                PART_caa0(a, i)[4] = 0x2E0;
            }
        }
        if (PART_caa0(a, 4)[4] >= 0x100) {
            f_SetCameraTransform(e, D_8014A1E0);
        }
        if (PART_caa0(a, 4)[4] >= 0x2E0) {
            i = f_CountEffectTemplates(WW(PART_caa0(a, 8), 0x40), a[0xD]);
            f_SpawnWindmillCollapseDebrisPieces(a, (u8 *)PART_caa0(a, 8), i);
            f_SpawnWindmillCollapseDebrisPieces(a, (u8 *)PART_caa0(a, 9), i);
            f_SpawnWindmillCollapseDebrisPieces(a, (u8 *)PART_caa0(a, 10), i);
            f_SpawnWindmillCollapseDebrisPieces(a, (u8 *)PART_caa0(a, 11), i);
            a[5]++;
            D_800BF9DE = 5;
            f_PlaySoundEffect(7, 0, 0);
            for (i = 0; i < 4; i++) {
                PART_caa0(a, i)[1] = D_8014A070[i].h4;
            }
            WH(a, 0x40) = 3;
        }
        break;
    case 5:
        if (--WH(a, 0x40) == 0) {
            a[5]++;
            f_PlaySoundEffect(7, 0, 0);
            for (i = 0; i < 4; i++) {
                u8 **p;
                u8 *q;
                u16 n;

                n = g_FreeModelPartCount;
                p = D_800E7E74;
                q = (u8 *)WW(a + ((i + 8) << 2), 0xC0);
                g_FreeModelPartCount = n + 1;
                D_800E7E74 = p - 1;
                p[-1] = q;
            }
            a[9] -= 4;
            a[8] -= 4;
        }
        break;
    case 6:
        D_800BF9DE = 6;
        WH(a, 0x40) = 0xA;
        a[5]++;
        f_SetCameraTransform(e, D_8014A1BC);
        f_StartCameraTransformInterpolation(e, D_8014A1BC + 0xC, 0x40);
        break;
    case 7:
        if (--WH(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 8:
        if (f_UpdateCameraTransformInterpolation(e) != 0) {
            WH(a, 0x40) = 0x1E;
            a[5]++;
        }
        break;
    case 9:
        if (--WH(a, 0x40) == 0) {
            D_800BF9DE = 7;
            a[5]++;
        }
        break;
    case 10:
        if (D_800BF9DE == 0xA) {
            a[5]++;
        }
        break;
    case 11:
        for (i = 4; i < 8; i++) {
            PART_caa0(a, i)[4] -= 8;
            if (PART_caa0(a, i)[4] <= 0) {
                PART_caa0(a, i)[4] = 0;
            }
        }
        if (PART_caa0(a, 4)[4] <= 0) {
            a[5]++;
        }
        break;
    }
}

#define P_8014(i) (*(u8 **)((a + (i) * 4) + 0xC0))
#define P0_62a6 P_8014(0)
#define LAST_91d6 (*({ s32 k_ = a[8] - 1; (u8 **)((a + k_ * 4) + 0xC0); }))
extern s16 g_Tomba_x_s16Array[];
extern u8 D_8014A1D4[];
extern s16 D_8014A134;
extern s16 D_8014A1E8;
extern u8 D_8014A1EC[];
extern u8 D_8014A204[];
extern u8 D_8014A210[];
extern u8 D_8014A21C[];
extern u8 D_8014A234[];
extern s16 D_8014A246;
static inline u8 *WmSpawn(s32 kind, s16 *v, u8 *parent)
{
    u8 *n = f_SpawnTransientEffectAtFixedPosition(kind, v, -0x64);

    if (n != 0) {
        W_d1fb(n, 0x10) = (s32)parent;
        n[0x28] |= 0x80;
        return n;
    }
    return 0;
}
static inline void WmTick(u8 *a)
{
    if (a[0x5F] == 0) {
        f_PlaySoundEffect(6, 4, 0x1E);
        a[0x5F] = D_8014A258[(U(P0_62a6, 0x16) >> 6) & 7];
    } else {
        a[0x5F]--;
    }
}
static inline void WmFace(s16 *e)
{
    u8 *t;

    f_AdvanceWindmillCollapseEffectPoint(e, 1, 2);
    t = D_1F800218;
    e[0x15] = ratan2(-(s16)(U(t, 0x36) - (u16)e[5]), (s16)(U(t, 0x2E) - (u16)e[1]));
}
/* Main Windmill mechanism state machine. Drives camera, sound, debris, Tomba motion, and cutscene stages 7
 * through 0x13. */
void f_AnimateWindmillCollapseMainSequence(u8 *a)
{
    u8 *cam = g_CameraState_u8Array;
    s16 sv[6];
    s32 i;
    u8 *q;
    u8 *t;
    s16 *e;
    s32 r;

    switch (a[5]) {
    case 0:
        switch (a[6]) {
        case 0:
            a[0x5F] = 0;
            a[6]++;
            H_f12c(LAST_91d6, 0x3A) = -U(P0_62a6, 2);
            for (i = 1; i < 5; i++) {
                H_f12c(P_8014(i), 8) = -0x380;
            }
            H_f12c(P0_62a6, 0xE) = 0;
            break;
        case 1:
            if (D_800BF9DE == 7) {
                u8 *n = f_AllocateActor(P0_62a6, 0x82, 3, 7);

                if (n != 0) {
                    W_d1fb(n, 0x1C) = (s32)f_HandleInteriorEffectActor;
                    n[3] = 3;
                    H_f12c(n, 0x54) = 0;
                    H_f12c(n, 0x56) = 0;
                    H_f12c(n, 0x58) = 0;
                }
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 1:
        H_f12c(a, 0x42) = 0;
        a[5]++;
        f_SetCameraTransform(cam, D_8014A1D4);
        H_f12c(cam, 0x3E) = U(a, 0x32) + U(P0_62a6, 2);
        break;
    case 2:
        if (D_800BF9DE == 7) {
            break;
        }
        if (++H_f12c(P0_62a6, 0xE) > 0x20) {
            H_f12c(P0_62a6, 0xE) = 0x20;
        }
        U(P0_62a6, 2) += U(P0_62a6, 0xE);
        U(LAST_91d6, 0x3A) -= U(P0_62a6, 0xE);
        if (H_f12c(a, 0x42) == 0) {
            if (H_f12c(P0_62a6, 2) >= -0x3E7) {
                f_SetCameraTransform(cam, D_8014A1E0);
                H_f12c(P0_62a6, 2) = D_8014A134;
                H_f12c(LAST_91d6, 0x3A) = -U(P0_62a6, 2);
                H_f12c(P0_62a6, 0xE) = 8;
                H_f12c(a, 0x42) = 1;
            }
            H_f12c(cam, 0x3E) = U(a, 0x32) + U(P0_62a6, 2);
        } else if (H_f12c(P0_62a6, 2) >= -0x383) {
            if (H_f12c(cam, 0x3E) > D_8014A1E8) {
                H_f12c(cam, 0x3E) = D_8014A1E8;
            }
        } else {
            H_f12c(cam, 0x3E) = U(a, 0x32) + U(P0_62a6, 2);
        }
        if (H_f12c(P0_62a6, 2) >= -0x13F) {
            H_f12c(P0_62a6, 2) = -0x140;
            H_f12c(LAST_91d6, 0x3A) = 0x140;
            a[5]++;
            cam[0x76] = 1;
            H_f12c(a, 0x40) = 0x14;
            D_800BF9DE = 9;
            f_PlaySoundEffect(0x8E, 0, 0x18);
            sv[1] = U(a, 0x2E);
            sv[3] = U(a, 0x32) + U(P0_62a6, 2);
            sv[5] = U(a, 0x36);
            for (i = 0; i < 8; i++) {
                u8 *m = WmSpawn(D_8014A240[0], sv, P0_62a6);

                if (m != 0) {
                    m[7] = i;
                }
            }
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x9A, 0, 0);
        }
        break;
    case 3:
        if (--H_f12c(a, 0x40) == 0) {
            a[5]++;
            cam[0x76] = 0;
        }
        break;
    case 4:
        H_f12c(a, 0x40) = 0x1E;
        a[5]++;
        f_SetCameraTransform(cam, D_8014A1EC);
        f_StartCameraTransformInterpolation(cam, D_8014A1EC + 0xC, 0x40);
        break;
    case 5:
        if (--H_f12c(a, 0x40) == 0) {
            H_f12c(a, 0x40) = 0x1E;
            a[5]++;
        }
        break;
    case 6:
        if (H_f12c(a, 0x40) == 0) {
            f_PlaySoundEffect(0x1A, 0xA, 0);
            D_800BF9DE = 0xA;
            for (i = 1; i < 5; i++) {
                U(P_8014(i), 8) += 8;
                if (H_f12c(P_8014(i), 8) >= 0) {
                    H_f12c(P_8014(i), 8) = 0;
                }
            }
            if (H_f12c(P_8014(1), 8) >= 0) {
                a[5]++;
            }
        } else {
            U(a, 0x40)--;
        }
        f_UpdateCameraTransformInterpolation(cam);
        break;
    case 7:
        a[5]++;
        f_StartCameraTransformInterpolation(cam, D_8014A204, 0x80);
        H_f12c(P0_62a6, 0x10) = 0;
        H_f12c(a, 0x40) = 0x14;
        break;
    case 8:
        if (--H_f12c(a, 0x40) == 0) {
            f_PlaySoundEffect(0x90, -2, 0x28);
            a[5]++;
            f_EmitWindmillCollapseParticles(a, 1);
            D_800BF9DE = 0xB;
        }
        f_UpdateCameraTransformInterpolation(cam);
        break;
    case 9:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            H_f12c(a, 0x40) = 0x3C;
            a[5]++;
            sv[1] = U(a, 0x2E);
            sv[3] = U(a, 0x32) + U(P0_62a6, 2);
            sv[5] = U(a, 0x36);
            WmSpawn(D_8014A244, sv, P0_62a6);
        }
        f_EmitWindmillCollapseParticles(a, 0);
        break;
    case 10:
        if (--H_f12c(a, 0x40) == 0) {
            a[5]++;
        }
        f_EmitWindmillCollapseParticles(a, 0);
        break;
    case 11:
        g_Tomba[5] = 0x22;
        g_Tomba[6] = 0;
        D_800BF9DE = 0xC;
        a[5]++;
        H_f12c(P0_62a6, 0x16) = 0;
        H_f12c(P0_62a6, 0x12) = 1;
        a[0x5F] = 0;
    case 12:
        WmTick(a);
        f_EmitWindmillCollapseParticles(a, 0);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        U(P0_62a6, 0x16) += U(P0_62a6, 0x12);
        e = g_Tomba_x_s16Array;
        f_AdvanceWindmillCollapseEffectPoint(e, 1, 2);
        t = D_1F800218;
        r = ratan2(-(s16)(U(t, 0x36) - (u16)e[5]), (s16)(U(t, 0x2E) - (u16)e[1]));
        q = (u8 *)e - 0x2C;
        H_f12c(q, 0x56) = r;
        if (H_f12c(P0_62a6, 0x16) > 0x30) {
            a[5]++;
            D_800BF9DE = 0xD;
            f_SetTombaAnimationIfChanged(q, 0x71, 0);
            f_SetCameraTransform(cam, D_8014A210);
            sv[1] = U(a, 0x2E);
            sv[3] = U(a, 0x32) + U(P0_62a6, 2);
            sv[5] = U(a, 0x36);
            WmSpawn(D_8014A246, sv, P0_62a6);
        }
        break;
    case 13:
        WmTick(a);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        U(P0_62a6, 0x16) += U(P0_62a6, 0x12);
        WmFace(g_Tomba_x_s16Array);
        if (H_f12c(P0_62a6, 0x16) > 0xF0) {
            D_800BF9DE = 0xE;
            H_f12c(a, 0x40) = 0x1E;
            a[5]++;
        }
        break;
    case 14:
        WmTick(a);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        WmFace(g_Tomba_x_s16Array);
        if (--H_f12c(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 15:
        WmTick(a);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        U(P0_62a6, 0x16) += U(P0_62a6, 0x12);
        if (H_f12c(P0_62a6, 0x16) > 0x180) {
            D_800BF9DE = 0xF;
            H_f12c(P0_62a6, 0x16) = 0x180;
            H_f12c(a, 0x40) = 0x8C;
            a[5]++;
        }
        WmFace(g_Tomba_x_s16Array);
        break;
    case 16:
        WmTick(a);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        U(P0_62a6, 2) -= 0x10;
        U(LAST_91d6, 0x3A) += 0x10;
        H_f12c(LAST_91d6, 0xA) = -U(P0_62a6, 0xA);
        if (H_f12c(P0_62a6, 2) >= -0x513) {
            H_f12c(cam, 0x3E) = U(a, 0x32) + U(P0_62a6, 2);
            WmFace(g_Tomba_x_s16Array);
        } else {
            D_800BF9DE = 0x10;
            f_SetTombaAnimationIfChanged(g_Tomba, 0x56, 0);
            H_f12c(cam, 0x3E) = U(g_Tomba, 0x32) - 0x12C;
            D_1F800184 = 0;
            a[5]++;
        }
        break;
    case 17:
        WmTick(a);
        if (g_Tomba[0x29] != 0) {
            f_SetTombaAnimationIfChanged(g_Tomba, 0x17, 4);
        }
        H_f12c(cam, 0x3E) = U(g_Tomba, 0x32) - 0x12C;
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        U(P0_62a6, 2) -= 0x10;
        U(LAST_91d6, 0x3A) += 0x10;
        H_f12c(LAST_91d6, 0xA) = -U(P0_62a6, 0xA);
        if (H_f12c(P0_62a6, 2) < -0x980) {
            H_f12c(P0_62a6, 2) = -0x980;
            a[5]++;
            cam[0x76] = 1;
            H_f12c(a, 0x40) = 0x3C;
            D_800BF9DE = 0x11;
            f_SetTombaAnimationIfChanged(g_Tomba, 0xB9, 2);
        }
        break;
    case 18:
        if (!(g_FrameCounter_u16 & 3)) {
            f_PlaySoundEffect(0x2F, -8, 0);
        }
        WmTick(a);
        if (--H_f12c(a, 0x40) == 0) {
            a[5]++;
            cam[0x76] = 0;
            H_f12c(a, 0x40) = 0x3C;
            f_SetCameraTransform(cam, D_8014A21C);
            H_f12c(cam, 0x3A) = U(a, 0x2E);
            H_f12c(cam, 0x42) = U(a, 0x36);
            H_f12c(cam, 0x3E) = U(a, 0x32) + U(P0_62a6, 2);
            D_800BF9DE = 0x12;
            f_SetTombaAnimationIfChanged(g_Tomba, 2, 2);
        }
        break;
    case 19:
        WmTick(a);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        if (--H_f12c(a, 0x40) == 0) {
            H_f12c(a, 0x40) = 0x20;
            a[5]++;
        }
        break;
    case 20:
        WmTick(a);
        U(P0_62a6, 0xA) += U(P0_62a6, 0x16);
        U(cam, 0x3E) += 0x10;
        if (--H_f12c(a, 0x40) == 0) {
            a[5]++;
            D_800BF9DE = 0x13;
            f_SetCameraTransform(cam, D_8014A234);
        }
        break;
    case 21:
        if (D_800BF9DE >= 0x17) {
            a[4] = 3;
        }
        break;
    }
}

#define CH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define CPART(a, i) (((PartsOwner *)(a))->parts[i])
typedef struct { s16 pad0, pad2, y, pad6, x8, xA, xC, padE; } CollapseT;
extern u8 D_80149F84[];
extern CollapseT D_80149F90[];
/* Animates the final falling structure pieces and advances g_WindmillCutscene from stages 0x11 through 0x15. */
void f_AnimateWindmillCollapseFinale(u8 *a) {
    s16 v[6];
    u8 *e = g_CameraState_u8Array;
    u8 *p;
    s32 i, n, k;
    s16 t;

    switch (a[6]) {
    case 0:
        i = 2;
        if (D_800BF9DE >= 0x15) {
            a[6] = 6;
            break;
        }
        a[6]++;
        for (; i < a[8] - 2; i++) {
            p = CPART(a, i);
            CH(p, 2) = 0xBB8;
        }
        break;
    case 1:
        i = 2;
        if (D_800BF9DE == 0x11) {
            a[6]++;
            for (; i < a[8] - 2; i++) {
                p = CPART(a, i);
                CH(p, 2) = -0xBB8;
                CH(p, 0x12) = 0;
                CH(p, 0x10) = 1;
                CH(p, 0x16) = 0;
                CH(p, 0x14) = 0x40;
            }
            CH(a, 0x40) = 2;
            CH(a, 0x42) = 0;
            a[0x2B] = 0;
            CH(a, 0x60) = 0;
        }
        break;
    case 2:
        i = 2;
        if (D_800BF9DE >= 0x12) {
            for (; i <= CH(a, 0x40); i++) {
                if (i >= a[8] - 2) {
                    break;
                }
                p = CPART(a, D_80149F84[i]);
                CH(p, 2) += CH(p, 0x12);
                CH(p, 0x12) += CH(p, 0x10);
                CH(p, 0xC) += 0x40;
                if (CH(p, 2) > D_80149F90[D_80149F84[i]].y) {
                    CH(p, 2) = D_80149F90[D_80149F84[i]].y;
                }
            }
            if (!(++CH(a, 0x42) & 3)) {
                CH(a, 0x40)++;
            }
            i = 2;
            if (D_800BF9DE == 0x13) {
                a[6]++;
                for (; i < a[8] - 2; i++) {
                    p = CPART(a, i);
                    CH(p, 2) = -0x960;
                    CH(p, 0x12) = 0x10;
                    CH(p, 0x10) = 2;
                    CH(p, 0x16) = 0;
                    CH(p, 0x14) = 0x40;
                    CH(p, 8) = D_80149F90[i].x8;
                    CH(p, 0xA) = D_80149F90[i].xA;
                    CH(p, 0xC) = D_80149F90[i].xC;
                }
                CH(a, 0x40) = 2;
                CH(a, 0x42) = 0;
                a[0x2B] = 0;
                CH(a, 0x60) = 0;
                CH(a, 0x62) = 0x1F;
            }
        }
        break;
    case 3:
        i = 2;
        a[0x2B] = 0;
        if (i <= CH(a, 0x40)) {
            for (; i <= CH(a, 0x40); i++) {
                if (i >= a[8] - 2) {
                    break;
                }
                p = CPART(a, i);
                CH(p, 2) += CH(p, 0x12);
                CH(p, 0x12) += CH(p, 0x10);
                if (CH(p, 2) > D_80149F90[i].y) {
                    CH(p, 2) = D_80149F90[i].y;
                    if (CH(p, 0x16) == 0) {
                        f_PlaySoundEffect(0x85, -0xA, 0x1B);
                        if (i < 6) {
                            {
                                s32 j, ang, x, s, c2;
                                u8 *q;

                                ang = 0x400;
                                for (j = 0; j < 5; j++) {
                                    x = (s16)ang;
                                    s = (rcos(x) * 200) >> 12;
                                    c2 = rsin(x);
                                    ang += 0x199;
                                    v[1] = CH(p, 0x2C) + s;
                                    v[3] = CH(p, 0x30) + 0x5A;
                                    v[5] = CH(p, 0x34) - ((c2 * 300) >> 12);
                                    q = f_SpawnTransientEffectAtFixedPosition(0, v, -0x64);
                                    q[0x28] |= 0x80;
                                }
                            }
                        }
                        CH(p, 0x12) = -0xC;
                        CH(p, 0x10) = 4;
                        CH(p, 0x16)++;
                        a[0x2B] = 1;
                        f_SetTombaAnimation(g_Tomba, 0xB4, 0);
                    }
                }
            }
            for (i = 2; i <= CH(a, 0x40); i++) {
                n = a[8];
                if (i >= n - 2) {
                    break;
                }
                p = CPART(a, i);
                k = CH(p, 0x16);
                if (k == 0) {
                } else if (k == 1) {
                    CH(p, 0xC) += CH(p, 0x14);
                    if ((CH(p, 0x14) -= 0x40) < -0x40) {
                        CH(p, 0x14) = 0x20;
                        CH(p, 0x16)++;
                    }
                    a[0x2B] = 1;
                } else if (k == 2) {
                    CH(p, 0xC) += CH(p, 0x14);
                    if ((CH(p, 0x14) -= 0x20) < -0x20) {
                        if (i < 6) {
                            {
                                s32 j, ang, x, s, c2;
                                u8 *q;

                                ang = 0x400;
                                for (j = 0; j < 5; j++) {
                                    x = (s16)ang;
                                    s = (rcos(x) * 200) >> 12;
                                    c2 = rsin(x);
                                    ang += 0x199;
                                    v[1] = CH(p, 0x2C) + s;
                                    v[3] = CH(p, 0x30) + 0x5A;
                                    v[5] = CH(p, 0x34) - ((c2 * 300) >> 12);
                                    q = f_SpawnTransientEffectAtFixedPosition(0, v, -0x64);
                                    q[0x28] |= 0x80;
                                }
                            }
                        }
                        CH(p, 0x16)++;
                    }
                    a[0x2B] = 1;
                } else {
                    if (i == n - 3) {
                        a[6]++;
                        g_GameState.pad1[0x16D] = 0x14;
                    }
                }
            }
        }
        if (!(++CH(a, 0x42) & CH(a, 0x62))) {
            t = ++CH(a, 0x40);
            if (t >= 8) {
                CH(a, 0x62) = 7;
            } else if (t >= 5) {
                CH(a, 0x62) = 0xF;
            }
        }
        if (a[0x2B] != 0) {
            if (CH(a, 0x60) == 0) {
                e[0x76] = 1;
                CH(a, 0x60) = 1;
            }
            a[0x2B] = 0;
        } else {
            if (e[0x76] != 0) {
                e[0x76] = 3;
            }
            CH(a, 0x60) = 0;
        }
        break;
    case 4:
        CH(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 5:
        if (--CH(a, 0x40) == 0) {
            a[6]++;
            D_800BF9DE = 0x15;
        }
        break;
    case 6:
        break;
    }
}

/* Coordinates an area-0 interior transition actor with the global interior-transition phase. It runs model
 * open/close helpers, delays, sounds 0x17/0x18, and visibility changes for entry, exit, and the two
 * weaponless interiors. */
void f_UpdateA00InteriorTransitionActor(u8 *m, u8 *b)
{
    u8 *g;
    s32 v;
    u8 *h;

    switch (m[5]) {
    case 0:
        {
            register u8 *q __asm__("$4");
            u8 n = m[5];
            q = m;
            q[5] = n + 1;
            H_f12c(b, 0xE) = U(b, 0xA);
            f_InitializeInteriorDoorPartOpenYaw(q);
        }
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            H_f12c(m, 0x40) = 0;
            m[5]++;
        }
        break;
    case 2:
        H_f12c(m, 0x40)++;
        if (H_f12c(m, 0x40) >= 0x19) {
            if (f_CloseMirroredInteriorDoorPart(m) != 0) {
                m[5]++;
            }
        }
        break;
    case 3:
        g = g_SceneState_u8Array;
        if (g[0x10] == 3) {
            m[5]++;
            if (g[0xF] < 2) {
                m[0xD] |= 4;
                PT_cd5f(m, 0xC4)[0x3F] = 0xC8;
            }
        } else if (g[0x10] == 7) {
            g[0x10] = 0;
            m[5] = 6;
            f_PlaySoundEffect(0x17, 0, 0);
        } else if (g[0x10] == 8) {
            g[0x10] = 0;
            m[5] = 9;
            f_PlaySoundEffect(0x17, 0, 0);
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(m) != 0) {
            m[5]++;
        }
        break;
    case 6:
        if (f_OpenInteriorDoorPart(m) != 0) {
            H_f12c(m, 0x40) = 0x18;
            m[5]++;
        }
        break;
    case 7:
        H_f12c(m, 0x40)--;
        if (H_f12c(m, 0x40) == 0) {
            m[5]++;
        }
        break;
    case 9:
        if (f_OpenInteriorDoorPart(m) != 0) {
            m[5]++;
        }
        break;
    case 10:
        h = g_SceneState_u8Array;
        if (h[0x10] == 9) {
            h[0x10] = 0;
            m[5]++;
        }
        break;
    case 8:
    case 11:
        if (f_CloseInteriorDoorPart(m) != 0) {
            m[5] = 3;
            f_PlaySoundEffect(0x18, 0, 0);
        }
        break;
    }
}

typedef struct {
    u8 v[8];
} IeB8;
#define PT_893e(i) (*(u8 **)((a + (i) * 4) + 0xC0))
extern u8 D_8014A1A4[];
extern u8 *g_FileTableEntry18;
extern s16 *D_8014A190[];
extern IeB8 D_80109C70;
extern u8 D_80149EE4[];
/* Shared lifecycle callback for five Kainen/Windmill interior scene effect variants. It allocates
 * table-driven model parts and routes transition, Windmill opening/finale/main-collapse, and linked interior
 * updates. */
void f_HandleA00InteriorSceneEffectActor(u8 *a)
{
    s32 i;
    u8 *base;
    s16 *src;
    u8 **p;
    s32 *tbl;
    u8 *q;
    u16 n;

    switch (a[4]) {
    case 0:
        if ((a[3] == 4 && g_EventWinsWindmill == 0xFF) || (a[8] = D_8014A1A4[a[3] * 2], g_FreeModelPartCount < a[8])) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        base = g_FileTableEntry18;
        a[0xD] = 0;
        a[0xB] = 0;
        src = D_8014A190[a[3]];
        tbl = (s32 *)(base + 4);
        for (i = 0; i < a[8]; i++) {
            PT_893e(i) = f_AllocateActorModelPart();
            H_f12c(PT_893e(i), 6) = *src++;
            H_f12c(PT_893e(i), 0) = *src++;
            H_f12c(PT_893e(i), 2) = *src++;
            H_f12c(PT_893e(i), 4) = *src++;
            H_f12c(PT_893e(i), 8) = *src++;
            H_f12c(PT_893e(i), 0xA) = *src++;
            H_f12c(PT_893e(i), 0xC) = *src++;
            W_d1fb(PT_893e(i), 0x40) = (s32)(base + tbl[*src++]);
        }
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x58) = 0;
        switch (a[3]) {
        case 0:
            H_f12c(a, 0x56) = 0;
            a[0x46] = 1;
            a[0xBF] = 1;
            for (i = 0; i < a[8]; i++) {
                PT_893e(0)[0x3F] = 0;
            }
            break;
        case 1:
            H_f12c(a, 0x56) = 0x820;
            a[0x46] = 1;
            a[0xBF] = 1;
            for (i = 0; i < a[8]; i++) {
                PT_893e(0)[0x3F] = 0;
            }
            break;
        case 2:
            H_f12c(a, 0x56) = -0x600;
            a[0x46] = 1;
            a[0xBF] = 1;
            for (i = 0; i < a[8]; i++) {
                PT_893e(0)[0x3F] = 0;
            }
            break;
        case 3:
            H_f12c(a, 0x56) = -0x600;
            H_f12c(a, 0x42) = 0;
            if (g_EventWinsWindmill == 0xFF) {
                for (i = 0; i < 4; i++) {
                    n = g_FreeModelPartCount;
                    p = D_800E7E74;
                    q = (u8 *)W_d1fb(a + ((i + 8) << 2), 0xC0);
                    g_FreeModelPartCount = n + 1;
                    D_800E7E74 = p - 1;
                    p[-1] = q;
                }
                a[9] -= 4;
                a[8] -= 4;
            }
            break;
        case 4:
            D_1F800218 = a;
            H_f12c(a, 0x56) = -0x600;
            a[0xB] = 3;
            H_f12c(a, 0x60) = 0xD;
            H_f12c(a, 0x62) = 0x34B7;
            H_f12c(a, 0x64) = -0x6FB0;
            H_f12c(a, 0x66) = -0x6FA8;
            H_f12c(a, 0x68) = -0x68B0;
            H_f12c(a, 0x6A) = -0x68A8;
            H_f12c(a, 0x6C) = 0x28;
            H_f12c(a, 0x6E) = 0x28;
            H_f12c(a, 0x70) = 0;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateA00InteriorTransitionActor(a, PT_893e(1));
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 1:
            f_UpdateA00InteriorTransitionActor(a, PT_893e(1));
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 2:
            if (g_TombaY < -0xDDE) {
                a[0xBF] = 0;
            } else {
                a[0xBF] = 1;
            }
            f_UpdateA00InteriorTransitionActor(a, PT_893e(1));
            f_AnimateWindmillCollapseFinale(a);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 3:
            f_AnimateWindmillCollapseOpening(a);
            f_UpdateActorSequentialAxisModelTransforms(a);
            {
                register s32 f __asm__("$2");
                IeB8 v;

f = g_FrameCounter_u16;
 do { v = D_80109C70; } while (0);
 if (!(f & 3)) {
                    LoadImage(&v, D_80149EE4 + H_f12c(a, 0x42) * 0x20);
                    if (++H_f12c(a, 0x42) >= 3) {
                        H_f12c(a, 0x42) = 0;
                    }
                }
            }
            break;
        case 4:
            f_AnimateWindmillCollapseMainSequence(a);
            f_UpdateActorSequentialAxisModelTransforms(a);
            break;
        }
        a[1] = 1;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Spawns a table-selected interior scene-effect child at the supplied position, links it to the parent, and
 * marks it persistent. */
u8 *f_SpawnA00InteriorSceneEffectChild(u8 *a, s32 b, s32 i) {
    u8 *p = f_SpawnTransientEffectAtFixedPosition(D_8014A240[i], b, -0x64);

    if (p != NULL) {
        M2C_FIELD(p, u8 **, 0x10) = a;
        p[0x28] |= 0x80;
        return p;
    }
    return NULL;
}

/* Returns the signed 0x1000-unit horizontal bearing from a point to the active Windmill controller in
 * DAT_1F800218. */
s16 f_GetWindmillControllerBearing(u8 *a) {
    u8 *t = D_1F800218;
    s16 dx = M2C_FIELD(t, s16 *, 0x2E) - M2C_FIELD(a, s16 *, 0x2);
    s16 dz = M2C_FIELD(t, s16 *, 0x36) - M2C_FIELD(a, s16 *, 0xA);

    return ratan2(-dz, dx);
}

/* Plays sound 6 when the actor's local cooldown reaches zero and reloads that cooldown from a rotation-banded
 * lookup; otherwise decrements it once per update. */
void f_UpdateA00RotatingEffectSoundTimer(u8 *a) {
    if (a[0x5F] == 0) {
        f_PlaySoundEffect(6, 4, 0x1E);
        a[0x5F] = D_8014A258[(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x16) >> 6) & 7];
    } else {
        a[0x5F]--;
    }
}

/* Applies the wide positive Kainen's House wobble profile around base angle +0x700, alternating normal and
 * double-speed half cycles according to effect phase. */
void f_UpdateKainenHouseWobbleWide(void *arg0) {
    u8 temp_v1;

    if (M2C_FIELD(arg0, s16 *, 0x50) != 0) {
        temp_v1 = M2C_FIELD(arg0, u8 *, 6);
        switch (temp_v1) {                          /* irregular */
        case 0:
            M2C_FIELD(arg0, u8 *, 6) = 1U;
            M2C_FIELD(arg0, s16 *, 0x4A) = 0;
            M2C_FIELD(arg0, u16 *, 0x5A) = (u16) (M2C_FIELD(arg0, u16 *, 0x56) + 0x700);
            /* fallthrough */
        case 1:
            M2C_FIELD(arg0, u16 *, 0x56) = (u16) (M2C_FIELD(arg0, u16 *, 0x5A) + ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x4A)) << 9) >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + (u16) M2C_FIELD(arg0, s16 *, 0x50)) & 0xFFF);
            break;
        case 2:
            M2C_FIELD(arg0, u16 *, 0x56) = (u16) (M2C_FIELD(arg0, u16 *, 0x5A) + ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x4A)) << 8) >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + (M2C_FIELD(arg0, s16 *, 0x50) * 2)) & 0xFFF);
            break;
        }
        if (M2C_FIELD(arg0, s16 *, 0x4A) == 0) {
            M2C_FIELD(arg0, u8 *, 6) = (u8) ((rand() & 1) + 1);
        }
    }
}

/* Applies the narrow positive Kainen's House wobble profile around base angle +0x300. */
void f_UpdateKainenHouseWobbleNarrow(void *arg0) {
    u8 temp_v1;

    if (M2C_FIELD(arg0, s16 *, 0x50) != 0) {
        temp_v1 = M2C_FIELD(arg0, u8 *, 6);
        switch (temp_v1) {                          /* irregular */
        case 0:
            M2C_FIELD(arg0, u8 *, 6) = 1U;
            M2C_FIELD(arg0, s16 *, 0x4A) = 0;
            M2C_FIELD(arg0, u16 *, 0x5A) = (u16) (M2C_FIELD(arg0, u16 *, 0x56) + 0x300);
            /* fallthrough */
        case 1:
            M2C_FIELD(arg0, u16 *, 0x56) = (u16) (M2C_FIELD(arg0, u16 *, 0x5A) + ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x4A)) << 8) >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + (u16) M2C_FIELD(arg0, s16 *, 0x50)) & 0xFFF);
            break;
        case 2:
            M2C_FIELD(arg0, u16 *, 0x56) = (u16) (M2C_FIELD(arg0, u16 *, 0x5A) + ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x4A)) << 7) >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + (M2C_FIELD(arg0, s16 *, 0x50) * 2)) & 0xFFF);
            break;
        }
        if (M2C_FIELD(arg0, s16 *, 0x4A) == 0) {
            M2C_FIELD(arg0, u8 *, 6) = (u8) ((rand() & 1) + 1);
        }
    }
}

/* Applies the narrow inverted Kainen's House wobble profile around base angle -0x300. */
void f_UpdateKainenHouseWobbleInverted(void *arg0) {
    u8 temp_v1;

    if (M2C_FIELD(arg0, s16 *, 0x50) != 0) {
        temp_v1 = M2C_FIELD(arg0, u8 *, 6);
        switch (temp_v1) {                          /* irregular */
        case 0:
            M2C_FIELD(arg0, u8 *, 6) = 1U;
            M2C_FIELD(arg0, s16 *, 0x4A) = 0;
            M2C_FIELD(arg0, u16 *, 0x5A) = (u16) (M2C_FIELD(arg0, u16 *, 0x56) - 0x300);
            /* fallthrough */
        case 1:
            M2C_FIELD(arg0, u16 *, 0x56) = (u16) (M2C_FIELD(arg0, u16 *, 0x5A) - ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x4A)) << 8) >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + (u16) M2C_FIELD(arg0, s16 *, 0x50)) & 0xFFF);
            break;
        case 2:
            M2C_FIELD(arg0, u16 *, 0x56) = (u16) (M2C_FIELD(arg0, u16 *, 0x5A) - ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x4A)) << 7) >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + (M2C_FIELD(arg0, s16 *, 0x50) * 2)) & 0xFFF);
            break;
        }
        if (M2C_FIELD(arg0, s16 *, 0x4A) == 0) {
            M2C_FIELD(arg0, u8 *, 6) = (u8) ((rand() & 1) + 1);
        }
    }
}

/* Changes oscillation speed for three Kainen's House visual variants as rescue progress crosses 7, 8, and
 * 0x11. */
void f_UpdateKainenHouseWobbleEffect(u8 *a) {
    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0x47] == 0xFF) {
            a[5] = 5;
            H_f12c(a, 0x50) = 0x10;
        } else if (g_GameState.pad1[0x16F] >= 8) {
            a[5] = 3;
            H_f12c(a, 0x50) = 0xC0;
        } else {
            a[5] = 1;
            H_f12c(a, 0x50) = 0x100;
        }
        break;
    case 1:
        if (D_800BF9E0 >= 7) {
            a[5]++;
        }
        break;
    case 2:
        if (H_f12c(a, 0x50) > 0xC0) {
            H_f12c(a, 0x50) -= 0x10;
        } else {
            a[5]++;
        }
        break;
    case 3:
        if (D_800BF9E0 >= 0x11) {
            a[5]++;
        }
        break;
    case 4:
        if (H_f12c(a, 0x50) > 0x10) {
            H_f12c(a, 0x50) -= 8;
        } else {
            a[5]++;
        }
        break;
    case 5:
        break;
    }
    switch (a[3]) {
    case 0:
    case 1:
        f_UpdateKainenHouseWobbleWide(a);
        return;
    case 2:
        f_UpdateKainenHouseWobbleNarrow(a);
        return;
    case 3:
        f_UpdateKainenHouseWobbleInverted(a);
        return;
    }
}

extern s16 D_8014A260[];
extern s16 D_8014A268[];
/* Lifecycle callback for table-selected Kainen-house wobble effect variants. It loads the selected model,
 * installs its initial angle, updates the shared wobble profile, and refreshes the model. */
void f_HandleKainenHouseWobbleEffectActor(u8 *a) {
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_8014A260[a[3]]) == 0) {
            a[4]++;
            M2C_FIELD(a, s16 *, 0x54) = D_8014A268[a[3]];
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateKainenHouseWobbleEffect(a);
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

extern s16 D_1F8000DE;
/* Lifecycle callback for six Gold Fishhook scene-prop variants. It gates them by area and quest progress;
 * variants 0/1 rise, fade, set recovered bits 2/3, and retire after recovery. */
void f_HandleGoldFishhookScenePropActor(u8 *a)
{
    u8 *e = g_Tomba;
    GameState *g;
    u8 v;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, a[3] + 0x48) != 0) {
            break;
        }
        a[0] = 1;
        a[4]++;
        if (a[3] < 2) {
            if (D_800BF9DF != 0) {
                a[4] = 3;
                break;
            }
            a[0xB] = 0;
        } else {
            a[0xB] = 2;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        if (g_TombaZone < 0x16) {
            break;
        }
        if (g_TombaZone == 0x16 && *(s16 *)(e + 0x36) < 0x2A30) {
            break;
        }
        if (D_800BF80D != 0) {
            a[1] = 1;
            break;
        }
        switch (a[3]) {
        case 0:
            switch (a[5]) {
            case 0:
                if (D_800BF9DF & 2) {
                    a[6] = 0;
                    a[5]++;
                }
                if (g_TombaZone < 0x17) {
                    break;
                }
                a[1] = 1;
                break;
            case 1:
                if (a[6] == 0) {
                    *(s16 *)(a + 0x32) += 4;
                    if (*(s16 *)(a + 0x32) >= -0x64E) {
                        a[0x1A] = 0x7F;
                        a[0x19] = 0x7F;
                        a[0x18] = 0x7F;
                        a[0xD] = 2;
                        a[6]++;
                    }
                } else if (a[6] == 1) {
                    v = a[0x18] - 3;
                    a[0x1A] = v;
                    a[0x19] = v;
                    a[0x18] = v;
                    if ((s8)v <= 0) {
                        if (a[3] == 0) {
                            g_GameState.pad1[0x16E] |= 4;
                        } else {
                            g_GameState.pad1[0x16E] |= 8;
                        }
                        a[0x1A] = 0;
                        a[0x19] = 0;
                        a[0x18] = 0;
                        a[4] = 3;
                    }
                }
                a[1] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
                break;
            }
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (D_800BF9DF & 2) {
                    a[6] = 0;
                    a[5]++;
                }
                if (g_TombaZone < 0x1C || D_1F8000DE < 0x3F8C) {
                    break;
                }
                a[1] = 1;
                break;
            case 1:
                switch (a[6]) {
                case 0:
                    *(s16 *)(a + 0x32) += 4;
                    if (*(s16 *)(a + 0x32) >= -0x64E) {
                        a[0x1A] = 0x7F;
                        a[0x19] = 0x7F;
                        a[0x18] = 0x7F;
                        a[0xD] = 2;
                        a[6]++;
                    }
                    break;
                case 1:
                    v = a[0x18] - 3;
                    a[0x1A] = v;
                    a[0x19] = v;
                    a[0x18] = v;
                    if ((s8)v <= 0) {
                        if (a[3] == 0) {
                            g_GameState.pad1[0x16E] |= 4;
                        } else {
                            g_GameState.pad1[0x16E] |= 8;
                        }
                        a[0x1A] = 0;
                        a[0x19] = 0;
                        a[0x18] = 0;
                        a[4] = 3;
                    }
                    break;
                }
                a[1] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
                break;
            }
            break;
        case 2:
        case 3:
            if (D_800BF9DF != 0 || g_TombaZone >= 0x1F) {
                a[1] = 1;
            }
            break;
        case 4:
            if (D_800BF9DF != 0 || g_TombaZone >= 0x20) {
                a[1] = 1;
            }
            break;
        case 5:
            g = &g_GameState;
            if (g->pad1[0x144] == 3 || g->pad1[0x16E] != 0 || (u32)(g_TombaZone - 0x1E) >= 2) {
                a[1] = 1;
            }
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

/* Raises one Gold Fishhook scene prop to its display height, fades its RGB channels to zero, sets recovery
 * progress bit 2 or 3 from the variant, and retires the prop. */
void f_FadeGoldFishhookSceneProp(u8 *a) {
    s8 v;

    switch (a[6]) {
    case 0:
        if ((F16(a, 0x32) += 4) >= -0x64E) {
            a[0x1A] = 0x7F;
            a[0x19] = 0x7F;
            a[0x18] = 0x7F;
            a[0xD] = 2;
            a[6]++;
        }
        break;
    case 1:
        v = a[0x18] - 3;
        a[0x1A] = v;
        a[0x19] = v;
        a[0x18] = v;
        if (v <= 0) {
            if (a[3] == 0) {
                g_GameState.pad1[0x16E] |= 4;
            } else {
                g_GameState.pad1[0x16E] |= 8;
            }
            a[0x1A] = 0;
            a[0x19] = 0;
            a[0x18] = 0;
            a[4] = 3;
        }
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

/* tools/dispatch.py draft of f_HandleTownQuestRewardVisualActor (a00, 0x430 bytes): 4 inlined bodies
 * register maps (body -> here): 
 *   f_InitializeTownQuestRewardVisualModel_inl (a00:f_InitializeTownQuestRewardVisualModel, cover 1.00, regs 1.00): same registers
 *   inl_8012DE34 (a00:f_UpdateNetBridgeRewardVisualActor, cover 1.00, regs 1.00): s0->s1, s1->s0
 *   inl_8012DF50 (a00:f_UpdateLinkedTownQuestRewardVisualActor, cover 1.00, regs 1.00): same registers
 *   inl_8012E1E4 (a00:f_UpdateMermaidScaleRewardVisualActor, cover 1.00, regs 1.00): same registers
 * notes:
 *   f_InitializeTownQuestRewardVisualModel_inl: code inside the copy is also reached from outside (.L8012DB08 8012DB08: a tail gcc cross-jumped, or a case entering it): that path is missing from the draft; write it out in full (gcc merges the identical tails again), from tools/decomp.py's draft
 *   f_InitializeTownQuestRewardVisualModel_inl: replaces 8012DABC-8012DB2C
 *   inl_8012DE34: replaces 8012DB60-8012DC0C
 *   inl_8012DF50: replaces 8012DC20-8012DC9C
 *   inl_8012E1E4: code inside the copy is also reached from outside (.L8012DDE8 8012DDE8, .L8012DDFC 8012DDFC: a tail gcc cross-jumped, or a case entering it): that path is missing from the draft; write it out in full (gcc merges the identical tails again), from tools/decomp.py's draft
 *   inl_8012E1E4: replaces 8012DD4C-8012DE14
 * next: fix the draft's types and the helper calls' arguments, then
 *   python3 -I tools/ccheck.py THIS.c --prog a00 --func f_HandleTownQuestRewardVisualActor --sbs
 *   python3 -I tools/install_c.py THIS.c --prog a00 */

extern u8 g_Tomba[];
/* f_InitializeTownQuestRewardVisualModel, inlined */
static inline void f_InitializeTownQuestRewardVisualModel_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x4F) == 0) {
        switch (a[3]) {
        case 3:
            M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x8) = 0xB6;
            break;
        case 4:
            M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x8) = -0xB6;
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
    }
}
/* f_UpdateNetBridgeRewardVisualActor, inlined */
static inline void inl_8012DE34(u8 *a) {
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (D_800BF9DD == 9) {
            a[5] = 1;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xF);
            M2C_FIELD(a, s16 *, 0x60) = 0x40;
            M2C_FIELD(a, s16 *, 0x62) = 0;
            M2C_FIELD(a, s16 *, 0x64) = -0x20;
        }
        break;
    case 1:
        f_PositionActorFromModelParts(a, 2, M2C_FIELD(g, s32 *, 0xDC), M2C_FIELD(g, s32 *, 0xD0), a + 0x60);
        a[1] = 1;
        if (D_800BF9DD == 0xB) {
            a[4] = 3;
        }
        break;
    }
}
/* f_UpdateLinkedTownQuestRewardVisualActor, inlined */
static inline void inl_8012DF50(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014C808, 2);
        M2C_FIELD(a, s16 *, 0x60) = 0x20;
        M2C_FIELD(a, s16 *, 0x62) = 0x10;
        M2C_FIELD(a, s16 *, 0x64) = 0;
    case 1:
        f_PositionActorFromModelParts(a, 1, M2C_FIELD(p, void **, 0xDC), 0, a + 0x60);
        a[1] = p[1];
        break;
    }
}
/* f_UpdateMermaidScaleRewardVisualActor, inlined */
static inline void inl_8012E1E4(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014C808, 0xE);
        M2C_FIELD(a, s16 *, 0x60) = -0xC8;
        M2C_FIELD(a, s16 *, 0x62) = 0x30;
        M2C_FIELD(a, s16 *, 0x64) = 0;
    case 1:
        f_PositionActorFromModelParts(a, 2, 0, M2C_FIELD(p, s32 *, 0xD0), a + 0x60);
        a[1] = p[1];
        if (D_800BF9B5 == 6) {
            f_AddItemWithMessage(0x23, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
        }
        break;
    }
}
/* Shared town quest visual/reward callback. Variant 0 follows Net Bridge stages 9 through 11; variant 2
 * grants Red Key 0x1D; variants 6/7 grant Bird Clothes 0x0E and Mermaid Scale 0x23 at Stuck Fishhook stages
 * 5/6. */
void f_HandleTownQuestRewardVisualActor(u8 *a)
{
    u8 *p;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
        case 1:
        case 2:
        case 6:
        case 7:
            a[0xB] = 0x10;
            a[0xD] = 0;
            M2C_FIELD(a, s16 *, 0x5C) = 0;
            M2C_FIELD(a, s16 *, 0x5A) = 0;
            a[0x47] = 0;
            M2C_FIELD(a, s16 *, 0x60) = 0;
            a[8] = 0xF0;
            break;
        case 3:
        case 4:
            f_InitializeTownQuestRewardVisualModel_inl(a);
            break;
        case 5:
            if (f_InitializeSinglePartActorModel(a, 0xC, 7) == 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            inl_8012DE34(a);
            break;
        case 1:
            func_8018C574(a);
            break;
        case 2:
            inl_8012DF50(a);
            break;
        case 3:
        case 4:
        case 5:
            f_TestAndQueueActorForRender(a);
            break;
        case 6:
            p = M2C_FIELD(a, u8 **, 0x10);
            switch (a[5]) {
            case 0:
                a[5]++;
                M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
                f_StartActorTimedFrameSequence(a, D_8014C808, 0x11);
                M2C_FIELD(a, s16 *, 0x60) = -0xC8;
                M2C_FIELD(a, s16 *, 0x62) = 0x20;
                M2C_FIELD(a, s16 *, 0x64) = 0;
            case 1:
                f_PositionActorFromModelParts(a, 2, 0, M2C_FIELD(p, s32 *, 0xD0), a + 0x60);
                a[1] = p[1];
                if (D_800BF9B5 == 5) {
                    f_AddItemWithMessage(0xE, 1);
                    f_DespawnGrabbedItem(a);
                    a[4] = 3;
                }
                break;
            }
            break;
        case 7:
            inl_8012E1E4(a);
            break;
        }
        break;
    case 2:
        if (a[3] == 2) {
            f_AddItemWithMessage(0x1D, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Displays the Net Bridge reward visual from cutscene stage 9 through stage 10 using model 0x0F, then retires
 * it at stage 11. */
void f_UpdateNetBridgeRewardVisualActor(u8 *a) {
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (D_800BF9DD == 9) {
            a[5] = 1;
            M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xF);
            M2C_FIELD(a, s16 *, 0x60) = 0x40;
            M2C_FIELD(a, s16 *, 0x62) = 0;
            M2C_FIELD(a, s16 *, 0x64) = -0x20;
        }
        break;
    case 1:
        f_PositionActorFromModelParts(a, 2, M2C_FIELD(g, s32 *, 0xDC), M2C_FIELD(g, s32 *, 0xD0), a + 0x60);
        a[1] = 1;
        if (D_800BF9DD == 0xB) {
            a[4] = 3;
        }
        break;
    }
}

/* Spawns town quest reward-visual variant 2, whose completion path grants Red Key item 0x1D. */
u8 *f_SpawnRedKeyRewardVisualActor(s32 a) {
    u8 *p = f_AllocateActor(a, 128, 3, 16);

    if (p == NULL) {
        return NULL;
    }
    p[0x3] = 2;
    M2C_FIELD(p, void **, 0x1C) = f_HandleTownQuestRewardVisualActor;
    return p;
}

/* Initializes town reward visual model 2, attaches it to a linked actor's model part, and mirrors the linked
 * actor's active state. */
void f_UpdateLinkedTownQuestRewardVisualActor(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014C808, 2);
        M2C_FIELD(a, s16 *, 0x60) = 0x20;
        M2C_FIELD(a, s16 *, 0x62) = 0x10;
        M2C_FIELD(a, s16 *, 0x64) = 0;
    case 1:
        f_PositionActorFromModelParts(a, 1, M2C_FIELD(p, void **, 0xDC), 0, a + 0x60);
        a[1] = p[1];
        break;
    }
}

/* Native Red Key grant boundary. It grants item 0x1D with the standard acquired message, despawns the held
 * reward, and retires the visual actor. */
void f_GrantRedKeyReward(void *arg0) {
    f_AddItemWithMessage(0x1D, 1);
    f_DespawnGrabbedItem(arg0);
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_8012E034(void *arg0)
{
  int new_var;
  *((s8 *) (((signed char *) arg0) + 0xB)) = 0x10;
  *((s8 *) (((signed char *) arg0) + 0xD)) = 0;
  *((s16 *) (((signed char *) arg0) + 0x5C)) = 0;
  *((s16 *) (((signed char *) arg0) + 0x5A)) = 0;
  *((s8 *) (((signed char *) arg0) + 0x47)) = 0;
  *((s16 *) (((signed char *) arg0) + 0x60)) = 0;
  new_var = 0xF0;
  *((s8 *) (((signed char *) arg0) + 8)) = new_var;
}

/* Loads town quest reward model 0x4F, applies variant-specific part rotation for visual variants 3/4, and
 * refreshes the model. */
void f_InitializeTownQuestRewardVisualModel(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x4F) == 0) {
        switch (a[3]) {
        case 3:
            M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x8) = 0xB6;
            break;
        case 4:
            M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x8) = -0xB6;
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* Loads and refreshes town quest reward visual model 7. */
void f_InitializeTownQuestRewardVisualModel7(void *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 7) == 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* Displays Bird Clothes reward model 0x11 on the linked actor. At Stuck Fishhook progress stage 5 it grants
 * item 0x0E with message, despawns the held reward, and retires the actor. */
void f_UpdateBirdClothesRewardVisualActor(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014C808, 0x11);
        M2C_FIELD(a, s16 *, 0x60) = -0xC8;
        M2C_FIELD(a, s16 *, 0x62) = 0x20;
        M2C_FIELD(a, s16 *, 0x64) = 0;
    case 1:
        f_PositionActorFromModelParts(a, 2, 0, M2C_FIELD(p, s32 *, 0xD0), a + 0x60);
        a[1] = p[1];
        if (D_800BF9B5 == 5) {
            f_AddItemWithMessage(0xE, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
        }
        break;
    }
}

/* Displays Mermaid Scale reward model 0x0E on the linked actor. At Stuck Fishhook progress stage 6 it grants
 * item 0x23 with message, despawns the held reward, and retires the actor. */
void f_UpdateMermaidScaleRewardVisualActor(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014C808, 0xE);
        M2C_FIELD(a, s16 *, 0x60) = -0xC8;
        M2C_FIELD(a, s16 *, 0x62) = 0x30;
        M2C_FIELD(a, s16 *, 0x64) = 0;
    case 1:
        f_PositionActorFromModelParts(a, 2, 0, M2C_FIELD(p, s32 *, 0xD0), a + 0x60);
        a[1] = p[1];
        if (D_800BF9B5 == 6) {
            f_AddItemWithMessage(0x23, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
        }
        break;
    }
}

void f_HandleContactParticleActor();
/* Runs a short contact-particle emitter. It initializes collision motion, emits one randomized particle per
 * interval until its configured count expires, then returns to its waiting phase. */
void f_UpdateContactParticleEmitter(u8 *a)
{
    s32 one;
    s16 *pos;
    s16 *vel;
    s32 r;

    one = 1;
    switch (a[5]) {
    case 0:
        a[0x2A] = 3;
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        a[5]++;
        break;
    case 1:
        if (H_f12c(a, 0x40) <= 0) {
            a[0x5E] = 2;
            a[5] = 0;
            a[6] = 0;
            break;
        }
        a[5] = 2;
        H_f12c(a, 0x40)--;
        H_f12c(a, 0x42) = (rand() & 7) + 1;
        pos = g_ScratchVectorA;
        pos[0] = U(a, 0x2E);
        pos[1] = U(a, 0x32);
        pos[2] = U(a, 0x36);
        vel = g_ScratchVectorB;
        vel[0] = U(a, 0x48);
        vel[2] = U(a, 0x4C);
        a = f_AllocateActor(a, 0, 3, 0x11);
        if (a != 0) {
            W_d1fb(a, 0x1C) = (s32)f_HandleContactParticleActor;
            r = rand();
            a[0x5E] = one;
            H_f12c(a, 0x2E) = pos[0];
            r &= 0xF0;
            H_f12c(a, 0x32) = pos[1] - r;
            H_f12c(a, 0x36) = pos[2] + r;
            H_f12c(a, 0x48) = vel[0];
            H_f12c(a, 0x4C) = vel[2];
        }
        break;
    case 2:
        if (--H_f12c(a, 0x42) == 0) {
            a[5] = one;
        }
        break;
    }
}

/* Shared lifecycle callback for contact-particle emitters and particles. Subtype 0 initializes an emitter;
 * subtypes 1/2 initialize an individual particle and all active subtypes use the common particle-motion
 * update. */
void f_HandleContactParticleActor(u8 *a) {
    switch (a[4]) {
    case 0:
        switch (a[0x5E]) {
        case 0:
            f_UpdateContactParticleEmitter(a);
            break;
        case 1:
        case 2:
            f_InitializeContactParticle(a);
            break;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_UpdateContactParticleMotion(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_HandleContactParticleActor();
/* Spawns subtype 0 at the supplied three-short origin. Its emission count is intensity divided by 16 plus 2. */
u8 *f_SpawnContactParticleEmitter(u8 *a, s32 b, s16 *c) {
    u8 *p = f_AllocateActor(a, 0, 3, 0x11);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleContactParticleActor;
        p[3] = 0;
        p[0x5E] = 0;
        M2C_FIELD(p, s16 *, 0x40) = ((s16)b >> 4) + 2;
        M2C_FIELD(p, s16 *, 0x2E) = c[0];
        M2C_FIELD(p, s16 *, 0x32) = c[1];
        M2C_FIELD(p, s16 *, 0x36) = c[2];
    }
    return p;
}

/* Spawns contact-particle variant 1 at the supplied position with a randomized vertical/depth offset and
 * copies horizontal/depth velocity from the supplied vector. */
u8 *f_SpawnDirectionalContactParticle(u8 *a, s16 *b, s16 *c) {
    u8 *p = f_AllocateActor(a, 0, 3, 0x11);
    s32 r;

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleContactParticleActor;
        r = rand() & 0xF0;
        p[0x5E] = 1;
        M2C_FIELD(p, s16 *, 0x2E) = b[0];
        M2C_FIELD(p, s16 *, 0x32) = b[1] - r;
        M2C_FIELD(p, s16 *, 0x36) = b[2] + r;
        M2C_FIELD(p, s16 *, 0x48) = c[0];
        M2C_FIELD(p, s16 *, 0x4C) = c[2];
    }
    return p;
}

/* Initializes an individual contact particle with a random model variant, 90-frame lifetime, shared rendering
 * resource, and randomized motion. */
void f_InitializeContactParticle(u8 *a) {
    s32 r = rand() & 3;
    a[0x3] = r;

    a[0xB] = 0x12;
    a[0x8] = 0xC4;
    M2C_FIELD(a, s16 *, 0x40) = 0x5A;
    a[0xD] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x60) = 1;
    a[0x4]++;
    f_RandomizeContactParticleMotion(a);
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8014C808, r + 0x12);
}

/* Advances particle lifetime, position, spin, and fixed-point horizontal motion. It retires inactive
 * particles and re-randomizes motion when vertical velocity crosses its configured threshold. */
void f_UpdateContactParticleMotion(u8 *a) {
    s16 s;
    s16 c;
    s32 m;
    s32 d;
    s16 e;

    c = --M2C_FIELD(a, s16 *, 0x40);
    if (a[1] == 0 || c <= 0) {
        if (a[0x5E] == 2) {
            M2C_FIELD(a, u8 **, 0x10)[0x5E] = 0;
        }
        a[4] = 3;
        return;
    }
    s = M2C_FIELD(a, s16 *, 0x44);
    m = s * M2C_FIELD(a, s16 *, 0x48);
    e = M2C_FIELD(a, s16 *, 0x4E);
    d = M2C_FIELD(a, s16 *, 0x4A) >> 8;
    M2C_FIELD(a, s16 *, 0x32) += d;
    M2C_FIELD(a, s16 *, 0x54) += e;
    M2C_FIELD(a, s32 *, 0x2C) += m;
    M2C_FIELD(a, s32 *, 0x34) += s * M2C_FIELD(a, s16 *, 0x4C);
    if ((s16)f_AdvanceContactParticleVerticalVelocity(a)) {
        f_RandomizeContactParticleMotion(a);
    }
}

/* Selects randomized horizontal direction, optional spin, vertical velocity, acceleration, and reset
 * threshold for one particle. */
void f_RandomizeContactParticleMotion(u8 *a) {
    s16 r = rand();

    if (r & 1) {
        M2C_FIELD(a, s16 *, 0x44) = 0x800;
    } else {
        M2C_FIELD(a, s16 *, 0x44) = -0x800;
    }
    if (r & 2) {
        M2C_FIELD(a, s16 *, 0x4E) = 0x180;
    } else {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
    }
    M2C_FIELD(a, s16 *, 0x4A) = (r & 0x700) + 0x1000;
    M2C_FIELD(a, s16 *, 0x50) = (r & 0x30) - 0x100;
    M2C_FIELD(a, s16 *, 0x60) = -0x400 - (r & 0x70);
    M2C_FIELD(a, s16 *, 0x44) += r & 0x300;
}

/* Adds vertical acceleration to the particle velocity and returns nonzero once the result reaches or passes
 * its reset threshold. */
s32 f_AdvanceContactParticleVerticalVelocity(void *arg0) {
    u16 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u16 *, 0x4A) + M2C_FIELD(arg0, u16 *, 0x50);
    M2C_FIELD(arg0, u16 *, 0x4A) = temp_v1;
    return M2C_FIELD(arg0, s16 *, 0x60) >= (s16) temp_v1;
}

typedef struct { u8 pad[0xC0]; u8 *s[8]; } AB;
#define SK(k) (((AB *)a)->s[k])
extern s32 g_ScratchMatrix0_s32Array[];
extern s32 g_ScratchMatrix1_u8Array[];
/* Rebuilds world transforms for every child record owned by the town barrel controller, including
 * parent-relative barrel and seesaw rotations. */
void f_UpdateTownBarrelChildTransforms(u8 *a)
{
    s32 i;
    s16 k;
    u8 *o;
    u8 *p;
    s32 *m;
    s32 *n;

    RotMatrix_gte(a + 0x54, a + 0x98);
    for (i = 0; i < a[8]; i++) {
        o = SL(i);
        k = U(o, 6);
        do {
            n = g_ScratchMatrix0_s32Array;
        } while (0);
        m = g_ScratchMatrix1_u8Array;
        __asm__ volatile("");
        if (H_f12c(o, 6) == -1) {
            RotMatrix_gte(o + 8, n);
            MulMatrix0(a + 0x98, n, SL(i) + 0x18);
            ApplyRotMatrix(SL(i), SL(i) + 0x2C);
            W_d1fb(SL(i), 0x2C) += H_f12c(a, 0x2E);
            W_d1fb(SL(i), 0x30) += H_f12c(a, 0x32);
            W_d1fb(SL(i), 0x34) += H_f12c(a, 0x36);
        } else {
            if (i == 2 || (i == 3 && (U(a, 0x60) & 2))) {
                RotMatrix_gte(o + 8, g_ScratchMatrix0_s32Array);
                f_SetIdentityMatrix(m);
                if (U(a, 0x60) & 1) {
                    p = SL(1);
                } else {
                    p = SL(0);
                }
                do {
                    RotMatrixZ(H_f12c(p, 0xC), m);
                    RotMatrixY(H_f12c(a, 0x56), m);
                    MulMatrix0(m, g_ScratchMatrix0_s32Array, SL(i) + 0x18);
                } while (0);
                ApplyMatrix(SK(k) + 0x18, SL(i), SL(i) + 0x2C);
            } else {
                if (U(a, 0x60) & 1) {
                    f_SetIdentityMatrix(n);
                    RotMatrixZYX(SL(i) + 8, n);
                } else {
                    RotMatrix_gte(SL(i) + 8, g_ScratchMatrix0_s32Array);
                }
                MulMatrix0(SK(k) + 0x18, g_ScratchMatrix0_s32Array, SL(i) + 0x18);
                ApplyRotMatrix(SL(i), SL(i) + 0x2C);
            }
            W_d1fb(SL(i), 0x2C) += W_d1fb(SK(k), 0x2C);
            W_d1fb(SL(i), 0x30) += W_d1fb(SK(k), 0x30);
            W_d1fb(SL(i), 0x34) += W_d1fb(SK(k), 0x34);
        }
    }
}

extern u8 D_800BF9D2;
u8 *f_SpawnLinkedTownCreatureActor(u8 *a, void *b);
void f_HandleTownBarrelSeesawController(u8 *a)
{
    u16 f;

    switch (a[4]) {
    case 0:
        f_InitializeTownBarrelSeesawController(a);
        break;
    case 1:
        if (f_IsBarrelSeesawActiveInArea(a) != 0) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        }
        switch (a[5]) {
        case 0:
            f_UpdateBarrelSeesawIdle(a);
            break;
        case 1:
            if (g_ScriptedInteractionMode == 0) {
                f_UpdateBarrelSeesawRide(a);
            }
            break;
        case 2:
            f_RotateSelectedTownBarrel(a);
            break;
        case 3:
            f_RecenterBarrelSeesaw(a);
            break;
        case 4:
            f_BeginScriptedBarrelRotation(a);
            break;
        case 5:
            func_8018C820(a);
            break;
        }
        f_TriggerBarrelLinkedSegments(a);
        f_UpdateBarrelLinkedSegmentSequences(a);
        if (D_800BF9D2 == 0) {
            if (!(M2C_FIELD(a, u16 *, 0x78) & 1)) {
                M2C_FIELD(a, u16 *, 0x78) = 5;
                a[5] = 4;
                a[6] = 0;
            }
        } else if (D_800BF9D2 == 0xFF) {
            if (!(M2C_FIELD(a, u16 *, 0x78) & 1)) {
                M2C_FIELD(a, s16 *, 0x78) = -0x7FFB;
                a[5] = 4;
                a[6] = 0;
            }
        } else {
            f = M2C_FIELD(a, u16 *, 0x78);
            if (f & 1) {
                if (f & 0x8000) {
                    M2C_FIELD(a, s16 *, 0x78) = -0x7FFE;
                } else {
                    M2C_FIELD(a, u16 *, 0x78) = 2;
                }
                if (M2C_FIELD(a, s16 *, 0x48) > 0) {
                    M2C_FIELD(a, s16 *, 0x4E) = -0x80;
                } else if (M2C_FIELD(a, s16 *, 0x48) < 0) {
                    M2C_FIELD(a, s16 *, 0x4E) = 0x80;
                }
            }
        }
        if (a[3] == 0) {
            f_SpawnLinkedTownCreatureActor(a, M2C_FIELD(a, u8 **, 0xC8));
        }
        if (a[1] != 0) {
            f_UpdateTownBarrelChildTransforms(a);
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

typedef struct { s16 a, b, c, d, e; } SeesawRow;
#define B(p, o) (*(u8 *)((u8 *)(p) + (o)))
#define PT(p, i) (((AreaPartsOwner *)(p))->parts[i])
extern u8 D_8014A334[];
extern u16 D_8014A340[];
extern SeesawRow D_8014A274[];
extern SeesawRow D_8014A2EC[];
extern u8 *g_FileTableEntry21;
u8 *f_AllocateActorModelPart();
/* Allocates and configures the barrel/seesaw child records from the controller variant table, restores
 * persistent barrel angles, and initializes nearby linked town actors. */
void f_InitializeTownBarrelSeesawController(u8 *a)
{
    s32 i;
    s32 j;
    s32 *tbl;
    u8 *base;
    u8 *q;
    u16 f;
    s32 r;

    for (i = 0; i < 5; i++) {
        U(a, 0x60 + i * 2) = D_8014A340[D_8014A334[a[3]] * 5 + i];
    }
    if (a[3] != 0) {
        H_f12c(a, 0x70) = 0;
    } else {
        H_f12c(a, 0x70) = -0xAA;
    }
    a[0] = 1;
    a[4]++;
    base = g_FileTableEntry21;
    r = 4; a[0xD] = r;
    a[0xB] = 0;
    a[9] = 0;
tbl = (s32 *)(base + r);
    switch (U(a, 0x60) & 1) {
    case 1:
        if (U(a, 0x60) & 2) {
            a[8] = 0xC;
        } else {
            a[8] = 7;
        }
        for (i = j = 0; i < a[8]; i++, j++, a[9]++) {
            q = f_AllocateActorModelPart();
            if (q == NULL) {
                a[4] = 3;
                return;
            }
            if (!(U(a, 0x60) & 2) && i == 3) {
                j++;
            }
            PT(a, i) = q;
            H_f12c(q, 6) = D_8014A274[j].a;
            H_f12c(PT(a, i), 0) = D_8014A274[j].b;
            H_f12c(PT(a, i), 2) = D_8014A274[j].c;
            H_f12c(PT(a, i), 4) = D_8014A274[j].d;
            H_f12c(PT(a, i), 8) = 0;
            H_f12c(PT(a, i), 0xA) = 0;
            H_f12c(PT(a, i), 0xC) = 0;
            B(PT(a, i), 0x3E) = 0;
            B(PT(a, i), 0x3F) = 0;
            switch (j) {
            case 0:
                W_d1fb(PT(a, i), 0x40) = (s32)(base + (&tbl[D_8014A274[j].e])[a[0x60] >> 4]);
                break;
            case 1:
                W_d1fb(PT(a, i), 0x40) = (s32)(base + (&tbl[D_8014A274[j].e])[(U(a, 0x60) & 0xF00) >> 8]);
                break;
            case 3:
                H_f12c(PT(a, i), 0xA) = 0x800;
            case 2:
                B(PT(a, i), 0x3F) = 3;
                W_d1fb(PT(a, i), 0x40) = (s32)(base + (&tbl[D_8014A274[j].e])[(U(a, 0x60) & 4) >> 2]);
                break;
            default:
                W_d1fb(PT(a, i), 0x40) = (s32)(base + tbl[D_8014A274[j].e]);
                break;
            }
        }
        break;
    case 0:
        if (U(a, 0x60) & 4) {
            a[8] = 7;
        } else {
            a[8] = 3;
        }
        for (i = 0; i < a[8]; i++, a[9]++) {
            q = f_AllocateActorModelPart();
            if (q == NULL) {
                a[4] = 3;
                return;
            }
            PT(a, i) = q;
            H_f12c(q, 6) = D_8014A2EC[i].a;
            H_f12c(PT(a, i), 0) = D_8014A2EC[i].b;
            H_f12c(PT(a, i), 2) = D_8014A2EC[i].c;
            H_f12c(PT(a, i), 4) = D_8014A2EC[i].d;
            H_f12c(PT(a, i), 8) = 0;
            H_f12c(PT(a, i), 0xA) = 0;
            H_f12c(PT(a, i), 0xC) = 0;
            B(PT(a, i), 0x3E) = 0;
            B(PT(a, i), 0x3F) = 0;
            switch (i) {
            case 0:
                W_d1fb(PT(a, i), 0x40) = (s32)(base + (&tbl[D_8014A2EC[i].e])[a[0x60] >> 4]);
                break;
            case 1:
                W_d1fb(PT(a, i), 0x40) = (s32)(base + (&tbl[D_8014A2EC[i].e])[(U(a, 0x60) & 0xF00) >> 8]);
                break;
            case 2:
                B(PT(a, i), 0x3F) = 3;
                W_d1fb(PT(a, i), 0x40) = (s32)(base + (&tbl[D_8014A2EC[i].e])[(U(a, 0x60) & 4) >> 2]);
                break;
            default:
                W_d1fb(PT(a, i), 0x40) = (s32)(base + tbl[D_8014A2EC[i].e]);
                break;
            }
        }
        break;
    }
    f = U(a, 0x60);
    H_f12c(a, 0x80) = 0x64;
    H_f12c(a, 0x82) = 0xC8;
    H_f12c(a, 0x84) = 0x7D;
    H_f12c(a, 0x86) = 0xFA;
    if (f & 8) {
        if (f & 1) {
            H_f12c(PT(a, 1), 0xC) = 0xAA;
        } else {
            H_f12c(PT(a, 0), 0xC) = 0xAA;
        }
    }
    H_f12c(a, 0x6A) = 0x2DF;
    switch (a[3]) {
    case 0:
        H_f12c(a, 0x6A) = 0x320;
        H_f12c(PT(a, 2), 4) = -0x320;
        H_f12c(PT(a, 3), 4) = H_f12c(a, 0x6A);
        H_f12c(PT(a, 1), 0xA) = H_f12c(a, 0x70);
        H_f12c(PT(a, 1), 8) = 0xF0;
        break;
    case 3:
        H_f12c(PT(a, 1), 8) = -0xC0;
        break;
    case 0xB:
        H_f12c(a, 0x6A) = 0x2DE;
        H_f12c(PT(a, 2), 4) = -0x2DE;
        H_f12c(PT(a, 1), 8) = 0;
        break;
    default:
        H_f12c(PT(a, 1), 8) = H_f12c(a, 0x64);
        break;
    }
    U(PT(a, 1), 8) &= 0xFFF;
    f_RestoreTownBarrelOrientations(a);
    f_UpdateBarrelSeesawSupportHeight(a);
    f_UpdateTownBarrelChildTransforms(a);
    H_f12c(a, 0x6E) = 0;
    H_f12c(a, 0x72) = 0;
    H_f12c(a, 0x76) = 0;
    H_f12c(a, 0x7A) = 0;
    f_SpawnAquaticPlantActors(a);
    if (a[3] < 3) {
        f_SpawnSegmentedTownActor(a);
        if (a[3] < 2) {
            r = f_EnsureCarriedChickActor(a);
            H_f12c(a, 0x7A) = r;
            i = r & 3;
            if (i != 0) {
                H_f12c(a, 0x7A) = r << 4;
                B(PT(a, i), 0x3E) |= 3;
            }
        }
        f_HideCollectedBarrelLinkedPickups(a);
    }
    if (a[3] == 0) {
        f_SpawnAreaIndexedPersistentPickupOnce(a, 0);
    } else if (a[3] == 1) {
        f_SpawnAreaIndexedPersistentPickupOnce(a, 6);
    }
    if (g_IntroCutscene == 2 && a[3] == 0) {
        a[5] = 5;
    }
    a[0x29] = 0;
    a[0x2B] = 0;
}

s32 f_HandleBarrelSeesawContact(AreaPartsOwner *a);
/* Updates the barrel seesaw while idle, eases one visual component toward the configured rest angle, and
 * enters riding motion when contact is accepted. */
void f_UpdateBarrelSeesawIdle(AreaPartsOwner *a)
{
    u16 h;
    s16 k;
    s16 t;
    u8 *p;

    if (a->pad[6] == 0) {
        f_UpdateBarrelSeesawSupportHeight();
        a->pad[6]++;
    }
    if (U(a, 0x7A) & 2) {
        return;
    }
    if ((U(a, 0x60) & 0xF0) != 0x40) {
    if (f_EvaluateBarrelSeesawContact(a, 1) != 0) {
        a->pad[5] = 1;
        a->pad[6] = 0;
    } else if (a->pad[3] == 2) {
        h = U(a, 0x64);
        if (H_f12c(a, 0x54) != (h & 0xFFF)) {
            p = a->parts[1];
            t = U(p, 8) - 4;
            k = t;
            if (t > 0x800) {
                k = t | 0xF000;
            }
            if (k <= (s16)h) {
                k = h;
            }
            H_f12c(p, 8) = k & 0xFFF;
        }
    }
    } else if (U(a, 0x78) & 2) {
        H_f12c(a, 0x78) = 0;
    }
    f_HandleBarrelSeesawContact(a);
}

extern u8 D_800E7EE1;
extern u8 D_800E7FC5;
extern s32 D_8014A270;
s32 f_EvaluateBarrelSeesawContact(u8 *a, s32 m);
void f_ApplyBarrelSeesawContactImpulse(u8 *a);
/* Main barrel-seesaw riding physics. Applies Tomba contact impulse, angular acceleration and limits, endpoint
 * bounce, sound, and Tomba position correction from the rotating support. */
void f_UpdateBarrelSeesawRide(AreaPartsOwner *a)
{
    s16 base;
    s16 sync;
    s16 ang;
    s16 old;
    s32 r;
    s16 d;

    sync = 0;
    if (D_800E7EE1 == 0x31 || D_800E7EE1 == 0x41) {
        return;
    }
    {
        u8 *g = g_SceneState_u8Array;
        if (g[0x39] != 0 || g[1] != 0) {
            return;
        }
    }
    if (U(a, 0x7A) & 2) {
        return;
    }
    ang = H_f12c(a->parts[1], 8);
    if (ang > 0x800) {
        ang |= 0xF000;
    }
    old = ang;
    switch (a->pad[6]) {
    case 0:
        if (a->pad[1] != 0 && D_8014A270 == 0) {
            u8 f;
            r = 1;
            if (ang == H_f12c(a, 0x64)) {
                f = a->pad[0x29];
                if ((f & 4) && H_f12c(a, 0x44) < 0) {
                    r = 0;
                } else if (f & 0x80) {
                    r = 0;
                }
            } else if (ang == H_f12c(a, 0x66)) {
                f = a->pad[0x29];
                if (f & 4) {
                    if (H_f12c(a, 0x44) > 0) {
                        r = 0;
                    }
                } else if (!(f & 0x80)) {
                    r = 0;
                }
            }
            if (r != 0) {
                if (ang < 0) {
                    D_8014A270 = f_PlaySoundEffect(0x81, 0, 0x2A);
                } else {
                    D_8014A270 = f_PlaySoundEffect(0x81, -10, -14);
                }
            }
        }
        H_f12c(a, 0x76) = 0;
        a->pad[6]++;
        break;
    case 4:
        if (--H_f12c(a, 0x40) < 0) {
            H_f12c(a, 0x40) = 3;
            a->pad[6]++;
        }
    case 1:
        r = f_EvaluateBarrelSeesawContact((u8 *)a, 1);
        if (r == 0 || (U(a, 0x78) & 2)) {
            if (!(U(a, 0x78) & 1)) {
                base = U(a, 0x48) + U(a, 0x4E);
                if (H_f12c(a, 0x4E) * base >= 0) {
                    s32 h;
                    a->pad[5] = 0;
                    a->pad[6] = 0;
                    h = D_8014A270;
                    H_f12c(a, 0x48) = 0;
                    H_f12c(a, 0x4E) = 0;
                    H_f12c(a, 0x78) = 0;
                    H_f12c(a, 0x76) = 0;
                    if (h != 0) {
                        f_StopSoundEffectHandle(h);
                        D_8014A270 = 0;
                    }
                    break;
                }
            }
        } else if (r == 1 && !(D_800E7FC5 & 1)) {
            base = (rsin(ang) * -H_f12c(a->parts[2], 4)) >> 12;
            sync = 1;
        }
        H_f12c(a, 0x48) += U(a, 0x4E);
        if (H_f12c(a, 0x48) > 0x1600) {
            H_f12c(a, 0x48) = 0x1600;
        } else if (H_f12c(a, 0x48) < -0x1600) {
            H_f12c(a, 0x48) = -0x1600;
        }
        d = H_f12c(a, 0x48) >> 8;
        ang += d;
        if (ang < H_f12c(a, 0x64) || H_f12c(a, 0x66) < ang) {
            if (a->pad[1] != 0 && old != H_f12c(a, 0x64) && old != H_f12c(a, 0x66)) {
                f_StopSoundEffectHandle(D_8014A270);
                D_8014A270 = 0;
                f_PlaySoundEffect(0x82, 0, 0);
            }
            if (ang < 0) {
                ang = U(a, 0x64);
                if (U(a, 0x78) & 4) {
                    break;
                }
                if (H_f12c(a, 0x48) < -0xA00) {
                    H_f12c(a, 0x48) = 0xA00;
                    H_f12c(a, 0x4E) = -0x200;
                    a->pad[0x5E] = 1;
                    a->pad[6]++;
                } else {
                    H_f12c(a, 0x48) = 0;
                    H_f12c(a, 0x4E) = 0;
                    H_f12c(a, 0x76) = 0;
                    if (r == 0) {
                        H_f12c(a, 0x78) = 0;
                        a->pad[5] = 0;
                        a->pad[6] = 0;
                    }
                }
            } else if (ang > 0) {
                ang = U(a, 0x66);
                if (U(a, 0x78) & 4) {
                    break;
                }
                if (H_f12c(a, 0x48) > 0xA00) {
                    H_f12c(a, 0x48) = -0xA00;
                    H_f12c(a, 0x4E) = 0x200;
                    a->pad[0x5E] = 1;
                    a->pad[6]++;
                    if (H_f12c(a, 0x76) == 1) {
                        H_f12c(a, 0x76) = 2;
                    }
                } else {
                    H_f12c(a, 0x48) = 0;
                    H_f12c(a, 0x4E) = 0;
                    H_f12c(a, 0x76) = 0;
                    if (r == 0) {
                        H_f12c(a, 0x78) = 0;
                        a->pad[5] = 0;
                        a->pad[6] = 0;
                    }
                }
            }
        } else if (d <= 0) {
            H_f12c(a, 0x76) = 0;
        } else if (ang < 0) {
            H_f12c(a, 0x76) = 1;
        }
        break;
    case 2:
        if (f_EvaluateBarrelSeesawContact((u8 *)a, 0) == 1 && !(D_800E7FC5 & 1)) {
            base = (rsin(ang) * -H_f12c(a->parts[2], 4)) >> 12;
            sync = 1;
        }
        H_f12c(a, 0x48) += U(a, 0x4E);
        if (H_f12c(a, 0x48) > 0x1600) {
            H_f12c(a, 0x48) = 0x1600;
        } else if (H_f12c(a, 0x48) < -0x1600) {
            H_f12c(a, 0x48) = -0x1600;
        }
        r = ang;
        ang += H_f12c(a, 0x48) >> 8;
        if (r * ang <= 0) {
            a->pad[6] = 1;
        }
        if (ang < H_f12c(a, 0x64) || H_f12c(a, 0x66) < ang) {
            if (ang < 0) {
                ang = U(a, 0x64);
            } else if (ang > 0) {
                ang = U(a, 0x66);
            }
            if (U(a, 0x78) & 1) {
                if (U(a, 0x78) & 0x8000) {
                    H_f12c(a, 0x40) = 0xF;
                } else {
                    H_f12c(a, 0x40) = 0x1E;
                }
                a->pad[6]++;
            } else {
                H_f12c(a, 0x48) = 0;
                H_f12c(a, 0x4E) = 0;
                H_f12c(a, 0x78) = 0;
                a->pad[5] = 0;
                a->pad[6] = 0;
            }
            a->pad[0x5E] = 0;
            H_f12c(a, 0x76) = 0;
        }
        break;
    case 3:
        if (--H_f12c(a, 0x40) > 0) {
            break;
        }
        if (U(a, 0x78) & 2) {
            H_f12c(a, 0x48) = 0;
            H_f12c(a, 0x4E) = 0;
            H_f12c(a, 0x78) = 0;
            a->pad[5] = 0;
            a->pad[6] = 0;
            break;
        }
        if (U(a, 0x78) & 0x8000) {
            H_f12c(a, 0x48) = 0x1600;
        } else {
            H_f12c(a, 0x48) = 0xC00;
        }
        if (ang > 0) {
            H_f12c(a, 0x48) = -H_f12c(a, 0x48);
        }
        H_f12c(a, 0x4E) = 0;
        a->pad[6] = 0;
        break;
    case 5:
        if (--H_f12c(a, 0x40) != 0) {
            break;
        }
        U(a, 0x78) &= 0xFFFB;
        if (H_f12c(a, 0x78) & 0x8000) {
            H_f12c(a, 0x48) = 0x1600;
        } else {
            H_f12c(a, 0x48) = 0xC00;
        }
        if (!(H_f12c(a, 0x68) & 0x8000)) {
            H_f12c(a, 0x48) = -H_f12c(a, 0x48);
        }
        H_f12c(a, 0x4E) = 0;
        a->pad[6] = 0;
        break;
    }
    H_f12c(a->parts[1], 8) = ang & 0xFFF;
    f_UpdateBarrelSeesawSupportHeight(a);
    if (sync != 0) {
        s16 dd = ((rsin(ang) * -H_f12c(a->parts[2], 4)) >> 12) - base;
        if (dd < 0) {
            u8 *g = g_Tomba;
            H_f12c(g, 0x32) = U(g, 0x32) - dd;
        } else {
            u8 *g = g_Tomba;
            H_f12c(g, 0x32) = U(g, 0x32) + dd;
        }
    }
    if (H_f12c(a, 0x78) != 0) {
        f_HandleBarrelSeesawContact(a);
    } else {
        f_ApplyBarrelSeesawContactImpulse((u8 *)a);
    }
}

void f_ActivateBarrelLinkedSegmentPair(AreaPartsOwner *a, s16 k0, s16 flag);
/* Rotates the selected barrel child to its target angle, coordinates linked child flags, and commits that
 * barrel's orientation bit in g_TownOfTheFishermenBarrels after snapping to the target. */
void f_RotateSelectedTownBarrel(AreaPartsOwner *a)
{
    s16 k;
    s16 b;
    s16 n;

    switch (a->pad[6]) {
    case 0:
        H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) = U(a->parts[H_f12c(a, 0x6C)], 0xC) & 0xFFF;
        a->pad[0x46] = f_TestWrappedAngleSide(a->pad[0x46] << 4, H_f12c(a->parts[H_f12c(a, 0x6C)], 0xA), 0);
        if (a->pad[0x47] & 0x80) {
            k = 0x1800;
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) = 0x380;
            H_f12c(a->parts[1], 0x12) = 0xE;
            H_f12c(a->parts[1], 0x14) = -2;
        } else {
            k = 0x800;
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) = 0x240;
            H_f12c(a->parts[1], 0x12) = 0x10;
            H_f12c(a->parts[1], 0x14) = -8;
        }
        H_f12c(a, 0x74) = 1;
        if (a->pad[0x46] != 0) {
            H_f12c(a->parts[1], 0x12) = -H_f12c(a->parts[1], 0x12);
            H_f12c(a->parts[1], 0x14) = -H_f12c(a->parts[1], 0x14);
        }
        if (!(a->pad[0x47] & 1)) {
            a->pad[0x46] ^= 1;
        }
        if (a->pad[0x46] != 0) {
            a->pad[0x5E] = 3;
            H_f12c(a, 0x6E) = U(a->parts[H_f12c(a, 0x6C)], 0xC) + k;
        } else {
            a->pad[0x5E] = 2;
            H_f12c(a, 0x6E) = U(a->parts[H_f12c(a, 0x6C)], 0xC) - k;
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) = -H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14);
        }
        {
        s16 i = H_f12c(a, 0x6C);
        u8 *p = a->parts[i];
        u8 f = p[0x3E];
        if (f & 1) {
            p[0x3E] = f | 0x80;
        } else if (!(f & 0x10) && (H_f12c(a, 0x62) & 0xFF00) != 0xFF00) {
            b = (U(a, 0x62) & 0x7F00) >> 8;
            k = b;
            if (i == 3 && !(H_f12c(a, 0x62) & 0x8000)) {
                k = b + 1;
            }
            if (k < 5) {
                f_SpawnAreaIndexedPersistentPickupOnce(a, k + 1);
                a->parts[H_f12c(a, 0x6C)][0x3E] |= 0x80;
            } else {
                a->parts[H_f12c(a, 0x6C)][0x3E] |= 0x10;
            }
        }
        }
        if (a->pad[1] != 0) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        a->pad[6]++;
        break;
    case 1:
        H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) += U(a->parts[H_f12c(a, 0x6C)], 0x14);
        {
        u8 *p = a->parts[H_f12c(a, 0x6C)];
        s16 v = H_f12c(p, 0x14);
        if ((v > 0 && H_f12c(p, 0xC) >= H_f12c(a, 0x6E)) || (v < 0 && H_f12c(p, 0xC) <= H_f12c(a, 0x6E))) {
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0x12) = H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) / 2;
            a->pad[6]++;
            H_f12c(a, 0x74) = 0;
            a->pad[0x5E] |= 0x80;
        } else {
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) -= H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) >> 3;
        }
        }
        break;
    case 2:
        H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) += U(a->parts[H_f12c(a, 0x6C)], 0x14);
        if ((a->pad[0x5E] & 1) ? H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) < H_f12c(a, 0x6E)
                               : H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) > H_f12c(a, 0x6E)) {
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) = U(a, 0x6E) & 0xFFF;
            if ((H_f12c(a, 0x62) & 0xFF00) != 0xFF00) {
                b = (U(a, 0x62) & 0x7F00) >> 8;
                n = b;
                if (H_f12c(a, 0x6C) == 3 && !(H_f12c(a, 0x62) & 0x8000)) {
                    n = b + 1;
                }
                if (H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) == 0) {
                    { u8 *g = (u8 *)&g_GameState; g[0x162] &= ~(1 << n); }
                } else {
                    { u8 *g = (u8 *)&g_GameState; g[0x162] |= 1 << n; }
                }
            }
            H_f12c(a, 0x76) = 0;
            H_f12c(a, 0x78) = 0;
            H_f12c(a, 0x48) = 0;
            H_f12c(a, 0x4E) = 0;
            {
            u8 *p = a->parts[H_f12c(a, 0x6C)];
            u8 f = p[0x3E];
            if (f & 0x80) {
                if (f & 1) {
                    if ((s16)f_SpawnNestChickFromParent((u8 *)a) != 0) {
                        H_f12c(a, 0x7A) = 0;
                        a->parts[H_f12c(a, 0x6C)][0x3E] &= 0xFE;
                        f_ActivateBarrelLinkedSegmentPair(a, H_f12c(a, 0x6C), 0);
                    } else {
                        a->parts[H_f12c(a, 0x6C)][0x3E] &= 0x7F;
                    }
                } else if (!(f & 0x10)) {
                    p[0x3E] = f | 0x10;
                    f_ActivateBarrelLinkedSegmentPair(a, H_f12c(a, 0x6C), 0);
                }
            }
            }
            a->pad[5] = 0;
            a->pad[6] = 0;
            a->pad[0x5E] = 0;
        } else {
            H_f12c(a->parts[H_f12c(a, 0x6C)], 0x14) -= U(a->parts[H_f12c(a, 0x6C)], 0x12);
        }
        break;
    }
    if (f_HandleBarrelSeesawContact(a) != 0) {
        H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) = U(a, 0x6E) & 0xFFF;
        b = (U(a, 0x62) & 0x7F00) >> 8;
        n = b;
        if (H_f12c(a, 0x6C) == 3 && !(U(a, 0x62) & 0x8000)) {
            n = b + 1;
        }
        if (H_f12c(a->parts[H_f12c(a, 0x6C)], 0xC) == 0) {
            { u8 *g = (u8 *)&g_GameState; g[0x162] &= ~(1 << n); }
        } else {
            { u8 *g = (u8 *)&g_GameState; g[0x162] |= 1 << n; }
        }
    }
    switch (H_f12c(a, 0x74)) {
    case 0:
        H_f12c(a->parts[1], 0xA) = U(a, 0x70);
        break;
    case 1:
        H_f12c(a->parts[1], 0xA) += U(a->parts[1], 0x12);
        H_f12c(a->parts[1], 0x12) += U(a->parts[1], 0x14);
        break;
    }
}

/* Oscillates the seesaw's linked rotation around its configured center, damps the range, and returns the
 * controller to idle or the interrupted linked-barrel phase. */
void f_RecenterBarrelSeesaw(AreaPartsOwner *a)
{
    u8 v;
    u8 f;
    u8 *p;

    switch (a->pad[6]) {
    case 0:
        f = a->pad[0x47];
        if (f & 0x40) {
            H_f12c(a->parts[1], 0x12) = 0x20;
            H_f12c(a, 0x40) = 0x20;
        } else if (f & 0x80) {
            H_f12c(a->parts[1], 0x12) = 0x60;
            H_f12c(a, 0x40) = 0x60;
        } else {
            H_f12c(a->parts[1], 0x12) = 0x40;
            H_f12c(a, 0x40) = 0x40;
        }
        if (f_TestWrappedAngleSide(a->pad[0x46] << 4, H_f12c(a->parts[H_f12c(a, 0x6C)], 0xA), 0) != 0) {
            H_f12c(a->parts[1], 0x12) = -H_f12c(a->parts[1], 0x12);
        }
        a->pad[0x5E] = 4;
        a->pad[6]++;
        break;
    case 1:
        H_f12c(a->parts[1], 0xA) += U(a->parts[1], 0x12);
        {
        u8 *p = a->parts[1];
        if (H_f12c(p, 0xA) > H_f12c(a, 0x70) + H_f12c(a, 0x40) || H_f12c(p, 0xA) < H_f12c(a, 0x70) - H_f12c(a, 0x40)) {
            if (H_f12c(p, 0x12) > 0) {
                H_f12c(p, 0xA) = U(a, 0x70) + U(a, 0x40);
            } else {
                H_f12c(p, 0xA) = U(a, 0x70) - U(a, 0x40);
            }
            H_f12c(a->parts[1], 0x12) = -H_f12c(a->parts[1], 0x12);
            H_f12c(a, 0x40) -= 0x10;
            if (H_f12c(a, 0x40) <= 0) {
                H_f12c(a, 0x40) = 10;
                a->pad[0x5E] = 0;
                a->pad[6]++;
            }
        }
        }
        break;
    case 2:
        p = a->parts[1];
        if (H_f12c(a, 0x70) < H_f12c(p, 0xA)) {
            H_f12c(p, 0xA) = U(p, 0xA) - 8;
        } else {
            H_f12c(p, 0xA) = U(p, 0xA) + 8;
        }
        if (--H_f12c(a, 0x40) == 0) {
            H_f12c(a->parts[1], 0xA) = U(a, 0x70);
            if (H_f12c(a, 0x78) != 0) {
                a->pad[5] = 1;
                a->pad[6] = a->parts[0][0x3E];
                a->parts[0][0x3E] = 0;
            } else {
                a->pad[5] = 0;
                a->pad[6] = 0;
                H_f12c(a, 0x76) = 0;
                H_f12c(a, 0x48) = 0;
                H_f12c(a, 0x4E) = 0;
            }
        }
        break;
    }
    if (f_HandleBarrelSeesawContact(a) != 0) {
        H_f12c(a->parts[1], 0xA) = U(a, 0x70);
    }
}

/* Classifies current seesaw contact against angular movement. When requested it also derives angular
 * acceleration from the contact side and controller geometry. */
s32 f_EvaluateBarrelSeesawContact(u8 *a, s32 m)
{
    u8 f = a[0x29];

    if (f & 1) {
        if (f & 0x80) {
            if (H_f12c(a, 0x78) == 0 && m != 0) {
                H_f12c(a, 0x4E) = -0x100;
            }
            if (H_f12c(a, 0x48) >= 0) {
                goto ret2;
            }
            return 1;
        } else {
            if (H_f12c(a, 0x78) == 0 && m != 0) {
                H_f12c(a, 0x4E) = 0x100;
            }
            if (H_f12c(a, 0x48) <= 0) {
                goto ret2;
            }
            return 1;
        }
    }
    if (f & 4) {
        if (H_f12c(a, 0x78) == 0 && m != 0) {
            H_f12c(a, 0x4E) = (H_f12c(a, 0x44) << 7) / H_f12c(a, 0x6A);
        }
        if (H_f12c(a, 0x44) * H_f12c(a, 0x48) <= 0) {
            goto ret2;
        }
        return 1;
    }
    if (H_f12c(a, 0x78) == 0 && m != 0) {
        if (H_f12c(a, 0x48) > 0) {
            H_f12c(a, 0x4E) = -0x80;
        } else if (H_f12c(a, 0x48) < 0) {
            H_f12c(a, 0x4E) = 0x80;
        }
    }
    return 0;
ret2:
    return 2;
}

/* Consumes the per-frame child contact index and selects riding, barrel rotation, recentering, or endpoint
 * response. Returns nonzero when contact changes the controller state. */
s32 f_HandleBarrelSeesawContact(AreaPartsOwner *a)
{
    s16 k;
    u8 f;
    s16 v;

    if (a->pad[0x2B] == 0) {
        return 0;
    }
    H_f12c(a, 0x6C) = a->pad[0x2B];
    a->pad[0x2B] = 0;
    if (U(a, 0x7A) & 2) {
        goto ret0;
    }
    k = H_f12c(a, 0x6C);
    if (a->parts[k][0x3E] & 0xC0) {
        return 0;
    }
    f = a->pad[0x47];
    if (f & 4) {
        if ((f & 2) && (U(a, 0x60) & 4)) {
            H_f12c(a, 0x74) = 0;
            a->pad[6] = 0;
            a->pad[5] = 2;
        } else {
            a->pad[5] = 3;
            if (H_f12c(a, 0x78) != 0) {
                a->parts[0][0x3E] = a->pad[6];
            }
            a->pad[6] = 0;
        }
        goto ret1;
    }
    if (H_f12c(a, 0x78) != 0) {
        goto ret1;
    }
    if (f & 1) {
        goto ret1;
    }
    if ((U(a, 0x60) & 0xF0) == 0x40) {
        goto ret1;
    }
    if (k == 2) {
        H_f12c(a, 0x48) = -0x2000;
        H_f12c(a, 0x4E) = 0x80;
    } else {
        H_f12c(a, 0x48) = 0x2000;
        H_f12c(a, 0x4E) = -0x80;
    }
    v = H_f12c(a->parts[1], 8);
    if (v != H_f12c(a, 0x64) && v != H_f12c(a, 0x66) && a->pad[1] != 0 && D_8014A270 == 0) {
        if (v < 0x800) {
            D_8014A270 = f_PlaySoundEffect(0x81, 0, 0x2A);
        } else {
            D_8014A270 = f_PlaySoundEffect(0x81, -10, -14);
        }
    }
    if (a->pad[1] != 0) {
        f_PlaySoundEffect(0x82, 0, 0);
    }
    a->pad[5] = 1;
    a->pad[6] = 1;
    a->pad[0x5E] = 0;
ret1:
    return 1;
ret0:
    return 0;
}

typedef struct { u8 pad[0xC0]; u8 *s[8]; } AS30;
typedef struct { s16 x, y, z, pad; } SV30;
#define SL_6a8c(i) (((AS30 *)a)->s[i])
#define DIFF3(w, j) \
    w->x = U(SL_6a8c(j), 0x2C) - U(SL_6a8c(0), 0x2C); \
    w->y = U(SL_6a8c(j), 0x30) - U(SL_6a8c(0), 0x30); \
    w->z = U(SL_6a8c(j), 0x34) - U(SL_6a8c(0), 0x34)
/* Checks area visibility and child-relative proximity for the barrel/seesaw controller. Returns nonzero while
 * one configured controller segment should remain active. */
s32 f_IsBarrelSeesawActiveInArea(u8 *a)
{
    SV30 v[3];
    s32 i;
    u8 t;
    SV30 *w;
    s16 x, y, z;

    if (U(a, 0x60) & 1) {
        t = g_Tomba_zone;
        if (t < 0xC) {
            if (U(a, 0x60) & 2) {
                for (i = 0; i < 3; i++) {
                    w = i + v; DIFF3(w, i + 1);
                }
                if (f_TestActorVisibilityWithXYZOffset(a, v[0].x, v[0].y, v[0].z) || f_TestActorVisibilityWithXYZOffset(a, v[1].x, v[1].y, v[1].z) || f_TestActorVisibilityWithXYZOffset(a, v[2].x, v[2].y, v[2].z)) {
                    return 1;
                }
            } else {
                if (g_IntroCutscene != 2 && t == 1) {
                    return 0;
                }
                for (i = 0; i < 2; i++) {
                    w = i + v; DIFF3(w, i + 1);
                }
                if (f_TestActorVisibilityWithXYZOffset(a, v[0].x, v[0].y, v[0].z) || f_TestActorVisibilityWithXYZOffset(a, v[1].x, v[1].y, v[1].z)) {
                    return 1;
                }
            }
        }
    } else {
        t = g_Tomba_zone;
        if (t >= 0xE && t < 0x1C) {
            if (t >= 0x13 && t < 0x18) {
                return 1;
            }
            v[0].x = x = U(SL_6a8c(2), 0x2C) - U(SL_6a8c(0), 0x2C);
            v[0].y = y = U(SL_6a8c(2), 0x30) - U(SL_6a8c(0), 0x30);
            v[0].z = z = U(SL_6a8c(2), 0x34) - U(SL_6a8c(0), 0x34);
            if (f_TestActorVisibilityWithXYZOffset(a, x, y, z)) {
                return 1;
            }
        }
    }
    return 0;
}

/* Advances four linked child-segment state machines from a selected starting index, moving their angles in
 * alternating directions and propagating activation to neighboring segments. */
void f_UpdateBarrelLinkedSegmentSequence(AreaPartsOwner *a, s16 k)
{
    s16 i;
    s16 w;
    s16 snd = 1;
    s16 done = 0;

    for (i = 0; i < 4; i++, k++) {
        switch (a->parts[k][0x3E]) {
        case 1:
            H_f12c(a->parts[k], 0x14) = 0x100;
            if (i & 1) {
                H_f12c(a->parts[k], 0x10) = U(a->parts[k], 0xC) + 0x400;
                a->parts[k][0x3E] += 1;
            } else {
                H_f12c(a->parts[k], 0x10) = U(a->parts[k], 0xC) - 0x400;
                a->parts[k][0x3E] = 5;
            }
            H_f12c(a->parts[k], 0x38) = 0;
            break;
        case 2:
        case 7:
            H_f12c(a->parts[k], 0xC) += U(a->parts[k], 0x14);
            if (H_f12c(a->parts[k], 0xC) < H_f12c(a->parts[k], 0x10)) {
                continue;
            }
            H_f12c(a->parts[k], 0xC) = U(a->parts[k], 0x10);
            if (U(a->parts[k], 0x38) != 0) {
            a->parts[k][0x3E] = 0;
            w = U(a->parts[k], 6);
            if (k == H_f12c(a, 0x72) || done != 0) {
                if (done == 0) {
                    if (g_ScriptedInteractionMode == 0) {
                        a->pad[5] = 3;
                        if (H_f12c(a, 0x78) != 0) {
                            a->parts[0][0x3E] = a->pad[6];
                        }
                        a->pad[6] = 0;
                        a->pad[0x46] = 0;
                        a->pad[0x47] = 0x40;
                        H_f12c(a, 0x6C) = U(a, 0x7A) & 3;
                    }
                    H_f12c(a, 0x72) = 0;
                    H_f12c(a, 0x7A) = U(a, 0x7A) << 4;
                    a->parts[w][0x3E] |= 1;
                    a->parts[w][0x3E] &= 0xBF;
                    if (a->pad[1] != 0 && snd != 0) {
                        f_PlaySoundEffect(0x18, 0, 0x14);
                        snd = 0;
                    }
                    done = 1;
                } else {
                    done = 0;
                }
            } else {
                a->parts[w][0x3E] &= 0x7F;
                if (a->pad[1] != 0 && snd != 0) {
                    f_PlaySoundEffect(0x18, 3, -4);
                    snd = 0;
                }
            }
            } else {
                H_f12c(a->parts[k], 0x38) = 5;
                a->parts[k][0x3E]++;
            }
            break;
        case 3:
        case 6:
            if (--U(a->parts[k], 0x38) != 0) {
                continue;
            }
            if (i & 1) {
                H_f12c(a->parts[k], 0x10) = U(a->parts[k], 0xC) - 0x400;
            } else {
                H_f12c(a->parts[k], 0x10) = U(a->parts[k], 0xC) + 0x400;
            }
            H_f12c(a->parts[k], 0x38) = 1;
            a->parts[k][0x3E]++;
            break;
        case 4:
        case 5:
            H_f12c(a->parts[k], 0xC) -= U(a->parts[k], 0x14);
            if (H_f12c(a->parts[k], 0xC) > H_f12c(a->parts[k], 0x10)) {
                continue;
            }
            H_f12c(a->parts[k], 0xC) = U(a->parts[k], 0x10);
            if (U(a->parts[k], 0x38) != 0) {
            a->parts[k][0x3E] = 0;
            w = U(a->parts[k], 6);
            if (k == H_f12c(a, 0x72) || done != 0) {
                if (done == 0) {
                    if (g_ScriptedInteractionMode == 0) {
                        a->pad[5] = 3;
                        if (H_f12c(a, 0x78) != 0) {
                            a->parts[0][0x3E] = a->pad[6];
                        }
                        a->pad[6] = 0;
                        a->pad[0x46] = 0;
                        a->pad[0x47] = 0x40;
                        H_f12c(a, 0x6C) = U(a, 0x7A) & 3;
                    }
                    H_f12c(a, 0x72) = 0;
                    H_f12c(a, 0x7A) = U(a, 0x7A) << 4;
                    a->parts[w][0x3E] |= 1;
                    a->parts[w][0x3E] &= 0xBF;
                    if (a->pad[1] != 0 && snd != 0) {
                        f_PlaySoundEffect(0x18, 0, 0x14);
                        snd = 0;
                    }
                    done = 1;
                } else {
                    done = 0;
                }
            } else {
                a->parts[w][0x3E] &= 0x7F;
                if (a->pad[1] != 0 && snd != 0) {
                    f_PlaySoundEffect(0x18, 3, -4);
                    snd = 0;
                }
            }
            } else {
                H_f12c(a->parts[k], 0x38) = 5;
                a->parts[k][0x3E]++;
            }
            break;
        }
    }
}

#define M2C_FIELD(expr, type, offset) (*(type)((u8 *)(expr) + (offset)))
/* f_ActivateBarrelLinkedSegmentPair_d13c, inlined */
static inline void f_ActivateBarrelLinkedSegmentPair_d13c(AreaPartsOwner *a, s16 k0, s16 flag) {
    s16 k = k0;
    s16 t = (flag != 0) << 11;
    s16 ang;

    if ((a->pad[0x5E] & 2) && M2C_FIELD(a, s16 *, 0x6C) == k) {
        ang = M2C_FIELD(a, u16 *, 0x6E) & 0xFFF;
    } else {
        ang = M2C_FIELD(a->parts[k], u16 *, 0xC);
    }
    if (ang == t) {
        k = k * 4 - 2;
    } else {
        k = k * 4 - 4;
    }
    if (!(M2C_FIELD(a, u16 *, 0x60) & 2)) {
        k--;
    }
    a->parts[k][0x3E] = 1;
    a->parts[k + 1][0x3E] = 1;
}
/* Chooses the child pair adjacent to the active barrel orientation, starts both linked segment animations,
 * and records the sequence length used by the controller. */
void f_TriggerBarrelLinkedSegments(AreaPartsOwner *a)
{
    s16 k;

    if (a->pad[3] >= 2) {
        return;
    }
    k = U(a, 0x7A) & 3;
    if (k == 0) {
        return;
    }
    if (a->parts[k][0x3E] & 3) {
        return;
    }
    f_ActivateBarrelLinkedSegmentPair_d13c(a, k, 1);
    a->parts[k][0x3E] |= 2;
    switch (U(a, 0x7A) & 3) {
    case 2:
        H_f12c(a, 0x72) = 4;
        break;
    case 3:
        H_f12c(a, 0x72) = 8;
        break;
    }
    if (U(a, 0x7A) & 4) {
        H_f12c(a, 0x72) += 2;
    }
}

typedef struct {
    u8 flags;
    u8 pad;
    s16 id;
} PickupLink;
extern PickupLink g_A00IndexedPersistentPickupDefinitions_Area00[];
/* Tests one or two table-selected persistent pickup bits and marks barrel-controller children 2 and
 * optionally 3 unavailable by setting child+0x3E bit 0x10. Controller+0x60 bits 8..14 select the first table
 * record; bit 1 enables the adjacent second record. Table flag 0x80 selects ApplesCollected, otherwise the
 * record uses OtherItemsCollected. */
void f_HideCollectedBarrelLinkedPickups(AreaPartsOwner *a) {
    PickupLink *t = g_A00IndexedPersistentPickupDefinitions_Area00;
    s16 i = 2;
    s16 k = (s8)a->pad[0x63] & 0x7F;
    PickupLink *e;
    u8 r;

loop:
    e = &t[k];
    if ((e++)[1].flags & 0x80) {
        r = f_TestAppleCollectedBit(e->id, 1);
    } else {
        r = f_TestWorldOrOtherPickupCollectedBit(e->id, 1);
    }
    if (r != 0) {
        a->parts[i][0x3E] |= 0x10;
    }
    if (i == 2 && (M2C_FIELD(a, u16 *, 0x60) & 2)) {
        i++;
        k++;
        if (i < 4) {
            goto loop;
        }
    }
}

/* Begins a fixed-duration scripted barrel/seesaw rotation toward an endpoint, midpoint, or supplied target
 * angle. */
void f_BeginScriptedBarrelRotation(AreaPartsOwner *a)
{
    s16 ang;
    s16 t;

    ang = H_f12c(a->parts[1], 8);
    if (ang > 0x800) {
        ang |= 0xF000;
    }
    if (a->pad[6] != 0) {
        return;
    }
    a->pad[0x5E] = 0;
    if ((U(a, 0x60) & 0xF0) == 0x40) {
        a->pad[5] = 0;
        return;
    }
    switch (U(a, 0x68) & 0x7FFF) {
    case 0:
        t = U(a, 0x64);
        break;
    case 1:
        t = (H_f12c(a, 0x64) + H_f12c(a, 0x66)) / 2;
        break;
    case 2:
        t = U(a, 0x66);
        break;
    }
    H_f12c(a, 0x48) = (t - ang) << 4;
    H_f12c(a, 0x40) = 0x10;
    a->pad[5] = 1;
    a->pad[6] = 4;
}

/* Derives the vertical offsets of one or two seesaw support child records from the main barrel angle using
 * sine and cosine. */
void f_UpdateBarrelSeesawSupportHeight(u8 *a)
{
    s32 q;
    s32 k;
    s32 y;

    q = rcos(H_f12c(P(a, 0xC4), 8));
    k = H_f12c(a, 0x6A) << 12;
    q = k / q;
    k = rsin(H_f12c(P(a, 0xC4), 8));
    if (k < 0) {
        k = -k;
    }
    k >>= 6;
    y = q + k;
    H_f12c(P(a, 0xC8), 4) = -y;
    if (U(a, 0x60) & 2) {
        H_f12c(P(a, 0xCC), 4) = y;
    }
}

/* Converts a left/right child contact index into a signed angular impulse and selects the contacted barrel
 * child. */
void f_ApplyBarrelSeesawContactImpulse(u8 *a) {
    u8 k = a[0x2B];
    s32 t;

    if (k == 0) {
        return;
    }
    switch (a[0x47] & 3) {
    case 0:
        if (k != 2) {
            M2C_FIELD(a, s16 *, 0x48) -= 0x2000;
        } else {
            M2C_FIELD(a, s16 *, 0x48) += 0x2000;
        }
        break;
    case 2:
        if (k == 2) {
            M2C_FIELD(a, s16 *, 0x48) -= 0x2000;
        } else {
            M2C_FIELD(a, s16 *, 0x48) += 0x2000;
        }
        break;
    }
    t = a[0x2B];
    a[0x2B] = 0;
    a[6] = 1;
    M2C_FIELD(a, s16 *, 0x6C) = t;
}

/* Restores one or two barrel child angles from g_TownOfTheFishermenBarrels. A clear mapped bit selects angle
 * 0; a set bit selects angle 0x800. */
void f_RestoreTownBarrelOrientations(void *arg0) {
    s16 temp_v0;

    if ((M2C_FIELD(arg0, u16 *, 0x60) & 4) && ((M2C_FIELD(arg0, s16 *, 0x62) & 0xFF00) != 0xFF00)) {
        temp_v0 = 1 << ((u32) ((u16) M2C_FIELD(arg0, s16 *, 0x62) & 0x7F00) >> 8);
        if (D_800BF9D2 & temp_v0) {
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xC8), s16 *, 0xC) = 0x800;
        } else {
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xC8), s16 *, 0xC) = 0;
        }
        if ((M2C_FIELD(arg0, u16 *, 0x60) & 2) && !(M2C_FIELD(arg0, s16 *, 0x62) & 0x8000)) {
            if (D_800BF9D2 & (s16) (temp_v0 * 2)) {
                M2C_FIELD(M2C_FIELD(arg0, void **, 0xCC), s16 *, 0xC) = 0x800;
                return;
            }
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xCC), s16 *, 0xC) = 0;
        }
    }
}

/* Updates the configured linked-segment groups for barrel controllers that expose those child sequences. */
void f_UpdateBarrelLinkedSegmentSequences(AreaPartsOwner *a)
{
    s16 i;
    s16 k;

    if (!(U(a, 0x60) & 4)) {
        return;
    }
    for (i = 2; i < 4; i++) {
        k = (i - 1) * 4;
        if (!(U(a, 0x60) & 2)) {
            k--;
        }
        f_UpdateBarrelLinkedSegmentSequence(a, k);
        if (!(U(a, 0x60) & 2)) {
            break;
        }
    }
}

/* Selects and activates the linked child pair associated with one barrel's current or pending orientation. */
void f_ActivateBarrelLinkedSegmentPair(AreaPartsOwner *a, s16 k0, s16 flag) {
    s16 k = k0;
    s16 t = (flag != 0) << 11;
    s16 ang;

    if ((a->pad[0x5E] & 2) && M2C_FIELD(a, s16 *, 0x6C) == k) {
        ang = M2C_FIELD(a, u16 *, 0x6E) & 0xFFF;
    } else {
        ang = M2C_FIELD(a->parts[k], u16 *, 0xC);
    }
    if (ang == t) {
        k = k * 4 - 2;
    } else {
        k = k * 4 - 4;
    }
    if (!(M2C_FIELD(a, u16 *, 0x60) & 2)) {
        k--;
    }
    a->parts[k][0x3E] = 1;
    a->parts[k + 1][0x3E] = 1;
}

typedef struct { s16 x, y, w, h; } KfRect;
typedef struct { s16 idx; u16 time; } KfStep;
typedef struct { KfStep s[4]; } KfSteps;
extern KfSteps D_80109E48;
extern KfRect D_80109E38;
extern KfRect D_80109E40;
extern u8 D_8014A3A4[][0x20];
extern u8 D_8014A404[][0x20];
extern u8 D_8014A444[][0x20];
extern u8 D_8014A4A4[][0x20];
extern u8 D_8014A4C4[][0x20];
extern u8 D_8014A584[][0x20];
extern u8 D_8014A5A4[][0x20];
extern u8 D_8014A664[][0x20];
/* Builds the animated Kainen's House fire/smoke primitives. The animation set changes before rescue, during
 * rescue, and at progress 0x11. */
void f_DrawKainenHouseFireEffects(u8 *a)
{
    KfSteps tb = D_80109E48;
    u8 *g;
    KfRect r;
    KfRect r2;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        break;
    case 1:
        if (D_800BF9E0 == 0x11) {
            KfRect *p = &r;

            r = D_80109E38;
            LoadImage(p, D_8014A404[0]);
            p->y = 0xE5;
            LoadImage(p, D_8014A404[1]);
            p->y = 0xDE;
            LoadImage(p, D_8014A4A4[0]);
            *p = D_80109E40;
            LoadImage(p, D_8014A584[0]);
            p->x = 0x330;
            p->y = 0xCD;
            LoadImage(p, D_8014A664[0]);
            a[6] = 0;
            a[5]++;
            break;
        }
        if (WH(a, 0x40) == 0) {
                        s32 i;
            u16 t;

            r = D_80109E38;
            i = tb.s[WH(a, 0x42)].idx;
            t = tb.s[WH(a, 0x42)].time;
            LoadImage(&r, D_8014A3A4[i]);
            r.y = 0xE5;
            LoadImage(&r, D_8014A3A4[i]);
            r.y = 0xDE;
            LoadImage(&r, D_8014A444[i]);
            if (++WH(a, 0x42) >= 4) {
                WH(a, 0x42) = 0;
            }
            WH(a, 0x40) = t;
        }
        WH(a, 0x40)--;
        g = g_GameState_u8Array_2;
        if (g[0x48] == 0xFF) {
            KfRect *p = &r2;

            r2 = D_80109E40;
            if ((u16)(g_FrameCounter_u16 % 5) == 0) {
                LoadImage(p, D_8014A4C4[WH(a, 0x4C)]);
                p->x = 0x330;
                p->y = 0xCD;
                LoadImage(p, D_8014A5A4[WH(a, 0x4C)]);
                if (++WH(a, 0x4C) >= 6) {
                    WH(a, 0x4C) = 3;
                }
            }
        } else if (g[0x170] >= 7) {
            KfRect *p = &r2;

            r2 = D_80109E40;
            if (!(g_FrameCounter_u16 & 1)) {
                LoadImage(p, D_8014A4C4[WH(a, 0x4A)]);
                p->x = 0x330;
                p->y = 0xCD;
                LoadImage(p, D_8014A5A4[WH(a, 0x4A)]);
                if (++WH(a, 0x4A) >= 3) {
                    WH(a, 0x4A) = 1;
                }
            }
        } else {
            KfRect *p = &r2;

            r2 = D_80109E40;
            if (!(g_FrameCounter_u16 & 1)) {
                LoadImage(p, D_8014A4C4[WH(a, 0x48)]);
                p->x = 0x330;
                p->y = 0xCD;
                LoadImage(p, D_8014A5A4[WH(a, 0x48)]);
                if (++WH(a, 0x48) >= 3) {
                    WH(a, 0x48) = 0;
                }
            }
        }
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *part[2]; } KfParts;
extern u8 g_EventSaveTheCrab;
#define KPART(x, i) (((KfParts *)(x))->part[i])
/* Lifecycle callback for the two-part Kainen-house fire effect. It allocates and loads both model parts,
 * rotates the active flame, draws the rescue-dependent fire effects, and refreshes the model. */
void f_HandleKainenHouseFireEffectActor(u8 *a) {
    s32 i;
    u8 *c;

    switch (a[4]) {
    case 0:
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        a[8] = 2;
        a[9] = 2;
        a[0] = 1;
        a[0xD] = 0;
        a[0xB] = 0;
        a[4]++;
        for (i = 0; i < 2; i++) {
            KPART(a, i) = f_AllocateActorModelPart();
            M2C_FIELD(KPART(a, i), s16 *, 6) = -1;
            M2C_FIELD(KPART(a, i), s32 *, 0) = 0;
            M2C_FIELD(KPART(a, i), s16 *, 4) = 0;
            M2C_FIELD(KPART(a, i), s32 *, 8) = 0;
            M2C_FIELD(KPART(a, i), s32 *, 0xC) = 0;
        }
        f_SetActorPartModel(KPART(a, 0), 0xC, 2);
        f_SetActorPartModel(KPART(a, 1), 0xC, 3);
        M2C_FIELD(KPART(a, 1), s16 *, 0) = 6;
        M2C_FIELD(KPART(a, 1), s16 *, 2) = -0x578;
        FH(0x80) = 0x32;
        FH(0x82) = 0x64;
        FH(0x84) = 0x530;
        FH(0x86) = 0x530;
        FH(0x4A) = 1;
        FH(0x40) = 0;
        FH(0x42) = 0;
        FH(0x48) = 0;
        FH(0x4C) = 3;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (g_EventSaveTheCrab == 0xFF) {
                a[5] = 2;
            } else {
                a[5] = 1;
            }
            break;
        case 1:
            f_DrawKainenHouseFireEffects(a);
            break;
        case 2:
            break;
        }
        if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - M2C_FIELD(a, u16 *, 0x32))) != 0) {
            c = KPART(a, 1);
            M2C_FIELD(c, u16 *, 0xA) = (M2C_FIELD(c, u16 *, 0xA) - 0x20) & 0xFFF;
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    case 2:
        break;
    }
}

/* Damps the drying-rack grab handle's angular velocity and applies a restoring impulse around angle zero.
 * Returns nonzero when the handle has settled close enough to rest. */
s32 f_SettleDryingRackGrabHandleRotation(AreaPartsOwner *a) {
    s16 v = M2C_FIELD(a, s16 *, 0x44);
    s16 ang = M2C_FIELD(a->parts[0], u16 *, 0xC);
    ang &= 0xFFF;

    if (v > 0) {
        v -= 10;
        if (v < 0) {
            v = 0;
        }
    } else {
        v += 10;
        if (v > 0) {
            v = 0;
        }
    }
    if (ang > 0x800) {
        ang += v;
        if (ang >= 0x1000) {
        settle:
            if (abs(v) < 0x8C) {
                return 1;
            }
        } else if (v < 0x96) {
            v += 0x1E;
        }
    } else {
        ang += v;
        if (ang <= 0) {
            goto settle;
        }
        if (v >= -0x95) {
            v -= 0x1E;
        }
    }
    M2C_FIELD(a, s16 *, 0x44) = v;
    M2C_FIELD(a->parts[0], s16 *, 0xC) = ang;
    return 0;
}

static inline s32 DryingRackRelease(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        H_f12c(a, 0x40) = 4;
        break;
    case 1:
        if (a[0x46] == 0) {
            H_f12c(P(a, 0xC0), 0xC) -= 0x100;
        } else {
            H_f12c(P(a, 0xC0), 0xC) += 0x100;
        }
        if (--H_f12c(a, 0x40) == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            H_f12c(a, 0x44) = 0x40;
        } else {
            H_f12c(a, 0x44) = -0x40;
        }
        return 1;
    }
    return 0;
}
/* Updates the drying-rack grab handle. Tomba's facing, rotation, and swinging speed move it between its two
 * vertical bounds; release and impact phases animate and settle the child model. */
void f_UpdateDryingRackGrabHandle(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (a[0x2B] != 0) {
            a[0x46] = f_TestWrappedAngleSide(a[0x5F] << 4, 0x1A, 0);
            a[6] = 3;
            a[7] = 0;
            break;
        }
        switch (a[7]) {
        case 0:
            a[7] = 1;
            H_f12c(a, 0x52) = 0x40;
            H_f12c(a, 0x4C) = 0;
        case 1:
            H_f12c(P(a, 0xC0), 0xC) = (u32)rcos(H_f12c(a, 0x4C)) >> 6;
            H_f12c(a, 0x4C) = (U(a, 0x4C) + H_f12c(a, 0x52) * 3) & 0xFFF;
            break;
        case 2:
            H_f12c(a, 0x4C) = (U(a, 0x4C) + H_f12c(a, 0x52) * 8) & 0xFFF;
            break;
        }
        if (H_f12c(a, 0x4C) == 0) {
            a[7] = (rand() & 1) + 1;
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            a[6]++;
            a[0x5E] = 0;
            switch (t[0x168]) {
            case 0:
                H_f12c(a, 0x44) = 0x40;
                break;
            case 1:
                H_f12c(a, 0x44) = 0x60;
                break;
            case 2:
                H_f12c(a, 0x44) = 0x80;
                break;
            default:
                H_f12c(a, 0x44) = 0x100;
                break;
            }
            if (t[0x147] == 0) {
                H_f12c(a, 0x44) = -H_f12c(a, 0x44);
            }
        } else {
            u8 *q = g_Tomba;

            if (q[0x147] == 0) {
                H_f12c(P(a, 0xC0), 0xC) = U(q, 0x58);
            } else {
                H_f12c(P(a, 0xC0), 0xC) = -U(q, 0x58);
            }
            if (q[0x168] >= 3) {
                if (q[0x147] == 0) {
                    W_d1fb(a, 0x30) += H_f12c(a, 0x50) << 8;
                    a[0x5E] = 2;
                    if (H_f12c(a, 0x32) > H_f12c(a, 0x62)) {
                        H_f12c(a, 0x32) = H_f12c(a, 0x62);
                    }
                } else {
                    W_d1fb(a, 0x30) -= H_f12c(a, 0x50) << 8;
                    a[0x5E] = 1;
                    if (H_f12c(a, 0x32) < H_f12c(a, 0x60)) {
                        H_f12c(a, 0x32) = H_f12c(a, 0x60);
                    }
                }
            } else {
                a[0x5E] = 0;
            }
        }
        break;
    case 2:
        if (a[0x29] != 0) {
            a[6] = 1;
            a[7] = 0;
        } else if (f_SettleDryingRackGrabHandleRotation(a) != 0) {
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 3:
        if (DryingRackRelease(a)) {
            a[7] = 0;
            a[6]--;
        }
        break;
    }
}

u8 *f_SpawnDryingRackController(s32 a);
/* Lifecycle callback for the drying-rack grab handle. It loads the handle model and travel bounds, spawns the
 * linked drying-rack controller, and runs grab-handle motion while the scene is active. */
void f_HandleDryingRackGrabHandleActor(u8 *a)
{
    u8 *g;
    u8 *c;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x25) == 0) {
            *(s16 *)(a + 0x80) = 0x1E;
            *(s16 *)(a + 0x82) = 0x3C;
            *(s16 *)(a + 0x84) = 0x32;
            *(s16 *)(a + 0x86) = 0x64;
            *(s16 *)(a + 0x60) = -0x92E;
            *(s16 *)(a + 0x62) = -0x65E;
            *(s16 *)(a + 0x50) = 0x780;
            a[0] = 1;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[4]++;
            *(s16 *)(a + 0x32) += 0x80;
            g = (u8 *)&g_GameState;
            __asm__ volatile("");
            a[3] = 0;
            if (g[0x2A] == 0 || g[0x2B] != 0) {
                c = f_SpawnDryingRackController(a);
            } else {
                c = f_SpawnDryingRackController(a);
            }
            *(s32 *)(a + 0x10) = (s32)c;
        }
        break;
    case 1:
        if (g_IntroCutscene == 2 || g_Tomba_zone != 1) {
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateDryingRackGrabHandle(a);
                f_UpdateActorUnscaledModelTransforms(a);
            }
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

u8 *f_SpawnDryingRackController(s32 a);
/* Initializes the drying-rack scene actor's fixed configuration and spawns/stores its linked drying-rack
 * controller. */
void f_InitializeDryingRackSceneController(u8 *a)
{
    u8 *g = (u8 *)&g_GameState;
    u8 *c;

    H_f12c(a, 0x60) = -0x92E;
    H_f12c(a, 0x62) = -0x65E;
    H_f12c(a, 0x50) = 0x780;
    a[0x5E] = 0;
    a[3] = 0;
    if (g[0x2A] == 0 || g[0x2B] != 0) {
        c = f_SpawnDryingRackController(a);
    } else {
        c = f_SpawnDryingRackController(a);
    }
    W_d1fb(a, 0x10) = (s32)c;
}

extern s8 g_TombaX_s8Array[];
/* Shared Aquatic Plant callback. Dispatches initialization, idle, shape transitions, grabbed motion, release,
 * destruction, hit wobble, collision bounds, and model visibility. */
void f_HandleAquaticPlantActor(void *arg0) {
    u8 temp_a0;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_a0 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_a0) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeAquaticPlantActor(arg0);
        return;
    case 1:                                         /* switch 1 */
        temp_v1 = M2C_FIELD(arg0, u8 *, 3);
        if ((temp_v1 == temp_a0) || (temp_v1 == 5)) {
            if ((g_IntroCutscene == 2) || (g_Tomba_zone != temp_a0)) {
                goto block_13;
            }
        } else {
block_13:
            if (*((s16 *)g_TombaX_s8Array) < 0x4651) {
                f_TestAndQueueActorForRender(arg0);
            }
        }
        temp_v1_2 = M2C_FIELD(arg0, u8 *, 5);
        switch (temp_v1_2) {                        /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            f_UpdateAquaticPlantIdle(arg0);
            break;
        case 2:                                     /* switch 2 */
            f_UpdateAquaticPlantShapeTransition(arg0);
            break;
        case 3:                                     /* switch 2 */
            f_UpdateAquaticPlantGrabMotion(arg0);
            break;
        case 4:                                     /* switch 2 */
            f_ReleaseAquaticPlantGrab(arg0);
            break;
        }
        f_UpdateAquaticPlantRotationKick(arg0);
        f_UpdateAquaticPlantHitWobble(arg0);
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_DestroyAquaticPlant(arg0);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(arg0);
        break;
    }
}

extern s16 D_8014A6B4[][3];
extern u16 g_GroundYaw_u16;
/* Initializes one Aquatic Plant variant from its placement table, spawns trapped Small Fish for variants 0
 * and 2, suppresses already destroyed variants, and configures model scale and collision. */
void f_InitializeAquaticPlantActor(u8 *a) {
    s32 t;
    u8 *c;

    FH(0x2E) = D_8014A6B4[a[3]][0];
    FH(0x32) = D_8014A6B4[a[3]][1];
    FH(0x36) = D_8014A6B4[a[3]][2];
    if (a[3] == 0 || a[3] == 2) {
        M2C_FIELD(a, u8 **, 0x14) = f_SpawnSmallFishActor(a, 0, a[3]);
    }
    if ((D_800BF9CC >> a[3]) & 1) {
        a[4] = 3;
        return;
    }
    switch (a[3]) {
    case 0:
    case 5:
        if (f_InitializeSinglePartActorModel(a, 0xC, 4) != 0) {
            return;
        }
        FH(0x62) = 1;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x38) = 0x1000;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x3A) = 0x1000;
        FH(0x64) = 0x1000;
        FH(0x66) = 0x1000;
        FH(0x6A) = 0;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        if (f_InitializeSinglePartActorModel(a, 0xC, 5) != 0) {
            return;
        }
        FH(0x62) = 0;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x38) = 0xC00;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x3A) = 0x999;
        FH(0x64) = 0xC00;
        FH(0x66) = 0x999;
        FH(0x6A) = 1;
        break;
    }
    a[0] = 1;
    FH(0xBC) = 0x1000;
    FH(0xBA) = 0x1000;
    FH(0xB8) = 0x1000;
    FH(0x40) = 0x14;
    c = M2C_FIELD(a, u8 **, 0xC0);
    FH(0x68) = 0;
    FH(0x6C) = 0;
    FH(0x76) = 0;
    FH(0x78) = 0;
    FH(0x7A) = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0x5F] = 0;
    a[4]++;
    M2C_FIELD(c, s16 *, 0x3C) = M2C_FIELD(c, u16 *, 0x38);
    f_UpdateAquaticPlantCollisionBounds(a);
    if (f_ResolveActorTerrainSurfaceOrientation(a) != 0) {
        FH(0x56) = g_GroundYaw_u16;
        if ((u32)(a[3] - 3) >= 2) {
            FH(0x58) = g_GroundPitch & 0xFFF;
        }
    }
    f_UpdateActorScaledOffsetModelTransforms(a);
}

extern s8 g_FrameCounter[];
typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_8014A684[];
/* Updates the plant's idle scale animation, synchronizes linked orientation state, and enters grabbed motion
 * after valid contact. */
void f_UpdateAquaticPlantIdle(u8 *a) {
    s16 i;

    switch (a[6]) {
    case 0:
        if (--M2C_FIELD(a, s16 *, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)g_FrameCounter & 0xF)) {
            M2C_FIELD(a, s16 *, 0xB8) = D_8014A684[M2C_FIELD(a, s16 *, 0x7A)].x;
            M2C_FIELD(a, s16 *, 0xBA) = D_8014A684[M2C_FIELD(a, s16 *, 0x7A)].y;
            M2C_FIELD(a, s16 *, 0xBC) = D_8014A684[M2C_FIELD(a, s16 *, 0x7A)].z;
            M2C_FIELD(a, s16 *, 0x7A) = (M2C_FIELD(a, s16 *, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)f_SyncAquaticPlantLinkedState(a) == 0 && (s16)f_ClassifyAquaticPlantContact(a) == 1) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
}

extern u16 g_A00AquaticPlantIndexedPickupMap[];
extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define PART0(a) (*(u8 **)((a) + 0xC0))
/* Consumes plant hit/contact input and applies a damped alternating rotation wobble, optional linked effect,
 * and impact sound. */
void f_UpdateAquaticPlantHitWobble(u8 *a)
{
    u8 *c = NULL;
    s16 k;

    switch (H_f12c(a, 0x76)) {
    case 0:
        if (a[0x2B] != 0) {
            H_f12c(a, 0x76)++;
        }
        break;
    case 1:
        if (a[0x2B] & 0x80) {
            H_f12c(a, 0x4C) = 0x200;
            H_f12c(a, 0x48) = 0x200;
            if (H_f12c(a, 0x62) == 0) {
                goto damp;
            }
            if (a[3] & 0xC0) {
                k = g_A00AquaticPlantIndexedPickupMap[(a[3] & 0x3F) + 6];
            } else {
                k = g_A00AquaticPlantIndexedPickupMap[a[3]];
            }
            if (k != -1) {
                c = f_SpawnAreaIndexedPersistentPickupOnce(a, k);
            }
        } else {
            H_f12c(a, 0x4C) = 0x180;
            H_f12c(a, 0x48) = 0x180;
        }
        if (H_f12c(a, 0x62) == 0) {
damp:
            H_f12c(a, 0x4C) -= 0x80;
            H_f12c(a, 0x48) -= 0x80;
        }
        H_f12c(a, 0x52) = -8;
        if (f_TestWrappedAngleSide(a[0x46] << 4, H_f12c(a, 0x56), 1) != 0) {
            H_f12c(a, 0x4C) = -H_f12c(a, 0x4C);
            H_f12c(a, 0x52) = -H_f12c(a, 0x52);
        }
        if (c != NULL) {
            H_f12c(c, 0x78) = H_f12c(a, 0x4C);
        }
        a[0x2B] = 0;
        a[0x5F] = 1;
        if (a[1] != 0) {
            f_PlaySoundEffect(0xF, -5, 0);
        }
        H_f12c(a, 0x76)++;
        break;
    case 2:
        H_f12c(PART0(a), 0xC) += H_f12c(a, 0x4C);
        if (H_f12c(PART0(a), 0xC) < -H_f12c(a, 0x48) || H_f12c(a, 0x48) < H_f12c(PART0(a), 0xC)) {
            if (H_f12c(a, 0x4C) > 0) {
                H_f12c(PART0(a), 0xC) = H_f12c(a, 0x48);
            } else {
                H_f12c(PART0(a), 0xC) = -H_f12c(a, 0x48);
            }
            H_f12c(a, 0x48) -= 0x18;
            if (H_f12c(a, 0x48) <= 0) {
                H_f12c(PART0(a), 0xC) = 0;
                H_f12c(a, 0x76) = 0;
                break;
            }
            if (H_f12c(a, 0x48) < 0xA1) {
                a[0x5F] = 0;
            }
            H_f12c(a, 0x4C) = -H_f12c(a, 0x4C);
            H_f12c(a, 0x52) = -H_f12c(a, 0x52);
        }
        H_f12c(a, 0x4C) += H_f12c(a, 0x52);
        if ((u16)(H_f12c(a, 0x4C) - 1) < 0x5F) {
            H_f12c(a, 0x4C) = 0x60;
        } else if (H_f12c(a, 0x4C) < 0) {
            if (H_f12c(a, 0x4C) >= -0x5F) {
                H_f12c(a, 0x4C) = -0x60;
            }
        }
        break;
    }
    if (a[0x2B] != 0) {
        H_f12c(a, 0x76) = 1;
    }
}

#define W_5ed0(p, o) (*(u8 **)((u8 *)(p) + (o)))
/* Interpolates the plant child model between its two configured scale states, changes model data at threshold
 * crossings, and returns to grabbed-motion handling at the target. */
void f_UpdateAquaticPlantShapeTransition(u8 *a)
{
    s8 snd;

    U(W_5ed0(a, 0xC0), 0x38) += U(a, 0x4E);
    U(W_5ed0(a, 0xC0), 0x3A) += U(a, 0x50);
    snd = 0;
    switch (a[6]) {
    case 0:
        if (U(W_5ed0(a, 0xC0), 0x38) >= H_f12c(a, 0x64)) {
            U(W_5ed0(a, 0xC0), 0x38) = U(a, 0x64);
            U(W_5ed0(a, 0xC0), 0x3A) = U(a, 0x66);
            f_ConfigureAquaticPlantMotion(a, 1);
            a[5] = 3;
            a[6] = 1;
        } else if (U(W_5ed0(a, 0xC0), 0x38) >= 0xE00 && H_f12c(a, 0x6A) != 0) {
            snd = 4;
            H_f12c(a, 0x6A) = 0;
        }
        break;
    case 1:
        if (H_f12c(a, 0x64) >= U(W_5ed0(a, 0xC0), 0x38)) {
            U(W_5ed0(a, 0xC0), 0x38) = U(a, 0x64);
            U(W_5ed0(a, 0xC0), 0x3A) = U(a, 0x66);
            f_ConfigureAquaticPlantMotion(a, 1);
            a[5] = 3;
            a[6] = 0;
        } else if (U(W_5ed0(a, 0xC0), 0x38) < 0xE00 && H_f12c(a, 0x6A) == 0) {
            snd = 5;
            do {
                H_f12c(a, 0x6A) = 1;
            } while (0);
        }
        break;
    }
    if (snd != 0) {
        f_SetActorPartModel(W_5ed0(a, 0xC0), 0xC, snd);
    }
    U(W_5ed0(a, 0xC0), 0x3C) = U(W_5ed0(a, 0xC0), 0x38);
    f_UpdateAquaticPlantCollisionBounds(a);
    f_ClassifyAquaticPlantContact(a);
}

extern u8 g_Tomba[];
/* Oscillates plant scale while Tomba is attached, adjusts Tomba's depth during one motion half, and restores
 * the idle shape when contact ends. */
void f_UpdateAquaticPlantGrabMotion(u8 *a)
{
    s32 r = 0;
    s32 t;
    u8 *g;

    switch (a[6]) {
    case 0:
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) += M2C_FIELD(a, u16 *, 0x4E);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) -= M2C_FIELD(a, u16 *, 0x50);
        if (M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) < M2C_FIELD(a, s16 *, 0x74) - M2C_FIELD(a, s16 *, 0x40)) {
            M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x74) - M2C_FIELD(a, s16 *, 0x40);
            r = 1;
        }
        t = r;
        break;
    case 1:
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) -= M2C_FIELD(a, u16 *, 0x4E);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) += M2C_FIELD(a, u16 *, 0x50);
        if (M2C_FIELD(a, s16 *, 0x74) + M2C_FIELD(a, s16 *, 0x40) < M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A)) {
            M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x74) + M2C_FIELD(a, s16 *, 0x40);
            r = 1;
        }
        t = r;
        break;
    default:
        t = r;
    }
    if (t) {
        M2C_FIELD(a, s16 *, 0x40) -= M2C_FIELD(a, s16 *, 0x4A);
        if (M2C_FIELD(a, s16 *, 0x40) <= 0) {
            M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x74);
            if (M2C_FIELD(a, s16 *, 0x68) == 1 || M2C_FIELD(a, s16 *, 0x6C) != 0) {
                M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
                M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
                a[5] = 0;
                a[6] = 0;
                M2C_FIELD(a, s16 *, 0x40) = 0x14;
            } else {
                a[5] = 4;
            }
            return;
        }
        a[6] = 1 - a[6];
    }
    if (M2C_FIELD(a, s16 *, 0x6C) == 0) {
        if (a[0x5E] == 0) {
            if (a[0x29] != 0 && a[6] == 0) {
                g = g_Tomba;
                if (!(g[0x145] & 1) && g[0x164] == 0) {
                    M2C_FIELD(g, u16 *, 0x32) += 5;
                }
            }
        } else {
            f_ConfigureAquaticPlantMotion(a, a[0x5E]);
            a[6] = 1;
            M2C_FIELD(a, s16 *, 0x6C) = 1;
        }
    } else if ((s16)f_ClassifyAquaticPlantContact(a)) {
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
        f_ConfigureAquaticPlantMotion(a, 0);
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
    if (M2C_FIELD(a, s16 *, 0x50) > 0x20) {
        M2C_FIELD(a, s16 *, 0x50)--;
    }
    f_UpdateAquaticPlantCollisionBounds(a);
}

/* Plays the variant-specific destruction effects, starts event 0x7F, sets the plant variant bit, increments
 * the destroyed count, and shows custom message 0x6E/0x41 after ten plants. */
void f_DestroyAquaticPlant(u8 *a)
{
    u8 *p = a + 0x2C;

    if (H_f12c(a, 0x62) == 0) {
        f_SpawnEffectTemplateInstances(W_d1fb(W_d1fb(a, 0xC0), 0x40), p, 0x700, 0x34);
        f_PlaySoundEffect(0xC, 0, 0);
        H_f12c(a, 0x32) -= 0x64;
        f_SpawnEffectTemplateInstances(W_d1fb(W_d1fb(a, 0xC0), 0x40), p, 0x700, 0x3C);
    } else {
        f_SpawnEffectTemplateInstances(W_d1fb(W_d1fb(a, 0xC0), 0x40), p, 0xA00, 0x24);
        f_PlaySoundEffect(0xC, 0, 0);
        H_f12c(a, 0x32) -= 0x96;
        f_SpawnEffectTemplateInstances(W_d1fb(W_d1fb(a, 0xC0), 0x40), p, 0xA00, 0x2C);
    }
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState_u8Array_2[0x15C] |= 1 << a[3];
        g_GameState_u8Array_2[0x1C1]++;
        if (g_GameState_u8Array_2[0x1C1] >= 0xA) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    a[4] = 3;
}

/* Derives a plant shape state from its linked scenery controller's orientation and starts the matching scale
 * transition when that state changes. */
s32 f_SyncAquaticPlantLinkedState(u8 *a)
{
    u8 *e;
    s16 v;
    s16 r;

    if (a[3] & 0xC0) {
        return 0;
    }
    e = *(u8 **)(a + 0x10);
    if (H_f12c(e, 0x78) != 0) {
        H_f12c(a, 0x68) = 1;
    } else {
        H_f12c(a, 0x68) = 0;
    }
    v = H_f12c(*(u8 **)(e + 0xC4), 8);
    if (v > 0x800) {
        v |= 0xF000;
    }
    r = v >= (s16)((H_f12c(e, 0x64) + H_f12c(e, 0x66)) / 2);
    if (a[3] != (e[0x62] & 0x7F)) {
        r = 1 - r;
    }
    if (a[3] == 5) {
        r = 1 - r;
    }
    if (r != H_f12c(a, 0x62)) {
    a[5] = 2;
    if (r != 0) {
        H_f12c(a, 0x64) = 0x1000;
        H_f12c(a, 0x66) = 0x1000;
        H_f12c(a, 0x4E) = 0x30;
        a[6] = 0;
        H_f12c(a, 0x50) = 0x48;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x90, 0, 0);
        }
    } else {
        a[6] = 1;
        H_f12c(a, 0x64) = 0xC00;
        H_f12c(a, 0x66) = 0x999;
        H_f12c(a, 0x4E) = -0x30;
        H_f12c(a, 0x50) = -0x48;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x91, 0, 0);
        }
    }
    H_f12c(a, 0x62) = r;
    return 1;
    }
    return 0;
}

void f_HandleAquaticPlantActor();
/* Spawns one or two Aquatic Plant actors from a placement record. The low seven bits select the first
 * variant; placement flag bit 1 adds the adjacent variant. Both use the shared plant callback. */
void f_SpawnAquaticPlantActors(u8 *a) {
    s32 k;
    s16 n;
    u8 *p;
    u16 f = *(u16 *)(a + 0x62);

    if ((f & 0xFF) == 0xFF) {
        return;
    }
    k = f & 0x7F;
    n = k;
    p = f_AllocateActor(a, 1, 4, 3);
    if (p != NULL) {
        p[3] = n;
        *(void **)(p + 0x1C) = f_HandleAquaticPlantActor;
    }
    if ((*(s32 *)(a + 0x60) & 0x800002) == 2) {
        n = k + 1;
        p = f_AllocateActor(a, 1, 4, 3);
        if (p != NULL) {
            *(void **)(p + 0x1C) = f_HandleAquaticPlantActor;
            p[3] = n;
        }
    }
}

/* Starts the plant's return-to-idle motion after its active contact flag clears. */
void f_ReleaseAquaticPlantGrab(u8 *a)
{
    if (a[0x29] == 0) {
        f_ConfigureAquaticPlantMotion(a, 1);
        a[5] = 3;
        a[6] = 1;
        *(s16 *)(a + 0x6C) = 1;
    }
}

#define P0(a) M2C_FIELD(a, u8 **, 0xC0)
typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
#define H(o) h[(o) / 2]
/* Applies and damps the short child-model rotation kick selected by plant contact direction, resetting it on
 * renewed contact. */
void f_UpdateAquaticPlantRotationKick(u8 *a) {
    switch (F16(a, 0x78)) {
    case 1:
        F16(P0(a), 0xC) = FU16(P0(a), 0xC) + FU16(P0(a), 0x14);
        F16(P0(a), 0x14) -= 8;
        if (F16(P0(a), 0x14) < -0x20) {
            F16(a, 0x78) = 0;
            F16(P0(a), 0xC) = 0;
        }
        break;
    case 2:
        F16(P0(a), 0xC) = FU16(P0(a), 0xC) - FU16(P0(a), 0x14);
        F16(P0(a), 0x14) -= 8;
        if (F16(P0(a), 0x14) < -0x20) {
            F16(a, 0x78) = 0;
            F16(P0(a), 0xC) = 0;
        }
        break;
    }
    if (a[0x2B] != 0) {
        F16(a, 0x78) = 0;
        F16(P0(a), 0xC) = 0;
    }
}

/* Configures scale velocity, amplitude, center, and step size for the plant's idle, grabbed, or fast-return
 * motion modes. */
void f_ConfigureAquaticPlantMotion(ActorH *a, s16 k) {
    a->H(0x50) = a->H(0x4E) = a->H(0x62) * 32 + 0x30;
    switch (k) {
    case 0:
        a->H(0x4A) = 0x10;
        a->H(0x74) = a->H(0x66) - (a->H(0x66) >> 4);
        a->H(0x40) = a->H(0x66) >> 5;
        break;
    case 1:
        a->H(0x4A) = 0x20;
        a->H(0x74) = a->H(0x66);
        a->H(0x40) = a->H(0x66) >> 5;
        a->H(0x40) += a->H(0x66) >> 6;
        break;
    case 2:
        a->H(0x4A) = 0x40;
        a->H(0x74) = a->H(0x66);
        a->H(0x40) = a->H(0x66) >> 3;
        a->H(0x4E) += 0x70;
        a->H(0x50) += 0x70;
        break;
    }
}

/* Converts the plant's current contact and movement direction into a rotation-kick state and returns 0, 1, or
 * 2 for no contact, normal contact, or alternate linked state. */
s32 f_ClassifyAquaticPlantContact(u8 *a) {
    if (a[0x29] != 0) {
        if (M2C_FIELD(a, s16 *, 0x78) == 0) {
            if (M2C_FIELD(a, s16 *, 0x44) > 0) {
                M2C_FIELD(a, s16 *, 0x78) = 1;
                M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x14) = 0x20;
            } else if (M2C_FIELD(a, s16 *, 0x44) < 0) {
                M2C_FIELD(a, s16 *, 0x78) = 2;
                M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x14) = 0x20;
            }
        }
        if (M2C_FIELD(a, s16 *, 0x68) == 0) {
            return 1;
        }
        return 2;
    }
    return 0;
}

/* Scales the plant's horizontal and vertical collision bounds from the child model's current X/Y scale and
 * variant dimensions. */
void f_UpdateAquaticPlantCollisionBounds(u8 *a) {
    s32 k1, k2, t;

    if (a[3] == 5) {
        k1 = 0x76;
        k2 = 0xF5;
    } else {
        k1 = 0x80;
        k2 = 0x113;
    }
    t = (k1 * M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x38)) >> 12;
    M2C_FIELD(a, s16 *, 0x80) = t;
    M2C_FIELD(a, s16 *, 0x82) = t << 1;
    t = (k2 * M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x3A)) >> 12;
    M2C_FIELD(a, s16 *, 0x84) = t;
    M2C_FIELD(a, s16 *, 0x86) = t << 1;
}

#define SWH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define SWU(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define PP(p) (*(u8 **)((u8 *)(p) + 0xC0))
extern s16 D_8014A6E4[];
extern s16 D_8014A6F4[][2];
static inline s32 swing_hit(u8 *a) {
    if (a[0x2B] != 0) {
        a[6] = 4;
        if (f_TestWrappedAngleSide(a[0x5F] << 4, SWH(a, 0x56), 0)) {
            SWH(a, 0x44) = 0x100;
        } else {
            SWH(a, 0x44) = -0x100;
        }
        a[0x2B] = 0;
        return 1;
    }
    return 0;
}
/* Updates a one-segment grab swing. It animates idle rotation, tracks Tomba's rotation and swinging speed
 * while attached, then applies direction-dependent release velocity and damped settling. */
void f_UpdateSingleSegmentSwingMotion(u8 *a) {
    u8 *t = g_Tomba;
    s16 ang;
    s16 vel;

    if (SWH(a, 0x62) != 0) {
        SWH(a, 0x62) = 0;
        SWH(a, 0x32) = D_8014A6E4[a[3]];
        a[6] = 0;
        SWH(PP(a), 0xC) = 0;
        SWH(a, 0x44) = 0;
    }
    switch (a[6]) {
    case 0:
        SWH(a, 0x42) = 0;
        a[6] = 1;
    case 1:
        if (a[0x29] == 0) {
            if (swing_hit(a)) {
                break;
            }
            if (a[0x46] != 0) {
                a[0x46]--;
                break;
            }
            SWH(PP(a), 0xC) = (u32)rcos(SWH(a, 0x42)) >> 5;
            SWH(a, 0x42) += 0x44 + (rand() >> 8);
            break;
        }
        a[6] = 2;
    case 2:
        if (a[0x29] == 0) {
            a[6] = 3;
            break;
        }
        if (t[0x147] != 0) {
            SWH(PP(a), 0xC) = -SWH(t, 0x58);
        } else {
            SWH(PP(a), 0xC) = SWH(t, 0x58);
        }
        if (t[0x168] >= 3) {
            if (t[0x147] != 0) {
                SWH(a, 0x32) -= (t[0x168] - 2) * 6;
            } else {
                SWH(a, 0x32) += (t[0x168] - 2) * 6;
            }
            if (SWH(a, 0x32) < D_8014A6F4[a[3]][1]) {
                SWH(a, 0x32) = D_8014A6F4[a[3]][1];
            }
            if (D_8014A6F4[a[3]][0] < SWH(a, 0x32)) {
                SWH(a, 0x32) = D_8014A6F4[a[3]][0];
            }
        }
        break;
    case 3:
        switch (t[0x168]) {
        case 0:
            SWH(a, 0x44) = 0x20;
            break;
        case 1:
            SWH(a, 0x44) = 0x30;
            break;
        case 2:
            SWH(a, 0x44) = 0x40;
            break;
        default:
            SWH(a, 0x44) = 0x80;
            break;
        }
        if (t[0x147] != 0) {
            SWH(a, 0x44) = -SWH(a, 0x44);
        }
        a[6] = 4;
    case 4:
        if (a[0x29] != 0) {
            a[6] = 1;
            break;
        }
        if (swing_hit(a)) {
            break;
        }
        vel = SWH(a, 0x44);
        ang = SWH(PP(a), 0xC);
        ang += vel;
        if ((u16)(ang + 0x800) > 0x1000) {
            ang &= 0xFFF;
            if (ang > 0x800) {
                ang |= 0xF000;
            }
        }
        if (vel > 0) {
            vel -= 8;
            if (vel < 0) {
                vel = 0;
            }
        } else {
            vel += 8;
            if (vel > 0) {
                vel = 0;
            }
        }
        if (ang > 0) {
            vel -= 0x14;
        } else {
            vel += 0x14;
        }
        if (abs(ang) < 0x20 && abs(vel) < 0x14) {
            ang = 0;
            vel = 0;
            a[6] = 0;
        }
        SWH(a, 0x44) = vel;
        SWH(PP(a), 0xC) = ang;
        break;
    }
}

/* Lifecycle callback for the one-segment grab swing. It allocates the segment model, initializes the variant
 * height, updates swing motion while in range, and resets or cleans up outside the supported scene state. */
void f_HandleSingleSegmentSwingActor(u8 *a)
{
    s16 v;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x14) != 0) {
            break;
        }
        a[0x2A] = 0x22;
        M2C_FIELD(a, s16 *, 0x80) = 0x1E;
        M2C_FIELD(a, s16 *, 0x82) = 0x3C;
        M2C_FIELD(a, s16 *, 0x84) = 0x32;
        a[4] = 1;
        a[0] = 1;
        a[0x29] = 0;
        a[0x46] = 0;
        M2C_FIELD(a, s16 *, 0x86) = 0x64;
        f_ResolveActorAreaPlanePosition(a);
        M2C_FIELD(a, s16 *, 0x42) = 0;
        v = D_8014A6E4[a[3]];
        M2C_FIELD(a, s16 *, 0x60) = -0xC8;
        M2C_FIELD(a, s16 *, 0x32) = v;
        break;
    case 1:
        f_UpdateSingleSegmentSwingMotion(a);
        if (g_Tomba_zone < 0x1C) {
            M2C_FIELD(a, s16 *, 0x62) = 1;
            break;
        }
        if (g_Tomba_zone == 0x22) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        } else if (f_TestAndQueueActorForRenderWithYOffset(a, M2C_FIELD(a, s16 *, 0x60)) == 0) {
            M2C_FIELD(a, s16 *, 0x62) = 1;
            break;
        }
        f_ResolveActorAreaPlanePosition(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[2];
} TwoPartActor;
#define PARTS_013d(p) (((TwoPartActor *)(p))->parts)
/* Lifecycle callback for an unidentified two-part outdoor scenery actor. It loads two models and eases their
 * local rotations toward distance- and contact-selected targets. */
void f_HandleA00TwoPartReactiveSceneryActor(u8 *a)
{
    s32 i;
    s32 d;
    s16 t0;
    s16 t1;
    s16 v;
    u8 *q;

    switch (a[4]) {
    case 0:
        a[8] = 2;
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        H_f12c(a, 0x82) = 0x8C;
        H_f12c(a, 0x80) = 0x8C;
        H_f12c(a, 0x84) = 0xA;
        a[9] = 2;
        a[4] = 1;
        a[0] = 1;
        a[0xD] = 0;
        a[0xB] = 0;
        H_f12c(a, 0x86) = 0x46;
        for (i = 0; i < 2; i++) {
            q = f_AllocateActorModelPart();
            PARTS_013d(a)[i] = q;
            H_f12c(q, 6) = i - 1;
            if (i == 0) {
                H_f12c(PARTS_013d(a)[0], 0) = 0;
            } else {
                H_f12c(PARTS_013d(a)[i], 0) = -0x8C;
            }
            H_f12c(PARTS_013d(a)[i], 2) = 0;
            H_f12c(PARTS_013d(a)[i], 4) = 0;
            W_d1fb(PARTS_013d(a)[i], 8) = 0;
            W_d1fb(PARTS_013d(a)[i], 0xC) = 0;
            f_SetActorPartModel(PARTS_013d(a)[i], 0xC, i);
        }
        break;
    case 1:
        switch (a[0x29]) {
        case 0:
        default:
            t0 = 0;
            t1 = t0;
            break;
        case 1:
            d = f_ApproximateVectorLength2D(g_TombaX - W_d1fb(PARTS_013d(a)[0], 0x2C), g_TombaZ - W_d1fb(PARTS_013d(a)[0], 0x34));
            if (d < 0x3C) {
                t0 = 0;
                t1 = t0;
            } else if (d < 0x8C) {
                t0 = (u32)-d >> 1;
                t1 = 0;
            } else {
                t0 = -0x46;
                t1 = (u32)(0x8C - d) >> 1;
            }
            break;
        case 2:
            t0 = -0x46;
            t1 = t0;
            break;
        }
        v = H_f12c(PARTS_013d(a)[0], 0xC);
        if (v != t0) {
            if (v < t0) {
                v += 5;
                if (t0 < v) {
                    v = t0;
                }
            } else {
                v -= 5;
                if (v < t0) {
                    v = t0;
                }
            }
            H_f12c(PARTS_013d(a)[0], 0xC) = v;
        }
        v = H_f12c(PARTS_013d(a)[1], 0xC);
        if (v != t1) {
            if (v < t1) {
                v += 10;
                if (t1 < v) {
                    v = t1;
                }
            } else {
                v -= 10;
                if (v < t1) {
                    v = t1;
                }
            }
            H_f12c(PARTS_013d(a)[1], 0xC) = v;
        }
        if (g_Tomba_zone < 0x16) {
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Draws the net bridge as repeated 0x78-unit textured strip segments plus a final partial segment from the
 * controller's screen-space endpoints. */
void f_DrawNetBridgeStrip(u8 *a, s16 len)
{
    ColumnPrim p;
    ColumnVec v[4];
    s32 step;
    s32 i;
    s32 n;
    s32 r;
    s32 w;
    s16 ww;
    u16 t0, t1, t2, t3;

    ww = H_f12c(a, 0x6C);
    step = 0x78;
    p.code = 0x2D;
    n = len / step;
    r = len % step;
    p.tpage = U(a, 0x60);
    p.clut = U(a, 0x62);
    t0 = U(a, 0x64);
    t1 = U(a, 0x66);
    t2 = U(a, 0x68);
    t3 = U(a, 0x6A);
    p.r0 = 0x80;
    p.g0 = 0x80;
    p.b0 = 0x80;
    w = ww / 2;
    v[0].vx = -w;
    v[1].vx = w;
    v[2].vx = -w;
    v[3].vx = w;
    v[0].vy = 0;
    v[1].vy = 0;
    v[2].vy = -0x78;
    v[3].vy = -0x78;
    v[0].vz = 0;
    v[1].vz = 0;
    v[2].vz = 0;
    v[3].vz = 0;
    p.uv0 = t0;
    p.uv1 = t1;
    p.uv2 = t2;
    p.uv3 = t3;
    for (i = 0; i < n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(&p, v, -8);
        v[0].vy -= step;
        v[1].vy -= step;
        v[2].vy -= step;
        v[3].vy -= step;
    }
    v[2].vy = v[0].vy - r;
    v[3].vy = v[1].vy - r;
    f_ProjectAndQueueFourVertexPrimitive(&p, v, -8);
}

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } PO_e93d;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } WMtx;
typedef struct { u8 pad[0x28]; u8 f28[0x14]; s32 t[3]; } WCam;
#define PTI(a, i) (((PO_e93d *)(a))->parts[i])
extern WMtx g_ScratchMatrix0_WMtx;
extern WCam g_Camera_WCam;
/* Resident-called Net Bridge render callback. It derives four endpoints from the first and last bridge
 * segments and draws four oriented support strips to fixed world anchors. */
void f_DrawNetBridgeSupportStrips(u8 *a) {
    s32 i;
    u8 *q;
    s16 dy, dz;
    s32 len;
    s32 ang;
    WMtx *m;
    WCam *c;
    s16 *p;
    s16 *r;
    s16 z;

    if (g_Tomba_zone == 1) {
        if (g_TombaX < 0x2A95) {
            goto skip;
        }
        f_DrawActorModelByRenderMode(a);
    } else {
        f_DrawActorModelByRenderMode(a);
    }
skip:
    for (i = 0; i < 4; i++) {
        p = g_ScratchVectorA;
        r = g_ScratchVectorB;
        m = &g_ScratchMatrix0_WMtx;
        if (i == 0) {
            q = PTI(a, 0);
            p[0] = *(u16 *)(q + 0x2C) - 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x76C;
            r[2] = 0x1130;
            p[2] = z;
        } else if (i == 1) {
            q = PTI(a, 0);
            p[0] = *(u16 *)(q + 0x2C) + 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x76C;
            r[2] = 0x1130;
            p[2] = z;
        } else if (i == 2) {
            q = PTI(a, a[8]);
            p[0] = *(u16 *)(q + 0x2C) - 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x8CA;
            r[2] = 0x16AC;
            p[2] = z;
        } else if (i == 3) {
            q = PTI(a, a[8]);
            p[0] = *(u16 *)(q + 0x2C) + 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x8CA;
            r[2] = 0x16AC;
            p[2] = z;
        }
        dy = r[1] - p[1];
        dz = r[2] - p[2];
        len = SquareRoot0(dy * dy + dz * dz);
        ang = ratan2(-dz, -dy);
        f_SetIdentityMatrix(m);
        RotMatrixX((s16)ang, m);
        MulMatrix2(g_Camera_WCam.f28, m);
        ApplyMatrix(g_Camera_WCam.f28, p, m->t);
        m->t[0] += g_Camera_WCam.t[0];
        m->t[1] += g_Camera_WCam.t[1];
        m->t[2] += g_Camera_WCam.t[2];
        SetRotMatrix(m);
        SetTransMatrix(m);
        f_DrawNetBridgeStrip(a, len);
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[16];
} BridgeActor;
#define BPARTS(p) (((BridgeActor *)(p))->parts)
extern u16 D_800E8046;
extern u16 D_8014A76C[];
/* Runs the bridge collapse sequence after g_NetBridgeCutscene reaches 0x0E. It drives camera, translation,
 * rotation, child segments, bounce, and finally sets stage 0x0F. */
void f_AnimateNetBridgeCollapse(u8 *a)
{
    u8 *e;
    u8 *q;
    s16 i;
    s32 j;
    s32 v;
    s16 h;
    s32 u;

    switch (a[6]) {
    case 0:
        if (g_GameState_u8Array_2[0x16D] != 0xE) {
            break;
        }
        f_UnlockWarpDestinationAndAreaDoor(g_GameState_u8Array_2[0], 1);
        H_f12c(a, 0x40) = 0x3C;
        e = g_CameraState_u8Array;
        a[6]++;
        e[0x64] = 0xA;
        H_f12c(e, 0x3A) = U(a, 0x2E);
        H_f12c(e, 0x3E) = U(a, 0x32);
        H_f12c(e, 0x42) = U(a, 0x36) + 0x12C;
        break;
    case 1:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) == 0) {
            H_f12c(a, 0x40) = 0x5A;
            a[6]++;
        }
        break;
    case 2:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) == 0) {
            H_f12c(a, 0x40) = 0x3C;
            a[6]++;
        }
        W_d1fb(a, 0x30) -= 0x9D555;
        D_800E8046 = U(a, 0x32);
        break;
    case 3:
        H_f12c(a, 0x40)--;
        if (H_f12c(a, 0x40) == 0) {
            a[6]++;
        }
        W_d1fb(a, 0x30) -= 0xEC000;
        W_d1fb(a, 0x34) -= 0x48000;
        H_f12c(a, 0x54) = (U(a, 0x54) + 4) & 0xFFF;
        D_800E8046 = U(a, 0x32);
        for (i = 0; i < a[8]; i++) {
            q = BPARTS(a)[i];
            if (H_f12c(q, 8) != 0) {
                if (H_f12c(q, 8) < 0x801) {
                    H_f12c(q, 8) = (U(q, 8) - 2) & 0xFFE;
                } else {
                    H_f12c(q, 8) = (U(q, 8) + 2) & 0xFFE;
                }
            }
        }
        break;
    case 4:
        q = BPARTS(a)[0];
        H_f12c(q, 8) += U(a, 0x54);
        H_f12c(BPARTS(a)[0], 8) &= 0xFFF;
        H_f12c(a, 0x2E) = 0x3845;
        H_f12c(a, 0x32) = -0x794;
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x36) = 0x1176;
        for (j = 0; j < a[8]; j++) {
            H_f12c(BPARTS(a)[j], 8) = D_8014A76C[j];
        }
        H_f12c(a, 0x4A) = 0x18;
        H_f12c(a, 0x50) = -4;
        a[6]++;
    case 5:
    case 6:
        H_f12c(a, 0x32) += U(a, 0x4A);
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (H_f12c(a, 0x4A) < -0x17) {
            H_f12c(a, 0x4A) = 0x18;
            a[6]++;
            H_f12c(a, 0x50) -= 4;
        }
        break;
    case 7:
        a[0] = 1;
        D_800BF9DD = 0xF;
        a[6] = 0;
        a[5]++;
        break;
    }
}

/* Applies the collapsed bridge's vertical spring response from Tomba contact, velocity, and impact flags,
 * then clears the per-frame bridge contact flag. */
void f_UpdateCollapsedNetBridgeMotion(u8 *a)
{
    u8 *g;

    if (D_1F80027A != 0) {
        return;
    }
    g = g_Tomba;
    switch (a[6]) {
    case 0:
        if (a[0x29] == 1) {
            if (H_f12c(g, 0x44) != 0) {
                H_f12c(a, 0x4A) = 0x10;
                a[6] = 1;
                H_f12c(a, 0x50) = -4;
            } else if (g[0x145] == 1) {
                a[6] = 3;
                H_f12c(a, 0x4A) = 0x18;
                H_f12c(a, 0x50) = -4;
            }
        } else if (a[0x29] == 2) {
            a[6] = 3;
            H_f12c(a, 0x4A) = 0x18;
            H_f12c(a, 0x50) = -4;
        }
        break;
    case 1:
        H_f12c(a, 0x32) += U(a, 0x4A);
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (H_f12c(a, 0x4A) < -0xF) {
            a[6]++;
            H_f12c(a, 0x50) *= -1;
        }
        break;
    case 2:
        H_f12c(a, 0x32) += U(a, 0x4A);
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (H_f12c(a, 0x4A) >= 0x10) {
            a[6] = 0;
        }
        break;
    case 3:
        H_f12c(a, 0x32) += U(a, 0x4A);
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (H_f12c(a, 0x4A) < -0x17) {
            a[6]++;
            H_f12c(a, 0x50) *= -1;
        }
        break;
    case 4:
        H_f12c(a, 0x32) += U(a, 0x4A);
        H_f12c(a, 0x4A) += U(a, 0x50);
        if (H_f12c(a, 0x4A) >= 0x18) {
            a[6] = 1;
            H_f12c(a, 0x4A) = 0x10;
            H_f12c(a, 0x50) = -4;
        }
        break;
    }
    a[0x29] = 0;
}

/* Finds the bridge segment under Tomba, projects Tomba onto its slope, clears downward velocity, and records
 * contact direction on both actors. */
void f_ResolveTombaOnNetBridge(u8 *a, u8 *b)
{
    s32 r;
    s16 idx;
    s32 i;
    s32 d;
    s32 m;
    s32 pos;
    s32 st;
    u16 h;
    u8 *e;

    if (a[0x145] & 1) {
        return;
    }
    if ((u32)(a[0x2A] - 0x10) >= 3) {
        return;
    }
    pos = H_f12c(a, 0x36);
    if (pos < 0x1130) {
        if (pos < 0x10CC) {
            return;
        }
        d = -0x82C;
        if (H_f12c(a, 0x17E) < 0) {
            d = -0x7E6;
        }
        if (H_f12c(a, 0x32) < d) {
            return;
        }
        H_f12c(a, 0x32) = d;
        H_f12c(a, 0x4A) = 0;
        a[0x29] = 1;
        return;
    }
    if (pos < W_d1fb(PARTS(b)[1], 0x34)) {
        r = 0;
    } else if (pos >= W_d1fb(PARTS(b)[b[8] - 1], 0x34) && pos < 0x1644) {
        r = b[8] - 1;
    } else {
        for (i = 1, r = -1; i < b[8] - 1; i++) {
            if (H_f12c(a, 0x36) >= W_d1fb(PARTS(b)[i], 0x34) && H_f12c(a, 0x36) < W_d1fb(PARTS(b)[i + 1], 0x34)) {
                r = i;
                break;
            }
        }
    }
    idx = r;
    if (idx < 0) {
        return;
    }
    e = PARTS(b)[idx] + 0x18;
    m = H_f12c(e, 0xA) * (H_f12c(a, 0x36) - W_d1fb(e, 0x1C));
    st = a[0x145];
    h = U(a, 0x84);
    d = H_f12c(a, 0x32) + H_f12c(a, 0x84) - (W_d1fb(e, 0x18) + (m >> 12));
    if (st == 2) {
        if (d >= 0) {
            H_f12c(a, 0x32) = U(e, 0x18) - h;
            a[0x29] = 1;
            H_f12c(a, 0x4A) = 0;
            W_d1fb(a, 0x30) += m << 4;
            b[0x29] = st;
        }
    } else if (d < 0) {
        if (a[4] == 1 || a[4] == 4) {
            if (a[5] < 2) {
                H_f12c(a, 0x32) = U(e, 0x18) - h;
                W_d1fb(a, 0x30) += m << 4;
                a[0x29] = 1;
                H_f12c(a, 0x4A) = 0;
                b[0x29] = 1;
            }
        }
    } else {
        H_f12c(a, 0x32) = U(e, 0x18) - h;
        W_d1fb(a, 0x30) += m << 4;
        a[0x29] = 1;
        H_f12c(a, 0x4A) = 0;
        b[0x29] = 1;
    }

    if (H_f12c(a, 0x36) < 0x15F4) {
        return;
    }
    if (a[0x145] & 1) {
        return;
    }
    d = -0x924;
    if (H_f12c(a, 0x17E) < 0) {
        d = -0x8FC;
    }
    if (H_f12c(a, 0x32) < d) {
        return;
    }
    H_f12c(a, 0x32) = d;
    a[0x29] = 1;
    H_f12c(a, 0x4A) = 0;
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } NetBridge;
#define PART(b, i) (((NetBridge *)(b))->parts[i])
/* net bridge segment under the actor, inlined */
static inline s32 inl_80134C5C(u8 *a, u8 *b)
{
    s32 z = H_f12c(a, 0x36);
    s32 i;
    s32 r;
    s32 k;

    if (z < 0x1130) {
        return -1;
    }
    r = 0;
    if (z >= W_d1fb(PART(b, 1), 0x34)) {
        k = b[8] - 1;
        if (z >= W_d1fb(PART(b, k), 0x34) && z < 0x1644) {
            r = k;
        } else {
            i = 1;
            r = -1;
            for (; i < b[8] - 1; i++) {
                if (H_f12c(a, 0x36) >= W_d1fb(PART(b, i), 0x34) && H_f12c(a, 0x36) < W_d1fb(PART(b, i + 1), 0x34)) {
                    r = i;
                    break;
                }
            }
        }
    }
    return r;
}
/* Tests a moving actor against the bridge slope and emits an impact effect when the actor crosses the segment
 * surface. */
void f_CheckNetBridgeImpact(u8 *a, u8 *b)
{
    s16 idx;
    u8 *m;

    idx = inl_80134C5C(a, b);
    if (idx >= 0) {
        m = PART(b, idx) + 0x18;
        if (H_f12c(a, 0x32) - (W_d1fb(m, 0x18) + ((H_f12c(m, 0xA) * (H_f12c(a, 0x36) - W_d1fb(m, 0x1C))) >> 12)) >= 0) {
            a[0x2B] = 2;
            b[0x29] = 2;
            f_SpawnImpactTransientEffect(2, a + 0x2C, a[0x5E], a + 0x68);
            g_ActorLoopCount = 0;
        }
    }
}

static inline s32 FindNetBridgeSegment(u8 *a, u8 *b)
{
    s32 r;
    s32 i;
    s32 pos;

    pos = H_f12c(a, 0x36);
    if (pos < 0x1130) {
        return -1;
    }
    if (pos < W_d1fb(PARTS(b)[1], 0x34)) {
        r = 0;
    } else if (pos >= W_d1fb(PARTS(b)[b[8] - 1], 0x34) && pos < 0x1644) {
        r = b[8] - 1;
    } else {
        for (i = 1, r = -1; i < b[8] - 1; i++) {
            if (H_f12c(a, 0x36) >= W_d1fb(PARTS(b)[i], 0x34) && H_f12c(a, 0x36) < W_d1fb(PARTS(b)[i + 1], 0x34)) {
                r = i;
                break;
            }
        }
    }
    return r;
}
/* Projects a generic moving actor onto the active bridge segment, sets its floor-contact flag, and adjusts
 * velocity for the segment slope. */
void f_ResolveActorOnNetBridge(u8 *a, u8 *b)
{
    s16 idx;
    s32 d;
    s32 m;
    s16 off;
    u16 h86;
    u16 h84;
    u8 *e;

    idx = FindNetBridgeSegment(a, b);
    if (idx < 0) {
        return;
    }
    off = 0;
    if (a[2] == 3) {
        off = U(a, 0x7E);
    }
    e = PARTS(b)[idx] + 0x18;
    m = H_f12c(e, 0xA) * (H_f12c(a, 0x36) - W_d1fb(e, 0x1C));
    d = H_f12c(a, 0x32) + off + (H_f12c(a, 0x86) - H_f12c(a, 0x84)) - (W_d1fb(e, 0x18) + (m >> 12));
    h86 = U(a, 0x86);
    h84 = U(a, 0x84);
    if (d < 0) {
        return;
    }
    {
        s32 y = U(e, 0x18);

        a[0x29] = 1;
        H_f12c(a, 0x32) = y - (h86 - h84) - off;
    }
    W_d1fb(a, 0x30) += m << 4;
    if (a[2] == 7) {
        if (H_f12c(a, 0x4A) < 0) {
            return;
        }
    }
    H_f12c(a, 0x4A) = -(H_f12c(e, 0xA) >> 4);
}

typedef struct { s32 w0; s16 h4; s16 h6; s16 h8; s16 hA; s16 hC; } NbPart;
typedef struct {
    u8 b[0x2E];
    s16 h2E; s16 h30; s16 h32; s16 h34; s16 h36;
    u8 pad38[0x28];
    s16 h60, h62, h64, h66, h68, h6A, h6C, h6E;
    u8 pad70[0x50];
    NbPart *part[10];
} NbActor;
typedef struct { u8 pad[0x10]; void *w10; void *w14; } NbChild;
extern u16 D_8014A758[];
/* Top-level net bridge callback. Allocates ten bridge segments, spawns five linked Small Fish actors, selects
 * intact/collapse or post-collapse state, and updates bridge geometry each frame. */
void f_HandleNetBridgeController(NbActor *a)
{
    s32 st = a->b[4];
    u8 *g = g_Tomba;
    s32 i;
    s32 j;
    s32 sub;
    s32 t;
    void *pp;
    NbChild *c;

    switch (st) {
    case 0:
        if (g_FreeModelPartCount < 10) {
            a->b[4] = 3;
            break;
        }
        a->b[8] = 10;
        a->b[9] = 10;
        a->b[0xB] = 1;
        a->b[0xD] = 0;
        a->b[4]++;
        for (i = 0; i < a->b[8]; i++) {
            a->part[i] = f_AllocateActorModelPart();
            a->part[i]->h6 = i - 1;
            a->part[i]->w0 = 0;
            if (i == 0) {
                a->part[0]->h4 = 0;
            } else {
                a->part[i]->h4 = 0x87;
            }
            a->part[i]->h8 = D_8014A758[i];
            a->part[i]->hA = 0;
            a->part[i]->hC = 0;
            f_SetActorPartModel(a->part[i], 0xC, i + 0x34);
        }
        a->b[8] = 9;
        a->h60 = 0xF;
        a->h62 = 0x3BBF;
        a->h64 = 0x70F0;
        a->h66 = 0x70F8;
        a->h68 = -0x7710;
        a->h6A = -0x7708;
        a->h6C = 0x28;
        a->h6E = 0;
        a->h32 += 0x7BB;
        a->h36 -= 0x418;
        break;
    case 1:
        sub = a->b[5];
        switch (sub) {
        case 0:
            if (D_800BF9DD >= 0xF) {
                a->b[5] = 2;
                a->h2E = 0x3845;
                a->h32 = -0x794;
                a->b[0] = st;
                a->h36 = 0x1176;
                for (j = 0; j < a->b[8]; j++) {
                    a->part[j]->h8 = D_8014A76C[j];
                }
            } else {
                a->b[5] = st;
            }
            j = sub;
            a->b[8]++;
            f_UpdateActorUnscaledModelTransforms(a);
            a->b[8]--;
            c = (NbChild *)f_SpawnSmallFishActor(a, 1, 0);
            c->w10 = a->part[2];
            c->w14 = a;
            c = (NbChild *)f_SpawnSmallFishActor(a, 1, 1);
            c->w10 = a->part[6];
            c->w14 = a;
            c = (NbChild *)f_SpawnSmallFishActor(a, 4, 2);
            c->w10 = a->part[1];
            c->w14 = a;
            c = (NbChild *)f_SpawnSmallFishActor(a, 4, 3);
            c->w10 = a->part[3];
            c->w14 = a;
            c = (NbChild *)f_SpawnSmallFishActor(a, 4, 4);
            pp = a->part[4];
            c->w14 = a;
            c->w10 = pp;
            f_SpawnAreaIndexedPersistentPickupAlternateMode(a->part[5], 0xC);
            break;
        case 1:
            f_AnimateNetBridgeCollapse(a);
            if (a->b[6] == 0 && (u8)(g[0x2A] - 0xE) >= 5) {
                f_TestAndQueueActorForRenderWithXYZOffset(a, 0, -0x190, 0x258);
            } else {
                a->b[1] = st;
                f_QueueClass4ActorForRender(a);
            }
            if (a->b[1] == 0) {
                break;
            }
            goto tail;
        case 2:
            t = g[0x2A];
            if (t == 0x25 || (u32)(t - 0xE) < 6) {
                a->b[1] = st;
                f_QueueClass4ActorForRender(a);
            } else {
                f_TestAndQueueActorForRender(a);
            }
            if (a->b[1] != 0) {
                f_UpdateCollapsedNetBridgeMotion(a);
            tail:
                a->b[8]++;
                f_UpdateActorUnscaledModelTransforms(a);
                a->b[8]--;
            }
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

extern s16 D_8014A7B8[][4];
static inline void RopeSync(u8 *a)
{
    u8 *p = P(a, 0x10);

    H_f12c(a, 0x32) = U(a, 0x60) + ((rsin(H_f12c(a, 0x48)) * H_f12c(a, 0x4A)) >> 12);
    H_f12c(p, 0x4E) = U(a, 0x2E);
    H_f12c(p, 0x50) = U(a, 0x32) + 0x3C;
    H_f12c(p, 0x52) = U(a, 0x36);
}
static inline void RopeBob(u8 *a)
{
    switch (a[3]) {
    case 0:
    case 1:
    case 2:
        if (H_f12c(a, 0x4A) > 0) {
            U(a, 0x48) += 0x88;
            H_f12c(a, 0x4A)--;
            if (H_f12c(a, 0x4A) <= 0) {
                H_f12c(P(a, 0x10), 0x40) = 0;
                H_f12c(a, 0x4A) = 0;
            }
        } else {
            H_f12c(a, 0x4A) = 0;
        }
        RopeSync(a);
        break;
    }
}
static inline void RopeSetAngles(u8 *a, s16 x)
{
    s32 y = -(x * 3) >> 1;

    switch (a[3]) {
    case 0:
    case 1:
        H_f12c(PT(a, 0), 0xC) = x;
        H_f12c(PT(a, 1), 0xC) = x;
        H_f12c(PT(a, 2), 0xC) = y;
        H_f12c(PT(a, 3), 0xC) = y;
        break;
    }
}
static inline void RopeFollow(u8 *a, u8 *g)
{
    switch (a[3]) {
    case 0:
    case 1:
        if (g[0x147] != 0) {
            RopeSetAngles(a, -U(g, 0x58));
        } else {
            RopeSetAngles(a, U(g, 0x58));
        }
        break;
    }
}
/* Runs the four-segment rope swing interaction state machine: idle bob, attach transition, Tomba-driven swing
 * translation and segment rotation, release impulse, and damped return to rest. */
void f_UpdateRopeSwingInteraction(u8 *a)
{
    u8 *g = g_Tomba;
    s16 *lim;
    s16 ang;
    s16 d;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            goto grab;
        }
        if (H_f12c(a, 0x4A) == 0) {
            a[6] = 1;
        }
        RopeBob(a);
        break;
    case 1:
        if (a[0x29] != 0) {
            goto grab;
        }
        if (a[0x2B] != 0) {
            a[0x2B] = 0;
        } else {
            U(a, 0x48) += 0x33;
            H_f12c(a, 0x4A) = (u32)rcos(H_f12c(a, 0x42)) >> 7;
            H_f12c(a, 0x42) = U(a, 0x42) + 0x22 + (rand() >> 9);
        }
        RopeSync(a);
        break;
    case 2:
    grab:
        H_f12c(P(a, 0x10), 0x40) = 1;
        H_f12c(a, 0x48) = 0x200;
        H_f12c(a, 0x4A) = 0x32;
        f_PlaySoundEffect(0x92, 4, 0);
        H_f12c(a, 0x42) = 0;
        a[6] = 3;
    case 3:
        RopeBob(a);
        if (a[0x29] == 0) {
            a[6] = 7;
            break;
        }
        U(a, 0x44) = U(g, 0x44);
        RopeFollow(a, g);
        if (g[0x168] >= 3) {
            a[6] = 4;
        }
        break;
    case 4:
        H_f12c(P(a, 0x10), 0x40) = 2;
        H_f12c(a, 0x62) = U(g, 0x58);
        a[6] = 5;
    case 5:
        H_f12c(a, 0x62) = U(g, 0x58);
        if (a[0x29] == 0) {
            a[6] = 7;
            break;
        }
        U(a, 0x44) = U(g, 0x44);
        lim = D_8014A7B8[a[3]];
        if ((g[0x147] != 0 && a[3] == 1) || (g[0x147] == 0 && a[3] == 0)) {
            H_f12c(a, 0x2E) = U(a, 0x2E) + ((rcos(H_f12c(a, 0x56)) * (g[0x168] - 2) * 6) >> 12);
            H_f12c(a, 0x36) = U(a, 0x36) + ((rsin(H_f12c(a, 0x56)) * (g[0x168] - 2) * 6) >> 12);
            H_f12c(a, 0x48) = U(g, 0x58);
        } else {
            H_f12c(a, 0x2E) = U(a, 0x2E) - ((rcos(H_f12c(a, 0x56)) * (g[0x168] - 2) * 6) >> 12);
            H_f12c(a, 0x36) = U(a, 0x36) - ((rsin(H_f12c(a, 0x56)) * (g[0x168] - 2) * 6) >> 12);
            H_f12c(a, 0x48) = -U(g, 0x58);
        }
        {
            s16 x = H_f12c(a, 0x2E);
            u16 v = lim[0];

            if (x < (s16)v) {
                H_f12c(a, 0x2E) = v;
            } else {
                v = lim[1];
                if ((s16)v < x) {
                    H_f12c(a, 0x2E) = v;
                }
            }
        }
        {
            s16 x = H_f12c(a, 0x36);
            u16 v = lim[2];

            if (x < (s16)v) {
                H_f12c(a, 0x36) = v;
            } else {
                u16 w = lim[3];

                if ((s16)w < x) {
                    H_f12c(a, 0x36) = w;
                }
            }
        }
        if (g[0x168] < 3) {
            H_f12c(P(a, 0x10), 0x40) = 1;
            a[6] = 3;
        }
        RopeFollow(a, g);
        H_f12c(a, 0x4A) = 0x32;
        RopeSync(a);
        H_f12c(a, 0x42)--;
        if (H_f12c(a, 0x42) < 0) {
            H_f12c(a, 0x42) = 0xA;
            f_PlaySoundEffect(0x97, 0, 0);
        }
        break;
    case 7:
        a[6] = 8;
        if (g[0x147] != 0) {
            H_f12c(a, 0x44) = -U(a, 0x44);
        }
    case 8:
        RopeBob(a);
        if (a[0x29] != 0) {
            a[6] = 2;
            break;
        }
        ang = U(PT(a, 0), 0xC);
        d = H_f12c(a, 0x44);
        ang &= 0xFFF;
        if (d > 0) {
            d -= 10;
            if (d < 0) {
                d = 0;
            }
        } else {
            d += 10;
            if (d > 0) {
                d = 0;
            }
        }
        if (ang > 0x800) {
            ang += d;
            if (ang < 0x1000) {
                if (d < 0x96) {
                    d += 0x1E;
                }
            } else {
                goto wrap;
            }
        } else {
            ang += d;
            if (ang <= 0) {
            wrap:
                if (abs(d) < 0x8C) {
                    ang = 0;
                    d = 0;
                    a[6] = 0;
                }
            } else {
                if (d >= -0x95) {
                    d -= 0x1E;
                }
            }
        }
        H_f12c(a, 0x44) = d;
        RopeSetAngles(a, ang);
        break;
    }
}

typedef struct { s16 a, b, c, d; } RopeRow;
extern RopeRow D_8014A780[];
extern s16 D_8014A7A0[][4];
extern s16 D_1F8000DA;
extern u16 g_Tomba_state;
static inline void RopeInitParts(u8 *a)
{
    s32 i;
    u8 *q;
    RopeRow *r;

    switch (a[3]) {
    case 0:
    case 1:
        if (g_FreeModelPartCount < 4) {
            a[4] = 3;
            break;
        }
        a[8] = 4;
        a[9] = 4;
        r = D_8014A780;
        for (i = 0; i < a[8]; i++) {
            q = f_AllocateActorModelPart();
            PT(a, i) = q;
            H_f12c(q, 6) = -1;
            H_f12c(PT(a, i), 0) = r->a;
            H_f12c(PT(a, i), 2) = r->b;
            H_f12c(PT(a, i), 4) = r->c;
            W_d1fb(PT(a, i), 8) = 0;
            W_d1fb(PT(a, i), 0xC) = 0;
            f_SetActorPartModel(PT(a, i), 0xC, r->d);
            r++;
        }
        break;
    }
}
/* Lifecycle callback for a rope swing child owned by the curved support controller. It allocates four segment
 * records for the first two variants, selects table-driven placement and bounds, and delegates active
 * interaction to f_UpdateRopeSwingInteraction. */
void f_HandleRopeSwingActor(u8 *a)
{
    s32 k;

    switch (a[4]) {
    case 0:
        RopeInitParts(a);
        a[4] = 1;
        a[0] = 1;
        H_f12c(a, 0x80) = 0x1E;
        H_f12c(a, 0x82) = 0x3C;
        H_f12c(a, 0x84) = 0x32;
        H_f12c(a, 0x86) = 0x64;
        a[5] = 0;
        a[6] = 0;
        a[0xD] = 0;
        a[0xB] = 0;
        a[0x29] = 0;
        H_f12c(a, 0x2E) = D_8014A7A0[a[3]][0];
        H_f12c(a, 0x32) = D_8014A7A0[a[3]][1];
        H_f12c(a, 0x36) = D_8014A7A0[a[3]][2];
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x56) = D_8014A7A0[a[3]][3];
        H_f12c(a, 0x58) = 0;
        if (a[3] == 0 && g_TombaX > H_f12c(a, 0x2E)) {
            H_f12c(a, 0x2E) = D_8014A7B8[0][1];
        }
        H_f12c(a, 0x48) = 0x200;
        H_f12c(a, 0x4A) = 0;
        H_f12c(a, 0x60) = U(a, 0x32);
        H_f12c(a, 0x4A) = 0x32;
        f_UpdateRopeSwingInteraction(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        k = 0;
        if (a[3] == 0 && g_Tomba_state == 0x302) {
            k = g_TombaX < D_8014A7B8[0][1];
        }
        if (g_Tomba_zone == 0x1C || g_Tomba_zone == 0x26) {
            k = 1;
        }
        if (k != 0) {
            H_f12c(a, 0x2E) = D_8014A7A0[a[3]][0];
            H_f12c(a, 0x32) = D_8014A7A0[a[3]][1];
            H_f12c(a, 0x36) = D_8014A7A0[a[3]][2];
        }
        if (g_TombaZone < 0x16) {
            break;
        }
        if (g_TombaZone == 0x17 && D_1F8000DA < 0x2AF8) {
            break;
        }
        if (g_Tomba_zone >= 0x20) {
            break;
        }
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        f_UpdateRopeSwingInteraction(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Spawns a rope swing child, links it to the curved support controller, installs f_HandleRopeSwingActor, and
 * records the table variant. */
u8 *f_SpawnRopeSwingActor(s32 a, u8 b) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = f_HandleRopeSwingActor;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x2] = 7;
    p[0x3] = b;
    return p;
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
static inline s32 pend_flag(void) {
    if (g_TombaZone < 0x18 || g_InsideWeaponlessInterior == 1) {
        return 1;
    }
    return 0;
}
/* Lifecycle callback for a one-part pendulum platform. It integrates bounded angular velocity, moves the
 * platform along a 0x340-radius sine arc, carries Tomba on contact, and manages movement sound. */
void f_HandleA00PendulumPlatformActor(u8 *a)
{
    s16 ang;
    s16 sp;
    s16 z0;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 6) != 0) {
            return;
        }
        H_f12c(a, 0x80) = 0x240;
        a[0x29] = 0;
        H_f12c(a, 0x82) = 0x480;
        a[0] |= 1;
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorTerrainSurfaceOrientation(a);
        H_f12c(a, 0x56) = g_GroundYaw;
        H_f12c(a, 0x90) = H_f12c(a, 0x2E);
        H_f12c(a, 0x92) = H_f12c(a, 0x32);
        H_f12c(a, 0x94) = H_f12c(a, 0x36);
        H_f12c(a, 0x54) = 0;
        H_f12c(a, 0x58) = 0;
        H_f12c(a, 0x62) = 0;
        a[4] = 1;
        a[5] = 0;
        W_d1fb(a, 0x68) = 0;
    case 1:
        switch (a[5]) {
        case 0:
        case 1:
            if (pend_flag()) {
                return;
            }
            H_f12c(a, 0x44) = 0;
            H_f12c(a, 0x40) = 0;
            H_f12c(a, 0x64) = H_f12c(a, 0x44);
            H_f12c(*(u8 **)(a + 0xC0), 0xC) = 0x100;
            a[5] = 2;
        case 2:
            if (g_UsingItem == 0) {
                ang = H_f12c(a, 0x44);
                sp = H_f12c(*(u8 **)(a + 0xC0), 0xC);
                if (ang > 0x500) {
                    ang -= 0x20;
                    if (ang > 0x4000) {
                        ang = 0x4000;
                    } else if (ang < 0) {
                        ang = 0;
                    }
                } else if (ang < -0x500) {
                    ang += 0x20;
                    if (ang < -0x4000) {
                        ang = -0x4000;
                    } else if (ang > 0) {
                        ang = 0;
                    }
                }
                if (a[0x29] == 1) {
                    H_f12c(a, 0x40) = 0;
                    ang += H_f12c(a, 0x60) >> 2;
                } else {
                    ang -= sp / 8;
                }
                sp += ang >> 8;
                if (sp < -0x400) {
                    sp = -0x400;
                    if (ang < 0) {
                        ang = abs(ang) >> 2;
                        if (ang > 0) {
                            ang = 0;
                        }
                    }
                } else if (sp > 0x400) {
                    sp = 0x400;
                    if (ang > 0) {
                        ang = -abs(ang) >> 2;
                        if (ang < 0) {
                            ang = 0;
                        }
                    }
                }
                z0 = H_f12c(a, 0x36);
                H_f12c(a, 0x36) = U(a, 0x94) + ((rsin(sp) * 0x340) >> 12);
                if (a[0x29] == 1) {
                    u8 *e = g_Tomba;
                    U(e, 0x36) += U(a, 0x36) - z0;
                }
                H_f12c(*(u8 **)(a + 0xC0), 0xC) = sp;
                H_f12c(a, 0x44) = ang;
                a[0x29] = 0;
            }
            if (pend_flag()) {
                a[5] = 1;
            } else {
                if (g_Tomba_zone == 0x1F) {
                    f_MarkAndQueueActorForRenderByClass(a);
                } else if (g_Tomba_zone != 0x22) {
                    f_TestAndQueueActorForRender(a);
                }
                if (a[1] != 0) {
                    f_UpdateActorUnscaledModelTransforms(a);
                    if (g_UsingItem == 0) {
                        if (abs(ang) < 0x100) {
                            f_StopSoundEffectHandle(W_d1fb(a, 0x68));
                            W_d1fb(a, 0x68) = 0;
                        } else if (abs(H_f12c(a, 0x64)) < 0x100) {
                            f_StopSoundEffectHandle(W_d1fb(a, 0x68));
                            W_d1fb(a, 0x68) = f_PlaySoundEffect(0x81, 0, 0);
                        }
                    }
                }
            }
            H_f12c(a, 0x64) = ang;
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Draws the Wind It Up mechanism's repeated cable strip in 0x78-unit sections plus a final remainder, using
 * the controller's anchor coordinates and configured half-width. */
void f_DrawWindItUpCableStrip(u8 *a, s32 len)
{
    ColumnPrim p;
    ColumnVec v[4];
    s32 step;
    s32 i;
    s32 n;
    s32 r;
    s32 w;
    s16 ww;
    u16 t0, t1, t2, t3;

    ww = H_f12c(a, 0x6C);
    step = 0x78;
    p.code = 0x2D;
    n = (s16)len / step;
    r = (s16)len % step;
    p.tpage = U(a, 0x60);
    p.clut = U(a, 0x62);
    t0 = U(a, 0x64);
    t1 = U(a, 0x66);
    t2 = U(a, 0x68);
    t3 = U(a, 0x6A);
    p.r0 = 0x80;
    p.g0 = 0x80;
    p.b0 = 0x80;
    w = ww / 2;
    v[0].vx = 0;
    v[1].vx = 0;
    v[2].vx = 0;
    v[3].vx = 0;
    v[0].vy = len;
    v[1].vy = len;
    v[2].vy = len - 0x78;
    v[3].vy = len - 0x78;
    v[0].vz = -w;
    v[1].vz = w;
    v[2].vz = -w;
    v[3].vz = w;
    p.uv0 = t0;
    p.uv1 = t1;
    p.uv2 = t2;
    p.uv3 = t3;
    for (i = 0; i < n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(&p, v, 0x20);
        v[0].vy -= step;
        v[1].vy -= step;
        v[2].vy -= step;
        v[3].vy -= step;
    }
    v[2].vy = v[0].vy - r;
    v[3].vy = v[1].vy - r;
    f_ProjectAndQueueFourVertexPrimitive(&p, v, 0x20);
}

#define FP(p, o) M2C_FIELD(p, u8 **, o)
/* Mechanism draw callback. It transforms the fourth child record's position into scratch space and calls
 * f_DrawWindItUpCableStrip with the controller's current cable length. */
void f_DrawWindItUpMechanismCable(u8 *a) {
    u8 *c;
    u8 *s;
    f_DrawActorModelByRenderMode();
    g_ScratchVectorA[0] = FU16(FP(a, 0xC8), 0x2C);
    g_ScratchVectorA[1] = FU16(FP(a, 0xC8), 0x30);
    g_ScratchVectorA[2] = FU16(FP(a, 0xC8), 0x34) + 0x2E;
    ApplyMatrix(g_Camera_u8Array + 0x28, g_ScratchVectorA, g_ScratchMatrix0 + 0x14);
    s = g_ScratchMatrix0;
    c = g_Camera_u8Array;
    M2C_FIELD(s, s32 *, 0x14) += M2C_FIELD(c, s32 *, 0x3C);
    M2C_FIELD(s, s32 *, 0x18) += M2C_FIELD(c, s32 *, 0x40);
    M2C_FIELD(s, s32 *, 0x1C) += M2C_FIELD(c, s32 *, 0x44);
    SetRotMatrix(g_Camera_u8Array + 0x28);
    SetTransMatrix(g_ScratchMatrix0);
    f_DrawWindItUpCableStrip(a, F16(a, 0xBA));
}

/* Advances the Wind It Up mechanism's bridge-linked visual sequence. It initializes the cog model, captures
 * the shared actor at Net Bridge stage 0x0D, mirrors its animation into two child records, and finishes with
 * sound 0x8E at stage 0x0F. */
void f_UpdateWindItUpBridgeSequence(u8 *a)
{
    u8 *w;

    switch (a[6]) {
    case 0:
        f_PlaySoundEffect(0x1A, 0x1B, 0);
        f_SetActorPartModel(P(a, 0xC0), 0xC, 0xB);
        a[6]++;
        break;
    case 1:
        if (D_800BF9DD == 0xD) {
            w = g_SceneState_u8Array;
            W_d1fb(a, 0x10) = W_d1fb(w, 0x58);
            W_d1fb(w, 0x58) = 0;
            a[6]++;
        }
        break;
    case 2:
        if (P(a, 0x10) != 0) {
            H_f12c(P(a, 0xC4), 8) = (U(P(P(a, 0x10), 0x38), 2) << 9) & 0xFFF;
            H_f12c(P(a, 0xC8), 8) = U(P(a, 0xC4), 8);
        }
        if (D_800BF9DD == 0xF) {
            f_PlaySoundEffect(0x8E, 0, 0xA);
            a[6]++;
        }
        break;
    case 3:
        a[5] = 0;
        a[6] = 0;
        H_f12c(P(a, 0xCC), 8) = 0;
        break;
    }
}

#define BH(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define BW(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define BPART(a, i) (*(u8 **)((u8 *)(a) + (i) * 4 + 0xC0))
typedef struct { s32 x, y, z; } BV3W;
typedef struct { s16 a, b, c, d, e; } BRow5;
extern BRow5 D_8014A7E4[];
extern u8 g_PresentationBusyFlags;
/* Lifecycle callback for the Wind It Up cog mechanism. In the Tiny Tomba path it plays Tomba scripted
 * animations 0xCF and 2, spawns the Star-shaped Cog actor through item ID 0x24, and sets g_RemovedCogs bit 0.
 * Otherwise it waits for Net Bridge stage 0x0C before running the linked bridge visual sequence. */
void f_HandleWindItUpCogMechanism(u8 *a) {
    s32 i, k;
    s16 e;
    BRow5 *r;
    u8 *pa;
    u8 *q;
    u8 *g;
    u8 *t;

    switch (a[4]) {
    case 0:
        if (g_FreeModelPartCount < 4) {
            a[4] = 3;
            break;
        }
        a[8] = 4;
        a[9] = 4;
        a[0xB] = 3;
        i = 0;
        a[0xD] = 0;
        a[4]++;
        if (a[8] != 0) {
            r = D_8014A7E4;
            pa = a;
        loop:
                q = f_AllocateActorModelPart();
                *(u8 **)(pa + 0xC0) = q;
                BH(q, 6) = r->a;
                BH(*(u8 **)(pa + 0xC0), 0) = r->b;
                BH(*(u8 **)(pa + 0xC0), 2) = r->c;
                BH(*(u8 **)(pa + 0xC0), 4) = r->d;
                BW(*(u8 **)(pa + 0xC0), 8) = 0;
                BW(*(u8 **)(pa + 0xC0), 0xC) = 0;
                f_SetActorPartModel(*(u8 **)(pa + 0xC0), 0xC, r->e);
                i++;
                r++;
                pa += 4;
                if (i < a[8]) {
                    goto loop;
                }
        }
        BH(a, 0x60) = 0xF;
        BH(a, 0x62) = 0x3BBF;
        BH(a, 0x64) = 0x70F0;
        BH(a, 0x66) = 0x70F8;
        BH(a, 0x68) = -0x7710;
        BH(a, 0x6A) = -0x7708;
        BH(a, 0x6C) = 0x28;
        BH(a, 0x6E) = 0;
        BH(a, 0xBA) = 0xF0;
        BH(a, 0x50) = 0;
        a[0x2B] = 0;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        switch (a[5]) {
        case 1:
            break;
        case 0:
            if (g_GameState.pad1[0x48] == 0xFF) {
                if (g_GameState.pad1[0xC6] == 0) {
                    f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0xB);
                    a[5] = 1;
                } else if (!(g_GameState.pad1[0x1DA] & 1)) {
                    a[0] = 1;
                    BH(a, 0x80) = 0x15E;
                    BH(a, 0x82) = 0x2BC;
                    BH(a, 0x84) = 0xC8;
                    BH(a, 0x86) = 0x190;
                    f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0xB);
                    a[5] = 4;
                } else {
                    a[5] = 1;
                }
            } else {
                a[5] = 2;
            }
            break;
        case 2:
            if (D_800BF9DD == 0xC) {
                a[5]++;
            }
            break;
        case 3:
            f_UpdateWindItUpBridgeSequence(a);
            break;
        case 4:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    g_Tomba[4] = 4;
                    g_Tomba[5] = 0x21;
                    g_Tomba[6] = 0;
                    g_Tomba[0x61] = 0;
                    a[0] = 2;
                    a[6]++;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 1:
                if (g_TombaCutsceneControl != 0) {
                    f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 4);
                    a[6]++;
                }
                break;
            case 2:
                g = (u8 *)g_SceneState;
                if (g[6] != 0) {
                    u8 *q2 = f_SpawnLinkedItemPickupActor(a, 0x24);
                    *(u8 **)(g + 0x3C) = q2;
                    if (q2 != NULL) {
                        t = g_Tomba;
                        *(BV3W *)(q2 + 0x2C) = *(BV3W *)(t + 0x2C);
                        f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x4E);
                        g_GameState.pad1[0x1DA] |= 1;
                        f_StartTombaScriptedAnimation(t, 2, 4);
                        a[6]++;
                    }
                }
                break;
            case 3:
                if (!(g_PresentationBusyFlags & 1)) {
                    f_EndScriptedInteractionAudio();
                    a[6] = 0;
                    a[5] = 1;
                }
                break;
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_IntroCutscene;
extern u8 g_Tomba_zone;
/* Lifecycle callback for a multipart town actor spawned by the Fishermen's Town barrel/seesaw controller. It
 * initializes the variant model-part chain, waits for its linked controller, runs the sequential animation,
 * and updates all child matrices. */
void f_HandleSegmentedTownActor(void *arg0) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeSegmentedTownActor(arg0);
        return;
    case 1:                                         /* switch 1 */
        if ((g_IntroCutscene == 2) || (M2C_FIELD(arg0, u8 *, 3) != 2) || (g_Tomba_zone != temp_v1)) {
            f_TestAndQueueActorForRender(arg0);
        }
        temp_v1_2 = M2C_FIELD(arg0, u8 *, 5);
        switch (temp_v1_2) {                        /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            if (M2C_FIELD(arg0, u8 *, 3) != 3) {
                f_WaitForSegmentedTownActorTrigger(arg0);
            } else {
                func_8018CDC4(arg0);
            }
            break;
        case 1:                                     /* switch 2 */
            if (g_UsingItem == 0) {
                f_UpdateSegmentedTownActorSequence(arg0);
            }
            break;
        case 2:                                     /* switch 2 */
            func_8018CA1C(arg0);
            break;
        }
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateSegmentedTownActorMatrices(arg0);
            return;
        }
    case 2:                                         /* switch 1 */
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(arg0);
        break;
    }
}

extern u8 D_8014A9A4[];
extern s16 *D_8014A994[];
extern u8 *f_AllocateActorModelPart();
#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
/* Allocates and initializes the segmented town actor's table-driven model parts. Variants 0, 1, 2, and 3 use
 * 6, 9, 10, and 9 parts; variant 3 reuses the variant-1 placement and model table. */
void f_InitializeSegmentedTownActor(u8 *a)
{
    s16 *d;
    s32 i;

    a[8] = D_8014A9A4[a[3]];
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = a[8];
    a[4]++;
    a[0xD] = 0;
    a[0xB] = 0;
    d = D_8014A994[a[3]];
    for (i = 0; i < a[8]; i++) {
        PARTS(a)[i] = f_AllocateActorModelPart();
        *(s16 *)(PARTS(a)[i] + 6) = i - 1;
        *(s16 *)(PARTS(a)[i] + 0) = *d++;
        *(s16 *)(PARTS(a)[i] + 2) = *d++;
        *(s16 *)(PARTS(a)[i] + 4) = *d++;
        *(s16 *)(PARTS(a)[i] + 8) = *d++;
        *(s16 *)(PARTS(a)[i] + 0xA) = *d++;
        *(s16 *)(PARTS(a)[i] + 0xC) = *d++;
        *(s16 *)(PARTS(a)[i] + 0x38) = 0x1000;
        *(s16 *)(PARTS(a)[i] + 0x3A) = 0x1000;
        *(s16 *)(PARTS(a)[i] + 0x3C) = 0x1000;
        f_SetActorPartModel(PARTS(a)[i], 0x1C, *d++);
    }
    *(s16 *)(a + 0xBC) = 0x1000;
    *(s16 *)(a + 0xBA) = 0x1000;
    *(s16 *)(a + 0xB8) = 0x1000;
    *(s16 *)(a + 0x2E) += *(s16 *)(PARTS(a)[0] + 0);
    *(s16 *)(a + 0x32) += *(s16 *)(PARTS(a)[0] + 2);
    *(s16 *)(a + 0x36) += *(s16 *)(PARTS(a)[0] + 4);
    *(s16 *)(PARTS(a)[0] + 0) = 0;
    *(s16 *)(PARTS(a)[0] + 2) = 0;
    *(s16 *)(PARTS(a)[0] + 4) = 0;
    *(s32 *)(a + 0x54) = 0;
    *(s32 *)(a + 0x58) = 0;
    f_UpdateActorSequentialAxisModelTransforms(a);
    if (a[3] != 0) {
        f_ConfigureSegmentedTownActorMorph(a, 0xC, 0);
    }
    *(s16 *)(a + 0x62) = *(s16 *)(PARTS(a)[a[9] - 1] + 8);
    *(s16 *)(a + 0x64) = *(s16 *)(PARTS(a)[a[9] - 1] + 0xA);
    *(s16 *)(a + 0x66) = *(s16 *)(PARTS(a)[a[9] - 1] + 0xC);
    *(s16 *)(a + 0x68) = 0x1000;
    *(s16 *)(a + 0x6A) = 0;
}

#define LAST(a) (PARTS(a)[(a)[9] - 1])
#define Q (PARTS(a)[i])
void f_EmitSegmentedTownActorEffect(u8 *a);
void f_ConfigureSegmentedTownActorMorph(u8 *a, s16 n, s16 sel);
s32 f_ApplySegmentedTownActorMorph(u8 *a);
static inline void SegFinal(u8 *a, s32 n, s32 sel)
{
    H_f12c(a, 0x6A) = sel;
    LAST(a)[0x3F] = 8;
    f_ConfigureSegmentedTownActorMorph(a, n, sel);
}
/* Runs the multipart actor's sequential rotation and final-part state machine. Nonzero variants also drive
 * mesh morphing, camera lift state, custom messages 0x23/0x25, and launched-child effects. */
void f_UpdateSegmentedTownActorSequence(u8 *a) {
    s32 i;
    s32 k = 0x200;

    if (a[1] == 0) {
        g_CameraUp = 0;
    }
    switch (a[6]) {
    case 0:
        H_f12c(PARTS(a)[0], 0x10) = k;
        H_f12c(PARTS(a)[0], 0x12) = 0x1400;
        PARTS(a)[0][0x3E] = 1;
        for (i = 1; i <= a[9] - 2; i++) {
            PARTS(a)[i][0x3E] = 0;
        }
        if (a[3] == 0) {
            LAST(a)[0x3E] = 0;
            H_f12c(a, 0x42) = 2;
        } else {
            LAST(a)[0x3E] = 4;
            LAST(a)[0x3F] = 0;
            H_f12c(a, 0x42) = 5;
        }
        H_f12c(a, 0x6A) = 1;
        H_f12c(a, 0x6C) = 1;
        a[6]++;
        break;
    case 1:
        for (i = 0; i < a[9]; i++) {
            switch (Q[0x3E]) {
            case 0:
                if (i != 0) {
                    if (PARTS(a)[i - 1][0x3E] == 2) {
                        H_f12c(Q, 0x10) = k;
                        H_f12c(Q, 0x12) = 0x1400;
                        Q[0x3E]++;
                    }
                } else if (U(a, 0x6A) & 1) {
                    if (--H_f12c(a, 0x40) == 0) {
                        if (a[3] == 0 && H_f12c(a, 0x42) != 0) {
                            H_f12c(a, 0x42)--;
                        } else if (H_f12c(a, 0x6A) == 5) {
                            H_f12c(a, 0x6A) = 4;
                            break;
                        }
                        H_f12c(Q, 0x10) = k;
                        H_f12c(Q, 0x12) = 0x1400;
                        H_f12c(a, 0x6C)++;
                        Q[0x3E]++;
                    }
                }
                break;
            case 1:
                U(Q, 0x38) += U(Q, 0x10);
                if (U(Q, 0x38) > H_f12c(Q, 0x12)) {
                    H_f12c(Q, 0x12) = 0x1800;
                    Q[0x3E]++;
                }
                break;
            case 2:
                U(Q, 0x38) += U(Q, 0x10);
                if (U(Q, 0x38) > H_f12c(Q, 0x12)) {
                    U(Q, 0x38) = U(Q, 0x12);
                    H_f12c(Q, 0x10) = -k;
                    Q[0x3E]++;
                    if (i == a[9] - 1) {
                        f_EmitSegmentedTownActorEffect(a);
                    }
                }
                break;
            case 3:
                U(Q, 0x38) += U(Q, 0x10);
                if (U(Q, 0x38) < 0x1000) {
                    H_f12c(Q, 0x38) = 0x1000;
                    H_f12c(Q, 0x10) = 0;
                    Q[0x3E] = 0;
                    if (i == 0) {
                        H_f12c(a, 0x40) = 8;
                    } else if (H_f12c(a, 0x6C) == 0 && i == a[9] - 1) {
                        a[5] = 0;
                        a[6] = 0;
                        H_f12c(a, 0x6A) = 0;
                        H_f12c(a, 0x40) = 0x1E;
                    } else if (i == a[9] - 2) {
                        H_f12c(a, 0x6C)--;
                        if (H_f12c(a, 0x6A) == 4 && H_f12c(a, 0x6C) == 0) {
                            H_f12c(a, 0x6A) = 0;
                        }
                    }
                }
                break;
            case 4:
                switch (Q[0x3F]) {
                case 2:
                    U(Q, 0xA) += U(Q, 0x14);
                    if (H_f12c(Q, 0xA) >= H_f12c(a, 0x64) + 0x18) {
                        H_f12c(Q, 0xA) = H_f12c(a, 0x64) + 0x18;
                        H_f12c(Q, 0x14) = -H_f12c(Q, 0x14);
                    } else if (H_f12c(Q, 0xA) <= H_f12c(a, 0x64) - 0x18) {
                        H_f12c(Q, 0xA) = H_f12c(a, 0x64) - 0x18;
                        H_f12c(Q, 0x14) = -H_f12c(Q, 0x14);
                    }
                case 0:
                    if (PARTS(a)[i - 1][0x3E] == 2) {
                        if (a[1] != 0) {
                            f_PlaySoundEffect(0x8B, 0, 0);
                        }
                        Q[0x3F]++;
                        H_f12c(a, 0x42) = 5;
                    }
                    break;
                case 1:
                    if (--H_f12c(a, 0x42) != 0) {
                        if (f_ApplySegmentedTownActorMorph(a)) {
                            Q[0x3F]++;
                            H_f12c(a, 0x68) = 0x1048;
                            H_f12c(Q, 0x14) = 0x18;
                        }
                    } else {
                        Q[0x3F] = 0;
                    }
                    break;
                case 3:
                    U(Q, 0xA) += U(Q, 0x14);
                    if (H_f12c(Q, 0xA) >= H_f12c(a, 0x64) + 0x18) {
                        H_f12c(Q, 0xA) = H_f12c(a, 0x64) + 0x18;
                        H_f12c(Q, 0x14) = -H_f12c(Q, 0x14);
                    } else if (H_f12c(Q, 0xA) <= H_f12c(a, 0x64) - 0x18) {
                        H_f12c(Q, 0xA) = H_f12c(a, 0x64) - 0x18;
                        H_f12c(Q, 0x14) = -H_f12c(Q, 0x14);
                    }
                    if (--H_f12c(a, 0x42) != 0) {
                        s32 t;
                        U(Q, 0x38) += 10;
                        if (U(Q, 0x38) >= H_f12c(a, 0x68)) {
                            H_f12c(Q, 0x38) = U(a, 0x68);
                            t = H_f12c(a, 0x6A);
                            if (t == 3) {
                                f_ConfigureSegmentedTownActorMorph(a, 0x14, 1);
                                H_f12c(a, 0x6A) = 2;
                                H_f12c(a, 0x42) = t;
                                f_EmitSegmentedTownActorEffect(a);
                                a[0x2B] = 0;
                                H_f12c(a, 0x42)--;
                                H_f12c(Q, 0xA) = U(a, 0x64);
                                Q[0x3F]++;
                            }
                        }
                    } else {
                        Q[0x3F] = 2;
                    }
                    break;
                case 4:
                    U(Q, 0xA) += U(Q, 0x14);
                    U(Q, 0xC) += U(Q, 0x14);
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        f_ConfigureSegmentedTownActorMorph(a, 4, 2);
                        H_f12c(a, 0x40) = 1;
                        a[0x2B] = 1;
                        Q[0x3F]++;
                        U(a, 0x68) -= 0x18;
                        if (H_f12c(Q, 0x14) > 0) {
                            H_f12c(Q, 0x14) = 0x78;
                        } else if (H_f12c(Q, 0x14) < 0) {
                            H_f12c(Q, 0x14) = -0x78;
                        }
                    }
                    break;
                case 5:
                    if (--H_f12c(a, 0x40) == 0) {
                        Q[0x3F]++;
                        a[0x2B] = 2;
                    }
                    break;
                case 6:
                    U(Q, 0xA) -= U(Q, 0x14);
                    U(Q, 0xC) -= U(Q, 0x14);
                    U(Q, 0x38) -= 2;
                    if (U(Q, 0x38) <= H_f12c(a, 0x68)) {
                        H_f12c(Q, 0x38) = U(a, 0x68);
                    }
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        if (H_f12c(a, 0x42) != 0) {
                            f_ConfigureSegmentedTownActorMorph(a, 0x14, 1);
                            f_EmitSegmentedTownActorEffect(a);
                            a[0x2B] = 0;
                            H_f12c(a, 0x42)--;
                            Q[0x3F] = 4;
                        } else {
                            f_ConfigureSegmentedTownActorMorph(a, 0x14, 3);
                            Q[0x3F]++;
                        }
                    }
                    break;
                case 7:
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        f_ConfigureSegmentedTownActorMorph(a, 0xC, 0);
                        a[5] = 0;
                        a[6] = 0;
                        H_f12c(a, 0x40) = 0x1E;
                    }
                    break;
                case 8:
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        f_ConfigureSegmentedTownActorMorph(a, 0xC, 0);
                        Q[0x3F]++;
                    }
                    break;
                case 9:
                    if (H_f12c(a, 0x6A) == 0) {
                        g_CameraUp = 0;
                        a[5] = 0;
                        a[6] = 0;
                        H_f12c(a, 0x40) = 0x1E;
                    }
                    break;
                }
                break;
            }
            H_f12c(Q, 0x3A) = U(Q, 0x38);
            H_f12c(Q, 0x3C) = U(Q, 0x38);
        }
        break;
    }
    if (H_f12c(a, 0x6A) == 1) {
        s16 t = H_f12c(a, 0x6A) = U(*(u8 **)(a + 0x10), 0x76);
        if (t == 2) {
            if (a[3] == 0) {
                H_f12c(a, 0x6A) = 5;
                if (H_f12c(*(u8 **)(a + 0x10), 0x78) == 0) {
                    f_QueueResourceMessage(0x25, 0x41);
                }
                if (H_f12c(a, 0x42) == 0) {
                    H_f12c(a, 0x6A) = 4;
                }
            } else {
                H_f12c(a, 0x6A) = 3;
            }
        } else if (a[3] != 0 && t == 0) {
            SegFinal(a, 0xC, 4);
        }
    }
}

extern void f_HandleLaunchedTownActorChild();
#define LAST(a) (PARTS(a)[(a)[9] - 1])
/* Emits the variant-specific sound/effect at the actor's final model part. Nonzero variants can also spawn
 * the launched child handled by f_HandleLaunchedTownActorChild. */
void f_EmitSegmentedTownActorEffect(u8 *a)
{
    s16 v[6];
    s16 k;
    u8 *c;
    s32 r;
    u32 t;

    if (a[1] != 0) {
        f_PlaySoundEffect(0x8C, 0, 0);
    }
    k = *(u16 *)(*(u8 **)(a + 0x10) + 0x78);
    if (a[3] == 0) {
        if (a[1] != 0) {
            v[1] = *(s16 *)(LAST(a) + 0x2C) + 0x28;
            v[3] = *(s16 *)(LAST(a) + 0x30) - 0x32;
            v[5] = *(s16 *)(LAST(a) + 0x34) - 0x32;
            f_SpawnTransientEffectAtFixedPosition(0x103, v, -10);
        }
        return;
    }
    if (a[3] != 3) {
        if (*(s16 *)(a + 0x42) == 3 && a[1] != 0 && k == 0) {
            f_QueueResourceMessage(0x23, 0x41);
        }
        if (a[3] != 3) {
            r = rand();
            t = r & 0xF;
            a[0x46] = t;
            if (t >= 0xC) {
                *(s16 *)(LAST(a) + 0x14) = 0;
                a[0x46] = 0;
                goto spawn;
            }
            if (r & 1) {
                *(s16 *)(LAST(a) + 0x14) = 0x18;
                a[0x46] = 1;
                goto spawn;
            }
        }
    }
    *(s16 *)(LAST(a) + 0x14) = -0x18;
    a[0x46] = 0xFF;
spawn:
    if (a[1] != 0) {
        c = f_AllocateActor(a, 2, 2, 0xE);
        if (c != NULL) {
            *(void **)(c + 0x1C) = f_HandleLaunchedTownActorChild;
            *(s16 *)(c + 0x48) = *(s16 *)(LAST(a) + 0x2C);
            *(s16 *)(c + 0x4A) = *(s16 *)(LAST(a) + 0x30) - 0x8C;
            *(s16 *)(c + 0x4C) = *(s16 *)(LAST(a) + 0x34);
        }
    }
}

typedef struct { u8 hdr[0x10]; s16 f[9]; s16 pad; } MorphRecA;
typedef struct { u8 hdr[0x14]; s16 f[12]; } MorphRecB;
typedef struct { u8 pad[0xC0]; u8 *parts[2]; } MorphActor;
extern u8 *g_FileTableEntry28;
extern s16 D_8014C4FC[];
extern s16 D_8014C60C[];
extern s16 D_8014C63C[];
extern s16 D_8014C74C[];
/* Builds per-vertex interpolation deltas for the final model part of nonzero variants. The selected
 * source/target mesh tables depend on actor variant and morph mode. */
void f_ConfigureSegmentedTownActorMorph(u8 *a, s16 n, s16 sel) {
    u8 *base;
    s32 *offs;
    u8 *from, *to, *p;
    MorphRecA *ra, *fa, *ta;
    MorphRecB *rb, *fb, *tb;
    s16 *d1, *d2;
    s32 i;
    s32 cnt;

    if (a[3] == 0) return;
    *(s16 *)(a + 0x60) = n;
    base = g_FileTableEntry28;
    offs = (s32 *)(base + 4);
    switch (sel) {
    case 0:
        from = base + offs[0x18];
        to = base + offs[0x19];
        break;
    case 1:
        from = base + offs[0x19];
        to = base + offs[0x1A];
        break;
    case 2:
        from = base + offs[0x1A];
        to = base + offs[0x19];
        break;
    case 3:
        from = base + offs[0x19];
        to = base + offs[0x18];
        break;
    case 4:
        to = base + offs[0x18];
        from = *(u8 **)(((MorphActor *)a)->parts[a[9] - 1] + 0x40);
        break;
    }
    p = *(u8 **)(((MorphActor *)a)->parts[a[9] - 1] + 0x40);
    cnt = *(u16 *)p;
    ra = (MorphRecA *)(p + 0x10);
    rb = (MorphRecB *)&ra[cnt];
    fa = (MorphRecA *)(from + 0x10);
    fb = (MorphRecB *)&fa[cnt];
    ta = (MorphRecA *)(to + 0x10);
    tb = (MorphRecB *)&ta[cnt];
    if (a[3] & 1) {
        d1 = D_8014C4FC;
        d2 = D_8014C60C;
    } else if (a[3] == 2) {
        d1 = D_8014C63C;
        d2 = D_8014C74C;
    }
    for (i = 0; i < cnt; i++) {
        d1[0] = (ta->f[0] - fa->f[0]) / n;
        d1[1] = (ta->f[1] - fa->f[1]) / n;
        d1[2] = (ta->f[2] - fa->f[2]) / n;
        d1[3] = (ta->f[4] - fa->f[4]) / n;
        d1[4] = (ta->f[5] - fa->f[5]) / n;
        d1[5] = (ta->f[3] - fa->f[3]) / n;
        d1[6] = (ta->f[6] - fa->f[6]) / n;
        d1[7] = (ta->f[7] - fa->f[7]) / n;
        d1[8] = (ta->f[8] - fa->f[8]) / n;
        ra->f[0] = fa->f[0];
        ra->f[1] = fa->f[1];
        ra->f[2] = fa->f[2];
        ra->f[4] = fa->f[4];
        ra->f[5] = fa->f[5];
        ra->f[3] = fa->f[3];
        ra->f[6] = fa->f[6];
        ra->f[7] = fa->f[7];
        ra->f[8] = fa->f[8];
        d1 += 9;
        fa++;
        ta++;
        ra++;
    }
    cnt = *(u16 *)(p + 2);
    for (i = 0; i < cnt; i++) {
        d2[0] = (tb->f[0] - fb->f[0]) / n;
        d2[1] = (tb->f[1] - fb->f[1]) / n;
        d2[2] = (tb->f[2] - fb->f[2]) / n;
        d2[3] = (tb->f[4] - fb->f[4]) / n;
        d2[4] = (tb->f[5] - fb->f[5]) / n;
        d2[5] = (tb->f[3] - fb->f[3]) / n;
        d2[6] = (tb->f[6] - fb->f[6]) / n;
        d2[7] = (tb->f[7] - fb->f[7]) / n;
        d2[8] = (tb->f[8] - fb->f[8]) / n;
        d2[9] = (tb->f[10] - fb->f[10]) / n;
        d2[10] = (tb->f[11] - fb->f[11]) / n;
        d2[11] = (tb->f[9] - fb->f[9]) / n;
        rb->f[0] = fb->f[0];
        rb->f[1] = fb->f[1];
        rb->f[2] = fb->f[2];
        rb->f[4] = fb->f[4];
        rb->f[5] = fb->f[5];
        rb->f[3] = fb->f[3];
        rb->f[6] = fb->f[6];
        rb->f[7] = fb->f[7];
        rb->f[8] = fb->f[8];
        rb->f[10] = fb->f[10];
        rb->f[11] = fb->f[11];
        rb->f[9] = fb->f[9];
        d2 += 12;
        fb++;
        tb++;
        rb++;
    }
}

typedef struct { u8 pad[0x10]; s16 v[9]; s16 pad2; } MV9;
typedef struct { u8 pad[0x14]; s16 v[12]; } MV12;
/* Applies one frame of the configured final-part vertex morph and returns nonzero when its duration expires.
 * Optimized table pointers appear as caller-live temporary registers in the decompiler. */
s32 f_ApplySegmentedTownActorMorph(u8 *a) {
    u8 k = a[3];
    u16 *h;
    MV9 *p;
    MV12 *q;
    s16 *s;
    s16 *u;
    s32 i;
    s32 n;

    if (k == 0) {
        return 0;
    }
    h = *(u16 **)(((MorphActor *)a)->parts[a[9] - 1] + 0x40);
    n = h[0];
    p = (MV9 *)(h + 8);
    q = (MV12 *)(p + n);
    if (k & 1) {
        s = D_8014C4FC;
        u = D_8014C60C;
    } else if (k == 2) {
        s = D_8014C63C;
        u = D_8014C74C;
    }
    for (i = 0; i < n; i++) {
        p->v[0] += s[0];
        p->v[1] += s[1];
        p->v[2] += s[2];
        p->v[4] += s[3];
        p->v[5] += s[4];
        p->v[3] += s[5];
        p->v[6] += s[6];
        p->v[7] += s[7];
        p->v[8] += s[8];
        s += 9;
        p++;
    }
    n = h[1];
    for (i = 0; i < n; i++) {
        q->v[0] += u[0];
        q->v[1] += u[1];
        q->v[2] += u[2];
        q->v[4] += u[3];
        q->v[5] += u[4];
        q->v[3] += u[5];
        q->v[6] += u[6];
        q->v[7] += u[7];
        q->v[8] += u[8];
        q->v[10] += u[9];
        q->v[11] += u[10];
        q->v[9] += u[11];
        u += 12;
        q++;
    }
    return --*(s16 *)(a + 0x60) == 0;
}

void f_HandleSegmentedTownActor();
/* Spawns the multipart actor for a Fishermen's Town barrel/seesaw controller and copies its scene variant.
 * Controller variant 0 uses actor variant 3 during Intro Cutscene stage 2. */
void f_SpawnSegmentedTownActor(u8 *a) {
    u8 *p = f_AllocateActor(a, 3, 4, 0xA);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleSegmentedTownActor;
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
        if (a[3] != 0) {
            p[3] = a[3];
        } else if (g_IntroCutscene == 2) {
            p[3] = 3;
        } else {
            p[3] = 0;
        }
    }
}

typedef struct {
    u8 b[0xC0];
    u8 *parts[1];
} PartsActor;
/* Builds the common transform and applies every model part's per-axis scale to its matrix. */
void f_UpdateSegmentedTownActorMatrices(PartsActor *a0) {
    PartsActor *a = a0;
    s32 pad[4];
    s32 i;
    u8 *p;

    f_UpdateActorSequentialAxisModelTransforms(a);
    for (i = 0; i < a->b[8]; i++) {
        p = a->parts[i];
        f_SetScaleMatrix(g_ScratchMatrix0, M2C_FIELD(p, s16 *, 0x38), M2C_FIELD(p, s16 *, 0x3A), M2C_FIELD(p, s16 *, 0x3C));
        MulMatrix(p + 0x18, g_ScratchMatrix0);
    }
}

/* Waits for linked-controller field +0x76 to become 1, then starts the actor sequence. Nonzero variants raise
 * g_CameraUp while the linked controller's +0x78 state is clear. */
void f_WaitForSegmentedTownActorTrigger(u8 *a) {
    u8 *p;

    if (M2C_FIELD(a, s16 *, 0x6A) != 0 && a[3] != 0) {
        if (--M2C_FIELD(a, s16 *, 0x40) < 0) {
            g_CameraUp = 0;
            M2C_FIELD(a, s16 *, 0x6A) = 0;
        }
    }
    p = M2C_FIELD(a, u8 **, 0x10);
    if (M2C_FIELD(a, s16 *, 0x6A) == 0 && M2C_FIELD(p, s16 *, 0x76) == 1) {
        if (a[3] != 0 && M2C_FIELD(p, s16 *, 0x78) == 0) {
            g_CameraUp = 1;
        }
        a[6] = 0;
        a[5]++;
    }
}

/* Area-0 entrance state machine for warp destination 0x0813. It loads or activates its trigger by area
 * ownership, waits for contact while weapons are disabled, runs the transition, and arms the warp. */
void f_HandleA00Warp0813Entrance(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *w;

    switch (a[6]) {
    case 0:
        if (g_AreaSection == 0xA) {
            a[0] = 2;
            a[6] = 1;
            H_f12c(a, 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[6]++;
            g_AreaSection = 0;
        }
        break;
    case 2:
        if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            a[6]++;
            g_ScriptedInteractionMode = 2;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    case 3:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[6]++;
            g_GameplayPhase = 1;
            w = g_SceneState_u8Array;
            w[0x31] = 1;
            w[7] = 2;
            H_f12c(w, 0x32) = 0x813;
        }
        break;
    }
}

extern u8 g_EventTheTinyMousesHouse;
extern u8 g_Tomba_statusFlags;
extern u8 D_8014AA00[];
/* Handles the Tiny Mouse's House entrance and dialogue. It starts event 0x45 when required, presents the
 * pre-event interaction, runs the entrance transition, and arms warp destination 0x1400.\n\nEvent ownership
 * atlas: starts 0x45 The Tiny Mouse's House. */
void f_HandleTinyMousesHouseEntrance(u8 *a) {
    u8 *g = g_Tomba;
    s32 k;

    if (g[0x174] & 4) {
        switch (a[6]) {
        case 0:
            if (g_AreaSection == 9) {
                a[0] = 2;
                H_f12c(a, 0x50) = 0x400;
                a[6]++;
                f_ApplyInteriorEntranceDoorMirroredYaw(a);
                H_f12c(a, 0x40) = 0xF;
            } else {
                a[6] = 3;
            }
            break;
        case 1:
            if (--H_f12c(a, 0x40) == -1) {
                a[6]++;
            }
            break;
        case 2:
            if (f_CloseInteriorEntranceDoor(a) != 0) {
                a[0] = 1;
                a[6]++;
                g_AreaSection = 0;
            }
            break;
        case 3:
            if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
                if (g_EventTheTinyMousesHouse == 0) {
                    f_StartEvent(0x45);
                    a[6]++;
                } else {
                    a[6] += 2;
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
            }
            break;
        case 4:
            if (f_IsEventPresentationComplete(g) != 0) {
                a[6]++;
                f_PlaySoundEffect(0x17, 0, 0xF);
            }
            break;
        case 5:
            if (f_OpenInteriorEntranceDoor(a) != 0) {
                a[6]++;
                g_GameplayPhase = 1;
                g_SceneState[0x31] = 1;
                g_SceneState[7] = 2;
                H_f12c(g_SceneState, 0x32) = 0x1400;
            }
            break;
        }
    }
    k = a[5];
    switch (k) {
    case 0:
        if (!(g_Tomba_statusFlags & 4) && g_EventTheTinyMousesHouse == 0 && (*(u32 *)(a + 0x28) & 0xFF00FF00)) {
            a[5] = 1;
        }
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction() != 0) {
            if (!(g_Tomba_statusFlags & 4)) {
                a[5]++;
                H_f12c(a, 0xB8) = H_f12c(a, 0x60);
                H_f12c(a, 0xBA) = H_f12c(a, 0x62);
                H_f12c(a, 0xBC) = H_f12c(a, 0x64);
                f_BeginScriptedInteractionAudio(1, 1);
                f_InitializeActorScript(a, 0, D_8014AA00);
                a[0x70] = k;
            } else {
                a[5] = 0;
                f_StartEvent(0x45);
            }
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            a[5] = 0;
            a[0x46] = 0;
            H_f12c(a, 0x60) = H_f12c(a, 0xB8);
            H_f12c(a, 0x62) = H_f12c(a, 0xBA);
            H_f12c(a, 0x64) = H_f12c(a, 0xBC);
        }
        break;
    }
    f_UpdateEntranceContactIndicator(a, 0x47);
}

typedef struct { s16 x, y, z; u8 b6; u8 pad7; s16 h8, hA; } EntrancePt;
extern u8 D_8014A9A8[];
extern u8 D_8014A9B0[];
extern EntrancePt D_8014A9B8[];
extern u32 D_800BF814;
extern u8 g_TransitionDirection;
extern u8 D_800BF9DB;
extern u8 g_Tomba_facing;
/* Shared lifecycle callback for six Fishermen's Town entrance and transition variants. It initializes
 * table-driven bounds, handles area/interior transitions, locked-door messaging, warp 0x0813, Tiny Mouse's
 * House, and model refresh. */
void f_HandleFishermensTownEntranceActor(u8 *a)
{
    u8 v;
    u8 *g;
    u8 *e;
    u8 *g_f;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_8014A9A8[a[3]]) != 0) {
            break;
        }
        a[4]++;
        a[0xBF] = 1;
        H_f12c(a, 0x50) = 0;
        a[0x29] = 0;
        a[0x28] |= 0x80;
        H_f12c(a, 0x5A) = H_f12c(a, 0x56);
        v = D_8014A9B0[a[3]];
        if (v != 0) {
            a[0x2A] = v;
            if (D_8014A9B8[a[3]].x != 0) {
                H_f12c(a, 0x60) = D_8014A9B8[a[3]].x - H_f12c(a, 0x2E);
            } else {
                H_f12c(a, 0x60) = D_8014A9B8[a[3]].x;
            }
            if (D_8014A9B8[a[3]].z != 0) {
                H_f12c(a, 0x64) = D_8014A9B8[a[3]].z - H_f12c(a, 0x36);
            } else {
                H_f12c(a, 0x64) = D_8014A9B8[a[3]].z;
            }
            H_f12c(a, 0x62) = D_8014A9B8[a[3]].y;
            a[0x5F] = D_8014A9B8[a[3]].b6;
            H_f12c(a, 0x82) = D_8014A9B8[a[3]].h8;
            H_f12c(a, 0x80) = H_f12c(a, 0x82) / 2;
            {
                s16 t = D_8014A9B8[a[3]].hA;
                a[0] = 1;
                H_f12c(a, 0x86) = t;
            }
            H_f12c(a, 0x84) = H_f12c(a, 0x86) / 2;
        }
        switch (a[3]) {
        case 2:
            a[0x46] = 1;
            g = (u8 *)g_SceneState;
            if (g[0xE] != 0 && g[0xF] == 2) {
                a[4] = 1;
                a[5] = 0;
                a[6] = 2;
                f_ApplyInteriorEntranceDoorMirroredYaw(a);
            }
            break;
        case 0:
        case 1:
        case 3:
            a[0x46] = 1;
            break;
        case 4:
            a[0x46] = 0;
            break;
        case 5:
            H_f12c(a, 0x56) -= 0x600;
            break;
        }
        break;
    case 1:
        g_f = (u8 *)g_SceneState;
        if (g_f[0xE] != 0) {
            if (g_f[0xF] == a[3]) {
                f_QueueClass4ActorForRender(a);
            }
        } else if (a[3] == 2 && g_TombaZone >= 0x1D) {
            f_MarkAndQueueActorForRenderByClass(a);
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
            f_UpdateInteriorEntranceDoorTransition(a);
            f_UpdateEntranceContactIndicator(a, 0x45);
            break;
        case 2:
            f_UpdateInteriorEntranceDoorTransition(a);
            f_UpdateEntranceContactIndicator(a, 0x46);
            if ((D_800BF814 & 0xFFFF0000) == 0x2010000) {
                a[0x2A] = 0x26;
                if (g_EventWinsWindmill == 0xFF) {
                    a[0x5F] = 0;
                } else {
                    a[0x5F] = 1;
                }
            } else {
                a[0x2A] = 0x1F;
                a[0x5F] = 0;
            }
            break;
        case 3:
            switch (a[5]) {
            case 0:
                if (D_800BF9DB & 1) {
                    a[5] = 2;
                } else {
                    a[5] = 1;
                }
                break;
            case 1:
                switch (a[6]) {
                case 0:
                    if (a[0x29] != 0) {
                        a[6] = 1;
                        f_ResetTombaControlState(g_Tomba);
                        f_QueueResourceMessage(0x6D, 0x41);
                        f_PlaySoundEffect(0x19, 0, 0xF);
                    }
                    break;
                case 1:
                    if (a[0x29] == 0 && (g_Tomba_facing & 1) == a[0x5F]) {
                        a[6] = 0;
                    }
                    break;
                }
                break;
            case 2:
                f_HandleA00Warp0813Entrance(a);
                break;
            }
            break;
        case 4:
            f_HandleTinyMousesHouseEntrance(a);
            break;
        case 5:
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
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

typedef struct { u16 x, y, z, w; } CurvePt;
extern CurvePt D_8014AA38[];
/* Lifecycle callback for one of two contact actors positioned on the curved support. It derives its placement
 * from the parent variant and endpoint bounds, follows the parent's sine curve, and runs common
 * contact/render updates. */
void f_HandleCurvedSupportContactActor(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    s16 num, den, h;
    s16 t;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x16) != 0) {
            break;
        }
        a[4]++;
        U(a, 0x2E) = D_8014AA38[p[3] * 2 + a[3]].x;
        U(a, 0x32) = D_8014AA38[p[3] * 2 + a[3]].y;
        U(a, 0x36) = D_8014AA38[p[3] * 2 + a[3]].z;
        H_f12c(a, 0x54) = 0;
        if (p[3] == 0) {
            H_f12c(a, 0x56) = 0;
        } else {
            H_f12c(a, 0x56) = 0x400;
        }
        H_f12c(a, 0x58) = 0;
        break;
    case 1:
        if (g_TombaZone < 0x17 || g_TombaZone == 0x22) {
            break;
        }
        if (p[3] == 0) {
            if (a[3] == 0) {
                den = U(p, 0x4E) - U(p, 0x80);
                num = U(a, 0x2E) - U(p, 0x80);
            } else {
                den = U(p, 0x82) - U(p, 0x4E);
                num = U(p, 0x82) - U(a, 0x2E);
            }
        } else {
            if (a[3] == 0) {
                den = U(p, 0x52) - U(p, 0x84);
                num = U(a, 0x36) - U(p, 0x84);
            } else {
                den = U(p, 0x86) - U(p, 0x52);
                num = U(p, 0x86) - U(a, 0x36);
            }
        }
        t = (num << 10) / den;
        h = U(p, 0x50) - U(p, 0x32);
        U(a, 0x32) = U(p, 0x32) + ((h * rsin(t)) >> 12) - 0x60;
        if (f_TestAndQueueActorForRender(a) != 0) {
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

/* Spawns one curved-support contact actor, links it to the parent, installs
 * f_HandleCurvedSupportContactActor, and records which of the two table-defined sides it occupies. */
u8 *f_SpawnCurvedSupportContactActor(s32 a, u8 b) {
    u8 *p = f_AllocateActorRecordByType(1, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = f_HandleCurvedSupportContactActor;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x2] = 13;
    p[0x3] = b;
    return p;
}

extern u8 D_800BF9EA;
/* Projects g_DryingFish into the four rack slots. Ready slots spawn collectible Dried Fish; unfinished slots
 * spawn drying visuals. */
void f_SpawnDryingRackContents(AreaPartsOwner *a)
{
    u8 *g;

    f_SpawnAreaIndexedPersistentPickupAlternateMode(a->parts[10], 7);
    g = (u8 *)&g_GameState;
    if (g[0x17E] & 1) {
        if (g[0x17A] & 1) {
            g[0x17A] |= 0x10;
            f_SpawnDriedFishPickup(a->parts[3], 0);
        }
        if (g[0x17A] & 2) {
            g[0x17A] |= 0x20;
            f_SpawnDriedFishPickup(a->parts[5], 1);
        }
        if (g[0x17A] & 4) {
            g[0x17A] |= 0x40;
            f_SpawnDriedFishPickup(a->parts[7], 2);
        }
        if (g[0x17A] & 8) {
            g[0x17A] |= 0x80;
            f_SpawnDriedFishPickup(a->parts[9], 3);
        }
    } else {
        if (g[0x17A] & 1) {
            if (g[0x17A] & 0x10) {
                f_SpawnDriedFishPickup(a->parts[3], 0);
            } else {
                f_SpawnSmallFishActor(a->parts[3], 2, 0);
            }
        }
        if (D_800BF9EA & 2) {
            if (D_800BF9EA & 0x20) {
                f_SpawnDriedFishPickup(a->parts[5], 1);
            } else {
                f_SpawnSmallFishActor(a->parts[5], 2, 1);
            }
        }
        if (D_800BF9EA & 4) {
            if (D_800BF9EA & 0x40) {
                f_SpawnDriedFishPickup(a->parts[7], 2);
            } else {
                f_SpawnSmallFishActor(a->parts[7], 2, 2);
            }
        }
        if (D_800BF9EA & 8) {
            if (D_800BF9EA & 0x80) {
                f_SpawnDriedFishPickup(a->parts[9], 3);
            } else {
                f_SpawnSmallFishActor(a->parts[9], 2, 3);
            }
        }
    }
}

extern u8 g_ItemUseState;
/* Consumes the active Small Fish use interaction and fills the next free low bit in g_DryingFish before
 * spawning its rack visual. */
void f_HandleDryingRackFishPlacement(AreaPartsOwner *a)
{
    u8 *g = g_Tomba;
    u8 *s;
    u8 f;
    s32 k;
    s32 m;

    switch (a->pad[7]) {
    case 0:
        if (g_SceneState_u8Array[2] != 0 && g_SceneState_u8Array[3] == 0x77) {
            a->pad[7] = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        a->pad[7] = 2;
        g[0x147] = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(g + 0x2C, H_f12c(a, 0x2E), H_f12c(a, 0x36)), H_f12c(g, 0x140), 0);
        f_ResetTombaControlState(g);
        f_ApplyTombaFacingYaw(g);
        break;
    case 2:
        if (g_ItemUseState != 0) {
            break;
        }
        s = (u8 *)&g_GameState;
        f = s[0x17A];
        if (!(f & 1)) {
            s[0x17A] = f | 1;
            k = 3;
            m = 0;
        } else if (!(f & 2)) {
            s[0x17A] = f | 2;
            k = 5;
            m = 1;
        } else if (!(f & 4)) {
            s[0x17A] = f | 4;
            k = 7;
            m = 2;
        } else if (f & 8) {
            a->pad[7] = 3;
            break;
        } else {
            s[0x17A] = f | 8;
            k = 9;
            m = 3;
        }
        f_SpawnSmallFishActor(a->parts[k], 2, m);
        a->pad[7] = 0;
        f_EndScriptedInteractionAudio();
        break;
    case 3:
        a->pad[7] = 0;
        break;
    }
}

/* Advances the drying rack's linked segment rotations in alternating directions toward their deployed
 * quarter-turns, propagating rotation to the next segment and lowering the rack as each joint settles. */
s32 f_DeployDryingRackSegments(AreaPartsOwner *a)
{
    s16 i;
    u8 *p;
    AreaPartsOwner *q;
    s32 m;

    for (i = a->pad[8] - 1; i >= 2; i--) {
        q = (AreaPartsOwner *)((s32 *)a + i);
        p = q->parts[0];
        if (W_d1fb(p, 0x30) + 0x30 < H_f12c(a, 0x64)) {
            break;
        }
        if (H_f12c(p, 0x16) == 2) {
            continue;
        }
        m = i & 1;
        switch (m) {
        case 0:
            H_f12c(p, 0xC) += 0x80;
            H_f12c(q->parts[0], 0xC) &= 0xFFF;
            if (i != a->pad[8] - 1) {
                H_f12c(a->parts[i + 1], 0xC) -= 0x80;
                H_f12c(a->parts[i + 1], 0xC) &= 0xFFF;
            }
            H_f12c(q->parts[0], 0x16) = 1;
            if (H_f12c(q->parts[0], 0xC) > 0x400) {
                H_f12c(q->parts[0], 0xC) = 0x400;
                H_f12c(q->parts[0], 0x16) = 2;
                H_f12c(a, 0x66) -= 0x30;
            }
            break;
        case 1:
            H_f12c(p, 0xC) -= 0x80;
            H_f12c(q->parts[0], 0xC) &= 0xFFF;
            if (i != a->pad[8] - 1) {
                H_f12c(a->parts[i + 1], 0xC) += 0x80;
                H_f12c(a->parts[i + 1], 0xC) &= 0xFFF;
            }
            H_f12c(q->parts[0], 0x16) = 1;
            if (H_f12c(q->parts[0], 0xC) < 0xC00) {
                H_f12c(q->parts[0], 0xC) = 0xC00;
                H_f12c(q->parts[0], 0x16) = 2;
                H_f12c(a, 0x66) -= 0x30;
            }
            break;
        }
    }
    if (H_f12c(a->parts[5], 0x16) > 0) {
        H_f12c(a->parts[2], 0x16) = 1;
    } else {
        H_f12c(a->parts[2], 0x16) = 0;
    }
    return 0;
}

#define SLOT(b, i) ((b)->parts[i])
/* Retracts one drying-rack joint chain at a time toward angle zero, propagates inverse rotation to its
 * neighbor, raises the rack as joints settle, and returns nonzero once the final segment is at rest. */
s32 f_RetractDryingRackSegments(AreaPartsOwner *a)
{
    s16 i;
    u8 *p;
    AreaPartsOwner *q;
    s16 r;
    u16 h;
    s16 d;
    s32 j;

    if (H_f12c(a->parts[5], 0x16) > 0) {
        H_f12c(a->parts[2], 0x16) = 1;
    } else {
        H_f12c(a->parts[2], 0x16) = 0;
    }
    for (i = 1; i < a->pad[8]; i++) {
        q = (AreaPartsOwner *)((s32 *)a + i);
        do {
            do {
                p = q->parts[0];
            } while (0);
        } while (0);
        r = H_f12c(p, 0xC);
        __asm__ volatile("");
        h = U(p, 0xC);
        if (r == 0) {
            continue;
        }
        if (r < 0x800) {
            if (r < 0x81) {
                goto stop;
            }
            H_f12c(p, 0xC) = h - 0x80;
            H_f12c(q->parts[0], 0xC) &= 0xFFF;
            H_f12c(q->parts[0], 0x16) = 1;
            d = 0x80;
        } else {
            if (r >= 0xF80) {
                goto stop;
            }
            H_f12c(p, 0xC) = h + 0x80;
            H_f12c(q->parts[0], 0xC) &= 0xFFF;
            H_f12c(q->parts[0], 0x16) = 1;
            d = -0x80;
        }
        goto next;
    stop:
        H_f12c(p, 0xC) = 0;
        do {
            H_f12c(q->parts[0], 0x16) = 0;
            H_f12c(a, 0x66) += 0x30;
            d = h;
        } while (0);
    next:
        if (i < a->pad[8] - 1) {
            H_f12c(a->parts[i + 1], 0xC) += d;
            H_f12c(a->parts[i + 1], 0xC) &= 0xFFF;
        }
        break;
    }
    j = a->pad[8] - 1;
    return H_f12c(SLOT(a, j), 0x16) == 0;
}

/* Oscillates the drying rack's hanging child models around small pitch/yaw limits while the rack moves.
 * Returns nonzero when the last segment reaches the controller's vertical threshold. */
s32 f_AnimateDryingRackContents(AreaPartsOwner *a, AreaPartsOwner *b)
{
    s32 i;
    s32 j;

    if (g_FrameCounter_u16 & 3) {
        return 0;
    }
    for (i = 1; i < a->pad[8]; i++) {
        H_f12c(a->parts[i], 0xA) += U(a->parts[i], 0x14);
        H_f12c(a->parts[i], 0xA) &= 0xFFF;
        if (H_f12c(a->parts[i], 0xA) == 0xC || H_f12c(a->parts[i], 0xA) == 0xFF4) {
            H_f12c(a->parts[i], 0x14) *= -1;
        }
    }
    for (i = 5; i < a->pad[8]; i++) {
        H_f12c(a->parts[i], 0xC) += U(a->parts[i], 0x10);
        H_f12c(a->parts[i], 0xC) &= 0xFFF;
        if (H_f12c(a->parts[i], 0xC) == 0x10 || H_f12c(a->parts[i], 0xC) == 0xFF0) {
            H_f12c(a->parts[i], 0x10) *= -1;
        }
    }
    j = a->pad[8] - 1;
    return W_d1fb(a->parts[j], 0x30) + 0x50 >= H_f12c(a, 0x64);
}

typedef struct { s16 x, y; } S16Pair;
extern S16Pair D_8014AA58[];
/* f_DeployDryingRackToConfiguredHeight, inlined */
static inline void inl_8013A784(u8 *a) {
    s32 lim;
    s32 y;

    if (a[3] == 0) {
        lim = M2C_FIELD(a, s16 *, 0x68);
        y = lim << 16;
    } else {
        lim = M2C_FIELD(a, s16 *, 0x62);
        y = lim << 16;
    }
    do {
        M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x50) << 8;
        f_UpdateActorUnscaledModelTransforms(a);
        f_DeployDryingRackSegments(a);
    } while (M2C_FIELD(a, s16 *, 0x32) < lim);
    M2C_FIELD(a, s32 *, 0x30) = y;
}
/* Initializes the drying-rack controller's coordinates and thirteen segment records, projects the persistent
 * rack state, and settles the rack geometry. */
void f_InitializeDryingRackControllerState(u8 *a) {
    s32 i;
    u8 *e;

    M2C_FIELD(a, s16 *, 0x60) = -0x92E;
    M2C_FIELD(a, s16 *, 0x62) = -0x550;
    M2C_FIELD(a, s16 *, 0x64) = -0x46A;
    M2C_FIELD(a, s16 *, 0x66) = 0x1E0;
    M2C_FIELD(a, s16 *, 0x68) = -0x788;
    M2C_FIELD(a, s16 *, 0x50) = 0x980;
    M2C_FIELD(a, s32 *, 0x2C) = 0x24C30000;
    M2C_FIELD(a, s32 *, 0x34) = 0x14F10000;
    a[0x5E] = 0;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    M2C_FIELD(a, s32 *, 0x30) = M2C_FIELD(a, s16 *, 0x60) << 16;
    for (i = 0; i < a[8]; i++) {
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 6) = i - 1;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 0) = 0;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 2) = D_8014AA58[i].x;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 4) = D_8014AA58[i].y;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s32 *, 8) = 0;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s32 *, 0xC) = 0;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 0x14) = -1;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 0x10) = -2;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), s16 *, 0x16) = 0;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), u8 *, 0x3E) = i;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0 + i * 4), u8 *, 0x3F) = 0;
    }
    inl_8013A784(a);
}

extern AreaPartsOwner *D_800BF854;
static inline s32 DryingRackInit(AreaPartsOwner *a)
{
    s32 i;
    u8 *g;

    if (g_FreeModelPartCount < 0xD) {
        return 1;
    }
    a->pad[8] = 0xD;
    a->pad[9] = 0xD;
    a->pad[0xB] = 0;
    a->pad[0xD] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x26);
    }
    a->pad[3] = 0;
    g = (u8 *)&g_GameState;
    if (g[0x268] == 0 && g[0x49] != 0xFF) {
        f_SpawnStarShapedCogPickup(a->parts[4]);
    }
    f_InitializeDryingRackControllerState(a);
    f_SpawnDryingRackContents(a);
    return 0;
}
/* Top-level drying-rack/net controller. It owns thirteen segment records, Cog and fish spawns, follows the
 * linked grab handle, moves between rack bounds, and updates persistent drying state. */
void f_HandleDryingRackController(AreaPartsOwner *a)
{
    u8 *g;
    AreaPartsOwner *p;
    s32 i;
    s32 j;
    s32 r;

    switch (a->pad[4]) {
    case 0:
        D_800BF854 = a;
        a->pad[0xBF] = 0;
        if (DryingRackInit(a) != 0) {
            a->pad[4] = 3;
            break;
        }
        a->pad[0] = 1;
        a->pad[0x29] = 0;
        H_f12c(a, 0x80) = 0x60;
        H_f12c(a, 0x82) = 0xC0;
        H_f12c(a, 0x84) = 0x10;
        H_f12c(a, 0x86) = 0x60;
        a->pad[4]++;
        break;
    case 1:
        if (g_IntroCutscene == 2 || g_Tomba_zone != 1) {
            f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - U(a, 0x32)));
            p = *(AreaPartsOwner **)(a->pad + 0x10);
            if (a->pad[1] != 0) {
                goto on;
            }
            if (p->pad[1] != 0) {
                a->pad[1] = 1;
                f_QueueClass4ActorForRender(a);
            }
        }
        if (a->pad[1] == 0) {
            goto parts;
        }
    on:
        if (p->pad[0x5E] == 1) {
            a->pad[0x5E] = 2;
        } else if (p->pad[0x5E] == 2) {
            a->pad[0x5E] = 1;
        } else {
            a->pad[0x5E] = 0;
        }
        if (a->pad[0x5E] == 1) {
            W_d1fb(a, 0x30) -= H_f12c(a, 0x50) << 8;
            if (H_f12c(a, 0x32) <= H_f12c(a, 0x60)) {
                W_d1fb(a, 0x30) = H_f12c(a, 0x60) << 16;
                {
                    u8 *g2 = (u8 *)&g_GameState;
                    g2[0x17E] |= 1;
                }
                a->pad[0x5E] = 0;
                a->pad[0xBF] = 0;
                goto seg;
            }
            {
                u8 *g3 = (u8 *)&g_GameState;
                g3[0x17E] &= 0xFE;
            }
        } else if (a->pad[0x5E] == 2) {
            W_d1fb(a, 0x30) += H_f12c(a, 0x50) << 8;
            if (H_f12c(a, 0x32) >= H_f12c(a, 0x62)) {
                W_d1fb(a, 0x30) = H_f12c(a, 0x62) << 16;
                a->pad[0x5E] = 0;
                a->pad[0xBF] = 1;
                goto seg;
            }
        } else {
            goto seg;
        }
        if ((U(p->parts[0], 0xC) & 0xF00) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
        }
    seg:
        switch (a->pad[5]) {
        case 0:
            if (a->pad[0x5E] == 1) {
                if (f_RetractDryingRackSegments(a) != 0) {
                    a->pad[6] = 0;
                    a->pad[5]++;
                }
            } else if (a->pad[0x5E] == 2) {
                f_DeployDryingRackSegments(a);
            }
            break;
        case 1:
            if (f_AnimateDryingRackContents(a, p) != 0) {
                a->pad[6] = 0;
                a->pad[5]--;
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
    parts:
        for (j = 0; j < a->pad[8]; j++) {
            a->parts[j][0x3F] = a->pad[1];
        }
        a->pad[0x29] = 0;
        f_HandleDryingRackFishPlacement(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_HandleDryingRackController();
/* Spawns the drying-rack controller, links it to the grab handle, and installs f_HandleDryingRackController. */
u8 *f_SpawnDryingRackController(s32 a) {
    u8 *p = f_AllocateActorRecordByType(3, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = f_HandleDryingRackController;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x2] = 16;
    return p;
}

/* Advances the drying rack one update at a time, articulating its segments until the variant-selected target
 * height is reached, then snaps to the exact fixed-point target. */
void f_DeployDryingRackToConfiguredHeight(u8 *a) {
    s32 lim;
    s32 y;

    if (a[3] == 0) {
        lim = M2C_FIELD(a, s16 *, 0x68);
        y = lim << 16;
    } else {
        lim = M2C_FIELD(a, s16 *, 0x62);
        y = lim << 16;
    }
    do {
        M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x50) << 8;
        f_UpdateActorUnscaledModelTransforms(a);
        f_DeployDryingRackSegments(a);
    } while (M2C_FIELD(a, s16 *, 0x32) < lim);
    M2C_FIELD(a, s32 *, 0x30) = y;
}

/* Standalone drying-rack setup path. It allocates thirteen segment records, projects Cog and fish state, and
 * returns zero on success. */
s32 f_SetupDryingRackController(AreaPartsOwner *a) {
    s32 i;
    u8 *g;

    if (g_FreeModelPartCount < 0xD) {
        return 1;
    }
    a->pad[8] = 0xD;
    a->pad[9] = 0xD;
    a->pad[0xB] = 0;
    a->pad[0xD] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x26);
    }
    g = (u8 *)&g_GameState;
    a->pad[3] = 0;
    if (g[0x268] == 0 && g[0x49] != 0xFF) {
        f_SpawnStarShapedCogPickup((s32)a->parts[4]);
    }
    f_InitializeDryingRackControllerState(a);
    f_SpawnDryingRackContents(a);
    return 0;
}

#define PT_e2d4(a, i) (*(u8 **)((a) + 0xC0 + (i) * 4))
extern s16 *D_8014AAB0[];
extern s16 D_8014AA90[];
/* Lifecycle callback for later curved-support variants. It allocates a two-segment model; variant 0 reacts to
 * Tomba and spawns Lost and Found fish, while variants 1/2 reuse rope-swing interaction and variant 2 has
 * fixed table placement. */
void f_HandleCurvedSupportSceneryActor(u8 *a) {
    s32 i;
    s16 *p;
    u8 *q;
    u8 *g;
    s32 s, x, y, r, v;

    switch (a[4]) {
    case 0:
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        a[8] = 2;
        a[9] = 2;
        H_f12c(a, 0x80) = 0x1E;
        H_f12c(a, 0x82) = 0x3C;
        H_f12c(a, 0x84) = 0x32;
        H_f12c(a, 0x86) = 0x64;
        a[4] = 1;
        a[0] = 1;
        a[0x29] = 0;
        a[0xD] = 0;
        a[0xB] = 0;
        p = D_8014AAB0[a[3]];
        for (i = 0; i < a[8]; i++) {
            q = f_AllocateActorModelPart();
            PT_e2d4(a, i) = q;
            H_f12c(q, 6) = i - 1;
            H_f12c(PT_e2d4(a, i), 0) = *p++;
            H_f12c(PT_e2d4(a, i), 2) = *p++;
            H_f12c(PT_e2d4(a, i), 4) = *p++;
            W_d1fb(PT_e2d4(a, i), 8) = 0;
            W_d1fb(PT_e2d4(a, i), 0xC) = 0;
            f_SetActorPartModel(PT_e2d4(a, i), 0xC, *p++);
        }
        switch (a[3]) {
        case 0:
            if (g_EventLostAndFound != 0) {
                f_SpawnSmallFishActor(a, 5, 2);
                f_SpawnSmallFishActor(a, 5, 3);
            }
            break;
        case 2:
            H_f12c(a, 0x2E) = 0x4E74;
            H_f12c(a, 0x32) = -0xE90;
            H_f12c(a, 0x36) = 0x2284;
            H_f12c(a, 0x54) = 0;
            H_f12c(a, 0x56) = 0xC00;
            H_f12c(a, 0x58) = 0;
            H_f12c(a, 0x4A) = 0;
            H_f12c(a, 0x60) = U(a, 0x32);
            break;
        }
        break;
    case 1:
        if ((u8)(g_TombaZone - 0x17) < 9 && f_TestAndQueueActorForRender(a) != 0) {
            switch (a[3]) {
            case 0:
                g = g_Tomba;
                if (a[0x29] != 0) {
                    if (g[0x147] & 1) {
                        s = -H_f12c(g, 0x58);
                    } else {
                        s = H_f12c(g, 0x58);
                    }
                    x = -rsin(s) >> 9;
                    y = rcos(s) >> 9;
                    r = ratan2(y, 0x6E);
                    v = ratan2(x, 0x6E);
                    H_f12c(*(u8 **)(a + 0xC4), 0) = D_8014AA90[4] + x;
                    H_f12c(*(u8 **)(a + 0xC4), 2) = D_8014AA90[5] + y;
                    H_f12c(*(u8 **)(a + 0xC4), 8) = r;
                    H_f12c(*(u8 **)(a + 0xC4), 0xA) = -v;
                }
                break;
            case 1:
            case 2:
                f_UpdateRopeSwingInteraction(a);
                break;
            }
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

/* Spawns the combined scenery child for a later curved-support variant, links it to the parent, and installs
 * f_HandleCurvedSupportSceneryActor. */
u8 *f_SpawnCurvedSupportSceneryActor(s32 a, u8 b) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = f_HandleCurvedSupportSceneryActor;
    M2C_FIELD(p, s32 *, 0x10) = a;
    p[0x2] = 17;
    p[0x3] = b;
    return p;
}

/* Starts a contact-particle emitter when the curved-support scenery receives contact, tracks the emitter
 * through its active phases, and permits a new emitter after Tomba's Z position changes. */
void f_UpdateCurvedSupportContactParticles(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            g_ScratchVectorA[0] = U(a, 0x2E);
            g_ScratchVectorA[1] = U(a, 0x32);
            g_ScratchVectorA[2] = U(a, 0x36);
            if (f_SpawnContactParticleEmitter(a, H_f12c(a, 0x40), g_ScratchVectorA) != 0) {
                a[0x5E] = 1;
                a[5] = 1;
            }
        }
        break;
    case 1:
        if (a[0x5E] == 0) {
            H_f12c(a, 0x60) = g_TombaY;
            H_f12c(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (H_f12c(a, 0x40) < 0x2F) {
            H_f12c(a, 0x40) = U(a, 0x40) + 1;
        }
        if (H_f12c(a, 0x60) != g_TombaY) {
            a[5] = 0;
        }
        H_f12c(a, 0x60) = g_TombaY;
        break;
    }
}

/* Lifecycle callback for the curved-support contact emitter. It initializes collision bounds and timers,
 * emits contact particles while active, handles forced-contact state, and clears hit flags. */
void f_HandleCurvedSupportContactEmitterActor(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s16 *, 0x80) = 0x50;
        M2C_FIELD(arg0, s16 *, 0x82) = 0xA0;
        M2C_FIELD(arg0, s16 *, 0x84) = 0xC8;
        M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        M2C_FIELD(arg0, s8 *, 0) = 1;
        M2C_FIELD(arg0, s8 *, 0xB) = 0;
        M2C_FIELD(arg0, s8 *, 0x2B) = 0;
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        M2C_FIELD(arg0, u8 *, 0x5E) = 0U;
        M2C_FIELD(arg0, s16 *, 0x40) = 0x1E;
        return;
    case 1:
        if (f_TestAndQueueActorForRender(arg0) != 0) {
            f_UpdateCurvedSupportContactParticles(arg0);
        }
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        M2C_FIELD(arg0, s8 *, 0x2B) = 0;
        return;
    case 2:
        if (M2C_FIELD(arg0, u8 *, 5) == 0) {
            M2C_FIELD(arg0, u8 *, 4) = 1U;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s8 *, 0x29) = 1;
            M2C_FIELD(arg0, u8 *, 5) = (u8) M2C_FIELD(arg0, u8 *, 0x5E);
        }
        f_UpdateCurvedSupportContactParticles(arg0);
        return;
    case 3:
        f_DestroyActor(arg0);
        return;
    }
}

void func_8013AEC0(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0x50;
    M2C_FIELD(arg0, s16 *, 0x82) = 0xA0;
    M2C_FIELD(arg0, s16 *, 0x84) = 0xC8;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
    M2C_FIELD(arg0, s16 *, 0x40) = 0x1E;
}

void func_8013AEEC(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        M2C_FIELD(arg0, s8 *, 4) = 1;
        M2C_FIELD(arg0, s8 *, 0) = 1;
        M2C_FIELD(arg0, s8 *, 0x29) = 1;
        M2C_FIELD(arg0, u8 *, 5) = (u8) M2C_FIELD(arg0, u8 *, 0x5E);
    }
}

typedef struct { s16 unk0; s16 x, y, z; } PartPose;
extern PartPose D_8014AABC[3];
extern PartPose D_8014AAD4[3];
typedef struct { u8 pad[0x5E]; u8 pose; u8 pad2[0xC0 - 0x5F]; s16 *parts[3]; } PosedActor;
/* Configures the Magic Flower's three model parts from one of two coordinate/model-index tables and records
 * whether the watered model state is active. */
void f_SetMagicFlowerModelState(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            f_SetActorPartModel(a->parts[i], c, i);
            a->parts[i][0] = D_8014AABC[i].x;
            a->parts[i][1] = D_8014AABC[i].y;
            a->parts[i][2] = D_8014AABC[i].z;
        } else {
            f_SetActorPartModel(a->parts[i], c, i + 3);
            a->parts[i][0] = D_8014AAD4[i].x;
            a->parts[i][1] = D_8014AAD4[i].y;
            a->parts[i][2] = D_8014AAD4[i].z;
        }
    }
    a->pose = b;
}

void D_8004C930();
/* Runs a Magic Flower watering and bloom sequence. It records the flower bit in g_MagicFlowersWatered, shows
 * message 0x5B, changes the three-part model, spawns water/bloom effects, and handles the later contact
 * animation. */
void f_UpdateMagicFlowerWateringSequence(u8 *a, s32 b) {
    u16 v;
    u8 *p;

    switch (a[5]) {
    case 0:
        if (a[0x29] == 1) {
            a[5]++;
            f_SetMagicFlowerModelState(a, 0, b);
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

/* Full Magic Flower lifecycle callback. It projects watered-state bits into model state, handles Tomba
 * interaction and custom messages 0x61/0x62, runs the watering sequence, and refreshes collision and model
 * state. */
void f_HandleMagicFlowerActor(u8 *a)
{
    s32 s = a[4];
    u8 *g;

    switch (s) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 3, *(s32 *)(g + 0x7C), D_8014AABC_u8Array) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x80);
            {
                u8 *st = (u8 *)&g_GameState;
                if (st[3] != 0) {
                    a[4] = 3;
                    break;
                }
                if ((st[0x1A3] >> a[3]) & 1) {
                    a[0x5E] = 0;
                    f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
                } else {
                    f_SetMagicFlowerModelState(a, 1, 0x1F);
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
            f_UpdateMagicFlowerWateringSequence(a, 0x1F);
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

extern s16 g_GroundPitch_s16;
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
    x = g_GroundYaw;
    y = g_GroundPitch_s16;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    M2C_FIELD(a->parts[0], s16 *, 0xA) = M2C_FIELD(a->b, s16 *, 0x7C);
    return 0;
}

/* Matches an Evil Pig door against the current travel list, suppresses destroyed doors, initializes its
 * model, and selects open, closed, or entering state from current area and the persistent opened-door
 * bitfield. */
void f_InitializeEvilPigDoorFromTravelState(u8 *a, s32 b) {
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
    if (f_InitializeEvilPigDoorActor(a, b) != 0) {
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
/* Runs the Evil Pig door opening transition: locks scene control, faces the door toward Tomba, rotates its
 * two leaves apart, waits, sets the persistent opened bit, and restores scene control. */
void f_OpenEvilPigDoor(u8 *a) {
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

/* Moves and fades Tomba into an open Evil Pig door after contact, then starts the door's table-selected warp
 * destination. */
void f_EnterEvilPigDoor(u8 *a) {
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
/* Runs the Evil Pig door destruction cutscene. It sets the persistent destroyed bit, locks camera/player
 * state, shakes and bursts all three model parts into effects, then removes the door and restores scene
 * control. */
void f_DestroyEvilPigDoor(u8 *a, u16 *b) {
    s16 v[8];
    u8 *p;
    u8 *q;
    u16 t;

    switch (a[5]) {
    case 0:
        H_f12c(a, 0x40) = 0x3C;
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
        if (--H_f12c(a, 0x40) == -1) {
            H_f12c(a, 0x40) = 0x3C;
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
            H_f12c(P_7be1(a, 0xC0), 2) = (g_FrameCounter_u16 & 1) * 6;
            H_f12c(P_7be1(a, 0xC0), 0) = ((rand() & 3) - 2) * 6;
        }
        break;
    case 4:
        if (--H_f12c(a, 0x40) == -1) {
            a[4] = 3;
            g_ScriptedInteractionMode = 0;
            f_RestorePreviousCameraMode();
        }
        a[1] = 0;
        break;
    }
}

extern ClutCycle D_8014ABDC[];
extern s8 D_8014C77C[];
/* Initializes or advances the compact animated-texture stream used by the Evil Pig door scene and uploads its
 * selected frame. */
void f_UpdateEvilPigDoorAnimatedTexture(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_8014C77C[i] = 0;
        }
        return;
    }
    e = D_8014ABDC;
    for (i = 0; i < 1; i++, e++) {
        if (--D_8014C77C[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_8014C77C[i] = e->ptr[1];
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
void f_HandleEvilPigDoorActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            f_UpdateEvilPigDoorAnimatedTexture(0);
            a[0xBF] = 0xE0;
            *(s16 *)(a + 0x7E) = 0x1B;
            *(s16 *)(a + 0x7C) = 0x400;
            *(s16 *)(a + 0x7A) = 0xB;
            *(s16 *)(a + 0x78) = 0x30;
            a[5]++;
        case 1:
            f_InitializeEvilPigDoorFromTravelState(a, D_8014ABE8);
            break;
        case 2:
            if (f_ApproximateVectorLength3D(g_TombaX - *(s16 *)(a + 0x2E), g_TombaY - *(s16 *)(a + 0x32), g_TombaZ - *(s16 *)(a + 0x36)) <= 1000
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
            f_UpdateEvilPigDoorAnimatedTexture(1);
            f_UpdateActorScaledModelTransforms(a);
        }
        switch (a[0x5E]) {
        case 0:
            f_OpenEvilPigDoor(a);
            a[0x29] = 0;
            break;
        case 1:
            f_EnterEvilPigDoor(a);
            a[0x29] = 0;
            break;
        case 2:
            f_DestroyEvilPigDoor(a, D_8014AC08);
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

extern u8 D_8014AC18[];
extern u8 D_8014AF20[];
/* Update callback for local effect type 0x100. Six Kainen-house placement records spawn this progress-gated
 * model effect; it selects the pre- or post-progress animation data and retires after Kainen-house progress
 * 0x1B. */
void f_UpdateKainenHouseProgressEffectActor(u8 *a)
{
    u8 *p;
    s32 t;
    u8 k;
    s32 c;

    switch (a[4]) {
    case 0:
        if (D_800BF9E0 < 0x1C) {
            M2C_FIELD(a, u16 *, 4) = 1;
        } else {
            a[4] = 3;
            break;
        }
    case 1:
        if (g_SeesawMovementAxis == 1) {
            break;
        }
        p = M2C_FIELD(a, u8 **, 0x38);
        M2C_FIELD(a, u8 **, 0x34) = p;
        if (p == NULL) {
            M2C_FIELD(a, u8 **, 0x34) = D_8014AC18;
            k = a[3];
            c = 0x80;
if (k == c) {
                M2C_FIELD(a, u8 **, 0x34) = NULL;
                a[4] = 3;
                break;
            }
            if (k < 2) {
                t = D_800BF9E0 < 6;
            } else {
                t = D_800BF9E0 < 0x10;
            }
            if (t == 0) {
                M2C_FIELD(a, u8 **, 0x34) = D_8014AF20;
                a[3] = c;
            }
        }
        if (g_Tomba_zone < 0xC) {
            if (f_TestEffectVisibility(a) == 0) {
                f_ResolveEffectEightByteStreamPayload(a);
            }
        } else {
            a[4] = 3;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z, w; } Particle8;
/* Update callback for local effect type 0x101, spawned by the Kainen-house scene controller. It initializes
 * one or seven particles according to quest progress and advances their randomized falling drift. */
void f_UpdateKainenHouseFallingParticleActor(u8 *a)
{
    s32 n;
    s32 i;
    Particle8 *p;
    u8 *g;

    switch (a[4]) {
    case 0:
        if (D_800BF9E0 >= 0x1C) {
            a[4] = 3;
            break;
        }
        if (D_800BF9E0 < 6) {
            M2C_FIELD(a, s16 *, 0x4E) = 7;
            n = 7;
        } else {
            M2C_FIELD(a, s16 *, 0x4E) = 1;
            n = 1;
        }
        p = (Particle8 *)(a + 0x50);
        while (n > 0) {
            p->x = M2C_FIELD(a, s16 *, 0x2C) + f_RandomIntegerInRange(0, 0x80);
            p->y = M2C_FIELD(a, s16 *, 0x2E) + f_RandomIntegerInRange(-0x80, 0);
            n--;

            p->z = M2C_FIELD(a, s16 *, 0x30) + f_RandomIntegerInRange(0, 0x20);

            p->w = f_RandomIntegerInRange(0xE0, 0x120);
            p++;

        }
        a[4] = 1;
    case 1:
        g = g_Tomba;
        if (g[0x16B] == 1) {
            break;
        }
        if (g[0x2A] >= 0xC || (M2C_FIELD(a, s32 *, 0x34) = M2C_FIELD(a, s32 *, 0x38)) == 0) {
            a[4] = 3;
            break;
        }
        p = (Particle8 *)(a + 0x50);
        if (D_800BF9E0 < 6) {
            for (i = 0; i < M2C_FIELD(a, s16 *, 0x4E); i++) {
                p->x += -1 + ((rand() >> 7) & 3);
                p->y = (s16)(p->y - 0xE) - ((rand() >> 8) & 0xF);
                p->z += -2 + ((rand() >> 7) & 3);
                p++;
            }
        } else {
            for (i = 0; i < M2C_FIELD(a, s16 *, 0x4E); i++) {
                p->x += -3 + ((rand() >> 7) & 7);
                p->y = (s16)(p->y - 0xE) - ((rand() >> 8) & 0xF);
                p->z += -4 + ((rand() >> 7) & 7);
                p++;
            }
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

/* Update callback for local effect type 0x103. It advances five points around a rising, accelerating spiral
 * and is spawned by the segmented town actor's variant effect path. */
void f_UpdateA00SpiralParticleActor(u8 *a)
{
    s32 i;
    s32 ang;
    s32 dy;
    s16 *p;
    s16 *q;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        H_f12c(a, 0x4E) = 5;
        H_f12c(a, 0x48) = (rand() >> 8) & 0x1FF;
        H_f12c(a, 0x4A) = -0x1E;
        H_f12c(a, 0x32) = -0x32;
        p = (s16 *)(a + 0x50);
        i = 0;
        q = (s16 *)(a + 0x56);
        for (; i < 5; i++) {
            *p = U(a, 0x2C);
            q[i * 4 - 1] = U(a, 0x30);
            q[i * 4 - 2] = U(a, 0x2E) + (rand() >> 10);
            q[i * 4] = (rand() & 0xFF) + 0x80;
            p += 4;
        }
    case 1:
        if (g_Tomba_zone >= 0xC) {
            a[4] = 3;
            break;
        }
        W_d1fb(a, 0x34) = W_d1fb(a, 0x38);
        if (W_d1fb(a, 0x34) == 0) {
            a[4] = 3;
        }
        p = (s16 *)(a + 0x50);
        i = 0;
        q = (s16 *)(a + 0x52);
        ang = H_f12c(a, 0x48);
        dy = H_f12c(a, 0x4A);
        for (; i < 5; i++) {
            *p += rcos(ang) >> 8;
            {
                s32 t = rsin(ang) >> 8;

                q[i * 4 + 1] -= 0xA;
                q[i * 4 + 1] += t;
            }
            q[i * 4] += dy;
            ang += 0x333;
            p += 4;
        }
        H_f12c(a, 0x4A) = dy + 4;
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

typedef struct { s16 x, y, z; } V3C9C0;
extern u8 D_80109FC0[];
extern s32 D_80109FC4[];
extern V3C9C0 D_80109FD6[];
/* Update callback used by local effect types 0x104 and 0x106. It runs the Kainen-house fire transition,
 * controls its vertical reveal, plays fire sounds, and advances house progress to 7 and 0x11 at the two
 * proven transition boundaries. */
void f_UpdateKainenHouseFireSequenceActor(u8 *a)
{
    u8 *q = a + 0x50;

    switch (a[4]) {
    case 0:
        W_d1fb(a, 0x50) = D_80109FC4[a[3] - 1];
        W_d1fb(a, 4) = 0x10001;
        {
            V3C9C0 *t = &D_80109FD6[a[3]];

            H_f12c(a, 0x2C) = t->x;
            H_f12c(a, 0x2E) = t->y;
            H_f12c(a, 0x30) = t->z;
        }
        *(u8 **)(a + 0x3C) = D_80109FC0;
        H_f12c(a, 0x32) = -0x46;
        W_d1fb(a, 0x48) = 0;
        H_f12c(a, 0x4C) = 0;
        if (D_800BF9E0 >= 6) {
            a[5] = 7;
            D_80109FC0[0] = 8;
        } else {
            a[5] = 0;
            D_80109FC0[0] = 0x10;
        }
    case 1:
        {
            u8 *b = g_Tomba;

            if (b[0x16B] == 1) {
                return;
            }
            if (D_800BF9E0 >= 0x14) {
                a[4] = 3;
                return;
            }
            if (g_InsideWeaponlessInterior == 1) {
                return;
            }
            if (b[0x2A] >= 0x11) {
                return;
            }
        }
        if (--a[6] == 0) {
            a[6] = 3;
            if (++a[7] >= 6) {
                a[7] = 0;
            }
        }
        switch (a[5]) {
        case 0:
            a[5] = 1;
            H_f12c(q, 6) = 0;
        case 1:
            if (D_800BF9E0 >= 6) {
                q[4] = 0x18;
                a[5] = 2;
                f_PlaySoundEffect(7, 0, 0);
                f_PlaySoundEffect(0x94, 0, 0);
            }
            break;
        case 2:
            if (H_f12c(q, 6) < -0xC7) {
                a[5] = 3;
                q[4] = 0x18;
            } else {
                H_f12c(q, 6) -= 6;
            }
            break;
        case 3:
            if (H_f12c(q, 6) < 0) {
                H_f12c(q, 6) += 6;
            } else {
                a[5] = 4;
                q[4] = 0x60;
            }
            break;
        case 4:
            if ((s8)--q[4] < 0) {
                a[5] = 5;
                q[4] = 0x18;
            }
            break;
        case 5:
            if (H_f12c(q, 6) >= -0xC7) {
                H_f12c(q, 6) -= 6;
            } else {
                a[5] = 6;
                q[4] = 0x18;
                D_80109FC0[0] = 8;
            }
            break;
        case 6:
            if (H_f12c(q, 6) < 0) {
                H_f12c(q, 6) += 6;
            } else {
                D_800BF9E0 = 7;
                a[5] = 7;
            }
            break;
        case 7:
            if (D_800BF9E0 == 0x10) {
                a[5] = 8;
                q[4] = 0x1E;
                f_PlaySoundEffect(7, 0, 0);
                f_PlaySoundEffect(0x94, 0, 0);
            }
            break;
        case 8:
            if (H_f12c(q, 6) >= -0xC7) {
                H_f12c(q, 6) -= 3;
            } else {
                D_800BF9E0 = 0x11;
                a[5] = 9;
                q[4] = 0x78;
            }
            break;
        case 9:
            if (H_f12c(q, 6) < 0) {
                H_f12c(q, 6) += 3;
            }
            if ((s8)--q[4] < 0) {
                a[5] = 10;
            }
            break;
        case 10:
            a[4] = 3;
            break;
        }
        if (a[3] == 1 || a[3] == 3) {
            switch (a[5]) {
            case 1:
            case 2:
            case 6:
            case 7:
            case 8:
                break;
            case 3:
            case 4:
            case 5:
            case 9:
            case 10:
                return;
            }
        }
        f_TestEffectVisibility(a);
        break;
    case 2:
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
extern void *g_UiPrimitiveCursor;
extern void f_SetEffectRenderTransform();
/* func_8013EBA0, inlined */
static inline void Fade(u8 *a, u8 *z, u8 *c, s8 x)
{
    s32 r, g, b;
    s16 d;
    s32 t;

    r = c[0];
    g = c[1];
    d = x;
    b = c[2];
    if (a[3] == 1 || a[3] == 3) {
        if ((d -= *(u16 *)(z + 6)) < 0) {
            d = 0;
        }
    } else {
        if ((d -= *(u16 *)(z + 6)) < 0) {
            d = 0;
        }
    }
    r -= d;
    g -= d;
    b -= d;
    if (r < 0) {
        r = 0;
    } else if (r >= 256) {
        r = 255;
    }
    if (g < 0) {
        g = 0;
    } else if (g >= 256) {
        g = 255;
    }
    if (b < 0) {
        b = 0;
    } else if (b >= 256) {
        b = 255;
    }
    c[0] = r;
    c[1] = g;
    c[2] = b;
}
/* Custom draw callback shared by local effect types 0x104 and 0x106. It transforms the current fire mesh,
 * applies the sequence's per-vertex fade, and submits translucent Gouraud quadrilaterals to the ordering
 * table. */
void f_DrawKainenHouseFireSequenceActor(u8 *a)
{
    s32 pad[4];
    T2SVec v[4];
    u8 col[4];
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *otz = &D_1F800080_s32;
    s32 sh;
    u8 *k;
    u8 *q;
    u32 tp;
    u32 w;
    s32 uv;
    s32 n;
    s16 d;
    s32 r, g, b;
    s32 h;
    s32 x;
    s32 *flg = otz;
    u8 *z = a + 0x50;

    do {
    sh = a[7] << 5;
    k = *(u8 **)(a + 0x3C);
    if (k == NULL) {
        return;
    }
    col[0] = k[0] * 10;
    col[1] = k[1] * 10;
    col[2] = k[2] * 10;
    f_SetEffectRenderTransform(a + 0x2C, col, a + 0x48);
    } while (0);
    tp = (k[3] & 0xF) << 22;
    do {
    if (k[3] & 0x80) {
        *(u8 **)(a + 0x40) = NULL;
    } else {
        k += 4;
        *(u8 **)(a + 0x40) = k;
    }
    q = *(u8 **)(a + 0x50);
    } while (0);
    do {
        w = *(u32 *)(q + 4);
        v[0].vx = q[0x1C] << 8;
        v[0].vy = q[0x1E] << 8;
        v[0].vz = q[0xF] << 8;
        v[1].vx = q[0x1D] << 8;
        v[1].vy = q[0x1F] << 8;
        v[1].vz = q[0x13] << 8;
        v[2].vx = q[0x20] << 8;
        v[2].vy = q[0x22] << 8;
        v[2].vz = q[0x17] << 8;
        v[3].vx = q[0x21] << 8;
        v[3].vy = q[0x23] << 8;
        v[3].vz = q[0x1B] << 8;
        gte_ldv3(&v[0], &v[1], &v[2]);
        p->rgb0 = (*(u32 *)(q + 0xC) & 0xFFFFFF) | 0x3E000000;
        p->uv0 = *(u32 *)q + tp;
        __asm__ volatile(".word 0x4A280030");
        p->uv1 = w & 0x7FFFFF;
        uv = *(s32 *)(q + 8);
        p->uv2 = uv;
        gte_stflg(flg);
        if (*flg < 0) {
            q += 0x24;
            continue;
        }
        {
            gte_stsxy3_gt4(p);
            uv >>= 16;
            p->uv3 = uv;
            gte_ldv0(&v[3]);
            p->rgb1 = *(u32 *)(q + 0x10);
            __asm__ volatile(".word 0x4A180001");
            p->rgb2 = *(u32 *)(q + 0x14);
            gte_stflg(flg);
            if (*flg >= 0) {
                gte_stsxy(&p->x3);
                p->rgb3 = *(u32 *)(q + 0x18);
                __asm__ volatile(".word 0x4B68002E");
                gte_stotz(otz);
                do {
                *otz += *(s16 *)(a + 0x32);
                *otz = (*otz >> (*otz >> 10)) + ((*otz >> 10) << 9);
                if ((u32)(*otz - 4) >= 0x7FC) {
                    *otz = -1;
                }
                } while (0);
                if (*otz >= 0) {
                    do { if (a[3] != 1 && a[3] != 3) {
                        switch (a[5]) {
                        case 3:
                        case 4:
                        case 5:
                        case 9:
                        case 10:
                            ((u16 *)&p->uv1)[1] = 0x2E;
                            break;
                        }
                    } } while (0);
                    Fade(a, z, (u8 *)&p->rgb0, q[0x1E]);
                    Fade(a, z, (u8 *)&p->rgb1, q[0x1E]);
                    Fade(a, z, (u8 *)&p->rgb2, q[0x1E]);
                    Fade(a, z, (u8 *)&p->rgb3, q[0x1E]);
                    ((u8 *)&p->uv0)[0] += sh;
                    ((u8 *)&p->uv1)[0] += sh;
                    ((u8 *)&p->uv2)[0] += sh;
                    ((u8 *)&p->uv3)[0] += sh;
                    {
                        do {
                            u32 *e = g_RenderOrderingTables_u32Ptr + *otz;
                            p->tag = *e | 0x0C000000;
                            *e = (u32)p;
                        } while (0);
                    }
                    p++;
                }
            }
        }
        q += 0x24;
    } while ((s32)w > 0);
    g_UiPrimitiveCursor = p;
}

typedef struct { s16 x, y, z, pad; } SVecE;
typedef struct { s32 w[6]; } Tab6;
extern Tab6 D_8010A058;
extern s32 D_1F800084_s32;
#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2 $0, 0(%0); lwc2 $1, 4(%0)" : : "r"(r0))
/* Render callback installed by f_HandleLaunchedTownActorChild. State 0 draws the base transformed sprite;
 * states 1 through 3 select state-specific primitives and use the child color/scale fields. */
void f_DrawLaunchedTownActorChildEffect(u8 *a) {
    Tab6 tab = D_8010A058;
    SVecE v;
    u8 col[3];
    s16 st; s32 sc, x, t;
    s32 *p; s32 *q;

    p = tab.w;
    st = M2C_FIELD(a, s16 *, 0x60);
    sc = (s16)M2C_FIELD(a, u16 *, 0x62);
    v.x = M2C_FIELD(a, s16 *, 0x2E);
    v.y = M2C_FIELD(a, s16 *, 0x32);
    v.z = M2C_FIELD(a, s16 *, 0x36);
    if (st != 0) {
        col[0] = col[1] = col[2] = sc >> 4;
        f_SetEffectRenderTransform(&v, col, a + 0x54);
        q = &p[st]; f_DrawPackedGouraudQuadStream(*q, 0, -0xFA, 0);
    } else {
        x = tab.w[0];
        f_SetEffectProjectionTransform(4);
        p = &D_1F800084_s32;
        __asm__ volatile("");
        AREA_gte_ldv0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x40) == 0) {
            t = (*p * sc) >> 8;
            *p = t;
            D_1F800088 = t;
            f_DrawEffectPrimitiveListWithoutDepthCue(x);
        }
    }
}

#define SB(p, o) (*(s8 *)((u8 *)(p) + (o)))
extern u8 D_8014AFC0[];
/* Update callback for local effect type 0x109, spawned during the final Windmill-collapse stage. It follows
 * the linked mechanism, pulses radial scale and opacity, and times repeated sound 0x1B. */
void f_UpdateWindmillFinalCollapseEffectActor(u8 *a)
{
    u8 *m = *(u8 **)(a + 0x10);
    u8 *z = a + 0x50;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x50) = D_8014AFC0;
        W_d1fb(a, 0x48) = 0;
        H_f12c(a, 0x4C) = 0;
        a[4] = 1;
        z[5] = 0x20;
        z[4] = 0;
        H_f12c(z, 6) = 0;
        H_f12c(z, 8) = 0;
        H_f12c(z, 0xA) = 0x100;
        z[0xC] = 0;
    case 1:
        if ((s8)--z[0xC] <= 0) {
            f_PlaySoundEffect(0x1B, 0xC, 0x24);
            z[0xC] = 0x600 / H_f12c(m, 0x16) + 2;
        }
        switch (a[5]) {
        case 0:
            if (SB(z, 5) >= 0) {
                z[5]++;
            }
            H_f12c(z, 6) += 2;
            if (H_f12c(z, 6) >= 0xA0) {
                a[5]++;
            }
            break;
        case 1:
            H_f12c(z, 6) = (rsin(H_f12c(z, 8)) >> 10) + 0xA0;
            H_f12c(z, 8) += (rand() >> 9) + 0x80;
            if (SB(z, 5) >= 0) {
                z[5]++;
            }
            if (H_f12c(m, 2) < -0x3E8) {
                a[5]++;
            }
            break;
        case 2:
            H_f12c(z, 6) += 0xA;
            if (--z[5] == 0) {
                a[5]++;
            }
            break;
        case 3:
            a[4] = 2;
            break;
        }
        U(a, 0x2E) = U(m, 0x30);
        a[7] = z[4] << 5;
        if (++z[4] >= 6) {
            z[4] = 0;
        }
        f_TestEffectVisibility(a);
        H_f12c(a, 0x4A) += H_f12c(m, 0x16) / 4;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_1F800090_s32_3;
extern u8 D_8014BC8C[][4];
/* Shared draw callback for Windmill local effects 0x109 and 0x10B. It renders eight independently scaled and
 * rotated model instances around the effect origin with a phase-controlled fade. */
void f_DrawWindmillCollapseRadialEffectActor(u8 *a) {
    u8 *a_p = a;
    s32 v[3];
    s32 unused[8];
    u8 *p = a_p + 0x50;
    s32 *d = &D_1F800090_s32_3;
    s32 i = 0;
    WMtx *m = &g_ScratchMatrix0_WMtx;
    WCam *c;

    for (; i < 8; i++) {
        v[0] = (D_8014BC8C[i][0] << 2) * MEMBER_AT(s16, p, 6);
        v[2] = (D_8014BC8C[i][2] << 2) * MEMBER_AT(s16, p, 6);
        v[1] = ((D_8014BC8C[i][1] << 2) * MEMBER_AT(s16, p, 0xA)) >> 7;
        v[0] = (v[0] * 3) >> 8;
        v[2] = (v[2] * 3) >> 8;
        RotMatrix_gte(a_p + 0x48, m);
        ScaleMatrix(m, v);
        MulMatrix0(g_Camera_WCam.f28, m, m);
        ApplyRotMatrix(a_p + 0x2C, m->t);
        c = &g_Camera_WCam;
        m->t[0] += c->t[0];
        {
            s32 y0 = m->t[1];
            s32 y1 = c->t[1];
            s32 z0 = m->t[2];
            s32 z1 = c->t[2];
            m->t[1] = y0 + y1;
            m->t[2] = z0 + z1;
        }
        SetRotMatrix(m);
        SetTransMatrix(m);
        MEMBER_AT(u16, a_p, 0x4A) += 0x200;
        *d = 0x1000 - (p[5] << 5);
        f_DrawPackedGouraudQuadStream(MEMBER_AT(s32, p, 0), 0, MEMBER_AT(s16, a_p, 0x32), a_p[7]);
    }
}

/* Update callback for local effect type 0x10B, emitted throughout the Windmill collapse. It expands the
 * eight-part radial effect, changes opacity through three phases, and retires it. */
void f_UpdateWindmillCollapseParticleActor(u8 *a)
{
    u8 *p = a + 0x50;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x50) = D_8014AFC0;
        W_d1fb(a, 0x48) = 0;
        H_f12c(a, 0x4C) = 0;
        a[4] = 1;
        p[5] = 0x20;
        p[4] = 0;
        H_f12c(p, 6) = 0;
        H_f12c(p, 8) = 0;
        H_f12c(p, 0xA) = -0x10;
        H_f12c(a, 0x2E) += 0x64;
    case 1:
        switch (a[5]) {
        case 0:
            if ((s8)p[5] >= 0) {
                p[5] += 0xC;
            }
            H_f12c(p, 0xA)--;
            H_f12c(p, 6) += 6;
            if (H_f12c(p, 6) >= 0x80) {
                a[5] = 1;
            }
            break;
        case 1:
            if (p[5] > 0x40) {
                p[5] -= 8;
            }
            H_f12c(p, 0xA)--;
            H_f12c(p, 6) += 6;
            if (H_f12c(p, 6) >= 0xC0) {
                a[5] = 2;
            }
            break;
        case 2:
            if (p[5] > 0x10) {
                p[5] -= 8;
            }
            H_f12c(p, 0xA)--;
            H_f12c(p, 6) += 6;
            if (H_f12c(p, 6) >= 0x100) {
                a[5] = 3;
            }
            break;
        case 3:
            a[4] = 2;
            break;
        }
        a[7] = p[4] << 5;
        p[4]++;
        if (p[4] >= 6) {
            p[4] = 0;
        }
        f_TestEffectVisibility(a);
        H_f12c(a, 0x4A) = 0;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8014BC68[];
extern u16 D_8014BCE4[][2];
extern u8 D_8014BCDC[];
extern u8 D_8014BCCC[];
extern u8 D_8014BCD4[];
/* Update callback for local effect type 0x10C. Eight instances are spawned when the Windmill mechanism
 * strikes its collapse limit; the actor applies variant rotation/delay tables and advances a six-frame fading
 * burst. */
void f_UpdateWindmillCollapseBurstActor(u8 *a)
{
    u8 *q = a + 0x50;
    u8 v;

    switch (a[4]) {
    case 0:
        W_d1fb(a, 0x50) = (s32)D_8014BC68;
        H_f12c(a, 0x48) = D_8014BCE4[a[7]][0];
        H_f12c(a, 0x4A) = D_8014BCE4[a[7]][1];
        H_f12c(a, 0x4C) = 0;
        H_f12c(a, 0x32) = 0;
        a[4] = 1;
        a[5] = D_8014BCDC[a[7]];
        a[6] = 0;
    case 1:
        if (a[5] == 0) {
            if (a[6]++ >= 6) {
                a[4] = 2;
                break;
            }
            a[7] = D_8014BCCC[a[6]];
            v = D_8014BCD4[a[6]];
            q[6] = v;
            q[5] = v;
            q[4] = v;
            f_TestEffectVisibility(a);
        } else {
            a[5]--;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 vx, vy, vz, pad; } RSV;
typedef struct { s16 x, y; } RXY;
typedef struct {
    u32 tag;
    u32 c0;
    s16 x0, y0;
    u32 c1;
    s16 x1, y1;
    u32 c2;
    s16 x2, y2;
    u32 c3;
    s16 x3, y3;
    u32 pad;
} RG4;
typedef struct { s32 v; } ROtz;
extern void *g_RenderOrderingTables;
extern u8 D_8014BD04[];
extern ROtz D_1F800080_ROtz;
extern RXY D_1F800084_RXY;
extern RSV g_ScratchVectorA_RSV;
/* Projects a 3D line segment and emits two layered semi-transparent Gouraud quadrilaterals around its
 * screen-space midpoint. It selects cyclic grayscale corner values, depth-sorts the primitives, and appends
 * the required draw-mode packet. */
void f_DrawA00GouraudRibbonSegment(RSV *va, RSV *vb)
{
    RG4 *p = g_UiPrimitiveCursor;
    RSV *mid = &g_ScratchVectorA_RSV;
    ROtz *otz = &D_1F800080_ROtz;
    ROtz *flg = otz;
    RXY *xy = &D_1F800084_RXY;
    u16 k;
    u8 c;
    u32 col;
    u32 col0;
    u8 *q;
    u32 *e;
    u8 *t;
    u32 code;

    f_SetEffectProjectionTransform(6);
    mid->vx = (va->vx + vb->vx) >> 1;
    mid->vy = (va->vy + vb->vy) >> 1;
    mid->vz = (va->vz + vb->vz) >> 1;
    gte_ldv3(va, mid, vb);
    p->pad = 0x55555555;
    __asm__ volatile(".word 0x4A280030");
    gte_stflg(flg);
    if (otz->v < 0) {
        return;
    }
    __asm__ volatile(".word 0x4B58002D");
    gte_stotz(otz);
    otz->v = (otz->v >> (otz->v >> 10)) + ((otz->v >> 10) << 9);
    if ((u32)(otz->v - 4) >= 0x7FC) {
        otz->v = -1;
    }
    if (otz->v <= 0) {
        return;
    }
    gte_stsxy0(&p->x0);
    gte_stsxy2(&p->x3);
    gte_stsxy1(xy);
    p->x1 = (p->x0 + xy->x) >> 1;
    p->x2 = (p->x3 + xy->x) >> 1;
    p->y1 = (p->y0 + xy->y) >> 1;
    p->y2 = (p->y3 + xy->y) >> 1;
    k = ((u16)p->x0 + (u16)p->y0) & 0xF;
    t = D_8014BD04;
    code = 0x5E000000;
    c = t[k];
    k = (k + 4) & 0xF;
    col0 = c << 16;
    col0 |= (c << 8) | code;
    __asm__ volatile("");
    col0 |= c;
    q = &t[k];
    k = (k + 4) & 0xF;
    p->c0 = col0;
    p[1].c0 = col0;
    c = *q;
    col = (c << 16) | (c << 8) | c;
    p->c1 = col;
    p[1].c1 = col;
    c = t[k];
    k = (k + 4) & 0xF;
    col = (c << 16) | (c << 8) | c;
    p->c2 = col;
    p[1].c2 = col;
    c = t[k];
    col = (c << 16) | (c << 8) | c;
    p->c3 = col;
    p[1].c3 = col;
    do {
        u32 *e = (u32 *)g_RenderOrderingTables + otz->v;
        p->tag = *e | 0x09000000;
        *e = (u32)p;
    } while (0);
    p++;
    *(u32 *)&p->x0 = *(u32 *)&p[-1].x0;
    *(u32 *)&p->x1 = *(u32 *)&p[-1].x1;
    *(u32 *)&p->x2 = *(u32 *)&p[-1].x2;
    *(u32 *)&p->x3 = *(u32 *)&p[-1].x3;
    p->pad = 0x55555555;
    p->y0++;
    p->y1++;
    p->y2++;
    p->y3++;
    do {
        u32 *e = (u32 *)g_RenderOrderingTables + otz->v;
        p->tag = *e | 0x09000000;
        *e = (u32)p;
    } while (0);
    p++;
    SetDrawMode(p, 0, 1, 0x75, 0);
    do {
        u32 *e = (u32 *)g_RenderOrderingTables + otz->v;
        p->tag = *e | 0x02000000;
        *e = (u32)p;
    } while (0);
    p = (RG4 *)((u32 *)p + 3);
    g_UiPrimitiveCursor = p;
}

typedef struct { s16 vx, vy, vz, pad; } WSV;
typedef struct {
    u32 tag;
    u32 c0;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    u32 pad;
} WL3;
#define W_stsxy3(r0) __asm__ volatile("addu $12, %1, $0;" "swc2 $12, 8( $12 );" "swc2 $13, 12( $12 );" "swc2 $14, 16( $12 )" : "=r"(r0) : "0"(r0) : "$12", "memory")
extern WSV D_8014C780_WSVArray[];
/* Custom draw callback for local water effect 0x10D. It expands and fades a seven-segment translucent surface
 * ring, drawing a second offset layer with a distinct blend mode. */
void f_DrawA00WaterRippleActor(u8 *a)
{
    WCam *c;
    WMtx *m = &g_ScratchMatrix0_WMtx;
    s16 i;
    WL3 *p;
    WSV *v;
    u32 col;
    s16 k;
    s32 flg;
    s32 otz;
    s32 s;

    s = *(s16 *)(a + 0x50);
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    g_ScratchMatrix0_WMtx.m[0][0] = s << 4;
    m->m[1][1] = s << 4;
    m->m[2][2] = s << 4;
    k = 0x80 - ((s - 0x14) << 7) / 200;
    {
        u32 hi = k << 16;
        u32 mid = (k << 8) | 0x4A000000;
        col = hi | mid | k;
    }
    MulMatrix0(g_Camera_WCam.f28, m, m);
    ApplyRotMatrix(a + 0x2C, m->t);
    c = &g_Camera_WCam;
    m->t[0] += c->t[0];
    {
        s32 y0 = m->t[1];
        s32 y1 = c->t[1];
        s32 z0 = m->t[2];
        s32 z1 = c->t[2];
        m->t[1] = y0 + y1;
        m->t[2] = z0 + z1;
    }
    SetRotMatrix(m);
    SetTransMatrix(m);
    v = D_8014C780_WSVArray;
    p = g_UiPrimitiveCursor;
    for (i = 0; i < 7; i++, v += 2) {
        gte_ldv3(v, v + 1, v + 2);
        __asm__ volatile("nop; nop; nop; nop; .word 0x4A280030; nop; nop; nop; nop");
        gte_stflg(&flg);
        if (flg < 0) {
            continue;
        }
        __asm__ volatile(".word 0x4B58002D");
        gte_stotz(&otz);
        otz += *(s16 *)(a + 0x32);
        otz = (otz >> (otz >> 10)) + ((otz >> 10) << 9);
        if ((u32)(otz - 4) >= 0x7FC) {
            otz = -1;
        }
        if (otz <= 0) {
            continue;
        }
        W_stsxy3(p);
        p->c0 = col;
        p->pad = 0x55555555;
        do {
            u32 *e = (u32 *)g_RenderOrderingTables + otz;
            p->tag = *e | 0x05000000;
            *e = (u32)p;
        } while (0);
        p++;
        SetDrawMode(p, 0, 1, 0x35, 0);
        do {
            u32 *e = (u32 *)g_RenderOrderingTables + otz;
            p->tag = *e | 0x02000000;
            *e = (u32)p;
        } while (0);
        p = (WL3 *)((u32 *)p + 3);
        W_stsxy3(p);
        p->c0 = col;
        p->pad = 0x55555555;
        p->x0 += 2;
        p->x1 += 2;
        p->x2 += 2;
        p->y0 += 1;
        p->y1 += 1;
        p->y2 += 1;
        do {
            u32 *e = (u32 *)g_RenderOrderingTables + otz;
            p->tag = *e | 0x05000000;
            *e = (u32)p;
        } while (0);
        p++;
        SetDrawMode(p, 0, 1, 0x55, 0);
        do {
            u32 *e = (u32 *)g_RenderOrderingTables + otz;
            p->tag = *e | 0x02000000;
            *e = (u32)p;
        } while (0);
        p = (WL3 *)((u32 *)p + 3);
    }
    g_UiPrimitiveCursor = p;
}

extern u8 D_8014B80C[];
/* Update callback for local water effect 0x10E. It follows Tomba's position, facing, rotation, render state,
 * and horizontal speed, then derives wake scale and fade until the water-effect flag clears. */
void f_UpdateTombaWaterWakeActor(u8 *a)
{
    u8 *g = g_Tomba;
    s32 v;
    s32 w;
    s32 k;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 4) = 1;
        a[0x29] = 0;
        *(s32 *)(a + 0x58) = g[0x147];
        *(s16 *)(a + 0x4E) = 0;
        *(u8 **)(a + 0x3C) = D_8014B80C;
        *(s16 *)(a + 0x32) = -0x14;
    case 1:
        if (g[0x181] == 0) {
            a[4] = 2;
        }
        if (++a[5] == 3) {
            a[5] = 0;
            a[0x29] += 0x20;
        }
        {
            u16 x = g_TombaX;
            u16 z = g_TombaZ;
            u16 y;
            *(s16 *)(a + 0x2C) = x;
            y = g_TombaY;
            *(s16 *)(a + 0x30) = z;
            *(s16 *)(a + 0x2E) = y + 0x14;
        }
        *(s16 *)(a + 0x2C) += (*(s16 *)(g + 0x98) * 15) >> 11;
        *(s16 *)(a + 0x2E) += (*(s16 *)(g + 0x9E) * 15) >> 11;
        *(s16 *)(a + 0x30) += (*(s16 *)(g + 0xA4) * 15) >> 11;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = *(s16 *)(g + 0x56);
        *(s16 *)(a + 0x4C) = 0;
        if (*(s32 *)(a + 0x58) != g[0x147]) {
            *(s32 *)(a + 0x58) = g[0x147];
            *(s16 *)(a + 0x4E) = 0;
        }
        {
            s16 t;
            s16 q;
            do {
                t = *(s16 *)(a + 0x4E) + ((__builtin_abs(*(s16 *)(g + 0x44)) - *(s16 *)(a + 0x4E)) >> 3);
            } while (0);
            q = t >> 9;
            q += 5;
            *(s16 *)(a + 0x4E) = t;
            *(s32 *)(a + 0x50) = ((q + 0x10) << 16) | (q | 0x1000);
        }
        w = __builtin_abs(*(s16 *)(g + 0x44));
        if (w > 0x1000) {
            w = 0;
        } else {
            w = 0x1000 - w;
        }
        *(s32 *)(a + 0x54) = w;
        a[1] = g[1];
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define W(p, o) M2C_FIELD(p, u32 *, o)
typedef struct {
    u8 b[6][4];
} FlickerTbl;
extern FlickerTbl D_8010A070;
/* Update callback for local effect type 0x10F, spawned when a chick's fed-state bit is accepted. It contracts
 * four scale channels through a six-step modulation table and retires the short-lived effect. */
void f_UpdateFedChickParticleActor(u8 *a) {
    FlickerTbl t = D_8010A070;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        W(a, 0x60) = 0x100;
        W(a, 0x64) = 0x200;
        W(a, 0x68) = 0x200;
        W(a, 0x6C) = 0x100;
        M2C_FIELD(a, s16 *, 0x32) = -200;
    case 1:
    case 2:
        W(a, 0x60) -= W(a, 0x60) >> 2;
        W(a, 0x64) -= W(a, 0x64) >> 2;
        W(a, 0x68) -= W(a, 0x68) >> 2;
        W(a, 0x6C) -= W(a, 0x6C) >> 2;
        if (W(a, 0x6C) < 9) {
            a[4] = 3;
        }
        if (++a[7] >= 6) {
            a[7] = 0;
        }
        W(a, 0x50) = (W(a, 0x60) * t.b[a[7]][0]) >> 4;
        W(a, 0x54) = (W(a, 0x64) * t.b[a[7]][1]) >> 4;
        W(a, 0x58) = (W(a, 0x68) * t.b[a[7]][2]) >> 4;
        W(a, 0x5C) = (W(a, 0x6C) * t.b[a[7]][3]) >> 4;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800A0B38[];
extern u8 D_8014BD14[];
extern u8 D_8014BD48[];
/* Update callback for local water effect 0x107. It advances a 12-frame splash animation and emits generic
 * child effect type 8 above the splash after the initial delay. */
void f_UpdateA00WaterSplashActor(u8 *a)
{
    s16 sp[6];
    s8 *s = (s8 *)(a + 0x50);
    u8 *e;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x50) = D_800A0B38;
        *(s32 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4C) = 0;
        s[4] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 4) = 1;
    case 1:
        *(u8 **)(a + 0x3C) = D_8014BD14 + s[4] * 4;
        a[0x29] = D_8014BD48[s[4]];
        if (++s[4] >= 0xC) {
            a[4] = 2;
        } else {
            f_TestEffectVisibility(a);
        }
        switch (a[5]) {
        case 2: break;
        case 0:
            if (++s[4] >= 6) {
                a[5] = 1;
            }
            break;
        case 1:
            sp[1] = *(s16 *)(a + 0x2C);
            sp[3] = *(s16 *)(a + 0x2E) - 0x8C;
            sp[5] = *(s16 *)(a + 0x30);
            e = f_SpawnTransientEffectAtFixedPosition(8, sp, 0);
            if (e != NULL) {
                e[0x28] = a[0x28];
            }
            a[5]++;
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    s16 x, y, z, pad;
} SVec4;
/* Draw callback installed by the suspension controller. It draws one chain segment between the segment's
 * anchor pointer and its render position, then submits the segment primitive. */
void f_DrawSuspendedPickupChainSegment(u8 *a) {
    SVec4 v;
    SVec4 w;

    v.x = M2C_FIELD(M2C_FIELD(a, s16 **, 0x14), s16 *, 0);
    v.y = M2C_FIELD(M2C_FIELD(a, s16 **, 0x14), s16 *, 2);
    v.z = M2C_FIELD(M2C_FIELD(a, s16 **, 0x14), s16 *, 4);
    w.x = M2C_FIELD(a, s16 *, 0x4E);
    w.y = M2C_FIELD(a, s16 *, 0x50);
    w.z = M2C_FIELD(a, s16 *, 0x52);
    f_DrawA00GouraudRibbonSegment(&v, &w);
    f_DrawActorModelByRenderMode(a);
}

typedef struct { s16 vx, vy, vz, pad; } CSV;
typedef struct {
    u8 pad[0x60];
    s16 pts[16];
} CurvedSupportD;
/* Draw callback for the curved support. It walks the controller's eight control points and draws the seven
 * consecutive line segments between them. */
void f_DrawCurvedSupportSegments(u8 *a)
{
    u8 *a_p = a;
    CSV buf[2];
    CSV *p = &buf[0];
    CSV *n = &buf[1];
    CSV *t;
    s32 i;

    switch (a_p[3]) {
    case 0:
        p->vx = ((CurvedSupportD *)a_p)->pts[0];
        p->vz = U(a_p, 0x36);
        break;
    case 1:
    case 2:
        p->vx = U(a_p, 0x2E);
        p->vz = ((CurvedSupportD *)a_p)->pts[0];
        break;
    }
    p->vy = ((CurvedSupportD *)a_p)->pts[1];
    for (i = 1; i < 8; i++) {
        switch (a_p[3]) {
        case 0:
            n->vx = ((CurvedSupportD *)a_p)->pts[i * 2];
            n->vz = U(a_p, 0x36);
            break;
        case 1:
        case 2:
            n->vx = U(a_p, 0x2E);
            n->vz = ((CurvedSupportD *)a_p)->pts[i * 2];
            break;
        }
        n->vy = ((CurvedSupportD *)a_p)->pts[i * 2 + 1];
        f_DrawA00GouraudRibbonSegment(p, n);
        t = p;
        p = n;
        n = t;
    }
}

void func_8013EBA0(u8 *a, u8 *z, u8 *c, s32 x)
{
    s32 r, g, b;
    s16 d;
    s32 t;

    r = c[0];
    g = c[1];
    b = c[2];
    if (a[3] == 1 || a[3] == 3) {
        t = x - *(u16 *)(z + 6);
    } else {
        t = x - *(u16 *)(z + 6);
    }
    if ((d = t) < 0) {
        d = 0;
    }
    r -= d;
    g -= d;
    b -= d;
    if (r < 0) {
        r = 0;
    } else if (r >= 256) {
        r = 255;
    }
    if (g < 0) {
        g = 0;
    } else if (g >= 256) {
        g = 255;
    }
    if (b < 0) {
        b = 0;
    } else if (b >= 256) {
        b = 255;
    }
    do {
        c[0] = r;
        c[1] = g;
        c[2] = b;
    } while (0);
}

extern u8 D_8014BCC0[];
extern u8 D_8014BCAC[];
/* Update callback for local effect type 0x10A, emitted at offset positions during the Windmill collapse. It
 * steps a linked animation stream and retires when that stream reaches its end. */
void f_UpdateWindmillCollapseDebrisActor(u8 *a) {
    u8 *p;

    switch (a[4]) {
    case 0:
        M2C_FIELD(a, u8 **, 0x40) = D_8014BCC0;
        M2C_FIELD(a, u8 **, 0x50) = D_8014BCAC;
        M2C_FIELD(a, s32 *, 0x48) = 0;
        M2C_FIELD(a, s16 *, 0x4C) = 0;
        a[4] = 1;
    case 1:
        p = M2C_FIELD(a, u8 **, 0x40);
        M2C_FIELD(a, u8 **, 0x3C) = p;
        if (p == NULL) {
            a[4] = 2;
            break;
        }
        if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s8 D_1F800090[];
/* Draw callback for local effect type 0x10C. It builds the actor transform and renders the current burst
 * model with the actor's variant palette/frame selector. */
void f_DrawWindmillCollapseBurstActor(void *arg0) {
    *((s32 *)D_1F800090) = 0;
    f_SetEffectRenderTransform(arg0 + 0x2C, arg0 + 0x54, arg0 + 0x48);
    f_DrawPackedGouraudQuadStream(M2C_FIELD(arg0, s32 *, 0x50), 0, M2C_FIELD(arg0, s16 *, 0x32), M2C_FIELD(arg0, u8 *, 7));
}

/* Structural draw helper that connects the position stored through actor+0x14 to the endpoint at actor+0x4E
 * with the shared A00 Gouraud-ribbon renderer. No surviving callback-table reference has yet identified the
 * owning effect. */
void f_DrawLinkedA00GouraudRibbonActor(u8 *a) {
    SVec4 v;
    SVec4 w;

    v.x = M2C_FIELD(M2C_FIELD(a, s16 **, 0x14), s16 *, 0);
    v.y = M2C_FIELD(M2C_FIELD(a, s16 **, 0x14), s16 *, 2);
    v.z = M2C_FIELD(M2C_FIELD(a, s16 **, 0x14), s16 *, 4);
    w.x = M2C_FIELD(a, s16 *, 0x4E);
    w.y = M2C_FIELD(a, s16 *, 0x50);
    w.z = M2C_FIELD(a, s16 *, 0x52);
    f_DrawA00GouraudRibbonSegment(&v, &w);
}

typedef struct { s16 x, y, z, pad; } RingVec;
extern RingVec D_8014C780[];
/* Builds a closed sixteen-point fixed-point unit-circle lookup using fifteen evenly spaced angles. The final
 * entry duplicates the first point. */
void f_InitializeA00UnitCircleLookup(void) {
    s32 i;
    s32 ang;
    RingVec *p;

    p = D_8014C780;
    for (i = 0; i < 15; i++, p++) {
        ang = (i << 12) / 15;
        p->x = rcos(ang) >> 4;
        p->y = 0;
        p->z = rsin(ang) >> 4;
    }
    p->x = D_8014C780[0].x;
    p->y = D_8014C780[0].y;
    p->z = D_8014C780[0].z;
}

typedef struct { s16 pos; s16 vel; } RiseMotion;
/* Update callback for local water effect 0x10D, spawned at A00 water-entry and surface-impact boundaries. It
 * expands the ripple radius from 20 to 200 before retiring it. */
void f_UpdateA00WaterRippleActor(u8 *a) {
    RiseMotion *m = (RiseMotion *)(a + 0x50);

    switch (a[4]) {
    case 0:
        m->pos = 20;
        a[4] = 1;
        m->vel = 10;
    case 1:
        f_TestEffectVisibility(a);
        m->pos += m->vel;
        if (m->pos > 0xC8) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_1F800090_s32;
/* Draw callback for local water effect 0x10E. It applies the Tomba-following wake transform, phase-derived
 * global scale, and animated model frame. */
void f_DrawTombaWaterWakeActor(u8 *a)
{
    u8 buf[0x30];
    void *m;
    s32 y;

    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    m = *(void **)(a + 0x3C);
    y = *(s16 *)(a + 0x32);
    D_1F800090_s32 = *(s32 *)(a + 0x54);
    f_DrawPackedGouraudQuadStream(m, 0, y, a[0x29]);
}

extern s32 D_800A3F90;
extern s32 D_800A3F94;
s32 f_GetA00GridCellValue(s32 x, s32 y);
void f_CollectA00GridCellsInsideTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds the A00 camera-view triangle in 0x280-unit grid space and passes it to the bounded triangle scan
 * converter. View reach and half-angle are selected from the current cell, area, camera heading, and optional
 * camera-position override. */
void f_CollectVisibleA00GridCellsForCamera(u8 *a) {
    s32 v[6];
    s32 ox = 0;
    s32 oz = ox;
    u32 ang = g_Camera[0x11] & 0xFFF;
    s16 gx, gz;
    s32 k, s, dx, dz;
    u16 g;

    if (g_ScriptedInteractionMode != 0) {
        gx = g_Camera[7] / 640;
        gz = g_Camera[0xB] / 640;
        D_8014C800 = f_GetA00GridCellValue(gx, gz);
    } else {
        gx = g_TombaX / 640;
        gz = g_TombaZ / 640;
        D_8014C800 = f_GetA00GridCellValue(gx, gz);
    }
    g = *(volatile u16 *)&D_8014C800 & 0xF;
    D_8014C800 = g;
    switch (g) {
    case 1:
    case 2:
        if (ang - 0x200 > 0xC00) D_800A3F90 = 0x2F80;
        else D_800A3F90 = 0x2580;
        D_800A3F90 = 0x2580;
        D_800A3F94 = 0x155;
        break;
    case 4:
    case 8:
        D_800A3F90 = 0x2D00;
        D_800A3F94 = 0x155;
        break;
    }
    switch (g_TombaZone) {
    case 1:
        D_800A3F90 = 0x3700;
        D_800A3F94 = 0x1C7;
        if (g_TombaX >= 0x2454 && ang - 0x200 > 0xC00) D_800A3F90 = 0x3E80;
        break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10:
        if (ang - 0x801 < 0x7FF) {
            ox = -(rsin(-g_Camera[0x11]) * 640) >> 12;
            oz = -(rcos(-g_Camera[0x11]) * 640) >> 12;
            D_800A3F90 = 0x3980;
            D_800A3F94 = 0x13E;
        }
        break;
    case 17: case 18: case 19: case 20: case 21:
        D_800A3F90 = 0x3C00;
        D_800A3F94 = 0x1C7;
        break;
    default:
        D_800A3F90 = 0x3200;
        D_800A3F94 = 0x1C7;
        break;
    }
    k = (-g_Camera[0x11] - D_800A3F94) & 0xFFF;
    v[0] = g_Camera[1] + ox;
    v[1] = g_Camera[5] + oz;
    v[2] = v[0] + ((rsin(k) * D_800A3F90) >> 12);
    v[3] = v[1] + ((rcos(k) * D_800A3F90) >> 12);
    k = (D_800A3F94 - g_Camera[0x11]) & 0xFFF;
    v[4] = v[0] + ((rsin(k) * D_800A3F90) >> 12);
    v[5] = v[1] + ((rcos(k) * D_800A3F90) >> 12);
    s = __builtin_abs(rsin(g_Camera[0x10]));
    dx = (rsin(-g_Camera[0x11]) * s) >> 12;
    dz = (rcos(-g_Camera[0x11]) * s) >> 12;
    dx = (dx * D_800A3F90 * 5) >> 16;
    dz = (dz * D_800A3F90 * 5) >> 16;
    v[2] -= dx;
    v[3] -= dz;
    v[4] -= dx;
    v[0] -= dx;
    v[5] -= dz;
    v[1] -= dz;
    v[0] /= 640;
    v[1] /= 640;
    v[2] /= 640;
    v[3] /= 640;
    v[4] /= 640;
    v[5] /= 640;
    a[6] = 0;
    f_CollectA00GridCellsInsideTriangle(a, &v[0], &v[2], &v[4]);
}

s32 f_TestA00GridCellMask(s32 x, s32 y);
#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } A00CellList;
static inline void tri_span(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < GH(a, 0xA)) {
        if (r >= GH(a, 8)) r = GH(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable[8];
        p += 2;
        off = x * GH(a, 0xA) + y;
        while (p += off, x <= r) {
            if (*p != -1 && (s16)f_TestA00GridCellMask(x, y) != 0) {
                u8 n = a[6];
                if (n < 0xFE) {
                    a[6] = n + 1;
                    ((A00CellList *)a)->cells[n] = *p;
                }
            }
            off = GH(a, 0xA);
            x++;
        }
    }
}
/* Scan-converts a triangle over the active A00 grid, tests each covered cell against the current mask, and
 * appends unique nonempty cell IDs to the bounded result list. */
void f_CollectA00GridCellsInsideTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
    s32 x0 = p0[0], y0 = p0[1];
    s32 x1 = p1[0], y1 = p1[1];
    s32 x2 = p2[0], y2 = p2[1];
    s32 t, dx1, dx2, dy1, dy2;
    s32 xl, xr, y;
    s32 sl1, sl2, sl3;

    if (y1 == y0 && y1 == y2) return;
    if (y1 < y0) { t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
    if (y2 < y0) { t = x0; x0 = x2; x2 = t; t = y0; y0 = y2; y2 = t; }
    if (y2 < y1) { t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
    dx1 = x1 - x0;
    dx2 = x2 - x0;
    dy1 = y1 - y0;
    dy2 = y2 - y0;
    if (y1 == y0) {
        if (x0 < x1) { xl = x0 << 16; xr = x1 << 16; }
        else { xl = x1 << 16; xr = x0 << 16; }
        sl1 = 0;
    } else {
        xl = xr = x0 << 16;
        sl1 = (dx1 << 16) / dy1;
    }
    xr += 0x10000;
    if (y1 == y2) sl2 = 0;
    else sl2 = ((x2 - x1) << 16) / (y2 - y1);
    sl3 = (dx2 << 16) / dy2;
    if (-dy2 * dx1 + dx2 * dy1 > 0) {
        for (y = y0; y < y1; y++) { tri_span(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
    }
}

/* Returns the current high-nibble mask bit for one cell in the 52-column A00 grid. */
s32 f_TestA00GridCellMask(s32 x, s32 y) {
    return D_8014C804_u8Ptr[y * 52 + x] & (D_8014C800 << 4);
}

/* Returns the raw byte for one cell in the 52-column A00 grid. */
s32 f_GetA00GridCellValue(s32 x, s32 y) {
    return D_8014C804_u8Ptr[y * 52 + x];
}

extern s8 *D_8014C804;
void func_8013FB4C(u8 *a)
{
    s8 **t = g_FileTable;
    u16 *p = (u16 *)t[8];
    u16 v;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    v = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = v;
    D_8014C804 = t[9];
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
/* Transforms, clips, depth-sorts, and submits a batch of packed Gouraud-textured triangle records to the PSX
 * ordering table. Returns the first record after the processed batch. */
u32 *f_DrawTownCreatureGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[6];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 b, e;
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
                    mode = (c >> 24) & 3;
                    switch (mode) {
                    case 1:
                        T2_stsz1(&sz[0]);
                        T2_stsz2(&sz[1]);
                        T2_stsz3(&sz[2]);
                        if (sz[0] > sz[1]) {
                            b = sz[2];
                            if (b < sz[0]) {
                                b = sz[0];
                            }
                            e = b;
                        } else {
                            b = sz[2];
                            if (b < sz[1]) {
                                b = sz[1];
                            }
                            e = b;
                        }
                        goto store;
                    case 2:
                        T2_stsz1(&sz[3]);
                        T2_stsz2(&sz[4]);
                        T2_stsz3(&sz[5]);
                        if (sz[3] < sz[4]) {
                            b = sz[5];
                            if (sz[3] < b) {
                                b = sz[3];
                            }
                            e = b;
                        } else {
                            b = sz[5];
                            if (sz[4] < b) {
                                b = sz[4];
                            }
                            e = b;
                        }
                    store:
                        *otz = e >> 2;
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
    g_UiPrimitiveCursor = p;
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
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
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
/* Transforms, clips, depth-sorts, and submits a batch of packed Gouraud-textured quad records to the PSX
 * ordering table. Returns the first record after the processed batch. */
u32 *f_DrawTownCreatureGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[8];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 w;
    u32 mode;
    s32 b, a, v, e;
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
                        mode = (c >> 24) & 3;
                        switch (mode) {
                        case 1:
                            T2_stsz0(&sz[0]);
                            T2_stsz1(&sz[1]);
                            T2_stsz2(&sz[2]);
                            T2_stsz3(&sz[3]);
do {
                            a = sz[1];
                            if (a < sz[0]) {
                                a = sz[0];
                            }
                            b = sz[3];
                            if (b < sz[2]) {
                                b = sz[2];
                            }
                            if (b < a) {
                                b = a;
                            }
                            e = b;
} while (0);
                            goto store;
                        case 2:
                            T2_stsz0(&sz[4]);
                            T2_stsz1(&sz[5]);
                            T2_stsz2(&sz[6]);
                            T2_stsz3(&sz[7]);
do {
                            a = sz[5];
                            if (sz[4] < a) {
                                a = sz[4];
                            }
                            b = sz[7];
                            if (sz[6] < b) {
                                b = sz[6];
                            }
                            if (a < b) {
                                b = a;
                            }
                            e = b;
} while (0);
                        store:
                            *otz = e >> 2;
                            break;
                        default:
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
do {
                        e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
} while (0);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        if (*otz >= 0) {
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
    g_UiPrimitiveCursor = p;
    return f;
}

#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} PartList;
/* Town-creature model draw callback. It installs the prepared GTE rotation/translation matrices, walks the
 * instance's selected mesh-part indices, and dispatches each part's GT3 and GT4 batches. */
void f_DrawTownCreatureModelPrimitives(PartList *a)
{
    u16 *p = a->list;
    u16 *end;
    void *ot;
    u32 *tbl;
    u32 *e;
    u32 v;
    void *r;
    if (a->count == 0) {
        return;
    }
    end = &a->list[a->count];
    ot = g_RenderOrderingTables;
    tbl = a->tbl;
    gte_SetRotMatrix(g_ViewMatrix);
    gte_SetTransMatrix(g_ViewMatrix);
    for (; p < end; p++) {
        e = &tbl[*p];
        v = *e;
        r = f_DrawTownCreatureGt3Batch(e + 1, ot, v & 0xFF);
        v >>= 16;
        f_DrawTownCreatureGt4Batch(r, ot, v & 0xFF);
    }
}

typedef struct { u8 b[8]; } AnimEnt8;
extern AnimEnt8 D_8014BF04[];
extern u8 D_8014BF58[];
extern u8 D_8014BF54[];
extern u8 *g_FileTableEntry22;
extern u8 D_8014CDA8[];
/* Changes the shared town creature's animation only when the requested ID differs. It also refreshes
 * animation-specific collision bounds, part/model pointers, and actor flag bit 3 from the current animation
 * frame metadata. */
void f_SetTownCreatureAnimation(u8 *a, s32 k, s32 m) {
    u8 *q = a + 0x60;
    AnimEnt8 *e;
    s32 idx;
    u8 *base;
    s32 *tbl;
    u8 *r;

    if (a[0x46] == k) {
        return;
    }
    a[0x46] = k;
    if ((m & 0xFF) == 0) {
        f_StartActorSkeletalAnimation(a, D_8014CDA8, k);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_8014CDA8, k, (u8)m);
    }
    idx = *(u16 *)(P(a, 0x38) + 2);
    e = &D_8014BF04[idx];
    H_f12c(a, 0x80) = e->b[0];
    H_f12c(a, 0x82) = e->b[1];
    H_f12c(a, 0x84) = e->b[2];
    H_f12c(a, 0x86) = e->b[3];
    H_f12c(q, 0x1C) = (s8)e->b[4];
    H_f12c(q, 0x1E) = (s8)e->b[5];
    base = g_FileTableEntry22;
    tbl = (s32 *)(base + 4);
    P(P(a, 0xC4), 0x40) = base + tbl[D_8014BF58[e->b[6] & 0xF]];
    P(P(a, 0xE4), 0x40) = base + tbl[D_8014BF54[e->b[7] & 0xF]];
    r = a + 0x60;
    if (e->b[7] & 0x80) {
        P(P(a, 0xFC), 0x40) = base + tbl[0x16];
    } else {
        P(P(a, 0xFC), 0x40) = base + tbl[0xF];
    }
if (D_8014BF04[idx].b[7] & 0x10) { H_f12c(r, 2) |= 8; } else { H_f12c(r, 2) &= 0xFFF7; }
}

s32 f_ClassifyTownCreatureWorldRegion(s32 k, u8 *b);
/* Compares the creature's spawn-region ownership against the current A00 area and position region. Special
 * region markers 0x81 and 0x80 use broad town-area and current-Tomba rules. */
s32 f_IsTownCreatureOutsideActiveRegion(u8 *a) {
    s32 k;
    s32 t;

    if (a[0x66] == 0x81) {
        return !(g_Tomba_zone >= 0xC && g_Tomba_zone <= 0x1C);
    }
    if (a[0x66] == 0x80) {
        return f_ClassifyTownCreatureWorldRegion(g_Tomba[0x2A], g_Tomba + 0x2C) != 0;
    }
    t = W_d1fb(*(u8 **)(a + 0x14), 0x48);
    if (t != -1) {
        k = t;
    } else if (g_Tomba_zone < 3) {
        k = 0;
    } else if (g_Tomba_zone < 0xC) {
        k = 1;
    } else {
        return 1;
    }
    return k != f_ClassifyTownCreatureWorldRegion(a[0x2A], a + 0x2C);
}

typedef struct {
    s16 f0;
    u16 f2;
    u8 b4, b5, b6, b7;
    u8 pad8[0x14];
    s16 f1C;
    s16 f1E;
} TownCreatureExt;
extern u8 D_8014BE14[];
/* Loads the shared eighteen-part town-creature model, initializes collision, facing, animation, scale, and
 * bounds, and preserves the spawn variant in field +0x66. */
void f_InitializeTownCreatureActor(u8 *a)
{
    TownCreatureExt *p = (TownCreatureExt *)(a + 0x60);
    u8 *t;
    u32 f;
    u16 v, w;

    if (g_FreeModelPartCount < 0x12) {
        a[9] = 0;
        a[4] = 3;
        return;
    }
    a[0xD] = 0;
    a[9] = 0x12;
    t = g_FileTable_u8Array;
    f_InitializeMultiPartActorModel(a, 0x12, W_d1fb(t, 0x58), D_8014BE14);
    W_d1fb(a, 0x3C) = W_d1fb(t, 0x5C);
    if (f_ResolveActorAreaPlanePosition(a) == 0) {
        a[4] = 3;
        return;
    }
    f_ApplyTerrainProfileOrientationToActor(a);
    v = g_GroundYaw_u16;
    w = g_GroundPitch;
    H_f12c(a, 0x54) = 0;
    H_f12c(a, 0x58) = w;
    H_f12c(a, 0x56) = v;
    H_f12c(a, 0x60) = v;
    p->b4 = 0;
    p->f2 = 0;
    f = U(a, 0x60);
    f -= f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
    f += 0x400;
    f &= 0xFFF;
    f = f > 0x800;
    if (f) {
        p->f2 |= 1;
    } else {
        p->f2 &= ~1;
    }
    a[0x5F] = 0;
    __asm__ volatile("");
    a[0x1B] &= 0xBF;
    __asm__ volatile("");
    a[0x2B] = 0;
    __asm__ volatile("");
    H_f12c(a, 4) = 1;
    p->b6 = a[3];
    a[0] = 1;
    f_SetTownCreatureAnimation(a, 1, 0);
    H_f12c(a, 0xBC) = 0x1000;
    H_f12c(a, 0xBA) = 0x1000;
    H_f12c(a, 0xB8) = 0x1000;
    H_f12c(a, 0x80) = 0x38;
    H_f12c(a, 0x82) = 0x70;
    H_f12c(a, 0x84) = 0x8C;
    H_f12c(a, 0x4E) = 0;
    H_f12c(a, 0x50) = 0;
    H_f12c(a, 0x86) = 0xF0;
    p->f1C = 0;
    p->f1E = 0;
}

#define HU(p, o) (*(u16 *)((u8 *)(p) + (o)))
/* Runs the shared town-creature wall and ground probes, records contact side, surface position and angles,
 * aligns the creature to terrain unless locked, and returns 2 for a blocking side contact or 0 otherwise. */
s32 f_UpdateTownCreatureTerrainContact(u8 *a) {
    u8 *q;
    s16 res;
    s32 r;

    res = 0;
    q = a + 0x60;
    if (f_ResolveActorAreaPlanePosition(a) == 0) {
        return 0;
    }
    if (a[0x2A] == 0xC && H_f12c(a, 0x36) < 0x58C) {
        H_f12c(a, 0x36) = 0x58C;
    }
    if ((r = f_ResolveActorFacingTerrainContact(a, 0x50, -0x1E)) == 1) {
        res |= 2;
        if (HU(q, 2) & r) {
            a[0x5F] = 2;
        } else {
            a[0x5F] = 3;
        }
    }
    if (a[0x29] == 0) {
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x50);
        if (r & 1) {
            {
                u16 t1 = g_GroundFlags;
                u16 t2 = g_GroundHeight;
                HU(q, 8) = t1;
                HU(q, 0xA) = t2;
            }
            a[0x29] = 1;
            f_ApplyTerrainProfileOrientationToActor(a);
            HU(q, 0) = g_GroundYaw_u16;
            if (HU(q, 2) & 1) {
                H_f12c(a, 0x58) = (0x1000 - g_GroundPitch) & 0xFFF;
            } else {
                H_f12c(a, 0x58) = g_GroundPitch;
            }
        } else if (r != 0) {
            {
                u16 t1 = g_GroundFlags;
                u16 t2 = g_GroundHeight;
                HU(q, 8) = t1;
                HU(q, 0xA) = t2;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
            HU(q, 0) = g_GroundYaw_u16;
        }
    } else {
        f_ApplyAreaPlaneDirectionToActor(a);
        HU(q, 0) = g_GroundYaw_u16;
    }
    if (!(HU(q, 2) & 4)) {
        if (HU(q, 2) & 1) {
            H_f12c(a, 0x56) = (g_GroundYaw_u16 - 0x800) & 0xFFF;
        } else {
            H_f12c(a, 0x56) = g_GroundYaw_u16;
        }
    }
    return res;
}

/* f_ShouldTownCreatureTurnTowardTomba, inlined */
static inline s16 inl_80145EA4(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = M2C_FIELD(a, u16 *, 0x60);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (M2C_FIELD(q, u16 *, 2) & 1) {
        if (!r) return 1;
    } else {
        if (r) return 1;
    }
    return 0;
}
/* Advances the common behavior prelude that faces the creature toward Tomba. If facing differs it runs the
 * turnaround helper, then advances the major behavior subphase to 2. */
s32 f_UpdateTownCreatureFaceTomba(u8 *a) {
    switch (a[6]) {
    case 0:
        if (!(g_Tomba_appearanceFlags & 0x8200) && inl_80145EA4(a)) {
            H_f12c(a, 6) = 1;
        } else {
            H_f12c(a, 6) = 2;
        }
        break;
    case 1:
        if ((s16)f_UpdateTownCreatureTurnaround(a) != 0) {
            H_f12c(a, 6) = 2;
        }
        break;
    default:
        H_f12c(a, 6) = 2;
        goto end;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
end:
    return 0;
}

extern u8 D_8014BED4[];
extern u8 D_8014BEE4[];
extern u8 D_8014BEF4[];
/* f_GetTownCreatureProximityBand, inlined */
static inline s16 inl_8014601C_4afb(u8 *a) {
    s16 d = f_ApproximateVectorLength2D(M2C_FIELD(a, s16 *, 0x2E) - g_TombaX, M2C_FIELD(a, s16 *, 0x36) - g_TombaZ);

    if ((*(s16 *)(g_Tomba + 0x17E) & 0x8200) || d > 0x640) {
        return -1;
    }
    if (d >= 0x44D) {
        return 0;
    }
    if (d >= 0x259) {
        return 1;
    }
    return 2;
}
/* Selects a major behavior code from one of three sixteen-entry random tables according to Tomba distance
 * bands below 600, 1101, and 1601 units. Returns 0 while reactions are suppressed or Tomba is outside those
 * bands. */
s32 f_SelectTownCreatureProximityBehavior(u8 *a) {
    u8 r = 0;
    s32 k = rand() & 0xF;
    u8 *g = g_Tomba;

    if (*(s16 *)(g + 0x17E) & 0x8200) {
        return 0;
    }
    switch (inl_8014601C_4afb(a)) {
    case 0:
        r = D_8014BED4[k];
        break;
    case 1:
        r = D_8014BEE4[k];
        break;
    case 2:
        r = D_8014BEF4[k];
        break;
    }
    return r;
}

static inline void inl_move(u8 *a) {
    s32 dx, dz;

    dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
    dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
    if (HU(a, 0x62) & 1) {
        W_d1fb(a, 0x2C) -= dx;
        W_d1fb(a, 0x34) -= dz;
    } else {
        W_d1fb(a, 0x2C) += dx;
        W_d1fb(a, 0x34) += dz;
    }
}
/* Runs the common impact response: chooses knockback direction from terrain facing, advances horizontal and
 * vertical motion, oscillates model pitch, detects landing, then enters animation 0x22 and reports completion
 * after the settle phase. */
s32 f_UpdateTownCreatureKnockbackBounce(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 dx, dz;
    u32 d;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 8, 8);
        d = (HU(a, 0x56) - HU(a, 0x60)) & 0xFFF;
        if (HU(q, 2) & 1) {
            if (d > 0x400 && d < 0xC00) {
                H_f12c(a, 0x4E) = 0x33D0;
            } else {
                HU(q, 2) ^= 1;
                H_f12c(a, 0x4E) = -0x33D0;
            }
        } else {
            if (d > 0x400 && d < 0xC00) {
                HU(q, 2) ^= 1;
                H_f12c(a, 0x4E) = -0x33D0;
            } else {
                H_f12c(a, 0x4E) = 0x33D0;
            }
        }
        H_f12c(a, 0x50) = -0x2C;
        H_f12c(a, 0x40) = 0x16;
        H_f12c(a, 0x58) = 0;
        if (a[0] == 3) {
            f_SpawnLinkedActorSpriteRingEffect(a, W_d1fb(a, 0xC4), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_UpdateTownCreatureTerrainContact(a);
        a[7]++;
    case 1:
        inl_move(a);
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        if (H_f12c(a, 0x50) < 0x3C) {
            H_f12c(a, 0x50) += 4;
        }
        if (H_f12c(a, 0x4E) < 0) {
            if ((H_f12c(a, 0x4E) += 0x300) > -0x1145) {
                H_f12c(a, 0x4E) = -0x1145;
            }
        } else {
            if ((H_f12c(a, 0x4E) -= 0x300) < 0x1145) {
                H_f12c(a, 0x4E) = 0x1145;
            }
        }
        if (H_f12c(a, 0x40) > 0) {
            H_f12c(a, 0x40)--;
        }
        H_f12c(a, 0x58) = (-(rsin(0x400 - H_f12c(a, 0x40) * 46) << 13)) >> 12;
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) >= 0) {
            a[7]++;
            H_f12c(a, 0x58) = (-(rsin(0x400 - H_f12c(a, 0x40) * 46) << 13) + 0x400) >> 12;
            f_SetTownCreatureAnimation(a, 0x22, 0xB);
        }
        break;
    case 2:
        dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
        dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
        if (HU(q, 2) & 1) {
            W_d1fb(a, 0x2C) -= dx;
            W_d1fb(a, 0x34) -= dz;
        } else {
            W_d1fb(a, 0x2C) += dx;
            W_d1fb(a, 0x34) += dz;
        }
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        if (H_f12c(a, 0x50) < 0x3C) {
            H_f12c(a, 0x50) += 4;
        }
        if (H_f12c(a, 0x40) > 0) {
            H_f12c(a, 0x40)--;
        }
        H_f12c(a, 0x58) = (-(rsin(0x400 - H_f12c(a, 0x40) * 46) << 13) + 0x400) >> 12;
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            H_f12c(a, 0x50) = 0;
            a[7] += 1;
            H_f12c(a, 0x42) = 7;
            H_f12c(a, 0x50) = -0xE;
            if (a[4] == 2 && (a[0] & 2)) {
                a[0] = 7;
            }
        }
        break;
    case 3:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        if (H_f12c(a, 0x50) < 0x3C) {
            H_f12c(a, 0x50) += 4;
        }
        if (H_f12c(a, 0x4E) < -0xA0) {
            if ((H_f12c(a, 0x4E) += 0x2580) > -0xA) {
                H_f12c(a, 0x4E) = -0xA0;
            }
        } else if (H_f12c(a, 0x4E) > 0xA0) {
            if ((H_f12c(a, 0x4E) -= 0x2580) < 0xA) {
                H_f12c(a, 0x4E) = 0xA0;
            }
        }
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        if (--H_f12c(a, 0x42) == -1 || a[0x29] != 0) {
            res = 1;
        }
        break;
    }
    return res;
}

/* Runs behavior-8's alternating dash sequence. It randomly chooses one or two cycles, alternates animations
 * 0x19 and 0x18 with opposite signed speeds, pauses between legs, and reports after the final cycle. */
s32 f_UpdateTownCreatureAlternatingDash(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 f;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        if ((rand() >> 12) & 1) {
            q[4] = 1;
        } else {
            q[4] = 2;
        }
        a[7]++;
    case 1:
        f_SetTownCreatureAnimation(a, 0x19, 8);
        H_f12c(a, 0x42) = 0x14;
        a[7]++;
    case 2:
        if (HU(*(u8 **)(a + 0x38), 4) != 0) {
            H_f12c(a, 0x4E) = 0x600;
            H_f12c(a, 0x32) += HU(*(u8 **)(a + 0x38), 4);
        } else {
            H_f12c(a, 0x4E) = 0;
            H_f12c(a, 0x32) += 0x10;
        }
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        f = 0;
        if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
            W_d1fb(a, 4) = 0x20501;
            f = 1;
        }
        if (f == 0) {
            if (--H_f12c(a, 0x42) == -1 || (HU(*(u8 **)(a + 0x38), 4) != 0 && a[0x29] != 0)) {
                a[7]++;
            }
        }
        break;
    case 3:
        H_f12c(a, 0x4E) = 0;
        f_SetTownCreatureAnimation(a, 7, 4);
        H_f12c(a, 0x42) = 2;
        a[7]++;
    case 4:
        if (--H_f12c(a, 0x42) == -1) {
            a[7]++;
        }
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 5:
        f_SetTownCreatureAnimation(a, 0x18, 8);
        H_f12c(a, 0x42) = 0x14;
        a[7]++;
    case 6:
        if (HU(*(u8 **)(a + 0x38), 4) != 0) {
            H_f12c(a, 0x4E) = -0x600;
            H_f12c(a, 0x32) += HU(*(u8 **)(a + 0x38), 4);
        } else {
            H_f12c(a, 0x4E) = 0;
            H_f12c(a, 0x32) += 0x10;
        }
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        f = 0;
        if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
            W_d1fb(a, 4) = 0x20501;
            f = 1;
        }
        if (f == 0) {
            if (H_f12c(a, 0x42)-- <= 0 || (HU(*(u8 **)(a + 0x38), 4) != 0 && a[0x29] != 0)) {
                if (((s8 *)q)[4]-- <= 0) {
                    res = 1;
                }
            }
        }
        break;
    }
    return res;
}

/* Accelerates away during behavior 8 until the creature passes Tomba, its timer expires, or the equipped
 * weapon interrupts it; then animation 0x17 decelerates the creature to a stop. */
s32 f_UpdateTownCreatureFleeRun(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 4, 0);
        H_f12c(a, 0x42) = 0x3C;
        a[7]++;
    case 1:
        if (H_f12c(a, 0x4E) < 0x1E00) {
            if ((H_f12c(a, 0x4E) += 0x500) > 0x1E00) {
                H_f12c(a, 0x4E) = 0x1E00;
            }
        }
        inl_move(a);
        if (inl_80145EA4(a)) {
            a[7]++;
        } else if (--H_f12c(a, 0x42) <= 0) {
            H_f12c(a, 0x42) = 0x1E;
            a[7]++;
        } else if (g_Tomba_u8 & 2) {
            a[7] = 3;
        }
        if ((H_f12c(a, 0x42) & 7) == 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
        }
        break;
    case 2:
        inl_move(a);
        if ((s16)f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ) >= 0x118 || --H_f12c(a, 0x42) < 0) {
            a[7]++;
        }
        break;
    case 3:
        f_SetTownCreatureAnimation(a, 0x17, 0);
        a[7]++;
    case 4:
        inl_move(a);
        if ((H_f12c(a, 0x4E) -= 0xAA) <= 0) {
            res = 1;
        }
        break;
    default:
        goto end;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
        W_d1fb(a, 4) = 0x20501;
    }
end:
    return res;
}

static inline s16 inl_wall(u8 *a) {
    u8 *q;

    if (a[0x5F] == 0) return 0;
    q = a + 0x60;
    if (a[0x5F] == 3) {
        if (HU(q, 2) & 1) return 1;
        return 0;
    }
    if (!(HU(q, 2) & 1)) return 1;
    return 0;
}
/* Advances a straight animation-0 run at speed 0x0E00. It returns 1 after passing Tomba and opening at least
 * 320 units of distance, or -1 when terrain blocks the facing side. */
s16 f_UpdateTownCreatureStraightRun(u8 *a) {
    u8 *q = a + 0x60;
    s16 res = 0;
    s32 dx, dz;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        f_UpdateTownCreatureTerrainContact(a);
        f_SetTownCreatureAnimation(a, 0, 8);
        H_f12c(a, 0x4E) = 0xE00;
        a[7]++;
    case 1:
        if (inl_80145EA4(a)) {
            a[7]++;
        } else if (g_Tomba_u8 & 2) {
            a[7] = 2;
            res = 1;
        }
        break;
    case 2:
        if (f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ) >= 0x140) {
            res = 1;
        }
        break;
    }
    dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
    dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
    if (HU(a, 0x62) & 1) {
        W_d1fb(a, 0x2C) -= dx;
        W_d1fb(a, 0x34) -= dz;
    } else {
        W_d1fb(a, 0x2C) += dx;
        W_d1fb(a, 0x34) += dz;
    }
    if (inl_wall(a)) {
        res = -1;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    if (res == 0 && a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
        W_d1fb(a, 4) = 0x20501;
    }
    return res;
}

/* Initializes the requested animation and speed, then advances forward with terrain contact for twenty
 * frames. It reports completion unless special-region retirement ends the actor. */
s32 f_UpdateTownCreatureTimedForwardMove(u8 *a, s32 anim, s32 spd) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 dx, dz;
    s32 f;

    if (a[7] == 0) {
        HU(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, (s16)anim, 8);
        H_f12c(a, 0x4E) = spd;
        a[7]++;
    }
    dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
    dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
    if (HU(q, 2) & 1) {
        W_d1fb(a, 0x2C) -= dx;
        W_d1fb(a, 0x34) -= dz;
    } else {
        W_d1fb(a, 0x2C) += dx;
        W_d1fb(a, 0x34) += dz;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    f = 0;
    if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
        W_d1fb(a, 4) = 0x20501;
        f = 1;
    }
    if (f == 0) {
        if (a[7] >= 0x14) {
            res = 1;
        } else {
            a[7]++;
        }
    }
    return res;
}

static inline void inl_dust(u8 *a) {
    s16 v[8];

    if (--H_f12c(a, 0x40) < 0) {
        v[1] = H_f12c(a, 0x2E);
        v[3] = H_f12c(a, 0x32) + 0x1E;
        v[5] = H_f12c(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0, v, -0x32);
        H_f12c(a, 0x40) = (rand() & 3) + 3;
    }
}
/* Runs behavior-6's multi-stage hop and braking sequence: applies vertical impulse and gravity, lands, emits
 * intermittent contact particles, reduces signed forward speed according to pitch, and finishes after a short
 * grounded wait. */
s32 f_UpdateTownCreatureHopAndBrake(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 d;
    s16 t;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 9, 8);
        H_f12c(a, 0x50) = -0x28;
        a[7]++;
    case 1:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        H_f12c(a, 0x50) += 4;
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) >= 0) {
            a[7]++;
        }
        break;
    case 2:
        inl_move(a);
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) < 0x3C) {
            H_f12c(a, 0x50) += 4;
        }
        if (a[0x29] != 0) {
            H_f12c(a, 0x50) = 0;
            H_f12c(a, 0x40) = 0;
            H_f12c(a, 0x42) = 0x28;
            a[7]++;
        }
        break;
    case 3:
        inl_move(a);
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--H_f12c(a, 0x42) <= 0 || (g_Tomba_u8 & 2)) {
            a[7]++;
        }
        inl_dust(a);
        if ((H_f12c(a, 0x58) & 0xFFF) > 0x800) {
            H_f12c(a, 0x4E) -= 0x100;
            H_f12c(a, 0x4E) -= ((0x400 - abs((H_f12c(a, 0x58) & 0xFFF) - 0xC00)) >> 6 << 8) + 0x100;
            if (H_f12c(a, 0x4E) <= 0) {
                H_f12c(a, 0x4E) = 0;
                res = 1;
            }
        }
        break;
    case 4:
        d = H_f12c(a, 0x58) & 0xFFF;
        if (d > 0x800) {
            H_f12c(a, 0x4E) -= ((0x400 - abs(d - 0xC00)) >> 6 << 6) + 0x10;
        } else {
            H_f12c(a, 0x4E) -= 0x400;
        }
        inl_dust(a);
        if (abs(H_f12c(a, 0x4E)) <= 0x600) {
            H_f12c(a, 0x4E) = 0;
            H_f12c(a, 0x42) = 0x14;
            a[7]++;
        }
        inl_move(a);
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 5:
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--H_f12c(a, 0x42) <= 0) {
            res = 1;
        }
        break;
    }
    return res;
}

/* Runs behavior-5's initial vertical launch. Animation 0x0E rises with changing vertical velocity,
 * transitions to animation 0x11, then holds its downward velocity for twenty frames before reporting
 * completion. */
s32 f_UpdateTownCreatureVerticalLaunch(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        f_UpdateTownCreatureTerrainContact(a);
        f_SetTownCreatureAnimation(a, 0xE, 0);
        H_f12c(a, 0x4E) = 0x300;
        H_f12c(a, 0x50) = -0x1400;
        a[7]++;
    case 1:
        if ((H_f12c(a, 0x50) += 0x100) >= -0x100) {
            a[7]++;
        }
        break;
    case 2:
        if ((H_f12c(a, 0x50) += 0x40) >= 0) {
            f_SetTownCreatureAnimation(a, 0x11, 8);
            a[7]++;
        }
        break;
    case 3:
        if ((H_f12c(a, 0x50) -= 0x40) < -0x9FF) {
            H_f12c(a, 0x50) = -0xA00;
            H_f12c(a, 0x40) = 0x14;
            a[7]++;
        }
        break;
    case 4:
        if (H_f12c(a, 0x40)-- <= 0) {
            res = 1;
        }
        break;
    }
    W_d1fb(a, 0x30) += H_f12c(a, 0x50) << 8;
    return res;
}

/* Continues behavior-5's airborne motion until ground contact, increasing vertical velocity and pitch. On
 * landing it clears pitch, switches to animation 0x0F, and reports after twenty settle frames. */
s32 f_UpdateTownCreatureLaunchLanding(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 dx, dz;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 0x11, 8);
        a[0x29] = 0;
        a[7]++;
    case 1:
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SetTownCreatureAnimation(a, 0xF, 0);
            H_f12c(a, 0x58) = 0;
            a[7]++;
        } else {
            dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
            dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
            if (HU(a, 0x62) & 1) {
                W_d1fb(a, 0x2C) -= dx;
                W_d1fb(a, 0x34) -= dz;
            } else {
                W_d1fb(a, 0x2C) += dx;
                W_d1fb(a, 0x34) += dz;
            }
            H_f12c(a, 0x50) += 0x80;
            if (H_f12c(a, 0x58) < 0x12C) {
                H_f12c(a, 0x58) += 0x14;
            }
        }
        break;
    default:
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (a[7] >= 0x14) {
            res = 1;
        } else {
            a[7]++;
        }
        break;
    }
    W_d1fb(a, 0x30) += H_f12c(a, 0x50) << 8;
    return res;
}

/* Runs the post-impact recovery shared by major behaviors 9/10 and the interaction lifecycle. It waits in
 * animation 2, then chooses animation 0x1F or 0x0C and reports after the recovery timer. */
s32 f_UpdateTownCreaturePostKnockbackRecovery(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 k;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        H_f12c(a, 0x58) = 0;
        if (HU(a, 4) == 0x402) {
            a[7] = 2;
            break;
        }
        f_SetTownCreatureAnimation(a, 2, 3);
        H_f12c(a, 0x42) = 0xD2;
        a[7]++;
    case 1:
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--H_f12c(a, 0x42) == -1) {
            if (a[4] == 2) {
                a[7]++;
            } else {
                res = 1;
            }
        }
        break;
    case 2:
        k = 8;
        if (HU(a, 4) == 0x402) {
            k = 0x14;
        }
        if (rand() & 0x8000) { f_SetTownCreatureAnimation(a, 0xC, k); } else { f_SetTownCreatureAnimation(a, 0x1F, k); }
        H_f12c(a, 0x42) = 0x10E;
        H_f12c(a, 0x58) = 0;
        a[7]++;
    case 3:
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--H_f12c(a, 0x42) == -1) {
            res = 1;
        }
        break;
    }
    a[0x29] = 0;
    return res;
}

extern u8 D_8014BEB4[];
/* Selects one of three table-weighted idle branches, plays animation 0x15 or 0x14 with 45-frame waits, and
 * reports when the selected idle cycle has completed. */
s32 f_UpdateTownCreatureRandomIdle(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        switch (D_8014BEB4[rand() & 0xF]) {
        case 0:
            a[7] = 1;
            break;
        case 1:
            a[7] = 5;
            break;
        case 2:
            a[7] = 9;
            break;
        }
        H_f12c(a, 0x40) = 0x2D;
        f_SetTownCreatureAnimation(a, 0x15, 8);
        H_f12c(a, 0x4E) = 0;
    case 1:
    case 5:
    case 9:
        if (--H_f12c(a, 0x40) == -1) {
            if (a[7] == 1) {
                res = 1;
            } else {
                a[7]++;
            }
        }
        break;
    case 6:
    case 10:
        switch (a[7]) {
        case 6:
            f_SetTownCreatureAnimation(a, 0x14, 8);
            break;
        case 10:
            f_SetTownCreatureAnimation(a, 0x15, 8);
            break;
        }
        H_f12c(a, 0x40) = 0x2D;
        a[7] = 1;
        break;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return res;
}

extern u8 D_8014BEA4[];
/* f_GetTownCreatureProximityBand, inlined */
static inline s16 inl_8014601C(u8 *a) {
    s16 d = f_ApproximateVectorLength2D(M2C_FIELD(a, s16 *, 0x2E) - g_TombaX, M2C_FIELD(a, s16 *, 0x36) - g_TombaZ);

    if ((g_Tomba_appearanceFlags & 0x8200) || d > 0x640) {
        return -1;
    }
    if (d >= 0x44D) {
        return 0;
    }
    if (d >= 0x259) {
        return 1;
    }
    return 2;
}
/* Runs major behavior 1's idle decision loop. It uses a random duration table with animation 0x16, watches
 * side contact and Tomba distance, and returns transition codes 1..4 for the central behavior dispatcher. */
s32 f_UpdateTownCreatureIdleDecision(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 dx, dz;

    switch (a[7]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        a[7]++;
    case 1:
        H_f12c(a, 0x40) = D_8014BEA4[rand() & 0xF];
        f_SetTownCreatureAnimation(a, 0x16, 8);
        H_f12c(a, 0x48) = H_f12c(a, 0x4A) = H_f12c(a, 0x4C) = 0;
        a[7]++;
    case 2:
        if (H_f12c(a, 0x40)-- > 0) {
            if (inl_wall(a)) {
                res = 3;
                if (rand() & 0x8000) {
                    res = 2;
                }
                break;
            }
            if ((H_f12c(a, 0x4E) = HU(*(u8 **)(a + 0x38), 4)) & 1) {
                q[7] = 1;
                if (inl_8014601C(a) > 0) {
                    res = 4;
                }
            }
            dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
            dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
            if (HU(a, 0x62) & 1) {
                W_d1fb(a, 0x2C) -= dx;
                W_d1fb(a, 0x34) -= dz;
            } else {
                W_d1fb(a, 0x2C) += dx;
                W_d1fb(a, 0x34) += dz;
            }
        } else {
            if (inl_8014601C(a) > 0) {
                res = 4;
            } else {
                res = 1;
            }
        }
        break;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return res;
}

/* Accelerates toward Tomba until distance_limit or a sixty-frame timeout, emitting periodic contact
 * particles. Returns 1 on the threshold/timeout, -1 when blocked on the facing side, or 0 while continuing. */
s16 f_UpdateTownCreatureApproachTomba(u8 *a, s32 dist, s32 spd) {
    u8 *q;
    s16 res = 0;
    s32 d;
    s32 dx, dz;
    s16 t;

    d = f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ);
    q = a + 0x60;
    switch (a[7]) {
    case 0:
        if (d < dist) {
            res = 1;
            break;
        }
        HU(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 4, 0);
        H_f12c(a, 0x4E) = 0;
        H_f12c(a, 0x42) = 0x3C;
        a[7]++;
    case 1:
        if (d < dist) {
            res = 1;
        } else {
            H_f12c(a, 0x4E) += (spd - H_f12c(a, 0x4E)) >> 2;
        }
        t = --H_f12c(a, 0x42);
        if (t <= 0) {
            res = 1;
        }
        if ((t & 7) == 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
        }
        break;
    }
    if (inl_wall(a)) {
        res = -1;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
    dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
    if (HU(a, 0x62) & 1) {
        W_d1fb(a, 0x2C) -= dx;
        W_d1fb(a, 0x34) -= dz;
    } else {
        W_d1fb(a, 0x2C) += dx;
        W_d1fb(a, 0x34) += dz;
    }
    if (res == 0 && a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
        W_d1fb(a, 4) = 0x20501;
    }
    return res;
}

/* Runs behavior-0x0B's animation 0x25..0x29 charge-and-leap sequence, including turnaround, airborne
 * acceleration, landing particles, and a final short recoil. Returns -1 for a blocking side contact and 1 on
 * completion. */
s16 f_UpdateTownCreatureLeapingCharge(u8 *a) {
    u8 *q = a + 0x60;
    s16 res = 0;
    s16 v[8];
    s16 t;

    switch (a[7]) {
    case 0:
        f_SetTownCreatureAnimation(a, 0x25, 5);
        H_f12c(a, 0x42) = 0x23;
        a[7]++;
    case 1:
        if (HU(*(u8 **)(a + 0x38), 4) != 0) {
            a[7]++;
        }
        H_f12c(a, 0x4E) += (0x500 - H_f12c(a, 0x4E)) >> 6;
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 2:
        HU(q, 2) ^= 1;
        H_f12c(a, 0x4E) = 0;
        H_f12c(a, 0x56) += 0x800;
        H_f12c(a, 0x58) = -H_f12c(a, 0x58);
        f_SetTownCreatureAnimation(a, 0x26, 0);
        H_f12c(a, 0x42) = 0xE;
        a[7]++;
    case 3:
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x42)-- <= 0) {
            a[7]++;
        }
        break;
    case 4:
        f_SetTownCreatureAnimation(a, 0x27, 3);
        H_f12c(a, 0x50) = -0x1F;
        H_f12c(a, 0x4E) = -0x1B6C;
        a[7]++;
    case 5:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        H_f12c(a, 0x50) += 4;
        if (H_f12c(a, 0x4E) < 0) {
            if ((H_f12c(a, 0x4E) += 0x40) > -0xA00) {
                H_f12c(a, 0x4E) = -0xA00;
            }
        }
        if (inl_wall(a)) {
            res = -1;
        }
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) >= 0) {
            a[7]++;
        }
        break;
    case 6:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        H_f12c(a, 0x50) += 4;
        if (H_f12c(a, 0x50) < 0x3C) {
            H_f12c(a, 0x50) += 4;
        }
        if (inl_wall(a)) {
            res = -1;
        }
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            H_f12c(a, 0x4E) = -0xA00;
            H_f12c(a, 0x42) = 0x1E;
            *(volatile s16 *)(a + 0x50) = 0;
            H_f12c(a, 0x50) = -0x3C;
            a[7]++;
            f_SetTownCreatureAnimation(a, 0x28, 4);
        }
        break;
    case 7:
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x4E) < 0) {
            if ((H_f12c(a, 0x4E) += 0x40) > -0x400) {
                H_f12c(a, 0x4E) = -0x400;
            }
        }
        if (H_f12c(a, 0x42)-- <= 0 || (g_Tomba_u8 & 2)) {
            H_f12c(a, 0x42) = 0xA;
            a[7]++;
            f_SetTownCreatureAnimation(a, 0x29, 5);
        }
        if ((H_f12c(a, 0x42) & 3) == 0) {
            v[1] = H_f12c(a, 0x2E);
            v[3] = H_f12c(a, 0x32) + 0x50;
            v[5] = H_f12c(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x32);
        }
        break;
    case 8:
        H_f12c(a, 0x4E) = -H_f12c(a, 0x4E) >> 5;
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x42)-- <= 0) {
            res = 1;
        }
        break;
    }
    inl_move(a);
    return res;
}

/* Runs behavior-0x0D's extended airborne sequence using animations 0x11 and 0x31..0x33. It adjusts speed from
 * Tomba distance, transitions through ascent and landing, emits contact particles, then waits before
 * reporting completion. */
s32 f_UpdateTownCreatureExtendedLeap(u8 *a) {
    s32 res = 0;

    switch (a[7]) {
    case 0:
        f_SetTownCreatureAnimation(a, 0x11, 5);
        H_f12c(a, 0x58) = 0;
        H_f12c(a, 0x42) = 0x19;
        H_f12c(a, 0x50) = 0;
        a[7]++;
    case 1:
        if (--H_f12c(a, 0x42) <= 0) {
            a[7]++;
        }
        if (f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ) > 0x64) {
            H_f12c(a, 0x4E) += (0xC00 - H_f12c(a, 0x4E)) >> 4;
        } else {
            H_f12c(a, 0x4E) += (0x100 - H_f12c(a, 0x4E)) >> 3;
        }
        H_f12c(a, 0x50) += (-0x14 - H_f12c(a, 0x50)) >> 1;
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 2:
        f_SetTownCreatureAnimation(a, 0x31, 0);
        H_f12c(a, 0x42) = 0x1E;
        a[7] = 3;
    case 3:
        if (f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ) > 0x64) {
            H_f12c(a, 0x4E) += (0xC00 - H_f12c(a, 0x4E)) >> 4;
        } else {
            H_f12c(a, 0x4E) += (0x100 - H_f12c(a, 0x4E)) >> 3;
        }
        H_f12c(a, 0x50) += -H_f12c(a, 0x50) >> 1;
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        H_f12c(a, 0x58) += 8;
        if (--H_f12c(a, 0x42) <= 0) {
            a[7] = 4;
        }
        break;
    case 4:
        if (f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ) > 0x64) {
            H_f12c(a, 0x4E) += (0xC00 - H_f12c(a, 0x4E)) >> 4;
        } else {
            H_f12c(a, 0x4E) += (0x100 - H_f12c(a, 0x4E)) >> 3;
        }
        H_f12c(a, 0x50) += (0x28 - H_f12c(a, 0x50)) >> 2;
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
            H_f12c(a, 0x58) = 0;
            H_f12c(a, 0x50) = -0x28;
            f_SetTownCreatureAnimation(a, 0x31, 4);
            a[7] = 5;
        }
        break;
    case 5:
        H_f12c(a, 0x4E) += (0xA00 - H_f12c(a, 0x4E)) >> 6;
        H_f12c(a, 0x50) += 4;
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) >= 0) {
            a[7]++;
        }
        break;
    case 6:
        H_f12c(a, 0x4E) += (0xA00 - H_f12c(a, 0x4E)) >> 6;
        H_f12c(a, 0x50) += 4;
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
            f_SetTownCreatureAnimation(a, 0x32, 4);
            H_f12c(a, 0x42) = 0xF;
            a[7]++;
        }
        break;
    case 7:
        H_f12c(a, 0x4E) += -H_f12c(a, 0x4E) >> 1;
        if (--H_f12c(a, 0x42) <= 0 || (g_Tomba_u8 & 2)) {
            H_f12c(a, 0x42) = 0xF;
            a[7]++;
            f_SetTownCreatureAnimation(a, 0x33, 4);
        }
        if ((H_f12c(a, 0x42) & 7) == 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
        }
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 8:
        if (--H_f12c(a, 0x42) <= 0) {
            res = 1;
        }
        break;
    }
    inl_move(a);
    return res;
}

/* Runs behavior-0x0C's animations 0x2A..0x2E: deceleration, a particle-emitting leap, airborne acceleration,
 * landing, and a ten-frame recovery before completion. */
s32 f_UpdateTownCreatureJumpingAttack(u8 *a) {
    s32 res = 0;
    s32 dx, dz;

    dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
    dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
    if (HU(a, 0x62) & 1) {
        W_d1fb(a, 0x2C) -= dx;
        W_d1fb(a, 0x34) -= dz;
    } else {
        W_d1fb(a, 0x2C) += dx;
        W_d1fb(a, 0x34) += dz;
    }
    switch (a[7]) {
    case 0:
        f_SetTownCreatureAnimation(a, 0x2A, 0xA);
        H_f12c(a, 0x42) = 5;
        a[7]++;
    case 1:
        if (--H_f12c(a, 0x42) <= 0) {
            a[7]++;
        }
        H_f12c(a, 0x4E) += -H_f12c(a, 0x4E) >> 4;
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        return res;
    case 2:
        f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
        H_f12c(a, 0x4E) = 0xD28;
        H_f12c(a, 0x50) = -0xF;
        f_SetTownCreatureAnimation(a, 0x2B, 0);
        H_f12c(a, 0x58) = 0;
        a[7]++;
    case 3:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        H_f12c(a, 0x50)++;
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) < 0) {
            return res;
        }
        a[7]++;
        break;
    case 4:
        f_SetTownCreatureAnimation(a, 0x2C, H_f12c(a, 0x42) = 4);
        a[7]++;
    case 5:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        H_f12c(a, 0x50)++;
        f_UpdateTownCreatureTerrainContact(a);
        if (H_f12c(a, 0x50) >= 0x19) {
            H_f12c(a, 0x50) = 0x19;
        }
        if (--H_f12c(a, 0x42) > 0) {
            return res;
        }
        a[7]++;
        break;
    case 6:
        f_SetTownCreatureAnimation(a, 0x2D, 6);
        a[7]++;
    case 7:
        H_f12c(a, 0x32) += H_f12c(a, 0x50);
        if (++H_f12c(a, 0x50) >= 0x19) {
            H_f12c(a, 0x50) = 0x19;
        }
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
            f_SetTownCreatureAnimation(a, 0x2E, 6);
            H_f12c(a, 0x50) = 0;
            H_f12c(a, 0x42) = 0xA;
            a[7]++;
        }
        break;
    case 8:
        H_f12c(a, 0x4E) += -H_f12c(a, 0x4E) >> 2;
        H_f12c(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--H_f12c(a, 0x42) <= 0) {
            res = 1;
        }
        break;
    }
    return res;
}

/* f_UpdateTownCreatureTurnaround, inlined */
static inline s32 inl_turn(u8 *a) {
    s32 r = 0;
    u8 *q = a + 0x60;

    switch (a[7]) {
    case 0:
        M2C_FIELD(q, u16 *, 2) &= ~4;
        f_SetTownCreatureAnimation(a, 0x1A, 8);
        M2C_FIELD(a, s16 *, 0x4E) = 0;
        a[7] = 1;
    case 1:
        if (M2C_FIELD(M2C_FIELD(a, u8 **, 0x38), u16 *, 4) != 0) {
            M2C_FIELD(q, u16 *, 2) ^= 1;
            M2C_FIELD(a, s16 *, 0x56) += 0x800;
            f_SetTownCreatureAnimation(a, 7, 0);
            a[7] = 2;
        }
        break;
    default:
        if (a[7] >= 0x14) {
            r = 1;
        } else {
            a[7]++;
        }
        break;
    }
    M2C_FIELD(a, s16 *, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return r;
}
/* f_UpdateTownCreatureRisingReaction, inlined */
static inline s32 inl_wait(u8 *a, s32 b, u8 c) {
    u16 *f = (u16 *)(a + 0x60);
    s32 r = 0;

    if (a[7] == 0) {
        f[1] &= 0xFFFB;
        f_SetTownCreatureAnimation(a, (s16)b, 8);
        a[7] = c;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
    }
    if (a[7] < 2) {
        r = 1;
    } else {
        a[7]--;
    }
    M2C_FIELD(a, s16 *, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return r;
}
/* Central dispatcher for normal town-creature major behavior states 0..0x0F. It sequences the shared turn,
 * idle, movement, knockback, approach, dash, charge, and leap helpers and returns completed reactions to the
 * default idle state. */
void f_UpdateTownCreatureBehaviorState(u8 *a) {
    u8 *q = a + 0x60;
    s16 r;
    u16 t;

    switch (a[5]) {
    case 0:
        HU(q, 2) &= 0xFFFB;
        W_d1fb(a, 4) = 0x101;
    case 1:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            switch ((s16)f_UpdateTownCreatureIdleDecision(a)) {
            case 1:
                if ((s8)--q[4] > 0) {
                    W_d1fb(a, 4) = 0x201;
                } else {
                    W_d1fb(a, 4) = 0x301;
                    q[4] = (rand() >> 8) & 3;
                }
                break;
            case 2:
                W_d1fb(a, 4) = 0x501;
                break;
            case 3:
                W_d1fb(a, 4) = 0x401;
                break;
            case 4:
                t = ((s32 (*)())f_SelectTownCreatureProximityBehavior)(a, inl_8014601C(a));
                if (t == 0) {
                    W_d1fb(a, 4) = 0x301;
                } else {
                    a[5] = t;
                    a[6] = 0;
                }
                break;
            }
            break;
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureRandomIdle(a)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 5:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureRandomIdle(a)) {
                H_f12c(a, 6) = 2;
            }
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureVerticalLaunch(a)) {
                H_f12c(a, 6) = 3;
            }
            break;
        case 3:
            if ((s16)f_UpdateTownCreatureLaunchLanding(a)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 4:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureRandomIdle(a)) {
                H_f12c(a, 6) = 2;
            }
            break;
        case 2:
            if ((s16)inl_turn(a)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 3:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)inl_wait(a, 5, 0x2D)) {
                if (rand() & 0x8000) {
                    W_d1fb(a, 4) = 0x101;
                } else {
                    H_f12c(a, 6) = 2;
                }
            }
            break;
        case 2:
            if ((s16)inl_turn(a)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 6:
        switch (a[6]) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(a);
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureTimedForwardMove(a, 0x20, 0x500)) {
                H_f12c(a, 6) = 3;
            }
            break;
        case 3:
            if ((s16)f_UpdateTownCreatureTimedForwardMove(a, 0, 0x1900)) {
                H_f12c(a, 6) = 4;
            }
            if (inl_wall(a)) {
                W_d1fb(a, 4) = 0xA01;
            }
            break;
        case 4:
            if ((s16)f_UpdateTownCreatureHopAndBrake(a)) {
                H_f12c(a, 6) = 5;
            }
            if (inl_wall(a)) {
                W_d1fb(a, 4) = 0xA01;
            }
            break;
        case 5:
            if ((s16)inl_wait(a, 0xA, 0x5A)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 7:
        switch (a[6]) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(a);
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureStraightRun(a)) {
                H_f12c(a, 6) = 3;
            }
            break;
        case 3:
            if ((s16)inl_wait(a, 5, 0x2D)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 11:
        switch (a[6]) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(a);
            break;
        case 2:
            r = f_UpdateTownCreatureApproachTomba(a, 0x300, 0x1E00);
            if (r == -1) {
                W_d1fb(a, 4) = 0xA01;
            } else if (r != 0) {
                H_f12c(a, 6) = 3;
            } else if (inl_wall(a)) {
                W_d1fb(a, 4) = 0xA01;
            }
            break;
        case 3:
            r = f_UpdateTownCreatureLeapingCharge(a);
            if (r == -1) {
                W_d1fb(a, 4) = 0xA01;
            } else if (r != 0) {
                H_f12c(a, 6) = 4;
            } else if (inl_wall(a)) {
                W_d1fb(a, 4) = 0xA01;
            }
            break;
        case 4:
            if ((s16)inl_wait(a, 0xA, 0x3C)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 13:
        switch (a[6]) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(a);
            break;
        case 2:
            r = f_UpdateTownCreatureExtendedLeap(a);
            if (r == -1) {
                W_d1fb(a, 4) = 0xA01;
            } else if (r != 0) {
                H_f12c(a, 6) = 3;
            }
            break;
        case 3:
            if ((s16)inl_wait(a, 5, 0x2D)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 12:
        switch (a[6]) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(a);
            break;
        case 2:
            if (f_ApproximateVectorLength2D(H_f12c(a, 0x2E) - g_TombaX, H_f12c(a, 0x36) - g_TombaZ) < 0x320) {
                H_f12c(a, 6) = 3;
                break;
            }
            r = f_UpdateTownCreatureApproachTomba(a, 0x320, 0x1E00);
            if (r == -1) {
                W_d1fb(a, 4) = 0xA01;
            } else if (r != 0) {
                H_f12c(a, 6) = 3;
            }
            break;
        case 3:
            r = f_UpdateTownCreatureJumpingAttack(a);
            if (r == -1) {
                W_d1fb(a, 4) = 0xA01;
            } else if (r != 0) {
                if (g_Tomba_u8 & 2) {
                    W_d1fb(a, 4) = 0xF01;
                } else {
                    W_d1fb(a, 4) = 0x101;
                }
            }
            break;
        }
        break;
    case 8:
        switch (a[6]) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(a);
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureAlternatingDash(a)) {
                H_f12c(a, 6) = 3;
            }
            break;
        case 3:
            if ((s16)f_UpdateTownCreatureTimedForwardMove(a, 0x20, 0x500)) {
                H_f12c(a, 6) = 4;
            }
            break;
        case 4:
            if ((s16)f_UpdateTownCreatureFleeRun(a)) {
                H_f12c(a, 6) = 5;
            }
            if (inl_wall(a)) {
                W_d1fb(a, 4) = 0xA01;
            }
            break;
        case 5:
            if ((s16)inl_wait(a, 0x1F, 0x32)) {
                H_f12c(a, 6) = 6;
            }
            break;
        case 6:
            if ((s16)inl_wait(a, 5, 0x2D)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 14:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)inl_wait(a, 0x2F, 0x1E)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 15:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)inl_wait(a, 0x30, 0x1E)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 9:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureKnockbackBounce(a)) {
                H_f12c(a, 6) = 2;
            }
            break;
        case 2:
            if ((s16)f_UpdateTownCreaturePostKnockbackRecovery(a)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 10:
        switch (a[6]) {
        case 0:
            H_f12c(a, 6) = 1;
        case 1:
            r = f_UpdateTownCreatureKnockbackBounce(a);
            if (a[7] < 3) {
                H_f12c(a, 0x58) = 0;
            }
            if (r) {
                H_f12c(a, 6) = 2;
            }
            break;
        case 2:
            if ((s16)f_UpdateTownCreaturePostKnockbackRecovery(a)) {
                W_d1fb(a, 4) = 0x101;
            }
            break;
        }
        break;
    }
}

/* Activation sequence used by town-creature variants 1..5. It chooses variant-specific animations, waits
 * until Tomba is within 960 units, plays a forty-frame response and a thirty-frame settle, then reports that
 * normal behavior may resume. */
s32 f_UpdateTownCreatureVariantActivation(u8 *a) {
    u8 *q = a + 0x60;
    s32 res = 0;
    s32 k;

    switch (a[7]) {
    case 0:
    case 1:
        switch (a[3]) {
        case 2:
            k = 7;
            break;
        case 3:
        case 4:
            k = 0x1B;
            break;
        case 5:
            k = 6;
            break;
        case 1:
        default:
            k = 0x12;
            break;
        }
        f_SetTownCreatureAnimation(a, k, 0);
        HU(q, 2) &= 0xFFFB;
        f_UpdateTownCreatureTerrainContact(a);
        a[7] = 2;
    case 2:
        if ((u32)f_ApproximateVectorLength3D(g_TombaX - H_f12c(a, 0x2E), g_TombaY - H_f12c(a, 0x32), g_TombaZ - H_f12c(a, 0x36)) < 0x3C0) {
            a[7]++;
        }
        break;
    case 3:
        switch (a[3]) {
        case 2:
            k = 7;
            res = 1;
            break;
        case 3:
        case 4:
            k = 0x1D;
            break;
        case 5:
            k = 0x34;
            break;
        case 1:
        default:
            k = 0x13;
            break;
        }
        f_SetTownCreatureAnimation(a, k, 8);
        H_f12c(a, 0x40) = 0x28;
        a[7]++;
    case 4:
        if (--H_f12c(a, 0x40) <= 0) {
            a[7]++;
        }
        break;
    case 5:
        f_SetTownCreatureAnimation(a, 7, 8);
        H_f12c(a, 0x40) = 0x1E;
        a[7]++;
    case 6:
        if (--H_f12c(a, 0x40) <= 0) {
            res = 1;
        }
        break;
    }
    H_f12c(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return res;
}

typedef struct { u8 b0 : 6; u8 b6 : 1; u8 b7 : 1; } Bits1B;
typedef struct { u8 b0 : 1; u8 b1 : 1; u8 b2 : 6; } BitsD;
extern s8 D_8014BF5E;
static inline s32 inl_gone(u8 *a)
{
    u8 *q = a + 0x60;
    s16 y = H_f12c(a, 0x32);

    if (y > 0) return 1;
    if (q[6] == 0x81) return y >= -0x81;
    return g_Tomba_zone >= 0xC;
}
static inline void inl_move_c144(u8 *a)
{
    s32 dx, dz;

    dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
    dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
    if (UH(a, 0x62) & 1) {
        WW(a, 0x2C) -= dx;
        WW(a, 0x34) -= dz;
    } else {
        WW(a, 0x2C) += dx;
        WW(a, 0x34) += dz;
    }
}
/* Handles lifecycle state 2 for town-creature interactions. It routes impact knockback, recovery,
 * color/contact effects, pig-ball spawning and alternate capture handling, then restores normal lifecycle
 * state or retires the actor. */
void f_UpdateTownCreatureInteractionLifecycle(u8 *a)
{
    u16 *m = (u16 *)(a + 0x60);
    s16 v[6];
    s32 r;

    switch (a[5]) {
    case 4:
        if ((WW(a, 4) & 0xFFFF00) == 0x400) {
            f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
        }
    case 5:
        if ((WW(a, 4) & 0xFFFF00) == 0x500) {
            f_SetActorRenderTint(a, 0xFF, 0x30, 0x30);
        }
    case 0:
    case 6:
        if (inl_gone(a)) {
            a[4] = 3;
            break;
        }
        if ((g_ScriptedInteractionMode == 0 || g_IntroCutscene == 2) && g_UsingItem == 0) {
            switch (a[6]) {
            case 0:
                if ((u32)(((((a[0x2B] << 4) - 0x800) & 0xFFF) - m[0] + 0x400) & 0xFFF) >= 0x801) {
                    m[1] &= 0xFFFE;
                } else {
                    m[1] |= 1;
                }
                f_PlaySoundEffect(0x88, 0, 0);
                H_f12c(a, 6) = 1;
            case 1:
                r = (s16)f_UpdateTownCreatureKnockbackBounce(a);
                if (a[5] == 4) {
                    if (r != 0) {
                        H_f12c(a, 6) = 2;
                        H_f12c(a, 0x42) = 0x5A;
                    }
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                    if (r != 0) {
                        H_f12c(a, 6) = 3;
                    }
                }
                {
                    u16 *q = (u16 *)(a + 0x60);
                    if (D_8014BF5E-- < 0) {
                        s32 k = (q[4] >> 8) & 0xF;
                        if (k == 1 || (k == 2 && H_f12c(a, 0x4E) > 0x500)) {
                            v[1] = UH(a, 0x2E);
                            v[3] = q[5];
                            v[5] = UH(a, 0x36);
                            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                            D_8014BF5E = 10;
                        }
                        q[4] = 0;
                    }
                }
                break;
            case 2:
                UH(a, 0x32) += 0x10;
                f_UpdateTownCreatureTerrainContact(a);
                if (H_f12c(a, 0x42)-- <= 0) {
                    H_f12c(a, 6) = 3;
                }
                break;
            case 3:
                if (a[0xD] & 2) {
                    a[0x18] += (0x80 - a[0x18]) >> 3;
                    a[0x19] += (0x80 - a[0x19]) >> 3;
                    a[0x1A] += (0x80 - a[0x1A]) >> 3;
                }
                r = (s16)f_UpdateTownCreaturePostKnockbackRecovery(a);
                f_AdvanceActorSkeletalAnimation(a);
                if (r != 0) {
                    a[0] = 1;
                    a[0xD] &= 0xFD;
                    do { a[0x1B] &= 0xBF; } while (0);
                    a[0x2B] = 0;
                    a[3] = 0;
                    WW(a, 4) = 1;
                }
                break;
            }
        }
        if (a[0x2A] == 1 && H_f12c(a, 0x2E) > 0x31A8) {
            H_f12c(a, 0x2E) = 0x31A8;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            f_AddEvilPigRobePower(4);
            f_SetTownCreatureAnimation(a, 2, 4);
            H_f12c(a, 0x84) = 0x14;
            H_f12c(a, 0x86) = 0x64;
            f_PlaySoundEffect(0x89, 0, 0);
            do { a[0x1B] &= 0xBF; } while (0);
            do { a[0xD] &= 0xFD; } while (0);
            a[6] = 1;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            break;
        }
        break;
    case 11:
        if (f_SpawnIceCandyPickup(a, WW(a, 0xC0), 1) != 0) {
            a[4] = 3;
            return;
        }
        a[5] = 2;
        goto c2;
    case 10:
        if ((s16)f_SpawnPigBallPickup(a) != 0) {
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
            f_SetTownCreatureAnimation(a, 2, 4);
            if (f_TestWrappedAngleSide(a[0x2B] << 4, (s16)m[0], 0) != 0) {
                m[1] &= 0xFFFE;
            } else {
                m[1] |= 1;
            }
            H_f12c(a, 0x4E) = -0x2000;
            H_f12c(a, 0x50) = -0x28;
            a[0x29] = 0;
            a[6] = 1;
            f_PlaySoundEffect(0x88, 0, 0);
            break;
        case 1:
            inl_move_c144(a);
            UH(a, 0x32) += UH(a, 0x50);
            UH(a, 0x58) += 0xCC;
            if (a[0x29] != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) != 0) {
                f_SpawnActorImpactEffectPair(a + 0x2C);
                f_PlaySoundEffect(0x1B, 0, 0);
                a[4] = 3;
                return;
            }
            H_f12c(a, 0x50) += 4;
            if (H_f12c(a, 0x50) > 0x3C) {
                H_f12c(a, 0x50) = 0x3C;
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        default:
            a[4] = 3;
            return;
        }
        break;
    }
    if (f_IsTownCreatureOutsideActiveRegion(a) == 0 && f_TestAndQueueActorForRenderMode2(a) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
        if (a[0x29] != 0) {
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
        } else {
            a[0xB] &= 0x3F;
        }
    }
    a[0x29] = 0;
}

void f_UpdateCrabBasketCarrierSequence(u8 *a);
static inline s32 inl_out(u8 *a) {
    u8 *q = a + 0x60;
    s16 y = H_f12c(a, 0x32);

    if (y > 0) return 1;
    if (q[6] == 0x81) return y >= -0x81;
    return g_Tomba_zone >= 0xC;
}
/* Shared lifecycle callback for table-driven town creatures. Variants 0 through 5 use ambient
 * movement/reaction behavior; variant 0x80 follows a linked actor and variant 0x81 runs the scripted Crab
 * Basket carrier sequence. */
void f_HandleTownCreatureActor(u8 *a) {
    u8 *q = a + 0x60;
    s16 v[8];
    u32 k;
    u16 t;

    switch (a[4]) {
    case 0:
        f_InitializeTownCreatureActor(a);
        break;
    case 1:
        if (inl_out(a)) {
            a[4] = 3;
            break;
        }
        if ((g_ScriptedInteractionMode != 0 && g_IntroCutscene != 2) || g_UsingItem != 0) {
            if (f_IsTownCreatureOutsideActiveRegion(a) == 0) {
                goto L388;
            }
            break;
        }
        if (a[0x2B] != 0) {
            a[0x2B]--;
            if (g_FrameCounter_u16 & 1) {
                H_f12c(a, 0x56) += 0x80;
            } else {
                H_f12c(a, 0x56) -= 0x80;
            }
        L388:
            if (f_TestAndQueueActorForRenderMode2(a)) {
                f_UpdateActorScaledOffsetModelTransforms(a);
            }
            break;
        }
        if (f_IsTownCreatureOutsideActiveRegion(a) == 0) {
            switch (a[3]) {
            case 0:
            default:
                f_UpdateTownCreatureBehaviorState(a);
                if (a[0x2A] == 1 && H_f12c(a, 0x2E) > 0x31A8) {
                    H_f12c(a, 0x2E) = 0x31A8;
                }
                break;
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                if ((s16)f_UpdateTownCreatureVariantActivation(a)) {
                    if (a[3] == 2) {
                        W_d1fb(a, 4) = 0x801;
                    } else {
                        t = ((s32 (*)())f_SelectTownCreatureProximityBehavior)(a, inl_8014601C(a));
                        if (t != 0) {
                            a[5] = t;
                            a[6] = 0;
                        } else {
                            W_d1fb(a, 4) = 0x301;
                        }
                    }
                    a[3] = 0;
                }
                break;
            case 0x80:
                f_UpdateLinkedTownCreatureActor(a);
                break;
            case 0x81:
                f_UpdateCrabBasketCarrierSequence(a);
                break;
            }
            if (f_TestAndQueueActorForRenderMode2(a)) {
                if (q[7] == 1) {
                    f_PlaySoundEffect(0x87, rand() & 3, 0);
                }
                {
                    u8 *p = a + 0x60;
                    if (D_8014BF5E-- < 0) {
                        k = (HU(p, 8) >> 8) & 0xF;
                        if (k == 1 || (k == 2 && H_f12c(a, 0x4E) > 0x500)) {
                            v[1] = H_f12c(a, 0x2E);
                            v[3] = HU(p, 0xA);
                            v[5] = H_f12c(a, 0x36);
                            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                            D_8014BF5E = 0xA;
                        }
                        HU(p, 8) = 0;
                    }
                }
                f_AdvanceActorSkeletalAnimation(a);
                f_UpdateActorScaledOffsetModelTransforms(a);
                if (a[0x29] != 0) {
                    a[0xB] = (a[0xB] & 0xC0) | 0x80;
                } else {
                    a[0xB] &= 0x3F;
                }
            }
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        q[7] = 0;
        break;
    case 2:
        f_UpdateTownCreatureInteractionLifecycle(a);
        break;
    case 3:
        a[0] = 2;
        if (a[0x1B] & 0x40) {
            a[0x1B] &= 0xBF;
        } else {
            f_DestroyActor(a);
        }
        break;
    }
}

typedef struct { u16 pad, x, y, z; u8 id, pad2; u16 w; } TCEnt;
extern TCEnt D_8014BF60[];
#define T D_8014BF60
/* f_ClassifyTownCreatureWorldRegion, inlined */
static inline s32 Region(s32 k, u8 *b)
{
    if (k < 4) {
        return H_f12c(b, 0xA) >= 0x125C;
    }
    if (k == 7) {
        return H_f12c(b, 0xA) >= 0x125C;
    }
    if ((u32)(k - 4) < 8) {
        return 1;
    }
    return 2;
}
/* Maintains up to five table-defined town creatures for the active A00 area and position range. It reuses
 * per-slot occupancy flags and installs f_HandleTownCreatureActor on each spawned creature. */
void f_UpdateTownCreatureSpawner(u8 *a)
{
    u8 *g = g_Tomba;
    s32 k;
    s32 i;
    TCEnt *t;
    u8 *c;
    u8 *p;
    u8 id;
    u8 *g_f;

    k = Region(g[0x2A], g + 0x2C);
    W_d1fb(a, 0x48) = k;
    if (k != 1) {
        if (k == 0) {
            if ((u32)(g_TombaX_u16 - 0x1388) >= 0x1E79) {
                W_d1fb(a, 0x48) = -1;
            }
        }
    } else {
        if ((u32)(g_TombaX_u16 - 0x1324) >= 0x14A1) {
            W_d1fb(a, 0x48) = -1;
        }
    }
    switch (a[5]) {
    case 0:
        a[5] = 1;
    case 1:
        W_d1fb(a, 0x48) = 0;
        W_d1fb(a, 0xC) = 0;
        W_d1fb(a, 0x10) = 0;
        W_d1fb(a, 0x14) = 0;
        W_d1fb(a, 0x18) = 0;
        W_d1fb(a, 0x1C) = 0;
        H_f12c(a, 0x8) = 0;
        a[5] = 2;
    case 2:
        if (g_Tomba_zone >= 0xC) {
            break;
        }
        a[5]++;
    case 3:
        g_f = g_Tomba;
        if (g_f[0x2A] >= 0xC) {
            a[5] = 1;
            break;
        }
        for (i = 0; i < 5; i++) {
            t = &T[i];
            if (W_d1fb(a + i * 4, 0xC) & 3) {
                continue;
            }
            if (g_f[0x2A] >= 0xC) {
                continue;
            }
            id = t->id;
            c = f_AllocateActor(0, 3, 2, 3);
            p = c;
            if (p != 0) {
                *(void **)(p + 0x1C) = f_HandleTownCreatureActor;
                p[3] = id;
                W_d1fb(p, 0x10) = 0;
                W_d1fb(p, 0x14) = (s32)a;
            }
            if (c != 0) {
                H_f12c(c, 0x2E) = t->x;
                H_f12c(c, 0x32) = t->y;
                H_f12c(c, 0x36) = t->z;
                H_f12c(c, 0x56) = t->w;
                c += 0x60;
                U(c, 2) |= 2;
                W_d1fb(a + i * 4, 0xC) |= 1;
            }
            break;
        }
        break;
    }
}

/* Runs special town-creature variant 0x81. It spawns the Crab Basket reward presentation, moves through two
 * scripted animations, then loops its escape motion with alternating facing. */
void f_UpdateCrabBasketCarrierSequence(u8 *a) {
    u8 *q = a + 0x60;
    s32 dx, dz;

    switch (a[7]) {
    case 0:
        W_d1fb(a, 0x10) = (s32)f_SpawnCrabBasketRewardActor((s32)a, 0);
        W_d1fb(a, 0x14) = 0;
        HU(q, 2) |= 1;
        H_f12c(a, 0x50) = 0;
        a[7]++;
    case 1:
        f_SetTownCreatureAnimation(a, 0x23, 8);
        H_f12c(a, 0x4E) = 0x800;
        H_f12c(a, 0x40) = 0x14;
        a[7]++;
    case 2:
        dx = H_f12c(a, 0x48) * H_f12c(a, 0x4E);
        dz = H_f12c(a, 0x4C) * H_f12c(a, 0x4E);
        if (HU(a, 0x62) & 1) {
            W_d1fb(a, 0x2C) -= dx;
            W_d1fb(a, 0x34) -= dz;
        } else {
            W_d1fb(a, 0x2C) += dx;
            W_d1fb(a, 0x34) += dz;
        }
        if (--H_f12c(a, 0x40) <= 0) {
            a[7]++;
        }
        break;
    case 3:
        f_SetTownCreatureAnimation(a, 0x24, 8);
        H_f12c(a, 0x40) = 0x10;
        a[7]++;
    case 4:
        if (--H_f12c(a, 0x40) <= 0) {
            H_f12c(a, 0x40) = 0x10;
            a[7]++;
            HU(q, 2) |= 4;
        }
        break;
    case 5:
        H_f12c(a, 0x56) += 0x80;
        if (H_f12c(a, 0x40)-- <= 0) {
            a[7] = 1;
            HU(q, 2) ^= 1;
            H_f12c(a, 0x56) = 0;
            HU(q, 2) &= 0xFFFB;
        }
        break;
    }
    f_UpdateTownCreatureTerrainContact(a);
    H_f12c(a, 0x32) += 0x14;
}

/* Runs special town-creature variant 0x80. It follows the linked anchor actor, mirrors state from its
 * controller, and enables the attached model part when the controller reaches one of the accepted phases. */
void f_UpdateLinkedTownCreatureActor(u8 *a)
{
    u8 *e = *(u8 **)(a + 0x10);
    u8 *f = *(u8 **)(a + 0x14);
    u8 *p = a + 0x60;
    u8 k;

    switch (a[7]) {
    case 0:
        f_UpdateTownCreatureTerrainContact(a);
    case 1:
        f_SetTownCreatureAnimation(a, 0x1C, 0);
        a[7] = 2;
        U(p, 2) |= 1;
        H_f12c(a, 0x56) = 0x800;
    case 2:
        H_f12c(a, 0x2E) = U(f, 0x2C) + 0x28;
        H_f12c(a, 0x32) = U(f, 0x30) - 0xCD;
        H_f12c(a, 0x36) = U(f, 0x34);
        H_f12c(a, 0x58) = 0;
        if (H_f12c(e, 0x7A) == 2 || H_f12c(e, 0x7A) == 6) {
            a[0x2B] = 0;
            W_d1fb(a, 4) = 2;
        if (!(a[0x1B] & 0x40)) {
                f_SpawnLinkedActorSpriteRingEffect(a, W_d1fb(a, 0xC4), -0x64, 0);
                *(volatile u8 *)(a + 0x1B) |= 0x40;
                *(volatile u8 *)a = 7;
            }
        } else {
            if (H_f12c(e, 0x6C) != 2) {
                break;
            }
            k = e[0x5E];
            if ((u8)(k - 2) >= 2) {
                break;
            }
            if (k == 2) {
                a[0x2B] = 0x80;
            } else {
                a[0x2B] = 0;
            }
            W_d1fb(a, 4) = 2;
        if (!(a[0x1B] & 0x40)) {
                f_SpawnLinkedActorSpriteRingEffect(a, W_d1fb(a, 0xC4), -0x64, 0);
                *(volatile u8 *)(a + 0x1B) |= 0x40;
                *(volatile u8 *)a = 7;
            }
        }
        break;
    }
}

/* Classifies A00 into one of three town-creature ownership regions. Areas 0..3 and 7 split on position
 * component +0x0A at 0x125B; areas 4..11 map to region 1 and later areas map to region 2. */
s32 f_ClassifyTownCreatureWorldRegion(s32 k, u8 *b) {
    if (k < 4) {
        return M2C_FIELD(b, s16 *, 0xA) >= 0x125C;
    }
    if (k == 7) {
        return M2C_FIELD(b, s16 *, 0xA) >= 0x125C;
    }
    if ((u32)(k - 4) < 8) {
        return 1;
    }
    return 2;
}

typedef struct { u8 pad[6]; u8 b6, b7; } TC8;
extern TC8 D_8014BF04_TC8Array[];
void func_80145CD0(u8 *a, s32 i)
{
    u8 *m = g_FileTableEntry22;
    u8 *k = D_8014BF58;
    TC8 *b = D_8014BF04_TC8Array;
    TC8 *t = &b[i];
    s32 *o = (s32 *)(m + 4);
    u8 *e;

    W_d1fb(P(a, 0xC4), 0x40) = (s32)(m + o[k[t->b6 & 0xF]]);
    W_d1fb(P(a, 0xE4), 0x40) = (s32)(m + o[D_8014BF54[t->b7 & 0xF]]);
    e = a + 0x60;
    if (t->b7 & 0x80) {
        W_d1fb(P(a, 0xFC), 0x40) = (s32)(m + o[0x16]);
    } else {
        W_d1fb(P(a, 0xFC), 0x40) = (s32)(m + o[0xF]);
    }
    if (D_8014BF04_TC8Array[i].b7 & 0x10) {
        U(e, 2) |= 8;
    } else {
        U(e, 2) &= ~8;
    }
}

extern s8 g_TombaX_s8Array[];
extern s8 g_TombaZ_s8Array[];
/* Returns whether the angle from the creature to Tomba lies outside the supplied facing angle's centered
 * 0x800-unit arc. */
s32 f_IsTombaOutsideTownCreatureFacingArc(s32 arg0, s32 arg1) {
    return (u32) (((arg1 - f_CalculateYawFromPositionToPoint(arg0 + 0x2C, *((s16 *)g_TombaX_s8Array), *((s16 *)g_TombaZ_s8Array))) + 0x400) & 0xFFF) >= 0x801U;
}

/* Classifies which side of the creature's current facing arc contains Tomba, stores the result in effect-id
 * bit 0, and returns that side. */
s32 f_UpdateTownCreatureFacingSideToTomba(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = M2C_FIELD(a, u16 *, 0x60);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (r) {
        M2C_FIELD(q, u16 *, 2) |= 1;
    } else {
        M2C_FIELD(q, u16 *, 2) &= 0xFFFE;
    }
    return r;
}

/* Compares Tomba's current side of the creature's facing arc with effect-id bit 0 and reports whether the
 * creature must turn to face Tomba. */
s32 f_ShouldTownCreatureTurnTowardTomba(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = M2C_FIELD(a, u16 *, 0x60);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (M2C_FIELD(q, u16 *, 2) & 1) {
        if (!r) return 1;
    } else {
        if (r) return 1;
    }
    return 0;
}

extern s8 g_TombaX_s8Array[];
extern s8 g_TombaZ_s8Array[];
/* Invokes the shared planar-distance helper for the creature and Tomba. The numerical return is discarded, so
 * this wrapper likely exists for the helper's shared scratch-state side effects. */
void f_MeasureTownCreatureDistanceToTomba(void *arg0) {
    s16 temp_a2;

    temp_a2 = M2C_FIELD(arg0, s16 *, 0x2E);
    f_ApproximateVectorLength2D(temp_a2 - *((s16 *)g_TombaX_s8Array), M2C_FIELD(arg0, s16 *, 0x36) - *((s16 *)g_TombaZ_s8Array), temp_a2);
}

/* Rate-limits generic effect type 8 at the creature's recorded surface-contact height. Contact classes 1 and
 * qualifying class 2 emit the effect, then the packed contact state is cleared. */
void f_EmitTownCreatureSurfaceContactEffect(u8 *a0) {
    u8 *a = a0;
    s16 v[6];
    u8 *p = a + 0x60;
    s32 k;

    if (D_8014BF5E-- < 0) {
        k = (U(p, 8) >> 8) & 0xF;
        if (k == 1 || (k == 2 && H_f12c(a, 0x4E) > 0x500)) {
            if (p || k) {
                v[1] = U(a, 0x2E);
                v[3] = U(p, 0xA);
                v[5] = U(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                D_8014BF5E = 10;
            } else {
                v[1] = U(a, 0x2E);
                v[3] = U(p, 0xA);
                v[5] = U(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                D_8014BF5E = 10;
            }
        }
        U(p, 8) = 0;
    }
}

/* Returns town-creature proximity band 2, 1, or 0 for planar distances below 600, 1101, or 1601 units, and -1
 * while reactions are suppressed or Tomba is outside all bands. */
s32 f_GetTownCreatureProximityBand(u8 *a) {
    s16 d = f_ApproximateVectorLength2D(M2C_FIELD(a, s16 *, 0x2E) - g_TombaX, M2C_FIELD(a, s16 *, 0x36) - g_TombaZ);

    if ((g_Tomba_appearanceFlags & 0x8200) || d > 0x640) {
        return -1;
    }
    if (d >= 0x44D) {
        return 0;
    }
    if (d >= 0x259) {
        return 1;
    }
    return 2;
}

/* Runs the common town-creature knockback/bounce helper and holds the model pitch field at zero until the
 * helper reaches phase 3. */
s16 f_UpdateTownCreatureKnockbackWithPitchGate(void *arg0) {
    s16 temp_v0;

    temp_v0 = ((s32 (*)())f_UpdateTownCreatureKnockbackBounce)();
    if ((u8) M2C_FIELD(arg0, u8 *, 7) < 3U) {
        M2C_FIELD(arg0, s16 *, 0x58) = 0;
    }
    return temp_v0;
}

/* Plays turnaround animation 0x1A, waits for its frame marker, toggles the facing bit and yaw by 0x800, then
 * waits twenty frames before reporting completion. */
s32 f_UpdateTownCreatureTurnaround(u8 *a) {
    s32 r = 0;
    u8 *q = a + 0x60;

    switch (a[7]) {
    case 0:
        M2C_FIELD(q, u16 *, 2) &= ~4;
        f_SetTownCreatureAnimation(a, 0x1A, 8);
        M2C_FIELD(a, s16 *, 0x4E) = 0;
        a[7] = 1;
    case 1:
        if (M2C_FIELD(M2C_FIELD(a, u8 **, 0x38), u16 *, 4) != 0) {
            M2C_FIELD(q, u16 *, 2) ^= 1;
            M2C_FIELD(a, s16 *, 0x56) += 0x800;
            f_SetTownCreatureAnimation(a, 7, 0);
            a[7] = 2;
        }
        break;
    default:
        if (a[7] >= 0x14) {
            r = 1;
        } else {
            a[7]++;
        }
        break;
    }
    M2C_FIELD(a, s16 *, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return r;
}

/* Initializes a supplied reaction animation and countdown, raises the creature by 0x10 units per update while
 * refreshing terrain contact, and reports completion as the countdown reaches one. */
s32 f_UpdateTownCreatureRisingReaction(u8 *a, s32 b, u8 c) {
    u16 *f = (u16 *)(a + 0x60);
    s32 r = 0;

    if (a[7] == 0) {
        f[1] &= 0xFFFB;
        f_SetTownCreatureAnimation(a, (s16)b, 8);
        a[7] = c;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
    }
    if (a[7] < 2) {
        r = 1;
    } else {
        a[7]--;
    }
    M2C_FIELD(a, s16 *, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return r;
}

/* Measures three-dimensional distance from the supplied position to Tomba and returns whether it is strictly
 * below the requested radius. */
s32 f_IsTombaWithinTownCreatureRadius(s16 *v, u32 r) {
    return (u32)f_ApproximateVectorLength3D(g_TombaX - v[0], g_TombaY - v[1], g_TombaZ - v[2]) < r;
}

/* Allocates a generic class-3 town-creature actor, installs f_HandleTownCreatureActor, stores its variant and
 * owner link, and returns the new actor or null. */
u8 *f_SpawnTownCreatureActor(s32 a, s32 b) {
    u8 *p = f_AllocateActor(0, 3, 2, 3);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_HandleTownCreatureActor;
        p[0x3] = b;
        M2C_FIELD(p, s32 *, 0x10) = 0;
        M2C_FIELD(p, s32 *, 0x14) = a;
    }
    return p;
}

/* Allocates the unique town-creature variant 0x80 used by the barrel seesaw controller, stores its controller
 * and anchor links, and installs f_HandleTownCreatureActor. */
u8 *f_SpawnLinkedTownCreatureActor(u8 *a, void *b) {
    u8 *g = g_SceneState_u8Array;
    u8 *p;

    if (g[0x1B] & 0x80) {
        return NULL;
    }
    p = f_AllocateActor(a, 3, 2, 3);
    if (p != NULL) {
        g[0x1B] |= 0x80;
        p[3] = 0x80;
        M2C_FIELD(p, u8 **, 0x10) = a;
        M2C_FIELD(p, void **, 0x14) = b;
        M2C_FIELD(p, void **, 0x1C) = f_HandleTownCreatureActor;
    }
    return p;
}

extern u8 D_800BF823;
/* Lifecycle callback for the town-creature spawner. Initialization clears the five-slot occupancy bitfield;
 * active state updates the spawner outside cutscenes, and terminal states retire the actor. */
void f_HandleTownCreatureSpawnerActor(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        D_800BF823 = 0;
        break;
    case 1:
        if (g_ScriptedInteractionMode == 0) {
            f_UpdateTownCreatureSpawner(a);
        }
        break;
    case 2:
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

/* Draws an alternate packed model batch whose header stores GT3 count in the low halfword and GT4 count in
 * the high halfword. */
void f_DrawOverlayModelPrimitiveBatches(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    f_DrawOverlayGt4Batch(f_DrawOverlayGt3Batch(p, b, lo), b, packed >> 16);
}

typedef struct { u16 a, b; } Range;
extern Range D_8014C214[];
extern Range D_8014C22C[];
extern Range D_8014C2A8[];
extern Range D_8014C2AC[];
extern Range D_8014C330[];
extern Range D_8014C398[];
extern Range D_8014C454[];
extern Range D_8014C478[];
extern Range D_8014C480[];
extern Range D_8014C4AC[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Selects one of ten overlay model frame-range tables, resolves the requested frame's pair of 0x20-byte
 * workspace indices, and calls the shared model-range update helper with the table's part count. */
void f_ApplyOverlayModelFrameRange(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8014C214;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_8014C22C;
        n = 0x16;
        base = 0;
        break;
    case 2:
        t = D_8014C2A8;
        n = 0x15;
        base = 0;
        break;
    case 3:
        t = D_8014C2AC;
        n = 0x10;
        base = 0;
        break;
    case 4:
        t = D_8014C330;
        n = 0x1D;
        base = 0;
        break;
    case 5:
        t = D_8014C398;
        n = 0x5;
        base = 0;
        break;
    case 6:
        t = D_8014C454;
        n = 0x18;
        base = 0;
        break;
    case 7:
        t = D_8014C478;
        n = 0x4;
        base = 0;
        break;
    case 8:
        t = D_8014C480;
        n = 0x1A;
        base = 0;
        break;
    case 9:
        t = D_8014C4AC;
        n = 0x9;
        base = 0;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a00/nonmatchings/a00", f_DrawOverlayGt3Batch);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a00/nonmatchings/a00", f_DrawOverlayGt4Batch);
