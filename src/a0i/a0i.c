/* BIN/A0I.BIN: the Mythical Tower of Wisdom. An area overlay: its actors, its terrain and drawing rules, and
 * its scenes. Only one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"

extern u16 g_ContactAngle;
extern u8 g_ScriptedInteractionMode;
extern u16 D_1F80018E;
extern u16 D_1F80018C;
extern u8 D_800BF840;
extern u16 D_1F80008C;

void f_HandleTombaPushableContact(Tomba *tomba, Actor *actor)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) == 0) {
        return;
    }
    k = g_ContactAngle + 0x800;
    actor->hitAngle = 1;
    if (g_ScriptedInteractionMode == 0) {
        m = AS_U16(tomba->planeYaw) - 0x400;
        g = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E = 0x4100;
            D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = AS_U16(tomba->planeYaw) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C = c;
                D_1F80018E = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (tomba->radius + actor->radius + 0x50 < D_1F80008C) {
        return;
    }
    actor->hitAngle = 2;
    if (tomba->radius + actor->radius < D_1F80008C) {
        return;
    }
    x = (rcos((s16)k) * (tomba->radius + actor->radius)) >> 12;
    y = (rsin((s16)k) * (tomba->radius + actor->radius)) >> 12;
    tomba->x = AS_U16(actor->x) + x;
    tomba->z = AS_U16(actor->z) - y;
}

extern s16 g_ActorListBCount_s16;
extern u8 g_ActorLoopCount_u8;
extern u8 **g_ActorListB;
extern u8 *g_ActiveWorldActors;
/* Tests every active world actor against the list B actors. */
void f_ResolveActiveActorListBContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    s32 r;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 12:
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 32:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (a->variant == 3 || a->variant == 9) {
                                r = f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                            } else {
                                r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                                b->hitAngle = 1;
                            }
                            if (!(r & 0x80)) {
                                g_ActorLoopCount_u8 = 0;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
extern u8 g_ActorListBCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
#define TOWER_SCAN_LIST(e)                                          \
    {                                                    \
        u8 **m;                                          \
        u8 *o;                                           \
        g_ActorLoopCount_u8 = g_ActorListBCount;                         \
        while (g_ActorLoopCount_u8 != 0) {                        \
            g_ActorLoopCount_u8--;                                \
        }                                                \
        m = g_ActorListA;                                  \
        g_ActorLoopCount_u8 = g_ActorListACount;                         \
        while (g_ActorLoopCount_u8 != 0) {                        \
            o = *m;                                      \
            g_ActorLoopCount_u8--;                                \
            m++;                                         \
            if ((o[0] & 1) && o[2] == 8) {               \
                f_SnapActorOntoCylinderTop(e, o);                     \
            }                                            \
        }                                                \
    }
/* Puts the list C actors that stand on a list A cylinder on top of it. */
void f_SnapListCActorsOntoCylinders(void)
{
    u8 **l = g_ActorListC;
    u8 *e;
    g_ActorLoopCount2 = g_ActorListCCount;
    while (g_ActorLoopCount2 != 0) {
        e = *l;
        g_ActorLoopCount2--;
        l++;
        if (!(e[0] & 2)) {
            switch (e[2]) {
            case 1:
                if (e[3] == 1) {
                    TOWER_SCAN_LIST(e);
                }
                break;
            case 0:
            case 4:
                TOWER_SCAN_LIST(e);
                break;
            }
        }
    }
}

extern s16 g_ActorListACount_s16;
extern u8 g_SceneState[];
extern u8 g_Tomba[];
static inline void inl_80109D28(Tomba *tomba)
{
    u8 *s = g_SceneState;
    u16 limit;

    if (s[0xE] != 0) {
        limit = *(u16 *)(s + 0xA);
        if (!(tomba->airState & 1)) {
            if (tomba->y >= (s16)limit - tomba->bodyHeight) {
                tomba->y = limit - tomba->bodyHeight;
                f_ApplyTombaSupportedContactState(tomba);
            }
        }
    }
}
static inline void inl_80109E70(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            if (e->allocClass == 9) {
                f_HandleTombaPushableContact(tomba, e);
            } else if (e->variant == 8) {
                f_ResolveTombaType8ActorContact(tomba, e);
            }
        }
    }
}
static inline void inl_80109F34(Tomba *tomba)
{
    u8 **p;
    Actor *b;
    p = g_ActorListB;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (b->flags & 1) {
            switch (b->variant) {
            case 14:
            case 15:
                f_ArmTombaFacingInteraction44(tomba, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(tomba, b);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, b);
                break;
            case 18:
            case 32:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            }
        }
    }
}
static inline void inl_8010A034(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    if (g_ActorListACount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListA;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if ((b->flags & 1) && b->variant == 8) {
                    f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                }
            }
        }
    }
}
/* Runs the Mythical Tower of Wisdom overlay's Tomba contact dispatch, routing resident contact classes
 * through area-specific cylinder, support, and active-collider adapters. */
