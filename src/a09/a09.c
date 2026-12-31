/* BIN/A09.BIN: the room of the Evil Pig doors. An area overlay: its actors, its terrain and drawing rules, and
 * its scenes. Only one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s8 g_SceneState[];
extern u8 g_ScriptedInteractionMode;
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
extern u8 g_ActorLoopCount_u8;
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
        g_ActorLoopCount_u8 = 0;
    } else if (!(f_ApplyActiveColliderImpactResponse(actor, other, 0, 0) & 0x80)) {
        g_ActorLoopCount_u8 = 0;
    }
}

extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
void f_DispatchTombaObjectContacts(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    Actor *e;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            switch (e->variant) {
            case 0xE:
            case 0xF:
                f_ArmTombaFacingInteraction44(tomba, e);
                break;
            case 0xC:
                f_ResolveTombaPlaneTransitionActorContact(tomba, e);
                break;
            case 0x12:
                f_ResolveTombaType12ActorContact(tomba, e);
                break;
            case 0x1F:
                f_MarkActorOnTombaRadialContact(tomba, e);
                break;
            case 0x65:
                f_ResolveTombaType65ActorContact(tomba, e);
                break;
            case 0x66:
                f_ArmTombaFacingInteraction45(tomba, e);
                break;
            case 0x67: {
                s16 dx = tomba->x - e->x;
                s16 dz = tomba->z - e->z;
                u16 d = SquareRoot0(dx * dx + dz * dz);
                if (tomba->radius + 0xC8 < d) {
                    break;
                }
                if ((u16)(tomba->heightOffset + (tomba->y - e->y + 0x140)) > tomba->height + 0x140) {
                    break;
                }
                e->onGround = 1;
                f_ResolveTombaRadialContactAndSide(tomba, e);
                break;
            }
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
void f_DispatchAttackObjectContacts(void)
{
    Actor *p;
    u8 **l;
    Actor *e;

    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    for (p = g_ActiveWorldActors; p != NULL; p = p->next) {
        if (!(p->flags & 1) || p->hitAngle != 0) {
            continue;
        }
        l = g_ActorListB;
        g_ActorLoopCount_u8 = g_ActorListBCount;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if (e->flags & 1) {
                switch (e->variant) {
                case 0xC:
                    f_ResolveActiveColliderOffsetActorContact(p, e);
                    break;
                case 0x65:
                    f_ResolveActiveColliderType65Contact(p, e);
                    break;
                case 0x12:
                case 0x1F:
                case 0x67:
                    f_ResolveActiveColliderActorContact(p, e, 0);
                    break;
                }
            }
        }
    }
}

extern u8 g_Tomba[];
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void)
{
    Tomba *pl = g_Tomba;
    f_PrepareTombaCollisionFrame(pl);
    switch (pl->flags) {
    case 0:
    case 6:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        if (AS_U32(pl->supportTarget) < 2) {
            f_DispatchTombaObjectContacts(pl);
        }
        break;
    }
    f_DispatchAttackObjectContacts();
}

extern u8 g_InsideWeaponlessInterior;
extern s32 D_1F800184;
extern u16 D_1F800210;
extern u8 g_ActorListBPreviousCount;
extern s32 D_1F800080;
/* Looks for an actor that Tomba can hold on to or stand on. */
s32 f_FindTombaSupportActor(void)
{
    for (g_ActorLoopCount_u8 = g_ActorListBPreviousCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    return D_1F800080;
}

extern u8 g_TombaCutsceneControl;
extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
u8 *f_SpawnTransientEffect();
s16 f_StepWrappedAngleToward();
/* Runs the Tomba-side interior transition sequence: turns Tomba, restores health, normalizes status and
 * clothes, streams the destination resources, queues the transition message, and returns control to the
 * normal action state. */
void f_UpdateEvilPigDoorTombaTransitionSequence(u8 *a) {
    s32 f;
    u8 *e;

    if (a[1] != 0) {
        f_AdvanceActorSkeletalAnimation();
    }
    switch (a[6]) {
    case 0:
        g_TombaCutsceneControl = 0;
        S16_AT(a, 0x7C) = 0x400;
        a[6]++;
        if (a[0x6E] != 0) {
            f_ClearBackItem();
        }
        break;
    case 1: /* turn to the angle +0x7C */
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x20);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[7] = 0;
            a[6]++;
            if (a[0x174] & 8) {
                a[0x18] = 0x20;
                a[0x1A] = 0x20;
                a[0x19] = 0x20;
                a[0xD] |= 0x20;
            }
        }
        break;
    case 2: /* fill his health, one point every 16 frames */
        f = 0;
        if (g_MaxHp == S16_AT(a, 0x16E)) {
            f = 1;
        } else {
            f_GrantPickupHealth(a, 0x10);
            if (!(U16_AT(a, 0x40) & 0xF)) {
                f_PlaySoundEffect(8, 5, 0);
            }
        }
        if (a[0x174] & 8) {
            a[0x18] += 8;
            if ((s8)a[0x18] < 0) {
                a[0xD] &= 0xDF;
                f_ApplyTombaStatusCommand(a, 2);
                f |= 2;
                a[0x18] = 0x80;
            }
            {
                u8 t = a[0x18];
                a[0x1A] = t;
                a[0x19] = t;
            }
        } else {
            f |= 2;
        }
        if (f == 3) {
            a[7] = 0;
            S16_AT(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 3: /* then take away his troubles one by one, each with its own effect */
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 3) {
                f_ApplyTombaStatusCommand(a, 0xA);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 4) {
                f_ApplyTombaStatusCommand(a, 7);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 0x30) {
                f_ApplyTombaStatusCommand(a, 5);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[7] = 0;
            a[6]++;
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    case 6: /* take off special clothes */
        switch (a[7]) {
        case 0: /* start the effect of the change */
            if (S16_AT(a, 0x40) == 0) {
                if (U16_AT(a, 0x17E) & 0x200) {
                    a[0x6F] = 0;
                    g_StoredEquippedClothes = 0;
                    f_ApplyTombaClothesAppearanceAndPhysics(a);
                    f_StopVoicePlayback();
                    f_AdvanceActorSkeletalAnimation(a);
                    e = f_SpawnTransientEffect(0x1E, 0);
                    if (e != NULL) {
                        e[0x28] |= 0x80;
                    }
                    f_PlaySoundEffect(0x37, 0x16, 0x1E);
                    *(u8 **)(a + 0x10) = e;
                    S16_AT(a, 0x40) = 5;
                    a[7]++;
                } else {
                    a[6]++;
                }
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 1:
            if (S16_AT(a, 0x40) == 0) {
                a[1] = 0;
                a[7]++;
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 2:
            if (D_801FE0E0 == 0) {
                a[7]++;
            } else {
                f_StopVoicePlayback();
            }
            break;
        case 3: /* his usual model has to be read from the disc */
            {
            s32 i = U16_AT(a, 0x17E) & 0xF;
            if (f_StartCooperativeDiscRead(D_800ED014, g_CurrentAreaResourceOffsets[i * 2] >> 11, g_CurrentAreaResourceOffsets[i * 2 + 1] - g_CurrentAreaResourceOffsets[i * 2])) {
                a[7]++;
            }
            }
            break;
        case 4:
            if (g_DiscReadPending_s8Array != 0) {
                e = *(u8 **)(a + 0x10);
                if (e != NULL) {
                    e[4] = 2;
                    e[5] = 0;
                }
                f_RebuildTombaAppearanceModelParts(a);
                a[1] = 1;
                f_QueueResourceMessage(0x44, 0x41);
                a[7] = 0;
                a[6]++;
            }
            break;
        }
        break;
    case 7: /* turn back */
        S16_AT(a, 0x7C) = U16_AT(a, 0x140) & 0xFFF;
        a[6]++;
        break;
    case 8:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x80);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[6]++;
        }
        break;
    case 9: /* done */
        g_TombaCutsceneControl = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_ResetTombaControlState(a);
        break;
    }
}

/* Initializes Tomba movement, facing, animation, shadow, and control state for the Evil Pig Doors area. */
void f_InitializeEvilPigDoorTombaState(Tomba *tomba) {
    f_SpawnTombaMovementHintController();
    tomba->active = 1;
    f_UpdateTombaMovementOrientation(tomba);
    tomba->targetYaw = 0;
    tomba->rotZ = 0;
    f_ResetTombaControlState(tomba);
    f_ApplyTombaFacingYaw(tomba);
    f_SetTombaAnimationIfChanged(tomba, 2, 0);
    f_SpawnLinkedActorShadow(tomba);
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos9D04;
extern s16 g_Camera[];
/* Updates the area camera boundary/section state from Tomba's approximate location and position, including
 * the fixed approach used by the central transition. */
void f_UpdateEvilPigDoorAreaCameraBounds(u8 *a)
{
    Tomba *tomba;
    Pos9D04 pos;

    a[0x72] = 0;
    a[0x64] &= 0x7F;
    tomba = g_Tomba;
    if (tomba->zone != 2) {
        if (tomba->x < 0x8FC) {
            a[0x72] = 3;
        } else if (tomba->x >= 0x10CD) {
            a[0x72] = 2;
        }
        return;
    }
    a[0x64] |= 0x80;
    if (tomba->y < -0x398) {
        S16_AT(a, 0xE) = tomba->y;
    } else {
        S16_AT(a, 0xE) = -0x398;
    }
    S16_AT(a, 0xA) = tomba->x;
    S16_AT(a, 0x12) = tomba->z;
    f_ApproachCameraPositionAndRebuildView(a, a + 8);
    pos.x = 0x781;
    pos.y = -0x500;
    pos.z = 0x699;
    if (f_ApproachFixedPosition3D(g_Camera, &pos, 0xE0) != 0) {
        a[0x66] = 3;
    }
}

typedef struct {
    u8 pad0[5];
    u8 x5;
    u8 x6;
    u8 pad7[0x139];
    u16 x140;
    u8 pad142[0x29];
    u8 x16B;
} Area7E80;
extern Area7E80 g_Tomba_Area7E80;
/* Resets Tomba control and marks entry into the weaponless Evil Pig Door interior while initializing shared
 * camera and movement state. */
void f_EnterEvilPigDoorWeaponlessInterior(void)
{
    f_ResetTombaControlState(&g_Tomba_Area7E80);
    g_InsideWeaponlessInterior = 1;
    D_1F800184 = 0;
    g_Tomba_Area7E80.x5 = 0x24;
    g_Tomba_Area7E80.x6 = 0;
    g_Tomba_Area7E80.x16B = 8;
    D_1F800210 = g_Tomba_Area7E80.x140;
}

extern u8 g_CameraState_mode;
/* Clears the weaponless-interior and presentation state, resets Tomba control, and restores the exterior
 * movement axis. */
void f_LeaveEvilPigDoorWeaponlessInterior(void)
{
    Tomba *tomba;

    g_InsideWeaponlessInterior = 0;
    g_CameraState_mode = 0;
    D_1F800184 = 0;
    tomba = g_Tomba;
    tomba->subState = 0x24;
    tomba->subStep = 0;
    tomba->step = 0;
    f_ResetTombaControlState(tomba);
    tomba->forcedOrientation = 0;
}

typedef struct {
    u8 kind, b1, b2, slot;
    s16 x, y, z;
    u8 mode, padB;
    void *cb;
} Spawn;
typedef struct {
    u8 pad[8];
    s16 x, y, z;
} Pos;
typedef struct {
    u8 pad[8];
    s16 count;
    u8 padA[2];
    u8 *list[15];
} Owner;
extern Spawn *g_EvilPigDoorPlacementTablesByScene[];
extern Pos g_SceneState_Pos;
/* Walks one sentinel-terminated A09 placement table, skips already-destroyed indexed statues, allocates
 * surviving actors, and copies position, mode, and lifecycle callback fields. */
void f_SpawnEvilPigDoorActorsFromPlacementTable(Owner *a, s32 sel)
{
    Spawn *e;
    Actor *p;
    a->count = 0;
    e = g_EvilPigDoorPlacementTablesByScene[sel];
    while (e->kind != 0xFF) {
        if (sel == 0 || a->count < 15) {
            switch (e->mode) {
            case 0:
                break;
            case 1:
                g_SceneState_Pos.x = e->x;
                g_SceneState_Pos.y = e->y;
                g_SceneState_Pos.z = e->z;
                break;
            case 2:
                if ((g_GameState.pad1[0x1CC] >> e->slot) & 1) {
                    goto next;
                }
                break;
            }
            p = f_AllocateActor(a, e->kind, e->b1, e->b2);
            if (p != 0) {
                POS_X(p) = e->x << 16;
                POS_Y(p) = e->y << 16;
                POS_Z(p) = e->z << 16;
                p->subtype = e->slot;
                p->rotX = 0;
                p->rotY = 0;
                p->rotZ = 0;
                p->callback = e->cb;
                if (sel != 0) {
                    a->list[a->count] = p;
                    a->count++;
                }
            }
        }
    next:
        e++;
    }
}

extern ClutCycle D_8010E0DC[];
extern s8 D_8010E5FC[];
extern u8 g_TimeStopped;
/* Initializes or advances nine table-driven 16x1 VRAM animation strips used by the Evil Pig Doors scene. */
void f_UpdateEvilPigDoorAnimatedTextures(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 8;
        p = &D_8010E5FC[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    e = D_8010E0DC;
    for (i = 0; i < 9; i++, e++) {
        if (--D_8010E5FC[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_8010E5FC[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Initializes the Evil Pig Doors placement actors, animated VRAM strips, and audio mix, advances the texture
 * animation, and retires the scene controller on teardown. */
void f_UpdateEvilPigDoorSceneController(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnEvilPigDoorActorsFromPlacementTable(a, 0);
        f_UpdateEvilPigDoorAnimatedTextures(0);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        break;
    case 1:
        f_UpdateEvilPigDoorAnimatedTextures(1);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController();
        break;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *part[8];
} A9A228;
extern u8 D_8010E15C[][2];
extern u16 *D_8010E158[];
extern s16 g_FreeModelPartCount;
u8 *f_AllocateActorModelPart();
/* Builds and updates a mode-selected multipart Evil Pig Door prop from compact model-part tables, retiring it
 * when its lifecycle reaches cleanup. */
void f_UpdateEvilPigDoorMultipartPropActor(A9A228 *a)
{
    u16 *d;
    s32 i;

    switch (((u8 *)a)[4]) {
    case 0:
        ((u8 *)a)[8] = D_8010E15C[((u8 *)a)[3]][0];
        if (g_FreeModelPartCount < ((u8 *)a)[8]) {
            ((u8 *)a)[4] = 3;
            break;
        }
        ((u8 *)a)[9] = ((u8 *)a)[8];
        ((u8 *)a)[0xD] = 0;
        ((u8 *)a)[0xB] = 0;
        ((u8 *)a)[4]++;
        d = D_8010E158[((u8 *)a)[3]];
        for (i = 0; i < ((u8 *)a)[8]; i++) {
            a->part[i] = f_AllocateActorModelPart();
            S16_AT(a->part[i], 6) = *d++;
            S16_AT(a->part[i], 0) = *d++;
            S16_AT(a->part[i], 2) = *d++;
            S16_AT(a->part[i], 4) = *d++;
            S16_AT(a->part[i], 8) = *d++;
            S16_AT(a->part[i], 0xA) = *d++;
            S16_AT(a->part[i], 0xC) = *d++;
            f_SetActorPartModel(a->part[i], 0xC, (s16)*d++);
        }
        break;
    case 1:
        ((u8 *)a)[1] = 1;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800BFA40;
extern u8 g_SceneState_u8Array[];
extern u8 g_Tomba_facing;
extern u8 g_GameplayPhase;
static inline s32 DoorReject_a3ec(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_QueueResourceMessage(0x34, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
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
/* Runs the interior entrance door state machine: close, wait for interaction, open or reject entry, and
 * request warp 0x0120 after the Flame plate cutscene requirement is met. */
void f_UpdateEvilPigInteriorEntranceDoorSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x40) = 0xF;
        a[5]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (D_800BFA40 < 3) {
                a[5] = 5;
            } else {
                a[5]++;
                g_ScriptedInteractionMode = 2;
                f_PlaySoundEffect(0x17, 0, 0xF);
            }
        }
        break;
    case 4:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5] = 6;
            g_GameplayPhase = 0;
            g = g_SceneState_u8Array;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x120;
        }
        break;
    case 5:
        if (DoorReject_a3ec(a) != 0) {
            a[5] = 3;
        }
        break;
    case 6:
        break;
    }
}

typedef struct { s16 x, y, z; u8 b6, b7; s16 h8, hA; } DoorEnt;
extern u8 D_8010E160[];
extern DoorEnt D_8010E164[];
/* Initializes, renders, and retires mode-selected Evil Pig interior entrance actors; mode zero dispatches the
 * interactive entrance-door transition. */
void f_UpdateEvilPigInteriorEntranceDoorActor(Actor *actor)
{
    u8 *t;
    u8 k;

    switch (actor->state) {
    case 0:
        t = D_8010E160;
        if (f_InitializeSinglePartActorModel(actor, 0xC, t[actor->subtype * 2]) != 0) {
            break;
        }
        actor->unkBF = 1;
        actor->unk50 = 0;
        actor->state++;
        actor->poolFlags |= 0x80;
        actor->unk5A = actor->rotY;
        k = t[actor->subtype * 2 + 1];
        if (k != 0) {
            actor->zone = k;
            actor->unk60 = D_8010E164[actor->subtype].x - actor->x;
            actor->unk62 = D_8010E164[actor->subtype].y;
            actor->unk64 = D_8010E164[actor->subtype].z - actor->z;
            actor->contactSide = D_8010E164[actor->subtype].b6;
            actor->width = D_8010E164[actor->subtype].h8;
            actor->radius = actor->width / 2;
            actor->height = D_8010E164[actor->subtype].hA;
            actor->heightOffset = actor->height / 2;
            actor->flags = 1;
        }
        actor->onGround = 0;
        if (actor->subtype == 0) {
            actor->animation = 0;
            actor->unkBF = 1;
            actor->unk50 = -0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            actor->flags = 2;
        }
        break;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateEvilPigInteriorEntranceDoorSequence(actor);
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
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

typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
extern s16 g_GroundYaw;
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
typedef struct {
    u8 b[6][4];
} FlickerTbl;
typedef struct {
    s16 x, y, z, pad;
} SVec4;
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} PartList;
/* Allocates the three-part Evil Pig gate model, initializes collision dimensions and transforms, resolves its
 * terrain pose, and returns whether initialization failed. */
s32 f_InitializeEvilPigGateModel(DoorActor *a, s16 *d) {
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
    y = g_GroundPitch;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    S16_AT(a->parts[0], 0xA) = S16_AT(a->b, 0x7C);
    return 0;
}

/* Matches a gate against the active travel-area list, suppresses destroyed gates, initializes its model, and
 * selects open/closed behavior from current area and persistent gate bits. */
void f_ConfigureEvilPigGateForCurrentArea(Actor *actor, s32 b) {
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
    if (f_InitializeEvilPigGateModel(actor, b) != 0) {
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

extern u8 D_800BF841;
extern u8 D_800E806E;
extern u16 D_1F8000D6;
/* Runs the letterboxed gate-opening presentation, rotates the paired door parts, records the indexed
 * opened-gate bit, and restores the camera. */
void f_UpdateEvilPigGateOpeningSequence(u8 *a) {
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

/* Handles contact with an open Evil Pig gate, moves Tomba through the gate while fading presentation state,
 * and requests the gate-indexed destination warp. */
void f_UpdateEvilPigGateWarpSequence(Actor *actor) {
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

typedef struct { u8 pad[0x3A]; s16 x; s16 p1; s16 y; s16 p2; s16 z; } S8008;
extern u8 g_InteriorTransitionGate;
extern u16 g_FrameCounter;
extern S8008 g_CameraState_S8008;
/* Records the indexed destroyed-gate bit, focuses the destruction camera, emits multipart break effects, and
 * restores the normal camera after the timed presentation. */
void f_UpdateEvilPigGateDestructionSequence(u8 *a, u16 *b)
{
    s16 v[6];
    u8 *e;
    u8 *pos;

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
            g_Camera[1] = b[0];
            g_Camera[3] = b[1];
            g_Camera[5] = b[2];
            g_CameraState_S8008.x = b[3];
            g_CameraState_S8008.y = b[4];
            g_CameraState_S8008.z = b[5];
            g_Tomba[4] = 4;
            g_Tomba[5] = 0x21;
            g_Tomba[6] = 0;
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
            v[1] = S16_AT(a, 0x2E);
            v[3] = S16_AT(a, 0x32) + 0x80;
            v[5] = S16_AT(a, 0x36);
            e = f_SpawnTransientEffectAtFixedPosition(0x15, v, -0x32);
            e[0x28] |= 0x80;
            e = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            e[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), v, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            pos = a + 0x2C;
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), pos, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = S16_AT(PTR_AT(a, 0xC4), 0x2C);
            v[1] = S16_AT(PTR_AT(a, 0xC4), 0x30) + 0x80;
            v[1] = S16_AT(PTR_AT(a, 0xC4), 0x34);
            e = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            e[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC4), 0x40), pos, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC4), 0x40), pos, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = S16_AT(PTR_AT(a, 0xC8), 0x2C);
            v[1] = S16_AT(PTR_AT(a, 0xC8), 0x30) + 0x80;
            v[1] = S16_AT(PTR_AT(a, 0xCC), 0x34);
            e = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            e[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC8), 0x40), pos, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC8), 0x40), pos, 0x600, 0x18);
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

typedef struct { s16 x, y, w, h; } RECT16;
typedef struct {
    u8 *seq;
    u8 *data;
    s16 x, y;
} TexAnim;
extern TexAnim D_8010E260[];
extern s8 D_8010E608[];
/* Initializes or advances the single table-driven 16x1 VRAM animation strip used by the Evil Pig gate actor. */
void f_UpdateEvilPigGateAnimatedTexture(s32 run)
{
    RECT16 r;
    s32 i;
    u8 *p;
    u8 *d;
    TexAnim *e;
    if (run == 0) {
        for (i = 0; i < 1; i++) {
            D_8010E608[i] = 0;
        }
        return;
    }
    e = D_8010E260;
    for (i = 0; i < 1; i++, e++) {
        if (--D_8010E608[i] <= 0) {
            if (e->seq[0] == 0xFF) {
                e->seq -= e->seq[1];
            }
            p = e->seq;
            d = e->data + p[0] * 32;
            D_8010E608[i] = p[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 0x10;
            r.h = 1;
            LoadImage(&r, d);
            e->seq += 2;
        }
    }
}

extern u8 D_8010E28C[];
/* Locks Tomba into the first-visit scripted gate presentation, runs its actor script, records the
 * current-area handoff, and unlocks door bits 1 through 4 when complete. */
s32 f_RunEvilPigGateUnlockIntroduction(Actor *actor)
{
    Tomba *pl = g_Tomba;
    u8 *g;

    switch (actor->step) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 1;
            actor->subStep = 0;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        switch (actor->subStep) {
        case 0:
            g_TombaCutsceneControl = 0;
            pl->state = 4;
            pl->subState = 0x3B;
            pl->step = 0;
            pl->subStep = 0;
            f_ResetTombaControlState(pl);
            f_SetTombaAnimationIfChanged(pl, 2, 5);
            actor->subStep++;
            break;
        case 1:
            if (g_TombaCutsceneControl != 0) {
                actor->step = 2;
                actor->subStep = 0;
            }
            break;
        }
        break;
    case 2:
        actor->step++;
        f_BeginScriptedInteractionAudio(1, 4);
        f_InitializeActorScript(actor, 0, D_8010E28C);
        actor->scriptStatus = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            g = (u8 *)&g_GameState;
            g[3] = 1;
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            g[0x16B] |= 0x1E;
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { u16 lo; s16 hi; } Half;
extern u8 D_8010E26C[];
extern s32 D_800BF860_s32;
/* Main Evil Pig gate lifecycle. It initializes area-specific open/closed state, dispatches warp or
 * first-visit behavior, advances gate textures and transforms, renders, and cleans up. */
void f_UpdateEvilPigGateActor(Actor *actor)
{
    Half v[3];
    u8 *g;

    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            f_UpdateEvilPigGateAnimatedTexture(0);
            actor->unkBF = 0xF0;
            actor->unk7E = 0x1C;
            actor->unk7C = 0x400;
            actor->flags = 1;
            S16_AT(actor, 0x7A) = 0x63;
            actor->subState++;
        case 1:
            f_ConfigureEvilPigGateForCurrentArea(actor, D_8010E26C);
            break;
        case 2:
            g = (u8 *)&g_GameState;
            if (g[0x1D1] == 0) {
                actor->state = 4;
                actor->subState = 0;
                S16_AT(actor->parts[1], 0xA) = 0x800;
                S16_AT(actor->parts[2], 0xA) = 0x800;
                v[0].hi = actor->x;
                v[1].hi = actor->y;
                v[2].hi = actor->z - 0x320;
                D_800BF860_s32 = f_SpawnTransientEffectAtFixedPosition(0xA03, v, -0x3C);
            } else if ((g[0x1CD] & 0x1F) == 0x1F) {
                actor->state = 1;
                actor->subState = 0;
                actor->behaviour = 1;
                S16_AT(actor->parts[1], 0xA) = 0x800;
                S16_AT(actor->parts[2], 0xA) = 0x800;
            } else {
                actor->state = 1;
                actor->subState = 0;
                actor->behaviour = 0;
            }
            actor->step = 0;
            break;
        }
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            if (actor->subState == 0) {
                actor->subState = 1;
                actor->variant = 0x1F;
            }
            break;
        case 1:
            f_UpdateEvilPigGateWarpSequence(actor);
            break;
        case 2:
            break;
        }
        f_UpdateEvilPigGateAnimatedTexture(1);
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorScaledModelTransforms(actor);
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    case 4:
        if (f_RunEvilPigGateUnlockIntroduction(actor) != 0) {
            actor->state = 1;
            actor->subState = 0;
            actor->step = 0;
        }
        f_UpdateEvilPigGateAnimatedTexture(1);
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorScaledModelTransforms(actor);
        break;
    }
}

extern s16 D_801003F8;
/* Script callback that configures the fixed camera target behind an Evil Pig statue and completes after the
 * shared camera reaches presentation state 3. */
s32 f_SetupEvilPigStatueCameraCallback(u8 *a)
{
    CameraState *c;
    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        f_SetCameraMode(1);
        c = &g_CameraState;
        c->unk6E = 0x80;
        c->unk70 = 0x400;
        c->unk6C = D_801003F8 * 5;
        c->focusX = *(s16 *)(a + 0x2E);
        c->focusY = *(s16 *)(a + 0x32) + 0x140;
        c->focusZ = *(s16 *)(a + 0x36) - 0x190;
        goto end;
    case 1:
        if (D_800E806E == 3) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

extern u8 g_Tomba_x[];
/* Script callback that switches the shared camera to Tomba with the nearer timing/zoom parameters. */
s32 f_FocusEvilPigStatueCameraOnTombaNear(void)
{
    CameraState *c = &g_CameraState;
    c->mode = 2;
    c->unk6E = 0x80;
    c->unk70 = 0x400;
    c->unk6C = D_801003F8 * 5;
    f_SetCameraFocusPosition(g_Tomba_x);
    return 1;
}

/* Script callback that switches the shared camera to Tomba with the farther timing/zoom parameters. */
s32 f_FocusEvilPigStatueCameraOnTombaFar(void)
{
    CameraState *c = &g_CameraState;
    c->mode = 1;
    c->unk6E = 0x80;
    c->unk70 = 0x400;
    c->unk6C = D_801003F8 * 7;
    f_SetCameraFocusPosition(g_Tomba_x);
    return 1;
}

extern u8 *f_SpawnTransientEffectAtFixedPosition();
/* Script callback that raises the linked statue effect, spawns its arrival actor, waits through a short
 * timer, and reports completion. */
s32 f_RunRemainingEvilPigStatueRiseCallback(u8 *a) {
    u8 *s = g_SceneState_u8Array;
    u8 *o = PTR_AT(s, 0x58);
    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        S16_AT(a, 0x40) = 0xA;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[0x78]++;
            PTR_AT(s, 0x5C) = f_SpawnTransientEffectAtFixedPosition(0xA00, a + 0x2C, 0);
            S16_AT(a, 0x40) = 0x1E;
        } else {
            U16_AT(o, 0x30) += 0x10;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            return 1;
        }
        break;
    default:
        goto ret;
    }
ret:
    return 0;
}

typedef struct { u8 pad[0x5C]; u8 *p5C; } Bf808;
extern Bf808 g_SceneState_Bf808;
extern u8 *D_800BF864;
extern u8 D_800E807E;
/* Script callback that replaces the linked arrival effect, holds the shared presentation flag for 90 frames,
 * then retires the effect and reports completion. */
s32 f_RunRemainingEvilPigStatueBurstCallback(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        D_800E807E = 1;
        g_SceneState_Bf808.p5C[4] = 3;
        g_SceneState_Bf808.p5C = (u8 *)f_SpawnTransientEffectAtFixedPosition(0xA01, a + 0x2C, 0);
        f_PlaySoundEffect(0x37, -20, 0);
        *(s16 *)(a + 0x40) = 90;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            D_800E807E = 0;
            D_800BF864[4] = 3;
            return 1;
        }
        return 0;
    }
    return 0;
}

