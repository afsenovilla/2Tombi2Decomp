/* BIN/A0K.BIN: the Tiny Mouse Village and the Berry Nuts field. An area overlay: its actors, its terrain and
 * drawing rules, and its scenes. Only one area is in memory at a time, so the same address holds other code in
 * another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 g_ScriptedInteractionMode;
extern u8 D_800BF840;
extern u8 g_Tomba_active;

/* Shows or hides the movement hint actor while Tomba moves freely. */

/* Shows or hides the movement hint actor while Tomba moves freely. */

void f_UpdateFreeRoamMovementHintController(Actor *actor) {
    u8 *p;
    s32 s;
    s32 k;
    s32 rs_k50;

    switch (actor->state) {
    case 0:
        actor->active = 0;
        AS_PTR(actor->linked) = NULL;
        actor->animation = 0xFF;
        actor->state++;
        break;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            if (actor->linked != NULL) {
                p = actor->linked;
                if (p[4] < 2) {
                    p[4] = 3;
                }
                AS_PTR(actor->linked) = NULL;
            }
            f_ConsumeMovementHintCompletionRequest();
        } else {
            f_ConsumeMovementHintCompletionRequest();
            if (g_Tomba_active == 0) {
                return;
            }
            k = D_800BF840;
            if ((k & 0x40) && f_IsMovementHintSeen(s = k & 0xF) == 0) {
                if (actor->linked == NULL) {
                    AS_PTR(actor->linked) = f_SpawnMovementHintActor(s, 0);
                    f_UnlockMovementHint(s);
                    actor->animation = s;
                } else if ((p = actor->linked)[4] >= 2) {
                    AS_PTR(actor->linked) = NULL;
                } else if (actor->animation != s) {
                    p[4] = 3;
                    AS_PTR(actor->linked) = NULL;
                }
            } else {
                if (actor->linked != NULL) {
                    p = actor->linked;
                    if (p[4] < 2) {
                        p[4] = 3;
                    }
                    AS_PTR(actor->linked) = NULL;
                }
            }
        }
        break;
    case 2:
        rs_k50 = 3;
        actor->state = rs_k50;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
    D_800BF840 = 0;
}

void f_UpdateFreeRoamMovementHintController();
u8 *f_SpawnFreeRoamMovementHintController(void)
{
    u8 *a = f_AllocateActorRecordByType(0, 3, 1);

    if (a == NULL) {
        return NULL;
    }
    *(void **)(a + 0x1C) = f_UpdateFreeRoamMovementHintController;
    a[2] = 1;
    a[0x28] |= 0x80;
    return a;
}

extern s32 g_ContactAngle_s32;
extern s16 D_1F80018E;
extern u8 *D_1F800184;
extern u16 D_1F80008C;
void f_HandleTombaTalkingObjectContact(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(AS_S16(tomba->appearanceFlags) & 0x8000) && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x2001) {
            D_1F80018E = 0x1400;
            D_1F800184 = actor;
            D_800BF840 = 0x4B;
        }
    }
    if (actor->flags & 2) {
        if (D_1F80008C <= actor->radius) {
            actor->onGround = 1;
        }
    } else if (tomba->radius + actor->radius >= D_1F80008C) {
        s32 temp_s0;
        s32 temp_lo;

        ang += 0x800;
        temp_s0 = (s32) (rcos(ang) * (tomba->radius + actor->radius)) >> 0xC;
        temp_lo = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = (s16) (AS_U16(actor->x) + temp_s0);
        tomba->z = (s16) (AS_U16(actor->z) - (temp_lo >> 0xC));
    }
}

extern u8 g_SceneState[];
void f_HandleTombaTalkingNpcContact(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(tomba->appearanceFlags & 0x200) && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        if (abs((s16)((ang - tomba->rotY) << 4)) < 0x2001) {
            D_1F80018E = 0x1200;
            D_1F800184 = actor;
            g_SceneState[0x38] = 0x4B;
        }
    }
    if (tomba->radius + actor->radius >= D_1F80008C) {
        s32 temp_s0;
        s32 temp_lo;

        ang += 0x800;
        temp_s0 = (s32) (rcos(ang) * (tomba->radius + actor->radius)) >> 0xC;
        temp_lo = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = (s16) (actor->x + temp_s0);
        tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
    }
}

extern s16 D_1F80018C;
void f_HandleTombaItemUseContact(Tomba *tomba, Actor *actor)
{
    s32 *ang;
    s32 d;
    s32 m;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
        return;
    }
    ang = &g_ContactAngle_s32;
    {
        s32 temp_s0 = (s32) (rcos(*ang + 0x800) * (tomba->radius + actor->radius)) >> 0xC;
        s32 temp_lo = rsin(*ang + 0x800) * (tomba->radius + actor->radius);
        m = g_ScriptedInteractionMode;
        tomba->x = (s16) (actor->x + temp_s0);
        tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
    }
    if (m != 0) {
        return;
    }
    {
        u16 w = tomba->rotY;
        s32 v = *(u16 *)ang & 0xFFF;

        D_1F80018C = v;
        d = abs((s16)((v - w) << 4));
    }
    if (d < 0x4001) {
        if (actor->variant == 0xE) {
            D_1F80018E = 0x4400;
        } else {
            D_1F80018E = 0x4800;
        }
        D_1F800184 = actor;
        actor->hitAngle = 1;
        if (tomba->unk61 != 0x80) {
            D_800BF840 = 0x4D;
        }
    }
}

extern u16 g_ContactAngle_u16_2;
extern void SetDrawMode(void *, s32, s32, s32, s32);
void f_HandleTombaTalkingNpcContact_80109C0C(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (tomba->appearanceFlags & 0x200) {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
            return;
        }
        ang = g_ContactAngle_u16_2 & 0xFFF;
    } else {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 2) == 0) {
            return;
        }
        actor->hitAngle = 1;
        if (D_1F80008C > tomba->radius + actor->radius + 0x5A) {
            return;
        }
        actor->hitAngle = 2;
        ang = g_ContactAngle_u16_2 & 0xFFF;
        if (g_ScriptedInteractionMode == 0 && !(actor->flags & 2) && abs((s16)((ang - tomba->rotY) << 4)) < 0x2001) {
            D_1F80018E = 0x4000;
            D_1F800184 = actor;
            D_800BF840 = 0x4C;
        }
    }
    if (tomba->radius + actor->radius >= D_1F80008C) {
        s32 s;
        s32 c;

        ang += 0x800;
        s = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        c = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = actor->x + s;
        tomba->z = actor->z - (c >> 12);
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern u8 g_ActorLoopCount_u8;
extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
void f_DispatchTombaObjectContacts(Actor *actor)
{
    u8 **l;
    Actor *e;

    l = g_ActorListB;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            switch (e->variant) {
            case 14:
            case 15:
            case 0x39:
                f_ResolveActorPairContactMode0(actor, e);
                break;
            }
        }
    }
    l = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            if (e->allocClass == 9) {
                f_ResolveActorPairContactMode0(actor, e);
            } else if (e->variant == 8) {
                f_SnapActorOntoCylinderTop(actor, e);
            }
        }
    }
}

typedef struct { s16 r, h; } BerryExt9F14;
extern BerryExt9F14 D_801186C0[];
u16 SquareRoot0();
/* Tests Tomba against one 16-byte Berry Nuts field entry using per-kind horizontal and vertical extents.
 * Nonzero entry kinds queue resource message 0x67 once and arm a 0x5A-tick feedback state; the return value
 * reports contact. */
s32 f_TestBerryNutsFieldEntryCollision(Actor *actor, u8 *e)
{
    s32 k;
    s16 dx = actor->x - U16_AT(e, 4);
    s16 dz = actor->z - U16_AT(e, 8);
    u16 d;
    u16 y;
    s32 k_c9;

    k = e[3];
    k_c9 = k;
    d = SquareRoot0(dx * dx + dz * dz);
    if (actor->radius + D_801186C0[k].r < d) {
        return 0;
    }
    y = actor->y - U16_AT(e, 6) + (actor->heightOffset + (u16)D_801186C0[k].h);
    if (y > actor->height + D_801186C0[k].h * 2) {
        return 0;
    }
    if (k_c9 != 0) {
        if (actor->behaviour == 0) {
            f_QueueResourceMessage(0x67, 0x41);
        }
        actor->behaviour = 1;
        actor->timer = 0x5A;
    }
    return 1;
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern s32 D_800BF85C;
typedef struct {
    u8 pad[0xA];
    s16 count;
    u8 *entries;
    u32 pending;
    u32 done;
} RewardSet;
/* f_CollectFirstCollidingBerryNutsFieldEntry, inlined */
static inline void inl_8010A550(Tomba *tomba, Actor *actor)
{
    RewardSet *r = (RewardSet *)((u8 *)&actor->unk60);
    u8 *e = r->entries;
    s32 i;
    u32 bit;

    for (i = 0; i < r->count; i++, e += 0x10) {
        bit = 1 << i;
        if ((r->pending & bit) && f_TestBerryNutsFieldEntryCollision(tomba, e)) {
            r->done |= bit;
            r->pending &= ~bit;
            f_ResolveBerryNutsFieldEntryContact(actor, e, 0);
            return;
        }
    }
}
/* Processes Tomba's current A0K actor-contact list. Ordinary contact classes use native retirement handling;
 * class 8 walks active Berry Nuts field-entry bits while minigame state is 2, marks the first collided entry
 * collected, clears its active bit, and resolves its score or hazard response. */
void f_ProcessBerryNutsPlayerActorContacts(Tomba *tomba)
{
    u8 **l;
    Actor *e;

    if (tomba->health == 0) {
        return;
    }
    if (((s8 *)g_SceneState)[5] != 0) {
        return;
    }
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    l = g_ActorListC;
    g_ActorLoopCount_u8 = g_ActorListCCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags != 1) {
            continue;
        }
        switch (e->variant) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
            f_RetireActorOnTombaContact(tomba, e);
            break;
        case 5:
        case 6:
            break;
        case 8:
            if (D_800BF85C == 2) {
                inl_8010A550(tomba, e);
            }
            break;
        }
    }
}

extern u8 g_ActorLoopCount2;
extern u8 g_Tomba[];
/* f_DispatchContactsForNpcActors, inlined */
static inline void inl_8010A4A0(void)
{
    u8 **l = g_ActorListC;
    Actor *e;

    g_ActorLoopCount2 = g_ActorListCCount;
    while (g_ActorLoopCount2 != 0) {
        e = *l;
        g_ActorLoopCount2--;
        l++;
        if (!(e->flags & 2)) {
            switch (e->variant) {
            case 0:
            case 4:
            case 5:
                f_DispatchTombaObjectContacts(e);
                break;
            }
        }
    }
}
/* f_ResolveTombaListAContacts, inlined */
static inline void inl_8010A62C(Tomba *tomba)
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
                f_HandleTombaTalkingNpcContact_80109C0C(tomba, e);
            } else if (e->variant == 8) {
                f_HandleTombaTalkingObjectContact(tomba, e);
            }
        }
    }
}
static inline void inl_list148_8010A1F8(Tomba *tomba)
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
                f_HandleTombaItemUseContact(tomba, b);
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
            case 0x4B:
                f_HandleTombaTalkingNpcContact(tomba, b);
                break;
            }
        }
    }
}
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void)
{
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        f_ProcessBerryNutsPlayerActorContacts(tomba);
        inl_8010A62C(tomba);
        inl_list148_8010A1F8(tomba);
        break;
    case 0:
    case 2:
    case 6:
        break;
    }
    inl_8010A4A0();
}

void f_DoNothing(void) {
}

void f_DispatchContactsForNpcActors(void)
{
    u8 **l = g_ActorListC;
    Actor *e;

    g_ActorLoopCount2 = g_ActorListCCount;
    while (g_ActorLoopCount2 != 0) {
        e = *l;
        g_ActorLoopCount2--;
        l++;
        if (!(e->flags & 2)) {
            switch (e->variant) {
            case 0:
            case 4:
            case 5:
                f_DispatchTombaObjectContacts(e);
                break;
            }
        }
    }
}

/* Walks one Berry Nuts field actor's active-entry mask, resolves the first entry colliding with Tomba, moves
 * that bit to the collected mask, and dispatches the entry reward or hazard response. */
void f_CollectFirstCollidingBerryNutsFieldEntry(Actor *actor, Actor *other)
{
    RewardSet *r = (RewardSet *)((u8 *)&other->unk60);
    u8 *e = r->entries;
    s32 i;
    u32 bit;

    for (i = 0; i < r->count; i++, e += 0x10) {
        bit = 1 << i;
        if ((r->pending & bit) && f_TestBerryNutsFieldEntryCollision(actor, e)) {
            r->done |= bit;
            r->pending &= ~bit;
            f_ResolveBerryNutsFieldEntryContact(other, e, 0);
            return;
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
                f_HandleTombaTalkingNpcContact_80109C0C(tomba, e);
            } else if (e->variant == 8) {
                f_HandleTombaTalkingObjectContact(tomba, e);
            }
        }
    }
}

void f_DispatchTombaSceneryContacts(Tomba *tomba)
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
                f_HandleTombaItemUseContact(tomba, b);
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
            case 0x4B:
                f_HandleTombaTalkingNpcContact(tomba, b);
                break;
            }
        }
    }
}