void f_DispatchWisdomTowerTombaContacts(void)
{
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    case 0:
    case 6:
        break;
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_80109F34(tomba);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(tomba);
        inl_80109E70(tomba);
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_80109F34(tomba);
        }
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    inl_8010A034();
    f_ResolveActiveActorListBContacts();
    f_SnapListCActorsOntoCylinders();
    inl_80109D28(tomba);
}

extern u16 D_800BF812;
/* Stops Tomba at the area's lowest floor. */
void f_ClampTombaToAreaFloor(Tomba *tomba)
{
    u16 limit = D_800BF812;

    if (!(tomba->airState & 1)) {
        if (tomba->y >= (s16)limit - tomba->bodyHeight) {
            tomba->y = limit - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
        }
    }
}

/* Stops Tomba at the floor height the scene state gives, if it gives one. */
void f_ClampTombaToSceneFloor(Tomba *tomba)
{
    u8 *s = g_SceneState;
    u16 limit;

    if (s[0xE] != 0) {
        limit = *(u16 *)(s + 0xA);
        if (!(tomba->airState & 1)) {
            if (tomba->y >= (s16)limit - tomba->bodyHeight) {
                tomba->y = limit - tomba->bodyHeight;
                f_ApplyTombaSupportedContactState(tomba);
            }
        }
    }
}

/* Tests Tomba against the list A actors that block or carry. */
void f_ResolveTombaListAContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            if (e->allocClass == 9) {
                f_HandleTombaPushableContact(tomba, e);
            } else if (e->variant == 8) {
                f_ResolveTombaType8ActorContact(tomba, e);
            }
        }
    }
}

/* Tests Tomba against the list B actors, each with its variant's contact handler. */
void f_ResolveTombaListBContacts(Actor *a0)
{
    Tomba *tomba = a0;
    u8 **p;
    Actor *b;
    p = g_ActorListB;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (b->flags & 1) {
            switch (b->variant) {
            case 14:
            case 15:
                f_ArmTombaFacingInteraction44(tomba, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(tomba, b);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, b);
                break;
            case 18:
            case 32:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            }
        }
    }
}

/* Tests every active world actor against the list A actors of variant 8. */
void f_ResolveActiveActorListAContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    if (g_ActorListACount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListA;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if ((b->flags & 1) && b->variant == 8) {
                    f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                }
            }
        }
    }
}

/* Puts the actor on top of any list A cylinder it stands on. */
void f_SnapActorOntoListACylinders(Actor *actor)
{
    u8 **l;
    Actor *e;

    for (g_ActorLoopCount_u8 = g_ActorListBCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    l = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((e->flags & 1) && e->variant == 8) {
            f_SnapActorOntoCylinderTop(actor, e);
        }
    }
}