extern u8 *D_800BF860;
/* Script callback that raises the linked statue actor until it crosses the target height, requests its
 * retirement, and waits for cleanup. */
s32 f_RunRemainingEvilPigStatueLiftCallback(u8 *a)
{
    u8 *s = D_800BF860;
    switch (a[0x78]) {
    case 0:
        if (*(s16 *)(s + 0x30) > *(s16 *)(a + 0x36)) {
            a[0x78]++;
            s[4] = 2;
            f_PlaySoundEffect(0x37, 0x16, 0);
        }
        goto step;
    case 1:
        if (s[4] == 3) {
            return 1;
        }
    step:
        *(s16 *)(s + 0x30) += 0x20;
    default:
        return 0;
    }
}

/* Rotates the paired door model parts toward closed and reports completion, playing the closing sound at the
 * endpoint. */
s32 f_CloseRemainingEvilPigStatueDoorParts(u8 *a)
{
    s16 *p = *(s16 **)(a + 0xC4);
    if (p[5] == 0) {
        f_PlaySoundEffect(0x18, -0xC, 0);
        return 1;
    }
    p[5] -= 0x40;
    (*(s16 **)(a + 0xC8))[5] += 0x40;
    return 0;
}

extern s16 D_8010E398[];
/* Uses statue mode as an index into event IDs 0x32 through 0x36, starting the matching Evil Pig plate event
 * after actor presentation state 3 and waiting for event presentation completion.\n\nEvent ownership atlas:
 * starts 0x32 The Evil Flame Pig Plate!, 0x33 The Evil Ice Pig Plate!, 0x34 The Evil Ghost Pig Plate!, 0x35
 * The Evil Earth Pig Plate!, 0x36 The Evil Water Pig Plate!. */