typedef struct { u16 acc, inc, max, dec; } SpeedTbl;
extern SpeedTbl D_800A455C[];
extern SpeedTbl D_800A4574;
extern u16 g_CameraYaw;
typedef struct { s16 pad; s16 x; s16 pad2; s16 y; s16 pad3; s16 z; } PosV;
extern u8 g_TombaCutsceneControl_u8;
extern u16 g_TombaTargetYaw;
extern u8 D_1F80027A;
extern u8 g_ItemUseState;
static inline void fall_step(Tomba *tomba)
{
    f_ResolveFreeRoamTombaGround(tomba);
    if (tomba->onGround != 0) {
        if (tomba->unk50 > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        tomba->unk50 = 0;
    } else {
        tomba->unk50 += 0x360;
        if (tomba->unk50 > 0x3E00) {
            tomba->unk50 = 0x3E00;
        }
        POS_Y(tomba) += tomba->unk50 << 8;
    }
}
/* Turns arg1 towards arg0 in steps that get shorter as the angles close up. */
s32 f_StepAngleTowardEased(s32 arg0, s32 arg1, s32 arg2) {
    s32 var_v0;
    s16 temp_a0;

    temp_a0 = (arg0 - arg1) & 0xFFF;
    if (temp_a0 == 0) {
        return arg1 & 0xFFF;
    }
    if ((u32)temp_a0 < 0x800) {
        if ((s32) temp_a0 >= 0x100) {
            if (arg2 == 0) {
                var_v0 = arg1 + 0x10;
            } else {
                var_v0 = arg1 + (arg2 << 5);
            }
        } else if ((s32) temp_a0 >= 0x30) {
            if (arg2 == 0) {
                var_v0 = arg1 + 8;
            } else {
                var_v0 = arg1 + (arg2 * 8);
            }
        } else if ((s32) temp_a0 >= 0x20) {
            if (arg2 == 0) {
                var_v0 = arg1 + 4;
            } else {
                var_v0 = arg1 + (arg2 * 4);
            }
        } else if ((s32) temp_a0 >= 0x10) {
            if (arg2 == 0) {
                var_v0 = arg1 + 2;
            } else {
                var_v0 = arg1 + (arg2 * 2);
            }
        } else {
            var_v0 = arg1 + 1;
        }
    } else if ((s32) temp_a0 < 0xF01) {
        if (arg2 == 0) {
            var_v0 = arg1 - 0x10;
        } else {
            var_v0 = arg1 - (arg2 << 5);
        }
    } else if ((s32) temp_a0 < 0xFD1) {
        if (arg2 == 0) {
            var_v0 = arg1 - 8;
        } else {
            var_v0 = arg1 - (arg2 * 8);
        }
    } else if ((s32) temp_a0 < 0xFE1) {
        if (arg2 == 0) {
            var_v0 = arg1 - 4;
        } else {
            var_v0 = arg1 - (arg2 * 4);
        }
    } else if ((s32) temp_a0 < 0xFF1) {
        if (arg2 == 0) {
            var_v0 = arg1 - 2;
        } else {
            var_v0 = arg1 - (arg2 * 2);
        }
    } else {
        var_v0 = arg1 - 1;
    }
    return var_v0 & 0xFFF;
}

typedef struct { s16 xl, xh; s32 y; s16 zl, zh; } CamA99C;
typedef struct { s32 x, y, z; } CamA99Cw;
extern CamA99C g_Camera_CamA99C;
extern s16 g_CameraDistance;
void f_PlaceCameraAroundTomba(u8 *c, Tomba *tomba, s32 ang) {
    s32 s;
    s32 m;
    s16 d;
    s16 x;
    s16 z;
    s16 r;
    s16 len;
    ang &= 0xFFF;
    if (c[0x64] == 1) {
        d = (u32)(-(rcos(S16_AT(c, 0xA)) * -S16_AT(c, 0x6C))) >> 12;
    } else {
        d = (u32)(-(rcos(S16_AT(c, 0xA)) * (g_CameraDistance + S32_AT(c, 0x58)))) >> 12;
    }
    x = tomba->x + ((rcos(ang) * d) >> 12);
    z = tomba->z - ((rsin(ang) * d) >> 12) - (u16)g_Camera_CamA99C.zh;
    x -= (u16)g_Camera_CamA99C.xh;
    r = ratan2(-z, x);
    len = SquareRoot0(x * x + z * z);
    ((CamA99Cw *)&g_Camera_CamA99C)->x += rcos(r) * len;
    ((CamA99Cw *)&g_Camera_CamA99C)->z -= rsin(r) * len;
    if (len <= 0x190) {
        c[0x66] |= 1;
    }
}

extern u8 g_Camera[];
extern u16 D_1F800240_u16;
void f_ClampPointToBerryNutsField(s16 *a, s16 m);
void f_UpdateBerryNutsFieldCamera(u8 *a, Tomba *tomba, s32 ang)
{
    s16 v[6];
    u8 *c = g_Camera;
    s32 t = ang & 0xFFF;
    s16 dist = -U16_AT(c, 0x1E);
    s32 x;

    x = AS_U16(tomba->x) + ((rcos(t) * dist) >> 12);
    v[5] = AS_U16(tomba->z) - ((rsin(t) * dist) >> 12);
    v[1] = x;
    f_ClampPointToBerryNutsField(v, 0x190);
    S16_AT(c, 2) = v[1];
    S16_AT(c, 0xA) = v[5];
    switch (a[5]) {
    case 0:
        S16_AT(c, 6) = U16_AT(AS_S32(tomba->linked), 0x32) - 0x1F4;
        a[0x66] = 3;
        break;
    case 1:
        S16_AT(a, 0x86) = U16_AT(c, 0x12) + D_1F800240_u16;
        S16_AT(a, 0x88) = U16_AT(c, 6) + D_1F800240_u16;
        S16_AT(a, 0x6A) = 0;
        a[5] = 2;
        break;
    case 2:
        S16_AT(c, 0x12) = U16_AT(a, 0x86) + (rsin(S16_AT(a, 0x6A)) >> 7) - D_1F800240_u16;
        S16_AT(c, 6) = U16_AT(a, 0x88) + (rsin(S16_AT(a, 0x6A)) >> 7) - D_1F800240_u16;
        S16_AT(a, 0x6A) += 0x100;
        if (S16_AT(a, 0x6A) > 0x1000) {
            a[5] = 0;
        }
        f_StartControllerVibration(0, 0, 0x81, 6);
        break;
    }
}

#define S16F(p, o) (((struct { u8 pad[o]; s16 v; } *)(p))->v)
extern u8 g_CameraState_u8Array[];
extern u8 g_GameplayPhase;
/* f_SetCameraPositionAroundTomba, inlined */
static inline void inl_8010B470(u8 *a, s16 ang)
{
    Tomba *tomba = g_Tomba;
    u8 *c;
    s16 r;
    s16 x;

    r = -(rcos(*(s16 *)(a + 0xA)) * (*(s16 *)((c = g_Camera) + 0x1E) + *(s32 *)(a + 0x58))) >> 12;
    x = tomba->x + ((rcos(ang) * r) >> 12);
    *(s16 *)(c + 0xA) = tomba->z - ((rsin(ang) * r) >> 12);
    *(s16 *)(c + 0x2) = x;
    a[0x66] |= 1;
}
/* f_TurnVillageCameraWithTomba, inlined */
static inline void inl_8010B54C(u8 *a, Tomba *tomba)
{
    s32 d = ((AS_U16(tomba->rotY) - *(u16 *)(a + 0x52)) << 20) >> 8;

    if (tomba->speed != 0) {
        *(s16 *)(a + 0x52) += d / ((tomba->targetSpeed << 12) / (tomba->speed >> 3));
    }
}
/* f_SetVillageCameraHeight, inlined */
static inline void inl_8010B5EC(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        v = -(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
    } else {
        v = (rsin(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
    }
    y = b + v;
    *(s16 *)(a + 0xE) = y;
    c = g_Camera;
    d = *(s16 *)(c + 6) - y;
    if ((u16)(d + 10) >= 21) {
        *(s32 *)(c + 4) -= d << 13;
    } else {
        *(s16 *)(c + 6) = y;
        a[0x66] |= 2;
    }
}
/* f_SetVillageCameraHeight, inlined (base offset form) */
static inline void inl_8010B5EC_c(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        v = -(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
    } else {
        v = (rsin(*(s16 *)(a + 0xA)) * (*(s16 *)(g_Camera + 0x1E) + *(s32 *)(a + 0x58))) >> 12;
    }
    y = b + v;
    *(s16 *)(a + 0xE) = y;
    c = g_Camera;
    d = *(s16 *)(c + 6) - y;
    if ((u16)(d + 10) >= 21) {
        *(s32 *)(c + 4) -= d << 13;
    } else {
        *(s16 *)(c + 6) = y;
        a[0x66] |= 2;
    }
}
/* The camera of an area where Tomba walks in every direction. */
void f_UpdateFreeRoamCamera(u8 *a)
{
    u8 *c;
    Tomba *tomba = g_Tomba;
    u8 *e;
    s16 v[8];

    switch (a[2]) {
    case 0:
        e = g_CameraState_u8Array;
        *(s16 *)(e + 0x6C) = 0x500;
        *(s16 *)(e + 0x6E) = 0xA0;
        c = g_Camera;
        a[0x65] = 0;
        *(s32 *)(a + 0x58) = 0;
        *(s16 *)(c + 0x1E) = -0x7D0;
        *(s16 *)(a + 0x68) = 0;
        *(s16 *)(a + 0x6A) = 0;
        a[5] = 0;
        a[3] = 0;
        *(s16 *)(a + 0xA) = 0x100;
        *(s16 *)(a + 0x52) = tomba->rotY + 0x800;
        S16F(a, 0xE) = tomba->y + ((rsin(*(s16 *)(a + 0xA)) * *(s16 *)(c + 0x1E)) >> 12);
        if ((u32)(g_GameplayPhase - 5) < 2) {
            *(s16 *)(a + 0xA) = 0x160;
            *(s32 *)(a + 0x58) = 0x320;
            a[2] = 5;
            inl_8010B470(a, (*(s16 *)(a + 0x52) + 0x800) & 0xFFF);
            inl_8010B5EC_c(a, *(s16 *)(a + 0x3E));
            f_SnapCameraPositionAndRebuildView(a, POS(tomba));
            break;
        }
        if (g_GameState.pad1[0] < 4) {
            a[2]++;
            inl_8010B470(a, (*(s16 *)(a + 0x52) + 0x800) & 0xFFF);
        } else {
            *(s16 *)(c + 0x1E) = -0x708;
            *(s16 *)(a + 0xA) = 0;
            a[2] = 2;
            if (g_GameState.pad1[0] == 5) {
                *(s16 *)(a + 0x52) = tomba->rotY;
            }
            inl_8010B470(a, *(s16 *)(a + 0x52) & 0xFFF);
        }
        break;
    case 1:
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        v[1] = 0x3DB8;
        v[3] = -0x9B5;
        v[5] = 0x1FBA;
        f_ApproachFixedPosition3D(g_Camera, v, 0);
        break;
    case 2:
    case 3:
        if (D_800BF85C == 0) {
            *(s16 *)(a + 0x52) = f_StepAngleTowardEased(tomba->planeYaw, *(s16 *)(a + 0x52), 1);
        } else {
            inl_8010B54C(a, tomba);
        }
        f_UpdateBerryNutsFieldCamera(a, tomba, (s16)(*(s16 *)(a + 0x52) + 0x800));
        f_RebuildCameraViewTransform(a);
        break;
    case 4:
        a[2]++;
        f_SetCameraFocusPosition(POS(tomba));
        *(s32 *)(a + 0x58) = 0x320;
        *(s16 *)(a + 0xA) = 0x160;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_PlaceCameraAroundTomba(a, tomba, (s16)(*(s16 *)(a + 0x52) + 0x800));
        inl_8010B5EC(a, *(s16 *)(a + 0x3E));
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        break;
    }
}

/* Follows Tomba from a fixed direction (areas with free movement). */
void f_UpdateFreeRoamFixedYawCamera(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s16 v[8];
    s32 y;
    u32 t;
    s32 h;
    u8 *c;
    s32 d;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x52) = 0x1400 - g_CameraYaw;
        a[4]++;
        break;
    case 1:
        v[1] = AS_U16(tomba->x);
        v[3] = AS_U16(tomba->y) - 0x80;
        v[5] = AS_U16(tomba->z);
        f_ApproachCameraPositionAndRebuildView(a, v);
        f_PlaceCameraAroundTomba(a, tomba, *(s16 *)(a + 0x52));
        y = AS_U16(tomba->y) - 0x80;
        if (a[0x64] == 1) {
            t = (u32)-(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
        } else {
            t = (u32)(rsin(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
        }
        h = y + t;
        c = g_Camera;
        *(s16 *)(a + 0xE) = h;
        d = *(u16 *)(c + 6) - h;
        if ((u16)(d + 10) >= 0x15) {
            *(s32 *)(c + 4) -= (d << 16) >> 3;
        } else {
            *(s16 *)(c + 6) = h;
            a[0x66] |= 2;
        }
        break;
    }
}

/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
}

/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void) {
}

/* Puts the camera on a circle around Tomba at angle ang. */
void f_SetCameraPositionAroundTomba(u8 *a, s16 ang)
{
    Tomba *tomba = g_Tomba;
    u8 *c;
    s16 r;
    s16 x;

    r = -(rcos(*(s16 *)(a + 0xA)) * (*(s16 *)((c = g_Camera) + 0x1E) + *(s32 *)(a + 0x58))) >> 12;
    x = tomba->x + ((rcos(ang) * r) >> 12);
    *(s16 *)(c + 0xA) = tomba->z - ((rsin(ang) * r) >> 12);
    *(s16 *)(c + 0x2) = x;
    a[0x66] |= 1;
}

void f_TurnVillageCameraWithTomba(u8 *a, u8 *b)
{
    s32 d = ((*(u16 *)(b + 0x56) - *(u16 *)(a + 0x52)) << 20) >> 8;

    if (*(s16 *)(b + 0x44) != 0) {
        *(s16 *)(a + 0x52) += d / ((*(s16 *)(b + 0x15E) << 12) / (*(s16 *)(b + 0x44) >> 3));
    }
}

void f_SetVillageCameraHeight(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        v = -(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
    } else {
        v = (rsin(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
    }
    y = b + v;
    *(s16 *)(a + 0xE) = y;
    c = g_Camera;
    d = *(s16 *)(c + 6) - y;
    if ((u16)(d + 10) >= 21) {
        *(s32 *)(c + 4) -= d << 13;
    } else {
        *(s16 *)(c + 6) = y;
        a[0x66] |= 2;
    }
}

extern s16 D_1F8001C6;
extern u8 g_InteriorTransitionGate;
void f_FollowTombaWithCameraYaw(u8 *a, u8 *b)
{
    if (D_1F8001C6 != 0) {
        *(s16 *)(a + 0x52) = f_StepAngleTowardEased(*(s16 *)(b + 0x56), *(s16 *)(a + 0x52), 2);
    } else if (g_InteriorTransitionGate == 0 && b[0x17A] == 0) {
        *(s16 *)(a + 0x52) = f_StepAngleTowardEased(*(s16 *)(b + 0x56), *(s16 *)(a + 0x52), 1);
    }
}

void f_SetVillageCameraDistance(void)
{
    CameraState *c = &g_CameraState;

    c->unk6C = 0x500;
    c->unk6E = 0xA0;
}

typedef struct { s16 a, b, c, d; } SpeedRow8010A8D0;
extern SpeedRow8010A8D0 D_800A455C_SpeedRowArray[];
extern SpeedRow8010A8D0 D_800A4574_SpeedRow;
extern s32 D_8011FC18[];
/* f_UpdateFreeRoamMovementSpeed with every limit a quarter higher. */
void f_UpdateFreeRoamDashSpeed(Tomba *tomba) {
    SpeedRow8010A8D0 *p;
    u32 acc;
    s32 four = 4;
    u16 dec, max;
    s32 t, step, dec2, v, ang;
    u16 ang2;
    u8 f;

    /* the row of the table by the trousers; one row for all when he is ill */
    if (tomba->statusFlags & 0x30) {
        p = &D_800A4574_SpeedRow;
    } else {
        p = &D_800A455C_SpeedRowArray[tomba->pants];
    }
    acc = (u32)(p->a * 5) >> 2;
    dec = (u32)(p->b * 5) >> 2;
    max = (u32)(p->c * 5) >> 2;
    t = (p->d * 5) >> 2;
    dec2 = t - 0x240;
    step = t;
    /* slower inside */
    if (g_SceneState[0xE] != 0 && g_SceneState[0x45] != 0) {
        v = 0xC0F;
        tomba->targetSpeed = v;
        max = v;
    } else if (tomba->dashing != 0) {
        /* faster when he dashes */
        acc = (u32)((s16)acc * 19) >> 4;
        dec = (s16)dec * 3;
        v = ((s16)max * 19) >> 4;
        tomba->targetSpeed = v;
        max = v;
    } else {
        switch ((s8)tomba->unk14B) {
        case 1:
            v = 0xF13;
            break;
        case 2:
            v = 0x1553;
            break;
        case 0:
        default:
            v = (p->c * 5) >> 2;
            break;
        }
        tomba->targetSpeed = v;
    }
    f = tomba->facing;
    /* No direction pressed: brake. */
    if (f & 0x80) {
        AS_U16(tomba->speed) -= step;
        if (tomba->speed <= 0) {
            tomba->speed = 0;
            if (tomba->moveSide == 4) {
                tomba->rotY = AS_U16(tomba->recoveryTimer);
            }
            tomba->moveSide = 2;
        }
        return;
    }
    ang = (((f & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    ang2 = ang;
    /* the direction, by the camera */
    if ((u32)(((ang - AS_U16(tomba->rotY)) & 0xFFF) - 0x601) < 0x3FF) {
        acc = four;
        /* Turning back: slide to a stop, then go the other way. */
        if (tomba->moveSide == acc) {
            AS_U16(tomba->speed) -= step;
            if (tomba->speed <= 0) {
                tomba->speed = max;
                tomba->moveSide = 0;
                tomba->rotY = ang;
            }
            return;
        }
        if (tomba->speed >= (s16)max * 3 / 4) {
            tomba->recoveryTimer = ang;
            tomba->moveSide = acc;
            tomba->unk96 = abs(tomba->speed) / (s16)step - 7;
            if (tomba->unk96 <= 0) {
                tomba->unk96 = 1;
            }
            AS_U16(tomba->speed) -= step;
            return;
        }
        AS_U16(tomba->speed) -= dec;
        if (tomba->speed < 0) {
            tomba->speed = 0;
        }
        tomba->rotY = f_StepWrappedAngleToward(ang, tomba->rotY, 0x80, acc);
    } else {
        /* Speed up, down to the target, or stay. */
        if (tomba->moveSide == 2) {
            tomba->moveSide = 0;
            AS_U16(tomba->speed) += acc;
        } else if (tomba->moveSide == 4) {
            AS_U16(tomba->speed) -= step;
            if (tomba->speed <= 0) {
                tomba->speed = max;
                tomba->moveSide = 0;
                tomba->rotY = ang;
            }
        } else {
            if (tomba->speed < (s16)acc) {
                tomba->speed = acc;
            } else if (tomba->targetSpeed < tomba->speed) {
                AS_U16(tomba->speed) -= dec2;
                if (tomba->speed < tomba->targetSpeed) {
                    tomba->speed = tomba->targetSpeed;
                }
            } else {
                AS_U16(tomba->speed) += dec;
                if (tomba->targetSpeed < tomba->speed) {
                    tomba->speed = tomba->targetSpeed;
                }
            }
            tomba->moveSide = 0;
        }
        tomba->rotY = f_StepWrappedAngleToward(ang2, tomba->rotY, 0x80, acc);
    }
}

/* Speeds Tomba up or down by the pants worn and turns Tomba towards the direction pressed. */
void f_UpdateFreeRoamMovementSpeed(u8 *a)
{
    SpeedTbl *t;
    u32 acc;
    u32 inc;
    u16 dec;
    u16 dec2;
    u8 c;
    u16 ang;

    if (a[0x174] & 0x30) {
        t = &D_800A4574;
    } else {
        t = &D_800A455C[a[0x6D]];
    }
    acc = t->acc;
    inc = t->inc;
    dec = t->dec;
    dec2 = dec - 0x240;
    if (a[0x165] != 0) {
        do {
            acc = (u32)((s16)acc * 19) >> 4;
        } while (0);
        inc = (u32)((s16)inc * 19) >> 4;
        S16_AT(a, 0x15E) = ((s16)t->max * 19) >> 4;
    } else {
        switch ((s8)a[0x14B]) {
        case 1:
            S16_AT(a, 0x15E) = 0xC0F;
            break;
        case 2:
            S16_AT(a, 0x15E) = 0x110F;
            break;
        case 0:
        default:
            S16_AT(a, 0x15E) = t->max;
            break;
        }
    }
    c = a[0x147];
    if (c & 0x80) {
        U16_AT(a, 0x44) -= dec;
        if (S16_AT(a, 0x44) <= 0) {
            S16_AT(a, 0x44) = 0;
            a[0x149] = 2;
        }
    } else {
    ang = (((c & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    if (a[0x149] == 2) {
        a[0x149] = 0;
        U16_AT(a, 0x44) += acc;
    } else {
        if (S16_AT(a, 0x44) < (s16)acc) {
            S16_AT(a, 0x44) = acc;
        } else if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
            U16_AT(a, 0x44) -= dec2;
            if (S16_AT(a, 0x44) < S16_AT(a, 0x15E)) {
                S16_AT(a, 0x44) = S16_AT(a, 0x15E);
            }
        } else {
            U16_AT(a, 0x44) += inc;
            if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
                S16_AT(a, 0x44) = S16_AT(a, 0x15E);
            }
        }
        a[0x149] = 0;
    }
    S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x40, inc);
    }
}

void f_UpdateTombaFootstepEffects(u8 *a)
{
    PosV v;
    PosV w;
    u8 *e;

    if (--*(s16 *)(a + 0x40) != 0) {
        return;
    }
    if (a[0x29] == 3) {
        v.x = *(s16 *)(a + 0x2E);
        v.y = *(s16 *)(a + 0x32) + *(s16 *)(a + 0x84);
        v.z = *(s16 *)(a + 0x36);
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x50);
        f_PlaySoundEffect(2, 0, 0);
        if (a[0x46] == 0x10) {
            *(s16 *)(a + 0x40) = 0xB;
        } else {
            *(s16 *)(a + 0x40) = 9;
        }
        return;
    }
    switch (a[0x46]) {
    case 4:
    case 6:
    case 8:
    case 10:
        if (*(s16 *)(a + 0x42) == 0) {
            f_PlaySoundEffect(0, -3, 0);
        } else {
            f_PlaySoundEffect(0, 5, 0);
        }
        *(s16 *)(a + 0x40) = 9;
        *(s16 *)(a + 0x42) = 1 - *(s16 *)(a + 0x42);
        break;
    case 12:
    case 14:
        f_PlaySoundEffect(1, 0, 0);
        *(s16 *)(a + 0x40) = 9;
        break;
    case 16:
        f_PlaySoundEffect(1, 0, 0);
        *(s16 *)(a + 0x40) = 0xB;
        {
            u8 *q = a + 0x2C;

            w.x = *(s16 *)(q + 2);
            w.y = *(s16 *)(q + 6) + *(s16 *)(a + 0x84);
            w.z = *(s16 *)(q + 0xA);
        }
        e = f_SpawnTransientEffectAtFixedPosition(0x35, &w, -0x5A);
        if (e != NULL) {
            e[0x28] |= 0x80;
        }
        break;
    default:
        *(s16 *)(a + 0x40) = 9;
        break;
    }
}

extern void f_ResetTombaControlState();
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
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
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern void func_80113394();
extern void SetTexWindow();
extern s32 f_SpawnMovementHintActor();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
extern void f_ProjectAndQueueFourVertexPrimitive();
extern void f_RunActorScriptInterpreter(Actor *);
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern s32 f_TestAndQueueActorForRender(u8 *);
extern void f_LoadActorScript(Actor *, u8 *);
extern void f_QueueClass2Or9ActorForRender(Actor *);
extern s32 f_StepActorYawTowardAngle(Actor *, s32, s32);
extern void f_AdvanceActorAnimationAndStoreCompletion(Actor *);
/* Starts the interaction that a contact asked for in D_1F80018E. Returns 2 if one starts. */
s32 f_TryStartFreeRoamInteraction(Tomba *tomba)
{
    u8 **pp;
    u8 *o;
    u8 *t;
    u8 *t2;
    s16 f;
    u16 x;

    if (tomba->unk180 != 0) {
        return 0;
    }
    if (D_1F80018E & 0x1000) {
        t = D_1F800184;
        tomba->subState = 0x1F;
        tomba->step = 0;
        f = D_1F80018E;
        tomba->supportDistance = f;
        AS_PTR(tomba->linked) = t;
        if (f == 0x1000) {
            o = D_1F800184;
            D_800BF840 = 0x89;
            *o = 5;
        } else {
            D_800BF840 = 0x8B;
        }
        return 2;
    }
    if (D_1F80018E == 0x4000) {
        pp = g_ActorListAPrevious;
        g_ActorLoopCount_u8 = g_ActorListAPreviousCount;
        while (g_ActorLoopCount_u8 != 0) {
            o = *pp++;
            g_ActorLoopCount_u8--;
            if (o[0xC] == 9 && (o[0] & 1) && !(o[0] & 2) && o[0x2B] == 2 && o == D_1F800184) {
                o[0x2B] = 3;
                AS_PTR(tomba->linked) = D_1F800184;
                D_800BF840 = 0x8C;
                return 1;
            }
        }
    }
    if (D_1F80018E == 0x4400 || D_1F80018E == 0x4800) {
        pp = g_ActorListBPrevious;
        g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
        while (g_ActorLoopCount_u8 != 0) {
            o = *pp++;
            g_ActorLoopCount_u8--;
            if (o[0xC] == 4 && (u32)(o[2] - 0xE) < 2 && (o[0] & 1) && o[0x2B] == 1) {
                o[0x2B] = 3;
                D_800BF840 = 0x8D;
                t2 = D_1F800184;
                tomba->unk61 = 0x80;
                tomba->subState = 0x1F;
                tomba->step = 6;
                x = D_1F80018E;
                AS_PTR(tomba->linked) = t2;
                tomba->supportDistance = x;
                return 2;
            }
        }
    }
    return 0;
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
extern AreaPadAnalog g_ControllerTypeId;
extern u16 g_ButtonsHeld;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
/* Direction pressed, for areas with free movement: the stick, or eight directions of the d-pad (0x80 = none). */
void f_ReadFreeRoamDirectionInput(Tomba *tomba) {
    AreaPadAnalog *p = &g_ControllerTypeId;
    u8 m;

    if (p->y + p->x != 0 && p->type == 7) {
        m = p->mag1;
        if (m < p->mag0) {
            m = p->mag0;
        }
        tomba->unk14B = m;
        tomba->facing = ((u32)ratan2((s8)p->y, (s8)p->x) & 0xFFF) >> 5;
        return;
    }
    switch (g_ButtonsHeld & PAD_DIRECTIONS) {
    case 0x20:
        tomba->facing = 0;
        break;
    case 0x80:
        tomba->facing = 0x40;
        break;
    case 0x10:
        tomba->facing = 0x60;
        break;
    case 0x40:
        tomba->facing = 0x20;
        break;
    case 0x30:
        tomba->facing = 0x70;
        break;
    case 0x60:
        tomba->facing = 0x10;
        break;
    case 0x90:
        tomba->facing = 0x50;
        break;
    case 0xC0:
        tomba->facing = 0x30;
        break;
    default:
        tomba->facing |= 0x80;
        tomba->unk14B = 0;
        return;
    }
    tomba->unk14B = 3;
}

void f_UpdateFreeRoamWeaponActor(Actor *actor)
{
    u8 *t = (u8 *)&actor->unk60;
    Tomba *tomba = g_Tomba;
    PosV v;
    u8 *e;

    switch (actor->state) {
    case 0:
        actor->flags = 2;
        f_InitializeTombaWeaponAttackActor(actor);
        **(s16 **)((u8 *)&actor->parts[0]) = -0x96;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->state++;
        f_SpawnLinkedActorTrailEffect(actor, actor->variant - 1);
        {
            s16 r = tomba->rotY;

            *(s16 *)(t + 0xA) = 0x400;
            *(s16 *)(t + 8) = r;
        }
    case 1:
        switch (actor->subState) {
        case 0:
            f_PlaySoundEffect(0xB, -2, 0);
            f_PlaySoundEffect(0x22, 0, 0);
            actor->subState++;
            break;
        case 1:
            if (tomba->supportState == 2) {
                v.x = actor->x;
                v.y = actor->y + 0x5A;
                v.z = actor->z;
                f_PlaySoundEffect(0x32, 0, 0);
                e = f_SpawnTransientEffectAtFixedPosition(0x13, &v, -0x50);
                if (e != NULL) {
                    e[0x28] |= 0x80;
                }
                f_SpawnImpactTransientEffect(2, &v, 0, t + 8);
                actor->subState++;
            }
            break;
        }
        if (tomba->supportState == 0) {
            actor->state = 2;
        }
        f_AttachWeaponActorToTombaHand(actor, 1);
        actor->active = 1;
        break;
    case 2:
        actor->state++;
        break;
    case 3:
        f_FreeWorldActor(actor);
        break;
    }
}

extern s32 rsin();
extern s32 rcos();
extern s32 f_FindMeshGroundHeight(s32 *pos, s16 *off, s16 flag);
extern s16 g_ScratchVectorA[];
extern s16 g_WaterHeight;
extern s16 g_GroundHeight;
extern s16 g_GroundFlags_s16;
/* Finds the ground under Tomba in areas with free movement: below the body first, then ahead and behind. */
s32 f_ResolveFreeRoamTombaGround(Tomba *tomba)
{
    s16 *d;
    u8 *p;
    u16 r;
    s32 x, z;

    tomba->groundFlags = 0;
    if (tomba->onGround == 0) {
        p = POS(tomba);
        if (AS_S16(tomba->appearanceFlags) >= 0) {
            r = AS_U16(tomba->radius);
        } else {
            r = tomba->radius / 2;
        }
        d = g_ScratchVectorA;
        g_ScratchVectorA[0] = 0;
        d[1] = AS_U16(tomba->bodyHeight);
        d[2] = 0;
        if ((tomba->onGround = f_FindMeshGroundHeight((s32 *)p, d, 1)) == 0) {
            z = (-rsin(tomba->rotY) * (s16)r) >> 12;
            x = (rcos(tomba->rotY) * (s16)r) >> 12;
            g_ScratchVectorA[0] = x;
            d[1] = AS_U16(tomba->bodyHeight);
            d[2] = z;
            if ((tomba->onGround = f_FindMeshGroundHeight((s32 *)p, d, 1)) == 0) {
                g_ScratchVectorA[0] = -x;
                d[1] = AS_U16(tomba->bodyHeight);
                d[2] = -z;
                if ((tomba->onGround = f_FindMeshGroundHeight((s32 *)p, d, 1)) == 0) {
                    g_WaterHeight = g_GroundHeight;
                    goto end;
                }
            }
        }
        g_WaterHeight = g_GroundHeight;
        tomba->groundFlags = g_GroundFlags_s16;
        tomba->onGround &= 1;
        if (tomba->onGround != 0) {
            tomba->unk50 = 0;
            tomba->onGround |= 0x80;
        }
    }
end:
    return tomba->onGround;
}

extern s32 f_ProbeSceneWallTriangles();
void f_MoveTinyTombaForward(Tomba *tomba, s32 mode)
{
    s32 s, t;
    s16 *p;
    s32 k, k2, hi;

    if (mode == 0) {
        s = (rcos(tomba->rotY) * tomba->speed) >> 4;
        t = rsin(tomba->rotY) * tomba->speed;
        p = (s16 *)(POS(tomba));
        POS_X(tomba) += s;
        POS_Z(tomba) -= t >> 4;
        g_ScratchVectorA[0] = 0;
        g_ScratchVectorA[1] = tomba->bodyHeight;
        g_ScratchVectorA[2] = 0;
        f_ProbeSceneWallTriangles(p, g_ScratchVectorA);
    } else {
        s = (rcos(tomba->planeYaw) * tomba->speed) >> 4;
        t = rsin(tomba->planeYaw) * tomba->speed;
        p = (s16 *)(POS(tomba));
        POS_X(tomba) += s;
        POS_Z(tomba) -= t >> 4;
        k = 0xC8;
        if (p[1] < k + 0x16A8) {
            p[1] = k + 0x16A8;
        } else if (p[1] > 0x6658 - k) {
            p[1] = 0x6658 - k;
        }
        k2 = 0xC8;
        if (p[5] < k2 + 0x16A8) {
            p[5] = k + 0x16A8;
        } else if (p[5] > 0x6658 - k2) {
            p[5] = 0x6658 - k;
        }
    }
}

void f_UpdateTinyTombaStunned(u8 *a)
{
    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xE1, 4);
        f_PlaySoundEffect(0x39, 0, 0);
        *(s16 *)(a + 0x40) = 0x1E;
        a[6]++;
        f_UpdateTombaModelOrientationFromFacing(a);
    case 1:
        f_UpdateTombaMovementOrientation(a);
        *(s16 *)(a + 0x32) += 0xA;
        fall_step(a);
        if (*(s16 *)(a + 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
        } else {
            (*(s16 *)(a + 0x40))--;
        }
        break;
    case 2:
        g_TombaCutsceneControl_u8 = 0;
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xE1, 4);
        f_PlaySoundEffect(0x39, 0, 0);
        *(s16 *)(a + 0x40) = 0x1E;
        a[6]++;
        break;
    case 3:
        f_UpdateTombaModelOrientationFromFacing(a);
        if (--*(s16 *)(a + 0x40) == 0) {
            g_TombaCutsceneControl_u8 = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern s8 g_TombaCutsceneControl;
void f_UpdateTinyTombaPanicRun(Tomba *tomba) {
    s16 temp_v0;
    u16 temp_v0_3;
    u8 temp_v0_2;
    u8 temp_v1;

    temp_v1 = tomba->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        f_ResetTombaControlState(tomba);
        f_SetTombaAnimationIfChanged(tomba, 0xE0, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        tomba->motionState = 0x1EU;
        tomba->subStep = 0;
        tomba->timer = 7U;
        tomba->timer2 = 0;
        tomba->step = (u8) (tomba->step + 1);
        /* fallthrough */
    case 1:
        tomba->unk14B = 3;
        tomba->facing = (u8) (tomba->facing & 0x7F);
        f_UpdateFreeRoamDashSpeed(tomba);
        f_UpdateTombaGroundMovementAnimation(tomba, 0);
        f_MoveTinyTombaForward(tomba, 0);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y = (u16) (tomba->y + 0xA);
        f_ResolveFreeRoamTombaGround(tomba);
        if ((tomba->onGround != 0) && (f_UpdateTombaFootstepEffects(tomba), (tomba->onGround != 0))) {
            if (tomba->unk50 >= 0x1401) {
                f_PlaySoundEffect(3, 0, 0);
            }
            tomba->unk50 = 0;
        } else {
            temp_v0 = (u16) tomba->unk50 + 0x360;
            tomba->unk50 = temp_v0;
            if (temp_v0 >= 0x3E01) {
                tomba->unk50 = 0x3E00;
            }
            POS_Y(tomba) = (s32) (POS_Y(tomba) + (tomba->unk50 << 8));
        }
        temp_v0_2 = tomba->motionState;
        if (temp_v0_2 == 0) {
            tomba->subState = 0;
            tomba->step = 0U;
            return;
        }
        tomba->motionState = (u8) (temp_v0_2 - 1);
        return;
    case 2:
        g_TombaCutsceneControl = 0;
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        f_ResetTombaControlState(tomba);
        f_SetTombaAnimationIfChanged(tomba, 0xDF, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        tomba->timer = 0x1EU;
        tomba->step = (u8) (tomba->step + 1);
        return;
    case 3:
        f_AdvanceActorSkeletalAnimation(tomba);
        f_UpdateTombaModelOrientationFromFacing(tomba);
        temp_v0_3 = tomba->timer - 1;
        tomba->timer = temp_v0_3;
        if ((temp_v0_3 << 0x10) == 0) {
            g_TombaCutsceneControl = 1;
            tomba->state = 4;
            tomba->subState = 0x20;
            tomba->step = 0U;
            tomba->subStep = 0;
        }
        return;
    }
}

/* Turns Tomba to g_TombaTargetYaw and then waits (areas with free movement). */
void f_UpdateFreeRoamTurnToTargetYaw(Tomba *tomba)
{
    u16 ang;

    switch (tomba->step) {
    case 0:
        S16_AT(tomba, 0x58) = 0;
        g_TombaCutsceneControl_u8 = 0;
        tomba->step++;
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
    case 1:
        ang = g_TombaTargetYaw & 0xFFF;
        if ((tomba->rotY = f_StepWrappedAngleToward(ang, tomba->rotY, 0x100)) == ang) {
            tomba->step++;
            g_TombaCutsceneControl_u8 = 1;
        }
        break;
    case 2:
        break;
    }
    f_AdvanceActorSkeletalAnimation(tomba);
    f_ResolveFreeRoamTombaGround(tomba);
    if (tomba->onGround != 0) {
        if (tomba->unk50 > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        tomba->unk50 = 0;
        return;
    }
    tomba->unk50 += 0x360;
    if (tomba->unk50 > 0x3E00) {
        tomba->unk50 = 0x3E00;
    }
    POS_Y(tomba) += tomba->unk50 << 8;
}

extern s16 D_1F80026C_s16;
extern s16 D_1F800270_s16;
extern s16 D_1F800272;
extern s16 D_1F800276;
static inline s32 bebc_yaw(Tomba *tomba, s32 x, s32 z) {
    return ratan2(tomba->z - z, x - tomba->x);
}
void f_UpdateTinyTombaWalkToInteraction(u8 *a) {
    u8 *b = *(u8 **)(a + 0x10);
    s32 dx;
    s32 dz;
    register s32 t asm("$2");
    Tomba *p2;

    switch (a[6]) {
    case 0: /* what is it? */
        f_ResetTombaControlState(a);
        /* a talk: only turn */
        if (S16_AT(a, 0x152) == 0x1200) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
            a[6] = 5;
        } else if (S16_AT(a, 0x152) == 0x1400) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
            a[6] = 8;
            f_SetCameraMode(1);
        } else if (S16_AT(a, 0x152) == 0x1800) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
            a[6] = 0xA;
        } else if (g_GameState.area == 7 && S16_AT(a, 0x152) == 0x1000) {
            a[6] = 2;
        } else {
            /* to the door: 16 frames */
            if (S16_AT(a, 0x152) == 0x1500) {
                g_ScriptedInteractionMode = 2;
            }
            if (S16_AT(a, 0x152) == 0x1000) {
                s32 p = *(u16 *)&D_1F800272;
                s32 q = *(u16 *)&D_1F800276;
                S16_AT(a, 0x7A) = p;
                S16_AT(a, 0x7E) = q;
            } else {
                s32 p = *(u16 *)&D_1F80026C_s16;
                s32 q = *(u16 *)&D_1F800270_s16;
                S16_AT(a, 0x7A) = p;
                S16_AT(a, 0x7E) = q;
            }
            do {
                dx = S16_AT(b, 0x2E) + S16_AT(a, 0x7A) - S16_AT(a, 0x2E);
                dz = S16_AT(b, 0x36) - S16_AT(a, 0x7E) - S16_AT(a, 0x36);
                S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
                dx = (dx << 8) / 16;
                dz = (dz << 8) / 16;
            } while (0);
             
            __asm__("" : "=r"(p2) : "0"(a));
            p2->unk4E = dx;
            p2->unk52 = dz;
            p2->timer = 0x10;
            p2->step++;
            f_SetTombaAnimationIfChanged(p2, 4, 6);
        }
        break;
    case 1: /* walking, with steps each 7 frames */
        f_AdvanceActorSkeletalAnimation(a);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if ((s16)(S16_AT(a, 0x40) % 7) == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--S16_AT(a, 0x40) == 0) {
            goto inc;
        }
        break;
    case 2: /* turn to the door */
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x152) == 0x1100) {
            if (b[3] < 0x64 && S16_AT(a, 0x36) > S16_AT(b, 0x36)) {
                t = (U16_AT(b, 0x56) + 0x400) & 0xFFF;
            } else {
                t = (U16_AT(b, 0x56) - 0x400) & 0xFFF;
            }
        } else if (S16_AT(a, 0x152) == 0x1500) {
            t = 0x400;
        } else if (g_GameState.area == 7 && S16_AT(a, 0x152) == 0x1000) {
            t = f_CalculateYawFromPositionToPoint(a + 0x2C, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
        } else {
            t = (U16_AT(b, 0x56) - 0x400) & 0xFFF;
        }
        b = (u8 *)t;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s32)b, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == (s32)b) {
            if (S16_AT(a, 0x152) == 0x1000) {
                f_SetTombaAnimationIfChanged(a, 0xCD, 6);
            inc:
                a[6]++;
            } else {
                a[6] = 4;
            }
        }
        break;
    case 3: /* open it */
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            a[6]++;
        }
        break;
    case 4: /* go in */
        if (S16_AT(a, 0x152) == 0x1000) {
            a[5] = 2;
            a[6] = 0;
            b[0xBF] = 1;
            f_SetTombaAnimationIfChanged(a, 0xCE, 3);
            if (g_GameState.area == 7) {
                break;
            }
        } else {
            a[5] = 3;
            a[6] = 0;
        }
        S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + U16_AT(a, 0x7A);
        S16_AT(a, 0x36) = U16_AT(b, 0x36) - U16_AT(a, 0x7E);
        break;
    case 5: /* turn for the talk */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[5] = 4;
            a[6] = 0;
        }
        break;
    case 6: /* turn, then the player has control again if he has let go */
        f_SetTombaAnimationIfChanged(a, 2, 6);
        a[6]++;
        S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
    case 7:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        f_AdvanceActorSkeletalAnimation(a);
        if (D_1F80018E != 0x4400 && D_1F80018E != 0x4800) {
            a[0x61] = 0;
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 8: /* turn: the actor changes its state */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            S16_AT(a, 0x40) = 0x3C;
            a[6]++;
            b[0] = 3;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
        break;
    case 9: /* wait a second */
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 10: /* turn: the action 0x1B */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[5] = 0x1B;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void f_UpdateTinyTombaVillagePlayerState4_36(u8 *a) {
    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = 0x11;
        S16_AT(a, 0x44) = 0x1000;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 4, 0);
    case 1:
        f_MoveTinyTombaForward(a, 1);
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x40) % 7 == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            g_TombaCutsceneControl_u8 = 1;
        }
        break;
    case 5:
        S16_AT(a, 0x40) = 0x11;
        S16_AT(a, 0x44) = 0x800;
        a[6] = 1;
        f_SetTombaAnimationIfChanged(a, 4, 0);
        break;
    default:
        return;
    }
    a[0x29] = 0x81;
}

void f_UpdateTinyTombaVillagePlayerState4_37(u8 *a)
{
    s32 r = f_AdvanceActorSkeletalAnimation(a);

    switch (a[6]) {
    case 0: {
        u8 *t;

        g_TombaCutsceneControl_u8 = 0;
        f_SetTombaAnimationIfChanged(a, 0xC7, 3);
        t = *(u8 **)(a + 0x10);
        *(s16 *)(a + 0x40) = 0;
        a[6]++;
        *(s16 *)(a + 0x7C) = ratan2(-(s16)(*(s16 *)(t + 0x36) - *(s16 *)(a + 0x36)), (s16)(*(s16 *)(t + 0x2E) - *(s16 *)(a + 0x2E))) & 0xFFF;
        break;
    }
    case 1:
        if (*(s16 *)(a + 0x40) == 0xC) {
            f_PlaySoundEffect(0x26, 0, 0);
        }
        (*(s16 *)(a + 0x40))++;
        *(s16 *)(a + 0x56) = f_StepWrappedAngleToward(*(s16 *)(a + 0x7C), *(s16 *)(a + 0x56), 0x100);
        if (r == 1) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            *(s16 *)(a + 0x40) = 7;
            a[6]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            if (g_ScriptedInteractionMode == 1) {
                g_TombaCutsceneControl_u8 = g_ScriptedInteractionMode;
                a[5] = 0x22;
            } else {
                a[5] = 0x20;
            }
            a[6] = 0;
        }
        break;
    }
    f_ResolveFreeRoamTombaGround(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
        return;
    }
    *(s16 *)(a + 0x50) += 0x360;
    if (*(s16 *)(a + 0x50) > 0x3E00) {
        *(s16 *)(a + 0x50) = 0x3E00;
    }
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
}

extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
void f_UpdateTombaCureScene(u8 *a) {
    s32 v[3];
    s16 dx; s16 dz;
    s32 f;
    u8 *e;
    s32 q;

    switch (a[6]) {
    case 0:
        f_AdvanceActorSkeletalAnimation(a);
        g_TombaCutsceneControl_u8 = 0;
        if (g_ScriptedInteractionMode == 1) {
            if (func_8010CF30(a) != 0) {
                a[6] = 2;
            } else {
                a[6] = 0xA;
            }
        } else {
            /* Walk to (0x2215, 0x278B) in 16 frames. */
            dz = 0x278B - U16_AT(a, 0x36);
            dx = 0x2215 - U16_AT(a, 0x2E);
            S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
            q = dx << 8;
            if (q < 0) {
                q += 15;
            }
            q >>= 4;
            S16_AT(a, 0x52) = (dz << 8) / 16;
            S16_AT(a, 0x4E) = q;
            S16_AT(a, 0x40) = 0x10;
            f_SetTombaAnimationIfChanged(a, 4, 6);
            a[6]++;
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x40);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        /* a puff of dust every four frames */
        if (!(U16_AT(a, 0x40) & 3) && S16_AT(a, 0x2E) < 0x22C4) {
            S16_AT(v, 2) = S16_AT(a, 0x2E);
            S16_AT(v, 6) = U16_AT(a, 0x32) + U16_AT(a, 0x84);
            S16_AT(v, 10) = U16_AT(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2: /* turn round */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(0, S16_AT(a, 0x56), 0x80);
        if (S16_AT(a, 0x56) == 0) {
            a[7] = 0;
            a[6]++;
            /* The tint changes while the status is taken away. */
            if (a[0x174] & 8) {
                a[0x18] = 0x20;
                a[0x1A] = 0x20;
                a[0x19] = 0x20;
                a[0xD] |= 0x20;
            }
        }
        break;
    case 3: /* Fill his health a point at a time and take the tint away. */
        f_AdvanceActorSkeletalAnimation(a);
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
    case 4: /* Then the other statuses, 30 frames apart. */
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 3) {
                f_ApplyTombaStatusCommand(a, 0xA);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        }
        break;
    case 5:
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
    case 6:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 0x30) {
                f_ApplyTombaStatusCommand(a, 5);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    case 7:
        /* the clothes */
        switch (a[7]) {
        case 0:
            if (S16_AT(a, 0x40) == 0) {
                /* Take them off, with a flash. */
                if (U16_AT(a, 0x17E) & 0x200) {
                    a[0x6F] = 0;
                    a[0] |= 6;
                    g_StoredEquippedClothes = 0;
                    f_ApplyTombaClothesAppearanceAndPhysics(a);
                    f_StopVoicePlayback();
                    a[7]++;
                    f_AdvanceActorSkeletalAnimation(a);
                    e = f_SpawnTransientEffect(0x1E, 0);
                    if (e != NULL) {
                        e[0x28] |= 0x80;
                    }
                    f_PlaySoundEffect(0x37, 0x16, 0x1E);
                    *(u8 **)(a + 0x10) = e;
                    S16_AT(a, 0x40) = 5;
                } else {
                    a[6]++;
                }
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            if (S16_AT(a, 0x40) == 0) {
                a[1] = 0;
                a[7]++;
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 2: /* Stop the voice: the disc is needed. */
            if (D_801FE0E0 == 0) {
                a[7]++;
            } else {
                f_StopVoicePlayback();
            }
            break;
        case 3: /* Read the model with the right clothes. */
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
                a[0] = 3;
                /* the music goes on */
                if (g_ScriptedInteractionMode != 1) {
                    f_PlayAreaBackgroundTrack(g_GameState.area);
                }
                f_QueueResourceMessage(0x44, 0x41);
                a[7] = 0;
                a[6]++;
            }
            break;
        }
        break;
    case 8: /* During a scene he turns round and waits; otherwise the controls come back. */
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            a[6]++;
        } else {
            a[6] = 0xA;
        }
        break;
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(0x800, S16_AT(a, 0x56), 0x80);
        if (S16_AT(a, 0x56) == 0x800) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 10:
        if (g_ScriptedInteractionMode == 1) {
            a[6]++;
        } else {
            g_ScriptedInteractionMode = 0;
        }
        g_TombaCutsceneControl_u8 = 1;
    case 11:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
}

extern u8 g_GoldenPowder;
extern u16 g_FrameCounter;
extern u16 D_1F800210;
extern u16 D_800BF812;
void f_UpdateTinyTombaShadowActor(Actor *actor)
{
    u8 *t = actor->linked;

    switch (actor->state) {
    case 0:
        g_WaterHeight = 0;
        actor->rotX = 0;
        actor->state++;
        if (S16_AT(t, 0x17E) >= 0) {
            actor->timer = 0x50;
            actor->timer2 = 0x6E;
        } else {
            actor->timer = 0x28;
            actor->timer2 = 0x37;
        }
        actor->unk0E = 0;
        break;
    case 1:
        if ((actor->active = t[1]) == 0) {
            break;
        }
        if (g_GoldenPowder != 0 && abs(S16_AT(t, 0x44)) > 0xC00 && !(g_FrameCounter & 7)) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x2C, t + 0x2C, -0x14);
        }
        if (S16_AT(t, 0x17E) >= 0) {
            actor->timer = 0x50;
            actor->timer2 = 0x6E;
        } else {
            actor->timer = 0x28;
            actor->timer2 = 0x37;
        }
        POS_X(actor) = *(s32 *)(t + 0x2C);
        POS_Y(actor) = *(s32 *)(t + 0x30);
        POS_Z(actor) = *(s32 *)(t + 0x34);
        if (t[0x29] != 0) {
            S16_AT(actor, 0x48) = S16_AT(t, 0x2E);
            actor->velY = S16_AT(t, 0x32) + S16_AT(t, 0x84);
            actor->velZ = S16_AT(t, 0x36);
            actor->rotY = S16_AT(t, 0x140);
            S16_AT(actor, 0x58) = S16_AT(t, 0x142);
        } else if (t[0x16B] == 8) {
            u16 x = actor->x;
            u16 z = actor->z;
            u16 h;
            u16 g;

            S16_AT(actor, 0x48) = x;
            h = D_800BF812;
            g = D_1F800210;
            actor->velZ = z;
            S16_AT(actor, 0x58) = 0;
            actor->rotY = g;
            actor->velY = h;
        } else if (g_WaterHeight != 0) {
            actor->velY = g_WaterHeight;
            S16_AT(actor, 0x48) = actor->x;
            actor->velZ = actor->z;
        } else {
            actor->active = 0;
        }
        if (actor->active != 0) {
            actor->unk4E = 0x80 - ((actor->velY - S16_AT(t, 0x32) - 0x78) >> 2);
            if (actor->unk4E < 0) {
                actor->unk4E = 0;
                actor->active = 0;
            } else if (actor->unk4E > 0x80) {
                actor->unk4E = 0x80;
            }
            actor->unk50 = 0x100 - ((actor->velY - S16_AT(t, 0x32) - 0x78) >> 2);
            if (actor->unk50 < 0) {
                actor->unk50 = 0;
                actor->active = 0;
            } else if (actor->unk50 > 0x100) {
                actor->unk50 = 0x100;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u16 xl, xh, yl, yh, zl, zh; } Pos6;
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_AttackButton;
extern u16 g_ScriptedButtonsPressed;
extern u16 g_ScriptedButtonsHeld;
extern u8 D_800BF81E;
static inline s32 f_UpdateTinyTombaWalk_jump(Tomba *tomba) {
    s32 r;
    if (g_ButtonsPressedThisFrame & g_AttackButton) {
        r = f_TryStartFreeRoamInteraction(tomba);
        if (r != 0) {
            if (r == 1) {
                tomba->flags = 3;
                tomba->state = 4;
                tomba->subState = 0x25;
                tomba->step = 0;
                g_ScriptedButtonsPressed = 0;
                g_ScriptedButtonsHeld = 0;
            }
            return 1;
        }
    }
    return 0;
}
void f_UpdateTinyTombaStandAndWalk(Tomba *tomba) {
    Pos6 v;
    u8 *pos;
    u8 *q;
    s32 r;
    switch (tomba->step) {
    case 0:
        tomba->speed = 0;
        if (tomba->dashing != 0) {
            f_SetTombaAnimationIfChanged(tomba, 0x11, 4);
        } else {
            f_SetTombaAnimationIfChanged(tomba, 2, 4);
        }
        tomba->supportY = 0;
        tomba->subStep = 0;
        tomba->step++;
    case 1:
    case 2:
    case 3:
        f_ReadFreeRoamDirectionInput(tomba);
        f_UpdateFreeRoamDashSpeed(tomba);
        f_MoveTinyTombaForward(tomba, 0);
        if (!f_UpdateTinyTombaWalk_jump(tomba)) {
            if (tomba->facing & 0x80) {
                if (g_ScriptedInteractionMode == 0) {
                    r = f_AdvanceActorSkeletalAnimation(tomba);
                    if (tomba->dashing != 0) {
                        f_SetTombaAnimationIfChanged(tomba, 0x11, 2);
                    } else {
                        if (tomba->animation == 0x11) {
                            f_SetTombaAnimationIfChanged(tomba, 2, 2);
                        }
                        f_UpdateTombaIdleAnimationSequence(tomba, r);
                    }
                } else {
                    f_SetTombaAnimationIfChanged(tomba, 2, 4);
                    f_AdvanceActorSkeletalAnimation(tomba);
                }
            } else {
                tomba->subState = 1;
                tomba->step = 0;
                f_UpdateTombaGroundMovementAnimation(tomba, 1);
                pos = POS(tomba);
                v.xh = U16_AT(pos, 2);
                v.yh = U16_AT(pos, 6) + tomba->heightOffset;
                v.zh = U16_AT(pos, 0xA);
                q = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, &v, -0x5A);
                if (q != 0) {
                    q[0x28] |= 0x80;
                }
            }
        }
        break;
    }
    f_ResolveFreeRoamTombaGround(tomba);
    if (tomba->onGround != 0) {
        if (tomba->unk50 > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        tomba->unk50 = 0;
    } else {
        tomba->unk50 += 0x360;
        if (tomba->unk50 > 0x3E00) {
            tomba->unk50 = 0x3E00;
        }
        POS_Y(tomba) += tomba->unk50 << 8;
    }
    if (tomba->subState == 0) {
        D_800BF81E = 1;
    }
}

void f_UpdateTinyTombaWalk(Tomba *tomba) {
    Pos6 v;
    u8 *pos;
    u8 *q;
    switch (tomba->step) {
    case 0:
        tomba->timer = 7;
        tomba->timer2 = 0;
        tomba->subStep = 0;
        tomba->step++;
    case 1:
        f_ReadFreeRoamDirectionInput(tomba);
        f_UpdateFreeRoamDashSpeed(tomba);
        f_UpdateTombaGroundMovementAnimation(tomba, 0);
        f_MoveTinyTombaForward(tomba, 0);
        f_AdvanceActorSkeletalAnimation(tomba);
        if (!f_UpdateTinyTombaWalk_jump(tomba)) {
            if (tomba->moveSide == 2) {
                tomba->subState = 0;
                tomba->step = 0;
                if (tomba->dashing != 0) {
                    f_SetTombaAnimationIfChanged(tomba, 0x11, 4);
                } else {
                    f_SetTombaAnimationIfChanged(tomba, 2, 8);
                }
            }
        }
        if (tomba->moveSide == 4 && (g_FrameCounter & 3)) {
            pos = POS(tomba);
            v.xh = U16_AT(pos, 2);
            v.yh = U16_AT(pos, 6) + tomba->heightOffset;
            v.zh = U16_AT(pos, 0xA);
            q = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, &v, -0x5A);
            if (q != 0) {
                q[0x28] |= 0x80;
            }
        }
        f_UpdateTombaFootstepEffects(tomba);
        f_ResolveFreeRoamTombaGround(tomba);
        if (tomba->onGround != 0) {
            if (tomba->unk50 > 0x1400) {
                f_PlaySoundEffect(3, 0, 0);
            }
            tomba->unk50 = 0;
        } else {
            tomba->unk50 += 0x360;
            if (tomba->unk50 > 0x3E00) {
                tomba->unk50 = 0x3E00;
            }
            POS_Y(tomba) += tomba->unk50 << 8;
        }
        if (tomba->subState == 1) {
            D_800BF81E = 1;
        }
        break;
    }
}

/* Tomba uses an item in an area with free movement: message, animation, effect. */
void f_UpdateFreeRoamItemUseAction(Tomba *tomba)
{
    u8 s;

    D_1F80027A = 1;
    tomba->forceUpdate = 1;
    if (g_ItemUseState >= 3 && tomba->step != 0) {
        f_UpdateTombaItemUseAndWarpAction();
        return;
    }
    s = tomba->step;
    switch (s) {
    case 0:
        g_SceneState[6] = 0;
        f_QueueItemMessage(g_SceneState[3], 1);
        if (g_SceneState[2] == 2) {
            tomba->flags |= 2;
        } else if (g_SceneState[2] == 3) {
            f_ResetTombaControlState(tomba);
            f_ConfigureTombaItemUsePresentation(tomba);
            return;
        }
        f_SetTombaAnimationIfChanged(tomba, 0x72, 0);
        tomba->step++;
    case 1:
        if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
            tomba->step++;
            f_SetTombaAnimationIfChanged(tomba, 0x73, 2);
        }
        break;
    case 2:
        if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
            if (g_ItemUseState == s) {
                tomba->subState = 0;
                tomba->step = 0;
                tomba->subStep = 0;
                tomba->flags &= 1;
                f_SetTombaAnimationIfChanged(tomba, 2, 5);
            } else {
                tomba->step++;
            }
            g_SceneState[2] = 0;
            g_SceneState[6] = 1;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(tomba);
        break;
    }
}

typedef struct { u16 acc, b, max, dec; } Spd0K;
extern Spd0K D_801186C8[];
extern Spd0K D_801186D8[];
extern u8 g_EventAnnoyingMushroom;
s16 f_StepWrappedAngleToward();
/* His speed and direction in the Berry Nuts minigame, from the pad: he speeds up little by little, brakes,
 * and skids when the pad says the other way. unk5E counts what he has run into; until it wears off he uses
 * other speeds. */
void f_UpdateBerryGameSpeedAndTurn(u8 *a)
{
    Spd0K *e;
    u16 dec, acc, b, max, dec2;
    s32 ang;
    u8 f;
    s32 four;
    u16 ang2;

    /* the values, better once the Annoying Mushroom event is done */
    if (g_EventAnnoyingMushroom == 0xFF) {
        e = &D_801186C8[U8_AT(a, 0x5E)];
    } else {
        e = &D_801186D8[U8_AT(a, 0x5E)];
    }
    dec = e->dec;
    acc = e->acc;
    b = e->b;
    max = e->max;
    dec2 = dec - 0x240;
    /* slowed down: only for a time */
    if (U8_AT(a, 0x5E) != 0) {
        U8_AT(a, 0x14B) = 3;
        U8_AT(a, 0x147) &= 0x7F;
        if (--S16_AT(a, 0x40) == 0) {
            U8_AT(a, 0x5E) = 0;
            f_QueueResourceMessage(0x68, 0x41);
            U16_AT(a, 0x44) = D_801186C8[U8_AT(a, 0x5E)].max;
        }
    }
    /* the highest speed for this push of the pad */
    switch ((s8)U8_AT(a, 0x14B)) {
    case 0:
    case 1:
        S16_AT(a, 0x15E) = 0x1400;
        break;
    case 2:
        S16_AT(a, 0x15E) = 0x2800;
        break;
    case 3:
    default:
        U16_AT(a, 0x15E) = e->max;
        break;
    }
    f = U8_AT(a, 0x147);
    /* the pad is free: slow down until he stops */
    if (f & 0x80) {
        U16_AT(a, 0x44) -= dec;
        if (S16_AT(a, 0x44) <= 0) {
            U16_AT(a, 0x44) = 0;
            U8_AT(a, 0x149) = 2;
        }
        U16_AT(a, 0x140) = U16_AT(a, 0x56);
        return;
    }
    ang = (((f & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    ang2 = ang;
    /* the direction asked for is nearly the opposite one */
    if ((u32)(((ang - U16_AT(a, 0x56)) & 0xFFF) - 0x601) < 0x3FF) {
        four = 4;
        /* already skidding */
        if (U8_AT(a, 0x149) == four) {
            U16_AT(a, 0x44) -= dec;
            if (S16_AT(a, 0x44) <= 0) {
                U16_AT(a, 0x44) = max;
                U8_AT(a, 0x149) = 0;
                U16_AT(a, 0x140) = U16_AT(a, 0x56);
                return;
            }
            S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x80);
            return;
        }
        /* fast: start to skid; slow: brake while he turns */
        if (S16_AT(a, 0x44) >= (s16)max * 3 / 4) {
            f_PlaySoundEffect(0x81, 0, 0);
            U8_AT(a, 0x149) = four;
            U16_AT(a, 0x44) -= dec;
            U16_AT(a, 0x140) = U16_AT(a, 0x56);
            return;
        }
        U16_AT(a, 0x44) -= b;
        if (S16_AT(a, 0x44) < 0) {
            U16_AT(a, 0x44) = 0;
        }
        U16_AT(a, 0x140) = S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x30);
    } else {
        /* the first frame after standing still */
        if (U8_AT(a, 0x149) == 2) {
            U8_AT(a, 0x149) = 0;
            U16_AT(a, 0x44) += acc;
            U16_AT(a, 0x140) = S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x20);
        } else if (U8_AT(a, 0x149) == 4) {
            /* finish the skid */
            U16_AT(a, 0x44) -= dec;
            if (S16_AT(a, 0x44) <= 0) {
                U16_AT(a, 0x44) = max;
                U8_AT(a, 0x149) = 0;
                U16_AT(a, 0x140) = U16_AT(a, 0x56);
                return;
            }
            S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x80);
        } else {
            /* speed up to the limit, or down to it */
            if (S16_AT(a, 0x44) < (s16)acc) {
                U16_AT(a, 0x44) = acc;
            } else if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
                U16_AT(a, 0x44) -= dec2;
                if (S16_AT(a, 0x44) < S16_AT(a, 0x15E)) {
                    U16_AT(a, 0x44) = S16_AT(a, 0x15E);
                }
            } else {
                U16_AT(a, 0x44) += b;
                if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
                    U16_AT(a, 0x44) = S16_AT(a, 0x15E);
                }
            }
            U8_AT(a, 0x149) = 0;
            U16_AT(a, 0x140) = S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang2, S16_AT(a, 0x56), 0x30);
        }
    }
}

