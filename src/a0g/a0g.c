/* BIN/A0G.BIN: the Mythical Tower of Courage. An area overlay: its actors, its terrain and drawing rules, and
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

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
extern u8 g_ActorLoopCount_u8;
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
extern s16 g_ActorListBCount_s16;
extern u8 **g_ActorListB;
/* Tests the list A actors against the list B actors. */
void f_ResolveListAListBContacts(void)
{
    u8 **q;
    u8 **p;
    Actor *a;
    Actor *b;
    q = g_ActorListA;
    g_ActorLoopCount2 = *(u8 *)&g_ActorListACount_s16;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *q;
        g_ActorLoopCount2--;
        q++;
        if (a->flags != 2 && !(a->flags & 8)) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if ((b->flags & 1) && (b->variant == 12 || b->variant == 31)) {
                    f_ResolveActorPairContactMode1(a, b);
                }
            }
        }
    }
}

void f_SkipActorPairContacts(void)
{
    u8 **l;
    u8 n = g_ActorListACount;
    u8 k;

    g_ActorLoopCount2 = n;
    if (n < 2) {
        return;
    }
    l = g_ActorListA;
    for (g_ActorLoopCount2 = n - 1; g_ActorLoopCount2 != 0; g_ActorLoopCount2--) {
        k = (*l++)[0];
        if (k != 2 && k != 7) {
            for (g_ActorLoopCount_u8 = g_ActorLoopCount2; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
/* Tests every active world actor against the list B actors. */
void f_ResolveActiveActorListBContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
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
                        break;
                    }
                }
            }
        }
    }
}

extern u8 g_SceneState[];
extern u8 g_Tomba[];
/* f_ClampTombaToSceneFloor, inlined */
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
/* f_ResolveTombaListAContacts, inlined */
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
/* f_ResolveTombaListBContacts, inlined */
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
            case 18:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, b);
                break;
            }
        }
    }
}
/* f_ResolveActiveActorListAContacts, inlined */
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
/* Runs the Mythical Tower of Courage overlay's Tomba contact dispatch, routing resident contact classes
 * through area-specific cylinder, support, and active-collider adapters. */
void f_DispatchCourageTowerTombaContacts(void)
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
    f_ResolveListAListBContacts();
    f_SkipActorPairContacts();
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
void f_ResolveTombaListBContacts(Tomba *tomba)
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
            case 18:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, b);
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