s32 f_StartOrWaitForIndexedEvilPigPlateEvent(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (g_GameState.pad1[D_8010E398[actor->subtype] + 0x43] != 0) {
            return 1;
        }
        actor->step = 1;
        return 0;
    case 1:
        if (actor->hitAngle == 3) {
            actor->step = 2;
            f_StartEvent(D_8010E398[actor->subtype]);
            return 0;
        }
        if (g_GameState.pad1[D_8010E398[actor->subtype] + 0x43] != 0) {
            return 1;
        }
        break;
    case 2:
        if (f_IsEventPresentationComplete() != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { u16 xl, xh, yl, yh, zl, zh; } Pos6;
extern u8 g_CameraState_u8Array[];
/* Runs the Flame plate-specific camera and break effects once its cutscene state reaches 2, retires the
 * linked actor, and advances the shared Flame plate cutscene state to 3. */
void f_UpdateEvilFlamePigPlateDestructionPresentation(u8 *a) {
    u8 *c;
    u8 *l;
    Pos6 v;
    switch (a[7]) {
    case 0:
        if (D_800BFA40 == 2) {
            a[7] = 1;
            S16_AT(a, 0x40) = 8;
            f_SetCameraMode(2);
            c = g_CameraState_u8Array;
            S16_AT(c, 0x6E) = 0xC0;
            S16_AT(c, 0x70) = 0x300;
            S16_AT(c, 0x6C) = D_801003F8 * 4;
            U16_AT(c, 0x3A) = U16_AT(a, 0x2E);
            U16_AT(c, 0x3E) = U16_AT(a, 0x32) - S16_AT(a, 0x84) / 2;
            U16_AT(c, 0x42) = U16_AT(a, 0x36);
            f_PlaySoundEffect(0x2D, -0x11, 0x14);
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x3C;
            a[7]++;
            v.xh = U16_AT(a, 0x2E);
            v.yh = U16_AT(a, 0x32) - S16_AT(a, 0x84) / 2;
            v.zh = U16_AT(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x37, &v, -0x20);
            f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC0), 0x40), &v, 0x300, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC0), 0x40), a + 0x2C, 0x300, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            l = *(u8 **)(a + 0x10);
            if (l != 0) {
                l[4] = 3;
            }
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            a[4] = 3;
            D_800BFA40 = 3;
        }
        a[1] = 0;
        break;
    }
}