typedef struct { u8 pad[0x2E]; u16 f2E; u8 pad30[6]; u16 f36; } ActEB6C;
extern u16 D_1F80026C;
extern u16 D_1F800270;
extern u8 D_800BFA53;
void f_UpdateTinyTombaBerryGame(u8 *a) {
    u8 *g;
    s32 k;
    D_1F80026C = U16_AT(a, 0x2E);
    D_1F800270 = U16_AT(a, 0x36);
    k = a[6];
    switch (k) {
    case 0:
        a[0x5E] = 0;
        f_SetTombaAnimationIfChanged(a, 0xE7, 4);
        S16_AT(a, 0x40) = 0x5A;
        U16_AT(a, 0x140) = U16_AT(a, 0x56);
        g = (u8 *)&g_GameState;
        if (g[1] == 5) {
            a[6] = 2;
            S16_AT(a, 0x44) = 0;
            g[0x1E3] = 1;
        } else {
            a[6]++;
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x44) = 0x1400;
        U16_AT(a, 0x36) += 0x14;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x44) = 0;
            a[6]++;
            D_800BFA53 = 1;
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        if (D_800BF85C != 2) {
            a[0x5E] = 0;
            a[0x14B] = 0;
            a[0x147] |= 0x80;
        } else {
            f_ReadFreeRoamDirectionInput(a);
        }
        f_UpdateBerryGameSpeedAndTurn(a);
        f_MoveTinyTombaForward(a, 1);
        if (S16_AT(a, 0x44) > 0x1400) {
            f_SetTombaAnimationIfChanged(a, 0xE8, 4);
        } else {
            f_SetTombaAnimationIfChanged(a, 0xE7, 4);
        }
        if (S16_AT(a, 0x44) != 0 && !(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x80, 0, 0);
        }
        break;
    }
    D_1F80026C = ((ActEB6C *)a)->f2E - D_1F80026C;
    D_1F800270 = ((ActEB6C *)a)->f36 - D_1F800270;
}

