/* BIN/A00.BIN: Town of the Fishermen (the first area). An area overlay: its actors, its terrain and drawing
 * rules, and its scenes. Only one area is in memory at a time, so the same address holds other code in another
 * area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s16 g_WaterHeight;
extern u16 g_FrameCounter_u16;
#define SP19E g_WaterHeight

/* Updates Tomba's vertical motion around the A00 water surface, including entry rise/fall phases, buoyancy
 * oscillation, waterline clamping, area-specific splash effects, and the above-water flag at +0x148. */

void f_UpdateA00TombaWaterSurfaceMotion(Tomba *tomba, s32 mode) {
    s16 v[6];
    s16 dy;
    s16 t;

    if (tomba->airState & 1) {
        return;
    }
    dy = -0x14;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        dy = -0xA;
    }
    /* SP19E = the height of the water. */
    switch (tomba->subStep) {
    case 0: /* falls in: the faster he came, the deeper */
        f_ApplyTombaStatusCommand(tomba, 2);
        t = AS_U16(tomba->velY) - 0x3200;
        if (t < 0) {
            tomba->unk50 = 0x1400;
        } else {
            if (t > 0xC00) {
                t = 0xC00;
            }
            tomba->unk50 = t / 2 + 0x1400;
        }
        tomba->subStep++;
    case 1: /* sinks and slows down */
        POS_Y(tomba) += tomba->unk50 << 8;
        if ((s16)(tomba->unk50 -= 0x180) <= 0) {
            tomba->subStep++;
        }
        break;
    case 2: /* bubbles; each area has its own effect */
        if (g_GameState.area == 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x10E, POS(tomba), -0xA);
        } else if (g_GameState.area == 6) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x70E, POS(tomba), -0xA);
        } else if (g_GameState.area == 0xE) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0xF0D, POS(tomba), -0xA);
        }
        tomba->subStep++;
    case 3: /* comes up; at the surface, a splash */
    case 4:
        POS_Y(tomba) -= tomba->unk50 << 8;
        if (tomba->subStep == 3) {
            tomba->unk50 += 0x180;
        } else {
            tomba->unk50 += 0x80;
        }
        if (tomba->unk50 >= 0x1000) {
            tomba->unk50 = 0x1000;
        }
        if (SP19E + dy >= tomba->y) {
            tomba->y = SP19E;
            if (g_GameState.area == 0) {
                f_SpawnTransientEffectAtFixedPosition(0x10D, POS(tomba), -0xA);
            } else if (g_GameState.area == 6) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, POS(tomba), -0xA);
            } else if (g_GameState.area == 0xE) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, POS(tomba), -0xA);
            }
            tomba->y += dy;
            if (tomba->supportState == 0 && !(tomba->directionInput & 2)) {
                tomba->subStep = 6;
            } else {
                tomba->subStep = 5;
            }
            tomba->unk50 = 0;
        }
        break;
    case 5: /* bobs down */
        POS_Y(tomba) += tomba->unk50 << 8;
        if ((s16)(tomba->unk50 += 0x80) >= 0x600) {
            tomba->unk50 = 0;
            tomba->subStep--;
        }
        break;
    case 6: /* swims along the surface */
        if (SP19E + dy < tomba->y) {
            POS_Y(tomba) -= tomba->unk50 << 8;
            if ((s16)(tomba->unk50 += 0x100) >= 0x1000) {
                tomba->unk50 = 0x1000;
            }
            if (SP19E + dy >= tomba->y) {
                tomba->y = SP19E;
                if (g_GameState.area == 0) {
                    f_SpawnTransientEffectAtFixedPosition(0x10D, POS(tomba), -0xA);
                } else if (g_GameState.area == 6) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, POS(tomba), -0xA);
                } else if (g_GameState.area == 0xE) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, POS(tomba), -0xA);
                }
                tomba->unk50 = 0;
                tomba->y += dy;
            }
        } else if (tomba->supportState != 0 || (tomba->directionInput & 2)) {
            tomba->subStep = 5;
        }
        if (mode != 0) {
            mode = 7;
        } else {
            mode = 3;
        }
        /* Ripples behind him. */
        if (!(g_FrameCounter_u16 & mode)) {
            v[1] = AS_U16(tomba->x) + ((rcos(tomba->rotY + 0x800) * 100) >> 12);
            v[3] = SP19E + 0x1E;
            v[5] = AS_U16(tomba->z) - ((rsin(tomba->rotY + 0x800) * 100) >> 12);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        break;
    }
    /* Is he all under water? */
    if (SP19E + tomba->bodyHeight / 2 < tomba->y) {
        tomba->unk148 = 1;
    } else {
        tomba->unk148 = 0;
    }
}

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
    case 0: /* start */
        a[0x16A] = 0;
        S16_AT(a, 0x50) = 0;
        a[0x17B] = 1;
        S16_AT(a, 0x58) = 0;
        a[0x145] = 0;
        f_ClearTombaInteractionState(a);
        a[0x181] = 1;
        a[0x146] = 0;
        a[7] = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDC, 4);
    case 1: /* still, or in one direction only by the current */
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
        S16_AT(a, 0x16C) = 0;
        S16_AT(a, 0x6A) = 0;
        /* The ground below him, for whoever asks. */
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
        }
        break;
    case 2: /* swimming; a dash gives a stroke */
        f_ReadTombaDirectionalInput(a, 1);
        if (a[0x14A] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            a[6]--;
            f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        } else {
            f_SetTombaAnimationIfChanged(a, 0xDB, 6);
            if (g_ButtonsPressedThisFrame & g_DashButton) {
                S16_AT(a, 0x40) = 8;
                S16_AT(a, 0x42) = 1;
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
        S16_AT(a, 0x16C) = 0;
        S16_AT(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 15) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    case 3: /* stroke: each press within 8 frames makes him faster */
        f_AdvanceActorSkeletalAnimation(a);
        f_ReadTombaDirectionalInput(a, 1);
        if (a[0x14A] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            a[6] = 1;
            f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        } else {
            if (g_ButtonsPressedThisFrame & g_DashButton) {
                S16_AT(a, 0x40) = 8;
                S16_AT(a, 0x42)++;
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], S16_AT(a, 0x42));
            } else {
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
            }
            if (--S16_AT(a, 0x40) == 0) {
                a[6]--;
            }
        }
        f_UpdateA00TombaWaterSurfaceMotion(a, 1);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_ProcessTombaActionAndJumpInput(a);
        S16_AT(a, 0x16C) = 0;
        S16_AT(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    }
}

extern u8 g_GameState_u8Array_2[];
extern u8 g_SceneState_u8Array[];
extern u8 g_CameraState_mode;
extern s32 D_1F800184;
extern u8 *g_CurrentCooperativeWorker;
extern u8 D_1F80019C;
void f_LoadAreaExtraDataTask(void);
/* Runs Tomba's weaponless-interior entry sequence. It selects the entry animation, records transition
 * direction/interior, prepares camera and player state, and starts the fade callback at 0x8010C748. */
void f_UpdateTombaInteriorEntry(Tomba *tomba)
{
    u8 *g;
    u8 k;
    s32 m;
    u8 *p;

    f_SpawnTombaMovementHintController(tomba);
    if (g_GameState_u8Array_2[0x2C] == 2) {
        tomba->active = 0;
        tomba->state = 5;
        f_SetTombaAnimationIfChanged(tomba, 0xA7, 0);
        return;
    }
    tomba->active = 1;
    f_UpdateTombaMovementOrientation(tomba);
    tomba->targetYaw = 0;
    tomba->rotZ = 0;
    f_ResetTombaControlState(tomba);
    f_ApplyTombaFacingYaw(tomba);
    f_SetTombaAnimationIfChanged(tomba, 2, 0);
    f_SpawnLinkedActorShadow(tomba);
    g = g_SceneState_u8Array;
    if (g[0xE] != 0 && (k = g[0xF]) == 2) {
        g[0x17] = tomba->facing << 4;
        tomba->subState = 0x24;
        tomba->step = 0;
        g_CameraState_mode = 0x80;
        D_1F800184 = 0;
        p = g_CurrentCooperativeWorker;
        m = 3;
        D_1F80019C = m;
        S16_AT(p, 0x4C) = m;
        S16_AT(p, 0x4E) = 1;
        g[0x10] = k;
        f_StopVoicePlayback(p);
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1C, 0, 3);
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

    temp_s2 = VOIDP_AT(arg0, 0x10);
    U16_AT(arg0, 0x32) = (u16) (U16_AT(temp_s2, 0x30) + ((s32) (rcos(S16_AT(temp_s2, 0xC)) * S16_AT(arg0, 0x156)) >> 0xC));
    U16_AT(arg0, 0x32) = (u16) (U16_AT(arg0, 0x32) + ((s32) (rcos(S16_AT(arg0, 0x58)) * S16_AT(arg0, 0x64)) >> 0xC));
    temp_s0 = (s32) (rsin(S16_AT(temp_s2, 0xC)) * S16_AT(arg0, 0x156)) >> 0xC;
    temp_s3 = (s32) (rsin(S16_AT(arg1, 0x56)) * (s16) temp_s0) >> 0xC;
    U16_AT(arg0, 0x2E) = (u16) (U16_AT(temp_s2, 0x2C) - ((s32) (rcos(S16_AT(arg1, 0x56)) * (s16) temp_s0) >> 0xC));
    U16_AT(arg0, 0x36) = (u16) (U16_AT(temp_s2, 0x34) + temp_s3);
    temp_s0_2 = (s32) (rsin(S16_AT(arg0, 0x58)) * S16_AT(arg0, 0x64)) >> 0xC;
    temp_s2_2 = (s32) (rsin(S16_AT(arg0, 0x56)) * (s16) temp_s0_2) >> 0xC;
    temp_lo = rcos(S16_AT(arg0, 0x56)) * (s16) temp_s0_2;
    U16_AT(arg0, 0x36) = (u16) (U16_AT(arg0, 0x36) + temp_s2_2);
    U16_AT(arg0, 0x2E) = (u16) (U16_AT(arg0, 0x2E) - (temp_lo >> 0xC));
}

extern u16 g_ButtonsHeld;
/* Area-0 vertical-climb state handler. Up/down input selects animations 0x41/0x43 around idle 0x40, advances
 * along the climbable contact, and detaches into the common airborne state when the movement probe exits the
 * surface. */
void f_UpdateA00TombaVerticalClimb(Tomba *tomba) {
    s32 k;

    switch (tomba->step) {
    case 0:
        f_ResetTombaControlState(tomba);
        f_SetTombaAnimationIfChanged(tomba, 0x40, 0);
        tomba->subStep = 0;
        tomba->step++;
    case 1:
        if (g_ButtonsHeld & PAD_UP) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(0x97, 0, -0x1E);
            }
            k = 0;
            f_SetTombaAnimationIfChanged(tomba, 0x41, 0);
            f_AdvanceActorSkeletalAnimation(tomba);
        } else if (g_ButtonsHeld & PAD_DOWN) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(0x97, 0, -0x1E);
            }
            k = 1;
            f_SetTombaAnimationIfChanged(tomba, 0x43, 0);
            f_AdvanceActorSkeletalAnimation(tomba);
        } else {
            f_AdvanceActorSkeletalAnimation(tomba);
            f_SetTombaAnimationIfChanged(tomba, 0x40, 4);
            k = 2;
        }
        if (f_UpdateTombaVerticalClimbTraversal(tomba, k) != 0 && f_IsJumpButtonPressed() != 0) {
            tomba->subState = 4;
            tomba->step = 2;
            tomba->supportKind = 0;
            AS_S32(tomba->supportTarget) = 0;
            tomba->subStep = 0;
            tomba->rotZ = 0;
            tomba->timer = 8;
            f_PlaySoundEffect(0x1D, 0, 0);
            f_ReadTombaDirectionalInput(tomba, 0);
            tomba->moveSide = (tomba->directionInput & 1) + 2;
            f_SetTombaAnimationIfChanged(tomba, 0x14, 0);
        }
        break;
    }
}

#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern u8 D_800A4708[];
s32 f_ResolveTombaOrientedPlatformContact();
/* Moves Tomba along the currently attached rotating support using a mode-indexed speed, support orientation,
 * and stored offsets. It revalidates oriented-platform contact and returns nonzero while attachment remains
 * valid. */
s32 f_MoveTombaAlongA00RotatingSupport(Tomba *tomba, s32 n)
{
    u8 *p;
    u8 *q;
    u32 ang;
    s16 dy;
    s16 t;

    p = (u8 *)AS_S32(tomba->supportTarget);
    q = (u8 *)AS_S32(tomba->linked);
    do {
        if (tomba->dashing) {
            n += 3;
        }
        tomba->speed = -((s8)D_800A4708[n] << 8);
    } while (0);
    ang = U16_AT(q, 0xC);
    if (ang > 0x800) {
        tomba->targetYaw = (ang + 0x400) & 0xFFF;
        if (tomba->facing == 0) {
            ang = (ang + 0x400) & 0xFFF;
        } else {
            ang = (ang - 0x400) & 0xFFF;
        }
    } else {
        tomba->targetYaw = (ang - 0x400) & 0xFFF;
        if (tomba->facing == 1) {
            ang = (ang + 0x400) & 0xFFF;
        } else {
            ang = (ang - 0x400) & 0xFFF;
        }
        tomba->speed = -tomba->speed;
    }
    f_ApplyTombaMirroredTargetYaw(tomba);
    tomba->z += (rcos((s16)ang) << 5) >> 12;
    POS_Z(tomba) += tomba->velZ * tomba->speed;
    POS_Y(tomba) += tomba->velY * tomba->speed;
    dy = tomba->y - U16_AT(q, 0x30);
    t = (rsin(S16_AT(q, 0xC)) * (S16_AT(p, 0x80) - 100)) >> 12;
    if (t > 0) {
        t = -t;
    }
    if (dy < 0 && t >= dy) {
        tomba->y = U16_AT(q, 0x30) + t;
    }
    f_UpdateTombaForwardContactProbe(tomba);
    if (!f_ResolveTombaOrientedPlatformContact(tomba, p, q)) {
        tomba->supportKind = 0;
        AS_S32(tomba->supportTarget) = 0;
        tomba->speed = 0;
        tomba->y += 0x10;
        f_DetachTombaFromSupport(tomba, 0);
        return 0;
    }
    tomba->z = U16_AT(q, 0x34) + tomba->supportDistance;
    tomba->y = U16_AT(q, 0x30) + tomba->supportOffsetY;
    return 1;
}

/* Updates Tomba's actor-relative transform for an A00 category-4, collision-subtype-5 support. It maintains
 * contact ownership and returns the pressed detach/jump input mask when applicable. */
s32 f_UpdateTombaOnA00Type5Support(Tomba *tomba, u8 *b)
{
    u8 *q;
    s16 t;
    s32 u;
    s32 x;

    q = (u8 *)AS_S32(tomba->linked);
    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(tomba, 1);
    f_AdvanceActorSkeletalAnimation(tomba);
    if (tomba->supportInput == 0 && (g_ButtonsHeld & (*(u16 *)0x1F800172 | 0x50))) {
        tomba->x = U16_AT(q, 0x2C) + AS_U16(tomba->supportDistance);
        S16_AT(tomba, 0x32) = AS_U16(tomba->unk64) + (U16_AT(q, 0x30) + AS_U16(tomba->supportOffsetY));
        return g_ButtonsHeld;
    }
    tomba->x = U16_AT(q, 0x2C) + AS_U16(tomba->supportDistance) + 0x28;
    t = (rsin(tomba->rotZ) * tomba->unk64) >> 12;
    u = (rsin(tomba->rotY) * t) >> 12;
    x = rcos(tomba->rotY) * t;
    tomba->z += u;
    tomba->x -= x >> 12;
    S16_AT(tomba, 0x32) = ((rsin(S16_AT(q, 0xC)) * tomba->supportDistance) >> 12) + (U16_AT(q, 0x30) + AS_U16(tomba->supportOffsetY));
    S16_AT(tomba, 0x32) += (rcos(tomba->rotZ) * tomba->unk64) >> 12;
    return 0;
}

extern u8 g_FileTable_u8Array[];
extern u8 D_8001B7B0[];
extern u8 g_UsingItem;
extern u8 D_8014AABC_u8Array[];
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
void f_UpdateTombaOnA00RotatedSupport(Tomba *tomba, u8 *b)
{
    u8 *p = tomba->linked;
    s32 t, u, s;
    s16 r;
    s16 x;
    s16 z;

    t = (rcos(S16_AT(p, 0xC)) * tomba->supportOffsetY) >> 12;
    u = rsin(S16_AT(p, 0xC)) * tomba->supportDistance;
    tomba->y = t + (S16_AT(p, 0x30) + (-u >> 12));
    r = (rcos(S16_AT(p, 0xC) + 0x400) * tomba->supportOffsetY) >> 12;
    s = (rcos(S16_AT(p, 0xA)) * r) >> 12;
    u = rsin(S16_AT(p, 0xA)) * r;
    x = S16_AT(p, 0x2C) - (u >> 12);
    z = S16_AT(p, 0x34) + s;
    r = (rcos(S16_AT(p, 0xC)) * tomba->supportDistance) >> 12;
    u = rsin(S16_AT(b, 0x56)) * r;
    tomba->x = x;
    tomba->z = z + (u >> 12);
    r = (rsin(tomba->rotZ) * tomba->unk64) >> 12;
    z = (rsin(tomba->rotY) * r) >> 12;
    u = rcos(tomba->rotY) * r;
    tomba->z += z;
    tomba->x -= u >> 12;
    tomba->y += (rcos(tomba->rotZ) * tomba->unk64) >> 12;
}

/* Area-0 support-attachment dispatcher used by the resident attached-player state. It handles category-4
 * collision subtypes 5 and 8, maintains actor contact flags and transforms, and returns the detach input
 * mask. */
s32 f_UpdateA00TombaSupportAttachment(Tomba *tomba) {
    u8 temp_v1;
    void *temp_s1;

    temp_s1 = tomba->supportTarget;
    if (U8_AT(temp_s1, 0xC) == 4) {
        temp_v1 = U8_AT(temp_s1, 2);
        if (temp_v1 == 5) {
            return f_UpdateTombaOnA00Type5Support(tomba, (s32) temp_s1);
        }
        if (temp_v1 == 8) {
            S8_AT(temp_s1, 0x29) = 1;
            S16_AT(temp_s1, 0x60) = (s16) -(s16) tomba->supportDistance;
            f_UpdateTombaSupportSwingMotion(tomba, 1);
            f_AdvanceActorSkeletalAnimation(tomba);
            if ((tomba->supportInput == 0) && (g_ButtonsHeld & (*(u16 *)0x1F800172 | 0x50))) {
                tomba->rotZ = 0;
                f_UpdateTombaOnA00RotatedSupport(tomba, (s32) temp_s1);
                return (s32) g_ButtonsHeld;
            }
            f_UpdateTombaOnA00RotatedSupport(tomba, (s32) temp_s1);
            if (f_ClassifyActorTerrainAlongFacing(tomba, 0, tomba->bodyHeight) != 0) {
                tomba->onGround = 1;
                tomba->groundFlags = (u16) *(u16 *)0x1F8001A6;
                f_ApplyTerrainProfileOrientationToActor(tomba);
                tomba->targetYaw = (u16) *(u16 *)0x1F8001A2;
                S8_AT(temp_s1, 0x29) = 0;
                tomba->supportKind = 0;
                AS_VOIDP(tomba->supportTarget) = NULL;
                f_ResetTombaControlState(tomba);
                tomba->subState = 0;
                tomba->step = 0;
                tomba->subStep = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 4);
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
    } else if (S16_AT(a, 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

/* State machine for Tomba clinging to orientation-0 area-0 supports. It owns idle variants, vertical
 * movement, camera-relative side release, and actor-relative positioning. */
void f_UpdateA00TombaClingOrientation0(u8 *a, u8 *b, s32 f) {
    u8 *p;
    s16 ang;

    /* b = what he clings to. f: only keep him in place. */
    a[0x160] = 0;
    if (f == 0) {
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
            f_UpdateA00TombaClingOrientation0Input(a, b);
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
            f_UpdateA00TombaClingOrientation0Input(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5: /* climbing up or down */
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ButtonsHeld & PAD_UP) {
                if (!(g_FrameCounter_u16 & 3)) {
                    f_PlaySoundEffect(0x27, -5, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x34, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 0);
            } else if (g_ButtonsHeld & PAD_DOWN) {
                if (!(g_FrameCounter_u16 & 3)) {
                    f_PlaySoundEffect(0x27, -3, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 1);
            } else {
                a[7] = 3;
                S16_AT(a, 0x42) = 8;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                S16_AT(a, 0x40) = 0x5A;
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
                }
            } else {
                S16_AT(a, 0x40) = 0x5A;
                S16_AT(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xA9, 0);
            }
            break;
        }
    }
    p = *(u8 **)(a + 0x10);
    /* Follow the support. */
    if (*(s32 *)(a + 0x158) != 0) {
        ang = S16_AT(a, 0x56) + 0x800;
        S16_AT(a, 0x2E) = S16_AT(p, 0x2C) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
        S16_AT(a, 0x36) = S16_AT(p, 0x34) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
    }
    S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
}

/* Input and idle-transition helper for cling orientation 1. It handles camera-relative side release and turn
 * animation 0xAA. */
void f_UpdateA00TombaClingOrientation1Input(u8 *a, u8 *b) {
    if (++S16_AT(a, 0x42) >= 6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            S16_AT(a, 0x154) = 0;
            S16_AT(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x38, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            S16_AT(a, 0x154) = 0;
            S16_AT(a, 0x42) = 0;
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
    } else if (S16_AT(a, 0x42) >= 0x97) {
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
            S16_AT(a, 0x42) = 0;
            f_SetTombaAnimationIfChanged(a, 0x31, 4);
            S16_AT(a, 0x40) = 0x5A;
            a[7]++;
        case 3:
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x5A;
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
            if (--S16_AT(a, 0x40) == 0) {
                a[7]--;
                if (S16_AT(a, 0x42) < 8) {
                    S16_AT(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                S16_AT(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            f_UpdateA00TombaClingOrientation1Input(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                a[7] = 3;
                if (S16_AT(a, 0x42) < 8) {
                    S16_AT(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                S16_AT(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            f_UpdateA00TombaClingOrientation1Input(a, b);
            break;
        case 6:
            if (g_ButtonsHeld & (PAD_RIGHT | PAD_LEFT)) {
                if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                    a[7] = 0;
                    S16_AT(a, 0x154) = 0;
                    S16_AT(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x38, 0);
                } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                    a[7] = 0;
                    S16_AT(a, 0x154) = 0;
                    S16_AT(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x38, 0);
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                }
            } else {
                S16_AT(a, 0x40) = 0x5A;
                S16_AT(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xAB, 0);
            }
            break;
        }
    }
    p = *(u8 **)(a + 0x10);
    if (*(s32 *)(a + 0x158) != 0) {
        ang = S16_AT(a, 0x56) + 0x800;
        S16_AT(a, 0x2E) = S16_AT(p, 0x2C) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
        S16_AT(a, 0x36) = S16_AT(p, 0x34) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
    }
    S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
}

/* f_UpdateA00TombaSimpleActorCling, inlined */
static inline void inl_8010C9F8(Tomba *tomba, u8 *b, s32 f) {
    s16 ang;

    tomba->unk160 = 0;
    if (f == 0) {
        f_SetTombaAnimationIfChanged(tomba, 0x29, 4);
    }
    tomba->subStep = 0;
    f_AdvanceActorSkeletalAnimation(tomba);
    ang = tomba->rotY + 0x800;
    tomba->x = S16_AT(b, 0x2E) + ((rcos(ang) * tomba->supportDistance) >> 12);
    tomba->z = S16_AT(b, 0x36) - ((rsin(ang) * tomba->supportDistance) >> 12);
    tomba->y = S16_AT(b, 0x32) + tomba->supportOffsetY;
    if (b[0x5E] == 2) {
        AS_S32(tomba->supportTarget) = 0;
        tomba->supportKind = 0;
        tomba->timer = 8;
        f_DetachTombaFromSupport(tomba, 0);
    }
}
/* Area-0 cling dispatcher selected by the resident player support-state router. Category-4 collision subtypes
 * 0/1 select the two orientation state machines; category-5 subtype 2 uses the simple actor-relative cling
 * path. */
void f_UpdateA00TombaClingAttachment(Tomba *tomba, s32 f) {
    u8 *b = tomba->supportTarget;

    switch (b[0xC]) {
    case 4:
        switch (b[2]) {
        case 0:
            f_UpdateA00TombaClingOrientation1(tomba, b, f);
            break;
        case 1:
            f_UpdateA00TombaClingOrientation0(tomba, b, f);
            break;
        }
        break;
    case 5:
        if (b[2] == 2) {
            inl_8010C9F8(tomba, b, f);
        }
        break;
    }
}

extern u16 g_WaterHeight_u16;
extern s16 g_GroundHeight_s16;
/* Classifies A00 Tomba surface contact from the terrain/material nibble at Tomba+0x6A and emits the
 * corresponding dust, splash, or hard-landing effect at the helper actor position. Returns effect state 0
 * through 4. */
s32 f_ClassifyA00TombaSurfaceContactEffect(Actor *actor, u8 *b) {
    s16 v[8];

    switch ((U16_AT(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v[1] = actor->x;
        v[3] = g_WaterHeight_u16;
        v[5] = actor->z;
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
        if (f_QueryActorTerrainSurface(actor, actor->y) == 0) {
            return 0;
        }
        if (S16_AT(b, 0x32) + S16_AT(b, 0x84) - g_GroundHeight_s16 < 0x15) {
            return 4;
        }
        v[1] = actor->x;
        v[3] = g_GroundHeight_s16;
        v[5] = actor->z;
        f_SpawnTransientEffectAtFixedPosition(0x10D, v, -0xA);
        if ((s16)abs(S16_AT(b, 0x44)) > 0x1000) {
            v[1] = actor->x;
            v[3] = g_GroundHeight_s16;
            v[5] = actor->z;
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        return 3;
    }
    return 0;
}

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
                    S16_AT(a, 0xE) = 10;
                    return;
                }
                w = abs(S16_AT(b, 0x44));
                if (w > 0x3800) {
                    w = 0x3800;
                }
                S16_AT(a, 0xE) = D_80146ED0[w >> 11];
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
        if (--S16_AT(a, 0xE) == 0) {
            goto reset;
        }
        if (a[6] != 0) {
            v = S16_AT(b, 0x44);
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
        if (--S16_AT(a, 0xE) == 0) {
    case 4:
        reset:
            a[5] = 0;
        }
        break;
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void f_LoadAreaExtraDataTask(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

void f_UpdateTombaClimbOnRotatingSupport(Tomba *tomba) {
    s32 k;

    if (g_ButtonsHeld & PAD_UP) {
        k = 0;
        f_SetTombaAnimationIfChanged(tomba, 0x41, 0);
        f_AdvanceActorSkeletalAnimation(tomba);
    } else if (g_ButtonsHeld & PAD_DOWN) {
        k = 1;
        f_SetTombaAnimationIfChanged(tomba, 0x43, 0);
        f_AdvanceActorSkeletalAnimation(tomba);
    } else {
        k = 2;
    }
    if (f_MoveTombaAlongA00RotatingSupport(tomba, k) != 0 && f_IsJumpButtonPressed() != 0) {
        tomba->subState = 4;
        tomba->step = 2;
        tomba->speed = 0;
        tomba->supportKind = 0;
        AS_S32(tomba->supportTarget) = 0;
        tomba->subStep = 0;
        tomba->rotZ = 0;
        tomba->timer = 8;
        f_PlaySoundEffect(0x1D, 0, 0);
        f_ReadTombaDirectionalInput(tomba, 0);
        tomba->moveSide = (tomba->directionInput & 1) + 2;
        f_SetTombaAnimationIfChanged(tomba, 0x14, 0);
    }
}

/* Resident player-state callback for area 0. It delegates the entire state update to
 * f_UpdateA00TombaSwimming. */
void f_HandleA00TombaSwimmingState(void) {
    ((void (*)())f_UpdateA00TombaSwimming)();
}

/* Area-0 airborne-state helper that performs movement setup, updates water-surface motion, then resolves the
 * common terrain and position bookkeeping. Resident jump/fall handlers call it while crossing the waterline. */
void f_UpdateA00TombaAirborneWaterMotion(Tomba *tomba, void *b)
{
    f_AdvanceTombaAlongMovementVector(tomba, 1);
    f_UpdateA00TombaWaterSurfaceMotion(tomba, b);
    f_UpdateTombaMovementOrientation(tomba);
}

extern u16 g_JumpButton;
extern u16 g_GroundPitch;
/* Maintains Tomba on a rotated area-0 support, including actor contact ownership, transform update, collision
 * recovery, and detach input reporting. */
s32 f_UpdateA00TombaRotatedSupportAttachment(Tomba *tomba, u8 *b) {
    b[0x29] = 1;
    S16_AT(b, 0x60) = -tomba->supportDistance;
    f_UpdateTombaSupportSwingMotion(tomba, 1);
    f_AdvanceActorSkeletalAnimation(tomba);
    if (tomba->supportInput == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        tomba->rotZ = 0;
        f_UpdateTombaOnA00RotatedSupport(tomba, b);
        return g_ButtonsHeld;
    }
    f_UpdateTombaOnA00RotatedSupport(tomba, b);
    if (f_ClassifyActorTerrainAlongFacing(tomba, 0, tomba->bodyHeight) != 0) {
        tomba->onGround = 1;
        tomba->groundFlags = g_GroundFlags;
        f_ApplyTerrainProfileOrientationToActor(tomba);
        tomba->targetYaw = g_GroundPitch;
        b[0x29] = 0;
        tomba->supportKind = 0;
        AS_S32(tomba->supportTarget) = 0;
        f_ResetTombaControlState(tomba);
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        f_SetTombaAnimationIfChanged(tomba, 2, 4);
    }
    return 0;
}

/* Simple actor-relative cling path for area-0 category-5 subtype 2. It installs idle animation 0x29 on entry,
 * follows the actor, and detaches when support state +0x5E reaches 2. */
void f_UpdateA00TombaSimpleActorCling(Tomba *tomba, u8 *b, s32 f) {
    s16 ang;

    tomba->unk160 = 0;
    if (f == 0) {
        f_SetTombaAnimationIfChanged(tomba, 0x29, 4);
    }
    tomba->subStep = 0;
    f_AdvanceActorSkeletalAnimation(tomba);
    ang = tomba->rotY + 0x800;
    tomba->x = S16_AT(b, 0x2E) + ((rcos(ang) * tomba->supportDistance) >> 12);
    tomba->z = S16_AT(b, 0x36) - ((rsin(ang) * tomba->supportDistance) >> 12);
    tomba->y = S16_AT(b, 0x32) + tomba->supportOffsetY;
    if (b[0x5E] == 2) {
        AS_S32(tomba->supportTarget) = 0;
        tomba->supportKind = 0;
        tomba->timer = 8;
        f_DetachTombaFromSupport(tomba, 0);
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
void f_LoadAreaExtraDataTask_8010DA70(void);
#define F140(p) (((TombaFacing *)(p))->f140)
/* Initializes weaponless-interior state, area/camera values, seesaw axis, player facing and transition
 * direction. Interior 2 uses the Windmill-specific camera/position setup. */
void f_InitializeA00InteriorState(void)
{
    u8 *g = g_SceneState_u8Array;
    u8 *e;
    Tomba *tomba;

    g[0xE] = 1;
    e = g_CameraState_u8Array;
    e[0x64] = 0x80;
    D_1F800184 = 0;
    tomba = g_Tomba;
    switch (g[0xF]) {
    case 0:
    default:
        tomba->forcedOrientation = 8;
        D_1F800210 = F140((u8 *)tomba);
        break;
    case 1:
        tomba->forcedOrientation = 8;
        D_1F80019C = 3;
        D_1F800210 = F140((u8 *)tomba);
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_8010DA70, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        S16_AT(e, 6) = 0;
        tomba->zone = 0x26;
        if (g_EventWinsWindmill != 0xFF) {
            tomba->forcedOrientation = 8;
            D_1F800210 = F140((u8 *)tomba);
        } else {
            tomba->facing = 0;
            g[0x17] = 0;
            F140((u8 *)tomba) = (F140((u8 *)tomba) + 0x800) & 0xFFF;
            D_1F800210 = F140((u8 *)tomba);
        }
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_8010DA70, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    }
    f_ResetTombaControlState(tomba);
    tomba->subState = 0x24;
    tomba->step = 0;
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
                pos.y = U16_AT(p, 6) - 0x64;
                pos.z = 0x1800;
            } else if (k >= 0x31) {
                t = 0x190;
                pos.x = 0x4B70;
                pos.y = U16_AT(p, 6) - 0x64;
                pos.z = 0x1770;
            } else {
                t = 0x2F8;
                pos.x = 0x4F00;
                pos.y = U16_AT(p, 6) - 0x12C;
                pos.z = 0x1800;
            }
            f_ApproachFixedPosition3D(g_Camera_s16Array_8, &pos, 0);
            if (S16_AT(a, 6) != t) {
                if (S16_AT(a, 6) < t) {
                    S16_AT(a, 6) += 0x14;
                } else {
                    S16_AT(a, 6) -= 0x14;
                }
            }
            {
                s16 *c = g_Camera_s16Array_8;

                *(s32 *)(c + 0x22) += S16_AT(a, 6);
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
        S32_AT(a, 0x28) = 0;
        S16_AT(a, 0x26) = 0;
    } else if (x < 0x1E79) {
        S32_AT(a, 0x28) = 0;
        S16_AT(a, 0x26) = -800;
    } else if (x < 0x20D1) {
        d = x - 0x1E78;
        S16_AT(a, 0x26) = ((d * 0x32000) / 600 >> 8) - 800;
    } else if (x < 0x2969) {
        S16_AT(a, 0x26) = 0;
    } else if (x < 0x2AF9) {
        d = x - 0x2968;
        S16_AT(a, 0x26) = (d * 3) >> 2;
    } else {
        S16_AT(a, 0x26) = 300;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosCFA0;
extern s16 g_Camera[];
extern s16 g_CameraDistance_s16;
extern s16 g_Tomba_appearanceFlags;
extern u8 g_InsideWeaponlessInterior;
extern u8 g_CameraUp;
extern u8 D_800BF9DF;
#define COPYCFA0() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
/* f_SetTownCameraHeightOffset, inlined */
static inline void inl_8010DBE4(u8 *a)
{
    s32 d;

    if (g_Tomba_appearanceFlags & 0x8000) {
        S16_AT(a, 0x26) = 0;
        return;
    }
    if (g_CameraUp != 0) {
        S16_AT(a, 0x26) = -600;
        return;
    }
    if (g_TombaX < 0x364D) {
        d = g_TombaX - 0x2D50;
        S16_AT(a, 0x26) = 0;
        if (d > 0) {
            S16_AT(a, 0x26) = ((d * 0x7800) / 2300) >> 8;
        }
    }
}
/* f_StepCameraValueToward, inlined */
static inline void inl_8010DC74(u8 *a, s32 target, s32 step)
{
    s32 v = S32_AT(a, 0x28);

    if (v == target) {
        return;
    }
    if (v < target) {
        S32_AT(a, 0x28) = v + step;
        if (target < v + step) {
            S32_AT(a, 0x28) = target;
        }
    } else {
        S32_AT(a, 0x28) = v - step;
        if (v - step < target) {
            S32_AT(a, 0x28) = target;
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
    /* a[3] = the part of town; k = Tomba's zone, which decides when to change. */
    switch (a[3]) {
    case 0: /* the beach (zone 1), kept inside its ends; zones 2, 4, 0x1F and 0xC on lead elsewhere */
        S16_AT(a, 0x52) = 0x400;
        a[0x72] = 0;
        inl_8010DC74(a, 0, 4);
        if (b[0x16B] != 0) {
            S16_AT(a, 0x26) = 0;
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
            S16_AT(a, 0x52) = 0;
            a[0x72] = 0x82;
        } else if (k == 4) {
            f_ResetFishermensTownCameraOrbit(a);
            a[3] = 3;
        } else if (k == 0x1F) {
            a[3] = 0xE;
        } else if (k >= 0xC) {
            a[3] = 2;
            S32_AT(a, 0x28) = 0;
        }
        break;
    case 1: /* closer, looking up a little */
        g_CameraDistance_s16 = -0x514;
        S16_AT(a, 0x26) = -0x258;
        S16_AT(a, 0x56) = 0;
        k = b[0x2A];
        if (k == 1) {
            f_ResetFishermensTownCameraOrbit(a);
            a[3]--;
        } else if (k == 10) {
            f_ResetFishermensTownCameraOrbit(a);
            a[3] = 3;
        }
        break;
    case 2: /* waiting in the inner zones */
        S32_AT(a, 0x28) = 0;
        S16_AT(a, 0x26) = 0;
        k = b[0x2A];
        if (k == 0x25) {
            a[3] = 9;
        } else if (k == 1) {
            a[3] = 0;
        } else if (k == 0x14) {
            a[3] = 10;
        }
        break;
    case 3: /* the street: pitch from Tomba's x */
        f_UpdateA00CameraPitchByTombaX(a);
        k = b[0x2A];
        if (k == 0xB) {
            a[3] = 6;
        } else if (k == 1 || b[0x16B] != 0) {
            a[3] = 1;
        } else if (S16_AT(b, 0x2E) < 0x1518) {
            a[0x64] |= 0x80;
            a[3]++;
        }
        break;
    case 4: /* a fixed place at the end of the street */
        if (S16_AT(b, 0x2E) >= 0x1518) {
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
    case 5: /* another fixed place; its height goes with Tomba's */
        if (b[0x2A] == 10) {
            a[3]--;
            break;
        }
        COPYCFA0();
        pos.x = 0x1768;
        pos.z = 0x15C6;
        if (S16_AT(b, 0x32) < -0x8FC) {
            pos.y = -0xE74;
        } else if (S16_AT(b, 0x32) < -0x76C) {
            pos.y = -0xA46;
        } else {
            pos.y = -0x691;
        }
        f_ApproachFixedPosition3D(g_Camera, &pos, 0xE0);
        break;
    case 6: /* a close view (zone 0xB) */
        g_CameraDistance_s16 = -0x3E8;
        S16_AT(a, 0x26) = -0x44C;
        if (b[0x2A] == 10) {
            a[3] = 3;
            f_ResetFishermensTownCameraOrbit(a);
        }
        break;
    case 9: /* a fixed place (zone 0x25) */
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
    case 10: /* zones 0x14-0x16 */
        a[0x77] = 0;
        g_CameraDistance_s16 = -0x7CE;
        S16_AT(a, 0x26) = -0x3E0;
        S16_AT(a, 0x56) = 0;
        k = b[0x2A];
        if (k < 0x14) {
            a[3] = 2;
            f_ResetFishermensTownCameraOrbit(a);
        } else if (k >= 0x17) {
            a[3]++;
        }
        break;
    case 11: /* zones 0x17-0x1B */
        k = b[0x2A];
        if (k < 0x17) {
            a[3]--;
        } else if (k >= 0x1C) {
            a[0x74] = 2;
            S16_AT(a, 0x4A) = -0xBB8;
            a[3]++;
        } else {
            a[0x77] = 1;
            a[0x74] = 0;
            S16_AT(a, 0x26) = 0;
            g_CameraDistance_s16 = -0x6D6;
        }
        break;
    case 12: /* zones 0x1C-0x1D */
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
            S16_AT(a, 0x4A) = -0xBB8;
            S16_AT(a, 0x56) = 0x80;
            if (b[0x145] == 0) {
                /* The Gold Fishhook story has begun (D_800BF9DF) and he is down there: look from above. */
                if (D_800BF9DF != 0 && b[0x2A] == 0x1D && S16_AT(b, 0x32) >= -0x8FB) {
                    S16_AT(a, 0x26) = -0x578;
                    g_CameraDistance_s16 = -0x258;
                } else {
                    g_CameraDistance_s16 = -0x6D6;
                    S16_AT(a, 0x26) = 0;
                }
            }
        }
        break;
    case 13: /* zone 0x1E */
        k = b[0x2A];
        if (k < 0x1E) {
            a[3]--;
        } else if (k >= 0x1F) {
            a[3]++;
        } else {
            S16_AT(a, 0x26) = -0xE0;
            g_CameraDistance_s16 = -0x816;
            S16_AT(a, 0x56) = -0x100;
        }
        break;
    case 14: /* zones 0x1F and up */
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
            S16_AT(a, 0x56) = 0;
            if (b[0x145] == 0) {
                if (D_800BF9DF != 0 && S16_AT(b, 0x32) >= -0x8FB) {
                    S16_AT(a, 0x26) = -0x578;
                    c[0xF] = -0x258;
                } else {
                    S16_AT(a, 0x26) = -0xE0;
                    g_CameraDistance_s16 = -0x816;
                }
            }
        }
        break;
    case 15: /* zones 0x20 and up: further away the higher the camera is */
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
                S16_AT(a, 0x26) = -0x320;
            }
        }
        S16_AT(a, 0x56) = 0x100;
        break;
    case 16: /* zone 0x26 */
        g_CameraDistance_s16 = -0x6A4;
        S16_AT(a, 0x56) = -0x100;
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
        S16_AT(a, 0x68) = 0x28;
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
        if (--S16_AT(a, 0x68) == 0) {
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

void f_LoadAreaExtraDataTask_8010DA70(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

/* Clears weaponless-interior and seesaw state on exit, restores the outside camera/player configuration, and
 * applies the Windmill-specific return position for interior 2. */
void f_ClearA00InteriorState(void) {
    Tomba *tomba = g_Tomba;
    u8 *g = g_SceneState_u8Array;
    u8 *e = g_CameraState_u8Array;
    s16 *v;

    tomba->forcedOrientation = 0;
    g[0xE] = 0;
    e[0x64] = 0;
    D_1F800184 = 0;
    if (g[0xF] == 2) {
        tomba->zone = 0x1F;
        v = g_Camera;
        S16_AT(e, 0xA) = 0x4F00;
        S16_AT(e, 0x12) = 0x1AEE;
        v[0xB] = 0x1AEE;
        v[1] = 0x5716;
        v[7] = 0x4F00;
        v[5] = 0x1BE1;
        tomba->facing = 0;
        g[0x17] = 0;
    }
    f_ResetTombaControlState(tomba);
    tomba->subState = 0x24;
    tomba->step = 0;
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

void f_SetTownCameraHeightOffset(u8 *a) {
    s32 d;

    if (g_Tomba_appearanceFlags & 0x8000) {
        S16_AT(a, 0x26) = 0;
        return;
    }
    if (g_CameraUp != 0) {
        S16_AT(a, 0x26) = -600;
        return;
    }
    if (g_TombaX < 0x364D) {
        d = g_TombaX - 0x2D50;
        S16_AT(a, 0x26) = 0;
        if (d > 0) {
            S16_AT(a, 0x26) = ((d * 0x7800) / 2300) >> 8;
        }
    }
}

void f_StepCameraValueToward(u8 *a, s32 target, s32 step) {
    s32 v = S32_AT(a, 0x28);

    if (v == target) {
        return;
    }
    if (v < target) {
        S32_AT(a, 0x28) = v + step;
        if (target < v + step) {
            S32_AT(a, 0x28) = target;
        }
    } else {
        S32_AT(a, 0x28) = v - step;
        if (v - step < target) {
            S32_AT(a, 0x28) = target;
        }
    }
}

extern s8 g_SceneState[];
extern u8 g_ScriptedInteractionMode;
extern s32 g_ContactAngle;
/* Handles Tomba contact with A00 actor type 0x65. Normal contact sets the actor hit flag and global
 * interaction state; alternate Tomba state repositions against the actor and records a facing contact class. */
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

extern s32 D_1F800098;
extern u8 D_1F800253;
extern s32 rsin();
extern s32 rcos();
extern s32 SquareRoot0();
extern s32 ratan2();
/* Classifies overlap between two vertical cylinders, accounting for the target's rotated center offset. It
 * stores contact angle and may snap the moving actor to the top surface. Returns -1 for no contact and
 * contact classes 0..3 otherwise. */
s32 f_ClassifyRotatedActorCylinderContact(Tomba *tomba, Actor *actor, s32 mode)
{
    s32 ox = (rcos(actor->rotY) * actor->unk7C) >> 12;
    s32 oz = (rsin(actor->rotY) * actor->unk7C) >> 12;
    s16 dx = AS_U16(tomba->x) - (ox += AS_U16(actor->x));
    s16 dz = AS_U16(tomba->z) - (AS_U16(actor->z) - oz);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 k;
    s16 y0;
    s16 t;
    s32 ang;
    s32 bt;

    if ((u16)d > tomba->radius + actor->radius) {
        return -1;
    }
    dy = AS_U16(tomba->y) - (AS_U16(actor->y) + AS_U16(actor->unk7E));
    h = AS_U16(actor->heightOffset) + AS_U16(tomba->heightOffset);
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return -1;
    }
    ang = ratan2(-dz, dx);
    e = AS_U16(tomba->radius) + AS_U16(actor->radius) - d;
    y0 = dy;
    g_ContactAngle = ang;
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (AS_U16(actor->height) - AS_U16(actor->heightOffset)) + (AS_U16(tomba->height) - AS_U16(tomba->heightOffset));
    }
    t = h - dy;
    if (y0 < -((k = AS_U16(tomba->heightOffset)) / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    if (tomba->appearanceFlags & 0x200) {
        return 3;
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    if (mode != 0) {
        return 3;
    }
    bt = AS_U16(actor->height) - AS_U16(actor->heightOffset);
    D_1F800253 = 4;
    tomba->y = AS_U16(actor->y) + bt + (AS_U16(tomba->height) - k);
    if (tomba->airState == 1 && tomba->velY < 0) {
        tomba->velY = 0;
    }
    return 3;
}

static inline s32 TestSpecialCylinderPart(Tomba *tomba, u8 *c)
{
    s16 dx, dz;
    u16 d;
    s16 dy, hh;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (tomba->radius + 0x64 < d) {
        return 0;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    hh = tomba->heightOffset + 0x32;
    if ((u16)(dy + hh) > tomba->height + 0x64) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
/* Uses the shared cylinder classifier for a special actor contact, routes accepted classes through the engine
 * resolver, and falls back to an optional attached-part volume when the main cylinder does not overlap. */
void f_ResolveTombaSpecialCylinderContact(Tomba *tomba, Actor *actor)
{
    s32 r;

    r = f_ClassifyRotatedActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        if (tomba->appearanceFlags & 0x200) {
            return;
        }
        if (!(actor->unk62 & 8)) {
            return;
        }
        if (TestSpecialCylinderPart(tomba, actor->parts[15])) {
            tomba->hitAngle = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        }
    } else {
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
        if (actor->state == 1 && actor->subtype == 0x81) {
            s32 t;

            actor->flags = 3;
            t = g_ContactAngle;
            actor->state = 2;
            actor->subState = 0;
            actor->step = 0;
            actor->hitAngle = (t + 0x800) >> 4;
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
void f_HandleFishermensTownTombaHazardsAndBounds(Tomba *tomba)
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

    /* The high bits of the ground's flags say what is under him. */
    if (g[5] != 0) {
        return;
    }
    hi = AS_U16(tomba->groundFlags) & 0xF00;
    kind = (tomba->groundFlags >> 12) & 7;
    /* Deep water, or a pit. */
    if (tomba->groundFlags & 0x8000) {
        s16 h2 = hi;
        g[0x16] = 0;
        if (h2 != 0x100 && h2 != 0x200) {
            return;
        }
        if (tomba->state >= 2) {
            return;
        }
        /* With appearance flag 0x100 he starts to swim; without it he is lost. */
        if (tomba->appearanceFlags & 0x100) {
            if (tomba->swimming != 0) {
                return;
            }
            if (tomba->supportState == 4 && g_TombaSupportTransitionClass != 0) {
                return;
            }
            tomba->groundFlags = 0;
            if (tomba->subState == 6) {
                tomba->subState = 0x32;
                tomba->moveSide = (tomba->moveSide & 1) | 2;
            } else {
                tomba->subState = 0x1D;
                tomba->step = 0;
            }
            tomba->state = 1;
            tomba->subStep = 0;
            if (tomba->unk144 == 1) {
                tomba->unk144 = 0;
            }
            return;
        }
        k2 = kind;
        tomba->state = 2;
        tomba->groundFlags = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        switch (k2) {
        case 2: /* water: comes out again at a place that depends on the zone */
        case 3:
            tomba->flags = 5;
            tomba->facing = 0;
            tomba->subState = 3;
            if (tomba->zone == 0x1D || tomba->zone == 0x1F) {
                k = 3;
                if (tomba->zone == 0x1D) {
                    k = 0;
                }
                S16_AT(tomba, 0x7A) = D_80146EF8[k];
                S16_AT(tomba, 0x7C) = D_80146EF8[k + 1];
                tomba->unk7E = D_80146EF8[k + 2];
            } else {
                p = g_StartingBeachWarpCoordinates;
                S16_AT(tomba, 0x7A) = U16_AT(p, 0x10);
                S16_AT(tomba, 0x7C) = U16_AT(p, 0x12);
                tomba->unk7E = U16_AT(p, 0x14);
                tomba->zone = p[0x16];
            }
            break;
        case 4: /* a pit */
        case 5:
            tomba->flags = 3;
            tomba->subState = 4;
            break;
        }
        return;
    }
    /* Zone 0x1C: bumping his head on the thing at (0x3CC0, 0x2CB2) while jumping hurts. */
    if (tomba->zone == 0x1C) {
        dx = AS_U16(tomba->x) - 0x3CC0;
        dz = AS_U16(tomba->z) - 0x2CB2;
        if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + 0x28) {
            return;
        }
        y = AS_U16(tomba->y) + 0xBE6;
        if ((u16)(AS_U16(tomba->heightOffset) + y) > tomba->height + 0xA0) {
            return;
        }
        if (tomba->velY >= 0) {
            return;
        }
        t = ratan2(-dz, dx);
        D_1F800080_s32 = t;
        tomba->hitAngle = t >> 4;
        if (f_CanTombaTakeDamage(tomba) != 0) {
            f_ApplyTombaEnvironmentalDamage(tomba, 1);
        }
        return;
    }
    /* Until the Gold Fishhook story begins (D_800BF9DF), zones 0x1D and 0x1F have water at a fixed height. */
    if (D_800BF9DF != 0) {
        return;
    }
    if (tomba->state >= 2) {
        return;
    }
    if (tomba->swimming != 0) {
        return;
    }
    if (tomba->airState & 1) {
        return;
    }
    if (tomba->zone == 0x1D) {
        if (tomba->y < -0x7E3) {
            return;
        }
        tomba->y = -0x7E4;
        if (tomba->x < 0x413C) {
            tomba->x = 0x41A0;
        }
        g[0x16] = 0;
        if (tomba->appearanceFlags & 0x100) {
            tomba->groundFlags = 0;
            if (tomba->subState == 6) {
                tomba->subState = 0x32;
                tomba->subStep = 0;
                tomba->moveSide = (tomba->moveSide & 1) | 2;
            } else {
                tomba->subState = 0x1D;
                tomba->step = 0;
                tomba->subStep = 0;
            }
            g_WaterHeight_u16 = AS_U16(tomba->y);
        } else {
            tomba->flags = 7;
            tomba->state = 2;
            tomba->subState = 3;
            S16_AT(tomba, 0x7A) = 0x4097;
            S16_AT(tomba, 0x7C) = -0xA42;
            tomba->facing = 0;
            tomba->unk7E = 0x2BC0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
    } else if (tomba->zone == 0x1F) {
        if (tomba->y < -0x7E3) {
            return;
        }
        tomba->y = -0x7E4;
        if (tomba->z >= 0x2803) {
            tomba->z = 0x2802;
        }
        g[0x16] = 0;
        if (tomba->appearanceFlags & 0x100) {
            tomba->groundFlags = 0;
            if (tomba->subState == 6) {
                tomba->subState = 0x32;
                tomba->subStep = 0;
                tomba->moveSide = (tomba->moveSide & 1) | 2;
            } else {
                tomba->subState = 0x1D;
                tomba->step = 0;
                tomba->subStep = 0;
            }
            g_WaterHeight_u16 = AS_U16(tomba->y);
        } else {
            tomba->flags = 7;
            tomba->state = 2;
            tomba->subState = 3;
            S16_AT(tomba, 0x7A) = 0x4F00;
            S16_AT(tomba, 0x7C) = -0xA42;
            tomba->facing = 0;
            tomba->unk7E = 0x2923;
            tomba->step = 0;
            tomba->subStep = 0;
        }
    } else {
        /* The splash. */
        return;
    }
    v[1] = AS_U16(tomba->x);
    v[3] = AS_U16(tomba->y) + 0x82;
    v[5] = AS_U16(tomba->z);
    f_SpawnTransientEffectAtFixedPosition(0x107, v, -0xA);
    f_PlaySoundEffect(7, 0, 0);
}

typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[6]; u8 unkE; u8 unkF; u8 pad10[0x21]; u8 unk31; s16 unk32; } AreaState808_E;
extern AreaState808_E g_SceneState_AreaState808_E;
extern u8 g_GameplayPhase;
extern u8 g_SeesawMovementAxis;
/* f_ExitTownRoom2WhenTombaPassesEdge, inlined */
static inline void inl_80114CD0(Tomba *tomba) {
    AreaState808_E *g = &g_SceneState_AreaState808_E;

    if (g->unkE != 0 && g->unkF == 2 && tomba->y < -0xE74 && tomba->z < 0x1451) {
        g_ScriptedInteractionMode = 2;
        g->unk7 = 2;
        g->unk31 = 1;
        g->unk32 = 0x100;
        g_GameplayPhase = 1;
    }
}
/* f_ClampA00TombaToInteriorFloor, inlined */
static inline void inl_80114D48(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    u16 lim = U16_AT(g, 0xA);

    switch (g[0xF]) {
    case 2:
        if (g_SeesawMovementAxis != 8) {
            break;
        }
        if (tomba->z < 0x1A05) {
            tomba->z = 0x1A04;
        }
    case 0:
    case 1:
        if (!(tomba->airState & 1) && tomba->y >= (s16)lim - tomba->bodyHeight) {
            tomba->y = lim - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
        }
        break;
    }
}
/* Top-level area-0 Tomba boundary handler. Outside interiors it delegates to Fishermen's Town hazards; inside
 * it enforces the interior floor and Windmill movement bound, and it starts the Windmill interior exit warp
 * when Tomba crosses the exit region. */
void f_EnforceA00TombaBoundsAndInteriorExit(Tomba *tomba) {
    if (g_SceneState_u8Array[0xE] != 0) {
        inl_80114D48(tomba);
    } else if (g_ScriptedInteractionMode == 0) {
        f_HandleFishermensTownTombaHazardsAndBounds(tomba);
    }
    if (tomba->forceUpdate == 0) {
        AreaState808_E *g = &g_SceneState_AreaState808_E;
        if ((s8)g->pad0[5] == 0 && g->unk31 == 0) {
            inl_80114CD0(tomba);
        }
    }
}

extern u8 D_800BF841;
/* Handles Tomba contact with actor type 0x13. Depending on actor state it pushes Tomba out, applies the
 * type-specific impact response, or starts Tomba's hit sequence facing the contact. */
void f_ResolveTombaType13ActorContact(Tomba *tomba, Actor *actor)
{
    s32 r;
    s32 t, u;

    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (D_800BF841 != 0) {
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        return;
    }
    g_ActorLoopCount = 0;
    if (actor->flags == 1) {
        if (tomba->unk144 == 1 && r < 2) {
            if (AS_S16(tomba->appearanceFlags) & 0x8000) {
                f_ResolveTombaRadialContactAndSide(tomba, actor);
            } else {
                f_StartActorImpactOrTombaRebound(actor, -0x7FFE, 3, 0x20);
            }
        } else {
            t = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
            u = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
            tomba->x = AS_U16(actor->x) + t;
            tomba->z = AS_U16(actor->z) - (u >> 12);
        }
    } else {
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        if (tomba->flags & 6) {
            return;
        }
        if (tomba->unk144 >= 2) {
            return;
        }
        if (f_TestWrappedAngleSide(tomba->rotY, (s16)g_ContactAngle, 0) != 0) {
            tomba->hitAngle = g_ContactAngle >> 4;
        } else {
            tomba->hitAngle = (g_ContactAngle + 0x800) >> 4;
        }
        tomba->state = 2;
        tomba->subState = 2;
        tomba->flags = 3;
        tomba->step = 0;
        tomba->recoveryTimer = 0x78;
    }
}

/* Resolves Tomba against a cylinder centered on a rotated part offset. It separates side, underside, and top
 * contacts, pushes Tomba to the accepted boundary, and returns contact class 1, 2, or 3; 0 means no contact. */
s32 f_ResolveTombaRotatedPartContact(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;
    s16 rad;
    s16 cx, cz, cy;
    s32 sx, sz;

    /* where the body is */
    rad = (rsin(S16_AT(c, 0xC)) * 110) >> 12;
    sx = (rcos(actor->rotY) * rad) >> 12;
    sz = (rsin(actor->rotY) * rad) >> 12;
    cx = U16_AT(c, 0x2C) - sx;
    dx = AS_U16(tomba->x) - cx;
    cz = U16_AT(c, 0x34) + sz;
    dz = AS_U16(tomba->z) - cz;
    r = SquareRoot0(dx * dx + dz * dz);
    /* too far */
    if (r > tomba->radius + actor->radius) {
        return 0;
    }
    k = 0;
    /* a lower height while he is sliding */
    if (tomba->subState != 0xF) {
        k = 0x24;
        if (AS_S16(tomba->appearanceFlags) >= 0) {
            k = 0x48;
        }
    }
    {
    s32 t = U16_AT(c, 0x30) + ((rcos(S16_AT(c, 0xC)) * 110) >> 12);
    dy = AS_U16(tomba->y) - t;
    {
    u16 ah = AS_U16(tomba->heightOffset);
    u16 bh = AS_U16(actor->heightOffset);
    hh = bh + (ah - k);
    {
    u16 q = dy + hh;
    cy = t;
    if (q > tomba->height - k * 2 + actor->height) {
        return 0;
    }
    }
    /* from above or from below */
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (AS_U16(actor->height) - bh) + (AS_U16(tomba->height) - ah) - k;
    }
    }
    }
    dz = ratan2(-dz, dx);
    if ((s16)r > actor->radius + tomba->radius - 0x14) {
        if (f_TestWrappedAngleSide(dz, actor->rotY, 0) != 0) {
            dx = (u32)(rcos(actor->rotY + 0x800) * (tomba->radius + actor->radius)) >> 12;
            dz = (u32)(rsin(actor->rotY + 0x800) * (tomba->radius + actor->radius)) >> 12;
        } else {
            dx = (u32)(rcos(actor->rotY) * (tomba->radius + actor->radius)) >> 12;
            dz = (u32)(rsin(actor->rotY) * (tomba->radius + actor->radius)) >> 12;
        }
        tomba->x = cx + dx;
        tomba->z = cz - dz;
        tomba->speed = 0;
        return 1;
    }
    /* on it */
    if (oy <= 0) {
        if (tomba->airState & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(tomba);
        if (tomba->interaction == 0) {
            if (f_TestWrappedAngleSide(dz, actor->rotY, 0) != 0) {
                tomba->contactAction = 3;
            } else {
                tomba->contactAction = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(tomba, 0, 0);
            if (actor->variant == 4) {
                actor->animation = 0x1E;
            }
            if (tomba->subState != 0xF) {
                k = 0x37;
                if (AS_S16(tomba->appearanceFlags) >= 0) {
                    k = 0x6E;
                }
                tomba->y = cy - (k + AS_U16(actor->heightOffset));
            } else {
                tomba->y = cy + oy;
            }
        } else {
            /* under it */
            tomba->y = cy + oy - k;
        }
        return 2;
    }
    tomba->y = cy + oy;
    D_1F800253 = 4;
    if (tomba->airState == 1 && tomba->velY < 0) {
        tomba->velY = 0;
    }
    return 3;
}

/* Centered-part counterpart to the rotated contact solver. It resolves radial, underside, and top overlap and
 * returns contact class 1, 2, or 3; 0 means no contact. */
s32 f_ResolveTombaCircularPartContact(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;

    dx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return 0;
    }
    k = 0;
    if (tomba->subState != 0xF) {
        k = 0x24;
        if (AS_S16(tomba->appearanceFlags) >= 0) {
            k = 0x48;
        }
    }
    dy = AS_U16(tomba->y) - U16_AT(c, 0x30);
    {
    u16 ah = AS_U16(tomba->heightOffset);
    u16 bh = AS_U16(actor->heightOffset);
    hh = bh + (ah - k);
    if ((u16)(dy + hh) > tomba->height - k * 2 + actor->height) {
        return 0;
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (AS_U16(actor->height) - bh) + (AS_U16(tomba->height) - ah) - k;
    }
    }
    dz = ratan2(-dz, dx);
    if ((s16)r > actor->radius + tomba->radius - 0x14) {
        if (f_TestWrappedAngleSide(dz, actor->rotY, 0) != 0) {
            dx = (u32)(rcos(actor->rotY + 0x800) * (tomba->radius + actor->radius)) >> 12;
            dz = (u32)(rsin(actor->rotY + 0x800) * (tomba->radius + actor->radius)) >> 12;
        } else {
            dx = (u32)(rcos(actor->rotY) * (tomba->radius + actor->radius)) >> 12;
            dz = (u32)(rsin(actor->rotY) * (tomba->radius + actor->radius)) >> 12;
        }
        tomba->x = U16_AT(c, 0x2C) + dx;
        tomba->z = U16_AT(c, 0x34) - dz;
        tomba->speed = 0;
        return 1;
    }
    if (oy <= 0) {
        if (tomba->airState & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(tomba);
        if (tomba->interaction == 0) {
            if (f_TestWrappedAngleSide(dz, actor->rotY, 0) != 0) {
                tomba->contactAction = 3;
            } else {
                tomba->contactAction = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(tomba, 0, 0);
            if (tomba->subState != 0xF) {
                k = 0x37;
                if (AS_S16(tomba->appearanceFlags) >= 0) {
                    k = 0x6E;
                }
                tomba->y = U16_AT(c, 0x30) - (k + AS_U16(actor->heightOffset));
            } else {
                tomba->y = U16_AT(c, 0x30) + oy;
            }
        } else {
            tomba->y = U16_AT(c, 0x30) + oy - k;
        }
        return 2;
    }
    {
        u16 y = U16_AT(c, 0x30);
        D_1F800253 = 4;
        tomba->y = y + oy;
    }
    if (tomba->airState == 1 && tomba->velY < 0) {
        tomba->velY = 0;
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
        S32_AT(t, 0x30) = (S32_AT(c, 0x30) + k + oy) << 16; \
        f_ApplyTombaSupportedContactState(t); \
        return 2; \
    } \
    { s32 y = S32_AT(c, 0x30); \
    D_1F800253 = 4; \
    S32_AT(a, 0x30) = (y + oy) << 16; } \
    if (a[0x145] == 1 && S16_AT(a, 0x4A) < 0) { \
        S16_AT(a, 0x4A) = 0; \
    } \
    return 3;
/* Resolves Tomba against an axis-aligned actor-part box. The final flag selects horizontal-first versus
 * vertical-first correction; returns side, underside, or top contact classes 1..3. */
s32 f_ResolveTombaBoxPartContact(u8 *a, Actor *actor, u8 *c, s32 flag)
{
    s16 dx, w, adx, lx, ox;
    s16 dy, ly, oy, k;
    s32 m;

    dx = U16_AT(a, 0x2E) - U16_AT(c, 0x2C);
    w = actor->radius + U16_AT(a, 0x80);
    adx = dx;
    if ((u16)(dx + w) > S16_AT(a, 0x82) + actor->width) {
        return 0;
    }
    m = rsin(S16_AT(c, 0xC)) * dx;
    oy = U16_AT(a, 0x84) + actor->heightOffset;
    k = m >> 12;
    dy = U16_AT(a, 0x32) - (U16_AT(c, 0x30) + k);
    if ((u16)(dy + oy) > S16_AT(a, 0x86) + actor->height) {
        return 0;
    }
    if (dx < 0) {
        lx = w;
        adx = -dx;
        ox = -w;
    } else {
        lx = actor->width - actor->radius + (U16_AT(a, 0x82) - U16_AT(a, 0x80));
        ox = lx;
    }
    if (dy < 0) {
        ly = oy;
        dy = -dy;
        oy = -oy;
    } else {
        ly = actor->height - actor->heightOffset + (U16_AT(a, 0x86) - U16_AT(a, 0x84));
        oy = ly;
    }
    if (flag != 0) {
        if (lx - adx < ly - dy) {
            U16_AT(a, 0x2E) = U16_AT(c, 0x2C) + ox;
            return 1;
        }
        TAIL
    } else {
        TAIL
    }
}

extern s32 D_1F800094;
extern void f_ApplyTombaSupportedContactState();
/* Projects Tomba onto an oriented wall/platform rectangle, resolves the nearest face, sets ground normal and
 * movement basis when standing on it, or shifts Tomba laterally/vertically to clear the contacted face. */
void f_ResolveTombaOrientedWallContact(Tomba *tomba, Actor *actor, u8 *c)
{
    volatile u16 off[2];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s32 mode;
    s16 v;
    s32 t, t2, ts, tc, lim, r;

    if ((u16)(AS_U16(tomba->x) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    t = AS_U16(tomba->z) - U16_AT(c, 0x34);
    ac = AS_U16(actor->radius);
    lim = actor->width;
    as = ac + t;
    dx = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = AS_U16(tomba->y) - U16_AT(c, 0x30);
    ac = ac + t2;
    dy = t2;
    /* ts, tc: half the wall along each axis; mode 0 closer to flat, 1 closer to upright, 2 flat, 3 upright. */
    if ((u16)ac > lim) {
        return;
    }
    ts = (rcos(S16_AT(c, 0xC)) * actor->radius) >> 12;
    s = ts;
    tc = -(rsin(S16_AT(c, 0xC)) * actor->radius) >> 12;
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
    /* Is he within it? off = how far the surface is from its centre line at his place. */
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
    /* Flat. */
    if (!(mode & 1)) {
        s32 ay = tomba->y;
        s32 cy = S16_AT(c, 0x30);
        u16 uay = AS_U16(tomba->y);
        u16 ucy = U16_AT(c, 0x30);
        /* Above it: stand on it. */
        if (ay < cy - (s16)off[0]) {
            s32 k = (s16)off[0] + 0x40;
            u16 uh = AS_U16(tomba->heightOffset);
            s32 k2;
            if (cy - k > ay + tomba->heightOffset) {
                return;
            }
            /* D_1F800094: only to the sides. */
            if (D_1F800094 != 0) {
                if ((s16)dx > 0) {
                    tomba->z = U16_AT(c, 0x34) + s;
                } else {
                    tomba->z = U16_AT(c, 0x34) - s;
                }
                return;
            }
            if (tomba->airState & 1) {
                return;
            }
            k2 = off[0] + 0x40;
            tomba->y = ucy - k2 - uh;
            actor->unk60 = dx;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->velX = 0;
            tomba->velZ = rcos(S16_AT(c, 0xC)) >> 4;
            tomba->velY = rsin(S16_AT(c, 0xC)) >> 4;
            if (tomba->supportKind != 0) {
                return;
            }
            tomba->targetYaw = U16_AT(c, 0xC);
            actor->onGround = 1;
        } else {
            /* Below it: he bumps his head. */
            s32 k = (s16)off[0] - 0x40;
            u16 ug = AS_U16(tomba->height);
            u16 uh = AS_U16(tomba->heightOffset);
            s32 k2;
            if (cy - k < ay - (tomba->height - tomba->heightOffset)) {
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
                    nz = U16_AT(c, 0x34) + s;
                    az = AS_U16(tomba->z);
                    ac = nz - az + 8;
                    if ((u16)ac < 0x39) {
                        tomba->z = nz;
                    } else {
                        tomba->z = az + dd;
                    }
                } else {
                    nz = U16_AT(c, 0x34) - s;
                    az = AS_U16(tomba->z);
                    ac = az - nz + 8;
                    if ((u16)ac < 0x39) {
                        tomba->z = nz;
                    } else {
                        tomba->z = az - dd;
                    }
                }
                return;
            }
            D_1F800253 = 4;
            k2 = off[0] - 0x40;
            tomba->y = ucy - k2 + (ug - uh);
            if (tomba->velY < 0) {
                tomba->velY = 0;
            }
        }
    } else {
        /* Upright: push him out to the left or right. */
        s32 cx = S16_AT(c, 0x34);
        s32 ax = tomba->z;
        u16 ucx = U16_AT(c, 0x34);
        v = ts;
        if (cx + (s16)off[1] < ax) {
            s32 k = (s16)off[1] + 0x60;
            u16 ug = AS_U16(tomba->width);
            u16 uh = AS_U16(tomba->radius);
            s32 k2;
            if (cx + k < ax - (tomba->width - tomba->radius)) {
                return;
            }
            k2 = off[1] + 0x60;
            tomba->z = ucx + k2 + (ug - uh);
        } else {
            s32 k = (s16)off[1] - 0x60;
            u16 uh = AS_U16(tomba->radius);
            s32 k2;
            if (cx + k > ax + tomba->radius) {
                return;
            }
            k2 = off[1] - 0x60;
            tomba->z = ucx + k2 - uh;
        }
    }
}

extern u8 g_Tomba_zone;
extern u8 D_80146F04[];
/* Active-collider counterpart to the oriented wall solver. It tests the projected face, derives impact
 * direction and signed knockback, optionally corrects vertical overlap, then applies the shared impact
 * response. */
void f_ResolveActiveColliderOrientedWallContact(Actor *actor, Actor *other, u8 *c)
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

    if ((u16)(AS_U16(actor->x) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = AS_U16(actor->z);
    v = U16_AT(c, 0x34);
    d -= v;
    g = AS_U16(other->radius);
    lim = other->width;
    t = g + d;
    dx = d;
    if (lim < (u16)t) {
        return;
    }
    d = AS_U16(actor->y);
    v = U16_AT(c, 0x30);
    d -= v;
    g += d;
    dy = d;
    /* vx, vy: half the wall along each axis; mode 0 closer to flat, 1 closer to upright, 2 flat, 3 upright. */
    if (lim < (u16)g) {
        return;
    }
    flag = 0;
    vx = (rcos(S16_AT(c, 0xC)) * other->radius) >> 12;
    vy = -(rsin(S16_AT(c, 0xC)) * other->radius) >> 12;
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
    /* Does it touch the surface at that place? */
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
            cy = U16_AT(c, 0x30);
            py = AS_U16(actor->y);
            r = AS_U16(actor->heightOffset);
            e = py - (cy - q) + 0x40;
            g = r + e;
            uf = (u16)g;
            g = AS_U16(actor->height);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            /* contactSide 0x10: it rests on the wall, so lift it. */
            if (actor->contactSide == 0x10) {
                if ((s16)py > (s16)cy - (s16)q) {
                    actor->y = cy - (q - 0x40) + (g - r);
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
            e = AS_U16(actor->z) - (U16_AT(c, 0x34) - q) + 0x40;
            t = AS_U16(actor->radius) + e;
            goto chk;
        }
    case 2:
        {
            s32 cy, py, r, e, uf;
            py = AS_U16(actor->y);
            cy = U16_AT(c, 0x30);
            r = AS_U16(actor->heightOffset);
            e = py - cy + 0x40;
            g = r + e;
            uf = (u16)g;
            g = AS_U16(actor->height);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            if (actor->contactSide == 0x10) {
                if ((s16)py > (s16)cy) {
                    e = g - r + 0x40;
                    actor->y = cy + e;
                    flag = 1;
                }
            }
        }
        break;
    case 3:
        {
            s32 e;
            e = AS_U16(actor->z) - U16_AT(c, 0x34) + 0x40;
            t = AS_U16(actor->radius) + e;
        }
    chk:
        if (actor->width + 0x80 < (u16)t) {
            return;
        }
        break;
    }
    v = (U16_AT(c, 0xC) >> 4) & 0xFF;
    /* dir = the side of the wall that was hit; from it, which way the blow pushes the wall. */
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
    if (actor->animation & 8) {
        v = 0x40;
    } else {
        v = D_80146F04[actor->animation & 7];
    }
    v = (v - dir) & 0xFF;
    if (actor->behaviour != 0) {
        sp = 0xE00;
    } else {
        sp = 0xA00;
    }
    if ((u32)v < 0x80) {
        other->speed = sp;
    } else {
        other->speed = -sp;
    }
    if (flag) {
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0x200);
    } else {
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    }
    g_ActorLoopCount = 0;
}

/* Tests an active collider against a rotated-offset cylindrical part. On overlap it snaps special collider
 * orientations or marks the target contact direction, applies impact, and stops the scan. */
void f_ResolveActiveColliderRotatedPartContact(Actor *actor, Actor *other, u8 *c) {
    u8 *q = (u8 *)&actor->unk60;
    s32 r;
    s32 s1;
    u16 x;
    u16 z;
    u16 y;
    s16 dx;
    s16 dz;
    s32 t;
    s32 u;

    r = (rsin(S16_AT(c, 0xC)) * 0x6E) >> 12;
    s1 = (rsin(other->rotY) * (s16)r) >> 12;
    x = U16_AT(c, 0x2C) - ((rcos(other->rotY) * (s16)r) >> 12);
    dx = actor->x - x;
    z = U16_AT(c, 0x34) + s1;
    dz = actor->z - z;
    if ((u16)SquareRoot0(dx * dx + dz * dz) > actor->radius + other->radius) {
        return;
    }
    y = U16_AT(c, 0x30) + ((rcos(S16_AT(c, 0xC)) * 0x6E) >> 12);
    if ((u16)((actor->y - y) + (actor->heightOffset + other->heightOffset)) > actor->height + other->height) {
        return;
    }
    if (actor->contactSide == 0x10) {
        switch (actor->animation >> 1) {
        case 0:
        case 1:
            t = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            u = rsin(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius);
            actor->x = x + t;
            actor->y = y;
            actor->z = z - (u >> 12);
            break;
        case 2:
        case 3:
            actor->x = x;
            actor->z = z;
            actor->y = actor->heightOffset + (y + (other->height - other->heightOffset));
            break;
        }
    } else {
        other->hitAngle = 1;
        other->contactSide = actor->rotY >> 4;
    }
    f_ApplyActiveColliderImpactResponse(actor, other, c, 0x200);
    g_ActorLoopCount = 0;
}

extern s8 g_ActorLoopCount_u8[];
/* Tests an active collider against the two primary parts of a compound actor. The accepted part supplies snap
 * coordinates for special collider orientations before impact is applied. */
void f_ResolveActiveColliderCompoundPartContact(Actor *actor, Actor *other) {
    s32 temp_lo;
    s32 temp_s0_2;
    u32 temp_v1;
    void *temp_s0;
    void *var_s1;

    temp_s0 = (u8 *)&actor->unk60;
    var_s1 = other;
loop_1:
    if (f_TestActorAgainstPartCylinderOverlap(actor, other, VOIDP_AT(var_s1, 0xC0)) != 0) {
        if (actor->contactSide == 0x10) {
            temp_v1 = (u8) actor->animation >> 1;
            if ((s32) temp_v1 >= 0) {
                if ((s32) temp_v1 < 2) {
                    temp_s0_2 = (s32) (rcos(S16_AT(temp_s0, 8) + 0x800) * (actor->radius + other->radius)) >> 0xC;
                    temp_lo = rsin(S16_AT(temp_s0, 8) + 0x800) * (actor->radius + other->radius);
                    actor->x = (s16) (U16_AT(VOIDP_AT(var_s1, 0xC0), 0x2C) + temp_s0_2);
                    actor->z = (s16) (U16_AT(VOIDP_AT(var_s1, 0xC0), 0x34) - (temp_lo >> 0xC));
                    actor->y = (u16) U16_AT(VOIDP_AT(var_s1, 0xC0), 0x30);
                } else if ((s32) temp_v1 < 4) {
                    actor->y = (u16) (actor->heightOffset + (U16_AT(VOIDP_AT(var_s1, 0xC0), 0x30) + other->heightOffset));
                }
            }
        }
        f_ApplyActiveColliderImpactResponse(actor, other, VOIDP_AT(var_s1, 0xC0), 0x200);
        *((s8 *)g_ActorLoopCount_u8) = 0;
        return;
    }
    var_s1 += 4;
    if ((s32) var_s1 >= (s32) ((u8 *)&other->partFrame)) {
        return;
    }
    goto loop_1;
}

extern s32 D_1F800088;
extern u8 *D_1F800084;
/* Tests Tomba's contact point against an actor part whose center is offset along its rotation. It checks
 * radial and vertical bounds, stores the contacted part, and sets a 0x6E vertical correction. */
s32 f_CheckTombaRotatedCircularContact(Tomba *tomba, u8 *b, u8 *c) {
    s16 rad, ox, oz, dx, dz;
    u16 r, ah, ay;
    s32 h;

    rad = (rsin(S16_AT(c, 0xC)) * 110) >> 12;
    ox = (rsin(S16_AT(b, 0x56)) * rad) >> 12;
    oz = (rcos(S16_AT(b, 0x56)) * rad) >> 12;
    dx = tomba->supportX - (U16_AT(c, 0x2C) - oz);
    dz = tomba->supportZ - (U16_AT(c, 0x34) + ox);
    r = SquareRoot0(dx * dx + dz * dz);
    if (S16_AT(b, 0x80) + D_1F800088 < r) {
        return 0;
    }
    h = ((rcos(S16_AT(c, 0xC)) * 110) >> 12) + U16_AT(c, 0x30);
    ay = tomba->supportY;
    ah = tomba->unk68;
    if ((u16)(ay - h + (U16_AT(b, 0x84) + ah)) > S16_AT(b, 0x86) + ((s16)ah << 1)) {
        return 0;
    }
    tomba->supportOffsetY = 110;
    D_1F800084 = c;
    return 1;
}

extern u8 *D_1F800080_u8Ptr;
/* Resolves Tomba against a rotated platform/collision part. It projects onto the part axes, distinguishes
 * side and top/bottom contacts, stores correction vectors and contact state 6 or 8, and stops the current
 * candidate scan on success. */
s32 f_ResolveTombaOrientedPlatformContact(Tomba *tomba, u8 *b, u8 *c)
{
    volatile u16 w[3];
    s16 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s16 mode;
    s32 t, t2, ts, tc, lim, r;

    if ((u16)(AS_U16(tomba->supportX) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        ret0:
        return 0;
    }
    t = AS_U16(tomba->supportZ) - U16_AT(c, 0x34);
    r = U16_AT(b, 0x80);
    lim = S16_AT(b, 0x82);
    dx = t;
    as = r + t;
    if ((u16)as > lim) {
        goto ret0;
    }
    t2 = AS_U16(tomba->supportY) - U16_AT(c, 0x30);
    dy = t2;
    ac = r + t2;
    /* ts, tc: half the platform along each axis; mode 0 closer to flat, 1 closer to upright, 2 flat, 3
     * upright. */
    if ((u16)ac > lim) {
        goto ret0;
    }
    ts = (rcos(S16_AT(c, 0xC)) * S16_AT(b, 0x80)) >> 12;
    s = ts;
    tc = -(rsin(S16_AT(c, 0xC)) * S16_AT(b, 0x80)) >> 12;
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
    /* Is he within it? w[2] / w[1] = how far the surface is from its centre line at his place. */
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
    /* Flat: take hold of the edge he faces (supportKind 8). */
    if (!(mode & 1)) {
        if (tomba->supportKind == 6) {
            goto ret0;
        }
        ac = AS_U16(tomba->supportY) - (U16_AT(c, 0x30) - w[2]) + 0x40;
        /* His hands must be within 64 of the surface and near its end. */
        if ((u16)ac > 0x80) {
            goto ret0;
        }
        w[0] = as - w[0];
        if (w[0] >= 0x55) {
            return 0;
        }
        if ((s16)dx < 0) {
            if (tomba->facing & 1) {
                return 0;
            }
        } else {
            if (!(tomba->facing & 1)) {
                return 0;
            }
        }
        b[0x29] = 1;
        S16_AT(b, 0x60) = dx;
        tomba->supportOffsetY = -0x20;
        if ((s16)dx > 0) {
            tomba->supportDistance = -U16_AT(b, 0x80);
        } else {
            tomba->supportDistance = U16_AT(b, 0x80);
        }
        D_1F800084 = c;
        D_1F800080_u8Ptr = b;
        tomba->supportKind = 8;
        g_ActorLoopCount = 0;
        return 1;
    } else {
        /* Upright: cling to its side (supportKind 6). */
        s16 v;
        s32 q;
        s32 u;
        s32 cx;
        u16 ucx;
        s16 e;
        s16 n;

        if (tomba->facing & 1) {
            as = 0x60;
        } else {
            as = -0x60;
        }
        q = tomba->z + as;
        cx = S16_AT(c, 0x34);
        ucx = U16_AT(c, 0x34);
        /* Which side he comes from. */
        if (cx + (s16)w[1] < q) {
            as = AS_U16(tomba->supportZ) - (ucx + w[1]) + 0x80;
            if ((u16)as > 0x100) {
                return 0;
            }
            w[0] = ac - w[0];
            if (w[0] < 0x20) {
                return 0;
            }
            q = AS_U16(tomba->y);
            q -= U16_AT(c, 0x30);
            w[1] = ((s16)q * (s16)s) / -(s16)cs;
            dy = q;
            tomba->supportDistance = w[1] + 0x60;
        } else {
            as = AS_U16(tomba->supportZ) - (ucx + w[1]) + 0x80;
            if ((u16)as > 0x100) {
                return 0;
            }
            w[0] = ac - w[0];
            if (w[0] < 0x20) {
                return 0;
            }
            q = AS_U16(tomba->y);
            q -= U16_AT(c, 0x30);
            w[1] = ((s16)q * (s16)s) / -(s16)cs;
            dy = q;
            tomba->supportDistance = w[1] - 0x60;
        }
        t = ts;
        t = tc;
        tomba->supportOffsetY = dy;
        u = U16_AT(c, 0xC) & 0xFFF;
        dx = 0;
        /* Too steep for his feet: push him out a little. */
        if (u < 0x480) {
            goto side;
        }
        if (u > 0xB80) {
        side:
            if (tomba->facing == 0) {
                dx = 0x3C;
            } else {
                dx = -0x3C;
            }
        }
        S16_AT(b, 0x60) = dx;
        b[0x29] = 1;
        tomba->velX = 0;
        tomba->velZ = rcos(S16_AT(c, 0xC)) >> 4;
        tomba->velY = rsin(S16_AT(c, 0xC)) >> 4;
        e = AS_U16(tomba->y) - U16_AT(c, 0x30);
        n = (rsin(S16_AT(c, 0xC)) * (S16_AT(b, 0x80) - 0x64)) >> 12;
        /* Keep him within the length of the platform. */
        v = n;
        if (n > 0) {
            v = -n;
        }
        if (e < 0 && v >= e) {
            tomba->supportOffsetY = v;
        }
        if (tomba->supportKind == 6) {
            return 1;
        }
        tomba->supportKind = 6;
        D_1F800084 = c;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        return 1;
    }
}

/* Classifies overlap between two actor cylinders from their horizontal radii and vertical extents. Returns -1
 * for no overlap, 0 for side overlap, 2 for lower vertical overlap, or 3 for upper vertical overlap. */
s32 f_ClassifyA00ActorCylinderOverlap(Actor *actor, u8 *b) {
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
/* Scans the prepared auxiliary actor list for an active type-1 target with subtype 0. A lower vertical
 * cylinder overlap moves both the launched town child and target into their paired contact states; returns
 * nonzero when processing is blocked or a contact is accepted. */
s32 f_ResolveLaunchedTownChildActorContact(Actor *actor) {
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
            k = f_ClassifyA00ActorCylinderOverlap(actor, e);
            if (k == 2) {
                actor->flags = k;
                actor->state = k;
                actor->subState = 0;
                actor->step = 0;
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
s32 f_ResolveCarriedChickSurfaceContact(Actor *actor, s32 unused)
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

    q = (u8 *)AS_S32(actor->linked);
    k = 3;
    e = PARTS(q)[1];
    dz = AS_U16(actor->z) - U16_AT(e, 0x34);
    side = 2;
    if (actor->behaviour & 1) {
        if (actor->behaviour == 3) {
            lim = (u32)(rcos(S16_AT(e, 0xA)) * 425) >> 11;
        } else {
            lim = (u32)(rcos(S16_AT(e, 0xA)) * 145) >> 10;
        }
        if (dz < 0) {
            lim = -lim;
            k = 2;
        }
        {
        s32 t = (rcos(S16_AT(e, 8)) * lim) >> 12;

        if (dz >= 0) {
            if ((s16)t < dz) {
                dz = t;
                actor->z = U16_AT(e, 0x34) + t;
                side = 1;
            }
        } else {
            if (dz < (s16)t) {
                dz = t;
                actor->z = U16_AT(e, 0x34) + t;
                side = 0;
            }
        }
        }
    }
    t = (rsin(S16_AT(e, 0xA)) * dz) >> 12;
    u = (rsin(S16_AT(e, 8)) * dz) >> 12;
    actor->x = U16_AT(e, 0x2C) + t;
    if (actor->behaviour == 3) {
        y = U16_AT(PARTS(q)[k], 0x30) - (AS_U16(actor->height) - AS_U16(actor->heightOffset)) - U16_AT(q, 0x84);
    } else {
        s32 v = U16_AT(e, 0x30) - u; s32 w = AS_U16(actor->height) - AS_U16(actor->heightOffset) + 100;  y = v - w;
    }
    if (actor->y < y) {
        return 0;
    }
    if (actor->unkBF & 1) {
        return 0;
    }
    actor->y = y;
    if (actor->behaviour == 1) {
        if (side == actor->contactSide) {
            actor->behaviour = 3;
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
    Tomba *tomba;
    u8 **m;
    Actor *p;

    g_ActorLoopCount = g_ActorListAPreviousCount;
    D_1F800080_u8Ptr = 0;
    tomba = g_Tomba;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p->flags & 1) {
            if (p->allocClass == 9 && p->variant == 6) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 4) != 0) {
                    D_1F800080_u8Ptr = p;
                    g_ActorLoopCount = 0;
                    p->hitAngle = 2;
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
        if (p->flags & 1) {
            if (p->variant == 0x10) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 3) != 0) {
                    g_ActorLoopCount = 0;
                    D_1F800080_u8Ptr = p;
                }
            } else if (p->variant == 0x32) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius) != 0) {
                    g_ActorLoopCount = 0;
                    D_1F800080_u8Ptr = p;
                    p->hitAngle = 2;
                }
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern u16 D_1F80018E_u16;
extern u16 D_1F80018C;
extern u16 D_1F80008C;
/* Handles a wide-radius plane-switch actor. It chooses front/back plane transition state from the contact
 * angle, marks the actor, and pushes Tomba outside the inner radius when necessary. */
void f_ResolveTombaPlaneSwitchActorContact(Tomba *tomba, Actor *actor)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) == 0) {
        return;
    }
    actor->hitAngle = 1;
    if (g_ScriptedInteractionMode == 0) {
        m = AS_U16(tomba->planeYaw) - 0x400;
        g = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E_u16 = 0x4100;
            D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = AS_U16(tomba->planeYaw) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C = c;
                D_1F80018E_u16 = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (tomba->radius + actor->radius + 60 < D_1F80008C) {
        return;
    }
    actor->hitAngle = 2;
    if (tomba->radius + actor->radius < D_1F80008C) {
        return;
    }
    x = (rcos(g_ContactAngle + 0x800) * (tomba->radius + actor->radius)) >> 12;
    y = (rsin(g_ContactAngle + 0x800) * (tomba->radius + actor->radius)) >> 12;
    tomba->x = AS_U16(actor->x) + x;
    tomba->z = AS_U16(actor->z) - y;
}

/* Pair-list wrapper for target type 0. It tests one or two target parts and, for supported moving-actor
 * variants, starts the moving actor's contact response facing the collision. */
void f_ResolveActorPairType0Contact(Actor *actor, Actor *other)
{
    s32 k = 3;
    s32 t;
    s32 m = actor->variant == 3;

    if (f_ResolveActorPartCylinderContactClass(actor, other, AS_S32(other->parts[2]), m) != 0) {
        if (actor->variant == k && actor->subtype != 0x80 && other->behaviour >= 2) {
            actor->flags = k;
            actor->hitAngle = g_ContactAngle >> 4;
            actor->state = 2;
            actor->subState = 0;
            actor->step = 0;
        }
        g_ActorLoopCount = 0;
    } else if (other->unk60 & 2) {
        if (f_ResolveActorPartCylinderContactClass(actor, other, AS_S32(other->parts[3]), m) != 0) {
            if ((t = actor->variant) == k && actor->subtype != 0x80 && other->behaviour >= 2) {
                actor->flags = t;
                actor->hitAngle = g_ContactAngle >> 4;
                actor->state = 2;
                actor->subState = 0;
                actor->step = 0;
            }
            g_ActorLoopCount = 0;
        }
    }
}

typedef struct { u8 pad[0x80]; s16 f80; s16 f82; s16 f84; s16 f86; } SA;
/* Resolves a moving actor against a type-3 cylindrical part. The flag optionally offsets the moving actor
 * center by its facing basis; returns side, underside, or top contact class 1..3. */
s32 f_ResolveActorPairType3Contact(Actor *actor, Actor *other, u8 *c, s32 flag)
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
    if (other->subtype == 5) {
        off = -0x46;
    }
    yo = 0;
    /* flag & 1: test a point in front of the actor instead of its middle. */
    if (flag & 1) {
        ox = (rcos(actor->rotY) * actor->unk7C) >> 12;
        oz = (rsin(actor->rotY) * actor->unk7C) >> 12;
        dx = AS_U16(actor->x) + ox - (U16_AT(c, 0x2C) + off);
        dz = AS_U16(actor->z) - oz - U16_AT(c, 0x34);
        d = SquareRoot0(dx * dx + dz * dz);
        /* Inside the circle? And within the height? */
        if ((u16)d > actor->width - actor->radius + other->radius) {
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
        yo = AS_U16(actor->unk7E);
        py = AS_U16(actor->y);
        cy = U16_AT(c, 0x30);
        at0 = AS_U16(actor->height);
        bh = AS_U16(other->heightOffset);
        py += yo;
    } else {
        dx = AS_U16(actor->x) - (U16_AT(c, 0x2C) + off);
        dz = AS_U16(actor->z) - U16_AT(c, 0x34);
        ox = 0;
        oz = 0;
        d = SquareRoot0(dx * dx + dz * dz);
        if ((u16)d > actor->width - actor->radius + other->radius) {
            return 0;
        }
        py = AS_U16(actor->y);
        cy = U16_AT(c, 0x30);
        at0 = AS_U16(actor->height);
        bh = AS_U16(other->heightOffset);
    }
    py -= cy;
    __asm__ volatile("");
    __asm__("" : "=r"(at) : "0"(at0));
    __asm__ volatile("");
    bh += at - AS_U16(actor->heightOffset);
    h = bh;
    {
        s32 t = bh;
        bh = py + t;
    }
    if ((u16)bh > (s16)at + other->height) {
        __asm__ volatile("");
        return 0;
    }
    dy = py;
    top = h;
    /* Compare how deep it is from the side and from above or below. */
    if ((s16)dy < 0) {
        dy = -dy;
        h = -h;
    } else {
        __asm__ volatile("" : : : "memory");
        top = AS_U16(actor->heightOffset) + (AS_U16(other->height) - AS_U16(other->heightOffset));
        h = top;
        __asm__("" : : "r"(h), "r"(h));
    }
    g_ContactAngle = ratan2(-dz, dx);
    /* From the side: push it out. */
    if (((SA *)actor)->f82 - actor->radius + other->radius - (s16)d < (s16)top - (s16)dy) {
        if (actor->allocClass == 2) {
            actor->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, actor->unk60, 1) + 2;
        }
        x = (rcos(g_ContactAngle) * (actor->radius + other->radius)) >> 12;
        z = (rsin(g_ContactAngle) * (actor->radius + other->radius)) >> 12;
        actor->x = x + (U16_AT(c, 0x2C) + off) - ox;
        actor->z = U16_AT(c, 0x34) - z - oz;
        return 1;
    }
    /* Standing on it, or hitting it from below. */
    if ((s16)h <= 0) {
        s32 t = S32_AT(c, 0x30);
        actor->onGround = 1;
        POS_Y(actor) = (t + (s16)h - (s16)yo) << 16;
        return 2;
    }
    POS_Y(actor) = (S32_AT(c, 0x30) + (s16)h - (s16)yo) << 16;
    return 3;
}

/* Tests Tomba against a circular actor part using horizontal radius and vertical range, stores the contacted
 * part and correction offsets, and terminates the current scan on success. */
s32 f_CheckTombaCircularPlatformContact(Tomba *tomba, u8 *b, u8 *c)
{
    s16 dx = AS_U16(tomba->supportX) - *(u16 *)(c + 0x2C);
    s16 dz = AS_U16(tomba->supportZ) - *(u16 *)(c + 0x34);
    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 cy;
    s16 t;
    u16 h;

    if (*(s16 *)(b + 0x80) + D_1F800088 < d) {
        return 0;
    }
    {
        s32 k = AS_U16(tomba->supportY);
        cy = *(u16 *)(c + 0x30);
        k = k - cy + 0x64;
        h = *(volatile u16 *)((u8 *)&tomba->unk68);
        k = (u16)(h + k);
        if ((s16)h + 0xC8 < k) {
            return 0;
        }
    }
    t = AS_U16(tomba->y) - cy;
    if ((u16)(t + 0x3C) >= 0x51) {
        if (t < 0) {
            tomba->supportOffsetY = -0x3C;
        } else {
            tomba->supportOffsetY = 0x14;
        }
    } else {
        tomba->supportOffsetY = t;
    }
    D_1F800084 = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        tomba->supportDistance = w + 0x1E;
    }
    return 1;
}

extern s16 D_1F800196;
/* Maintains Tomba contact with a previously selected compound actor part. It follows the part's rotated
 * surface, updates support angle and actor force, and may start the attached interaction sequence. */
s32 f_ResolveTombaSelectedCompoundContact(Tomba *tomba, Actor *actor, u8 *c)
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
    dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
    side = 2;
    if (tomba->forcedOrientation & 1) {
        if (tomba->forcedOrientation == 3) {
            lim = (u32)(rcos(S16_AT(c, 0xA)) * 425) >> 11;
        } else {
            lim = (u32)(rcos(S16_AT(c, 0xA)) * 145) >> 10;
        }
        if (dz < 0) {
            lim = -lim;
            idx = 2;
        }
        t = (rcos(S16_AT(c, 8)) * lim) >> 12;
        if (dz >= 0) {
            if (t < dz) {
                dz = t;
                side = 1;
                tomba->z = U16_AT(c, 0x34) + t;
            }
        } else {
            if (dz < t) {
                dz = t;
                side = 0;
                tomba->z = U16_AT(c, 0x34) + t;
            }
        }
    }
    sx = (rsin(S16_AT(c, 0xA)) * dz) >> 12;
    sy = (rsin(S16_AT(c, 8)) * dz) >> 12;
    tomba->x = U16_AT(c, 0x2C) + sx;
    if (tomba->forcedOrientation == 3) {
        y = U16_AT(PARTS((u8 *)actor)[idx], 0x30) - AS_U16(tomba->bodyHeight) - AS_U16(actor->heightOffset);
    } else {
        y = U16_AT(c, 0x30) - sy - (AS_U16(tomba->bodyHeight) + 0x64);
    }
    if (tomba->y < y) {
        return;
    }
    if (tomba->airState & 1) {
        return 0;
    }
    if (tomba->forcedOrientation == 1) {
        D_800BF840 = 0x46;
    }
    tomba->y = y;
    f_ApplyTombaSupportedContactState(tomba);
    ang = U16_AT(c, 8);
    if ((ang & 0xFFF) > 0x800) {
        tomba->targetYaw = ang - 0x1000;
    } else {
        tomba->targetYaw = ang;
    }
    actor->onGround = 4;
    {
        s32 f = g_ScriptedInteractionMode;
        actor->speed = -dz;
        if (f != 0) {
            return;
        }
    }
    if (tomba->forcedOrientation != 1) {
        return;
    }
    if (tomba->interaction != 0) {
        return;
    }
    if (tomba->animation == 0x14) {
        return;
    }
    if (side != tomba->facing) {
        return;
    }
    D_1F800196 = AS_U16(tomba->planeYaw);
    tomba->unk61 = 0x41;
    tomba->state = 1;
    tomba->subState = 0xE;
    tomba->step = 0;
    tomba->subStep = 0;
    tomba->supportState = 0;
    tomba->flags |= 4;
}

extern s16 D_1F80018C_s16;
extern s16 D_1F80018E_s16;
extern u8 *D_1F800184_u8Ptr;
extern s16 D_1F800188;
extern s16 D_1F80018A;
static inline void land_inl(Tomba *tomba, s32 y)
{
    POS_Y(tomba) = y << 16;
    f_ApplyTombaSupportedContactState(tomba);
}
/* Primary Tomba-versus-type-0 cylinder solver. It resolves radial, underside, and top overlap, updates
 * facing/contact state, and arms plane switching when Tomba stands near an alternate part. */
s32 f_ResolveTombaActorCylinderContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, m;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return 0;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    ah = tomba->heightOffset; bh = actor->heightOffset; h = ah + bh;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return 0;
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
    if (s < k || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
        tomba->x = U16_AT(c, 0x2C) + m;
        tomba->z = U16_AT(c, 0x34) - (t >> 12);
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        if (actor->behaviour >= 2 && tomba->state == 1 && tomba->subState != 0x13) {
            s32 d = g_ContactAngle;
            tomba->subState = 0x13;
            tomba->step = 0;
            tomba->subStep = 0;
            tomba->hitAngle = d >> 4;
        }
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            return 0;
        }
        land_inl(tomba, S32_AT(c, 0x30) + f);
        if ((actor->unk60 & 2) && (s16)r < 0x51) {
            s16 v;
            u8 *q;
            u16 x;
            do {
                D_1F80018E_s16 = 1;
            } while (0);
            x = MEMBER_AT(u16, c, 0x2C);
            q = actor->parts[1];
            D_1F800184_u8Ptr = actor;
            D_1F800188 = x;
            D_1F80018A = U16_AT(c, 0x34);
            D_1F800196 = D_1F80018C_s16 = (U16_AT(q, 0xA) + 0x400) & 0xFFF;
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        s32 y = S32_AT(c, 0x30) + f;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
        if (tomba->velY < 0) {
            tomba->velY = 0;
        }
    }
    return 3;
}

extern s32 g_ContactAngle_s32_2;
/* Tomba-versus-type-3 cylinder solver with interaction effects. It pushes side contacts, starts
 * hit/interaction animations when applicable, or establishes standing contact and actor force on top overlap. */
s32 f_ResolveTombaInteractiveCylinderContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;
    s32 o;

    o = 0;
    if (actor->subtype == 5) {
        o = -70;
    }
    dx = tomba->x - (U16_AT(c, 0x2C) + o);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    /* Inside the circle? And within the height? */
    if (r > tomba->radius + actor->radius) {
        return 0;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    ah = tomba->heightOffset; bh = actor->heightOffset; h = ah + bh;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        /* s = how deep from the side, e - dy = how deep from above or below: the smaller one decides. */
        f = e = (actor->height - bh) + (tomba->height - ah);
    }
    ang = ratan2(-dz, dx);
    s = tomba->radius + actor->radius - (s16)r;
    g_ContactAngle_s32_2 = ang;
    /* From the side: push him out. */
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle_s32_2) * (tomba->radius + actor->radius);
        tomba->x = m + (U16_AT(c, 0x2C) + o);
        tomba->z = U16_AT(c, 0x34) - (t >> 12);
        tomba->unk60 = 1;
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32_2, tomba->planeYaw, 1) + 2;
        if (f_TestWrappedAngleSide(tomba->rotY, (s16)g_ContactAngle_s32_2, 0) != 0) {
            /* This thing hits him (action 0x13). */
            if (actor->contactSide == 1) {
                if (tomba->state == 1 && tomba->subState != 0x13) {
                    s32 d = g_ContactAngle_s32_2;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = d >> 4;
                }
            } else if (tomba->dashing != 0) {
                /* He ran into it fast: he bounces off, and it learns from which side. */
                if (D_1F800098 != 1) {
                    goto ret1;
                }
                if (tomba->speed < 0) {
                    dx = -tomba->speed;
                } else {
                    dx = tomba->speed;
                }
                if (dx <= 0x1A00) {
                    goto ret1;
                }
                if (tomba->state != 1) {
                    goto ret1;
                }
                if (tomba->subState != 0x13) {
                    s32 d2 = g_ContactAngle_s32_2;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = d2 >> 4;
                    g_ContactAngle_s32_2 = (g_ContactAngle_s32_2 - 0x400) & 0xFFF;
                    if (g_ContactAngle_s32_2 < 0x800) {
                        actor->hitAngle = 2;
                    } else {
                        actor->hitAngle = 3;
                    }
                }
            }
        }
    ret1:
        return 1;
    }
    /* From above: he stands on it. */
    if (tomba->airState & 1) {
        return 0;
    }
    tomba->onGround = 1;
    POS_Y(tomba) = (S32_AT(c, 0x30) + f) << 16;
    actor->speed = tomba->speed;
    actor->onGround = 1;
    /* It throws him up (action 0x17); with the jump button held, higher. */
    if (actor->unk62 != 0 && !(tomba->flags & 4) && tomba->airState == 2 && tomba->state < 2) {
        if (f_IsJumpButtonHeld() != 0) {
            tomba->airState = 0;
            actor->behaviour = 2;
            tomba->unk148 = 0;
            tomba->unk50 = 0;
            tomba->subState = 0x17;
            tomba->step = 0;
            tomba->subStep = 0;
            goto done;
        }
        if (tomba->subState != 0x17 || tomba->velY > 0x2C00) {
            tomba->airState = 0;
            actor->behaviour = 1;
            tomba->unk148 = 0;
            tomba->unk50 = 0;
            tomba->subState = 0x17;
            tomba->step = 0;
            tomba->subStep = 0;
            goto done;
        }
    }
    f_ApplyTombaSupportedContactState(tomba);
    actor->behaviour = 0;
done:
    return 2;
}

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } T;
extern s32 f_ClassifyActiveColliderPartCylinderContact();
static inline s32 seesaw(Actor *actor, Actor *other)
{
    u8 *c = other->parts[1];
    s16 dx = AS_U16(actor->x) - U16_AT(c, 0x2C);
    s16 dz = AS_U16(actor->z) - U16_AT(c, 0x34);
    s32 sp;

    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > actor->radius + 0x244) {
        return 0;
    }
    if (actor->y < (s16)(U16_AT(c, 0x30) - ((rsin(S16_AT(c, 8)) * dz) >> 12) - (AS_U16(actor->heightOffset) + 0x50))) {
        return 0;
    }
    if (S16_AT(other, 0x78) != 0) {
        return 1;
    }
    other->onGround = 4;
    if (actor->behaviour != 0) {
        sp = 0x1200;
    } else {
        sp = 0x800;
    }
    if (dz > 0) {
        other->velX = -sp;
    } else {
        other->velX = sp;
    }
    return 1;
}
/* Resolves an active collider against a type-0 actor's primary or alternate part. It includes seesaw-specific
 * impulse handling, derives type-specific hit codes, applies impact and sound, and stops the scan. */
void f_ResolveActiveColliderType0Contact(Actor *actor, Actor *other)
{
    u8 *q = (u8 *)&actor->unk60;
    s32 idx;
    s32 r;

    /* The thing Tomba rides at the moment has a test of its own. */
    if (g_SeesawMovementAxis != 0 && D_1F800184_u8Ptr == other) {
        if (seesaw(actor, other)) {
            f_PlaySoundEffect(0x82, 0, 0);
            f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
            goto end;
        }
    }
    idx = 2;
    r = f_ClassifyActiveColliderPartCylinderContact(actor, other, other->parts[2]);
    /* It has one or two barrels (parts 2 and 3): is one of them hit? */
    if (r < 0) {
        if (!(AS_U16(other->unk60) & idx)) {
            return;
        }
        idx = 3;
        r = f_ClassifyActiveColliderPartCylinderContact(actor, other, other->parts[3]);
        if (r < 0) {
            return;
        }
    }
    if (g_SeesawMovementAxis != 0) {
        f_ApplyActiveColliderImpactResponse(actor, other, ((T *)other)->parts[idx], 0);
    } else {
        /* The weapon stays on it: put it at its surface. */
        if (actor->contactSide == 0x10) {
            switch ((s32)(actor->animation >> 1)) {
            case 2:
            case 3:
                if (r == 3) {
                    u8 *p = (u8 *)other + idx * 4;
                    actor->x = U16_AT(PTR_AT(p, 0xC0), 0x2C);
                    actor->z = U16_AT(PTR_AT(p, 0xC0), 0x34);
                    actor->y = AS_U16(actor->heightOffset) + (U16_AT(PTR_AT(p, 0xC0), 0x30) + (AS_U16(other->height) - AS_U16(other->heightOffset)));
                    break;
                }
            case 0:
            case 1:
                {
                    s32 x = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
                    s32 z = rsin(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius);
                    u8 *p = (u8 *)other + idx * 4;
                    actor->x = U16_AT(PTR_AT(p, 0xC0), 0x2C) + x;
                    actor->z = U16_AT(PTR_AT(p, 0xC0), 0x34) - (z >> 12);
                }
                break;
            }
        } else {
            /* r: 1 from the side, 2 from above, 3 from below. */
            switch (actor->animation) {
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
            case 1: /* From the side: where on the barrel, high (7), middle (5) or low (6)? */
                {
                    s32 d = AS_U16(actor->y) - U16_AT(((T *)other)->parts[idx], 0x30);
                    s16 ad;
                    s16 sd;
                    s32 v;
                    sd = d;
                    ad = d;
                    if (sd < 0) {
                        ad = -d;
                    }
                    if (ad < (s16)AS_U16(other->heightOffset) >> 2) {
                        other->unk47 = 5;
                    } else if (sd < 0) {
                        other->unk47 = 7;
                    } else {
                        other->unk47 = 6;
                    }
                    other->animation = g_ContactAngle >> 4;
                }
                break;
            case 2:
                other->unk47 = 3;
                break;
            case 3:
                other->unk47 = 2;
                break;
            }
            /* A strong blow. */
            if (actor->behaviour != 0) {
                other->unk47 |= 0x80;
            }
            other->hitAngle = idx;
        }
        f_ApplyActiveColliderImpactResponse(actor, other, ((T *)other)->parts[idx], 0x1200);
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
static inline void inl_80111710(Actor *actor)
{
    u8 **l = g_ActorListA;
    Actor *p;
    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p->flags & 1) && p->variant == 8) {
            f_SnapActorOntoCylinderTop(actor, p);
        }
    }
}
/* Resolves one candidate actor against the active A00 collision lists. Type-3 entries use the shared contact
 * helper, type-0 entries test one or two model parts, and type-8 entries receive the secondary collision
 * update. */
void f_ResolveActorAgainstA00CollisionLists(Actor *actor) {
    u8 **l = g_ActorListB;
    Actor *p;
    s32 r;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p->flags & 1) {
            if (p->variant == 3) {
                f_SnapActorOntoCylinderTop(actor, p);
            } else if (p->variant == 0) {
                switch (f_ResolveActorPartCylinderContactClass(actor, p, AS_S32(p->parts[2]), 0)) {
                case 0:
                    if (p->unk60 & 2) {
                        if (f_ResolveActorPartCylinderContactClass(actor, p, AS_S32(p->parts[3]), 0) == 2) {
                            goto hit;
                        }
                    }
                    break;
                case 2:
                hit:
                    actor->contactSide = p->behaviour;
                    g_ActorLoopCount = 0;
                    break;
                default:
                    g_ActorLoopCount = 0;
                    break;
                }
            }
        }
    }
    inl_80111710(actor);
}

typedef struct { u8 pad[0xC0]; u8 *part[1]; } PairParts;
extern u8 g_ActorLoopCount2;
#define PART_992a(x, i) (((PairParts *)(x))->part[i])
/* Nested actor-pair collision pass over the two prepared A00 actor lists. It dispatches by collision type,
 * including type-0 parts, type-3 actors, compound type-0x10 actors, and Net Bridge contacts. */
void f_ResolveA00ActorPairContacts(void) {
    u8 **la = g_ActorListA;
    u8 **lb;
    Actor *a;
    Actor *b;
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
        if (a->flags != 2 && !(a->flags & 8)) {
            lb = g_ActorListB;
            for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
                b = *lb++;
                g_ActorLoopCount--;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 0:
                        f_ResolveActorPairType0Contact(a, b);
                        break;
                    case 1:
                        if (f_PushActorOutsidePartCylinder(a, b, AS_S32(b->parts[0])) != 0) {
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 3:
                        m = 0; if (a->variant == 3) { m = 1; } if (f_ResolveActorPairType3Contact(a, b, AS_S32(b->parts[0]), m) != 0) {
                            if (a->variant == 3 && b->contactSide == 1) {
                                a->flags = 3;
                                t = g_ContactAngle;
                                a->state = 2;
                                a->subState = 0;
                                a->step = 0;
                                a->hitAngle = t >> 4;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 5:
                        for (j = 0; j < 2; j++) {
                            if (f_ResolveActorPartCylinderContactClass(a, b, PART_992a((u8 *)b, j), 0) != 0) {
                                g_ActorLoopCount = 0;
                                break;
                            }
                        }
                        break;
                    case 6:
                        f_ResolveActorOnNetBridge(a, b);
                        break;
                    case 16:
                        for (i = 2; i < b->partFrame - 1; i++) {
                            c = PART_992a((u8 *)b, i);
                            if (S16_AT(c, 0x16) == 2) {
                                break;
                            }
                            if (i == b->partFrame - 2 && S16_AT(PART_992a((u8 *)b, b->partFrame - 1), 0x16) == 0) {
                                m = 0; if (a->variant == 3) { m = 1; } if (f_ResolveActorPartCylinderContactClass(a, b, c, m) != 0) {
                                    b->onGround = 1;
                                    b->unk47 = f_TestWrappedAngleSide((s16)g_ContactAngle, a->rotY, 1);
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
    Actor *a;
    Actor *b;

    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorLoopCount2 >= 2) {
        l = g_ActorListA;
        for (g_ActorLoopCount2--; g_ActorLoopCount2 != 0; g_ActorLoopCount2--) {
            a = *l++;
            if (a->flags != 2 && a->flags != 7) {
                g_ActorLoopCount = g_ActorLoopCount2;
                m = l;
                while (g_ActorLoopCount != 0) {
                    b = *m;
                    g_ActorLoopCount--;
                    m++;
                    if (b->flags != 2 && b->flags != 7) {
                        switch (a->variant) {
                        case 3:
                        case 7:
                            if (b->variant == 8) {
                                f_ResolveActorPairCylinderContactClass(a, b, 0);
                            }
                            break;
                        case 8:
                            switch (b->variant) {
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
static inline void inl_GoldenCrab(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    s32 v;

    if (r < 0) {
        return;
    }
    g_ActorLoopCount = 0;
    if (g_GameState_u8Array_2[0x175] == 6 && tomba->unk144 == 1) {
        if (r < 2) {
            f_StartActorImpactOrTombaRebound(actor, -0x7FFF, 0x10, 0x20);
            return;
        }
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (tomba->flags & 6) {
        return;
    }
    if (tomba->unk144 >= 2) {
        return;
    }
    if (tomba->supportKind != 0) {
        return;
    }
    if (g_GameState_u8Array_2[0x175] != 6) {
        f_QueueResourceMessage(0x2A, 0x41);
    }
    v = g_ContactAngle;
    tomba->state = 2;
    tomba->subState = 2;
    tomba->flags = 3;
    tomba->step = 0;
    tomba->recoveryTimer = 0x78;
    tomba->hitAngle = v >> 4;
}
/* Scans Tomba against special A00 actor types not handled by the normal contact pass. It includes the Golden
 * Crab interaction and custom message, plus type-specific handlers for quest, hazard, and compound actors. */
void f_ResolveTombaQuestAndSpecialContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *p;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p->flags & 1) {
            if (p->allocClass == 9) {
                if (!(AS_S16(tomba->appearanceFlags) & 0x8200)) {
                    f_ResolveTombaPlaneSwitchActorContact(tomba, p);
                }
            } else {
                switch (p->variant) {
                case 3:
                    f_ResolveTombaSpecialCylinderContact(tomba, p);
                    break;
                case 7:
                    f_ResolveTombaType7ActorContact(tomba, p);
                    break;
                case 4:
                    inl_GoldenCrab(tomba, p);
                    break;
                case 0xF:
                case 0x14:
                case 0x56:
                    f_ResolveTombaConfiguredActorContact(tomba, p, 0);
                    break;
                case 8:
                    f_ResolveTombaType8ActorContact(tomba, p);
                    break;
                case 0x13:
                    f_ResolveTombaType13ActorContact(tomba, p);
                    break;
                case 0x2F:
                    f_ResolveTombaConfiguredActorContact(tomba, p, 2);
                    break;
                }
            }
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
extern s16 D_1F80018E;
/* f_ResolveTombaPlaneSwitcherCylinderContact, inlined */
static inline void inl_80114F94(Tomba *tomba, Actor *actor) {
    actor->onGround = 0;
    if (tomba->forcedOrientation != 0) {
        if (D_1F800184_u8Ptr == actor) {
            f_ResolveTombaSelectedCompoundContact(tomba, actor, actor->parts[1]);
        }
        return;
    }
    switch (f_ResolveTombaActorCylinderContact(tomba, actor, actor->parts[2])) {
    case 2:
        actor->onGround = 1;
        if (D_1F80018E != 0) {
            D_1F80018E = 0x10;
        }
        break;
    case 0:
        if ((actor->unk60 & 2) && f_ResolveTombaActorCylinderContact(tomba, actor, actor->parts[3]) == 2) {
            actor->onGround = 0x81;
            if (D_1F80018E != 0) {
                D_1F80018E = 0x20;
            }
        }
        break;
    }
}
/* f_ResolveTombaDualBoxPartContact, inlined */
static inline void inl_80114664(Tomba *tomba, Actor *actor) {
    actor->onGround = 0;
    switch (f_ResolveTombaBoxPartContact(tomba, actor, actor->parts[1], 1)) {
    case 0:
        break;
    case 2:
        goto hit;
    }
    switch (f_ResolveTombaBoxPartContact(tomba, actor, actor->parts[0], 0)) {
    case 0:
        break;
    case 2:
    hit:
        actor->onGround = 1;
        break;
    }
}
/* f_ResolveTombaMultipartActorContact, inlined */
static inline void inl_ResolveTombaMultipartActorContact(Tomba *tomba, PartsOwner *b) {
    s32 i;

    for (i = 2; i < b->pad[8] - 1; i++) {
        if (S16_AT(b->parts[i], 0x16) == 2) {
            return;
        }
        if (i == b->pad[8] - 2 && S16_AT(b->parts[b->pad[8] - 1], 0x16) == 0) {
            if (f_TestActorAgainstPartCylinderOverlap(tomba, b, b->parts[i]) != 0) {
                b->pad[0x29] = 1;
                b->pad[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->rotY, 1);
                return;
            }
        } else if (f_ResolveActorAgainstPartCylinderContact(tomba, b, b->parts[i]) != 0) {
            return;
        }
    }
}
/* Primary Tomba-to-actor collision dispatcher for the prepared active actor list. It routes actor types
 * through ordinary, compound, moving-platform, plane-switch, bridge, and special A00 contact helpers. */
void f_ResolveTombaActorContacts(Tomba *tomba) {
    u8 **p;
    Actor *b;

    p = g_ActorListB;
    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *p;
        g_ActorLoopCount--;
        p++;
        if (b->flags & 1) {
            switch (b->variant) {
            case 0:
                inl_80114F94(tomba, b);
                break;
            case 1:
                f_ResolveActorAgainstPartCylinderContact(tomba, b, b->parts[0]);
                break;
            case 2:
            case 4:
            case 7:
                f_ResolveTombaRotatedPartContact(tomba, b, b->parts[0]);
                break;
            case 3:
                f_ResolveTombaInteractiveCylinderContact(tomba, b, b->parts[0]);
                break;
            case 5:
                do {
                    do {
                        inl_80114664(tomba, b);
                    } while (0);
                } while (0);
                break;
            case 6:
                f_ResolveTombaOnNetBridge(tomba, b);
                break;
            case 8:
                f_ResolveTombaOrientedWallContact(tomba, b, b->parts[0]);
                break;
            case 14:
            case 15:
                f_ArmTombaFacingInteraction44(tomba, b);
                break;
            case 16:
                inl_ResolveTombaMultipartActorContact(tomba, (PartsOwner *)b);
                break;
            case 17:
                f_ResolveTombaCircularPartContact(tomba, b, b->parts[1]);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(tomba, b);
                break;
            case 18:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 24:
            case 44:
                f_TestAndMarkTombaActorCylinderOverlap(tomba, b);
                break;
            case 101:
                f_ResolveTombaType65ActorContact(tomba, b);
                break;
            case 9:
            case 50:
            case 75:
                f_ArmTombaFacingInteraction45(tomba, b);
                break;
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
/* Walks the linked list at g_ActiveWorldActors and resolves each enabled active collider against the prepared
 * static/platform actor list. Successful blocking contacts stop the current candidate scan. */
void f_ResolveActiveColliderStaticContacts(void) {
    Actor *a;
    Actor *b;
    u8 **lb;

    if (*(s16 *)&g_ActorListACount == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            lb = g_ActorListA;
            for (g_ActorLoopCount = g_ActorListACount; g_ActorLoopCount != 0;) {
                b = *lb++;
                g_ActorLoopCount--;
                if (b->flags & 1) {
                    switch (b->variant) {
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
                            b->hitAngle = 1;
                            b->animation = a->rotY >> 4;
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
    Actor *a;
    Actor *b;
    u8 **lb;
    s32 i;
    u8 *c;
    s32 t;

    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            lb = g_ActorListB;
            for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
                b = *lb++;
                g_ActorLoopCount--;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 0:
                        if (a->variant == 0 || b != PTR_AT(GetTombaActor(), 0x158)) {
                            f_ResolveActiveColliderType0Contact(a, b);
                        }
                        break;
                    case 1:
                        if (a->variant == 0 || b != PTR_AT(GetTombaActor(), 0x158)) {
                            f_ResolveActiveColliderPartContact(a, b, CPART_225d((u8 *)b, 0), 0x1200);
                        }
                        break;
                    case 2:
                    case 4:
                    case 7:
                        f_ResolveActiveColliderRotatedPartContact(a, b, CPART_225d((u8 *)b, 0));
                        break;
                    case 6:
                        f_CheckNetBridgeImpact(a, b);
                        break;
                    case 17:
                        f_ResolveActiveColliderConfiguredPartContact(a, b, CPART_225d((u8 *)b, 1), 0x200);
                        break;
                    case 3:
                        if (f_TestActorAgainstPartCylinderBounds(a, b, CPART_225d((u8 *)b, 0)) != 0) {
                            f_ApplyActiveColliderImpactResponse(a, b, CPART_225d((u8 *)b, 0), 0x400);
                            t = g_ContactAngle;
                            b->hitAngle = 1;
                            b->animation = t >> 4;
                            if (a->behaviour != 0) {
                                b->hitAngle = 0x81;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 5:
                        f_ResolveActiveColliderCompoundPartContact(a, b);
                        break;
                    case 8:
                        f_ResolveActiveColliderOrientedWallContact(a, b, CPART_225d((u8 *)b, 0));
                        break;
                    case 16:
                        for (i = 2; i < b->partFrame; i++) {
                            c = CPART_225d((u8 *)b, i);
                            if (S16_AT(c, 0x16) == 2) {
                                break;
                            }
                            if (f_TestActorAgainstPartCylinderOverlap(a, b, c) != 0) {
                                f_ApplyActiveColliderImpactResponse(a, b, CPART_225d((u8 *)b, i), 0);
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
                            b->flags = 2;
                            b->state = 2;
                            b->subState = 0;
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
        f_ResolveTombaQuestAndSpecialContacts(tomba);
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            f_ResolveTombaActorContacts(tomba);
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
    f_EnforceA00TombaBoundsAndInteriorExit(tomba);
}

/* f_ResolveTombaPrimaryCircularSupportContact, inlined */
static inline void inl_PrimaryCircularSupportContact(Tomba *tomba, u8 *b) {
    s16 t;

    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
        b[0x29] = 1;
        t = S16_AT(b, 0x80) + tomba->radius;
        tomba->supportKind = 1;
        tomba->unk15C = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t - 0xC;
    }
}
/* f_ResolveTombaDualCircularSupportContact, inlined */
static inline void inl_DualCircularSupportContact(Tomba *tomba, u8 *b) {
    if (f_CheckTombaCircularPlatformContact(tomba, b, PTR_AT(b, 0xC8)) != 0) {
        D_1F800080_u8Ptr = b;
        tomba->unk15C = 0;
        tomba->supportKind = 1;
        b[0x29] = 1;
    } else if ((U16_AT(b, 0x60) & 2) && f_CheckTombaCircularPlatformContact(tomba, b, PTR_AT(b, 0xCC)) != 0) {
        D_1F800080_u8Ptr = b;
        tomba->unk15C = 1;
        tomba->supportKind = 1;
        b[0x29] = 0x81;
    }
}
/* f_ResolveTombaSecondaryPartSideContact, inlined */
static inline void inl_SecondaryPartSideContact(Tomba *tomba, u8 *b) {
    u16 t, u;

    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC4)) != 0 && tomba->facing == 0) {
        if (S32_AT(PTR_AT(b, 0xC4), 0x2C) - S16_AT(b, 0x80) >= tomba->x) {
            tomba->supportOffsetY = 20;
            t = U16_AT(b, 0x80);
            u = tomba->radius;
            tomba->supportKind = 2;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            tomba->supportDistance = -(t + u);
        }
    }
}
/* f_ResolveTombaRotatedCircularSupportContact, inlined */
static inline void inl_RotatedCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(tomba, b, *(void **)(b + 0xC0)) != 0) {
        tomba->supportKind = 3;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}
/* f_ResolveTombaMultipartSupportContact, inlined */
static inline s32 inl_MultipartSupportContact(Tomba *tomba, u8 *b) {
    s32 i;

    for (i = 2; i < b[8] - 1; i++) {
        if (*(s16 *)(((u8 **)(b + 0xC0))[i] + 0x16) > 0) {
            return 0;
        }
        if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, ((u8 **)(b + 0xC0))[i]) != 0) {
            tomba->supportKind = 5;
            tomba->unk15C = 1;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            return 1;
        }
    }
    return 0;
}
/* f_ResolveTombaSecondaryCircularSupportContact, inlined */
static inline void inl_SecondaryCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC4)) != 0) {
        b[0x29] = 1;
        tomba->supportKind = 3;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}
/* Scans the prepared dynamic actor list for a platform or compound part supporting/overlapping Tomba. It
 * records the actor, contact part, correction offsets and contact-state code, then stops on the first
 * accepted support. */
u8 *f_FindTombaSupportActor(Tomba *tomba)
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
                inl_DualCircularSupportContact(tomba, p);
                break;
            case 1:
                inl_PrimaryCircularSupportContact(tomba, p);
                break;
            case 2:
            case 4:
            case 7:
                inl_RotatedCircularSupportContact(tomba, p);
                break;
            case 0x11:
                inl_SecondaryCircularSupportContact(tomba, p);
                break;
            case 5:
                inl_SecondaryPartSideContact(tomba, p);
                break;
            case 8:
                f_ResolveTombaOrientedPlatformContact(tomba, p, PTR_AT(p, 0xC0));
                break;
            case 0x10:
                inl_MultipartSupportContact(tomba, p);
                break;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern s8 g_TombaSupportTransitionClass_s8Array[];
void f_StartTombaHazardReaction(void *arg0) {
    if ((U8_AT(arg0, 0x181) == 0) && ((U8_AT(arg0, 0x146) != 4) || (*((u8 *)g_TombaSupportTransitionClass_s8Array) == 0))) {
        S16_AT(arg0, 0x6A) = 0;
        if (U8_AT(arg0, 5) == 6) {
            U8_AT(arg0, 5) = 0x32U;
            U8_AT(arg0, 0x149) = (u8) ((U8_AT(arg0, 0x149) & 1) | 2);
        } else {
            U8_AT(arg0, 5) = 0x1DU;
            S8_AT(arg0, 6) = 0;
        }
        S8_AT(arg0, 4) = 1;
        S8_AT(arg0, 7) = 0;
        if (U8_AT(arg0, 0x144) == 1) {
            U8_AT(arg0, 0x144) = 0U;
        }
    }
}

extern u8 g_InteriorTransition;
extern u8 D_8014A258[];
/* Tests Tomba against the actor's primary circular support part. On contact it records support class 1, part
 * index 0, radial offset, and the accepted actor. */
void f_ResolveTombaPrimaryCircularSupportContact(Tomba *tomba, u8 *b) {
    s16 t;

    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
        b[0x29] = 1;
        t = S16_AT(b, 0x80) + tomba->radius;
        tomba->supportKind = 1;
        tomba->unk15C = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t - 0xC;
    }
}

extern s16 g_ContactAngle_s16;
/* Scans active actors for contact with the Rare Fish pickup and records the collision side in pickup+0x2B. */
void f_ResolveRareFishCollision(Actor *actor) {
    Actor *p;
    s32 r;

    for (p = g_ActiveWorldActors; p != NULL; p = p->next) {
        if ((p->flags & 1) && p->hitAngle == 0) {
            if (f_TestActorCylinderOverlap(p, actor) != 0) {
                if (f_TestWrappedAngleSide(0, g_ContactAngle_s16, 0) != 0) {
                    actor->hitAngle = 4;
                } else {
                    actor->hitAngle = 2;
                }
                f_ApplyActiveColliderImpactResponse(p, actor, 0, 0);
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
void f_ResolveTombaDualCircularSupportContact(Tomba *tomba, u8 *b) {
    if (f_CheckTombaCircularPlatformContact(tomba, b, PTR_AT(b, 0xC8)) != 0) {
        D_1F800080_u8Ptr = b;
        tomba->unk15C = 0;
        tomba->supportKind = 1;
        b[0x29] = 1;
    } else if ((U16_AT(b, 0x60) & 2) && f_CheckTombaCircularPlatformContact(tomba, b, PTR_AT(b, 0xCC)) != 0) {
        D_1F800080_u8Ptr = b;
        tomba->unk15C = 1;
        tomba->supportKind = 1;
        b[0x29] = 0x81;
    }
}

/* Uses a resident special-contact test, then records support class 1, an actor-variant vertical offset,
 * radial offset, and the accepted actor. The resident solver's exact shape is unresolved. */
void f_ResolveTombaSpecialSupportContact(Tomba *tomba, u8 *b) {
    if (f_TestTombaSupportPointAgainstActorBounds(tomba, b) != 0) {
        if (b[3] == 1) {
            tomba->supportOffsetY = -0x58;
        } else {
            tomba->supportOffsetY = -0x1E;
        }
        tomba->supportDistance = U16_AT(b, 0x80) + tomba->radius - 12;
        b[0x5E] = 1;
        tomba->supportKind = 1;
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
void f_ResolveActiveColliderBasicActorContact(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        other->hitAngle = 1;
        other->animation = actor->rotY >> 4;
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        g_ActorLoopCount = 0;
    }
}

extern u8 D_800BF9E5_u8;
/* Handles Tomba contact with the Golden Crab actor. Completed progress bounces the actor; otherwise valid
 * contact shows message 0x2A and starts Tomba's timed grabbed/damage state. */
void f_ResolveTombaGoldenCrabContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    s32 v;

    if (r < 0) {
        return;
    }
    g_ActorLoopCount = 0;
    if (D_800BF9E5_u8 == 6 && tomba->unk144 == 1) {
        if (r < 2) {
            f_StartActorImpactOrTombaRebound(actor, -0x7FFF, 0x10, 0x20);
            return;
        }
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (tomba->flags & 6) {
        return;
    }
    if (tomba->unk144 >= 2) {
        return;
    }
    if (tomba->supportKind != 0) {
        return;
    }
    if (D_800BF9E5_u8 != 6) {
        f_QueueResourceMessage(0x2A, 0x41);
    }
    v = g_ContactAngle;
    tomba->state = 2;
    tomba->subState = 2;
    tomba->flags = 3;
    tomba->step = 0;
    tomba->recoveryTimer = 0x78;
    tomba->hitAngle = v >> 4;
}

/* Thin callback adapter that resolves Tomba against the actor's primary rotated cylindrical part. */
s32 f_ResolveTombaRotatedPartContactAdapter(Tomba *tomba, Actor *actor) {
    return f_ResolveTombaRotatedPartContact(tomba, actor, AS_S32(actor->parts[0]));
}

/* Walks the interior parts of a multipart actor. Ordinary parts use the resident Tomba-part solver; the final
 * enabled part uses the basic overlap test and records contact side. */
void f_ResolveTombaMultipartActorContact(Tomba *tomba, PartsOwner *b) {
    s32 i;

    for (i = 2; i < b->pad[8] - 1; i++) {
        if (S16_AT(b->parts[i], 0x16) == 2) {
            return;
        }
        if (i == b->pad[8] - 2 && S16_AT(b->parts[b->pad[8] - 1], 0x16) == 0) {
            if (f_TestActorAgainstPartCylinderOverlap(tomba, b, b->parts[i]) != 0) {
                b->pad[0x29] = 1;
                b->pad[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->rotY, 1);
                return;
            }
        } else if (f_ResolveActorAgainstPartCylinderContact(tomba, b, b->parts[i]) != 0) {
            return;
        }
    }
}

/* Thin callback adapter that resolves Tomba against the actor's primary centered circular part. */
s32 f_ResolveTombaCircularPartContactAdapter(Tomba *tomba, Actor *actor) {
    return f_ResolveTombaCircularPartContact(tomba, actor, AS_S32(actor->parts[1]));
}

/* Tests two actor box parts with opposite correction preference. An underside-class contact marks the actor
 * as contacted. */
void f_ResolveTombaDualBoxPartContact(Actor *actor, Actor *other) {

    other->onGround = 0;
    switch (f_ResolveTombaBoxPartContact(actor, other, other->parts[1], 1)) {
    case 0:
        break;
    case 2:
        goto hit;
    }
    switch (f_ResolveTombaBoxPartContact(actor, other, other->parts[0], 0)) {
    case 0:
        break;
    case 2:
    hit:
        other->onGround = 1;
        break;
    }
}

/* Tests an active collider against each enabled part of a multipart actor. The first hit applies impact,
 * plays sound 0x8D, and stops the current candidate scan. */
void f_ResolveActiveColliderMultipartActorContact(Actor *actor, Actor *other) {
    s32 i;

    for (i = 2; i < other->partFrame; i++) {
        if (S16_AT((other->parts)[i], 0x16) == 2) {
            return;
        }
        if (f_TestActorAgainstPartCylinderOverlap(actor, other, (other->parts)[i]) != 0) {
            f_ApplyActiveColliderImpactResponse(actor, other, (other->parts)[i], 0);
            f_PlaySoundEffect(0x8D, 0, 0);
            g_ActorLoopCount = 0;
            return;
        }
    }
}

/* Runs the resident basic overlap test, applies the shared impact response with no explicit part, and stops
 * the candidate scan. */
void f_ResolveActiveColliderBasicContact(Actor *actor, M2C_UNK arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        f_ApplyActiveColliderImpactResponse(actor, arg1, 0, 0);
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

/* Tests the actor's secondary support part and accepts only contact from its negative horizontal side. It
 * records support class 2 and the corresponding negative radial offset. */
void f_ResolveTombaSecondaryPartSideContact(Tomba *tomba, u8 *b) {
    u16 t, u;

    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC4)) != 0 && tomba->facing == 0) {
        if (S32_AT(PTR_AT(b, 0xC4), 0x2C) - S16_AT(b, 0x80) >= tomba->x) {
            tomba->supportOffsetY = 20;
            t = U16_AT(b, 0x80);
            u = tomba->radius;
            tomba->supportKind = 2;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            tomba->supportDistance = -(t + u);
        }
    }
}

extern void *D_1F800080;
/* Tests the actor's primary rotated circular part and records support class 3 and the accepted actor on
 * contact. */
void f_ResolveTombaRotatedCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(tomba, b, *(void **)(b + 0xC0)) != 0) {
        tomba->supportKind = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

/* Scans the enabled interior parts of a multipart actor for Tomba support. It records support class 5 and
 * part index 1, returning one on the first accepted part. */
s32 f_ResolveTombaMultipartSupportContact(Tomba *tomba, u8 *b) {
    s32 i;

    for (i = 2; i < b[8] - 1; i++) {
        if (*(s16 *)(((u8 **)(b + 0xC0))[i] + 0x16) > 0) {
            return 0;
        }
        if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, ((u8 **)(b + 0xC0))[i]) != 0) {
            tomba->supportKind = 5;
            tomba->unk15C = 1;
            D_1F800080_s32 = (s32)b;
            g_ActorLoopCount = 0;
            return 1;
        }
    }
    return 0;
}

/* Tests Tomba against the actor's secondary circular support part. A hit marks the actor and records support
 * class 3. */
void f_ResolveTombaSecondaryCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC4)) != 0) {
        b[0x29] = 1;
        tomba->supportKind = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

/* Walks a multipart target for actor-pair collision. Ordinary parts use the resident pair solver; the final
 * enabled part uses the type-3 solver and records target contact side. */
void f_ResolveActorPairMultipartContact(Actor *actor, PartsOwner *b) {
    s32 i;

    for (i = 2; i < b->pad[8] - 1; i++) {
        if (S16_AT(b->parts[i], 0x16) == 2) {
            return;
        }
        if (i == b->pad[8] - 2 && S16_AT(b->parts[b->pad[8] - 1], 0x16) == 0) {
            if (f_ResolveActorPartCylinderContactClass(actor, b, b->parts[i], actor->variant == 3) != 0) {
                b->pad[0x29] = 1;
                b->pad[0x47] = f_TestWrappedAngleSide((s16)g_ContactAngle, actor->rotY, 1);
                return;
            }
        } else if (f_PushActorOutsidePartCylinder(actor, b, b->parts[i]) != 0) {
            return;
        }
    }
}

/* Tests a moving actor against the target's primary and optional secondary parts. A top-contact class copies
 * the target's surface state to the moving actor and stops the scan. */
void f_ResolveActorPairDualPartTopContact(Actor *actor, Actor *other) {
    s32 r = f_ResolveActorPartCylinderContactClass(actor, other, other->parts[2], 0);

    if (r != 0) {
        if (r == 2) {
            actor->contactSide = other->behaviour;
        }
        g_ActorLoopCount = 0;
    } else if (other->unk60 & 2) {
        if (f_ResolveActorPartCylinderContactClass(actor, other, other->parts[3], 0) == 2) {
            actor->contactSide = other->behaviour;
            g_ActorLoopCount = 0;
        }
    }
}

extern u8 *D_8014C804_u8Ptr;
extern u16 D_8014C800;
/* Thin actor-pair callback that tests the target's primary part and stops the candidate scan on contact. */
void f_ResolveActorPairPrimaryPartContact(Actor *actor, Actor *other) {
    if (f_PushActorOutsidePartCylinder(actor, other, other->parts[0]) != 0) {
        g_ActorLoopCount = 0;
    }
}

/* Uses the type-3 cylindrical pair solver. Supported moving actors enter their contact-reaction lifecycle
 * facing the target, then the candidate scan stops. */
void f_ResolveActorPairInteractiveCylinderContact(Actor *actor, Actor *other) {
    s32 k = 3;

    if (f_ResolveActorPairType3Contact(actor, other, other->parts[0], actor->variant == k) != 0) {
        if (actor->variant == k && other->contactSide == 1) {
            actor->flags = k;
            actor->hitAngle = g_ContactAngle >> 4;
            actor->state = 2;
            actor->subState = 0;
            actor->step = 0;
        }
        g_ActorLoopCount = 0;
    }
}

void f_SelectTownSection(u8 *a, s32 b) {
    if (b == 0) {
        g_AreaSection = 0;
        return;
    }
    if (a[0x2A] >= 0x16 && a[0x2A] < 0x19) {
        g_AreaSection = 8;
        return;
    }
    if (a[0x2A] == 0x22) {
        if (S16_AT(a, 0x2E) >= 0x4753) {
            g_AreaSection = 3;
            return;
        }
        g_AreaSection = 2;
    }
}

extern s8 D_800BF9E5;
void f_ExitTownRoom2WhenTombaPassesEdge(u8 *a) {
    AreaState808_E *g = &g_SceneState_AreaState808_E;

    if (g->unkE != 0 && g->unkF == 2 && S16_AT(a, 0x32) < -0xE74 && S16_AT(a, 0x36) < 0x1451) {
        g_ScriptedInteractionMode = 2;
        g->unk7 = 2;
        g->unk31 = 1;
        g->unk32 = 0x100;
        g_GameplayPhase = 1;
    }
}

/* Clamps Tomba's vertical position to the active A00 floor limit when not exempted by movement flags.
 * Interior 2 additionally enforces the windmill-axis lower bound before ground resolution. */
void f_ClampA00TombaToInteriorFloor(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    u16 lim = U16_AT(g, 0xA);

    switch (g[0xF]) {
    case 2:
        if (g_SeesawMovementAxis != 8) {
            break;
        }
        if (tomba->z < 0x1A05) {
            tomba->z = 0x1A04;
        }
    case 0:
    case 1:
        if (!(tomba->airState & 1) && tomba->y >= (s16)lim - tomba->bodyHeight) {
            tomba->y = lim - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
        }
        break;
    }
}

/* Runs the resident basic actor-overlap test, records target contact class 2 or 4 from the current contact
 * angle, applies impact, and returns one on contact. */
s32 f_ResolveActorPairDirectionalContact(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (f_TestWrappedAngleSide(0, g_ContactAngle_s16, 0) != 0) {
            other->hitAngle = 4;
        } else {
            other->hitAngle = 2;
        }
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        return 1;
    }
    return 0;
}

/* Starts actor lifecycle state 2 after basic contact with Tomba, unless Tomba is already in matching
 * support-class-5 contact with the same actor variant. */
void f_StartActorContactReactionAgainstTomba(Tomba *tomba, Actor *actor) {
    if (tomba->supportKind != 5 || tomba->facing != actor->unk47) {
        if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
            actor->flags = 2;
            actor->state = 2;
            actor->subState = 0;
            actor->step = 0;
        }
    }
}

/* Tests a moving actor against two consecutive target part pointers with the resident actor-pair solver and
 * stops on the first hit. */
void f_ResolveActorPairDualPartContact(Actor *actor, Actor *other) {
    s32 i;

    for (i = 0; i < 2; i++) {
        if (f_ResolveActorPartCylinderContactClass(actor, other, (other->parts)[i], 0) != 0) {
            g_ActorLoopCount = 0;
            return;
        }
    }
}

/* Runs the resident basic overlap test and starts the target actor's lifecycle state 2 on contact, then stops
 * the candidate scan. */
void f_StartTargetActorOnBasicContact(s32 arg0, void *arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        S8_AT(arg1, 0) = 2;
        S8_AT(arg1, 4) = 2;
        S8_AT(arg1, 5) = 0;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

/* Resolves Tomba against the primary and optional secondary cylinder of a plane-switch actor. It records
 * front/back contact flags and arms plane-switch state 0x10 or 0x20. */
void f_ResolveTombaPlaneSwitcherCylinderContact(Tomba *tomba, Actor *actor) {
    actor->onGround = 0;
    if (tomba->forcedOrientation != 0) {
        if (D_1F800184_u8Ptr == actor) {
            f_ResolveTombaSelectedCompoundContact(tomba, actor, actor->parts[1]);
        }
        return;
    }
    switch (f_ResolveTombaActorCylinderContact(tomba, actor, actor->parts[2])) {
    case 2:
        actor->onGround = 1;
        if (D_1F80018E != 0) {
            D_1F80018E = 0x10;
        }
        break;
    case 0:
        if ((actor->unk60 & 2) && f_ResolveTombaActorCylinderContact(tomba, actor, actor->parts[3]) == 2) {
            actor->onGround = 0x81;
            if (D_1F80018E != 0) {
                D_1F80018E = 0x20;
            }
        }
        break;
    }
}

/* Thin callback adapter that passes the actor's primary part to a resident Tomba-contact solver whose exact
 * shape remains unnamed. */
s32 f_ResolveTombaPrimaryPartContactAdapter(Tomba *tomba, Actor *actor) {
    return f_ResolveActorAgainstPartCylinderContact(tomba, actor, AS_S32(actor->parts[0]));
}

/* Thin callback adapter for the actor's primary interactive cylinder. */
s32 f_ResolveTombaInteractiveCylinderContactAdapter(Tomba *tomba, Actor *actor) {
    return f_ResolveTombaInteractiveCylinderContact(tomba, actor, AS_S32(actor->parts[0]));
}

/* Tests broad radial and projected vertical proximity to a reference part. An accepted idle target receives
 * contact state 4 and a signed turn impulse; returns one when within the broad volume. */
s32 f_ApplyA00ActorPairProximityTurn(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz;
    s16 y;
    s32 t;

    dx = U16_AT(a, 0x2E) - U16_AT(c, 0x2C);
    dz = U16_AT(a, 0x36) - U16_AT(c, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > S16_AT(a, 0x80) + 0x244) {
        return 0;
    }
    y = U16_AT(c, 0x30) - ((rsin(S16_AT(c, 8)) * dz) >> 12) - (U16_AT(a, 0x84) + 0x50);
    if (S16_AT(a, 0x32) < y) {
        return 0;
    }
    if (S16_AT(b, 0x78) != 0) {
        return 1;
    }
    b[0x29] = 4;
    t = 0x800;
    if (a[0x5E] != 0) {
        t = 0x1200;
    }
    if (dz > 0) {
        S16_AT(b, 0x48) = -t;
    } else {
        S16_AT(b, 0x48) = t;
    }
    return 1;
}

/* Tests the target's primary part with the resident impact solver. On contact it applies impact, records
 * target facing and front/back contact class, and stops the candidate scan. */
void f_ResolveActorPairImpactContact(Actor *actor, Actor *other)
{
    s32 v;

    if (f_TestActorAgainstPartCylinderBounds(actor, other, other->parts[0]) != 0) {
        f_ApplyActiveColliderImpactResponse(actor, other, other->parts[0], 0x400);
        v = g_ContactAngle;
        other->hitAngle = 1;
        other->animation = v >> 4;
        if (actor->behaviour != 0) {
            other->hitAngle = 0x81;
        }
        g_ActorLoopCount = 0;
    }
}

/* Walks the prepared active-actor candidate array and forwards eligible type 0, selected type 1, type 4, and
 * type 7 actors to the shared A00 collision-list resolver. */
void f_ResolveA00ActiveActorCollisionCandidates(void) {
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
            case 7:
                f_ResolveActorAgainstA00CollisionLists(a);
                break;
            }
        }
    }
}

/* Reads the backdrop layer header, then scrolls the layer with the camera. */
void f_UpdateTilemapLayerScroll(u8 *a)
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
    u16 sx = U16_AT(a, 0x28);
    u16 sy = U16_AT(a, 0x2A);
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
            k = U16_AT(a, 6);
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
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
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
void f_UpdateKainenHouseSceneSpawner(Actor *actor)
{
    s32 vec[4];
    s32 i;
    u8 *p;

    switch (actor->state) {
    case 0:
        if (D_800BF9E0 >= 0x1C) {
            actor->state = 3;
            break;
        }
        for (i = 0; D_80146F0C[i].k >= 0; i++) {
            if (D_80146F0C[i].k == actor->subState) {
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
        if (actor->subState >= 0x1E) {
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
            actor->state = 1;
            S16_AT(actor, 0xA) = 5;
        }
        actor->subState++;
        break;
    case 1:
        if (D_800BF9E0 >= 0x10) {
            actor->state = 3;
            break;
        }
        if (g_InsideWeaponlessInterior != 0) {
            break;
        }
        if (g_SeesawMovementAxis == 1) {
            break;
        }
        S16_AT(actor, 0xA)--;
        if (S16_AT(actor, 0xA) != 0) {
            break;
        }
        ((s16 *)vec)[1] = (rand() & 0x7F) + 0x2731;
        ((s16 *)vec)[3] = -0x831 - (rand() & 0x7F);
        ((s16 *)vec)[5] = 0x17C3 - (rand() & 0x7F);
        f_SpawnTransientEffectAtFixedPosition(0x101, vec, -0x14);
        S16_AT(actor, 0xA) = (rand() & 7) + 2;
        break;
    case 2:
    case 3:
        f_RetireSceneController(actor);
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
void f_SpawnFishermensTownActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    S16_AT(actor, 0x8) = 0;
    e = g_FishermensTownPlacementTablesByScene[mode];
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* e[0xA]: the condition for this one; goto next = leave it out. */
        switch (e[0xA]) {
        case 0:
            break;
        case 1: /* not an actor: a place to come back to (kept at GB00 + 8) */
            U16_AT(GB00(), 8) = U16_AT(e, 4);
            U16_AT(GB00(), 0xA) = U16_AT(e, 6);
            U16_AT(GB00(), 0xC) = U16_AT(e, 8);
            break;
        case 2: /* from here on, tests of events (0xFF = done) and flags of the story */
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
    spawn: /* e: +0 three arguments of the allocator, +3 subtype, +4 position, +0xC its function. */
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
            if (mode != 0) {
                *(u8 **)((u8 *)actor + (S16_AT(actor, 0x8) << 2) + 0xC) = p;
                S16_AT(actor, 0x8)++;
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
extern u8 D_1F800230;
extern u8 g_DemoInputPlaybackActive;
extern u8 D_800BF830;
extern u8 g_InteriorTransitionGate;
/* Updates Fishermen's Town progression triggers. It starts the Gold Fishhook recovery when the barrel state
 * and interaction conditions match, starts the waterfall transition, starts the burning-house event, and
 * clamps two interior boundaries.\n\nEvent ownership atlas: starts 0x02 Go to the Burning House!. */
void f_UpdateFishermensTownProgressTriggers(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *s = g_SceneState_u8Array;
    u8 *g1;
    u8 *g2;
    u8 *g3;
    u8 *g4;

    if (s[0xE] == 0) {
        g1 = (u8 *)&g_GameState;
        if (GS1(0x16F) == 0 && (GS1(0x162) == 0 || GS1(0x162) == 0xFF)) {
            if (f_TryPrepareTombaForInteraction() != 0 && s[0x28] == 0xFF) {
                if (tomba->supportKind == 0) {
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    f_SetTombaAnimationIfChanged(tomba, 2, 6);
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
        if (GS3(0x85) == 0 && GS3(0x179) == 0 && tomba->zone == 0x1F && tomba->z < 0x1ACD && tomba->y < -0xF9F) {
            if (f_TryPrepareTombaForInteraction() != 0 && D_800BF830 == 0xFF) {
                f_BeginScriptedInteractionAudio(1, 2);
                GS3(0x179) = 1;
                f_ConfigureScriptActorConversation(0, 5, 9);
            } else {
                tomba->z = 0x1ACC;
            }
        }
        g4 = (u8 *)&g_GameState;
        if (GS4(0x46) == 0 && g_DemoInputPlaybackActive != 1 && GS4(0x2C) >= 4 && g_InteriorTransitionGate == 0) {
            f_StartEvent(2);
        }
    } else if (s[0xF] == 0) {
        if (tomba->z >= 0x140B) {
            POS_Z(tomba) = 0x140A0000;
            g_TombaZ = tomba->z;
        }
    } else if (s[0xF] == 1) {
        if (tomba->z < 0x226) {
            POS_Z(tomba) = 0x2260000;
            g_TombaZ = tomba->z;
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
void f_UpdateFishermensTownAmbientAudio(Actor *actor)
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
    switch (actor->state) {
    case 0: /* five sources; a voice group for them */
        f_ConfigureSoundEffectVoicePartitions(6);
        i = 0;
        do {
            D_80148074[i].state = 0;
            D_80148074[i].fF = 0;
            i++;
        } while ((u16)i < 5);
        actor->state = 1;
    case 1:
        /* The wind on the hills, renewed every 150 frames. */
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
        /* Volume from the distance, left and right from the direction. */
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
                    /* Some are silent once their event is done. */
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
            /* Half the volume while people talk. */
            if (g_ScriptedInteractionMode == 1) {
                pan >>= 1;
                pan &= 0x7FFF7FFF;
            }
            /* Start it, or change its volume. */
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
        /* The nearer the sources, the lower the music. */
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

/* Top-level A00 scene callback. It spawns placement-table actors, updates town progress triggers and animated
 * textures, handles interior-specific placement, and initializes the spatial grid lookup used by town
 * effects. */
void f_UpdateFishermensTownSceneController(Actor *actor) {
    u8 *g;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnFishermensTownActorsFromPlacementTable(actor, 0);
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == 2) {
            actor->subtype = g[0xF] + 1;
            f_SpawnFishermensTownActorsFromPlacementTable(actor, 3);
            actor->subState = 3;
        }
        f_SpawnPersistentPickupPlacementTable(0, 0);
        f_UpdateFishermensTownAnimatedTextures(0);
        f_InitializeA00UnitCircleLookup();
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnFishermensTownActorsFromPlacementTable(actor, actor->subtype);
        }
        f_UpdateFishermensTownProgressTriggers(actor);
        f_PruneRetiredInteriorSceneChildren(actor);
        f_UpdateFishermensTownAnimatedTextures(1);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

/* Runs the primary Golden Crab reward presentation: it follows the linked source, enables the item-use
 * cutscene, flies to the fixed reward position, then transitions into the settled display. */
void f_UpdateCrabBasketRewardFlight(u8 *a)
{
    u8 *b = PTR_AT(a, 0x10);
    u8 *src = PTR_AT(b, 0xE4);
    s32 dx;
    s32 dy;
    s32 dz;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x2E) = U16_AT(src, 0x2C);
        S16_AT(a, 0x32) = U16_AT(src, 0x30);
        S16_AT(a, 0x36) = U16_AT(src, 0x34);
        S16_AT(a, 0xB8) = 0x1800;
        S16_AT(a, 0xBA) = 0x2000;
        S16_AT(a, 0xBC) = 0x1800;
        S16_AT(PTR_AT(a, 0xC0), 0x38) = 0x1000;
        S16_AT(PTR_AT(a, 0xC0), 0x3A) = 0x1000;
        S16_AT(PTR_AT(a, 0xC0), 0x3C) = 0x1000;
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
        S16_AT(a, 0x88) = 0x39E0;
        S16_AT(a, 0x8A) = -0xD5C;
        S16_AT(a, 0x40) = 0x5F;
        S16_AT(a, 0x4E) = (S16_AT(a, 0x88) - S16_AT(a, 0x2E)) / S16_AT(a, 0x40);
        S16_AT(a, 0x50) = (S16_AT(a, 0x8A) - S16_AT(a, 0x32)) / S16_AT(a, 0x40);
        a[0x29] = 0;
        a[6] = 2;
        S16_AT(a, 0x8C) = 0x20E0;
        S16_AT(a, 0x52) = (S16_AT(a, 0x8C) - S16_AT(a, 0x36)) / S16_AT(a, 0x40);
        S16_AT(a, 0x4A) = -0x3000;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        if (a[0x29] != 0 || S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0xF;
            S16_AT(a, 0x4A) = 0;
            a[6]++;
            f_ResolveActorAreaPlanePosition(a);
        } else {
            S16_AT(a, 0x40)--;
            U16_AT(a, 0x2E) += U16_AT(a, 0x4E);
            U16_AT(a, 0x32) += U16_AT(a, 0x50);
            U16_AT(a, 0x36) += U16_AT(a, 0x52);
            if (S16_AT(a, 0x40) == 0x3C) {
                a[0] = 1;
            }
            S16_AT(a, 0x4A) += 0x100;
            if (S16_AT(a, 0x4A) > 0x3000) {
                S16_AT(a, 0x4A) = 0x3000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            U16_AT(a, 0x58) += 0x40;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 3:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
            if (a[0x29] == 0) {
                S16_AT(a, 0x4A) += 0x100;
                if (S16_AT(a, 0x4A) > 0x2000) {
                    S16_AT(a, 0x4A) = 0x2000;
                }
                S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
                f_ResolveActorAreaPlanePosition(a);
            } else {
                S16_AT(a, 0x4A) = 0;
            }
        }
        if (--S16_AT(a, 0x40) == 0) {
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

/* Runs the alternate Crab Basket reward presentation from its fixed spawn point, applying downward motion
 * until it reaches the configured vertical boundary. */
void f_UpdateCrabBasketRewardDrop(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->x = 0x39E0;
        actor->y = -0xD7A;
        actor->z = 0x20E0;
        actor->scaleX = 0x1800;
        actor->scaleY = 0x2000;
        actor->scaleZ = 0x1800;
        actor->step = 1;
        actor->flags = 1;
        actor->rotZ = 0;
        actor->velY = 0;
        S16_AT(actor->parts[0], 0x38) = 0x1000;
        S16_AT(actor->parts[0], 0x3A) = 0x1000;
        S16_AT(actor->parts[0], 0x3C) = 0x1000;
        f_ResolveActorAreaPlanePosition(actor);
    case 1:
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorScaledModelTransforms(actor);
            if (actor->onGround == 0) {
                if ((actor->velY += 0x100) > 0x3000) {
                    actor->velY = 0x3000;
                }
                POS_Y(actor) += actor->velY << 8;
                f_ResolveActorAreaPlanePosition(actor);
            } else {
                actor->velY = 0;
            }
        }
        if (actor->y >= -0x55E) {
            actor->y = -0x55F;
            actor->step++;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        break;
    }
    actor->onGround = 0;
}

typedef struct { s16 x, y, z; } SVec3T;
extern SVec3T g_ScratchVectorA_SVec3T;
/* Dispatches Crab Basket reward subtypes 0/1 to their flight/drop presentations; subtype 2 displays the
 * reward model until Golden Crab progress reaches stage 10. */
void f_UpdateCrabBasketRewardActor(Actor *actor) {
    s32 n;
    Tomba *tomba;

    switch (actor->behaviour) {
    case 0:
        f_UpdateCrabBasketRewardFlight(actor);
        break;
    case 1:
        f_UpdateCrabBasketRewardDrop(actor);
        break;
    case 2:
        actor->rotX = 0x800;
        tomba = g_Tomba;
        n = 3;
        if (tomba->airState == 0 || tomba->supportState != 0) {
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
            actor->state = 3;
            break;
        }
        f_AttachActorToTombaModelPart(actor, &g_ScratchVectorA_SVec3T, n, 0);
        actor->active = 1;
        f_QueueClass5ActorForRender(actor);
        break;
    }
}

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
        S16_AT(a, 0x88) = 0;
        S16_AT(a, 0x8A) = 0x60;
        S16_AT(a, 0x8C) = 0;
        a[5]++;
    case 1:
        f_PositionActorFromModelParts(a, 1, S32_AT(g, 0xDC), S32_AT(g, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        p = g_SceneState_u8Array;
        if (p[2] != 0 && p[3] == 0x63) {
            break;
        }
        a[5]++;
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, S32_AT(g, 0xDC), S32_AT(g, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        gs = g_GameState_u8Array_2;
        v = gs[0x170];
        if ((v & 0xFF) == 2 || (v & 0xFF) == 0xC) {
            q = g_SceneState_u8Array;
            gs[0x170] = v + 1;
            PTR_AT(a, 0x10) = PTR_AT(q, 0x58);
            S32_AT(q, 0x58) = 0;
            a[5]++;
        }
        break;
    case 3:
        v = S32_AT(a, 0x10);
        f_PositionActorFromModelParts(a, 1, S32_AT(v, 0xDC), S32_AT(v, 0xD0), a + 0x88);
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        if (D_800BF9E0 == 7) {
            f_SetActorPartModel(S32_AT(a, 0xC0), 1, 0);
            a[5]++;
        } else if (D_800BF9E0 == 0x11) {
            f_SetActorPartModel(S32_AT(a, 0xC0), 1, 0);
            a[5] = 5;
        }
        break;
    case 4:
        v = S32_AT(a, 0x10);
        f_PositionActorFromModelParts(a, 1, S32_AT(v, 0xDC), S32_AT(v, 0xD0), a + 0x88);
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
        v = S32_AT(a, 0x10);
        f_PositionActorFromModelParts(a, 1, S32_AT(v, 0xDC), S32_AT(v, 0xD0), a + 0x88);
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
        S16_AT(a, 0x80) = 0x28;
        S16_AT(a, 0x82) = 0x50;
        S16_AT(a, 0x84) = 0x4B;
        S16_AT(a, 0x86) = 0x73;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x58) = 0;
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
u8 *f_SpawnCrabBasketRewardActor(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(actor, 129, 5, 1);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 1;
    p->behaviour = b;
    p->callback = f_HandleKainenOrCrabBasketQuestItemActor;
    return p;
}

/* Initializes the Crab Basket reward actor's collision dimensions, rotation, and contact fields. Golden Crab
 * progress stage 4 selects the alternate presentation behavior. */
void f_InitializeCrabBasketRewardActor(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 1, 2) == 0) {
        actor->radius = 0x28;
        actor->width = 0x50;
        actor->heightOffset = 0x4B;
        actor->height = 0x73;
        S16_AT(actor, 0x54) = 0;
        S16_AT(actor, 0x56) = 0;
        S16_AT(actor, 0x58) = 0;
        actor->onGround = 0;
        if (*(u8 *)&D_800BF9E5 == 4) {
            actor->behaviour = 1;
        }
    }
}

/* Selects the Crab Basket presentation profile from the current scene state, installs the engine
 * reward-motion callback, and retires the actor when Golden Crab progress reaches stage 7. */
void f_StartCrabBasketRewardPresentation(Actor *actor) {
    s32 n;
    Tomba *tomba;

    actor->rotX = 0x800;
    tomba = g_Tomba;
    n = 3;
    if (tomba->airState == 0 || tomba->supportState != 0) {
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
        actor->state = 3;
        return;
    }
    f_AttachActorToTombaModelPart(actor, &g_ScratchVectorA_SVec3T, n, 0);
    actor->active = 1;
    f_QueueClass5ActorForRender(actor);
}

/* Completes Golden Crab event 6, starts event 7, grants Crab Basket item 0x29 with its native message,
 * despawns the held reward, and advances Golden Crab progress to stage 6.\n\nEvent ownership atlas: starts
 * 0x07 Collect the Golden Crabs!; completes 0x06 The Crab Basket!. */
void f_CompleteCrabBasketRewardEvent(Actor *actor) {
    if ((actor->subState == 0) && (f_UpdateEvent(6) >= 0)) {
        f_StartEvent(7);
        f_AddItemWithMessage(0x29, 1);
        f_DespawnGrabbedItem(actor);
        actor->behaviour = 2;
        actor->state = 1;
        actor->subState = 0U;
        actor->step = 0;
        D_800BF9E5 = 6;
    }
}

/* Delegates behavior-zero updates of the shared quest-item actor to the Kainen-house quest-item handler. */
void f_UpdateKainenQuestItemBehaviorAdapter(void *arg0) {
    if (U8_AT(arg0, 0x5E) == 0) {
        ((void (*)())f_HandleKainenHouseQuestItemActor)();
    }
}

extern s32 g_FileTableEntry10;
extern u8 D_8014C808[];
extern u8 D_80148574[];
extern u8 g_TombaZone;
/* f_InitializeRareFishPickup, inlined */
static inline void inl_80117D7C(u8 *a, u8 *p) {

    a[0xB] = 0x10;
    a[8] = 0xF8;
    a[0x47] = 0;
    S16_AT(a, 0x5A) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8014C808, 1);
    S32_AT(a, 0x2C) = 0x13D20000;
    S32_AT(a, 0x30) = 0xF7E00000;
    S32_AT(a, 0x34) = 0x15AA0000;
    S16_AT(a, 0x80) = 0x3C;
    S16_AT(a, 0x82) = 0x78;
    S16_AT(a, 0x84) = 0x50;
    S16_AT(a, 0x86) = 0xA0;
    a[0] = 4;
    S16_AT(p, 6) = S16_AT(a, 0x2E);
    S16_AT(p, 8) = S16_AT(a, 0x32) - 0x1A4;
    S16_AT(p, 0xA) = S16_AT(a, 0x36);
    S16_AT(p, 0x16) = 0x1E;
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
            S16_AT(a, 0x2E) = x;
            S16_AT(a, 0x32) = y;
            S16_AT(a, 0x36) = z;
        } else {
            S16_AT(a, 0x2E) = q[0] - 0x20;
            S16_AT(a, 0x32) = q[1] + 0x50;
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
/* f_UpdateRareFishOrBlueBucketPickupState1, inlined */
static inline void inl_801180CC(u8 *a) {
    u8 *p = PTR_AT(a, 0x10);

    if (g_TombaZone < 5 && f_TestAndQueueActorForRender(a) != 0) {
        if (a[5] == 2) {
            u16 x = g_TombaX;
            u16 y = g_TombaY;
            u16 z = g_TombaZ;
            S16_AT(a, 0x2E) = x;
            S16_AT(a, 0x32) = y;
            S16_AT(a, 0x36) = z;
        } else {
            S16_AT(a, 0x2E) = U16_AT(p, 0) + ((S16_AT(PTR_AT(a, 0xC0), 0x1A) * 9) >> 8);
            S16_AT(a, 0x32) = U16_AT(p, 2) + ((S16_AT(PTR_AT(a, 0xC0), 0x20) * 9) >> 8);
            S16_AT(a, 0x58) = -U16_AT(p, 0xC);
        }
        f_UpdateActorUnscaledModelTransforms(a);
        f_UpdatePickupBlinkRenderFlag(a, 1);
    }
}
/* f_SetPickupSwingAcceleration, inlined */
static inline void inl_801181BC(void *arg0, void *arg1) {
    if (U8_AT(arg0, 0x2B) == 2) {
        S16_AT(arg1, 0x14) = 0x2000;
        return;
    }
    S16_AT(arg1, 0x14) = -0x2000;
}
/* f_ReversePickupSwing, inlined */
static inline void inl_801181E0(u8 *a, u8 *b) {
    if (a[0x2B] == 2) {
        if (S16_AT(b, 0xE) < 0x800) {
            S16_AT(b, 0xE) -= 0x1000;
        } else {
            S16_AT(b, 0xE) = -S16_AT(b, 0xE);
        }
        S16_AT(b, 0x14) = 0xC00;
    } else {
        if (S16_AT(b, 0xE) < -0x7FF) {
            S16_AT(b, 0xE) = -S16_AT(b, 0xE);
        } else {
            S16_AT(b, 0xE) += 0x1000;
        }
        S16_AT(b, 0x14) = -0xC00;
    }
}
/* Shared pickup actor. Variant 0 grants Rare Fish (0x3A); variant 1 runs the Blue Bucket interaction and
 * grants internal item 0x28 with custom message 0x2D. */
void f_HandleRareFishOrBlueBucketPickup(u8 *a)
{
    u8 st = a[4];
    u8 *s = PTR_AT(a, 0x10);
    s32 r;
    s32 t;

    switch (st) {
    case 0:
        /* a[3]: 0 the Rare Fish, 1 the Blue Bucket. s = the float or line that goes with it. */
        switch (a[3]) {
        case 0:
            inl_80117D7C(a, s);
            break;
        case 1:
            a[0] = 4;
            a[0x5E] = 0;
            if (f_InitializeSinglePartActorModel(a, 1, 0) == 0) {
                S32_AT(a, 0x2C) = 0x28D20000;
                S32_AT(a, 0x30) = 0xF9E80000;
                S32_AT(a, 0x34) = 0x0F800000;
                S16_AT(a, 0x80) = 0x46;
                S16_AT(a, 0x82) = 0x8C;
                S16_AT(a, 0x84) = 0x8C;
                S16_AT(a, 0x86) = 0x8C;
                S16_AT(s, 6) = S16_AT(a, 0x2E);
                S16_AT(s, 8) = S16_AT(a, 0x32) - 0x190;
                S16_AT(s, 0xA) = S16_AT(a, 0x36);
                S16_AT(s, 0xC) = 0x52;
                a[4]++;
                f_SetPickupWhiteTintEnabled(a, 1);
            }
            break;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0: /* in the water */
            /* It took the hook: pull it. */
            if (a[0x5E] == 1) {
                f_PlaySoundEffect(0x92, 0, 0);
                S16_AT(s, 0x18) = 0x24;
                S16_AT(s, 0x1A) = 0x580;
                S16_AT(s, 0x14) = 0x2800;
                a[5]++;
            } else if (a[3] == 0) {
                /* The fish jumps out now and then. */
                if (S16_AT(s, 0x14) == 0) {
                    if (--S16_AT(s, 0x16) < 0) {
r = rand();
S16_AT(s, 0x16) = (r & 3) * 0x1E + (s16)((rand() >> 11) + 0x1E);
                        S16_AT(s, 0x14) = (-((rand() & 7) + 10)) << 8;
                    }
                }
            } else {
                a[0x2B] = 0;
                f_ResolveRareFishCollision(a);
                /* Taken without the hook. */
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
        case 1: /* on the hook, until time is up or he pulls it out */
            if (S16_AT(s, 0x18) == 0 || a[0x5E] == 0) {
                S16_AT(s, 0x14) = -0x2800;
                S16_AT(s, 0x1A) = 0x200;
                switch (a[3]) {
                case 0:
                    S16_AT(a, 0x36) = 0x1590;
                    break;
                case 1:
                    S16_AT(a, 0x36) = 0xF80;
                    break;
                }
                a[0] = 1;
                a[0x5E] = 2;
                a[5]++;
            } else {
                S16_AT(s, 0x18)--;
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
    case 2: /* taken: into the inventory */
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
u8 *f_SpawnRareFishPickup(Actor *actor) {
    GameState *g = &g_GameState;
    u8 *p;

    if (g->pad1[0x27D] == 0) {
        if (g->pad1[0x14F] & 1) {
            return NULL;
        }
        p = f_AllocateActorRecordByType(0, 5, 0);
        if (p != NULL) {
            VOIDP_AT(p, 0x1C) = f_HandleRareFishOrBlueBucketPickup;
            PTR_AT(p, 0x10) = (u8 *)&actor->unk60;
            p[2] = 2;
            p[3] = 0;
            return p;
        }
    }
    return NULL;
}

/* Standalone Rare Fish pickup initializer. Its body matches the variant-0 initialization path but no direct
 * reference is currently defined. */
void f_InitializeRareFishPickup(Actor *actor) {
    u8 *p;

    actor->renderKind = 0x10;
    actor->partFrame = 0xF8;
    actor->unk47 = 0;
    S16_AT(actor, 0x5A) = 0;
    actor->renderMode = 0;
    p = actor->linked;
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8014C808, 1);
    POS_X(actor) = 0x13D20000;
    POS_Y(actor) = 0xF7E00000;
    POS_Z(actor) = 0x15AA0000;
    actor->radius = 0x3C;
    actor->width = 0x78;
    actor->heightOffset = 0x50;
    actor->height = 0xA0;
    actor->flags = 4;
    S16_AT(p, 6) = actor->x;
    S16_AT(p, 8) = actor->y - 0x1A4;
    S16_AT(p, 0xA) = actor->z;
    S16_AT(p, 0x16) = 0x1E;
    actor->state++;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

/* Native Rare Fish completion helper. It grants item 0x3A with the standard acquired message, despawns the
 * held pickup, and retires the actor. */
void f_GrantRareFishPickup(Actor *actor) {
    f_AddItemWithMessage(0x3A, 1);
    f_DespawnGrabbedItem(actor);
    actor->state = 3;
}

/* Updates the Rare Fish presentation pose from Tomba or its linked suspension point, then refreshes the
 * pickup transform and model. */
void f_UpdateRareFishPickupAttachment(Actor *actor) {
    s16 *q = M2C_FIELD((u8 *)actor, s16 **, 0x10);
    s16 x, y, z;

    if (f_TestAndQueueActorForRender(actor) != 0) {
        if (actor->subState == 2) {
            x = g_TombaX;
            y = g_TombaY;
            z = g_TombaZ;
            actor->x = x;
            actor->y = y;
            actor->z = z;
        } else {
            actor->x = q[0] - 0x20;
            actor->y = q[1] + 0x50;
        }
        f_AdvanceActorTimedFrameSequence(actor);
        f_UpdatePickupBlinkRenderFlag(actor, 0);
    }
}

extern u8 D_800BF9DC;
void f_HandleRareFishOrBlueBucketPickup();
/* Spawns variant 1 of f_HandleRareFishOrBlueBucketPickup while the Starting Beach bucket flag is clear. */
u8 *f_SpawnBlueBucketPickup(Actor *actor) {
    u8 *p;

    if (!(D_800BF9DC & 1)) {
        p = f_AllocateActorRecordByType(1, 5, 0);
        if (p != NULL) {
            VOIDP_AT(p, 0x1C) = f_HandleRareFishOrBlueBucketPickup;
            PTR_AT(p, 0x10) = (u8 *)&actor->unk60;
            p[2] = 2;
            p[3] = 1;
            return p;
        }
    }
    return NULL;
}

/* Standalone Blue Bucket reward/cutscene state machine. It grants internal item 0x28, queues custom message
 * 0x2D, and sets the bucket flag. */
void f_AdvanceBlueBucketReward(Actor *actor) {
    Actor *r;

    switch (actor->subState) {
    case 0:
        f_AddItemWithoutMessage(0x28, 1);
        f_QueueResourceMessage(0x2D, 0x42);
        f_DespawnGrabbedItem(actor);
        r = f_SpawnBackEquipmentProxyActor(actor, 0, 0);
        if (r != 0) {
            f_SetEquippedBackItemActor(0x28, r);
            f_BeginScriptedInteractionAudio(1, 1);
            g_GameState.pad1[0x16B] |= 1;
        }
        actor->subState++;
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction() != 0) {
            f_InitializeActorScript(actor, 0, D_80148574);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
        } else {
            f_RunActorScriptInterpreter(actor);
        }
        break;
    }
}

void f_UpdateRareFishOrBlueBucketPickupState1(Actor *actor) {
    u8 *p = actor->linked;
    u8 *c;

    if (*(u8 *)0x1F800207 < 5 && f_TestAndQueueActorForRender() != 0) {
        if (actor->subState == 2) {
            u16 x = g_TombaX;
            u16 y = g_TombaY;
            u16 z = g_TombaZ;
            actor->x = x;
            actor->y = y;
            actor->z = z;
        } else {
            actor->x = U16_AT(p, 0) + ((S16_AT(actor->parts[0], 0x1A) * 9) >> 8);
            actor->y = U16_AT(p, 2) + ((S16_AT(actor->parts[0], 0x20) * 9) >> 8);
            actor->rotZ = -U16_AT(p, 0xC);
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        f_UpdatePickupBlinkRenderFlag(actor, 1);
    }
}

void f_SetPickupSwingAcceleration(void *arg0, void *arg1) {
    if (U8_AT(arg0, 0x2B) == 2) {
        S16_AT(arg1, 0x14) = 0x2000;
        return;
    }
    S16_AT(arg1, 0x14) = -0x2000;
}

void f_ReversePickupSwing(u8 *a, u8 *b) {
    if (a[0x2B] == 2) {
        if (S16_AT(b, 0xE) < 0x800) {
            S16_AT(b, 0xE) -= 0x1000;
        } else {
            S16_AT(b, 0xE) = -S16_AT(b, 0xE);
        }
        S16_AT(b, 0x14) = 0xC00;
    } else {
        if (S16_AT(b, 0xE) < -0x7FF) {
            S16_AT(b, 0xE) = -S16_AT(b, 0xE);
        } else {
            S16_AT(b, 0xE) += 0x1000;
        }
        S16_AT(b, 0x14) = -0xC00;
    }
}

extern s32 g_FileTable_s32;
extern u8 D_80017334[];
extern u8 D_800BFAF9;
extern s16 g_ScratchVectorA[];
/* f_GrantDriedFishPickup, inlined */
static inline void inl_801188A0(Actor *actor) {
    actor->state = 3;
    f_AddItemWithMessage(0x78, 1);
    f_DespawnGrabbedItem(actor);
    g_GameState.pad1[0x179] &= ~(1 << actor->unk60);
    g_GameState.pad1[0x179] &= ~(1 << (actor->unk60 + 4));
    f_UpdateEvent(0x4E);
}
/* Shared Starting Beach quest-pickup actor. Variant 0 grants Star-shaped Cog, 1 Gold Fishhook, 2 Dried Fish,
 * and 3 Spoon.\n\nEvent ownership atlas: starts 0x05 Wind it Up!; completes 0x4E Let's Make Dried Fish. */
void f_HandleBeachQuestPickup(Actor *actor)
{
    u8 *p;
    Tomba *tomba;
    s16 *v;
    u8 *q;
    s16 *w;

    switch (actor->state) {
    case 0:
        switch (actor->subtype) {
        case 0: /* the Star-shaped Cog */
            actor->renderKind = 0x10;
            actor->unk47 = 0;
            S16_AT(actor, 0x5A) = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0xF);
            actor->radius = 0x14;
            actor->width = 0x28;
            actor->heightOffset = 0x14;
            actor->height = 0x28;
            f_SetPickupWhiteTintEnabled(actor, 0);
            break;
        case 1: /* the Gold Fishhook, always at the same place */
            actor->renderKind = 0x10;
            actor->unk47 = 0;
            S16_AT(actor, 0x5A) = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0);
            actor->x = 0x436C;
            actor->y = -0x76C;
            actor->z = 0x2BC0;
            actor->radius = 0x1E;
            actor->width = 0x28;
            actor->heightOffset = 0x10;
            actor->height = 0x20;
            break;
        case 2: /* the Dried Fish */
            actor->renderKind = 0x12;
            S16_AT(actor, 0x56) = -0x180;
            S16_AT(actor, 0x58) = 0x700;
            actor->unk47 = 0;
            S16_AT(actor, 0x54) = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTable_s32;
            f_StartActorTimedFrameSequence(actor, D_80017334, 2);
            actor->radius = 0x1E;
            actor->width = 0x28;
            actor->heightOffset = 0x10;
            actor->height = 0x20;
            break;
        case 3: /* the Spoon */
            actor->renderKind = 0x10;
            actor->unk47 = 0;
            S16_AT(actor, 0x5A) = 0;
            S16_AT(actor, 0x5C) = 0;
            actor->renderMode = 0;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0x1A);
            actor->radius = 0x20;
            actor->width = 0x40;
            actor->heightOffset = 0x14;
            actor->flags = 1;
            actor->height = 0x28;
            f_SetPickupWhiteTintEnabled(actor, 0);
            break;
        }
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0: /* the cog hangs from a part of a barrel, and can be taken when that part is open (+0x16 = 2) */
            q = actor->linked;
            switch (actor->subState) {
            case 0:
                actor->subState = 1;
                actor->unk60 = -0x3C;
                actor->unk62 = 0;
                actor->unk64 = 0;
            case 1:
                if (q[0x3F] != 0) {
                    actor->active = 1;
                    f_QueueClass5ActorForRender(actor);
                    if (S16_AT(q, 0x16) == 2) {
                        actor->flags = 2;
                    } else {
                        actor->flags = 1;
                    }
                    w = g_ScratchVectorA;
                    f_TransformPointByModelPart(q, (u8 *)&actor->unk60, w);
                    actor->x = g_ScratchVectorA[0];
                    actor->y = w[1];
                    actor->z = w[2];
                    f_UpdatePickupBlinkRenderFlag(actor, 0);
                }
                break;
            }
            break;
        case 1: /* the hook: lying there, or held up by Tomba for a moment */
            tomba = g_Tomba;
            switch (actor->behaviour) {
            case 0:
                switch (actor->subState) {
                case 0:
                    actor->subState = 1;
                    actor->flags = 1;
                    break;
                case 1:
                    f_TestAndQueueActorForRender(actor);
                    f_AdvanceActorTimedFrameSequence(actor);
                    break;
                }
                break;
            case 1:
                switch (actor->subState) {
                case 0:
                    actor->subState = 1;
                    actor->unk47 = 1;
                    actor->unk60 = 0;
                    actor->unk62 = 0;
                    actor->unk64 = 0;
                    actor->partFrame = 0xF0;
                    break;
                case 1:
                    if (D_800BFAF9 == 0) {
                        actor->state = 3;
                        break;
                    }
                    f_PositionActorFromModelParts(actor, 1, tomba->parts[7], 0, (u8 *)&actor->unk60);
                    f_TestAndQueueActorForRender(actor);
                    f_AdvanceActorTimedFrameSequence(actor);
                    break;
                }
                break;
            }
            break;
        case 2: /* the fish: from a barrel part as well */
            p = actor->linked;
            switch (actor->subState) {
            case 0:
                actor->unk64 = 0x36;
                actor->subState = 1;
                actor->unk66 = 0x50;
                actor->unk68 = 0;
                f_SetPickupWhiteTintEnabled(actor, 0);
                break;
            case 1:
                if (p[0x3F] != 0) {
                    actor->active = 1;
                    f_QueueClass5ActorForRender(actor);
                    if (S16_AT(p, 0x16) == 2) {
                        actor->flags = 2;
                    } else {
                        actor->flags = 1;
                    }
                    v = g_ScratchVectorA;
                    f_TransformPointByModelPart(actor->linked, (u8 *)&actor->unk64, v);
                    actor->x = g_ScratchVectorA[0];
                    actor->y = v[1];
                    actor->z = v[2];
                    f_UpdatePickupBlinkRenderFlag(actor, 0);
                }
                break;
            }
            break;
        case 3: /* the spoon */
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdatePickupBlinkRenderFlag(actor, 0);
            }
            break;
        }
        break;
    case 2: /* taken: into the inventory; the events and flags that go with it */
        switch (actor->subtype) {
        case 0:
            if (f_StartEvent(5) >= 0) {
                f_AddItemWithMessage(0x24, 1);
                f_DespawnGrabbedItem(actor);
            }
            actor->state = 3;
            break;
        case 1:
            f_AddItemWithMessage(0x45, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
            g_GameState.pad1[0x16E] |= 0x20;
            break;
        case 2:
            inl_801188A0(actor);
            break;
        case 3:
            f_AddItemWithMessage(0x53, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
            g_GameState.pad1[0x17D] |= 2;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Spawns variant 2 of f_HandleBeachQuestPickup for one drying-rack slot and stores that slot at pickup+0x60. */
u8 *f_SpawnDriedFishPickup(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(actor, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 2;
    p->unk60 = b;
    p->callback = f_HandleBeachQuestPickup;
    return p;
}

/* Standalone Dried Fish reward path. Grants item 0x78, clears the rack slot's present/ready bits, and updates
 * event 0x4E.\n\nEvent ownership atlas: completes 0x4E Let's Make Dried Fish. */
void f_GrantDriedFishPickup(Actor *actor) {
    actor->state = 3;
    f_AddItemWithMessage(0x78, 1);
    f_DespawnGrabbedItem(actor);
    g_GameState.pad1[0x179] &= ~(1 << actor->unk60);
    g_GameState.pad1[0x179] &= ~(1 << (actor->unk60 + 4));
    f_UpdateEvent(0x4E);
}

/* Spawns variant 1 of f_HandleBeachQuestPickup and stores its presentation mode at pickup+0x5E. */
u8 *f_SpawnGoldFishhookPickup(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(actor, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 1;
    p->behaviour = b;
    p->callback = f_HandleBeachQuestPickup;
    return p;
}

/* Spawns variant 0 of f_HandleBeachQuestPickup for the Star-shaped Cog reward. */
u8 *f_SpawnStarShapedCogPickup(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 0;
    p->callback = f_HandleBeachQuestPickup;
    return p;
}

/* Updates arc motion, spin, gravity, and collision for a thrown Starting Beach pickup actor. */
void f_UpdateThrownBeachPickup(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step = 1;
        if (actor->unk47 == 2) {
            actor->speed = 0x100;
        } else {
            actor->speed = -0x100;
        }
        actor->velY = 0x1000;
        actor->unk50 = 0x200;
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        break;
    case 1:
        if (actor->unk47 == 2) {
            actor->speed -= 4;
        } else {
            actor->speed += 4;
        }
        POS_X(actor) += (actor->velX * actor->speed) << 4;
        POS_Y(actor) += actor->velY << 8;
        POS_Z(actor) += (actor->velZ * actor->speed) << 4;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            actor->step++;
        }
        break;
    case 2:
        break;
    }
}

/* A00 implementation of resident pickup-dispatch case 6. It follows one of two linked parent parts, performs
 * a vertical bounce, enters the shared thrown-pickup motion, and retires on contact class 2. */
void f_UpdateA00PickupHandlerCase6(Actor *actor)
{
    u8 *m;
    u8 *t;
    s32 w;

    m = actor->linked;
    w = actor->unk62;
    if (w == 0xC8) {
        t = *(u8 **)(m + 0xCC);
    } else {
        t = *(u8 **)(m + 0xC8);
    }
    switch (actor->subState) {
    case 0:
        actor->flags = 1;
        actor->subState++;
        if (actor->unk62 == 0xC8) {
            actor->zone = 0xA;
            actor->tintR = 3;
        } else if (actor->unk62 == 0xCC) {
            actor->zone = 1;
            actor->tintR = 2;
        }
        break;
    case 1:
        if ((actor->active = m[1]) != 0) {
            if (m[0x5E] == 1) {
                actor->subState = 2;
                actor->step = 0;
            } else if ((u8)(m[0x5E] - 2) < 2) {
                if (S16_AT(m, 0x6C) == actor->tintR) {
                    actor->subState = 3;
                    actor->step = 0;
                    actor->unk47 = m[0x5E];
                }
            }
            actor->x = U16_AT(t, 0x2C);
            actor->y = U16_AT(t, 0x30) - 0x8C;
            actor->z = U16_AT(t, 0x34);
            f_QueueClass5ActorForRender(actor);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->step) {
        case 0:
            actor->velY = -0x800;
            actor->step = 1;
            actor->unk50 = 0x180;
        case 1:
            POS_Y(actor) += actor->velY << 8;
            actor->velY += actor->unk50;
            if (S32_AT(t, 0x30) - 0x8C < actor->y) {
                actor->velY = -0x800;
                actor->unk50 = 0x300;
                actor->step++;
            }
            break;
        case 2:
            POS_Y(actor) += actor->velY << 8;
            actor->velY += actor->unk50;
            if (S32_AT(t, 0x30) - 0x8C < actor->y) {
                actor->subState = 1;
                actor->step = 0;
            }
            break;
        }
        break;
    case 3:
        f_TestAndQueueActorForRender(actor);
        ((void (*)())f_UpdateThrownBeachPickup)(actor, m, t);
        break;
    case 4:
        f_TestAndQueueActorForRender(actor);
        break;
    }
    w = actor->hitAngle;
    if (w == 2) {
        actor->subState = 4;
    }
}

extern u8 D_801485F0[];
/* f_UpdateA00PickupVerticalRiseMotion, inlined */
static inline void inl_80119254(Actor *actor) {
    u8 *p = actor->linked;
    u16 t;

    switch (actor->step) {
    case 0:
        actor->step = 1;
        actor->zone = D_801485F0[actor->timer];
        actor->x = U16_AT(p, 0x2C);
        actor->y = U16_AT(p, 0x30) + 0xF0;
        t = U16_AT(p, 0x34);
        actor->velY = 0x1000;
        actor->unk50 = 0x200;
        actor->z = t;
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            actor->step++;
        }
        break;
    case 2: break;
    }
}
/* A00 implementation of resident pickup-dispatch case 7. It waits for a linked parent gate, selects a parent
 * part, rises with gravity and collision checks, then displays the pickup. */
void f_UpdateA00PickupHandlerCase7(Actor *actor) {
    u8 *p;

    switch (actor->subState) {
    case 0:
        p = actor->linked;
        actor->subState = 1;
        actor->unk47 = p[0x5E];
        break;
    case 1:
        p = actor->linked;
        if (p[0x5E] == 0) {
            actor->subState = 2;
            actor->flags = 1;
            AS_PTR(actor->linked) = *(u8 **)(p + (S16_AT(p, 0x6C) << 2) + 0xC0);
        }
        break;
    case 2:
        inl_80119254(actor);
        f_TestAndQueueActorForRender(actor);
        break;
    }
    if (actor->active != 0) {
        f_AdvanceActorTimedFrameSequence(actor);
    }
}

/* A00 implementation of resident pickup-dispatch case 9. It launches the pickup from its parent along parent
 * yaw, integrates three-axis ballistic motion, resolves landing, and updates visibility. */
void f_UpdateA00PickupHandlerCase9(Actor *actor)
{
    u8 *o = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->x = U16_AT(o, 0x2E);
        actor->y = U16_AT(o, 0x32) - 0xA0;
        actor->z = U16_AT(o, 0x36);
        if (S16_AT(actor, 0x78) > 0) {
            actor->velX = rcos(S16_AT(o, 0x56)) >> 4;
            actor->velZ = -rsin(S16_AT(o, 0x56)) >> 4;
        } else {
            actor->velX = -rcos(S16_AT(o, 0x56)) >> 4;
            actor->velZ = rsin(S16_AT(o, 0x56)) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        actor->onGround = 0;
        f_ResolveActorAreaPlanePosition(actor);
        actor->subState++;
        break;
    case 1:
        if (actor->velY >= 0) {
            actor->flags = 1;
            actor->subState++;
        }
    case 2:
    case 3:
        POS_X(actor) += actor->speed * actor->velX;
        POS_Y(actor) += actor->speed * actor->velY;
        POS_Z(actor) += actor->speed * actor->velZ;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, 0x32) == 1) {
            actor->velY = -0x100;
            actor->subState++;
            actor->speed = actor->speed >> 1;
        } else {
            actor->velY += 0x30;
            if (actor->velY > 0x1000) {
                actor->velY = 0x1000;
            }
        }
        break;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_AdvanceActorTimedFrameSequence(actor);
    }
}

void f_UpdatePickupBounce(void *arg0, s32 arg1, void *arg2) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        S16_AT(arg0, 0x4A) = -0x800;
        U8_AT(arg0, 6) = 1U;
        U16_AT(arg0, 0x50) = 0x180U;
        /* fallthrough */
    case 1:
        S32_AT(arg0, 0x30) = (s32) (S32_AT(arg0, 0x30) + (S16_AT(arg0, 0x4A) << 8));
        S16_AT(arg0, 0x4A) = (s16) ((u16) S16_AT(arg0, 0x4A) + U16_AT(arg0, 0x50));
        if ((S32_AT(arg2, 0x30) - 0x8C) < S16_AT(arg0, 0x32)) {
            S16_AT(arg0, 0x4A) = -0x800;
            U16_AT(arg0, 0x50) = 0x300U;
            U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
            return;
        }
        return;
    case 2:
        S32_AT(arg0, 0x30) = (s32) (S32_AT(arg0, 0x30) + (S16_AT(arg0, 0x4A) << 8));
        S16_AT(arg0, 0x4A) = (s16) ((u16) S16_AT(arg0, 0x4A) + U16_AT(arg0, 0x50));
        if ((S32_AT(arg2, 0x30) - 0x8C) < S16_AT(arg0, 0x32)) {
            S8_AT(arg0, 5) = 1;
            U8_AT(arg0, 6) = 0U;
        }
        return;
    }
}

/* Initializes and advances the vertical rise used by A00 pickup handler case 7, including model selection,
 * acceleration, and collision-height termination. */
void f_UpdateA00PickupVerticalRiseMotion(Actor *actor) {
    u8 *p = actor->linked;
    u16 t;

    switch (actor->step) {
    case 0:
        actor->step = 1;
        actor->zone = D_801485F0[actor->timer];
        actor->x = U16_AT(p, 0x2C);
        actor->y = U16_AT(p, 0x30) + 0xF0;
        t = U16_AT(p, 0x34);
        actor->velY = 0x1000;
        actor->unk50 = 0x200;
        actor->z = t;
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            actor->step++;
        }
        break;
    case 2: break;
    }
}

/* A00 implementation of resident pickup-dispatch case 8. It initializes model-anchor offsets, follows a
 * visible linked actor part, and mirrors the parent's active collision state. */
void f_UpdateA00PickupHandlerCase8(Actor *actor) {
    u8 *p = actor->linked;
    s32 t;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->renderKind = 0x10;
        actor->unk47 = 1;
        actor->unk5A = 0x200;
        actor->partFrame = 0xFC;
        actor->unk88 = -0x38;
        actor->unk8A = 0x20;
        actor->unk8C = 0;
    case 1:
        t = S16_AT(actor->linked, 0x16);
        if (t == 2) {
            actor->flags = t;
        } else {
            actor->flags = 1;
        }
        if (p[0x3F] != 0) {
            actor->active = 1;
            f_QueueClass5ActorForRender(actor);
            f_TransformPointByModelPart(p, (u8 *)&actor->unk88, g_ScratchVectorA);
            actor->x = g_ScratchVectorA[0];
            actor->y = g_ScratchVectorA[1];
            actor->z = g_ScratchVectorA[2];
        }
        break;
    }
}

/* A00 implementation of resident pickup-dispatch case 10. It follows the linked parent's position with a
 * fixed vertical offset, rotates the pickup, and updates its active model state. */
void f_UpdateA00PickupHandlerCase10(Actor *actor) {
    u8 *q = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->flags = 1;
        actor->rotX = 0xC00;
        actor->rotY = 0x200;
        f_SetPickupWhiteTintEnabled(actor, 1);
    case 1:
        actor->x = S16_AT(q, 0x2C);
        actor->y = S16_AT(q, 0x30) - 0x14;
        actor->z = S16_AT(q, 0x34);
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorScaledModelTransforms(actor);
            f_UpdatePickupBlinkRenderFlag(actor, 1);
        }
        break;
    }
}

u8 *f_SpawnRedKeyRewardVisualActor(Actor *a);
/* Timed four-stage reward-prop handoff. It spawns town reward visual variant 2, swaps presentation state
 * before and after display, retires the prop, and returns one after the final delay. */
s32 f_RunA00RewardPropHandoffSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    Actor *c;

    switch (actor->interaction) {
    case 0:
        c = f_SpawnRedKeyRewardVisualActor(actor);
        if (c != 0) {
            actor->unk14 = c;
            actor->timer = 0x14;
            actor->interaction++;
        }
        break;
    case 1:
        actor->timer--;
        if (actor->timer == 0) {
            actor->interaction++;
            f_SetTombaAnimationIfChanged(tomba, 0xCF, 2);
            actor->timer = 0x1E;
        }
        break;
    case 2:
        actor->timer--;
        if (actor->timer == 0) {
            c = actor->unk14;
            c->state = 2;
            c->subState = 0;
            actor->interaction++;
            f_SetTombaAnimationIfChanged(tomba, 2, 8);
            f_SetActorAnimationIfChanged(actor, 0, 4);
            actor->timer = 0x3C;
        }
        break;
    case 3:
        actor->timer--;
        if (actor->timer == 0) {
            return 1;
        }
    }
    return 0;
}

static inline s32 gc_submit(Actor *actor) {
    s32 i;
    s32 k;
    Actor *e;

    i = 0;
    do {
        if ((actor->contactSide >> i) & 1) {
            k = i + 4;
            e = f_SpawnGoldenCrabOrWindmillActor(actor, k);
            if (e != NULL) {
                e->poolFlags |= 0x80;
                g_GameState.pad1[0x172] |= 1 << k;
                actor->contactSide -= 1 << i;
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
    Tomba *tomba = g_Tomba;
    s16 r;

    switch (a[7]) {
    case 0:
        if ((s8)a[0x70] <= 0) {
            a[7]++;
        }
        break;
    case 1:
        if (gc_submit(a) != 0) {
            S16_AT(a, 0x40) = 0x48;
            a[7]++;
        } else {
            a[7] = 3;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[7]--;
        }
        break;
    case 3:
        f_SetCameraFocusPosition(POS(tomba));
        a[7]++;
        S16_AT(a, 0x42) = f_CalculateYawFromPositionToPoint(POS(tomba), S16_AT(a, 0x2E), S16_AT(a, 0x36)) & 0xFFF;
    case 4:
        r = f_StepWrappedAngleToward(S16_AT(a, 0x42), tomba->rotY, 0x100);
        tomba->rotY = r;
        if (r == S16_AT(a, 0x42)) {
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
/* f_UpdateWinInteractionState1, inlined */
static inline s32 inl_8011AC5C(Actor *actor) {
    s32 i;

    actor->contactSide = 0;
    if (g_GameState.pad1[0x172] == 0) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        if (((g_GameState.pad1[0x172] >> i) & 1) && !((g_GameState.pad1[0x172] >> (i + 4)) & 1)) {
            actor->contactSide |= 1 << i;
        }
    }
    return actor->contactSide;
}
/* Starts Win's interaction and derives the three pending-crab bits from collected bits 0..2 and delivered
 * bits 4..6. */
void f_BeginWinInteraction(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_80148680);
            actor->scriptStatus = 1;
            actor->step++;
        } else {
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
        }
        break;
    case 1:
        if (actor->scriptFlags == 0xFF && g_TombaCutsceneControl != 0) {
            if (g_GameState.pad1[0x16D] == 0) {
                g_GameState.pad1[0x16D] = 1;
                if (inl_8011AC5C(actor) != 0) {
                    g_Tomba[5] = 0x26;
                    g_Tomba[6] = 0;
                    if (actor->contactSide & 4) {
                        f_LoadActorScript(actor, D_80148708);
                        actor->subState = 3;
                    } else {
                        f_LoadActorScript(actor, D_801486F8);
                        actor->subState = 2;
                    }
                } else {
                    f_LoadActorScript(actor, D_801486F0);
                    actor->subState = 1;
                }
            } else if (inl_8011AC5C(actor) != 0) {
                g_Tomba[5] = 0x26;
                g_Tomba[6] = 0;
                f_LoadActorScript(actor, D_80148720);
                actor->subState = 5;
            } else {
                f_LoadActorScript(actor, D_80148718);
                actor->subState = 4;
            }
            actor->step = 0;
        }
        break;
    }
}

extern u8 g_ConversationProgress;
extern u8 D_800BF9E3;
extern u8 D_80148698[];
/* Conversation branch that waits for dialogue, submits pending Golden Crabs, and selects the complete or
 * incomplete response. */
void f_HandleGoldenCrabDialogueFirstVisit(Actor *actor) {
    switch (actor->step) {
    case 0:
        f_ConfigureScriptActorConversation(1, 0, 0x63);
        f_LoadCurrentScriptActorScript(D_80148698);
        actor->step++;
        break;
    case 1:
        if (g_ConversationProgress == 1 && f_TryStartCurrentScriptActorAnimation2() != 0) {
            actor->step++;
        }
        break;
    case 2:
        if (f_TrySetCurrentScriptActorAnimation0() != 0) {
            actor->scriptStatus = 1;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 3:
        if (f_SubmitPendingGoldenCrabs(actor) != 0) {
            if ((D_800BF9E3 & 0x70) == 0x70) {
                actor->subState = 7;
                actor->step = 0;
            } else {
                actor->scriptStatus = 1;
                actor->step++;
            }
        }
        break;
    case 4:
        if ((s8)actor->scriptStatus <= 0) {
            actor->step++;
        }
        break;
    case 5:
        f_StartCurrentScriptActorConversation();
        actor->subState = 6;
        actor->step = 0;
        break;
    }
}

extern u8 D_801486A0[];
/* Alternate Win conversation branch for later visits. It submits pending Golden Crabs before choosing the
 * completion response. */
void f_HandleGoldenCrabDialogueRepeatVisit(Actor *actor) {
    s32 n;

    switch (actor->step) {
    case 0:
        n = 1;
        actor->scriptStatus = n;
        actor->step += n;
        f_ConfigureScriptActorConversation(n, 0, 0x63);
        f_LoadCurrentScriptActorScript(D_801486A0);
        break;
    case 1:
        if (g_ConversationProgress == 1 && (s8)actor->scriptStatus <= 0) {
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 2:
        if (f_SubmitPendingGoldenCrabs(actor) != 0) {
            if ((D_800BF9E3 & 0x70) == 0x70) {
                actor->subState = 7;
                actor->step = 0;
            } else {
                actor->step++;
            }
        }
        break;
    case 3:
        if (g_ConversationProgress == 1 && f_TryStartCurrentScriptActorAnimation2() != 0) {
            actor->step++;
        }
        break;
    case 4:
        if (f_TrySetCurrentScriptActorAnimation0() != 0) {
            f_StartCurrentScriptActorConversation();
            actor->subState = 6;
            actor->step = 0;
        }
        break;
    }
}

extern u8 D_8014886C[];
typedef struct { u8 pad[0x12]; s16 a; s16 b; s16 c; } StgT;
extern StgT D_8014886C_StgT;
/* Stages an actor for the Windmill cutscene: changes animation, turns toward the fixed Windmill position, and
 * advances actor state. */
void f_StageWindmillCutsceneActor(Actor *actor) {

    switch (actor->subStep) {
    case 0:
        actor->scriptStatus = 1;
        f_InitializeActorFixedStepMotion(actor, (u8 *)&D_8014886C_StgT.a, 0xF);
        actor->timer2 = f_CalculateYawFromPositionToPoint(POS(actor), D_8014886C_StgT.a, D_8014886C_StgT.c);
        actor->subStep++;
        break;
    case 1:
        if (actor->scriptStatus == 0) {
            actor->subStep++;
        }
        break;
    case 2:
        if (f_StepActorYawTowardAngle(actor, actor->timer2, 0x80) != 0) {
            actor->subStep++;
            f_SetActorAnimation(actor, 2, 2);
        }
        break;
    case 3:
        if (f_AdvanceActorFixedStepMotion(actor) != 0) {
            f_SetActorAnimation(actor, 0, 2);
            if (actor->scriptStatus == 0) {
                actor->scriptStatus = 1;
                actor->subStep++;
            }
        }
        break;
    case 4:
        if (actor->scriptStatus == 0) {
            f_SetActorAnimation(actor, 5, 0);
            actor->subStep++;
        }
        break;
    case 5:
        if (actor->animationDone == 1) {
            f_PlaySoundEffect(0x32, 0, 0);
            actor->subStep = 0;
            actor->step++;
        }
        break;
    }
}

extern u8 *g_CurrentScriptActor_s8Array;
#define SP214 g_CurrentScriptActor_s8Array
extern u8 D_800BF9DE;
/* Applies one-time actor, Tomba, camera, and animation changes when g_WindmillCutscene changes. Returns
 * nonzero at wait boundaries. */
s32 f_ApplyWindmillCutsceneTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 st = D_800BF9DE;
    s32 k;
    u8 *d;

    if (actor->subStep == st) {
        return 0;
    }
    actor->subStep = st;
    switch (st) {
    case 4:
        f_SetTombaAnimationIfChanged(tomba, 0xB4, 0);
        f_SetActorAnimationIfChanged(SP214, 4, 0);
        return 0;
    case 5:
        k = 0xA00;
        tomba->rotY = k;
        f_SetTombaAnimationIfChanged(tomba, 0xB9, 0);
        f_SetActorAnimationIfChanged(SP214, 8, 0);
        S16_AT(SP214, 0x56) = k;
        break;
    case 7:
        tomba->rotY = 0x400;
        S16_AT(SP214, 0x56) = 0x400;
        S16_AT(SP214, 0x52) = S16_AT(tomba, 0x36) + 10;
        f_SetTombaAnimation(tomba, 0xB4, 0);
        return 0;
    case 9:
    case 11:
        f_SetActorAnimation(SP214, 4, 0);
        f_SetTombaAnimation(tomba, 0xB4, 0);
        return 0;
    case 12:
        f_SetCurrentScriptActorMode(1);
        f_SetActorAnimationIfChanged(SP214, 8, 0);
        return 1;
    case 13:
        f_SetActorAnimationIfChanged(actor, 8, 0);
        f_TrySetCurrentScriptActorStateActive();
        return 1;
    case 16:
        f_SetCurrentScriptActorMode(2);
        actor->velY = 0;
        f_SetActorAnimationIfChanged(actor, 9, 2);
        if (f_GetCurrentScriptActorControlState() <= 0) {
            f_TrySetCurrentScriptActorStateActive();
        }
        return 1;
    case 18:
        d = D_8014886C;
        S16_AT(actor, 0x2E) = S16_AT(d, 0xC);
        S16_AT(actor, 0x32) = S16_AT(d, 0xE);
        S16_AT(actor, 0x36) = S16_AT(d, 0x10);
        actor->rotY = 0;
        S16_AT(tomba, 0x2E) = 0x4FC2;
        S16_AT(tomba, 0x32) = -0xA4C;
        S16_AT(tomba, 0x36) = 0x1A00;
        tomba->rotY = 0x400;
        break;
    case 19:
        S16_AT(SP214, 0x56) = 0x400;
        break;
    case 20:
        tomba->rotY = 0x800;
        S16_AT(SP214, 0x56) = 0x800;
        S16_AT(SP214, 0x52) = S16_AT(tomba, 0x36) + 0x5A;
        f_SetActorAnimation(actor, 4, 0);
        f_SetActorAnimation(SP214, 3, 0);
        f_SetTombaAnimationIfChanged(tomba, 0xC1, 0);
        f_SetCameraFocusPosition(POS(tomba));
        g_CameraState_u8Array[0x64] = 1;
        S16_AT(g_CameraState_u8Array, 0x6E) = 0x180;
        S16_AT(g_CameraState_u8Array, 0x70) = 0x240;
        break;
    case 21:
        f_PlaySoundEffect(0x72, 0, 0);
        actor->scriptStatus = 1;
        return 1;
    }
    return 0;
}

extern s16 D_8014886C_s16Array[];
extern u16 D_8014886E;
extern u8 D_80148728[];
extern u8 D_801486A8[];
extern u8 D_801487A0[];
s32 f_InitializeKainenNpcActor(Actor *a);
void f_AdvanceWindmillCollapseEffectPoint(s16 *p, s32 flag, s32 sh);
s16 f_GetWindmillControllerBearing(u8 *a);
/* Top-level Win's Windmill completion cutscene. Coordinates dialogue, actors, camera state, event 8, and
 * stages 2 through 0x17.\n\nEvent ownership atlas: completes 0x08 Win's Windmill!. */
void f_RunWinsWindmillCutscene(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s16 *w;
    s16 *q;

    switch (a[6]) {
    case 0: /* start the talk */
        S16_AT(a, 0x32) = D_8014886E;
        a[0] = 2;
        f_LoadActorScript(a, D_80148728);
        f_LoadCurrentScriptActorScript(D_801486A8);
        D_800BF9DE = 2;
        a[0x70] = 1;
        f_SetActorAnimation(a, 6, 2);
        a[6]++;
        tomba->forcedOrientation = 0;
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
    case 3: /* the other actor walks to its place */
        f_StageWindmillCutsceneActor(a);
        break;
    case 4:
        a[6]++;
        break;
    case 5: /* everybody to the windmill */
        q = D_8014886C_s16Array;
        S16_AT(a, 0x2E) = q[3];
        S16_AT(a, 0x32) = q[4];
        S16_AT(a, 0x36) = q[5];
        D_800BF9DE = 3;
        tomba->rotY = 0x800;
        tomba->x = 0x4EE8;
        tomba->z = 0x19CD;
        a[7] = 0;
        a[6]++;
        break;
    case 6: /* the first part of the collapse */
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        break;
    case 7: /* the two are carried round by the wind */
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        {
            u8 *t = g_CurrentScriptActor_s8Array;
            u8 *p = t + 0x2C;
            u8 *q2;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)p, 0, 1);
            S16_AT(t, 0x56) = f_GetWindmillControllerBearing(p);
            q2 = a + 0x2C;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)q2, 0, 2);
            S16_AT(a, 0x56) = f_GetWindmillControllerBearing(q2);
        }
        break;
    case 8: /* and drawn to the middle */
        {
            u8 *t = g_CurrentScriptActor_s8Array;
            u8 *p = t + 0x2C;
            u8 *q2;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)p, 0, 1);
            S16_AT(t, 0x56) = f_GetWindmillControllerBearing(p);
            q2 = a + 0x2C;
            f_AdvanceWindmillCollapseEffectPoint((s16 *)q2, 0, 2);
            S16_AT(a, 0x56) = f_GetWindmillControllerBearing(q2);
        }
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        break;
    case 9: /* he falls down */
        S16_AT(a, 0x4A) += 0x100;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        w = D_8014886C_s16Array;
        if (S16_AT(a, 0x32) > w[4]) {
            f_SetActorAnimationIfChanged(a, 10, 2);
            a[6]++;
            S16_AT(a, 0x32) = w[4];
        }
        break;
    case 10:
        if (f_ApplyWindmillCutsceneTransition(a) != 0) {
            a[6]++;
        }
        break;
    case 11: /* talk, one step at a time */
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
    case 15: /* the talk is over */
        f_SetActorAnimation(g_CurrentScriptActor_s8Array, 0, 4);
        f_SetTombaAnimationIfChanged(tomba, 2, 4);
        a[6]++;
        break;
    case 16: /* the event is done: he is his normal self again */
        if ((s8)a[0x70] <= 0) {
            a[6]++;
            f_ReleaseActorModelParts(a);
            f_InitializeKainenNpcActor(a);
            f_LoadActorScript(a, D_801487A0);
            f_UpdateEvent(8);
            S16_AT(a, 0x40) = 0x3C;
        }
        break;
    case 17:
        if (--S16_AT(a, 0x40) == 0) {
            a[0x70] = 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 18: /* a last talk */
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
    case 19: /* give Tomba back to the player */
        D_800BF9DE = 0x17;
        f_StartCurrentScriptActorConversation();
        f_EndScriptedInteractionAudio();
        tomba->forcedOrientation = 0;
        f_RestorePreviousCameraMode();
        a[4] = 3;
        break;
    }
}

#define FH(o) S16_AT(a, o)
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
void f_HandleWindmillInteriorNpcInteraction(Actor *actor)
{
    u8 *g;

    switch (actor->subState) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == 2) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            if (actor->hitAngle == 3 && g_TombaZone == 0x2A) {
                f_BeginScriptedInteractionAudio(1, 1);
                if (g_EventStaticExplosion == 0xFF) {
                    actor->dialogue = 0x26;
                } else {
                    actor->dialogue = 0x25;
                }
                f_LoadActorScript(actor, D_80148884);
                actor->scriptStatus = 2;
                actor->step = 0;
                actor->subState++;
            }
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 0;
        }
        break;
    }
    if (actor->active != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern s32 g_FileTable_s32Array[];
extern u8 D_801485F8[];
extern u8 D_8014C9C0[];
/* Shared NPC actor callback. Variant 0 dispatches Win's Windmill interaction; variant 1 dispatches a nearby
 * interior dialogue path. */
void f_HandleWindmillNpcActor(Actor *actor)
{
    s32 *t;
    s32 v;
    switch (actor->state) {
    case 0:
        t = g_FileTable_s32Array;
        if (f_InitializeMultiPartActorModel(actor, 0x11, t[0x3C / 4], D_801485F8) != 0) {
            break;
        }
        v = t[0x50 / 4];
        actor->renderKind = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->mirrored = 0;
        AS_S32(actor->resource) = v;
        f_InitializeActorScript(actor, D_8014C9C0, D_80148680);
        if (actor->subtype == 0) {
            actor->radius = 0xC8;
            actor->flags = 1;
            actor->width = 0x190;
            actor->restAnimation = 1;
        } else {
            actor->rotY = 0x800;
            actor->flags = 9;
            actor->radius = 0x50;
            actor->width = 0xA0;
            actor->restAnimation = 0;
        }
        actor->heightOffset = 0x80;
        actor->height = 0x120;
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_HandleWinConversationState(actor);
            if (D_800BF9DE < 0x16 && f_TestAndQueueActorForRenderMode3(actor) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(actor);
            }
            break;
        case 1:
            f_HandleWindmillInteriorNpcInteraction(actor);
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

/* Computes the bearing from the staged Windmill cutscene actor at g_CurrentScriptActor to the target, then
 * turns the staged actor toward it at step 0x100. Returns the engine turn-completion result. */
s32 f_TurnWindmillCutsceneActorTowardTarget(u8 *a) {
    Actor *t = g_CurrentScriptActor_s8Array;

    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x42) = f_CalculateYawFromPositionToPoint(POS(t), S16_AT(a, 0x2E), S16_AT(a, 0x36)) & 0xFFF;
        a[0x78]++;
        break;
    case 1:
        return f_StepActorYawTowardAngle(t, S16_AT(a, 0x42), 0x100);
    }
    return 0;
}

s32 f_WindmillStage8WaitScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x42) = 15;
        a[0x78]++;
        g_InteriorTransition = 8;
        goto end;
    case 1:
        if (--S16_AT(a, 0x42) == 0) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

s32 f_WindmillStage9WaitScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x42) = 18;
        a[0x78]++;
        g_InteriorTransition = 9;
        goto end;
    case 1:
        if (--S16_AT(a, 0x42) == 0) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

s32 f_UpdateWinInteractionState1(u8 *a) {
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
s32 f_SubmitOnePendingGoldenCrab(Actor *actor) {
    s32 i;
    s32 k;
    Actor *e;
    GameState *g;
    s32 one;

    i = 0;
    g = &g_GameState;
    one = 1;
    do {
        if ((actor->contactSide >> i) & 1) {
            k = i + 4;
            e = f_SpawnGoldenCrabOrWindmillActor(actor, k);
            if (e != NULL) {
                e->poolFlags |= 0x80;
                g->pad1[0x172] |= one << k;
                actor->contactSide -= one << i;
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
    case 0: /* one of four corners, by a[3] */
        f_StartActorTimedFrameSequence(a, D_8014C808, 8);
        S16_AT(a, 0x2E) = D_801488C4[a[3] - 0xA].x;
        S16_AT(a, 0x36) = D_801488C4[a[3] - 0xA].z;
        S16_AT(a, 0x32) = -0x9CE;
        S16_AT(a, 0x5A) = 0;
        a[6]++;
        S16_AT(a, 0x40) = 0x32;
        break;
    case 1: /* pulled to the middle, shaking */
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        switch (a[3] - 0xA) {
        case 0:
            S16_AT(a, 0x2E) -= 5;
            S16_AT(a, 0x36) += 5;
            break;
        case 1:
            S16_AT(a, 0x2E) -= 5;
            S16_AT(a, 0x36) -= 5;
            break;
        case 2:
            {
                u16 t = g_FrameCounter_u16;
                S16_AT(a, 0x2E) += 5;
                __asm__ volatile("");
                S16_AT(a, 0x36) -= 5;
                if (!(t & 7)) {
                    f_PlaySoundEffect(0, 5, -0xF);
                }
            }
            break;
        case 3:
            S16_AT(a, 0x2E) += 5;
            S16_AT(a, 0x36) += 5;
            break;
        }
        break;
    case 2: /* turns a quarter */
        a[8] = 0xD8;
        if (a[3] >= 0xC) {
            S16_AT(a, 0x5A) = (S16_AT(a, 0x5A) - 0x80) & 0xFFF;
            if (S16_AT(a, 0x5A) < 0xC00) {
                S16_AT(a, 0x5A) = 0xC00;
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
            }
        } else {
            S16_AT(a, 0x5A) += 0x80;
            if (S16_AT(a, 0x5A) > 0x400) {
                S16_AT(a, 0x5A) = 0x400;
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
            }
        }
        break;
    case 3: /* thrown up, out of sight; at stage 7 it comes back over the new place */
        if (a[3] == 0xA && !(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0, 5, -0xF);
        }
        S16_AT(a, 0x32) -= 0x18;
        if (D_800BF9DE == 7) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 7);
            S16_AT(a, 0x2E) = D_801488D4[a[3] - 0xA].x;
            S16_AT(a, 0x36) = D_801488D4[a[3] - 0xA].z;
            S16_AT(a, 0x5A) = D_801488D4[a[3] - 0xA].r;
            S16_AT(a, 0x32) = -0x1340;
            a[6]++;
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 4: /* one after another */
        if (--S16_AT(a, 0x40) == 0) {
            if (a[3] == 0xA) {
                D_800BF9DE = 8;
                f_PlaySoundEffect(0x8F, 5, 0);
            }
            S16_AT(a, 0x4A) = 0;
            S16_AT(a, 0x40) = a[3] * 2 - 0xA;
            a[6]++;
        }
        break;
    case 5: /* falls, spinning */
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
            break;
        }
        if (a[3] & 1) {
            S16_AT(a, 0x5A) -= 0x10;
        } else {
            S16_AT(a, 0x5A) += 0x30;
        }
        S16_AT(a, 0x5A) &= 0xFFF;
        S16_AT(a, 0x4A) += 0x100;
        if (S16_AT(a, 0x4A) > 0x2E00) {
            S16_AT(a, 0x4A) = 0x2E00;
        }
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        /* On the ground: thrown apart. */
        if (S16_AT(a, 0x32) > -0x9CE) {
            S16_AT(a, 0x32) = -0x9CE;
            switch (a[3] - 0xA) {
            case 0:
                S16_AT(a, 0x2E) -= 0x96;
                S16_AT(a, 0x36) += 0x96;
                break;
            case 1:
                S16_AT(a, 0x2E) -= 0x96;
                S16_AT(a, 0x36) -= 0x96;
                break;
            case 2:
                S16_AT(a, 0x2E) += 0x96;
                S16_AT(a, 0x36) -= 0x96;
                break;
            case 3:
                S16_AT(a, 0x2E) += 0x96;
                S16_AT(a, 0x36) += 0x96;
                break;
            }
            a[6]++;
        }
        break;
    case 6: /* waits for stage 0xC */
        if (D_800BF9DE == 0xC) {
            a[6]++;
        }
        break;
    case 7: /* carried round by the wind */
        if (D_800BF9DE >= 0x10) {
            a[4] = 3;
        } else {
            u8 *p = a + 0x2C;
            S16_AT(a, 0x5A) = f_GetWindmillControllerBearing(p) + 0x20;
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

    /* From stage 4 on: pulled to the middle. */
    if (st >= 4) {
        switch (a[7]) {
        case 0:
            S16_AT(a, 0x40) = 0x1E;
            a[7]++;
            break;
        case 1: /* down to the ground */
            if ((S16_AT(a, 0x32) += 8) >= -0x95B) {
                S16_AT(a, 0x32) = -0x95C;
            }
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x40)--;
                switch (a[3]) {
                case 3:
                    U16_AT(a, 0x2E) -= 6;
                    U16_AT(a, 0x36) += 6;
                    break;
                case 7:
                    U16_AT(a, 0x2E) -= 6;
                    U16_AT(a, 0x36) -= 6;
                    break;
                case 8:
                    U16_AT(a, 0x2E) += 6;
                    U16_AT(a, 0x36) -= 6;
                    break;
                case 9:
                    U16_AT(a, 0x2E) += 6;
                    U16_AT(a, 0x36) += 6;
                    break;
                }
            } else {
                a[7]++;
            }
            break;
        case 2: /* at stage 5 it becomes a piece of debris */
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
        /* Before that it floats about its place. */
        switch (a[6]) {
        case 0:
            f_StartActorTimedFrameSequence(a, D_8014C808, 8);
            S16_AT(a, 0x60) = S16_AT(a, 0x32);
            a[6]++;
            if (a[3] & 1) {
                S16_AT(a, 0x40) = 0xF;
            } else {
                S16_AT(a, 0x40) = 1;
            }
            break;
        case 1: /* wait a frame, then left or right */
            if (--S16_AT(a, 0x40) == 0) {
                if (rand(st) & 1) {
                    a[6] = 2;
                    S16_AT(a, 0x4C) = 0x200;
                    S16_AT(a, 0x52) = -8;
                } else {
                    a[6] = 5;
                    S16_AT(a, 0x4C) = -0x200;
                    S16_AT(a, 0x52) = 8;
                }
            }
            break;
        case 2: /* one way, up */
            U16_AT(a, 0x5A) = (U16_AT(a, 0x5A) - 0x10) & 0xFFF;
            S32_AT(a, 0x30) += -0x14000;
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
            if ((S16_AT(a, 0x4C) += S16_AT(a, 0x52)) < -0x200) {
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
                a[6]++;
            }
            break;
        case 3: /* down to its height again */
        case 6:
            S32_AT(a, 0x30) += 0x28000;
            if (S16_AT(a, 0x32) >= S16_AT(a, 0x60)) {
                S32_AT(a, 0x30) = S16_AT(a, 0x60) << 16;
                a[6]++;
                f_StartActorTimedFrameSequence(a, D_8014C808, 8);
            }
            break;
        case 4: /* straight again */
            t = (U16_AT(a, 0x5A) - 0x40) & 0xFFF;
            U16_AT(a, 0x5A) = t;
            if (t < 0x40) {
                S16_AT(a, 0x4C) = -0x200;
                U16_AT(a, 0x5A) = 0;
                S16_AT(a, 0x52) = 8;
                a[6]++;
            }
            break;
        case 5: /* the other way */
            U16_AT(a, 0x5A) = (U16_AT(a, 0x5A) + 0x10) & 0xFFF;
            S32_AT(a, 0x30) += -0x14000;
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
            if ((S16_AT(a, 0x4C) += S16_AT(a, 0x52)) > 0x200) {
                f_StartActorTimedFrameSequence(a, D_8014C808, 0xC);
                a[6]++;
            }
            break;
        case 7:
            t = (U16_AT(a, 0x5A) + 0x40) & 0xFFF;
            U16_AT(a, 0x5A) = t;
            if (t >= 0xFC0) {
                S16_AT(a, 0x40) = 1;
                a[6] = 1;
                U16_AT(a, 0x5A) = 0;
            }
            break;
        }
    }
}

typedef struct { u16 x, y, z; } GcPos;
extern GcPos D_801488EC[];
extern GcPos D_80148900[];
static inline void GcSetMove(Actor *actor, s32 x, s32 y, s32 z, s16 n)
{
    actor->timer = n;
    actor->velX = ((s16)(x - actor->x) << 8) / n;
    actor->unk50 = -0x3000;
    actor->unk52 = 0x300;
    actor->velY = ((s16)(y - actor->y) << 8) / actor->timer;
    actor->velZ = ((s16)(z - actor->z) << 8) / actor->timer;
}
static inline void GcSetPos(Actor *actor, s32 x, s32 y, s32 z)
{
    actor->x = x;
    actor->y = y;
    actor->z = z;
}
/* Animates Golden Crab submission variants 4..6 from Tomba to Win, then converts them to their
 * post-submission actor variants. */
void f_UpdateGoldenCrabSubmissionActor(u8 *a)
{
    Tomba *tomba;
    u8 *p;
    u8 *c;
    GcPos *t;
    s32 dx, dy, dz;
    s16 r;

    a[1] = 1;
    tomba = g_Tomba;
    switch (a[5]) {
    case 0: /* where it goes; Tomba turns that way */
        U16_AT(a, 0x2E) = D_801488EC[a[3] - 4].x;
        U16_AT(a, 0x36) = D_801488EC[a[3] - 4].z;
        S16_AT(a, 0x56) = f_CalculateYawFromPositionToPoint(POS(tomba), S16_AT(a, 0x2E), S16_AT(a, 0x36));
        a[5]++;
        g_CameraState_mode = 8;
        GcSetPos(a, g_TombaX_u16, g_TombaY_u16, g_TombaZ_u16_2);
        f_SetCameraFocusPosition(a + 0x2C);
    case 1:
        r = f_StepWrappedAngleToward(S16_AT(a, 0x56), tomba->rotY, 0x100);
        tomba->rotY = r;
        if (r == S16_AT(a, 0x56)) {
            a[5]++;
        }
        break;
    case 2: /* he throws it */
        f_SetTombaAnimation(tomba, 0x98, 0);
        S16_AT(a, 0x40) = 0xF;
        a[5]++;
        break;
    case 3:
        /* still in his hands */
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 4:
        a[5]++;
        GcSetMove(a, D_801488EC[a[3] - 4].x, D_801488EC[a[3] - 4].y, D_801488EC[a[3] - 4].z, 0x20);
    case 5: /* flying */
        U16_AT(a, 0x5A) = (U16_AT(a, 0x5A) - 0x100) & 0xFFF;
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        dx = S16_AT(a, 0x50);
        U16_AT(a, 0x50) += U16_AT(a, 0x52);
        S32_AT(a, 0x30) += dx << 8;
        p = a + 0x2C;
        f_SetCameraFocusPosition(p);
        /* Arrived: a splash. */
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            c = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x107, p, -0xA);
            if (c != 0) {
                c[0x28] |= 0x80;
            }
            f_PlaySoundEffect(7, 0, 0);
        }
        break;
    case 6: /* out of sight, then rising at the new place */
        a[5]++;
        S16_AT(a, 0x5A) = 0;
        S16_AT(a, 0x40) = 0x14;
        a[1] = 0;
        U16_AT(a, 0x2E) = D_80148900[a[3] - 4].x;
        U16_AT(a, 0x32) = D_80148900[a[3] - 4].y;
        U16_AT(a, 0x36) = D_80148900[a[3] - 4].z;
        break;
    case 7:
        a[1] = 0;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0xF;
            a[5]++;
        }
        break;
    case 8:
        S16_AT(a, 0x32) -= 4;
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
            a[7] = 0;
            a[5]++;
        }
        break;
    case 9: /* floats there until the scene goes on (stage 2) */
        if (g_InsideWeaponlessInterior == 0) {
            a[1] = 0;
            a[4] = 3;
        } else {
            f_UpdateWindmillFallingActor(a);
            if (D_800BF9DE == 2) {
                S16_AT(a, 0x5A) = 0;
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

/* Runs the Golden Crab's short idle-hop behavior. It waits for an animation boundary, launches with
 * randomized vertical speed, lands through the common terrain probe, plays impact sound 3, and returns to the
 * normal actor phase. */
void f_UpdateGoldenCrabHopBehavior(Actor *actor) {
    s32 r;
    s32 c;

    r = f_AdvanceActorTimedFrameSequence(actor);
    switch (actor->subStep) {
    case 0:
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0xB);
        actor->subStep++;
        break;
    case 1:
        if (r != 0) {
            f_PlaySoundEffect(5, 0, 0);
            actor->contactSide = 0;
            actor->onGround = 0;
            actor->velY = -((rand() & 0x7FF) + 0x2600);
            actor->subStep++;
        }
        break;
    case 2:
        POS_Y(actor) += actor->velY << 8;
        if ((actor->velY += 0x400) > 0x3000) {
            actor->velY = 0x3000;
        }
        f_ResolveActorAreaPlanePosition(actor);
        if ((c = f_ProbeActorTerrainAlongFacing(actor, 0, 0x14)) == 1) {
            actor->velY = 0;
            actor->onGround = c;
        }
        if (actor->onGround != 0) {
            f_PlaySoundEffect(3, 3, -0xA);
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0xA);
            actor->subStep++;
        }
        break;
    case 3:
        if (r != 0) {
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    }
}

/* Alternate Golden Crab hop behavior used by a fixed-floor scene variant. It waits for animation, launches
 * upward, clamps to the fixed floor, changes animation, and resets its substate. */
void f_UpdateGoldenCrabFixedFloorHopBehavior(Actor *actor) {
    s32 r;

    r = f_AdvanceActorTimedFrameSequence(actor);
    r |= f_AdvanceActorTimedFrameSequence(actor);
    switch (actor->subStep) {
    case 0:
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0xB);
        actor->subStep++;
        break;
    case 1:
        if (r != 0) {
            actor->velY = -((rand() & 0x7FF) + 0x2600);
            actor->subStep++;
        }
        break;
    case 2:
        POS_Y(actor) += actor->velY << 8;
        if ((actor->velY += 0x400) > 0x3000) {
            actor->velY = 0x3000;
        }
        if (actor->y >= -0x7BC) {
            actor->y = -0x7BC;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0xA);
            actor->subStep++;
        }
        break;
    case 3:
        if (r != 0) {
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    }
}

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
            S16_AT(a, 0x4A) = -((rand() & 0x7FF) + 0x2600);
            a[5]++;
        }
        break;
    case 2:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += 0x400;
        if (S16_AT(a, 0x32) >= -0x7BC) {
            S16_AT(a, 0x32) = -0x7BC;
            f_StartActorTimedFrameSequence(a, D_8014C808, 0xA);
            a[5]++;
        }
        break;
    case 3:
        if (r != 0) {
            S16_AT(a, 0x40) = rand() & 0x1F;
            a[5]++;
        }
        break;
    case 4:
        if (D_800BF9E0 >= 0x11) {
            f_StartActorTimedFrameSequence(a, D_8014C808, 7);
            a[5]++;
        } else if (--S16_AT(a, 0x40) <= 0) {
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
void f_CollectGoldenCrab(Actor *actor) {
    GameState *g;
    u8 v;

    if (D_800BF80D == 0) {
        g = &g_GameState;
        v = g->pad1[0x172];
        f_QueueResourceMessage((v & 1) + ((v >> 1) & 1) + ((v >> 2) & 1) + 0x26, 0x42);
        f_DespawnGrabbedItem(actor);
        f_AddItemWithoutMessage(0x2A, 1);
        v = g->pad1[0x172] |= 1 << actor->subtype;
        if ((v & 3) == 3) {
            g->pad1[0x174] = 7;
        }
        if ((v & 7) == 7) {
            f_UpdateEvent(7);
            f_StartEvent(8);
        }
    }
    actor->state = 3;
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
                S16_AT(a, 0x40) = (rand() & 0x1F) + 0x20;
                a[7]++;
                break;
            case 1:
                if (--S16_AT(a, 0x40) == 0) {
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
void f_HandleGoldenCrabAndWindmillActor(Actor *actor) {
    GCrabVec v;
    GCrabPos *e;
    s32 k;
    u8 *p;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        AS_S32(actor->resource) = g_FileTableEntry10;
        actor->renderMode = 0;
        actor->spriteClut = 0;
        actor->renderKind = 0x10;
        actor->unk47 = 0;
        actor->unk5A = 0;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 8);
        actor->radius = 0x32;
        actor->width = 0x64;
        actor->heightOffset = 0x46;
        actor->height = 0x64;
        actor->onGround = 0;
        actor->unk60 = 0;
        actor->unk62 = 0;
        k = actor->subtype;
        /* 0 and 1: the crabs to be caught, each at its place; 3 to 13 belong to the windmill. */
        switch (k) {
        case 0:
        case 1:
            e = &D_80148914[k];
            actor->flags = 1;
            actor->x = e->x;
            actor->y = e->y;
            actor->z = e->z;
            actor->zone = e->b;
            break;
        case 3:
            if (g_EventWinsWindmill == 0xFF) {
                actor->state = k;
            }
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            gcrab_idle(actor);
            break;
        case 1:
            gcrab_idle(actor);
            break;
        case 2: /* held in the hand of the one who carries it */
            p = actor->linked;
            v.x = -2;
            v.y = 0;
            v.z = -0x16;
            f_PositionActorFromModelParts(actor, 1, *(s32 *)(p + 0xDC), *(s32 *)(p + 0xDC), &v);
            f_AdvanceActorTimedFrameSequence(actor);
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            break;
        case 3: /* floating about the windmill */
        case 7:
        case 8:
        case 9:
            f_UpdateWindmillFallingActor(actor);
            f_AdvanceActorTimedFrameSequence(actor);
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            break;
        case 4: /* being handed over */
        case 5:
        case 6:
            f_UpdateGoldenCrabSubmissionActor(actor);
            break;
        case 10: /* pieces of the collapse */
        case 11:
        case 12:
        case 13:
            f_UpdateWindmillExplosionDebris(actor);
            break;
        case 20: /* the scene in the burning house */
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateKainenHouseSceneActor(actor);
            }
            break;
        }
        actor->onGround = 0;
        break;
    case 2: /* caught by Tomba */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->subState) {
        case 0:
        case 2:
            f_CollectGoldenCrab(actor);
            break;
        case 1:
            if (actor->step == 0) {
                actor->step = 1;
                actor->unk5A = 0;
                f_StartActorTimedFrameSequence(actor, D_8014C808, 0xC);
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_HandleGoldenCrabAndWindmillActor();
void f_HandleRopeSwingActor();
void f_HandleCurvedSupportContactActor();
void f_HandleCurvedSupportSceneryActor();
/* Spawns f_HandleGoldenCrabAndWindmillActor with the requested variant. Variants 0..2 are Golden Crab pickups
 * and 4..6 are used for their submission animation. */
u8 *f_SpawnGoldenCrabOrWindmillActor(Actor *actor, u8 b) {
    u8 *p = f_AllocateActorRecordByType(0, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_HandleGoldenCrabAndWindmillActor;
    S32_AT(p, 0x10) = actor;
    p[0x2] = 4;
    p[0x3] = b;
    return p;
}

extern s8 D_800BF9EB;
extern u8 *D_800BF860;
extern u8 D_80148924[];
extern u8 D_80148974[];
extern u8 D_801489A4[];
extern u8 D_8014DC2C[];
/* Handles the Star-shaped Cog conversation that raises the town net bridge. On completion it spawns two
 * Golden Crab actors, sets g_GoldenCrabsProgress2 to 2, and sets g_NetBridgeRaised. */
void f_HandleNetBridgeRaiseNpcInteraction(Actor *actor) {
    u8 *g;
    Actor *p;
    s32 n;
    u8 *e;

    switch (actor->subState) {
    case 0: /* beside the machine */
        D_800BF9EB = 0;
        actor->flags = 9;
        POS_X(actor) = 0x3A340000;
        POS_Y(actor) = 0xF5E20000;
        POS_Z(actor) = 0x03840000;
        actor->zone = 0xC;
        actor->rotY = 0;
        actor->animation = 6;
        f_StartActorSkeletalAnimation(actor, D_8014DC2C, 6);
        actor->subState++;
        break;
    case 1: /* Tomba talks to it */
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 1 && f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            g_GameState.pad1[0x17A] = 0;
            if (g_GameState.itemCounts[0x24] != 0) {
                f_BeginScriptedInteractionAudio(1, 1);
            } else {
                f_BeginScriptedInteractionAudio(1, 3);
            }
            D_800BF860 = actor;
            /* the first talk, the talk with the cog, or a reminder */
            if (g_GameState.pad1[0x170] == 0) {
                f_InitializeActorScript(actor, D_8014DC2C, D_80148924);
                g_GameState.pad1[0x170] = 1;
                n = 2;
            } else if (g_GameState.itemCounts[0x24] != 0) {
                e = g_CameraState_u8Array;
                f_SetCameraMode(1);
                S32_AT(e, 0x38) = 0x393A0000;
                S32_AT(e, 0x3C) = 0xF5740000;
                S32_AT(e, 0x40) = 0x02EE0000;
                S16_AT(e, 0x6E) = 0x10E;
                S16_AT(e, 0x70) = 0x9C4;
                S16_AT(e, 0x6C) = 0x420;
                e[0x66] = 0;
                f_ConfigureScriptActorConversation(0xD, 8, 0x8B);
                actor->flags = 2;
                f_InitializeActorScript(actor, D_8014DC2C, D_801489A4);
                n = 0xA;
                actor->scriptStatus = 2;
            } else {
                f_InitializeActorScript(actor, D_8014DC2C, D_80148974);
                n = 2;
            }
            actor->subState = n;
            actor->scriptStatus = 2;
        }
        break;
    case 2: /* talking */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            if (g_GameState.itemCounts[0x24] != 0) {
                actor->flags = 2;
                f_InitializeActorScript(actor, D_8014DC2C, D_801489A4);
                actor->scriptStatus = 2;
                actor->subState = 0xA;
            } else {
                f_RestorePreviousCameraMode();
                g_GameState.pad1[0x17A] = 2;
                actor->subState = 3;
            }
        }
        break;
    case 3: /* wait for the message to close */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (D_800BF830 == 0xFF) {
            f_EndScriptedInteractionAudio();
            actor->subState = 1;
        }
        break;
    case 10: /* the cog is given: the creature with the basket and the two crabs appear */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            p = f_AllocateActor(0, 3, 2, 3);
            if (p != NULL) {
                p->callback = f_HandleTownCreatureActor;
                p->subtype = 0x81;
                p->x = 0x385A;
                p->y = -0x98C;
                p->z = 0x1801;
            }
            f_SpawnGoldenCrabOrWindmillActor(0, 0);
            f_SpawnGoldenCrabOrWindmillActor(0, 1);
            g_GameState.pad1[0x174] = 2;
            g_GameState.pad1[0x17E] = 1;
            actor->state = 2;
        }
        break;
    }
    if (actor->subState >= 2) {
        f_RunActorScriptInterpreter(actor);
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_800BF9EB_u8;
extern u8 D_80148C7C[];
extern u8 D_80148CC4[];
/* Handles the companion Fishermen's Town dialogue branch. Its responses depend on Small Fish, drying-fish,
 * Windmill, Crab Basket, and Golden Crab quest state. */
void f_HandleFishermanQuestDialogue(Actor *actor)
{
    u8 *g;
    u8 *tbl;
    u8 v;

    switch (actor->subState) {
    case 0:
        D_800BF9EB_u8 = 0;
        actor->flags = 9;
        POS_X(actor) = 0x3A340000;
        POS_Y(actor) = 0xF5E20000;
        POS_Z(actor) = 0x03840000;
        actor->rotY = 0x800;
        actor->zone = 0xC;
        actor->animation = 0;
        f_StartActorSkeletalAnimation(actor, D_8014DC2C, 0);
        actor->subState++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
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
            actor->dialogue = v;
            f_InitializeActorScript(actor, D_8014DC2C, tbl);
            actor->scriptStatus = 2;
            actor->subState = 2;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 1;
        } else {
            f_RunActorScriptInterpreter(actor);
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 g_IntroCutscene;
extern s32 g_FileTableEntry19;
void f_UpdateFishermanNpcModel(Actor *a);
/* Shared lifecycle callback for two Fishermen's Town NPC variants. Variant 0 runs the net-bridge-raising
 * interaction and variant 1 runs the related town quest dialogue. */
void f_HandleFishermanNpcActor(Actor *actor)
{
    s32 v;

    switch (actor->state) {
    case 0:
        if (g_IntroCutscene >= 4) {
            v = g_FileTableEntry19;
            actor->renderKind = 0x40;
            actor->radius = 0x64;
            actor->width = 0xC8;
            actor->heightOffset = 0xC0;
            actor->rotZ = 0;
            actor->rotY = 0;
            actor->rotX = 0;
            actor->flags = 1;
            actor->hitAngle = 0;
            actor->height = 0x150;
            actor->subState = 0;
            AS_S32(actor->resource) = v;
            actor->state++;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_HandleNetBridgeRaiseNpcInteraction(actor);
            break;
        case 1:
            f_HandleFishermanQuestDialogue(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        f_UpdateFishermanNpcModel(actor);
        break;
    case 2:
        actor->state++;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern void *g_FileTableEntry15;
extern u8 D_8014BFB4[];
/* Loads the Fishermen's Town NPC model while the actor is active and releases it when the actor becomes
 * inactive. */
void f_UpdateFishermanNpcModel(Actor *actor) {
    switch (actor->subStep) {
    case 0:
        if (actor->active != 0 && f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry15, D_8014BFB4) == 0) {
            actor->subStep++;
        }
        break;
    case 1:
        if (actor->active == 0) {
            f_ReleaseActorModelParts(actor);
            actor->subStep--;
        }
        break;
    }
}

s32 f_NetBridgeStage7WaitScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x72) = 5;
        a[0x78]++;
        break;
    case 1:
        if (--S16_AT(a, 0x72) == 0) {
            g_InteriorTransition = 7;
            S16_AT(a, 0x72) = 20;
            a[0x78]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x72) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Starts event 0x4E when actor field +0x7A reports ready, then returns one for the owning callback
 * sequence.\n\nEvent ownership atlas: starts 0x4E Let's Make Dried Fish. */
s32 f_StartDryingFishEventIfActorReady(void *arg0) {
    if (U8_AT(arg0, 0x7A) == 1) {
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
            S16_AT(a, 0x40) = 5;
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
            v[1] = S16_AT(p, 0x2C);
            v[3] = S16_AT(p, 0x30);
            v[5] = S16_AT(p, 0x34);
            f_SpawnTransientEffectAtFixedPosition(0xE, v, 0);
        }
        if (--S16_AT(a, 0x40) == 0) {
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
            S16_AT(a, 0x40) = 5;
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
void f_HandleKainenInteraction(Actor *actor)
{
    Ki4 tb = D_80109954;
    s32 s;
    u8 *g;

    s = actor->subState;
    switch (s) {
    case 0: /* idle: talks when Tomba speaks to him (in front of the house) or uses item 0x63 */
        if (g_IntroCutscene == 2 || g_TombaZone != 10 || D_1F8000D2 >= 0x1B58) {
            if (f_TestAndQueueActorForRender(actor) != 0) {
                if (actor->hitAngle == 3) {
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
                /* 1 talk, 2 he used item 0x63. */
                if (s != 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                    switch (s) {
                    case 1:
                        f_LoadActorScript(actor, D_80149174);
                        actor->step = 0;
                        break;
                    case 2:
                        f_LoadActorScript(actor, D_8014932C);
                        actor->step = 1;
                        break;
                    }
                    actor->scriptStatus = 2;
                    actor->subState = 1;
                } else {
                    /* Otherwise a random gesture now and then. */
                    if (--KH40((u8 *)actor) <= 0) {
                        f_SetActorAnimationIfChanged(actor, tb.b[rand() & 3], 4);
                        KH40((u8 *)actor) = (rand() & 0x1F) + 0x10;
                    }
                }
            }
        }
        break;
    case 1: /* talking; what comes next depends on how far the story is */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus != 0xFF) {
            break;
        }
        switch (actor->step) {
        case 0: /* D_800BF9E0 (+0x170) counts the steps of the rescue. */
            g = g_GameState_u8Array_2;
            if (g[0x170] < 10) {
                if (g[0x2A7] == 0) {
                    if (g[0x46] != 0xFF) {
                        f_LoadActorScript(actor, D_8014924C);
                    } else {
                        f_LoadActorScript(actor, D_801491D4);
                    }
                } else {
                    f_LoadActorScript(actor, D_80149204);
                }
                actor->step = 10;
            } else {
                actor->dialogue = 5;
                f_LoadActorScript(actor, D_801491AC);
                actor->step = 10;
            }
            actor->scriptStatus = 2;
            break;
        case 1: /* the first or the second time in the burning house */
            if (D_800BF9E0 == 0) {
                f_LoadActorScript(actor, D_80148D74);
                actor->subState = 2;
            } else {
                f_LoadActorScript(actor, D_80148EC4);
                actor->subState = 3;
            }
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->unk47 = 1;
            break;
        case 10:
            KH40((u8 *)actor) = 0x20;
            actor->subState = 0;
            break;
        }
        break;
    case 2: /* the first rescue */
        switch (actor->subStep) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            f_AdvanceKainenHouseRescueSequence(actor, 0);
            break;
        case 7:
            if (actor->scriptStatus == 0xFF) {
                KH40((u8 *)actor) = 0x1E;
                actor->subState = 0;
            }
            break;
        }
        goto tail;
    case 3: /* the second one; at its end the crab turns up */
        switch (actor->subStep) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            f_AdvanceKainenHouseRescueSequence(actor, 1);
            break;
        case 7:
            if (actor->scriptStatus == 0) {
                KP14((u8 *)actor) = f_SpawnGoldenCrabOrWindmillActor((s32)actor, 2);
                actor->scriptStatus = 2;
                actor->subStep++;
            }
            break;
        case 8:
            if (actor->scriptStatus == 0) {
                f_SetActorAnimationIfChanged(actor, 0, 4);
                KP14((u8 *)actor)[4] = 2;
                KP14((u8 *)actor)[5] = 2;
                KP14((u8 *)actor) = 0;
                actor->scriptStatus = 2;
                actor->subStep++;
            }
            break;
        case 9:
            if (actor->scriptStatus == 0xFF) {
                actor->subState = 0;
                actor->subtype = 1;
            }
            break;
        }
    tail:
        if (actor->unk47 != 0) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80148D2C[];
static inline s32 f_InitializeKainenNpcActor_inl(Actor *actor) {
    AreaStateF58 *g = (AreaStateF58 *)g_FileTable;
    s32 t;

    if (f_InitializeMultiPartActorModel(actor, 0xD, g->unk60, D_8014C0BC) == 0) {
        t = g->unk64;
        PTR_AT(actor, 0x7C) = D_8014DE54;
        AS_S32(actor->resource) = t;
        return 1;
    }
    return 0;
}
/* Shared Kainen NPC callback. Variant 0 dispatches the rescue interaction; variant 1 handles the nearby
 * post-Windmill dialogue actor. */
void f_HandleKainenNpcActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeKainenNpcActor_inl(actor) == 0) {
            break;
        }
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0xA0;
        actor->height = 0x120;
        POS_X(actor) = 0x26DE0000;
        POS_Y(actor) = 0xFC040000;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        POS_Z(actor) = 0x16440000;
        switch (actor->subtype) {
        case 0:
            actor->rotY = 0xC00;
            actor->restAnimation = 7;
            break;
        case 1:
            actor->rotY = 0x400;
            actor->restAnimation = 0;
            break;
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_HandleKainenInteraction(actor);
            break;
        case 1:
            switch (actor->subState) {
            case 0:
                if (g_TombaZone == 10 && g_TombaX < 0x1F40) {
                    break;
                }
                if (f_TestAndQueueActorForRender(actor) == 0) {
                    if (g_EventWinsWindmill == 0xFF) {
                        actor->state = 3;
                    }
                } else if (actor->hitAngle == 3) {
                    actor->dialogue = 0x14;
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_80148D2C);
                    actor->scriptStatus = 2;
                    actor->subState++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState--;
                }
                break;
            }
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            f_UpdateKainenNpcModelParts(actor);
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

extern u8 *g_FileTableEntry24;
extern u8 D_8014934C[];
/* Selects Kainen model-part pointers from the current animation frame table and assigns them to the actor's
 * two child models. */
void f_UpdateKainenNpcModelParts(Actor *actor) {
    u8 *base = g_FileTableEntry24;
    s32 *t = (s32 *)(base + 4);
    s32 v;

    switch (D_8014934C[actor->animation]) {
    case 0:
        PTR_AT(actor->parts[4], 0x40) = base + t[4];
        v = t[7];
        break;
    case 1:
        PTR_AT(actor->parts[4], 0x40) = base + t[13];
        v = t[14];
        break;
    default:
        return;
    }
    PTR_AT(actor->parts[7], 0x40) = base + v;
}

/* Loads and attaches the Kainen NPC model resources. Returns nonzero when initialization succeeds. */
s32 f_InitializeKainenNpcActor(Actor *actor) {
    AreaStateF58 *g = (AreaStateF58 *)g_FileTable;
    s32 t;

    if (f_InitializeMultiPartActorModel(actor, 0xD, g->unk60, D_8014C0BC) == 0) {
        t = g->unk64;
        PTR_AT(actor, 0x7C) = D_8014DE54;
        AS_S32(actor->resource) = t;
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

void f_ApplyFeedChicksSceneActorOwnerCommand(Actor *arg0);
void f_UpdateFeedChicksSceneActorPhase1(Actor *a);
void f_UpdateFeedChicksActorCollisionType(Actor *a);
/* Shared lifecycle callback used by the Feed the Chicks controller. Variants 0/1/3 are area-selected quest
 * NPC forms, variant 5 handles the Nishiki Wing branch, and variant 6 is a restored fed-chick nest visual. */
void f_HandleFeedChicksSceneActor(Actor *actor)
{
    switch (actor->state) {
    case 0: /* subtype: 0 / 1 / 3 the birds by zone, 5 the one of the wing, 6 a chick that was fed */
        f_InitializeFeedChicksSceneActor(actor);
        return;
    case 1:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
        } else {
            /* on its way */
            switch (actor->subState) {
            case 0: /* on the route */
                f_AdvanceActorSkeletalAnimation(actor);
                if (actor->subtype == 3 || (g_UsingItem == 0 && g_ScriptedInteractionMode == 0)) {
                    if (actor->subtype & 1) {
                        f_UpdateFeedChicksActorEndpointTransit(actor);
                    } else {
                        f_UpdateFeedChicksActorSplinePatrol(actor);
                    }
                    f_ApplyFeedChicksSceneActorOwnerCommand(actor);
                }
                break;
            case 1: /* staying somewhere, or the scene of the bridge */
                if (actor->subtype == 3) {
                    f_UpdateFeedChicksNetBridgeActorSequence(actor);
                    f_ApplyFeedChicksSceneActorOwnerCommand(actor);
                } else if (g_UsingItem == 0 && g_ScriptedInteractionMode == 0) {
                    f_UpdateFeedChicksActorRoaming(actor);
                    f_ApplyFeedChicksSceneActorOwnerCommand(actor);
                }
                break;
            case 2: /* after Tomba */
                if (g_UsingItem == 0) {
                    f_UpdateFeedChicksActorTombaReaction(actor);
                }
                break;
            case 3: /* leaving, or coming back to itself */
                if (actor->subtype == 3 || (g_UsingItem == 0 && g_ScriptedInteractionMode == 0)) {
                    f_UpdateFeedChicksActorRecoveryOrExit(actor);
                    f_AdvanceActorSkeletalAnimation(actor);
                    f_AdvanceActorSkeletalAnimation(actor);
                    f_AdvanceActorSkeletalAnimation(actor);
                }
                break;
            case 4: /* only flaps */
                f_UpdateFeedChicksActorAmbientAnimation(actor);
                f_ApplyFeedChicksSceneActorOwnerCommand(actor);
                break;
            case 5: /* the wing scene */
                f_AdvanceActorSkeletalAnimation(actor);
                f_UpdateNishikiWingNestSequence(actor);
                break;
            }
        }
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2: /* hit, held or thrown */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode == 0) {
                f_UpdateFeedChicksActorLaunchAndReset(actor);
            }
            break;
        case 1:
            f_UpdateFeedChicksSceneActorPhase1(actor);
            break;
        case 11: /* turned into an ice candy */
            f_UpdateFeedChicksActorCollisionType(actor);
            if (f_SpawnIceCandyPickup(actor, 0, 0) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
        case 2:
        case 7:
        case 8:
            f_UpdateFeedChicksActorKnockbackAndDespawn(actor);
            break;
        case 3:
        case 9:
        case 10:
            break;
        }
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        if (actor->tintCode & 0x40) {
            actor->tintCode &= ~0x40;
        } else {
            S32_AT(actor->linked, 0xC) = 0;
            f_DestroyActor(actor);
        }
        break;
    }
}

extern u8 D_8014E1A4[];
extern u8 D_80149358[];
extern s16 *D_80149460_s16PtrArray[];
/* Loads the shared model resources and initializes position, animation, scale, color, and starting phase for
 * Feed the Chicks scene-actor variants 0, 1, 3, 5, and 6. */
void f_InitializeFeedChicksSceneActor(u8 *a) {
    s32 *g = g_FileTable_s32Array;
    s16 *p;
    Actor *b;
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
    S32_AT(a, 0x3C) = t;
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
    b->rotX = 0;
    b->rotZ = 0;
    b->unk4E = 0;
    b->hitAngle = 0;
    f_UpdateActorScaledOffsetModelTransforms(b);
}

#define FU(o) U16_AT(a, o)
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

/* Runs active phase 0 for odd actor variants. It builds normalized motion between the variant's two table
 * endpoints, turns before each transit, and either returns to roaming or retires after the configured pass. */
void f_UpdateFeedChicksActorEndpointTransit(u8 *a) {
    s16 dx, dy, dz;
    s16 *p;
    s32 len;

    switch (a[6]) {
    case 0: /* the direction and the distance to the end of the route */
        /* +7: 0 on the way in, 1 on the way out */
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
    case 1: /* fly in */
        f_AdvanceFeedChicksActorMotion(a, 2);
        FU(0x40) -= FH(0x44) >> 8;
        if (--FH(0x42) == 0 && a[1] != 0) {
            f_PlaySoundEffect(0x95, 0, 0);
        }
        switch (a[7]) {
        case 0: /* Close to the end: start to turn. */
            if (FH(0x40) < (FH(0x44) >> 8) * 20) {
                FH(0x66) = f_ResolveFeedChicksActorFacingAngle(a, 0);
                FH(0x50) = f_GetFeedChicksActorTurnStep(a, 2);
                FH(0x44) = 0x1000;
                a[0x2A] = 0x11;
                a[7]++;
            }
            break;
        case 1: /* turning */
            if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
                f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
                FU(0x66) &= 0xFFF;
                FU(0x56) = FU(0x66);
                a[7]++;
            }
            break;
        case 2: /* There: go on with the normal route. */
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
    case 2: /* fly out; at the end it is gone */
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

/* Interpolates the actor along its closed twenty-point route using four cubic basis weights. It advances the
 * route point every 0x80 substeps and returns 1/2 for the vertical direction change at the crossed point, or
 * 0 when unchanged. */
s32 f_AdvanceFeedChicksActorSpline(Actor *actor) {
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
    p = tab[actor->subtype];
    actor->unk62 += actor->unk64;
    p += actor->unk60 * 3;
    if (actor->unk62 >= 0x80) {
        s32 lim = 0x130000; /* n << 16, loaded before the stores */
        u16 c;

        __asm__("" : "+r"(lim));
        actor->unk62 -= 0x80;
        c = actor->unk60;
        __asm__ volatile("");
        r = p[1];
        p += 3;
        actor->unk60 = c + 1;
        if ((s32)(actor->unk60 << 16) > lim) {
            __asm__("" : : "r"(lim));
            actor->unk60 = 0;
            p = tab[actor->subtype];
        }
        r -= p[1];
    }
    t = actor->unk62;
    w[0] = (-t * (t - 0x80) * (t - 0x100) >> 5) / 6;
    w[1] = (t + 0x80) * (t - 0x80) * (t - 0x100) >> 6;
    w[2] = -t * (t + 0x80) * (t - 0x100) >> 6;
    w[3] = (t * (t + 0x80) * (t - 0x80) >> 5) / 6;
    if (actor->unk60 == 0) {
        i = n;
    } else {
        i = actor->unk60 - 1;
    }
    q = D_80149460_s16PtrArray[actor->subtype];
    q += i * 3;
    POS_X(actor) = w[0] * *q++;
    POS_Y(actor) = w[0] * *q++;
    POS_Z(actor) = w[0] * *q++;
    for (j = 1; j < 4; j++) {
        i++;
        if (i > n) {
            i = 0;
            q = D_80149460_s16PtrArray[actor->subtype];
        }
        do {
            POS_X(actor) += w[j] * *q++;
        } while (0);
        POS_Y(actor) += w[j] * *q++;
        POS_Z(actor) += w[j] * *q++;
    }
    return r > 0 ? 1 : (r < 0 ? 2 : 0);
}

extern s16 g_GroundYaw;
s32 f_ResolveFeedChicksActorFacingAngle(Actor *a, s16 mode);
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
    case 0: /* choose how long to stay; turn along the ground */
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
    case 1: /* staying */
        /* Time is up: go to the next point, or stay a bit more if Tomba is near it (1 time in 4). */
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
            /* Turn to him if he is behind; then maybe react (phase 2), or change lane. */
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
    case 2: /* turning */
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
    case 3: /* wait */
        FH(0x40)--;
        if (--FH(0x42) < 0) {
            a[6] = 1;
        }
        break;
    case 4: /* fall to another lane */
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
    case 5: /* leaving */
        switch (a[7]) {
        case 0: /* up or down to the start of the route */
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
        case 1: /* turn */
            if ((s16)f_AdvanceFeedChicksActorTurn(a) != 0) {
                FU(0x66) &= 0xFFF;
                FU(0x56) = FU(0x66);
                FH(0x42) = 1;
                a[7]++;
            }
        case 2: /* and go; there, take the route */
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

s32 f_ResolveFeedChicksActorFacingAngle(Actor *a, s16 mode);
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
            U8_AT(PTR_AT(a, 0x10), 3) = 1;
            S32_AT(PTR_AT(a, 0x10), 0x10) = 0x546;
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
    case 0: /* rise to Tomba's height */
        w = FU(0x32);
        t = g_TombaY;
        w += 0x10;
        FH(0x32) = w;
        if ((s16)w >= t - 0x1F4) {
            a[6]++;
        }
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 1: /* fly at him, tilting down */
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
    case 2: /* at him: turn upwards round him */
        f_AdvanceFeedChicksActorMotion(a, 0);
        switch (a[7]) {
        case 0: /* flatten out */
            if (FH(0x58) != FH(0x6A)) {
                FU(0x40) -= FU(0x52);
                if (FH(0x40) * FH(0x52) < 0) {
                    FH(0x58) = FH(0x6A);
                    a[7]++;
                } else {
                    FH(0x58) += FH(0x52);
                }
            }
        case 1: /* slow down */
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
        case 2: /* climb away until the nose is up */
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
    case 4: /* the way back */
        f_AdvanceFeedChicksActorMotion(a, 0);
        switch (a[7]) {
        case 0: /* brake */
            if (FH(0x44) > 0x800) {
                FH(0x44) -= 0x400;
            }
            for (i = 0; i < 3; i++) {
                if (f_AdvanceActorSkeletalAnimation(a) != 0 && --FH(0x40) == 0) {
                    a[7]++;
                }
            }
            return;
        case 1: /* level out and turn round */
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
        case 2: /* turn, picking up speed */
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
        case 3: /* fly with a wave towards its point of the route */
            FU(0x4E) -= FU(0x52);
            if ((u16)(FU(0x4E) + 0x80) > 0x100) {
                FU(0x52) = -FU(0x52);
            }
            S32_AT(a, 0x30) += FH(0x4E) * FH(0x44);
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
        case 4: /* dive to it; there, go on as before */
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

#define H_6102(o) S16_AT(a, o)
#define UH_8b03(o) U16_AT(a, o)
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
void f_UpdateFeedChicksActorAmbientAnimation(Actor *actor)
{
    s16 r = f_AdvanceActorSkeletalAnimation(actor);
    u32 k;

    switch (actor->step) {
    case 0:
        actor->timer--;
        if (actor->timer < 0) {
            if (actor->active != 0) {
                f_PlaySoundEffect(0x95, 0, 0);
            }
            k = rand() & 0xFF;
            if (!(k & 3)) {
                f_StartActorSkeletalAnimationBlend(actor, D_8014E1A4, 6, 8);
                actor->timer2 = ((k >> 2) & 3) + 1;
                actor->step++;
            }
            actor->timer = k + 0x78;
        }
        break;
    case 1:
        if (r == 1) {
            actor->timer2--;
            if (actor->timer2 <= 0) {
                f_StartActorSkeletalAnimation(actor, D_8014E1A4, 5);
                actor->step = 0;
            }
        }
        break;
    }
}

/* Resolves a facing angle for the Feed Chicks scene actor. Modes select fixed variant/route-facing
 * directions, the angle toward Tomba, the angle toward the current route point, or the reverse Tomba-facing
 * direction. */
s32 f_ResolveFeedChicksActorFacingAngle(Actor *actor, s16 mode) {
    s16 *rp;
    s16 x;
    s32 t, r, c;
    u16 h;

    switch (mode) {
    case 0:
        t = AS_U16(actor->rotY);
        if (actor->subtype != 0) {
            t <<= 16;
            t >>= 16;
            t = t < 0x800;
            r = 0x600;
        } else {
            t = (t + 0x400) & 0xFFF;
            if (actor->unk6C < 0xD) {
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
            return actor->rotY;
        }
        rp = D_80149460_s16PtrArray[actor->subtype];
        rp += actor->unk6C * 3;
        t = *(u16 *)rp;
        rp++;
        return -ratan2(g_TombaZ - rp[1], g_TombaX - (s16)t) & 0xFFF;
    case 2:
        rp = D_80149460_s16PtrArray[actor->subtype];
        rp += actor->unk6C * 3;
        t = *(u16 *)rp;
        rp++;
        return -ratan2(rp[1] - actor->z, (s16)t - actor->x) & 0xFFF;
    case 3:
        return -ratan2(actor->z - g_TombaZ, actor->x - g_TombaX) & 0xFFF;
    case 4:
        h = AS_U16(actor->rotY);
        if (actor->subtype != 0) {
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
void f_UpdateFeedChicksActorTilt(Actor *actor, s16 dir, s16 mode)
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
            if (actor->rotY == 0) {
                actor->unk4E = -0x10;
            } else if (actor->rotY == 0x800) {
                actor->unk4E = 0x10;
            } else {
                actor->unk4E = 0;
            }
            if (dir == 2) {
                actor->unk4E = -actor->unk4E;
            }
        }
        actor->rotX += actor->unk4E;
        if (actor->rotX >= 0x100) {
            actor->rotX = 0x100;
        } else if (actor->rotX < -0xFF) {
            actor->rotX = -0x100;
        }
        break;
    case 2:
        if (actor->rotX > 0) {
            actor->rotX -= 0x30;
            if (actor->rotX < 0) {
                actor->rotX = 0;
            }
        } else if (actor->rotX < 0) {
            actor->rotX += 0x30;
            if (actor->rotX > 0) {
                actor->rotX = 0;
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
    Tomba *tomba = g_Tomba;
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

    /* Not while Tomba cannot be hurt, nor in another part of the town. */
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        goto ret0;
    }
    c = tomba->zone;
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
body: /* Not when he is right below it either. */
    dx = *(u16 *)&g_TombaX - FU(0x2E);
    dz = *(u16 *)&g_TombaZ - FU(0x36);
    sum = dx * dx + dz * dz;
    dist = SquareRoot0(sum);
    dy = g_TombaY_u16 - FU(0x32);
    if (dist < FH(0x82) && dy < 0) {
        goto ret0;
    }
    /* How near is near depends on the point of the route and the side. */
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
    /* The chance, out of 16: the nearer, the better. */
    if (d < l) {
        q = D_80149474; lim = (q + FH(0x68))[0];
    } else if (d < l * 2) {
        q = D_80149474; lim = (q + FH(0x68))[3];
    } else if (d < l * 3) {
        q = D_80149474; lim = (q + FH(0x68))[6];
    } else {
        goto ret0;
    }
    /* Yes: the direction to him. */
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
s32 f_AdvanceFeedChicksActorMotion(Actor *actor, u8 f)
{
    if (!(f & 1)) {
        POS_X(actor) += actor->velX * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
    } else {
        POS_X(actor) -= (actor->velX * actor->speed) / 2;
        POS_Y(actor) -= (actor->velY * actor->speed) / 2;
        POS_Z(actor) -= (actor->velZ * actor->speed) / 2;
    }
    if (!(f & 2)) {
        f_ResolveActorAreaPlanePosition(actor);
        f_ProbeActorTerrainAlongFacing(actor, 0, 0xC8);
        if (!(f & 4)) {
            return f_ResolveActorFacingTerrainContact(actor, 0x64, 0) != 0;
        }
    }
    return 0;
}

extern u8 *D_80149460[];
/* Randomly selects route lane 1, 2, or 3. If the lane changes, it sets signed motion toward that lane's
 * height/depth offset and returns phase 4; otherwise it clears vertical motion and returns phase 3. */
s32 f_SelectFeedChicksActorRouteLane(Actor *actor) {
    u8 *t;
    s16 r;
    s16 k;
    s32 y;
    s16 d;

    t = D_80149460[actor->subtype];
    t += actor->unk6C * 6 + 2;
    r = rand() & 0xF;
    k = 1;
    if (r >= 6) {
        k = 3;
        if (r < 11) {
            k = 2;
        }
    }
    if (actor->unk68 == k) {
        actor->timer2 = r;
        r = 3;
        actor->velY = 0;
    } else {
        y = *(u16 *)t + k * 0x96 - 0x32;
                d = y - actor->y;
        actor->timer2 = d;
        if (d > 0) {
            actor->velX = 0x800;
            actor->velY = 0x800;
            actor->velZ = 0x40;
        } else {
            actor->velX = -0x800;
            actor->velY = -0x800;
            actor->velZ = -0x40;
        }
        r = 4;
    }
    actor->unk68 = k;
    return r;
}

/* Handles lifecycle-2 phases 0/4/5/6. It starts a 100-frame launch with variant color/animation settings,
 * applies spin and vertical motion with collision handling, then restores active lifecycle phase 3 and the
 * actor's route-facing state. */
void f_UpdateFeedChicksActorLaunchAndReset(u8 *a)
{
    switch (a[6]) {
    case 0: /* hit */
        a[0x2B] = 0;
        a[0x5E] = 0;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x99, 0, 0);
        }
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC4), -0x32, 0);
            a[0x1B] |= 0x40;
        }
        S16_AT(a, 0x42) = 0x64;
        a[6]++;
        if (S16_AT(a, 0x58) > 0) {
            S16_AT(a, 0x58) &= 0xFFF;
        }
        f_UpdateFeedChicksActorCollisionType(a);
        f_ResolveActorAreaPlanePosition(a);
        /* It hits the ground or a wall at once: flat (+7 = 1), else it spins. */
        if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, 0x96) != 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 9, 4);
            a[0] = 7;
            a[7] = 1;
        } else {
            f_StartActorSkeletalAnimation(a, D_8014E1A4, 10);
            S16_AT(a, 0x84) = 0x96;
            a[7] = 0;
            S16_AT(a, 0x86) = 0x12C;
            if (rand() & 1) {
                S16_AT(a, 0x50) = 0x100;
            } else {
                S16_AT(a, 0x50) = -0x100;
            }
        }
        /* The kind of blow: 4 blue tint, 5 red tint. */
        switch (a[5]) {
        default:
            S16_AT(a, 0x72) = 0;
            break;
        case 4:
            S16_AT(a, 0x72) = 1;
            S16_AT(a, 0x50) = 0;
            f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
            break;
        case 5:
            f_SetActorRenderTint(a, 0xF0, 0x40, 0x40);
            S16_AT(a, 0x72) = 0;
            break;
        }
        break;
    case 1: /* for 100 frames */
        /* It comes to itself: back to its route. */
        if (--S16_AT(a, 0x42) == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 2, 8);
            S16_AT(a, 0x84) = 0x28;
            S16_AT(a, 0x86) = 0x50;
            a[5] = 3;
            a[0] = 1;
            a[4] = 1;
            a[0xD] = 0;
            S16_AT(a, 0x72) = 0;
            a[6] = 0;
            a[0x1B] &= 0xBF;
            if (S16_AT(a, 0x60) == S16_AT(a, 0x6C) && S16_AT(a, 0x62) == 0) {
                a[7] = 0;
            } else {
                a[7] = 1;
            }
        } else {
            S16_AT(a, 0x58) -= 0x100;
            f_ResolveActorAreaPlanePosition(a);
            S16_AT(a, 0x32) += 0x10;
            switch (a[7]) {
            case 0:
                if (S16_AT(a, 0x58) < -0x400) {
                    S16_AT(a, 0x56) += S16_AT(a, 0x50);
                    if (S16_AT(a, 0x58) < -0xBFF) {
                        S16_AT(a, 0x58) = -0xC00;
                    }
                }
                if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, 0x96) != 0) {
                    f_StartActorSkeletalAnimationBlend(a, D_8014E1A4, 9, 4);
                    a[0] = 7;
                    S16_AT(a, 0x84) = 0x28;
                    S16_AT(a, 0x86) = 0x50;
                    S16_AT(a, 0x58) &= 0xFFF;
                    a[7]++;
                }
                break;
            case 1:
                if (S16_AT(a, 0x58) < -0x17F) {
                    S16_AT(a, 0x58) = -0x180;
                }
                f_ProbeActorTerrainAlongFacing(a, 0, 0x64);
                break;
            }
        }
        break;
    }
    if (S16_AT(a, 0x72) == 0) {
        f_AdvanceActorSkeletalAnimation(a);
    }
}

/* Handles lifecycle-2 phases 2/7/8. It initializes a directional knockback, advances ballistic motion and
 * rotation, plays impact effects on collision, and retires the actor. */
void f_UpdateFeedChicksActorKnockbackAndDespawn(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->behaviour = 0;
        actor->tintCode &= 0xBF;
        if (actor->active != 0) {
            f_PlaySoundEffect(0x99, 0, 0);
        }
        f_StartActorSkeletalAnimation(actor, D_8014E1A4, 8);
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
        f_UpdateFeedChicksActorCollisionType(actor);
        switch (actor->subState) {
        case 7:
            f_SetActorRenderTint(actor, 0x20, 0x30, 0xFF);
            break;
        case 8:
            f_SetActorRenderTint(actor, 0xF0, 0x40, 0x40);
            break;
        }
        break;
    case 1:
        f_AdvanceFeedChicksActorMotion(actor, 2);
        f_ResolveActorAreaPlanePosition(actor);
        actor->rotZ += 0x180;
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x32, 0) != 0) {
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

typedef struct {
    u8 pad[0x56];
    s16 f56;
} NishikiWingActor;
extern u8 g_NishikiWingCutscene;
/* Runs the Nishiki Wing/fed-chick nest sequence. It waits for the shared cutscene flag, animates the actor
 * away from the nest, and for nest index 0 configures warp destination 0x0810. */
void f_UpdateNishikiWingNestSequence(Actor *actor)
{
    Tomba *tomba;
    u8 *p;

    switch (actor->step) {
    case 0:
        if (g_NishikiWingCutscene == 1) {
            actor->timer = 0x1E - (actor->unk68 & 1) * 0x14;
            actor->step++;
            break;
        }
        if (g_Tomba_zone != 3) {
            if (g_Tomba_zone == 0xA && g_TombaX < 0x170D) {
                break;
            }
            actor->state = 3;
            break;
        }
        actor->timer--;
        if (actor->timer > 0) {
            break;
        }
        if (actor->active != 0 && (rand() & 1)) {
            f_PlaySoundEffect(0x98, 0x12, 0);
        }
        actor->timer = rand() & 0x1F;
        break;
    case 1:
        actor->timer--;
        if (actor->timer > 0) {
            break;
        }
        f_StartActorSkeletalAnimationBlend(actor, D_8014E1A4, 2, 8);
        if (!(actor->unk68 & 1)) {
            actor->velZ = 4;
        } else {
            actor->velZ = 6;
        }
        actor->unk50 = 0;
        actor->timer = 0x3C;
        actor->step++;
        break;
    case 2:
        actor->rotY += 0x80;
        if (actor->rotY >= 0x1400) {
            actor->rotY = 0x400;
            actor->step++;
        }
    case 3:
        actor->y -= 2;
        actor->z -= actor->velZ;
        actor->unk50 += 0x80;
        actor->y -= rsin(actor->unk50) >> 10;
        actor->timer--;
        if (actor->timer <= 0) {
            actor->step = 4;
        }
        break;
    case 4:
        actor->unk50 += 0x80;
        actor->y -= rsin(actor->unk50) >> 10;
        actor->rotY -= 0x80;
        if (actor->rotY > 0) {
            break;
        }
        ((NishikiWingActor *)actor)->f56 = 0;
        actor->unk50 = actor->y - g_TombaY_u16;
        if (!(actor->unk68 & 1)) {
            g_NishikiWingCutscene = 0x80;
            tomba = g_Tomba;
            tomba->subState = 0x12;
            tomba->step = 0;
            tomba->subStep = 0;
            p = g_SceneState_u8Array;
            p[2] = 3;
            S16_AT(p, 0x32) = 0x810;
        }
        actor->step++;
        break;
    case 5:
        actor->y = g_TombaY_u16 + actor->unk50;
        break;
    }
}

typedef struct {
    u8 pad[0xC];
    s32 slots[9];
} FeedChicksController;
/* Top-level Feed the Chicks controller. Handles inventory use, area-dependent NPC spawning, nest actors, and
 * interaction cooldowns. */
void f_HandleFeedTheChicksController(Actor *actor)
{
    s16 i;

    switch (actor->state) {
    case 0:
        actor->subtype = 0xFF;
        S16_AT(actor, 0x8) = -1;
        for (i = 0; i < 9; i++) {
            ((FeedChicksController *)actor)->slots[i] = 0;
        }
        actor->state++;
        break;
    case 1:
        f_UpdateFeedChicksTriggerEffect(actor);
        if (S32_AT(actor, 0x18) == 0 && AS_S32(actor->callback) != 0 && AS_S32(actor->next) == 0) {
            AS_S32(actor->callback) = 0;
            f_EndScriptedInteractionAudio();
        }
        if (AS_S32(actor->next) == 0 || --AS_S32(actor->next) == 0) {
            if ((s16)f_HandleFeedChicksInventoryUse(actor) != 0) {
                S32_AT(actor, 0x18)++;
                if (AS_S32(actor->callback) == 0) {
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                AS_S32(actor->callback) = 1;
            }
        }
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        if (S32_AT(actor, 0xC) != 0) {
            f_UpdateFeedChicksNpcPresence(actor);
        } else if (f_SelectFeedChicksNpcSpawn(actor) != 0) {
            f_SpawnFeedChicksNpc(actor);
        }
        break;
    case 2:
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

extern u8 D_800BF9F3;
/* Selects an area-dependent Feed the Chicks NPC variant and dialogue index. Returns nonzero when the selected
 * variant changes. */
s32 f_SelectFeedChicksNpcSpawn(Actor *actor)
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
        if (AS_S32(actor->unk14) == 0 && (D_800BF9F3 & 2)) {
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
    AS_S32(actor->linked)--;
    if (AS_S32(actor->linked) == 0) {
        AS_S32(actor->linked) = 0;
        actor->subtype = v;
        S16_AT(actor, 0x8) = idx;
        return v != 0xFF;
    }
    k = v & 0xFF;
    if (k == 0xFF) {
        return 0;
    }
    if (actor->subtype != k) {
        actor->subtype = v;
        S16_AT(actor, 0x8) = idx;
        AS_S32(actor->linked) = 0;
        return 1;
    }
    return 0;
}

/* Updates whether the current Feed the Chicks NPC should remain present as Tomba crosses area and position
 * boundaries. */
void f_UpdateFeedChicksNpcPresence(Actor *actor) {
    u8 x;

    S16_AT(actor, 0xA) = 0;
    x = g_Tomba_zone;
    switch (actor->subtype) {
    case 0:
        if (g_TombaX < 0x3265) {
            if (D_800BF9F3 & 2) {
                S16_AT(actor, 0xA) = 1;
            }
        } else {
            S16_AT(actor, 0xA) = 1;
        }
        break;
    case 1:
        if (!((u8)(x - 12) < 10)) {
            S16_AT(actor, 0xA) = 2;
        }
        break;
    case 3:
        if (g_TombaX < 0x34BC || !((u8)x < 18)) {
            S16_AT(actor, 0xA) = 2;
        }
        break;
    case 5:
        if ((u8)x != 3 && ((u8)x != 10 || g_TombaX >= 0x170D)) {
            S16_AT(actor, 0xA) = 1;
        }
        break;
    }
    if (S16_AT(actor, 0xA) != 0) {
        AS_S32(actor->linked) = 0x1E;
    }
}

extern u8 g_Tomba_onGround;
/* Creates and retires the short-lived interaction effect used near the chicks' nest trigger. */
void f_UpdateFeedChicksTriggerEffect(Actor *actor)
{
    if ((u32)POS_X(actor) > 0x64) {
        if (g_Tomba_onGround == 0x81) {
            POS_X(actor) = 0;
        }
        return;
    }
    if (S32_AT(actor, 0x28) == 0) {
        if (g_Tomba[0x2A] == 3 && g_ScriptedInteractionMode == 0 && (u16)(g_TombaY + 0x9C3) <= 0x3E8 &&
            U16_AT(g_Tomba, 4) == 0x1401) {
            S32_AT(actor, 0x28) = f_SpawnMovementHintActor(0x66, 2);
            POS_X(actor) = 0x46;
        }
    } else {
        if (g_TombaY < -0x9C3) {
            POS_X(actor) = 0;
        }
        if (g_Tomba_onGround == 0x81) {
            POS_X(actor) = 0;
        }
        POS_X(actor)--;
        if ((u32)POS_X(actor) > 0x64) {
            (PTR_AT(actor, 0x28))[4] = 2;
            S32_AT(actor, 0x28) = 0;
        }
    }
}

/* Compares current and target yaw on the 0x1000-unit circle, normalizes the target across wraparound, and
 * returns a signed turn step of turn_speed times 0x20. */
s16 f_GetFeedChicksActorTurnStep(Actor *actor, s16 k) {
    s32 m = k << 5;

    if (((actor->unk66 - actor->rotY) & 0xFFF) < 0x800) {
        if (actor->unk66 < actor->rotY) {
            actor->unk66 += 0x1000;
        }
        return m;
    }
    if (actor->rotY < actor->unk66) {
        actor->unk66 -= 0x1000;
    }
    return -m;
}

extern s16 D_8014A240[];
/* Adds the signed turn step to current yaw and returns nonzero when the target yaw has been reached or
 * crossed. */
s32 f_AdvanceFeedChicksActorTurn(Actor *actor) {
    actor->rotY += actor->unk50;
    if ((actor->unk50 > 0 && actor->rotY >= actor->unk66) ||
        (actor->unk50 < 0 && actor->rotY <= actor->unk66)) {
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
s32 f_CheckFeedChicksActorRoutePointDistance(Actor *actor, s32 flags, s32 limit)
{
    u16 *t;
    s16 dx, dy, dz;
    s32 d;
    s16 ty;

    t = D_80149460_u16PtrArray[actor->subtype];
    t += actor->unk6C * 3;
    dx = *t++;
    dy = t[0];
    dz = t[1];
    ty = dy - actor->y;
    dy = ty;
    dx -= actor->x;
    dz -= actor->z;
    if (flags & 1) {
        dy = ty - 0xC8;
    }
    d = SquareRoot0(dx * dx + dy * dy + dz * dz);
    if (flags & 2) {
        actor->velX = (dx << 8) / d;
        actor->velY = (dy << 8) / d;
        actor->velZ = (dz << 8) / d;
    }
    return d < limit;
}

/* Initializes scene-actor phase 1 with animation 7, sound 0x99, standard collision bounds, and model state;
 * while field +0x72 is clear it continues the common actor update. */
void f_UpdateFeedChicksSceneActorPhase1(Actor *actor) {
    if (actor->step == 0) {
        actor->behaviour = 0;
        actor->tintCode &= 0xBF;
        f_StartActorSkeletalAnimation(actor, D_8014E1A4, 7);
        f_AddEvilPigRobePower(6);
        f_PlaySoundEffect(0x99, 0, 0);
        actor->heightOffset = 0x28;
        actor->height = 0x50;
        actor->step++;
    }
    if (actor->scriptCommand == 0) {
        f_AdvanceActorSkeletalAnimation(actor);
    }
}

extern s16 g_Tomba_yaw;
/* For actor variant 0, selects collision type 10 or 1 from the current route index ranges. */
void f_UpdateFeedChicksActorCollisionType(Actor *actor) {
    if (actor->subtype == 0) {
        switch (actor->unk60) {
        case 8:
        case 9:
        case 10:
        case 12:
        case 13:
        case 14:
            actor->zone = 1;
            return;
        case 3:
        case 4:
        case 5:
        case 16:
        case 17:
        case 18:
            actor->zone = 0xA;
            break;
        }
    }
}

/* Consumes the linked controller's short command at +0x0A: command 1 retires the actor and command 2 moves it
 * into phase 3. */
void f_ApplyFeedChicksSceneActorOwnerCommand(Actor *actor) {
    s16 temp_v1;

    temp_v1 = S16_AT(actor->linked, 0xA);
    switch (temp_v1) {                              /* irregular */
    case 1:
        actor->state = 3;
        return;
    case 2:
        actor->subState = 3;
        actor->step = 0;
        actor->subStep = 1;
        return;
    }
}

/* Spawns the selected Feed the Chicks NPC variant and stores it in the controller with its dialogue index. */
void f_SpawnFeedChicksNpc(Actor *actor) {
    Actor *p = f_AllocateActor((s32)actor, 3, 2, 7);

    if (p != NULL) {
        p->callback = f_HandleFeedChicksSceneActor;
        p->subtype = actor->subtype;
        p->unk6C = S16_AT(actor, 0x8);
        PTR_AT(actor, 0xC) = p;
        if (actor->subtype == 3) {
            AS_S32(actor->linked) = 0x1E;
        } else {
            AS_S32(actor->linked) = 0x546;
        }
    }
}

/* Spawns a persistent chick visual at one of the two nests after progress indicates that chick is already
 * delivered. */
void f_SpawnFedChickNestActor(Actor *actor, s32 b, s32 c) {
    Actor *p = f_AllocateActor(actor, 3, 2, 7);

    if (p != NULL) {
        p->callback = f_HandleFeedChicksSceneActor;
        p->subtype = 6;
        p->unk68 = b;
        p->behaviour = c;
    }
}

extern u8 D_8014C02C[];
extern u8 D_8014E4EC[];
void f_UpdateFishermensTownQuestActorVariant1(Actor *a);
void f_HandleFishermensTownQuestActorVariant60(Actor *a);
void f_HandleFishermensTownQuestActorVariant61(Actor *a);
void f_UpdateWindItUpQuestActor(Actor *a);
void f_UpdateFishermensTownQuestActorModelAnchor(Actor *a);
/* Shared Fishermen's Town quest-actor callback. Variant 0 starts the net bridge cutscene; variants 1 and
 * 0x5F..0x63 dispatch other town interactions including Stuck Fishhook and Wind It Up. */
void f_HandleFishermensTownQuestActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0x12, *(s32 *)(g + 0x74), D_8014C02C) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x78);
        f_StartActorSkeletalAnimation(actor, D_8014E4EC, 0);
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->renderKind = 0;
        actor->hitAngle = 0;
        actor->speed = 0x180;
        actor->unk47 = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_HandleNetBridgeCutsceneTrigger(actor);
            break;
        case 1:
            f_UpdateFishermensTownQuestActorVariant1(actor);
            break;
        case 2:
            break;
        case 0x5F:
            f_HandleStuckFishhookQuestNpc(actor);
            break;
        case 0x60:
            f_HandleFishermensTownQuestActorVariant60(actor);
            break;
        case 0x61:
            f_HandleFishermensTownQuestActorVariant61(actor);
            break;
        case 0x62:
            f_UpdateWindItUpQuestActor(actor);
            break;
        case 0x63:
            func_8018BF08(actor);
            break;
        }
        f_UpdateFishermensTownQuestActorModelAnchor(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_801494B0[];
/* Interaction state machine for Fishermen's Town quest actor variant 0x60. It presents one of two dialogue
 * resources according to Static Explosion event state and animates the actor's transition before returning to
 * idle. */
void f_HandleFishermensTownQuestActorVariant60(Actor *actor) {
    u8 k;

    switch (actor->subState) {
    case 0:
        actor->flags = 9;
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0x80;
        actor->height = 0xE0;
        actor->renderKind = 0;
        actor->subState++;
        f_StartActorSkeletalAnimationBlend(actor, D_8014E4EC, 4, 4);
        actor->rotY = 0xC00;
        actor->behaviour = 0;
        break;
    case 1:
        k = actor->hitAngle;
        if (k == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            if (actor->behaviour == 0) {
                actor->subState++;
                f_StartActorSkeletalAnimationBlend(actor, D_8014E4EC, 9, 4);
                actor->behaviour = 1;
            } else {
                actor->subState = k;
            }
        }
        break;
    case 2:
        actor->y += 0x50;
        actor->z += 0x50;
        if (actor->animationDone != 0) {
            actor->subState++;
        }
        break;
    case 3:
        actor->subState++;
        f_InitializeActorScript(actor, D_8014E4EC, D_801494B0);
        actor->scriptStatus = 1;
        break;
    case 4:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    f_TestAndQueueActorForRender(actor);
    f_UpdateActorScaledOffsetModelTransforms(actor);
}

extern u8 D_801494D0[];
/* Interaction state machine for Fishermen's Town quest actor variant 0x61. It waits for contact, starts its
 * fixed dialogue resource, and returns to the idle interaction state after the message closes. */
void f_HandleFishermensTownQuestActorVariant61(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->flags = 9;
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0x80;
        actor->subState = 1;
        actor->height = 0xE0;
        actor->renderKind = 0;
        f_StartActorSkeletalAnimationBlend(actor, D_8014E4EC, 0, 4);
        break;
    case 1:
        if (actor->hitAngle == 3) {
            actor->subState = 2;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 2:
        actor->subState++;
        f_InitializeActorScript(actor, D_8014E4EC, D_801494D0);
        actor->scriptStatus = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    f_TestAndQueueActorForRender(actor);
    f_UpdateActorScaledOffsetModelTransforms(actor);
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
        S16_AT(a, 0x40) = 0x41;
        a[6]++;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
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
s32 f_HandleStuckFishhookLaterDialogue(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        if (g_GameState.itemCounts[0x45] != 0) {
            f_InitializeActorScript(actor, D_8014E4EC, D_80149754);
        } else if (g_GameState.pad1[0x86] != 0xFF) {
            f_InitializeActorScript(actor, D_8014E4EC, D_80149774);
        } else {
            f_InitializeActorScript(actor, D_8014E4EC, D_8014977C);
        }
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_801494FC[];
extern u8 D_80149564[];
extern u8 *D_800BF868;
extern u8 g_EventTheStuckFishhookLine;
extern u8 g_EventLostAndFound;
extern s32 g_FileTableEntry29;
u8 *f_AllocateActor();
void f_HandleStuckFishhookLineActor();
/* f_StartStuckFishhookRecoveryEvent, inlined */
static inline s32 f_StartStuckFishhookRecoveryEvent_inl(Actor *actor) {
    s32 one = 1;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = one;
            f_BeginScriptedInteractionAudio(1, 1);
            g_GameState.pad1[0x144] = one;
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8014E4EC, D_801494FC);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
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
static inline s32 f_RunStuckFishhookFollowupDialogue_inl(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8014E4EC, D_80149564);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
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
void f_HandleStuckFishhookQuestNpc(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    GameState *g;
    GameState *g2;
    Actor *p;
    s32 r;
    s32 r2;

    /* subState = the talks; subStep = his model, which is only loaded from zone 0x19 on. */
    switch (actor->subState) {
    case 0:
        actor->flags = 9;
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0x80;
        actor->height = 0xE0;
        actor->rotY = -0x400;
        actor->renderKind = 1;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->unk47 = 3;
        actor->subState++;
        f_ReleaseActorModelParts(actor);
        break;
    case 1: /* the event is done, or call the line */
        g = &g_GameState;
        if (g->pad1[0x85] == 0xFF) {
            actor->subState = 5;
            actor->unk47 = 0;
            break;
        }
        p = f_AllocateActor(actor, 1, 2, 0x2F);
        p->callback = f_HandleStuckFishhookLineActor;
        if (p == NULL) {
            break;
        }
        D_800BF868 = p;
        if (g->pad1[0x144] == 0) {
            actor->subState = 2;
        } else {
            actor->subState = 3;
        }
        break;
    case 2: /* before the event */
        g2 = &g_GameState;
        if (g2->pad1[0x144] == 3) {
            actor->subState = 4;
            actor->step = 0;
            break;
        }
        r = f_StartStuckFishhookRecoveryEvent_inl(actor);
        if (r != 0) {
            actor->subState++;
            actor->step = 0;
        }
        break;
    case 3: /* while the line is there */
        if (D_800BF9B5 == 3) {
            actor->subState = 4;
            actor->step = 0;
            break;
        }
        r = f_RunStuckFishhookFollowupDialogue_inl(actor);
        if (r != 0) {
            actor->step = 0;
        }
        break;
    case 4: /* after Tomba got across */
        r = f_FinishStuckFishhookLineSequence(actor);
        if (r != 0) {
            actor->subState++;
            actor->step = 0;
        }
        break;
    case 5: /* later talks */
        r = f_HandleStuckFishhookLaterDialogue(actor);
        if (r != 0) {
            actor->step = 0;
        }
        break;
    }
    switch (actor->subStep) {
    case 0:
        if (g_TombaZone < 0x19) {
            r2 = 0;
            break;
        }
        if (f_InitializeMultiPartActorModel(actor, 0x12, g_FileTableEntry29, D_8014C02C) != 0) {
            r2 = 1;
            break;
        }
        actor->subStep++;
        if (g_EventTheStuckFishhookLine == 0xFF) {
            f_StartActorSkeletalAnimation(actor, D_8014E4EC, 4);
        } else {
            f_StartActorSkeletalAnimation(actor, D_8014E4EC, 0xF);
        }
        r2 = 1;
        break;
    case 1:
        r2 = 1;
        if (g_TombaZone < 0x19) {
            f_ReleaseActorModelParts(actor);
            r2 = 0;
            actor->subStep--;
        }
        break;
    }
    if (r2 == 0) {
        if (g_EventLostAndFound == 0xFF) {
            actor->state = 3;
        }
        return;
    }
    /* Draw him only when he can be seen. */
    if (g_ScriptedInteractionMode != 0 || (u8)(tomba->zone - 0x20) < 4) {
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
    } else if (actor->unk47 == 3 && g_TombaY < -0xCE3) {
        actor->active = 2;
        f_QueueClass2Or9ActorForRender(actor);
    }
    if (actor->active != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}

extern u8 D_80149794[];
extern u8 D_80149854[];
extern u16 D_800BF830_u16;
/* f_StartNetBridgeQuestCutsceneDialogue, inlined */
static inline s32 f_StartNetBridgeQuestCutsceneDialogue_inl(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_8014E4EC, D_80149794);
        actor->scriptStatus = 1;
        g_GameState.pad1[0x17A] = 0;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        break;
    case 2:
        if (D_800BF830_u16 == 0xFFFF) {
            actor->step = 3;
            g_GameState.pad1[0x16C] = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 3:
        actor->step = 0;
        return 1;
    }
    return 0;
}
/* f_RunFishermensTownQuestDialogue, inlined */
static inline s32 f_RunFishermensTownQuestDialogue_inl(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_8014E4EC, D_80149854);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 2:
        actor->step = 0;
        return 1;
    }
    return 0;
}
/* Runs the interaction at the intact net bridge. It constrains Tomba near the trigger, presents the opening
 * dialogue, and sets g_NetBridgeCutscene to stage 1. */
void f_HandleNetBridgeCutsceneTrigger(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    GameState *g = &g_GameState;
    u8 f = g->pad1[0x16C];
    u8 k;

    if (f >= 2) {
        actor->subtype = 1;
        actor->subState = 0;
        actor->step = 0;
        actor->subStep = 0;
        return;
    }
    switch (actor->subState) {
    case 0:
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->heightOffset = 0x80;
        actor->subState = 1;
        actor->height = 0xE0;
        if (g->pad1[0x16C] == 0) {
            actor->flags = 2;
        } else {
            actor->flags = 9;
        }
        actor->x = 0x3958;
        actor->y = -0x822;
        actor->z = 0x10CC;
        actor->rotY = 0xC00;
        actor->zone = 0x10;
        actor->hitAngle = 0;
        f_StartActorSkeletalAnimationBlend(actor, D_8014E4EC, 4, 4);
        actor->renderKind = 1;
        actor->unk47 = 0;
        break;
    case 1:
        if (f == 0) {
            if ((u8)(tomba->zone - 0x10) < 2 && tomba->z >= 0x1109) {
                tomba->z = 0x1108;
                if (tomba->onGround != 0) {
                    f_ResetTombaControlState(tomba);
                    actor->subState = 2;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
            }
        } else if ((u8)(tomba->zone - 0x10) < 2 && tomba->z >= 0x111D) {
            tomba->z = 0x111C;
        } else if ((k = actor->hitAngle) == 3 && tomba->onGround != 0) {
            f_ResetTombaControlState(tomba);
            actor->subState = k;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 2:
        if (f_StartNetBridgeQuestCutsceneDialogue_inl(actor) != 0) {
            actor->subState = 1;
            actor->flags = 9;
        }
        break;
    case 3:
        if (f_RunFishermensTownQuestDialogue_inl(actor) != 0) {
            actor->subState = 1;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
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
    Tomba *tomba = g_Tomba;
    u8 *q;
    s32 i;

    if (a[1] == 1) {
        f_DrawActorModelByRenderMode();
    }
    v0.vx = U16_AT(a, 0x4E);
    v0.vy = U16_AT(a, 0x50);
    v0.vz = U16_AT(a, 0x52);
    if (a[0x47] == 0) {
        v1.vx = v0.vx;
        v1.vy = v0.vy + 0x190;
        v1.vz = v0.vz;
        f_DrawA00GouraudRibbonSegment(&v0, &v1);
    } else if (a[0x47] == 1) {
        v1.vx = tomba->x;
        v1.vy = tomba->y;
        v1.vz = tomba->z;
        f_DrawA00GouraudRibbonSegment(&v0, &v1);
    } else if (a[0x47] == 2) {
        v1.vx = v0.vx + U16_AT(a, 0x80);
        v1.vy = U16_AT(a, 0x84) + 0x64;
        v1.vz = v0.vz;
        f_DrawA00GouraudRibbonSegment(&v0, &v1);
    } else if (a[0x47] == 3) {
        q = D_800BF868;
        v1.vx = U16_AT(q, 0x2E);
        v1.vy = U16_AT(q, 0x32);
        v1.vz = U16_AT(q, 0x36);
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
void f_UpdateFishermensTownQuestActorModelAnchor(Actor *actor) {
    u8 *p;
    s16 *v;
    s16 *w;

    if (actor->renderKind == 1) {
        p = PTR_AT(actor, 0xE8);
        v = g_ScratchVectorA;
        v[0] = 0;
        v[1] = -0x77;
        v[2] = 0;
        w = g_ScratchVectorB;
        ApplyMatrixSV(p + 0x18, v, w);
        S16_AT(actor, 0x4E) = w[0] + S16_AT(p, 0x2C);
        actor->unk50 = w[1] + S16_AT(p, 0x30);
        actor->unk52 = w[2] + S16_AT(p, 0x34);
    }
}

extern u8 g_EventWindItUp;
/* Maintains Fishermen's Town quest actor variant 0x62 while the Wind It Up event is incomplete. It
 * initializes the visible model and idle update, then retires the actor after the event has been completed. */
void f_UpdateWindItUpQuestActor(Actor *actor) {
    if (g_EventWindItUp != 0xFF) {
        actor->state = 3;
        return;
    }
    switch (actor->step) {
    case 0:
        actor->step++;
        actor->flags = 2;
        actor->rotY = 0x400;
        actor->renderKind = 0;
        actor->timer = 8;
        f_StartActorSkeletalAnimationBlend(actor, D_8014E4EC, 4, 4);
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(actor);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
    f_TestAndQueueActorForRender(actor);
}

/* Initializes and updates the fixed-position Fishermen's Town quest actor variant 1, including its model,
 * orientation, and common collision/render processing. */
void f_UpdateFishermensTownQuestActorVariant1(Actor *actor) {
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->flags = 2;
        actor->renderKind = 1;
        actor->x = 0x3900;
        actor->y = -0xAE0;
        actor->z = 0x240;
        actor->rotY = 0x400;
        f_StartActorSkeletalAnimationBlend(actor, D_8014E4EC, 4, 4);
        break;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_AdvanceActorSkeletalAnimation(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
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
        S16_AT(a, 0x40) = 0x1E;
        a[0x78]++;
        break;
    case 2:
        if (--S16_AT(a, 0x40) != -1) {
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
s32 f_SpawnBirdClothesRewardVisualActor(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 3, 16);

    if (p == NULL) {
        return 0;
    }
    p->subtype = 6;
    p->callback = f_HandleTownQuestRewardVisualActor;
    return 1;
}

/* Spawns town quest reward-visual variant 7, whose completion path grants Mermaid Scale item 0x23. */
s32 f_SpawnMermaidScaleRewardVisualActor(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 3, 16);

    if (p == NULL) {
        return 0;
    }
    p->subtype = 7;
    p->callback = f_HandleTownQuestRewardVisualActor;
    return 1;
}

/* Starts the initial Stuck Fishhook interaction on contact class 3, runs its dialogue, starts event 0x42, and
 * advances g_StuckFishhookProgress from 1 to 2.\n\nEvent ownership atlas: starts 0x42 The Stuck Fishhook
 * Line. */
s32 f_StartStuckFishhookRecoveryEvent(Actor *actor) {
    s32 one = 1;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = one;
            f_BeginScriptedInteractionAudio(1, 1);
            D_800BF9B5 = one;
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8014E4EC, D_801494FC);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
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
s32 f_RunStuckFishhookFollowupDialogue(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8014E4EC, D_80149564);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

/* Spawns Gold Fishhook pickup presentation subtype 1, stores it as the parent's linked reward actor, and
 * returns one. */
s32 f_SpawnReturnedGoldFishhookPickup(Actor *actor) {
    AS_S32(actor->unk14) = f_SpawnGoldFishhookPickup(actor, 1);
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
s32 f_UpdateStuckFishhookActorAreaVisibility(Actor *actor, s32 r) {
    switch (actor->subStep) {
    case 0:
        if (g_TombaZone < 0x19) {
            r = 0;
            break;
        }
        if (f_InitializeMultiPartActorModel(actor, 0x12, g_FileTableEntry29, D_8014C02C) != 0) {
            r = 1;
            break;
        }
        actor->subStep++;
        if (g_EventTheStuckFishhookLine == 0xFF) {
            f_StartActorSkeletalAnimation(actor, D_8014E4EC, 4);
        } else {
            f_StartActorSkeletalAnimation(actor, D_8014E4EC, 0xF);
        }
        r = 1;
        break;
    case 1:
        r = 1;
        if (g_TombaZone < 0x19) {
            f_ReleaseActorModelParts(actor, 1);
            r = 0;
            actor->subStep--;
        }
        break;
    }
    return r;
}

extern s8 D_800BF9DD_s8;
/* Runs the quest dialogue, waits for global dialogue teardown, starts Net Bridge cutscene stage 1, resets
 * Mystery progress, and returns one after its final state. */
s32 f_StartNetBridgeQuestCutsceneDialogue(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_8014E4EC, D_80149794);
        actor->scriptStatus = 1;
        D_800BF9EB = 0;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        break;
    case 2:
        if (D_800BF830_u16 == 0xFFFF) {
            actor->step = 3;
            D_800BF9DD_s8 = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 3:
        actor->step = 0;
        return 1;
    }
    return 0;
}

/* Runs a compact two-stage Fishermen's Town quest dialogue and returns one after the dialogue actor finishes. */
s32 f_RunFishermensTownQuestDialogue(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_8014E4EC, D_80149854);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
        }
        break;
    case 2:
        actor->step = 0;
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
static inline void LAttach(Actor *actor)
{
    LSV sv;
    LV v;
    u8 *o = actor->linked;
    u8 *m = PARTS(o)[o[8] - 1] + 0x18;
    s32 t = actor->unk64;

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
    actor->x = v.vx;
    actor->y = v.vy;
    actor->z = v.vz;
    if (actor->unk64 > 0) {
        actor->unk64--;
    }
    actor->unk60 = 0;
    if (actor->unk62 <= 0x100) {
        actor->unk62 += 0xC;
    }
    actor->unk62 += rcos(actor->timer2) >> 8;
    actor->timer2 += 0x199;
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
void f_HandleLaunchedTownActorChild(Actor *actor) {
    u8 *o = actor->linked;
    s16 *p;
    s32 c, k;

    switch (actor->state) {
    case 0:
        actor->renderKind = 0x20;
        VOIDP_AT(actor, 0x18) = f_DrawLaunchedTownActorChildEffect;
        actor->flags = 2;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x50;
        actor->state = 1;
        actor->height = 0xA0;
        actor->timer = 0;
        c = o[3];
        k = o[0x46];
        actor->subtype = c;
        p = LPick(c, k);
        actor->unk88 = p[0];
        actor->unk8C = p[1];
        actor->unk62 = 0;
        actor->unk64 = 0x14;
        actor->timer2 = 0;
        break;
    case 1: /* always faces the camera */
        S16_AT(actor, 0x54) = 0;
        actor->rotY = -*(u16 *)&g_CameraYaw;
        actor->rotZ = 0;
        switch (actor->subState) {
        case 0: /* inside the mouth: follows it */
            if (o[0x2B] != 0) {
                actor->subState = 1;
            }
            LAttach(actor);
            break;
        case 1: /* thrown when the parent says so (2) */
            LAttach(actor);
            if (o[0x2B] >= 2) {
                actor->subState++;
                actor->velX = AS_U16(actor->x);
                actor->velY = AS_U16(actor->y);
                actor->velZ = AS_U16(actor->z);
            }
            break;
        case 2: /* flies to its place in an arc: x and z in a line, y a parabola */
            {
                s16 ang = actor->timer;
                s32 t, u, x, y, z, s, d, base;
                s16 w, e; s32 c, dd;

                actor->unk62 += rcos(actor->timer2) >> 8;
                actor->timer2 += 0x199;
                t = actor->timer >> 8;
                u = t + 2;
                base = actor->velY;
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
                x = (((actor->unk88 - actor->velX) * u) >> 16) + actor->velX;
                z = (((actor->unk8C - actor->velZ) * u) >> 16) + actor->velZ;
                if (t < 0x20) {
                    /* Which picture, by its age. */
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
                /* Faster and faster. */
                do {
                    c = (w >> 3) + 0x100;
                    d = (s16)c;
                } while (0);
                dd = c <= 0x300;
                actor->unk60 = s;
                actor->x = x;
                actor->y = y;
                actor->z = z;
                if (!dd) {
                    d = 0x300;
                }
                ang += d;
                /* Too old, or it hits something: bursts. */
                if (ang >= 0x6400) {
                    f_SpawnTransientEffectAtFixedPosition(0x107, POS(actor), -0x3C);
                    actor->state = 3;
                } else if (ang > 0x2000 && !f_ResolveLaunchedTownChildActorContact(actor) && f_TestActorCylinderOverlap(g_Tomba, actor)) {
                    LPos pos;
                    actor->state = 3;
                    pos.x = AS_U16(actor->x);
                    pos.y = AS_U16(actor->y);
                    pos.z = AS_U16(actor->z);
                    f_SpawnTransientEffectAtFixedPosition(0x103, &pos, -4);
                } else {
                    actor->timer = ang;
                }
            }
            break;
        }
        if (actor->subtype != 1 || g_Tomba_zone < 4) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
        }
        break;
    case 2: /* burst */
        {
            LPos pos;
            pos.x = AS_U16(actor->x);
            pos.y = AS_U16(actor->y);
            pos.z = AS_U16(actor->z);
            f_SpawnTransientEffectAtFixedPosition(0x103, &pos, -4);
        }
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Updates a Small Fish while attached to a linked animated object. It follows the object's transform and
 * oscillates a local offset; returns nonzero while attachment motion is active. */
s32 f_UpdateSmallFishAttachmentMotion(Actor *actor)
{
    u8 *o;

    switch (actor->step) {
    case 0:
        o = actor->linked;
        if (o[0x5F] == 0) {
            return 0;
        }
        if (S16_AT(o, 0x62) == 0) {
            return 0;
        }
        actor->unk92 = 0x2000;
        actor->step = 1;
        actor->timer2 = 0;
        actor->unk96 = -0x800;
        f_TransformPointByModelPart(S32_AT(o, 0xC0), (u8 *)&actor->unk64, g_ScratchVectorA);
        actor->x = g_ScratchVectorA[0];
        actor->y = g_ScratchVectorA[1];
        actor->z = g_ScratchVectorA[2];
        POS_Y(actor) += actor->unk6C << 8;
        return 1;
    case 1:
        if (actor->linked->contactSide != 0) {
            actor->unk6C += actor->unk92;
            actor->unk92 += actor->unk96;
            if (actor->unk92 < -0x2000) {
                actor->unk92 = 0x2000;
                actor->unk96 = -0x800;
            }
            f_TransformPointByModelPart(AS_S32(actor->linked->parts[0]), (u8 *)&actor->unk64, g_ScratchVectorA);
            actor->x = g_ScratchVectorA[0];
            actor->y = g_ScratchVectorA[1];
            actor->z = g_ScratchVectorA[2];
            POS_Y(actor) += actor->unk6C << 8;
        } else {
            actor->step = 2;
        }
        return 1;
    case 2:
        actor->unk6C += actor->unk92;
        actor->unk92 += actor->unk96;
        if (actor->unk92 >= -0x2000) {
            f_TransformPointByModelPart(AS_S32(actor->linked->parts[0]), (u8 *)&actor->unk64, g_ScratchVectorA);
            actor->x = g_ScratchVectorA[0];
            actor->y = g_ScratchVectorA[1];
            actor->z = g_ScratchVectorA[2];
            POS_Y(actor) += actor->unk6C << 8;
            return 1;
        }
        actor->step = 0;
        actor->unk6C = 0;
        break;
    }
    return 0;
}

/* Applies the repeating vertical and rotational motion used by suspended Small Fish variants, including
 * aquatic-plant and Windmill placements. */
void f_AnimateSmallFishSuspendedMotion(u8 *a) {
    switch (a[5]) {
    case 0:
        a[5]++;
        f_StartActorTimedFrameSequence(a, D_8014C808, 3);
        S16_AT(a, 0x40) = 0x5A;
        S16_AT(a, 0x48) = 0x10;
        S16_AT(a, 0x4E) = -2;
        S16_AT(a, 0x64) = 0;
        S16_AT(a, 0x68) = 0;
    case 1:
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 2:
        S16_AT(a, 0x64) += S16_AT(a, 0x48);
        S16_AT(a, 0x48) += S16_AT(a, 0x4E);
        if ((S16_AT(a, 0x56) += 0x80) == 0x800) {
            S16_AT(a, 0x40) = 0x5A;
            S16_AT(a, 0x48) = -0x10;
            S16_AT(a, 0x4E) = 2;
            a[5]++;
        }
        break;
    case 4:
        S16_AT(a, 0x64) += S16_AT(a, 0x48);
        S16_AT(a, 0x48) += S16_AT(a, 0x4E);
        if ((S16_AT(a, 0x56) -= 0x80) == 0) {
            a[5] = 1;
            S16_AT(a, 0x40) = 0x5A;
            S16_AT(a, 0x48) = 0x10;
            S16_AT(a, 0x4E) = -2;
        }
        break;
    }
    f_AdvanceActorTimedFrameSequence(a);
}

/* Animates a released Small Fish through alternating launch arcs, gravity, collision, impact sound, and
 * rotation. */
void f_AnimateReleasedSmallFishBounce(Actor *actor)
{
    s32 one;

    if (f_TestAndQueueActorForRender(actor) == 0) {
        return;
    }
    one = 1;
    switch (actor->subState) {
    case 0:
        actor->subState = one;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 4);
        actor->flags = one;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        break;
    case 1:
        actor->subState = 2;
        if (rand() % 3 == 0) {
            actor->velY = -0x1400;
            actor->unk50 = 0x180;
        } else {
            actor->velY = -0xC00;
            actor->unk50 = 0x200;
        }
    case 2:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY > 0) {
            actor->subState++;
        }
        break;
    case 3:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            f_PlaySoundEffect(0x8F, 0, 0);
            f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0xA);
            actor->subState = one;
            actor->rotY += 0x800;
        }
        break;
    }
    f_AdvanceActorTimedFrameSequence(actor);
}

extern u8 D_800BF9CC;
/* Keeps a Small Fish attached to an aquatic plant until that plant's persistent destroyed bit is set, then
 * transitions the fish to its released bounce behavior. */
void f_UpdateAquaticPlantSmallFish(Actor *actor)
{
    u8 *o;

    switch (actor->behaviour) {
    case 0:
        o = actor->linked;
        if ((D_800BF9CC >> o[3]) & 1) {
            actor->x = S16_AT(o, 0x2E);
            actor->y = S16_AT(o, 0x32);
            actor->z = S16_AT(o, 0x36);
            actor->behaviour = 1;
            actor->subState = 0;
            actor->step = 0;
            actor->flags = 1;
            break;
        }
        actor->active = o[1];
        if (actor->active == 0) {
            break;
        }
        f_QueueClass2Or9ActorForRender(actor);
        if (f_UpdateSmallFishAttachmentMotion(actor) != 0) {
            break;
        }
        actor->unk66 = -(actor->linked->heightOffset / 2);
        f_AnimateSmallFishSuspendedMotion(actor);
        f_TransformPointByModelPart(AS_S32(actor->linked->parts[0]), (u8 *)&actor->unk64, g_ScratchVectorA);
        actor->x = g_ScratchVectorA[0];
        actor->y = g_ScratchVectorA[1];
        actor->z = g_ScratchVectorA[2];
        POS_Y(actor) += actor->unk6C << 8;
        break;
    case 1:
        f_AnimateReleasedSmallFishBounce(actor);
        break;
    }
}

/* Applies the repeating lateral, vertical, and rotational idle motion used by Small Fish attached around the
 * intact net bridge. */
void f_AnimateNetBridgeFishIdle(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->velX = 0x1000;
        actor->unk4E = -0x200;
        actor->step++;
        if (actor->unk60 & 1) {
            s32 v = 0x400;
            actor->speed = v;
        } else {
            actor->speed = 0xC00;
        }
        actor->unk52 = -0x40;
    case 1:
        POS_X(actor) += actor->speed << 8;
        actor->speed += actor->unk52;
        if (actor->speed == 0) {
            actor->speed = -0xC00;
            actor->unk52 = 0x40;
            actor->step++;
        }
        break;
    case 2:
        POS_X(actor) += actor->velX << 8;
        actor->velX += actor->unk4E;
        actor->rotY += 0x80;
        if (actor->rotY == 0x800) {
            actor->timer = 0x5A;
            actor->velX = -0x1000;
            actor->unk4E = 0x200;
            actor->step++;
        }
        break;
    case 3:
        POS_X(actor) += actor->speed << 8;
        actor->speed += actor->unk52;
        if (actor->speed == 0) {
            actor->speed = 0xC00;
            actor->unk52 = -0x40;
            actor->step++;
        }
        break;
    case 4:
        POS_X(actor) += actor->velX << 8;
        actor->velX += actor->unk4E;
        actor->rotY -= 0x80;
        if (actor->rotY == 0) {
            actor->step = 1;
            actor->timer = 0x5A;
            actor->velX = 0x1000;
            actor->unk4E = -0x200;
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
void f_UpdateNetBridgeFishBeforeCollapse(Actor *actor, s32 fixed)
{
    u8 *o;
    SmallFishSpot *p;
    s32 k;
    SmallFishSpot *t;
    s32 st;

    o = actor->linked;
    st = actor->subState;
    switch (st) {
    case 0:
        actor->subState++;
        if (fixed == 0) {
            actor->x = U16_AT(o, 0x2C) - 0x14;
            actor->y = U16_AT(o, 0x30) - 0xC8;
            actor->z = U16_AT(o, 0x34);
        } else {
            t = D_801498B0;
            k = actor->unk60 - 2;
            p = &t[k];
            actor->x = p->x;
            actor->y = p->y;
            actor->z = p->z;
        }
        actor->renderKind = 0x13;
        actor->rotX = 0x100;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 3);
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_SetIdentityMatrix((u8 *)actor->matrix);
            RotMatrix((u8 *)&actor->rotX, (u8 *)actor->matrix);
            MulMatrix2(g_ViewMatrix, (u8 *)actor->matrix);
            f_AdvanceActorTimedFrameSequence(actor);
        }
        if (D_800BF9DD == 0xE) {
            if ((rand() & 0x3F) == 0) {
                f_SpawnTransientEffectAtFixedPosition(0x107, POS(actor), -0xA);
            }
            actor->x = U16_AT(o, 0x2C) + ((rand() & 3) - 1) * 0x28;
            actor->y = U16_AT(o, 0x30);
            actor->z = U16_AT(o, 0x34);
            actor->behaviour = st;
            actor->subState = 0;
            actor->step = 0;
        } else if (D_800BF9DD < 0xE) {
            f_AnimateNetBridgeFishIdle(actor);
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
void f_UpdateNetBridgeFishAfterCollapse(Actor *actor)
{
    SmallFishBridgeOffsets tbl = D_80109B44;
    SmallFishBridgeOffsets *t;
    u8 *o;
    s32 k;
    s32 n;

    if (actor->unk14[1] == 0) {
        return;
    }
    t = &tbl;
    o = actor->linked;
    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        actor->flags = 1;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        actor->unk47 = 0;
        actor->animation = U8_AT(actor, 0x60) & 3;
        f_SpawnTransientEffectAtFixedPosition(0x107, POS(actor), -0xA);
        actor->x = U16_AT(o, 0x2C) + t->v[actor->unk60];
        actor->y = U16_AT(o, 0x30) - 0x20;
        actor->z = U16_AT(o, 0x34);
        f_StartActorTimedFrameSequence(actor, D_8014C808, 4);
    case 1:
        if (D_800BF9DD >= 0xF) {
            actor->subState++;
            break;
        }
        if (actor->y >= S32_AT(o, 0x30)) {
            if ((rand() & 0xF) == 0) {
                f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x50);
            }
            actor->x = U16_AT(o, 0x2C) + tbl.v[actor->unk60];
            actor->y = U16_AT(o, 0x30) - 0x20;
            actor->z = U16_AT(o, 0x34);
        }
        f_AdvanceActorTimedFrameSequence(actor);
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        n = 3;
        k = actor->animation & n;
        actor->subState = n;
        if (k == 0 || k == 2) {
            actor->velY = -0x1800;
            actor->velZ = 0;
            actor->unk50 = 0x180;
        } else {
            if (k == 1) {
                actor->velZ = 0x400;
            } else {
                actor->velZ = -0x400;
            }
            actor->velY = -0x1000;
            actor->unk50 = 0x200;
        }
    case 3:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        POS_Z(actor) += actor->velZ << 8;
        if (actor->z < S32_AT(o, 0x34) - 0x40) {
            actor->z = U16_AT(o, 0x34) - 0x40;
        } else if (S32_AT(o, 0x34) + 0x40 < actor->z) {
            actor->z = U16_AT(o, 0x34) + 0x40;
        }
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_AdvanceActorTimedFrameSequence(actor);
        if (actor->onGround != 0) {
            actor->subState = 2;
            actor->unk47 = 1 - actor->unk47;
            actor->animation++;
            actor->y -= 8;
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
void f_AnimateNetBridgeFishDropSequence(Actor *actor)
{
    SmallFishDropCounts tbl = D_80109B50;
    u8 *o = actor->linked;
    u16 n;

    switch (actor->subState) {
    case 0:
        if (actor->y >= S32_AT(o, 0x30)) {
            n = tbl.v[actor->unk60 - 2];
            actor->subState++;
            actor->unk5A = 0;
            actor->flags = 1;
            actor->renderKind = 0x10;
            actor->unk47 = 0;
            actor->animation = U8_AT(actor, 0x60) & 1;
            actor->timer = n;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 4);
        }
        break;
    case 1:
    case 5:
        actor->velY = -0x1800;
        actor->unk50 = 0x400;
        actor->subState++;
        break;
    case 2:
    case 4:
    case 6:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->animation != 0) {
            POS_X(actor) += 0x80000;
        } else {
            POS_X(actor) -= 0x80000;
        }
        if (actor->y >= S32_AT(o, 0x30)) {
            POS_Y(actor) = S32_AT(o, 0x30) << 16;
            actor->timer--;
            if (actor->timer == 0) {
                actor->timer = 1;
                actor->subState++;
            } else {
                actor->subState--;
            }
            actor->unk47 = 1 - actor->unk47;
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        break;
    case 3:
    case 7:
        actor->velY = -0x2000;
        actor->unk50 = 0x200;
        actor->flags = 2;
        actor->subState++;
        break;
    case 8:
        if (actor->animation != 0) {
            POS_X(actor) += 0x80000;
        } else {
            POS_X(actor) -= 0x80000;
        }
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        break;
    }
    if ((rand() & 0x3F) == 0) {
        f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x50);
    }
    f_TestAndQueueActorForRender(actor);
    f_AdvanceActorTimedFrameSequence(actor);
    if (actor->subState == 8 && actor->active == 0) {
        actor->behaviour = 2;
        actor->subState = 0;
        actor->step = 0;
    }
}

typedef struct {
    s16 v[6];
} SmallFishSpots;
extern SmallFishSpots D_80109B7C;
/* Animates fixed Small Fish placements through alternating horizontal directions and repeated gravity-driven
 * hops. */
void f_AnimateFixedSmallFishHops(Actor *actor)
{
    SmallFishSpots tbl = D_80109B7C;
    u8 k = U8_AT(actor, 0x60) - 2;
    s16 *p = &tbl.v[k * 3];

    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        actor->flags = 1;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        actor->animation = k;
        actor->unk47 = k;
        actor->x = p[0];
        actor->y = p[1];
        actor->z = p[2];
        f_StartActorTimedFrameSequence(actor, D_8014C808, 4);
        break;
    case 1:
        actor->subState = 2;
        actor->velX = -(actor->animation << 10);
        actor->velY = (actor->animation << 11) - 0x1800;
        actor->unk50 = (actor->animation << 5) + 0x180;
    case 2:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        POS_X(actor) += actor->velX << 8;
        if (actor->x < p[0] - 0x40) {
            actor->x = p[0] - 0x40;
        } else if (p[0] + 0x40 < actor->x) {
            actor->x = p[0] + 0x40;
        }
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_AdvanceActorTimedFrameSequence(actor);
        if (p[1] <= actor->y) {
            actor->subState = 1;
            actor->animation = 1 - actor->animation;
            actor->unk47 = actor->animation;
            actor->y -= 8;
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        break;
    }
}

/* Shared Small Fish callback. Variants cover aquatic plants, net bridge placements, generic linked objects,
 * and Windmill fish. Collection grants item 0x77 and records mapped persistent bits. */
void f_HandleSmallFishActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        AS_S32(actor->resource) = g_FileTableEntry10;
        actor->renderKind = 0x12;
        actor->radius = 0x1E;
        actor->width = 0x28;
        actor->heightOffset = 0x10;
        actor->spriteClut = 0;
        actor->animation = 0;
        actor->unk47 = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->height = 0x20;
        actor->onGround = 0;
        actor->unk6C = 0;
        break;
    case 1:
        switch (actor->subtype) {
        case 0: /* in a water plant */
            f_UpdateAquaticPlantSmallFish(actor);
            break;
        case 1: /* on the net bridge */
            if (D_800BF9DD >= 0xF) {
                actor->behaviour = 1;
            }
            switch (actor->behaviour) {
            case 0:
                f_UpdateNetBridgeFishBeforeCollapse(actor, 0);
                break;
            case 1:
                f_UpdateNetBridgeFishAfterCollapse(actor);
                break;
            }
            break;
        case 2: {
            /* hanging from a part of another actor */
            u8 *b = actor->linked;
            Actor *p = actor;

            switch (p->step) {
            case 0:
                p->step = 1;
                f_StartActorTimedFrameSequence(p, D_8014C808, 4);
                p->renderKind = 0x10;
                p->unk5A = 0xA00;
                p->partFrame = 0xFC;
                p->unk88 = 0x18;
                p->unk47 = 0;
                p->unk8A = 0x50;
                p->unk8C = 0;
            case 1:
                if (b[0x3F] != 0) {
                    p->active = 1;
                    f_QueueClass2Or9ActorForRender(p);
                    f_TransformPointByModelPart(b, (u8 *)&p->unk88, g_ScratchVectorA);
                    p->x = g_ScratchVectorA[0];
                    p->y = g_ScratchVectorA[1];
                    p->z = g_ScratchVectorA[2];
                    f_AdvanceActorTimedFrameSequence(p);
                }
                break;
            }
            break;
        }
        case 3: /* shown in Tomba's hand */
            switch (actor->step) {
            case 0:
                actor->step++;
                f_StartActorTimedFrameSequence(actor, D_8014C808, 4);
                break;
            case 1:
                if (f_UpdateUsedItemAttachmentPresentation(actor) != 0) {
                    actor->state = 3;
                }
                break;
            }
            break;
        case 4: /* falls from the bridge with it */
            if (D_800BF9DD >= 0xF) {
                actor->behaviour = 2;
            }
            switch (actor->behaviour) {
            case 0:
                f_UpdateNetBridgeFishBeforeCollapse(actor, 0);
                break;
            case 1:
                f_AnimateNetBridgeFishDropSequence(actor);
                break;
            case 2:
                f_UpdateNetBridgeFishBeforeCollapse(actor, 1);
                break;
            }
            break;
        case 5: /* hops at its place */
            f_AnimateFixedSmallFishHops(actor);
            break;
        case 6: /* at the windmill, once that event is done */
            switch (actor->step) {
            case 0:
                if (g_EventWinsWindmill == 0xFF) {
                    actor->step = 1;
                    actor->flags = 1;
                    actor->unk7E = actor->x;
                }
                break;
            case 1:
                if (f_TestAndQueueActorForRender(actor) != 0) {
                    f_AnimateSmallFishSuspendedMotion(actor);
                    actor->x = actor->unk7E + actor->unk64;
                }
                break;
            }
            break;
        }
        actor->onGround = 0;
        break;
    case 2: /* taken: into the inventory, and remembered */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            f_AddItemWithMessage(0x77, 1);
            f_DespawnGrabbedItem(actor);
            f_PlaySoundEffect(0x11, 0, 0);
            actor->state = 3;
            if (actor->subtype == 0) {
                g_GameState_u8Array_2[0x177] |= 1 << actor->unk60;
            } else if (actor->subtype == 1 || actor->subtype == 5) {
                g_GameState_u8Array_2[0x178] |= 1 << actor->unk60;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BF9E7;
extern u8 D_800BF9E8;
void f_HandleSmallFishActor();
/* Spawns f_HandleSmallFishActor for the requested variant and slot, suppressing persistent aquatic-plant and
 * town fish that were already collected. */
u8 *f_SpawnSmallFishActor(Actor *actor, u8 kind, u8 bit)
{
    Actor *p;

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
    p = f_AllocateActor(actor, 1, 2, 0xF);
    if (p != NULL) {
        p->callback = f_HandleSmallFishActor;
        p->unk60 = bit;
        p->subtype = kind;
        p->behaviour = 0;
        if (kind == 0) {
            if (!((D_800BF9CC >> actor->subtype) & 1)) {
                return p;
            }
            p->x = actor->x;
            p->y = actor->y;
            p->z = actor->z;
            p->behaviour = 1;
        }
    }
    return p;
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } ChickParts;
#define PT_81b1(p, i) (((ChickParts *)(p))->parts[i])
extern s16 g_FreeModelPartCount;
/* Initializes a carried/loose chick actor and its two child model records from the owning controller. */
void f_InitializeCarriedChickActor(Actor *actor)
{
    u8 *o;
    u8 *c;
    u8 *q;
    s32 i;

    actor->partFrame = 2;
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
        return;
    }
    actor->partCount = actor->partFrame;
    actor->renderMode = 4;
    actor->flags = 1;
    actor->radius = 0x50;
    actor->width = 0xA0;
    actor->heightOffset = 0xC8;
    actor->height = 0xDC;
    actor->renderKind = 0;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->state++;
    o = actor->linked;
    actor->x = U16_AT(PTR_AT(o, 0xC4), 0x2C);
    actor->y = U16_AT(PTR_AT(o, 0xC4), 0x30) - 0x3C;
    actor->z = U16_AT(PTR_AT(o, 0xC4), 0x34);
    actor->rotY = U16_AT(PTR_AT(o, 0xC4), 0xA) + 0x400;
    actor->scaleX = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleZ = 0x1000;
    for (i = 0; i < actor->partFrame; i++) {
        c = f_AllocateActorModelPart();
        PT_81b1((u8 *)actor, i) = c;
        S16_AT(c, 6) = -1;
        S16_AT(PT_81b1((u8 *)actor, i), 0) = 0;
        q = PT_81b1((u8 *)actor, i);
        if (i == 0) {
            S16_AT(q, 2) = -0x7A;
        } else {
            S16_AT(q, 2) = 0;
        }
        S16_AT(PT_81b1((u8 *)actor, i), 4) = 0;
        S16_AT(PT_81b1((u8 *)actor, i), 8) = 0;
        S16_AT(PT_81b1((u8 *)actor, i), 0xA) = 0;
        S16_AT(PT_81b1((u8 *)actor, i), 0xC) = 0;
        S16_AT(PT_81b1((u8 *)actor, i), 0x38) = 0x1000;
        S16_AT(PT_81b1((u8 *)actor, i), 0x3A) = 0x1000;
        S16_AT(PT_81b1((u8 *)actor, i), 0x3C) = 0x1000;
        PT_81b1((u8 *)actor, i)[0x3F] = 0;
        f_SetActorPartModel(PT_81b1((u8 *)actor, i), 0xC, i + 0x50);
    }
    actor->behaviour = 0;
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[4];
} ChickParent;
#define PAR(p) (*(ChickParent **)((u8 *)(p) + 0x10))
s32 f_UpdateCarriedChickCollision(Actor *a);
/* Updates a chick's free-flight motion, collision response, facing, and child-model wing movement before
 * delivery. */
void f_UpdateCarriedChickFlight(Actor *actor)
{
    s32 r;
    s32 ang;
    u8 *c;
    ChickParent *b;
    s32 i;

    f_UpdateCarriedChickMotion(actor);
    r = ((s32 (*)())f_ResolveCarriedChickSurfaceContact)(actor);
    actor->onGround = r;
    if (actor->behaviour == 3) {
        S16_AT(actor->parts[0], 2) = 0;
        i = actor->contactSide + 2;
        b = PAR((u8 *)actor);
        c = b->parts[i];
        c[0x3E] |= 0x40;
        actor->subState = 2;
        goto clear;
    }
    if (actor->hitAngle != 0) {
        f_InitializeCarriedChickFlightVelocity(actor);
    clear:
        actor->step = 0;
        actor->subStep = 0;
        return;
    }
    switch (actor->step) {
    case 0:
        if (f_UpdateCarriedChickCollision(actor) != 0) {
            b = PAR((u8 *)actor);
            actor->velY = rsin(S16_AT(b->parts[1], 8)) >> 4;
            actor->step++;
        }
        break;
    case 1:
        if (r & 0xFF) {
            b = PAR((u8 *)actor);
            ang = S16_AT(b->parts[1], 8);
            actor->velY = rsin(ang) >> 4;
            if (ang < 0x800) {
                actor->speed += 0x100;
                if (actor->speed > 0x1000) {
                    actor->speed = 0x1000;
                }
            } else {
                actor->speed -= 0x100;
                if (actor->speed < -0x1000) {
                    actor->speed = -0x1000;
                }
            }
            if (actor->speed > 0) {
                actor->contactSide = 0;
            } else if (actor->speed < 0) {
                actor->contactSide = 1;
            }
        }
        break;
    }
    if ((u32)(AS_U16(actor->rotX) - 0x400) > 0x800) {
        S16_AT(actor->parts[0], 2) = 0;
    } else {
        S16_AT(actor->parts[0], 2) = (u32)(rcos(actor->rotX) * 5) >> 9;
        if (S16_AT(actor->parts[0], 2) < 0) {
            S16_AT(actor->parts[0], 2) = -S16_AT(actor->parts[0], 2);
        }
    }
    if (actor->unk60 != 0) {
        f_SetCameraFocusPosition(POS(actor));
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[8];
} ChickNest;
s32 f_UpdateCarriedChickCollision(Actor *a);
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
    /* b = the barrel seesaw whose top the chick must reach. */
    switch (st) {
    case 0: /* the jump: higher the more the board is tilted */
        v = S16_AT(b->parts[1], 8);
        if (v >= 0x801) {
            v |= 0xF000;
        }
        v <<= 3;
        if (a[0x5F] != 0) {
            S16_AT(a, 0x44) = -0x1000;
            S16_AT(a, 0x4A) = -0x1A00 - v;
        } else {
            S16_AT(a, 0x44) = 0x1000;
            S16_AT(a, 0x4A) = v - 0x1A00;
        }
        a[0xBF] = 1;
        S16_AT(a, 0x80) = 0x1E;
        S16_AT(a, 0x82) = 0x3C;
        a[6]++;
        break;
    case 1: /* in the air */
        f_UpdateCarriedChickMotion(a);
        a[0x29] = ((s32 (*)())f_ResolveCarriedChickSurfaceContact)(a);
        /* It is in the barrel (part 2 or 3): head for its middle. */
        if (f_UpdateCarriedChickCollision(a) != 0) {
            a[0xBF] = 2;
            a[0x5E] = 0;
            a[0x29] = 0;
            PTR_AT(a, 0xC0)[0x3F] = 0xF;
            S16_AT((u8 *)b, 0x7A) = (a[0x5F] += 2);
            S16_AT(a, 0x48) = U16_AT(b->parts[a[0x5F]], 0x2C) - U16_AT(a, 0x2E);
            S16_AT(a, 0x4C) = U16_AT(b->parts[a[0x5F]], 0x34) - U16_AT(a, 0x36);
            S16_AT(a, 0x48) >>= 3;
            S16_AT(a, 0x4C) >>= 3;
            S16_AT(a, 0x40) = 8;
            if ((((u8 *)b)[0x5E] & 2) && S16_AT((u8 *)b, 0x6C) == S16_AT((u8 *)b, 0x7A)) {
                ang = U16_AT((u8 *)b, 0x6E) & 0xFFF;
            } else {
                ang = U16_AT(b->parts[a[0x5F]], 0xC);
            }
            /* The barrel is upside down. */
            if ((s16)ang == 0x800) {
                U16_AT((u8 *)b, 0x7A) |= 4;
            }
            a[6]++;
        }
        S16_AT(a, 0x84) = (S16_AT(a, 0x4A) >> 5) + 0x64;
        S16_AT(a, 0x86) = S16_AT(a, 0x84) * 2;
        break;
    case 2:
        /* Into the nest: remember which chick, in which barrel. */
        if (!(U16_AT((u8 *)b, 0x7A) & 2)) {
            u8 *g;

            if (S16_AT(b->parts[a[0x5F]], 0xC) == 0x800) {
                a[0x5F] |= 4;
            }
            if (a[3] == 1) {
                a[0x5F] <<= 4;
            }
            g = g_GameState_u8Array_2;
            g[0x182] |= a[0x5F];
            /* The first one of all starts event 0x3C. */
            if (S16_AT(a, 0x60) != 0) {
                if (f_StartEvent(0x3C) >= 0) {
                    g[0x1A2] = 0xFF;
                } else {
                    g[0x1A2] = 0;
                }
                S16_AT(a, 0x40) = 0x2D;
                a[6]++;
            } else {
                a[4] = 3;
            }
        } else {
            /* falling into the barrel, getting smaller */
            if (--S16_AT(a, 0x40) > 0) {
                U16_AT(a, 0x2E) += U16_AT(a, 0x48);
                U16_AT(a, 0x36) += U16_AT(a, 0x4C);
            } else {
                ang = U16_AT(b->parts[a[0x5F]], 0x2C);
                U16_AT(a, 0x2E) = ang;
                U16_AT(a, 0x36) = U16_AT(b->parts[a[0x5F]], 0x34);
            }
            S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 8;
            U16_AT(a, 0x54) = (U16_AT(a, 0x54) + (S16_AT(a, 0x44) >> 4)) & 0xFFF;
            f_UpdateCarriedChickCollision(a);
            U16_AT(a, 0xB8) -= 0x40;
            U16_AT(a, 0xBA) -= 0x40;
            U16_AT(a, 0xBC) -= 0x40;
        }
        break;
    case 3: /* 45 frames later the camera goes back */
        if (--S16_AT(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            S16_AT(a, 0x60) = 0;
            D_800BF841 = 0;
            a[4] = 3;
        }
        break;
    }
    /* The first time the camera follows it. */
    if (S16_AT(a, 0x60) != 0) {
        f_SetCameraFocusPosition(a + 0x2C);
    }
}

extern u8 **D_800E7E74;
/* Converts a loose chick into its captured/carried flight state. When g_ChickFromAnEggEventState is zero,
 * stores 1 << reward_type to identify the triggering chick variant, starts tracked sequence 8, and marks this
 * chick to start event 0x3C (Chick from an Egg) on nest delivery. Later captures skip that one-time
 * presentation. */
void f_CaptureLooseChickActor(Actor *actor)
{
    s16 v[8];
    u8 *g;
    s32 k;
    u8 **p;
    u8 *q;

    v[1] = U16_AT(actor->parts[1], 0x2C);
    v[3] = U16_AT(actor->parts[1], 0x30);
    v[5] = U16_AT(actor->parts[1], 0x34);
    f_SpawnEffectTemplateInstances(PTR_AT(actor->parts[1], 0x40), v, 0x400, 4);
    f_PlaySoundEffect(0xC, 0, 0);
    g_FreeModelPartCount++;
    p = D_800E7E74;
    q = actor->parts[1];
    D_800E7E74 = p - 1;
    p[-1] = q;
    actor->partFrame--;
    actor->partCount = actor->partFrame;
    actor->y += U16_AT(actor->parts[0], 2);
    S16_AT(actor->parts[0], 2) = 0;
    actor->heightOffset = 0x50;
    actor->height = 0xA0;
    if (f_TestWrappedAngleSide(actor->animation << 4, actor->rotY, 0) != 0) {
        actor->speed = -0x800;
        actor->contactSide = 1;
    } else {
        actor->speed = 0x800;
        actor->contactSide = 0;
    }
    actor->velY = -0x1800;
    actor->unkBF = 1;
    actor->hitAngle = 0;
    actor->velX = rcos(actor->rotY) >> 4;
    actor->velZ = -rsin(actor->rotY) >> 4;
    actor->flags = 9;
    actor->onGround = 0;
    actor->behaviour = 1;
    actor->subState = 1;
    actor->step = 0;
    actor->subStep = 0;
    g = g_GameState_u8Array_2;
    if (g[0x1A2] == 0) {
        k = 1 << actor->subtype;
        D_800BF841 = 1;
        g[0x1A2] = k;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(POS(actor));
        actor->unk60 = 1;
    } else {
        actor->unk60 = 0;
    }
}

void f_UpdateLooseChickPickup(Actor *a);
void f_DetachCarriedChickActor(Actor *a);
/* Shared callback for the carried chick actor. Dispatches initialization, flight, capture, nest delivery, and
 * cleanup. */
void f_HandleCarriedChickActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeCarriedChickActor(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateLooseChickPickup(actor);
            break;
        case 1:
            f_UpdateCarriedChickFlight(actor);
            break;
        case 2:
            f_DeliverCarriedChickToNest(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0 ... 1:
            break;
        case 2 ... 3:
            f_DetachCarriedChickActor(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BF9F2;
void f_HandleCarriedChickActor();
/* Returns the current nest's g_ChickProgress nibble and spawns a carried chick callback when that nibble is
 * empty. */
s32 f_EnsureCarriedChickActor(Actor *actor) {
    s32 n;
    Actor *p;

    if (actor->subtype == 0) {
        n = D_800BF9F2 & 0xF;
    } else {
        n = D_800BF9F2 >> 4;
    }
    if (n == 0) {
        p = f_AllocateActor(actor, 2, 2, 0x13);
        if (p != NULL) {
            p->callback = f_HandleCarriedChickActor;
            p->subtype = actor->subtype;
        }
    }
    return n;
}

/* Updates a loose chick's model pitch from its linked part and calls f_CaptureLooseChickActor when its
 * contact flag becomes nonzero. */
void f_UpdateLooseChickPickup(Actor *actor) {
    s16 v = S16_AT(actor->linked->parts[1], 0x8);

    if (v > 0x800) {
        v |= 0xF000;
    }
    actor->rotX = v >> 1;
    if (actor->hitAngle != 0) {
        f_CaptureLooseChickActor(actor);
    }
}

/* Advances the chick's vertical collision phase and returns nonzero when its contact flag is set. */
s32 f_UpdateCarriedChickCollision(Actor *actor) {
    switch (actor->subStep) {
    case 0:
        if (actor->velY >= 0) {
            actor->unkBF = 2;
            actor->subStep++;
        }
    case 1:
        actor->velY += 0x200;
        if (actor->velY > 0x2000) {
            actor->velY = 0x2000;
        }
        if (actor->onGround != 0) {
            actor->unkBF = 0;
            return 1;
        }
        break;
    }
    return 0;
}

/* Initializes a captured chick's horizontal facing, upward velocity, airborne flag, and collision state
 * before free flight. */
void f_InitializeCarriedChickFlightVelocity(Actor *actor) {
    if (f_TestWrappedAngleSide(actor->animation * 0x10, actor->rotY, 0) != 0) {
        actor->speed = -0x800;
        actor->contactSide = 1;
    } else {
        actor->speed = 0x800;
        actor->contactSide = 0;
    }
    actor->velY = -0x1800;
    actor->unkBF = 1;
    actor->hitAngle = 0;
}

/* Applies the carried chick's horizontal, vertical, and rotational motion from its velocity fields. */
void f_UpdateCarriedChickMotion(Actor *actor) {
    s16 temp_v1;

    temp_v1 = actor->speed;
    POS_X(actor) = (s32) (POS_X(actor) + (temp_v1 * actor->velX));
    POS_Z(actor) = (s32) (POS_Z(actor) + (temp_v1 * actor->velZ));
    if (actor->unkBF == 0) {
        if (actor->onGround != 0) {
            POS_Y(actor) = (s32) (POS_Y(actor) + (actor->speed * actor->velY));
        } else {
            actor->y = (u16) (actor->y + 8);
        }
    } else {
        actor->y = (u16) (actor->y + ((s32) ((u16) actor->velY << 0x10) >> 0x18));
    }
    actor->rotX = (u16) ((actor->rotX + ((s32) ((u16) actor->speed << 0x10) >> 0x14)) & 0xFFF);
}

/* Returns a carried chick to active actor state, derives facing from Tomba, and resumes its collision
 * behavior. */
void f_DetachCarriedChickActor(Actor *actor) {
    actor->state = 1;
    if (f_TestWrappedAngleSide(g_Tomba_yaw, actor->rotY, 0) != 0) {
        actor->animation = (u32)(actor->rotY + 0x800) >> 4;
    } else {
        actor->animation = actor->rotY >> 4;
    }
    f_CaptureLooseChickActor(actor);
}

extern u8 g_EventWhereIsTheBirdsNest;
void f_BeginNestChickIdle(Actor *arg0);
/* Shared nest-chick callback. Handles delivered chick items 0x38 and 0x39, feeding, persistent restoration,
 * and world cleanup.\n\nEvent ownership atlas: starts 0x3D Where is the Bird's Nest?; completes 0x3C Chick
 * from an Egg. */
void f_HandleNestChickActor(Actor *actor)
{
    s32 r;
    s32 k;

    switch (actor->state) {
    case 0:
        f_InitializeNestChickActor(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            f_BeginNestChickIdle(actor);
            break;
        case 1:
            f_UpdateNestChickLanding(actor);
            break;
        case 2:
            f_UpdateNestChickIdle(actor);
            break;
        case 3:
            f_UpdateNestChickQuestState(actor);
            break;
        }
        f_AdvanceActorTimedFrameSequence(actor);
        break;
    case 2:
        k = actor->subState;
        if (k < 4) if (k >= 2) {
            if (g_EventWhereIsTheBirdsNest == 0) {
                r = f_StartEvent(0x3D);
            } else {
                r = f_UpdateEvent(0x3C);
            }
            if (r >= 0) {
                f_AddItemWithMessage(actor->behaviour == 0 ? 0x39 : 0x38, 1);
                f_DespawnGrabbedItem(actor);
                actor->behaviour |= 8;
                if (actor->subtype == 1) {
                    actor->behaviour <<= 4;
                    g_GameState.pad1[0x181] &= 0xF;
                } else {
                    g_GameState.pad1[0x181] &= 0xF0;
                }
                g_GameState.pad1[0x181] |= actor->behaviour;
            }
            actor->state = 3;
        }
        f_TestAndQueueActorForRender(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[2]; } NestParent;
/* Initializes nest chick variants, positions, animation, collision, and movement fields for loose, delivered,
 * or feeding states. */
void f_InitializeNestChickActor(Actor *actor) {
    NestParent *l;
    s32 m = actor->subtype;
    s32 b;

    actor->state++;
    b = g_FileTableEntry10;
    actor->renderKind = 0x10;
    actor->renderMode = 0;
    S16_AT(actor, 0x5A) = 0;
    actor->partFrame = 0;
    AS_S32(actor->resource) = b;
    switch (m) {
    case 0:
    case 1:
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0x16);
        l = *(NestParent **)((u8 *)&actor->linked);
        actor->unk47 = 0;
        actor->x = S16_AT(l->parts[actor->unk60], 0x2C);
        actor->y = S16_AT(l->parts[actor->unk60], 0x30);
        actor->z = S16_AT(l->parts[actor->unk60], 0x34);
        if (actor->unk60 & 1) {
            actor->zone = 0xA;
        } else {
            actor->zone = 1;
        }
        break;
    case 2:
    case 4:
    case 5:
        if (actor->subtype & 1) {
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0x1B);
            actor->timer = 1;
        } else if (actor->subtype & 2) {
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0x17);
            actor->timer = 4;
        } else {
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0xD);
            actor->timer = 1;
        }
        actor->unk47 = 1;
        actor->x = 0x1040;
        actor->y = -0xA8C;
        actor->z = 0x1A41;
        if (actor->subtype & 1) {
            actor->velY = -0x1600;
        } else if (actor->unk68 == 0) {
            actor->velY = -0x1A00;
        } else {
            actor->velY = -0x1200;
        }
        actor->unk50 = 0x100;
        actor->speed = 0x800;
        actor->unk64 = 1;
        actor->zone = 3;
        actor->subState = 3;
        break;
    case 3:
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0x17);
        actor->x = 0x1040;
        actor->y = -0xABC;
        if (actor->unk68 & 1) {
            actor->z = 0x1B41;
        } else {
            actor->z = 0x1BD1;
        }
        actor->speed = 0;
        actor->timer = 1;
        actor->unk64 = 0;
        actor->zone = 3;
        actor->unk47 = 1;
        actor->subState = 3;
        actor->step = 1;
        break;
    }
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
}

/* Updates the chick's falling and landing animation before entering its nest idle state. */
void f_UpdateNestChickLanding(Actor *actor)
{
    s32 r;

    f_ResolveActorAreaPlanePosition(actor);
    switch (actor->step) {
    case 0:
        actor->timer--;
        if (actor->timer < 0) {
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0x17);
            actor->step++;
        }
    case 1:
        f_AdvanceActorTimedFrameSequence(actor);
        actor->y += actor->velY;
        r = f_ProbeActorTerrainAlongFacing(actor, 0, 0x1E);
        if (r != 0) {
            if (actor->active != 0) {
                f_PlaySoundEffect(0x98, 0x12, 0);
            }
            if (r & 1) {
                f_ApplyTerrainProfileOrientationToActor(actor);
                actor->unk64 = 0;
            } else {
                f_ApplyAreaPlaneDirectionToActor(actor);
                actor->unk64 = 4;
            }
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0x17);
            actor->speed = 0x800;
            actor->flags = 1;
            actor->radius = 0x1E;
            actor->width = 0x3C;
            actor->heightOffset = 0x3C;
            actor->height = 0x5A;
            actor->subState = 2;
            actor->step = 4;
        }
        break;
    }
}

s32 f_UpdateChickGroundMotion(Actor *a);
s32 f_GetChickNestHorizontalDirection(Actor *a);
/* Randomizes a nest chick's idle, hop, turn, and grounded movement while keeping it near its assigned nest
 * slot. */
void f_UpdateNestChickIdle(Actor *actor)
{
    s16 dir;
    s32 r;

    f_AdvanceActorTimedFrameSequence(actor);
    dir = f_GetChickNestHorizontalDirection(actor);
    if (actor->active != 0 && (g_FrameCounter_u16 & 0x1F) == 0 && (rand() & 1)) {
        f_PlaySoundEffect(0x98, 0x12, 0);
    }
    switch (actor->step) {
    case 0:
        if (dir < 0 && (rand() & 1)) {
            actor->unk47 = 1 - actor->unk47;
        }
        r = rand() & 0xF;
        if (r < 4) {
            actor->step++;
            actor->timer = rand() & 0x1F;
        } else if (r < 10) {
            actor->step = 2;
            actor->timer = rand() & 0x3F;
        } else {
            actor->step = 3;
            actor->unk64 = 1;
            if (rand() & 1) {
                actor->velY = -0x1000;
                actor->unk50 = 0x200;
            } else {
                actor->velY = -0x1400;
                actor->unk50 = 0x100;
            }
        }
        break;
    case 2:
        if (dir >= 0 && dir != actor->unk47) {
            actor->unk47 = 1 - actor->unk47;
        }
        f_UpdateChickGroundMotion(actor);
    case 1:
        actor->timer--;
        if (actor->timer < 0) {
            actor->step = 0;
        }
        break;
    case 3:
        f_ApplyChickVerticalAcceleration(actor);
        if ((s16)f_UpdateChickGroundMotion(actor) != 0) {
            if (dir >= 0 && dir != actor->unk47) {
                actor->unk47 = 1 - actor->unk47;
            }
            actor->speed = 0x400;
            actor->step = 0;
        }
        break;
    case 4:
        if (dir < 0) {
            actor->velY = -0x1000;
            actor->unk50 = 0x200;
            actor->speed = 0;
            actor->unk64 = 1;
            actor->step++;
        } else {
            f_UpdateChickGroundMotion(actor);
        }
        break;
    case 5:
        f_ApplyChickVerticalAcceleration(actor);
        if ((s16)f_UpdateChickGroundMotion(actor) != 0) {
            actor->step = 3;
            actor->unk64 = 1;
            actor->velY = -0x1000;
        }
        break;
    }
}

/* Applies chick ground motion and collision response. Returns the engine collision result. */
s32 f_UpdateChickGroundMotion(Actor *actor)
{
    s16 v;

    if (actor->unk47 == 0) {
        v = -actor->speed;
    } else {
        v = actor->speed;
    }
    POS_X(actor) += v * actor->velX;
    POS_Z(actor) += v * actor->velZ;
    if (actor->unk64 == 0) {
        actor->y += 0xA;
        POS_Y(actor) += v * actor->velY;
    } else if (actor->unk64 & 3) {
        actor->y += actor->velY >> 8;
    }
    f_ResolveActorAreaPlanePosition(actor);
    if (actor->unk64 != 1) {
        v = f_ProbeActorTerrainAlongFacing(actor, 0, 0x1E);
        if (v & 1) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            actor->unk64 = 0;
        } else if (v & 2) {
            f_ApplyAreaPlaneDirectionToActor(actor);
            actor->unk64 = 4;
        }
        return v;
    }
    return 0;
}

s32 f_RestoreFedChicksFromProgress(Actor *a);
s32 f_UseNishikiWingsAtNest(Actor *a);
/* Routes Red Chick 0x38, Blue Chick 0x39, Chick Food 0x4D, and Nishiki Wings 0x54 from inventory into the
 * appropriate nest action. */
s32 f_HandleFeedChicksInventoryUse(s32 *a)
{
    Tomba *tomba;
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
    tomba = g_Tomba;
    if (tomba->zone != 3) {
        return 0;
    }
    if (g_TombaY >= -0x9C3) {
        return 0;
    }
    if (a[7] == 0) {
        if (U16_AT(tomba, 0x4) != 0x1401) {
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
s32 f_RestoreFedChicksFromProgress(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;
    s16 i;
    s16 n;
    s32 v;
    Actor *c;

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
                f_SpawnFedChickNestActor(actor, i, v & 4);
            } else {
                c = f_AllocateActor(actor, 0, 2, 0x14);
                if (c != 0) {
                    c->subtype = 3;
                    c->unk68 = i | 2;
                    c->callback = f_HandleNestChickActor;
                    if (v & 4) {
                        c->spriteClut = 0x343F;
                        c->behaviour = 4;
                    } else {
                        c->spriteClut = 0x347F;
                        c->behaviour = 0;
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
    case 0: /* hopping about */
        f_AdvanceActorTimedFrameSequence(a);
        k = S16_AT(a, 0x64);
        switch (k) {
        case 1:
            if (S16_AT(a, 0x4A) >= 0) {
                S16_AT(a, 0x64)++;
            }
        case 2:
            S16_AT(a, 0x4A) += U16_AT(a, 0x50);
            if (S16_AT(a, 0x4A) > 0x2000) {
                S16_AT(a, 0x4A) = 0x2000;
            }
            break;
        }
        /* On the ground: hop again. */
        if ((s16)f_UpdateChickGroundMotion(a) != 0) {
            S16_AT(a, 0x4A) = -0x1000;
            S16_AT(a, 0x50) = 0x200;
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x4C) = 0;
            S16_AT(a, 0x64) = 1;
            if (--S16_AT(a, 0x40) == 0) {
                /* Another chick in the nest: remember it, one group of bits per nest. */
                if (a[3] == 2) {
                    b = PTR_AT(a, 0x10);
                    S32_AT(b, 0x18)--;
                    a[3]++;
                    if (S16_AT(a, 0x68) == 0) {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x183] |= 2;
                    } else {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x183] |= 0x20;
                    }
                    U16_AT(a, 0x68) |= 2;
                } else if (a[3] == 4) {
                    /* It was fed. */
                    if (S16_AT(a, 0x68) == 0) {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x82] |= 2;
                    } else {
                        u8 *gg = g_GameState_u8Array_2;

                        gg[0x82] |= 0x20;
                    }
                    a[6] = 3;
                    return;
                } else if (a[3] == 5) {
                    /* The last one: the wing scene starts. */
                    g_NishikiWingCutscene = 1;
                    a[4] = 3;
                    return;
                }
                S16_AT(a, 0x40) = (rand() & 0x3F) + 1;
                a[6]++;
            }
        }
        break;
    case 1: /* waiting; the bits of this nest say when it may be fed */
        m = 0x20;
        if (!(U16_AT(a, 0x68) & 1)) {
            m = 2;
        }
        g1 = g_GameState_u8Array_2;
        if (g1[0x82] & m) {
            g1[0x82] |= m << 1;
            g1[0x183] |= m << 2;
            f_SpawnTransientEffectAtFixedPosition(0x10F, a + 0x2C, -0xA);
            S16_AT(a, 0x40) = 2;
            a[6]++;
        } else if (g_Tomba_zone != 3) {
            if (g_Tomba_zone != 0xA || g_TombaX >= 0x170D) {
                a[4] = 3;
            }
        } else if (--S16_AT(a, 0x40) == 0) {
            if (a[1] != 0) {
                if (rand() & 1) {
                    f_PlaySoundEffect(0x98, 0x12, 0);
                }
            }
            S16_AT(a, 0x40) = 1;
            a[6] = 0;
        }
        break;
    case 2: /* eats, then the fed one takes its place */
        if (--S16_AT(a, 0x40) == 0) {
            f_SpawnFedChickNestActor(PTR_AT(a, 0x10), U16_AT(a, 0x68) & 1, a[0x5E]);
            a[4] = 3;
        }
        break;
    case 3: /* both nests: the event of the chicks is done */
        m = 0x40;
        if (S16_AT(a, 0x68) == 0) {
            m = 4;
        }
        g3 = g_GameState_u8Array_2;
        if (g3[0x82] & m) {
            if (S16_AT(a, 0x68) != 0) {
                f_UpdateEvent(0x3E);
                if ((g_Tomba_appearanceFlags & 0x8000) && g3[0x298] != 0) {
                    S32_AT(PTR_AT(a, 0x10), 0x24) = 0x78;
                }
            }
            S32_AT(PTR_AT(a, 0x10), 0x18)--;
            a[4] = 3;
        }
        break;
    }
}

void f_HandleNestChickActor();
/* Spawns a nest chick using the parent's variant, color, and nest slot fields. Returns nonzero on success. */
s32 f_SpawnNestChickFromParent(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 2, 0x14);

    if (p != NULL) {
        p->callback = f_HandleNestChickActor;
        p->subtype = actor->subtype;
        if (U16_AT(actor, 0x7A) & 0x40) {
            p->spriteClut = 0x343F;
            p->behaviour = 4;
        } else {
            p->spriteClut = 0x347F;
            p->behaviour = 0;
        }
        p->unk60 = (U16_AT(actor, 0x7A) >> 4) & 3;
        return 1;
    }
    return 0;
}

/* Starts a nest chick's idle state after its owning controller signals that initial movement is complete. */
void f_BeginNestChickIdle(Actor *actor) {
    if (actor->linked->behaviour == 0) {
        actor->timer = 0x14;
        actor->velY = 0x14;
        actor->subState = 1;
    }
}

/* Applies the two-phase vertical acceleration used by chick hops and caps the downward velocity. */
void f_ApplyChickVerticalAcceleration(Actor *actor) {
    switch (actor->unk64) {
    case 1:
        if (actor->velY >= 0) {
            actor->unk64++;
        }
    case 2:
        actor->velY += actor->unk50;
        if (actor->velY > 0x2000) {
            actor->velY = 0x2000;
        }
        break;
    }
}

extern u8 *D_1F800218;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;
/* Compares a chick with its assigned nest slot and returns left, center, or right as -1, 0, or 1. */
s32 f_GetChickNestHorizontalDirection(Actor *actor) {
    s16 d;

    d = S16_AT(M2C_FIELD((u8 *)actor, AreaPartsOwner **, 0x10)->parts[actor->unk60], 0x2C) - actor->x;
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
s32 f_DeliverChickItemToNest(Actor *actor, s32 item)
{
    u8 m = 1;
    s32 t;
    Actor *p = f_AllocateActor(actor, 0, 2, 0x14);

    if (p == NULL) {
        goto fail;
    }
    f_RemoveItemWithoutMessage(item, 1);
    f_QueueItemMessage(item, 5);
    p->callback = f_HandleNestChickActor;
    p->subtype = 2;
    if (item == 0x39) {
        u8 *g = (u8 *)&g_GameState;

        p->spriteClut = 0x347F;
        p->behaviour = 0;
        g[0x1D8]++;
    } else {
        p->spriteClut = 0x343F;
        p->behaviour = 4;
    }
    m |= p->behaviour;
    if (D_800BF9F3 == 0) {
        t = 0x1E;
        p->unk68 = 0;
    } else {
        f_UpdateEvent(0x3D);
        m <<= 4;
        p->unk68 = 1;
        t = 0x78;
    }
    do {
        AS_S32(actor->next) = t;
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
s32 f_FeedChicksAtNest(Actor *actor) {
    Actor *e;
    u8 *g;

    e = f_AllocateActor(actor, 0, 2, 0x14);
    if (e != NULL) {
        f_RemoveItemWithoutMessage(0x4D, 1);
        e->callback = f_HandleNestChickActor;
        e->subtype = 4;
        g = (u8 *)&g_GameState;
        e->spriteClut = 0;
        if (g[0x82] == 1) {
            e->unk68 = 0;
            g[0x82] |= 0x10;
            e->behaviour = g[0x183] & 4;
        } else {
            e->unk68 = 1;
            e->behaviour = (g[0x183] >> 4) & 4;
        }
        f_QueueResourceMessage(e->behaviour ? 0x4D : 0x4E, 0x41);
        AS_S32(actor->next) = 0x1E;
        return 1;
    }
    return 0;
}

void f_HandleNestChickActor();
/* Consumes Nishiki Wings 0x54 and spawns the nest actor variant that starts the Nishiki Wing cutscene.
 * Returns nonzero on success. */
s32 f_UseNishikiWingsAtNest(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 2, 0x14);

    if (p != NULL) {
        f_RemoveItemWithMessage(0x54, 1);
        p->callback = f_HandleNestChickActor;
        p->subtype = 5;
        p->spriteClut = 0;
        AS_S32(actor->next) = 0x1E;
        return 1;
    }
    return 0;
}

typedef struct {
    s16 x, y, z;
} SVec3Q;
#define C0 (*(u8 **)(a + 0xC0))
extern s16 D_800E8078;
extern SVec3Q g_ScratchVectorA_SVec3Q;
/* Stuck Fishhook line/cutscene actor. It loads the line model, commits progress stage 3, equips the scripted
 * line action, moves Tomba to the fixed endpoint, then commits progress stage 4.\n\nEvent ownership atlas:
 * starts 0x42 The Stuck Fishhook Line. */
void f_HandleStuckFishhookLineActor(u8 *a) {
    Tomba *tomba;
    u8 *e;
    s16 dx, dz;
    s32 dy;
    s32 x, y, z;
    s32 ang;
    s16 n;
    s32 k;

    /* D_800BF9B5 is the step of this event. */
    switch (a[4]) {
    case 0: /* the line, at a fixed place */
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x52) != 0) {
            return;
        }
        S16_AT(a, 0x2E) = 0x4F00;
        S16_AT(a, 0x32) = -0x12A2;
        S16_AT(a, 0x36) = 0x2A6C;
        a[0] = 1;
        a[0x29] = 0;
        S16_AT(a, 0x58) = -0xE3;
        a[4]++;
        S16_AT(C0, 0x38) = 0x1000;
        S16_AT(C0, 0x3A) = 0x1000;
        S16_AT(C0, 0x3C) = 0x1000;
        S16_AT(a, 0xB8) = 0x1400;
        S16_AT(a, 0xBA) = 0x1400;
        S16_AT(a, 0xBC) = 0x1400;
        S16_AT(a, 0x80) = 0x30;
        S16_AT(a, 0x82) = 0x60;
        S16_AT(a, 0x84) = 0x40;
        S16_AT(a, 0x86) = 0x40;
        a[0x2A] = 0x1D;
        f_PlaceActorOnTerrainSurface(a, 0, 0, 0);
        break;
    case 1: /* waiting for Tomba */
        if ((u8)(g_TombaZone - 0x1D) < 3 || D_800BF9B5 == 1) {
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorScaledModelTransforms(a);
            }
        }
        break;
    case 2:
        tomba = g_Tomba;
        /* +5 is set by whoever touches it. */
        switch (a[5]) {
        case 1: /* bends with him */
            if (tomba->facing != 0) {
                S16_AT(a, 0x58) = S16_AT(a, 0x62);
            } else {
                S16_AT(a, 0x58) = (0x1000 - S16_AT(a, 0x62)) & 0xFFF;
            }
            break;
        case 2: /* let go */
            a[0] = 1;
            a[4] = 1;
            a[5] = 0;
            S16_AT(a, 0x58) = 0xE3;
            break;
        case 3: /* he pulls: the event starts */
            switch (a[6]) {
            case 0:
                D_800BF9B5 = 3;
                f_BeginScriptedInteractionAudio(1, 1);
                f_StartEvent(0x42);
                a[6]++;
                break;
            case 1:
                if (tomba->onGround != 0) {
                    S16_AT(a, 0x40) = 6;
                    a[6]++;
                }
                break;
            case 2: /* thrown up: 0x40 frames to the other side */
                if (--S16_AT(a, 0x40) == 0) {
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    tomba->onGround = 0;
                    tomba->facing = 1;
                    f_ResetTombaControlState(tomba);
                    f_SetTombaAnimationIfChanged(tomba, 0x71, 8);
                    a[6]++;
                    dz = 0x204C - tomba->z;
                    dx = 0x49B3 - tomba->x;
                    dy = -0x56C - AS_U16(tomba->y);
                    ang = ratan2(-dz, dx);
                    n = 0x40;
                    tomba->rotY = (ang + 0x800) & 0xFFF;
                    S16_AT(a, 0x40) = 0x40;
                    x = (dx << 8) / n;
                    y = ((s16)dy << 8) / n;
                    z = (dz << 8) / n;
                    S16_AT(a, 0x4A) = -0x3000;
                    S16_AT(a, 0x4E) = x;
                    S16_AT(a, 0x50) = y;
                    S16_AT(a, 0x52) = z;
                    e = g_CameraState_u8Array;
                    S16_AT(e, 0x6E) = -0x100;
                    e[0x64] = 1;
                    S16_AT(e, 0x70) = 0;
                    S16_AT(e, 0x6C) = -0x578;
                    f_PlaySoundEffect(0x25, 0, 0);
                }
                break;
            case 3: /* in the air */
                if (S16_AT(a, 0x40) != 0) {
                    S16_AT(a, 0x40)--;
                    POS_X(tomba) += S16_AT(a, 0x4E) << 8;
                    POS_Y(tomba) += S16_AT(a, 0x50) << 8;
                    POS_Z(tomba) += S16_AT(a, 0x52) << 8;
                    tomba->onGround = 0;
                } else {
                    a[6]++;
                    D_800E8078 = 0x800;
                }
                if ((S16_AT(a, 0x4A) += 0x180) > 0x3000) {
                    S16_AT(a, 0x4A) = 0x3000;
                }
                POS_Y(tomba) += S16_AT(a, 0x4A) << 8;
                break;
            case 4: /* landed on the other side (zone 0x22) */
                D_800BF9B5 = 4;
                tomba->x = 0x49B3;
                tomba->y = -0x56C;
                tomba->z = 0x204C;
                tomba->onGround = 1;
                tomba->zone = 0x22;
                g_TombaZone = 0x22;
                a[4]++;
                break;
            }
            /* Meanwhile the hook stays in his hand and the camera follows him. */
            g_ScratchVectorA_SVec3Q.x = 0;
            k = AS_S32(tomba->parts[7]);
            g_ScratchVectorA_SVec3Q.y = 0;
            g_ScratchVectorA_SVec3Q.z = 0;
            f_PositionActorFromModelParts(a, 0, k, k, &g_ScratchVectorA_SVec3Q);
            f_SetCameraFocusPosition(POS(tomba));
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
        S32_AT(a, 0x3C) = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        S16_AT(a, 0x5C) = 0;
        a[0x5E] = 0;
        a[3] = 1;
        f_StartActorTimedFrameSequence(a, D_8014C808, 0x18);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        S16_AT(a, 0x80) = 0x1E;
        S16_AT(a, 0x82) = 0x3C;
        S16_AT(a, 0x84) = 0x3C;
        S16_AT(a, 0x86) = 0x5A;
        S16_AT(a, 0x50) = 0x100;
        a[0] = 1;
        S16_AT(a, 0x4A) = 0;
        a[5] = 2;
        a[6] = 1;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x64) = 0;
        S16_AT(a, 0x66) = 0;
        a[0x29] = 0;
        break;
    case 1: /* on the ground */
        if (S16_AT(a, 0x66) != 0) {
            f_AdvanceActorTimedFrameSequence(a);
            if (S16_AT(a, 0xE) == 7) {
                U16_AT(a, 0x64) ^= 1;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        switch (a[5]) {
        case 0: /* lies still for a while */
            if (--S16_AT(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 1: /* then, at the right picture, hops again */
            if (S16_AT(a, 0x64) != 0) {
                a[5] = 2;
                S16_AT(a, 0x4A) = -0x1400;
                a[6] = 0;
                S16_AT(a, 0x50) = 0x100;
                S16_AT(a, 0x66) = U16_AT(a, 0xE) - 1;
            }
            break;
        case 2: /* in the air */
            S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 8;
            S16_AT(a, 0x4A) += U16_AT(a, 0x50);
            if (S16_AT(a, 0x66) != 0) {
                S16_AT(a, 0x66)--;
            }
            switch (a[6]) {
            case 0:
                if (S16_AT(a, 0x4A) >= 0) {
                    a[6] = 1;
                }
                break;
            case 1:
                if (a[0x29] != 0) {
                    r = 1;
                } else {
                    r = f_ProbeActorTerrainAlongFacing(a, 0, 0x1E);
                }
                /* Landed. */
                if (r == 1) {
                    a[5] = 0;
                    S16_AT(a, 0x40) = (rand() & 0x3F) + 0x1E;
                    S16_AT(a, 0x66) = r;
                } else if (S16_AT(a, 0x32) > 0) {
                    /* Fell out of the world: the pig is free again. */
                    g_PigBallMinifiedPig = 0;
                    a[4] = 3;
                }
                if (S16_AT(a, 0x4A) > 0x2000) {
                    S16_AT(a, 0x4A) = 0x2000;
                }
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        /* Out of sight for 90 frames: gone, and the pig is free again. */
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
        a[0x29] = 0;
        break;
    case 2: /* taken: item 0x40 */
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
s32 f_SpawnPigBallPickup(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    Actor *e;

    if (g[0xC6] & 2) {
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
    e->callback = f_HandlePigBallPickupActor;
    e->x = actor->x;
    e->y = actor->y;
    e->z = actor->z;
    e->zone = actor->zone;
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, POS(e), -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

#define SL(i) (*(u8 **)(a + 0xC0 + (i) * 4))
void f_ResolveSuspendedPickupChainEndpoint(Actor *a);
/* Updates the Rare Fish or Blue Bucket suspension chain: resolves the endpoint, damps the chain angle,
 * updates the anchor, and positions each allocated chain segment. */
s32 f_UpdateSuspendedPickupChainGeometry(u8 *a)
{
    u8 *p;
    s32 k;
    s32 i;

    f_ResolveSuspendedPickupChainEndpoint(a);
    p = a + 0x60;
    S16_AT(p, 0x14) += U16_AT(p, 0x1A);
    if (S16_AT(p, 0x12) > S16_AT(p, 0x1C)) {
        S16_AT(p, 0x14) -= (S16_AT(p, 0x12) - S16_AT(p, 0x1C)) * 6;
    }
    if (S16_AT(p, 0x14) < 0) {
        if ((s16)(S16_AT(p, 0x14) += 0x64) > 0) {
            S16_AT(p, 0x14) = 0;
        }
    } else {
        if ((s16)(S16_AT(p, 0x14) -= 0x64) < 0) {
            S16_AT(p, 0x14) = 0;
        }
    }
    if (S16_AT(p, 0x14) < -0x3C00) {
        S16_AT(p, 0x14) = -0x3C00;
    } else if (S16_AT(p, 0x14) > 0x3C00) {
        S16_AT(p, 0x14) = 0x3C00;
    }
    S16_AT(p, 0x12) += S16_AT(p, 0x14) >> 8;
    U16_AT(p, 0) = U16_AT(p, 6);
    U16_AT(p, 2) = U16_AT(p, 8) + U16_AT(p, 0x1C);
    k = ((S16_AT(p, 0x12) * 5) >> 4) + 0x19;
    for (i = 0; i < a[8]; i++) {
        S16_AT(SL(i), 0xC) = ((k * (i + 2)) >> 4) - (k >> 5);
    }
}

extern u16 D_801498C4[];
void f_DrawSuspendedPickupChainSegment(Actor *a);
/* Allocates the controller's child records and spawns either the Rare Fish or Blue Bucket pickup according to
 * controller variant. */
void f_InitializeRareFishOrBucketController(Actor *actor)
{
    s32 i;
    u8 *c;
    u8 *p;

    actor->partFrame = 0xD;
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
        return;
    }
    actor->partCount = actor->partFrame;
    for (i = 0; i < actor->partFrame; i++) {
        c = f_AllocateActorModelPart();
        *(u8 **)((u8 *)actor + i * 4 + 0xC0) = c;
        S16_AT(c, 6) = i - 1;
        S16_AT(c, 0) = 0;
        S16_AT(c, 2) = D_801498C4[i];
        S16_AT(c, 4) = 0;
        S16_AT(c, 8) = 0;
        S16_AT(c, 0xA) = 0;
        S16_AT(c, 0xC) = 0;
        f_SetActorPartModel(c, 0xC, i + 0x18);
    }
    actor->renderKind = 0x20;
    actor->renderMode = 0;
    S32_AT(actor, 0x18) = (s32)f_DrawSuspendedPickupChainSegment;
    actor->partFrame--;
    for (i = 0xF; i >= 0; i--) {
        ((s16 *)((u8 *)&actor->unk60))[i] = 0;
    }
    p = (u8 *)&actor->unk60;
    switch (actor->subtype) {
    case 0:
        actor->rotY = 0xD28;
        AS_PTR(actor->linked) = f_SpawnRareFishPickup(actor);
        S16_AT(p, 0x18) = 0;
        S16_AT(p, 0x12) = 0x1A4;
        S16_AT(p, 0x14) = 0;
        S16_AT(p, 0x1A) = 0x280;
        S16_AT(p, 0x1C) = 0x1A4;
        S16_AT(p, 0x1E) = 0;
        break;
    case 1:
        actor->rotY = 0x6A4;
        AS_PTR(actor->linked) = f_SpawnBlueBucketPickup(actor);
        S16_AT(p, 0x18) = 0;
        S16_AT(p, 0x12) = 0x190;
        S16_AT(p, 0x14) = 0;
        S16_AT(p, 0x1A) = 0x280;
        S16_AT(p, 0x1C) = 0x190;
        S16_AT(p, 0x1E) = 0;
        break;
    }
    if (AS_S32(actor->linked) == 0) {
        actor->renderKind = 0;
        S16_AT(p, 0x1A) = 0x200;
    }
    actor->state++;
}

/* Detects when the suspended pickup has reached or left its chain endpoint, extends the visible chain by one
 * segment, and records the linked pickup position as the controller's terminal anchor. */
void f_ResolveSuspendedPickupChainEndpoint(Actor *actor)
{
    s16 *q = (s16 *)((u8 *)&actor->unk60);
    u8 *o = actor->linked;
    u8 *p = actor->parts[12];
    u8 *r = actor->parts[0];

    s16 dx = (S32_AT(p, 0x2C) - S32_AT(r, 0x2C)) >> 1;
    s16 dy = (S32_AT(p, 0x30) - S32_AT(r, 0x30)) >> 1;
    s16 dz = (S32_AT(p, 0x34) - S32_AT(r, 0x34)) >> 1;

    if (f_TestAndQueueActorForRenderWithXYZOffset(actor, dx, dy, dz) == 0) {
        if (o == NULL) {
            return;
        }
        if (o[1] == 0) {
            return;
        }
    }
    actor->active = 1;
    actor->partFrame++;
    f_UpdateActorUnscaledModelTransforms(actor);
    if (o != NULL) {
        S16_AT(o, 0x36) = U16_AT(actor->parts[12], 0x34);
        actor->unk4E = actor->unk60;
        actor->unk50 = q[1];
        actor->unk52 = U16_AT(o, 0x36);
        actor->unk14 = (u8 *)&actor->unk66;
        q[3] = U16_AT(actor->parts[12], 0x2C);
        q[4] = U16_AT(actor->parts[12], 0x30);
        q[5] = U16_AT(actor->parts[12], 0x34);
    }
    actor->partFrame--;
}

/* Integrates and clamps the Blue Bucket suspension angle and angular velocity, then derives the chain anchor
 * position with sine and cosine. */
s32 f_UpdateBlueBucketPendulumMotion(Actor *actor)
{
    u8 *p = (u8 *)&actor->unk60;
    s16 c;

    if (abs(S16_AT(p, 0xC)) >= 0x3D) {
        if (S16_AT(p, 0xE) > 0) {
            S16_AT(p, 0xE) -= 0x80;
        } else {
            S16_AT(p, 0xE) += 0x80;
        }
    }
    if (S16_AT(p, 0xC) > 0) {
        if (S16_AT(p, 0xC) >= 0x10F) {
            S16_AT(p, 0xE) -= 0x400;
        } else {
            S16_AT(p, 0xE) -= 0x200;
        }
    } else if (S16_AT(p, 0xC) < -0x10E) {
        S16_AT(p, 0xE) += 0x400;
    } else {
        S16_AT(p, 0xE) += 0x200;
    }
    if (S16_AT(p, 0xE) > 0x3200) {
        S16_AT(p, 0xE) = 0x3200;
    } else if (S16_AT(p, 0xE) < -0x3200) {
        S16_AT(p, 0xE) = -0x3200;
    }
    c = S16_AT(p, 0xC) += S16_AT(p, 0xE) >> 8;
    if (c != 0) {
        if (c >= 0x12C) {
            S16_AT(p, 0xC) = 0x12C;
        } else if (c < -0x12B) {
            S16_AT(p, 0xC) = -0x12C;
        }
    }
    S16_AT(p, 0) = U16_AT(p, 6) + ((rsin(S16_AT(p, 0xC)) * S16_AT(p, 0x1C)) >> 12);
    S16_AT(p, 2) = U16_AT(p, 8) + ((rcos(S16_AT(p, 0xC)) * S16_AT(p, 0x1C)) >> 12);
}

extern s8 g_TombaZone_s8Array[];
/* f_UpdateBlueBucketSuspension, inlined */
static inline s32 inl_8012894C(Actor *actor) {
    s32 var_v0;
    u8 temp_v1;
    void *temp_v0;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = actor->linked;
        if ((temp_v0 == NULL) || (U8_AT(temp_v0, 0x5E) == 2)) {
            actor->renderKind = 0;
            AS_VOIDP(actor->linked) = NULL;
            actor->subState = (u8) (actor->subState + 1);
        }
        var_v0 = (u8) *((u8 *)g_TombaZone_s8Array) < 6U;
        if (var_v0 != 0) {
            f_UpdateSuspendedPickupChainGeometry(actor);
            return f_UpdateBlueBucketPendulumMotion(actor);
        }
        return var_v0;
    case 1:
        var_v0 = f_UpdateSuspendedPickupChainGeometry(actor);
        return var_v0;
    default:
        return 1;
    }
}
/* Lifecycle callback for the shared Rare Fish and Blue Bucket suspension controller. Variant 0 updates the
 * static chain; variant 1 adds pendulum motion while the pickup remains linked. */
void f_HandleRareFishOrBucketSuspension(Actor *actor) {
    u8 *p;

    switch (actor->state) {
    case 0:
        f_InitializeRareFishOrBucketController(actor);
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            switch (actor->subState) {
            case 0:
                p = actor->linked;
                if (p == NULL || p[0x5E] == 2) {
                    actor->renderKind = 0;
                    AS_PTR(actor->linked) = NULL;
                    actor->subState++;
                }
            case 1:
                f_UpdateSuspendedPickupChainGeometry(actor);
                break;
            }
            break;
        case 1:
            inl_8012894C((s32)actor);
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

/* Updates the static Rare Fish suspension state, detaching the linked pickup after its pickup behavior
 * reaches state 2 and continuing to update the chain geometry. */
s32 f_UpdateRareFishSuspension(Actor *actor) {
    u8 temp_v1;
    void *temp_v0;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = actor->linked;
        if ((temp_v0 == NULL) || (U8_AT(temp_v0, 0x5E) == 2)) {
            actor->renderKind = 0;
            AS_VOIDP(actor->linked) = NULL;
            actor->subState = (u8) (actor->subState + 1);
        }
        /* fallthrough */
    case 1:
        return f_UpdateSuspendedPickupChainGeometry(actor);
    default:
        return 1;
    }
}

/* Updates the Blue Bucket suspension state. Before detachment it runs both chain geometry and pendulum motion
 * in supported areas; after detachment it keeps only the chain geometry active. */
s32 f_UpdateBlueBucketSuspension(Actor *actor) {
    s32 var_v0;
    u8 temp_v1;
    void *temp_v0;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = actor->linked;
        if ((temp_v0 == NULL) || (U8_AT(temp_v0, 0x5E) == 2)) {
            actor->renderKind = 0;
            AS_VOIDP(actor->linked) = NULL;
            actor->subState = (u8) (actor->subState + 1);
        }
        var_v0 = (u8) *((u8 *)g_TombaZone_s8Array) < 6U;
        if (var_v0 != 0) {
            f_UpdateSuspendedPickupChainGeometry(actor);
            return f_UpdateBlueBucketPendulumMotion(actor);
        }
        return var_v0;
    case 1:
        var_v0 = f_UpdateSuspendedPickupChainGeometry(actor);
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
            S16_AT(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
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

/* Runs the Star-shaped Cog installation cutscene: removes item 0x24 with its alternate message, advances Net
 * Bridge cutscene stage 9, sets camera targets, and closes dialogue. */
void f_RunNetBridgeCogInstallationCutscene(Actor *actor) {
    u8 *g;

    switch (actor->step) {
    case 0:
        f_InitializeActorScript(actor, D_8001B860, D_80149E50[D_800BF830]);
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 1:
        if (actor->scriptStatus == 0) {
            f_RemoveItemWithAltMessage(0x24, 1);
            D_800BF9DD = 9;
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0) {
            g = (u8 *)g_SceneState;
            S16_AT(g, 0x22) = 0xB4;
            S16_AT(g, 0x1E) = 0;
            S16_AT(g, 0x26) = 0xFA;
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    case 3:
        if (f_UpdateScriptedInteractionApproach(actor, 0) != 0 && actor->scriptStatus == 0) {
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    case 4:
        if (actor->scriptStatus == 0xFF) {
            f_StartCurrentScriptActorConversation();
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_UpdateActorOrbitAroundAnchor(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern s16 D_800BF82A;
/* Gold Fishhook recovery sequence. Animates the hook, spawns its variant-1 pickup, advances
 * GoldFishhookProgress, and restores control. */
void f_HandleGoldFishhookRecovery(Actor *actor) {
    u8 *g = g_CameraState_u8Array;

    switch (actor->step) {
    case 0:
        S32_AT(actor, 0x80) = f_PlaySoundEffect(0x9D, -0xD, 0x28);
        f_InitializeActorScript(actor, D_8001B860, D_80149E50[D_800BF830]);
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 1:
        if (actor->scriptStatus != 0) {
            break;
        }
        actor->velY = -8;
        actor->step++;
        break;
    case 2:
        actor->velY -= 2;
        if (actor->velY < -0x4F) {
            actor->velY = -0x50;
        }
        actor->unk50 += actor->velY;
        if (actor->unk50 > D_800BF82A - 0x500) {
            break;
        }
        f_StopSoundEffectHandle(S32_AT(actor, 0x80));
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 3:
        if (actor->scriptStatus != 0) {
            break;
        }
        f_SpawnGoldFishhookPickup(actor, 0);
        g_GameState.pad1[0x16E] |= 0x12;
        f_PlaySoundEffect(0x90, -0x17, 0x38);
        actor->step++;
        break;
    case 4:
        if ((D_800BF9DF & 0xF) != 0xF) {
            break;
        }
        f_SpawnSmallFishActor(actor, 5, 2);
        f_SpawnSmallFishActor(actor, 5, 3);
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 5:
        if (actor->scriptStatus != 0) {
            break;
        }
        f_UpdateCameraFollowTomba();
        g[0x64] = 0;
        actor->rotY = ratan2(actor->z - g_TombaZ, g_TombaX - actor->x) & 0xFFF;
        g_InteriorTransitionGate = 3;
        f_SetActorAnimationIfChanged(actor, 0, 4);
        actor->step++;
        break;
    case 6:
        if (g_InteriorTransitionGate != 0) {
            break;
        }
        actor->velY = 0x48;
        actor->step++;
        break;
    case 7:
        actor->velY -= 2;
        if (actor->velY < 8) {
            actor->velY = 8;
        }
        actor->unk50 += actor->velY;
        if (actor->unk50 >= D_800BF82A) {
            actor->unk50 = D_800BF82A;
            actor->scriptStatus = 2;
            actor->step++;
        }
    case 8:
        if (actor->scriptStatus == 0xFF) {
            f_StartCurrentScriptActorConversation();
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_UpdateActorOrbitAroundAnchor(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 *D_80149E70;
extern u8 D_800BFAD8;
/* Runs the area-selected dialogue and either closes it when Tomba lacks the Star-shaped Cog or loops into the
 * Cog-specific response while the item is owned. */
void f_RunStarShapedCogRequirementDialogue(Actor *actor) {
    switch (actor->step) {
    case 0:
        f_InitializeActorScript(actor, D_8001B860, D_80149E50[D_800BF830]);
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFAD8 != 0) {
                f_InitializeActorScript(actor, D_8001B860, D_80149E70);
                actor->scriptStatus = 2;
                actor->unkBF = 0xD;
                actor->step = 1;
            } else {
                f_StartCurrentScriptActorConversation();
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_UpdateActorOrbitAroundAnchor(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

s32 f_TurnBucketNpcScriptStep(u8 *a) {
    if (((U16_AT(a, 0x72) - U16_AT(a, 0x58)) & 0xFFF) < 0x800) {
        S16_AT(a, 0x58) += 0x3C;
    } else {
        S16_AT(a, 0x58) -= 0x3C;
    }
    if (((S16_AT(a, 0x72) - S16_AT(a, 0x58)) & 0xFFF) < 0x3C) {
        S16_AT(a, 0x58) = S16_AT(a, 0x72);
        return 1;
    }
    return 0;
}

/* Changes a Kainen's House child model's rotation speed as rescue progress crosses 6, 7, and 0x10. */
void f_UpdateKainenHouseRotatingEffect(Actor *actor) {
    u8 *p;
    s32 d;

    if (f_TestAndQueueActorForRender(actor) != 0) {
        switch (actor->subState) {
        case 0:
            if (g_GameState.pad1[0x47] == 0xFF) {
                actor->subState = 5;
                actor->unk94 = 0x40;
            } else if (g_GameState.pad1[0x16F] >= 7) {
                actor->subState = 3;
                actor->unk94 = 0x100;
            } else {
                actor->subState = 1;
                actor->unk94 = 0x200;
            }
            break;
        case 1:
            if (D_800BF9E0 >= 6) {
                actor->subState++;
            }
            break;
        case 2:
            if ((actor->unk94 -= 0x20) <= 0x100) {
                actor->unk94 = 0x100;
                actor->subState++;
            }
            break;
        case 3:
            if (D_800BF9E0 >= 0x10) {
                actor->subState++;
            }
            break;
        case 4:
            if ((actor->unk94 -= 8) <= 0x40) {
                actor->unk94 = 0x40;
                actor->subState++;
            }
            break;
        case 5:
            break;
        }
        p = actor->parts[0];
        d = AS_U16(actor->unk94);
        S16_AT(p, 0xC) += d;
        f_UpdateActorUnscaledModelTransforms(actor, d);
    }
}

extern u8 *f_AllocateActor();
void f_HandleInteriorEffectActor(Actor *a);
/* Updates a Windmill interior child effect during cutscene stages 8, 9, and 0x0F; removes it outside the
 * Windmill interior. */
void f_UpdateWindmillInteriorEffect(Actor *actor)
{
    u8 *b = actor->linked;
    u8 *g;
    Actor *c;
    s32 i;

    if (g_InsideWeaponlessInterior == 0 || (g = (u8 *)&g_GameState, g[0x4C] == 0xFF)) {
        actor->state = 3;
        return;
    }
    switch (actor->subState) {
    case 0:
        if (g[0x16E] == 8) {
            c = f_AllocateActor(actor, 0x82, 3, 7);
            if (c != NULL) {
                c->callback = f_HandleInteriorEffectActor;
                c->subtype = 4;
                c->x = actor->x;
                c->y = actor->y;
                c->z = actor->z;
                c->rotX = actor->rotX;
                c->rotY = actor->rotY;
                c->rotZ = actor->rotZ;
            }
            for (i = 0; i < actor->partFrame; i++) {
                S16_AT(PARTS((u8 *)actor)[i], 0x3A) = 0x96;
            }
            actor->subState++;
        }
        break;
    case 1:
        for (i = 0; i < actor->partFrame; i++) {
            u8 *p = PARTS((u8 *)actor)[i];
            if (S16_AT(p, 8) < 0x540) {
                S16_AT(p, 8) += 0x40;
            }
        }
        if (D_800BF9DE == 9) {
            actor->timer = 8;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->timer != 0) {
            actor->timer--;
            break;
        }
        for (i = 0; i < actor->partFrame; i++) {
            u8 *p = PARTS((u8 *)actor)[i];
            if (S16_AT(p, 8) >= 0x2C1) {
                S16_AT(p, 8) -= 0x40;
            }
        }
        if (D_800BF9DE == 0xF) {
            actor->subState++;
        }
        break;
    case 3:
        for (i = 0; i < actor->partFrame; i++) {
            u8 *p = PARTS((u8 *)actor)[i];
            if (S16_AT(p, 8) >= 0xC1) {
                S16_AT(p, 8) -= 0x40;
            }
        }
        break;
    }
    actor->rotY = S16_AT(b, 0xA);
    actor->x = S16_AT(b, 0x2C);
    actor->y = S16_AT(b, 0x30);
    actor->z = S16_AT(b, 0x34);
    actor->active = 1;
    f_UpdateActorSequentialAxisModelTransforms(actor);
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
void f_InitializeTableDrivenInteriorEffect(Actor *actor)
{
    u8 *q;
    s16 *t;
    s32 i;

    if (actor->subtype < 2) {
        actor->partFrame = 4;
    } else {
        actor->partFrame = 1;
    }
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
        return;
    }
    actor->partCount = actor->partFrame;
    actor->state++;
    actor->renderMode = 0;
    actor->renderKind = 0;
    t = D_80149EBC[actor->subtype >> 1];
    for (i = 0; i < actor->partFrame; i++) {
        q = f_AllocateActorModelPart();
        PT_ff7a((u8 *)actor, i) = q;
        S16_AT(q, 6) = *t++;
        S16_AT(PT_ff7a((u8 *)actor, i), 0) = 0;
        S16_AT(PT_ff7a((u8 *)actor, i), 2) = 0;
        S16_AT(PT_ff7a((u8 *)actor, i), 4) = 0;
        S16_AT(PT_ff7a((u8 *)actor, i), 8) = *t++;
        S16_AT(PT_ff7a((u8 *)actor, i), 0xA) = *t++;
        S16_AT(PT_ff7a((u8 *)actor, i), 0xC) = *t++;
        f_SetActorPartModel(PT_ff7a((u8 *)actor, i), 0xC, *t++);
    }
}

#define PT(p, i) (((AreaPartsOwner *)(p))->parts[i])
/* Initializes interior-effect variant 3 with four quarter-turn records and the fixed scene bounds used by the
 * Windmill interior cutscene effect. */
void f_InitializeWindmillInteriorRotorEffect(Actor *actor)
{
    u8 *q;
    s32 i;
    s32 n;

    n = 4;
    actor->partFrame = n;
    if (g_FreeModelPartCount < 4) {
        actor->state = 3;
        return;
    }
    actor->partCount = 4;
    actor->renderKind = 5;
    actor->renderMode = 0;
    actor->state++;
    for (i = 0; i < actor->partFrame; i++) {
        q = f_AllocateActorModelPart();
        PT((u8 *)actor, i) = q;
        S16_AT(q, 6) = -1;
        S16_AT(PT((u8 *)actor, i), 0) = 0;
        S16_AT(PT((u8 *)actor, i), 2) = 0x40;
        S16_AT(PT((u8 *)actor, i), 4) = 0;
        S16_AT(PT((u8 *)actor, i), 8) = 0x400;
        S16_AT(PT((u8 *)actor, i), 0xA) = i << 10;
        S16_AT(PT((u8 *)actor, i), 0xC) = 0;
        S32_AT(PT((u8 *)actor, i), 0x40) = 0;
        S16_AT(PT((u8 *)actor, i), 0x3A) = 0x369;
    }
    actor->unk60 = 0xD;
    actor->unk62 = 0x3CF7;
    actor->unk64 = -0x7728;
    actor->unk66 = -0x7721;
    actor->unk68 = -0x6828;
    actor->unk6A = -0x6821;
    actor->unk6C = 0x28;
    actor->unk6E = 0x50;
    S16_AT(actor, 0x70) = -8;
}

/* Initializes interior-effect variant 4 by cloning four transforms from its linked actor, reversing X
 * rotation, and offsetting each record along the linked transform. */
void f_InitializeLinkedWindmillInteriorEffect(Actor *actor)
{
    u8 *o;
    u8 *q;
    s32 i;
    s32 n;

    n = 4;
    actor->partFrame = n;
    o = actor->linked;
    if (g_FreeModelPartCount < 4) {
        actor->state = 3;
        return;
    }
    actor->partCount = 4;
    actor->renderKind = 5;
    actor->renderMode = 0;
    actor->state++;
    for (i = 0; i < actor->partFrame; i++) {
        q = f_AllocateActorModelPart();
        PT((u8 *)actor, i) = q;
        S16_AT(q, 6) = -1;
        S16_AT(PT((u8 *)actor, i), 0x3A) = 0x2D3;
        S16_AT(PT((u8 *)actor, i), 0) = U16_AT(PT(o, i), 0);
        S16_AT(PT((u8 *)actor, i), 2) = U16_AT(PT(o, i), 2);
        S16_AT(PT((u8 *)actor, i), 4) = U16_AT(PT(o, i), 4);
        S16_AT(PT((u8 *)actor, i), 8) = -U16_AT(PT(o, i), 8);
        S16_AT(PT((u8 *)actor, i), 0xA) = U16_AT(PT(o, i), 0xA);
        S16_AT(PT((u8 *)actor, i), 0xC) = U16_AT(PT(o, i), 0xC);
        S32_AT(PT((u8 *)actor, i), 0x40) = 0;
        f_SetIdentityMatrix(g_ScratchMatrix0);
        RotMatrixX(S16_AT(PT(o, i), 8), g_ScratchMatrix0);
        RotMatrixY(S16_AT(PT(o, i), 0xA), g_ScratchMatrix0);
        RotMatrixZ(S16_AT(PT(o, i), 0xC), g_ScratchMatrix0);
        g_ScratchVectorA[0] = 0;
        g_ScratchVectorA[1] = 0x369;
        g_ScratchVectorA[2] = 0;
        ApplyMatrixSV(g_ScratchMatrix0, g_ScratchVectorA, g_ScratchVectorB);
        S16_AT(PT((u8 *)actor, i), 0) = U16_AT(PT((u8 *)actor, i), 0) + g_ScratchVectorB[0];
        S16_AT(PT((u8 *)actor, i), 2) = U16_AT(PT((u8 *)actor, i), 2) + g_ScratchVectorB[1];
        S16_AT(PT((u8 *)actor, i), 4) = U16_AT(PT((u8 *)actor, i), 4) + g_ScratchVectorB[2];
    }
    actor->unk60 = 0xD;
    actor->unk62 = 0x3CF7;
    actor->unk64 = -0x7728;
    actor->unk66 = -0x7721;
    actor->unk68 = -0x6828;
    actor->unk6A = -0x6821;
    actor->unk6C = 0x28;
    actor->unk6E = 0x50;
    S16_AT(actor, 0x70) = -8;
}

/* Shared lifecycle callback for five interior visual variants. Variants 0/1 rotate table-driven records,
 * variant 2 updates the Kainen's House effect, and variants 3/4 update Windmill interior effects. */
void f_HandleInteriorEffectActor(Actor *actor)
{
    Tomba *tomba;
    u8 *c;
    s32 i;
    u8 *p;
    Tomba *g_f;

    switch (actor->state) {
    case 0:
        switch (actor->subtype) {
        case 0 ... 2:
            f_InitializeTableDrivenInteriorEffect(actor);
            break;
        case 3:
            f_InitializeWindmillInteriorRotorEffect(actor);
            break;
        case 4:
            f_InitializeLinkedWindmillInteriorEffect(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            tomba = g_Tomba;
            if (tomba->zone == 0x1F) {
                if (tomba->z < 0x2206) {
                    actor->active = 1;
                }
            } else if ((u8)(tomba->zone - 0x1A) < 5 && tomba->facing == 1) {
                actor->active = tomba->facing;
            } else {
                f_TestAndQueueActorForRender(actor);
            }
            if (actor->active != 0) {
                c = actor->parts[0];
                S16_AT(c, 0xC) += 0x10;
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 1:
            g_f = g_Tomba;
            if ((u32)(g_f->zone - 0x17) < 5 && g_f->facing == 1) {
                actor->active = g_f->facing;
                c = actor->parts[0];
                S16_AT(c, 0xC) += 0x10;
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 2:
            f_UpdateKainenHouseRotatingEffect(actor);
            break;
        case 3:
            f_UpdateWindmillInteriorEffect(actor);
            break;
        case 4:
            if (g_InsideWeaponlessInterior == 0 || g_EventWinsWindmill == 0xFF) {
                actor->state = 3;
                break;
            }
            if (actor->subState == 0) {
                for (i = 0; i < actor->partFrame; i++) {
                    p = *(u8 **)((u8 *)actor + i * 4 + 0xC0);
                    if (S16_AT(p, 8) < -0x7F) {
                        S16_AT(p, 8) += 0x10;
                    }
                }
            }
            actor->active = 1;
            f_UpdateActorSequentialAxisModelTransforms(actor);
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
    s16 v[5];
} CurvedSupportEnds;
typedef struct {
    u8 pad[0x60];
    s16 pts[16];
} CurvedSupport;
extern CurvedSupportEnds D_80149EC4[];
/* Rebuilds the curved support's eight control points between its table-driven endpoints. It distributes
 * horizontal/depth positions symmetrically and applies a sine-derived vertical sag. */
void f_UpdateCurvedSupportGeometry(Actor *actor)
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

    switch (actor->subtype) {
    case 0:
        x0 = D_80149EC4[0].v[1];
        x1 = D_80149EC4[0].v[3];
        dy = actor->unk50 - actor->y;
        d0 = actor->unk4E - x0;
        d1 = (x1 - x0) - d0;
        break;
    case 1:
    case 2:
        x0 = D_80149EC4[actor->subtype].v[2];
        x1 = D_80149EC4[actor->subtype].v[4];
        dy = actor->unk50 - actor->y;
        d0 = actor->unk52 - x0;
        d1 = (x1 - x0) - d0;
        break;
    }
    switch (actor->subtype) {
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
        y = actor->y + ((dy * y) >> 12);
        ((CurvedSupport *)actor)->pts[i * 2] = xa;
        ((CurvedSupport *)actor)->pts[i * 2 + 1] = y;
        ((CurvedSupport *)actor)->pts[(7 - i) * 2] = xb;
        ((CurvedSupport *)actor)->pts[(7 - i) * 2 + 1] = y;
    }
}

void f_DrawCurvedSupportSegments();
/* Lifecycle callback for the curved support controller. It installs the segment renderer, spawns rope swings
 * and contact children for variants 0/1 or a combined scenery child for later variants, initializes
 * endpoints, and updates visible geometry. */
void f_HandleCurvedSupportController(Actor *actor)
{
    s32 i;
    s32 st;

    st = actor->state;
    switch (st) {
    case 0:
        actor->renderKind = 0x20;
        actor->state = 1;
        actor->partFrame = 0;
        actor->partCount = 0;
        S32_AT(actor, 0x18) = (s32)f_DrawCurvedSupportSegments;
        if (actor->subtype < 2) {
            f_SpawnRopeSwingActor(actor, actor->subtype);
            for (i = 0; i < 2; i++) {
                f_SpawnCurvedSupportContactActor(actor, i);
            }
        } else {
            f_SpawnCurvedSupportSceneryActor(actor, actor->subtype);
        }
        actor->radius = D_80149EC4[actor->subtype].v[1];
        actor->width = D_80149EC4[actor->subtype].v[3];
        actor->heightOffset = D_80149EC4[actor->subtype].v[2];
        actor->height = D_80149EC4[actor->subtype].v[4];
        actor->x = (D_80149EC4[actor->subtype].v[1] + D_80149EC4[actor->subtype].v[3]) / 2;
        actor->y = D_80149EC4[actor->subtype].v[0];
        actor->z = (D_80149EC4[actor->subtype].v[2] + D_80149EC4[actor->subtype].v[4]) / 2;
        actor->unk4E = actor->x;
        actor->unk50 = actor->y;
        actor->unk52 = actor->y;
        f_UpdateCurvedSupportGeometry(actor);
        break;
    case 1:
        if (g_TombaZone < 0x20) {
            if (g_TombaZone < 0x19) {
                break;
            }
            f_UpdateCurvedSupportGeometry(actor);
            actor->active = 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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

    w = S16_AT(a, 0x6C) / 2;
    v[0].vx = -w;
    v[1].vx = w;
    v[2].vx = -w;
    v[3].vx = w;
    h = S16_AT(a, 0x6E);
    p.code = 0x2D;
    p.tpage = U16_AT(a, 0x60);
    p.clut = U16_AT(a, 0x62);
    t0 = U16_AT(a, 0x64);
    t1 = U16_AT(a, 0x66);
    t2 = U16_AT(a, 0x68);
    t3 = U16_AT(a, 0x6A);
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
    n = U16_AT(b, 0x3A) / h;
    p.uv0 = t0;
    p.uv1 = t1;
    p.uv2 = t2;
    p.uv3 = t3;
    for (i = 0; i <= n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(&p, v, S16_AT(a, 0x70));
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
    g_ScratchVectorA[0] = U16_AT(p, 0x2C);
    g_ScratchVectorA[1] = U16_AT(p, 0x30);
    g_ScratchVectorA[2] = U16_AT(p, 0x34);
    MulMatrix0(g_Camera_u8Array + 0x28, p + 0x18, g_ScratchMatrix0);
    ApplyRotMatrix(g_ScratchVectorA, g_ScratchMatrix0 + 0x14);
    s = g_ScratchMatrix0;
    c = g_Camera_u8Array;
    S32_AT(s, 0x14) += S32_AT(c, 0x3C);
    S32_AT(s, 0x18) += S32_AT(c, 0x40);
    S32_AT(s, 0x1C) += S32_AT(c, 0x44);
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
        S32_AT(n, 0x10) = parent;
        n[0x28] |= 0x80;
    }
}
/* Emits Windmill-collapse particle effects around the controller. Dense mode emits the primary effect every
 * call; normal mode also cycles four offset positions and emits a secondary effect every eight frames. */
void f_EmitWindmillCollapseParticles(Actor *actor, s32 dense)
{
    s16 v[8];

    if (dense != 0 || !(g_FrameCounter_u16 & 0x1F)) {
        v[1] = actor->x;
        v[3] = actor->y + U16_AT(AS_S32(actor->parts[0]), 2);
        v[5] = actor->z;
        inl_8012A54C(D_8014A244, v, AS_S32(actor->parts[0]));
    }
    if (dense == 0 && !(g_FrameCounter_u16 & 7)) {
        v[1] = actor->x + D_8014A248[((g_FrameCounter_u16 & 0x18) >> 2)];
        v[3] = actor->y + U16_AT(AS_S32(actor->parts[0]), 2) + 0x64;
        v[5] = actor->z + D_8014A248[((g_FrameCounter_u16 & 0x18) >> 2) + 1];
        inl_8012A54C(D_8014A242, v, AS_S32(actor->parts[0]));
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

    a += S16_AT(b, 6) * 4;
    ang = U16_AT(S32_AT(a, 0xC0), 0xA) - 0x100;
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
        S16_AT(c, 0x1E) = U16_AT(b, 0x2C) + dx - 0x78 + i * 0x1E;
        S16_AT(c, 0x22) = U16_AT(b, 0x30);
        S16_AT(c, 0x26) = U16_AT(b, 0x34) + dz - 0x78 + i * 0x1E;
        S16_AT(c, 0xC) = 0xA00;
        f_InitializeEffectSlotFromTemplateIndex(c, S32_AT(b, 0x40), i);
    }
    v[1] = U16_AT(b, 0x2C) + dx;
    v[3] = U16_AT(b, 0x30);
    v[5] = U16_AT(b, 0x34) + dz;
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

    dz = p[5] - S16_AT(g, 0x36);
    dx = p[1] - S16_AT(g, 0x2E);
    ang = (ratan2(-dz, dx) + (S16_AT(PTR_AT(g, 0xC0), 0x16) >> sh)) & 0xFFF;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r < 0x262) {
        r += 4;
    }
    x = (rcos(ang) * r) >> 12;
    z = (rsin(ang) * r) >> 12;
    p[1] = S16_AT(g, 0x2E) + x;
    p[5] = S16_AT(g, 0x36) - z;
    p[3] -= S16_AT(PTR_AT(g, 0xC0), 0x16) >> 6;
    if (p[3] < S16_AT(g, 0x32) + S16_AT(PTR_AT(g, 0xC0), 2) - 0x12C) {
        p[3] = S16_AT(g, 0x32) + S16_AT(PTR_AT(g, 0xC0), 2) - 0x12C;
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

    /* Each step waits for, or sets, a stage of the scene (D_800BF9DE). */
    switch (a[5]) {
    case 0:
        a[5]++;
        break;
    case 1: /* the first view */
        if (D_800BF9DE == 3) {
            a[5]++;
            e[0x64] = 7;
            f_SetCameraTransform(e, D_8014A1B0);
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            D_800BF9DE = 4;
        }
        break;
    case 3: /* the first four parts slide down */
        for (i = 0; i < 4; i++) {
            PART_caa0(a, i)[1] -= 0x10;
            if (PART_caa0(a, i)[1] < 0x5B) {
                PART_caa0(a, i)[1] = 0x5A;
            }
        }
        if (PART_caa0(a, 0)[1] < 0x5B) {
            f_PlaySoundEffect(0x36, -5, 0);
            a[5]++;
            S16_AT(S32_AT(a + (i << 2), 0xC0), 0xE) = 0;
        }
        break;
    case 4: /* the next four swing open, and at the end the four pieces 8-11 break */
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
            i = f_CountEffectTemplates(S32_AT(PART_caa0(a, 8), 0x40), a[0xD]);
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
            S16_AT(a, 0x40) = 3;
        }
        break;
    case 5: /* and are taken away */
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            f_PlaySoundEffect(7, 0, 0);
            for (i = 0; i < 4; i++) {
                u8 **p;
                u8 *q;
                u16 n;

                n = g_FreeModelPartCount;
                p = D_800E7E74;
                q = (u8 *)S32_AT(a + ((i + 8) << 2), 0xC0);
                g_FreeModelPartCount = n + 1;
                D_800E7E74 = p - 1;
                p[-1] = q;
            }
            a[9] -= 4;
            a[8] -= 4;
        }
        break;
    case 6: /* the camera moves on */
        D_800BF9DE = 6;
        S16_AT(a, 0x40) = 0xA;
        a[5]++;
        f_SetCameraTransform(e, D_8014A1BC);
        f_StartCameraTransformInterpolation(e, D_8014A1BC + 0xC, 0x40);
        break;
    case 7:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 8:
        if (f_UpdateCameraTransformInterpolation(e) != 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[5]++;
        }
        break;
    case 9: /* stage 7 */
        if (--S16_AT(a, 0x40) == 0) {
            D_800BF9DE = 7;
            a[5]++;
        }
        break;
    case 10: /* stage 0xA: they swing shut again */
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
        S32_AT(n, 0x10) = (s32)parent;
        n[0x28] |= 0x80;
        return n;
    }
    return 0;
}
static inline void WmTick(u8 *a)
{
    if (a[0x5F] == 0) {
        f_PlaySoundEffect(6, 4, 0x1E);
        a[0x5F] = D_8014A258[(U16_AT(P0_62a6, 0x16) >> 6) & 7];
    } else {
        a[0x5F]--;
    }
}
static inline void WmFace(s16 *e)
{
    u8 *t;

    f_AdvanceWindmillCollapseEffectPoint(e, 1, 2);
    t = D_1F800218;
    e[0x15] = ratan2(-(s16)(U16_AT(t, 0x36) - (u16)e[5]), (s16)(U16_AT(t, 0x2E) - (u16)e[1]));
}
/* Main Windmill mechanism state machine. Drives camera, sound, debris, Tomba motion, and cutscene stages 7
 * through 0x13. */
void f_AnimateWindmillCollapseMainSequence(u8 *a)
{
    u8 *cam = g_CameraState_u8Array;
    s16 sv[6];
    s32 i;
    Tomba *tomba;
    u8 *t;
    s16 *e;
    s32 r;

    switch (a[5]) {
    case 0: /* set up; wait for stage 7 of the scene (D_800BF9DE) */
        switch (a[6]) {
        case 0:
            a[0x5F] = 0;
            a[6]++;
            S16_AT(LAST_91d6, 0x3A) = -U16_AT(P0_62a6, 2);
            for (i = 1; i < 5; i++) {
                S16_AT(P_8014(i), 8) = -0x380;
            }
            S16_AT(P0_62a6, 0xE) = 0;
            break;
        case 1:
            if (D_800BF9DE == 7) {
                Actor *n = f_AllocateActor(P0_62a6, 0x82, 3, 7);

                if (n != 0) {
                    AS_S32(n->callback) = (s32)f_HandleInteriorEffectActor;
                    n->subtype = 3;
                    n->rotX = 0;
                    n->rotY = 0;
                    n->rotZ = 0;
                }
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 1: /* cut to the falling part (part 0) */
        S16_AT(a, 0x42) = 0;
        a[5]++;
        f_SetCameraTransform(cam, D_8014A1D4);
        S16_AT(cam, 0x3E) = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
        break;
    case 2: /* it falls, faster and faster */
        if (D_800BF9DE == 7) {
            break;
        }
        if (++S16_AT(P0_62a6, 0xE) > 0x20) {
            S16_AT(P0_62a6, 0xE) = 0x20;
        }
        U16_AT(P0_62a6, 2) += U16_AT(P0_62a6, 0xE);
        U16_AT(LAST_91d6, 0x3A) -= U16_AT(P0_62a6, 0xE);
        if (S16_AT(a, 0x42) == 0) {
            if (S16_AT(P0_62a6, 2) >= -0x3E7) {
                f_SetCameraTransform(cam, D_8014A1E0);
                S16_AT(P0_62a6, 2) = D_8014A134;
                S16_AT(LAST_91d6, 0x3A) = -U16_AT(P0_62a6, 2);
                S16_AT(P0_62a6, 0xE) = 8;
                S16_AT(a, 0x42) = 1;
            }
            S16_AT(cam, 0x3E) = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
        } else if (S16_AT(P0_62a6, 2) >= -0x383) {
            if (S16_AT(cam, 0x3E) > D_8014A1E8) {
                S16_AT(cam, 0x3E) = D_8014A1E8;
            }
        } else {
            S16_AT(cam, 0x3E) = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
        }
        /* It hits the ground: camera shake, dust. */
        if (S16_AT(P0_62a6, 2) >= -0x13F) {
            S16_AT(P0_62a6, 2) = -0x140;
            S16_AT(LAST_91d6, 0x3A) = 0x140;
            a[5]++;
            cam[0x76] = 1;
            S16_AT(a, 0x40) = 0x14;
            D_800BF9DE = 9;
            f_PlaySoundEffect(0x8E, 0, 0x18);
            sv[1] = U16_AT(a, 0x2E);
            sv[3] = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
            sv[5] = U16_AT(a, 0x36);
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
    case 3: /* the shake ends */
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            cam[0x76] = 0;
        }
        break;
    case 4: /* the camera moves back */
        S16_AT(a, 0x40) = 0x1E;
        a[5]++;
        f_SetCameraTransform(cam, D_8014A1EC);
        f_StartCameraTransformInterpolation(cam, D_8014A1EC + 0xC, 0x40);
        break;
    case 5:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[5]++;
        }
        break;
    case 6: /* the lower parts straighten up */
        if (S16_AT(a, 0x40) == 0) {
            f_PlaySoundEffect(0x1A, 0xA, 0);
            D_800BF9DE = 0xA;
            for (i = 1; i < 5; i++) {
                U16_AT(P_8014(i), 8) += 8;
                if (S16_AT(P_8014(i), 8) >= 0) {
                    S16_AT(P_8014(i), 8) = 0;
                }
            }
            if (S16_AT(P_8014(1), 8) >= 0) {
                a[5]++;
            }
        } else {
            U16_AT(a, 0x40)--;
        }
        f_UpdateCameraTransformInterpolation(cam);
        break;
    case 7: /* the camera moves on */
        a[5]++;
        f_StartCameraTransformInterpolation(cam, D_8014A204, 0x80);
        S16_AT(P0_62a6, 0x10) = 0;
        S16_AT(a, 0x40) = 0x14;
        break;
    case 8: /* it comes loose: noise and dust */
        if (--S16_AT(a, 0x40) == 0) {
            f_PlaySoundEffect(0x90, -2, 0x28);
            a[5]++;
            f_EmitWindmillCollapseParticles(a, 1);
            D_800BF9DE = 0xB;
        }
        f_UpdateCameraTransformInterpolation(cam);
        break;
    case 9: /* dust until the camera arrives */
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            S16_AT(a, 0x40) = 0x3C;
            a[5]++;
            sv[1] = U16_AT(a, 0x2E);
            sv[3] = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
            sv[5] = U16_AT(a, 0x36);
            WmSpawn(D_8014A244, sv, P0_62a6);
        }
        f_EmitWindmillCollapseParticles(a, 0);
        break;
    case 10:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        f_EmitWindmillCollapseParticles(a, 0);
        break;
    case 11: /* Tomba runs to it (scripted) */
        g_Tomba[5] = 0x22;
        g_Tomba[6] = 0;
        D_800BF9DE = 0xC;
        a[5]++;
        S16_AT(P0_62a6, 0x16) = 0;
        S16_AT(P0_62a6, 0x12) = 1;
        a[0x5F] = 0;
    case 12: /* part 0 starts to turn; Tomba is carried round with it */
        WmTick(a);
        f_EmitWindmillCollapseParticles(a, 0);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        U16_AT(P0_62a6, 0x16) += U16_AT(P0_62a6, 0x12);
        e = g_Tomba_x_s16Array;
        f_AdvanceWindmillCollapseEffectPoint(e, 1, 2);
        t = D_1F800218;
        r = ratan2(-(s16)(U16_AT(t, 0x36) - (u16)e[5]), (s16)(U16_AT(t, 0x2E) - (u16)e[1]));
        tomba = (u8 *)e - 0x2C;
        tomba->rotY = r;
        if (S16_AT(P0_62a6, 0x16) > 0x30) {
            a[5]++;
            D_800BF9DE = 0xD;
            f_SetTombaAnimationIfChanged(tomba, 0x71, 0);
            f_SetCameraTransform(cam, D_8014A210);
            sv[1] = U16_AT(a, 0x2E);
            sv[3] = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
            sv[5] = U16_AT(a, 0x36);
            WmSpawn(D_8014A246, sv, P0_62a6);
        }
        break;
    case 13: /* faster */
        WmTick(a);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        U16_AT(P0_62a6, 0x16) += U16_AT(P0_62a6, 0x12);
        WmFace(g_Tomba_x_s16Array);
        if (S16_AT(P0_62a6, 0x16) > 0xF0) {
            D_800BF9DE = 0xE;
            S16_AT(a, 0x40) = 0x1E;
            a[5]++;
        }
        break;
    case 14: /* the same speed for a while */
        WmTick(a);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        WmFace(g_Tomba_x_s16Array);
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 15: /* faster, up to 0x180 */
        WmTick(a);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        U16_AT(P0_62a6, 0x16) += U16_AT(P0_62a6, 0x12);
        if (S16_AT(P0_62a6, 0x16) > 0x180) {
            D_800BF9DE = 0xF;
            S16_AT(P0_62a6, 0x16) = 0x180;
            S16_AT(a, 0x40) = 0x8C;
            a[5]++;
        }
        WmFace(g_Tomba_x_s16Array);
        break;
    case 16: /* it takes off, with Tomba on it */
        WmTick(a);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        U16_AT(P0_62a6, 2) -= 0x10;
        U16_AT(LAST_91d6, 0x3A) += 0x10;
        S16_AT(LAST_91d6, 0xA) = -U16_AT(P0_62a6, 0xA);
        if (S16_AT(P0_62a6, 2) >= -0x513) {
            S16_AT(cam, 0x3E) = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
            WmFace(g_Tomba_x_s16Array);
        } else {
            D_800BF9DE = 0x10;
            f_SetTombaAnimationIfChanged(g_Tomba, 0x56, 0);
            S16_AT(cam, 0x3E) = U16_AT(g_Tomba, 0x32) - 0x12C;
            D_1F800184 = 0;
            a[5]++;
        }
        break;
    case 17: /* Tomba alone in the picture, still rising */
        WmTick(a);
        if (g_Tomba[0x29] != 0) {
            f_SetTombaAnimationIfChanged(g_Tomba, 0x17, 4);
        }
        S16_AT(cam, 0x3E) = U16_AT(g_Tomba, 0x32) - 0x12C;
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        U16_AT(P0_62a6, 2) -= 0x10;
        U16_AT(LAST_91d6, 0x3A) += 0x10;
        S16_AT(LAST_91d6, 0xA) = -U16_AT(P0_62a6, 0xA);
        if (S16_AT(P0_62a6, 2) < -0x980) {
            S16_AT(P0_62a6, 2) = -0x980;
            a[5]++;
            cam[0x76] = 1;
            S16_AT(a, 0x40) = 0x3C;
            D_800BF9DE = 0x11;
            f_SetTombaAnimationIfChanged(g_Tomba, 0xB9, 2);
        }
        break;
    case 18: /* out of sight; shake */
        if (!(g_FrameCounter_u16 & 3)) {
            f_PlaySoundEffect(0x2F, -8, 0);
        }
        WmTick(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            cam[0x76] = 0;
            S16_AT(a, 0x40) = 0x3C;
            f_SetCameraTransform(cam, D_8014A21C);
            S16_AT(cam, 0x3A) = U16_AT(a, 0x2E);
            S16_AT(cam, 0x42) = U16_AT(a, 0x36);
            S16_AT(cam, 0x3E) = U16_AT(a, 0x32) + U16_AT(P0_62a6, 2);
            D_800BF9DE = 0x12;
            f_SetTombaAnimationIfChanged(g_Tomba, 2, 2);
        }
        break;
    case 19: /* back to the whole windmill */
        WmTick(a);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x20;
            a[5]++;
        }
        break;
    case 20:
        WmTick(a);
        U16_AT(P0_62a6, 0xA) += U16_AT(P0_62a6, 0x16);
        U16_AT(cam, 0x3E) += 0x10;
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            D_800BF9DE = 0x13;
            f_SetCameraTransform(cam, D_8014A234);
        }
        break;
    case 21: /* the scene has gone on: leave */
        if (D_800BF9DE >= 0x17) {
            a[4] = 3;
        }
        break;
    }
}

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
    case 0: /* hide the pieces far below */
        i = 2;
        if (D_800BF9DE >= 0x15) {
            a[6] = 6;
            break;
        }
        a[6]++;
        for (; i < a[8] - 2; i++) {
            p = CPART(a, i);
            S16_AT(p, 2) = 0xBB8;
        }
        break;
    case 1: /* stage 0x11: put them high above */
        i = 2;
        if (D_800BF9DE == 0x11) {
            a[6]++;
            for (; i < a[8] - 2; i++) {
                p = CPART(a, i);
                S16_AT(p, 2) = -0xBB8;
                S16_AT(p, 0x12) = 0;
                S16_AT(p, 0x10) = 1;
                S16_AT(p, 0x16) = 0;
                S16_AT(p, 0x14) = 0x40;
            }
            S16_AT(a, 0x40) = 2;
            S16_AT(a, 0x42) = 0;
            a[0x2B] = 0;
            S16_AT(a, 0x60) = 0;
        }
        break;
    case 2: /* stage 0x12: they fall one after another, a new one every 4 frames */
        i = 2;
        if (D_800BF9DE >= 0x12) {
            for (; i <= S16_AT(a, 0x40); i++) {
                if (i >= a[8] - 2) {
                    break;
                }
                p = CPART(a, D_80149F84[i]);
                S16_AT(p, 2) += S16_AT(p, 0x12);
                S16_AT(p, 0x12) += S16_AT(p, 0x10);
                S16_AT(p, 0xC) += 0x40;
                if (S16_AT(p, 2) > D_80149F90[D_80149F84[i]].y) {
                    S16_AT(p, 2) = D_80149F90[D_80149F84[i]].y;
                }
            }
            if (!(++S16_AT(a, 0x42) & 3)) {
                S16_AT(a, 0x40)++;
            }
            i = 2;
            /* Stage 0x13: again, now over the ground and close. */
            if (D_800BF9DE == 0x13) {
                a[6]++;
                for (; i < a[8] - 2; i++) {
                    p = CPART(a, i);
                    S16_AT(p, 2) = -0x960;
                    S16_AT(p, 0x12) = 0x10;
                    S16_AT(p, 0x10) = 2;
                    S16_AT(p, 0x16) = 0;
                    S16_AT(p, 0x14) = 0x40;
                    S16_AT(p, 8) = D_80149F90[i].x8;
                    S16_AT(p, 0xA) = D_80149F90[i].xA;
                    S16_AT(p, 0xC) = D_80149F90[i].xC;
                }
                S16_AT(a, 0x40) = 2;
                S16_AT(a, 0x42) = 0;
                a[0x2B] = 0;
                S16_AT(a, 0x60) = 0;
                S16_AT(a, 0x62) = 0x1F;
            }
        }
        break;
    case 3: /* they fall to their places; each bounces once */
        i = 2;
        a[0x2B] = 0;
        if (i <= S16_AT(a, 0x40)) {
            for (; i <= S16_AT(a, 0x40); i++) {
                if (i >= a[8] - 2) {
                    break;
                }
                p = CPART(a, i);
                S16_AT(p, 2) += S16_AT(p, 0x12);
                S16_AT(p, 0x12) += S16_AT(p, 0x10);
                /* It lands: noise, a ring of dust for the big ones, and Tomba jumps with fright. */
                if (S16_AT(p, 2) > D_80149F90[i].y) {
                    S16_AT(p, 2) = D_80149F90[i].y;
                    if (S16_AT(p, 0x16) == 0) {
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
                                    v[1] = S16_AT(p, 0x2C) + s;
                                    v[3] = S16_AT(p, 0x30) + 0x5A;
                                    v[5] = S16_AT(p, 0x34) - ((c2 * 300) >> 12);
                                    q = f_SpawnTransientEffectAtFixedPosition(0, v, -0x64);
                                    q[0x28] |= 0x80;
                                }
                            }
                        }
                        S16_AT(p, 0x12) = -0xC;
                        S16_AT(p, 0x10) = 4;
                        S16_AT(p, 0x16)++;
                        a[0x2B] = 1;
                        f_SetTombaAnimation(g_Tomba, 0xB4, 0);
                    }
                }
            }
            for (i = 2; i <= S16_AT(a, 0x40); i++) {
                n = a[8];
                if (i >= n - 2) {
                    break;
                }
                p = CPART(a, i);
                k = S16_AT(p, 0x16);
                /* +0x16: 0 falling, 1 rocking one way, 2 the other way, 3 still. */
                if (k == 0) {
                } else if (k == 1) {
                    S16_AT(p, 0xC) += S16_AT(p, 0x14);
                    if ((S16_AT(p, 0x14) -= 0x40) < -0x40) {
                        S16_AT(p, 0x14) = 0x20;
                        S16_AT(p, 0x16)++;
                    }
                    a[0x2B] = 1;
                } else if (k == 2) {
                    S16_AT(p, 0xC) += S16_AT(p, 0x14);
                    if ((S16_AT(p, 0x14) -= 0x20) < -0x20) {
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
                                    v[1] = S16_AT(p, 0x2C) + s;
                                    v[3] = S16_AT(p, 0x30) + 0x5A;
                                    v[5] = S16_AT(p, 0x34) - ((c2 * 300) >> 12);
                                    q = f_SpawnTransientEffectAtFixedPosition(0, v, -0x64);
                                    q[0x28] |= 0x80;
                                }
                            }
                        }
                        S16_AT(p, 0x16)++;
                    }
                    a[0x2B] = 1;
                } else {
                    /* The last one is still: stage 0x14. */
                    if (i == n - 3) {
                        a[6]++;
                        g_GameState.pad1[0x16D] = 0x14;
                    }
                }
            }
        }
        /* The next piece; they come faster and faster. */
        if (!(++S16_AT(a, 0x42) & S16_AT(a, 0x62))) {
            t = ++S16_AT(a, 0x40);
            if (t >= 8) {
                S16_AT(a, 0x62) = 7;
            } else if (t >= 5) {
                S16_AT(a, 0x62) = 0xF;
            }
        }
        /* The camera shakes while something moves. */
        if (a[0x2B] != 0) {
            if (S16_AT(a, 0x60) == 0) {
                e[0x76] = 1;
                S16_AT(a, 0x60) = 1;
            }
            a[0x2B] = 0;
        } else {
            if (e[0x76] != 0) {
                e[0x76] = 3;
            }
            S16_AT(a, 0x60) = 0;
        }
        break;
    case 4:
        S16_AT(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 5: /* stage 0x15: the end */
        if (--S16_AT(a, 0x40) == 0) {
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
void f_UpdateA00InteriorTransitionActor(Actor *actor, u8 *b)
{
    u8 *g;
    s32 v;
    u8 *h;

    switch (actor->subState) {
    case 0:
        {
            register u8 *q __asm__("$4");
            u8 n = actor->subState;
            q = actor;
            q[5] = n + 1;
            S16_AT(b, 0xE) = U16_AT(b, 0xA);
            f_InitializeInteriorDoorPartOpenYaw(q);
        }
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            actor->timer = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->timer++;
        if (actor->timer >= 0x19) {
            if (f_CloseMirroredInteriorDoorPart(actor) != 0) {
                actor->subState++;
            }
        }
        break;
    case 3:
        g = g_SceneState_u8Array;
        if (g[0x10] == 3) {
            actor->subState++;
            if (g[0xF] < 2) {
                actor->renderMode |= 4;
                actor->parts[1][0x3F] = 0xC8;
            }
        } else if (g[0x10] == 7) {
            g[0x10] = 0;
            actor->subState = 6;
            f_PlaySoundEffect(0x17, 0, 0);
        } else if (g[0x10] == 8) {
            g[0x10] = 0;
            actor->subState = 9;
            f_PlaySoundEffect(0x17, 0, 0);
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(actor) != 0) {
            actor->subState++;
        }
        break;
    case 6:
        if (f_OpenInteriorDoorPart(actor) != 0) {
            actor->timer = 0x18;
            actor->subState++;
        }
        break;
    case 7:
        actor->timer--;
        if (actor->timer == 0) {
            actor->subState++;
        }
        break;
    case 9:
        if (f_OpenInteriorDoorPart(actor) != 0) {
            actor->subState++;
        }
        break;
    case 10:
        h = g_SceneState_u8Array;
        if (h[0x10] == 9) {
            h[0x10] = 0;
            actor->subState++;
        }
        break;
    case 8:
    case 11:
        if (f_CloseInteriorDoorPart(actor) != 0) {
            actor->subState = 3;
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
        /* The last one goes once the windmill event is done. */
        if ((a[3] == 4 && g_EventWinsWindmill == 0xFF) || (a[8] = D_8014A1A4[a[3] * 2], g_FreeModelPartCount < a[8])) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        base = g_FileTableEntry18;
        /* Build the parts from the table of this subtype. */
        a[0xD] = 0;
        a[0xB] = 0;
        src = D_8014A190[a[3]];
        tbl = (s32 *)(base + 4);
        for (i = 0; i < a[8]; i++) {
            PT_893e(i) = f_AllocateActorModelPart();
            S16_AT(PT_893e(i), 6) = *src++;
            S16_AT(PT_893e(i), 0) = *src++;
            S16_AT(PT_893e(i), 2) = *src++;
            S16_AT(PT_893e(i), 4) = *src++;
            S16_AT(PT_893e(i), 8) = *src++;
            S16_AT(PT_893e(i), 0xA) = *src++;
            S16_AT(PT_893e(i), 0xC) = *src++;
            S32_AT(PT_893e(i), 0x40) = (s32)(base + tbl[*src++]);
        }
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x58) = 0;
        switch (a[3]) {
        case 0:
            S16_AT(a, 0x56) = 0;
            a[0x46] = 1;
            a[0xBF] = 1;
            for (i = 0; i < a[8]; i++) {
                PT_893e(0)[0x3F] = 0;
            }
            break;
        case 1:
            S16_AT(a, 0x56) = 0x820;
            a[0x46] = 1;
            a[0xBF] = 1;
            for (i = 0; i < a[8]; i++) {
                PT_893e(0)[0x3F] = 0;
            }
            break;
        case 2:
            S16_AT(a, 0x56) = -0x600;
            a[0x46] = 1;
            a[0xBF] = 1;
            for (i = 0; i < a[8]; i++) {
                PT_893e(0)[0x3F] = 0;
            }
            break;
        case 3:
            S16_AT(a, 0x56) = -0x600;
            S16_AT(a, 0x42) = 0;
            /* Without the four parts that break in the scene. */
            if (g_EventWinsWindmill == 0xFF) {
                for (i = 0; i < 4; i++) {
                    n = g_FreeModelPartCount;
                    p = D_800E7E74;
                    q = (u8 *)S32_AT(a + ((i + 8) << 2), 0xC0);
                    g_FreeModelPartCount = n + 1;
                    D_800E7E74 = p - 1;
                    p[-1] = q;
                }
                a[9] -= 4;
                a[8] -= 4;
            }
            break;
        case 4: /* the moving part of the windmill */
            D_1F800218 = a;
            S16_AT(a, 0x56) = -0x600;
            a[0xB] = 3;
            S16_AT(a, 0x60) = 0xD;
            S16_AT(a, 0x62) = 0x34B7;
            S16_AT(a, 0x64) = -0x6FB0;
            S16_AT(a, 0x66) = -0x6FA8;
            S16_AT(a, 0x68) = -0x68B0;
            S16_AT(a, 0x6A) = -0x68A8;
            S16_AT(a, 0x6C) = 0x28;
            S16_AT(a, 0x6E) = 0x28;
            S16_AT(a, 0x70) = 0;
            break;
        }
        break;
    case 1:
        /* doors 0 and 1; 2 to 4 the windmill, inside and outside */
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
 /* Cycle three palettes. */
 do { v = D_80109C70; } while (0);
 if (!(f & 3)) {
                    LoadImage(&v, D_80149EE4 + S16_AT(a, 0x42) * 0x20);
                    if (++S16_AT(a, 0x42) >= 3) {
                        S16_AT(a, 0x42) = 0;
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
        PTR_AT(p, 0x10) = a;
        p[0x28] |= 0x80;
        return p;
    }
    return NULL;
}

/* Returns the signed 0x1000-unit horizontal bearing from a point to the active Windmill controller in
 * DAT_1F800218. */
s16 f_GetWindmillControllerBearing(u8 *a) {
    u8 *t = D_1F800218;
    s16 dx = S16_AT(t, 0x2E) - S16_AT(a, 0x2);
    s16 dz = S16_AT(t, 0x36) - S16_AT(a, 0xA);

    return ratan2(-dz, dx);
}

/* Plays sound 6 when the actor's local cooldown reaches zero and reloads that cooldown from a rotation-banded
 * lookup; otherwise decrements it once per update. */
void f_UpdateA00RotatingEffectSoundTimer(u8 *a) {
    if (a[0x5F] == 0) {
        f_PlaySoundEffect(6, 4, 0x1E);
        a[0x5F] = D_8014A258[(U16_AT(PTR_AT(a, 0xC0), 0x16) >> 6) & 7];
    } else {
        a[0x5F]--;
    }
}

/* Applies the wide positive Kainen's House wobble profile around base angle +0x700, alternating normal and
 * double-speed half cycles according to effect phase. */
void f_UpdateKainenHouseWobbleWide(Actor *actor) {
    u8 temp_v1;

    if (actor->unk50 != 0) {
        temp_v1 = actor->step;
        switch (temp_v1) {                          /* irregular */
        case 0:
            actor->step = 1U;
            actor->velY = 0;
            actor->unk5A = (u16) (actor->rotY + 0x700);
            /* fallthrough */
        case 1:
            actor->rotY = (u16) (actor->unk5A + ((s32) (rcos(actor->velY) << 9) >> 0xC));
            actor->velY = (s16) (((u16) actor->velY + (u16) actor->unk50) & 0xFFF);
            break;
        case 2:
            actor->rotY = (u16) (actor->unk5A + ((s32) (rcos(actor->velY) << 8) >> 0xC));
            actor->velY = (s16) (((u16) actor->velY + (actor->unk50 * 2)) & 0xFFF);
            break;
        }
        if (actor->velY == 0) {
            actor->step = (u8) ((rand() & 1) + 1);
        }
    }
}

/* Applies the narrow positive Kainen's House wobble profile around base angle +0x300. */
void f_UpdateKainenHouseWobbleNarrow(Actor *actor) {
    u8 temp_v1;

    if (actor->unk50 != 0) {
        temp_v1 = actor->step;
        switch (temp_v1) {                          /* irregular */
        case 0:
            actor->step = 1U;
            actor->velY = 0;
            actor->unk5A = (u16) (actor->rotY + 0x300);
            /* fallthrough */
        case 1:
            actor->rotY = (u16) (actor->unk5A + ((s32) (rcos(actor->velY) << 8) >> 0xC));
            actor->velY = (s16) (((u16) actor->velY + (u16) actor->unk50) & 0xFFF);
            break;
        case 2:
            actor->rotY = (u16) (actor->unk5A + ((s32) (rcos(actor->velY) << 7) >> 0xC));
            actor->velY = (s16) (((u16) actor->velY + (actor->unk50 * 2)) & 0xFFF);
            break;
        }
        if (actor->velY == 0) {
            actor->step = (u8) ((rand() & 1) + 1);
        }
    }
}

/* Applies the narrow inverted Kainen's House wobble profile around base angle -0x300. */
void f_UpdateKainenHouseWobbleInverted(Actor *actor) {
    u8 temp_v1;

    if (actor->unk50 != 0) {
        temp_v1 = actor->step;
        switch (temp_v1) {                          /* irregular */
        case 0:
            actor->step = 1U;
            actor->velY = 0;
            actor->unk5A = (u16) (actor->rotY - 0x300);
            /* fallthrough */
        case 1:
            actor->rotY = (u16) (actor->unk5A - ((s32) (rcos(actor->velY) << 8) >> 0xC));
            actor->velY = (s16) (((u16) actor->velY + (u16) actor->unk50) & 0xFFF);
            break;
        case 2:
            actor->rotY = (u16) (actor->unk5A - ((s32) (rcos(actor->velY) << 7) >> 0xC));
            actor->velY = (s16) (((u16) actor->velY + (actor->unk50 * 2)) & 0xFFF);
            break;
        }
        if (actor->velY == 0) {
            actor->step = (u8) ((rand() & 1) + 1);
        }
    }
}

/* Changes oscillation speed for three Kainen's House visual variants as rescue progress crosses 7, 8, and
 * 0x11. */
void f_UpdateKainenHouseWobbleEffect(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (g_GameState.pad1[0x47] == 0xFF) {
            actor->subState = 5;
            actor->unk50 = 0x10;
        } else if (g_GameState.pad1[0x16F] >= 8) {
            actor->subState = 3;
            actor->unk50 = 0xC0;
        } else {
            actor->subState = 1;
            actor->unk50 = 0x100;
        }
        break;
    case 1:
        if (D_800BF9E0 >= 7) {
            actor->subState++;
        }
        break;
    case 2:
        if (actor->unk50 > 0xC0) {
            actor->unk50 -= 0x10;
        } else {
            actor->subState++;
        }
        break;
    case 3:
        if (D_800BF9E0 >= 0x11) {
            actor->subState++;
        }
        break;
    case 4:
        if (actor->unk50 > 0x10) {
            actor->unk50 -= 8;
        } else {
            actor->subState++;
        }
        break;
    case 5:
        break;
    }
    switch (actor->subtype) {
    case 0:
    case 1:
        f_UpdateKainenHouseWobbleWide(actor);
        return;
    case 2:
        f_UpdateKainenHouseWobbleNarrow(actor);
        return;
    case 3:
        f_UpdateKainenHouseWobbleInverted(actor);
        return;
    }
}

extern s16 D_8014A260[];
extern s16 D_8014A268[];
/* Lifecycle callback for table-selected Kainen-house wobble effect variants. It loads the selected model,
 * installs its initial angle, updates the shared wobble profile, and refreshes the model. */
void f_HandleKainenHouseWobbleEffectActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_8014A260[actor->subtype]) == 0) {
            actor->state++;
            actor->rotX = D_8014A268[actor->subtype];
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateKainenHouseWobbleEffect(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s16 D_1F8000DE;
/* Lifecycle callback for six Gold Fishhook scene-prop variants. It gates them by area and quest progress;
 * variants 0/1 rise, fade, set recovered bits 2/3, and retire after recovery. */
void f_HandleGoldFishhookScenePropActor(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    GameState *g;
    u8 v;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, actor->subtype + 0x48) != 0) {
            break;
        }
        actor->flags = 1;
        actor->state++;
        if (actor->subtype < 2) {
            /* 0 and 1 are gone once their story has begun (D_800BF9DF). */
            if (D_800BF9DF != 0) {
                actor->state = 3;
                break;
            }
            actor->renderKind = 0;
        } else {
            actor->renderKind = 2;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1: /* drawn only from zone 0x16 on */
        if (g_TombaZone < 0x16) {
            break;
        }
        if (g_TombaZone == 0x16 && tomba->z < 0x2A30) {
            break;
        }
        if (D_800BF80D != 0) {
            actor->active = 1;
            break;
        }
        switch (actor->subtype) {
        case 0: /* the first of the two things that sink */
            switch (actor->subState) {
            case 0:
                /* It was picked up: sink, then fade out. */
                if (D_800BF9DF & 2) {
                    actor->step = 0;
                    actor->subState++;
                }
                if (g_TombaZone < 0x17) {
                    break;
                }
                actor->active = 1;
                break;
            case 1:
                if (actor->step == 0) {
                    actor->y += 4;
                    if (actor->y >= -0x64E) {
                        actor->tintB = 0x7F;
                        actor->tintG = 0x7F;
                        actor->tintR = 0x7F;
                        actor->renderMode = 2;
                        actor->step++;
                    }
                } else if (actor->step == 1) {
                    v = actor->tintR - 3;
                    actor->tintB = v;
                    actor->tintG = v;
                    actor->tintR = v;
                    if ((s8)v <= 0) {
                        if (actor->subtype == 0) {
                            g_GameState.pad1[0x16E] |= 4;
                        } else {
                            g_GameState.pad1[0x16E] |= 8;
                        }
                        actor->tintB = 0;
                        actor->tintG = 0;
                        actor->tintR = 0;
                        actor->state = 3;
                    }
                }
                actor->active = 1;
                f_UpdateActorUnscaledModelTransforms(actor);
                break;
            }
            break;
        case 1: /* the second one, the same */
            switch (actor->subState) {
            case 0:
                if (D_800BF9DF & 2) {
                    actor->step = 0;
                    actor->subState++;
                }
                if (g_TombaZone < 0x1C || D_1F8000DE < 0x3F8C) {
                    break;
                }
                actor->active = 1;
                break;
            case 1:
                switch (actor->step) {
                case 0:
                    actor->y += 4;
                    if (actor->y >= -0x64E) {
                        actor->tintB = 0x7F;
                        actor->tintG = 0x7F;
                        actor->tintR = 0x7F;
                        actor->renderMode = 2;
                        actor->step++;
                    }
                    break;
                case 1:
                    v = actor->tintR - 3;
                    actor->tintB = v;
                    actor->tintG = v;
                    actor->tintR = v;
                    if ((s8)v <= 0) {
                        if (actor->subtype == 0) {
                            g_GameState.pad1[0x16E] |= 4;
                        } else {
                            g_GameState.pad1[0x16E] |= 8;
                        }
                        actor->tintB = 0;
                        actor->tintG = 0;
                        actor->tintR = 0;
                        actor->state = 3;
                    }
                    break;
                }
                actor->active = 1;
                f_UpdateActorUnscaledModelTransforms(actor);
                break;
            }
            break;
        case 2: /* the others are only there to be seen from some zones */
        case 3:
            if (D_800BF9DF != 0 || g_TombaZone >= 0x1F) {
                actor->active = 1;
            }
            break;
        case 4:
            if (D_800BF9DF != 0 || g_TombaZone >= 0x20) {
                actor->active = 1;
            }
            break;
        case 5:
            g = &g_GameState;
            if (g->pad1[0x144] == 3 || g->pad1[0x16E] != 0 || (u32)(g_TombaZone - 0x1E) >= 2) {
                actor->active = 1;
            }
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

/* Raises one Gold Fishhook scene prop to its display height, fades its RGB channels to zero, sets recovery
 * progress bit 2 or 3 from the variant, and retires the prop. */
void f_FadeGoldFishhookSceneProp(Actor *actor) {
    s8 v;

    switch (actor->step) {
    case 0:
        if ((actor->y += 4) >= -0x64E) {
            actor->tintB = 0x7F;
            actor->tintG = 0x7F;
            actor->tintR = 0x7F;
            actor->renderMode = 2;
            actor->step++;
        }
        break;
    case 1:
        v = actor->tintR - 3;
        actor->tintB = v;
        actor->tintG = v;
        actor->tintR = v;
        if (v <= 0) {
            if (actor->subtype == 0) {
                g_GameState.pad1[0x16E] |= 4;
            } else {
                g_GameState.pad1[0x16E] |= 8;
            }
            actor->tintB = 0;
            actor->tintG = 0;
            actor->tintR = 0;
            actor->state = 3;
        }
        break;
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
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

/* f_InitializeTownQuestRewardVisualModel, inlined */
static inline void f_InitializeTownQuestRewardVisualModel_inl(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x4F) == 0) {
        switch (actor->subtype) {
        case 3:
            S16_AT(actor->parts[0], 0x8) = 0xB6;
            break;
        case 4:
            S16_AT(actor->parts[0], 0x8) = -0xB6;
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}
/* f_UpdateNetBridgeRewardVisualActor, inlined */
static inline void inl_8012DE34(Actor *actor) {
    Tomba *tomba = g_Tomba;

    switch (actor->subState) {
    case 0:
        if (D_800BF9DD == 9) {
            actor->subState = 1;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0xF);
            actor->unk60 = 0x40;
            actor->unk62 = 0;
            actor->unk64 = -0x20;
        }
        break;
    case 1:
        f_PositionActorFromModelParts(actor, 2, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), (u8 *)&actor->unk60);
        actor->active = 1;
        if (D_800BF9DD == 0xB) {
            actor->state = 3;
        }
        break;
    }
}
/* f_UpdateLinkedTownQuestRewardVisualActor, inlined */
static inline void inl_8012DF50(Actor *actor) {
    u8 *p = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 2);
        actor->unk60 = 0x20;
        actor->unk62 = 0x10;
        actor->unk64 = 0;
    case 1:
        f_PositionActorFromModelParts(actor, 1, VOIDP_AT(p, 0xDC), 0, (u8 *)&actor->unk60);
        actor->active = p[1];
        break;
    }
}
/* f_UpdateMermaidScaleRewardVisualActor, inlined */
static inline void inl_8012E1E4(Actor *actor) {
    u8 *p = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0xE);
        actor->unk60 = -0xC8;
        actor->unk62 = 0x30;
        actor->unk64 = 0;
    case 1:
        f_PositionActorFromModelParts(actor, 2, 0, S32_AT(p, 0xD0), (u8 *)&actor->unk60);
        actor->active = p[1];
        if (D_800BF9B5 == 6) {
            f_AddItemWithMessage(0x23, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
        }
        break;
    }
}
/* Shared town quest visual/reward callback. Variant 0 follows Net Bridge stages 9 through 11; variant 2
 * grants Red Key 0x1D; variants 6/7 grant Bird Clothes 0x0E and Mermaid Scale 0x23 at Stuck Fishhook stages
 * 5/6. */
void f_HandleTownQuestRewardVisualActor(Actor *actor)
{
    u8 *p;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        switch (actor->subtype) {
        case 0:
        case 1:
        case 2:
        case 6:
        case 7:
            actor->renderKind = 0x10;
            actor->renderMode = 0;
            actor->spriteClut = 0;
            actor->unk5A = 0;
            actor->unk47 = 0;
            actor->unk60 = 0;
            actor->partFrame = 0xF0;
            break;
        case 3:
        case 4:
            f_InitializeTownQuestRewardVisualModel_inl(actor);
            break;
        case 5:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 7) == 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            inl_8012DE34(actor);
            break;
        case 1:
            func_8018C574(actor);
            break;
        case 2:
            inl_8012DF50(actor);
            break;
        case 3:
        case 4:
        case 5:
            f_TestAndQueueActorForRender(actor);
            break;
        case 6:
            p = actor->linked;
            switch (actor->subState) {
            case 0:
                actor->subState++;
                AS_S32(actor->resource) = g_FileTableEntry10;
                f_StartActorTimedFrameSequence(actor, D_8014C808, 0x11);
                actor->unk60 = -0xC8;
                actor->unk62 = 0x20;
                actor->unk64 = 0;
            case 1:
                f_PositionActorFromModelParts(actor, 2, 0, S32_AT(p, 0xD0), (u8 *)&actor->unk60);
                actor->active = p[1];
                if (D_800BF9B5 == 5) {
                    f_AddItemWithMessage(0xE, 1);
                    f_DespawnGrabbedItem(actor);
                    actor->state = 3;
                }
                break;
            }
            break;
        case 7:
            inl_8012E1E4(actor);
            break;
        }
        break;
    case 2:
        if (actor->subtype == 2) {
            f_AddItemWithMessage(0x1D, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Displays the Net Bridge reward visual from cutscene stage 9 through stage 10 using model 0x0F, then retires
 * it at stage 11. */
void f_UpdateNetBridgeRewardVisualActor(Actor *actor) {
    Tomba *tomba = g_Tomba;

    switch (actor->subState) {
    case 0:
        if (D_800BF9DD == 9) {
            actor->subState = 1;
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_8014C808, 0xF);
            actor->unk60 = 0x40;
            actor->unk62 = 0;
            actor->unk64 = -0x20;
        }
        break;
    case 1:
        f_PositionActorFromModelParts(actor, 2, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), (u8 *)&actor->unk60);
        actor->active = 1;
        if (D_800BF9DD == 0xB) {
            actor->state = 3;
        }
        break;
    }
}

/* Spawns town quest reward-visual variant 2, whose completion path grants Red Key item 0x1D. */
u8 *f_SpawnRedKeyRewardVisualActor(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 128, 3, 16);

    if (p == NULL) {
        return NULL;
    }
    p->subtype = 2;
    p->callback = f_HandleTownQuestRewardVisualActor;
    return p;
}

/* Initializes town reward visual model 2, attaches it to a linked actor's model part, and mirrors the linked
 * actor's active state. */
void f_UpdateLinkedTownQuestRewardVisualActor(Actor *actor) {
    u8 *p = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 2);
        actor->unk60 = 0x20;
        actor->unk62 = 0x10;
        actor->unk64 = 0;
    case 1:
        f_PositionActorFromModelParts(actor, 1, VOIDP_AT(p, 0xDC), 0, (u8 *)&actor->unk60);
        actor->active = p[1];
        break;
    }
}

/* Native Red Key grant boundary. It grants item 0x1D with the standard acquired message, despawns the held
 * reward, and retires the visual actor. */
void f_GrantRedKeyReward(Actor *actor) {
    f_AddItemWithMessage(0x1D, 1);
    f_DespawnGrabbedItem(actor);
    actor->state = 3;
}

void f_InitializeQuestRewardSprite(void *arg0)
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
void f_InitializeTownQuestRewardVisualModel(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x4F) == 0) {
        switch (actor->subtype) {
        case 3:
            S16_AT(actor->parts[0], 0x8) = 0xB6;
            break;
        case 4:
            S16_AT(actor->parts[0], 0x8) = -0xB6;
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

/* Loads and refreshes town quest reward visual model 7. */
void f_InitializeTownQuestRewardVisualModel7(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 7) == 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

/* Displays Bird Clothes reward model 0x11 on the linked actor. At Stuck Fishhook progress stage 5 it grants
 * item 0x0E with message, despawns the held reward, and retires the actor. */
void f_UpdateBirdClothesRewardVisualActor(Actor *actor) {
    u8 *p = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0x11);
        actor->unk60 = -0xC8;
        actor->unk62 = 0x20;
        actor->unk64 = 0;
    case 1:
        f_PositionActorFromModelParts(actor, 2, 0, S32_AT(p, 0xD0), (u8 *)&actor->unk60);
        actor->active = p[1];
        if (D_800BF9B5 == 5) {
            f_AddItemWithMessage(0xE, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
        }
        break;
    }
}

/* Displays Mermaid Scale reward model 0x0E on the linked actor. At Stuck Fishhook progress stage 6 it grants
 * item 0x23 with message, despawns the held reward, and retires the actor. */
void f_UpdateMermaidScaleRewardVisualActor(Actor *actor) {
    u8 *p = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014C808, 0xE);
        actor->unk60 = -0xC8;
        actor->unk62 = 0x30;
        actor->unk64 = 0;
    case 1:
        f_PositionActorFromModelParts(actor, 2, 0, S32_AT(p, 0xD0), (u8 *)&actor->unk60);
        actor->active = p[1];
        if (D_800BF9B5 == 6) {
            f_AddItemWithMessage(0x23, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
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
        if (S16_AT(a, 0x40) <= 0) {
            a[0x5E] = 2;
            a[5] = 0;
            a[6] = 0;
            break;
        }
        a[5] = 2;
        S16_AT(a, 0x40)--;
        S16_AT(a, 0x42) = (rand() & 7) + 1;
        pos = g_ScratchVectorA;
        pos[0] = U16_AT(a, 0x2E);
        pos[1] = U16_AT(a, 0x32);
        pos[2] = U16_AT(a, 0x36);
        vel = g_ScratchVectorB;
        vel[0] = U16_AT(a, 0x48);
        vel[2] = U16_AT(a, 0x4C);
        a = f_AllocateActor(a, 0, 3, 0x11);
        if (a != 0) {
            S32_AT(a, 0x1C) = (s32)f_HandleContactParticleActor;
            r = rand();
            a[0x5E] = one;
            S16_AT(a, 0x2E) = pos[0];
            r &= 0xF0;
            S16_AT(a, 0x32) = pos[1] - r;
            S16_AT(a, 0x36) = pos[2] + r;
            S16_AT(a, 0x48) = vel[0];
            S16_AT(a, 0x4C) = vel[2];
        }
        break;
    case 2:
        if (--S16_AT(a, 0x42) == 0) {
            a[5] = one;
        }
        break;
    }
}

/* Shared lifecycle callback for contact-particle emitters and particles. Subtype 0 initializes an emitter;
 * subtypes 1/2 initialize an individual particle and all active subtypes use the common particle-motion
 * update. */
void f_HandleContactParticleActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        switch (actor->behaviour) {
        case 0:
            f_UpdateContactParticleEmitter(actor);
            break;
        case 1:
        case 2:
            f_InitializeContactParticle(actor);
            break;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateContactParticleMotion(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_HandleContactParticleActor();
/* Spawns subtype 0 at the supplied three-short origin. Its emission count is intensity divided by 16 plus 2. */
u8 *f_SpawnContactParticleEmitter(Actor *actor, s32 b, s16 *c) {
    Actor *p = f_AllocateActor(actor, 0, 3, 0x11);

    if (p != NULL) {
        p->callback = f_HandleContactParticleActor;
        p->subtype = 0;
        p->behaviour = 0;
        p->timer = ((s16)b >> 4) + 2;
        p->x = c[0];
        p->y = c[1];
        p->z = c[2];
    }
    return p;
}

/* Spawns contact-particle variant 1 at the supplied position with a randomized vertical/depth offset and
 * copies horizontal/depth velocity from the supplied vector. */
u8 *f_SpawnDirectionalContactParticle(Actor *actor, s16 *b, s16 *c) {
    Actor *p = f_AllocateActor(actor, 0, 3, 0x11);
    s32 r;

    if (p != NULL) {
        p->callback = f_HandleContactParticleActor;
        r = rand() & 0xF0;
        p->behaviour = 1;
        p->x = b[0];
        p->y = b[1] - r;
        p->z = b[2] + r;
        p->velX = c[0];
        p->velZ = c[2];
    }
    return p;
}

/* Initializes an individual contact particle with a random model variant, 90-frame lifetime, shared rendering
 * resource, and randomized motion. */
void f_InitializeContactParticle(Actor *actor) {
    s32 r = rand() & 3;
    actor->subtype = r;

    actor->renderKind = 0x12;
    actor->partFrame = 0xC4;
    actor->timer = 0x5A;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk60 = 1;
    actor->state++;
    f_RandomizeContactParticleMotion(actor);
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8014C808, r + 0x12);
}

/* Advances particle lifetime, position, spin, and fixed-point horizontal motion. It retires inactive
 * particles and re-randomizes motion when vertical velocity crosses its configured threshold. */
void f_UpdateContactParticleMotion(u8 *a) {
    s16 s;
    s16 c;
    s32 m;
    s32 d;
    s16 e;

    c = --S16_AT(a, 0x40);
    if (a[1] == 0 || c <= 0) {
        if (a[0x5E] == 2) {
            PTR_AT(a, 0x10)[0x5E] = 0;
        }
        a[4] = 3;
        return;
    }
    s = S16_AT(a, 0x44);
    m = s * S16_AT(a, 0x48);
    e = S16_AT(a, 0x4E);
    d = S16_AT(a, 0x4A) >> 8;
    S16_AT(a, 0x32) += d;
    S16_AT(a, 0x54) += e;
    S32_AT(a, 0x2C) += m;
    S32_AT(a, 0x34) += s * S16_AT(a, 0x4C);
    if ((s16)f_AdvanceContactParticleVerticalVelocity(a)) {
        f_RandomizeContactParticleMotion(a);
    }
}

/* Selects randomized horizontal direction, optional spin, vertical velocity, acceleration, and reset
 * threshold for one particle. */
void f_RandomizeContactParticleMotion(Actor *actor) {
    s16 r = rand();

    if (r & 1) {
        actor->speed = 0x800;
    } else {
        actor->speed = -0x800;
    }
    if (r & 2) {
        actor->unk4E = 0x180;
    } else {
        actor->rotX = 0;
        actor->unk4E = 0;
    }
    actor->velY = (r & 0x700) + 0x1000;
    actor->unk50 = (r & 0x30) - 0x100;
    actor->unk60 = -0x400 - (r & 0x70);
    actor->speed += r & 0x300;
}

/* Adds vertical acceleration to the particle velocity and returns nonzero once the result reaches or passes
 * its reset threshold. */
s32 f_AdvanceContactParticleVerticalVelocity(Actor *actor) {
    u16 temp_v1;

    temp_v1 = actor->velY + actor->unk50;
    actor->velY = temp_v1;
    return actor->unk60 >= (s16) temp_v1;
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
        k = U16_AT(o, 6);
        do {
            n = g_ScratchMatrix0_s32Array;
        } while (0);
        m = g_ScratchMatrix1_u8Array;
        __asm__ volatile("");
        if (S16_AT(o, 6) == -1) {
            RotMatrix_gte(o + 8, n);
            MulMatrix0(a + 0x98, n, SL(i) + 0x18);
            ApplyRotMatrix(SL(i), SL(i) + 0x2C);
            S32_AT(SL(i), 0x2C) += S16_AT(a, 0x2E);
            S32_AT(SL(i), 0x30) += S16_AT(a, 0x32);
            S32_AT(SL(i), 0x34) += S16_AT(a, 0x36);
        } else {
            if (i == 2 || (i == 3 && (U16_AT(a, 0x60) & 2))) {
                RotMatrix_gte(o + 8, g_ScratchMatrix0_s32Array);
                f_SetIdentityMatrix(m);
                if (U16_AT(a, 0x60) & 1) {
                    p = SL(1);
                } else {
                    p = SL(0);
                }
                do {
                    RotMatrixZ(S16_AT(p, 0xC), m);
                    RotMatrixY(S16_AT(a, 0x56), m);
                    MulMatrix0(m, g_ScratchMatrix0_s32Array, SL(i) + 0x18);
                } while (0);
                ApplyMatrix(SK(k) + 0x18, SL(i), SL(i) + 0x2C);
            } else {
                if (U16_AT(a, 0x60) & 1) {
                    f_SetIdentityMatrix(n);
                    RotMatrixZYX(SL(i) + 8, n);
                } else {
                    RotMatrix_gte(SL(i) + 8, g_ScratchMatrix0_s32Array);
                }
                MulMatrix0(SK(k) + 0x18, g_ScratchMatrix0_s32Array, SL(i) + 0x18);
                ApplyRotMatrix(SL(i), SL(i) + 0x2C);
            }
            S32_AT(SL(i), 0x2C) += S32_AT(SK(k), 0x2C);
            S32_AT(SL(i), 0x30) += S32_AT(SK(k), 0x30);
            S32_AT(SL(i), 0x34) += S32_AT(SK(k), 0x34);
        }
    }
}

extern u8 D_800BF9D2;
u8 *f_SpawnLinkedTownCreatureActor(Actor *a, void *b);
void f_HandleTownBarrelSeesawController(Actor *actor)
{
    u16 f;

    switch (actor->state) {
    case 0:
        f_InitializeTownBarrelSeesawController(actor);
        break;
    case 1:
        if (f_IsBarrelSeesawActiveInArea(actor) != 0) {
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
        }
        switch (actor->subState) {
        case 0:
            f_UpdateBarrelSeesawIdle(actor);
            break;
        case 1:
            if (g_ScriptedInteractionMode == 0) {
                f_UpdateBarrelSeesawRide(actor);
            }
            break;
        case 2:
            f_RotateSelectedTownBarrel(actor);
            break;
        case 3:
            f_RecenterBarrelSeesaw(actor);
            break;
        case 4:
            f_BeginScriptedBarrelRotation(actor);
            break;
        case 5:
            func_8018C820(actor);
            break;
        }
        f_TriggerBarrelLinkedSegments(actor);
        f_UpdateBarrelLinkedSegmentSequences(actor);
        if (D_800BF9D2 == 0) {
            if (!(U16_AT(actor, 0x78) & 1)) {
                U16_AT(actor, 0x78) = 5;
                actor->subState = 4;
                actor->step = 0;
            }
        } else if (D_800BF9D2 == 0xFF) {
            if (!(U16_AT(actor, 0x78) & 1)) {
                S16_AT(actor, 0x78) = -0x7FFB;
                actor->subState = 4;
                actor->step = 0;
            }
        } else {
            f = U16_AT(actor, 0x78);
            if (f & 1) {
                if (f & 0x8000) {
                    S16_AT(actor, 0x78) = -0x7FFE;
                } else {
                    U16_AT(actor, 0x78) = 2;
                }
                if (actor->velX > 0) {
                    actor->unk4E = -0x80;
                } else if (actor->velX < 0) {
                    actor->unk4E = 0x80;
                }
            }
        }
        if (actor->subtype == 0) {
            f_SpawnLinkedTownCreatureActor(actor, actor->parts[2]);
        }
        if (actor->active != 0) {
            f_UpdateTownBarrelChildTransforms(actor);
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

typedef struct { s16 a, b, c, d, e; } SeesawRow;
extern u8 D_8014A334[];
extern u16 D_8014A340[];
extern SeesawRow D_8014A274[];
extern SeesawRow D_8014A2EC[];
extern u8 *g_FileTableEntry21;
u8 *f_AllocateActorModelPart();
/* Allocates and configures the barrel/seesaw child records from the controller variant table, restores
 * persistent barrel angles, and initializes nearby linked town actors. */
void f_InitializeTownBarrelSeesawController(Actor *actor)
{
    s32 i;
    s32 j;
    s32 *tbl;
    u8 *base;
    u8 *q;
    u16 f;
    s32 r;

    /* The settings of this one: +0x60 is a set of flags, one row per subtype. */
    for (i = 0; i < 5; i++) {
        U16_AT(actor, 0x60 + i * 2) = D_8014A340[D_8014A334[actor->subtype] * 5 + i];
    }
    if (actor->subtype != 0) {
        S16_AT(actor, 0x70) = 0;
    } else {
        S16_AT(actor, 0x70) = -0xAA;
    }
    actor->flags = 1;
    actor->state++;
    base = g_FileTableEntry21;
    r = 4; actor->renderMode = r;
    actor->renderKind = 0;
    actor->partCount = 0;
tbl = (s32 *)(base + r);
    switch (actor->unk60 & 1) {
    case 1: /* with a board: barrels on it (flag 2: twelve parts, else seven) */
        if (actor->unk60 & 2) {
            actor->partFrame = 0xC;
        } else {
            actor->partFrame = 7;
        }
        for (i = j = 0; i < actor->partFrame; i++, j++, actor->partCount++) {
            q = f_AllocateActorModelPart();
            if (q == NULL) {
                actor->state = 3;
                return;
            }
            if (!(actor->unk60 & 2) && i == 3) {
                j++;
            }
            PT((u8 *)actor, i) = q;
            S16_AT(q, 6) = D_8014A274[j].a;
            S16_AT(PT((u8 *)actor, i), 0) = D_8014A274[j].b;
            S16_AT(PT((u8 *)actor, i), 2) = D_8014A274[j].c;
            S16_AT(PT((u8 *)actor, i), 4) = D_8014A274[j].d;
            S16_AT(PT((u8 *)actor, i), 8) = 0;
            S16_AT(PT((u8 *)actor, i), 0xA) = 0;
            S16_AT(PT((u8 *)actor, i), 0xC) = 0;
            U8_AT(PT((u8 *)actor, i), 0x3E) = 0;
            U8_AT(PT((u8 *)actor, i), 0x3F) = 0;
            /* Which model: the size of the barrel and of the board come from the flags. */
            switch (j) {
            case 0:
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + (&tbl[D_8014A274[j].e])[U8_AT(actor, 0x60) >> 4]);
                break;
            case 1:
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + (&tbl[D_8014A274[j].e])[(actor->unk60 & 0xF00) >> 8]);
                break;
            case 3:
                S16_AT(PT((u8 *)actor, i), 0xA) = 0x800;
            case 2:
                U8_AT(PT((u8 *)actor, i), 0x3F) = 3;
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + (&tbl[D_8014A274[j].e])[(actor->unk60 & 4) >> 2]);
                break;
            default:
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + tbl[D_8014A274[j].e]);
                break;
            }
        }
        break;
    case 0: /* without a board */
        if (actor->unk60 & 4) {
            actor->partFrame = 7;
        } else {
            actor->partFrame = 3;
        }
        for (i = 0; i < actor->partFrame; i++, actor->partCount++) {
            q = f_AllocateActorModelPart();
            if (q == NULL) {
                actor->state = 3;
                return;
            }
            PT((u8 *)actor, i) = q;
            S16_AT(q, 6) = D_8014A2EC[i].a;
            S16_AT(PT((u8 *)actor, i), 0) = D_8014A2EC[i].b;
            S16_AT(PT((u8 *)actor, i), 2) = D_8014A2EC[i].c;
            S16_AT(PT((u8 *)actor, i), 4) = D_8014A2EC[i].d;
            S16_AT(PT((u8 *)actor, i), 8) = 0;
            S16_AT(PT((u8 *)actor, i), 0xA) = 0;
            S16_AT(PT((u8 *)actor, i), 0xC) = 0;
            U8_AT(PT((u8 *)actor, i), 0x3E) = 0;
            U8_AT(PT((u8 *)actor, i), 0x3F) = 0;
            switch (i) {
            case 0:
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + (&tbl[D_8014A2EC[i].e])[U8_AT(actor, 0x60) >> 4]);
                break;
            case 1:
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + (&tbl[D_8014A2EC[i].e])[(actor->unk60 & 0xF00) >> 8]);
                break;
            case 2:
                U8_AT(PT((u8 *)actor, i), 0x3F) = 3;
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + (&tbl[D_8014A2EC[i].e])[(actor->unk60 & 4) >> 2]);
                break;
            default:
                S32_AT(PT((u8 *)actor, i), 0x40) = (s32)(base + tbl[D_8014A2EC[i].e]);
                break;
            }
        }
        break;
    }
    f = actor->unk60;
    actor->radius = 0x64;
    actor->width = 0xC8;
    actor->heightOffset = 0x7D;
    actor->height = 0xFA;
    /* The tilt of the first barrel. */
    if (f & 8) {
        if (f & 1) {
            S16_AT(PT((u8 *)actor, 1), 0xC) = 0xAA;
        } else {
            S16_AT(PT((u8 *)actor, 0), 0xC) = 0xAA;
        }
    }
    actor->unk6A = 0x2DF;
    /* Half the length of the board and its angle at the start. */
    switch (actor->subtype) {
    case 0:
        actor->unk6A = 0x320;
        S16_AT(PT((u8 *)actor, 2), 4) = -0x320;
        S16_AT(PT((u8 *)actor, 3), 4) = actor->unk6A;
        S16_AT(PT((u8 *)actor, 1), 0xA) = S16_AT(actor, 0x70);
        S16_AT(PT((u8 *)actor, 1), 8) = 0xF0;
        break;
    case 3:
        S16_AT(PT((u8 *)actor, 1), 8) = -0xC0;
        break;
    case 0xB:
        actor->unk6A = 0x2DE;
        S16_AT(PT((u8 *)actor, 2), 4) = -0x2DE;
        S16_AT(PT((u8 *)actor, 1), 8) = 0;
        break;
    default:
        S16_AT(PT((u8 *)actor, 1), 8) = actor->unk64;
        break;
    }
    U16_AT(PT((u8 *)actor, 1), 8) &= 0xFFF;
    f_RestoreTownBarrelOrientations(actor);
    f_UpdateBarrelSeesawSupportHeight(actor);
    f_UpdateTownBarrelChildTransforms(actor);
    actor->unk6E = 0;
    actor->scriptCommand = 0;
    actor->scriptArg2 = 0;
    S16_AT(actor, 0x7A) = 0;
    f_SpawnAquaticPlantActors(actor);
    /* The creature in the barrel, the chick, the hidden pick-ups. */
    if (actor->subtype < 3) {
        f_SpawnSegmentedTownActor(actor);
        if (actor->subtype < 2) {
            r = f_EnsureCarriedChickActor(actor);
            S16_AT(actor, 0x7A) = r;
            i = r & 3;
            if (i != 0) {
                S16_AT(actor, 0x7A) = r << 4;
                U8_AT(PT((u8 *)actor, i), 0x3E) |= 3;
            }
        }
        f_HideCollectedBarrelLinkedPickups(actor);
    }
    if (actor->subtype == 0) {
        f_SpawnAreaIndexedPersistentPickupOnce(actor, 0);
    } else if (actor->subtype == 1) {
        f_SpawnAreaIndexedPersistentPickupOnce(actor, 6);
    }
    /* In the opening scene it only stands there. */
    if (g_IntroCutscene == 2 && actor->subtype == 0) {
        actor->subState = 5;
    }
    actor->onGround = 0;
    actor->hitAngle = 0;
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
    if (U16_AT(a, 0x7A) & 2) {
        return;
    }
    if ((U16_AT(a, 0x60) & 0xF0) != 0x40) {
    if (f_EvaluateBarrelSeesawContact(a, 1) != 0) {
        a->pad[5] = 1;
        a->pad[6] = 0;
    } else if (a->pad[3] == 2) {
        h = U16_AT(a, 0x64);
        if (S16_AT(a, 0x54) != (h & 0xFFF)) {
            p = a->parts[1];
            t = U16_AT(p, 8) - 4;
            k = t;
            if (t > 0x800) {
                k = t | 0xF000;
            }
            if (k <= (s16)h) {
                k = h;
            }
            S16_AT(p, 8) = k & 0xFFF;
        }
    }
    } else if (U16_AT(a, 0x78) & 2) {
        S16_AT(a, 0x78) = 0;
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
    if (U16_AT(a, 0x7A) & 2) {
        return;
    }
    ang = S16_AT(a->parts[1], 8);
    /* Make the angle signed. */
    if (ang > 0x800) {
        ang |= 0xF000;
    }
    old = ang;
    /* +0x48 speed, +0x4E acceleration, +0x64 / +0x66 the two ends of the travel. */
    switch (a->pad[6]) {
    case 0: /* start: the creaking noise, unless it is at the end where he pushes */
        if (a->pad[1] != 0 && D_8014A270 == 0) {
            u8 f;
            r = 1;
            if (ang == S16_AT(a, 0x64)) {
                f = a->pad[0x29];
                if ((f & 4) && S16_AT(a, 0x44) < 0) {
                    r = 0;
                } else if (f & 0x80) {
                    r = 0;
                }
            } else if (ang == S16_AT(a, 0x66)) {
                f = a->pad[0x29];
                if (f & 4) {
                    if (S16_AT(a, 0x44) > 0) {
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
        S16_AT(a, 0x76) = 0;
        a->pad[6]++;
        break;
    case 4: /* wait 3 frames after a bounce */
        if (--S16_AT(a, 0x40) < 0) {
            S16_AT(a, 0x40) = 3;
            a->pad[6]++;
        }
    case 1: /* swinging under Tomba's weight */
        r = f_EvaluateBarrelSeesawContact((u8 *)a, 1);
        if (r == 0 || (U16_AT(a, 0x78) & 2)) {
            /* He has left it, and it slows down to a stop. */
            if (!(U16_AT(a, 0x78) & 1)) {
                base = U16_AT(a, 0x48) + U16_AT(a, 0x4E);
                if (S16_AT(a, 0x4E) * base >= 0) {
                    s32 h;
                    a->pad[5] = 0;
                    a->pad[6] = 0;
                    h = D_8014A270;
                    S16_AT(a, 0x48) = 0;
                    S16_AT(a, 0x4E) = 0;
                    S16_AT(a, 0x78) = 0;
                    S16_AT(a, 0x76) = 0;
                    if (h != 0) {
                        f_StopSoundEffectHandle(h);
                        D_8014A270 = 0;
                    }
                    break;
                }
            }
        } else if (r == 1 && !(D_800E7FC5 & 1)) {
            /* Remember the height under him, to move him with it. */
            base = (rsin(ang) * -S16_AT(a->parts[2], 4)) >> 12;
            sync = 1;
        }
        S16_AT(a, 0x48) += U16_AT(a, 0x4E);
        if (S16_AT(a, 0x48) > 0x1600) {
            S16_AT(a, 0x48) = 0x1600;
        } else if (S16_AT(a, 0x48) < -0x1600) {
            S16_AT(a, 0x48) = -0x1600;
        }
        d = S16_AT(a, 0x48) >> 8;
        ang += d;
        /* It reached an end: bounce once if it came fast, else stop. */
        if (ang < S16_AT(a, 0x64) || S16_AT(a, 0x66) < ang) {
            if (a->pad[1] != 0 && old != S16_AT(a, 0x64) && old != S16_AT(a, 0x66)) {
                f_StopSoundEffectHandle(D_8014A270);
                D_8014A270 = 0;
                f_PlaySoundEffect(0x82, 0, 0);
            }
            if (ang < 0) {
                ang = U16_AT(a, 0x64);
                if (U16_AT(a, 0x78) & 4) {
                    break;
                }
                if (S16_AT(a, 0x48) < -0xA00) {
                    S16_AT(a, 0x48) = 0xA00;
                    S16_AT(a, 0x4E) = -0x200;
                    a->pad[0x5E] = 1;
                    a->pad[6]++;
                } else {
                    S16_AT(a, 0x48) = 0;
                    S16_AT(a, 0x4E) = 0;
                    S16_AT(a, 0x76) = 0;
                    if (r == 0) {
                        S16_AT(a, 0x78) = 0;
                        a->pad[5] = 0;
                        a->pad[6] = 0;
                    }
                }
            } else if (ang > 0) {
                ang = U16_AT(a, 0x66);
                if (U16_AT(a, 0x78) & 4) {
                    break;
                }
                if (S16_AT(a, 0x48) > 0xA00) {
                    S16_AT(a, 0x48) = -0xA00;
                    S16_AT(a, 0x4E) = 0x200;
                    a->pad[0x5E] = 1;
                    a->pad[6]++;
                    if (S16_AT(a, 0x76) == 1) {
                        S16_AT(a, 0x76) = 2;
                    }
                } else {
                    S16_AT(a, 0x48) = 0;
                    S16_AT(a, 0x4E) = 0;
                    S16_AT(a, 0x76) = 0;
                    if (r == 0) {
                        S16_AT(a, 0x78) = 0;
                        a->pad[5] = 0;
                        a->pad[6] = 0;
                    }
                }
            }
        } else if (d <= 0) {
            S16_AT(a, 0x76) = 0;
        } else if (ang < 0) {
            S16_AT(a, 0x76) = 1;
        }
        break;
    case 2: /* bouncing back */
        if (f_EvaluateBarrelSeesawContact((u8 *)a, 0) == 1 && !(D_800E7FC5 & 1)) {
            base = (rsin(ang) * -S16_AT(a->parts[2], 4)) >> 12;
            sync = 1;
        }
        S16_AT(a, 0x48) += U16_AT(a, 0x4E);
        if (S16_AT(a, 0x48) > 0x1600) {
            S16_AT(a, 0x48) = 0x1600;
        } else if (S16_AT(a, 0x48) < -0x1600) {
            S16_AT(a, 0x48) = -0x1600;
        }
        r = ang;
        ang += S16_AT(a, 0x48) >> 8;
        if (r * ang <= 0) {
            a->pad[6] = 1;
        }
        if (ang < S16_AT(a, 0x64) || S16_AT(a, 0x66) < ang) {
            if (ang < 0) {
                ang = U16_AT(a, 0x64);
            } else if (ang > 0) {
                ang = U16_AT(a, 0x66);
            }
            if (U16_AT(a, 0x78) & 1) {
                if (U16_AT(a, 0x78) & 0x8000) {
                    S16_AT(a, 0x40) = 0xF;
                } else {
                    S16_AT(a, 0x40) = 0x1E;
                }
                a->pad[6]++;
            } else {
                S16_AT(a, 0x48) = 0;
                S16_AT(a, 0x4E) = 0;
                S16_AT(a, 0x78) = 0;
                a->pad[5] = 0;
                a->pad[6] = 0;
            }
            a->pad[0x5E] = 0;
            S16_AT(a, 0x76) = 0;
        }
        break;
    case 3: /* thrown up at the end by the weight on the other side */
        if (--S16_AT(a, 0x40) > 0) {
            break;
        }
        if (U16_AT(a, 0x78) & 2) {
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x4E) = 0;
            S16_AT(a, 0x78) = 0;
            a->pad[5] = 0;
            a->pad[6] = 0;
            break;
        }
        if (U16_AT(a, 0x78) & 0x8000) {
            S16_AT(a, 0x48) = 0x1600;
        } else {
            S16_AT(a, 0x48) = 0xC00;
        }
        if (ang > 0) {
            S16_AT(a, 0x48) = -S16_AT(a, 0x48);
        }
        S16_AT(a, 0x4E) = 0;
        a->pad[6] = 0;
        break;
    case 5: /* the same, after the barrels */
        if (--S16_AT(a, 0x40) != 0) {
            break;
        }
        U16_AT(a, 0x78) &= 0xFFFB;
        if (S16_AT(a, 0x78) & 0x8000) {
            S16_AT(a, 0x48) = 0x1600;
        } else {
            S16_AT(a, 0x48) = 0xC00;
        }
        if (!(S16_AT(a, 0x68) & 0x8000)) {
            S16_AT(a, 0x48) = -S16_AT(a, 0x48);
        }
        S16_AT(a, 0x4E) = 0;
        a->pad[6] = 0;
        break;
    }
    S16_AT(a->parts[1], 8) = ang & 0xFFF;
    f_UpdateBarrelSeesawSupportHeight(a);
    /* Move Tomba up or down with the board. */
    if (sync != 0) {
        s16 dd = ((rsin(ang) * -S16_AT(a->parts[2], 4)) >> 12) - base;
        if (dd < 0) {
            u8 *g = g_Tomba;
            S16_AT(g, 0x32) = U16_AT(g, 0x32) - dd;
        } else {
            u8 *g = g_Tomba;
            S16_AT(g, 0x32) = U16_AT(g, 0x32) + dd;
        }
    }
    if (S16_AT(a, 0x78) != 0) {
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
    case 0: /* which way and how far: half a turn, or one and a half for a strong blow (0x80) */
        S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) = U16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) & 0xFFF;
        a->pad[0x46] = f_TestWrappedAngleSide(a->pad[0x46] << 4, S16_AT(a->parts[S16_AT(a, 0x6C)], 0xA), 0);
        if (a->pad[0x47] & 0x80) {
            k = 0x1800;
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) = 0x380;
            S16_AT(a->parts[1], 0x12) = 0xE;
            S16_AT(a->parts[1], 0x14) = -2;
        } else {
            k = 0x800;
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) = 0x240;
            S16_AT(a->parts[1], 0x12) = 0x10;
            S16_AT(a->parts[1], 0x14) = -8;
        }
        S16_AT(a, 0x74) = 1;
        if (a->pad[0x46] != 0) {
            S16_AT(a->parts[1], 0x12) = -S16_AT(a->parts[1], 0x12);
            S16_AT(a->parts[1], 0x14) = -S16_AT(a->parts[1], 0x14);
        }
        if (!(a->pad[0x47] & 1)) {
            a->pad[0x46] ^= 1;
        }
        if (a->pad[0x46] != 0) {
            a->pad[0x5E] = 3;
            S16_AT(a, 0x6E) = U16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) + k;
        } else {
            a->pad[0x5E] = 2;
            S16_AT(a, 0x6E) = U16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) - k;
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) = -S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14);
        }
        {
        s16 i = S16_AT(a, 0x6C);
        u8 *p = a->parts[i];
        u8 f = p[0x3E];
        if (f & 1) {
            p[0x3E] = f | 0x80;
        } else if (!(f & 0x10) && (S16_AT(a, 0x62) & 0xFF00) != 0xFF00) {
            b = (U16_AT(a, 0x62) & 0x7F00) >> 8;
            k = b;
            if (i == 3 && !(S16_AT(a, 0x62) & 0x8000)) {
                k = b + 1;
            }
            if (k < 5) {
                f_SpawnAreaIndexedPersistentPickupOnce(a, k + 1);
                a->parts[S16_AT(a, 0x6C)][0x3E] |= 0x80;
            } else {
                a->parts[S16_AT(a, 0x6C)][0x3E] |= 0x10;
            }
        }
        }
        if (a->pad[1] != 0) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        a->pad[6]++;
        break;
    case 1:
        S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) += U16_AT(a->parts[S16_AT(a, 0x6C)], 0x14);
        {
        u8 *p = a->parts[S16_AT(a, 0x6C)];
        s16 v = S16_AT(p, 0x14);
        if ((v > 0 && S16_AT(p, 0xC) >= S16_AT(a, 0x6E)) || (v < 0 && S16_AT(p, 0xC) <= S16_AT(a, 0x6E))) {
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0x12) = S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) / 2;
            a->pad[6]++;
            S16_AT(a, 0x74) = 0;
            a->pad[0x5E] |= 0x80;
        } else {
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) -= S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) >> 3;
        }
        }
        break;
    case 2: /* back to the exact angle */
        S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) += U16_AT(a->parts[S16_AT(a, 0x6C)], 0x14);
        if ((a->pad[0x5E] & 1) ? S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) < S16_AT(a, 0x6E)
                               : S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) > S16_AT(a, 0x6E)) {
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) = U16_AT(a, 0x6E) & 0xFFF;
            /* Remember in the saved game how it stands, one bit per barrel. */
            if ((S16_AT(a, 0x62) & 0xFF00) != 0xFF00) {
                b = (U16_AT(a, 0x62) & 0x7F00) >> 8;
                n = b;
                if (S16_AT(a, 0x6C) == 3 && !(S16_AT(a, 0x62) & 0x8000)) {
                    n = b + 1;
                }
                if (S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) == 0) {
                    { u8 *g = (u8 *)&g_GameState; g[0x162] &= ~(1 << n); }
                } else {
                    { u8 *g = (u8 *)&g_GameState; g[0x162] |= 1 << n; }
                }
            }
            S16_AT(a, 0x76) = 0;
            S16_AT(a, 0x78) = 0;
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x4E) = 0;
            {
            u8 *p = a->parts[S16_AT(a, 0x6C)];
            u8 f = p[0x3E];
            /* Something was inside it: the chick, or the creature starts. */
            if (f & 0x80) {
                if (f & 1) {
                    if ((s16)f_SpawnNestChickFromParent((u8 *)a) != 0) {
                        S16_AT(a, 0x7A) = 0;
                        a->parts[S16_AT(a, 0x6C)][0x3E] &= 0xFE;
                        f_ActivateBarrelLinkedSegmentPair(a, S16_AT(a, 0x6C), 0);
                    } else {
                        a->parts[S16_AT(a, 0x6C)][0x3E] &= 0x7F;
                    }
                } else if (!(f & 0x10)) {
                    p[0x3E] = f | 0x10;
                    f_ActivateBarrelLinkedSegmentPair(a, S16_AT(a, 0x6C), 0);
                }
            }
            }
            a->pad[5] = 0;
            a->pad[6] = 0;
            a->pad[0x5E] = 0;
        } else {
            S16_AT(a->parts[S16_AT(a, 0x6C)], 0x14) -= U16_AT(a->parts[S16_AT(a, 0x6C)], 0x12);
        }
        break;
    }
    /* The board began to move meanwhile: finish at once. */
    if (f_HandleBarrelSeesawContact(a) != 0) {
        S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) = U16_AT(a, 0x6E) & 0xFFF;
        b = (U16_AT(a, 0x62) & 0x7F00) >> 8;
        n = b;
        if (S16_AT(a, 0x6C) == 3 && !(U16_AT(a, 0x62) & 0x8000)) {
            n = b + 1;
        }
        if (S16_AT(a->parts[S16_AT(a, 0x6C)], 0xC) == 0) {
            { u8 *g = (u8 *)&g_GameState; g[0x162] &= ~(1 << n); }
        } else {
            { u8 *g = (u8 *)&g_GameState; g[0x162] |= 1 << n; }
        }
    }
    /* The barrel swings a little with the blow. */
    switch (S16_AT(a, 0x74)) {
    case 0:
        S16_AT(a->parts[1], 0xA) = U16_AT(a, 0x70);
        break;
    case 1:
        S16_AT(a->parts[1], 0xA) += U16_AT(a->parts[1], 0x12);
        S16_AT(a->parts[1], 0x12) += U16_AT(a->parts[1], 0x14);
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
            S16_AT(a->parts[1], 0x12) = 0x20;
            S16_AT(a, 0x40) = 0x20;
        } else if (f & 0x80) {
            S16_AT(a->parts[1], 0x12) = 0x60;
            S16_AT(a, 0x40) = 0x60;
        } else {
            S16_AT(a->parts[1], 0x12) = 0x40;
            S16_AT(a, 0x40) = 0x40;
        }
        if (f_TestWrappedAngleSide(a->pad[0x46] << 4, S16_AT(a->parts[S16_AT(a, 0x6C)], 0xA), 0) != 0) {
            S16_AT(a->parts[1], 0x12) = -S16_AT(a->parts[1], 0x12);
        }
        a->pad[0x5E] = 4;
        a->pad[6]++;
        break;
    case 1:
        S16_AT(a->parts[1], 0xA) += U16_AT(a->parts[1], 0x12);
        {
        u8 *p = a->parts[1];
        if (S16_AT(p, 0xA) > S16_AT(a, 0x70) + S16_AT(a, 0x40) || S16_AT(p, 0xA) < S16_AT(a, 0x70) - S16_AT(a, 0x40)) {
            if (S16_AT(p, 0x12) > 0) {
                S16_AT(p, 0xA) = U16_AT(a, 0x70) + U16_AT(a, 0x40);
            } else {
                S16_AT(p, 0xA) = U16_AT(a, 0x70) - U16_AT(a, 0x40);
            }
            S16_AT(a->parts[1], 0x12) = -S16_AT(a->parts[1], 0x12);
            S16_AT(a, 0x40) -= 0x10;
            if (S16_AT(a, 0x40) <= 0) {
                S16_AT(a, 0x40) = 10;
                a->pad[0x5E] = 0;
                a->pad[6]++;
            }
        }
        }
        break;
    case 2:
        p = a->parts[1];
        if (S16_AT(a, 0x70) < S16_AT(p, 0xA)) {
            S16_AT(p, 0xA) = U16_AT(p, 0xA) - 8;
        } else {
            S16_AT(p, 0xA) = U16_AT(p, 0xA) + 8;
        }
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a->parts[1], 0xA) = U16_AT(a, 0x70);
            if (S16_AT(a, 0x78) != 0) {
                a->pad[5] = 1;
                a->pad[6] = a->parts[0][0x3E];
                a->parts[0][0x3E] = 0;
            } else {
                a->pad[5] = 0;
                a->pad[6] = 0;
                S16_AT(a, 0x76) = 0;
                S16_AT(a, 0x48) = 0;
                S16_AT(a, 0x4E) = 0;
            }
        }
        break;
    }
    if (f_HandleBarrelSeesawContact(a) != 0) {
        S16_AT(a->parts[1], 0xA) = U16_AT(a, 0x70);
    }
}

/* Classifies current seesaw contact against angular movement. When requested it also derives angular
 * acceleration from the contact side and controller geometry. */
s32 f_EvaluateBarrelSeesawContact(u8 *a, s32 m)
{
    u8 f = a[0x29];

    if (f & 1) {
        if (f & 0x80) {
            if (S16_AT(a, 0x78) == 0 && m != 0) {
                S16_AT(a, 0x4E) = -0x100;
            }
            if (S16_AT(a, 0x48) >= 0) {
                goto ret2;
            }
            return 1;
        } else {
            if (S16_AT(a, 0x78) == 0 && m != 0) {
                S16_AT(a, 0x4E) = 0x100;
            }
            if (S16_AT(a, 0x48) <= 0) {
                goto ret2;
            }
            return 1;
        }
    }
    if (f & 4) {
        if (S16_AT(a, 0x78) == 0 && m != 0) {
            S16_AT(a, 0x4E) = (S16_AT(a, 0x44) << 7) / S16_AT(a, 0x6A);
        }
        if (S16_AT(a, 0x44) * S16_AT(a, 0x48) <= 0) {
            goto ret2;
        }
        return 1;
    }
    if (S16_AT(a, 0x78) == 0 && m != 0) {
        if (S16_AT(a, 0x48) > 0) {
            S16_AT(a, 0x4E) = -0x80;
        } else if (S16_AT(a, 0x48) < 0) {
            S16_AT(a, 0x4E) = 0x80;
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
    S16_AT(a, 0x6C) = a->pad[0x2B];
    a->pad[0x2B] = 0;
    if (U16_AT(a, 0x7A) & 2) {
        goto ret0;
    }
    k = S16_AT(a, 0x6C);
    if (a->parts[k][0x3E] & 0xC0) {
        return 0;
    }
    f = a->pad[0x47];
    if (f & 4) {
        if ((f & 2) && (U16_AT(a, 0x60) & 4)) {
            S16_AT(a, 0x74) = 0;
            a->pad[6] = 0;
            a->pad[5] = 2;
        } else {
            a->pad[5] = 3;
            if (S16_AT(a, 0x78) != 0) {
                a->parts[0][0x3E] = a->pad[6];
            }
            a->pad[6] = 0;
        }
        goto ret1;
    }
    if (S16_AT(a, 0x78) != 0) {
        goto ret1;
    }
    if (f & 1) {
        goto ret1;
    }
    if ((U16_AT(a, 0x60) & 0xF0) == 0x40) {
        goto ret1;
    }
    if (k == 2) {
        S16_AT(a, 0x48) = -0x2000;
        S16_AT(a, 0x4E) = 0x80;
    } else {
        S16_AT(a, 0x48) = 0x2000;
        S16_AT(a, 0x4E) = -0x80;
    }
    v = S16_AT(a->parts[1], 8);
    if (v != S16_AT(a, 0x64) && v != S16_AT(a, 0x66) && a->pad[1] != 0 && D_8014A270 == 0) {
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
    w->x = U16_AT(SL_6a8c(j), 0x2C) - U16_AT(SL_6a8c(0), 0x2C); \
    w->y = U16_AT(SL_6a8c(j), 0x30) - U16_AT(SL_6a8c(0), 0x30); \
    w->z = U16_AT(SL_6a8c(j), 0x34) - U16_AT(SL_6a8c(0), 0x34)
/* Checks area visibility and child-relative proximity for the barrel/seesaw controller. Returns nonzero while
 * one configured controller segment should remain active. */
s32 f_IsBarrelSeesawActiveInArea(u8 *a)
{
    SV30 v[3];
    s32 i;
    u8 t;
    SV30 *w;
    s16 x, y, z;

    if (U16_AT(a, 0x60) & 1) {
        t = g_Tomba_zone;
        if (t < 0xC) {
            if (U16_AT(a, 0x60) & 2) {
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
            v[0].x = x = U16_AT(SL_6a8c(2), 0x2C) - U16_AT(SL_6a8c(0), 0x2C);
            v[0].y = y = U16_AT(SL_6a8c(2), 0x30) - U16_AT(SL_6a8c(0), 0x30);
            v[0].z = z = U16_AT(SL_6a8c(2), 0x34) - U16_AT(SL_6a8c(0), 0x34);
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

    /* Four lids, two by two in opposite directions; +0x3E is the state of each. */
    for (i = 0; i < 4; i++, k++) {
        switch (a->parts[k][0x3E]) {
        case 1: /* start: a quarter turn */
            S16_AT(a->parts[k], 0x14) = 0x100;
            if (i & 1) {
                S16_AT(a->parts[k], 0x10) = U16_AT(a->parts[k], 0xC) + 0x400;
                a->parts[k][0x3E] += 1;
            } else {
                S16_AT(a->parts[k], 0x10) = U16_AT(a->parts[k], 0xC) - 0x400;
                a->parts[k][0x3E] = 5;
            }
            S16_AT(a->parts[k], 0x38) = 0;
            break;
        case 2: /* open one way */
        case 7:
            S16_AT(a->parts[k], 0xC) += U16_AT(a->parts[k], 0x14);
            if (S16_AT(a->parts[k], 0xC) < S16_AT(a->parts[k], 0x10)) {
                continue;
            }
            S16_AT(a->parts[k], 0xC) = U16_AT(a->parts[k], 0x10);
            /* Closed again: put its barrel right (bit 0 what is inside, bits 0x40 / 0x80 moving). */
            if (U16_AT(a->parts[k], 0x38) != 0) {
            a->parts[k][0x3E] = 0;
            w = U16_AT(a->parts[k], 6);
            if (k == S16_AT(a, 0x72) || done != 0) {
                if (done == 0) {
                    /* The creature comes out of this one. */
                    if (g_ScriptedInteractionMode == 0) {
                        a->pad[5] = 3;
                        if (S16_AT(a, 0x78) != 0) {
                            a->parts[0][0x3E] = a->pad[6];
                        }
                        a->pad[6] = 0;
                        a->pad[0x46] = 0;
                        a->pad[0x47] = 0x40;
                        S16_AT(a, 0x6C) = U16_AT(a, 0x7A) & 3;
                    }
                    S16_AT(a, 0x72) = 0;
                    S16_AT(a, 0x7A) = U16_AT(a, 0x7A) << 4;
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
                S16_AT(a->parts[k], 0x38) = 5;
                a->parts[k][0x3E]++;
            }
            break;
        case 3: /* open for 5 frames, then back */
        case 6:
            if (--U16_AT(a->parts[k], 0x38) != 0) {
                continue;
            }
            if (i & 1) {
                S16_AT(a->parts[k], 0x10) = U16_AT(a->parts[k], 0xC) - 0x400;
            } else {
                S16_AT(a->parts[k], 0x10) = U16_AT(a->parts[k], 0xC) + 0x400;
            }
            S16_AT(a->parts[k], 0x38) = 1;
            a->parts[k][0x3E]++;
            break;
        case 4: /* the other way round, the same */
        case 5:
            S16_AT(a->parts[k], 0xC) -= U16_AT(a->parts[k], 0x14);
            if (S16_AT(a->parts[k], 0xC) > S16_AT(a->parts[k], 0x10)) {
                continue;
            }
            S16_AT(a->parts[k], 0xC) = U16_AT(a->parts[k], 0x10);
            if (U16_AT(a->parts[k], 0x38) != 0) {
            a->parts[k][0x3E] = 0;
            w = U16_AT(a->parts[k], 6);
            if (k == S16_AT(a, 0x72) || done != 0) {
                if (done == 0) {
                    if (g_ScriptedInteractionMode == 0) {
                        a->pad[5] = 3;
                        if (S16_AT(a, 0x78) != 0) {
                            a->parts[0][0x3E] = a->pad[6];
                        }
                        a->pad[6] = 0;
                        a->pad[0x46] = 0;
                        a->pad[0x47] = 0x40;
                        S16_AT(a, 0x6C) = U16_AT(a, 0x7A) & 3;
                    }
                    S16_AT(a, 0x72) = 0;
                    S16_AT(a, 0x7A) = U16_AT(a, 0x7A) << 4;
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
                S16_AT(a->parts[k], 0x38) = 5;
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

    if ((a->pad[0x5E] & 2) && S16_AT(a, 0x6C) == k) {
        ang = U16_AT(a, 0x6E) & 0xFFF;
    } else {
        ang = U16_AT(a->parts[k], 0xC);
    }
    if (ang == t) {
        k = k * 4 - 2;
    } else {
        k = k * 4 - 4;
    }
    if (!(U16_AT(a, 0x60) & 2)) {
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
    k = U16_AT(a, 0x7A) & 3;
    if (k == 0) {
        return;
    }
    if (a->parts[k][0x3E] & 3) {
        return;
    }
    f_ActivateBarrelLinkedSegmentPair_d13c(a, k, 1);
    a->parts[k][0x3E] |= 2;
    switch (U16_AT(a, 0x7A) & 3) {
    case 2:
        S16_AT(a, 0x72) = 4;
        break;
    case 3:
        S16_AT(a, 0x72) = 8;
        break;
    }
    if (U16_AT(a, 0x7A) & 4) {
        S16_AT(a, 0x72) += 2;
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
    if (i == 2 && (U16_AT(a, 0x60) & 2)) {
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

    ang = S16_AT(a->parts[1], 8);
    if (ang > 0x800) {
        ang |= 0xF000;
    }
    if (a->pad[6] != 0) {
        return;
    }
    a->pad[0x5E] = 0;
    if ((U16_AT(a, 0x60) & 0xF0) == 0x40) {
        a->pad[5] = 0;
        return;
    }
    switch (U16_AT(a, 0x68) & 0x7FFF) {
    case 0:
        t = U16_AT(a, 0x64);
        break;
    case 1:
        t = (S16_AT(a, 0x64) + S16_AT(a, 0x66)) / 2;
        break;
    case 2:
        t = U16_AT(a, 0x66);
        break;
    }
    S16_AT(a, 0x48) = (t - ang) << 4;
    S16_AT(a, 0x40) = 0x10;
    a->pad[5] = 1;
    a->pad[6] = 4;
}

/* Derives the vertical offsets of one or two seesaw support child records from the main barrel angle using
 * sine and cosine. */
void f_UpdateBarrelSeesawSupportHeight(Actor *actor)
{
    s32 q;
    s32 k;
    s32 y;

    q = rcos(S16_AT(actor->parts[1], 8));
    k = actor->unk6A << 12;
    q = k / q;
    k = rsin(S16_AT(actor->parts[1], 8));
    if (k < 0) {
        k = -k;
    }
    k >>= 6;
    y = q + k;
    S16_AT(actor->parts[2], 4) = -y;
    if (actor->unk60 & 2) {
        S16_AT(actor->parts[3], 4) = y;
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
            S16_AT(a, 0x48) -= 0x2000;
        } else {
            S16_AT(a, 0x48) += 0x2000;
        }
        break;
    case 2:
        if (k == 2) {
            S16_AT(a, 0x48) -= 0x2000;
        } else {
            S16_AT(a, 0x48) += 0x2000;
        }
        break;
    }
    t = a[0x2B];
    a[0x2B] = 0;
    a[6] = 1;
    S16_AT(a, 0x6C) = t;
}

/* Restores one or two barrel child angles from g_TownOfTheFishermenBarrels. A clear mapped bit selects angle
 * 0; a set bit selects angle 0x800. */
void f_RestoreTownBarrelOrientations(Actor *actor) {
    s16 temp_v0;

    if ((actor->unk60 & 4) && ((actor->unk62 & 0xFF00) != 0xFF00)) {
        temp_v0 = 1 << ((u32) ((u16) actor->unk62 & 0x7F00) >> 8);
        if (D_800BF9D2 & temp_v0) {
            S16_AT(actor->parts[2], 0xC) = 0x800;
        } else {
            S16_AT(actor->parts[2], 0xC) = 0;
        }
        if ((actor->unk60 & 2) && !(actor->unk62 & 0x8000)) {
            if (D_800BF9D2 & (s16) (temp_v0 * 2)) {
                S16_AT(actor->parts[3], 0xC) = 0x800;
                return;
            }
            S16_AT(actor->parts[3], 0xC) = 0;
        }
    }
}

/* Updates the configured linked-segment groups for barrel controllers that expose those child sequences. */
void f_UpdateBarrelLinkedSegmentSequences(AreaPartsOwner *a)
{
    s16 i;
    s16 k;

    if (!(U16_AT(a, 0x60) & 4)) {
        return;
    }
    for (i = 2; i < 4; i++) {
        k = (i - 1) * 4;
        if (!(U16_AT(a, 0x60) & 2)) {
            k--;
        }
        f_UpdateBarrelLinkedSegmentSequence(a, k);
        if (!(U16_AT(a, 0x60) & 2)) {
            break;
        }
    }
}

/* Selects and activates the linked child pair associated with one barrel's current or pending orientation. */
void f_ActivateBarrelLinkedSegmentPair(AreaPartsOwner *a, s16 k0, s16 flag) {
    s16 k = k0;
    s16 t = (flag != 0) << 11;
    s16 ang;

    if ((a->pad[0x5E] & 2) && S16_AT(a, 0x6C) == k) {
        ang = U16_AT(a, 0x6E) & 0xFFF;
    } else {
        ang = U16_AT(a->parts[k], 0xC);
    }
    if (ang == t) {
        k = k * 4 - 2;
    } else {
        k = k * 4 - 4;
    }
    if (!(U16_AT(a, 0x60) & 2)) {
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
        if (S16_AT(a, 0x40) == 0) {
                        s32 i;
            u16 t;

            r = D_80109E38;
            i = tb.s[S16_AT(a, 0x42)].idx;
            t = tb.s[S16_AT(a, 0x42)].time;
            LoadImage(&r, D_8014A3A4[i]);
            r.y = 0xE5;
            LoadImage(&r, D_8014A3A4[i]);
            r.y = 0xDE;
            LoadImage(&r, D_8014A444[i]);
            if (++S16_AT(a, 0x42) >= 4) {
                S16_AT(a, 0x42) = 0;
            }
            S16_AT(a, 0x40) = t;
        }
        S16_AT(a, 0x40)--;
        g = g_GameState_u8Array_2;
        if (g[0x48] == 0xFF) {
            KfRect *p = &r2;

            r2 = D_80109E40;
            if ((u16)(g_FrameCounter_u16 % 5) == 0) {
                LoadImage(p, D_8014A4C4[S16_AT(a, 0x4C)]);
                p->x = 0x330;
                p->y = 0xCD;
                LoadImage(p, D_8014A5A4[S16_AT(a, 0x4C)]);
                if (++S16_AT(a, 0x4C) >= 6) {
                    S16_AT(a, 0x4C) = 3;
                }
            }
        } else if (g[0x170] >= 7) {
            KfRect *p = &r2;

            r2 = D_80109E40;
            if (!(g_FrameCounter_u16 & 1)) {
                LoadImage(p, D_8014A4C4[S16_AT(a, 0x4A)]);
                p->x = 0x330;
                p->y = 0xCD;
                LoadImage(p, D_8014A5A4[S16_AT(a, 0x4A)]);
                if (++S16_AT(a, 0x4A) >= 3) {
                    S16_AT(a, 0x4A) = 1;
                }
            }
        } else {
            KfRect *p = &r2;

            r2 = D_80109E40;
            if (!(g_FrameCounter_u16 & 1)) {
                LoadImage(p, D_8014A4C4[S16_AT(a, 0x48)]);
                p->x = 0x330;
                p->y = 0xCD;
                LoadImage(p, D_8014A5A4[S16_AT(a, 0x48)]);
                if (++S16_AT(a, 0x48) >= 3) {
                    S16_AT(a, 0x48) = 0;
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
            S16_AT(KPART(a, i), 6) = -1;
            S32_AT(KPART(a, i), 0) = 0;
            S16_AT(KPART(a, i), 4) = 0;
            S32_AT(KPART(a, i), 8) = 0;
            S32_AT(KPART(a, i), 0xC) = 0;
        }
        f_SetActorPartModel(KPART(a, 0), 0xC, 2);
        f_SetActorPartModel(KPART(a, 1), 0xC, 3);
        S16_AT(KPART(a, 1), 0) = 6;
        S16_AT(KPART(a, 1), 2) = -0x578;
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
        if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - U16_AT(a, 0x32))) != 0) {
            c = KPART(a, 1);
            U16_AT(c, 0xA) = (U16_AT(c, 0xA) - 0x20) & 0xFFF;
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
    s16 v = S16_AT(a, 0x44);
    s16 ang = U16_AT(a->parts[0], 0xC);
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
    S16_AT(a, 0x44) = v;
    S16_AT(a->parts[0], 0xC) = ang;
    return 0;
}

static inline s32 DryingRackRelease(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        S16_AT(a, 0x40) = 4;
        break;
    case 1:
        if (a[0x46] == 0) {
            S16_AT(PTR_AT(a, 0xC0), 0xC) -= 0x100;
        } else {
            S16_AT(PTR_AT(a, 0xC0), 0xC) += 0x100;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            S16_AT(a, 0x44) = 0x40;
        } else {
            S16_AT(a, 0x44) = -0x40;
        }
        return 1;
    }
    return 0;
}
/* Updates the drying-rack grab handle. Tomba's facing, rotation, and swinging speed move it between its two
 * vertical bounds; release and impact phases animate and settle the child model. */
void f_UpdateDryingRackGrabHandle(Actor *actor)
{
    Tomba *t = g_Tomba;

    switch (actor->step) {
    case 0:
        if (actor->onGround != 0) {
            actor->step = 1;
            actor->subStep = 0;
            break;
        }
        if (actor->hitAngle != 0) {
            actor->animation = f_TestWrappedAngleSide(actor->contactSide << 4, 0x1A, 0);
            actor->step = 3;
            actor->subStep = 0;
            break;
        }
        switch (actor->subStep) {
        case 0:
            actor->subStep = 1;
            actor->unk52 = 0x40;
            actor->velZ = 0;
        case 1:
            S16_AT(actor->parts[0], 0xC) = (u32)rcos(actor->velZ) >> 6;
            actor->velZ = (actor->velZ + actor->unk52 * 3) & 0xFFF;
            break;
        case 2:
            actor->velZ = (actor->velZ + actor->unk52 * 8) & 0xFFF;
            break;
        }
        if (actor->velZ == 0) {
            actor->subStep = (rand() & 1) + 1;
        }
        break;
    case 1:
        if (actor->onGround == 0) {
            actor->step++;
            actor->behaviour = 0;
            switch (t->supportMotionLevel) {
            case 0:
                actor->speed = 0x40;
                break;
            case 1:
                actor->speed = 0x60;
                break;
            case 2:
                actor->speed = 0x80;
                break;
            default:
                actor->speed = 0x100;
                break;
            }
            if (t->facing == 0) {
                actor->speed = -actor->speed;
            }
        } else {
            Tomba *tomba = g_Tomba;

            if (tomba->facing == 0) {
                S16_AT(actor->parts[0], 0xC) = tomba->rotZ;
            } else {
                S16_AT(actor->parts[0], 0xC) = -tomba->rotZ;
            }
            if (tomba->supportMotionLevel >= 3) {
                if (tomba->facing == 0) {
                    POS_Y(actor) += actor->unk50 << 8;
                    actor->behaviour = 2;
                    if (actor->y > actor->unk62) {
                        actor->y = actor->unk62;
                    }
                } else {
                    POS_Y(actor) -= actor->unk50 << 8;
                    actor->behaviour = 1;
                    if (actor->y < actor->unk60) {
                        actor->y = actor->unk60;
                    }
                }
            } else {
                actor->behaviour = 0;
            }
        }
        break;
    case 2:
        if (actor->onGround != 0) {
            actor->step = 1;
            actor->subStep = 0;
        } else if (f_SettleDryingRackGrabHandleRotation(actor) != 0) {
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    case 3:
        if (DryingRackRelease(actor)) {
            actor->subStep = 0;
            actor->step--;
        }
        break;
    }
}

u8 *f_SpawnDryingRackController(Actor *a);
/* Lifecycle callback for the drying-rack grab handle. It loads the handle model and travel bounds, spawns the
 * linked drying-rack controller, and runs grab-handle motion while the scene is active. */
void f_HandleDryingRackGrabHandleActor(Actor *actor)
{
    u8 *g;
    u8 *c;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x25) == 0) {
            actor->radius = 0x1E;
            actor->width = 0x3C;
            actor->heightOffset = 0x32;
            actor->height = 0x64;
            actor->unk60 = -0x92E;
            actor->unk62 = -0x65E;
            actor->unk50 = 0x780;
            actor->flags = 1;
            actor->onGround = 0;
            actor->behaviour = 0;
            actor->state++;
            actor->y += 0x80;
            g = (u8 *)&g_GameState;
            __asm__ volatile("");
            actor->subtype = 0;
            if (g[0x2A] == 0 || g[0x2B] != 0) {
                c = f_SpawnDryingRackController(actor);
            } else {
                c = f_SpawnDryingRackController(actor);
            }
            AS_S32(actor->linked) = (s32)c;
        }
        break;
    case 1:
        if (g_IntroCutscene == 2 || g_Tomba_zone != 1) {
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateDryingRackGrabHandle(actor);
                f_UpdateActorUnscaledModelTransforms(actor);
            }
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

u8 *f_SpawnDryingRackController(Actor *a);
/* Initializes the drying-rack scene actor's fixed configuration and spawns/stores its linked drying-rack
 * controller. */
void f_InitializeDryingRackSceneController(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;
    u8 *c;

    actor->unk60 = -0x92E;
    actor->unk62 = -0x65E;
    actor->unk50 = 0x780;
    actor->behaviour = 0;
    actor->subtype = 0;
    if (g[0x2A] == 0 || g[0x2B] != 0) {
        c = f_SpawnDryingRackController(actor);
    } else {
        c = f_SpawnDryingRackController(actor);
    }
    AS_S32(actor->linked) = (s32)c;
}

extern s8 g_TombaX_s8Array[];
/* Shared Aquatic Plant callback. Dispatches initialization, idle, shape transitions, grabbed motion, release,
 * destruction, hit wobble, collision bounds, and model visibility. */
void f_HandleAquaticPlantActor(Actor *actor) {
    u8 temp_a0;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_a0 = actor->state;
    switch (temp_a0) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeAquaticPlantActor(actor);
        return;
    case 1:                                         /* switch 1 */
        temp_v1 = actor->subtype;
        if ((temp_v1 == temp_a0) || (temp_v1 == 5)) {
            if ((g_IntroCutscene == 2) || (g_Tomba_zone != temp_a0)) {
                goto block_13;
            }
        } else {
block_13:
            if (*((s16 *)g_TombaX_s8Array) < 0x4651) {
                f_TestAndQueueActorForRender(actor);
            }
        }
        temp_v1_2 = actor->subState;
        switch (temp_v1_2) {                        /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            f_UpdateAquaticPlantIdle(actor);
            break;
        case 2:                                     /* switch 2 */
            f_UpdateAquaticPlantShapeTransition(actor);
            break;
        case 3:                                     /* switch 2 */
            f_UpdateAquaticPlantGrabMotion(actor);
            break;
        case 4:                                     /* switch 2 */
            f_ReleaseAquaticPlantGrab(actor);
            break;
        }
        f_UpdateAquaticPlantRotationKick(actor);
        f_UpdateAquaticPlantHitWobble(actor);
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_DestroyAquaticPlant(actor);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(actor);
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
        PTR_AT(a, 0x14) = f_SpawnSmallFishActor(a, 0, a[3]);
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
        S16_AT(PTR_AT(a, 0xC0), 0x38) = 0x1000;
        S16_AT(PTR_AT(a, 0xC0), 0x3A) = 0x1000;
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
        S16_AT(PTR_AT(a, 0xC0), 0x38) = 0xC00;
        S16_AT(PTR_AT(a, 0xC0), 0x3A) = 0x999;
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
    c = PTR_AT(a, 0xC0);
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
    S16_AT(c, 0x3C) = U16_AT(c, 0x38);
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
        if (--S16_AT(a, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)g_FrameCounter & 0xF)) {
            S16_AT(a, 0xB8) = D_8014A684[S16_AT(a, 0x7A)].x;
            S16_AT(a, 0xBA) = D_8014A684[S16_AT(a, 0x7A)].y;
            S16_AT(a, 0xBC) = D_8014A684[S16_AT(a, 0x7A)].z;
            S16_AT(a, 0x7A) = (S16_AT(a, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)f_SyncAquaticPlantLinkedState(a) == 0 && (s16)f_ClassifyAquaticPlantContact(a) == 1) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        S16_AT(a, 0x6C) = 0;
    }
}

extern u16 g_A00AquaticPlantIndexedPickupMap[];
extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
#define PART0(a) (*(u8 **)((a) + 0xC0))
/* Consumes plant hit/contact input and applies a damped alternating rotation wobble, optional linked effect,
 * and impact sound. */
void f_UpdateAquaticPlantHitWobble(Actor *actor)
{
    u8 *c = NULL;
    s16 k;

    switch (actor->scriptArg2) {
    case 0:
        if (actor->hitAngle != 0) {
            actor->scriptArg2++;
        }
        break;
    case 1:
        if (actor->hitAngle & 0x80) {
            actor->velZ = 0x200;
            actor->velX = 0x200;
            if (actor->unk62 == 0) {
                goto damp;
            }
            if (actor->subtype & 0xC0) {
                k = g_A00AquaticPlantIndexedPickupMap[(actor->subtype & 0x3F) + 6];
            } else {
                k = g_A00AquaticPlantIndexedPickupMap[actor->subtype];
            }
            if (k != -1) {
                c = f_SpawnAreaIndexedPersistentPickupOnce(actor, k);
            }
        } else {
            actor->velZ = 0x180;
            actor->velX = 0x180;
        }
        if (actor->unk62 == 0) {
damp:
            actor->velZ -= 0x80;
            actor->velX -= 0x80;
        }
        actor->unk52 = -8;
        if (f_TestWrappedAngleSide(actor->animation << 4, actor->rotY, 1) != 0) {
            actor->velZ = -actor->velZ;
            actor->unk52 = -actor->unk52;
        }
        if (c != NULL) {
            S16_AT(c, 0x78) = actor->velZ;
        }
        actor->hitAngle = 0;
        actor->contactSide = 1;
        if (actor->active != 0) {
            f_PlaySoundEffect(0xF, -5, 0);
        }
        actor->scriptArg2++;
        break;
    case 2:
        S16_AT(PART0((u8 *)actor), 0xC) += actor->velZ;
        if (S16_AT(PART0((u8 *)actor), 0xC) < -actor->velX || actor->velX < S16_AT(PART0((u8 *)actor), 0xC)) {
            if (actor->velZ > 0) {
                S16_AT(PART0((u8 *)actor), 0xC) = actor->velX;
            } else {
                S16_AT(PART0((u8 *)actor), 0xC) = -actor->velX;
            }
            actor->velX -= 0x18;
            if (actor->velX <= 0) {
                S16_AT(PART0((u8 *)actor), 0xC) = 0;
                actor->scriptArg2 = 0;
                break;
            }
            if (actor->velX < 0xA1) {
                actor->contactSide = 0;
            }
            actor->velZ = -actor->velZ;
            actor->unk52 = -actor->unk52;
        }
        actor->velZ += actor->unk52;
        if ((u16)(actor->velZ - 1) < 0x5F) {
            actor->velZ = 0x60;
        } else if (actor->velZ < 0) {
            if (actor->velZ >= -0x5F) {
                actor->velZ = -0x60;
            }
        }
        break;
    }
    if (actor->hitAngle != 0) {
        actor->scriptArg2 = 1;
    }
}

/* Interpolates the plant child model between its two configured scale states, changes model data at threshold
 * crossings, and returns to grabbed-motion handling at the target. */
void f_UpdateAquaticPlantShapeTransition(Actor *actor)
{
    s8 snd;

    U16_AT(actor->parts[0], 0x38) += actor->unk4E;
    U16_AT(actor->parts[0], 0x3A) += actor->unk50;
    snd = 0;
    switch (actor->step) {
    case 0:
        if (U16_AT(actor->parts[0], 0x38) >= actor->unk64) {
            U16_AT(actor->parts[0], 0x38) = actor->unk64;
            U16_AT(actor->parts[0], 0x3A) = actor->unk66;
            f_ConfigureAquaticPlantMotion(actor, 1);
            actor->subState = 3;
            actor->step = 1;
        } else if (U16_AT(actor->parts[0], 0x38) >= 0xE00 && actor->unk6A != 0) {
            snd = 4;
            actor->unk6A = 0;
        }
        break;
    case 1:
        if (actor->unk64 >= U16_AT(actor->parts[0], 0x38)) {
            U16_AT(actor->parts[0], 0x38) = actor->unk64;
            U16_AT(actor->parts[0], 0x3A) = actor->unk66;
            f_ConfigureAquaticPlantMotion(actor, 1);
            actor->subState = 3;
            actor->step = 0;
        } else if (U16_AT(actor->parts[0], 0x38) < 0xE00 && actor->unk6A == 0) {
            snd = 5;
            do {
                actor->unk6A = 1;
            } while (0);
        }
        break;
    }
    if (snd != 0) {
        f_SetActorPartModel(actor->parts[0], 0xC, snd);
    }
    U16_AT(actor->parts[0], 0x3C) = U16_AT(actor->parts[0], 0x38);
    f_UpdateAquaticPlantCollisionBounds(actor);
    f_ClassifyAquaticPlantContact(actor);
}

/* Oscillates plant scale while Tomba is attached, adjusts Tomba's depth during one motion half, and restores
 * the idle shape when contact ends. */
void f_UpdateAquaticPlantGrabMotion(Actor *actor)
{
    s32 r = 0;
    s32 t;
    Tomba *tomba;

    switch (actor->step) {
    case 0:
        U16_AT(actor->parts[0], 0x38) += actor->unk4E;
        U16_AT(actor->parts[0], 0x3A) -= actor->unk50;
        if (U16_AT(actor->parts[0], 0x3A) < actor->scriptArg1 - actor->timer) {
            U16_AT(actor->parts[0], 0x3A) = actor->scriptArg1 - actor->timer;
            r = 1;
        }
        t = r;
        break;
    case 1:
        U16_AT(actor->parts[0], 0x38) -= actor->unk4E;
        U16_AT(actor->parts[0], 0x3A) += actor->unk50;
        if (actor->scriptArg1 + actor->timer < U16_AT(actor->parts[0], 0x3A)) {
            U16_AT(actor->parts[0], 0x3A) = actor->scriptArg1 + actor->timer;
            r = 1;
        }
        t = r;
        break;
    default:
        t = r;
    }
    if (t) {
        actor->timer -= actor->velY;
        if (actor->timer <= 0) {
            U16_AT(actor->parts[0], 0x3A) = actor->scriptArg1;
            if (actor->unk68 == 1 || actor->unk6C != 0) {
                U16_AT(actor->parts[0], 0x38) = actor->unk64;
                U16_AT(actor->parts[0], 0x3A) = actor->unk66;
                actor->subState = 0;
                actor->step = 0;
                actor->timer = 0x14;
            } else {
                actor->subState = 4;
            }
            return;
        }
        actor->step = 1 - actor->step;
    }
    if (actor->unk6C == 0) {
        if (actor->behaviour == 0) {
            if (actor->onGround != 0 && actor->step == 0) {
                tomba = g_Tomba;
                if (!(tomba->airState & 1) && tomba->supportKind == 0) {
                    tomba->y += 5;
                }
            }
        } else {
            f_ConfigureAquaticPlantMotion(actor, actor->behaviour);
            actor->step = 1;
            actor->unk6C = 1;
        }
    } else if ((s16)f_ClassifyAquaticPlantContact(actor)) {
        U16_AT(actor->parts[0], 0x38) = actor->unk64;
        U16_AT(actor->parts[0], 0x3A) = actor->unk66;
        f_ConfigureAquaticPlantMotion(actor, 0);
        actor->step = 0;
        actor->unk6C = 0;
    }
    if (actor->unk50 > 0x20) {
        actor->unk50--;
    }
    f_UpdateAquaticPlantCollisionBounds(actor);
}

/* Plays the variant-specific destruction effects, starts event 0x7F, sets the plant variant bit, increments
 * the destroyed count, and shows custom message 0x6E/0x41 after ten plants. */
void f_DestroyAquaticPlant(Actor *actor)
{
    u8 *p = POS(actor);

    if (actor->unk62 == 0) {
        f_SpawnEffectTemplateInstances(S32_AT(AS_S32(actor->parts[0]), 0x40), p, 0x700, 0x34);
        f_PlaySoundEffect(0xC, 0, 0);
        actor->y -= 0x64;
        f_SpawnEffectTemplateInstances(S32_AT(AS_S32(actor->parts[0]), 0x40), p, 0x700, 0x3C);
    } else {
        f_SpawnEffectTemplateInstances(S32_AT(AS_S32(actor->parts[0]), 0x40), p, 0xA00, 0x24);
        f_PlaySoundEffect(0xC, 0, 0);
        actor->y -= 0x96;
        f_SpawnEffectTemplateInstances(S32_AT(AS_S32(actor->parts[0]), 0x40), p, 0xA00, 0x2C);
    }
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState_u8Array_2[0x15C] |= 1 << actor->subtype;
        g_GameState_u8Array_2[0x1C1]++;
        if (g_GameState_u8Array_2[0x1C1] >= 0xA) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    actor->state = 3;
}

/* Derives a plant shape state from its linked scenery controller's orientation and starts the matching scale
 * transition when that state changes. */
s32 f_SyncAquaticPlantLinkedState(Actor *actor)
{
    u8 *e;
    s16 v;
    s16 r;

    if (actor->subtype & 0xC0) {
        return 0;
    }
    e = actor->linked;
    if (S16_AT(e, 0x78) != 0) {
        actor->unk68 = 1;
    } else {
        actor->unk68 = 0;
    }
    v = S16_AT(*(u8 **)(e + 0xC4), 8);
    if (v > 0x800) {
        v |= 0xF000;
    }
    r = v >= (s16)((S16_AT(e, 0x64) + S16_AT(e, 0x66)) / 2);
    if (actor->subtype != (e[0x62] & 0x7F)) {
        r = 1 - r;
    }
    if (actor->subtype == 5) {
        r = 1 - r;
    }
    if (r != actor->unk62) {
    actor->subState = 2;
    if (r != 0) {
        actor->unk64 = 0x1000;
        actor->unk66 = 0x1000;
        actor->unk4E = 0x30;
        actor->step = 0;
        actor->unk50 = 0x48;
        if (actor->active != 0) {
            f_PlaySoundEffect(0x90, 0, 0);
        }
    } else {
        actor->step = 1;
        actor->unk64 = 0xC00;
        actor->unk66 = 0x999;
        actor->unk4E = -0x30;
        actor->unk50 = -0x48;
        if (actor->active != 0) {
            f_PlaySoundEffect(0x91, 0, 0);
        }
    }
    actor->unk62 = r;
    return 1;
    }
    return 0;
}

void f_HandleAquaticPlantActor();
/* Spawns one or two Aquatic Plant actors from a placement record. The low seven bits select the first
 * variant; placement flag bit 1 adds the adjacent variant. Both use the shared plant callback. */
void f_SpawnAquaticPlantActors(Actor *actor) {
    s32 k;
    s16 n;
    Actor *p;
    u16 f = actor->unk62;

    if ((f & 0xFF) == 0xFF) {
        return;
    }
    k = f & 0x7F;
    n = k;
    p = f_AllocateActor(actor, 1, 4, 3);
    if (p != NULL) {
        p->subtype = n;
        p->callback = f_HandleAquaticPlantActor;
    }
    if ((S32_AT(actor, 0x60) & 0x800002) == 2) {
        n = k + 1;
        p = f_AllocateActor(actor, 1, 4, 3);
        if (p != NULL) {
            p->callback = f_HandleAquaticPlantActor;
            p->subtype = n;
        }
    }
}

/* Starts the plant's return-to-idle motion after its active contact flag clears. */
void f_ReleaseAquaticPlantGrab(Actor *actor)
{
    if (actor->onGround == 0) {
        f_ConfigureAquaticPlantMotion(actor, 1);
        actor->subState = 3;
        actor->step = 1;
        actor->unk6C = 1;
    }
}

#define P0(a) PTR_AT(a, 0xC0)
typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
#define H(o) h[(o) / 2]
/* Applies and damps the short child-model rotation kick selected by plant contact direction, resetting it on
 * renewed contact. */
void f_UpdateAquaticPlantRotationKick(Actor *actor) {
    switch (S16_AT(actor, 0x78)) {
    case 1:
        S16_AT(P0((u8 *)actor), 0xC) = U16_AT(P0((u8 *)actor), 0xC) + U16_AT(P0((u8 *)actor), 0x14);
        S16_AT(P0((u8 *)actor), 0x14) -= 8;
        if (S16_AT(P0((u8 *)actor), 0x14) < -0x20) {
            S16_AT(actor, 0x78) = 0;
            S16_AT(P0((u8 *)actor), 0xC) = 0;
        }
        break;
    case 2:
        S16_AT(P0((u8 *)actor), 0xC) = U16_AT(P0((u8 *)actor), 0xC) - U16_AT(P0((u8 *)actor), 0x14);
        S16_AT(P0((u8 *)actor), 0x14) -= 8;
        if (S16_AT(P0((u8 *)actor), 0x14) < -0x20) {
            S16_AT(actor, 0x78) = 0;
            S16_AT(P0((u8 *)actor), 0xC) = 0;
        }
        break;
    }
    if (actor->hitAngle != 0) {
        S16_AT(actor, 0x78) = 0;
        S16_AT(P0((u8 *)actor), 0xC) = 0;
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
s32 f_ClassifyAquaticPlantContact(Actor *actor) {
    if (actor->onGround != 0) {
        if (S16_AT(actor, 0x78) == 0) {
            if (actor->speed > 0) {
                S16_AT(actor, 0x78) = 1;
                S16_AT(actor->parts[0], 0x14) = 0x20;
            } else if (actor->speed < 0) {
                S16_AT(actor, 0x78) = 2;
                S16_AT(actor->parts[0], 0x14) = 0x20;
            }
        }
        if (actor->unk68 == 0) {
            return 1;
        }
        return 2;
    }
    return 0;
}

/* Scales the plant's horizontal and vertical collision bounds from the child model's current X/Y scale and
 * variant dimensions. */
void f_UpdateAquaticPlantCollisionBounds(Actor *actor) {
    s32 k1, k2, t;

    if (actor->subtype == 5) {
        k1 = 0x76;
        k2 = 0xF5;
    } else {
        k1 = 0x80;
        k2 = 0x113;
    }
    t = (k1 * U16_AT(actor->parts[0], 0x38)) >> 12;
    actor->radius = t;
    actor->width = t << 1;
    t = (k2 * U16_AT(actor->parts[0], 0x3A)) >> 12;
    actor->heightOffset = t;
    actor->height = t << 1;
}

#define PP(p) (*(u8 **)((u8 *)(p) + 0xC0))
extern s16 D_8014A6E4[];
extern s16 D_8014A6F4[][2];
static inline s32 swing_hit(Actor *actor) {
    if (actor->hitAngle != 0) {
        actor->step = 4;
        if (f_TestWrappedAngleSide(actor->contactSide << 4, actor->rotY, 0)) {
            actor->speed = 0x100;
        } else {
            actor->speed = -0x100;
        }
        actor->hitAngle = 0;
        return 1;
    }
    return 0;
}
/* Updates a one-segment grab swing. It animates idle rotation, tracks Tomba's rotation and swinging speed
 * while attached, then applies direction-dependent release velocity and damped settling. */
void f_UpdateSingleSegmentSwingMotion(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s16 ang;
    s16 vel;

    /* Something reset it: back to its place, straight down. */
    if (actor->unk62 != 0) {
        actor->unk62 = 0;
        actor->y = D_8014A6E4[actor->subtype];
        actor->step = 0;
        S16_AT(PP((u8 *)actor), 0xC) = 0;
        actor->speed = 0;
    }
    switch (actor->step) {
    case 0:
        actor->timer2 = 0;
        actor->step = 1;
    case 1: /* nobody on it: sways a little */
        if (actor->onGround == 0) {
            if (swing_hit(actor)) {
                break;
            }
            if (actor->animation != 0) {
                actor->animation--;
                break;
            }
            S16_AT(PP((u8 *)actor), 0xC) = (u32)rcos(actor->timer2) >> 5;
            actor->timer2 += 0x44 + (rand() >> 8);
            break;
        }
        actor->step = 2;
    case 2: /* Tomba hangs from it: follows his swing */
        if (actor->onGround == 0) {
            actor->step = 3;
            break;
        }
        if (tomba->facing != 0) {
            S16_AT(PP((u8 *)actor), 0xC) = -tomba->rotZ;
        } else {
            S16_AT(PP((u8 *)actor), 0xC) = tomba->rotZ;
        }
        /* A strong swing moves it up or down, between its two ends. */
        if (tomba->supportMotionLevel >= 3) {
            if (tomba->facing != 0) {
                actor->y -= (tomba->supportMotionLevel - 2) * 6;
            } else {
                actor->y += (tomba->supportMotionLevel - 2) * 6;
            }
            if (actor->y < D_8014A6F4[actor->subtype][1]) {
                actor->y = D_8014A6F4[actor->subtype][1];
            }
            if (D_8014A6F4[actor->subtype][0] < actor->y) {
                actor->y = D_8014A6F4[actor->subtype][0];
            }
        }
        break;
    case 3: /* he let go: the harder he swung, the faster it goes on */
        switch (tomba->supportMotionLevel) {
        case 0:
            actor->speed = 0x20;
            break;
        case 1:
            actor->speed = 0x30;
            break;
        case 2:
            actor->speed = 0x40;
            break;
        default:
            actor->speed = 0x80;
            break;
        }
        if (tomba->facing != 0) {
            actor->speed = -actor->speed;
        }
        actor->step = 4;
    case 4: /* swings by itself until it is still */
        if (actor->onGround != 0) {
            actor->step = 1;
            break;
        }
        if (swing_hit(actor)) {
            break;
        }
        vel = actor->speed;
        ang = S16_AT(PP((u8 *)actor), 0xC);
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
            actor->step = 0;
        }
        actor->speed = vel;
        S16_AT(PP((u8 *)actor), 0xC) = ang;
        break;
    }
}

/* Lifecycle callback for the one-segment grab swing. It allocates the segment model, initializes the variant
 * height, updates swing motion while in range, and resets or cleans up outside the supported scene state. */
void f_HandleSingleSegmentSwingActor(Actor *actor)
{
    s16 v;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x14) != 0) {
            break;
        }
        actor->zone = 0x22;
        actor->radius = 0x1E;
        actor->width = 0x3C;
        actor->heightOffset = 0x32;
        actor->state = 1;
        actor->flags = 1;
        actor->onGround = 0;
        actor->animation = 0;
        actor->height = 0x64;
        f_ResolveActorAreaPlanePosition(actor);
        actor->timer2 = 0;
        v = D_8014A6E4[actor->subtype];
        actor->unk60 = -0xC8;
        actor->y = v;
        break;
    case 1:
        f_UpdateSingleSegmentSwingMotion(actor);
        if (g_Tomba_zone < 0x1C) {
            actor->unk62 = 1;
            break;
        }
        if (g_Tomba_zone == 0x22) {
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
        } else if (f_TestAndQueueActorForRenderWithYOffset(actor, actor->unk60) == 0) {
            actor->unk62 = 1;
            break;
        }
        f_ResolveActorAreaPlanePosition(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
void f_HandleA00TwoPartReactiveSceneryActor(Actor *actor)
{
    s32 i;
    s32 d;
    s16 t0;
    s16 t1;
    s16 v;
    u8 *q;

    switch (actor->state) {
    case 0: /* two parts, the second fixed to the end of the first (a flexible plank) */
        actor->partFrame = 2;
        if (g_FreeModelPartCount < 2) {
            actor->state = 3;
            break;
        }
        actor->width = 0x8C;
        actor->radius = 0x8C;
        actor->heightOffset = 0xA;
        actor->partCount = 2;
        actor->state = 1;
        actor->flags = 1;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->height = 0x46;
        for (i = 0; i < 2; i++) {
            q = f_AllocateActorModelPart();
            PARTS_013d((u8 *)actor)[i] = q;
            S16_AT(q, 6) = i - 1;
            if (i == 0) {
                S16_AT(PARTS_013d((u8 *)actor)[0], 0) = 0;
            } else {
                S16_AT(PARTS_013d((u8 *)actor)[i], 0) = -0x8C;
            }
            S16_AT(PARTS_013d((u8 *)actor)[i], 2) = 0;
            S16_AT(PARTS_013d((u8 *)actor)[i], 4) = 0;
            S32_AT(PARTS_013d((u8 *)actor)[i], 8) = 0;
            S32_AT(PARTS_013d((u8 *)actor)[i], 0xC) = 0;
            f_SetActorPartModel(PARTS_013d((u8 *)actor)[i], 0xC, i);
        }
        break;
    case 1:
        /* onGround: 1 Tomba is on the first part, 2 on the second. t0, t1 = how much each one bends. */
        switch (actor->onGround) {
        case 0:
        default:
            t0 = 0;
            t1 = t0;
            break;
        case 1:
            d = f_ApproximateVectorLength2D(g_TombaX - S32_AT(PARTS_013d((u8 *)actor)[0], 0x2C), g_TombaZ - S32_AT(PARTS_013d((u8 *)actor)[0], 0x34));
            /* The further from the root, the more. */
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
        v = S16_AT(PARTS_013d((u8 *)actor)[0], 0xC);
        /* Ease the first part to its angle, 5 a frame. */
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
            S16_AT(PARTS_013d((u8 *)actor)[0], 0xC) = v;
        }
        v = S16_AT(PARTS_013d((u8 *)actor)[1], 0xC);
        /* The second one, 10 a frame. */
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
            S16_AT(PARTS_013d((u8 *)actor)[1], 0xC) = v;
        }
        if (g_Tomba_zone < 0x16) {
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Draws the net bridge as repeated 0x78-unit textured strip segments plus a final partial segment from the
 * controller's screen-space endpoints. */
void f_DrawNetBridgeStrip(Actor *actor, s16 len)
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

    ww = actor->unk6C;
    step = 0x78;
    p.code = 0x2D;
    n = len / step;
    r = len % step;
    p.tpage = actor->unk60;
    p.clut = actor->unk62;
    t0 = actor->unk64;
    t1 = actor->unk66;
    t2 = actor->unk68;
    t3 = actor->unk6A;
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
void f_DrawNetBridgeSupportStrips(Actor *actor) {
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
        f_DrawActorModelByRenderMode(actor);
    } else {
        f_DrawActorModelByRenderMode(actor);
    }
skip:
    for (i = 0; i < 4; i++) {
        p = g_ScratchVectorA;
        r = g_ScratchVectorB;
        m = &g_ScratchMatrix0_WMtx;
        if (i == 0) {
            q = PTI((u8 *)actor, 0);
            p[0] = *(u16 *)(q + 0x2C) - 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x76C;
            r[2] = 0x1130;
            p[2] = z;
        } else if (i == 1) {
            q = PTI((u8 *)actor, 0);
            p[0] = *(u16 *)(q + 0x2C) + 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x76C;
            r[2] = 0x1130;
            p[2] = z;
        } else if (i == 2) {
            q = PTI((u8 *)actor, actor->partFrame);
            p[0] = *(u16 *)(q + 0x2C) - 0xEB;
            p[1] = *(u16 *)(q + 0x30);
            z = *(u16 *)(q + 0x34);
            r[1] = -0x8CA;
            r[2] = 0x16AC;
            p[2] = z;
        } else if (i == 3) {
            q = PTI((u8 *)actor, actor->partFrame);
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
        f_DrawNetBridgeStrip(actor, len);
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
        S16_AT(a, 0x40) = 0x3C;
        e = g_CameraState_u8Array;
        a[6]++;
        e[0x64] = 0xA;
        S16_AT(e, 0x3A) = U16_AT(a, 0x2E);
        S16_AT(e, 0x3E) = U16_AT(a, 0x32);
        S16_AT(e, 0x42) = U16_AT(a, 0x36) + 0x12C;
        break;
    case 1:
        S16_AT(a, 0x40)--;
        if (S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x5A;
            a[6]++;
        }
        break;
    case 2:
        S16_AT(a, 0x40)--;
        if (S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x3C;
            a[6]++;
        }
        S32_AT(a, 0x30) -= 0x9D555;
        D_800E8046 = U16_AT(a, 0x32);
        break;
    case 3:
        S16_AT(a, 0x40)--;
        if (S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        S32_AT(a, 0x30) -= 0xEC000;
        S32_AT(a, 0x34) -= 0x48000;
        S16_AT(a, 0x54) = (U16_AT(a, 0x54) + 4) & 0xFFF;
        D_800E8046 = U16_AT(a, 0x32);
        for (i = 0; i < a[8]; i++) {
            q = BPARTS(a)[i];
            if (S16_AT(q, 8) != 0) {
                if (S16_AT(q, 8) < 0x801) {
                    S16_AT(q, 8) = (U16_AT(q, 8) - 2) & 0xFFE;
                } else {
                    S16_AT(q, 8) = (U16_AT(q, 8) + 2) & 0xFFE;
                }
            }
        }
        break;
    case 4:
        q = BPARTS(a)[0];
        S16_AT(q, 8) += U16_AT(a, 0x54);
        S16_AT(BPARTS(a)[0], 8) &= 0xFFF;
        S16_AT(a, 0x2E) = 0x3845;
        S16_AT(a, 0x32) = -0x794;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x36) = 0x1176;
        for (j = 0; j < a[8]; j++) {
            S16_AT(BPARTS(a)[j], 8) = D_8014A76C[j];
        }
        S16_AT(a, 0x4A) = 0x18;
        S16_AT(a, 0x50) = -4;
        a[6]++;
    case 5:
    case 6:
        S16_AT(a, 0x32) += U16_AT(a, 0x4A);
        S16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) < -0x17) {
            S16_AT(a, 0x4A) = 0x18;
            a[6]++;
            S16_AT(a, 0x50) -= 4;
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
    Tomba *tomba;

    if (D_1F80027A != 0) {
        return;
    }
    tomba = g_Tomba;
    switch (a[6]) {
    case 0:
        if (a[0x29] == 1) {
            if (tomba->speed != 0) {
                S16_AT(a, 0x4A) = 0x10;
                a[6] = 1;
                S16_AT(a, 0x50) = -4;
            } else if (tomba->airState == 1) {
                a[6] = 3;
                S16_AT(a, 0x4A) = 0x18;
                S16_AT(a, 0x50) = -4;
            }
        } else if (a[0x29] == 2) {
            a[6] = 3;
            S16_AT(a, 0x4A) = 0x18;
            S16_AT(a, 0x50) = -4;
        }
        break;
    case 1:
        S16_AT(a, 0x32) += U16_AT(a, 0x4A);
        S16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) < -0xF) {
            a[6]++;
            S16_AT(a, 0x50) *= -1;
        }
        break;
    case 2:
        S16_AT(a, 0x32) += U16_AT(a, 0x4A);
        S16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x10) {
            a[6] = 0;
        }
        break;
    case 3:
        S16_AT(a, 0x32) += U16_AT(a, 0x4A);
        S16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) < -0x17) {
            a[6]++;
            S16_AT(a, 0x50) *= -1;
        }
        break;
    case 4:
        S16_AT(a, 0x32) += U16_AT(a, 0x4A);
        S16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x18) {
            a[6] = 1;
            S16_AT(a, 0x4A) = 0x10;
            S16_AT(a, 0x50) = -4;
        }
        break;
    }
    a[0x29] = 0;
}

/* Finds the bridge segment under Tomba, projects Tomba onto its slope, clears downward velocity, and records
 * contact direction on both actors. */
void f_ResolveTombaOnNetBridge(Tomba *tomba, Actor *actor)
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

    if (tomba->airState & 1) {
        return;
    }
    if ((u32)(tomba->zone - 0x10) >= 3) {
        return;
    }
    pos = tomba->z;
    if (pos < 0x1130) {
        if (pos < 0x10CC) {
            return;
        }
        d = -0x82C;
        if (AS_S16(tomba->appearanceFlags) < 0) {
            d = -0x7E6;
        }
        if (tomba->y < d) {
            return;
        }
        tomba->y = d;
        tomba->velY = 0;
        tomba->onGround = 1;
        return;
    }
    if (pos < S32_AT(PARTS((u8 *)actor)[1], 0x34)) {
        r = 0;
    } else if (pos >= S32_AT(PARTS((u8 *)actor)[actor->partFrame - 1], 0x34) && pos < 0x1644) {
        r = actor->partFrame - 1;
    } else {
        for (i = 1, r = -1; i < actor->partFrame - 1; i++) {
            if (tomba->z >= S32_AT(PARTS((u8 *)actor)[i], 0x34) && tomba->z < S32_AT(PARTS((u8 *)actor)[i + 1], 0x34)) {
                r = i;
                break;
            }
        }
    }
    idx = r;
    if (idx < 0) {
        return;
    }
    e = PARTS((u8 *)actor)[idx] + 0x18;
    m = S16_AT(e, 0xA) * (tomba->z - S32_AT(e, 0x1C));
    st = tomba->airState;
    h = AS_U16(tomba->heightOffset);
    d = tomba->y + tomba->heightOffset - (S32_AT(e, 0x18) + (m >> 12));
    if (st == 2) {
        if (d >= 0) {
            tomba->y = U16_AT(e, 0x18) - h;
            tomba->onGround = 1;
            tomba->velY = 0;
            POS_Y(tomba) += m << 4;
            actor->onGround = st;
        }
    } else if (d < 0) {
        if (tomba->state == 1 || tomba->state == 4) {
            if (tomba->subState < 2) {
                tomba->y = U16_AT(e, 0x18) - h;
                POS_Y(tomba) += m << 4;
                tomba->onGround = 1;
                tomba->velY = 0;
                actor->onGround = 1;
            }
        }
    } else {
        tomba->y = U16_AT(e, 0x18) - h;
        POS_Y(tomba) += m << 4;
        tomba->onGround = 1;
        tomba->velY = 0;
        actor->onGround = 1;
    }

    if (tomba->z < 0x15F4) {
        return;
    }
    if (tomba->airState & 1) {
        return;
    }
    d = -0x924;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        d = -0x8FC;
    }
    if (tomba->y < d) {
        return;
    }
    tomba->y = d;
    tomba->onGround = 1;
    tomba->velY = 0;
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } NetBridge;
#define PART(b, i) (((NetBridge *)(b))->parts[i])
/* net bridge segment under the actor, inlined */
static inline s32 inl_80134C5C(Actor *actor, Actor *other)
{
    s32 z = actor->z;
    s32 i;
    s32 r;
    s32 k;

    if (z < 0x1130) {
        return -1;
    }
    r = 0;
    if (z >= S32_AT(PART((u8 *)other, 1), 0x34)) {
        k = other->partFrame - 1;
        if (z >= S32_AT(PART((u8 *)other, k), 0x34) && z < 0x1644) {
            r = k;
        } else {
            i = 1;
            r = -1;
            for (; i < other->partFrame - 1; i++) {
                if (actor->z >= S32_AT(PART((u8 *)other, i), 0x34) && actor->z < S32_AT(PART((u8 *)other, i + 1), 0x34)) {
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
void f_CheckNetBridgeImpact(Actor *actor, Actor *other)
{
    s16 idx;
    u8 *m;

    idx = inl_80134C5C(actor, other);
    if (idx >= 0) {
        m = PART((u8 *)other, idx) + 0x18;
        if (actor->y - (S32_AT(m, 0x18) + ((S16_AT(m, 0xA) * (actor->z - S32_AT(m, 0x1C))) >> 12)) >= 0) {
            actor->hitAngle = 2;
            other->onGround = 2;
            f_SpawnImpactTransientEffect(2, POS(actor), actor->behaviour, (u8 *)&actor->unk68);
            g_ActorLoopCount = 0;
        }
    }
}

static inline s32 FindNetBridgeSegment(Actor *actor, Actor *other)
{
    s32 r;
    s32 i;
    s32 pos;

    pos = actor->z;
    if (pos < 0x1130) {
        return -1;
    }
    if (pos < S32_AT(PARTS((u8 *)other)[1], 0x34)) {
        r = 0;
    } else if (pos >= S32_AT(PARTS((u8 *)other)[other->partFrame - 1], 0x34) && pos < 0x1644) {
        r = other->partFrame - 1;
    } else {
        for (i = 1, r = -1; i < other->partFrame - 1; i++) {
            if (actor->z >= S32_AT(PARTS((u8 *)other)[i], 0x34) && actor->z < S32_AT(PARTS((u8 *)other)[i + 1], 0x34)) {
                r = i;
                break;
            }
        }
    }
    return r;
}
/* Projects a generic moving actor onto the active bridge segment, sets its floor-contact flag, and adjusts
 * velocity for the segment slope. */
void f_ResolveActorOnNetBridge(Actor *actor, Actor *other)
{
    s16 idx;
    s32 d;
    s32 m;
    s16 off;
    u16 h86;
    u16 h84;
    u8 *e;

    idx = FindNetBridgeSegment(actor, other);
    if (idx < 0) {
        return;
    }
    off = 0;
    if (actor->variant == 3) {
        off = actor->unk7E;
    }
    e = PARTS((u8 *)other)[idx] + 0x18;
    m = S16_AT(e, 0xA) * (actor->z - S32_AT(e, 0x1C));
    d = actor->y + off + (actor->height - actor->heightOffset) - (S32_AT(e, 0x18) + (m >> 12));
    h86 = actor->height;
    h84 = actor->heightOffset;
    if (d < 0) {
        return;
    }
    {
        s32 y = U16_AT(e, 0x18);

        actor->onGround = 1;
        actor->y = y - (h86 - h84) - off;
    }
    POS_Y(actor) += m << 4;
    if (actor->variant == 7) {
        if (actor->velY < 0) {
            return;
        }
    }
    actor->velY = -(S16_AT(e, 0xA) >> 4);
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
    Tomba *tomba = g_Tomba;
    s32 i;
    s32 j;
    s32 sub;
    s32 t;
    void *pp;
    NbChild *c;

    switch (st) {
    case 0: /* ten parts, each hanging from the one before */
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
        /* D_800BF9DD is the step of the net bridge story; from 0xF on the bridge has fallen. */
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
                /* The fish on it, two of one kind and three of the other. */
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
        case 1: /* standing, until it collapses */
            f_AnimateNetBridgeCollapse(a);
            if (a->b[6] == 0 && (u8)(tomba->zone - 0xE) >= 5) {
                f_TestAndQueueActorForRenderWithXYZOffset(a, 0, -0x190, 0x258);
            } else {
                a->b[1] = st;
                f_QueueClass4ActorForRender(a);
            }
            if (a->b[1] == 0) {
                break;
            }
            goto tail;
        case 2: /* fallen */
            t = tomba->zone;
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
static inline void RopeSync(Actor *actor)
{
    u8 *p = actor->linked;

    actor->y = actor->unk60 + ((rsin(actor->velX) * actor->velY) >> 12);
    S16_AT(p, 0x4E) = actor->x;
    S16_AT(p, 0x50) = actor->y + 0x3C;
    S16_AT(p, 0x52) = actor->z;
}
static inline void RopeBob(Actor *actor)
{
    switch (actor->subtype) {
    case 0:
    case 1:
    case 2:
        if (actor->velY > 0) {
            actor->velX += 0x88;
            actor->velY--;
            if (actor->velY <= 0) {
                actor->linked->timer = 0;
                actor->velY = 0;
            }
        } else {
            actor->velY = 0;
        }
        RopeSync(actor);
        break;
    }
}
static inline void RopeSetAngles(Actor *actor, s16 x)
{
    s32 y = -(x * 3) >> 1;

    switch (actor->subtype) {
    case 0:
    case 1:
        S16_AT(PT((u8 *)actor, 0), 0xC) = x;
        S16_AT(PT((u8 *)actor, 1), 0xC) = x;
        S16_AT(PT((u8 *)actor, 2), 0xC) = y;
        S16_AT(PT((u8 *)actor, 3), 0xC) = y;
        break;
    }
}
static inline void RopeFollow(Actor *actor, Tomba *tomba)
{
    switch (actor->subtype) {
    case 0:
    case 1:
        if (tomba->facing != 0) {
            RopeSetAngles(actor, -tomba->rotZ);
        } else {
            RopeSetAngles(actor, tomba->rotZ);
        }
        break;
    }
}
/* Runs the four-segment rope swing interaction state machine: idle bob, attach transition, Tomba-driven swing
 * translation and segment rotation, release impulse, and damped return to rest. */
void f_UpdateRopeSwingInteraction(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s16 *lim;
    s16 ang;
    s16 d;

    switch (actor->step) {
    case 0: /* still */
        if (actor->onGround != 0) {
            goto grab;
        }
        if (actor->velY == 0) {
            actor->step = 1;
        }
        RopeBob(actor);
        break;
    case 1: /* a light sway from time to time */
        if (actor->onGround != 0) {
            goto grab;
        }
        if (actor->hitAngle != 0) {
            actor->hitAngle = 0;
        } else {
            AS_U16(actor->velX) += 0x33;
            actor->velY = (u32)rcos(actor->timer2) >> 7;
            actor->timer2 = AS_U16(actor->timer2) + 0x22 + (rand() >> 9);
        }
        RopeSync(actor);
        break;
    case 2: /* Tomba takes hold: jerk */
    grab:
        S16_AT(PTR_AT(actor, 0x10), 0x40) = 1;
        actor->velX = 0x200;
        actor->velY = 0x32;
        f_PlaySoundEffect(0x92, 4, 0);
        actor->timer2 = 0;
        actor->step = 3;
    case 3: /* he hangs; a strong swing moves the rope along its rail */
        RopeBob(actor);
        if (actor->onGround == 0) {
            actor->step = 7;
            break;
        }
        actor->speed = AS_U16(tomba->speed);
        RopeFollow(actor, tomba);
        if (tomba->supportMotionLevel >= 3) {
            actor->step = 4;
        }
        break;
    case 4:
        S16_AT(PTR_AT(actor, 0x10), 0x40) = 2;
        actor->unk62 = AS_U16(tomba->rotZ);
        actor->step = 5;
    case 5: /* moving, kept inside its box */
        actor->unk62 = AS_U16(tomba->rotZ);
        if (actor->onGround == 0) {
            actor->step = 7;
            break;
        }
        actor->speed = AS_U16(tomba->speed);
        lim = D_8014A7B8[actor->subtype];
        /* He swings the way it can go: forward, else back. */
        if ((tomba->facing != 0 && actor->subtype == 1) || (tomba->facing == 0 && actor->subtype == 0)) {
            actor->x = AS_U16(actor->x) + ((rcos(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12);
            S16_AT(actor, 0x36) = U16_AT(actor, 0x36) + ((rsin(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12);
            actor->velX = AS_U16(tomba->rotZ);
        } else {
            actor->x = AS_U16(actor->x) - ((rcos(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12);
            S16_AT(actor, 0x36) = U16_AT(actor, 0x36) - ((rsin(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12);
            actor->velX = -AS_U16(tomba->rotZ);
        }
        {
            s16 x = actor->x;
            u16 v = lim[0];

            if (x < (s16)v) {
                actor->x = v;
            } else {
                v = lim[1];
                if ((s16)v < x) {
                    actor->x = v;
                }
            }
        }
        {
            s16 x = S16_AT(actor, 0x36);
            u16 v = lim[2];

            if (x < (s16)v) {
                S16_AT(actor, 0x36) = v;
            } else {
                u16 w = lim[3];

                if ((s16)w < x) {
                    S16_AT(actor, 0x36) = w;
                }
            }
        }
        if (tomba->supportMotionLevel < 3) {
            S16_AT(PTR_AT(actor, 0x10), 0x40) = 1;
            actor->step = 3;
        }
        RopeFollow(actor, tomba);
        actor->velY = 0x32;
        RopeSync(actor);
        actor->timer2--;
        if (actor->timer2 < 0) {
            actor->timer2 = 0xA;
            f_PlaySoundEffect(0x97, 0, 0);
        }
        break;
    case 7: /* he let go: swing out */
        actor->step = 8;
        if (tomba->facing != 0) {
            actor->speed = -AS_U16(actor->speed);
        }
    case 8:
        RopeBob(actor);
        if (actor->onGround != 0) {
            actor->step = 2;
            break;
        }
        ang = U16_AT(PT((u8 *)actor, 0), 0xC);
        d = actor->speed;
        ang &= 0xFFF;
        /* The speed falls by 10 a frame, and gravity pulls it back to the middle. */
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
                /* Slow and near the middle: stop. */
                if (abs(d) < 0x8C) {
                    ang = 0;
                    d = 0;
                    actor->step = 0;
                }
            } else {
                if (d >= -0x95) {
                    d -= 0x1E;
                }
            }
        }
        actor->speed = d;
        RopeSetAngles(actor, ang);
        break;
    }
}

typedef struct { s16 a, b, c, d; } RopeRow;
extern RopeRow D_8014A780[];
extern s16 D_8014A7A0[][4];
extern s16 D_1F8000DA;
extern u16 g_Tomba_state;
static inline void RopeInitParts(Actor *actor)
{
    s32 i;
    u8 *q;
    RopeRow *r;

    switch (actor->subtype) {
    case 0:
    case 1:
        if (g_FreeModelPartCount < 4) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 4;
        actor->partCount = 4;
        r = D_8014A780;
        for (i = 0; i < actor->partFrame; i++) {
            q = f_AllocateActorModelPart();
            PT((u8 *)actor, i) = q;
            S16_AT(q, 6) = -1;
            S16_AT(PT((u8 *)actor, i), 0) = r->a;
            S16_AT(PT((u8 *)actor, i), 2) = r->b;
            S16_AT(PT((u8 *)actor, i), 4) = r->c;
            S32_AT(PT((u8 *)actor, i), 8) = 0;
            S32_AT(PT((u8 *)actor, i), 0xC) = 0;
            f_SetActorPartModel(PT((u8 *)actor, i), 0xC, r->d);
            r++;
        }
        break;
    }
}
/* Lifecycle callback for a rope swing child owned by the curved support controller. It allocates four segment
 * records for the first two variants, selects table-driven placement and bounds, and delegates active
 * interaction to f_UpdateRopeSwingInteraction. */
void f_HandleRopeSwingActor(Actor *actor)
{
    s32 k;

    switch (actor->state) {
    case 0:
        RopeInitParts(actor);
        actor->state = 1;
        actor->flags = 1;
        actor->radius = 0x1E;
        actor->width = 0x3C;
        actor->heightOffset = 0x32;
        actor->height = 0x64;
        actor->subState = 0;
        actor->step = 0;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->onGround = 0;
        actor->x = D_8014A7A0[actor->subtype][0];
        actor->y = D_8014A7A0[actor->subtype][1];
        actor->z = D_8014A7A0[actor->subtype][2];
        actor->rotX = 0;
        actor->rotY = D_8014A7A0[actor->subtype][3];
        actor->rotZ = 0;
        if (actor->subtype == 0 && g_TombaX > actor->x) {
            actor->x = D_8014A7B8[0][1];
        }
        actor->velX = 0x200;
        actor->velY = 0;
        actor->unk60 = actor->y;
        actor->velY = 0x32;
        f_UpdateRopeSwingInteraction(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        k = 0;
        if (actor->subtype == 0 && g_Tomba_state == 0x302) {
            k = g_TombaX < D_8014A7B8[0][1];
        }
        if (g_Tomba_zone == 0x1C || g_Tomba_zone == 0x26) {
            k = 1;
        }
        if (k != 0) {
            actor->x = D_8014A7A0[actor->subtype][0];
            actor->y = D_8014A7A0[actor->subtype][1];
            actor->z = D_8014A7A0[actor->subtype][2];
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
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        f_UpdateRopeSwingInteraction(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Spawns a rope swing child, links it to the curved support controller, installs f_HandleRopeSwingActor, and
 * records the table variant. */
u8 *f_SpawnRopeSwingActor(Actor *actor, u8 b) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_HandleRopeSwingActor;
    S32_AT(p, 0x10) = actor;
    p[0x2] = 7;
    p[0x3] = b;
    return p;
}

static inline s32 pend_flag(void) {
    if (g_TombaZone < 0x18 || g_InsideWeaponlessInterior == 1) {
        return 1;
    }
    return 0;
}
/* Lifecycle callback for a one-part pendulum platform. It integrates bounded angular velocity, moves the
 * platform along a 0x340-radius sine arc, carries Tomba on contact, and manages movement sound. */
void f_HandleA00PendulumPlatformActor(Actor *actor)
{
    s16 ang;
    s16 sp;
    s16 z0;

    switch (actor->state) {
    case 0: /* remember the middle of the swing */
        if (f_InitializeSinglePartActorModel(actor, 0xC, 6) != 0) {
            return;
        }
        actor->radius = 0x240;
        actor->onGround = 0;
        actor->width = 0x480;
        actor->flags |= 1;
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveActorTerrainSurfaceOrientation(actor);
        actor->rotY = g_GroundYaw;
        actor->unk90 = actor->x;
        actor->unk92 = actor->y;
        actor->unk94 = actor->z;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->unk62 = 0;
        actor->state = 1;
        actor->subState = 0;
        S32_AT(actor, 0x68) = 0;
    case 1:
        switch (actor->subState) {
        case 0:
        case 1: /* start at one end */
            if (pend_flag()) {
                return;
            }
            actor->speed = 0;
            actor->timer = 0;
            actor->unk64 = actor->speed;
            S16_AT(actor->parts[0], 0xC) = 0x100;
            actor->subState = 2;
        case 2: /* swinging: speed, then angle, then the place on the arc */
            if (g_UsingItem == 0) {
                ang = actor->speed;
                sp = S16_AT(actor->parts[0], 0xC);
                /* It loses some speed. */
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
                /* Tomba's weight pushes it; otherwise it falls back to the middle. */
                if (actor->onGround == 1) {
                    actor->timer = 0;
                    ang += actor->unk60 >> 2;
                } else {
                    ang -= sp / 8;
                }
                sp += ang >> 8;
                /* At either end it turns back with a quarter of its speed. */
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
                z0 = actor->z;
                actor->z = actor->unk94 + ((rsin(sp) * 0x340) >> 12);
                /* Take Tomba along. */
                if (actor->onGround == 1) {
                    Tomba *tomba = g_Tomba;
                    tomba->z += actor->z - z0;
                }
                S16_AT(actor->parts[0], 0xC) = sp;
                actor->speed = ang;
                actor->onGround = 0;
            }
            if (pend_flag()) {
                actor->subState = 1;
            } else {
                if (g_Tomba_zone == 0x1F) {
                    f_MarkAndQueueActorForRenderByClass(actor);
                } else if (g_Tomba_zone != 0x22) {
                    f_TestAndQueueActorForRender(actor);
                }
                if (actor->active != 0) {
                    f_UpdateActorUnscaledModelTransforms(actor);
                    /* The creaking stops while it is slow. */
                    if (g_UsingItem == 0) {
                        if (abs(ang) < 0x100) {
                            f_StopSoundEffectHandle(S32_AT(actor, 0x68));
                            S32_AT(actor, 0x68) = 0;
                        } else if (abs(actor->unk64) < 0x100) {
                            f_StopSoundEffectHandle(S32_AT(actor, 0x68));
                            S32_AT(actor, 0x68) = f_PlaySoundEffect(0x81, 0, 0);
                        }
                    }
                }
            }
            actor->unk64 = ang;
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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

    ww = S16_AT(a, 0x6C);
    step = 0x78;
    p.code = 0x2D;
    n = (s16)len / step;
    r = (s16)len % step;
    p.tpage = U16_AT(a, 0x60);
    p.clut = U16_AT(a, 0x62);
    t0 = U16_AT(a, 0x64);
    t1 = U16_AT(a, 0x66);
    t2 = U16_AT(a, 0x68);
    t3 = U16_AT(a, 0x6A);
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

/* Mechanism draw callback. It transforms the fourth child record's position into scratch space and calls
 * f_DrawWindItUpCableStrip with the controller's current cable length. */
void f_DrawWindItUpMechanismCable(u8 *a) {
    u8 *c;
    u8 *s;
    f_DrawActorModelByRenderMode();
    g_ScratchVectorA[0] = U16_AT(PTR_AT(a, 0xC8), 0x2C);
    g_ScratchVectorA[1] = U16_AT(PTR_AT(a, 0xC8), 0x30);
    g_ScratchVectorA[2] = U16_AT(PTR_AT(a, 0xC8), 0x34) + 0x2E;
    ApplyMatrix(g_Camera_u8Array + 0x28, g_ScratchVectorA, g_ScratchMatrix0 + 0x14);
    s = g_ScratchMatrix0;
    c = g_Camera_u8Array;
    S32_AT(s, 0x14) += S32_AT(c, 0x3C);
    S32_AT(s, 0x18) += S32_AT(c, 0x40);
    S32_AT(s, 0x1C) += S32_AT(c, 0x44);
    SetRotMatrix(g_Camera_u8Array + 0x28);
    SetTransMatrix(g_ScratchMatrix0);
    f_DrawWindItUpCableStrip(a, S16_AT(a, 0xBA));
}

/* Advances the Wind It Up mechanism's bridge-linked visual sequence. It initializes the cog model, captures
 * the shared actor at Net Bridge stage 0x0D, mirrors its animation into two child records, and finishes with
 * sound 0x8E at stage 0x0F. */
void f_UpdateWindItUpBridgeSequence(Actor *actor)
{
    u8 *w;

    switch (actor->step) {
    case 0:
        f_PlaySoundEffect(0x1A, 0x1B, 0);
        f_SetActorPartModel(actor->parts[0], 0xC, 0xB);
        actor->step++;
        break;
    case 1:
        if (D_800BF9DD == 0xD) {
            w = g_SceneState_u8Array;
            AS_S32(actor->linked) = S32_AT(w, 0x58);
            S32_AT(w, 0x58) = 0;
            actor->step++;
        }
        break;
    case 2:
        if (actor->linked != 0) {
            S16_AT(actor->parts[1], 8) = (U16_AT(actor->linked->sequence, 2) << 9) & 0xFFF;
            S16_AT(actor->parts[2], 8) = U16_AT(actor->parts[1], 8);
        }
        if (D_800BF9DD == 0xF) {
            f_PlaySoundEffect(0x8E, 0, 0xA);
            actor->step++;
        }
        break;
    case 3:
        actor->subState = 0;
        actor->step = 0;
        S16_AT(actor->parts[3], 8) = 0;
        break;
    }
}

#define BPART(a, i) (*(u8 **)((u8 *)(a) + (i) * 4 + 0xC0))
typedef struct { s32 x, y, z; } BV3W;
typedef struct { s16 a, b, c, d, e; } BRow5;
extern BRow5 D_8014A7E4[];
extern u8 g_PresentationBusyFlags;
/* Lifecycle callback for the Wind It Up cog mechanism. In the Tiny Tomba path it plays Tomba scripted
 * animations 0xCF and 2, spawns the Star-shaped Cog actor through item ID 0x24, and sets g_RemovedCogs bit 0.
 * Otherwise it waits for Net Bridge stage 0x0C before running the linked bridge visual sequence. */
void f_HandleWindItUpCogMechanism(Actor *actor) {
    s32 i, k;
    s16 e;
    BRow5 *r;
    u8 *pa;
    u8 *q;
    u8 *g;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        /* The four parts of the machine. */
        if (g_FreeModelPartCount < 4) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 4;
        actor->partCount = 4;
        actor->renderKind = 3;
        i = 0;
        actor->renderMode = 0;
        actor->state++;
        if (actor->partFrame != 0) {
            r = D_8014A7E4;
            pa = actor;
        loop:
                q = f_AllocateActorModelPart();
                *(u8 **)(pa + 0xC0) = q;
                S16_AT(q, 6) = r->a;
                S16_AT(*(u8 **)(pa + 0xC0), 0) = r->b;
                S16_AT(*(u8 **)(pa + 0xC0), 2) = r->c;
                S16_AT(*(u8 **)(pa + 0xC0), 4) = r->d;
                S32_AT(*(u8 **)(pa + 0xC0), 8) = 0;
                S32_AT(*(u8 **)(pa + 0xC0), 0xC) = 0;
                f_SetActorPartModel(*(u8 **)(pa + 0xC0), 0xC, r->e);
                i++;
                r++;
                pa += 4;
                if (i < actor->partFrame) {
                    goto loop;
                }
        }
        actor->unk60 = 0xF;
        actor->unk62 = 0x3BBF;
        actor->unk64 = 0x70F0;
        actor->unk66 = 0x70F8;
        actor->unk68 = -0x7710;
        actor->unk6A = -0x7708;
        actor->unk6C = 0x28;
        actor->unk6E = 0;
        actor->scaleY = 0xF0;
        actor->unk50 = 0;
        actor->hitAngle = 0;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        switch (actor->subState) {
        case 1:
            break;
        case 0: /* which of its states, by the bridge event and the cog */
            if (g_GameState.pad1[0x48] == 0xFF) {
                if (g_GameState.pad1[0xC6] == 0) {
                    f_SetActorPartModel(actor->parts[0], 0xC, 0xB);
                    actor->subState = 1;
                } else if (!(g_GameState.pad1[0x1DA] & 1)) {
                    /* The bridge is done and the cog still in it: Tomba can take it out. */
                    actor->flags = 1;
                    actor->radius = 0x15E;
                    actor->width = 0x2BC;
                    actor->heightOffset = 0xC8;
                    actor->height = 0x190;
                    f_SetActorPartModel(actor->parts[0], 0xC, 0xB);
                    actor->subState = 4;
                } else {
                    actor->subState = 1;
                }
            } else {
                actor->subState = 2;
            }
            break;
        case 2: /* waits for the bridge (0xC) */
            if (D_800BF9DD == 0xC) {
                actor->subState++;
            }
            break;
        case 3: /* turning with the bridge */
            f_UpdateWindItUpBridgeSequence(actor);
            break;
        case 4: /* Tomba takes the cog */
            switch (actor->step) {
            case 0: /* he touches it: a short scene */
                if (actor->hitAngle == 3) {
                    g_Tomba[4] = 4;
                    g_Tomba[5] = 0x21;
                    g_Tomba[6] = 0;
                    g_Tomba[0x61] = 0;
                    actor->flags = 2;
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 1: /* he bends down */
                if (g_TombaCutsceneControl != 0) {
                    f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 4);
                    actor->step++;
                }
                break;
            case 2: /* the cog in his hands: item 0x24 */
                g = (u8 *)g_SceneState;
                if (g[6] != 0) {
                    Actor *q2 = f_SpawnLinkedItemPickupActor(actor, 0x24);
                    *(u8 **)(g + 0x3C) = q2;
                    if (q2 != NULL) {
                        tomba = g_Tomba;
                        *(BV3W *)(POS(q2)) = *(BV3W *)(POS(tomba));
                        f_SetActorPartModel(actor->parts[0], 0xC, 0x4E);
                        g_GameState.pad1[0x1DA] |= 1;
                        f_StartTombaScriptedAnimation(tomba, 2, 4);
                        actor->step++;
                    }
                }
                break;
            case 3: /* back to play */
                if (!(g_PresentationBusyFlags & 1)) {
                    f_EndScriptedInteractionAudio();
                    actor->step = 0;
                    actor->subState = 1;
                }
                break;
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Lifecycle callback for a multipart town actor spawned by the Fishermen's Town barrel/seesaw controller. It
 * initializes the variant model-part chain, waits for its linked controller, runs the sequential animation,
 * and updates all child matrices. */
void f_HandleSegmentedTownActor(Actor *actor) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeSegmentedTownActor(actor);
        return;
    case 1:                                         /* switch 1 */
        if ((g_IntroCutscene == 2) || (actor->subtype != 2) || (g_Tomba_zone != temp_v1)) {
            f_TestAndQueueActorForRender(actor);
        }
        temp_v1_2 = actor->subState;
        switch (temp_v1_2) {                        /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            if (actor->subtype != 3) {
                f_WaitForSegmentedTownActorTrigger(actor);
            } else {
                func_8018CDC4(actor);
            }
            break;
        case 1:                                     /* switch 2 */
            if (g_UsingItem == 0) {
                f_UpdateSegmentedTownActorSequence(actor);
            }
            break;
        case 2:                                     /* switch 2 */
            func_8018CA1C(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateSegmentedTownActorMatrices(actor);
            return;
        }
    case 2:                                         /* switch 1 */
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8014A9A4[];
extern s16 *D_8014A994[];
extern u8 *f_AllocateActorModelPart();
/* Allocates and initializes the segmented town actor's table-driven model parts. Variants 0, 1, 2, and 3 use
 * 6, 9, 10, and 9 parts; variant 3 reuses the variant-1 placement and model table. */
void f_InitializeSegmentedTownActor(Actor *actor)
{
    s16 *d;
    s32 i;

    actor->partFrame = D_8014A9A4[actor->subtype];
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
        return;
    }
    actor->partCount = actor->partFrame;
    actor->state++;
    actor->renderMode = 0;
    actor->renderKind = 0;
    d = D_8014A994[actor->subtype];
    for (i = 0; i < actor->partFrame; i++) {
        PARTS((u8 *)actor)[i] = f_AllocateActorModelPart();
        *(s16 *)(PARTS((u8 *)actor)[i] + 6) = i - 1;
        *(s16 *)(PARTS((u8 *)actor)[i] + 0) = *d++;
        *(s16 *)(PARTS((u8 *)actor)[i] + 2) = *d++;
        *(s16 *)(PARTS((u8 *)actor)[i] + 4) = *d++;
        *(s16 *)(PARTS((u8 *)actor)[i] + 8) = *d++;
        *(s16 *)(PARTS((u8 *)actor)[i] + 0xA) = *d++;
        *(s16 *)(PARTS((u8 *)actor)[i] + 0xC) = *d++;
        *(s16 *)(PARTS((u8 *)actor)[i] + 0x38) = 0x1000;
        *(s16 *)(PARTS((u8 *)actor)[i] + 0x3A) = 0x1000;
        *(s16 *)(PARTS((u8 *)actor)[i] + 0x3C) = 0x1000;
        f_SetActorPartModel(PARTS((u8 *)actor)[i], 0x1C, *d++);
    }
    actor->scaleZ = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleX = 0x1000;
    actor->x += *(s16 *)(PARTS((u8 *)actor)[0] + 0);
    actor->y += *(s16 *)(PARTS((u8 *)actor)[0] + 2);
    actor->z += *(s16 *)(PARTS((u8 *)actor)[0] + 4);
    *(s16 *)(PARTS((u8 *)actor)[0] + 0) = 0;
    *(s16 *)(PARTS((u8 *)actor)[0] + 2) = 0;
    *(s16 *)(PARTS((u8 *)actor)[0] + 4) = 0;
    S32_AT(actor, 0x54) = 0;
    S32_AT(actor, 0x58) = 0;
    f_UpdateActorSequentialAxisModelTransforms(actor);
    if (actor->subtype != 0) {
        f_ConfigureSegmentedTownActorMorph(actor, 0xC, 0);
    }
    actor->unk62 = *(s16 *)(PARTS((u8 *)actor)[actor->partCount - 1] + 8);
    actor->unk64 = *(s16 *)(PARTS((u8 *)actor)[actor->partCount - 1] + 0xA);
    actor->unk66 = *(s16 *)(PARTS((u8 *)actor)[actor->partCount - 1] + 0xC);
    actor->unk68 = 0x1000;
    actor->unk6A = 0;
}

#define LAST(a) (PARTS(a)[(a)[9] - 1])
#define Q (PARTS(a)[i])
void f_EmitSegmentedTownActorEffect(Actor *a);
void f_ConfigureSegmentedTownActorMorph(Actor *a, s16 n, s16 sel);
s32 f_ApplySegmentedTownActorMorph(u8 *a);
static inline void SegFinal(Actor *actor, s32 n, s32 sel)
{
    actor->unk6A = sel;
    LAST((u8 *)actor)[0x3F] = 8;
    f_ConfigureSegmentedTownActorMorph(actor, n, sel);
}
/* Runs the multipart actor's sequential rotation and final-part state machine. Nonzero variants also drive
 * mesh morphing, camera lift state, custom messages 0x23/0x25, and launched-child effects. */
void f_UpdateSegmentedTownActorSequence(u8 *a) {
    s32 i;
    s32 k = 0x200;

    if (a[1] == 0) {
        g_CameraUp = 0;
    }
    /* A wave of swelling runs from the first part to the last; the state of each part is in +0x3E. */
    switch (a[6]) {
    case 0: /* start with the first part */
        S16_AT(PARTS(a)[0], 0x10) = k;
        S16_AT(PARTS(a)[0], 0x12) = 0x1400;
        PARTS(a)[0][0x3E] = 1;
        for (i = 1; i <= a[9] - 2; i++) {
            PARTS(a)[i][0x3E] = 0;
        }
        if (a[3] == 0) {
            LAST(a)[0x3E] = 0;
            S16_AT(a, 0x42) = 2;
        } else {
            LAST(a)[0x3E] = 4;
            LAST(a)[0x3F] = 0;
            S16_AT(a, 0x42) = 5;
        }
        S16_AT(a, 0x6A) = 1;
        S16_AT(a, 0x6C) = 1;
        a[6]++;
        break;
    case 1: /* run */
        for (i = 0; i < a[9]; i++) {
            switch (Q[0x3E]) {
            case 0: /* at rest: the first starts by itself, the others when the one before is at its largest */
                if (i != 0) {
                    if (PARTS(a)[i - 1][0x3E] == 2) {
                        S16_AT(Q, 0x10) = k;
                        S16_AT(Q, 0x12) = 0x1400;
                        Q[0x3E]++;
                    }
                } else if (U16_AT(a, 0x6A) & 1) {
                    if (--S16_AT(a, 0x40) == 0) {
                        if (a[3] == 0 && S16_AT(a, 0x42) != 0) {
                            S16_AT(a, 0x42)--;
                        } else if (S16_AT(a, 0x6A) == 5) {
                            S16_AT(a, 0x6A) = 4;
                            break;
                        }
                        S16_AT(Q, 0x10) = k;
                        S16_AT(Q, 0x12) = 0x1400;
                        S16_AT(a, 0x6C)++;
                        Q[0x3E]++;
                    }
                }
                break;
            case 1: /* swell quickly */
                U16_AT(Q, 0x38) += U16_AT(Q, 0x10);
                if (U16_AT(Q, 0x38) > S16_AT(Q, 0x12)) {
                    S16_AT(Q, 0x12) = 0x1800;
                    Q[0x3E]++;
                }
                break;
            case 2: /* a bit more; the last part then throws something out */
                U16_AT(Q, 0x38) += U16_AT(Q, 0x10);
                if (U16_AT(Q, 0x38) > S16_AT(Q, 0x12)) {
                    U16_AT(Q, 0x38) = U16_AT(Q, 0x12);
                    S16_AT(Q, 0x10) = -k;
                    Q[0x3E]++;
                    if (i == a[9] - 1) {
                        f_EmitSegmentedTownActorEffect(a);
                    }
                }
                break;
            case 3: /* shrink to its size */
                U16_AT(Q, 0x38) += U16_AT(Q, 0x10);
                if (U16_AT(Q, 0x38) < 0x1000) {
                    S16_AT(Q, 0x38) = 0x1000;
                    S16_AT(Q, 0x10) = 0;
                    Q[0x3E] = 0;
                    /* The first part: 8 frames until the next wave. */
                    if (i == 0) {
                        S16_AT(a, 0x40) = 8;
                    } else if (S16_AT(a, 0x6C) == 0 && i == a[9] - 1) {
                        /* The last part, no wave left: rest. */
                        a[5] = 0;
                        a[6] = 0;
                        S16_AT(a, 0x6A) = 0;
                        S16_AT(a, 0x40) = 0x1E;
                    } else if (i == a[9] - 2) {
                        S16_AT(a, 0x6C)--;
                        if (S16_AT(a, 0x6A) == 4 && S16_AT(a, 0x6C) == 0) {
                            S16_AT(a, 0x6A) = 0;
                        }
                    }
                }
                break;
            case 4: /* the head of the variants that throw */
                switch (Q[0x3F]) {
                case 2: /* shaking, waiting for the wave to arrive */
                    U16_AT(Q, 0xA) += U16_AT(Q, 0x14);
                    if (S16_AT(Q, 0xA) >= S16_AT(a, 0x64) + 0x18) {
                        S16_AT(Q, 0xA) = S16_AT(a, 0x64) + 0x18;
                        S16_AT(Q, 0x14) = -S16_AT(Q, 0x14);
                    } else if (S16_AT(Q, 0xA) <= S16_AT(a, 0x64) - 0x18) {
                        S16_AT(Q, 0xA) = S16_AT(a, 0x64) - 0x18;
                        S16_AT(Q, 0x14) = -S16_AT(Q, 0x14);
                    }
                case 0:
                    if (PARTS(a)[i - 1][0x3E] == 2) {
                        if (a[1] != 0) {
                            f_PlaySoundEffect(0x8B, 0, 0);
                        }
                        Q[0x3F]++;
                        S16_AT(a, 0x42) = 5;
                    }
                    break;
                case 1: /* open the mouth (morph) */
                    if (--S16_AT(a, 0x42) != 0) {
                        if (f_ApplySegmentedTownActorMorph(a)) {
                            Q[0x3F]++;
                            S16_AT(a, 0x68) = 0x1048;
                            S16_AT(Q, 0x14) = 0x18;
                        }
                    } else {
                        Q[0x3F] = 0;
                    }
                    break;
                case 3: /* swell while shaking, until the count is over */
                    U16_AT(Q, 0xA) += U16_AT(Q, 0x14);
                    if (S16_AT(Q, 0xA) >= S16_AT(a, 0x64) + 0x18) {
                        S16_AT(Q, 0xA) = S16_AT(a, 0x64) + 0x18;
                        S16_AT(Q, 0x14) = -S16_AT(Q, 0x14);
                    } else if (S16_AT(Q, 0xA) <= S16_AT(a, 0x64) - 0x18) {
                        S16_AT(Q, 0xA) = S16_AT(a, 0x64) - 0x18;
                        S16_AT(Q, 0x14) = -S16_AT(Q, 0x14);
                    }
                    if (--S16_AT(a, 0x42) != 0) {
                        s32 t;
                        U16_AT(Q, 0x38) += 10;
                        if (U16_AT(Q, 0x38) >= S16_AT(a, 0x68)) {
                            S16_AT(Q, 0x38) = U16_AT(a, 0x68);
                            t = S16_AT(a, 0x6A);
                            if (t == 3) {
                                f_ConfigureSegmentedTownActorMorph(a, 0x14, 1);
                                S16_AT(a, 0x6A) = 2;
                                S16_AT(a, 0x42) = t;
                                f_EmitSegmentedTownActorEffect(a);
                                a[0x2B] = 0;
                                S16_AT(a, 0x42)--;
                                S16_AT(Q, 0xA) = U16_AT(a, 0x64);
                                Q[0x3F]++;
                            }
                        }
                    } else {
                        Q[0x3F] = 2;
                    }
                    break;
                case 4: /* close to throwing: stretch */
                    U16_AT(Q, 0xA) += U16_AT(Q, 0x14);
                    U16_AT(Q, 0xC) += U16_AT(Q, 0x14);
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        f_ConfigureSegmentedTownActorMorph(a, 4, 2);
                        S16_AT(a, 0x40) = 1;
                        a[0x2B] = 1;
                        Q[0x3F]++;
                        U16_AT(a, 0x68) -= 0x18;
                        if (S16_AT(Q, 0x14) > 0) {
                            S16_AT(Q, 0x14) = 0x78;
                        } else if (S16_AT(Q, 0x14) < 0) {
                            S16_AT(Q, 0x14) = -0x78;
                        }
                    }
                    break;
                case 5: /* a frame's pause; then the thing leaves (+0x2B = 2, read by the child) */
                    if (--S16_AT(a, 0x40) == 0) {
                        Q[0x3F]++;
                        a[0x2B] = 2;
                    }
                    break;
                case 6: /* back, and again as many times as the count says */
                    U16_AT(Q, 0xA) -= U16_AT(Q, 0x14);
                    U16_AT(Q, 0xC) -= U16_AT(Q, 0x14);
                    U16_AT(Q, 0x38) -= 2;
                    if (U16_AT(Q, 0x38) <= S16_AT(a, 0x68)) {
                        S16_AT(Q, 0x38) = U16_AT(a, 0x68);
                    }
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        if (S16_AT(a, 0x42) != 0) {
                            f_ConfigureSegmentedTownActorMorph(a, 0x14, 1);
                            f_EmitSegmentedTownActorEffect(a);
                            a[0x2B] = 0;
                            S16_AT(a, 0x42)--;
                            Q[0x3F] = 4;
                        } else {
                            f_ConfigureSegmentedTownActorMorph(a, 0x14, 3);
                            Q[0x3F]++;
                        }
                    }
                    break;
                case 7: /* morph to the normal shape, done */
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        f_ConfigureSegmentedTownActorMorph(a, 0xC, 0);
                        a[5] = 0;
                        a[6] = 0;
                        S16_AT(a, 0x40) = 0x1E;
                    }
                    break;
                case 8: /* morph to the normal shape, then wait for the wave to end */
                    if (f_ApplySegmentedTownActorMorph(a)) {
                        f_ConfigureSegmentedTownActorMorph(a, 0xC, 0);
                        Q[0x3F]++;
                    }
                    break;
                case 9:
                    if (S16_AT(a, 0x6A) == 0) {
                        g_CameraUp = 0;
                        a[5] = 0;
                        a[6] = 0;
                        S16_AT(a, 0x40) = 0x1E;
                    }
                    break;
                }
                break;
            }
            S16_AT(Q, 0x3A) = U16_AT(Q, 0x38);
            S16_AT(Q, 0x3C) = U16_AT(Q, 0x38);
        }
        break;
    }
    /* What the parent has to say (its +0x76): 2 stop throwing, 0 open once. */
    if (S16_AT(a, 0x6A) == 1) {
        s16 t = S16_AT(a, 0x6A) = U16_AT(*(u8 **)(a + 0x10), 0x76);
        if (t == 2) {
            if (a[3] == 0) {
                S16_AT(a, 0x6A) = 5;
                if (S16_AT(*(u8 **)(a + 0x10), 0x78) == 0) {
                    f_QueueResourceMessage(0x25, 0x41);
                }
                if (S16_AT(a, 0x42) == 0) {
                    S16_AT(a, 0x6A) = 4;
                }
            } else {
                S16_AT(a, 0x6A) = 3;
            }
        } else if (a[3] != 0 && t == 0) {
            SegFinal(a, 0xC, 4);
        }
    }
}

extern void f_HandleLaunchedTownActorChild();
/* Emits the variant-specific sound/effect at the actor's final model part. Nonzero variants can also spawn
 * the launched child handled by f_HandleLaunchedTownActorChild. */
void f_EmitSegmentedTownActorEffect(Actor *actor)
{
    s16 v[6];
    s16 k;
    Actor *c;
    s32 r;
    u32 t;

    if (actor->active != 0) {
        f_PlaySoundEffect(0x8C, 0, 0);
    }
    k = *(u16 *)(AS_PTR(actor->linked) + 0x78);
    if (actor->subtype == 0) {
        if (actor->active != 0) {
            v[1] = *(s16 *)(LAST((u8 *)actor) + 0x2C) + 0x28;
            v[3] = *(s16 *)(LAST((u8 *)actor) + 0x30) - 0x32;
            v[5] = *(s16 *)(LAST((u8 *)actor) + 0x34) - 0x32;
            f_SpawnTransientEffectAtFixedPosition(0x103, v, -10);
        }
        return;
    }
    if (actor->subtype != 3) {
        if (actor->timer2 == 3 && actor->active != 0 && k == 0) {
            f_QueueResourceMessage(0x23, 0x41);
        }
        if (actor->subtype != 3) {
            r = rand();
            t = r & 0xF;
            actor->animation = t;
            if (t >= 0xC) {
                *(s16 *)(LAST((u8 *)actor) + 0x14) = 0;
                actor->animation = 0;
                goto spawn;
            }
            if (r & 1) {
                *(s16 *)(LAST((u8 *)actor) + 0x14) = 0x18;
                actor->animation = 1;
                goto spawn;
            }
        }
    }
    *(s16 *)(LAST((u8 *)actor) + 0x14) = -0x18;
    actor->animation = 0xFF;
spawn:
    if (actor->active != 0) {
        c = f_AllocateActor(actor, 2, 2, 0xE);
        if (c != NULL) {
            c->callback = f_HandleLaunchedTownActorChild;
            c->velX = *(s16 *)(LAST((u8 *)actor) + 0x2C);
            c->velY = *(s16 *)(LAST((u8 *)actor) + 0x30) - 0x8C;
            c->velZ = *(s16 *)(LAST((u8 *)actor) + 0x34);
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
void f_ConfigureSegmentedTownActorMorph(Actor *actor, s16 n, s16 sel) {
    u8 *base;
    s32 *offs;
    u8 *from, *to, *p;
    MorphRecA *ra, *fa, *ta;
    MorphRecB *rb, *fb, *tb;
    s16 *d1, *d2;
    s32 i;
    s32 cnt;

    if (actor->subtype == 0) return;
    S16_AT(actor, 0x60) = n;
    base = g_FileTableEntry28;
    offs = (s32 *)(base + 4);
    /* sel: which shape to which; 4 = from the present one back to normal. */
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
        from = *(u8 **)(((MorphActor *)actor)->parts[actor->partCount - 1] + 0x40);
        break;
    }
    p = *(u8 **)(((MorphActor *)actor)->parts[actor->partCount - 1] + 0x40);
    /* A mesh holds triangles first, then quads. */
    cnt = *(u16 *)p;
    ra = (MorphRecA *)(p + 0x10);
    rb = (MorphRecB *)&ra[cnt];
    fa = (MorphRecA *)(from + 0x10);
    fb = (MorphRecB *)&fa[cnt];
    ta = (MorphRecA *)(to + 0x10);
    tb = (MorphRecB *)&ta[cnt];
    if (actor->subtype & 1) {
        d1 = D_8014C4FC;
        d2 = D_8014C60C;
    } else if (actor->subtype == 2) {
        d1 = D_8014C63C;
        d2 = D_8014C74C;
    }
    /* Each step is 1 / n of the difference; the mesh starts as the old shape. */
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
void f_SpawnSegmentedTownActor(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 3, 4, 0xA);

    if (p != NULL) {
        p->callback = f_HandleSegmentedTownActor;
        p->x = actor->x;
        p->y = actor->y;
        p->z = actor->z;
        if (actor->subtype != 0) {
            p->subtype = actor->subtype;
        } else if (g_IntroCutscene == 2) {
            p->subtype = 3;
        } else {
            p->subtype = 0;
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
        f_SetScaleMatrix(g_ScratchMatrix0, S16_AT(p, 0x38), S16_AT(p, 0x3A), S16_AT(p, 0x3C));
        MulMatrix(p + 0x18, g_ScratchMatrix0);
    }
}

/* Waits for linked-controller field +0x76 to become 1, then starts the actor sequence. Nonzero variants raise
 * g_CameraUp while the linked controller's +0x78 state is clear. */
void f_WaitForSegmentedTownActorTrigger(u8 *a) {
    u8 *p;

    if (S16_AT(a, 0x6A) != 0 && a[3] != 0) {
        if (--S16_AT(a, 0x40) < 0) {
            g_CameraUp = 0;
            S16_AT(a, 0x6A) = 0;
        }
    }
    p = PTR_AT(a, 0x10);
    if (S16_AT(a, 0x6A) == 0 && S16_AT(p, 0x76) == 1) {
        if (a[3] != 0 && S16_AT(p, 0x78) == 0) {
            g_CameraUp = 1;
        }
        a[6] = 0;
        a[5]++;
    }
}

/* Area-0 entrance state machine for warp destination 0x0813. It loads or activates its trigger by area
 * ownership, waits for contact while weapons are disabled, runs the transition, and arms the warp. */
void f_HandleA00Warp0813Entrance(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *w;

    switch (actor->step) {
    case 0:
        if (g_AreaSection == 0xA) {
            actor->flags = 2;
            actor->step = 1;
            actor->unk50 = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
        } else {
            actor->step = 2;
        }
        break;
    case 1:
        if (f_CloseInteriorEntranceDoor(actor) != 0) {
            actor->flags = 1;
            actor->step++;
            g_AreaSection = 0;
        }
        break;
    case 2:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->step++;
            g_ScriptedInteractionMode = 2;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    case 3:
        if (f_OpenInteriorEntranceDoor(actor) != 0) {
            actor->step++;
            g_GameplayPhase = 1;
            w = g_SceneState_u8Array;
            w[0x31] = 1;
            w[7] = 2;
            S16_AT(w, 0x32) = 0x813;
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
    Tomba *tomba = g_Tomba;
    s32 k;

    if (tomba->statusFlags & 4) {
        switch (a[6]) {
        case 0:
            if (g_AreaSection == 9) {
                a[0] = 2;
                S16_AT(a, 0x50) = 0x400;
                a[6]++;
                f_ApplyInteriorEntranceDoorMirroredYaw(a);
                S16_AT(a, 0x40) = 0xF;
            } else {
                a[6] = 3;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == -1) {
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
            if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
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
            if (f_IsEventPresentationComplete(tomba) != 0) {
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
                S16_AT(g_SceneState, 0x32) = 0x1400;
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
                S16_AT(a, 0xB8) = S16_AT(a, 0x60);
                S16_AT(a, 0xBA) = S16_AT(a, 0x62);
                S16_AT(a, 0xBC) = S16_AT(a, 0x64);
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
            S16_AT(a, 0x60) = S16_AT(a, 0xB8);
            S16_AT(a, 0x62) = S16_AT(a, 0xBA);
            S16_AT(a, 0x64) = S16_AT(a, 0xBC);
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
void f_HandleFishermensTownEntranceActor(Actor *actor)
{
    u8 v;
    u8 *g;
    Tomba *tomba;
    u8 *g_f;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_8014A9A8[actor->subtype]) != 0) {
            break;
        }
        actor->state++;
        actor->unkBF = 1;
        actor->unk50 = 0;
        actor->onGround = 0;
        actor->poolFlags |= 0x80;
        /* The zone behind the door and its place come from the tables. */
        actor->unk5A = actor->rotY;
        v = D_8014A9B0[actor->subtype];
        if (v != 0) {
            actor->zone = v;
            if (D_8014A9B8[actor->subtype].x != 0) {
                actor->unk60 = D_8014A9B8[actor->subtype].x - actor->x;
            } else {
                actor->unk60 = D_8014A9B8[actor->subtype].x;
            }
            if (D_8014A9B8[actor->subtype].z != 0) {
                actor->unk64 = D_8014A9B8[actor->subtype].z - actor->z;
            } else {
                actor->unk64 = D_8014A9B8[actor->subtype].z;
            }
            actor->unk62 = D_8014A9B8[actor->subtype].y;
            actor->contactSide = D_8014A9B8[actor->subtype].b6;
            actor->width = D_8014A9B8[actor->subtype].h8;
            actor->radius = actor->width / 2;
            {
                s16 t = D_8014A9B8[actor->subtype].hA;
                actor->flags = 1;
                actor->height = t;
            }
            actor->heightOffset = actor->height / 2;
        }
        switch (actor->subtype) {
        case 2: /* Coming out of this door: go on with the end of the transition. */
            actor->animation = 1;
            g = (u8 *)g_SceneState;
            if (g[0xE] != 0 && g[0xF] == 2) {
                actor->state = 1;
                actor->subState = 0;
                actor->step = 2;
                f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            }
            break;
        case 0:
        case 1:
        case 3:
            actor->animation = 1;
            break;
        case 4:
            actor->animation = 0;
            break;
        case 5:
            actor->rotY -= 0x600;
            break;
        }
        break;
    case 1:
        g_f = (u8 *)g_SceneState;
        if (g_f[0xE] != 0) {
            if (g_f[0xF] == actor->subtype) {
                f_QueueClass4ActorForRender(actor);
            }
        } else if (actor->subtype == 2 && g_TombaZone >= 0x1D) {
            f_MarkAndQueueActorForRenderByClass(actor);
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        /* subtype = which door. */
        switch (actor->subtype) {
        case 0: /* the one that closes behind him */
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
        case 1: /* a house with a sign (0x45) */
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x45);
            break;
        case 2: /* the windmill (sign 0x46); where it leads changes after the event */
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x46);
            if ((D_800BF814 & 0xFFFF0000) == 0x2010000) {
                actor->zone = 0x26;
                if (g_EventWinsWindmill == 0xFF) {
                    actor->contactSide = 0;
                } else {
                    actor->contactSide = 1;
                }
            } else {
                actor->zone = 0x1F;
                actor->contactSide = 0;
            }
            break;
        case 3: /* the door that is locked until D_800BF9DB says so */
            switch (actor->subState) {
            case 0:
                if (D_800BF9DB & 1) {
                    actor->subState = 2;
                } else {
                    actor->subState = 1;
                }
                break;
            case 1: /* locked: message 0x6D each time he tries */
                switch (actor->step) {
                case 0:
                    if (actor->onGround != 0) {
                        actor->step = 1;
                        f_ResetTombaControlState(g_Tomba);
                        f_QueueResourceMessage(0x6D, 0x41);
                        f_PlaySoundEffect(0x19, 0, 0xF);
                    }
                    break;
                case 1:
                    if (actor->onGround == 0 && (g_Tomba_facing & 1) == actor->contactSide) {
                        actor->step = 0;
                    }
                    break;
                }
                break;
            case 2: /* open: leads to area 8 */
                f_HandleA00Warp0813Entrance(actor);
                break;
            }
            break;
        case 4: /* the mouse's house */
            f_HandleTinyMousesHouseEntrance(actor);
            break;
        case 5:
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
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

typedef struct { u16 x, y, z, w; } CurvePt;
extern CurvePt D_8014AA38[];
/* Lifecycle callback for one of two contact actors positioned on the curved support. It derives its placement
 * from the parent variant and endpoint bounds, follows the parent's sine curve, and runs common
 * contact/render updates. */
void f_HandleCurvedSupportContactActor(Actor *actor)
{
    u8 *p = actor->linked;
    s16 num, den, h;
    s16 t;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x16) != 0) {
            break;
        }
        actor->state++;
        actor->x = D_8014AA38[p[3] * 2 + actor->subtype].x;
        actor->y = D_8014AA38[p[3] * 2 + actor->subtype].y;
        actor->z = D_8014AA38[p[3] * 2 + actor->subtype].z;
        actor->rotX = 0;
        if (p[3] == 0) {
            actor->rotY = 0;
        } else {
            actor->rotY = 0x400;
        }
        actor->rotZ = 0;
        break;
    case 1:
        if (g_TombaZone < 0x17 || g_TombaZone == 0x22) {
            break;
        }
        if (p[3] == 0) {
            if (actor->subtype == 0) {
                den = U16_AT(p, 0x4E) - U16_AT(p, 0x80);
                num = actor->x - U16_AT(p, 0x80);
            } else {
                den = U16_AT(p, 0x82) - U16_AT(p, 0x4E);
                num = U16_AT(p, 0x82) - actor->x;
            }
        } else {
            if (actor->subtype == 0) {
                den = U16_AT(p, 0x52) - U16_AT(p, 0x84);
                num = actor->z - U16_AT(p, 0x84);
            } else {
                den = U16_AT(p, 0x86) - U16_AT(p, 0x52);
                num = U16_AT(p, 0x86) - actor->z;
            }
        }
        t = (num << 10) / den;
        h = U16_AT(p, 0x50) - U16_AT(p, 0x32);
        actor->y = U16_AT(p, 0x32) + ((h * rsin(t)) >> 12) - 0x60;
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Spawns one curved-support contact actor, links it to the parent, installs
 * f_HandleCurvedSupportContactActor, and records which of the two table-defined sides it occupies. */
u8 *f_SpawnCurvedSupportContactActor(Actor *actor, u8 b) {
    u8 *p = f_AllocateActorRecordByType(1, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_HandleCurvedSupportContactActor;
    S32_AT(p, 0x10) = actor;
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
    Tomba *tomba = g_Tomba;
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
        tomba->facing = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(POS(tomba), S16_AT(a, 0x2E), S16_AT(a, 0x36)), tomba->planeYaw, 0);
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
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
        if (S32_AT(p, 0x30) + 0x30 < S16_AT(a, 0x64)) {
            break;
        }
        if (S16_AT(p, 0x16) == 2) {
            continue;
        }
        m = i & 1;
        switch (m) {
        case 0:
            S16_AT(p, 0xC) += 0x80;
            S16_AT(q->parts[0], 0xC) &= 0xFFF;
            if (i != a->pad[8] - 1) {
                S16_AT(a->parts[i + 1], 0xC) -= 0x80;
                S16_AT(a->parts[i + 1], 0xC) &= 0xFFF;
            }
            S16_AT(q->parts[0], 0x16) = 1;
            if (S16_AT(q->parts[0], 0xC) > 0x400) {
                S16_AT(q->parts[0], 0xC) = 0x400;
                S16_AT(q->parts[0], 0x16) = 2;
                S16_AT(a, 0x66) -= 0x30;
            }
            break;
        case 1:
            S16_AT(p, 0xC) -= 0x80;
            S16_AT(q->parts[0], 0xC) &= 0xFFF;
            if (i != a->pad[8] - 1) {
                S16_AT(a->parts[i + 1], 0xC) += 0x80;
                S16_AT(a->parts[i + 1], 0xC) &= 0xFFF;
            }
            S16_AT(q->parts[0], 0x16) = 1;
            if (S16_AT(q->parts[0], 0xC) < 0xC00) {
                S16_AT(q->parts[0], 0xC) = 0xC00;
                S16_AT(q->parts[0], 0x16) = 2;
                S16_AT(a, 0x66) -= 0x30;
            }
            break;
        }
    }
    if (S16_AT(a->parts[5], 0x16) > 0) {
        S16_AT(a->parts[2], 0x16) = 1;
    } else {
        S16_AT(a->parts[2], 0x16) = 0;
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

    if (S16_AT(a->parts[5], 0x16) > 0) {
        S16_AT(a->parts[2], 0x16) = 1;
    } else {
        S16_AT(a->parts[2], 0x16) = 0;
    }
    for (i = 1; i < a->pad[8]; i++) {
        q = (AreaPartsOwner *)((s32 *)a + i);
        do {
            do {
                p = q->parts[0];
            } while (0);
        } while (0);
        r = S16_AT(p, 0xC);
        __asm__ volatile("");
        h = U16_AT(p, 0xC);
        if (r == 0) {
            continue;
        }
        if (r < 0x800) {
            if (r < 0x81) {
                goto stop;
            }
            S16_AT(p, 0xC) = h - 0x80;
            S16_AT(q->parts[0], 0xC) &= 0xFFF;
            S16_AT(q->parts[0], 0x16) = 1;
            d = 0x80;
        } else {
            if (r >= 0xF80) {
                goto stop;
            }
            S16_AT(p, 0xC) = h + 0x80;
            S16_AT(q->parts[0], 0xC) &= 0xFFF;
            S16_AT(q->parts[0], 0x16) = 1;
            d = -0x80;
        }
        goto next;
    stop:
        S16_AT(p, 0xC) = 0;
        do {
            S16_AT(q->parts[0], 0x16) = 0;
            S16_AT(a, 0x66) += 0x30;
            d = h;
        } while (0);
    next:
        if (i < a->pad[8] - 1) {
            S16_AT(a->parts[i + 1], 0xC) += d;
            S16_AT(a->parts[i + 1], 0xC) &= 0xFFF;
        }
        break;
    }
    j = a->pad[8] - 1;
    return S16_AT(SLOT(a, j), 0x16) == 0;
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
        S16_AT(a->parts[i], 0xA) += U16_AT(a->parts[i], 0x14);
        S16_AT(a->parts[i], 0xA) &= 0xFFF;
        if (S16_AT(a->parts[i], 0xA) == 0xC || S16_AT(a->parts[i], 0xA) == 0xFF4) {
            S16_AT(a->parts[i], 0x14) *= -1;
        }
    }
    for (i = 5; i < a->pad[8]; i++) {
        S16_AT(a->parts[i], 0xC) += U16_AT(a->parts[i], 0x10);
        S16_AT(a->parts[i], 0xC) &= 0xFFF;
        if (S16_AT(a->parts[i], 0xC) == 0x10 || S16_AT(a->parts[i], 0xC) == 0xFF0) {
            S16_AT(a->parts[i], 0x10) *= -1;
        }
    }
    j = a->pad[8] - 1;
    return S32_AT(a->parts[j], 0x30) + 0x50 >= S16_AT(a, 0x64);
}

typedef struct { s16 x, y; } S16Pair;
extern S16Pair D_8014AA58[];
/* f_DeployDryingRackToConfiguredHeight, inlined */
static inline void inl_8013A784(Actor *actor) {
    s32 lim;
    s32 y;

    if (actor->subtype == 0) {
        lim = actor->unk68;
        y = lim << 16;
    } else {
        lim = actor->unk62;
        y = lim << 16;
    }
    do {
        POS_Y(actor) += actor->unk50 << 8;
        f_UpdateActorUnscaledModelTransforms(actor);
        f_DeployDryingRackSegments(actor);
    } while (actor->y < lim);
    POS_Y(actor) = y;
}
/* Initializes the drying-rack controller's coordinates and thirteen segment records, projects the persistent
 * rack state, and settles the rack geometry. */
void f_InitializeDryingRackControllerState(Actor *actor) {
    s32 i;
    u8 *e;

    actor->unk60 = -0x92E;
    actor->unk62 = -0x550;
    actor->unk64 = -0x46A;
    actor->unk66 = 0x1E0;
    actor->unk68 = -0x788;
    actor->unk50 = 0x980;
    POS_X(actor) = 0x24C30000;
    POS_Z(actor) = 0x14F10000;
    actor->behaviour = 0;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    POS_Y(actor) = actor->unk60 << 16;
    for (i = 0; i < actor->partFrame; i++) {
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 6) = i - 1;
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 0) = 0;
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 2) = D_8014AA58[i].x;
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 4) = D_8014AA58[i].y;
        S32_AT(PTR_AT(actor, 0xC0 + i * 4), 8) = 0;
        S32_AT(PTR_AT(actor, 0xC0 + i * 4), 0xC) = 0;
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 0x14) = -1;
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 0x10) = -2;
        S16_AT(PTR_AT(actor, 0xC0 + i * 4), 0x16) = 0;
        U8_AT(PTR_AT(actor, 0xC0 + i * 4), 0x3E) = i;
        U8_AT(PTR_AT(actor, 0xC0 + i * 4), 0x3F) = 0;
    }
    inl_8013A784(actor);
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
        /* thirteen parts, and what hangs from it */
        if (DryingRackInit(a) != 0) {
            a->pad[4] = 3;
            break;
        }
        a->pad[0] = 1;
        a->pad[0x29] = 0;
        S16_AT(a, 0x80) = 0x60;
        S16_AT(a, 0x82) = 0xC0;
        S16_AT(a, 0x84) = 0x10;
        S16_AT(a, 0x86) = 0x60;
        a->pad[4]++;
        break;
    case 1: /* moves with the handle (+0x10) that Tomba pulls */
        if (g_IntroCutscene == 2 || g_Tomba_zone != 1) {
            f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - U16_AT(a, 0x32)));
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
        /* The handle goes one way, the net the other. */
        if (p->pad[0x5E] == 1) {
            a->pad[0x5E] = 2;
        } else if (p->pad[0x5E] == 2) {
            a->pad[0x5E] = 1;
        } else {
            a->pad[0x5E] = 0;
        }
        if (a->pad[0x5E] == 1) {
            S32_AT(a, 0x30) -= S16_AT(a, 0x50) << 8;
            /* At the top: remember it (bit 0 of +0x17E). */
            if (S16_AT(a, 0x32) <= S16_AT(a, 0x60)) {
                S32_AT(a, 0x30) = S16_AT(a, 0x60) << 16;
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
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
            /* At the bottom. */
            if (S16_AT(a, 0x32) >= S16_AT(a, 0x62)) {
                S32_AT(a, 0x30) = S16_AT(a, 0x62) << 16;
                a->pad[0x5E] = 0;
                a->pad[0xBF] = 1;
                goto seg;
            }
        } else {
            goto seg;
        }
        /* Noise at each step of the handle. */
        if ((U16_AT(p->parts[0], 0xC) & 0xF00) == 0) {
            f_PlaySoundEffect(0x8D, 0, 0);
        }
    seg:
        switch (a->pad[5]) {
        case 0: /* folding or unfolding the net */
            if (a->pad[0x5E] == 1) {
                if (f_RetractDryingRackSegments(a) != 0) {
                    a->pad[6] = 0;
                    a->pad[5]++;
                }
            } else if (a->pad[0x5E] == 2) {
                f_DeployDryingRackSegments(a);
            }
            break;
        case 1: /* at the top: what hangs from it flaps */
            if (f_AnimateDryingRackContents(a, p) != 0) {
                a->pad[6] = 0;
                a->pad[5]--;
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
    parts: /* The parts are drawn only when the net is. */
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
u8 *f_SpawnDryingRackController(Actor *actor) {
    u8 *p = f_AllocateActorRecordByType(3, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_HandleDryingRackController;
    S32_AT(p, 0x10) = actor;
    p[0x2] = 16;
    return p;
}

/* Advances the drying rack one update at a time, articulating its segments until the variant-selected target
 * height is reached, then snaps to the exact fixed-point target. */
void f_DeployDryingRackToConfiguredHeight(Actor *actor) {
    s32 lim;
    s32 y;

    if (actor->subtype == 0) {
        lim = actor->unk68;
        y = lim << 16;
    } else {
        lim = actor->unk62;
        y = lim << 16;
    }
    do {
        POS_Y(actor) += actor->unk50 << 8;
        f_UpdateActorUnscaledModelTransforms(actor);
        f_DeployDryingRackSegments(actor);
    } while (actor->y < lim);
    POS_Y(actor) = y;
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
void f_HandleCurvedSupportSceneryActor(Actor *actor) {
    s32 i;
    s16 *p;
    u8 *q;
    Tomba *tomba;
    s32 s, x, y, r, v;

    switch (actor->state) {
    case 0:
        if (g_FreeModelPartCount < 2) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 2;
        actor->partCount = 2;
        actor->radius = 0x1E;
        actor->width = 0x3C;
        actor->heightOffset = 0x32;
        actor->height = 0x64;
        actor->state = 1;
        actor->flags = 1;
        actor->onGround = 0;
        actor->renderMode = 0;
        actor->renderKind = 0;
        p = D_8014AAB0[actor->subtype];
        for (i = 0; i < actor->partFrame; i++) {
            q = f_AllocateActorModelPart();
            PT_e2d4((u8 *)actor, i) = q;
            S16_AT(q, 6) = i - 1;
            S16_AT(PT_e2d4((u8 *)actor, i), 0) = *p++;
            S16_AT(PT_e2d4((u8 *)actor, i), 2) = *p++;
            S16_AT(PT_e2d4((u8 *)actor, i), 4) = *p++;
            S32_AT(PT_e2d4((u8 *)actor, i), 8) = 0;
            S32_AT(PT_e2d4((u8 *)actor, i), 0xC) = 0;
            f_SetActorPartModel(PT_e2d4((u8 *)actor, i), 0xC, *p++);
        }
        switch (actor->subtype) {
        case 0:
            if (g_EventLostAndFound != 0) {
                f_SpawnSmallFishActor(actor, 5, 2);
                f_SpawnSmallFishActor(actor, 5, 3);
            }
            break;
        case 2:
            actor->x = 0x4E74;
            actor->y = -0xE90;
            actor->z = 0x2284;
            actor->rotX = 0;
            actor->rotY = 0xC00;
            actor->rotZ = 0;
            actor->velY = 0;
            actor->unk60 = actor->y;
            break;
        }
        break;
    case 1:
        if ((u8)(g_TombaZone - 0x17) < 9 && f_TestAndQueueActorForRender(actor) != 0) {
            switch (actor->subtype) {
            case 0:
                tomba = g_Tomba;
                if (actor->onGround != 0) {
                    if (tomba->facing & 1) {
                        s = -tomba->rotZ;
                    } else {
                        s = tomba->rotZ;
                    }
                    x = -rsin(s) >> 9;
                    y = rcos(s) >> 9;
                    r = ratan2(y, 0x6E);
                    v = ratan2(x, 0x6E);
                    S16_AT(actor->parts[1], 0) = D_8014AA90[4] + x;
                    S16_AT(actor->parts[1], 2) = D_8014AA90[5] + y;
                    S16_AT(actor->parts[1], 8) = r;
                    S16_AT(actor->parts[1], 0xA) = -v;
                }
                break;
            case 1:
            case 2:
                f_UpdateRopeSwingInteraction(actor);
                break;
            }
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Spawns the combined scenery child for a later curved-support variant, links it to the parent, and installs
 * f_HandleCurvedSupportSceneryActor. */
u8 *f_SpawnCurvedSupportSceneryActor(Actor *actor, u8 b) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_HandleCurvedSupportSceneryActor;
    S32_AT(p, 0x10) = actor;
    p[0x2] = 17;
    p[0x3] = b;
    return p;
}

/* Starts a contact-particle emitter when the curved-support scenery receives contact, tracks the emitter
 * through its active phases, and permits a new emitter after Tomba's Z position changes. */
void f_UpdateCurvedSupportContactParticles(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0) {
            g_ScratchVectorA[0] = actor->x;
            g_ScratchVectorA[1] = actor->y;
            g_ScratchVectorA[2] = actor->z;
            if (f_SpawnContactParticleEmitter(actor, actor->timer, g_ScratchVectorA) != 0) {
                actor->behaviour = 1;
                actor->subState = 1;
            }
        }
        break;
    case 1:
        if (actor->behaviour == 0) {
            actor->unk60 = g_TombaY;
            actor->timer = 0;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->timer < 0x2F) {
            actor->timer = actor->timer + 1;
        }
        if (actor->unk60 != g_TombaY) {
            actor->subState = 0;
        }
        actor->unk60 = g_TombaY;
        break;
    }
}

/* Lifecycle callback for the curved-support contact emitter. It initializes collision bounds and timers,
 * emits contact particles while active, handles forced-contact state, and clears hit flags. */
void f_HandleCurvedSupportContactEmitterActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0xC8;
        actor->height = 0x190;
        actor->state = 1U;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->behaviour = 0U;
        actor->timer = 0x1E;
        return;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateCurvedSupportContactParticles(actor);
        }
        actor->onGround = 0;
        actor->hitAngle = 0;
        return;
    case 2:
        if (actor->subState == 0) {
            actor->state = 1U;
            actor->flags = 1;
            actor->onGround = 1;
            actor->subState = (u8) actor->behaviour;
        }
        f_UpdateCurvedSupportContactParticles(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        return;
    }
}

void f_SetCarriedChickBounds(void *arg0) {
    S16_AT(arg0, 0x80) = 0x50;
    S16_AT(arg0, 0x82) = 0xA0;
    S16_AT(arg0, 0x84) = 0xC8;
    S16_AT(arg0, 0x86) = 0x190;
    S16_AT(arg0, 0x40) = 0x1E;
}

void f_ActivateContactEmitter(void *arg0) {
    if (U8_AT(arg0, 5) == 0) {
        S8_AT(arg0, 4) = 1;
        S8_AT(arg0, 0) = 1;
        S8_AT(arg0, 0x29) = 1;
        U8_AT(arg0, 5) = (u8) U8_AT(arg0, 0x5E);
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
    x = g_GroundYaw;
    y = g_GroundPitch_s16;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    S16_AT(a->parts[0], 0xA) = S16_AT(a->b, 0x7C);
    return 0;
}

/* Matches an Evil Pig door against the current travel list, suppresses destroyed doors, initializes its
 * model, and selects open, closed, or entering state from current area and the persistent opened-door
 * bitfield. */
void f_InitializeEvilPigDoorFromTravelState(Actor *actor, s32 b) {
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
/* Runs the Evil Pig door opening transition: locks scene control, faces the door toward Tomba, rotates its
 * two leaves apart, waits, sets the persistent opened bit, and restores scene control. */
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
            S16_AT(PTR_AT(a, 0xC0), 2) = (g_FrameCounter_u16 & 1) * 6;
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
void f_HandleEvilPigDoorActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            f_UpdateEvilPigDoorAnimatedTexture(0);
            actor->unkBF = 0xE0;
            actor->unk7E = 0x1B;
            actor->unk7C = 0x400;
            S16_AT(actor, 0x7A) = 0xB;
            S16_AT(actor, 0x78) = 0x30;
            actor->subState++;
        case 1:
            f_InitializeEvilPigDoorFromTravelState(actor, D_8014ABE8);
            break;
        case 2:
            if (f_ApproximateVectorLength3D(g_TombaX - actor->x, g_TombaY - actor->y, g_TombaZ - actor->z) <= 1000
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
            f_DestroyEvilPigDoor(actor, D_8014AC08);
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

extern u8 D_8014AC18[];
extern u8 D_8014AF20[];
/* Update callback for local effect type 0x100. Six Kainen-house placement records spawn this progress-gated
 * model effect; it selects the pre- or post-progress animation data and retires after Kainen-house progress
 * 0x1B. */
void f_UpdateKainenHouseProgressEffectActor(Actor *actor)
{
    u8 *p;
    s32 t;
    u8 k;
    s32 c;

    switch (actor->state) {
    case 0:
        if (D_800BF9E0 < 0x1C) {
            U16_AT(actor, 0x4) = 1;
        } else {
            actor->state = 3;
            break;
        }
    case 1:
        if (g_SeesawMovementAxis == 1) {
            break;
        }
        p = actor->sequence;
        AS_PTR(actor->zFrac) = p;
        if (p == NULL) {
            AS_PTR(actor->zFrac) = D_8014AC18;
            k = actor->subtype;
            c = 0x80;
if (k == c) {
                AS_PTR(actor->zFrac) = NULL;
                actor->state = 3;
                break;
            }
            if (k < 2) {
                t = D_800BF9E0 < 6;
            } else {
                t = D_800BF9E0 < 0x10;
            }
            if (t == 0) {
                AS_PTR(actor->zFrac) = D_8014AF20;
                actor->subtype = c;
            }
        }
        if (g_Tomba_zone < 0xC) {
            if (f_TestEffectVisibility(actor) == 0) {
                f_ResolveEffectEightByteStreamPayload(actor);
            }
        } else {
            actor->state = 3;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, w; } Particle8;
/* Update callback for local effect type 0x101, spawned by the Kainen-house scene controller. It initializes
 * one or seven particles according to quest progress and advances their randomized falling drift. */
void f_UpdateKainenHouseFallingParticleActor(Actor *actor)
{
    s32 n;
    s32 i;
    Particle8 *p;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        if (D_800BF9E0 >= 0x1C) {
            actor->state = 3;
            break;
        }
        if (D_800BF9E0 < 6) {
            actor->unk4E = 7;
            n = 7;
        } else {
            actor->unk4E = 1;
            n = 1;
        }
        p = (Particle8 *)((u8 *)&actor->unk50);
        while (n > 0) {
            p->x = actor->xFrac + f_RandomIntegerInRange(0, 0x80);
            p->y = actor->x + f_RandomIntegerInRange(-0x80, 0);
            n--;

            p->z = actor->yFrac + f_RandomIntegerInRange(0, 0x20);

            p->w = f_RandomIntegerInRange(0xE0, 0x120);
            p++;

        }
        actor->state = 1;
    case 1:
        tomba = g_Tomba;
        if (tomba->forcedOrientation == 1) {
            break;
        }
        if (tomba->zone >= 0xC || (POS_Z(actor) = AS_S32(actor->sequence)) == 0) {
            actor->state = 3;
            break;
        }
        p = (Particle8 *)((u8 *)&actor->unk50);
        if (D_800BF9E0 < 6) {
            for (i = 0; i < actor->unk4E; i++) {
                p->x += -1 + ((rand() >> 7) & 3);
                p->y = (s16)(p->y - 0xE) - ((rand() >> 8) & 0xF);
                p->z += -2 + ((rand() >> 7) & 3);
                p++;
            }
        } else {
            for (i = 0; i < actor->unk4E; i++) {
                p->x += -3 + ((rand() >> 7) & 7);
                p->y = (s16)(p->y - 0xE) - ((rand() >> 8) & 0xF);
                p->z += -4 + ((rand() >> 7) & 7);
                p++;
            }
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

/* Update callback for local effect type 0x103. It advances five points around a rising, accelerating spiral
 * and is spawned by the segmented town actor's variant effect path. */
void f_UpdateA00SpiralParticleActor(Actor *actor)
{
    s32 i;
    s32 ang;
    s32 dy;
    s16 *p;
    s16 *q;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->unk4E = 5;
        actor->velX = (rand() >> 8) & 0x1FF;
        actor->velY = -0x1E;
        actor->y = -0x32;
        p = (s16 *)((u8 *)&actor->unk50);
        i = 0;
        q = (s16 *)((u8 *)&actor->rotY);
        for (; i < 5; i++) {
            *p = actor->xFrac;
            q[i * 4 - 1] = actor->yFrac;
            q[i * 4 - 2] = actor->x + (rand() >> 10);
            q[i * 4] = (rand() & 0xFF) + 0x80;
            p += 4;
        }
    case 1:
        if (g_Tomba_zone >= 0xC) {
            actor->state = 3;
            break;
        }
        POS_Z(actor) = AS_S32(actor->sequence);
        if (POS_Z(actor) == 0) {
            actor->state = 3;
        }
        p = (s16 *)((u8 *)&actor->unk50);
        i = 0;
        q = (s16 *)((u8 *)&actor->unk52);
        ang = actor->velX;
        dy = actor->velY;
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
        actor->velY = dy + 4;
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
        S32_AT(a, 0x50) = D_80109FC4[a[3] - 1];
        S32_AT(a, 4) = 0x10001;
        {
            V3C9C0 *t = &D_80109FD6[a[3]];

            S16_AT(a, 0x2C) = t->x;
            S16_AT(a, 0x2E) = t->y;
            S16_AT(a, 0x30) = t->z;
        }
        *(u8 **)(a + 0x3C) = D_80109FC0;
        S16_AT(a, 0x32) = -0x46;
        S32_AT(a, 0x48) = 0;
        S16_AT(a, 0x4C) = 0;
        if (D_800BF9E0 >= 6) {
            a[5] = 7;
            D_80109FC0[0] = 8;
        } else {
            a[5] = 0;
            D_80109FC0[0] = 0x10;
        }
    case 1: /* only while the fire is on, outside and near the house */
        {
            Tomba *tomba = g_Tomba;

            if (tomba->forcedOrientation == 1) {
                return;
            }
            if (D_800BF9E0 >= 0x14) {
                a[4] = 3;
                return;
            }
            if (g_InsideWeaponlessInterior == 1) {
                return;
            }
            if (tomba->zone >= 0x11) {
                return;
            }
        }
        /* The next picture of the flames, every 3 frames. */
        if (--a[6] == 0) {
            a[6] = 3;
            if (++a[7] >= 6) {
                a[7] = 0;
            }
        }
        /* +0x56 = how far down the fire is: it goes out when water is thrown at it. */
        switch (a[5]) {
        case 0:
            a[5] = 1;
            S16_AT(q, 6) = 0;
        case 1:
            /* The first bucket. */
            if (D_800BF9E0 >= 6) {
                q[4] = 0x18;
                a[5] = 2;
                f_PlaySoundEffect(7, 0, 0);
                f_PlaySoundEffect(0x94, 0, 0);
            }
            break;
        case 2: /* smaller */
            if (S16_AT(q, 6) < -0xC7) {
                a[5] = 3;
                q[4] = 0x18;
            } else {
                S16_AT(q, 6) -= 6;
            }
            break;
        case 3: /* it comes back */
            if (S16_AT(q, 6) < 0) {
                S16_AT(q, 6) += 6;
            } else {
                a[5] = 4;
                q[4] = 0x60;
            }
            break;
        case 4: /* burns */
            if ((s8)--q[4] < 0) {
                a[5] = 5;
                q[4] = 0x18;
            }
            break;
        case 5: /* smaller, and back */
            if (S16_AT(q, 6) >= -0xC7) {
                S16_AT(q, 6) -= 6;
            } else {
                a[5] = 6;
                q[4] = 0x18;
                D_80109FC0[0] = 8;
            }
            break;
        case 6: /* now half as big; the story goes on (7) */
            if (S16_AT(q, 6) < 0) {
                S16_AT(q, 6) += 6;
            } else {
                D_800BF9E0 = 7;
                a[5] = 7;
            }
            break;
        case 7: /* the second bucket */
            if (D_800BF9E0 == 0x10) {
                a[5] = 8;
                q[4] = 0x1E;
                f_PlaySoundEffect(7, 0, 0);
                f_PlaySoundEffect(0x94, 0, 0);
            }
            break;
        case 8: /* smaller, slowly: done (0x11) */
            if (S16_AT(q, 6) >= -0xC7) {
                S16_AT(q, 6) -= 3;
            } else {
                D_800BF9E0 = 0x11;
                a[5] = 9;
                q[4] = 0x78;
            }
            break;
        case 9: /* the last smoke */
            if (S16_AT(q, 6) < 0) {
                S16_AT(q, 6) += 3;
            }
            if ((s8)--q[4] < 0) {
                a[5] = 10;
            }
            break;
        case 10:
            a[4] = 3;
            break;
        }
        /* Two of the four are drawn only in some of the states. */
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
/* f_DarkenFireColorByDistance, inlined */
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

    /* sh: which picture of the flames; it moves the texture sideways. */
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
    /* One quad after another, until the marked last one. */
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
        /* Skip a quad behind the camera. */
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
                /* The far half of the ordering table is coarser. */
                do {
                *otz += *(s16 *)(a + 0x32);
                *otz = (*otz >> (*otz >> 10)) + ((*otz >> 10) << 9);
                if ((u32)(*otz - 4) >= 0x7FC) {
                    *otz = -1;
                }
                } while (0);
                if (*otz >= 0) {
                    /* The smoke uses another palette. */
                    do { if (a[3] != 1 && a[3] != 3) {
                        switch (a[5]) {
                        case 3:
                        case 4:
                        case 5:
                        case 9:
                        case 10: /* Darker the lower the fire is. */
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
    st = S16_AT(a, 0x60);
    sc = (s16)U16_AT(a, 0x62);
    v.x = S16_AT(a, 0x2E);
    v.y = S16_AT(a, 0x32);
    v.z = S16_AT(a, 0x36);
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

extern u8 D_8014AFC0[];
/* Update callback for local effect type 0x109, spawned during the final Windmill-collapse stage. It follows
 * the linked mechanism, pulses radial scale and opacity, and times repeated sound 0x1B. */
void f_UpdateWindmillFinalCollapseEffectActor(Actor *actor)
{
    u8 *m = actor->linked;
    u8 *z = (u8 *)&actor->unk50;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x50) = D_8014AFC0;
        S32_AT(actor, 0x48) = 0;
        actor->velZ = 0;
        actor->state = 1;
        z[5] = 0x20;
        z[4] = 0;
        S16_AT(z, 6) = 0;
        S16_AT(z, 8) = 0;
        S16_AT(z, 0xA) = 0x100;
        z[0xC] = 0;
    case 1:
        if ((s8)--z[0xC] <= 0) {
            f_PlaySoundEffect(0x1B, 0xC, 0x24);
            z[0xC] = 0x600 / S16_AT(m, 0x16) + 2;
        }
        switch (actor->subState) {
        case 0:
            if (S8_AT(z, 5) >= 0) {
                z[5]++;
            }
            S16_AT(z, 6) += 2;
            if (S16_AT(z, 6) >= 0xA0) {
                actor->subState++;
            }
            break;
        case 1:
            S16_AT(z, 6) = (rsin(S16_AT(z, 8)) >> 10) + 0xA0;
            S16_AT(z, 8) += (rand() >> 9) + 0x80;
            if (S8_AT(z, 5) >= 0) {
                z[5]++;
            }
            if (S16_AT(m, 2) < -0x3E8) {
                actor->subState++;
            }
            break;
        case 2:
            S16_AT(z, 6) += 0xA;
            if (--z[5] == 0) {
                actor->subState++;
            }
            break;
        case 3:
            actor->state = 2;
            break;
        }
        actor->x = U16_AT(m, 0x30);
        actor->subStep = z[4] << 5;
        if (++z[4] >= 6) {
            z[4] = 0;
        }
        f_TestEffectVisibility(actor);
        actor->velY += S16_AT(m, 0x16) / 4;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
void f_UpdateWindmillCollapseParticleActor(Actor *actor)
{
    u8 *p = (u8 *)&actor->unk50;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x50) = D_8014AFC0;
        S32_AT(actor, 0x48) = 0;
        actor->velZ = 0;
        actor->state = 1;
        p[5] = 0x20;
        p[4] = 0;
        S16_AT(p, 6) = 0;
        S16_AT(p, 8) = 0;
        S16_AT(p, 0xA) = -0x10;
        actor->x += 0x64;
    case 1:
        switch (actor->subState) {
        case 0:
            if ((s8)p[5] >= 0) {
                p[5] += 0xC;
            }
            S16_AT(p, 0xA)--;
            S16_AT(p, 6) += 6;
            if (S16_AT(p, 6) >= 0x80) {
                actor->subState = 1;
            }
            break;
        case 1:
            if (p[5] > 0x40) {
                p[5] -= 8;
            }
            S16_AT(p, 0xA)--;
            S16_AT(p, 6) += 6;
            if (S16_AT(p, 6) >= 0xC0) {
                actor->subState = 2;
            }
            break;
        case 2:
            if (p[5] > 0x10) {
                p[5] -= 8;
            }
            S16_AT(p, 0xA)--;
            S16_AT(p, 6) += 6;
            if (S16_AT(p, 6) >= 0x100) {
                actor->subState = 3;
            }
            break;
        case 3:
            actor->state = 2;
            break;
        }
        actor->subStep = p[4] << 5;
        p[4]++;
        if (p[4] >= 6) {
            p[4] = 0;
        }
        f_TestEffectVisibility(actor);
        actor->velY = 0;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
void f_UpdateWindmillCollapseBurstActor(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk50;
    u8 v;

    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x50) = (s32)D_8014BC68;
        actor->velX = D_8014BCE4[actor->subStep][0];
        actor->velY = D_8014BCE4[actor->subStep][1];
        actor->velZ = 0;
        actor->y = 0;
        actor->state = 1;
        actor->subState = D_8014BCDC[actor->subStep];
        actor->step = 0;
    case 1:
        if (actor->subState == 0) {
            if (actor->step++ >= 6) {
                actor->state = 2;
                break;
            }
            actor->subStep = D_8014BCCC[actor->step];
            v = D_8014BCD4[actor->step];
            q[6] = v;
            q[5] = v;
            q[4] = v;
            f_TestEffectVisibility(actor);
        } else {
            actor->subState--;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
    /* Lying flat, as large as its age; darker as it grows. */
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
    /* Seven pieces of line, each drawn twice, one of them darker and a pixel lower. */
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
    Tomba *tomba = g_Tomba;
    s32 v;
    s32 w;
    s32 k;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 4) = 1;
        a[0x29] = 0;
        *(s32 *)(a + 0x58) = tomba->facing;
        *(s16 *)(a + 0x4E) = 0;
        *(u8 **)(a + 0x3C) = D_8014B80C;
        *(s16 *)(a + 0x32) = -0x14;
    case 1:
        if (tomba->swimming == 0) {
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
        *(s16 *)(a + 0x2C) += (tomba->matrix[0] * 15) >> 11;
        *(s16 *)(a + 0x2E) += (tomba->matrix[3] * 15) >> 11;
        *(s16 *)(a + 0x30) += (tomba->matrix[6] * 15) >> 11;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = tomba->rotY;
        *(s16 *)(a + 0x4C) = 0;
        if (*(s32 *)(a + 0x58) != tomba->facing) {
            *(s32 *)(a + 0x58) = tomba->facing;
            *(s16 *)(a + 0x4E) = 0;
        }
        {
            s16 t;
            s16 q;
            do {
                t = *(s16 *)(a + 0x4E) + ((__builtin_abs(tomba->speed) - *(s16 *)(a + 0x4E)) >> 3);
            } while (0);
            q = t >> 9;
            q += 5;
            *(s16 *)(a + 0x4E) = t;
            *(s32 *)(a + 0x50) = ((q + 0x10) << 16) | (q | 0x1000);
        }
        w = __builtin_abs(tomba->speed);
        if (w > 0x1000) {
            w = 0;
        } else {
            w = 0x1000 - w;
        }
        *(s32 *)(a + 0x54) = w;
        a[1] = tomba->active;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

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
        U32_AT(a, 0x60) = 0x100;
        U32_AT(a, 0x64) = 0x200;
        U32_AT(a, 0x68) = 0x200;
        U32_AT(a, 0x6C) = 0x100;
        S16_AT(a, 0x32) = -200;
    case 1:
    case 2:
        U32_AT(a, 0x60) -= U32_AT(a, 0x60) >> 2;
        U32_AT(a, 0x64) -= U32_AT(a, 0x64) >> 2;
        U32_AT(a, 0x68) -= U32_AT(a, 0x68) >> 2;
        U32_AT(a, 0x6C) -= U32_AT(a, 0x6C) >> 2;
        if (U32_AT(a, 0x6C) < 9) {
            a[4] = 3;
        }
        if (++a[7] >= 6) {
            a[7] = 0;
        }
        U32_AT(a, 0x50) = (U32_AT(a, 0x60) * t.b[a[7]][0]) >> 4;
        U32_AT(a, 0x54) = (U32_AT(a, 0x64) * t.b[a[7]][1]) >> 4;
        U32_AT(a, 0x58) = (U32_AT(a, 0x68) * t.b[a[7]][2]) >> 4;
        U32_AT(a, 0x5C) = (U32_AT(a, 0x6C) * t.b[a[7]][3]) >> 4;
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
void f_UpdateA00WaterSplashActor(Actor *actor)
{
    s16 sp[6];
    s8 *s = (s8 *)((u8 *)&actor->unk50);
    u8 *e;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x50) = D_800A0B38;
        S32_AT(actor, 0x48) = 0;
        actor->velZ = 0;
        s[4] = 0;
        actor->onGround = 0;
        S16_AT(actor, 0x4) = 1;
    case 1:
        AS_PTR(actor->resource) = D_8014BD14 + s[4] * 4;
        actor->onGround = D_8014BD48[s[4]];
        if (++s[4] >= 0xC) {
            actor->state = 2;
        } else {
            f_TestEffectVisibility(actor);
        }
        switch (actor->subState) {
        case 2: break;
        case 0:
            if (++s[4] >= 6) {
                actor->subState = 1;
            }
            break;
        case 1:
            sp[1] = actor->xFrac;
            sp[3] = actor->x - 0x8C;
            sp[5] = actor->yFrac;
            e = f_SpawnTransientEffectAtFixedPosition(8, sp, 0);
            if (e != NULL) {
                e[0x28] = actor->poolFlags;
            }
            actor->subState++;
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    s16 x, y, z, pad;
} SVec4;
/* Draw callback installed by the suspension controller. It draws one chain segment between the segment's
 * anchor pointer and its render position, then submits the segment primitive. */
void f_DrawSuspendedPickupChainSegment(Actor *actor) {
    SVec4 v;
    SVec4 w;

    v.x = S16_AT(M2C_FIELD((u8 *)actor, s16 **, 0x14), 0);
    v.y = S16_AT(M2C_FIELD((u8 *)actor, s16 **, 0x14), 2);
    v.z = S16_AT(M2C_FIELD((u8 *)actor, s16 **, 0x14), 4);
    w.x = actor->unk4E;
    w.y = actor->unk50;
    w.z = actor->unk52;
    f_DrawA00GouraudRibbonSegment(&v, &w);
    f_DrawActorModelByRenderMode(actor);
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
        p->vz = U16_AT(a_p, 0x36);
        break;
    case 1:
    case 2:
        p->vx = U16_AT(a_p, 0x2E);
        p->vz = ((CurvedSupportD *)a_p)->pts[0];
        break;
    }
    p->vy = ((CurvedSupportD *)a_p)->pts[1];
    for (i = 1; i < 8; i++) {
        switch (a_p[3]) {
        case 0:
            n->vx = ((CurvedSupportD *)a_p)->pts[i * 2];
            n->vz = U16_AT(a_p, 0x36);
            break;
        case 1:
        case 2:
            n->vx = U16_AT(a_p, 0x2E);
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

void f_DarkenFireColorByDistance(u8 *a, u8 *z, u8 *c, s32 x)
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
void f_UpdateWindmillCollapseDebrisActor(Actor *actor) {
    u8 *p;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x40) = D_8014BCC0;
        PTR_AT(actor, 0x50) = D_8014BCAC;
        S32_AT(actor, 0x48) = 0;
        actor->velZ = 0;
        actor->state = 1;
    case 1:
        p = PTR_AT(actor, 0x40);
        AS_PTR(actor->resource) = p;
        if (p == NULL) {
            actor->state = 2;
            break;
        }
        if (f_TestEffectVisibility(actor) == 0) {
            f_ResolveEffectByteStreamPayload(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s8 D_1F800090[];
/* Draw callback for local effect type 0x10C. It builds the actor transform and renders the current burst
 * model with the actor's variant palette/frame selector. */
void f_DrawWindmillCollapseBurstActor(void *arg0) {
    *((s32 *)D_1F800090) = 0;
    f_SetEffectRenderTransform(arg0 + 0x2C, arg0 + 0x54, arg0 + 0x48);
    f_DrawPackedGouraudQuadStream(S32_AT(arg0, 0x50), 0, S16_AT(arg0, 0x32), U8_AT(arg0, 7));
}

/* Structural draw helper that connects the position stored through actor+0x14 to the endpoint at actor+0x4E
 * with the shared A00 Gouraud-ribbon renderer. No surviving callback-table reference has yet identified the
 * owning effect. */
void f_DrawLinkedA00GouraudRibbonActor(u8 *a) {
    SVec4 v;
    SVec4 w;

    v.x = S16_AT(M2C_FIELD(a, s16 **, 0x14), 0);
    v.y = S16_AT(M2C_FIELD(a, s16 **, 0x14), 2);
    v.z = S16_AT(M2C_FIELD(a, s16 **, 0x14), 4);
    w.x = S16_AT(a, 0x4E);
    w.y = S16_AT(a, 0x50);
    w.z = S16_AT(a, 0x52);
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
void f_UpdateA00WaterRippleActor(Actor *actor) {
    RiseMotion *m = (RiseMotion *)((u8 *)&actor->unk50);

    switch (actor->state) {
    case 0:
        m->pos = 20;
        actor->state = 1;
        m->vel = 10;
    case 1:
        f_TestEffectVisibility(actor);
        m->pos += m->vel;
        if (m->pos > 0xC8) {
            actor->state = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
typedef struct { u8 pad[0x10]; u16 cells[1]; } A00CellList;
static inline void tri_span(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (r >= S16_AT(a, 8)) r = S16_AT(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable[8];
        p += 2;
        off = x * S16_AT(a, 0xA) + y;
        while (p += off, x <= r) {
            if (*p != -1 && (s16)f_TestA00GridCellMask(x, y) != 0) {
                u8 n = a[6];
                if (n < 0xFE) {
                    a[6] = n + 1;
                    ((A00CellList *)a)->cells[n] = *p;
                }
            }
            off = S16_AT(a, 0xA);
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
void f_SetTownCreatureAnimation(Actor *actor, s32 k, s32 m) {
    u8 *q = (u8 *)&actor->unk60;
    AnimEnt8 *e;
    s32 idx;
    u8 *base;
    s32 *tbl;
    u8 *r;

    if (actor->animation == k) {
        return;
    }
    actor->animation = k;
    if ((m & 0xFF) == 0) {
        f_StartActorSkeletalAnimation(actor, D_8014CDA8, k);
    } else {
        f_StartActorSkeletalAnimationBlend(actor, D_8014CDA8, k, (u8)m);
    }
    idx = *(u16 *)(actor->sequence + 2);
    e = &D_8014BF04[idx];
    actor->radius = e->b[0];
    actor->width = e->b[1];
    actor->heightOffset = e->b[2];
    actor->height = e->b[3];
    S16_AT(q, 0x1C) = (s8)e->b[4];
    S16_AT(q, 0x1E) = (s8)e->b[5];
    base = g_FileTableEntry22;
    tbl = (s32 *)(base + 4);
    PTR_AT(actor->parts[1], 0x40) = base + tbl[D_8014BF58[e->b[6] & 0xF]];
    PTR_AT(actor->parts[9], 0x40) = base + tbl[D_8014BF54[e->b[7] & 0xF]];
    r = (u8 *)&actor->unk60;
    if (e->b[7] & 0x80) {
        PTR_AT(actor->parts[15], 0x40) = base + tbl[0x16];
    } else {
        PTR_AT(actor->parts[15], 0x40) = base + tbl[0xF];
    }
if (D_8014BF04[idx].b[7] & 0x10) { S16_AT(r, 2) |= 8; } else { S16_AT(r, 2) &= 0xFFF7; }
}

s32 f_ClassifyTownCreatureWorldRegion(s32 k, u8 *b);
/* Compares the creature's spawn-region ownership against the current A00 area and position region. Special
 * region markers 0x81 and 0x80 use broad town-area and current-Tomba rules. */
s32 f_IsTownCreatureOutsideActiveRegion(Actor *actor) {
    s32 k;
    s32 t;

    if (U8_AT(actor, 0x66) == 0x81) {
        return !(g_Tomba_zone >= 0xC && g_Tomba_zone <= 0x1C);
    }
    if (U8_AT(actor, 0x66) == 0x80) {
        return f_ClassifyTownCreatureWorldRegion(g_Tomba[0x2A], g_Tomba + 0x2C) != 0;
    }
    t = S32_AT(actor->unk14, 0x48);
    if (t != -1) {
        k = t;
    } else if (g_Tomba_zone < 3) {
        k = 0;
    } else if (g_Tomba_zone < 0xC) {
        k = 1;
    } else {
        return 1;
    }
    return k != f_ClassifyTownCreatureWorldRegion(actor->zone, POS(actor));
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
void f_InitializeTownCreatureActor(Actor *actor)
{
    TownCreatureExt *p = (TownCreatureExt *)((u8 *)&actor->unk60);
    u8 *t;
    u32 f;
    u16 v, w;

    if (g_FreeModelPartCount < 0x12) {
        actor->partCount = 0;
        actor->state = 3;
        return;
    }
    actor->renderMode = 0;
    actor->partCount = 0x12;
    t = g_FileTable_u8Array;
    f_InitializeMultiPartActorModel(actor, 0x12, S32_AT(t, 0x58), D_8014BE14);
    AS_S32(actor->resource) = S32_AT(t, 0x5C);
    if (f_ResolveActorAreaPlanePosition(actor) == 0) {
        actor->state = 3;
        return;
    }
    f_ApplyTerrainProfileOrientationToActor(actor);
    v = g_GroundYaw_u16;
    w = g_GroundPitch;
    actor->rotX = 0;
    actor->rotZ = w;
    actor->rotY = v;
    actor->unk60 = v;
    p->b4 = 0;
    p->f2 = 0;
    f = AS_U16(actor->unk60);
    f -= f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
    f += 0x400;
    f &= 0xFFF;
    f = f > 0x800;
    if (f) {
        p->f2 |= 1;
    } else {
        p->f2 &= ~1;
    }
    actor->contactSide = 0;
    __asm__ volatile("");
    actor->tintCode &= 0xBF;
    __asm__ volatile("");
    actor->hitAngle = 0;
    __asm__ volatile("");
    S16_AT(actor, 0x4) = 1;
    p->b6 = actor->subtype;
    actor->flags = 1;
    f_SetTownCreatureAnimation(actor, 1, 0);
    actor->scaleZ = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleX = 0x1000;
    actor->radius = 0x38;
    actor->width = 0x70;
    actor->heightOffset = 0x8C;
    actor->unk4E = 0;
    actor->unk50 = 0;
    actor->height = 0xF0;
    p->f1C = 0;
    p->f1E = 0;
}

/* Runs the shared town-creature wall and ground probes, records contact side, surface position and angles,
 * aligns the creature to terrain unless locked, and returns 2 for a blocking side contact or 0 otherwise. */
s32 f_UpdateTownCreatureTerrainContact(Actor *actor) {
    u8 *q;
    s16 res;
    s32 r;

    res = 0;
    q = (u8 *)&actor->unk60;
    if (f_ResolveActorAreaPlanePosition(actor) == 0) {
        return 0;
    }
    if (actor->zone == 0xC && actor->z < 0x58C) {
        actor->z = 0x58C;
    }
    if ((r = f_ResolveActorFacingTerrainContact(actor, 0x50, -0x1E)) == 1) {
        res |= 2;
        if (U16_AT(q, 2) & r) {
            actor->contactSide = 2;
        } else {
            actor->contactSide = 3;
        }
    }
    if (actor->onGround == 0) {
        r = f_ProbeActorTerrainAlongFacing(actor, 0, 0x50);
        if (r & 1) {
            {
                u16 t1 = g_GroundFlags;
                u16 t2 = g_GroundHeight;
                U16_AT(q, 8) = t1;
                U16_AT(q, 0xA) = t2;
            }
            actor->onGround = 1;
            f_ApplyTerrainProfileOrientationToActor(actor);
            U16_AT(q, 0) = g_GroundYaw_u16;
            if (U16_AT(q, 2) & 1) {
                actor->rotZ = (0x1000 - g_GroundPitch) & 0xFFF;
            } else {
                actor->rotZ = g_GroundPitch;
            }
        } else if (r != 0) {
            {
                u16 t1 = g_GroundFlags;
                u16 t2 = g_GroundHeight;
                U16_AT(q, 8) = t1;
                U16_AT(q, 0xA) = t2;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
            U16_AT(q, 0) = g_GroundYaw_u16;
        }
    } else {
        f_ApplyAreaPlaneDirectionToActor(actor);
        U16_AT(q, 0) = g_GroundYaw_u16;
    }
    if (!(U16_AT(q, 2) & 4)) {
        if (U16_AT(q, 2) & 1) {
            actor->rotY = (g_GroundYaw_u16 - 0x800) & 0xFFF;
        } else {
            actor->rotY = g_GroundYaw_u16;
        }
    }
    return res;
}

/* f_ShouldTownCreatureTurnTowardTomba, inlined */
static inline s16 inl_80145EA4(Actor *actor) {
    u8 *q = (u8 *)actor + 0x60;
    s32 h = AS_U16(actor->unk60);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint((u8 *)actor + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (U16_AT(q, 2) & 1) {
        if (!r) return 1;
    } else {
        if (r) return 1;
    }
    return 0;
}
/* Advances the common behavior prelude that faces the creature toward Tomba. If facing differs it runs the
 * turnaround helper, then advances the major behavior subphase to 2. */
s32 f_UpdateTownCreatureFaceTomba(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (!(g_Tomba_appearanceFlags & 0x8200) && inl_80145EA4(actor)) {
            S16_AT(actor, 6) = 1;
        } else {
            S16_AT(actor, 6) = 2;
        }
        break;
    case 1:
        if ((s16)f_UpdateTownCreatureTurnaround(actor) != 0) {
            S16_AT(actor, 6) = 2;
        }
        break;
    default:
        S16_AT(actor, 6) = 2;
        goto end;
    }
    S16_AT(actor, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
end:
    return 0;
}

extern u8 D_8014BED4[];
extern u8 D_8014BEE4[];
extern u8 D_8014BEF4[];
/* f_GetTownCreatureProximityBand, inlined */
static inline s16 inl_8014601C_4afb(Actor *actor) {
    s16 d = f_ApproximateVectorLength2D(actor->x - g_TombaX, actor->z - g_TombaZ);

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
s32 f_SelectTownCreatureProximityBehavior(Actor *actor) {
    u8 r = 0;
    s32 k = rand() & 0xF;
    Tomba *tomba = g_Tomba;

    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        return 0;
    }
    switch (inl_8014601C_4afb(actor)) {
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

static inline void inl_move(Actor *actor) {
    s32 dx, dz;

    dx = actor->velX * actor->unk4E;
    dz = actor->velZ * actor->unk4E;
    if (AS_U16(actor->unk62) & 1) {
        POS_X(actor) -= dx;
        POS_Z(actor) -= dz;
    } else {
        POS_X(actor) += dx;
        POS_Z(actor) += dz;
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
    case 0: /* thrown back, away from the blow; it turns to face it */
        U16_AT(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 8, 8);
        d = (U16_AT(a, 0x56) - U16_AT(a, 0x60)) & 0xFFF;
        if (U16_AT(q, 2) & 1) {
            if (d > 0x400 && d < 0xC00) {
                S16_AT(a, 0x4E) = 0x33D0;
            } else {
                U16_AT(q, 2) ^= 1;
                S16_AT(a, 0x4E) = -0x33D0;
            }
        } else {
            if (d > 0x400 && d < 0xC00) {
                U16_AT(q, 2) ^= 1;
                S16_AT(a, 0x4E) = -0x33D0;
            } else {
                S16_AT(a, 0x4E) = 0x33D0;
            }
        }
        S16_AT(a, 0x50) = -0x2C;
        S16_AT(a, 0x40) = 0x16;
        S16_AT(a, 0x58) = 0;
        if (a[0] == 3) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC4), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_UpdateTownCreatureTerrainContact(a);
        a[7]++;
    case 1: /* flies up, tipping over */
        inl_move(a);
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x50) < 0x3C) {
            S16_AT(a, 0x50) += 4;
        }
        if (S16_AT(a, 0x4E) < 0) {
            if ((S16_AT(a, 0x4E) += 0x300) > -0x1145) {
                S16_AT(a, 0x4E) = -0x1145;
            }
        } else {
            if ((S16_AT(a, 0x4E) -= 0x300) < 0x1145) {
                S16_AT(a, 0x4E) = 0x1145;
            }
        }
        if (S16_AT(a, 0x40) > 0) {
            S16_AT(a, 0x40)--;
        }
        S16_AT(a, 0x58) = (-(rsin(0x400 - S16_AT(a, 0x40) * 46) << 13)) >> 12;
        f_UpdateTownCreatureTerrainContact(a);
        if (S16_AT(a, 0x50) >= 0) {
            a[7]++;
            S16_AT(a, 0x58) = (-(rsin(0x400 - S16_AT(a, 0x40) * 46) << 13) + 0x400) >> 12;
            f_SetTownCreatureAnimation(a, 0x22, 0xB);
        }
        break;
    case 2: /* falls */
        dx = S16_AT(a, 0x48) * S16_AT(a, 0x4E);
        dz = S16_AT(a, 0x4C) * S16_AT(a, 0x4E);
        if (U16_AT(q, 2) & 1) {
            S32_AT(a, 0x2C) -= dx;
            S32_AT(a, 0x34) -= dz;
        } else {
            S32_AT(a, 0x2C) += dx;
            S32_AT(a, 0x34) += dz;
        }
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x50) < 0x3C) {
            S16_AT(a, 0x50) += 4;
        }
        if (S16_AT(a, 0x40) > 0) {
            S16_AT(a, 0x40)--;
        }
        S16_AT(a, 0x58) = (-(rsin(0x400 - S16_AT(a, 0x40) * 46) << 13) + 0x400) >> 12;
        f_UpdateTownCreatureTerrainContact(a);
        /* On the ground: one more small bounce. */
        if (a[0x29] != 0) {
            S16_AT(a, 0x50) = 0;
            a[7] += 1;
            S16_AT(a, 0x42) = 7;
            S16_AT(a, 0x50) = -0xE;
            if (a[4] == 2 && (a[0] & 2)) {
                a[0] = 7;
            }
        }
        break;
    case 3: /* slides to a stop */
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x50) < 0x3C) {
            S16_AT(a, 0x50) += 4;
        }
        if (S16_AT(a, 0x4E) < -0xA0) {
            if ((S16_AT(a, 0x4E) += 0x2580) > -0xA) {
                S16_AT(a, 0x4E) = -0xA0;
            }
        } else if (S16_AT(a, 0x4E) > 0xA0) {
            if ((S16_AT(a, 0x4E) -= 0x2580) < 0xA) {
                S16_AT(a, 0x4E) = 0xA0;
            }
        }
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        if (--S16_AT(a, 0x42) == -1 || a[0x29] != 0) {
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
        U16_AT(q, 2) &= 0xFFFB;
        if ((rand() >> 12) & 1) {
            q[4] = 1;
        } else {
            q[4] = 2;
        }
        a[7]++;
    case 1:
        f_SetTownCreatureAnimation(a, 0x19, 8);
        S16_AT(a, 0x42) = 0x14;
        a[7]++;
    case 2:
        if (U16_AT(*(u8 **)(a + 0x38), 4) != 0) {
            S16_AT(a, 0x4E) = 0x600;
            S16_AT(a, 0x32) += U16_AT(*(u8 **)(a + 0x38), 4);
        } else {
            S16_AT(a, 0x4E) = 0;
            S16_AT(a, 0x32) += 0x10;
        }
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        f = 0;
        if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
            S32_AT(a, 4) = 0x20501;
            f = 1;
        }
        if (f == 0) {
            if (--S16_AT(a, 0x42) == -1 || (U16_AT(*(u8 **)(a + 0x38), 4) != 0 && a[0x29] != 0)) {
                a[7]++;
            }
        }
        break;
    case 3:
        S16_AT(a, 0x4E) = 0;
        f_SetTownCreatureAnimation(a, 7, 4);
        S16_AT(a, 0x42) = 2;
        a[7]++;
    case 4:
        if (--S16_AT(a, 0x42) == -1) {
            a[7]++;
        }
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 5:
        f_SetTownCreatureAnimation(a, 0x18, 8);
        S16_AT(a, 0x42) = 0x14;
        a[7]++;
    case 6:
        if (U16_AT(*(u8 **)(a + 0x38), 4) != 0) {
            S16_AT(a, 0x4E) = -0x600;
            S16_AT(a, 0x32) += U16_AT(*(u8 **)(a + 0x38), 4);
        } else {
            S16_AT(a, 0x4E) = 0;
            S16_AT(a, 0x32) += 0x10;
        }
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        f = 0;
        if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
            S32_AT(a, 4) = 0x20501;
            f = 1;
        }
        if (f == 0) {
            if (S16_AT(a, 0x42)-- <= 0 || (U16_AT(*(u8 **)(a + 0x38), 4) != 0 && a[0x29] != 0)) {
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
        U16_AT(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 4, 0);
        S16_AT(a, 0x42) = 0x3C;
        a[7]++;
    case 1:
        if (S16_AT(a, 0x4E) < 0x1E00) {
            if ((S16_AT(a, 0x4E) += 0x500) > 0x1E00) {
                S16_AT(a, 0x4E) = 0x1E00;
            }
        }
        inl_move(a);
        if (inl_80145EA4(a)) {
            a[7]++;
        } else if (--S16_AT(a, 0x42) <= 0) {
            S16_AT(a, 0x42) = 0x1E;
            a[7]++;
        } else if (g_Tomba_u8 & 2) {
            a[7] = 3;
        }
        if ((S16_AT(a, 0x42) & 7) == 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
        }
        break;
    case 2:
        inl_move(a);
        if ((s16)f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ) >= 0x118 || --S16_AT(a, 0x42) < 0) {
            a[7]++;
        }
        break;
    case 3:
        f_SetTownCreatureAnimation(a, 0x17, 0);
        a[7]++;
    case 4:
        inl_move(a);
        if ((S16_AT(a, 0x4E) -= 0xAA) <= 0) {
            res = 1;
        }
        break;
    default:
        goto end;
    }
    S16_AT(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    if (a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
        S32_AT(a, 4) = 0x20501;
    }
end:
    return res;
}

static inline s16 inl_wall(Actor *actor) {
    u8 *q;

    if (actor->contactSide == 0) return 0;
    q = (u8 *)&actor->unk60;
    if (actor->contactSide == 3) {
        if (U16_AT(q, 2) & 1) return 1;
        return 0;
    }
    if (!(U16_AT(q, 2) & 1)) return 1;
    return 0;
}
/* Advances a straight animation-0 run at speed 0x0E00. It returns 1 after passing Tomba and opening at least
 * 320 units of distance, or -1 when terrain blocks the facing side. */
s16 f_UpdateTownCreatureStraightRun(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s16 res = 0;
    s32 dx, dz;

    switch (actor->subStep) {
    case 0:
        U16_AT(q, 2) &= 0xFFFB;
        f_UpdateTownCreatureTerrainContact(actor);
        f_SetTownCreatureAnimation(actor, 0, 8);
        actor->unk4E = 0xE00;
        actor->subStep++;
    case 1:
        if (inl_80145EA4(actor)) {
            actor->subStep++;
        } else if (g_Tomba_u8 & 2) {
            actor->subStep = 2;
            res = 1;
        }
        break;
    case 2:
        if (f_ApproximateVectorLength2D(actor->x - g_TombaX, actor->z - g_TombaZ) >= 0x140) {
            res = 1;
        }
        break;
    }
    dx = actor->velX * actor->unk4E;
    dz = actor->velZ * actor->unk4E;
    if (AS_U16(actor->unk62) & 1) {
        POS_X(actor) -= dx;
        POS_Z(actor) -= dz;
    } else {
        POS_X(actor) += dx;
        POS_Z(actor) += dz;
    }
    if (inl_wall(actor)) {
        res = -1;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
    if (res == 0 && U8_AT(actor, 0x66) == 0x81 && actor->onGround == 0 && actor->state == 1) {
        S32_AT(actor, 0x4) = 0x20501;
    }
    return res;
}

/* Initializes the requested animation and speed, then advances forward with terrain contact for twenty
 * frames. It reports completion unless special-region retirement ends the actor. */
s32 f_UpdateTownCreatureTimedForwardMove(Actor *actor, s32 anim, s32 spd) {
    u8 *q = (u8 *)&actor->unk60;
    s32 res = 0;
    s32 dx, dz;
    s32 f;

    if (actor->subStep == 0) {
        U16_AT(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(actor, (s16)anim, 8);
        actor->unk4E = spd;
        actor->subStep++;
    }
    dx = actor->velX * actor->unk4E;
    dz = actor->velZ * actor->unk4E;
    if (U16_AT(q, 2) & 1) {
        POS_X(actor) -= dx;
        POS_Z(actor) -= dz;
    } else {
        POS_X(actor) += dx;
        POS_Z(actor) += dz;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
    f = 0;
    if (U8_AT(actor, 0x66) == 0x81 && actor->onGround == 0 && actor->state == 1) {
        S32_AT(actor, 0x4) = 0x20501;
        f = 1;
    }
    if (f == 0) {
        if (actor->subStep >= 0x14) {
            res = 1;
        } else {
            actor->subStep++;
        }
    }
    return res;
}

static inline void inl_dust(u8 *a) {
    s16 v[8];

    if (--S16_AT(a, 0x40) < 0) {
        v[1] = S16_AT(a, 0x2E);
        v[3] = S16_AT(a, 0x32) + 0x1E;
        v[5] = S16_AT(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0, v, -0x32);
        S16_AT(a, 0x40) = (rand() & 3) + 3;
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
        U16_AT(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 9, 8);
        S16_AT(a, 0x50) = -0x28;
        a[7]++;
    case 1:
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        S16_AT(a, 0x50) += 4;
        inl_move(a);
        f_UpdateTownCreatureTerrainContact(a);
        if (S16_AT(a, 0x50) >= 0) {
            a[7]++;
        }
        break;
    case 2:
        inl_move(a);
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (S16_AT(a, 0x50) < 0x3C) {
            S16_AT(a, 0x50) += 4;
        }
        if (a[0x29] != 0) {
            S16_AT(a, 0x50) = 0;
            S16_AT(a, 0x40) = 0;
            S16_AT(a, 0x42) = 0x28;
            a[7]++;
        }
        break;
    case 3:
        inl_move(a);
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--S16_AT(a, 0x42) <= 0 || (g_Tomba_u8 & 2)) {
            a[7]++;
        }
        inl_dust(a);
        if ((S16_AT(a, 0x58) & 0xFFF) > 0x800) {
            S16_AT(a, 0x4E) -= 0x100;
            S16_AT(a, 0x4E) -= ((0x400 - abs((S16_AT(a, 0x58) & 0xFFF) - 0xC00)) >> 6 << 8) + 0x100;
            if (S16_AT(a, 0x4E) <= 0) {
                S16_AT(a, 0x4E) = 0;
                res = 1;
            }
        }
        break;
    case 4:
        d = S16_AT(a, 0x58) & 0xFFF;
        if (d > 0x800) {
            S16_AT(a, 0x4E) -= ((0x400 - abs(d - 0xC00)) >> 6 << 6) + 0x10;
        } else {
            S16_AT(a, 0x4E) -= 0x400;
        }
        inl_dust(a);
        if (abs(S16_AT(a, 0x4E)) <= 0x600) {
            S16_AT(a, 0x4E) = 0;
            S16_AT(a, 0x42) = 0x14;
            a[7]++;
        }
        inl_move(a);
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 5:
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--S16_AT(a, 0x42) <= 0) {
            res = 1;
        }
        break;
    }
    return res;
}

/* Runs behavior-5's initial vertical launch. Animation 0x0E rises with changing vertical velocity,
 * transitions to animation 0x11, then holds its downward velocity for twenty frames before reporting
 * completion. */
s32 f_UpdateTownCreatureVerticalLaunch(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s32 res = 0;

    switch (actor->subStep) {
    case 0:
        U16_AT(q, 2) &= 0xFFFB;
        f_UpdateTownCreatureTerrainContact(actor);
        f_SetTownCreatureAnimation(actor, 0xE, 0);
        actor->unk4E = 0x300;
        actor->unk50 = -0x1400;
        actor->subStep++;
    case 1:
        if ((actor->unk50 += 0x100) >= -0x100) {
            actor->subStep++;
        }
        break;
    case 2:
        if ((actor->unk50 += 0x40) >= 0) {
            f_SetTownCreatureAnimation(actor, 0x11, 8);
            actor->subStep++;
        }
        break;
    case 3:
        if ((actor->unk50 -= 0x40) < -0x9FF) {
            actor->unk50 = -0xA00;
            actor->timer = 0x14;
            actor->subStep++;
        }
        break;
    case 4:
        if (actor->timer-- <= 0) {
            res = 1;
        }
        break;
    }
    POS_Y(actor) += actor->unk50 << 8;
    return res;
}

/* Continues behavior-5's airborne motion until ground contact, increasing vertical velocity and pitch. On
 * landing it clears pitch, switches to animation 0x0F, and reports after twenty settle frames. */
s32 f_UpdateTownCreatureLaunchLanding(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s32 res = 0;
    s32 dx, dz;

    switch (actor->subStep) {
    case 0:
        U16_AT(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(actor, 0x11, 8);
        actor->onGround = 0;
        actor->subStep++;
    case 1:
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->onGround != 0) {
            f_SetTownCreatureAnimation(actor, 0xF, 0);
            actor->rotZ = 0;
            actor->subStep++;
        } else {
            dx = actor->velX * actor->unk4E;
            dz = actor->velZ * actor->unk4E;
            if (actor->unk62 & 1) {
                POS_X(actor) -= dx;
                POS_Z(actor) -= dz;
            } else {
                POS_X(actor) += dx;
                POS_Z(actor) += dz;
            }
            actor->unk50 += 0x80;
            if (actor->rotZ < 0x12C) {
                actor->rotZ += 0x14;
            }
        }
        break;
    default:
        actor->y += 0x10;
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->subStep >= 0x14) {
            res = 1;
        } else {
            actor->subStep++;
        }
        break;
    }
    POS_Y(actor) += actor->unk50 << 8;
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
        U16_AT(q, 2) &= 0xFFFB;
        S16_AT(a, 0x58) = 0;
        if (U16_AT(a, 4) == 0x402) {
            a[7] = 2;
            break;
        }
        f_SetTownCreatureAnimation(a, 2, 3);
        S16_AT(a, 0x42) = 0xD2;
        a[7]++;
    case 1:
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--S16_AT(a, 0x42) == -1) {
            if (a[4] == 2) {
                a[7]++;
            } else {
                res = 1;
            }
        }
        break;
    case 2:
        k = 8;
        if (U16_AT(a, 4) == 0x402) {
            k = 0x14;
        }
        if (rand() & 0x8000) { f_SetTownCreatureAnimation(a, 0xC, k); } else { f_SetTownCreatureAnimation(a, 0x1F, k); }
        S16_AT(a, 0x42) = 0x10E;
        S16_AT(a, 0x58) = 0;
        a[7]++;
    case 3:
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--S16_AT(a, 0x42) == -1) {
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
        U16_AT(q, 2) &= 0xFFFB;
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
        S16_AT(a, 0x40) = 0x2D;
        f_SetTownCreatureAnimation(a, 0x15, 8);
        S16_AT(a, 0x4E) = 0;
    case 1:
    case 5:
    case 9:
        if (--S16_AT(a, 0x40) == -1) {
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
        S16_AT(a, 0x40) = 0x2D;
        a[7] = 1;
        break;
    }
    S16_AT(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return res;
}

extern u8 D_8014BEA4[];
/* f_GetTownCreatureProximityBand, inlined */
static inline s16 inl_8014601C(Actor *actor) {
    s16 d = f_ApproximateVectorLength2D(actor->x - g_TombaX, actor->z - g_TombaZ);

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
s32 f_UpdateTownCreatureIdleDecision(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s32 res = 0;
    s32 dx, dz;

    switch (actor->subStep) {
    case 0:
        U16_AT(q, 2) &= 0xFFFB;
        actor->subStep++;
    case 1:
        actor->timer = D_8014BEA4[rand() & 0xF];
        f_SetTownCreatureAnimation(actor, 0x16, 8);
        actor->velX = actor->velY = actor->velZ = 0;
        actor->subStep++;
    case 2:
        if (actor->timer-- > 0) {
            if (inl_wall(actor)) {
                res = 3;
                if (rand() & 0x8000) {
                    res = 2;
                }
                break;
            }
            if ((actor->unk4E = U16_AT(actor->sequence, 4)) & 1) {
                q[7] = 1;
                if (inl_8014601C(actor) > 0) {
                    res = 4;
                }
            }
            dx = actor->velX * actor->unk4E;
            dz = actor->velZ * actor->unk4E;
            if (actor->unk62 & 1) {
                POS_X(actor) -= dx;
                POS_Z(actor) -= dz;
            } else {
                POS_X(actor) += dx;
                POS_Z(actor) += dz;
            }
        } else {
            if (inl_8014601C(actor) > 0) {
                res = 4;
            } else {
                res = 1;
            }
        }
        break;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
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

    d = f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ);
    q = a + 0x60;
    switch (a[7]) {
    case 0:
        if (d < dist) {
            res = 1;
            break;
        }
        U16_AT(q, 2) &= 0xFFFB;
        f_SetTownCreatureAnimation(a, 4, 0);
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x42) = 0x3C;
        a[7]++;
    case 1:
        if (d < dist) {
            res = 1;
        } else {
            S16_AT(a, 0x4E) += (spd - S16_AT(a, 0x4E)) >> 2;
        }
        t = --S16_AT(a, 0x42);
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
    S16_AT(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    dx = S16_AT(a, 0x48) * S16_AT(a, 0x4E);
    dz = S16_AT(a, 0x4C) * S16_AT(a, 0x4E);
    if (U16_AT(a, 0x62) & 1) {
        S32_AT(a, 0x2C) -= dx;
        S32_AT(a, 0x34) -= dz;
    } else {
        S32_AT(a, 0x2C) += dx;
        S32_AT(a, 0x34) += dz;
    }
    if (res == 0 && a[0x66] == 0x81 && a[0x29] == 0 && a[4] == 1) {
        S32_AT(a, 4) = 0x20501;
    }
    return res;
}

/* Runs behavior-0x0B's animation 0x25..0x29 charge-and-leap sequence, including turnaround, airborne
 * acceleration, landing particles, and a final short recoil. Returns -1 for a blocking side contact and 1 on
 * completion. */
s16 f_UpdateTownCreatureLeapingCharge(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s16 res = 0;
    s16 v[8];
    s16 t;

    switch (actor->subStep) {
    case 0: /* gather speed */
        f_SetTownCreatureAnimation(actor, 0x25, 5);
        actor->timer2 = 0x23;
        actor->subStep++;
    case 1:
        if (U16_AT(actor->sequence, 4) != 0) {
            actor->subStep++;
        }
        actor->unk4E += (0x500 - actor->unk4E) >> 6;
        actor->y += 0x10;
        f_UpdateTownCreatureTerrainContact(actor);
        break;
    case 2: /* turn its back to him */
        U16_AT(q, 2) ^= 1;
        actor->unk4E = 0;
        actor->rotY += 0x800;
        actor->rotZ = -actor->rotZ;
        f_SetTownCreatureAnimation(actor, 0x26, 0);
        actor->timer2 = 0xE;
        actor->subStep++;
    case 3: /* a moment */
        actor->y += 0x10;
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->timer2-- <= 0) {
            actor->subStep++;
        }
        break;
    case 4: /* jump backwards */
        f_SetTownCreatureAnimation(actor, 0x27, 3);
        actor->unk50 = -0x1F;
        actor->unk4E = -0x1B6C;
        actor->subStep++;
    case 5: /* going up; -1 when there is a wall */
        actor->y += actor->unk50;
        actor->unk50 += 4;
        if (actor->unk4E < 0) {
            if ((actor->unk4E += 0x40) > -0xA00) {
                actor->unk4E = -0xA00;
            }
        }
        if (inl_wall(actor)) {
            res = -1;
        }
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->unk50 >= 0) {
            actor->subStep++;
        }
        break;
    case 6: /* coming down */
        actor->y += actor->unk50;
        actor->unk50 += 4;
        if (actor->unk50 < 0x3C) {
            actor->unk50 += 4;
        }
        if (inl_wall(actor)) {
            res = -1;
        }
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->onGround != 0) {
            actor->unk4E = -0xA00;
            actor->timer2 = 0x1E;
            *(volatile s16 *)((u8 *)&actor->unk50) = 0;
            actor->unk50 = -0x3C;
            actor->subStep++;
            f_SetTownCreatureAnimation(actor, 0x28, 4);
        }
        break;
    case 7: /* sliding on the ground, with dust */
        actor->y += 0x10;
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->unk4E < 0) {
            if ((actor->unk4E += 0x40) > -0x400) {
                actor->unk4E = -0x400;
            }
        }
        if (actor->timer2-- <= 0 || (g_Tomba_u8 & 2)) {
            actor->timer2 = 0xA;
            actor->subStep++;
            f_SetTownCreatureAnimation(actor, 0x29, 5);
        }
        if ((actor->timer2 & 3) == 0) {
            v[1] = actor->x;
            v[3] = actor->y + 0x50;
            v[5] = actor->z;
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x32);
        }
        break;
    case 8: /* bounce a little, and done */
        actor->unk4E = -actor->unk4E >> 5;
        actor->y += 0x10;
        f_UpdateTownCreatureTerrainContact(actor);
        if (actor->timer2-- <= 0) {
            res = 1;
        }
        break;
    }
    inl_move(actor);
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
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x42) = 0x19;
        S16_AT(a, 0x50) = 0;
        a[7]++;
    case 1:
        if (--S16_AT(a, 0x42) <= 0) {
            a[7]++;
        }
        if (f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ) > 0x64) {
            S16_AT(a, 0x4E) += (0xC00 - S16_AT(a, 0x4E)) >> 4;
        } else {
            S16_AT(a, 0x4E) += (0x100 - S16_AT(a, 0x4E)) >> 3;
        }
        S16_AT(a, 0x50) += (-0x14 - S16_AT(a, 0x50)) >> 1;
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 2:
        f_SetTownCreatureAnimation(a, 0x31, 0);
        S16_AT(a, 0x42) = 0x1E;
        a[7] = 3;
    case 3:
        if (f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ) > 0x64) {
            S16_AT(a, 0x4E) += (0xC00 - S16_AT(a, 0x4E)) >> 4;
        } else {
            S16_AT(a, 0x4E) += (0x100 - S16_AT(a, 0x4E)) >> 3;
        }
        S16_AT(a, 0x50) += -S16_AT(a, 0x50) >> 1;
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        S16_AT(a, 0x58) += 8;
        if (--S16_AT(a, 0x42) <= 0) {
            a[7] = 4;
        }
        break;
    case 4:
        if (f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ) > 0x64) {
            S16_AT(a, 0x4E) += (0xC00 - S16_AT(a, 0x4E)) >> 4;
        } else {
            S16_AT(a, 0x4E) += (0x100 - S16_AT(a, 0x4E)) >> 3;
        }
        S16_AT(a, 0x50) += (0x28 - S16_AT(a, 0x50)) >> 2;
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x50) = -0x28;
            f_SetTownCreatureAnimation(a, 0x31, 4);
            a[7] = 5;
        }
        break;
    case 5:
        S16_AT(a, 0x4E) += (0xA00 - S16_AT(a, 0x4E)) >> 6;
        S16_AT(a, 0x50) += 4;
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (S16_AT(a, 0x50) >= 0) {
            a[7]++;
        }
        break;
    case 6:
        S16_AT(a, 0x4E) += (0xA00 - S16_AT(a, 0x4E)) >> 6;
        S16_AT(a, 0x50) += 4;
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
            f_SetTownCreatureAnimation(a, 0x32, 4);
            S16_AT(a, 0x42) = 0xF;
            a[7]++;
        }
        break;
    case 7:
        S16_AT(a, 0x4E) += -S16_AT(a, 0x4E) >> 1;
        if (--S16_AT(a, 0x42) <= 0 || (g_Tomba_u8 & 2)) {
            S16_AT(a, 0x42) = 0xF;
            a[7]++;
            f_SetTownCreatureAnimation(a, 0x33, 4);
        }
        if ((S16_AT(a, 0x42) & 7) == 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -5);
        }
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        break;
    case 8:
        if (--S16_AT(a, 0x42) <= 0) {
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

    dx = S16_AT(a, 0x48) * S16_AT(a, 0x4E);
    dz = S16_AT(a, 0x4C) * S16_AT(a, 0x4E);
    if (U16_AT(a, 0x62) & 1) {
        S32_AT(a, 0x2C) -= dx;
        S32_AT(a, 0x34) -= dz;
    } else {
        S32_AT(a, 0x2C) += dx;
        S32_AT(a, 0x34) += dz;
    }
    switch (a[7]) {
    case 0:
        f_SetTownCreatureAnimation(a, 0x2A, 0xA);
        S16_AT(a, 0x42) = 5;
        a[7]++;
    case 1:
        if (--S16_AT(a, 0x42) <= 0) {
            a[7]++;
        }
        S16_AT(a, 0x4E) += -S16_AT(a, 0x4E) >> 4;
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        return res;
    case 2:
        f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
        S16_AT(a, 0x4E) = 0xD28;
        S16_AT(a, 0x50) = -0xF;
        f_SetTownCreatureAnimation(a, 0x2B, 0);
        S16_AT(a, 0x58) = 0;
        a[7]++;
    case 3:
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        S16_AT(a, 0x50)++;
        f_UpdateTownCreatureTerrainContact(a);
        if (S16_AT(a, 0x50) < 0) {
            return res;
        }
        a[7]++;
        break;
    case 4:
        f_SetTownCreatureAnimation(a, 0x2C, S16_AT(a, 0x42) = 4);
        a[7]++;
    case 5:
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        S16_AT(a, 0x50)++;
        f_UpdateTownCreatureTerrainContact(a);
        if (S16_AT(a, 0x50) >= 0x19) {
            S16_AT(a, 0x50) = 0x19;
        }
        if (--S16_AT(a, 0x42) > 0) {
            return res;
        }
        a[7]++;
        break;
    case 6:
        f_SetTownCreatureAnimation(a, 0x2D, 6);
        a[7]++;
    case 7:
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        if (++S16_AT(a, 0x50) >= 0x19) {
            S16_AT(a, 0x50) = 0x19;
        }
        f_UpdateTownCreatureTerrainContact(a);
        if (a[0x29] != 0) {
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
            f_SetTownCreatureAnimation(a, 0x2E, 6);
            S16_AT(a, 0x50) = 0;
            S16_AT(a, 0x42) = 0xA;
            a[7]++;
        }
        break;
    case 8:
        S16_AT(a, 0x4E) += -S16_AT(a, 0x4E) >> 2;
        S16_AT(a, 0x32) += 0x10;
        f_UpdateTownCreatureTerrainContact(a);
        if (--S16_AT(a, 0x42) <= 0) {
            res = 1;
        }
        break;
    }
    return res;
}

/* f_UpdateTownCreatureTurnaround, inlined */
static inline s32 inl_turn(Actor *actor) {
    s32 r = 0;
    u8 *q = (u8 *)&actor->unk60;

    switch (actor->subStep) {
    case 0:
        U16_AT(q, 2) &= ~4;
        f_SetTownCreatureAnimation(actor, 0x1A, 8);
        actor->unk4E = 0;
        actor->subStep = 1;
    case 1:
        if (U16_AT(actor->sequence, 4) != 0) {
            U16_AT(q, 2) ^= 1;
            actor->rotY += 0x800;
            f_SetTownCreatureAnimation(actor, 7, 0);
            actor->subStep = 2;
        }
        break;
    default:
        if (actor->subStep >= 0x14) {
            r = 1;
        } else {
            actor->subStep++;
        }
        break;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
    return r;
}
/* f_UpdateTownCreatureRisingReaction, inlined */
static inline s32 inl_wait(Actor *actor, s32 b, u8 c) {
    u16 *f = (u16 *)((u8 *)&actor->unk60);
    s32 r = 0;

    if (actor->subStep == 0) {
        f[1] &= 0xFFFB;
        f_SetTownCreatureAnimation(actor, (s16)b, 8);
        actor->subStep = c;
        actor->unk4E = 0;
    }
    if (actor->subStep < 2) {
        r = 1;
    } else {
        actor->subStep--;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
    return r;
}
/* Central dispatcher for normal town-creature major behavior states 0..0x0F. It sequences the shared turn,
 * idle, movement, knockback, approach, dash, charge, and leap helpers and returns completed reactions to the
 * default idle state. */
void f_UpdateTownCreatureBehaviorState(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s16 r;
    u16 t;

    /* subState = what it is doing; the word at +4 sets state, subState and step at once (0x101 = back to
     * idle). */
    switch (actor->subState) {
    case 0:
        U16_AT(q, 2) &= 0xFFFB;
        S32_AT(actor, 0x4) = 0x101;
    case 1: /* idle: decide what comes next */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            switch ((s16)f_UpdateTownCreatureIdleDecision(actor)) {
            case 1:
                if ((s8)--q[4] > 0) {
                    S32_AT(actor, 0x4) = 0x201;
                } else {
                    S32_AT(actor, 0x4) = 0x301;
                    q[4] = (rand() >> 8) & 3;
                }
                break;
            case 2: /* jump on the spot */
                S32_AT(actor, 0x4) = 0x501;
                break;
            case 3: /* turn round */
                S32_AT(actor, 0x4) = 0x401;
                break;
            case 4: /* Tomba is near: pick one of the attacks */
                t = ((s32 (*)())f_SelectTownCreatureProximityBehavior)(actor, inl_8014601C(actor));
                if (t == 0) {
                    S32_AT(actor, 0x4) = 0x301;
                } else {
                    actor->subState = t;
                    actor->step = 0;
                }
                break;
            }
            break;
        }
        break;
    case 2: /* wait a moment */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureRandomIdle(actor)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 5: /* jump on the spot */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureRandomIdle(actor)) {
                S16_AT(actor, 0x6) = 2;
            }
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureVerticalLaunch(actor)) {
                S16_AT(actor, 0x6) = 3;
            }
            break;
        case 3:
            if ((s16)f_UpdateTownCreatureLaunchLanding(actor)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 4: /* wait, then turn round */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureRandomIdle(actor)) {
                S16_AT(actor, 0x6) = 2;
            }
            break;
        case 2:
            if ((s16)inl_turn(actor)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 3: /* wait, then turn round half of the times */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)inl_wait(actor, 5, 0x2D)) {
                if (rand() & 0x8000) {
                    S32_AT(actor, 0x4) = 0x101;
                } else {
                    S16_AT(actor, 0x6) = 2;
                }
            }
            break;
        case 2:
            if ((s16)inl_turn(actor)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 6: /* back off, then charge at Tomba; a wall stops it (0xA01) */
        switch (actor->step) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(actor);
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureTimedForwardMove(actor, 0x20, 0x500)) {
                S16_AT(actor, 0x6) = 3;
            }
            break;
        case 3:
            if ((s16)f_UpdateTownCreatureTimedForwardMove(actor, 0, 0x1900)) {
                S16_AT(actor, 0x6) = 4;
            }
            if (inl_wall(actor)) {
                S32_AT(actor, 0x4) = 0xA01;
            }
            break;
        case 4:
            if ((s16)f_UpdateTownCreatureHopAndBrake(actor)) {
                S16_AT(actor, 0x6) = 5;
            }
            if (inl_wall(actor)) {
                S32_AT(actor, 0x4) = 0xA01;
            }
            break;
        case 5:
            if ((s16)inl_wait(actor, 0xA, 0x5A)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 7: /* run straight on */
        switch (actor->step) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(actor);
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureStraightRun(actor)) {
                S16_AT(actor, 0x6) = 3;
            }
            break;
        case 3:
            if ((s16)inl_wait(actor, 5, 0x2D)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 11: /* run up to Tomba, then leap at him */
        switch (actor->step) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(actor);
            break;
        case 2:
            r = f_UpdateTownCreatureApproachTomba(actor, 0x300, 0x1E00);
            if (r == -1) {
                S32_AT(actor, 0x4) = 0xA01;
            } else if (r != 0) {
                S16_AT(actor, 0x6) = 3;
            } else if (inl_wall(actor)) {
                S32_AT(actor, 0x4) = 0xA01;
            }
            break;
        case 3:
            r = f_UpdateTownCreatureLeapingCharge(actor);
            if (r == -1) {
                S32_AT(actor, 0x4) = 0xA01;
            } else if (r != 0) {
                S16_AT(actor, 0x6) = 4;
            } else if (inl_wall(actor)) {
                S32_AT(actor, 0x4) = 0xA01;
            }
            break;
        case 4:
            if ((s16)inl_wait(actor, 0xA, 0x3C)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 13: /* long leap */
        switch (actor->step) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(actor);
            break;
        case 2:
            r = f_UpdateTownCreatureExtendedLeap(actor);
            if (r == -1) {
                S32_AT(actor, 0x4) = 0xA01;
            } else if (r != 0) {
                S16_AT(actor, 0x6) = 3;
            }
            break;
        case 3:
            if ((s16)inl_wait(actor, 5, 0x2D)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 12: /* run up to Tomba, then jump on him */
        switch (actor->step) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(actor);
            break;
        case 2:
            if (f_ApproximateVectorLength2D(actor->x - g_TombaX, actor->z - g_TombaZ) < 0x320) {
                S16_AT(actor, 0x6) = 3;
                break;
            }
            r = f_UpdateTownCreatureApproachTomba(actor, 0x320, 0x1E00);
            if (r == -1) {
                S32_AT(actor, 0x4) = 0xA01;
            } else if (r != 0) {
                S16_AT(actor, 0x6) = 3;
            }
            break;
        case 3:
            r = f_UpdateTownCreatureJumpingAttack(actor);
            if (r == -1) {
                S32_AT(actor, 0x4) = 0xA01;
            } else if (r != 0) {
                /* It hit him: celebrate. */
                if (g_Tomba_u8 & 2) {
                    S32_AT(actor, 0x4) = 0xF01;
                } else {
                    S32_AT(actor, 0x4) = 0x101;
                }
            }
            break;
        }
        break;
    case 8: /* dash from side to side, then run away */
        switch (actor->step) {
        case 0:
        case 1:
            f_UpdateTownCreatureFaceTomba(actor);
            break;
        case 2:
            if ((s16)f_UpdateTownCreatureAlternatingDash(actor)) {
                S16_AT(actor, 0x6) = 3;
            }
            break;
        case 3:
            if ((s16)f_UpdateTownCreatureTimedForwardMove(actor, 0x20, 0x500)) {
                S16_AT(actor, 0x6) = 4;
            }
            break;
        case 4:
            if ((s16)f_UpdateTownCreatureFleeRun(actor)) {
                S16_AT(actor, 0x6) = 5;
            }
            if (inl_wall(actor)) {
                S32_AT(actor, 0x4) = 0xA01;
            }
            break;
        case 5:
            if ((s16)inl_wait(actor, 0x1F, 0x32)) {
                S16_AT(actor, 0x6) = 6;
            }
            break;
        case 6:
            if ((s16)inl_wait(actor, 5, 0x2D)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 14: /* taunt, standing */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)inl_wait(actor, 0x2F, 0x1E)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 15: /* celebrate, standing */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)inl_wait(actor, 0x30, 0x1E)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 9: /* knocked back */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_UpdateTownCreatureKnockbackBounce(actor)) {
                S16_AT(actor, 0x6) = 2;
            }
            break;
        case 2:
            if ((s16)f_UpdateTownCreaturePostKnockbackRecovery(actor)) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 10: /* knocked back by a wall, spinning */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            r = f_UpdateTownCreatureKnockbackBounce(actor);
            if (actor->subStep < 3) {
                actor->rotZ = 0;
            }
            if (r) {
                S16_AT(actor, 0x6) = 2;
            }
            break;
        case 2:
            if ((s16)f_UpdateTownCreaturePostKnockbackRecovery(actor)) {
                S32_AT(actor, 0x4) = 0x101;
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
        U16_AT(q, 2) &= 0xFFFB;
        f_UpdateTownCreatureTerrainContact(a);
        a[7] = 2;
    case 2:
        if ((u32)f_ApproximateVectorLength3D(g_TombaX - S16_AT(a, 0x2E), g_TombaY - S16_AT(a, 0x32), g_TombaZ - S16_AT(a, 0x36)) < 0x3C0) {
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
        S16_AT(a, 0x40) = 0x28;
        a[7]++;
    case 4:
        if (--S16_AT(a, 0x40) <= 0) {
            a[7]++;
        }
        break;
    case 5:
        f_SetTownCreatureAnimation(a, 7, 8);
        S16_AT(a, 0x40) = 0x1E;
        a[7]++;
    case 6:
        if (--S16_AT(a, 0x40) <= 0) {
            res = 1;
        }
        break;
    }
    S16_AT(a, 0x32) += 0x10;
    f_UpdateTownCreatureTerrainContact(a);
    return res;
}

typedef struct { u8 b0 : 6; u8 b6 : 1; u8 b7 : 1; } Bits1B;
typedef struct { u8 b0 : 1; u8 b1 : 1; u8 b2 : 6; } BitsD;
extern s8 D_8014BF5E;
static inline s32 inl_gone(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk60;
    s16 y = actor->y;

    if (y > 0) return 1;
    if (q[6] == 0x81) return y >= -0x81;
    return g_Tomba_zone >= 0xC;
}
static inline void inl_move_c144(Actor *actor)
{
    s32 dx, dz;

    dx = actor->velX * actor->unk4E;
    dz = actor->velZ * actor->unk4E;
    if (actor->unk62 & 1) {
        POS_X(actor) -= dx;
        POS_Z(actor) -= dz;
    } else {
        POS_X(actor) += dx;
        POS_Z(actor) += dz;
    }
}
/* Handles lifecycle state 2 for town-creature interactions. It routes impact knockback, recovery,
 * color/contact effects, pig-ball spawning and alternate capture handling, then restores normal lifecycle
 * state or retires the actor. */
void f_UpdateTownCreatureInteractionLifecycle(Actor *actor)
{
    u16 *m = (u16 *)((u8 *)&actor->unk60);
    s16 v[6];
    s32 r;

    /* subState = what was done to it. */
    switch (actor->subState) {
    case 4: /* blue tint */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x400) {
            f_SetActorRenderTint(actor, 0x20, 0x30, 0xFF);
        }
    case 5: /* red tint */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x500) {
            f_SetActorRenderTint(actor, 0xFF, 0x30, 0x30);
        }
    case 0:
    case 6: /* hit: thrown back; it can recover */
        if (inl_gone(actor)) {
            actor->state = 3;
            break;
        }
        if ((g_ScriptedInteractionMode == 0 || g_IntroCutscene == 2) && g_UsingItem == 0) {
            switch (actor->step) {
            case 0:
                /* Did the blow come from behind? */
                if ((u32)(((((actor->hitAngle << 4) - 0x800) & 0xFFF) - m[0] + 0x400) & 0xFFF) >= 0x801) {
                    m[1] &= 0xFFFE;
                } else {
                    m[1] |= 1;
                }
                f_PlaySoundEffect(0x88, 0, 0);
                S16_AT(actor, 0x6) = 1;
            case 1:
                r = (s16)f_UpdateTownCreatureKnockbackBounce(actor);
                if (actor->subState == 4) {
                    if (r != 0) {
                        S16_AT(actor, 0x6) = 2;
                        actor->timer2 = 0x5A;
                    }
                } else {
                    f_AdvanceActorSkeletalAnimation(actor);
                    if (r != 0) {
                        S16_AT(actor, 0x6) = 3;
                    }
                }
                {
                    u16 *q = (u16 *)((u8 *)&actor->unk60);
                    /* A splash every 10 frames while it bounces over water. */
                    if (D_8014BF5E-- < 0) {
                        s32 k = (q[4] >> 8) & 0xF;
                        if (k == 1 || (k == 2 && actor->unk4E > 0x500)) {
                            v[1] = actor->x;
                            v[3] = q[5];
                            v[5] = actor->z;
                            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                            D_8014BF5E = 10;
                        }
                        q[4] = 0;
                    }
                }
                break;
            case 2: /* kind 4: 90 frames on the ground */
                actor->y += 0x10;
                f_UpdateTownCreatureTerrainContact(actor);
                if (actor->timer2-- <= 0) {
                    S16_AT(actor, 0x6) = 3;
                }
                break;
            case 3: /* the colour comes back, and it gets up */
                if (actor->renderMode & 2) {
                    actor->tintR += (0x80 - actor->tintR) >> 3;
                    actor->tintG += (0x80 - actor->tintG) >> 3;
                    actor->tintB += (0x80 - actor->tintB) >> 3;
                }
                r = (s16)f_UpdateTownCreaturePostKnockbackRecovery(actor);
                f_AdvanceActorSkeletalAnimation(actor);
                if (r != 0) {
                    actor->flags = 1;
                    actor->renderMode &= 0xFD;
                    do { actor->tintCode &= 0xBF; } while (0);
                    actor->hitAngle = 0;
                    actor->subtype = 0;
                    S32_AT(actor, 0x4) = 1;
                }
                break;
            }
        }
        if (actor->zone == 1 && actor->x > 0x31A8) {
            actor->x = 0x31A8;
        }
        break;
    case 1: /* grabbed or caught: worth 4 of robe power */
        switch (actor->step) {
        case 0:
            f_AddEvilPigRobePower(4);
            f_SetTownCreatureAnimation(actor, 2, 4);
            actor->heightOffset = 0x14;
            actor->height = 0x64;
            f_PlaySoundEffect(0x89, 0, 0);
            do { actor->tintCode &= 0xBF; } while (0);
            do { actor->renderMode &= 0xFD; } while (0);
            actor->step = 1;
        case 1:
            f_AdvanceActorSkeletalAnimation(actor);
            break;
        }
        break;
    case 11: /* turned into an ice candy */
        if (f_SpawnIceCandyPickup(actor, AS_S32(actor->parts[0]), 1) != 0) {
            actor->state = 3;
            return;
        }
        actor->subState = 2;
        goto c2;
    case 10: /* turned into a ball */
        if ((s16)f_SpawnPigBallPickup(actor) != 0) {
            actor->state = 3;
            return;
        }
        actor->subState = 2;
    case 8: /* red tint, and gone for good */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x800) {
            f_SetActorRenderTint(actor, 0xFF, 0x30, 0x30);
        }
    case 7: /* blue tint, and gone for good */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x700) {
            f_SetActorRenderTint(actor, 0x20, 0x30, 0xFF);
        }
    case 2: /* gone for good: thrown away spinning until it hits something */
    c2:
        switch (actor->step) {
        case 0:
            f_SetTownCreatureAnimation(actor, 2, 4);
            if (f_TestWrappedAngleSide(actor->hitAngle << 4, (s16)m[0], 0) != 0) {
                m[1] &= 0xFFFE;
            } else {
                m[1] |= 1;
            }
            actor->unk4E = -0x2000;
            actor->unk50 = -0x28;
            actor->onGround = 0;
            actor->step = 1;
            f_PlaySoundEffect(0x88, 0, 0);
            break;
        case 1:
            inl_move_c144(actor);
            actor->y += actor->unk50;
            actor->rotZ += 0xCC;
            if (actor->onGround != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) != 0) {
                f_SpawnActorImpactEffectPair(POS(actor));
                f_PlaySoundEffect(0x1B, 0, 0);
                actor->state = 3;
                return;
            }
            actor->unk50 += 4;
            if (actor->unk50 > 0x3C) {
                actor->unk50 = 0x3C;
            }
            f_AdvanceActorSkeletalAnimation(actor);
            break;
        default:
            actor->state = 3;
            return;
        }
        break;
    }
    if (f_IsTownCreatureOutsideActiveRegion(actor) == 0 && f_TestAndQueueActorForRenderMode2(actor) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
        if (actor->onGround != 0) {
            actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        } else {
            actor->renderKind &= 0x3F;
        }
    }
    actor->onGround = 0;
}

void f_UpdateCrabBasketCarrierSequence(u8 *a);
static inline s32 inl_out(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s16 y = actor->y;

    if (y > 0) return 1;
    if (q[6] == 0x81) return y >= -0x81;
    return g_Tomba_zone >= 0xC;
}
/* Shared lifecycle callback for table-driven town creatures. Variants 0 through 5 use ambient
 * movement/reaction behavior; variant 0x80 follows a linked actor and variant 0x81 runs the scripted Crab
 * Basket carrier sequence. */
void f_HandleTownCreatureActor(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s16 v[8];
    u32 k;
    u16 t;

    switch (actor->state) {
    case 0:
        f_InitializeTownCreatureActor(actor);
        break;
    case 1:
        if (inl_out(actor)) {
            actor->state = 3;
            break;
        }
        /* Nobody moves during a scene. */
        if ((g_ScriptedInteractionMode != 0 && g_IntroCutscene != 2) || g_UsingItem != 0) {
            if (f_IsTownCreatureOutsideActiveRegion(actor) == 0) {
                goto L388;
            }
            break;
        }
        /* Shivering for a moment (stunned). */
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
            if (g_FrameCounter_u16 & 1) {
                actor->rotY += 0x80;
            } else {
                actor->rotY -= 0x80;
            }
        L388:
            if (f_TestAndQueueActorForRenderMode2(actor)) {
                f_UpdateActorScaledOffsetModelTransforms(actor);
            }
            break;
        }
        if (f_IsTownCreatureOutsideActiveRegion(actor) == 0) {
            /* subtype: 0 on its own, 1-5 waits for something first, 0x80 with another actor, 0x81 carries
             * the crab's basket. */
            switch (actor->subtype) {
            case 0:
            default:
                f_UpdateTownCreatureBehaviorState(actor);
                if (actor->zone == 1 && actor->x > 0x31A8) {
                    actor->x = 0x31A8;
                }
                break;
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                /* It wakes up; kind 2 starts with a dash. */
                if ((s16)f_UpdateTownCreatureVariantActivation(actor)) {
                    if (actor->subtype == 2) {
                        S32_AT(actor, 0x4) = 0x801;
                    } else {
                        t = ((s32 (*)())f_SelectTownCreatureProximityBehavior)(actor, inl_8014601C(actor));
                        if (t != 0) {
                            actor->subState = t;
                            actor->step = 0;
                        } else {
                            S32_AT(actor, 0x4) = 0x301;
                        }
                    }
                    actor->subtype = 0;
                }
                break;
            case 0x80:
                f_UpdateLinkedTownCreatureActor(actor);
                break;
            case 0x81:
                f_UpdateCrabBasketCarrierSequence(actor);
                break;
            }
            if (f_TestAndQueueActorForRenderMode2(actor)) {
                if (q[7] == 1) {
                    f_PlaySoundEffect(0x87, rand() & 3, 0);
                }
                {
                    u8 *p = (u8 *)&actor->unk60;
                    /* A splash every 10 frames when it walks in water. */
                    if (D_8014BF5E-- < 0) {
                        k = (U16_AT(p, 8) >> 8) & 0xF;
                        if (k == 1 || (k == 2 && actor->unk4E > 0x500)) {
                            v[1] = actor->x;
                            v[3] = U16_AT(p, 0xA);
                            v[5] = actor->z;
                            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                            D_8014BF5E = 0xA;
                        }
                        U16_AT(p, 8) = 0;
                    }
                }
                f_AdvanceActorSkeletalAnimation(actor);
                f_UpdateActorScaledOffsetModelTransforms(actor);
                if (actor->onGround != 0) {
                    actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
                } else {
                    actor->renderKind &= 0x3F;
                }
            }
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        q[7] = 0;
        break;
    case 2: /* hit, held or thrown */
        f_UpdateTownCreatureInteractionLifecycle(actor);
        break;
    case 3: /* gone; the tint goes one frame earlier */
        actor->flags = 2;
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
        } else {
            f_DestroyActor(actor);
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
        return S16_AT(b, 0xA) >= 0x125C;
    }
    if (k == 7) {
        return S16_AT(b, 0xA) >= 0x125C;
    }
    if ((u32)(k - 4) < 8) {
        return 1;
    }
    return 2;
}
/* Maintains up to five table-defined town creatures for the active A00 area and position range. It reuses
 * per-slot occupancy flags and installs f_HandleTownCreatureActor on each spawned creature. */
void f_UpdateTownCreatureSpawner(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s32 k;
    s32 i;
    TCEnt *t;
    u8 *c;
    Actor *p;
    u8 id;
    Tomba *g_f;

    k = Region(tomba->zone, POS(tomba));
    S32_AT(actor, 0x48) = k;
    if (k != 1) {
        if (k == 0) {
            if ((u32)(g_TombaX_u16 - 0x1388) >= 0x1E79) {
                S32_AT(actor, 0x48) = -1;
            }
        }
    } else {
        if ((u32)(g_TombaX_u16 - 0x1324) >= 0x14A1) {
            S32_AT(actor, 0x48) = -1;
        }
    }
    switch (actor->subState) {
    case 0:
        actor->subState = 1;
    case 1:
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0xC) = 0;
        AS_S32(actor->linked) = 0;
        AS_S32(actor->unk14) = 0;
        S32_AT(actor, 0x18) = 0;
        AS_S32(actor->callback) = 0;
        S16_AT(actor, 0x8) = 0;
        actor->subState = 2;
    case 2:
        if (g_Tomba_zone >= 0xC) {
            break;
        }
        actor->subState++;
    case 3:
        g_f = g_Tomba;
        if (g_f->zone >= 0xC) {
            actor->subState = 1;
            break;
        }
        for (i = 0; i < 5; i++) {
            t = &T[i];
            if (S32_AT((u8 *)actor + i * 4, 0xC) & 3) {
                continue;
            }
            if (g_f->zone >= 0xC) {
                continue;
            }
            id = t->id;
            c = f_AllocateActor(0, 3, 2, 3);
            p = c;
            if (p != 0) {
                p->callback = f_HandleTownCreatureActor;
                p->subtype = id;
                AS_S32(p->linked) = 0;
                AS_S32(p->unk14) = (s32)actor;
            }
            if (c != 0) {
                S16_AT(c, 0x2E) = t->x;
                S16_AT(c, 0x32) = t->y;
                S16_AT(c, 0x36) = t->z;
                S16_AT(c, 0x56) = t->w;
                c += 0x60;
                U16_AT(c, 2) |= 2;
                S32_AT((u8 *)actor + i * 4, 0xC) |= 1;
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
        S32_AT(a, 0x10) = (s32)f_SpawnCrabBasketRewardActor((s32)a, 0);
        S32_AT(a, 0x14) = 0;
        U16_AT(q, 2) |= 1;
        S16_AT(a, 0x50) = 0;
        a[7]++;
    case 1:
        f_SetTownCreatureAnimation(a, 0x23, 8);
        S16_AT(a, 0x4E) = 0x800;
        S16_AT(a, 0x40) = 0x14;
        a[7]++;
    case 2:
        dx = S16_AT(a, 0x48) * S16_AT(a, 0x4E);
        dz = S16_AT(a, 0x4C) * S16_AT(a, 0x4E);
        if (U16_AT(a, 0x62) & 1) {
            S32_AT(a, 0x2C) -= dx;
            S32_AT(a, 0x34) -= dz;
        } else {
            S32_AT(a, 0x2C) += dx;
            S32_AT(a, 0x34) += dz;
        }
        if (--S16_AT(a, 0x40) <= 0) {
            a[7]++;
        }
        break;
    case 3:
        f_SetTownCreatureAnimation(a, 0x24, 8);
        S16_AT(a, 0x40) = 0x10;
        a[7]++;
    case 4:
        if (--S16_AT(a, 0x40) <= 0) {
            S16_AT(a, 0x40) = 0x10;
            a[7]++;
            U16_AT(q, 2) |= 4;
        }
        break;
    case 5:
        S16_AT(a, 0x56) += 0x80;
        if (S16_AT(a, 0x40)-- <= 0) {
            a[7] = 1;
            U16_AT(q, 2) ^= 1;
            S16_AT(a, 0x56) = 0;
            U16_AT(q, 2) &= 0xFFFB;
        }
        break;
    }
    f_UpdateTownCreatureTerrainContact(a);
    S16_AT(a, 0x32) += 0x14;
}

/* Runs special town-creature variant 0x80. It follows the linked anchor actor, mirrors state from its
 * controller, and enables the attached model part when the controller reaches one of the accepted phases. */
void f_UpdateLinkedTownCreatureActor(Actor *actor)
{
    u8 *e = actor->linked;
    u8 *f = actor->unk14;
    u8 *p = (u8 *)&actor->unk60;
    u8 k;

    switch (actor->subStep) {
    case 0:
        f_UpdateTownCreatureTerrainContact(actor);
    case 1:
        f_SetTownCreatureAnimation(actor, 0x1C, 0);
        actor->subStep = 2;
        U16_AT(p, 2) |= 1;
        actor->rotY = 0x800;
    case 2:
        actor->x = U16_AT(f, 0x2C) + 0x28;
        actor->y = U16_AT(f, 0x30) - 0xCD;
        actor->z = U16_AT(f, 0x34);
        actor->rotZ = 0;
        if (S16_AT(e, 0x7A) == 2 || S16_AT(e, 0x7A) == 6) {
            actor->hitAngle = 0;
            S32_AT(actor, 0x4) = 2;
        if (!(actor->tintCode & 0x40)) {
                f_SpawnLinkedActorSpriteRingEffect(actor, AS_S32(actor->parts[1]), -0x64, 0);
                *(volatile u8 *)((u8 *)&actor->tintCode) |= 0x40;
                *(volatile u8 *)actor = 7;
            }
        } else {
            if (S16_AT(e, 0x6C) != 2) {
                break;
            }
            k = e[0x5E];
            if ((u8)(k - 2) >= 2) {
                break;
            }
            if (k == 2) {
                actor->hitAngle = 0x80;
            } else {
                actor->hitAngle = 0;
            }
            S32_AT(actor, 0x4) = 2;
        if (!(actor->tintCode & 0x40)) {
                f_SpawnLinkedActorSpriteRingEffect(actor, AS_S32(actor->parts[1]), -0x64, 0);
                *(volatile u8 *)((u8 *)&actor->tintCode) |= 0x40;
                *(volatile u8 *)actor = 7;
            }
        }
        break;
    }
}

/* Classifies A00 into one of three town-creature ownership regions. Areas 0..3 and 7 split on position
 * component +0x0A at 0x125B; areas 4..11 map to region 1 and later areas map to region 2. */
s32 f_ClassifyTownCreatureWorldRegion(s32 k, u8 *b) {
    if (k < 4) {
        return S16_AT(b, 0xA) >= 0x125C;
    }
    if (k == 7) {
        return S16_AT(b, 0xA) >= 0x125C;
    }
    if ((u32)(k - 4) < 8) {
        return 1;
    }
    return 2;
}

typedef struct { u8 pad[6]; u8 b6, b7; } TC8;
extern TC8 D_8014BF04_TC8Array[];
void f_SetTownCreatureFaceParts(u8 *a, s32 i)
{
    u8 *m = g_FileTableEntry22;
    u8 *k = D_8014BF58;
    TC8 *b = D_8014BF04_TC8Array;
    TC8 *t = &b[i];
    s32 *o = (s32 *)(m + 4);
    u8 *e;

    S32_AT(PTR_AT(a, 0xC4), 0x40) = (s32)(m + o[k[t->b6 & 0xF]]);
    S32_AT(PTR_AT(a, 0xE4), 0x40) = (s32)(m + o[D_8014BF54[t->b7 & 0xF]]);
    e = a + 0x60;
    if (t->b7 & 0x80) {
        S32_AT(PTR_AT(a, 0xFC), 0x40) = (s32)(m + o[0x16]);
    } else {
        S32_AT(PTR_AT(a, 0xFC), 0x40) = (s32)(m + o[0xF]);
    }
    if (D_8014BF04_TC8Array[i].b7 & 0x10) {
        U16_AT(e, 2) |= 8;
    } else {
        U16_AT(e, 2) &= ~8;
    }
}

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
    s32 h = U16_AT(a, 0x60);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (r) {
        U16_AT(q, 2) |= 1;
    } else {
        U16_AT(q, 2) &= 0xFFFE;
    }
    return r;
}

/* Compares Tomba's current side of the creature's facing arc with effect-id bit 0 and reports whether the
 * creature must turn to face Tomba. */
s32 f_ShouldTownCreatureTurnTowardTomba(u8 *a) {
    u8 *q = a + 0x60;
    s32 h = U16_AT(a, 0x60);
    s8 r;

    r = (u32)((h - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    if (U16_AT(q, 2) & 1) {
        if (!r) return 1;
    } else {
        if (r) return 1;
    }
    return 0;
}

/* Invokes the shared planar-distance helper for the creature and Tomba. The numerical return is discarded, so
 * this wrapper likely exists for the helper's shared scratch-state side effects. */
void f_MeasureTownCreatureDistanceToTomba(void *arg0) {
    s16 temp_a2;

    temp_a2 = S16_AT(arg0, 0x2E);
    f_ApproximateVectorLength2D(temp_a2 - *((s16 *)g_TombaX_s8Array), S16_AT(arg0, 0x36) - *((s16 *)g_TombaZ_s8Array), temp_a2);
}

/* Rate-limits generic effect type 8 at the creature's recorded surface-contact height. Contact classes 1 and
 * qualifying class 2 emit the effect, then the packed contact state is cleared. */
void f_EmitTownCreatureSurfaceContactEffect(u8 *a0) {
    u8 *a = a0;
    s16 v[6];
    u8 *p = a + 0x60;
    s32 k;

    if (D_8014BF5E-- < 0) {
        k = (U16_AT(p, 8) >> 8) & 0xF;
        if (k == 1 || (k == 2 && S16_AT(a, 0x4E) > 0x500)) {
            if (p || k) {
                v[1] = U16_AT(a, 0x2E);
                v[3] = U16_AT(p, 0xA);
                v[5] = U16_AT(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                D_8014BF5E = 10;
            } else {
                v[1] = U16_AT(a, 0x2E);
                v[3] = U16_AT(p, 0xA);
                v[5] = U16_AT(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
                D_8014BF5E = 10;
            }
        }
        U16_AT(p, 8) = 0;
    }
}

/* Returns town-creature proximity band 2, 1, or 0 for planar distances below 600, 1101, or 1601 units, and -1
 * while reactions are suppressed or Tomba is outside all bands. */
s32 f_GetTownCreatureProximityBand(u8 *a) {
    s16 d = f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ);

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
    if ((u8) U8_AT(arg0, 7) < 3U) {
        S16_AT(arg0, 0x58) = 0;
    }
    return temp_v0;
}

/* Plays turnaround animation 0x1A, waits for its frame marker, toggles the facing bit and yaw by 0x800, then
 * waits twenty frames before reporting completion. */
s32 f_UpdateTownCreatureTurnaround(Actor *actor) {
    s32 r = 0;
    u8 *q = (u8 *)&actor->unk60;

    switch (actor->subStep) {
    case 0:
        U16_AT(q, 2) &= ~4;
        f_SetTownCreatureAnimation(actor, 0x1A, 8);
        actor->unk4E = 0;
        actor->subStep = 1;
    case 1:
        if (U16_AT(actor->sequence, 4) != 0) {
            U16_AT(q, 2) ^= 1;
            actor->rotY += 0x800;
            f_SetTownCreatureAnimation(actor, 7, 0);
            actor->subStep = 2;
        }
        break;
    default:
        if (actor->subStep >= 0x14) {
            r = 1;
        } else {
            actor->subStep++;
        }
        break;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
    return r;
}

/* Initializes a supplied reaction animation and countdown, raises the creature by 0x10 units per update while
 * refreshing terrain contact, and reports completion as the countdown reaches one. */
s32 f_UpdateTownCreatureRisingReaction(Actor *actor, s32 b, u8 c) {
    u16 *f = (u16 *)((u8 *)&actor->unk60);
    s32 r = 0;

    if (actor->subStep == 0) {
        f[1] &= 0xFFFB;
        f_SetTownCreatureAnimation(actor, (s16)b, 8);
        actor->subStep = c;
        actor->unk4E = 0;
    }
    if (actor->subStep < 2) {
        r = 1;
    } else {
        actor->subStep--;
    }
    actor->y += 0x10;
    f_UpdateTownCreatureTerrainContact(actor);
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
    Actor *p = f_AllocateActor(0, 3, 2, 3);

    if (p != NULL) {
        p->callback = f_HandleTownCreatureActor;
        p->subtype = b;
        AS_S32(p->linked) = 0;
        AS_S32(p->unk14) = a;
    }
    return p;
}

/* Allocates the unique town-creature variant 0x80 used by the barrel seesaw controller, stores its controller
 * and anchor links, and installs f_HandleTownCreatureActor. */
u8 *f_SpawnLinkedTownCreatureActor(Actor *actor, void *b) {
    u8 *g = g_SceneState_u8Array;
    Actor *p;

    if (g[0x1B] & 0x80) {
        return NULL;
    }
    p = f_AllocateActor(actor, 3, 2, 3);
    if (p != NULL) {
        g[0x1B] |= 0x80;
        p->subtype = 0x80;
        AS_PTR(p->linked) = actor;
        AS_VOIDP(p->unk14) = b;
        p->callback = f_HandleTownCreatureActor;
    }
    return p;
}

extern u8 D_800BF823;
/* Lifecycle callback for the town-creature spawner. Initialization clears the five-slot occupancy bitfield;
 * active state updates the spawner outside cutscenes, and terminal states retire the actor. */
void f_HandleTownCreatureSpawnerActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subState = 0;
        D_800BF823 = 0;
        break;
    case 1:
        if (g_ScriptedInteractionMode == 0) {
            f_UpdateTownCreatureSpawner(actor);
        }
        break;
    case 2:
    case 3:
        f_RetireSceneController(actor);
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
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayTownStreamedAudioSegment(s16 kind, s16 idx)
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