extern u8 D_800BFA41;
extern s16 D_8010E3A4[];
u8 *f_SpawnTransientEffectAtShortPosition();
/* Activates when the remaining-statue counter matches the indexed threshold, drops the statue into place,
 * spawns its linked effect actor, and reports completion after the arrival delay. */
s32 f_UpdateRemainingEvilPigStatueArrivalSequence(u8 *a) {
    u8 *c;
    u8 *n;
    s16 *q;
    Pos6 v;
    switch (a[6]) {
    case 0:
        a[1] = 0;
        if (D_800BFA41 != D_8010E3A4[a[3]]) {
            return 0;
        }
        a[0x18] = a[0x19] = a[0x1A] = 0xFF;
        S16_AT(a, 0x4A) = 0;
        a[6]++;
        a[0xD] |= 2;
        U16_AT(a, 0x60) = U16_AT(a, 0x32);
        U16_AT(a, 0x32) -= 0x258;
        c = g_CameraState_u8Array;
        U16_AT(c, 0x3A) = U16_AT(a, 0x2E);
        U16_AT(c, 0x3E) = U16_AT(a, 0x60) - S16_AT(a, 0x84) / 2;
        U16_AT(c, 0x42) = U16_AT(a, 0x36);
        break;
    case 1:
        if (S16_AT(a, 0x4A) < 0x3000) {
            U16_AT(a, 0x4A) += 0x200;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x60)) {
            return 0;
        }
        U16_AT(a, 0x32) = U16_AT(a, 0x60);
        n = f_SpawnTransientEffectAtShortPosition(0xA02, 0, 0);
        if (n != 0) {
            n[3] = a[3] + 1;
            U16_AT(n, 0x2C) = U16_AT(a, 0x2E);
            U16_AT(n, 0x2E) = U16_AT(a, 0x32) - 0x96;
            U16_AT(n, 0x30) = U16_AT(a, 0x36);
            q = (s16 *)(n + 0x50);
            if (a[3] == 0) {
                q[0] = 0x780;
                q[1] = -0x338;
                q[2] = 0x900;
            } else {
                q[0] = 0xD00;
                q[1] = -0x4E9;
                q[2] = 0xCED;
            }
            *(u8 **)(a + 0x10) = n;
        }
        S16_AT(a, 0x40) = 8;
        a[6]++;
        D_800E807E = 4;
        a[0xD] &= ~2;
        v.xh = U16_AT(a, 0x2E);
        v.yh = U16_AT(a, 0x32);
        v.zh = U16_AT(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0, &v, -0x40);
        v.xh = U16_AT(a, 0x2E) + 0x40;
        f_SpawnTransientEffectAtFixedPosition(0, &v, -0x40);
        v.xh = U16_AT(a, 0x2E) - 0x40;
        f_SpawnTransientEffectAtFixedPosition(0, &v, -0x40);
        f_PlaySoundEffect(0x32, -0xE, 0);
        return 0;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            D_800E807E = 0;
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern s16 D_8010E38C[];
/* Main five-statue lifecycle. It suppresses destroyed statue bits, selects event/presentation state, spawns
 * the linked visual actor, waits for indexed plate events, and dispatches the Flame-specific destruction
 * presentation. */
void f_UpdateEvilPigStatueActor(Actor *actor)
{
    u8 *g;
    u8 *p;

    switch (actor->state) {
    case 0:
        g = (u8 *)&g_GameState;
        if ((g[0x1CD] >> actor->subtype) & 1) {
            actor->state = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_8010E38C[actor->subtype]) != 0) {
            break;
        }
        actor->radius = 0x118;
        actor->width = 0x230;
        actor->flags = 1;
        actor->heightOffset = 0x172;
        actor->height = 0x172;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->unk60 = 0;
        actor->state++;
        if (g[0x1D1] == 0) {
            actor->subState = 0;
            break;
        }
        if (g[D_8010E398[actor->subtype] + 0x44] != 0) {
            actor->subState = 2;
            actor->flags = 2;
        } else {
            actor->subState = 1;
        }
        p = f_SpawnTransientEffectAtShortPosition(0xA02, 0, 0);
        if (p == NULL) {
            break;
        }
        p[3] = actor->subtype + 1;
        S16_AT(p, 0x2C) = actor->x;
        S16_AT(p, 0x2E) = actor->y - 0x96;
        S16_AT(p, 0x30) = actor->z;
        {
            s16 *q = (s16 *)(p + 0x50);

            if (actor->subtype == 0) {
                q[0] = 0x780;
                q[1] = -0x338;
                q[2] = 0x900;
            } else {
                q[0] = 0xD00;
                q[1] = -0x4E9;
                q[2] = 0xCED;
            }
        }
        AS_PTR(actor->linked) = p;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        switch (actor->subState) {
        case 0:
            if (f_UpdateRemainingEvilPigStatueArrivalSequence(actor) != 0) {
                actor->step = 0;
                actor->subState++;
            }
            break;
        case 1:
            if (f_StartOrWaitForIndexedEvilPigPlateEvent(actor) != 0) {
                actor->step = 0;
                actor->flags = 2;
                actor->subState++;
            }
        case 2:
            if (actor->subtype == 0) {
                f_UpdateEvilFlamePigPlateDestructionPresentation(actor);
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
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

/* Waits for remaining-statue phase 6, initializes the Flame plate camera focus, fades the plate model in, and
 * reports when the fade is complete. */
s32 f_FadeInEvilFlamePigPlateActor(Actor *actor)
{
    u8 *t;

    switch (actor->step) {
    case 0:
        if (D_800BFA41 != 6) {
            return 0;
        }
        actor->step = 1;
        t = g_CameraState_u8Array;
        actor->tintR = 0xFF;
        actor->tintG = 0xFF;
        actor->tintB = 0xFF;
        actor->renderMode |= 2;
        *(s16 *)(t + 0x70) = 0x500;
        *(s16 *)(t + 0x3A) = S16_AT(actor, 0x2E);
        *(s16 *)(t + 0x3E) = AS_U16(actor->y) - S16_AT(actor, 0x84) / 2;
        *(s16 *)(t + 0x42) = S16_AT(actor, 0x36);
        f_PlaySoundEffect(0x38, 0x12, 0);
        return 0;
    case 1:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->tintR -= 8;
        actor->tintG -= 8;
        actor->tintB -= 8;
        if ((s8)actor->tintR < 0) {
            return 0;
        }
        actor->renderMode &= ~2;
        return 1;
    }
    return 0;
}

typedef struct { s16 pad; s16 x; s16 pad2; s16 y; s16 pad3; s16 z; } PosV;
extern u8 g_UsingItem;
extern u8 g_Tomba_clothes;
extern u8 D_8010E3B0[];
extern u8 D_8010E3FC[];
/* f_RunEvilFlamePigPlateInteractionScript, inlined */
static inline s32 inl_8010CBB0(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        if (g_UsingItem != 0) {
            return 0;
        }
        if (actor->onGround == 0) {
            break;
        }
        g = (u8 *)&g_GameState;
        if (g[0x76] == 0) {
            f_StartEvent(0x32);
        }
        if (g[0x1D0] != 0) {
            return 0;
        }
        actor->step++;
        f_BeginScriptedInteractionAudio(1, 4);
        g[0x1D0] = 1;
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, 0, D_8010E3B0);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}
/* f_RunEvilFlamePigPlateCleanupScript, inlined */
static inline s32 inl_8010CCD8(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_InitializeActorScript(actor, 0, D_8010E3FC);
        actor->scriptStatus = 1;
        goto end;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
            f_EndScriptedInteractionAudio();
            return 1;
        }
    end:
    default:
        return 0;
    }
}
/* Main Flame plate lifecycle. It fades the plate in, starts event 0x32 on contact, destroys statue bit 0 only
 * while Flame Pig clothes 0x12 are equipped, waits for event presentation, and runs the cleanup
 * script.\n\nEvent ownership atlas: starts 0x32 The Evil Flame Pig Plate!; completes 0x32 The Evil Flame Pig
 * Plate!. */
void f_UpdateEvilFlamePigPlateActor(Actor *actor)
{
    PosV v;

    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 6) != 0) {
                break;
            }
            actor->radius = 0x50;
            actor->width = 0xA0;
            actor->heightOffset = 0x140;
            actor->height = 0x140;
            actor->rotX = 0;
            actor->rotY = 0x400;
            actor->rotZ = 0;
            actor->hitAngle = 0;
            actor->onGround = 0;
            actor->subState++;
            break;
        case 1:
            if (f_FadeInEvilFlamePigPlateActor(actor) != 0) {
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
                actor->flags = 1;
            }
            break;
        }
        break;
    case 1:
        inl_8010CBB0(actor);
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->hitAngle = 0;
        actor->onGround = 0;
        break;
    case 2:
        switch (actor->step) {
        case 0:
            if (g_Tomba_clothes != 0x12) {
                actor->flags = 1;
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
                actor->onGround = 0;
                if (f_TestAndQueueActorForRender(actor) != 0) {
                    f_UpdateActorUnscaledModelTransforms(actor);
                }
                break;
            }
            actor->step = 1;
            f_UpdateEvent(0x32);
            {
                u8 *g = (u8 *)&g_GameState;
                g[0x1CD] |= 1 << actor->subtype;
            }
            f_SetCameraMode(8);
            v.x = actor->x;
            v.y = actor->y - actor->heightOffset / 2;
            v.z = actor->z;
            f_SetCameraFocusPosition(&v);
            f_SpawnTransientEffectAtFixedPosition(0x37, &v, -0x20);
            f_SpawnEffectTemplateInstances(*(void **)(actor->parts[0] + 0x40), &v, 0x700, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(void **)(actor->parts[0] + 0x40), POS(actor), 0x700, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_PlaySoundEffect(0x2D, -0xC, 0x14);
            break;
        case 1:
            if (g_UsingItem != 0) {
                break;
            }
            actor->step = 2;
            f_BeginScriptedInteractionAudio(1, 4);
            break;
        case 2:
            if (f_IsEventPresentationComplete() != 0) {
                f_RestorePreviousCameraMode();
                actor->state = 4;
                actor->subState = 0;
                actor->step = 0;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    case 4:
        inl_8010CCD8(actor);
        break;
    }
}

/* Recovered stackless script callback that focuses the shared camera above the Flame plate actor and reports
 * completion when camera presentation state reaches 3. */
s32 f_SetupEvilFlamePigPlateCameraCallback(u8 *a)
{
    CameraState *c;
    switch (a[0x78]) {
    case 0:
        c = &g_CameraState;
        a[0x78]++;
        c->mode = 1;
        c->unk6E = 0xC0;
        c->unk70 = 0x680;
        c->unk6C = D_801003F8 * 4;
        c->focusX = *(s16 *)(a + 0x2E) - 0xC8;
        c->focusY = *(s16 *)(a + 0x32) - *(s16 *)(a + 0x84) / 2;
        c->focusZ = *(s16 *)(a + 0x36);
        goto end;
    case 1:
        if (D_800E806E == 3) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

/* Starts Flame plate event 0x32 on contact, begins its interaction script when no item is being used and no
 * prior plate cutscene is active, and reports script completion.\n\nEvent ownership atlas: starts 0x32 The
 * Evil Flame Pig Plate!. */
s32 f_RunEvilFlamePigPlateInteractionScript(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        if (g_UsingItem != 0) {
            return 0;
        }
        if (actor->onGround == 0) {
            break;
        }
        g = (u8 *)&g_GameState;
        if (g[0x76] == 0) {
            f_StartEvent(0x32);
        }
        if (g[0x1D0] != 0) {
            return 0;
        }
        actor->step++;
        f_BeginScriptedInteractionAudio(1, 4);
        g[0x1D0] = 1;
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, 0, D_8010E3B0);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

/* Runs the Flame plate cleanup actor script, moves the actor into destruction lifecycle state 3, and reports
 * completion. */
s32 f_RunEvilFlamePigPlateCleanupScript(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_InitializeActorScript(actor, 0, D_8010E3FC);
        actor->scriptStatus = 1;
        goto end;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
            f_EndScriptedInteractionAudio();
            return 1;
        }
    end:
    default:
        return 0;
    }
}

void f_UpdateAreaEffect00(Actor *actor)
{
    s16 *q = (s16 *)((u8 *)&actor->unk50);
    s32 i;
    s32 t;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        for (i = 0; i < 0x1C; i++) {
            q[i] = (rand() & 0xFFF) + 0x320;
        }
        actor->unk4E = 0x4000;
        S32_AT(actor, 0x50) = 0x3C;
    case 1:
        t = S32_AT(actor, 0x50)--;
        if (t == 0) {
            actor->state = 2;
        }
    case 2:
        actor->active = 1;
        for (i = 0; i < 0x1C; i++) {
            q[i] -= 0x66;
            if (q[i] < 0) {
                if (actor->state == 1) {
                    q[i] = (rand() & 0xFFF) + 0x320;
                } else {
                    q[i] = 0;
                }
            }
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SVec_cec4;
extern s32 D_8010E534_s32Array[];
extern s32 D_1F800084_s32;
extern s32 D_1F800088;
extern s32 D_1F800090_s32;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawAreaEffect00(u8 *a)
{
    u8 *a_p = a;
    SVec_cec4 v;
    s32 seed = 0xFEDCBA9;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    u16 *b = (u16 *)(a_p + 0x50);
    s32 *tbl;
    s32 i;
    s32 a1, a2, s;
    s32 m;
    s32 k;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    i = 0;
    tbl = D_8010E534_s32Array;
    for (; i < 28; i++) {
        a1 = seed;
        seed = seed * 5 + 1;
        a2 = seed;
        seed = seed * 5 + 1;
        m = b[i] << 16;
        s = rcos(a1);
        v.x = (rcos(a2) * s) >> 12;
        v.z = (rsin(a2) * s) >> 12;
        v.y = rsin(a1);
        v.x = (v.x * (m >> 16)) >> 12;
        v.y = (v.y * (m >> 16)) >> 12;
        v.z = (v.z * (m >> 16)) >> 12;
        v.x += *(u16 *)(a_p + 0x2C);
        v.y += *(u16 *)(a_p + 0x2E);
        v.z += *(u16 *)(a_p + 0x30);
        k = m >> 19;
        if (k >= 0x100) {
            k = 0xFF;
        }
        LDV0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
            *p90 = k << 4;
            *p88 = *p84;
            f_DrawProjectedSpriteDefinitionStream(tbl, tbl[-1]);
        }
    }
}

typedef struct { s16 x, y, z, pad; } SVec_d0b0;
void f_DrawAreaEffect01(u8 *a)
{
    u8 *a_p = a;
    SVec_d0b0 v;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    s32 *tbl;
    s32 j, n, step, k;
    s32 sj, cj, c, sn, rad, t;
    s16 m;
    s32 ph;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    ph = g_FrameCounter;
    j = 0;
    tbl = D_8010E534_s32Array;
    for (; j < 0x800; j += 0x100) {
        sj = rcos(j);
        cj = rsin(j);
        t = cj >> 8;
        if (t <= 0) {
            step = 0x1000;
        } else {
            step = 0x1000 / t;
        }
        for (n = 0; n + step < 0x1000; n += step) {
            c = rcos(n + ph);
            sn = rsin(n + ph);
            m = *(u16 *)(a_p + 0x4E);
            rad = (cj * m) >> 12;
            v.y = (sj * m) >> 12;
            v.x = (c * rad) >> 12;
            v.z = (sn * rad) >> 12;
            v.x += *(u16 *)(a_p + 0x2C);
            v.y += *(u16 *)(a_p + 0x2E);
            v.z += *(u16 *)(a_p + 0x30);
            if (m < 0x1F4) {
                k = 0xFF - (m >> 1);
                if (k < 0) {
                    k = 0;
                }
                k <<= 4;
            } else {
                k = (m - 0x1F4) << 4;
                if (k > 0x1000) {
                    k = 0x1000;
                }
            }
            LDV0(&v);
            if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
                *p88 = *p84;
                *p90 = k + (rand() & 0x3FF);
                f_DrawProjectedSpriteDefinitionStream(tbl, tbl[-1]);
            }
        }
    }
}

typedef struct { s16 x, y, z, pad; } SVec_d30c;
typedef struct { s32 x, y, z; } LVec_d30c;
extern u8 D_8009DC90[];
extern s32 D_8009DC8C;
void f_DrawAreaEffect02(u8 *a)
{
    u8 *a_p = a;
    SVec_d30c v;
    s32 dx, dy, dz;
    u32 t;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    s16 *b = (s16 *)(a_p + 0x50);
    u8 *tbl = D_8009DC90;
    s32 seed;
    s32 i;
    s32 ang, c, s1, s2, q, x;
    u32 n;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    seed = 0xFEDCBA97;
    i = 0;
    dx = b[0] - *(s16 *)(a_p + 0x2C);
    dy = b[1] - *(s16 *)(a_p + 0x2E);
    dz = b[2] - *(s16 *)(a_p + 0x30);
    for (; i < 0x1000; i += 0x7C) {
        t = g_FrameCounter;
        ang = (i - (t << 4) + (a_p[3] << 8)) & 0xFFF;
        n = (((i * 773 + (t << 7)) & 0xFFF) * 9) >> 10;
        c = rsin(ang);
        s1 = (c * rcos(ang)) >> 12;
        s2 = (c * rsin(ang)) >> 12;
        q = rcos((g_FrameCounter + i) << 6);
        v.x = *(u16 *)(a_p + 0x2C) + ((dx * i) >> 12);
        v.y = *(u16 *)(a_p + 0x2E) + ((dy * i) >> 12);
        v.z = *(u16 *)(a_p + 0x30) + ((dz * i) >> 12);
        v.x += (s1 * 5) >> 10;
        v.y += (((c * q) >> 12) * 5) >> 10;
        v.z += (s2 * 5) >> 10;
        LDV0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
            if ((u32)i < *(u32 *)(a_p + 0x58)) {
                if ((u32)(ang - 0x781) < 0xFF) {
                    *p88 = (*p84 * ((seed & 0x1FF) + 0x300)) >> 10;
                    *p84 = *p88;
                } else {
                    *p88 = (*p84 * ((seed & 0xFF) + 0x180)) >> 10;
                    *p84 = *p88;
                }

                *p90 = 0;
                f_DrawProjectedSpriteDefinitionStream(tbl + n * 8, D_8009DC8C);
                seed = seed * 5 + 1;
            }
        }
    }
}