extern u16 g_DashButton;
extern s16 g_ScriptedButtonsPressed_s16;
extern s16 g_ScriptedButtonsHeld_s16;
void f_UpdateTinyTombaVillagePlayerState1(Tomba *tomba) {
    u8 *o;
    if ((g_ButtonsHeld & g_DashButton) || (tomba->statusFlags & 0x30)) {
        tomba->dashing = 1;
    } else {
        tomba->dashing = 0;
    }
    switch (tomba->subState) {
    case 0x0:
        f_UpdateTinyTombaStandAndWalk(tomba);
        if (g_ScriptedInteractionMode != 0 && tomba->subState == 0) {
            tomba->flags = 3;
            g_TombaCutsceneControl = 1;
            tomba->state = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x1:
        f_UpdateTinyTombaWalk(tomba);
        break;
    case 0x2:
        f_UpdateTinyTombaBerryGame(tomba);
        break;
    case 0x4:
        o = tomba->linked;
        switch (tomba->step) {
        case 0:
            o[0x2B] = 1;
            tomba->step++;
        case 1:
            f_AdvanceActorSkeletalAnimation(tomba);
            if (g_ScriptedInteractionMode == 0) {
                tomba->unk180 = 0x14;
                tomba->state = 1;
                tomba->subState = 0;
                tomba->step = 0;
                tomba->subStep = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 6);
            }
            break;
        }
        if (g_ScriptedInteractionMode != 0) {
            tomba->flags = 3;
            tomba->state = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(tomba);
        break;
    case 0x12:
        f_UpdateFreeRoamItemUseAction(tomba);
        if (g_ScriptedInteractionMode != 0) {
            tomba->flags = 3;
            tomba->state = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x38:
        f_UpdateTinyTombaStunned(tomba);
        break;
    case 0x39:
        f_UpdateTinyTombaPanicRun(tomba);
        break;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(tomba);
        break;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(tomba);
        break;
    case 0x1F:
        f_UpdateTinyTombaWalkToInteraction(tomba);
        break;
    case 0x29:
        if (g_ScriptedInteractionMode != 0) {
            tomba->flags = 3;
            tomba->state = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    }
}

extern u8 g_UsingItem;
extern s16 D_800E7EFE;
static inline void inl_8010F948(Tomba *tomba)
{
    u8 *o = tomba->linked;

    switch (tomba->step) {
    case 0:
        o[0x2B] = 1;
        tomba->step++;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        if (g_ScriptedInteractionMode == 0) {
            tomba->unk180 = 0x14;
            tomba->state = 1;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            f_SetTombaAnimationIfChanged(tomba, 2, 6);
        }
        break;
    }
}
/* What Tomba does in the village (seen from above), by his action number. The ones from 0x1E on belong to
 * scenes. */
void f_UpdateTinyTombaVillagePlayerState4(Tomba *tomba) {
    s32 k;

    switch (tomba->subState) {
    case 0x0: /* on foot */
        f_UpdateTinyTombaStandAndWalk(tomba);
        break;
    case 0x1: /* other movements */
        f_UpdateTinyTombaWalk(tomba);
        return;
    case 0x2:
        f_UpdateTinyTombaBerryGame(tomba);
        return;
    case 0x4:
        inl_8010F948(tomba);
        return;
    case 0x11: /* the pause menu's items */
        f_UpdateTombaEquipmentChangeAction(tomba);
        return;
    case 0x12:
        f_UpdateFreeRoamItemUseAction(tomba);
        break;
    case 0x38: /* laughing and crying */
        f_UpdateTinyTombaStunned(tomba);
        return;
    case 0x39:
        f_UpdateTinyTombaPanicRun(tomba);
        return;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(tomba);
        return;
    case 0x1B: /* the pig robe's power */
        f_UpdateTombaEvilPigRobePower(tomba);
        if (g_UsingItem != 0) {
            return;
        }
        g_ScriptedInteractionMode = 0;
        goto set20;
    case 0x1E: /* turn to a direction */
        f_UpdateFreeRoamTurnToTargetYaw(tomba);
        break;
    case 0x1F: /* walk somewhere */
        f_UpdateTinyTombaWalkToInteraction(tomba);
        break;
    case 0x20: /* the scene is over: control back */
        switch (tomba->step) {
        case 0:
            f_SetTombaAnimationIfChanged(tomba, 2, 6);
            tomba->step++;
        case 1:
            g_TombaCutsceneControl_u8 = 0;
            tomba->unk180 = 0x14;
            tomba->flags = 3;
            tomba->state = 1;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            break;
        }
        f_AdvanceActorSkeletalAnimation(tomba);
        fall_step(tomba);
        return;
    case 0x21: /* stand still */
        switch (tomba->step) {
        case 0:
            tomba->step++;
        case 1:
            f_AdvanceActorSkeletalAnimation(tomba);
            g_TombaCutsceneControl_u8 = 1;
            break;
        }
        break;
    case 0x22: /* play a movement once, falling if there is no ground */
        switch (tomba->step) {
        case 0:
            g_TombaCutsceneControl_u8 = 0;
            tomba->step++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
                g_TombaCutsceneControl_u8 = 1;
            }
            if ((s32)D_1F800184 == 1) {
            zero:
                tomba->unk50 = 0;
                tomba->velY = 0;
            } else {
            fall:
                f_ResolveFreeRoamTombaGround(tomba);
                if (tomba->onGround == 0) {
                    goto add;
                }
            land:
                if (tomba->unk50 > 0x1400) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                tomba->unk50 = 0;
            }
            break;
        }
        break;
    case 0x23: /* stop, then turn */
        S16_AT(tomba, 0x58) = 0;
        g_TombaCutsceneControl_u8 = 0;
        tomba->subState = 0x1E;
        tomba->step++;
        f_UpdateFreeRoamTurnToTargetYaw(tomba);
        return;
    case 0x24:
        f_UpdateTinyTombaVillagePlayerState4_36(tomba);
        return;
    case 0x25:
        f_UpdateTinyTombaVillagePlayerState4_37(tomba);
        return;
    case 0x26: /* play a movement once, then stand */
        switch (tomba->step) {
        case 0:
            g_TombaCutsceneControl_u8 = 0;
            tomba->step++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
                f_SetTombaAnimationIfChanged(tomba, 2, 4);
                g_TombaCutsceneControl_u8 = 1;
            }
            if ((s32)D_1F800184 == 1) {
                goto zero;
            }
            f_ResolveFreeRoamTombaGround(tomba);
            if (tomba->onGround == 0) {
                goto add;
            }
            __asm__ volatile("");  
            goto land;
        }
        break;
    case 0x27: /* moved by the scene: walk or stand, from its speed */
        f_AdvanceActorSkeletalAnimation(tomba);
        if (tomba->speed == 0) {
            k = 2;
        } else {
            k = 4;
            if ((u16)(g_FrameCounter % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
        }
        f_SetTombaAnimationIfChanged(tomba, k, 2);
        goto fall;
    add: /* falling */
        tomba->unk50 += 0x360;
        if (tomba->unk50 > 0x3E00) {
            tomba->unk50 = 0x3E00;
        }
        POS_Y(tomba) += tomba->unk50 << 8;
        break;
    case 0x28: /* the way into the minigame */
        f_AdvanceActorSkeletalAnimation(tomba);
        if (g_GameplayPhase == 5 && tomba->step == 0) {
            if (g_GameState.area == 7) {
                tomba->y += 0xA;
            }
            if (f_ResolveFreeRoamTombaGround(tomba) != 0) {
                tomba->step++;
                D_800E7EFE = 1;
            }
        }
        break;
    case 0x29:
        break;
    default:
        return;
    }
    /* no scene any more: action 0x20 ends it */
    if (g_ScriptedInteractionMode == 0) {
    set20:
        tomba->subState = 0x20;
        tomba->step = 0;
    }
}

extern s16 D_1F800240;
void f_UpdateTinyTombaShadowActor(Actor *a);
u8 *f_SpawnFreeRoamMovementHintController(void);
/* Initializes the A0K player actor and enables miniature Tomba form. Ordinary village subareas install
 * movement and a linked shadow; minigame subareas initialize the Berry Nuts transition state and spawn the
 * linked miniature-avatar actor. */
void f_InitializeTinyTombaVillagePlayer(Tomba *tomba)
{
    u8 *g;
    u8 *q;
    u8 n;

    tomba->active = 1;
    tomba->rotY = 0xC00;
    tomba->planeYaw = 0xC00;
    g = (u8 *)&g_GameState;
    tomba->groundFlags = 0;
    tomba->rotZ = 0;
    tomba->recoveryTimer = 0;
    n = g[1];
    if (n < 4) {
        ((void (*)(u8 *))f_SpawnFreeRoamMovementHintController)(tomba);
        q = f_SpawnLinkedActorShadow(tomba);
        if (q != NULL) {
            *(void **)(q + 0x1C) = f_UpdateTinyTombaShadowActor;
        }
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
    } else {
        g_ScriptedInteractionMode = 2;
        if (n == 4) {
            D_1F800240 = 0x320;
            g[0x1E3] = 0;
        } else {
            D_1F800240 = 0;
            g[0x1E3] = 2;
        }
        tomba->targetSpeed = 0x3C00;
        AS_VOIDP(tomba->linked) = f_SpawnTinyTombaVillageAvatarActor(tomba);
        tomba->subState = 2;
        tomba->step = 0;
        tomba->subStep = 0;
    }
    D_1F8001C6 = 0;
    f_SetTombaMiniatureForm(tomba, 0);
    tomba->y += 0x46;
}

/* A0K player lifecycle wrapper. It preserves the real controller state, suppresses input during menus and
 * letterbox sequences, dispatches ordinary or scripted Tiny Tomba action handling, runs the shared player
 * update, and restores the controller globals. */
void f_UpdateTinyTombaVillagePlayer(Tomba *tomba) {
    u16 held;
    u16 pad;

    switch (tomba->state) {
    case 0:
        f_InitializeTombaPlayerActor(tomba, 0);
        break;
    case 1:
        held = g_ButtonsPressedThisFrame;
        pad = g_ButtonsHeld;
        if (g_InteriorTransitionGate != 0 || g_ScriptedInteractionMode != 0) {
            g_ButtonsPressedThisFrame = 0;
            g_ButtonsHeld = 0;
            if (g_ControllerTypeId.type == 7) {
                g_ControllerTypeId.x = 0;
                g_ControllerTypeId.y = 0;
            }
        }
        f_UpdateTinyTombaVillagePlayerState1(tomba);
        f_UpdateTombaModelTransforms(tomba);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    case 2:
    case 3:
        break;
    case 4:
        held = g_ButtonsPressedThisFrame;
        pad = g_ButtonsHeld;
        if (g_ScriptedInteractionMode == 0) {
            g_ButtonsPressedThisFrame = 0;
            g_ButtonsHeld = 0;
        } else {
            g_ButtonsPressedThisFrame = g_ScriptedButtonsPressed;
            g_ButtonsHeld = g_ScriptedButtonsHeld;
        }
        if (g_ControllerTypeId.type == 7) {
            g_ControllerTypeId.x = 0;
            g_ControllerTypeId.y = 0;
        }
        f_UpdateTinyTombaVillagePlayerState4(tomba);
        f_UpdateTombaModelTransforms(tomba);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    }
}

void f_ClampPointToBerryNutsField(s16 *a, s16 m)
{
    if (a[1] < m + 0x16A8) {
        a[1] = m + 0x16A8;
    } else if (0x6658 - m < a[1]) {
        a[1] = 0x6658 - m;
    }
    if (a[5] < m + 0x16A8) {
        a[5] = m + 0x16A8;
    } else if (0x6658 - m < a[5]) {
        a[5] = 0x6658 - m;
    }
}

void f_UpdateTombaWaitForPause(Tomba *tomba)
{
    u8 *o = tomba->linked;

    switch (tomba->step) {
    case 0:
        o[0x2B] = 1;
        tomba->step++;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        if (g_ScriptedInteractionMode == 0) {
            tomba->unk180 = 0x14;
            tomba->state = 1;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            f_SetTombaAnimationIfChanged(tomba, 2, 6);
        }
        break;
    }
}

typedef struct { u8 a; u8 b; s16 c; s32 pad; } QHud;
typedef struct { s16 x; s16 y; s32 z; s32 pad[8]; } RHud;
extern s32 D_800BF858;
extern u16 g_BerryNutsRecentScore;
extern s8 *g_FileTable[];
extern void *D_80017334[];
extern void *D_8011FC44;
extern void *D_80017768[];
extern u16 D_801187B0[];
extern u8 D_801187C0[];
/* Draws the Berry Nuts HUD from the 0x708-tick countdown and the recent score. The timer is rendered as five
 * digits/fields and the score as a zero-suppressed three-digit value. The true function begins at 0x8010F8CC;
 * the previous 0x8010F918 entry omitted 19 setup instructions. */
void f_DrawBerryNutsTimerAndScoreHud(void) {
    QHud q;
    RHud r;
    s32 d[5];
    s32 i;
    s32 t;
    s8 *tex;
    void *spr;

    t = D_800BF858;
    d[0] = t / 1800;
    t %= 1800;
    d[1] = t / 300;
    d[2] = t / 30 - (t / 300) * 10;
    t %= 30;
    d[4] = (t * 100 / 30) % 10;
    d[3] = t / 3;
    q.b = 0;
    q.a = 0;
    r.z = 0;
    q.c = 0x28DE;
    r.y = 0xD0;
    for (i = 0; i < 5; i++) {
        s32 k;
        r.x = D_801187B0[i];
        k = D_801187C0[d[i]];
        f_DrawPackedUiSpriteFrame(&r, D_80017334[k], g_FileTable[0], &q);
    }
    q.c = 0;
    r.x = D_801187B0[5];
    f_DrawPackedUiSpriteFrame(&r, D_80017768[0], g_FileTable[0], &q);
    r.x = D_801187B0[6];
    f_DrawPackedUiSpriteFrame(&r, D_80017768[-1], g_FileTable[0], &q);
    q.b = 0;
    q.a = 0;
    q.c = 0;
    r.z = 0;
    r.y = 0x10;
    spr = D_8011FC44;
    r.x = 0x80;
    f_DrawPackedUiSpriteFrame(&r, spr, g_FileTable[10], &q);
    q.c = 0x289E;
    r.x += 0x10;
    f_DrawPackedUiSpriteFrame(&r, D_80017768[-2], g_FileTable[0], &q);
    t = g_BerryNutsRecentScore;
    d[0] = t / 100;
    t %= 100;
    d[1] = t / 10;
    t %= 10;
    d[2] = t;
    for (i = 0; i < 3; i++) {
        r.x += 0x10;
        if (i == 0) {
            if (d[0] == 0) continue;
        } else if (i == 1 && d[0] == 0 && d[1] == 0) continue;
        f_DrawPackedUiSpriteFrame(&r, (D_80017768 - 269)[D_801187C0[d[i]]], g_FileTable[0], &q);
    }
}

extern u8 D_8011FC38[];
/* Draws every Berry Nuts field entry whose bit is visible and not collected. It copies the entry's XYZ
 * coordinates, selects sprite sequence 2 or 4 from entry byte 0, and renders the sprite with fixed scale and
 * tint state. */
void f_DrawActiveBerryNutsFieldEntries(Actor *actor)
{
    u8 *st = (u8 *)&actor->unk60;
    u8 *e = *(u8 **)(st + 0xC);
    s32 i;
    s32 bit;
    s8 **g;

    for (i = 0; i < S16_AT(st, 0xA); i++, e += 0x10) {
        bit = 1 << i;
        if ((S32_AT(st, 0x10) & bit) && !(S32_AT(st, 0x14) & bit)) {
            POS_X(actor) = S16_AT(e, 4) << 16;
            POS_Y(actor) = S16_AT(e, 6) << 16;
            POS_Z(actor) = S16_AT(e, 8) << 16;
            actor->renderKind = 0x11;
            S16_AT(actor, 0x7A) = 0x1300;
            actor->unk7C = 0x1300;
            actor->unk7E = 0x1300;
            actor->unk47 = 0;
            actor->unk5A = 0;
            actor->renderMode = 2;
            S32_AT(actor, 0x18) = 0x2C808080;
            f_FadeColorByDistanceToTomba(S16_AT(e, 4), S16_AT(e, 6), S16_AT(e, 8), (u8 *)&actor->tintR);
            actor->spriteClut = 0;
            g = g_FileTable;
            AS_S32(actor->resource) = (s32)g[10];
            if (e[3] == 0) {
                f_StartActorTimedFrameSequence(actor, D_8011FC38, 2);
            } else {
                f_StartActorTimedFrameSequence(actor, D_8011FC38, 4);
            }
            f_DrawActorSpritePartsWithZRotation(actor);
        }
    }
}

extern u16 g_ScratchVectorA_u16Array[];
extern s32 g_ScratchVectorOut[];
/* Tests one field-entry coordinate against the cached A0K camera origin and direction. Entries must be
 * between 0x200 and 0x1200 horizontal units away and pass the forward dot-product cone test. */
s32 f_IsBerryNutsFieldEntryInViewCone(u8 *e)
{
    s16 dx, dy, dz;
    s32 d;
    s32 k;
    u16 len;

    dx = U16_AT(e, 4) - g_ScratchVectorA_u16Array[0];
    dy = U16_AT(e, 6) - g_ScratchVectorA_u16Array[1];
    dz = U16_AT(e, 8) - g_ScratchVectorA_u16Array[2];
    d = f_ApproximateVectorLength2D(dx, dz);
    if (d <= 0x1200) {
        if (d >= 0x200) {
            d = f_IntegerSquareRootRounded(dx * dx + dy * dy + dz * dz);
            k = g_ScratchVectorOut[0] * dx + g_ScratchVectorOut[1] * dy + g_ScratchVectorOut[2] * dz;
            d &= 0xFFFF;
            return k >= (d << 2) * 0x368;
        }
    }
    return 0;
}

typedef struct { s16 h[16]; } CamT;
extern u8 *D_801187CC[];
extern CamT g_Camera_CamT;
static inline s32 chk(u8 *e, s32 i, u8 *q)
{
    if (e[0] == 0xFF) {
        return -1;
    }
    {
        s32 m = 1 << i;
        return (*(s32 *)(q + 0x14) & m) == 0;
    }
}
/* Lifecycle for a Berry Nuts field table. It selects the table by actor variant, rebuilds the visible-entry
 * bit mask from camera-cone tests while preserving collected bits, counts records through the 0xFF sentinel,
 * and queues the actor for class-5 rendering when any entry is visible. */
void f_UpdateBerryNutsFieldActor(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk60;
    u8 *e;
    s32 i;
    s32 r;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->flags = 1;
        *(u8 **)(q + 0xC) = D_801187CC[actor->subtype];
        *(s32 *)(q + 0x14) = 0;
    case 1:
        i = 0;
        g_ScratchVectorA[0] = (u16)g_Camera_CamT.h[1];
        g_ScratchVectorA[1] = (u16)g_Camera_CamT.h[3];
        g_ScratchVectorA[2] = (u16)g_Camera_CamT.h[5];
        g_ScratchVectorOut[0] = g_Camera_CamT.h[12];
        g_ScratchVectorOut[1] = g_Camera_CamT.h[13];
        g_ScratchVectorOut[2] = g_Camera_CamT.h[14];
        e = *(u8 **)(q + 0xC);
        *(s32 *)(q + 0x10) = 0;
        for (;;) {
            u8 *q2 = (u8 *)&actor->unk60;
            r = chk(e, i, q2);
            if (r < 0) break;
            if (r != 0 && f_IsBerryNutsFieldEntryInViewCone(e)) {
                *(s32 *)(q + 0x10) |= 1 << i;
            }
            __asm__ volatile("");
            i++;
            e += 0x10;
        }
        *(s16 *)(q + 0xA) = i;
        if (*(s32 *)(q + 0x10) != 0) {
            actor->renderKind = 0x1F;
            actor->active = 1;
            f_QueueClass5ActorForRender(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_IsBerryNutsFieldFlagClear(u8 *a, u8 *b, s32 bit)
{
    u8 *q = a + 0x60;

    if (b[0] == 0xFF) {
        return -1;
    }
    return (*(u32 *)(q + 0x14) & (1 << bit)) == 0;
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4;
    s16 y;
    s16 pad8;
    s16 z;
} HiPos;
/* Resolves contact with one Berry Nuts field entry. Kind zero forwards the entry coordinates to
 * f_IncrementBerryNutsScore and plays the collection sound; nonzero kinds play the alternate feedback sound
 * without increasing score. */
void f_ResolveBerryNutsFieldEntryContact(Actor *actor, u8 *b)
{
    HiPos p;

    if (b[3] == 0) {
        p.x = *(u16 *)(b + 4);
        p.y = *(u16 *)(b + 6);
        p.z = *(u16 *)(b + 8);
        f_IncrementBerryNutsScore(&p);
        f_PlaySoundEffect(0x11, 0x13, 0);
    } else {
        f_PlaySoundEffect(0x82, 0, 0);
    }
}

#define M(a) (*(u8 **)((a) + 0xC0))
extern s16 D_8011C758[];
extern s16 D_8011C764[];
extern u32 D_8011C770[];
extern u8 g_EventAdventurersChest;
extern u32 g_TotalAP;
extern u8 D_8004C930[];
static inline void init(Actor *actor, s16 v)
{
    actor->rotZ = 0;
    actor->rotY = v;
    f_UpdateActorUnscaledModelTransforms(actor);
}
/* An Adventurer's chest: it says how many Adventure Points it asks for, and opens for a Tomba who has them.
 * All five complete an event. */
void f_UpdateAdventurersChestActor(Actor *actor)
{
    PosV v;
    Actor *p;
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 1, 0x18) != 0) {
            break;
        }
        actor->radius = 0xA0;
        actor->width = 0x140;
        actor->heightOffset = 0x15E;
        actor->height = 0x15E;
        actor->flags = 1;
        actor->hitAngle = 0;
        actor->rotX = 0;
        actor->state++;
        init(actor, D_8011C758[actor->subtype]);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        /* closed */
        switch (actor->subState) {
        case 0x63:
            actor->flags = 1;
            actor->subState = 0;
        case 0: /* Tomba is in front: the message with its number; the first one starts the event */
            if (actor->hitAngle != 1) {
                break;
            }
            if ((actor->unk14 = f_SpawnResidentMessageActor(D_8011C764[actor->subtype], 0)) == NULL) {
                break;
            }
            if (g_EventAdventurersChest == 0) {
                actor->subState++;
                f_StartEvent(0x39);
            } else {
                actor->subState += 2;
            }
            break;
        case 1: /* wait for the notice of the event */
            if (f_IsEventPresentationComplete() == 0) {
                break;
            }
            goto inc;
        case 2: /* the attack button */
            if (g_ButtonsPressedThisFrame & g_AttackButton) {
                actor->subState = 3;
            }
            break;
        case 3: /* take the message away */
            {
                u8 *q = actor->unk14;
                if (q[4] < 2) {
                    q[4] = 2;
                    actor->unk14 = NULL;
                }
            }
            /* not enough points */
            if (g_TotalAP < D_8011C770[actor->subtype]) {
                actor->flags = 2;
                actor->subState = 0x63;
                f_EndScriptedInteractionAudio();
                break;
            }
            p = f_AllocateActor(actor, 0, 5, 4);
            /* open: what is inside appears */
            if (p != NULL) {
                p->callback = D_8004C930;
                p->x = actor->x;
                p->y = actor->y - actor->heightOffset / 2;
                p->z = actor->z;
                p->subtype = actor->subtype + 0x2B;
                p->poolFlags |= 0x80;
            }
            actor->unk14 = p;
            if (p == NULL) {
                break;
            }
        inc:
            actor->subState++;
            break;
        case 4: /* taken: the chest breaks */
            if ((actor->unk14)[4] < 2) {
                break;
            }
            actor->flags = 2;
            f_EndScriptedInteractionAudio();
            actor->state = 3;
            v.x = actor->x;
            v.y = actor->y - actor->heightOffset / 2;
            v.z = actor->z;
            f_SpawnEffectTemplateInstances(*(void **)(M((u8 *)actor) + 0x40), &v, 0x800, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(void **)(M((u8 *)actor) + 0x40), &v, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_UpdateEvent(0x39);
            g = (u8 *)&g_GameState;
            /* which ones are open; five of five = done */
            g[0x1B3] |= 1 << actor->subtype;
            if (g[0x7E] == 0) {
                f_StartEvent(0x3A);
                break;
            }
            if (g[0x1B3] == 0x1F) {
                f_UpdateEvent(0x3A);
            }
            break;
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

extern s8 g_SceneState_s8Array[];
typedef struct { u8 pad[0x104]; u8 *s[6]; } TrolleyMenuText;
extern TrolleyMenuText D_800A2854;
typedef struct { s16 x, y, w, h; } TrolleyMenuRect;
/* Handles the three-choice Berry Nuts pause menu (Continue, Restart, and exit), including cursor input, text
 * layout, and selection return value. */
s32 f_UpdateBerryNutsPauseMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 m;
    u8 sel;

    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        return *(u8 *)g_SceneState_s8Array + 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_TRIANGLE) {
        return 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_DOWN) {
        if (*(u8 *)g_SceneState_s8Array < 2) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & PAD_UP) {
        if (*(u8 *)g_SceneState_s8Array != 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array - 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    }
    ys[0] = 0x50;
    ys[1] = 0x64;
    ys[2] = 0x78;
    strs[0] = D_800A2854.s[0x19];
    strs[1] = D_800A2854.s[0x1A];
    strs[2] = D_800A2854.s[0x1B];
    f_CalculateCenteredTextPositions(strs, 3, xs);
    if (xs[0] < xs[1]) {
        m = xs[2];
        if (xs[0] < m) {
            m = xs[0];
        }
    } else {
        m = xs[2];
        if (xs[1] < m) {
            m = xs[1];
        }
    }
    for (i = 0; i < 3; i++) {
        s16 x = m;

        sel = *(u8 *)g_SceneState_s8Array;
        f_DrawTallMenuText(x, (s16)ys[i], (sel == i) * 2, strs[i], 0);
    }
    f_DrawMenuSelectionCursor(m - 0x10, ys[*(u8 *)g_SceneState_s8Array] + 4, 0);
    r.x = m - 0x20;
    r.w = (0xA0 - m) * 2 + 0x30;
    r.h = 0x40;
    r.y = ys[0] - 4;
    f_DrawUiFrame(&r, 0, 1, 1);
    return 0;
}

/* Handles the two-choice Berry Nuts retry prompt, including cursor input, centered text, and the selected
 * retry/exit result. */
s32 f_UpdateBerryNutsRetryMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 k;
    u8 sel;

    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        return *(u8 *)g_SceneState_s8Array + 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_DOWN) {
        if (*(u8 *)g_SceneState_s8Array == 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & PAD_UP) {
        if (*(u8 *)g_SceneState_s8Array != 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array - 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    }
    strs[0] = D_800A2854.s[0];
    f_CalculateCenteredTextPositions(strs, 1, xs);
    i = 0;
    f_DrawTallMenuText((s16)xs[0], 0x70, i, strs[0], 0);
    r.y = 0x6C;
    ys[0] = 0x84;
    ys[1] = 0x98;
    r.x = xs[0] - 0x10;
    r.w = (0xA0 - xs[0]) * 2 + 0x20;
    strs[0] = D_800A2854.s[1];
    strs[1] = D_800A2854.s[2];
    k = f_CalculateCenteredTextPositions(strs, 2, xs);
loop:
    do {
        sel = *(u8 *)g_SceneState_s8Array;
        f_DrawTallMenuText((s16)xs[i], (s16)ys[i], (sel == i) * 2, strs[i], 0);
    } while (0);
    i++;
    if (i < 2) {
        goto loop;
    }
    f_DrawMenuSelectionCursor(k, ys[*(u8 *)g_SceneState_s8Array] + 4, 0);
    r.h = 0x40;
    f_DrawUiFrame(&r, 0, 1, 1);
    return 0;
}

extern u8 *g_CurrentCooperativeWorker;
extern u8 D_1F800136;
extern u8 g_MinigameMenu;
void f_RunBerryNutsPauseMenu(void)
{
    u8 *a = g_CurrentCooperativeWorker;
    s32 r;
    u8 *g;
    u8 *st;

    switch (*(u16 *)(a + 0x50)) {
    case 0:
        (*(u16 *)(a + 0x50))++;
        D_1F800136 = 1;
        g_SceneState[0] = 0;
        break;
    case 1:
        r = f_UpdateBerryNutsPauseMenu();
        if (r == 0) {
            break;
        }
        if (r == 2) {
            g_ScriptedInteractionMode = 2;
            g_SceneState[7] = 2;
            g_SceneState[5] = 3;
            g_SceneState[0x31] = 0;
            st = (u8 *)&g_GameState;
            st[1] = 5;
            *(s16 *)(st + 0x1B6) = 0;
        } else if (r == 3) {
            g_ScriptedInteractionMode = 2;
            g_SceneState[0x31] = 3;
            g_SceneState[7] = 2;
            g_SceneState[5] = 0;
            *(s16 *)(g_SceneState + 0x32) = 0x1403;
            g_MinigameMenu = 2;
        }
        g_CurrentCooperativeWorker[0x6B] = 0;
        D_1F800136 = 0;
        *(u16 *)(g_CurrentCooperativeWorker + 0x50) = 0;
        break;
    }
}

extern u8 g_AreaSection;
void f_UpdateTinyTombaVillageAvatarActor();
/* Requests the local Berry Nuts minigame restart by restoring the area handoff state without a destination
 * warp. */
void f_RestartBerryNutsMinigame(void)
{
    u8 *s;

    g_ScriptedInteractionMode = 2;
    s = g_SceneState;
    s[7] = 2;
    s[5] = 3;
    s[0x31] = 0;
    g_AreaSection = 5;
}

/* Leaves the Berry Nuts minigame through destination 0x1403. */
void f_ExitBerryNutsMinigame(void)
{
    u8 *s;

    g_ScriptedInteractionMode = 2;
    s = g_SceneState;
    s[7] = 2;
    s[0x31] = 3;
    s[5] = 0;
    *(s16 *)(s + 0x32) = 0x1403;
}

void f_UpdateTinyMouseVillageRewardActor();
extern s32 D_800BF854;
/* Increments the current Berry Nuts score up to 999, updates the persisted top score, marks save data dirty,
 * and requests a ten-point score popup when appropriate. */
void f_IncrementBerryNutsScore(void *a)
{
    u16 *p = &g_BerryNutsRecentScore;
    u16 n;

    if (*p < 999) {
        *(volatile u16 *)p = n = *p + 1;
        if (((volatile u16 *)p)[-1] < n) {
            p[-1] = n;
            D_800BF854 = 1;
        }
    }
    f_SpawnBerryNutsScorePopup(a, g_BerryNutsRecentScore);
}

extern u8 *g_TinyMouseVillagePlacementTablesByArea[];
u8 *f_AllocateActor();
static inline u8 *GS(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB(void)
{
    return g_SceneState;
}
/* Walks one of two sentinel-terminated Tiny Mouse Village placement tables and spawns records gated by
 * adventure-chest and Annoying Mushroom progress. */
void f_SpawnTinyMouseVillageActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    e = g_TinyMouseVillagePlacementTablesByArea[mode];
    if (e[0] == 0xFF) {
        return;
    }
    do {
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
            U16_AT(GB(), 8) = U16_AT(e, 4);
            U16_AT(GB(), 0xA) = U16_AT(e, 6);
            U16_AT(GB(), 0xC) = U16_AT(e, 8);
            break;
        case 2:
            if ((GS()[0x1B3] >> e[3]) & 1) {
                goto next;
            }
            break;
        case 3:
            if (GS()[0x8B] == 0xFF) {
                goto next;
            }
            break;
        }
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
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

extern u8 g_EventTheTinyMousesHouse;
/* Initializes Tiny Mouse Village actors, configures audio, updates The Tiny Mouse's House event 0x45, and
 * retires the scene controller.\n\nEvent ownership atlas: completes 0x45 The Tiny Mouse's House. */
void f_UpdateTinyMouseVillageSceneController(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        if (g_AreaSection < 4) {
            f_SpawnTinyMouseVillageActorsFromPlacementTable(actor, 0);
        } else {
            f_SpawnTinyMouseVillageActorsFromPlacementTable(actor, 1);
        }
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        break;
    case 1:
        if (g_EventTheTinyMousesHouse != 0xFF) {
            f_UpdateEvent(0x45);
        }
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController();
        break;
    }
}

extern u8 D_800BFA28;
extern u8 g_InteriorTransition;
/* Runs the Tiny Mouse Village interior-door phases, destination 0x0009 handoff, Berry Nuts cutscene gate, and
 * the two event-selected return doors. */
void f_UpdateTinyMouseVillageInteriorDoorSequence(u8 *a) {
    Tomba *tomba = g_Tomba;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == 0) {
            S16_AT(a, 0x40) = 0xF;
            a[0x46] = 1;
            a[5]++;
            f_InitializeInteriorDoorPartOpenYaw(a, S32_AT(a, 0xC4));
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
        if (f_CloseMirroredInteriorDoorPart(a, S32_AT(a, 0xC4)) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if ((tomba->groundFlags & 0xFF00) == 0x2000 && !(tomba->groundFlags & 0x1F) && tomba->forceUpdate == 0) {
            a[0x46] = 1;
            a[5]++;
            g_ScriptedInteractionMode = 2;
            g_GameplayPhase = 1;
            g_SceneState[0x31] = 1;
            g_SceneState[7] = 2;
            S16_AT(g_SceneState, 0x32) = 9;
            f_PlaySoundEffect(0x17, 0, 0xF);
        } else if (D_800BFA28 == 2) {
            a[5] = 5;
            S16_AT(S32_AT(a, 0xC4), 0xA) = -0x300;
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(a, S32_AT(a, 0xC4)) != 0) {
            a[5]++;
        }
        break;
    case 5:
        if (D_800BFA28 >= 3) {
            S16_AT(a, 0x40) = 0x3C;
            a[5]++;
        }
        break;
    case 6:
        if (--S16_AT(a, 0x40) == -1) {
            a[5] = 3;
            S16_AT(S32_AT(a, 0xC4), 0xA) = 0;
        }
        break;
    }
    switch (a[6]) {
    case 0: {
        u8 *b = g_SceneState;
        if (b[0x10] == 1 && S32_AT(b, 0x48) == 1) {
            a[6] = 1;
            a[0x46] = 0;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    }
    case 1:
        if (f_OpenInteriorDoorPart(a, S32_AT(a, 0xC8)) != 0) {
            a[6]++;
            g_InteriorTransition = 0;
        }
        break;
    }
    switch (a[7]) {
    case 0: {
        u8 *b = g_SceneState;
        if (b[0x10] == 1 && S32_AT(b, 0x48) == 2) {
            a[7] = 1;
            a[0x46] = 0;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    }
    case 1:
        if (f_OpenInteriorDoorPart(a, S32_AT(a, 0xCC)) != 0) {
            a[7]++;
            g_InteriorTransition = 0;
        }
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *ch[8]; } K1;
extern u8 D_8011CA30[];
extern s16 *D_8011CA2C[];
extern s16 g_FreeModelPartCount;
extern u8 g_EventBerryNutsHarvest;
/* Builds the multipart Tiny Mouse Village entrance actor and dispatches its exterior/interior door sequence while
 * reflecting Berry Nuts Harvest state. */
void f_UpdateTinyMouseVillageEntranceActor(Actor *actor)
{
    s32 st;
    s16 *t;
    s32 i;
    u8 *g;

    st = actor->state;
    switch (st) {
    case 0:
        actor->partFrame = D_8011CA30[actor->subtype * 2];
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->renderMode = 4;
        actor->state++;
        actor->renderKind = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        t = D_8011CA2C[actor->subtype];
        for (i = st; i < actor->partFrame; i++) {
            ((K1 *)actor)->ch[i] = (u8 *)f_AllocateActorModelPart();
            *(s16 *)(((K1 *)actor)->ch[i] + 6) = *t++;
            *(s16 *)(((K1 *)actor)->ch[i] + 0) = *t++;
            *(s16 *)(((K1 *)actor)->ch[i] + 2) = *t++;
            *(s16 *)(((K1 *)actor)->ch[i] + 4) = *t++;
            *(s16 *)(((K1 *)actor)->ch[i] + 8) = *t++;
            *(s16 *)(((K1 *)actor)->ch[i] + 0xA) = *t++;
            *(s16 *)(((K1 *)actor)->ch[i] + 0xC) = *t++;
            f_SetActorPartModel(((K1 *)actor)->ch[i], 0xC, *t++);
            (((K1 *)actor)->ch[i])[0x3F] = 0;
        }
        if (actor->subtype == 0) {
            actor->unkBF = 1;
            actor->rotY = 0;
            (actor->parts[1])[0x3F] = 0x10;
            (actor->parts[2])[0x3F] = 0x10;
            (actor->parts[3])[0x3F] = 0x10;
            if (g_EventBerryNutsHarvest == 0xFF) {
                f_SetActorPartModel(actor->parts[5], 0xC, 8);
                f_SetActorPartModel(actor->parts[6], 0xC, 8);
                actor->unk60 = 1;
            } else {
                actor->unk60 = 0;
            }
        }
        break;
    case 1:
        if (actor->subtype == 0) {
            g = (u8 *)&g_GameState;
            if (g[1] < 4) {
                f_UpdateTinyMouseVillageInteriorDoorSequence(actor);
                actor->active = st;
                f_UpdateActorUnscaledModelTransforms(actor);
                if (actor->unk60 == 0 && g[0x8C] == 0xFF) {
                    f_SetActorPartModel(actor->parts[5], 0xC, 8);
                    f_SetActorPartModel(actor->parts[6], 0xC, 8);
                    (actor->unk60)++;
                }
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

typedef struct {
    u8 pad0[4];
    u8 state;
    u8 pad5[3];
    u8 partFrame, partCount, padA, renderKind, padC, renderMode;
    u8 padE[0x20];
    s16 x, pad30, y, pad34, z;
    u8 pad38[0x1C];
    s16 turn, unk_56, unk_58;
    u8 pad5A[4];
    u8 pickupBehaviour;
    u8 pad5F[0x61];
    u8 *parts[2];
} PartActor;
extern u16 D_801003F8;
extern s16 *D_8011CB1C[];
extern u8 D_8011CB30[][2];
/* Initializes reward actor mode 0 from the variant-indexed descriptor table: selects the part count,
 * allocates each model part, copies its transform descriptor, installs model group 0x0C, and retires the
 * actor when required resources are unavailable. */
void f_InitializeTinyMouseRewardMultipartActor(PartActor *a)
{
    s16 *src;
    s32 i;
    s32 n;
    s32 d;

    a->partFrame = D_8011CB30[a->pickupBehaviour][0];
    d = g_FreeModelPartCount;
    n = a->partFrame;
    if (d < n) {
        a->state = 3;
        return;
    }
    a->renderKind = 1;
    a->partCount = n;
    a->renderMode = 0;
    a->y = -0x28;
    a->turn = 0;
    a->unk_58 = 0;
    a->unk_56 = 0;
    a->x = 0;
    a->z = D_801003F8;
    src = D_8011CB1C[a->pickupBehaviour];
    for (i = 0; i < a->partFrame; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        S16_AT(a->parts[i], 6) = -1;
        S16_AT(a->parts[i], 0) = *src++;
        S16_AT(a->parts[i], 2) = *src++;
        S16_AT(a->parts[i], 4) = *src++;
        S16_AT(a->parts[i], 8) = 0;
        S16_AT(a->parts[i], 0xA) = 0;
        S16_AT(a->parts[i], 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, *src++);
    }
}

extern s8 D_800BF841;
/* f_ShowRewardHint32, inlined */
static inline void inl_80111E70(Actor *actor) {
    if ((actor->subState == 0) && (f_SpawnMovementHintActor(0x32, 3) != 0)) {
        actor->subState = (u8) (actor->subState + 1);
        D_800BF841 = 0;
        f_PlaySequencedMusic(0xB);
        f_ResetPopupManager();
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}
/* f_ShowRewardHint33, inlined */
static inline void inl_80111EE4(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if ((actor->unk14 = (u8 *)f_SpawnMovementHintActor(0x33, 3)) != NULL) {
            actor->subState++;
            D_800BF841 = 0;
            f_PlaySequencedMusic(0xC);
            f_ResetPopupManager();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            actor->subState = 2;
            (actor->unk14)[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}
/* f_ShowRewardModelWithSound, inlined */
static inline void inl_80111F94(Actor *actor) {
    if (actor->subState == 0) {
        actor->subState = 1U;
        f_PlaySoundEffect(0x84, 0, 0);
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}
/* f_ShowRewardHint34Or35, inlined */
static inline void inl_80111FE8(Actor *actor)
{
    u8 *s;
    

    switch (actor->subState) {
    case 0:
        s = g_SceneState;
        if ((actor->unk14 = (u8 *)f_SpawnMovementHintActor(*(s32 *)(s + 0x4C) ? 0x35 : 0x34, 3)) != NULL) {
            actor->subState++;
            s[0x39] = 0;
            f_PlaySoundEffect(0x84, 0, 0);
            f_ResetPopupManager();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            actor->subState = 2;
            (actor->unk14)[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}
/* Updates reward actor mode 0. Presentation variants spawn movement hints 0x32 through 0x35, play sequences
 * 0x0B/0x0C or sound 0x84, wait for the shared presentation latch where required, and retire linked hints
 * before rendering the model. */
void f_UpdateTinyMouseRewardHintPresentation(Actor *actor)
{
    switch (actor->behaviour) {
    case 0:
        inl_80111E70(actor);
        break;
    case 1:
        inl_80111EE4(actor);
        break;
    case 2:
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        break;
    case 3:
        inl_80111F94(actor);
        break;
    case 4:
        inl_80111FE8(actor);
        break;
    }
}

/* Updates reward actor mode 6 across Tiny Mouse Village cutscene states 5 through 8. The prop follows linked
 * model parts, changes orientation at state 6, accelerates away after state 7 with sound cues, and despawns
 * after state 8. */
void f_UpdateTinyMouseLinkedCutsceneProp(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *l = *(u8 **)(a + 0x10);
    switch (a[5]) {
    case 0:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        U16_AT(a, 0x32) -= 0x3C;
        if (D_800BFA28 >= 5) {
            a[5]++;
        }
        break;
    case 1:
        f_PositionActorFromModelParts(a, 0, S32_AT(l, 0xD8), S32_AT(l, 0xCC), 0);
        U16_AT(a, 0x32) -= 0x14;
        if (D_800BFA28 >= 6) {
            S16_AT(a, 0x56) = -0x400;
            S16_AT(a, 0x54) = 0x200;
            a[5]++;
        }
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, S32_AT(l, 0xD8), S32_AT(l, 0xCC), 0);
        U16_AT(a, 0x32) -= 0x14;
        if (D_800BFA28 >= 7) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x80;
            S16_AT(a, 0x60) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (D_800BFA28 >= 8) {
            a[4] = 3;
        }
        U16_AT(a, 0x36) -= 0xA;
        U16_AT(a, 0x54) += 0x40;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (++S16_AT(a, 0x60) == 4) {
            f_PlaySoundEffect(0x2A, 0xE, 0);
            f_PlaySoundEffect(0xF, 3, 0);
        }
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

extern void *g_FileTableEntry10;
/* f_InitializeVillageRoomDoor, inlined */
static inline void inl_801120BC(Actor *actor) {
    if ((u8) g_AreaSection < 4U) {
        actor->state = 3;
        return;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0xB);
    actor->unkBF = 1;
    actor->unk50 = 0;
    actor->animation = 1;
    actor->unk5A = (u16) actor->rotY;
}
/* f_InitializeVillageRewardModelA, inlined */
static inline void inl_80112218(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0xA);
    actor->flags = 1;
    actor->radius = 0xA0;
    actor->width = 0x140;
    actor->heightOffset = 0x190;
    actor->height = 0x190;
}
/* f_InitializeTimedSpriteActor, inlined */
static inline void inl_80112394(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8011FC38, 2);
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}
/* f_InitializeTimedSpriteActor2, inlined */
static inline void inl_80112488(Actor *actor)
{
    *(s8 **)((u8 *)&actor->resource) = g_FileTable[0];
    f_StartActorTimedFrameSequence(actor, D_80017334, 0x164);
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}
/* f_InitializeRollingProp, inlined */
static inline void inl_80112598(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 8);
    actor->x = 0x44AD;
    actor->y = -0x5C0;
    actor->z = 0x1DD9;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk60 = 0;
    f_PlaySoundEffect(0x1C, -0xF, -0x32);
}
/* f_InitializeStaticModelActor, inlined */
static inline void inl_8011273C(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x29);
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
}
/* f_InitializeTimedSpriteActor3, inlined */
static inline void inl_801127C0(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8011FC38, 0x1);
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}
/* f_UpdateVillageRoomDoor, inlined */
static inline void inl_80112120(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (g_AreaSection == 4) {
            *(s16 *)(a + 0x40) = 0xF;
            a[5] = 1;
            *(s16 *)(a + 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    }
    a[1] = 1;
    *(s16 *)(a + 0x32) = D_1F800240 - 0x5C0;
    f_UpdateActorUnscaledModelTransforms(a);
}
/* f_UpdateVillagePropKnockedAway, inlined */
static inline void inl_80112268(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA28 >= 7) {
            actor->subState++;
            actor->velY = -0x3000;
            actor->unk50 = 0x180;
        }
        break;
    case 1:
        if (D_800BFA28 >= 8) {
            actor->state = 3;
        } else {
            actor->z -= 0xC;
            actor->rotX += 0x80;
            POS_Y(actor) += actor->velY << 8;
            actor->velY += actor->unk50;
        }
        break;
    }
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
    f_UpdateActorUnscaledModelTransforms(actor);
}
/* f_HoldSpriteInOwnersHands, inlined */
static inline void inl_801123E4(Actor *actor)
{
    u8 *o = actor->linked;

    f_PositionActorFromModelParts(actor, 0, *(s32 *)(o + 0xD8), *(s32 *)(o + 0xCC), 0);
    actor->active = 1;
    actor->y -= 0x10;
    actor->z += 0x10;
}
/* f_HoldRewardItem6DUntilGiven, inlined */
static inline void inl_801124D8(Actor *actor) {
    void *temp_v1;

    temp_v1 = actor->linked;
    if ((u8) D_800BFA28 >= 4U) {
        f_AddItemWithMessage(0x6D, 1);
        f_DespawnGrabbedItem(actor);
        actor->state = 3;
        return;
    }
    f_PositionActorFromModelParts(actor, 0, S32_AT(temp_v1, 0xD8), S32_AT(temp_v1, 0xCC), 0);
    actor->active = 1;
}
/* f_UpdateRollingProp, inlined */
static inline void inl_801125FC(Actor *actor) {
    s16 temp_v1_2;
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((u8) D_800BFA28 >= 3U) {
            actor->subState = 1U;
            actor->timer = 0x3CU;
        }
        temp_v1_2 = actor->unk60;
        if (temp_v1_2 != 0xE) {
            if (temp_v1_2 == 0x28) {
                actor->unk60 = 0;
                goto block_8;
            }
        } else {
block_8:
            f_PlaySoundEffect(0x1C, -0xF, -0x32);
        }
        actor->unk60 = (s16) ((u16) actor->unk60 + 1);
        break;
    case 1:
        temp_v0 = actor->timer - 1;
        actor->timer = temp_v0;
        if ((s16) temp_v0 == -1) {
            actor->state = 3;
        }
        break;
    }
    actor->active = 1;
    actor->z = (u16) (actor->z - 0xA);
    f_UpdateActorUnscaledModelTransforms(actor);
}
/* f_HoldRewardItem9CUntilGiven, inlined */
static inline void inl_80112810(Actor *actor) {
    void *temp_v1;

    temp_v1 = actor->linked;
    if ((u8) D_800BFA28 >= 9U) {
        f_AddItemWithMessage(0x9C, 1);
        f_DespawnGrabbedItem(actor);
        actor->state = 3;
        return;
    }
    f_PositionActorFromModelParts(actor, 0, S32_AT(temp_v1, 0xD8), S32_AT(temp_v1, 0xCC), 0);
    actor->active = 1;
}
/* Mode-selected Tiny Mouse Village reward and presentation lifecycle. Proven reward modes grant Minitta
 * Mushroom 0x6D and Golden Star 0x9C; other modes animate doors, props, and linked presentation actors. */
void f_UpdateTinyMouseVillageRewardActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        switch (actor->subtype) {
        case 0:
            f_InitializeTinyMouseRewardMultipartActor(actor);
            break;
        case 1:
            inl_801120BC(actor);
            break;
        case 2:
            inl_80112218(actor);
            break;
        case 3:
            inl_80112394(actor);
            break;
        case 4:
            inl_80112488(actor);
            break;
        case 5:
            inl_80112598(actor);
            break;
        case 6:
            inl_8011273C(actor);
            break;
        case 7:
            inl_801127C0(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateTinyMouseRewardHintPresentation(actor);
            break;
        case 1:
            inl_80112120(actor);
            break;
        case 2:
            inl_80112268(actor);
            break;
        case 3:
            inl_801123E4(actor);
            break;
        case 4:
            inl_801124D8(actor);
            break;
        case 5:
            inl_801125FC(actor);
            break;
        case 6:
            f_UpdateTinyMouseLinkedCutsceneProp(actor);
            break;
        case 7:
            inl_80112810(actor);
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

/* Allocates reward actor mode 0 for the Berry Nuts controller, stores presentation variants 0 through 4, and
 * links it to the minigame owner. These variants cover intro, countdown, success, timeout, and retry/exit
 * feedback. */
u8 *f_SpawnBerryNutsResultPresentationActor(Actor *actor, u8 b)
{
    Actor *r = f_AllocateActor(0, 3, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateTinyMouseVillageRewardActor;
        r->subtype = 0;
        r->behaviour = b;
        AS_VOIDP(r->linked) = actor;
    }
    return r;
}

void f_ShowRewardHint32(Actor *actor) {
    if ((actor->subState == 0) && (f_SpawnMovementHintActor(0x32, 3) != 0)) {
        actor->subState = (u8) (actor->subState + 1);
        D_800BF841 = 0;
        f_PlaySequencedMusic(0xB);
        f_ResetPopupManager();
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

extern u8 D_800BF841_u8_2;
void f_ShowRewardHint33(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if ((actor->unk14 = (u8 *)f_SpawnMovementHintActor(0x33, 3)) != NULL) {
            actor->subState++;
            D_800BF841_u8_2 = 0;
            f_PlaySequencedMusic(0xC);
            f_ResetPopupManager();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            actor->subState = 2;
            (actor->unk14)[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_ShowRewardModelWithSound(Actor *actor) {
    if (actor->subState == 0) {
        actor->subState = 1U;
        f_PlaySoundEffect(0x84, 0, 0);
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_ShowRewardHint34Or35(Actor *actor)
{
    u8 *s;
    

    switch (actor->subState) {
    case 0:
        s = g_SceneState;
        if ((actor->unk14 = (u8 *)f_SpawnMovementHintActor(*(s32 *)(s + 0x4C) ? 0x35 : 0x34, 3)) != NULL) {
            actor->subState++;
            s[0x39] = 0;
            f_PlaySoundEffect(0x84, 0, 0);
            f_ResetPopupManager();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            actor->subState = 2;
            (actor->unk14)[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_InitializeVillageRoomDoor(Actor *actor) {
    if ((u8) g_AreaSection < 4U) {
        actor->state = 3;
        return;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0xB);
    actor->unkBF = 1;
    actor->unk50 = 0;
    actor->animation = 1;
    actor->unk5A = (u16) actor->rotY;
}

void f_UpdateVillageRoomDoor(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (g_AreaSection == 4) {
            *(s16 *)(a + 0x40) = 0xF;
            a[5] = 1;
            *(s16 *)(a + 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    }
    a[1] = 1;
    *(s16 *)(a + 0x32) = D_1F800240 - 0x5C0;
    f_UpdateActorUnscaledModelTransforms(a);
}

void f_InitializeVillageRewardModelA(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0xA);
    actor->flags = 1;
    actor->radius = 0xA0;
    actor->width = 0x140;
    actor->heightOffset = 0x190;
    actor->height = 0x190;
}

void f_UpdateVillagePropKnockedAway(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA28 >= 7) {
            actor->subState++;
            actor->velY = -0x3000;
            actor->unk50 = 0x180;
        }
        break;
    case 1:
        if (D_800BFA28 >= 8) {
            actor->state = 3;
        } else {
            actor->z -= 0xC;
            actor->rotX += 0x80;
            POS_Y(actor) += actor->velY << 8;
            actor->velY += actor->unk50;
        }
        break;
    }
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_UpdateTinyMouseVillageRewardActor();
/* Allocates reward actor mode 3 as a child of the supplied Tiny Mouse NPC. NPC mode 2 creates this prop
 * before entering its interaction dialogue state. */
u8 *f_SpawnTinyMouseNpcLinkedPresentationProp(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 0, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateTinyMouseVillageRewardActor;
        r->subtype = 0x3;
    }
    return r;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8011FC38, 2);
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}

void f_HoldSpriteInOwnersHands(Actor *actor)
{
    u8 *o = actor->linked;

    f_PositionActorFromModelParts(actor, 0, *(s32 *)(o + 0xD8), *(s32 *)(o + 0xCC), 0);
    actor->active = 1;
    actor->y -= 0x10;
    actor->z += 0x10;
}

/* Script callback that allocates reward actor mode 4 as a child of the Tiny Mouse NPC. That mode follows the
 * linked actor and grants Minitta Mushroom item 0x6D after the village cutscene reaches state 4. */
s32 f_SpawnMinittaMushroomRewardActor(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 0, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateTinyMouseVillageRewardActor;
        r->subtype = 4;
        return 1;
    }
    return 0;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor2(Actor *actor)
{
    *(s8 **)((u8 *)&actor->resource) = g_FileTable[0];
    f_StartActorTimedFrameSequence(actor, D_80017334, 0x164);
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}

void f_HoldRewardItem6DUntilGiven(Actor *actor) {
    void *temp_v1;

    temp_v1 = actor->linked;
    if ((u8) D_800BFA28 >= 4U) {
        f_AddItemWithMessage(0x6D, 1);
        f_DespawnGrabbedItem(actor);
        actor->state = 3;
        return;
    }
    f_PositionActorFromModelParts(actor, 0, S32_AT(temp_v1, 0xD8), S32_AT(temp_v1, 0xCC), 0);
    actor->active = 1;
}

/* Script callback that allocates reward actor mode 5 in actor pool 1. The mode uses a fixed Tiny Mouse
 * Village position and sound/presentation model; its exact player-facing prop identity remains unresolved. */
s32 f_SpawnTinyMouseFixedCutsceneProp(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 1, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateTinyMouseVillageRewardActor;
        r->subtype = 5;
        return 1;
    }
    return 0;
}

void f_InitializeRollingProp(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 8);
    actor->x = 0x44AD;
    actor->y = -0x5C0;
    actor->z = 0x1DD9;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk60 = 0;
    f_PlaySoundEffect(0x1C, -0xF, -0x32);
}

void f_UpdateRollingProp(Actor *actor) {
    s16 temp_v1_2;
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((u8) D_800BFA28 >= 3U) {
            actor->subState = 1U;
            actor->timer = 0x3CU;
        }
        temp_v1_2 = actor->unk60;
        if (temp_v1_2 != 0xE) {
            if (temp_v1_2 == 0x28) {
                actor->unk60 = 0;
                goto block_8;
            }
        } else {
block_8:
            f_PlaySoundEffect(0x1C, -0xF, -0x32);
        }
        actor->unk60 = (s16) ((u16) actor->unk60 + 1);
        break;
    case 1:
        temp_v0 = actor->timer - 1;
        actor->timer = temp_v0;
        if ((s16) temp_v0 == -1) {
            actor->state = 3;
        }
        break;
    }
    actor->active = 1;
    actor->z = (u16) (actor->z - 0xA);
    f_UpdateActorUnscaledModelTransforms(actor);
}

/* Creates Tiny Mouse reward-presentation mode 6 and removes Spoon item 0x53 with the native alternate
 * message. */
s32 f_ConsumeSpoonAndSpawnTinyMousePresentation(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 1, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateTinyMouseVillageRewardActor;
        r->subtype = 6;
        f_RemoveItemWithAltMessage(0x53, 1);
        return 1;
    }
    return 0;
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x29);
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
}

/* Script callback that allocates reward actor mode 7 as a child of the Tiny Mouse NPC. That mode follows the
 * linked actor and grants Golden Star item 0x9C after the village cutscene reaches state 9. */
s32 f_SpawnGoldenStarRewardActor(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 0, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateTinyMouseVillageRewardActor;
        r->subtype = 7;
        return 1;
    }
    return 0;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor3(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8011FC38, 0x1);
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}

void f_HoldRewardItem9CUntilGiven(Actor *actor) {
    void *temp_v1;

    temp_v1 = actor->linked;
    if ((u8) D_800BFA28 >= 9U) {
        f_AddItemWithMessage(0x9C, 1);
        f_DespawnGrabbedItem(actor);
        actor->state = 3;
        return;
    }
    f_PositionActorFromModelParts(actor, 0, S32_AT(temp_v1, 0xD8), S32_AT(temp_v1, 0xCC), 0);
    actor->active = 1;
}

typedef struct {
    s16 x0;
    s16 x;
    s16 x4;
    s16 y;
    s16 x8;
    s16 z;
} V3;
extern u8 D_8001B4DC[];
extern u8 D_800E800D;
extern u8 D_8011CB3C[];
void f_UpdateTinyMouseVillageLinkedShadow();
u8 *f_SpawnLinkedActorShadow();
/* Lifecycle for the multipart avatar linked to miniature Tomba in Tiny Mouse Village. It follows Tomba
 * position, rotation, animation, and movement, drives the Berry Nuts intro/exit vertical transition,
 * publishes minigame readiness states, and emits footstep effects. */
void f_UpdateTinyTombaVillageAvatarActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    u8 *q;
    V3 v;

    switch (a[4]) {
    case 0: /* it stands on the small Tomba, over him */
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x48), D_8011CB3C) != 0) {
            break;
        }
        a[0xB] = 0xF;
        S16_AT(a, 0x60) = -0x64;
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x4C);
        *(u8 **)(a + 0x7C) = D_8001B4DC;
        f_SetActorAnimation(a, 0, 0);
        S16_AT(a, 0x2E) = tomba->x;
        S16_AT(a, 0x62) = S16_AT(a, 0x32) = -0x620;
        S16_AT(a, 0x36) = tomba->z;
        tomba->y = S16_AT(a, 0x8A) + (S16_AT(a, 0x32) + S16_AT(a, 0x60));
        S16_AT(a, 0x56) = tomba->rotY;
        S16_AT(a, 0x4A) = 0;
        a[4]++;
        q = f_SpawnLinkedActorShadow(a);
        if (q != NULL) {
            *(void **)(q + 0x1C) = f_UpdateTinyMouseVillageLinkedShadow;
        }
        S16_AT(a, 0x84) = 0x5A;
        a[0xBF] = 0;
        /* the minigame: the way in is already done */
        if (g_AreaSection == 5) {
            a[5] = 3;
            S16_AT(a, 0x40) = 0x5A;
        }
        break;
    case 1: /* 0-1 the jump, 2 the camera comes down, 3-4 ready, 5 playing, 6 the camera goes up again */
        a[1] = 1;
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            /* the host has said go: jump */
            if (D_800BFA53 == 1) {
                S16_AT(a, 0x4A) = -0x3000;
                a[5]++;
                f_PlaySoundEffect(1, 8, 0);
                f_PlaySoundEffect(0xA, 5, 0);
            }
            break;
        case 1:
            a[0xBF] = 1;
            if ((S16_AT(a, 0x4A) += 0x360) > 0x3000) {
                S16_AT(a, 0x4A) = 0x3000;
            }
            /* on the ground */
            if ((S16_AT(a, 0x62) += S16_AT(a, 0x4A) >> 8) >= -0x61F) {
                f_PlaySoundEffect(0xD, -4, 0);
                S16_AT(a, 0x62) = -0x620;
                a[5]++;
                D_800E800D = 1;
                f_PlaySoundEffect(0x33, 0xA, 0);
            }
            break;
        case 2:
            if ((D_1F800240 -= 0x50) <= 0) {
                D_1F800240 = 0;
            }
            if (D_800E800D == 0) {
                a[5]++;
            }
            break;
        case 3:
            a[5]++;
            D_800BF85C = 1;
            S16_AT(a, 0x40) = 0x5A;
            break;
        case 4:
            if (--S16_AT(a, 0x40) == 0) {
                a[5]++;
                D_800BFA53 = 2;
                D_800BF85C = 2;
            }
            break;
        case 5:
            a[0xBF] = 0;
            if (D_800BF858 == 0) {
                a[5]++;
            }
            break;
        case 6: /* the time is over */
            if ((D_1F800240 += 0x50) >= 0x320) {
                D_1F800240 = 0x320;
            }
            break;
        }
        S16_AT(a, 0x32) = S16_AT(a, 0x62) - D_1F800240;
        S16_AT(a, 0x2E) = tomba->x;
        tomba->y = S16_AT(a, 0x8A) + (S16_AT(a, 0x32) + S16_AT(a, 0x60));
        S16_AT(a, 0x36) = tomba->z;
        S16_AT(a, 0x56) = tomba->rotY;
        {
            u8 *c = g_Camera;
            S16_AT(c, 0xE) = S16_AT(a, 0x2E);
            S16_AT(c, 0x12) = S16_AT(a, 0x32) - 0xC8;
            S16_AT(c, 0x16) = S16_AT(a, 0x36);
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        /* his movement: 4 = pushing, otherwise walk or stand */
        if (tomba->moveSide == 4) {
            f_SetActorAnimationIfChanged(a, 4, 5);
            if (tomba->speed == 0) {
                break;
            }
            if (g_FrameCounter & 3) {
                break;
            }
        } else {
            if (tomba->speed == 0) {
                f_SetActorAnimationIfChanged(a, 0, 5);
                break;
            }
            f_SetActorAnimationIfChanged(a, 2, 5);
            /* a step sound and dust every 4 or 8 frames */
            if (tomba->speed >= 0x1800) {
                break;
            }
            if (g_FrameCounter & 7) {
                break;
            }
        }
        v.x = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x2C) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x2C)) / 2;
        v.y = S16_AT(a, 0x32) + S16_AT(a, 0x84);
        v.z = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x34) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x34)) / 2;
        f_SpawnTransientEffectAtFixedPosition(0x35, &v, -0x5A);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

static inline s32 Sub620(s32 m)
{
    return m - 0x620;
}
/* Updates the custom shadow shared by the miniature-Tomba avatar and Tiny Mouse NPC actors. It follows the
 * linked actor, derives ground height and visibility, and scales two shadow axes from the actor-to-ground
 * separation. */
void f_UpdateTinyMouseVillageLinkedShadow(Actor *actor)
{
    u8 *b = actor->linked;
    s16 v;

    switch (actor->state) {
    case 0:
        actor->timer = 0xC8;
        actor->state = 1;
        actor->rotX = 0;
        actor->timer2 = 0x8C;
        actor->unk0E = 0;
        break;
    case 1:
        if ((actor->active = b[1]) != 0) {
            POS_X(actor) = *(s32 *)(b + 0x2C);
            POS_Y(actor) = *(s32 *)(b + 0x30);
            POS_Z(actor) = *(s32 *)(b + 0x34);
            actor->velX = *(u16 *)(b + 0x2E);
            actor->velZ = *(u16 *)(b + 0x36);
            if (b[0xBF] == 0) {
                actor->velY = *(u16 *)(b + 0x32) + *(u16 *)(b + 0x84);
            } else {
                actor->velY = Sub620(*(u16 *)(b + 0x84)) - D_1F800240_u16;
            }
            actor->rotY = *(u16 *)(b + 0x56);
            actor->rotZ = 0;
            v = 0x80 - ((actor->velY - *(s16 *)(b + 0x32) + 0x50) >> 2);
            actor->unk4E = v;
            if (v < 0) {
                actor->unk4E = 0;
                actor->active = 0;
            } else if (v > 0x80) {
                actor->unk4E = 0x80;
            }
            v = 0x100 - ((actor->velY - *(s16 *)(b + 0x32) - 0x50) >> 2);
            actor->unk50 = v;
            if (v < 0) {
                actor->unk50 = 0;
                actor->active = 0;
            } else if (v > 0x100) {
                actor->unk50 = 0x100;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor();
        break;
    }
}

/* Allocates the pool-3 multipart avatar used by miniature Tomba in village/minigame subareas and links it to
 * the supplied player actor. */
u8 *f_SpawnTinyTombaVillageAvatarActor(Tomba *tomba)
{
    Actor *r = f_AllocateActor(tomba, 3, 3, 0x23);

    if (r != NULL) {
        r->callback = f_UpdateTinyTombaVillageAvatarActor;
    }
    return r;
}

void f_DoNothing_80112F70(void) {
}

void f_SpawnTinyTombaFootDust(u8 *a)
{
    s16 v[6];

    v[1] = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x2C) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x2C)) / 2;
    v[3] = *(s16 *)(a + 0x32) + *(s16 *)(a + 0x84);
    v[5] = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x34) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x34)) / 2;
    f_SpawnTransientEffectAtFixedPosition(0x35, v, -0x5A);
}

typedef struct { u8 pad[0x60]; s16 v[16]; } F71D;
typedef struct { u8 pad[0x54]; u16 f54; u16 f56; u16 f58; u16 f5A; } AP;
extern u8 g_ViewMatrix[];
extern void *g_FileTable_voidPtr;
extern s32 f_ProjectPointToScreen();
extern s32 atoi();
/* Projects and draws the temporary numeric Berry Nuts score popup attached to a collected nut. */
void f_DrawBerryNutsScorePopup(u8 *a)
{
    char buf[8];
    struct { u8 a, b; s16 h; } q;
    struct { s16 x, y, w, h; } r;
    s16 pos[4];
    void *g;
    s32 c;
    s16 i;
    s32 x, y;
    u8 *s;

    switch (a[5]) {
    case 0:
        a[5]++;
        for (i = 0; i < 0x10; i++) {
            ((F71D *)a)->v[i] = 0;
        }
        *(s16 *)(a + 0x5A) = -0x30;
        *(s16 *)(a + 0x82) = 8;
        *(s16 *)(a + 0x42) = 0;
        a[0x5E] = 0;
        a[0x5F] = *(s16 *)(a + 0xE) / 2;
        if (*(u16 *)(a + 0xE) & 1) {
            c = a[0x5F] << 3;
        } else {
            c = (a[0x5F] << 3) - 4;
        }
        a[0x5F] = c;
    case 1:
        a[0x5E]++;
        if (!(a[0x5E] & 1)) {
            ++*(s16 *)(a + 0x42);
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[4] = 3;
            break;
        }
        SetRotMatrix(g_ViewMatrix);
        SetTransMatrix(g_ViewMatrix);
        if (*(s16 *)(a + 0x5A) <= 0) {
            ((AP *)a)->f54 += (u16)D_1F80026C_s16;
            ((AP *)a)->f58 += (u16)D_1F800270_s16;
        } else {
            s32 n = *(s16 *)(a + 0x42);
            s32 dx = D_1F80026C_s16 / n;
            s32 dz = D_1F800270_s16 / n;
            ((AP *)a)->f54 += dx;
            ((AP *)a)->f58 += dz;
        }
        *(u16 *)(a + 0x56) += *(u16 *)(a + 0x5A);
        *(u16 *)(a + 0x5A) += 3;
        c = f_ProjectPointToScreen(a + 0x54, pos);
        x = (u16)pos[0] - a[0x5F];
        y = pos[1];
        q.b = c;
        q.a = 0;
        q.h = *(u16 *)(a + 0x5C);
        r.w = 0;
        r.h = 0;
        g = g_FileTable_voidPtr;
        i = 0;
        s = a + 0x44;
        for (; i < *(s16 *)(a + 0xE); i++) {
            if (i == 0) {
                f_AnimateHudPopupLabel(a, (s16)x, (s16)y);
            } else {
                f_AnimateHudPopupDigit(a, (s16)x, (s16)y, i);
            }
            r.x = *(u16 *)(a + 0x2E);
            r.y = *(u16 *)(a + 0x32);
            buf[0] = *s++;
            buf[1] = 0;
            f_DrawPackedUiQuadFrame(&r, D_80017334[(s16)(atoi(buf) + 0x69)], g, &q);
        }
        break;
    }
}

/* Owns the temporary Berry Nuts score-popup actor lifecycle and delegates its projected drawing. */
void f_UpdateBerryNutsScorePopupActor(Actor *actor)
{
    s32 s = actor->state;

    switch (s) {
    case 0:
        actor->state = 1;
        actor->timer = 0x20;
        break;
    case 1:
        f_DrawBerryNutsScorePopup(actor);
        actor->active = s;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateBerryNutsScorePopupActor();
/* Spawns a numeric score popup every ten Berry Nuts points and anchors it to the collection position. */
void f_SpawnBerryNutsScorePopup(u8 *p, s32 n)
{
    Actor *r;

    if (n % 10 == 0) {
        r = f_AllocateActor(0, 0, 3, 0x2A);
        if (r != NULL) {
            r->callback = f_UpdateBerryNutsScorePopupActor;
            r->spriteClut = 0x7C7E;
            r->unk0E = f_FormatIntegerText(n, (u8 *)&r->speed);
            r->rotX = *(s16 *)(p + 2);
            r->rotY = *(s16 *)(p + 6);
            r->rotZ = *(s16 *)(p + 0xA);
        }
    }
}

extern u8 g_TinyMouseNpcMode1DialogueScript[];
/* Runs NPC mode 1 dialogue selected from Berry Nuts Harvest and Annoying Mushroom event states. During
 * village cutscene state 2 it temporarily moves the NPC to a fixed arrival position, lowers it until state 3,
 * waits 60 ticks, then restores the original transform. */
void f_RunTinyMouseNpcMode1DialogueAndArrival(u8 *a)
{
    u8 *g;

    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x1B8] == 2) {
            a[5] = 1;
            a[6] = 0;
            break;
        }
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode1DialogueScript);
            if (g[0x8C] == 0xFF) {
                a[0x7A] = 0xB;
            } else if (g[0x8C] != 0 || g[0x8B] != 0) {
                a[0x7A] = 5;
            } else {
                a[0x7A] = 0;
            }
            a[0x70] = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            a[6] = 1;
            S16_AT(a, 0x60) = S16_AT(a, 0x2E);
            S16_AT(a, 0x62) = S16_AT(a, 0x36);
            S16_AT(a, 0x64) = S16_AT(a, 0x56);
            S16_AT(a, 0x2E) = 0x44A5;
            S16_AT(a, 0x36) = 0x1F49;
            S16_AT(a, 0x56) = 0x400;
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 0xA);
        case 1:
            S16_AT(a, 0x36) -= 0xA;
            if (D_800BFA28 >= 3) {
                S16_AT(a, 0x40) = 0x3C;
                a[6]++;
            }
            break;
        case 2:
            if (--S16_AT(a, 0x40) == -1) {
                a[5] = 0;
                a[6] = 0;
                S16_AT(a, 0x2E) = S16_AT(a, 0x60);
                S16_AT(a, 0x36) = S16_AT(a, 0x62);
                S16_AT(a, 0x56) = S16_AT(a, 0x64);
                f_StartActorSkeletalAnimation(a, D_8001B4DC, 5);
            }
            break;
        }
        break;
    }
}

extern u8 g_TinyMouseNpcMode2DialogueScript[];
static inline s32 inl_talk(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_8001B4DC, g_TinyMouseNpcMode2DialogueScript);
        g = (u8 *)&g_GameState;
        if (g[0x8C] == 0xFF) {
            actor->dialogue = 0xC;
        } else if (g[0x8C] != 0) {
            actor->dialogue = 8;
        } else if (g[0x8B] != 0) {
            actor->dialogue = 6;
        } else {
            actor->dialogue = 1;
        }
        actor->scriptStatus = 1;
        return 0;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}