extern u8 g_ActorListBPreviousCount;
extern s32 D_1F800080;
/* Looks for an actor that Tomba can hold on to or stand on. */
s32 f_FindTombaSupportActor(void)
{
    for (g_ActorLoopCount_u8 = g_ActorListBPreviousCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    return D_1F800080;
}

/* Runs Tomba's Wisdom Tower rock interaction action, including launch, rotation, acceleration, grounded
 * recovery, jump cancellation, animation, and detachment phases. */
void f_UpdateTombaWisdomTowerRockAction(Tomba *tomba)
{
    s16 k;

    switch (tomba->step) {
    case 0: /* on top of the rock: the way it starts to roll */
        tomba->airState = 0;
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        f_SelectTombaContactAnimation6AOr6C(tomba, 0, 0);
        tomba->velY = 0;
        tomba->unk50 = 0;
        tomba->unk148 = 0;
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        tomba->onGround = 0;
        /* the player chose no side: the way he was moving, or he faces */
        if (tomba->targetYaw == 0) {
            if (tomba->speed == 0) {
                if (tomba->facing != 0) {
                    tomba->speed = -0x1400;
                } else {
                    tomba->speed = 0x1400;
                }
            } else if (tomba->speed > 0) {
                tomba->speed += 0x200;
            } else {
                tomba->speed -= 0x200;
            }
        } else if (tomba->targetYaw > 0) {
            /* the side he chose */
            tomba->speed = 0x1400;
        } else {
            tomba->speed = -0x1400;
        }
        /* the angle he walks at on top of it */
        if (tomba->facing == 0) {
            tomba->supportX = 0x40;
            tomba->supportY = 0x40;
        } else {
            tomba->supportX = 0x7C0;
            tomba->supportY = -0x40;
        }
        tomba->timer = 0;
        { u8 c = tomba->facing + 2;
        tomba->directionInput = c;
        tomba->moveSide = c; }
        tomba->step++;
    case 1: /* rolling */
        if (tomba->timer++ >= 0xC) {
            tomba->timer = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        /* kept on the ground, more strongly when it is fast */
        tomba->y += 8;
        POS_Y(tomba) += (__builtin_abs(tomba->speed) / 2) << 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        /* faster or slower with the pad */
        tomba->speed += tomba->targetYaw >> 1;
        { s32 t = (tomba->speed >> 15) & 1;
        k = 0x7C0;
        /* the way has changed: turn round on it, a little each frame */
        if (tomba->facing != t) {
            s16 v;
            tomba->unk177 |= 1;
            if (t == 0) {
                k = 0x40;
            }
            v = f_StepWrappedAngleToward(k, tomba->supportX, 0x40);
            tomba->supportX = v;
            if (v == k) {
                tomba->unk177 = 0;
                tomba->supportY = 0;
                tomba->facing = 1 - tomba->facing;
            } else if (tomba->facing != 0) {
                tomba->supportY = v - 0x800;
            } else {
                tomba->supportY = v;
            }
        } }
        /* the highest speed */
        if (tomba->speed > 0x4000) {
            tomba->speed = 0x4000;
        } else if (tomba->speed < -0x4000) {
            tomba->speed = -0x4000;
        }
        if (tomba->onGround != 0) {
            tomba->contactAction = 0;
            /* jump off */
            if (f_IsJumpButtonPressed() != 0) {
                tomba->subState = 2;
                tomba->step = 0;
                tomba->subStep = 0;
            } else if (f_TryStartTombaContactAction(tomba) == 0 || tomba->speed == 0) {
                s32 x = tomba->speed;
                s32 t = __builtin_abs(x);
                /* no longer on the rock: slowly he just walks, fast he falls */
                if (t < 0x1500) {
                    tomba->step = 4;
                    tomba->subStep = 0;
                } else {
                    if (x < 0) {
                        tomba->speed = -0x2000;
                        tomba->facing = 1;
                    } else {
                        tomba->speed = 0x2000;
                        tomba->facing = 0;
                    }
                    tomba->flags = 3;
                    tomba->recoveryTimer = 0x3C;
                    tomba->contactAction = 0;
                    tomba->subStep = 0;
                    tomba->velY = -0x2000;
                    tomba->step++;
                    f_SetTombaAnimationIfChanged(tomba, 0x69, 6);
                }
            }
        } else {
            f_DetachTombaFromSupport(tomba, 0);
        }
        break;
    case 2: /* the fall */
        if ((tomba->speed += 0xE0) >= 0) {
            tomba->speed = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->velY += 0x200;
        if (tomba->velY > 0x3E00) {
            tomba->velY = 0x3E00;
        }
        POS_Y(tomba) += tomba->velY << 8;
        f_ResolveTombaOverheadTerrainContact(tomba);
        if (tomba->velY > 0) {
            if (tomba->subStep == 0) {
                tomba->unk144 = 1;
                tomba->subStep = 1;
            }
            f_ResolveTombaGroundTerrainContact(tomba);
            /* on the ground */
            if (tomba->onGround != 0) {
                f_PlayTombaTerrainContactSound(tomba);
                if (tomba->unk144 < 2) {
                    tomba->unk144 = 0;
                }
                tomba->step++;
                f_ResetTombaControlState(tomba);
                f_SetTombaAnimationIfChanged(tomba, 0x66, 4);
            }
        }
        break;
    case 3: /* stands up */
        if (f_AdvanceActorSkeletalAnimation(tomba) != 2) {
            tomba->contactAction = 0;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    case 4: /* off the rock: he runs on until he stops */
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        { s32 x = tomba->speed;
        s32 t = __builtin_abs(x);
        s16 v;
        v = t - 0xA0;
        if (v < 0) {
            v = 0;
        }
        if (x < 0) {
            tomba->speed = -v;
        } else {
            tomba->speed = v;
        } }
        if (tomba->speed > 0x2400) {
            tomba->speed = 0x2400;
        } else if (tomba->speed < -0x2400) {
            tomba->speed = -0x2400;
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        if (tomba->onGround != 0) {
            /* jump */
            if (f_IsJumpButtonPressed() != 0) {
                tomba->contactAction = 0;
                tomba->subState = 2;
                tomba->step = 0;
                tomba->subStep = 0;
            } else {
                /* nearly stopped: the end, or back on a rock */
                if (__builtin_abs(tomba->speed) < 0xA00) {
                    if (f_TryStartTombaContactAction(tomba) == 0) {
                        tomba->contactAction = 0;
                        tomba->subState = 0;
                        tomba->step = 0;
                        tomba->subStep = 0;
                        f_ResetTombaControlState(tomba);
                    } else {
                        tomba->step = 1;
                    }
                }
            }
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
}

/* Initializes Tomba movement, facing, animation, shadow, and control state for Mythical Tower of Wisdom. */
void f_InitializeWisdomTowerTombaState(Tomba *tomba) {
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

extern u8 g_Camera_u8Array[];
/* Updates the area camera position and bounds from Tomba's location for Mythical Tower of Wisdom. */
void f_UpdateWisdomTowerAreaCamera(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *c;
    s16 v[8];
    s16 ang;
    s32 dx, dz;
    s16 y;

    switch (a[2]) {
    case 0:
        *(s16 *)(a + 0x56) = 0;
        c = g_Camera_u8Array;
        *(s16 *)(c + 0x1E) = -0xABE;
        a[2]++;
        *(s16 *)(c + 2) = 0xCE4;
        *(s16 *)(c + 6) = -0x70C;
        *(s16 *)(c + 0xA) = 0xE74;
        a[0x64] |= 0x80;
    case 1:
        if (tomba->zone == 8 && tomba->y < -0x3200 && tomba->x < 0xE82) {
            tomba->x = 0xE82;
            tomba->z = 0x837;
        }
        *(s16 *)(a + 0xA) = tomba->x;
        *(s16 *)(a + 0xE) = tomba->y - 0xC8;
        *(s16 *)(a + 0x12) = tomba->z;
        f_ApproachCameraPositionAndRebuildView(a, a + 8);
        v[1] = 0xCE4;
        v[5] = 0xE74;
        ang = f_CalculateYawFromPositionToPoint(v, *(s16 *)(a + 0xA), *(s16 *)(a + 0x12)) + 0x800;
        dx = (rcos(ang) * 0x258) >> 12;
        dz = rsin(ang);
        v[1] += dx;
        v[5] -= (dz * 0x258) >> 12;
        y = *(s16 *)(a + 0xE) + 0x280;
        v[3] = y;
        if (y > -0x70C) {
            v[3] = -0x70C;
        }
        f_ApproachFixedPosition3D(g_Camera_u8Array, v, 0xE0);
        break;
    }
}

extern u8 g_InsideWeaponlessInterior;
extern s32 D_1F800184;
extern u16 D_1F800210;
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
/* Resets Tomba control and marks entry into the weaponless Mythical Tower of Wisdom interior. */
void f_EnterWisdomTowerWeaponlessInterior(void)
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
/* Clears the weaponless-interior presentation state and restores exterior Tomba control for Mythical Tower of
 * Wisdom. */
void f_LeaveWisdomTowerWeaponlessInterior(void)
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

extern u8 g_GameplayPhase;
/* Runs the Wisdom Tower interior-door phases and requests destination warp 0x0614 after Tomba returns to the
 * entrance trigger. */
void f_UpdateWisdomTowerExitDoorSequence(u8 *a)
{
    Tomba *tomba;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xF;
        a[5]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[7] = 1;
            a[0] = 1;
            a[5]++;
        }
        break;
    case 3:
        if (g_Tomba[0x2A] != a[0x2A]) {
            a[5]++;
        }
        break;
    case 4:
        tomba = g_Tomba;
        if (tomba->zone == a[0x2A] && tomba->subState == 0) {
            a[5]++;
            g_ScriptedInteractionMode = 2;
            if (a[0xBF] != 0) {
                f_PlaySoundEffect(0x17, 0, 0xF);
            }
        }
        break;
    case 5:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
            g_GameplayPhase = 1;
            g_SceneState[0x31] = 1;
            g_SceneState[7] = 2;
            S16_AT(g_SceneState, 0x32) = 0x614;
        }
        break;
    }
}

typedef struct { u8 a, b; } Pair;
typedef struct { s16 x, y, z; u8 k; u8 pad; s16 w, h; } Ent12;
extern Pair D_8010CA10[];
extern Ent12 D_8010CA14[];
/* Initializes, renders, and retires the Wisdom Tower entrance actor while dispatching its exit-door sequence. */
void f_UpdateWisdomTowerInteriorEntranceActor(u8 *a)
{
    u8 v;
    u8 *q;
    u16 w;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_8010CA10[a[3]].a) != 0) {
            break;
        }
        a[0xBF] = 1;
        S16_AT(a, 0x50) = 0;
        a[4]++;
        a[0x28] |= 0x80;
        S16_AT(a, 0x5A) = S16_AT(a, 0x56);
        v = D_8010CA10[a[3]].b;
        if (v != 0) {
            a[0x2A] = v;
            S16_AT(a, 0x60) = D_8010CA14[a[3]].x - S16_AT(a, 0x2E);
            S16_AT(a, 0x62) = D_8010CA14[a[3]].y;
            S16_AT(a, 0x64) = D_8010CA14[a[3]].z - S16_AT(a, 0x36);
            a[0x5F] = D_8010CA14[a[3]].k;
            S16_AT(a, 0x82) = D_8010CA14[a[3]].w;
            S16_AT(a, 0x80) = S16_AT(a, 0x82) / 2;
            w = D_8010CA14[a[3]].h;
            a[0] = 1;
            S16_AT(a, 0x86) = w;
            S16_AT(a, 0x84) = (s16)w / 2;
        }
        a[0x29] = 0;
        a[0x5E] = 0;
        if (a[3] == 0) {
            a[0x46] = 0;
            S16_AT(a, 0x50) = -0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            a[0] = 2;
        }
        break;
    case 1:
        if (a[3] == 0) {
            f_UpdateWisdomTowerExitDoorSequence(a);
            switch (a[7]) {
            case 0:
                break;
            case 1:
                *(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x6C, 2);
                if (*(u8 **)(a + 0x14) != NULL) {
                    S16_AT(a, 0xE) = 0x5A;
                    a[7]++;
                }
                break;
            case 2:
                if (--S16_AT(a, 0xE) == -1) {
                    q = *(u8 **)(a + 0x14);
                    if (q[4] < 2) {
                        q[4] = 2;
                        *(u8 **)(a + 0x14) = NULL;
                    }
                    a[7] = 0;
                }
                break;
            }
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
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

/* Shows movement hint id for 90 frames. */
s32 f_ShowTimedMovementHint(u8 *a, s16 id)
{
    u8 *o;

    switch (a[7]) {
    case 0:
        break;
    case 1:
        if ((*(u8 **)(a + 0x14) = (u8 *)f_SpawnMovementHintActor(id, 2)) != NULL) {
            *(s16 *)(a + 0xE) = 0x5A;
            a[7]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0xE) == -1) {
            o = *(u8 **)(a + 0x14);
            if (o[4] < 2) {
                o[4] = 2;
                *(u8 **)(a + 0x14) = NULL;
            }
            a[7] = 0;
        }
        break;
    }
}

#define M(a) (*(u8 **)((a) + 0xC0))
void f_SpawnWisdomTowerRockDebris(Actor *a);
extern u8 D_800BFA59;
/* Owns the persistent Wisdom Tower rock and its debris modes. The main rock supplies Tomba contact bounds;
 * completion records g_TowerOfWisdomRock, emits a radial burst, and plays the impact sound. */
void f_UpdateWisdomTowerRockActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (actor->subtype == 0 && D_800BFA59 != 0) {
            actor->state = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, actor->subtype + 1) != 0) {
            break;
        }
        actor->scaleX = 0x1000;
        actor->scaleY = 0x1000;
        actor->scaleZ = 0x1000;
        actor->state++;
        if (actor->subtype == 0) {
            actor->flags = 1;
            actor->radius = 0x190;
            actor->width = 0x44C;
            actor->heightOffset = 0x140;
            actor->height = 0x280;
            actor->onGround = 0;
            actor->hitAngle = 0;
        } else {
            actor->timer = 0x28;
            actor->rotX = rand() & 0xFFF;
            actor->rotZ = rand() & 0xFFF;
            actor->unk52 = (rand() & 0x7F) - 0x3F;
            actor->speed = 0x400;
            actor->velY = 0;
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
            S16_AT(M((u8 *)actor), 2) += 0x4B;
            S16_AT(M((u8 *)actor), 4) = (s16)(S16_AT(M((u8 *)actor), 4) - 0xAA) - (rand() & 0x1F);
            S16_AT(M((u8 *)actor), 0x38) = 0x3000;
            S16_AT(M((u8 *)actor), 0x3A) = 0x3000;
            S16_AT(M((u8 *)actor), 0x3C) = 0x3000;
        }
        f_UpdateActorScaledModelTransforms(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        if (actor->subtype == 0) {
            break;
        }
        POS_X(actor) += actor->velX * actor->speed;
        actor->y += actor->velY >> 8;
        POS_Z(actor) += actor->velZ * actor->speed;
        if ((actor->speed -= 0x40) <= 0xC0) {
            actor->speed = 0xC0;
        }
        if ((actor->velY += 0x100) >= 0x3000) {
            actor->velY = 0x3000;
        }
        S16_AT(M((u8 *)actor), 0xC) += actor->unk52;
        if (actor->y >= -0x3240) {
            actor->state = 3;
        }
        f_UpdateActorScaledModelTransforms(actor);
        break;
    case 2:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        actor->state = 3;
        actor->flags = 2;
        D_800BFA59 = 1;
        f_SpawnWisdomTowerRockDebris(actor);
        f_PlaySoundEffect(0x2D, -0x1B, 0);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateWisdomTowerRockActor();
/* Creates twelve Wisdom Tower rock-debris actors in four height bands and three angular groups around the
 * completed rock. */
void f_SpawnWisdomTowerRockDebris(Actor *actor)
{
    s32 i, j;
    Actor *c;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            c = f_AllocateActor(actor, 1, 4, 0x20);
            if (c != NULL) {
                c->subtype = j + 1;
                c->callback = f_UpdateWisdomTowerRockActor;
                c->rotY = c->subtype * 0x200 + 0x71A;
                c->rotY += (rand() & 0x3F) - 0x1F;
                c->x = actor->x + (rcos(c->rotY) >> 4);
                c->y = actor->y + (i - 2) * 200;
                c->z = actor->z + (-rsin(c->rotY) >> 4);
            }
        }
    }
}

typedef struct { u16 lo; u16 hi; } Fix;
typedef struct {
    Fix at[3];
    Fix pos[3];
    s16 dir[3];
    u8 pad1E[0x2A];
    u8 m[0x20];
} Cam;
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
extern Spawn *g_WisdomTowerPlacementTablesByScene[];
extern Pos g_SceneState_Pos;
typedef struct { u8 x, y, z; s8 t; } Spark;
typedef struct { s16 a, b, c, d; } S8;
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s16 x, y, z; } V3;
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks a sentinel-terminated A0I placement table, allocates matching actors, copies position and mode
 * fields, and records interior children on the scene controller. */
void f_SpawnWisdomTowerActorsFromPlacementTable(Owner *a, s32 sel)
{
    Spawn *e;
    Actor *p;
    a->count = 0;
    e = g_WisdomTowerPlacementTablesByScene[sel];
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
        e++;
    }
}