extern s8 D_80109070[];
extern u8 D_8010E548[];
void f_UpdateAreaEffect03(Actor *actor)
{
    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x50) = 0x100;
        S32_AT(actor, 0x54) = 0x100;
        actor->active = 1;
        actor->state = 1;
        actor->velX = 0;
        actor->velY = 0;
        actor->velZ = 0;
        actor->unk4E = 0x78;
    case 1:
        if ((u16)((u32)g_FrameCounter % 45) == 0) {
            f_PlaySoundEffect(0x38, D_80109070[(rand() >> 9) & 6], 0);
        }
        {
            s32 w = AS_S32(actor->sequence);
            POS_Z(actor) = w;
            if (w == 0) {
                POS_Z(actor) = (s32)D_8010E548;
            }
        }
        actor->velX += rcos(g_FrameCounter >> 7) >> 5;
        actor->velY += rcos(g_FrameCounter >> 4) >> 7;
        actor->velZ += rcos(g_FrameCounter << 1) >> 6;
        actor->active = 1;
        break;
    case 2:
        switch (actor->subState) {
        case 0:
            actor->subState = 1;
        case 1:
            S32_AT(actor, 0x50) -= 0x10;
            if (S32_AT(actor, 0x50) < 0) {
                S32_AT(actor, 0x50) = 0;
            }
            S32_AT(actor, 0x54) -= 0x10;
            actor->step++;
            if (actor->step >= 0x11) {
                actor->state = 3;
            }
            actor->active = 1;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct {
    u16 type;
    u8 pad2[6];
    u8 mag0;
    u8 mag1;
    u8 x;
    u8 y;
} AreaPadAnalog;
typedef struct {
    u8 pad[0xA];
    s16 count;
    u8 *entries;
    u32 pending;
    u32 done;
} RewardSet;
typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4;
    s16 y;
    s16 pad8;
    s16 z;
} HiPos;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
typedef struct {
    u32 tag;
    u32 rgbc;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} AreaPolyFT4;