/* Runs NPC mode 2 interaction dialogue selected from Berry Nuts Harvest and Annoying Mushroom states.
 * Initialization also spawns the linked mode-3 presentation prop; completed dialogue returns to contact-wait
 * state. */
void f_RunTinyMouseNpcMode2Dialogue(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        f_SpawnTinyMouseNpcLinkedPresentationProp(actor);
    case 1:
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        if (inl_talk(actor)) {
            actor->subState = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Actor-script callback that moves Tomba toward the Tiny Mouse NPC in 32 fixed steps while applying an arcing
 * vertical offset and facing the correct side. It snaps to the final interaction position, starts animation
 * 0xE7, and returns true on arrival. */
s32 f_MoveTombaToTinyMouseNpcForScript(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 ang;

    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        f_SetTombaAnimationIfChanged(tomba, 0x63, 0);
        S16_AT(a, 0x4A) = -0x3000;
        S16_AT(a, 0x40) = 0x22;
        S16_AT(a, 0x4E) = ((S16_AT(a, 0x2E) - tomba->x) << 8) / 32;
        {
            s32 y = S16_AT(a, 0x8A) - 0x64;
            S16_AT(a, 0x50) = ((S16_AT(a, 0x32) + y - tomba->y) << 8) / 32;
        }
        S16_AT(a, 0x52) = ((S16_AT(a, 0x36) - tomba->z) << 8) / 32;
        break;
    case 1:
        POS_X(tomba) += S16_AT(a, 0x4E) << 8;
        POS_Y(tomba) += S16_AT(a, 0x50) << 8;
        POS_Z(tomba) += S16_AT(a, 0x52) << 8;
        if (a[3] == 4) {
            tomba->rotY = f_StepWrappedAngleToward(0xC00, tomba->rotY, 0x40);
        } else {
            tomba->rotY = f_StepWrappedAngleToward(0, tomba->rotY, 0x40);
        }
        POS_Y(tomba) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += 0x300;
        if (S16_AT(a, 0x4A) > 0) {
            s32 y = S16_AT(a, 0x8A) - 0x64;
            if (tomba->y >= S16_AT(a, 0x32) + y) {
                S16_AT(a, 0x40) = 1;
            }
        }
        if (--S16_AT(a, 0x40) != 0) {
            return 0;
        }
        tomba->x = S16_AT(a, 0x2E);
        {
            s32 y = U16_AT(a, 0x8A) - 0x64;
            tomba->y = U16_AT(a, 0x32) + y;
        }
        tomba->z = S16_AT(a, 0x36);
        f_SetTombaAnimationIfChanged(tomba, 0xE7, 5);
        if (a[3] == 4) {
            tomba->rotY = 0xC00;
        } else {
            tomba->rotY = 0;
        }
        return 1;
    default:
        return 0;
    }
    return 0;
}

extern u8 g_TinyMouseNpcMode4DialogueScript[];
extern u8 g_TinyMouseNpcMode4SpecialSequenceScript[];
/* Runs NPC mode 4 ordinary dialogue selected from Tiny Mouse's Berry Nuts, Berry Nuts Harvest, and Annoying
 * Mushroom states. While Tiny Mouse's Berry Nuts is active with the village minigame latch set, it switches
 * to the special event sequence. */
void f_RunTinyMouseNpcMode4Dialogue(Actor *actor)
{
    u8 *g;


    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x8A] != 0xFF && g[0x1E2] != 0) {
            actor->subState = 1;
            actor->flags = 2;
            break;
        }
        switch (actor->step) {
        case 0:
            if (actor->hitAngle == 3) {
                actor->step = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            actor->step = 2;
            f_InitializeActorScript(actor, D_8001B4DC, g_TinyMouseNpcMode4DialogueScript);
            g = (u8 *)&g_GameState;
            if (g[0x8C] == 0xFF) {
                actor->dialogue = 0xD;
            } else if (g[0x8C] != 0) {
                actor->dialogue = 9;
            } else if (g[0x8B] != 0) {
                actor->dialogue = 7;
            } else {
                actor->dialogue = 3;
            }
            actor->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 1:
        switch (actor->step) {
        case 0:
            actor->step = 1;
            f_InitializeActorScript(actor, D_8001B4DC, g_TinyMouseNpcMode4SpecialSequenceScript);
            actor->scriptStatus = 1;
            break;
        case 1:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step++;
            }
            break;
        case 2:
            break;
        }
        break;
    }
}