extern u8 g_ActorListBPreviousCount;
extern s32 D_1F800080;
/* Looks for an actor that Tomba can hold on to or stand on. */
s32 f_FindTombaSupportActor(void)
{
    for (g_ActorLoopCount_u8 = g_ActorListBPreviousCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    return D_1F800080;
}

/* Initializes Tomba movement, facing, animation, shadow, and control state for Mythical Tower of Courage. */
void f_InitializeCourageTowerTombaState(Tomba *tomba) {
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

extern s16 g_Camera_s16Array_5[];
/* Updates the area camera position and bounds from Tomba's location for Mythical Tower of Courage. */
void f_UpdateCourageTowerAreaCamera(u8 *a) {
    Tomba *tomba = g_Tomba;
    s16 *c;
    s16 *c2;
    s16 v;
    switch (a[2]) {
    case 0:
        c = g_Camera_s16Array_5;
        S16_AT(a, 0x56) = 0;
        c[0xF] = -0x6D6;
        a[2]++;
        c[1] = 0xD69;
        c[5] = 0xE74;
        c[3] = tomba->y - 0xDC;
    case 1:
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        v = tomba->z - 0xED8;
        if (v < 0) {
            v = 0;
        }
        c2 = g_Camera_s16Array_5;
        c2[5] = 0xE74 - v / 2;
        c2[3] = tomba->y - 0xDC;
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
/* Resets Tomba control and marks entry into the weaponless Mythical Tower of Courage interior. */
void f_EnterCourageTowerWeaponlessInterior(void)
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
 * Courage. */
void f_LeaveCourageTowerWeaponlessInterior(void)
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

typedef struct { u16 a, b, c, d, e, f; } T8010D2D4;
extern u8 g_TransitionDirection;
extern u8 g_Tomba_zone;
extern s32 g_Area0SpawnedIndexedPickupMask;
extern T8010D2D4 D_8010D2D4_TArray[];
s32 f_UpdateTombaArrivalThroughDoor(u8 *a) {
    Tomba *tomba;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xF;
        a[5] = 1;
        S16_AT(a, 0x50) = 0x400;
        f_ApplyInteriorEntranceDoorMirroredYaw(a);
        tomba = g_Tomba;
        tomba->zone = a[0x2A];
        tomba->x = U16_AT(a, 0x2E);
        tomba->y = U16_AT(a, 0x84) + (U16_AT(a, 0x32) + D_8010D2D4_TArray[a[3]].b) - tomba->heightOffset;
        tomba->z = U16_AT(a, 0x36);
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 0;
        g_TransitionDirection = 0;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            g_ScriptedInteractionMode = 0;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (g_Tomba_zone != a[0x2A]) {
            a[5] = 0;
            g_Area0SpawnedIndexedPickupMask = 0;
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_UpdateTombaReturnThroughDoor(u8 *a) {
    Tomba *tomba;
    u8 *q;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xF;
        a[5] = 1;
        S16_AT(a, 0x50) = 0x400;
        f_ApplyInteriorEntranceDoorMirroredYaw(a);
        tomba = g_Tomba;
        tomba->zone = a[0x2A];
        tomba->x = U16_AT(a, 0x2E);
        tomba->y = U16_AT(a, 0x84) + (U16_AT(a, 0x32) + D_8010D2D4_TArray[a[3]].b) - tomba->heightOffset;
        tomba->z = U16_AT(a, 0x36);
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 0;
        g_TransitionDirection = 0;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            g_ScriptedInteractionMode = 0;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        q = g_SceneState;
        if (q[7] == 0) {
            a[5] = 0;
            S32_AT(q, 0x48) = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 g_GameplayPhase;
/* Runs the Courage Tower exit-door phases, closing and reopening the interior door before requesting warp
 * 0x0106. */
void f_UpdateCourageTowerExitDoorSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xF;
        a[7] = 1;
        a[5]++;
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
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            a[5]++;
            g_ScriptedInteractionMode = 2;
            if (a[0xBF] != 0) {
                f_PlaySoundEffect(0x17, 0, 0xF);
            }
        }
        break;
    case 4:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
            g_GameplayPhase = 1;
            g_SceneState[0x31] = 1;
            g_SceneState[7] = 2;
            S16_AT(g_SceneState, 0x32) = 0x106;
        }
        break;
    }
}

extern u8 g_InteriorTransitionGate;
extern u8 g_TombaCutsceneControl;
static inline s32 StepA(u8 *a)
{
    u8 *s;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        g_InteriorTransitionGate = 2;
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        return 0;
    case 1:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        return 0;
    case 2:
        s = g_SceneState;
        if (s[7] == 0) {
            a[5] = 0;
            *(s16 *)(a + 0x50) = 0;
            *(s16 *)(a + 0x56) = *(s16 *)(a + 0x5A);
            s[7] = 1;
            *(s32 *)(s + 0x48) = 1;
            *(s32 *)(s + 0x4C) = *(s16 *)(a + 0x6A);
            return 1;
        }
        return 0;
    }
    return 0;
}
static inline s32 StepB(u8 *a, u8 *g)
{
    switch (a[5]) {
    case 0:
        a[5] = 1;
        *(s16 *)(a + 0x40) = 8;
        f_QueueResourceMessage(0x51, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        return 0;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
            g[4] = 4;
            g[5] = 0x24;
            g[6] = 0;
            g_TransitionDirection = 0;
            g_ScriptedInteractionMode = 0;
        }
        return 0;
    case 2:
        if (g[0x2A] != a[0x2A]) {
            a[5] = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}
/* Handles Courage Tower's status-dependent Laughing/Crying Door interaction, events 0x56 and 0x57, resource
 * messages 0x4F through 0x51, door motion, and shared interior handoff state.\n\nEvent ownership atlas:
 * starts 0x56 The Laughing Door; completes 0x56 The Laughing Door, 0x57 The Crying Door . */
void f_UpdateCourageTowerLaughingCryingDoorSequence(u8 *a)
{
    u8 *s;
    u8 *g = g_Tomba;

    switch (a[0x5E]) {
    case 0:
        s = g_SceneState;
        if (*(s32 *)(s + 0x48) != 0) {
            if (*(s32 *)(s + 0x4C) == a[3]) {
                a[0x5E] = 1;
                a[7] = 1;
            }
        } else if (g[0x2A] == a[0x2A] && g[5] == 0) {
            {
                s32 e = *(s16 *)(a + 0x66);
                g_ScriptedInteractionMode = 2;
                if (e == 0) {
                    f_StartEvent(0x57);
                } else if (e == 1) {
                    f_StartEvent(0x56);
                }
            }
            if (g[0x174] & 1) {
                g[5] = 0x38;
                g[6] = 2;
                if (*(s16 *)(a + 0x66) == 0) {
                    a[0x5E] = 4;
                } else if (*(s16 *)(a + 0x66) == 1) {
                    a[0x5E] = 2;
                } else {
                    a[0x5E] = 5;
                }
            } else if (g[0x174] & 2) {
                g[5] = 0x39;
                g[6] = 2;
                if (*(s16 *)(a + 0x66) == 0) {
                    a[0x5E] = 2;
                } else if (*(s16 *)(a + 0x66) == 1) {
                    a[0x5E] = 4;
                } else {
                    a[0x5E] = 5;
                }
            } else {
                a[0x5E] = 5;
            }
        }
        break;
    case 1:
        if (f_UpdateTombaArrivalThroughDoor(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl != 0) {
            if (*(s16 *)(a + 0x66) == 0) {
                f_PlaySoundEffect(0x81, 0, 0);
                f_QueueResourceMessage(0x50, 0x41);
            } else {
                f_PlaySoundEffect(0x80, 0, 0);
                f_QueueResourceMessage(0x4F, 0x41);
            }
            a[0x5E]++;
        }
        break;
    case 3:
        if (StepA(a) != 0) {
            a[0x5E] = 0;
            if (*(s16 *)(a + 0x66) == 0) {
                f_UpdateEvent(0x57);
            } else if (*(s16 *)(a + 0x66) == 1) {
                f_UpdateEvent(0x56);
            }
        }
        break;
    case 4:
        if (g_TombaCutsceneControl != 0) {
            a[0x5E]++;
        }
        break;
    case 5:
        if (StepB(a, g_Tomba) != 0) {
            a[0x5E] = 0;
        }
        break;
    }
}

static inline s32 Step(u8 *a)
{
    u8 *s;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        g_InteriorTransitionGate = 2;
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        return 0;
    case 1:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        return 0;
    case 2:
        s = g_SceneState;
        if (s[7] == 0) {
            a[5] = 0;
            *(s16 *)(a + 0x56) = *(s16 *)(a + 0x5A);
            s[7] = 1;
            *(s32 *)(s + 0x48) = 1;
            *(s32 *)(s + 0x4C) = *(s16 *)(a + 0x6A);
            return 1;
        }
        return 0;
    }
    return 0;
}
void f_UpdateTouchedTowerEntrance(u8 *a)
{
    u8 *s;
    u8 *g;

    switch (a[0x5E]) {
    case 0:
        s = g_SceneState;
        if (*(s32 *)(s + 0x48) != 0) {
            if (*(s32 *)(s + 0x4C) == a[3]) {
                a[0x5E] = 1;
                a[7] = 1;
            }
        } else if (a[0x29] != 0) {
            g = g_Tomba;
            if (g[0x29] != 0 && g[0x17B] == 0) {
                g_ScriptedInteractionMode = 2;
                a[0x5E] = 2;
            }
        }
        break;
    case 1:
        if (f_UpdateTombaReturnThroughDoor(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    case 2:
        if (Step(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    }
}

void f_UpdateLockedTowerEntrance(u8 *a)
{
    u8 *s;
    u8 *g = g_Tomba;

    switch (a[0x5E]) {
    case 0:
        s = g_SceneState;
        if (*(s32 *)(s + 0x48) != 0) {
            if (*(s32 *)(s + 0x4C) == a[3]) {
                a[0x5E] = 1;
                a[7] = 1;
            }
        } else if (g[0x2A] == a[0x2A] && g[5] == 0) {
            g_ScriptedInteractionMode = 2;
            if (g[0x174] & 4) {
                a[0x5E] = 2;
            } else {
                a[0x5E] = 3;
            }
        }
        break;
    case 1:
        if (f_UpdateTombaArrivalThroughDoor(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    case 2:
        if (StepA(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    case 3:
        if (StepB(a, g) != 0) {
            a[0x5E] = 0;
        }
        break;
    }
}

static inline s32 Step2(u8 *a)
{
    u8 *s;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        g_InteriorTransitionGate = 2;
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        return 0;
    case 1:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        return 0;
    case 2:
        s = g_SceneState;
        if (s[7] == 0) {
            a[5] = 0;
            *(s16 *)(a + 0x50) = 0;
            *(s16 *)(a + 0x56) = *(s16 *)(a + 0x5A);
            s[7] = 1;
            *(s32 *)(s + 0x48) = 1;
            *(s32 *)(s + 0x4C) = *(s16 *)(a + 0x6A);
            return 1;
        }
        return 0;
    }
    return 0;
}
void f_UpdateOpenTowerEntrance(u8 *a)
{
    u8 *s;
    u8 *g = g_Tomba;

    switch (a[0x5E]) {
    case 0:
        s = g_SceneState;
        if (*(s32 *)(s + 0x48) != 0) {
            if (*(s32 *)(s + 0x4C) == a[3]) {
                a[0x5E] = 1;
                a[7] = 1;
            }
        } else if (g[0x2A] == a[0x2A] && g[5] == 0) {
            g_ScriptedInteractionMode = 2;
            a[0x5E] = 2;
        }
        break;
    case 1:
        if (f_UpdateTombaArrivalThroughDoor(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    case 2:
        if (Step2(a) != 0) {
            a[0x5E] = 0;
        }
        break;
    }
}

typedef struct { u16 x, y, z; u8 b6, b7; u16 w, h; } Ent0G;
typedef struct { u8 m, k; } Pair0G;
extern Pair0G D_8010D2AC[];
extern Ent0G D_8010D2D4[];
extern u8 g_Tomba_statusFlags;
/* f_ShowTimedMovementHint, inlined */
static inline void inl_8010B91C(u8 *a, s16 id)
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
/* Initializes and renders mode-selected Courage Tower entrance actors, dispatching ordinary exits and the
 * status-dependent Laughing/Crying Door handlers. */
void f_UpdateCourageTowerInteriorEntranceActor(Actor *actor)
{
    u8 k;

    switch (actor->state) {
    case 0: /* the model, zone and walking strip of each door, from two tables */
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_8010D2AC[actor->subtype].m) != 0) {
            break;
        }
        actor->unkBF = 1;
        actor->unk50 = 0;
        actor->state++;
        actor->poolFlags |= 0x80;
        actor->unk5A = actor->rotY;
        k = D_8010D2AC[actor->subtype].k;
        if (k != 0) {
            actor->zone = k;
            actor->unk60 = D_8010D2D4[actor->subtype].x - actor->x;
            actor->unk62 = D_8010D2D4[actor->subtype].y;
            actor->unk64 = D_8010D2D4[actor->subtype].z - actor->z;
            actor->contactSide = D_8010D2D4[actor->subtype].b6;
            actor->width = D_8010D2D4[actor->subtype].w;
            actor->radius = actor->width / 2;
            actor->height = D_8010D2D4[actor->subtype].h;
            actor->heightOffset = actor->height / 2;
            actor->flags = 1;
        }
        actor->animation = 1;
        actor->onGround = 0;
        actor->behaviour = 0;
        /* where each door goes: unk66 = the kind of door, unk68 = for laughing or for crying, unk6A = the
         * door at the other side */
        switch (actor->subtype) {
        case 0:
            actor->flags = 2;
            actor->unk50 = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            break;
        case 1:
            actor->unk66 = 1;
            actor->unk68 = 0;
            actor->unk6A = 1;
            break;
        case 2:
            actor->unk68 = 1;
            actor->unk66 = 0;
            actor->unk6A = 3;
            break;
        case 3:
            actor->unk66 = 3;
            actor->unk6A = 2;
            break;
        case 5:
            actor->unk66 = 1;
            actor->unk68 = 1;
            actor->unk6A = 9;
            break;
        case 7:
            actor->unk66 = 1;
            actor->unk68 = 0;
            actor->unk6A = 1;
            break;
        case 9:
            actor->unk66 = 3;
            actor->unk6A = 5;
            break;
        case 10:
            actor->unk66 = 1;
            actor->unk68 = 0;
            actor->unk6A = 1;
            break;
        case 11:
            actor->unk68 = 1;
            actor->unk66 = 0;
            actor->unk6A = 0xD;
            break;
        case 12:
            actor->unk66 = 1;
            actor->unk68 = 0;
            actor->unk6A = 1;
            break;
        case 13:
            actor->unk66 = 3;
            actor->unk6A = 0xB;
            break;
        case 14:
            actor->unk66 = 2;
            actor->unk6A = 0x10;
            break;
        case 15:
            actor->unk66 = 4;
            actor->unk6A = 1;
            break;
        case 16:
            actor->unk66 = 3;
            actor->unk6A = 0xE;
            break;
        case 17:
            actor->unk66 = 1;
            actor->unk68 = 1;
            actor->unk6A = 0x13;
            break;
        case 4:
        case 6:
        case 8:
        case 18:
            actor->unk66 = 0;
            actor->unk68 = 0;
            actor->unk6A = 1;
            break;
        case 19:
            actor->unk66 = 4;
            actor->unk6A = 0x11;
            actor->partFrame = 0;
            actor->unkBF = 0;
            break;
        }
        break;
    case 1: /* what each door does; the number is the message shown near it */
        switch (actor->subtype) {
        case 0:
            f_UpdateCourageTowerExitDoorSequence(actor);
            inl_8010B91C(actor, 0x86);
            break;
        case 1:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x86);
            break;
        case 2:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x86);
            break;
        case 3:
            f_UpdateTouchedTowerEntrance(actor);
            inl_8010B91C(actor, 0x87);
            break;
        case 4:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x87);
            break;
        case 5:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x87);
            break;
        case 6:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x87);
            break;
        case 7:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x87);
            break;
        case 8:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x87);
            break;
        case 9:
            f_UpdateTouchedTowerEntrance(actor);
            inl_8010B91C(actor, 0x88);
            break;
        case 10:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x88);
            break;
        case 11:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x88);
            break;
        case 12:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x88);
            break;
        case 13:
            f_UpdateTouchedTowerEntrance(actor);
            inl_8010B91C(actor, 0x89);
            break;
        case 14:
            f_UpdateLockedTowerEntrance(actor);
            inl_8010B91C(actor, 0x89);
            break;
        case 15:
            f_UpdateOpenTowerEntrance(actor);
            inl_8010B91C(actor, 0x89);
            break;
        case 16: /* only for a small Tomba */
            if (g_Tomba_statusFlags & 4) {
                f_UpdateTouchedTowerEntrance(actor);
                inl_8010B91C(actor, 0x8A);
            }
            break;
        case 17:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x8A);
            break;
        case 18:
            f_UpdateCourageTowerLaughingCryingDoorSequence(actor);
            inl_8010B91C(actor, 0x8A);
            break;
        case 19:
            f_UpdateOpenTowerEntrance(actor);
            inl_8010B91C(actor, 0x8B);
            break;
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
extern Spawn *g_CourageTowerPlacementTablesByScene[];
extern Pos g_SceneState_Pos;
typedef struct { u8 x, y, z; s8 t; } Spark;
typedef struct { s16 a, b, c, d; } S8;
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s16 x, y, z; } V3;
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks a sentinel-terminated A0G placement table, allocates matching actors, copies position and mode
 * fields, and records interior children on the scene controller. */
void f_SpawnCourageTowerActorsFromPlacementTable(Owner *a, s32 sel)
{
    Spawn *e;
    Actor *p;
    a->count = 0;
    e = g_CourageTowerPlacementTablesByScene[sel];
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

extern u8 g_EventMythicalTowerOfCourage;
/* Owns the Mythical Tower of Courage scene lifecycle, placement spawning, interior handoff, persistent pickup
 * table, event update, audio setup, child pruning, and teardown.\n\nEvent ownership atlas: completes 0x62
 * Mythical Tower of Courage. */
void f_UpdateCourageTowerSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnCourageTowerActorsFromPlacementTable(actor, 0U);
        f_SpawnPersistentPickupPlacementTable(0xD, 0);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnCourageTowerActorsFromPlacementTable(actor, actor->subtype);
        }
        if (g_EventMythicalTowerOfCourage != 0xFF) {
            f_UpdateEvent(0x62);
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
    u32 uv2;
    u32 rgb3;
    u16 x3, y3;
    u32 uv3;
} T2PolyGT4;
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

u32 *f_DrawOverlayGt3Batch_8010C3A4(u32 *f, u32 *ot, s32 n)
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

/* As f_DrawPackedColorGt4Batch of the other areas, but what is very near is put at depth 40 at least. */
u32 *f_DrawOverlayGt4Batch_8010C664(u32 *f, u32 *ot, s32 n)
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
                            /* never nearer than 40 */
                            do {
                                if ((u32)(*otz + 399) < 439) {
                                    *otz = 40;
                                }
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
    f_DrawOverlayGt4Batch_8010C664(f_DrawOverlayGt3Batch_8010C3A4(p, b, lo), b, packed >> 16);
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

extern u16 D_8010D5C0[][2];
extern s32 g_AreaVoiceDiscBaseSector;
/* Resolves a table-selected streamed-audio sector range for Mythical Tower of Courage and starts it on the
 * selected channel. */
void f_PlayCourageTowerStreamedAudioSegment(s16 a, s16 b)
{
    s32 base;
    u16 *t;
    if (a == 0) {
        t = D_8010D5C0[0];
        base = g_AreaVoiceDiscBaseSector;
        base += t[b * 2] * 32;
        f_StartStreamedAudioRange(3, base, base + (t[b * 2 + 1] + 1) * 32, 0);
    }
}