extern u32 *g_RenderOrderingTables;
/* Emits two textured PSX quadrilateral primitives forming a crossed portal/effect slice and returns the
 * advanced UI primitive cursor. */
AreaPolyFT4 *f_DrawEvilPigPortalCrossQuads(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
    u32 rgbc;
    u16 clut;
    s16 x0, x1;

    if (c <= 0) return p; {
        rgbc = ((c | 0x2E00) << 16) | ((c << 8) | c);
        clut = ((cy + 0x1F0) << 6) | 0x17;
        x0 = x - w;
        x1 = x + w;
        p->u0 = p->u2 = 0xB9;
        p->u1 = p->u3 = 0xE7;
        p->v0 = p->v1 = 0x51;
        p->v2 = p->v3 = 0x67;
        *(u32 *)((u8 *)p + 4) = rgbc;
        p->tpage = 0x35;
        p->clut = clut;
        p->x0 = p->x2 = x0;
        p->x1 = p->x3 = x1;
        p->y0 = p->y1 = y - h;
        p->y2 = p->y3 = y;
        p->tag = g_RenderOrderingTables[4] | 0x09000000;
        g_RenderOrderingTables[4] = (u32)p;
        p++;
        p->u0 = p->u2 = 0xB9;
        p->u1 = p->u3 = 0xE7;
        p->v0 = p->v1 = 0x67;
        p->v2 = p->v3 = 0x51;
        *(u32 *)((u8 *)p + 4) = rgbc;
        p->tpage = 0x35;
        p->clut = clut;
        p->x0 = p->x2 = x0;
        p->x1 = p->x3 = x1;
        p->y0 = p->y1 = y;
        p->y2 = p->y3 = y + h;
        p->tag = g_RenderOrderingTables[4] | 0x09000000;
        g_RenderOrderingTables[4] = (u32)p;
        return p + 1;
    }

}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800084[];
extern s32 D_1F800090[];
extern void *g_UiPrimitiveCursor;
extern u8 *D_8010E534[];
/* Draws the ball of light of the Evil Pig scene: a glow, a shell of small sprites that turn round it and, in
 * state 1, three lens flares between it and the middle of the screen. */