extern u8 g_EventTinyMousesBerryNuts;
extern u8 *g_CurrentCooperativeWorker_s8Array;
extern u16 g_Tomba_health;
extern u16 D_1F800194;
/* Performs the staged interior transition into Berry Nuts, resets the score, preserves pre-travel HP, and
 * selects the initial placement mask from Tiny Mouse's Berry Nuts event state. */
s32 f_BeginBerryNutsMinigameTransition(u8 *a)
{
    u8 *g;
    u8 *p;

    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_EndScriptedInteractionAudio();
        g_ScriptedInteractionMode = 2;
        {
            u8 *g0 = g_SceneState;
            g0[0x10] = 1;
            if (g_EventTinyMousesBerryNuts != 0xFF) {
                *(s32 *)(g0 + 0x48) = 1;
            } else {
                *(s32 *)(g0 + 0x48) = 2;
            }
        }
        break;
    case 1:
        g = g_SceneState;
        if (g[0x10] != 0) {
            return 0;
        }
        a[7] = 2;
        g[7] = 2;
        break;
    case 2:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        a[7] = 3;
        {
        u8 *g2 = (u8 *)&g_GameState;
        *(s16 *)(g2 + 0x1B6) = 0;
        p = g_CurrentCooperativeWorker_s8Array;
        *(s16 *)(p + 0x4C) = 6;
        *(s16 *)(p + 0x4E) = 0;
        g2[0x153] = 0x80;
        g2[1] = 4;
        g2[0x10] = 1;
        D_1F800194 = g_Tomba_health;
        return 1;
        }
    }
    return 0;
}

/* Owns the Berry Nuts countdown, success threshold, result state, retry prompt, pause routing, restart, and
 * exit behavior. */
s32 f_UpdateBerryNutsMinigameController(u8 *a)
{
    u8 *g;
    u8 *gs, *gs2, *gs3;
    s32 v;
    u32 t, n;
    s32 q;
    s32 r;

    switch (a[7]) {
    case 0: /* the start: "ready" and the hint of the buttons */
        if (D_800BF85C == 1) {
            PTR_AT(a, 0x14) = (u8 *)f_SpawnMovementHintActor(0x36, 3);
            if (PTR_AT(a, 0x14) != 0) {
                a[7]++;
            }
            PTR_AT(a, 0x10) = (u8 *)f_SpawnBerryNutsResultPresentationActor(a, 2);
        }
        break;
    case 1: /* "go" */
        if (D_800BF85C == 2) {
            S16_AT(a, 0x40) = 0x1E;
            a[7]++;
            if (PTR_AT(a, 0x14) != 0) {
                PTR_AT(a, 0x14)[4] = 3;
            }
            if (PTR_AT(a, 0x10) != 0) {
                PTR_AT(a, 0x10)[4] = 3;
            }
            PTR_AT(a, 0x10) = (u8 *)f_SpawnBerryNutsResultPresentationActor(a, 3);
            g_ScriptedInteractionMode = 0;
        }
        break;
    case 2: /* take the letters away */
        if (--S16_AT(a, 0x40) == -1) {
            a[7]++;
            if (PTR_AT(a, 0x10) != 0) {
                PTR_AT(a, 0x10)[4] = 3;
            }
        }
    case 3: /* playing: s3_54 = how it ended, s3_50 = the time left */
        g = g_SceneState;
        /* won, 0x80 = time over with the event already done, 0x10 = time over */
        if (S32_AT(g, 0x54) == 0xFF) {
            g_MinigameMenu = 1;
            f_SpawnBerryNutsResultPresentationActor(a, 0);
            S16_AT(a, 0x40) = 0x78;
            a[7]++;
            g_ScriptedInteractionMode = 2;
        } else if (S32_AT(g, 0x54) == 0x80) {
            g_MinigameMenu = 3;
            f_SpawnBerryNutsResultPresentationActor(a, 4);
            S16_AT(a, 0x40) = 0x78;
            a[7]++;
            g_ScriptedInteractionMode = 2;
        } else if (S32_AT(g, 0x54) == 0x10) {
            g_MinigameMenu = 2;
            f_SpawnBerryNutsResultPresentationActor(a, 1);
            S16_AT(a, 0x40) = 0x5A;
            a[7]++;
            g_ScriptedInteractionMode = 2;
        } else {
            /* count the time */
            t = S32_AT(g, 0x50);
            if (t == 0) {
                if (g_EventTinyMousesBerryNuts != 0xFF) {
                    S32_AT(g, 0x54) = 0x10;
                } else {
                    S32_AT(g, 0x54) = 0x80;
                }
            } else if (g_ScriptedInteractionMode == 0) {
                n = t - 1;
                S32_AT(g, 0x50) = n;
                /* the last seconds: a sound each one */
                if (n < 0x97) {
                    q = n / 30;
                    if (n % 30 == 0) {
                        if (q != 0 && q < 6) {
                            f_PlaySoundEffect(0x83, 0, 0);
                        }
                    }
                }
                gs = (u8 *)&g_GameState;
                /* for the event 100 is enough */
                if (gs[0x8A] != 0xFF && U16_AT(gs, 0x1B6) >= 100) {
                    D_800BF85C = 0xFF;
                }
            }
        }
        break;
    case 4: /* show the result, then go back, or ask whether to play again */
        if (--S16_AT(a, 0x40) == -1) {
            gs3 = (u8 *)&g_GameState;
            if (gs3[0x153] == 1 || (gs3[0x153] == 3 && gs3[0x8C] != 0xFF)) {
                a[7]++;
            } else {
                a[7] = 7;
                g_SceneState[0] = 0;
                g_SceneState[7] = 2;
                S16_AT(a, 0x40) = 0x1C;
            }
        }
        break;
    case 5:
        a[7]++;
        goto do_exit;
    case 7: /* the question */
        if (--S16_AT(a, 0x40) == -1) {
            a[7]++;
            g_SceneState[7] |= 0x80;
        }
        break;
    case 8:
        r = f_UpdateBerryNutsRetryMenu();
        if (r != 0) {
            a[7]++;
            /* yes: from the beginning */
            if (r == 1) {
                f_RestartBerryNutsMinigame();
                gs2 = (u8 *)&g_GameState;
                gs2[0x153] = 0x80;
                U16_AT(gs2, 0x1B6) = 0;
            } else {
                /* no */
            do_exit:
                return ((s32 (*)())f_ExitBerryNutsMinigame)();
            }
        }
        break;
    case 6:
    case 9:
        break;
    }
}

extern u8 g_BerryNutsHostIntroAndEventTransitionScript[];
extern u8 g_BerryNutsHostNoSpoonDialogueScript[];
extern u8 D_8011D190[];
extern u8 D_800BFB07;
/* Runs the host's pre-game actor scripts and branches on Spoon ownership. The no-Spoon path uses its own
 * dialogue tail; owning the Spoon enters the shared handoff/minigame script and advances the host to the next
 * interaction phase. */
void f_RunBerryNutsHostPreGameDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostIntroAndEventTransitionScript);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFB07 == 0) {
                actor->step++;
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostNoSpoonDialogueScript);
                actor->scriptStatus = 1;
            } else {
                actor->subState = 4;
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, D_8011D190);
                actor->scriptStatus = 1;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 4;
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 g_BerryNutsHostInteractionWithoutSpoonScript[];
extern u8 g_BerryNutsHostInteractionWithSpoonScript[];
/* Runs the host interaction that tests Spoon ownership. It chooses the no-Spoon or Spoon script, can chain
 * into the shared Spoon handoff sequence if ownership changes while the first script is active, then advances
 * the host to post-handoff phase 5. */
void f_RunBerryNutsHostSpoonHandoffDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            if (D_800BFB07 == 0) {
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostInteractionWithoutSpoonScript);
            } else {
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostInteractionWithSpoonScript);
            }
            actor->scriptStatus = 1;
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFB07 != 0) {
                f_InitializeActorScript(actor, D_8001B4DC, D_8011D190);
                actor->scriptStatus = 1;
                actor->step++;
            } else {
                actor->step = 0;
                f_EndScriptedInteractionAudio();
            }
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 5;
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_8011CDC0[];
extern u8 D_8011D0F0[];
extern u8 g_BerryNutsHostFirstVisitSequenceScript[];
extern u8 g_BerryNutsHostReturnSequenceScript[];
extern u8 g_BerryNutsHostPostHarvestDialogueScript[];
extern u8 g_BerryNutsHostHighScoreDialogueScript[];
extern u8 g_BerryNutsHostIncompleteEventDialogueScript[];
extern u8 g_BerryNutsHostCompletedEventDialogueScript[];
/* Routes the Berry Nuts host's dialogue phases, Spoon-dependent branches, minigame controller, and scripted
 * interaction audio. */
void f_UpdateBerryNutsHostDialogue(Actor *actor)
{
    switch (actor->subState) {
        case 0: /* the first talk */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, D_8011CDC0);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState = 1;
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 1: /* speak to him again: he offers the minigame */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                /* the first time, and later */
                if (D_800BFA28 == 0) {
                    f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostFirstVisitSequenceScript);
                } else {
                    f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostReturnSequenceScript);
                }
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                break;
            }
            break;
        case 2: /* before the game */
            f_RunBerryNutsHostPreGameDialogue(actor);
            break;
        case 3: /* the game was left */
            switch (actor->step) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, D_8011D0F0);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState = 1;
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 4: /* the spoon */
            f_RunBerryNutsHostSpoonHandoffDialogue(actor);
            break;
        case 5: /* the talk of every day, after the harvest */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostPostHarvestDialogueScript);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                break;
            }
            break;
        case 6: /* after a game with 200 points or more */
            switch (actor->step) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostHighScoreDialogueScript);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState = 5;
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 7: /* after a game with fewer points */
            switch (actor->step) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostIncompleteEventDialogueScript);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState = 5;
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 8: /* after a game when the event is already done */
            switch (actor->step) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, g_BerryNutsHostCompletedEventDialogueScript);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState = 5;
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 99: /* the minigame is being played */
            f_UpdateBerryNutsMinigameController(actor);
            actor->active = 0;
            break;
    }
}

extern u8 g_TinyMouseNpcMode6DialogueScript[];
extern u8 g_TinyMouseNpcMode6SpecialSequenceScript[];
/* Runs NPC mode 6 dialogue selected from Berry Nuts Harvest state. When Tiny Mouse's Berry Nuts is complete
 * and the village minigame latch is set, it switches to the mode-6 special sequence instead of ordinary
 * dialogue. */
void f_RunTinyMouseNpcMode6Dialogue(Actor *actor)
{
    u8 *g;
    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x8A] == 0xFF && g[0x1E2] != 0) {
            actor->subState = 1;
            actor->flags = 2;
            break;
        }
        switch (actor->step) {
        case 0:
            if (actor->hitAngle == 3) {
                actor->step = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            actor->step = 2;
            f_InitializeActorScript(actor, D_8001B4DC, g_TinyMouseNpcMode6DialogueScript);
            g = (u8 *)&g_GameState;
            if (g[0x8C] == 0xFF) {
                actor->dialogue = 0xE;
            } else if (g[0x8C] != 0) {
                actor->dialogue = 0xA;
            } else if (g[0x8B] != 0) {
                actor->dialogue = 4;
            } else {
                actor->dialogue = 4;
            }
            actor->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 1:
        switch (actor->step) {
        case 0:
            actor->step = 1;
            f_InitializeActorScript(actor, D_8001B4DC, g_TinyMouseNpcMode6SpecialSequenceScript);
            actor->scriptStatus = 1;
            break;
        case 1:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step++;
            }
            break;
        case 2:
            break;
        }
        break;
    }
}

extern u8 D_8011CBB4[];
extern u8 g_TinyMouseNpcMode3DialogueScript[];
void f_UpdateTinyMouseVillageLinkedShadow();
/* Main Tiny Mouse Village NPC lifecycle. Selects dialogue and animation by actor mode, event state, minigame
 * result, and Berry Nuts top-score threshold. */
void f_UpdateTinyMouseVillageNpcActor(Actor *actor)
{
    s8 **g;
    u8 *p;
    u8 *s;
    u8 v;
    u8 k;

    switch (actor->state) {
    case 0: /* set up; the shadow is another actor */
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, g[0x12], D_8011CBB4) != 0) {
            break;
        }
        *(s8 **)((u8 *)&actor->resource) = g[0x13];
        actor->flags = 9;
        actor->radius = 0xB4;
        actor->width = 0x168;
        actor->heightOffset = 0x50;
        actor->height = 0x90;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
        p = f_SpawnLinkedActorShadow(actor);
        if (p != NULL) {
            *(void **)(p + 0x1C) = f_UpdateTinyMouseVillageLinkedShadow;
        }
        /* kinds 1 to 4 and 6 are not there during the minigame, 5 = the one who has it */
        switch (actor->subtype) {
        case 1:
            if (g_MinigameMenu & 0x80) {
                actor->state = 3;
                break;
            }
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 5);
            break;
        case 2:
            if (g_MinigameMenu & 0x80) {
                actor->state = 3;
                break;
            }
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 9);
            break;
        case 3:
            if (g_MinigameMenu & 0x80) {
                actor->state = 3;
                break;
            }
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 8);
            f_SetActorPartModel(actor->parts[7], 0x12, 0x15);
            break;
        case 4:
            if (g_MinigameMenu & 0x80) {
                actor->state = 3;
                break;
            }
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 3);
            break;
        case 5: /* what the host says depends on how the player comes in */
            s = (u8 *)&g_GameState;
            v = s[0x153];
            /* 0x80: the minigame starts, 0x708 = its time */
            if (v & 0x80) {
                D_800BF858 = 0x708;
                actor->subState = 0x63;
            } else {
                s[0x1E2] = 0;
                /* not from the minigame: from the events */
                if (v == 0) {
                    if (s[0x8C] != 0) {
                        actor->subState = 5;
                    } else if (s[0x8B] != 0) {
                        actor->subState = 4;
                    } else if (s[0x8A] != 0) {
                        actor->subState = 1;
                    } else {
                        actor->subState = 0;
                    }
                } else if (v == 1 || v == 3) {
                    /* from the minigame, with a result */
                    k = s[0x8C];
                    if (k == 0xFF) {
                        actor->subState = 8;
                    } else if (k != 0) {
                        /* 200 points or more, or fewer */
                        if (*(u16 *)(s + 0x1B4) >= 0xC8) {
                            actor->subState = 6;
                        } else {
                            actor->subState = 7;
                        }
                    } else {
                        actor->subState = 2;
                    }
                } else {
                    /* from the minigame without finishing it */
                    k = s[0x8C];
                    if (k == 0xFF) {
                        actor->subState = 8;
                    } else if (k != 0) {
                        if (*(u16 *)(s + 0x1B4) >= 0xC8) {
                            actor->subState = 6;
                        } else {
                            actor->subState = 7;
                        }
                    } else {
                        actor->subState = 3;
                    }
                }
                g_MinigameMenu = 0;
            }
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 0);
            actor->rotY = 0x600;
            break;
        case 6:
            if (g_MinigameMenu & 0x80) {
                actor->state = 3;
                break;
            }
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 5);
            break;
        }
        break;
    case 1: /* each one's talk */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subtype) {
        case 1:
            f_RunTinyMouseNpcMode1DialogueAndArrival(actor);
            break;
        case 2:
            f_RunTinyMouseNpcMode2Dialogue(actor);
            break;
        case 3: /* kind 3: always the same */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_8001B4DC, g_TinyMouseNpcMode3DialogueScript);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 4:
            f_RunTinyMouseNpcMode4Dialogue(actor);
            break;
        case 5:
            f_UpdateBerryNutsHostDialogue(actor);
            /* the sounds of two of his movements */
            if (actor->unk0E == 1) {
                s16 m = S16_AT(actor->sequence, 2);
                if (m == 1) {
                    f_PlaySoundEffect(0x10, -3, 0);
                } else if (m == 2) {
                    f_PlaySoundEffect(0x81, 6, 0);
                }
            }
            break;
        case 6:
            f_RunTinyMouseNpcMode6Dialogue(actor);
            break;
        }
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

s32 f_CarryTombaWithNpcScriptStep(u8 *a)
{
    Tomba *tomba;

    if (a[3] == 4) {
        *(s16 *)(a + 0x36) += 0xC;
    } else {
        *(s16 *)(a + 0x2E) += 0xC;
    }
    tomba = g_Tomba;
    tomba->x = *(s16 *)(a + 0x2E);
    tomba->y = *(s16 *)(a + 0x32) + (s16)(*(s16 *)(a + 0x8A) - 100);
    tomba->z = *(s16 *)(a + 0x36);
    return 0;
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
extern s16 g_TombaX;
extern s16 g_TombaY;
extern s16 g_TombaZ;
#define F_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define F_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(*(r0)))
#define F_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define F_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
#define FOG_4F1C(c, X, Y, Z) \
    { \
    u32 *q = (c); s32 x = (X); s32 y = (Y); s32 z = (Z); \
 \
    s32 s = g_ScratchVectorA[1]; \
    s32 co; \
    register s32 p1 __asm__("$9"); s32 p2; \
    s32 dx, a, b, d, t; \
    dx = x - g_TombaX; \
    z -= g_TombaZ; \
    co = g_ScratchVectorA[0]; \
    { register s32 m __asm__("$9"); m = dx * s; a = m + z * co; } \
    a >>= 12; \
    b = -dx * co + z * s; \
    b >>= 12; \
    a <<= 1; \
    b <<= 1; \
    if (b < 0) { \
        b <<= 1; \
    } \
    p1 = a * s; \
    p2 = b * co; \
    __asm__ volatile(""); \
    dx = p1 - p2; \
    dx >>= 12; \
    z = a * co + b * s; \
    z >>= 12; \
    if (dx < 0) { \
        dx = -dx; \
    } \
    if (z < 0) { \
        z = -z; \
    } \
    if (dx < z) { \
        dx ^= z; \
        z ^= dx; \
        dx ^= z; \
    } \
    t = z + (z >> 1); \
    d = dx - (dx >> 5) - (dx >> 7) + (t >> 2) + (t >> 6); \
    d -= d >> 2; \
    d += abs(y - g_TombaY - 0x100); \
    if (d < 0) { \
        d = 0; \
    } \
    F_lddp(d); \
    F_ldrgb(c); \
    F_dpcs(); \
    F_strgb2(q); \
    }
u32 *f_DrawOverlayGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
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
                    *otz = e >> 2;
                    if ((u32)(*otz + 0x18F) < 0x1B7) {
                        *otz = 0x28;
                    }
                    do { e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    } } while (0);
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        FOG_4F1C(&p->rgb0, ((s16 *)f)[0x8], ((s16 *)f)[0x9], ((s16 *)f)[0xA]);
                        FOG_4F1C(&p->rgb1, ((s16 *)f)[0xC], ((s16 *)f)[0xD], ((s16 *)f)[0xB]);
                        FOG_4F1C(&p->rgb2, ((s16 *)f)[0xE], ((s16 *)f)[0xF], ((s16 *)f)[0x10]);
                        __asm__("" : : "r"(ot));
                        o = ot + *otz;
                        p->tag = *o | 0x09000000;
                        *o = (u32)p;
                        __asm__ volatile("" : : "r"(p));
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
#define FOG_562C(c, X, Y, Z) \
    { \
    u32 *q = (c); s32 x = (X); s32 y = (Y); s32 z = (Z); \
 \
    s32 s = g_ScratchVectorA[1]; \
    s32 co; \
    register s32 p1 __asm__("$9"); s32 p2; \
    s32 dx, a, b, d, t; \
    dx = x - g_TombaX; \
    z -= g_TombaZ; \
    co = g_ScratchVectorA[0]; \
    { register s32 m __asm__("$9"); m = dx * s; a = m + z * co; } \
    a >>= 12; \
    b = -dx * co + z * s; \
    b >>= 12; \
    a <<= 1; \
    b <<= 1; \
    if (b < 0) { \
        b <<= 1; \
    } \
    p1 = a * s; \
    p2 = b * co; \
    __asm__ volatile(""); \
    dx = p1 - p2; \
    dx >>= 12; \
    z = a * co + b * s; \
    z >>= 12; \
    if (dx < 0) { \
        dx = -dx; \
    } \
    if (z < 0) { \
        z = -z; \
    } \
    if (dx < z) { \
        dx ^= z; \
        z ^= dx; \
        dx ^= z; \
    } \
    t = z + (z >> 1); \
    d = dx - (dx >> 5) - (dx >> 7) + (t >> 2) + (t >> 6); \
    d -= d >> 2; \
    d += abs(y - g_TombaY - 0x100); \
    if (d < 0) { \
        d = 0; \
    } \
    F_lddp(d); \
    F_ldrgb(c); \
    F_dpcs(); \
    F_strgb2(q); \
    }
u32 *f_DrawOverlayGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    s32 b, a, v, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3p(f);
        c = f[0];
        p->rgb0 = c & 0xFFF0F0F0;
        T2_rtpt();
        c <<= 4;
        c &= 0xF0F0F0;
        p->rgb1 = c;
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
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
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
                        *otz = b >> 2;
                        if ((u32)(*otz + 0x18F) < 0x1B7) {
                            *otz = 0x28;
                        }