extern u8 g_EventMythicalTowerOfWisdom;
/* Owns the Mythical Tower of Wisdom scene lifecycle, placement spawning, interior handoff, persistent pickup
 * table, event update, audio setup, child pruning, and teardown.\n\nEvent ownership atlas: completes 0x64
 * Mythical Tower of Wisdom. */
void f_UpdateWisdomTowerSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnWisdomTowerActorsFromPlacementTable(actor, 0U);
        f_SpawnPersistentPickupPlacementTable(0xF, 0);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnWisdomTowerActorsFromPlacementTable(actor, actor->subtype);
        }
        if (g_EventMythicalTowerOfWisdom != 0xFF) {
            f_UpdateEvent(0x64);
        }
        f_PruneRetiredInteriorSceneChildren(actor);
        return;
    case 3:
        f_RetireSceneController(actor);
        /* fallthrough */
    case 2:
        return;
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
    u16 uv2;
    u16 pad;
} T2PolyGT3;
extern void *g_UiPrimitiveCursor;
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
u32 *f_DrawOverlayGt3Batch(u32 *f, u32 *ot, s32 n)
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
                    mode = c >> 24;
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
                    if ((u32)(*otz + 399) < 439) {
                        *otz = 40;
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

u32 *f_DrawOverlayGt4Batch(u32 *f, u32 *ot, s32 n)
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

    /* One quad = 11 words. */
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg(flg);
        /* behind the camera or facing away: skip */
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
                    /* off the screen: skip */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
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
                        if ((u32)(*otz + 399) < 439) {
                            *otz = 40;
                        }
                        /* further away: coarser steps */
                        do {
                            e = *otz >> 10;
                            *otz = (*otz >> e) + (e << 9);
                        } while (0);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        /* link it */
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
extern u8 g_ViewMatrix[];
extern void *g_RenderOrderingTables;
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} PartList;
void f_DrawModelPrimitives(PartList *a)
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
        r = f_DrawOverlayGt3Batch(e + 1, ot, v & 0xFF);
        v >>= 16;
        f_DrawOverlayGt4Batch(r, ot, v & 0xFF);
    }
}