void f_DrawEvilPigPortal(Actor *actor)
{
    s16 v[4];
    struct { s16 x, y; } sxy;
    s16 w[4];
    s32 flg;
    s32 acc;
    s32 x, y, dx, dy;
    Actor *b;
    s32 *p84, *p88, *q84, *q88;
    s32 *d;
    s32 kb;
    s32 j, i, k, step, ang, sn, cs, s2, c2, r, t, z;
    Actor *c;

    acc = 0;
    d = D_1F800090;
    v[0] = actor->xFrac;
    v[1] = actor->x;
    v[2] = actor->yFrac;
    f_SetEffectProjectionTransform(6);
    gte_ldv0(v);
    gte_rtps();
    gte_stflg(&flg);
    if (flg < 0) {
        return;
    }
    gte_stsxy(&sxy);
    /* acc: how far outside the screen it is, as a negative number; past 50 nothing is drawn. */
    x = sxy.x;
    if (x < 0) {
        acc = x;
    }
    y = sxy.y;
    if (y < 0) {
        acc += y;
    }
    if (x >= 320) {
        s32 t = acc + 320;
        acc = t - x;
    }
    if (y >= 240) {
        s32 t = acc + 240;
        acc = t - y;
    }
    if (acc < -0x32) {
        return;
    }
    dx = 160 - x;
    dy = 120 - y;
    __asm__ volatile("");
    /* The flares lie on the line through the middle of the screen, weaker towards the edges. */
    if (actor->state == 1) {
        void *pp = g_UiPrimitiveCursor;
        s32 ax, ay;
        acc += rand() & 0x1F;
        ax = ((dx * 7) >> 3) + sxy.x;
        ay = ((dy * 7) >> 3) + sxy.y;
        pp = f_DrawEvilPigPortalCrossQuads(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = f_DrawEvilPigPortalCrossQuads(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = f_DrawEvilPigPortalCrossQuads(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
        g_UiPrimitiveCursor = pp;
    }
    b = actor;
    p84 = D_1F800084;
    p88 = &D_1F800088;
    /* The glow. */
    if (POS_Z(actor) == 0) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldfcdir(0, 0, 0);
    gte_ldv0m(POS(b));
    if (f_ProjectEffectPointToScreenAndDepth(actor->y) != 0) {
        f_ResolveEffectEightByteStreamPayload(actor);
        return;
    }
    {
    s32 kk = *p84;
    s32 xx = kk * S32_AT(actor, 0x54);
    s32 yy = kk * S32_AT(actor, 0x50);
    *p88 = (u32)xx >> 8;
    *p84 = (u32)yy >> 8;
    }
    r = rand();
    t = POS_Z(actor);
    *d = ((0x100 - S32_AT(actor, 0x50)) << 4) + (r & 0x3FF);
    AS_S32(actor->sequence) = f_DrawActorSpriteStream(actor, t);
    c = actor;
    q84 = p84;
    q88 = p88;
    gte_ldfcdir(0, 0, 0x3FC);
    f_SetEffectProjectionTransform(6);
    kb = g_FrameCounter << 5;
    /* The shell: eight rings, with fewer sprites towards the poles; the whole swings and turns. */
    for (j = 0; j < 0x800; j += 0x100) {
        ang = ((rcos(g_FrameCounter << 6) << 7) >> 12) + j;
        sn = rcos(ang);
        cs = rsin(ang);
        if ((cs >> 9) > 0) {
            step = 0x1000 / (cs >> 9);
        } else {
            step = 0x1000;
        }
        for (i = 0; i + step < 0x1000; i += step) {
            k = i + kb;
            s2 = rcos(k);
            c2 = rsin(k);
            {
            s32 rr = c->unk4E;
            s32 tt = (cs * rr) >> 12;
            w[1] = (sn * rr) >> 12;
            w[0] = (s2 * tt) >> 12;
            w[2] = (c2 * tt) >> 12;
            }
            w[0] += c->xFrac;
            w[1] += c->x;
            w[2] += c->yFrac;
            z = 0x1000 - (S32_AT(c, 0x50) << 4);
            gte_ldv0(w);
            if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
                *q88 = *q84 = *q84 >> 2;
                *d = z + (rand() & 0x7FF);
                f_DrawProjectedSpriteDefinitionStream(D_8010E534, D_8010E534[-1]);
            }
        }
    }
}

void f_UpdateAreaEffect01(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->unk4E = 0;
    case 1:
        actor->active = 1;
        if (actor->unk4E < 0x1D6) {
            actor->unk4E += (0x1F4 - actor->unk4E) >> 2;
        } else {
            actor->unk4E += 6;
        }
        if (actor->unk4E >= 0x3E8) {
            actor->state = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAreaEffect02(Actor *actor)
{
    u32 v;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        U32_AT(actor, 0x58) = 0;
    case 1:
        v = U32_AT(actor, 0x58);
        actor->active = 1;
        U32_AT(actor, 0x58) = v + ((0x1000 - v) >> 3);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u16 start; u16 len; } AudioSeg;
extern AudioSeg D_8010E5A8[];
extern AudioSeg D_8010E5C0[];
extern s32 g_AreaVoiceDiscBaseSector;
/* Selects one of two table-driven streamed-audio banks and starts the indexed sector range on its
 * corresponding audio channel. */
void f_PlayEvilPigDoorStreamedAudioSegment(s16 a, s16 i)
{
    AudioSeg *t;
    s32 ch, off, p;
    switch (a) {
    case 0:
        t = D_8010E5A8;
        ch = 3;
        off = 0;
        break;
    case 1:
        t = D_8010E5C0;
        ch = 0xB;
        off = 0x3D3;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[i].start * 32 + off * 32;
    f_StartStreamedAudioRange(ch, p, p + (t[i].len + 1) * 32, 0);
}