do {                         e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        } } while (0);
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            FOG_562C(&p->rgb0, ((s16 *)f)[0xA], ((s16 *)f)[0xB], ((s16 *)f)[0xC]);
                            FOG_562C(&p->rgb1, ((s16 *)f)[0xE], ((s16 *)f)[0xF], ((s16 *)f)[0xD]);
                            FOG_562C(&p->rgb2, ((s16 *)f)[0x10], ((s16 *)f)[0x11], ((s16 *)f)[0x12]);
                            FOG_562C(&p->rgb3, ((s16 *)f)[0x14], ((s16 *)f)[0x15], ((s16 *)f)[0x13]);
                            o = ot + *otz;
                            p->tag = *o | 0x0C000000;
                            *o = (u32)p;
                            __asm__ volatile("");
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

typedef struct { u8 pad[0x56]; s16 h56; } G7E80;
typedef struct { u8 pad[0x3C]; s32 t[3]; } CamD0;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern G7E80 g_Tomba_G7E80;
extern s32 g_RenderOrderingTables;
/* Draws the mesh cells of this area that the camera sees. */
void f_DrawAreaEnvironment(u8 *a)
{
    u8 *rs_cb = a;
    struct { s16 m[3][3]; s32 t[3]; } m;
    u16 *p;
    u16 *end;
    u8 *c;
    s32 ot;
    u32 w;
    u32 *e;

    if (rs_cb[6] == 0) {
        return;
    }
    gte_ldfcdir(0, 0, 0);
    g_ScratchVectorA[0] = -rcos(g_Tomba_G7E80.h56);
    g_ScratchVectorA[1] = -rsin(g_Tomba_G7E80.h56);
    p = (u16 *)(rs_cb + 0x10);
    c = g_ViewMatrix;
    end = (u16 *)(rs_cb + (rs_cb[6] * 2 + 0x10));
    ot = g_RenderOrderingTables;
    rs_cb = *(u8 **)(rs_cb + 0xC);
    f_CopyMatrixRotation(c, &m);
    do {
        c -= 0x28;
    } while (0);
    m.t[0] = *(s32 *)(c + 0x3C);
    {
        s32 y = *(s32 *)(c + 0x40) - D_1F800240;
        s32 z = *(s32 *)(c + 0x44);
        m.t[1] = y;
        m.t[2] = z;
    }
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    for (; p < end; p++) {
        s32 r;
        a = rs_cb;
        e = (u32 *)(a + *p * 4);
        w = *e++;
        r = f_DrawOverlayGt3Batch(e, ot, w & 0xFF);
        w >>= 16;
        f_DrawOverlayGt4Batch(r, ot, w & 0xFF);
    }
}

#define Q_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define Q_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define Q_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define Q_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
void f_FadeColorByDistanceToTomba(s32 x, s32 y, s32 z, u32 *c)
{
    Tomba *tomba = g_Tomba;
    s32 co = -rcos(tomba->rotY);
    s32 s = -rsin(tomba->rotY);
    s32 a, b, d, t;
    s32 p1, p2;
    x -= g_TombaX;
    z -= g_TombaZ;
    a = x * s + z * co;
    a >>= 12;
    b = -x * co + z * s;
    b >>= 12;
    a <<= 1;
    b <<= 1;
    if (b < 0) {
        b <<= 1;
    }
    p1 = a * s;
    p2 = b * co;
    __asm__ volatile("");
    x = p1 - p2;
    x >>= 12;
    z = a * co + b * s;
    z >>= 12;
    if (x < 0) {
        x = -x;
    }
    if (z < 0) {
        z = -z;
    }
    if (x < z) {
        x ^= z;
        z ^= x;
        x ^= z;
    }
    t = z + (z >> 1);
    d = x - (x >> 5) - (x >> 7) + (t >> 2) + (t >> 6);
    d -= d >> 2;
    d += abs(y - g_TombaY - 0x100);
    if (d < 0) {
        d = 0;
    }
    Q_lddp(d);
    Q_ldrgb(*c);
    Q_dpcs();
    Q_strgb2(c);
}

void f_DarkenColorByVillageDistance(s32 x, s32 y, s32 z, u32 *c)
{
    s16 *m = g_ScratchVectorA;
    s32 s = m[1];
    s32 co;
    s32 q; s32 dx, dz, a, b, d, dy, t;
    dx = x - g_TombaX;
    z -= g_TombaZ;
    co = m[0];
    a = dx * s + z * co;
    a >>= 12;
    b = -dx * co + z * s;
    b >>= 12;
    a <<= 1;
    b <<= 1;
    if (b < 0) {
        b <<= 1;
    }
    z = a * s;
    q = b * co;
    __asm__ volatile("");
    dx = z - q;
    dx >>= 12;
    z = a * co + b * s;
    z >>= 12;
    if (dx < 0) {
        dx = -dx;
    }
    if (z < 0) {
        z = -z;
    }
    if (dx < z) {
        dx ^= z;
        z ^= dx;
        dx ^= z;
    }
    t = z + (z >> 1);
    d = dx - (dx >> 5) - (dx >> 7) + (t >> 2) + (t >> 6);
    d -= d >> 2;
    d += abs(y - g_TombaY - 0x100);
    if (d < 0) {
        d = 0;
    }
    Q_lddp(d);
    Q_ldrgb(*c);
    Q_dpcs();
    Q_strgb2(c);
}

#define K_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define K_ldrgb(r0) __asm__ volatile("lw $24, %0;" "nop;" "mtc2 $24, $6" : : "m"(*(r0)) : "$24")
#define K_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define K_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
static inline void K_depth(u32 *c, s32 *z)
{
    K_lddp(*z * 2);
    K_ldrgb(c);
    K_dpcs();
    K_strgb2(c);
}
u32 *f_DrawOverlayGt3Batch_801163E0(u32 *f, u32 *ot, s32 n)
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
                        K_depth(&p->rgb0, otz);
                        K_depth(&p->rgb1, otz);
                        K_depth(&p->rgb2, otz);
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

static inline void K_depth_4647(s32 z, u32 *c)
{
    K_lddp(z * 2);
    K_ldrgb(c);
    K_dpcs();
    K_strgb2(c);
}
/* As f_DrawPackedColorGt4Batch of the other areas, but each corner gets darker with the depth. */
u32 *f_DrawOverlayGt4Batch_80116708(u32 *f, u32 *ot, s32 n)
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
                                K_depth_4647(*otz, &p->rgb0);
                                K_depth_4647(*otz, &p->rgb1);
                                K_depth_4647(*otz, &p->rgb2);
                                K_depth_4647(*otz, &p->rgb3);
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

#define AREA_gte_lddp(r0) __asm__ volatile("mtc2	%0, $8" : : "r"(r0))
#define AREA_gte_ldrgb_r(r0) __asm__ volatile("mtc2	%0, $6" : : "r"(r0))
#define AREA_gte_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define AREA_gte_strgb(r0) __asm__ volatile("swc2	$22, 0( %0 )" : : "r"(r0) : "memory")
void f_ApplyDepthCueToColor(s32 d, u32 *p) {
    AREA_gte_lddp(d * 2);
    AREA_gte_ldrgb_r(*p);
    AREA_gte_dpcs();
    AREA_gte_strgb(p);
}

/* Draws a model with the drawing routines of this area. */
void f_DrawAreaModelBatches(u32 *a, s32 b)
{
    u8 pad[0x20];
    u32 w;
    u32 *q;

    if (g_AreaSection < 4) {
        f_DrawModelPrimitiveBatches();
    } else {
        q = a;
        a += 4;
        gte_ldfcdir(0, 0, 0);
        w = *q;
        f_DrawOverlayGt4Batch_80116708(f_DrawOverlayGt3Batch_801163E0(a, b, w & 0xFFFF), b, w >> 16);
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
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    s32 ang, r, dx, dz;
    u16 t;

    if (g_AreaSection < 4) {
        a[6] = 0;
        return;
    }
    c = &g_Camera_T2CamD0;
    t = c->ry;
    D_800A3F90 = 0x2800;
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
    f_CollectMeshCellsInTriangle(a, &v0, &v1, &v2);
}

typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_e610(u8 *a, s32 y, s32 l, s32 r) {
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
            if (*p != -1) {
                u8 n = a[6];
                if (n < 0xFE) {
                    a[6] = n + 1;
                    ((GridCellList *)a)->cells[n] = *p;
                }
            }
            off = S16_AT(a, 0xA);
            x++;
        }
    }
}
/* Lists the mesh cells inside a triangle, row by row (used for the area the camera sees). */
void f_CollectMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
        for (y = y0; y < y1; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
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

typedef struct { u16 a, b; } Range;
extern Range D_8011D888[];
extern Range D_8011D8A0[];
extern Range D_8011D8EC[];
extern Range D_8011D908[];
extern Range D_8011D94C[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8011D888;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_8011D8A0;
        n = 0x13;
        base = 0;
        break;
    case 2:
        t = D_8011D8EC;
        n = 0x14;
        base = 0;
        break;
    case 3:
        t = D_8011D908;
        n = 0xA;
        base = 0;
        break;
    case 4:
        t = D_8011D94C;
        n = 0x11;
        base = 0;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_8011D5D0;
extern M2C_UNK D_8011D774;
void f_OpenAreaSequencedMusic(void) {
    f_OpenSequencedMusicSlot(0xC, &D_8011D5D0, 0x10, g_ResidentMusicVabId);
    f_OpenSequencedMusicSlot(0xB, &D_8011D774, 0x10, g_ResidentMusicVabId);
}

/* Pushes the point across the triangle edge that it crossed least. */
void f_PushPointAcrossTriangleEdge(u8 *a, s32 *b) {
    s32 i;
    s32 j;
    s32 m;
    s32 d;
    s32 *v;
    u8 *p;

    /* which edges were crossed, one bit each; D_8013FF48 = by how much (negative) */
    switch (*(s32 *)(a + 4) & 0xF) {
    case 1:
        i = 0;
        break;
    case 2:
        i = 1;
        break;
    case 4:
        i = 2;
        break;
    case 8:
        i = 3;
        break;
    case 3: /* two of them */
        i = D_8011FC18[1] > D_8011FC18[0];
        break;
    case 5:
        i = (D_8011FC18[2] > D_8011FC18[0]) * 2;
        break;
    case 9:
        i = 0;
        if (D_8011FC18[3] > D_8011FC18[0]) {
            i = 3;
        }
        break;
    case 6:
        i = 1;
        if (D_8011FC18[2] > D_8011FC18[1]) {
            i = 2;
        }
        break;
    case 10:
        i = 1;
        if (D_8011FC18[3] > D_8011FC18[1]) {
            i = 3;
        }
        break;
    case 12:
        i = 2;
        if (D_8011FC18[3] > D_8011FC18[2]) {
            i = 3;
        }
        break;
    case 11: /* three */
        if (D_8011FC18[3] > D_8011FC18[0]) {
            i = 1;
            if (D_8011FC18[3] > D_8011FC18[1]) {
                i = 3;
            }
        } else {
            i = D_8011FC18[1] > D_8011FC18[0];
        }
        break;
    case 13:
        if (D_8011FC18[3] > D_8011FC18[0]) {
            i = 2;
            if (D_8011FC18[3] > D_8011FC18[2]) {
                i = 3;
            }
        } else {
            i = (D_8011FC18[2] > D_8011FC18[0]) * 2;
        }
        break;
    case 14:
        if (D_8011FC18[3] > D_8011FC18[1]) {
            i = 2;
            if (D_8011FC18[3] > D_8011FC18[2]) {
                i = 3;
            }
        } else {
            i = 1;
            if (D_8011FC18[2] > D_8011FC18[1]) {
                i = 2;
            }
        }
        break;
    case 7:
        if (D_8011FC18[2] > D_8011FC18[0]) {
            i = 1;
            if (D_8011FC18[2] > D_8011FC18[1]) {
                i = 2;
            }
        } else {
            i = D_8011FC18[1] > D_8011FC18[0];
        }
        break;
    case 15: /* all four */
    default:
        m = D_8011FC18[0];
        i = 0;
        for (j = 1; j < 4; j++) {
            v = &D_8011FC18[j];
            /* Push it out by that much along the normal of the edge. */
            if (m < *v) {
                i = j;
                m = *v;
            }
        }
        break;
    }
    m = D_8011FC18[i];
    p = a + i * 4;
    d = *(s16 *)(p + 0x20) * m;
    j = *(s16 *)(p + 0x22) * m;
    b[0] -= d;
    b[2] -= j;
}

typedef struct {
    u8 pad0[4];
    s32 flags;
    s16 a, b, c, d;
    s16 e[4][2];
    s16 n[4][2];
    u8 pad30[0];
} ColTri;
typedef struct {
    s32 x, y, z;
} V3_9da5;
typedef struct {
    u16 *list;
    u16 *grid;
    ColTri *tris;
} ColTable;
extern ColTable D_8011FBF4;
extern ColTable D_8011FC00;
extern s32 D_8011FC28[];
extern u8 g_InsideWeaponlessInterior;
extern s32 D_1F8001C8[];
extern u16 g_GroundFlags;
s32 f_ProbeSceneWallTriangles(s32 *pos, s16 *off)
{
    s32 best = 0;
    s32 ret = best;
    s32 iter = 2;
    s32 n = best;
    s32 *v = D_1F8001C8;
    ColTable *t;
    ColTri *found[4];
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u16 *q;
    u16 *p;
    u16 k;
    u16 cell;
    s32 m;
    s32 i, j, inside, d, y, x, z;
    s32 *e;
    s16 *pl;
    s32 w;

    if (g_InsideWeaponlessInterior == 0) {
        t = &D_8011FBF4;
    } else {
        t = &D_8011FC00;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3_9da5 *)v)->x = pos[0] + (off[0] << 16);
    v[1] = pos[1] + (off[1] << 16);
    v[2] = pos[2] + (off[2] << 16);
    /* Two times: pushing out of one wall can put it into another. */
    while (iter-- > 0) {
        hit = NULL;
        x = ((s16 *)v)[1];
        z = ((s16 *)v)[5];
        x /= 512;
        z /= 512;
        cell = grid[(z << 6) + x];
        /* the walls of this square of the grid, 512 units */
        if (cell == 0xFFFF) {
            return 0;
        }
        if (list[cell] != 0xFFFF) {
            m = cell;
            do {
                k = list[m];
                tri = &tris[k];
                if (tri->flags & 0x8000) {
                    /* not the same one twice */
                    for (i = 0; i < n; i++) {
                        if (tri == found[i]) {
                            break;
                        }
                    }
                    if (i == n) {
                        j = 0;
                        inside = 0;
                        /* inside its four sides */
                        for (; j < 4; j++) {
                            d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] +
                                (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                            D_8011FC28[j] = d;
                            if (d > 0) {
                                goto out;
                            }
                        }
                        inside = 1;
                    out:
                        /* y = the height of the wall there; the highest one that touches wins */
                        if (inside) {
                            s32 c1, c2, c3;

                            pl = &tri->a;
                            w = pl[3] << 12;
                y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                            c1 = y <= best;
                            c2 = y >= ((s16 *)v)[3];
                            c3 = y <= ((s16 *)v)[3] + 0x80;
                            if (c1 && c2 && c3) {
                                hit = tri;
                                best = y;
                                D_8011FC18[0] = D_8011FC28[0];
                                D_8011FC18[1] = D_8011FC28[1];
                                D_8011FC18[2] = D_8011FC28[2];
                                D_8011FC18[3] = D_8011FC28[3];
                            }
                        }
                    }
                }
            } while (list[++m] != 0xFFFF);
        }
        /* push out along the side that is nearest */
        if (hit == NULL) {
            break;
        }
        f_PushPointAcrossTriangleEdge(hit, v);
        ret = 1;
        found[n++] = hit;
    }
    pos[0] = v[0] - (off[0] << 16);
    pos[2] = v[2] - (off[2] << 16);
    return ret;
}

/* Finds the highest mesh triangle under a point: g_GroundHeight, g_GroundFlags. Returns 1 if there is one. */
s32 f_FindMeshGroundHeight(s32 *pos, s16 *off, s16 flag)
{
    s32 fl = 0;
    s32 *v = D_1F8001C8;
    ColTable *t;
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u32 k;
    u16 cell;
    s32 i;
    s32 j, inside, d, y, x, z, best;
    s16 *pl;
    s32 w;

    if (g_InsideWeaponlessInterior == 0) {
        t = &D_8011FBF4;
    } else {
        t = &D_8011FC00;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3_9da5 *)v)->x = pos[0] + (off[0] << 16);
    x = ((s16 *)v)[1];
    v[1] = pos[1] + (off[1] << 16);
    v[2] = pos[2] + (off[2] << 16);
    z = ((s16 *)v)[5];
    x /= 512;
    z /= 512;
    cell = grid[(z << 6) + x];
    if (cell == 0xFFFF) {
        g_GroundHeight = 0;
        return 0xFF;
    }
    best = 0;
    hit = (ColTri *)best;
    if (list[cell] != 0xFFFF) {
        i = cell;
        do {
            k = list[i];
            tri = &tris[k];
            if (!(tri->flags & 0x8800)) {
                j = 0;
                inside = 0;
                for (; j < 4; j++) {
                    d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] + (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                    D_8011FC28[j] = d;
                    if (d > 0) {
                        goto out;
                    }
                }
                inside = 1;
            out:
                if (inside) {
                    s32 c1, c2, c3;

                    pl = &tri->a;
                    w = pl[3] << 12;
                    y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                    c1 = y <= best;
                    c2 = y <= ((s16 *)v)[3];
                    c3 = ((s16 *)v)[3] - 0x100 < y;
                    if (c1 && c2 && c3 && !(fl & 0x2000)) {
                        hit = tri;
                        fl = tri->flags;
                        best = y;
                    }
                }
            }
        } while (list[++i] != 0xFFFF);
    }
    if (hit != NULL) {
        if (flag) {
            g_GroundFlags = *(u16 *)&hit->flags;
        }
        g_GroundHeight = best;
        ((s16 *)pos)[3] = best - off[1];
        return 1;
    }
    g_GroundHeight = 0;
    return 0;
}

s32 f_ProbeSceneTriangleGrid(s32 *pos, s16 *off)
{
    s32 *v = D_1F8001C8;
    ColTable *t;
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u32 k;
    u16 cell;
    s32 i;
    s32 j, inside, d, y, x, z, best;
    s16 *pl;
    s32 w;

    if (g_InsideWeaponlessInterior == 0) {
        t = &D_8011FBF4;
    } else {
        t = &D_8011FC00;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3_9da5 *)v)->x = pos[0] + (off[0] << 16);
    x = ((s16 *)v)[1];
    v[1] = pos[1] + ((off[1] - 0x28) << 16);
    v[2] = pos[2] + (off[2] << 16);
    z = ((s16 *)v)[5];
    x /= 512;
    z /= 512;
    cell = grid[(z << 6) + x];
    if (cell == 0xFFFF) {
        g_GroundHeight = 0;
        return 0xFF;
    }
    best = 0;
    hit = (ColTri *)best;
    if (list[cell] != 0xFFFF) {
        i = cell;
        do {
            k = list[i];
            tri = &tris[k];
            j = 0;
            inside = 0;
            for (; j < 4; j++) {
                d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] + (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                D_8011FC28[j] = d;
                if (d > 0) {
                    goto out;
                }
            }
            inside = 1;
        out:
            if (inside) {
                s32 c1, c2, c3;

                pl = &tri->a;
                w = pl[3] << 12;
                y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                c1 = y <= best;
                c2 = y >= ((s16 *)v)[3];
                c3 = y <= ((s16 *)v)[3] + 0x80;
                if (c1 && c2 && c3) {
                    hit = tri;
                    best = y;
                }
            }
        } while (list[++i] != 0xFFFF);
    }
    if (hit == NULL) {
        g_GroundHeight = 0;
        return -1;
    }
    if (!(hit->flags & 0x8000)) {
        return 0;
    }
    g_GroundHeight = 0;
    return 1;
}

/* Walks Tomba to the script's point (+0x74, +0x76). Returns 1 on arrival. */
s32 f_WalkTombaToPoint(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *p;
    s32 ang;
    u16 b;

    switch (a[0x78]) {
    case 0: {
        u16 az = U16_AT(a, 0x76);
        u16 tz = tomba->z;
        u16 ax = U16_AT(a, 0x74);
        u16 tx = tomba->x;
        s16 dz = az - tz;
        s16 dx = ax - tx;

        if (dz * dz + dx * dx < S16_AT(a, 0x68) * S16_AT(a, 0x68)) {
            tomba->x = ax;
            tomba->z = U16_AT(a, 0x76);
            return 1;
        }
        ang = ratan2((s16)tz - (s16)az, (s16)ax - (s16)tx) & 0xFFF;
        b = ang;
        switch (S16_AT(a, 0x66)) {
        case -1:
            tomba->rotY = ang;
        case 0:
            a[0x78] = 2;
            break;
        case 2:
            b = (ang + 0x800) & 0xFFF;
        default:
            S16_AT(a, 0x66) = b;
            a[0x78]++;
            break;
        }
        if (S16_AT(a, 0x72) == 0) {
            tomba->subState = 0x27;
            tomba->step = 0;
        }
        break;
    }
    case 1:
        if (f_StepActorYawTowardAngle(tomba, S16_AT(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x72) == 1) {
            f_SetTombaAnimationIfChanged(tomba, 0xCE, 4);
        }
        a[0x78]++;
    case 3:
        if ((tomba->speed = S16_AT(a, 0x64) >> 8) == 0) {
            tomba->speed = 10;
        }
        S16_AT(a, 0x64) = SquareRoot0((s16)(U16_AT(a, 0x76) - tomba->z) * (s16)(U16_AT(a, 0x76) - tomba->z) +
                                   (s16)(U16_AT(a, 0x74) - tomba->x) * (s16)(U16_AT(a, 0x74) - tomba->x));
        if ((S16_AT(a, 0x64) = S16_AT(a, 0x64) / tomba->speed) == 0) {
            S16_AT(a, 0x64) = 1;
        }
        S16_AT(a, 0x64) = 0x1000 / S16_AT(a, 0x64);
        S16_AT(a, 0x66) = 0x1000;
        S16_AT(a, 0x74) -= tomba->x;
        S16_AT(a, 0x76) -= tomba->z;
        a[0x78]++;
        break;
    case 4:
        p = *(u8 **)(a + 0x6C);
        if ((S16_AT(a, 0x66) -= S16_AT(a, 0x64)) <= 0) {
            S16_AT(a, 0x66) = 0;
        }
        tomba->x = U16_AT(p, 4) - S16_AT(a, 0x66) * S16_AT(a, 0x74) / 4096;
        tomba->z = U16_AT(p, 6) - S16_AT(a, 0x66) * S16_AT(a, 0x76) / 4096;
        if (S16_AT(a, 0x66) == 0) {
            tomba->speed = 0;
            if (S16_AT(a, 0x72) == 1) {
                f_SetTombaAnimationIfChanged(tomba, 0xCD, 4);
            }
            return 1;
        }
        break;
    }
    return 0;
}

extern u16 g_TombaX_s8Array;
extern u16 g_TombaZ_s8Array;
/* Moves Tomba along a circle around the actor to angle +0x72, step +0x76. Returns 1 on arrival. */
s32 f_MoveTombaAlongArcToAngle(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u16 dx = g_TombaX_s8Array - U16_AT(a, 0x2E);
    u16 dz = g_TombaZ_s8Array - U16_AT(a, 0x36);
    s16 ang;

    switch (a[0x78]) {
    case 0: {
        s16 sz = dz;
        s16 sx = dx;
        s16 e;

        ang = ratan2(-sz, sx) & 0xFFF;
        S16_AT(a, 0x64) = ang;
        if (ang == S16_AT(a, 0x72)) {
            return 1;
        }
        S16_AT(a, 0x66) = SquareRoot0(sx * sx + sz * sz);
        e = U16_AT(a, 0x72) + U16_AT(a, 0x74);
        if (e > 0x1000 && e - 0x1000 >= S16_AT(a, 0x64)) {
            S16_AT(a, 0x64) += 0x1000;
        }
        if (S16_AT(a, 0x72) < S16_AT(a, 0x64) && S16_AT(a, 0x64) <= e) {
            S16_AT(a, 0x76) *= -1;
        } else if (e < S16_AT(a, 0x64)) {
            S16_AT(a, 0x64) -= 0x1000;
        }
        tomba->subState = 0x27;
        tomba->step = 0;
        tomba->speed = 10;
        a[0x78]++;
        break;
    }
    case 1:
        S16_AT(a, 0x64) += U16_AT(a, 0x76);
        if (S16_AT(a, 0x76) >= 0) {
            if (S16_AT(a, 0x64) >= S16_AT(a, 0x72)) {
                S16_AT(a, 0x64) = S16_AT(a, 0x72);
                tomba->speed = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) + 0x400;
        } else {
            if (S16_AT(a, 0x72) >= S16_AT(a, 0x64)) {
                S16_AT(a, 0x64) = S16_AT(a, 0x72);
                tomba->speed = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) - 0x400;
        }
        tomba->rotY = ang;
        tomba->x = U16_AT(a, 0x2E) + rcos(-S16_AT(a, 0x64)) * S16_AT(a, 0x66) / 4096;
        tomba->z = U16_AT(a, 0x36) + rsin(-S16_AT(a, 0x64)) * S16_AT(a, 0x66) / 4096;
        if (tomba->speed == 0) {
            return 1;
        }
        break;
    }
    return 0;
}