/* Draws n GT3 model faces (packed colours) through the GTE into ot. Returns the data after them. */
u32 *f_DrawPackedColorGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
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
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    mode = c >> 24;
                    if (mode != 0) {
                        T2_stsz1(&sz[0]);
                        T2_stsz2(&sz[1]);
                        T2_stsz3(&sz[2]);
                        if (mode == 1) {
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
                        } else {
                            if (sz[0] < sz[1]) {
                                b = sz[2];
                                if (sz[0] < b) {
                                    b = sz[0];
                                }
                                e = b;
                            } else {
                                b = sz[2];
                                if (sz[1] < b) {
                                    b = sz[1];
                                }
                                e = b;
                            }
                        }
                        *otz = e >> 2;
                    } else {
                        T2_avsz3();
                        T2_stotz(otz);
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

/* Draws n GT4 model faces (packed colours) through the GTE into ot. Returns the data after them. */
u32 *f_DrawPackedColorGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 b, a, v, e;
    u32 *o;

    /* one face: project three corners, its colours are 4 bits a channel packed in two words */
    while (n-- != 0) {
        T2_ldv3p(f);
        c = f[0];
        p->rgb0 = c & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (c << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg(flg);
        /* behind the camera */
        if (*flg >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz(flg);
            /* turned away from it; otherwise the fourth corner */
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
                    /* outside the 320 x 240 screen */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        p->uv1 = f[3];
                        mode = c >> 24;
                        /* the depth: 1 = its furthest corner, 2 = the nearest, 0 = the average */
                        if (mode != 0) {
                            T2_stsz0(&sz[0]);
                            T2_stsz1(&sz[1]);
                            T2_stsz2(&sz[2]);
                            T2_stsz3(&sz[3]);
                            do {
                                if (mode == 1) {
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
                                } else {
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
                                }
                                *otz = b >> 2;
                            } while (0);
                        } else {
                            T2_avsz4();
                            do {
                                T2_stotz(otz);
                            } while (0);
                            do {
                                e = *otz >> 10;
                                *otz = (*otz >> e) + (e << 9);
                            } while (0);
                            do {
                                if ((u32)(*otz - 4) >= 0x7FC) {
                                    *otz = -1;
                                }
                            } while (0);
                            /* link it into the drawing list at that depth */
                            if (*otz >= 0) {
                                do {
                                    o = ot + *otz;
                                    p->tag = *o | 0x0C000000;
                                    *o = (u32)p;
                                } while (0);
                                v = f[4];
                                p->uv2 = v;
                                p->uv3 = (u32)v >> 16;
                                p++;
                            }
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

/* Draws an alternate packed model batch whose header stores GT3 count in the low halfword and GT4 count in the
 * high halfword. */
void f_DrawOverlayModelPrimitiveBatches(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    f_DrawPackedColorGt4Batch(f_DrawPackedColorGt3Batch(p, b, lo), b, packed >> 16);
}

typedef struct {
    s16 vx, vy, vz, pad;
} T2SVec;
typedef struct {
    u8 pad0[2];
    s16 x;
    u8 pad4[6];
    s16 y;
    u8 padC[0x14];
    s16 rx;
    u16 ry;
} T2CamD0;
extern T2CamD0 g_Camera;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    T2SVec v0, v1, v2;
    T2CamD0 *c = &g_Camera;
    s32 ang, r, dx, dz;
    u16 t;

    t = c->ry;
    D_800A3F90 = 0x2F80;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v0.vx = c->x;
    v0.vy = c->y;
    v1.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    r = abs(rsin(c->rx));
    dx = (rsin(-(s16)c->ry) * r) >> 12;
    dz = (rcos(-(s16)c->ry) * r) >> 12;
    dx = (dx * D_800A3F90 * 5) >> 16;
    dz = (dz * D_800A3F90 * 5) >> 16;
    v1.vx -= dx;
    v0.vx -= dx;
    v1.vy -= dz;
    v0.vy -= dz;
    v2.vx -= dx;
    v2.vy -= dz;
    v0.vx /= 640;
    v0.vy /= 640;
    v1.vx /= 640;
    v1.vy /= 640;
    v2.vx /= 640;
    v2.vy /= 640;
    a[6] = 0;
    f_CollectMeshCellsInTriangle(a, &v0, &v1, &v2);
}

typedef struct {
    s16 vx, vy;
} T2Pt16;
extern s32 g_FileTable[];
typedef struct { u8 pad0[0x10]; s16 list[1]; } TriGrid;
/* Lists the mesh cells inside a triangle, row by row (used for the area the camera sees). */
void f_CollectMeshCellsInTriangle(u8 *g, T2Pt16 *p0, T2Pt16 *p1, T2Pt16 *p2)
{
    s32 x0, y0, x1, y1, x2, y2, t;
    s32 dx01, dx02, dy01, dy02;
    s32 l, r, s01, s12, s02, cross, y;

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
        t = x0; x0 = x1; x1 = t;
        t = y0; y0 = y1; y1 = t;
    }
    if (y2 < y0) {
        t = x0; x0 = x2; x2 = t;
        t = y0; y0 = y2; y2 = t;
    }
    if (y2 < y1) {
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }
    dx01 = x1 - x0;
    dx02 = x2 - x0;
    dy01 = y1 - y0;
    dy02 = y2 - y0;
    if (y1 == y0) {
        if (x0 < x1) {
            l = x0 << 16;
            r = x1 << 16;
        } else {
            l = x1 << 16;
            r = x0 << 16;
        }
        s01 = 0;
    } else {
        r = l = x0 << 16;
        s01 = (dx01 << 16) / dy01;
    }
    r += 0x10000;
    if (y1 == y2) {
        s12 = 0;
    } else {
        s12 = ((x2 - x1) << 16) / (y2 - y1);
    }
    s02 = (dx02 << 16) / dy02;
    cross = -dy02 * dx01 + dx02 * dy01;
    if (cross > 0) {
        for (y = y0; y < y1; y++) {
            TRI_ROW(l, r, 0);
            l += s01;
            r += s02;
        }
        for (; y <= y2; y++) {
            TRI_ROW(l, r, 1);
            l += s12;
            r += s02;
        }
    } else {
        for (y = y0; y < y1; y++) {
            TRI_ROW(l, r, 2);
            r += s01;
            l += s02;
        }
        for (; y <= y2; y++) {
            TRI_ROW(l, r, 3);
            l += s02;
            r += s12;
        }
    }
}

extern u16 *g_FileTableEntry8;
/* Reads the size of the area's mesh grid from its header. */
void f_InitializeMeshCellGrid(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern u16 D_8010CAB4[][2];
extern s32 g_AreaVoiceDiscBaseSector;
/* Resolves a table-selected streamed-audio sector range for Mythical Tower of Wisdom and starts it on the
 * selected channel. */
void f_PlayWisdomTowerStreamedAudioSegment(s16 a, s16 b)
{
    s32 base;
    u16 *t;
    if (a == 0) {
        t = D_8010CAB4[0];
        base = g_AreaVoiceDiscBaseSector;
        base += t[b * 2] * 32;
        f_StartStreamedAudioRange(3, base, base + (t[b * 2 + 1] + 1) * 32, 0);
    }
}
