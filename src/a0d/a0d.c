/* BIN/A0D.BIN: the Earth Evil Pig battle. An area overlay: its actors, its terrain and drawing rules, and its
 * scenes. Only one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 D_1F800246_u8;

void f_ResolveObjectContact(Actor *actor, Actor *other)
{
    s16 dx, dz;
    if (actor->flags == 4 && actor->hitAngle == 0) {
        if (f_TestWrappedAngleSide(actor->rotY, (s16)f_CalculateYawFromPositionToPoint(POS(actor), other->x, other->z), 0) != 0) {
            dx = actor->x - other->x;
            dz = actor->z - other->z;
            if (SquareRoot0(dx * dx + dz * dz) > 0x100) {
                actor->hitAngle = 1;
                D_1F800246_u8 = 0;
            }
        } else if (f_TestActorPairCylinderOverlap(actor, other) != 0) {
            if (((*(u16 *)(other->parts[0] + 8) + 0x100) & 0xFFF) <= 0x200U) {
                other->onGround = 1;
                actor->flags = 0xA;
                actor->state = 2;
                actor->step = 2;
                actor->subState = 3;
                D_1F800246_u8 = 3;
            }
        }
    }
}

extern s32 g_ContactAngle;
typedef struct { u8 pad[0x2E]; u16 x; u8 pad2[6]; u16 z; } ArenaXZ;
/* Contact of Tomba with an Evil Pig: notes the side touched and hurts Tomba. */
void f_ResolveTombaEvilPigContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    s32 t, u, s, x, y, z;
    if (r < 0) {
        return;
    }
    actor->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), actor->unk60, 1) + 2;
    s = tomba->unk144;
    switch (s) {
    case 1:
        if ((g_GameState.area != 14 || actor->unkBF == 0) && !(actor->flags & 0x18) && r < 2) {
            f_StartActorImpactOrTombaRebound(actor, 6, 3, 0x1E);
            return;
        }
        break;
    case 2:
        if (actor->flags & 0xA) {
            if (tomba->appearanceFlags & 0x200) {
                return;
            }
            x = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
            y = (rsin(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
            actor->x = tomba->x - x;
            actor->z = tomba->z + y;
            return;
        }
        z = g_ContactAngle;
        actor->flags = 3;
        actor->state = s;
        actor->subState = 0;
        actor->step = 0;
        actor->hitAngle = (z + 0x800) >> 4;
        return;
    }
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    t = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
    u = (rsin(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
    ((ArenaXZ *)actor)->x = tomba->x - t;
    ((ArenaXZ *)actor)->z = tomba->z + u;
    tomba->hitAngle = g_ContactAngle >> 4;
    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
}

extern u8 D_1F800253;
extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
s32 f_TestModelPartCylinderContact(Tomba *tomba, u8 *b, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;
    s16 t;

    dx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + S16_AT(b, 0x80)) {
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
    u16 bh = U16_AT(b, 0x84);
    hh = bh + (ah - k);
    if ((u16)(dy + hh) > tomba->height - k * 2 + S16_AT(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (U16_AT(b, 0x86) - bh) + (AS_U16(tomba->height) - ah) - k;
    }
    }
    dz = ratan2(-dz, dx);
    t = dz;
    if (tomba->health == 0 || tomba->interaction != 0 || (s16)r > S16_AT(b, 0x80) + tomba->radius - 0x14) {
        if (f_TestWrappedAngleSide(t, S16_AT(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(S16_AT(b, 0x56) + 0x800) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
            dz = (u32)(rsin(S16_AT(b, 0x56) + 0x800) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(S16_AT(b, 0x56)) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
            dz = (u32)(rsin(S16_AT(b, 0x56)) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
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
            if (f_TestWrappedAngleSide(dz, S16_AT(b, 0x56), 0) != 0) {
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
                tomba->y = U16_AT(c, 0x30) - (k + U16_AT(b, 0x84));
            } else {
                tomba->y = U16_AT(c, 0x30) + oy;
            }
        } else {
            tomba->y = U16_AT(c, 0x30) + oy - k;
        }
        return 2;
    }
    D_1F800253 = 4;
    tomba->y = U16_AT(c, 0x30) + oy;
    if (tomba->velY < 0) {
        tomba->velY = 0;
    }
    return 3;
}

/* f_FindPillarPartUnderActor, inlined */
static inline s32 inl_8010A8AC(Actor *actor, Actor *other)
{
    s32 i, r;
    u8 *e;
    if ((u16)(actor->radius + (actor->z - U16_AT(other->parts[0], 0x34) + 0x190)) > actor->width + 0x320) {
        return -1;
    }
    r = -1;
    for (i = 0; i < other->partFrame; i++) {
        e = (other->parts)[i];
        if (e[0x3F] != 1 && (u16)(actor->radius + (actor->x - U16_AT(e, 0x2C) + 0x60)) <= actor->width + 0xC0) {
            r = i;
            break;
        }
    }
    return r;
}
void f_LandActorOnPillarParts(Actor *actor, Actor *other)
{
    s16 k = inl_8010A8AC(actor, other);
    u16 y;
    s32 d;
    s32 t;
    if (k >= 0) {
        y = U16_AT(*(u8 **)((u8 *)other + (k << 2) + 0xC0), 0x30);
        t = AS_U16(actor->y) - y;
        d = AS_U16(actor->height) - AS_U16(actor->heightOffset);
        if ((u16)(t + d) <= actor->height + 0x60) {
            actor->y = y - d;
            actor->onGround = 1;
        }
    }
}

extern u8 g_ActorLoopCount;
void f_HandleAttackOnPillarParts(Actor *actor, Actor *other)
{
    s16 k = inl_8010A8AC(actor, other);
    u8 *e;
    if (k >= 0) {
        e = *(u8 **)((u8 *)other + (k << 2) + 0xC0);
        if ((u16)(actor->y - U16_AT(e, 0x30) + (actor->height - actor->heightOffset)) <= actor->height + 0x60) {
            f_ApplyActiveColliderImpactResponse(actor, other, e, 0);
            g_ActorLoopCount = 0;
        }
    }
}

/* Contact of Tomba with a row of blocks (b[8] of them): stands on one, is pushed out of its side or hits it
 * with his head. b+0x60 = the block he stands on, or -1. */
void f_LandTombaOnPillarParts(Tomba *tomba, u8 *b)
{
    s32 i;
    register u8 *p __asm__("$4");
    s32 d, e, y, cy, r, h6, k;
    s16 dx, dy;
    u8 st;
    s32 st2;

    i = 0;
    if ((u16)(AS_U16(tomba->radius) + (AS_U16(tomba->z) - U16_AT(PTR_AT(b, 0xC0), 0x34) + 0x190)) > tomba->width + 0x320) {
        return;
    }
    S16_AT(b, 0x60) = -1;
    if (b[8] == 0) {
        return;
    }
    do {
        do {
            p = ((u8 **)(b + 0xC0))[i];
        } while (0);
        /* This one is gone. */
        if (p[0x3F] == 1) {
            continue;
        }
        d = AS_U16(tomba->x) - U16_AT(p, 0x2C);
        dx = d;
        if ((u16)(AS_U16(tomba->radius) + (d + 0x60)) > tomba->width + 0xC0) {
            continue;
        }
        y = AS_U16(tomba->y);
        cy = U16_AT(p, 0x30);
        r = AS_U16(tomba->heightOffset);
        h6 = AS_U16(tomba->height);
        e = y - cy;
        dy = e;
        if ((u16)(r + e) > tomba->height + 0x50) {
            continue;
        }
        if ((s16)y + (s16)r <= (s16)cy + 0x50) {
            __asm__("" : : "r"(y), "r"(d));
            if (S16_AT(b, 0x60) != -1) {
                continue;
            }
            st2 = tomba->airState;
            __asm__("" : "+r"(st2));
            if (st2 & 1) {
                continue;
            }
            st2 = (u8)st2;
            if (st2 == 2) {
                b[0x29] = st2;
            } else {
                b[0x29] = 1;
            }
            {
                s32 c30 = U16_AT(((u8 **)(b + 0xC0))[i], 0x30);
                s32 r4 = AS_U16(tomba->heightOffset);
                tomba->onGround = 1;
                tomba->velY = 0;
                tomba->y = c30 - r4;
            }
            S16_AT(b, 0x60) = i;
            continue;
        }
        if ((s16)d < 0) {
            dx = -d;
        }
        if ((s16)e < 0) {
            dy = -e;
            k = r;
        } else {
            k = h6 - r + 0x50;
        }
        {
            s32 m = dx - 0x60;
            s32 kk = (s16)k;
            s32 hh = tomba->radius;
            s32 w = AS_U16(tomba->radius);
            if (hh - m < kk - dy) {
                s32 c, x, m2;
                p = ((u8 **)(b + 0xC0))[i];
                c = tomba->x > S16_AT(p, 0x2C);
                x = U16_AT(p, 0x2C);
                if (c) {
                    m2 = w + 0x60;
                    tomba->x = x + m2;
                } else {
                    m2 = w + 0x60;
                    tomba->x = x - m2;
                }
                continue;
            }
        }
        {
            register s32 h6 __asm__("$3");
            s32 h4;
            s32 tt;
            h6 = AS_U16(tomba->height);
            h4 = AS_U16(tomba->heightOffset);
            D_1F800253 = 4;
            tt = h6 - h4;
            tt += 0x50;
            tomba->y = U16_AT(((u8 **)(b + 0xC0))[i], 0x30) + tt;
        }
        if (tomba->airState == 1 && tomba->velY < 0) {
            tomba->velY = 0;
        }
    } while (++i < b[8]);
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListB;
void f_DispatchTombaObjectContacts(void)
{
    u8 **l = g_ActorListA;
    Actor *e;
    u8 **m;
    Actor *o;
    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        e = *l;
        g_ActorLoopCount2--;
        l++;
        if (e->flags != 2 && !(e->flags & 8)) {
            m = g_ActorListB;
            g_ActorLoopCount = g_ActorListBCount;
            while (g_ActorLoopCount != 0) {
                o = *m;
                g_ActorLoopCount--;
                m++;
                if (o->flags & 1) {
                    switch (o->variant) {
                    case 0x18:
                        if (e->flags == 4 && f_TestActorPairCylinderOverlap(e) != 0) {
                            e->behaviour = 1;
                            e->flags = 10;
                        }
                        break;
                    case 0x46:
                        f_LandActorOnPillarParts(e, o);
                        break;
                    case 0x64:
                        if (e->variant == 0x68) {
                            f_ResolveObjectContact(e, o);
                        }
                        break;
                    }
                }
            }
        }
    }
}

void f_DispatchTombaEnemyContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *e;
    s32 r;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        e = *l;
        g_ActorLoopCount--;
        l++;
        if (e->flags & 1) {
            switch (e->variant) {
            case 0x40:
                r = f_ClassifyTombaActorCylinderContact(tomba, e, 1);
                if (r >= 0) {
                    e->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), e->unk60, 1) + 2;
                    f_ResolveTombaActorImpactResponse(tomba, e, r, 1);
                }
                break;
            case 0x51:
                if (f_TestActorCylinderOverlap(tomba, e) != 0) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, e, 1, 0);
                }
                break;
            case 0x68:
                f_ResolveTombaEvilPigContact(tomba, e);
                break;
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
    s32 r;

    if (*(s16 *)&g_ActorListACount == 0) {
        return;
    }
    for (p = g_ActiveWorldActors; p != NULL; p = p->next) {
        if (!(p->flags & 1) || p->hitAngle != 0) {
            continue;
        }
        l = g_ActorListA;
        g_ActorLoopCount = g_ActorListACount;
        while (g_ActorLoopCount != 0) {
            e = *l;
            g_ActorLoopCount--;
            l++;
            if (e->flags & 1) {
                switch (e->variant) {
                case 0x40:
                    if (f_TestActorCylinderOverlap(p, e) != 0) {
                        r = f_ApplyActiveColliderBlockingResponse(p, e, 0, 0);
                        if (!(r & 0x80)) {
                            g_ActorLoopCount = 0;
                        }
                    }
                    break;
                case 0x51:
                    f_ResolveActiveColliderActorContact(p, e, 0);
                    break;
                case 0x68:
                    if (f_TestActorCylinderOverlap(p, e) != 0) {
                        if (g_GameState.area == 14) {
                            if (e->unkBF != 0) {
                                r = f_ApplyActiveColliderImpactResponse(p, e, 0, 0);
                            } else {
                                r = f_ApplyActiveColliderBlockingResponse(p, e, 0, 1);
                            }
                        } else if (e->flags & 8) {
                            r = f_ApplyActiveColliderImpactResponse(p, e, 0, 0);
                        } else {
                            r = f_ApplyActiveColliderBlockingResponse(p, e, 0, 1);
                        }
                        if (!(r & 0x80)) {
                            g_ActorLoopCount = 0;
                        }
                    }
                    break;
                }
            }
        }
    }
}

void f_DispatchAttackSceneryContacts(void)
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
        g_ActorLoopCount = g_ActorListBCount;
        while (g_ActorLoopCount != 0) {
            e = *l;
            g_ActorLoopCount--;
            l++;
            if (e->flags & 1) {
                switch (e->variant) {
                case 0x46:
                    f_HandleAttackOnPillarParts(p, e);
                    break;
                case 0x12:
                    f_ResolveActiveColliderActorContact(p, e, 0);
                    break;
                case 0x11:
                    f_ResolveActiveColliderConfiguredPartContact(p, e, e->parts[0], 0x200);
                    break;
                }
            }
        }
    }
}

extern u8 g_ScriptedInteractionMode;
extern s8 g_SceneState[];
extern s16 g_WaterHeight;
extern u8 g_Tomba[];
static inline void inl_list_8010A500(Tomba *tomba)
{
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
            case 0x12:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 0x46:
                f_LandTombaOnPillarParts(tomba, b);
                break;
            case 0x11:
                f_TestModelPartCylinderContact(tomba, b, *(s32 *)(b + 0xC0));
                break;
            }
        }
    }
}
/* f_KnockTombaDownBelowFloor, inlined */
static inline void inl_8010A7B8(Tomba *tomba)
{
    s32 pad[4];
    if (g_ScriptedInteractionMode == 0 && g_SceneState[5] == 0 && tomba->y > -0x4B0) {
        tomba->y = -0x4B0;
        g_SceneState[0x16] = 0;
        tomba->flags = 3;
        tomba->state = 2;
        tomba->subState = 4;
        tomba->step = 0;
        tomba->subStep = 0;
        g_WaterHeight = -0x4B0;
    }
}
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void)
{
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    case 0:
    case 6:
        break;
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_list_8010A500(tomba);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(tomba);
        f_DispatchTombaEnemyContacts(tomba);
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_list_8010A500(tomba);
        }
        break;
    }
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    f_DispatchTombaObjectContacts();
    inl_8010A7B8(tomba);
}

void f_KnockTombaDownBelowFloor(u8 *a)
{
    s32 pad[4];
    if (g_ScriptedInteractionMode == 0 && g_SceneState[5] == 0 && *(s16 *)(a + 0x32) > -0x4B0) {
        *(s16 *)(a + 0x32) = -0x4B0;
        g_SceneState[0x16] = 0;
        a[0] = 3;
        a[4] = 2;
        a[5] = 4;
        a[6] = 0;
        a[7] = 0;
        g_WaterHeight = -0x4B0;
    }
}

extern void *D_1F800080;
/* Checks Tomba against the actor's secondary circular support part and projects successful contact into the
 * shared support/contact state. */
void f_ResolveTombaSecondaryCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
        b[0x29] = 1;
        tomba->supportKind = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

s32 f_TestModelPartContact(Tomba *tomba, s32 arg1) {
    return f_TestModelPartCylinderContact(tomba, arg1, S32_AT(arg1, 0xC0));
}

s32 f_FindPillarPartUnderActor(u8 *a, u8 *b)
{
    s32 i, r;
    u8 *e;
    if ((u16)(U16_AT(a, 0x80) + (U16_AT(a, 0x36) - U16_AT(*(u8 **)(b + 0xC0), 0x34) + 0x190)) > S16_AT(a, 0x82) + 0x320) {
        return -1;
    }
    r = -1;
    for (i = 0; i < b[8]; i++) {
        e = ((u8 **)(b + 0xC0))[i];
        if (e[0x3F] != 1 && (u16)(U16_AT(a, 0x80) + (U16_AT(a, 0x2E) - U16_AT(e, 0x2C) + 0x60)) <= S16_AT(a, 0x82) + 0xC0) {
            r = i;
            break;
        }
    }
    return r;
}

void f_HandleTombaEnemyContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r >= 0) {
        actor->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), actor->unk60, 1) + 2;
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
    }
}

extern s8 g_ActorLoopCount_u8[];
void f_ResolveActorPairBlockingContact(Actor *actor, M2C_UNK arg1) {
    if ((f_TestActorCylinderOverlap() != 0) && !(f_ApplyActiveColliderBlockingResponse(actor, arg1, 0, 0) & 0x80)) {
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void f_DispatchTombaSceneryContacts(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    u8 *e;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        e = *l;
        g_ActorLoopCount--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 0x12:
                f_ResolveTombaType12ActorContact(tomba, e);
                break;
            case 0x46:
                f_LandTombaOnPillarParts(tomba, e);
                break;
            case 0x11:
                f_TestModelPartCylinderContact(tomba, e, *(void **)(e + 0xC0));
                break;
            }
        }
    }
}

extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
/* Looks for an actor that Tomba can hold on to or stand on. */
void *f_FindTombaSupportActor(Tomba *tomba)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;
    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p[0] & 1) && p[2] == 0x11 && f_TestTombaSupportPointAgainstPartBounds(tomba, p, *(void **)(p + 0xC0)) != 0) {
            p[0x29] = 1;
            tomba->supportKind = 3;
            D_1F800080 = p;
            g_ActorLoopCount = 0;
        }
    }
    return D_1F800080;
}

extern s8 g_ScriptedAudioMixBoost_s8Array[];
extern u8 D_800BFA1A;
/* Sets up Tomba, the hint controller and the shadow at the start of an Evil Pig's room. */
void f_InitializeTombaForEvilPigBattle(Tomba *tomba) {
    *((s8 *)g_ScriptedAudioMixBoost_s8Array) = 1;
    f_SpawnTombaMovementHintController();
    tomba->active = 1;
    f_UpdateTombaMovementOrientation(tomba);
    tomba->targetYaw = 0;
    tomba->rotZ = 0;
    f_ResetTombaControlState(tomba);
    f_ApplyTombaFacingYaw(tomba);
    f_SetTombaAnimationIfChanged(tomba, 2, 0);
    f_SpawnLinkedActorShadow(tomba);
    if (!(D_800BFA1A & 8)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        tomba->state = 4;
    }
}

typedef struct { s16 x, y, z, pad; } SV;
extern u16 g_GroundHeight;
extern SV D_8011CB40[];
void f_SpawnTombaLandingDust(u8 *a)
{
    s16 v[6];
    v[1] = *(s16 *)(a + 0x2E);
    v[3] = g_GroundHeight + 0x28;
    v[5] = *(s16 *)(a + 0x36);
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
    f_PlaySoundEffect(7, 0, 0);
}

typedef struct { u16 lo; u16 hi; } Fix;
typedef struct {
    Fix at[3];
    Fix pos[3];
    s16 dir[3];
    u8 pad1E[0x2A];
    u8 m[0x20];
} Cam;
extern Cam g_Camera;
extern u16 g_CameraDistance;
void f_UpdateEvilPigBattleCameraTracking(u8 *a, u8 *b, s32 ang)
{
    Cam *c;
    s32 h, d;
    s16 t, dist, x, z;
    if (g_GameState.area == 0xC || g_GameState.area == 0xF) {
        return;
    }
    if (ang != 0) {
        if (D_1F800246_u8 == 2) {
            dist = 0x258;
            if (S32_AT(a, 0x60) < 0x190) {
                return;
            }
            h = 0x190;
        } else {
            dist = 0x3E8;
            h = 0x320;
        }
        t = ang + 0x800;
        t = U16_AT(b, 0x56) + t;
    } else {
        h = 0x190;
        t = U16_AT(b, 0x56) + 0x800;
        dist = -g_CameraDistance;
    }
    c = &g_Camera;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        S32_AT(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = U16_AT(b, 0x2E) + ((rcos(t) * dist) >> 12);
    z = U16_AT(b, 0x36) - ((rsin(t) * dist) >> 12) - g_Camera.at[2].hi;
    x = x - g_Camera.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    S32_AT(&g_Camera, 0) += rcos(t) * dist;
    S32_AT(&g_Camera, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern u8 g_CameraUp;
extern s16 g_CameraDistance_s16_2;
extern u8 g_SceneState_u8Array[];
extern u8 g_Camera_u8Array[];
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    u8 *g;
    u8 *m;

    switch (a[3]) {
    case 0:
        a[0x77] = 1;
        g_CameraUp = 2;
        S16_AT(a, 0x56) = 0;
        g_CameraDistance_s16_2 = -0x9F6;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8 != 0) {
            a[0x64] |= 0x80;
            a[3]++;
            f_UpdateEvilPigBattleCameraTracking(a, g_Tomba, 0);
            f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        }
        break;
    case 2:
        if (D_1F800246_u8 == 0) {
            a[0x64] &= 0x7F;
            a[3]++;
            g_CameraUp = 2;
            S16_AT(a, 0x56) = 0;
            g_CameraDistance_s16_2 = -0x9F6;
            f_UpdateCameraFollowTomba();
            S16_AT(a, 0x68) = 0xC;
        } else {
            if (D_1F800246_u8 == 1) {
                f_UpdateEvilPigBattleCameraTracking(a, g_Tomba, 0);
            }
            f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x68) == 0) {
            g = g_SceneState_u8Array;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        break;
    }
    m = g_Camera_u8Array;
    if (S16_AT(m, 6) >= -0x7D0) {
        a[0x74] = 2;
        S16_AT(m, 6) = -0x7D0;
        S16_AT(a, 0x4A) = -0x7D0;
    }
}

/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
}

/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void) {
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
extern Spawn *g_EvilPigBattlePlacementTablesByScene[];
extern Pos g_SceneState_Pos;
typedef struct { u8 x, y, z; s8 t; } Spark;
typedef struct { s16 a, b, c, d; } S8;
typedef struct { s16 x, y, z; } V3;
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks one sentinel-terminated A0D placement table, allocates its actors, and copies position, mode, and
 * lifecycle callback fields. The active table contains only the resident area-script actor. */
void f_SpawnEvilPigBattleSceneActorsFromPlacementTable(Owner *a, s32 sel)
{
    Spawn *e;
    Actor *p;
    a->count = 0;
    e = g_EvilPigBattlePlacementTablesByScene[sel];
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
extern ClutCycle D_801175E0[];
extern s8 D_801258A8[];
typedef struct { s16 x, y, z, pad; } RingVec;
typedef struct { s16 pos; s16 vel; } RiseMotion;
/* Resets or advances the single A0D frame stream and uploads its selected 16-by-1 texture strip to VRAM for
 * the Earth battle scene. */
void f_UpdateEvilPigBattleTextureAnimation(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_801258A8[i] = 0;
        }
        return;
    }
    e = D_801175E0;
    for (i = 0; i < 1; i++, e++) {
        if (--D_801258A8[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801258A8[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Initializes the A0D battle scene and audio, spawns the resident script actor, handles scene handoff, prunes
 * retired children, and retires during teardown. */
void f_UpdateEvilPigBattleSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(actor, 0U);
        f_UpdateEvilPigBattleTextureAnimation(0);
        f_SpawnArenaEffects();
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnEvilPigBattleSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        f_PruneRetiredInteriorSceneChildren(actor);
        f_UpdateEvilPigBattleTextureAnimation(1);
        return;
    case 3:
        f_RetireSceneController(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

/* Moves the shared battle camera toward an offset behind the Evil Pig, with area-specific planar/3D behavior
 * and completion flags used by capture and attack presentations. */
void f_UpdateEvilPigBattleCameraTracking2(u8 *a, Actor *actor, s32 ang)
{
    Cam *c;
    s32 h, d;
    s16 t, dist, x, z;
    if (g_GameState.area == 0xC || g_GameState.area == 0xF) {
        return;
    }
    if (ang != 0) {
        if (D_1F800246_u8 == 2) {
            dist = 0x258;
            if (S32_AT(a, 0x60) < 0x190) {
                return;
            }
            h = 0x190;
        } else {
            dist = 0x3E8;
            h = 0x320;
        }
        t = ang + 0x800;
        t = actor->rotY + t;
    } else {
        h = 0x190;
        t = actor->rotY + 0x800;
        dist = -g_CameraDistance;
    }
    c = &g_Camera;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        S32_AT(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = actor->x + ((rcos(t) * dist) >> 12);
    z = actor->z - ((rsin(t) * dist) >> 12) - g_Camera.at[2].hi;
    x = x - g_Camera.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    S32_AT(&g_Camera, 0) += rcos(t) * dist;
    S32_AT(&g_Camera, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern void *g_EvilPigIntroPickupModelsByArea[];
extern u8 *D_1F800248;
/* Initializes the current area's indexed Pig Bag model, follows Tomba during the offering sequence, then
 * launches and retires when the bag is consumed. */
void f_UpdateEvilPigBagDisplayActor(Actor *actor)
{
    Tomba *pl = g_Tomba;
    s32 s;
    s = actor->state;
    switch (s) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, g_EvilPigIntroPickupModelsByArea[g_GameState.area - 10]) == 0) {
            actor->rotX = 0;
            actor->state++;
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), (s16)g_Camera.at[0].hi, (s16)g_Camera.at[2].hi) - 0x400;
            actor->rotZ = 0;
            actor->velY = 0;
            **(s16 **)((u8 *)&actor->parts[0]) = 0x28;
        }
        break;
    case 1:
        actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), (s16)g_Camera.at[0].hi, (s16)g_Camera.at[2].hi) - 0x400;
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            f_PositionActorFromModelParts(actor, 0, AS_S32(pl->parts[7]), AS_S32(pl->parts[4]), 0);
            break;
        case 1:
            actor->velY -= 0x200;
            if (actor->velY < -0x3000) {
                actor->velY = -0x3000;
            }
            POS_Y(actor) += actor->velY << 8;
            if (actor->active == 0) {
                actor->state = 3;
                f_SetCameraMode(7);
                D_1F800248[5] = 2;
            } else {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Tests Tomba's active collision volume against the Evil Pig's horizontal radius and vertical bounds. */
s32 f_TestTombaOverlapsEvilPig(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s16 dx, dz;
    if (tomba->unk144 == 1) {
        dx = tomba->x - actor->x;
        dz = tomba->z - actor->z;
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= tomba->radius + actor->radius + 0x122) {
            return (u16)(tomba->y - actor->y + 0x258 + (tomba->heightOffset + actor->heightOffset)) <= tomba->height + actor->heightOffset + 0x258;
        }
    }
    return 0;
}

extern u8 *g_EvilPigAttackPatternPointersByAreaAndHealth[][2];
/* Consumes the current area's health-band attack-selector stream, initializes the selected attack state, and
 * advances the cyclic selector index. */
void f_SelectNextEvilPigAttack(Actor *actor)
{
    s32 low;
    s16 v;
    u16 c;
    u8 *t;
    u8 **tt;
    s32 r;
    if (g_GameState.area == 0xF) {
        low = actor->unk6E < 3;
    } else {
        low = actor->unk6E < 2;
    }
    t = g_EvilPigAttackPatternPointersByAreaAndHealth[g_GameState.area - 10][low];
    c = actor->unk66;
    v = t[c & 0xF];
    actor->unk66 = c + 1;
    actor->step = 0;
    switch (v) {
    case 0:
        actor->unk64 = 1;
        actor->subState = 1;
        break;
    case 1:
        actor->unk64 = 2;
        actor->subState = 1;
        break;
    case 2:
        actor->unk64 = 3;
        actor->subState = 2;
        break;
    case 3:
        actor->unk64 = 4;
        actor->subState = 2;
        break;
    case 4:
    default:
        actor->unk64 = 5;
        if (rand() & 0x40) {
            actor->subState = 3;
        } else {
            actor->subState = 1;
        }
        break;
    }
}

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 f;
} SelPt;
extern SelPt g_EarthEvilPigArenaTargets[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaX_u16_2;
extern u16 g_TombaY;
extern u16 g_TombaZ_u16_2;
/* Scans 44 A0D arena target records, applies area-specific planar or 3D filtering, retains four nearby
 * candidates, and selects one for the requested attack mode. */
s32 f_SelectEvilPigArenaTarget(Actor *actor, s32 mode)
{
    Actor *a = actor;
    s16 dist[4];
    s32 best;
    s32 sel;
    s32 i, j, k;
    s32 d;
    s32 found;
    s32 fl;
    s32 v;
    SelPt *p;
    s16 dx, dy, dz;

    sel = 0;
    best = 0xFFFFFFF;
    dist[0] = -1;
    dist[1] = -1;
    dist[2] = -1;
    dist[3] = -1;
    a->scriptCommand = -1;
    D_1F80025C[0] = 0xFF;
    D_1F80025C[1] = 0xFF;
    D_1F80025C[2] = 0xFF;
    D_1F80025C[3] = 0xFF;
    /* In the first four arenas distances are flat and points far below Tomba do not count; in the other two
     * they are in 3D. */
    switch (g_GameState.area) {
    case 10:
    case 11:
    case 13:
    case 14:
        fl = g_GameState.area == 11;
        for (i = 0; i < 0x2C; i++) {
            /* Two arenas have a part of their own (path 1): only points of the part Tomba is in. */
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_EarthEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_EarthEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - g_EarthEvilPigArenaTargets[i].x;
            dz = g_TombaZ_u16_2 - g_EarthEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY - 0x190;
            /* Keep the four nearest points within 1600 units: fill the free places, then replace one that is
             * further. */
            if (d < 0x640 && dy < g_EarthEvilPigArenaTargets[i].y) {
                found = 0;
                for (k = 0; k < 4; k++) {
                    if (dist[k] == -1) {
                        found = 1;
                        dist[k] = d;
                        D_1F80025C[k] = i;
                        break;
                    }
                }
                if (!found) {
                    for (j = 0; j < 4; j++) {
                        for (k = j + 1; k < 4; k++) {
                            s32 t = dist[j];
                            if (t < dist[k]) {
                                dist[j] = dist[k];
                                dist[k] = t;
                                t = D_1F80025C[j];
                                D_1F80025C[j] = D_1F80025C[k];
                                D_1F80025C[k] = t;
                            }
                        }
                    }
                    for (k = 0; k < 4; k++) {
                        if (d < dist[k]) {
                            dist[k] = d;
                            D_1F80025C[k] = i;
                            break;
                        }
                    }
                }
            }
            /* And the nearest of all, in case none is that close. */
            if (d < best) {
                best = d;
                sel = i;
            }
        }
        /* Which of the four: any, the first, or one of a pair, by the attack that comes next. */
        switch (mode) {
        case 0:
            i = (rand() & 0x30) >> 4;
            break;
        case 1:
            i = 0;
            break;
        case 2:
            i = (rand() & 0x20) >> 5;
            break;
        case 3:
        case 4:
            i = (rand() & 0x20) >> 5;
            i++;
            break;
        case 5:
            i = (rand() & 0x40) >> 6;
            i++;
            break;
        }
        /* Skip the empty places. */
        for (k = 0; k < 4; k++, i++) {
            j = D_1F80025C[i & 3];
            if (j != -1) {
                break;
            }
        }
        if (j != -1) {
            sel = j;
        }
        a->scriptCommand = sel;
        return sel;
    case 12: /* the 3D ones */
    case 15:
        fl = g_GameState.area == 15;
        for (i = 0; i < 0x2C; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_EarthEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_EarthEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - g_EarthEvilPigArenaTargets[i].x;
            dy = g_TombaY - g_EarthEvilPigArenaTargets[i].y;
            dz = g_TombaZ_u16_2 - g_EarthEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dy * dy + dz * dz);
            if (d < 0x640) {
                found = 0;
                for (k = 0; k < 4; k++) {
                    if (dist[k] == -1) {
                        found = 1;
                        dist[k] = d;
                        D_1F80025C[k] = i;
                        break;
                    }
                }
                if (!found) {
                    for (j = 0; j < 4; j++) {
                        for (k = j + 1; k < 4; k++) {
                            s32 t = dist[j];
                            if (t < dist[k]) {
                                dist[j] = dist[k];
                                dist[k] = t;
                                t = D_1F80025C[j];
                                D_1F80025C[j] = D_1F80025C[k];
                                D_1F80025C[k] = t;
                            }
                        }
                    }
                    for (k = 0; k < 4; k++) {
                        if (d < dist[k]) {
                            dist[k] = d;
                            D_1F80025C[k] = i;
                            break;
                        }
                    }
                }
            }
            if (d < best) {
                best = d;
                sel = i;
            }
        }
        switch (mode) {
        case 0:
            i = (rand() & 0x30) >> 4;
            break;
        case 1:
            i = 0;
            break;
        case 2:
            i = (rand() & 0x10) >> 4;
            break;
        case 3:
        case 4:
            i = (rand() & 0x20) >> 5;
            i++;
            break;
        case 5:
            i = (rand() & 0x40) >> 6;
            i += 2;
            break;
        }
        for (k = 0; k < 4; k++, i++) {
            j = D_1F80025C[i & 3];
            if (j != -1) {
                break;
            }
        }
        if (j != -1) {
            sel = j;
        }
        a->scriptCommand = sel;
        return sel;
    }
}

typedef struct { u16 x, y, z; u8 k; u8 pad; } ArenaPt;
extern u8 g_UsingItem;
extern u8 D_800E7FC5;
extern ArenaPt g_EarthEvilPigArenaTargets_ArenaPtArray[];
extern s16 g_TombaX;
extern s16 g_TombaZ;
extern s16 g_TombaY_s16;
extern s16 g_GroundHeight_s16;
extern u8 D_1F80025B;
/* Runs the shared relocation attack: hides or launches the Pig, selects an arena target, applies
 * area-specific height correction, and restores it for the next state. */
void f_UpdateEvilPigRelocationAttack(u8 *a)
{
    ArenaPt *e;
    ArenaPt *e2;
    ArenaPt *e3;
    u8 *q;
    u8 *g;
    s32 k;
    ArenaPt *t, *t2, *t3;
    s32 o;

    /* +0x64 is the attack that comes next: it decides where he appears and what he does there. */
    switch (a[6]) {
    case 0: /* crouch */
        f_SetActorAnimationIfChanged(a, 2, 6);
        a[6]++;
    case 1: /* until the animation's marked frame; then turn see-through */
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 2);
        }
        if (U16_AT(*(u8 **)(a + 0x38), 2) & 0x8000) {
            f_PlaySoundEffect(0x80, 0, 0);
            a[0] = 2;
            S16_AT(a, 0x40) = 0x10;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            S16_AT(a, 0x4A) = 0;
            a[6]++;
            a[0xD] |= 2;
        }
        break;
    case 2: /* shoot up while fading out */
        if ((S16_AT(a, 0x4A) -= 0x300) < -0x3000) {
            S16_AT(a, 0x4A) = -0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[1] = 0;
            S16_AT(a, 0x40) = 0x28;
            a[6]++;
        }
        a[0x19] = a[0x1A] = a[0x18] -= 8;
        break;
    case 3: /* gone; after 40 frames appear near Tomba */
        a[1] = 0;
        if (g_UsingItem != 0) {
            break;
        }
        if (--S16_AT(a, 0x40) != 0) {
            break;
        }
        k = f_SelectEvilPigArenaTarget(a, S16_AT(a, 0x64));
        /* Above the chosen point, on its path, not below the ground or below Tomba. */
        switch (g_GameState.area) {
        case 10:
        case 11:
        case 13:
            t = g_EarthEvilPigArenaTargets_ArenaPtArray; e = &t[k];
            S16_AT(a, 0x2E) = e->x;
            S16_AT(a, 0x32) = e->y;
            S16_AT(a, 0x36) = e->z;
            a[0x2A] = e->k;
            if (D_800E7FC5 == 0 && S16_AT(a, 0x32) > g_TombaY_s16) {
                U16_AT(a, 0x32) = *(u16 *)&g_TombaY_s16;
            }
            f_ResolveAreaPlaneSurfaceAngles(a);
            if (S16_AT(a, 0x32) > g_GroundHeight_s16) {
                U16_AT(a, 0x32) = *(u16 *)&g_GroundHeight_s16;
            }
            U16_AT(a, 0x32) = (u16)(U16_AT(a, 0x32) - 0x168) - (u16)(U16_AT(a, 0x86) - U16_AT(a, 0x84));
            /* The height depends on the attack. */
            switch (S16_AT(a, 0x64)) {
            case 0:
            case 1:
            case 2:
            case 5:
                U16_AT(a, 0x32) -= (rand() & 0x30) * 8;
                break;
            case 3:
                U16_AT(a, 0x32) -= 0x64;
                break;
            case 4:
                U16_AT(a, 0x32) -= 0xC8;
                break;
            }
            break;
        case 14:
            t2 = g_EarthEvilPigArenaTargets_ArenaPtArray; e2 = &t2[k];
            S16_AT(a, 0x2E) = e2->x;
            S16_AT(a, 0x32) = e2->y;
            S16_AT(a, 0x36) = e2->z;
            a[0x2A] = e2->k;
            f_ResolveAreaPlaneSurfaceAngles(a);
            if (S16_AT(a, 0x32) > g_GroundHeight_s16) {
                U16_AT(a, 0x32) = *(u16 *)&g_GroundHeight_s16;
            }
            U16_AT(a, 0x32) = (u16)(U16_AT(a, 0x32) - 0x168) - (u16)(U16_AT(a, 0x86) - U16_AT(a, 0x84));
            switch (S16_AT(a, 0x64)) {
            case 0:
                U16_AT(a, 0x32) -= (rand() & 0x30) * 9;
                break;
            case 1:
            case 2:
            case 5:
                U16_AT(a, 0x32) -= (rand() & 0x30) * 8;
                break;
            case 3:
                U16_AT(a, 0x32) -= 0x64;
                break;
            case 4:
                U16_AT(a, 0x32) -= 0xC8;
                break;
            }
            break;
        case 12:
        case 15:
            t3 = g_EarthEvilPigArenaTargets_ArenaPtArray; e3 = &t3[k];
            S16_AT(a, 0x2E) = e3->x;
            S16_AT(a, 0x32) = e3->y;
            S16_AT(a, 0x36) = e3->z;
            a[0x2A] = e3->k;
            U16_AT(a, 0x32) = (u16)(U16_AT(a, 0x32) - 0x168) - (u16)(U16_AT(a, 0x86) - U16_AT(a, 0x84));            break;
        }
        S16_AT(a, 0x40) = 0x10;
        f_SetActorAnimationIfChanged(a, 4, 4);
        a[6]++;
        MEMBER_AT(s16, a, 0x4A) = 0x3000;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x56), 0x80);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        f_PlaySoundEffect(0x81, 0, 0);
        /* The Earth Pig gets back the model parts he lends to his doubles. */
        if (g_GameState.area == 0xD && S16_AT(a, 0x6E) >= 2) {
            q = *(u8 **)(a + 0xE0);
            if (S32_AT(q, 0x40) == 0 && D_1F80025B == 0) {
                g = (u8 *)&g_SceneState_Pos;
                S32_AT(q, 0x40) = S32_AT(g, 0x58);
                S32_AT(*(u8 **)(a + 0xE8), 0x40) = S32_AT(g, 0x60);
            }
        }
        break;
    case 4: /* come down while fading in */
        if ((S16_AT(a, 0x4A) -= 0x300) < 0) {
            S16_AT(a, 0x4A) = 0;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            a[0xD] &= 0xFD;
        }
        a[0x19] = a[0x1A] = a[0x18] += 8;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x56), 0x80);
        break;
    case 5: /* arrived: start the attack */
        a[0] = 1;
        f_SetActorAnimationIfChanged(a, 0, 6);
        switch (S16_AT(a, 0x64)) {
        case 0:
            a[5] = 0;
            break;
        case 1:
        case 2:
            if (g_GameState.area == 0xF) {
                if (S16_AT(a, 0x6E) < 3) {
                    a[5] = 6;
                } else {
                    a[5] = 5;
                }
            } else {
                if (S16_AT(a, 0x6E) < 2) {
                    a[5] = 6;
                } else {
                    a[5] = 5;
                }
            }
            break;
        case 3:
        case 4:
            a[5] = 2;
            break;
        case 5:
            a[5] = 3;
            break;
        }
        a[6] = 0;
        a[7] = 0;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x56), 0x80);
        break;
    }
}

extern u8 D_1F800250;
extern s32 D_8011AA0C[];
extern s32 f_TestTombaOverlapsEvilPig(Actor *a);
static inline s16 rush_pitch(Actor *actor, s16 x, s16 y, s16 z)
{
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = x - actor->x;
    dy = y - actor->y;
    dz = z - actor->z;
    s2 = rcos(-actor->rotY);
    c2 = rsin(-actor->rotY);
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Runs the directional rush attack with facing selection, launch animation, terrain contact, deceleration,
 * overlap response, and next-state routing. */
void f_UpdateEvilPigRushAttack(u8 *a)
{
    s32 s, c;
    s32 k;
    s32 g;

    /* Everything stops while an item is used. */
    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0: /* choose the side */
        /* Tomba is too close: jump away instead (sub-state 1). */
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        /* A wall on that side: the same. */
        if (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE]) {
            f_SetActorAnimationIfChanged(a, 3, 4);
            a[0] = 2;
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        f_SetActorAnimationIfChanged(a, 7, 2);
        /* Aim up or down at Tomba too, 0x80 (11 degrees) at most. */
        S16_AT(a, 0x44) = 0x3000;
        a[6]++;
        {
            s16 m;
            s16 t = rush_pitch(a, g_TombaX, g_TombaY_s16, g_TombaZ);
            S16_AT(a, 0x6C) = t;
            m = __builtin_abs(t);
            if (m > 0x80) {
                m = 0x80;
            }
            if (t < 0) {
                S16_AT(a, 0x6C) = -m;
            } else {
                S16_AT(a, 0x6C) = m;
            }
        }
        break;
    case 1: /* turn and draw back, until the animation's marked frame */
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (a[0xBE] == 0) {
            g = U16_AT(a, 0x60);
        } else {
            g = U16_AT(a, 0x60) + 0x800;
        }
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x80);
        if (U16_AT(*(u8 **)(a + 0x38), 2) & 0x8000) {
            f_SetActorAnimationIfChanged(a, 8, 5);
            S16_AT(a, 0x40) = 0x28;
            a[6]++;
            D_1F800250 = 1;
            /* Off he goes: from now on he hurts (D_1F800250). */
            f_SpawnTransientEffect(D_8011AA0C[g_GameState.area - 10], 0);
            f_PlaySoundEffect(0x82, 0, 0);
        }
        break;
    case 2: /* rushing */
        s = (rcos(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
        c = (rsin(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
        if (a[0xBE] != 0) {
            s = -s;
        }
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * s;
        S32_AT(a, 0x30) += c << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * s;
        /* Test for walls at two heights, and for the ground. */
        if (a[0x5F] == 0) {
            s16 h = (S16_AT(a, 0x86) - S16_AT(a, 0x84)) / 2;
            s16 q = S16_AT(a, 0x84) / 2;
            s16 d = U16_AT(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U16_AT(a, 0x60);
            } else {
                ang = U16_AT(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        if (f_ResolveActorAreaPlanePositionAndDirection(a) < 0) {
            S16_AT(a, 0x40) = 1;
        }
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U16_AT(a, 0x60);
            } else {
                ang = U16_AT(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        /* 40 frames, or a wall. */
        if (--S16_AT(a, 0x40) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE])) {
            a[6]++;
        }
        /* Spin with the speed on some frames of the animation, turn to the front on the others. */
        if (U16_AT(*(u8 **)(a + 0x38), 2) != 0) {
            U16_AT(a, 0x56) -= __builtin_abs(S16_AT(a, 0x44) >> 4);
            break;
        }
        if (a[0xBE] == 0) {
            g = U16_AT(a, 0x60);
        } else {
            g = U16_AT(a, 0x60) + 0x800;
        }
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x40);
        break;
    case 3: /* braking, with the same tests */
        s = (rcos(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
        c = (rsin(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
        if (a[0xBE] != 0) {
            s = -s;
        }
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * s;
        S32_AT(a, 0x30) += c << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * s;
        if (a[0x5F] == 0) {
            s16 h = (S16_AT(a, 0x86) - S16_AT(a, 0x84)) / 2;
            s16 q = S16_AT(a, 0x84) / 2;
            s16 d = U16_AT(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U16_AT(a, 0x60);
            } else {
                ang = U16_AT(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        f_ResolveActorAreaPlanePositionAndDirection(a);
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U16_AT(a, 0x60);
            } else {
                ang = U16_AT(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        {
            s16 m = __builtin_abs(S16_AT(a, 0x44)) - 0x200;
            if (m < 0) {
                a[6]++;
                m = 0;
                D_1F800250 = 0;
            }
            if (S16_AT(a, 0x44) < 0) {
                S16_AT(a, 0x44) = -m;
            } else {
                S16_AT(a, 0x44) = m;
            }
        }
        if (U16_AT(*(u8 **)(a + 0x38), 2) != 0) {
            U16_AT(a, 0x56) -= __builtin_abs(S16_AT(a, 0x44) >> 4);
            break;
        }
        if (a[0xBE] == 0) {
            g = U16_AT(a, 0x60);
        } else {
            g = U16_AT(a, 0x60) + 0x800;
        }
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x40);
        break;
    case 4: /* stopped: rush again, or rest in one of two ways */
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (S16_AT(a, 0x64) == 4) {
            S16_AT(a, 0x64) = 3;
            a[6] = 0;
            break;
        }
        if (rand() & 0x40) {
            f_SetActorAnimationIfChanged(a, 0, 5);
            a[5] = 0;
        } else {
            a[5] = 4;
        }
        a[6] = 0;
        S16_AT(a, 0x64) = 0;
        break;
    }
}

/* Runs a timed Evil Pig animation and sound state while facing Tomba, interrupting on overlap and otherwise
 * returning to attack selection. */
void f_UpdateEvilPigTauntState(u8 *a)
{
    s32 s;
    if (g_UsingItem != 0) {
        return;
    }
    switch (s = a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 0xB, 4);
        f_PlaySoundEffect(0x8A, 0, 0);
        *(s16 *)(a + 0x40) = 0x5A;
        a[6]++;
        break;
    case 1:
        if (*(s16 *)(a + 0x40) < 0x1E && f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = s;
            a[6] = s;
            a[7] = 0;
            break;
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            f_SetActorAnimationIfChanged(a, 0, 0xA);
            a[5] = 0;
            a[6] = 0;
            *(s16 *)(a + 0x64) = 0;
        }
        *(s16 *)(a + 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), *(s16 *)(a + 0x56), 0x80);
        break;
    }
}

typedef struct {
    u16 lo;
    s16 hi;
} Half;
extern s16 D_1F800240;
extern s16 D_1F800244;
extern u16 g_CameraYaw;
extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 g_CameraState_u8Array[];
/* Handles Pig/Tomba collision, damage, camera focus, scripted movement, control locks, model scaling, and
 * handoff to the capture controller. */
void f_UpdateEvilPigHitAndCaptureState(u8 *a, Tomba *tomba)
{
    Half v[3];
    s32 s, c;
    s16 v44;

    /* What was done to him: 1 Tomba has hold of him, 3 Tomba threw him, anything else a weapon hit him. +0x6E
     * counts the times he must still be put in the bag. */
    switch (a[5]) {
    case 0: /* hit: knocked back, vanishes and comes back somewhere else */
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        switch (a[6]) {
        case 0: /* away from the hit, or from Tomba's side for kind 2 */
            {
                u8 *g = (u8 *)&g_SceneState_Pos;
                if (g[0x39] != 0) {
                    g[1] = 0;
                    g[0x39] = 0;
                }
            }
            a[0] = 8;
            D_1F800246_u8 = 0;
            a[0x5E] = 0;
            D_1F800250 = 0;
            if (a[5] == 2) {
                if (tomba->facing != 0) {
                    a[0xBE] = 0;
                    S16_AT(a, 0x44) = -0x1000;
                } else {
                    a[0xBE] = 1;
                    S16_AT(a, 0x44) = 0x1000;
                }
            } else if (f_TestWrappedAngleSide(S16_AT(a, 0x60), a[0x2B] << 4, 0) != 0) {
                a[0xBE] = 0;
                S16_AT(a, 0x44) = -0x1000;
            } else {
                a[0xBE] = 1;
                S16_AT(a, 0x44) = 0x1000;
            }
            S16_AT(a, 0x4A) = -0x3400;
            a[6]++;
            f_SetActorAnimationIfChanged(a, 9, 4);
            f_ApplyActorOrientationToRotation(a, 0);
            break;
        case 1: /* going up; turns see-through at the top */
            if ((S16_AT(a, 0x4A) += 0x360) > 0) {
                a[0x18] = a[0x19] = a[0x1A] = 0x80;
                a[6]++;
                a[0xD] |= 2;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorAlongVelocity(a, 1);
            if (a[0x5F] == 0) {
                s16 h = (S16_AT(a, 0x86) - S16_AT(a, 0x84)) / 2;
                s16 q = S16_AT(a, 0x84) / 2;
                s16 d = U16_AT(a, 0x80);
                s16 ang;
                if (a[0xBE] == 0) {
                    ang = U16_AT(a, 0x60);
                } else {
                    ang = U16_AT(a, 0x60) + 0x800;
                }
                if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                    a[0x5F] = a[0xBE] + 2;
                }
            }
            f_ResolveActorAreaPlanePositionAndDirection(a);
            f_ApplyActorOrientationToRotation(a, 0);
            break;
        case 2: /* falling and fading out, then on to his next attack (from step 3 of the relocation) */
            S16_AT(a, 0x4A) += 0x360;
            if (S16_AT(a, 0x4A) > 0x3000) {
                S16_AT(a, 0x4A) = 0x3000;
            }
            f_AdvanceActorSkeletalAnimation(a);
            f_AdvanceActorAlongVelocity(a, 1);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (a[0x5F] == 0) {
                s16 h = (S16_AT(a, 0x86) - S16_AT(a, 0x84)) / 2;
                s16 q = S16_AT(a, 0x84) / 2;
                s16 d = U16_AT(a, 0x80);
                s16 ang;
                if (a[0xBE] == 0) {
                    ang = U16_AT(a, 0x60);
                } else {
                    ang = U16_AT(a, 0x60) + 0x800;
                }
                if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                    a[0x5F] = a[0xBE] + 2;
                }
            }
            f_ResolveActorAreaPlanePositionAndDirection(a);
            f_ApplyActorOrientationToRotation(a, 0);
            a[0x19] = a[0x1A] = (a[0x18] -= 0x10);
            if (a[0x18] == 0) {
                a[1] = 2;
                a[0] = 2;
                a[0x2B] = 0;
                a[4] = 1;
                S16_AT(a, 0x40) = 0x3C;
                f_SelectNextEvilPigAttack(a);
                a[5] = 1;
                a[6] = 3;
                a[7] = 0;
                S16_AT(a, 0x54) = 0;
                S16_AT(a, 0x58) = 0;
            }
            break;
        }
        break;
    case 1: /* held by Tomba */
        switch (a[6]) {
        case 0: /* the bag wakes up (D_1F800246) */
            S16_AT(a, 0x80) = 0x64;
            S16_AT(a, 0x82) = 0xC8;
            if (g_GameState.area == 0xD) {
                S16_AT(a, 0x84) = 0x10E;
                S16_AT(a, 0x86) = 0x208;
            } else {
                S16_AT(a, 0x84) = 0x64;
                S16_AT(a, 0x86) = 0xC8;
            }
            D_1F800250 = 0;
            D_1F800246_u8 = 1;
            f_SetActorAnimation(a, 5, 4);
            a[6]++;
            f_PlaySoundEffect(0x87, 0, 0);
            S16_AT(a, 0x40) = 0x5A;
             
        case 1: /* he can be held for 90 frames */
            if (S16_AT(a, 0x40) == 0) {
                if (g_GameState.area == 0xF) {
                    f_PlaySoundEffect(0x8C, 0, 0);
                }
                /* Thrown or dropped in time. */
                if (U16_AT(tomba, 0x4) != 0x301 || (tomba->subState == 3 && tomba->step >= 3)) {
                    a[6]++;
                } else if (tomba->flags == 1 && tomba->subState == 3 && tomba->step < 3) {
                    /* Too late: he breaks free and hurts Tomba. */
                    S16_AT(a, 0x2E) = tomba->x;
                    S16_AT(a, 0x36) = tomba->z;
                    {
                        u8 e = tomba->zone;
                        S16_AT(a, 0x58) = 0;
                        a[0] = 8;
                        a[0x2A] = e;
                    }
                    tomba->hitAngle = tomba->planeYaw >> 4;
                    if (f_TryApplyTombaActorDamage(tomba, a, 1, 1) == 0) {
                        tomba->state = 2;
                        tomba->subState = 2;
                        tomba->step = 0;
                        tomba->subStep = 0;
                        tomba->recoveryTimer = 0x78;
                    }
                }
            } else {
                S16_AT(a, 0x40)--;
            }
             
        case 2: /* Tomba turns to face the bag, whose place is D_1F800240 / 242 / 244 */
        {
            s16 r = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, D_1F800240, D_1F800244), S16_AT(a, 0x56), 0x80);
            s16 x = D_1F800240;
            S16_AT(a, 0x56) = r;
            tomba->rotY = r;
            v[0].hi = x;
            v[1].hi = tomba->y;
            v[2].hi = D_1F800244;
        }
            f_SetCameraFocusPosition(v);
            break;
        }
        break;
    case 3: /* thrown */
        switch (a[6]) {
        case 0: /* he always flies towards the bag, for 90 frames at most */
            D_1F800250 = 0;
            a[0] = 4;
            MEMBER_AT(s16, a, 0x80) = 0x64;
            MEMBER_AT(s16, a, 0x82) = 0xC8;
            MEMBER_AT(s16, a, 0x84) = 0x64;
            MEMBER_AT(s16, a, 0x86) = 0xC8;
            a[0x2B] = 0;
            {
                u8 *g = (u8 *)&g_SceneState_Pos;
                g[0x39] = 1;
                g[1] = 1;
            }
            D_1F800246_u8 = 2;
            tomba->rotY = S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, D_1F800240, D_1F800244), S16_AT(a, 0x56), 0x80);
            f_SetActorAnimation(a, 6, 4);
            a[6]++;
            v[0].hi = D_1F800240;
            v[1].hi = tomba->y;
            v[2].hi = D_1F800244;
            f_SetCameraFocusPosition(v);
            S16_AT(a, 0x44) = 0x40;
            S16_AT(a, 0x40) = 0x5A;
            if (((((0xC00 - g_CameraYaw) & 0xFFF) - U16_AT(a, 0x56)) & 0xFFF) < 0x800) {
                S16_AT(a, 0x6A) = 0x200;
            } else {
                S16_AT(a, 0x6A) = -0x200;
            }
            break;
        case 1: /* rolling in the air */
            S16_AT(a, 0x58) = (U16_AT(a, 0x58) + 0x200) & 0xFFF;
            s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 12;
            c = rsin(S16_AT(a, 0x56));
            S16_AT(a, 0x2E) += s;
            S16_AT(a, 0x36) += -(c * S16_AT(a, 0x44)) >> 12;
            if (a[0x2B] == 0) {
                f_UpdateEvilPigBattleCameraTracking2(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
            }
            /* He hit something, or he missed. */
            if (a[0x5E] != 0) {
                D_1F800246_u8 = 0;
                a[6] = 4;
                a[7] = 0;
            } else if (S16_AT(a, 0x40) == 0) {
                a[0] = 8;
                a[6] = 7;
                a[7] = 0;
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 2: /* being swallowed: shrinks and spins */
        {
            s16 t;
            s16 k;
            s32 m;
            S16_AT(a, 0xB8) -= 0x80;
            if (S16_AT(a, 0xB8) < 0xC00) {
                S16_AT(a, 0xB8) = 0xC00;
            }
            t = S16_AT(a, 0x6A);
            m = __builtin_abs(t) + 0x20;
            k = m;
            {
                s16 bb = S16_AT(a, 0xB8);
                s16 r58 = (U16_AT(a, 0x58) + 0x200) & 0xFFF;
                S16_AT(a, 0xBA) = bb;
                S16_AT(a, 0xBC) = bb;
                S16_AT(a, 0x58) = r58;
            }
            if ((s16)m > 0x380) {
                k = 0x380;
            }
            if (t < 0) {
                S16_AT(a, 0x6A) = -k;
            } else {
                S16_AT(a, 0x6A) = k;
            }
            f_UpdateEvilPigBattleCameraTracking2(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
            break;
        }
        case 3: /* inside the bag, out of sight */
            a[1] = 2;
            S16_AT(a, 0xB8) = 0x1000;
            S16_AT(a, 0xBA) = 0x1000;
            S16_AT(a, 0xBC) = 0x1000;
            f_UpdateEvilPigBattleCameraTracking2(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
            break;
        case 4: /* bounced off something (4), or spat out of the bag (6): falls and fades out */
        case 6:
            if (a[6] == 6) {
                f_UpdateEvilPigBattleCameraTracking2(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
            }
            f_SetCameraFocusPosition(a + 0x2C);
            switch (a[7]) {
            case 0:
                if (a[6] == 4) {
                    S16_AT(a, 0x4A) = -0x1000;
                    S16_AT(a, 0x44) = -0x1400;
                    S16_AT(a, 0x50) = 0x200;
                    f_PlaySoundEffect(0xE, 0, 0);
                } else {
                    S16_AT(a, 0x44) = -0x3000;
                    S16_AT(a, 0x4A) = 0;
                    S16_AT(a, 0x50) = 0x40;
                }
                S16_AT(a, 0x40) = 0x10;
                a[7]++;
                goto end;
            case 1:
                S16_AT(a, 0x58) -= 0x200;
                if ((S16_AT(a, 0x4A) += S16_AT(a, 0x50)) > 0) {
                    a[0x18] = a[0x19] = a[0x1A] = 0x80;
                    a[7]++;
                    a[0xD] |= 2;
                }
                break;
            case 2:
                a[0x19] = a[0x1A] = (a[0x18] -= 8);
                if (--S16_AT(a, 0x40) == 0) {
                    if (a[6] == 6) {
                        D_1F800246_u8 = 0;
                        /* The Water Pig's second time starts a scene. */
                        if (g_GameState.area == 0xE && S16_AT(a, 0x6E) == 1) {
                            g_ScriptedInteractionMode = 2;
                            g_Area0SpawnedIndexedPickupMask = 1;
                            a[6] = 9;
                        } else {
                            a[6] = 5;
                        }
                    } else {
                        a[6] = 5;
                    }
                    a[7] = 0;
                }
                S16_AT(a, 0x58) -= 0x200;
                S16_AT(a, 0x4A) += 0x200;
                if (S16_AT(a, 0x4A) > 0x2000) {
                    S16_AT(a, 0x4A) = 0x2000;
                }
                break;
            default:
                goto end;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            S32_AT(a, 0x2C) += (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            S32_AT(a, 0x34) -= (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            break;
        case 5: /* back to the fight, as after a hit */
            a[0x2B] = 0;
            a[1] = 2;
            f_SelectNextEvilPigAttack(a);
            S16_AT(a, 0x40) = 0x5A;
            a[4] = 1;
            a[5] = 1;
            a[0] = 2;
            a[6] = 3;
            a[7] = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            break;
        case 7: /* missed: rolls on, slower and slower, until he is upright */
        {
            s32 t;
            f_SetCameraFocusPosition(a + 0x2C);
            S16_AT(a, 0x44) -= 8;
            if (S16_AT(a, 0x44) < 0x10) {
                S16_AT(a, 0x44) = 0x10;
            }
            t = (U16_AT(a, 0x58) + (U16_AT(a, 0x44) << 3)) & 0xFFF;
            S16_AT(a, 0x58) = t;
            if (S16_AT(a, 0x44) == 0x10 && (u32)((t + 0x80) & 0xFFF) < 0x101) {
                S16_AT(a, 0x58) = 0;
                a[6]++;
            }
            s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 12;
            c = rsin(S16_AT(a, 0x56));
            S16_AT(a, 0x2E) += s;
            S16_AT(a, 0x36) += -(c * S16_AT(a, 0x44)) >> 12;
            break;
        }
        case 8: /* back to the fight from there */
            D_1F800246_u8 = 0;
            a[1] = 2;
            a[0x2B] = 0;
            a[0] = 0xA;
            f_SelectNextEvilPigAttack(a);
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x58) = 0;
            break;
        case 9: /* wait for that scene to end */
            a[1] = 2;
            if (g_Area0SpawnedIndexedPickupMask == 0x80) {
                a[6] = 5;
                a[7] = 0;
            }
            break;
        }
        break;
    }
/* Contacts last one frame. While active is 0 he is drawn from here. */
end:
    a[0x5E] = 0;
    a[0x29] = 0;
    a[0x5F] = 0;
    if (a[1] == 0) {
        f_QueueClass2Or9ActorForRender(a);
        a[1] = 1;
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

extern u8 *D_1F80024C_u8Ptr;
extern u8 *D_1F800260_u8Ptr;
extern u16 g_GroundYaw;
extern u16 g_GroundPitch;
/* Tracks the linked Evil Pig, queries the arena floor, derives shadow position and scale from height, and
 * retires with its owner. */
void f_UpdateEvilPigShadowActor(Actor *actor)
{
    u8 *p = actor->linked;
    s32 r, v;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->rotX = 0;
        if (*(u16 *)(p + 0xB8) == 0x800) {
            actor->timer = 0x50;
            actor->timer2 = 0x6E;
        } else {
            actor->timer = 0xA0;
            actor->timer2 = 0xDC;
        }
        actor->unk0E = 0;
        actor->hitAngle = 0;
        actor->animation = 0;
        break;
    case 1:
        if (D_1F80024C_u8Ptr != p && D_1F800260_u8Ptr == 0) {
            actor->state = 3;
            break;
        }
        if ((S32_AT(p, 0) & 0xFF0C) != 0x100) {
            break;
        }
        POS_X(actor) = S32_AT(p, 0x2C);
        POS_Y(actor) = S32_AT(p, 0x30);
        POS_Z(actor) = S32_AT(p, 0x34);
        actor->zone = p[0x2A];
        r = f_QueryActorTerrainSurface(actor, actor->y);
        if (r == 1 && actor->y <= g_GroundHeight_s16) {
            s16 y = g_GroundHeight_s16;
            s16 x = actor->x;
            s16 z = actor->z;
            u16 c0 = g_GroundYaw;
            u16 c1 = g_GroundPitch;
            actor->velY = y;
            actor->active = r;
            actor->velX = x;
            actor->velZ = z;
            actor->rotY = c0;
            actor->rotZ = c1;
        } else {
            actor->active = 0;
        }
        if (actor->active == 0) {
            break;
        }
        v = 0x80 - ((actor->velY - S16_AT(p, 0x32)) >> 4);
        actor->unk4E = v;
        if (v < 0) {
            actor->unk4E = 0;
            actor->active = 0;
        } else if (v > 0x80) {
            actor->unk4E = 0x80;
        }
        v = 0x100 - ((actor->velY - S16_AT(p, 0x32)) >> 4);
        actor->unk50 = v;
        if (v < 0) {
            actor->unk50 = 0;
            actor->active = 0;
        } else if (v > 0x100) {
            actor->unk50 = 0x100;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_TombaCutsceneControl;
extern u8 g_InteriorTransitionGate;
extern u8 D_801175EC[];
extern s16 D_80119704[];
extern s32 g_EvilPigBagItemsByArea[];
void f_UpdateEvilPigBagDisplayActor();
/* Runs the pre-fight Tomba presentation, creates the indexed Pig Bag actor, removes item 0x17..0x1C with its
 * native message, and advances the battle camera. */
void f_UpdateEvilPigBagOfferingSequence(u8 *a)
{
    Tomba *pl = g_Tomba;
    Actor *e;
    s16 *t;

    switch (a[6]) {
    case 0:
        pl->subState = 0x22;
        pl->step = 2;
        f_SetTombaAnimationIfChanged(pl, 0x73, 0);
        e = f_AllocateActor(0, 1, 3, 0x21);
        if (e != NULL) {
            e->callback = f_UpdateEvilPigBagDisplayActor;
        }
        *(u8 **)(a + 0x14) = e;
        a[6]++;
        break;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            pl->step = 0;
            f_RemoveItemWithMessage(g_EvilPigBagItemsByArea[g_GameState.area - 10], 1);
        }
        break;
    case 2:
        if (g_TombaCutsceneControl != 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(pl, 0xEA, 2);
            pl->step = 0;
        }
        break;
    case 3:
        if (g_TombaCutsceneControl != 0) {
            a[6]++;
            (*(u8 **)(a + 0x14))[5] = 1;
            S16_AT(a, 0x40) = 10;
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            pl->step = 0;
            f_SetTombaAnimationIfChanged(pl, 2, 5);
        }
        break;
    case 5:
        if (g_TombaCutsceneControl != 0) {
            a[6]++;
            pl->step = 0;
            S16_AT(a, 0x40) = 100;
        }
        break;
    case 6:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            pl->step = 0;
            f_SetTombaAnimationIfChanged(pl, 1, 5);
            S16_AT(a, 0x40) = 20;
        }
        break;
    case 7:
        if (S16_AT(a, 0x40) == 0) {
            if (g_TombaCutsceneControl != 0) {
                a[6]++;
                pl->step = 0;
            }
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    case 8:
        if (g_CameraState_u8Array[0x64] != 7) {
            a[6] = 0;
            S16_AT(a, 0x6A) = 0;
            a[5]++;
            f_SetCameraTransform(g_CameraState_u8Array, D_801175EC);
            t = &D_80119704[S16_AT(a, 0x6A) * 3];
            U16_AT(a, 0x2E) = t[0];
            U16_AT(a, 0x32) = t[1];
            U16_AT(a, 0x36) = t[2];
            S16_AT(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

extern s16 g_FreeModelPartCount;
void f_UpdateEarthEvilPigDetachedPartsActor(u8 *a);
void *f_AllocateActorModelPart();
/* Allocates a three-part Earth Pig attack actor, copies selected model parts and transforms from the Pig,
 * temporarily detaches two source model resources, and publishes the active-parts flag. */
u8 *f_SpawnEarthEvilPigDetachedPartsActor(AreaPartsOwner *a)
{
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);
    s32 i;
    u8 *q;
    u8 *g;

    if (p == NULL) {
        return NULL;
    }
    p[2] = 0x29;
    p[0x1A] = 0x80;
    p[0x19] = 0x80;
    p[0x18] = 0x80;
    p[3] = 0;
    p[0x1B] = 0;
    p[0xD] |= 1;
    MEMBER_AT(void *, p, 0x1C) = f_UpdateEarthEvilPigDetachedPartsActor;
    if (g_FreeModelPartCount < 3) {
        p[4] = 3;
        return NULL;
    }
    D_1F80025B = 1;
    p[9] = 3;
    p[8] = 3;
    U16_AT(p, 0x2E) = U16_AT(a->parts[7], 0x2C);
    U16_AT(p, 0x32) = U16_AT(a->parts[7], 0x30);
    U16_AT(p, 0x36) = U16_AT(a->parts[7], 0x34);
    S16_AT(p, 0x8A) = -0x32;
    S16_AT(p, 0x54) = 0;
    S16_AT(p, 0x56) = 0;
    S16_AT(p, 0x58) = 0;
    S16_AT(p, 0x88) = 0;
    S16_AT(p, 0x8C) = 0;
    S16_AT(p, 0xB8) = 0x1000;
    S16_AT(p, 0xBA) = 0x1000;
    S16_AT(p, 0xBC) = 0x1000;
    for (i = 0; i < p[9]; i++) {
        q = ((AreaPartsOwner *)p)->parts[i] = f_AllocateActorModelPart();
        if (i == 0) {
            S16_AT(q, 6) = -1;
            S16_AT(q, 0) = 0;
            S16_AT(q, 2) = 0;
            S16_AT(q, 4) = 0;
        } else {
            S16_AT(q, 6) = 0;
            U16_AT(q, 0) = U16_AT(a->parts[i + 8], 0);
            U16_AT(q, 2) = U16_AT(a->parts[i + 8], 2);
            U16_AT(q, 4) = U16_AT(a->parts[i + 8], 4);
        }
        U16_AT(q, 0x38) = U16_AT(a->parts[i + 8], 0x38);
        U16_AT(q, 0x3A) = U16_AT(a->parts[i + 8], 0x3A);
        U16_AT(q, 0x3C) = U16_AT(a->parts[i + 8], 0x3C);
        S16_AT(q, 8) = 0;
        S16_AT(q, 0xA) = 0;
        S16_AT(q, 0xC) = 0;
        S32_AT(q, 0x40) = S32_AT(a->parts[i + 8], 0x40);
    }
    g = (u8 *)g_SceneState;
    S32_AT(((AreaPartsOwner *)p)->parts[1], 0x40) = S32_AT(g, 0x5C);
    S32_AT(((AreaPartsOwner *)p)->parts[2], 0x40) = 0;
    S32_AT(g, 0x58) = S32_AT(*(u8 **)((u8 *)a + 0xE0), 0x40);
    S32_AT(g, 0x60) = S32_AT(*(u8 **)((u8 *)a + 0xE8), 0x40);
    S32_AT(*(u8 **)((u8 *)a + 0xE0), 0x40) = 0;
    S32_AT(*(u8 **)((u8 *)a + 0xE8), 0x40) = 0;
    return p;
}

extern u8 D_1F800259;
extern u8 D_800E807E;
u8 *f_SpawnFallingStalactiteActor(s32 a);
static inline void fe5ec_spin(Actor *actor)
{
    actor->unk50 += 0x20;
    if (actor->unk50 > 0x200) {
        actor->unk50 = 0x200;
    }
    actor->rotY += actor->unk50;
    actor->velY += actor->unk50;
    if (actor->velY > 0x800) {
        actor->velY = 0;
        f_PlaySoundEffect(0x8B, 0, 0);
    }
    actor->y -= actor->unk50 >> 4;
}
/* Raises and rotates the detached Earth Pig model parts, updates their transforms, then retires the actor and
 * dispatches four indexed cleanup effects after its presentation ends. */
void f_UpdateEarthEvilPigDetachedPartsActor(u8 *a)
{
    s8 *g;
    s32 s;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        S16_AT(a, 0x50) = 0;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x40) = 0x14;
    case 1:
        if (f_TestPointVisibilityAndQueueActor(a, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - 0x12C), S16_AT(a, 0x36)) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        if (D_1F800259 != 0 || (g = g_SceneState, g[5] != 0)) {
            a[0] = 2;
            a[4] = 2;
            D_800E807E = 0;
            break;
        }
        s = a[5];
        switch (s) {
        case 0:
            if (((u8 *)g)[1] != 0) {
                break;
            }
            fe5ec_spin(a);
            if (--S16_AT(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 1:
            if (((u8 *)g)[1] != 0) {
                break;
            }
            fe5ec_spin(a);
            if (a[1] == 0) {
                a[5]++;
                D_800E807E = s;
                S16_AT(a, 0x40) = 0x1E;
            }
            break;
        case 2:
            a[1] = 0;
            if (--S16_AT(a, 0x40) == 0) {
                a[4] = s;
                D_800E807E = 0;
                f_SpawnFallingStalactiteActor(0);
                f_SpawnFallingStalactiteActor(1);
                f_SpawnFallingStalactiteActor(2);
                f_SpawnFallingStalactiteActor(3);
            }
            break;
        }
        break;
    case 2:
    case 3:
        D_1F80025B = 0;
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_FileTable_u8Array[];
extern u8 D_8011AADC[];
extern u8 D_80125BCC[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
static inline s16 split_pitch(Actor *actor, s16 x, s16 y, s16 z)
{
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = x - actor->x;
    dy = y - actor->y;
    dz = z - actor->z;
    s2 = rcos(-actor->rotY);
    c2 = rsin(-actor->rotY);
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Lifecycle for each paired Earth Pig split actor: initializes a 19-part model, performs opposing
 * terrain-aware movement, handles hit/timeout states, converges the pair, emits E02/E04 effects, and
 * recombines control into one actor. */
void f_UpdateEarthEvilPigSplitActor(u8 *a)
{
    s32 s, c;
    s32 g;
    u8 *t;
    u8 *p;
    u8 *q;
    s32 v[3];

    switch (a[4]) {
    case 0: /* build one of the pair, half his size; a[3] says which: 0 the original, 1 the double */
        if (a[5] == 0) {
            t = g_FileTable_u8Array;
            if (f_InitializeMultiPartActorModel(a, 0x13, *(void **)(t + 0x48), D_8011AADC) != 0) {
                break;
            }
            S16_AT(a, 0x80) = 0x32;
            S16_AT(a, 0x82) = 0x64;
            S16_AT(a, 0x84) = 0x46;
            S16_AT(a, 0x86) = 0xAA;
            S16_AT(a, 0xB8) = 0x800;
            S16_AT(a, 0xBA) = 0x800;
            S16_AT(a, 0xBC) = 0x800;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            a[0x1B] = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x54) = 0;
            a[1] = 0;
            a[0xD] |= 1;
            *(void **)(a + 0x3C) = *(void **)(t + 0x4C);
            *(void **)(a + 0x7C) = D_80125BCC;
            f_SetActorAnimation(a, 0, 0);
            f_ResolveActorAreaPlanePosition(a);
            f_ApplyAreaPlaneDirectionToActor(a);
            U16_AT(a, 0x60) = g_GroundYaw;
            U16_AT(a, 0x56) = g_GroundYaw;
            *(s32 *)(*(u8 **)(a + 0xE0) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xE4) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xE8) + 0x40) = 0;
            a[0] = 1;
            a[5] = 1;
            S16_AT(a, 0x40) = 1;
            a[4]++;
            p = f_AllocateActorRecordByType(0, 6, 1);
            if (p != NULL) {
                *(void **)(p + 0x1C) = f_UpdateEvilPigShadowActor;
                p[0xB] = 0x20;
                *(u8 **)(p + 0x10) = a;
                *(void **)(p + 0x18) = D_8002AB5C;
                p[0x28] |= 0x80;
            }
            a[0x2B] = 0;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[0x5F] = 0;
        } else {
            a[0] = 1;
            a[4]++;
            a[5] = 0;
            a[0x2B] = 0;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[0x5F] = 0;
        }
        break;
    case 1: /* running about */
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        if (g_UsingItem != 0) {
            break;
        }
        /* Stunned for some frames. */
        if (a[0x2B] != 0) {
            a[0x2B]--;
            break;
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0: /* rest, then choose the side Tomba is on */
            switch (a[6]) {
            case 0:
                f_SetActorAnimationIfChanged(a, 0, 0xA);
                if (rand() & 0x40) {
                    S16_AT(a, 0x40) = 0x14;
                } else {
                    S16_AT(a, 0x40) = 0x28;
                }
                a[6]++;
                break;
            case 1:
                if (--S16_AT(a, 0x40) == 0) {
                    a[5] = 1;
                    a[6] = 0;
                }
                if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
                    a[0xBE] = 1;
                } else {
                    a[0xBE] = 0;
                }
                if (a[0xBE] == 0) {
                    g = U16_AT(a, 0x60);
                } else {
                    g = U16_AT(a, 0x60) + 0x800;
                }
                S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x80);
                break;
            }
            break;
        case 1: /* rushing */
            switch (a[6]) {
            case 0: /* aim at Tomba, up or down as well */
                if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
                    a[0xBE] = 1;
                } else {
                    a[0xBE] = 0;
                }
                f_SetActorAnimationIfChanged(a, 7, 2);
                S16_AT(a, 0x44) = 0x4000;
                a[6]++;
                {
                    s16 m;
                    s16 t2 = split_pitch(a, g_TombaX, g_TombaY - a[3] * 300, g_TombaZ);
                    S16_AT(a, 0x6C) = t2;
                    m = __builtin_abs(t2);
                    if (m > 0x100) {
                        m = 0x100;
                    }
                    if (t2 < 0) {
                        S16_AT(a, 0x6C) = -m;
                    } else {
                        S16_AT(a, 0x6C) = m;
                    }
                }
                break;
            case 1: /* turn, until the animation's marked frame */
                if (a[0xBE] == 0) {
                    g = U16_AT(a, 0x60);
                } else {
                    g = U16_AT(a, 0x60) + 0x800;
                }
                S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x80);
                if (U16_AT(*(u8 **)(a + 0x38), 2) & 0x8000) {
                    f_SetActorAnimationIfChanged(a, 8, 5);
                    a[6]++;
                    if (rand() & 0x20) {
                        S16_AT(a, 0x40) = 0x19;
                    } else {
                        S16_AT(a, 0x40) = 0x28;
                    }
                    f_PlaySoundEffect(0x82, 0xC, 0);
                    S16_AT(a, 0x4A) = 0;
                }
                break;
            case 2: /* rush, weaving up and down; the two weave in opposite ways */
                s = (rcos(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
                c = (rsin(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
                if (a[0xBE] != 0) {
                    s = -s;
                }
                S32_AT(a, 0x2C) += S16_AT(a, 0x48) * s;
                S32_AT(a, 0x30) += c << 8;
                S32_AT(a, 0x34) += S16_AT(a, 0x4C) * s;
                S32_AT(a, 0x30) += rsin(S16_AT(a, 0x4A)) << 9;
                if (a[3] == 0) {
                    U16_AT(a, 0x4A) -= 0x80;
                } else {
                    U16_AT(a, 0x4A) += 0x100;
                }
                if (a[0x5F] == 0) {
                    s16 h = (S16_AT(a, 0x86) - S16_AT(a, 0x84)) / 2;
                    s16 q2 = S16_AT(a, 0x84) / 2;
                    s16 d = U16_AT(a, 0x80);
                    s16 ang;
                    if (a[0xBE] == 0) {
                        ang = U16_AT(a, 0x60);
                    } else {
                        ang = U16_AT(a, 0x60) + 0x800;
                    }
                    if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q2, ang) != 0) {
                        a[0x5F] = a[0xBE] + 2;
                    }
                }
                f_ResolveActorAreaPlanePositionAndDirection(a);
                if (a[0x29] == 0) {
                    s16 ang;
                    if (a[0xBE] == 0) {
                        ang = U16_AT(a, 0x60);
                    } else {
                        ang = U16_AT(a, 0x60) + 0x800;
                    }
                    a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84) + 0x50), ang);
                    if (a[0x29] != 0) {
                        a[0x29] &= 1;
                        if (a[0x29] != 0) {
                            a[0x29] |= 0x80;
                        }
                    }
                }
                if (--S16_AT(a, 0x40) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE])) {
                    a[6]++;
                }
                if (U16_AT(*(u8 **)(a + 0x38), 2) != 0) {
                    U16_AT(a, 0x56) -= __builtin_abs(S16_AT(a, 0x44) >> 4);
                    break;
                }
                if (a[0xBE] == 0) {
                    g = U16_AT(a, 0x60);
                } else {
                    g = U16_AT(a, 0x60) + 0x800;
                }
                S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x40);
                break;
            case 3: /* brake */
                s = (rcos(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
                c = (rsin(S16_AT(a, 0x6C)) * S16_AT(a, 0x44)) >> 12;
                if (a[0xBE] != 0) {
                    s = -s;
                }
                S32_AT(a, 0x2C) += S16_AT(a, 0x48) * s;
                S32_AT(a, 0x30) += c << 8;
                S32_AT(a, 0x34) += S16_AT(a, 0x4C) * s;
                S32_AT(a, 0x30) += rsin(S16_AT(a, 0x4A)) << 9;
                if (a[3] == 0) {
                    U16_AT(a, 0x4A) -= 0x80;
                } else {
                    U16_AT(a, 0x4A) += 0x100;
                }
                if (a[0x5F] == 0) {
                    s16 h = (S16_AT(a, 0x86) - S16_AT(a, 0x84)) / 2;
                    s16 q2 = S16_AT(a, 0x84) / 2;
                    s16 d = U16_AT(a, 0x80);
                    s16 ang;
                    if (a[0xBE] == 0) {
                        ang = U16_AT(a, 0x60);
                    } else {
                        ang = U16_AT(a, 0x60) + 0x800;
                    }
                    if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q2, ang) != 0) {
                        a[0x5F] = a[0xBE] + 2;
                    }
                }
                f_ResolveActorAreaPlanePositionAndDirection(a);
                if (a[0x29] == 0) {
                    s16 ang;
                    if (a[0xBE] == 0) {
                        ang = U16_AT(a, 0x60);
                    } else {
                        ang = U16_AT(a, 0x60) + 0x800;
                    }
                    a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84) + 0x50), ang);
                    if (a[0x29] != 0) {
                        a[0x29] &= 1;
                        if (a[0x29] != 0) {
                            a[0x29] |= 0x80;
                        }
                    }
                }
                {
                    s16 m = __builtin_abs(S16_AT(a, 0x44)) - 0x200;
                    if (m < 0) {
                        a[6]++;
                        m = 0;
                    }
                    if (S16_AT(a, 0x44) < 0) {
                        S16_AT(a, 0x44) = -m;
                    } else {
                        S16_AT(a, 0x44) = m;
                    }
                }
                if (U16_AT(*(u8 **)(a + 0x38), 2) != 0) {
                    U16_AT(a, 0x56) -= __builtin_abs(S16_AT(a, 0x44) >> 4);
                    break;
                }
                if (a[0xBE] == 0) {
                    g = U16_AT(a, 0x60);
                } else {
                    g = U16_AT(a, 0x60) + 0x800;
                }
                S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x40);
                break;
            case 4:
                f_SetActorAnimationIfChanged(a, 0, 6);
                if (rand() & 0x40) {
                    S16_AT(a, 0x40) = 1;
                } else {
                    S16_AT(a, 0x40) = 0xA;
                }
                a[6]++;
                break;
            case 5: /* and rest again */
                if (--S16_AT(a, 0x40) == 0) {
                    a[5] = 0;
                    a[6] = 0;
                }
                break;
            }
            break;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x5E] = 0;
        break;
    case 2: /* hit: held by Tomba (sub-state 1), or stunned for 150 frames */
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[5] == 1) {
            if (a[6] == 0) {
                a[0] = 2;
                a[6]++;
                f_PlaySoundEffect(0x87, 0, 0);
                f_SetActorAnimation(a, 5, 4);
            }
            break;
        }
        switch (a[6]) {
        case 0:
            S16_AT(a, 0x58) = 0;
            a[0] = 0xA;
            if (!(a[0x1B] & 0x40)) {
                f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC4), -0x32, 0);
                a[0x1B] |= 0x40;
            }
            S16_AT(a, 0x40) = 0x96;
            a[6]++;
            break;
        case 1: /* stunned; when both are at the same time they become one again */
            if (a[3] == 0 && *D_1F800260_u8Ptr == 0xA) {
                a[4] = 4;
                a[5] = 0;
                a[6] = 0;
                D_1F800260_u8Ptr[4] = 4;
                D_1F800260_u8Ptr[5] = 0;
                D_1F800260_u8Ptr[6] = 0;
                break;
            }
            if (--S16_AT(a, 0x40) == 0) {
                a[0x1B] = 0;
                a[0] = 1;
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
                a[0x2B] = 0;
            }
            break;
        }
        break;
    case 3: /* the double goes; the original only waits */
        if (a[3] != 0) {
            D_1F800260_u8Ptr = 0;
        }
        f_DestroyActor(a);
        break;
    case 4: /* joining */
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        if (a[3] == 0) {
            q = D_1F800260_u8Ptr;
            switch (a[5]) {
            case 0:
                S16_AT(a, 0x40) = 0x10;
                a[5]++;
                break;
            case 1: /* the original flies to the double */
                if (S16_AT(a, 0x40) != 0) {
                    f_ApproachFixedPosition3D(a + 0x2C, q + 0x2C, 0x100);
                    S16_AT(a, 0x40)--;
                    break;
                }
                if (f_ApproachFixedPosition3D(a + 0x2C, q + 0x2C, 0x180) != 0) {
                    a[0x2A] = q[0x2A];
                    a[0] = 2;
                    a[5]++;
                    f_PlaySoundEffect(0x2E, 0x12, 0x1E);
                    f_SpawnTransientEffectAtFixedPosition(0xE02, a + 0x2C, -0x64);
                    f_SpawnTransientEffectAtFixedPosition(0xE04, a + 0x2C, -0x64);
                    S16_AT(a, 0x40) = 0x10;
                    q[4] = 3;
                }
                break;
            case 2: /* and grows back to his full size */
                U16_AT(a, 0xB8) += 0x80;
                if (U16_AT(a, 0xB8) >= 0x1000) {
                    U16_AT(a, 0xB8) = 0x1000;
                }
                U16_AT(a, 0xBA) = U16_AT(a, 0xBC) = U16_AT(a, 0xB8);
                if (--S16_AT(a, 0x40) == 0) {
                    f_UpdateEarthEvilPigSplitState4_2(a);
                }
                break;
            }
        } else {
            switch (a[5]) {
            case 0: /* the double drops to a height near the ground and waits there */
                f_ResolveAreaPlaneSurfaceAngles(a);
                if (g_GroundHeight_s16 - 0x190 < S16_AT(a, 0x32)) {
                    S16_AT(a, 0x62) = g_GroundHeight_s16 - 0x190;
                } else {
                    S16_AT(a, 0x62) = S16_AT(a, 0x32);
                }
                a[5]++;
                break;
            case 1:
                *(u16 *)((u8 *)v + 2) = U16_AT(a, 0x2E);
                *(u16 *)((u8 *)v + 6) = U16_AT(a, 0x62);
                *(u16 *)((u8 *)v + 10) = U16_AT(a, 0x36);
                f_ApproachFixedPosition3D(a + 0x2C, v, 0xE0);
                break;
            }
        }
        break;
    }
}

extern u8 D_1F80025A;
/* Runs A0D attack state 5: waits for detached model resources to be available, faces the selected side, plays
 * animation 0x0C, creates the detached-parts actor at marker 0x1E, and returns to attack selection. */
void f_UpdateEarthEvilPigDetachedPartsAttack(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (*(s32 *)(*(u8 **)(a + 0xE0) + 0x40) == 0) {
            goto hit;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (a[0xBE] == 0) {
            k = U16_AT(a, 0x60);
        } else {
            k = U16_AT(a, 0x60) + 0x800;
        }
        k &= 0xFFF;
        t = f_StepWrappedAngleToward(k, S16_AT(a, 0x56), 0x100);
        S16_AT(a, 0x56) = t;
        if (t == k) {
            f_SetActorAnimationIfChanged(a, 0xC, 5);
            a[6]++;
        }
        break;
    case 2:
    {
        u16 w = U16_AT(*(u8 **)(a + 0x38), 2);
        if (w == 0x1E) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            S16_AT(a, 0x40) = w;
            f_SpawnEarthEvilPigDetachedPartsActor(a);
        }
        break;
    }
    case 3:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            S16_AT(a, 0x40) = 0x3C;
        }
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
        hit:
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            S16_AT(a, 0x64) = 0;
        }
        break;
    }
}

void f_UpdateEarthEvilPigSplitActor();
/* Runs A0D attack state 6: turns to one side, plays animation 0x0D, emits E02/E04 effects, creates the
 * partner actor, and converts the original Pig into the paired split lifecycle. */
void f_UpdateEarthEvilPigSplitAttack(u8 *a)
{
    s32 k;
    Actor *p;

    switch (a[6]) {
    case 0: /* which side Tomba is on */
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), *(s16 *)(a + 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
    case 1: /* turn to that side */
        if (g_UsingItem != 0) {
            break;
        }
        /* Tomba is upon it: the next attack at once */
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (a[0xBE] == 0) {
            k = *(u16 *)(a + 0x60) & 0xFFF;
        } else {
            k = (*(u16 *)(a + 0x60) + 0x800) & 0xFFF;
        }
        *(s16 *)(a + 0x56) = f_StepWrappedAngleToward(k, *(s16 *)(a + 0x56), 0x100);
        if (*(s16 *)(a + 0x56) == k) {
            f_SetActorAnimationIfChanged(a, 0xD, 5);
            a[6]++;
        }
        break;
    case 2: /* the movement; at its end the two effects */
        if (g_UsingItem != 0) {
            break;
        }
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (a[0x79] == 1) {
            a[0] = 2;
            a[6]++;
            f_PlaySoundEffect(0x2E, 0x12, 0x1E);
            f_SpawnTransientEffectAtFixedPosition(0xE02, a + 0x2C, -0x64);
            f_SpawnTransientEffectAtFixedPosition(0xE04, a + 0x2C, -0x64);
            *(s16 *)(a + 0x40) = 0x10;
            *(s16 *)(a + 0x32) -= 0x96;
        }
        break;
    case 3: /* it gets smaller */
        *(u16 *)(a + 0xB8) -= 0x80;
        if (*(u16 *)(a + 0xB8) <= 0x800) {
            *(u16 *)(a + 0xB8) = 0x800;
        }
        {
            s16 t = *(u16 *)(a + 0xB8);
            *(s16 *)(a + 0xBC) = t;
            *(s16 *)(a + 0xBA) = t;
        }
        /* the second one appears, and this one becomes the first */
        if (--*(s16 *)(a + 0x40) == 0) {
            p = f_AllocateActor(a, 4, 2, 0x40);
            D_1F800260_u8Ptr = p;
            if (p != 0) {
                p->callback = &f_UpdateEarthEvilPigSplitActor;
                p->subtype = 1;
                p->x = *(s16 *)(a + 0x2E);
                p->y = *(s16 *)(a + 0x32) + 0x12C;
                p->z = *(s16 *)(a + 0x36);
                p->zone = a[0x2A];
                p->mirrored = a[0xBE];
                D_1F80025A++;
            }
            f_SetActorAnimationIfChanged(a, 0, 6);
            M2C_FIELD(a, M2C_UNK **, 0x1C) = &f_UpdateEarthEvilPigSplitActor;
            S8_AT(a, 2) = 0x40;
            S16_AT(a, 0x80) = 0x32;
            S16_AT(a, 0x82) = 0x64;
            S16_AT(a, 0x84) = 0x46;
            S16_AT(a, 0x86) = 0xAA;
            S8_AT(a, 4) = 0;
            S8_AT(a, 5) = 1;
            S8_AT(a, 6) = 0;
            S8_AT(a, 7) = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0xB8) = 0x800;
            S16_AT(a, 0xBA) = 0x800;
            S16_AT(a, 0xBC) = 0x800;
            S8_AT(a, 0x29) = 0;
            S8_AT(a, 3) = 0;
        }
        break;
    }
}

/* Runs A0D attack state 7 as a 150-tick facing and animation recovery state before returning to the shared
 * attack router. */
void f_UpdateEarthEvilPigRecoveryState(u8 *a)
{
    s32 k;
    switch (a[6]) {
    case 0:
        a[0] = 1;
        *(s16 *)(a + 0x40) = 0x96;
        a[6]++;
        f_SetActorAnimationIfChanged(a, 10, 6);
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), *(s16 *)(a + 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
    case 1:
        if (a[0xBE] == 0) {
            k = *(u16 *)(a + 0x60) & 0xFFF;
        } else {
            k = (*(u16 *)(a + 0x60) + 0x800) & 0xFFF;
        }
        *(s16 *)(a + 0x56) = f_StepWrappedAngleToward(k, *(s16 *)(a + 0x56), 0x80);
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            *(s16 *)(a + 0x64) = 0;
        }
        break;
    }
}

extern s32 D_800BF864;
extern u8 D_8011AA24[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
static inline void set_state(Actor *actor, void *fn)
{
    actor->callback = fn;
    actor->restAnimation = 0;
    actor->subState = 0;
    f_SetActorAnimation(actor, 0, 0);
}
/* Main A0D Earth Evil Pig lifecycle. Initializes the Pig and shadow, runs first-entry presentation,
 * dispatches shared and Earth-specific attacks, and routes collision into capture logic. */
void f_UpdateEvilPigBattleActor(u8 *a)
{
    Tomba *pl = g_Tomba;
    u8 *t;
    u8 *p;

    switch (a[4]) {
    case 0: /* build him */
        switch (a[5]) {
        case 0:
            t = g_FileTable_u8Array;
            if (f_InitializeMultiPartActorModel(a, 0x13, *(void **)(t + 0x48), D_8011AADC) != 0) {
                break;
            }
            S16_AT(a, 0x80) = 0x64;
            S16_AT(a, 0x82) = 0xC8;
            S16_AT(a, 0x84) = 0xAA;
            S16_AT(a, 0x86) = 0x1A4;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            a[0x1B] = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x40) = 0;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[1] = 0;
            a[0xD] |= 1;
            D_1F80024C_u8Ptr = a;
            p = f_AllocateActorRecordByType(0, 6, 1);
            if (p != NULL) {
                *(void **)(p + 0x1C) = f_UpdateEvilPigShadowActor;
                p[0xB] = 0x20;
                *(u8 **)(p + 0x10) = a;
                *(void **)(p + 0x18) = D_8002AB5C;
                p[0x28] |= 0x80;
            }
            *(void **)(a + 0x3C) = *(void **)(t + 0x4C);
            D_800BF864 = *(s32 *)(*(u8 **)(a + 0xE4) + 0x40);
            *(s32 *)(*(u8 **)(a + 0xE4) + 0x40) = 0;
            /* The introduction is only for the first fight here. */
            if (D_800BFA1A & 8) {
                *(void **)(a + 0x7C) = D_80125BCC;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_80125BCC, D_8011AA24);
            set_state(a, f_UpdateEvilPigBattleIntroduction);
            break;
        case 1: /* ready to fight: he must be put in the bag this many times (+0x6E) */
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            S16_AT(a, 0x64) = 0;
            S16_AT(a, 0x66) = 0;
            S16_AT(a, 0x68) = 0;
            S16_AT(a, 0x6A) = 0;
            S16_AT(a, 0x6C) = 0;
            S16_AT(a, 0x6E) = 3;
            a[0x2A] = 0;
            f_SetActorAnimation(a, 0, 0);
            a[0] = 2;
            S16_AT(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            break;
        }
        break;
    case 1: /* fighting */
        a[1] = 1;
        S16_AT(a, 0x80) = 0x64;
        S16_AT(a, 0x82) = 0xC8;
        S16_AT(a, 0x84) = 0xAA;
        S16_AT(a, 0x86) = 0x1A4;
        /* Stunned for some frames. */
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem == 0) {
                f_AdvanceActorAnimationAndStoreCompletion(a);
            }
            switch (a[5]) {
            case 0: /* standing: choose the next attack */
                {
                    u8 *g = g_SceneState_u8Array;
                    if (((s8 *)g)[5] != 0 || g[1] != 0) {
                        break;
                    }
                }
                switch (a[6]) {
                case 0:
                    a[6]++;
                case 1:
                    f_SelectNextEvilPigAttack(a);
                    if (f_TestTombaOverlapsEvilPig(a) != 0) {
                        a[1] = 1;
                        a[0] = 2;
                        a[5] = 1;
                        a[6] = 1;
                        f_SetActorAnimationIfChanged(a, 3, 4);
                    }
                    a[7] = 0;
                    break;
                }
                S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x56), 0x80);
                break;
            case 1: /* vanish and appear somewhere else */
                f_UpdateEvilPigRelocationAttack(a);
                break;
            case 2: /* rush */
                f_UpdateEvilPigRushAttack(a);
                break;
            case 3:
                f_UpdateEvilPigTauntState(a);
                break;
            case 4: /* rest a while */
                if (g_UsingItem != 0) {
                    break;
                }
                switch (a[6]) {
                case 0:
                    f_SetActorAnimationIfChanged(a, 0xA, 4);
                    S16_AT(a, 0x40) = (rand() & 0x30) + 0x28;
                    a[6]++;
                    break;
                case 1:
                    if (--S16_AT(a, 0x40) == 0) {
                        f_SetActorAnimationIfChanged(a, 0, 0xA);
                        a[5] = 0;
                        a[6] = 0;
                        S16_AT(a, 0x64) = 0;
                    }
                    S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x56), 0x80);
                    break;
                }
                break;
            case 5:
                f_UpdateEarthEvilPigDetachedPartsAttack(a);
                break;
            case 6:
                f_UpdateEarthEvilPigSplitAttack(a);
                break;
            case 7:
                f_UpdateEarthEvilPigRecoveryState(a);
                break;
            }
        }
        /* Draw him; contacts last one frame. */
        if (a[1] != 0) {
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x5F] = 0;
        a[0x5E] = 0;
        a[0x29] = 0;
        break;
    case 2: /* hit, held or thrown */
        f_UpdateEvilPigHitAndCaptureState(a, pl);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateEvilPigBattleActor();
/* Runs the first-entry camera path and Pig Bag offering, restores the combat callback, and records Earth
 * battle-started bit 0x08. */
void f_UpdateEvilPigBattleIntroduction(Actor *actor)
{
    s16 *t;

    switch (actor->subState) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(actor);
        break;
    case 1:
        if (actor->unk6A != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_801175EC + actor->unk6A * 12);
            t = &D_80119704[actor->unk6A * 3];
            actor->x = t[0];
            actor->y = t[1];
            actor->z = t[2];
            actor->unk6A++;
            if (*(s16 *)(D_801175EC + actor->unk6A * 12) == 0) {
                actor->unk6A = -1;
            }
        }
        switch (actor->step) {
        case 0:
            actor->step++;
        case 1:
            actor->active = 1;
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
            if (actor->unk6A >= 0x159) {
                actor->step++;
                f_PlaySoundEffect(7, 0, 0);
            }
            break;
        case 2:
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
            if (actor->unk6A == -1) {
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 3:
            f_RunActorScriptInterpreter(actor);
            if ((s8)actor->scriptStatus <= 0) {
                actor->step++;
            }
            break;
        case 4:
        {
            u8 *g;
            actor->flags = 1;
            actor->callback = f_UpdateEvilPigBattleActor;
            actor->subState = 1;
            actor->step = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            g = (u8 *)&g_GameState;
            actor->rotZ = 0;
            g[0x1AA] |= 8;
            break;
        }
        }
        if (actor->active == 0) {
            f_TestAndQueueActorForRender(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    }
}

extern u8 *volatile D_1F800260;
s32 f_SpawnEarthEvilPigSplitActor(Actor *actor, s32 k)
{
    Actor *p = f_AllocateActor(actor, 4, 2, 0x40);
    D_1F800260 = p;
    if (p != 0) {
    p->callback = &f_UpdateEarthEvilPigSplitActor;
    p->subtype = k;
    p->x = actor->x;
    p->y = actor->y + 0x12C;
    p->z = actor->z;
    p->zone = actor->zone;
    p->mirrored = actor->mirrored;
    D_1F80025A++;
    return 1;
    }
    return 0;
}

void f_UpdateEvilPigBattleActor();
void f_UpdateEarthEvilPigSplitState4_2(Actor *actor) {
    M2C_FIELD(actor, M2C_UNK **, 0x1C) = (M2C_UNK *)f_UpdateEvilPigBattleActor;
    actor->variant = 0x68;
    actor->state = 1;
    actor->subState = 7;
    actor->radius = 0x64;
    actor->width = 0xC8;
    actor->heightOffset = 0xAA;
    actor->height = 0x1A4;
    actor->step = 0;
    actor->subStep = 0;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    actor->scaleX = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleZ = 0x1000;
    actor->onGround = 0;
    actor->tintCode = 0;
    actor->hitAngle = 0;
}

void f_InitializeEarthEvilPigSplit(void *arg0) {
    M2C_FIELD(arg0, M2C_UNK **, 0x1C) = &f_UpdateEarthEvilPigSplitActor;
    S8_AT(arg0, 2) = 0x40;
    S8_AT(arg0, 5) = 1;
    S16_AT(arg0, 0x80) = 0x32;
    S16_AT(arg0, 0x82) = 0x64;
    S16_AT(arg0, 0x84) = 0x46;
    S16_AT(arg0, 0x86) = 0xAA;
    S8_AT(arg0, 4) = 0;
    S8_AT(arg0, 6) = 0;
    S8_AT(arg0, 7) = 0;
    S16_AT(arg0, 0x58) = 0;
    S16_AT(arg0, 0x56) = 0;
    S16_AT(arg0, 0x54) = 0;
    S16_AT(arg0, 0xB8) = 0x800;
    S16_AT(arg0, 0xBA) = 0x800;
    S16_AT(arg0, 0xBC) = 0x800;
    S8_AT(arg0, 0x29) = 0;
    S8_AT(arg0, 3) = 0;
}

typedef struct { u8 a, b, c, d; } Ent;
void f_UpdateAreaEffect00(u8 *a)
{
    Ent *e;
    s32 i;
    u8 *base = a + 0x34;

    switch (a[4]) {
    case 0:
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            e[i].a = (rand() & 0x7F) + 0x20;
            e[i].b = rand();
            e[i].c = 0;
            e[i].d = 0xFF;
        }
        a[4] = 1;
        a[7] = 0x32;
    case 1:
        if (--a[7] == 0xFF) {
            a[4] = 2;
            break;
        }
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            e[i].c += 2;
            e[i].d -= ((rand() >> 10) & 3) + 2;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u32 *g_UiPrimitiveCursor_u32Ptr_2;
extern u32 *g_RenderOrderingTables;
void f_DrawAreaEffect00(u8 *a0)
{
    u8 *a = a0;
    u32 *p = g_UiPrimitiveCursor_u32Ptr_2;
    s16 v[4];
    Ent *e;
    s32 i;
    s32 r, s, c;
    u32 *ot;
    u32 d;
    u8 *base;

    f_SetEffectProjectionTransform(6);
    __asm__("" : "=r"(base) : "0"(a + 0x34)); /* retail: addiu v0 + move s2,v0 */
    e = (Ent *)base;
    for (i = 0; i < 0x15; i++) {
        r = e[i].c << 4;
        s = rcos(i * 0xC3) * e[i].b;
        c = rsin(i * 0xC3) * e[i].b;
        v[0] = S16_AT(a, 0x2C) + ((s * r) >> 19);
        v[2] = S16_AT(a, 0x30) + ((c * r) >> 19);
        v[1] = S16_AT(a, 0x2E) - ((rsin(r) * e[i].a) >> 8);
        gte_ldv0(v);
        gte_rtps();
        gte_stsxy(p + 2);
        d = e[i].d;
        do {
            p[1] = (d << 16) | ((d << 7) & 0x7F00) | (d >> 1) | 0x68000000;
        } while (0);
        ot = g_RenderOrderingTables;
        do {
            p[0] = *ot | 0x02000000;
        } while (0);
        do {
            do {
                *ot = (u32)p;
            } while (0);
        } while (0);
        p += 3;
    }
    g_UiPrimitiveCursor_u32Ptr_2 = p;
}

typedef struct {
    u8 a, b;
    s8 c;
    u8 d;
} E0A98;
void f_UpdateAreaEffect01(Actor *actor)
{
    E0A98 *q = (E0A98 *)((u8 *)&actor->zFrac);
    s32 i;

    switch (actor->state) {
    case 0:
        for (i = 0; i < 0x15; i++) {
            q[i].a = (rand() & 0x3F) + 0x40;
            q[i].b = (rand() & 0x3F) + 0x40;
            q[i].c = rand() & 0x7F;
            q[i].d = (rand() & 0x7F) + 0x40;
        }
        actor->state = 1;
        actor->x += 0x32;
        actor->y -= actor->y >> 2;
    case 1:
        for (i = 0; i < 0x15; i++) {
            q[i].c += 6;
            if (q[i].c < 0) {
                q[i].a = (rand() & 0x3F) + 0x40;
                q[i].b = (rand() & 0x3F) + 0x40;
                q[i].c = rand() & 0x3F;
                q[i].d = (rand() & 0x7F) + 0x40;
            }
        }
        f_TestEffectVisibility(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 D_1F800084[];
extern s32 D_1F800088;
extern s32 D_1F800090[];
extern u8 D_8009D5FC[];
extern void *D_8009D5F8;
void f_DrawAreaEffect01(u8 *a0)
{
    u8 *a = a0;
    s16 v[4];
    u8 *e;
    u8 *b;
    s32 c;
    s32 *p;
    s32 *q;
    s32 ang;
    s16 i;
    s32 r, d;
    s16 t;
    u8 *tbl;

    b = a + 0x34;
    p = D_1F800084;
    q = &D_1F800088;
    f_SetEffectProjectionTransform(6);
    D_1F800090[0] = 0;
    tbl = D_8009D5FC;
    ang = 0x400;
    for (i = 0; i < 0x15; i++) {
        e = (u8 *)(i * 4 + (s32)b);
        t = ang;
        r = ((e[2] * e[0]) >> 5) + *(s16 *)(a + 0x32);
        d = (rsin(t) * r) >> 12;
        c = (rcos(t) * r) >> 12;
        v[0] = *(u16 *)(a + 0x2C) + d;
        v[2] = *(u16 *)(a + 0x30) + c;
        v[1] = *(u16 *)(a + 0x2E) - ((rsin(e[2] << 4) * e[1]) >> 12);
        gte_ldv0(v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
            *q = *p = (*p * e[3]) >> 7;
            f_DrawProjectedSpriteDefinitionStream(tbl + (e[2] & 0xF0), D_8009D5F8);
        }
        ang += 0x61;
    }
}

typedef struct { u8 b[4]; } B4;
typedef struct { B4 c[9]; } B36;
typedef struct { u8 *p[6]; } M6;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern B36 D_801091AC;
extern s32 D_1F800090_s32;
extern B4 D_801091D0;
extern B4 D_801091D4;
extern M6 D_801091D8;
extern u8 D_8011AEFC[];
void f_DrawAreaEffect03(u8 *a)
{

    s32 *g = &D_1F800090_s32;
    B36 s = D_801091AC;
    s32 i;
    u8 *m;

    gte_ldfcdir(0, 0, 0);
    m = D_8011AEFC;
    *g = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransform(a + 0x2C, &s.c[a[7]], a + 0x48);
        f_DrawPackedGouraudQuadStream(m, s.c[a[7]].b[3], -1, 0);
        *(s16 *)(a + 0x4A) += 0x400;
    }
    if (a[7] < 6) {
        s32 j = 0;
        u8 *p = a + 0x2C;
        B4 c2 = D_801091D0;
        B4 c3 = D_801091D4;
        M6 t = D_801091D8;
        u8 *q;
        m = t.p[a[7]];
        q = a + 0x48;
        for (; j < 4; j++) {
            f_SetEffectRenderTransform(p, &c2, q);
            do {
                f_DrawPackedGouraudQuadStream(m, 0, *(s16 *)(a + 0x32), 0);
            } while (0);
            f_SetEffectRenderTransform(p, &c3, q);
            f_DrawPackedGouraudQuadStream(m, 0, *(s16 *)(a + 0x32), 0);
            *(s16 *)(a + 0x4A) += 0x400;
        }
    }
}

extern u8 *g_FileTableEntry12;
void f_UpdateAreaEffect05(u8 *a)
{
    Ent *e;
    s32 i;
    s32 k;
    u8 *b;
    s32 *h;
    u8 *base = a + 0x50;

    switch (a[4]) {
    case 0:
        e = (Ent *)base;
        for (i = 0; i < 0xE; i++) {
            k = i & 3;
            e[i].b = rand();
            e[i].c = rand() & 0x7;
            if (k == 0) {
                e[i].a = rand() & 0x3F;
            } else if (k == 1) {
                e[i].a = (rand() & 0x3F) + 0x10;
            } else {
                e[i].a = (rand() & 0x3F) + 0x20;
            }
            ;
        }
        a[4] = 1;
        a[5] = 0;
        a[7] = 0xF;
        *(s16 *)(a + 0x48) = rand();
        *(s16 *)(a + 0x4A) = rand();
        *(s16 *)(a + 0x4C) = rand();
        b = g_FileTableEntry12;
        h = (s32 *)(b + 4);
        if (a[3] == 0x85) {
            *(u8 **)(a + 0x3C) = *(u8 **)(a + 0x34) = *(u8 **)(a + 0x38) = b + h[16];
        } else {
            *(u8 **)(a + 0x3C) = b + h[16];
            *(u8 **)(a + 0x34) = b + h[15];
            *(u8 **)(a + 0x38) = b + h[14];
        }
    case 1:
        if (--a[7] == 0) {
            a[4] = 2;
            break;
        }
        e = (Ent *)base;
        for (i = 0; i < 0xE; i++) {
            e[i].c += 5;
            ;
        }
        *(s16 *)(a + 0x48) += rand() >> 7;
        k = rand();
        a[1] = 1;
        *(s16 *)(a + 0x4A) += k >> 8;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    u8 b[4];
} T2Bytes4;
typedef struct {
    s16 x, y, z;
} T2Vec3s;
extern T2Bytes4 D_80109214;
extern s32 g_RenderOrderingTables_s32;
void f_DrawAreaEffect05(u8 *a)
{
    T2Bytes4 c;
    T2Vec3s pos, rot;
    s32 i = 0;
    u8 *e = a + 0x50;
    s32 ang;
    s32 r, sx, sz, k, o;

    c = D_80109214;
    ang = S16_AT(a, 0x4C);
    do {
        r = e[i * 4 + 2] * 16;
        sx = rcos(ang) * e[i * 4 + 1];
        sz = rsin(ang) * e[i * 4 + 1];
        pos.x = U16_AT(a, 0x2C) + ((sx * r) >> 22);
        pos.z = U16_AT(a, 0x30) + ((sz * r) >> 22);
        pos.y = U16_AT(a, 0x2E) - ((rsin(r) * e[i * 4 + 0]) >> 10);
        k = i & 3;
        if (i & 1) {
            rot.x = -U16_AT(a, 0x48);
            rot.y = -U16_AT(a, 0x4A);
            rot.z = -U16_AT(a, 0x4C);
        } else {
            rot.x = U16_AT(a, 0x48);
            rot.y = U16_AT(a, 0x4A);
            rot.z = U16_AT(a, 0x4C);
        }
        f_SetEffectRenderTransform(&pos, &c, &rot);
        if (k == 0) {
            f_DrawModelPrimitiveStreamForCurrentArea(S32_AT(a, 0x3C), g_RenderOrderingTables_s32, 0);
        } else if (k == 1) {
            f_DrawModelPrimitiveStreamForCurrentArea(S32_AT(a, 0x34), g_RenderOrderingTables_s32, 0);
        } else {
            f_DrawModelPrimitiveStreamForCurrentArea(S32_AT(a, 0x38), g_RenderOrderingTables_s32, 0);
        }
        i++;
        ang += 0x124;
    } while (i < 14);
}

extern s16 D_8012594C[];
extern s32 D_80125A4C[];
/* Fills 32 particles with points of a random sphere and warm colours. */
void f_InitializeParticleSphere(void)
{
    s16 *p = D_8012594C;
    s32 *c = D_80125A4C;
    u32 seed = 0xEDCBA987;
    s32 pad[2];
    s32 i;
    s32 r, a, b, col, y, x, z;

    for (i = 0; i < 0x20; i++) {
        {
            s32 rs_t = (seed & 0xFF) + 0x40;
            r = rs_t;
        }
        seed = seed * 0x7D2B89DD + 1;
        a = seed;
        seed = seed * 0x7D2B89DD + 1;
        b = seed;
        seed = seed * 0x7D2B89DD + 1;
        col = (seed & 0x3F) + 0xC0;
        *c = col | (col << 8);
        seed = seed * 0x7D2B89DD + 1;
        y = (rsin(a) * r) >> 12;
        r = (rcos(a) * r) >> 12;
        x = (rsin(b) * r) >> 12;
        z = (rcos(b) * r) >> 12;
        c++;
        p[0] = x;
        p[1] = y;
        p[2] = z;
        p += 4;
    }
}

void f_UpdateAreaEffect11(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        S32_AT(actor, 0x54) = rand() >> 9;
        S32_AT(actor, 0x58) = rand() >> 9;
        S32_AT(actor, 0x5C) = rand() >> 9;
        S32_AT(actor, 0x60) = -0xA;
    case 1:
    case 2:
        if (actor->state == 1) {
            if ((s8)actor->step >= 0) {
                actor->step += 0x10;
            }
            actor->subState += (0x60 - actor->subState) >> 4;
            if (actor->subState >= 0x40) {
                actor->state = 2;
            }
        } else {
            actor->subState += (0x60 - actor->subState) >> 4;
            actor->step -= 5;
            if (actor->step < 0xA) {
                actor->state = 3;
                break;
            }
        }
        actor->active = 1;
        actor->velX += U32_AT(actor, 0x54) >> 3;
        actor->velY += U32_AT(actor, 0x58) >> 3;
        actor->velZ += U32_AT(actor, 0x5C) >> 3;
        actor->x += actor->unk60;
        S32_AT(actor, 0x60) += 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0;
extern Mat g_ViewMatrix_Mat_2;
extern s32 D_1F800014[];
extern CamT g_Camera_CamT;
extern s32 D_1F800080_s32;
extern u32 D_80125A4C_u32Array[];
void f_DrawAreaEffect11(u8 *a)
{
    s16 *v = D_8012594C;
    u32 *c = D_80125A4C_u32Array;
    Mat *m = &g_ScratchMatrix0;
    u32 *p = g_UiPrimitiveCursor_u32Ptr_2;
    s32 *sz = &D_1F800080_s32;
    s32 *flg;
    s32 pad[2];
    s32 s[4];
    s32 n;
    u32 *ot;

    s[0] = s[1] = s[2] = a[5] << 6;
    flg = sz;
    RotMatrix_gte(a + 0x48, m);
    ScaleMatrix(m, s);
    gte_MulMatrix0(&g_ViewMatrix_Mat_2, &g_ScratchMatrix0, &g_ScratchMatrix0);
    gte_ldv0(a + 0x2C);
    gte_rtv0();
    gte_stlvnl(D_1F800014);
    m->t[0] += g_Camera_CamT.x;
    m->t[1] += g_Camera_CamT.y;
    m->t[2] += g_Camera_CamT.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    n = a[6] >> 2;
    while (n > 0) {
        gte_ldv0(v);
        gte_rtps();
        gte_stflg(flg);
        if (*flg >= 0) {
            gte_stsz(sz);
            if (*sz > 0) {
                *sz >>= 2;
                if (*sz < 4) {
                    *sz = 4;
                }
                *sz = (*sz >> (*sz >> 10)) + ((*sz >> 10) << 9);
                if ((u32)(*sz - 4) >= 0x7FC) {
                    do {
                        *sz = -1;
                    } while (0);
                }
                gte_stsxy(p + 2);
                p[1] = *c | 0x6A000000;
                do {
                    ot = &g_RenderOrderingTables[*sz];
                } while (0);
                do {
                    p[0] = *ot | 0x02000000;
                } while (0);
                *ot = (u32)p;
                p += 3;
            }
        }
        n--;
        v += 4;
        c++;
    }
    g_UiPrimitiveCursor_u32Ptr_2 = p;
}

void f_UpdateSparkBurstActor(u8 *a)
{
    Spark *sp = (Spark *)(a + 0x50);
    Spark *e;
    s32 i;
    switch (a[4]) {
    case 0:
        for (i = 0; i < 10; i++) {
            sp[i].x = rand();
            sp[i].y = rand();
            sp[i].z = 0;
            sp[i].t = rand() & 0xF;
        }
        a[4] = 1;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x4E) = 0;
        a[5] = 0;
        a[6] = 0xE;
        a[7] = 0;
    case 1:
        if (S16_AT(a, 0x48) < 0x400) {
            S16_AT(a, 0x4E) += 0x199;
            a[5] += 10;
            a[6] += 10;
            S16_AT(a, 0x48) += 0x66;
        } else {
            S16_AT(a, 0x48) += 0x28;
        }
        if (S16_AT(a, 0x48) >= 0x800) {
            S16_AT(a, 0x48) = 0;
        }
        if (++a[5] >= 0x1C) {
            a[5] = 0;
        }
        if (++a[6] >= 0x1C) {
            a[6] = 0;
        }
        if ((s8)(a[7] += 4) < 0) {
            a[4] = 2;
            break;
        }
        for (i = 0; i < 10; i++) {
            if (sp[i].t > 0) {
                sp[i].t += 10;
                if (sp[i].t >= 0x48) {
                    if (S16_AT(a, 0x48) < 0x400) {
                        sp[i].t = rand() & 0xF;
                        sp[i].x = rand();
                        sp[i].y = rand();
                    } else {
                        sp[i].t = -1;
                    }
                }
            }
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern u8 D_8011CAB0[];
extern u8 D_8011CA68[];
extern u8 D_8011CB70[];
void f_DrawSparkBurstGlow(u8 *a)
{
    s32 s;
    u8 *b = a;
    s32 *p = D_1F800084;
    s32 *d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    f_SetEffectProjectionTransform(6);
    gte_ldv0m(b + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) == 0) {
        s = rsin(*(s16 *)(a + 0x48)) >> 3;
        s += rsin(*(s16 *)(a + 0x4E)) >> 8;
        if (s < 0x10) {
            s = 0x10;
        }
        D_1F800088 = *p = (*p * s) >> 8;
        f_DrawScaledGt4SpriteStream(D_8011CAB0, D_8011CB70[b[5] >> 1], 0);
        f_DrawScaledGt4SpriteStream(D_8011CA68, D_8011CB70[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_80109218;
extern ByteTab8 D_80109230;
extern u8 D_8011CA44[];
void f_DrawShortBurstEffect(u8 *a)
{
    PtrTab6 p;
    ByteTab8 t;
    u8 *q;
    s32 *d;
    u8 **pp;
    u8 (*tt)[4];
    u8 *e;
    q = a;
    d = D_1F800090;
    p = D_80109218;
    t = D_80109230;
    pp = p.v;
    tt = t.b;
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    if (a[7] < 12) {
        f_SetEffectRenderTransformSpinX(a + 0x2C, tt, a + 0x48);
        f_DrawPackedGouraudQuadStream(p.v[a[7] >> 1], 0, 0, 0);
    }
    if (q[7] < 16) {
        e = tt[q[7] >> 1];
        f_SetEffectRenderTransformSpinX(q + 0x2C, e, q + 0x48);
        f_DrawPackedGouraudQuadStream(D_8011CA44, e[3], 0, 0);
    }
}

extern S8 D_80125ACC[];
/* Keeps the last 32 positions of the followed point for f_DrawFadingPositionTrail. */
void f_UpdatePositionTrailActor(Actor *actor)
{
    u8 *t = D_1F80024C_u8Ptr;
    s32 i;
    actor->xFrac = S16_AT(t, 0x2E);
    actor->x = S16_AT(t, 0x32);
    actor->yFrac = S16_AT(t, 0x36);
    switch (actor->state) {
    case 0:
        for (i = 0; i < 0x20; i++) {
            D_80125ACC[i].a = actor->xFrac;
            D_80125ACC[i].b = actor->x;
            D_80125ACC[i].c = actor->yFrac;
            D_80125ACC[i].d = 0;
        }
        actor->state = 1;
        actor->subState = 0;
    case 1:
        if (D_1F800250 == 0) {
            actor->state = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80125ACC[i].a = D_80125ACC[i - 1].a;
            D_80125ACC[i].b = D_80125ACC[i - 1].b;
            D_80125ACC[i].c = D_80125ACC[i - 1].c;
            D_80125ACC[i].d = D_80125ACC[i - 1].d;
        }
        D_80125ACC[0].a = actor->xFrac;
        D_80125ACC[0].b = actor->x;
        D_80125ACC[0].c = actor->yFrac;
        D_80125ACC[0].d = 1;
        actor->active = 1;
        actor->subState += (0xFF - actor->subState) >> 3;
        break;
    case 2:
        actor->active = 1;
        actor->subState >>= 1;
        if (actor->subState <= 0x10) {
            actor->state = 3;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 D_801258AC[];
extern u8 D_8012592C[];
/* Draws the last 32 positions as a ribbon that narrows and fades. */
void f_DrawFadingPositionTrail(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80125ACC[i].d == 0) {
            D_801258AC[i] = 0;
            if (i != 0) {
                D_801258AC[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_801258AC[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_801258AC[i] = 0;
            D_8012592C[i] = 0x10;
        } else {
            D_801258AC[i] = (b << 16) | (g << 8) | c;
            D_8012592C[i] = 0x21 - i;
        }
    }
    f_DrawTaperedRibbon(D_80125ACC, i, D_801258AC, D_8012592C);
}

extern u16 g_FrameCounter;
extern u8 D_8011CB84[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void f_UpdateAreaEffect10(u8 *a)
{
    u8 *p;
    s32 k;
    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x50) = 0x100;
        *(s32 *)(a + 0x54) = 0x100;
        *(s16 *)(a + 0x4E) = 0xF0;
        a[1] = 1;
        a[4] = 1;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = 0;
        *(s16 *)(a + 0x4C) = 0;
        *(s16 *)(a + 0x32) = -0x50;
    case 1:
        p = *(u8 **)(a + 0x38);
        *(u8 **)(a + 0x34) = p;
        if (p == NULL) {
            *(u8 **)(a + 0x34) = D_8011CB84;
        }
        ((RotAct *)a)->r[0] += rcos(g_FrameCounter >> 7) >> 5;
        ((RotAct *)a)->r[1] += rcos(g_FrameCounter >> 4) >> 7;
        ((RotAct *)a)->r[2] += rcos(g_FrameCounter * 2) >> 6;
        a[1] = 1;
        break;
    case 2:
        switch (a[5]) {
        case 0:
            a[5] = 1;
        case 1:
            *(s32 *)(a + 0x50) -= 0x10;
            if (*(s32 *)(a + 0x50) < 0) {
                *(s32 *)(a + 0x50) = 0;
            }
            *(s32 *)(a + 0x54) += 0x80;
            if (++a[6] > 16) {
                a[4] = 3;
            }
            a[1] = 1;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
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

extern void *g_UiPrimitiveCursor;
extern u8 *D_8011CBB8[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
/* Draws the ball of light of an Evil Pig scene: a glow, a shell of small sprites turning round it and, in state
 * 1, three rings of lens flare between it and the middle of the screen. */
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
    *p88 = (u32)(xx << 1) >> 8;
    *p84 = (u32)(yy << 1) >> 8;
    }
    r = rand();
    t = POS_Z(actor);
    *d = (r & 0x3FF) + 0x400;
    AS_S32(actor->sequence) = f_DrawActorSpriteStream(actor, t);
    c = actor;
    q84 = p84;
    q88 = p88;
    gte_ldfcdir(0, 0, 0x3FC);
    f_SetEffectProjectionTransform(6);
    kb = g_FrameCounter << 5;
    /* The shell: eight rings, with fewer sprites towards the poles; the whole swings and turns. */
    for (j = 0; j < 0x1000; j += 0x200) {
        ang = ((rcos(g_FrameCounter << 6) << 7) >> 12) + j;
        sn = rcos(ang);
        cs = rsin(ang);
        if ((cs >> 9) <= 0) {
            step = 0x1000;
        } else {
            step = 0x1000 / (cs >> 8);
        }
        for (i = 0; i + step <= 0x1000; i += step) {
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
                f_DrawProjectedSpriteDefinitionStream(D_8011CBB8, D_8011CBB8[-1]);
            }
        }
    }
}

void f_SpawnArenaEffects(void)
{
    u32 i;
    for (i = 0; i < 6; i++) {
        f_SpawnTransientEffectAtShortPosition(0xE01, &D_8011CB40[i], D_8011CB40[i].pad);
    }
    f_InitializeParticleSphere();
}

void f_UpdateAreaEffect03(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        S16_AT(a, 0x4A) = rand();
        a[7] = 0xFF;
        a[4] = 1;
        S16_AT(a, 0x32) = -0x1E;
    case 1:
        if (++a[7] >= 8) {
            a[4] = 2;
        } else {
            a[1] = 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateAreaEffect04(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[7] = 0xFF;
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        a[4] = 1;
        *(s16 *)(a + 0x32) = -0x1E;
    case 1:
        if (++a[7] >= 8) {
            a[4] = 2;
        } else {
            a[1] = 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern B36 D_801091F0;
extern u8 D_8011B4C0[];
void f_DrawAreaEffect04(u8 *a)
{
    u8 *a_p = a;
    s32 *g = &D_1F800090_s32;
    B36 s = D_801091F0;
    s32 i;
    u8 *m;

    gte_ldfcdir(0, 0, 0);
    m = D_8011B4C0;
    *g = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransform(a_p + 0x2C, &s.c[a_p[7]], a_p + 0x48);
        f_DrawPackedGouraudQuadStream(m, s.c[a_p[7]].b[3], *(s16 *)(a_p + 0x32), 0);
        *(s16 *)(a_p + 0x4A) += 0x400;
    }
}

void f_UpdateShortBurstEffectActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4]++;
        a[7] = 0;
        *(s32 *)(a + 0x48) = rand();
        *(s32 *)(a + 0x4C) = rand();
    case 1:
        if (++a[7] >= 0x10) {
            a[4] = 2;
        } else {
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
extern s32 D_8011CC68;
/* Draws n textured triangles (0x24 bytes each) of a scenery model. The bits of the top byte of the second word:
 * 1 / 2 sort by the furthest / nearest corner, 4 makes the corners wave up and down on the screen. */
u32 *f_DrawWavingGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sa[6];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 b, e;
    u32 *o;

    /* one face */
    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg(flg);
        /* behind the camera */
        if (*flg >= 0) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz(flg);
            /* turned away from it */
            if (*flg > 0) {
                T2_stsxy3_gt3(p);
                /* outside the 320 x 240 screen */
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    mode = c >> 24;
                    /* the depth: 1 = its furthest corner, 2 = the nearest, 0 = the average */
                    switch (mode & 3) {
                    case 1:
                        T2_stsz1(&sa[0]);
                        T2_stsz2(&sa[1]);
                        T2_stsz3(&sa[2]);
                        if (sa[0] > sa[1]) {
                            b = sa[2];
                            if (b < sa[0]) {
                                b = sa[0];
                            }
                            *otz = b >> 2;
                        } else {
                            b = sa[2];
                            if (b < sa[1]) {
                                b = sa[1];
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        T2_stsz1(&sa[3]);
                        T2_stsz2(&sa[4]);
                        T2_stsz3(&sa[5]);
                        if (sa[3] < sa[4]) {
                            b = sa[5];
                            if (sa[3] < b) {
                                b = sa[3];
                            }
                            *otz = b >> 2;
                        } else {
                            b = sa[5];
                            if (sa[4] < b) {
                                b = sa[4];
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
                        p->uv2 = ((u16 *)f)[17];
                        /* wave: the byte left over next to each corner is its phase; drawn further back */
                        if (mode & 4) {
                            p->y0 += rsin(D_8011CC68 + ((s16 *)f)[8] * 4) >> 10;
                            p->y1 += rsin(D_8011CC68 + ((s16 *)f)[12] * 4) >> 10;
                            p->y2 += rsin(D_8011CC68 + ((s16 *)f)[14] * 4) >> 10;
                            *otz += 0x80;
                            if (*otz >= 0x800) {
                                *otz = 0x7FF;
                            }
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
/* The same for quads (0x2C bytes each). */
u32 *f_DrawWavingGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sa[4];
    s32 sb[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, b, v, e;
    u32 *o;
    u32 c_f;

    /* one face: project three corners */
    while (n-- != 0) {
        T2_ldv3p(f);
        c = f[0];
        p->rgb0 = c & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (c << 4) & 0xF0F0F0;
        c_f = f[1];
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
                p->rgb2 = c_f & 0xF0F0F0;
                T2_rtps();
                p->rgb3 = (c_f << 4) & 0xF0F0F0;
                p->uv1 = f[3];
                T2_stflg(flg);
                if (*flg >= 0) {
                    T2_stsxy(&p->x3);
                    /* outside the 320 x 240 screen */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c_f >> 24;
                        /* the depth: 1 = its furthest corner, 2 = the nearest, 0 = the average */
                        switch (mode & 3) {
                        case 1:
                            T2_stsz0(&sa[0]);
                            T2_stsz1(&sa[1]);
                            T2_stsz2(&sa[2]);
                            T2_stsz3(&sa[3]);
                            a = sa[1];
                            if (a < sa[0]) {
                                a = sa[0];
                            }
                            b = sa[3];
                            if (b < sa[2]) {
                                do {
                                    b = sa[2];
                                } while (0);
                            }
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
                            T2_stsz0(&sb[0]);
                            T2_stsz1(&sb[1]);
                            T2_stsz2(&sb[2]);
                            T2_stsz3(&sb[3]);
                            a = sb[1];
                            if (sb[0] < a) {
                                a = sb[0];
                            }
                            b = sb[3];
                            if (sb[2] < b) {
                                b = sb[2];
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
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* wave: the byte left over next to each corner is its phase; drawn further back */
                            if (mode & 4) {
                                p->y0 += rsin(D_8011CC68 + ((s16 *)f)[10] * 4) >> 10;
                                p->y1 += rsin(D_8011CC68 + ((s16 *)f)[14] * 4) >> 10;
                                p->y2 += rsin(D_8011CC68 + ((s16 *)f)[16] * 4) >> 10;
                                p->y3 += rsin(D_8011CC68 + ((s16 *)f)[20] * 4) >> 10;
                                *otz += 0x80;
                                if (*otz >= 0x800) {
                                    *otz = 0x7FF;
                                }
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
        f += 11;
    }
    g_UiPrimitiveCursor = p;
    return f;
}

#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
extern u8 g_ViewMatrix[];
extern void *g_RenderOrderingTables_voidPtr;
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} PartList;
/* Draws the mesh cells of this area that the camera sees. */
void f_DrawAreaEnvironment(PartList *a)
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
    ot = g_RenderOrderingTables_voidPtr;
    tbl = a->tbl;
    gte_SetRotMatrix(g_ViewMatrix);
    gte_SetTransMatrix(g_ViewMatrix);
    for (; p < end; p++) {
        e = &tbl[*p];
        v = *e;
        r = f_DrawWavingGt3Batch(e + 1, ot, v & 0xFF);
        v >>= 16;
        f_DrawWavingGt4Batch(r, ot, v & 0xFF);
    }
    D_8011CC68 += 0x1F + (rand() >> 8);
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
    T2CamD0 *c = &g_Camera_T2CamD0;
    s32 ang, r, dx, dz;
    u16 t;

    D_800A3F90 = 0x5A00;
    t = c->ry;
    D_800A3F94 = 455;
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

extern s32 g_FileTable[];
typedef struct { u8 pad0[0x10]; s16 list[1]; } TriGrid;
/* Lists the mesh cells inside a triangle, row by row (used for the area the camera sees). */
void f_CollectMeshCellsInTriangle(u8 *g, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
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

#define M(a) (*(u8 **)((a) + 0xC0))
static inline void init(Actor *actor)
{
    actor->radius = 0x1E;
    actor->width = 0x3C;
    actor->heightOffset = 0x32;
    actor->height = 0x64;
    actor->unk60 = 0x188;
    actor->flags = 1;
    actor->onGround = 0;
    actor->rotY = 0x800;
    actor->state++;
    f_UpdateActorUnscaledModelTransforms(actor);
}
void f_UpdateSwingPoleActor(Actor *actor)
{
    Tomba *pl = g_Tomba;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 9) != 0) {
            break;
        }
        init(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        if (actor->onGround == 0) {
            break;
        }
        if (!(pl->facing & 1)) {
            S16_AT(M((u8 *)actor), 0) = -(rsin(pl->rotZ) << 3) >> 12;
            S16_AT(M((u8 *)actor), 2) = (u32)rcos(pl->rotZ) >> 9;
        } else {
            S16_AT(M((u8 *)actor), 0) = -(rsin(-pl->rotZ) << 3) >> 12;
            S16_AT(M((u8 *)actor), 2) = (u32)rcos(-pl->rotZ) >> 9;
        }
        S16_AT(M((u8 *)actor), 8) = ratan2(S16_AT(M((u8 *)actor), 2), actor->unk60);
        S16_AT(M((u8 *)actor), 0xA) = -ratan2(S16_AT(M((u8 *)actor), 0), actor->unk60);
        do {
            f_UpdateActorUnscaledModelTransforms(actor);
        } while (0);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *part[8];
} A4760;
void f_UpdateBridgeState1(A4760 *a)
{
    s16 v[6];
    Tomba *tomba = g_Tomba;
    s32 i;
    u8 *p;

    for (i = 0; i < ((u8 *)a)[8]; i++) {
        p = a->part[i];
        switch (p[0x3E]) {
        case 0:
            if (((u8 *)a)[0x29] != 0 && S16_AT(a, 0x60) == i) {
                p[0x3E] = 1;
                S16_AT(a->part[S16_AT(a, 0x60)], 0x3A) = ((u8 *)a)[0x29] * 4;
            }
            break;
        case 1:
            if (((u8 *)a)[0x29] != 0 && S16_AT(a, 0x60) == i && !(tomba->airState & 1)) {
                tomba->y += U16_AT(p, 0x3A);
            }
            p = a->part[i];
            S16_AT(p, 2) += U16_AT(p, 0x3A);
            S16_AT(a->part[i], 0x3A)++;
            if (S16_AT(a->part[i], 2) > 0x21C) {
                a->part[i][0x3E]++;
                S32_AT(a->part[i], 0x40) = 0;
                v[1] = U16_AT(a->part[i], 0x2C);
                v[3] = U16_AT(a->part[i], 0x30);
                v[5] = U16_AT(a->part[i], 0x34);
                f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
                f_PlaySoundEffect(7, 0, 0);
            }
            if (i & 1) {
                S16_AT(a->part[i], 8) += 8;
            } else {
                S16_AT(a->part[i], 8) -= 8;
            }
            break;
        case 2:
            S16_AT(p, 2) += U16_AT(p, 0x3A) + 0xA;
            if (S16_AT(a->part[i], 2) > 0x28A) {
                a->part[i][0x3E]++;
                a->part[i][0x3F] = 1;
            }
            break;
        }
    }
}

typedef struct { u16 a, b, c; s16 d; } Ent49F0;
typedef struct { u8 pad[0xC0]; u8 *parts[16]; } Parts49F0;
extern Ent49F0 D_8011CC6C[];
void f_UpdateBridgeActor(Actor *actor) {
    s32 i;
    s32 n;
    u8 *q;
    s32 k = actor->state;
    switch (k) {
    case 0:
        n = 9;
        actor->partFrame = n;
        if (g_FreeModelPartCount < n) {
            actor->state = 3;
            break;
        }
        actor->partCount = 9;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->flags = 1;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->state++;
        for (i = 0; i < actor->partFrame; i++) {
            q = ((Parts49F0 *)actor)->parts[i] = (u8 *)f_AllocateActorModelPart();
            S16_AT(q, 6) = -1;
            U16_AT(((Parts49F0 *)actor)->parts[i], 0) = D_8011CC6C[i].a;
            U16_AT(((Parts49F0 *)actor)->parts[i], 2) = D_8011CC6C[i].b;
            U16_AT(((Parts49F0 *)actor)->parts[i], 4) = D_8011CC6C[i].c;
            S16_AT(((Parts49F0 *)actor)->parts[i], 8) = 0;
            S16_AT(((Parts49F0 *)actor)->parts[i], 0xA) = 0;
            S16_AT(((Parts49F0 *)actor)->parts[i], 0xC) = 0;
            f_SetActorPartModel(((Parts49F0 *)actor)->parts[i], 0xC, D_8011CC6C[i].d);
            ((Parts49F0 *)actor)->parts[i][0x3E] = 0;
            ((Parts49F0 *)actor)->parts[i][0x3F] = 0;
        }
        actor->unk60 = -1;
        break;
    case 1:
        f_UpdateBridgeState1(actor);
        actor->onGround = 0;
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

extern s16 D_801249E4[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using the fixed A0D
 * vertex map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_801249E4;
    i = 0;
    do {
        s = v + t[i * 3] * 3;
        d[0x10] = *s++;
        d[0x11] = s[0];
        d[0x12] = s[1];
        s = v + t[i * 3 + 1] * 3;
        d[0x14] = *s++;
        d[0x15] = s[0];
        d[0x13] = s[1];
        s = v + t[i * 3 + 2] * 3;
        d[0x16] = *s++;
        d[0x17] = s[0];
        d[0x18] = s[1];
        d += 18;
    } while (++i < n);
}

extern u8 *D_8011DC14[];
extern u8 *D_8011E9A8[];
extern u8 *D_801204AC[];
extern u8 *D_801234F0[];
extern u8 *D_8012488C[];
extern u8 *D_801249CC[];
#define EP_FRAME(a) (*(s16 *)((a) + 0x64))
#define EP_MODEL(a) (*(u8 **)(*(u8 **)((a) + 0xC0) + 0x40))
/* Dispatches table-driven capture-model deformation frames for presentation states 1 through 9 and reports
 * sequence completion. */
s32 f_UpdateEvilPigCaptureDeformation(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        break;
    case 1:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011DC14[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 8) {
            EP_FRAME((u8 *)actor) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011E9A8[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 7) {
            EP_FRAME((u8 *)actor) = 0;
            actor->subStep = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801204AC[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801204AC[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 14) {
            EP_FRAME((u8 *)actor) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801249CC[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801234F0[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 25) {
            if (actor->subStep == 8) {
                EP_FRAME((u8 *)actor) = 24;
                return 1;
            }
            EP_FRAME((u8 *)actor) = 0;
            actor->subStep++;
        }
        break;
    case 9:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8012488C[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 10) {
            EP_FRAME((u8 *)actor) = 9;
            return 1;
        }
        break;
    }
    return 0;
}

extern SVec g_ScratchVectorA;
extern LVec g_ScratchVectorOut;
extern u16 g_Tomba_yaw;
extern u8 D_80124D50[];
extern void *g_EvilPigIntroScriptsByArea[];
extern void *g_RepeatEvilPigCaptureScriptsByArea[];
extern void *g_FirstEvilPigCaptureScriptsByArea[];
/* Runs area-indexed capture dialogue and animation scripts before a robe reward, branching on whether an
 * ordinary Evil Pig was already defeated. */
s32 f_RunEvilPigRobeCaptureScripts(Actor *actor)
{
    s32 s;
    void *q;
    Tomba *pl;
    u16 r;
    s = actor->step;
    switch (s) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, 0, D_80124D50);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step++;
        f_InitializeActorScript(actor, 0, g_EvilPigIntroScriptsByArea[g_GameState.area - 10]);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step++;
        if (!(g_GameState.pad1[0x1A7] & 0x1F)) {
            f_InitializeActorScript(actor, 0, g_FirstEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
        } else {
            f_InitializeActorScript(actor, 0, g_RepeatEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
        }
        actor->scriptStatus = 1;
        r = g_Tomba_yaw;
        actor->scaleX = 0x1000;
        actor->scaleY = 0x1000;
        actor->scaleZ = 0x1000;
        actor->rotY = r;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            return 1;
        }
        pl = g_Tomba;
        f_PositionActorFromModelParts(actor, 0, AS_S32(pl->parts[7]), AS_S32(pl->parts[4]), 0);
        g_ScratchVectorA.x = -0x28;
        g_ScratchVectorA.y = -0x30;
        g_ScratchVectorA.z = 0;
        ApplyMatrix(g_Camera.m, &g_ScratchVectorA, &g_ScratchVectorOut);
        actor->x += g_ScratchVectorOut.x;
        actor->y += g_ScratchVectorOut.y;
        actor->z += g_ScratchVectorOut.z;
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    default:
        return 0;
    }
    return 0;
}

extern void *g_EvilPigRobePresentationScriptsByArea[];
/* Positions the reward actor from the shared capture transform and runs the area-indexed script used after
 * all five ordinary robes are collected. */
s32 f_RunAllEvilPigRobesPresentationScript(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = -0x690;
        g_ScratchVectorA.z = 0x3E8;
        ApplyMatrix(g_Camera.m, &g_ScratchVectorA, &g_ScratchVectorOut);
        actor->x = g_Camera.pos[0].hi + g_ScratchVectorOut.x;
        actor->y = g_Camera.pos[1].hi + g_ScratchVectorOut.y;
        actor->z = g_Camera.pos[2].hi + g_ScratchVectorOut.z;
        f_InitializeActorScript(actor, 0, g_EvilPigRobePresentationScriptsByArea[g_GameState.area - 10]);
        actor->scriptStatus = 1;
        goto end;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

extern s16 g_WarpDestination;
extern s32 g_EvilPigRobeModelResourcesByArea[];
extern s32 g_EvilPigRobeSecondaryResourcesByArea[];
extern s32 g_EvilPigRobeItemsByArea[];
extern u8 D_801249A4[];
extern u8 D_80017FC0[];
extern u8 g_GameplayPhase;
typedef struct { u8 pad[0x5E6]; u16 f5E6; } GameState5E6;
#define G ((u8 *)&g_GameState)
/* Initializes the area-indexed robe actor, grants item 0x12..0x16 with its native message, records the defeat
 * bit, runs capture scripts, and warps out after purification. */
void f_UpdateEvilPigRobeRewardActor(u8 *a)
{
    s32 one = 1;
    u8 v;
    u8 *g;
    u8 *q;
    s32 k;

    switch (a[4]) {
    case 0: /* build the robe of this arena */
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_801249A4) == 0) {
            S32_AT(a, 0x3C) = g_FileTable[g_EvilPigRobeSecondaryResourcesByArea[g_GameState.area - 10]];
            f_StartActorSkeletalAnimation(a, D_80017FC0, 0);
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x58) = 0;
            a[0] = one;
            S16_AT(a, 0x80) = 50;
            S16_AT(a, 0x82) = 100;
            S16_AT(a, 0x84) = 50;
            S16_AT(a, 0x86) = 100;
            a[4]++;
        }
        break;
    case 1: /* comes down turning until Tomba takes it */
        U16_AT(a, 0x32) += 8;
        U16_AT(a, 0x56) += 0x40;
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2: /* taken */
        switch (a[5]) {
        case 0: /* into the inventory */
            f_AddItemWithMessage(g_EvilPigRobeItemsByArea[g_GameState.area - 10], 1);
            f_DespawnGrabbedItem(a);
            S16_AT(a, 0x40) = 60;
            a[5]++;
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                a[6] = 0;
                a[5]++;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 2: /* its speech */
            if (f_RunEvilPigRobeCaptureScripts(a) != 0) {
                a[5]++;
            }
            break;
        case 3: /* remember it: one bit per robe */
            k = g_GameState.area - 10;
            g = G;
            v = g[0x1A8] | (1 << k);
            g[0x1A8] = v;
            /* All five have a speech of their own. */
            if ((v & 0x1F) == 0x1F) {
                a[6] = 0;
                a[5]++;
            } else {
                a[5] += 2;
            }
            break;
        case 4:
            if (f_RunAllEvilPigRobesPresentationScript(a) != 0) {
                a[5]++;
            }
            break;
        case 5: /* leave for the area that this Pig had cursed, now clean */
            a[4] = 3;
            q = (u8 *)&g_SceneState_Pos;
            q[0x31] = 1;
            q[7] = 0;
            switch (g_GameState.area) {
            case 10:
                g_WarpDestination = 0x607;
                ((GameState5E6 *)G)->f5E6 |= 6;
                break;
            case 11:
                g_WarpDestination = 0x80C;
                ((GameState5E6 *)G)->f5E6 |= 0x30;
                break;
            case 12:
                g_WarpDestination = 0x105;
                ((GameState5E6 *)G)->f5E6 |= 0x40;
                break;
            case 13:
                g_WarpDestination = 0x404;
                ((GameState5E6 *)G)->f5E6 |= 0x80;
                break;
            case 14:
                g_WarpDestination = 0xB;
                ((GameState5E6 *)G)->f5E6 |= 0x100;
                break;
            }
            g_GameplayPhase = 8;
            D_1F800240 = g_GameState.area;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Approaches the target Pig vertically and horizontally at a bounded rate and reports arrival within 0x40
 * units. */
s32 f_MoveEvilPigCaptureActorTowardBoss(Actor *actor, u8 *b)
{
    s16 dy, m, dx, dz, ang;
    u16 by;
    s32 ret;
    s32 sx, sz, t;
    dy = actor->y - S16_AT(b, 0x32);
    m = ((dy >= 0) ? dy : -dy) - 0x30;
    if (m < 0) m = 0;
    if (dy >= 0) S16_AT(b, 0x32) += m; else S16_AT(b, 0x32) -= m;
    dx = actor->x - S16_AT(b, 0x2E);
    dz = actor->z - S16_AT(b, 0x36);
    ret = 1;
    if (SquareRoot0(dx * dx + dz * dz) >= 0x40) {
        ang = ratan2(-dz, dx);
        sx = (rcos(ang) * 0x30) >> 12;
        sz = rsin(ang);
        S16_AT(b, 0x2E) += sx;
        S16_AT(b, 0x36) += -(sz * 0x30) >> 12;
        ret = 0;
    }
    return ret;
}

extern s8 g_TombaX_s8Array[];
extern s8 g_TombaZ_s8Array[];
extern s8 D_1F800246[];
extern s8 D_1F80024C[];
/* Updates capture deformation, facing, hover motion, sounds, and phase handoff while the shared capture
 * presentation is active. */
void f_UpdateEvilPigCaptureActorPresentation(Actor *actor) {
    M2C_UNK var_a0;
    void *temp_s1;

    temp_s1 = *((void **)D_1F80024C);
    if (*((u8 *)D_1F800246) == 0) {
        actor->subState = 0U;
        actor->step = 0;
        actor->subStep = 2;
        actor->unk64 = 0;
        actor->rotY = (u16) actor->unk62;
    } else {
        actor->rotY = f_StepWrappedAngleToward((s16) (f_CalculateYawFromPositionToPoint(POS(actor), *((s16 *)g_TombaX_s8Array), *((s16 *)g_TombaZ_s8Array)) - 0x400), (s16) actor->rotY, 0x80);
        S16_AT(actor->parts[0], 8) = f_StepWrappedAngleToward(0, S16_AT(actor->parts[0], 8), 0x80);
        f_UpdateEvilPigCaptureDeformation(actor);
        if (actor->onGround != 0) {
            var_a0 = 0x88;
            if (S16_AT(temp_s1, 0x6E) == 1) {
                var_a0 = 0x89;
            }
            f_PlaySoundEffect(var_a0, 0, 0);
            actor->step = 0;
            actor->unk64 = 0;
            actor->subStep = 3;
            actor->subState = (u8) (actor->subState + 1);
        }
    }
    actor->y = (s16) (actor->unk7C + (rsin(actor->unk60) >> 4));
    actor->unk60 = (s16) (((u16) actor->unk60 + 0x40) & 0xFFF);
}

extern u8 D_800BF84C;
/* Moves the capture actor into the Pig, drives linked Pig/model states through capture, starts defeat
 * presentation at zero remaining hits, or resets for another attempt. */
void f_UpdateEvilPigCaptureApproachSequence(u8 *a)
{
    u8 *b = D_1F80024C_u8Ptr;
    s32 r, done, x, z, k;
    u16 t;

    switch (a[6]) {
    case 0: /* close in on the Pig (b) */
        f_StartControllerVibration(0, 0, 0x81, 2);
        f_UpdateEvilPigCaptureDeformation(a);
        if (f_MoveEvilPigCaptureActorTowardBoss(a, b) != 0) {
            a[7] = 4;
            a[6]++;
            b[6] = 3;
            S16_AT(a, 0x44) = -0x3000;
            U16_AT(a, 0x66) = U16_AT(a, 0x2E);
            U16_AT(a, 0x68) = U16_AT(a, 0x32);
            U16_AT(a, 0x6A) = U16_AT(a, 0x36);
        }
        break;
    case 1: /* swallow him: a push there and back */
        r = f_UpdateEvilPigCaptureDeformation(a);
        if (S16_AT(a, 0x44) > 0x3000) {
            done = 1;
        } else {
            x = (rcos(S16_AT(a, 0x56) + 0x400) * S16_AT(a, 0x44)) >> 4;
            z = rsin(S16_AT(a, 0x56) + 0x400) * S16_AT(a, 0x44);
            S32_AT(a, 0x2C) += x;
            t = U16_AT(a, 0x44) + 0x500;
            done = (s16)t > 0x3000;
            U16_AT(a, 0x44) = t;
            S32_AT(a, 0x34) += -z >> 4;
        }
        if (done && r) {
            U16_AT(a, 0x2E) = U16_AT(a, 0x66);
            U16_AT(a, 0x36) = U16_AT(a, 0x6A);
            /* One time less to go. */
            U16_AT(b, 0x6E)--;
            a[7] = 6;
            S16_AT(a, 0x64) = 0;
            a[6]++;
        }
        break;
    case 2: /* shaking with him inside */
        U16_AT(a, 0x32) = S16_AT(a, 0x68) - 0x20 + (rand() & 0x3F);
        if (f_UpdateEvilPigCaptureDeformation(a) != 0) {
            /* That was the last one: he stays in. */
            if (S16_AT(b, 0x6E) == 0) {
                D_800BF84C = 1;
                f_QueueBackgroundTrackAfterFade(0xFE);
                D_1F800259 = 1;
                a[5] = 3;
                a[6] = 0;
                a[7] = 9;
                S16_AT(a, 0x64) = 0;
                break;
            }
            f_PlaySoundEffect(0x83, 0, 0);
            a[7] = 5;
            S16_AT(a, 0x64) = 0;
            a[6]++;
            U16_AT(a, 0x2E) = U16_AT(a, 0x66);
            U16_AT(a, 0x32) = U16_AT(a, 0x68);
            U16_AT(a, 0x36) = U16_AT(a, 0x6A);
        }
        break;
    case 3: /* spit him out */
        if (f_UpdateEvilPigCaptureDeformation(a) != 0) {
            k = 1;
            a[6] += k;
            b[6] = 6;
            b[7] = 0;
            if (g_GameState.area == 15) {
                k = 2;
            }
            /* Near the end he loses part of his model (his clothes). */
            if (S16_AT(b, 0x6E) == k) {
                switch (g_GameState.area) {
                case 10:
                case 11:
                case 15:
                    S32_AT(PTR_AT(b, 0xE0), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xE4), 0x40) = 0;
                    break;
                case 12:
                    S32_AT(PTR_AT(b, 0xE4), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xE8), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xEC), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xF0), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xF4), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xF8), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xFC), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0x100), 0x40) = 0;
                    break;
                case 13:
                case 14:
                    S32_AT(PTR_AT(b, 0xE0), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xE4), 0x40) = 0;
                    S32_AT(PTR_AT(b, 0xE8), 0x40) = 0;
                    break;
                }
            }
            U16_AT(a, 0x40) = 0x14;
        }
        break;
    case 4: /* rest */
        if (--S16_AT(a, 0x40) == 0) {
            a[0x29] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 2;
            S16_AT(a, 0x64) = 0;
        }
        break;
    }
}

extern u8 D_800BF841;
extern s16 *g_WarpSpawnTables[];
extern s32 g_EvilPigDefeatEffectsAByArea[];
extern s32 g_EvilPigDefeatEffectsBByArea[];
extern s16 g_EvilPigDefeatEventSelectorsByArea[];
extern u8 D_80124EDC[];
extern u8 D_80117FA4[];
void f_UpdateEvilPigRobeRewardActor();
/* Completes capture: runs dissolve effects, updates the indexed defeat event, restores Tomba at the area
 * spawn, and creates the robe reward or Last Pig ending actor.\n\nEvent ownership atlas: completes 0x13
 * Capture Evil Flame Pig!, 0x1B Capture Evil Ice Pig!, 0x22 Capture Evil Ghost Pig!, 0x29 Capture Evil Earth
 * Pig!, 0x30 Capture Evil Water Pig!, 0x37 Capture the Last Evil Pig!. */
void f_UpdateEvilPigDefeatAndRewardSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *p = D_1F80024C_u8Ptr;
    s16 *t;
    Actor *r;
    u16 v;
    u16 w;

    switch (a[6]) {
    case 0: /* the bag closes over him: one Pig Bag used */
        if (f_UpdateEvilPigCaptureDeformation(a) != 0) {
            f_MarkEvilPigBagItemUsed(g_GameState.area - 10);
            p[4] = 3;
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 1: /* a second effect */
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x3C;
            f_SpawnTransientEffectAtFixedPosition(g_EvilPigDefeatEffectsAByArea[g_GameState.area - 10], a + 0x2C, -0x50);
            a[6]++;
            f_PlaySoundEffect(0x84, 0, 0);
        }
        break;
    case 2: /* the bag shrinks to nothing; the event is cleared */
        if ((S16_AT(a, 0xB8) -= 0x80) < 0) {
            S16_AT(a, 0xB8) = 0;
        }
        S16_AT(a, 0xBA) = S16_AT(a, 0xBC) = S16_AT(a, 0xB8);
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_UpdateEvent(g_EvilPigDefeatEventSelectorsByArea[g_GameState.area - 10]);
            switch (g_GameState.area) {
            case 10:
                g_GameState.pad1[0x188] = 6;
                break;
            case 13:
                g_GameState.pad1[0x166] = 5;
                break;
            }
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 3: /* after its message, put Tomba at the entrance of the arena, with the bag above him */
        if (f_IsEventPresentationComplete() != 0) {
            D_1F800246_u8 = 0;
            D_800BF841 = 0;
            t = g_WarpSpawnTables[g_GameState.area];
            if (g_GameState.area == 0xE) {
                t += 8;
            }
            POS_X(tomba) = t[0] << 16;
            if (AS_S16(tomba->appearanceFlags) < 0) {
                POS_Y(tomba) = t[1] << 16;
                MEMBER_AT(s16, tomba, 0x32) += 0x46;
            } else {
                POS_Y(tomba) = t[1] << 16;
            }
            MEMBER_AT(s32, tomba, 0x34) = t[2] << 16;
            v = t[3];
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            tomba->subStep = 0;
            tomba->zone = v & 0x7F;
            tomba->facing = (v >> 8) & 1;
            f_SetTombaAnimationIfChanged(tomba, 0xC4, 0, t);
            f_UpdateTombaMovementOrientation(tomba);
            f_ApplyTombaFacingYaw(tomba);
            S16_AT(a, 0x2E) = AS_U16(tomba->x);
            S16_AT(a, 0x32) = MEMBER_AT(u16, tomba, 0x32) - 0x3E8;
            w = AS_U16(tomba->z);
            S16_AT(a, 0x4A) = 0x3000;
            S16_AT(a, 0xB8) = 0x800;
            S16_AT(a, 0xBC) = 0x800;
            S16_AT(a, 0xBA) = 0x800;
            a[6]++;
            S16_AT(a, 0x36) = w;
        }
        break;
    case 4: /* it comes down in front of him; the Last Pig has a speech first */
        if ((S16_AT(a, 0x4A) -= 0x200) < 0) {
            S16_AT(a, 0x4A) = 0;
            if (g_GameState.area == 0xF) {
                g_ScriptedInteractionMode = 1;
                f_InitializeActorScript(a, 0, D_80124EDC);
                a[0x70] = 2;
                a[6] = 10;
            } else {
                S16_AT(a, 0x40) = 0x14;
                a[6]++;
            }
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        break;
    case 5: /* it bursts */
        if (--S16_AT(a, 0x40) == 0) {
            f_SpawnTransientEffectAtFixedPosition(g_EvilPigDefeatEffectsBByArea[g_GameState.area - 10], a + 0x2C, -0x1E);
            f_PlaySoundEffect(0x85, 0, 0);
            S16_AT(a, 0x40) = 5;
            a[6]++;
        }
        break;
    case 6: /* leaving the robe, or the ending in the last arena */
        a[1] = 1;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            if (g_GameState.area != 0xF) {
                r = f_AllocateActor(0, 3, 5, 3);
                if (r != NULL) {
                    AS_S32(r->callback) = (s32)f_UpdateEvilPigRobeRewardActor;
                    r->x = U16_AT(a, 0x2E);
                    S16_AT(r, 0x32) = U16_AT(a, 0x32);
                    r->z = U16_AT(a, 0x36);
                }
            } else {
                r = f_AllocateActor(0, 3, 3, 0x24);
                if (r != NULL) {
                    AS_S32(r->callback) = (s32)D_80117FA4;
                }
            }
        }
        break;
    case 7: /* done */
        a[1] = 1;
        a[4] = 3;
        break;
    case 8:
    case 9:
        break;
    case 10: /* the Last Pig's speech */
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            S16_AT(a, 0x40) = 0x14;
            a[6] = 5;
        }
        break;
    }
}

/* Tests the capture actor against battle-camera distance and forward-cone limits, queues it for rendering
 * when visible, and returns the result. */
s32 f_TestEvilPigCaptureActorVisible(Actor *a0)
{
    Actor *a = a0;
    Cam *c = &g_Camera;
    s16 dx, dy, dz;
    s32 d;
    dx = a->x - c->at[0].hi;
    dy = a->y - c->at[1].hi;
    dz = a->z - c->at[2].hi;
    d = (u16)f_IntegerSquareRootRounded(dx * dx + dy * dy + dz * dz);
    a->active = 0;
    if (d < 0x200) {
        return 0;
    }
    if (d > 0x2300) {
        return 0;
    }
    if ((c->dir[0] * dx + c->dir[1] * dy + c->dir[2] * dz) / (d * 4) < 0x358) {
        return 0;
    }
    a->active = 1;
    f_QueueClass4ActorForRender(a);
    return 1;
}

extern s16 D_1F800242;
extern u16 g_Tomba_yInt;
static inline void f62f4_circle(Actor *actor)
{
    actor->x = ((rsin(actor->scriptArg2) * 1280) >> 12) + 0x2980;
    actor->z = 0x1FA0;
    actor->scriptArg2 = (actor->scriptArg2 + 0x10) & 0xFFF;
    actor->unk62 = (actor->unk62 + 8) & 0xFFF;
}
/* Main A0D capture-controller lifecycle. Initializes the model and camera focus, dispatches approach and
 * defeat phases, renders when visible, and publishes its position. */
void f_UpdateEvilPigCaptureControllerActor(Actor *actor)
{
    switch (actor->state) {
    case 0: /* the bag; above the arena until the introduction asks for it */
        switch (actor->subState) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0xA) != 0) {
                break;
            }
            actor->radius = 0x190;
            actor->width = 0x320;
            actor->heightOffset = 0x64;
            actor->height = 0xC8;
            actor->unk62 = 0x400;
            S16_AT(actor, 0x78) = 0x500;
            S16_AT(actor, 0x7A) = 0x2980;
            actor->unk7C = -0x834;
            S16_AT(actor, 0x32) = -0x834;
            actor->scriptArg2 = 0;
            actor->flags = 1;
            actor->onGround = 0;
            S16_AT(actor, 0x60) = 0;
            actor->unk64 = 0;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->unk7E = 0x1FA0;
            actor->timer = 0;
            D_1F800248 = actor;
            S16_AT(actor, 0x2E) = ((rsin(actor->scriptArg2) * 1280) >> 12) + 0x2980;
            S16_AT(actor, 0x36) = 0x1FA0;
            if (D_800BFA1A & 8) {
                actor->state++;
            } else {
                actor->subState++;
                S16_AT(actor, 0x32) -= 0x7D0;
            }
            f_SetCameraFocusPosition(POS(actor));
            break;
        case 1:
            break;
        case 2: /* coming down, with the camera on it */
            S16_AT(actor, 0x32) += 0x10;
            if (actor->unk7C < S16_AT(actor, 0x32)) {
                S16_AT(actor, 0x32) = actor->unk7C;
                f_RestorePreviousCameraMode();
                actor->subState++;
            } else {
                f_SetCameraFocusPosition(POS(actor));
            }
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 3: /* floating until the introduction ends */
            if (g_ScriptedInteractionMode == 0) {
                actor->state = 1;
                actor->subState = 0;
            }
            S16_AT(actor, 0x32) = AS_U16(actor->unk7C) + (rsin(S16_AT(actor, 0x60)) >> 4);
            S16_AT(actor, 0x60) = (U16_AT(actor, 0x60) + 0x40) & 0xFFF;
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        }
        break;
    case 1: /* fighting; it circles round the arena */
        switch (actor->subState) {
        case 0: /* idle: turn to the side, or to Tomba when he holds the Pig (then sub-state 1) */
            f62f4_circle(actor);
            f_UpdateEvilPigCaptureDeformation(actor);
            if (D_1F800246_u8 == 0) {
                actor->rotY = actor->unk62;
            } else {
                actor->subStep = 1;
                actor->subState++;
                actor->rotY = f_StepWrappedAngleToward((s16)(f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ) - 0x400), actor->rotY, 0x80);
            }
            S16_AT(AS_S32(actor->parts[0]), 8) += 0x40;
            S16_AT(AS_S32(actor->parts[0]), 8) &= 0xFFF;
            S16_AT(actor, 0x32) = AS_U16(actor->unk7C) + (rsin(S16_AT(actor, 0x60)) >> 4);
            S16_AT(actor, 0x60) = (U16_AT(actor, 0x60) + 0x40) & 0xFFF;
            {
                s16 d = g_Tomba_yInt - actor->unk7C;
                if ((u16)(d + 0x20) > 0x40) {
                    s16 m = __builtin_abs(d);
                    s16 n;
                    if (m > 0x200) {
                        m = 0x200;
                    }
                    if (d < 0) n = -m; else n = m;
                    actor->unk7C += n >> 4;
                } else {
                    actor->unk7C = g_Tomba_yInt;
                }
            }
            break;
        case 1: /* open, waiting for the throw */
            if (D_800BF841 == 0) {
                f62f4_circle(actor);
            }
            f_UpdateEvilPigCaptureActorPresentation(actor);
            break;
        case 2: /* swallowing */
            f_UpdateEvilPigCaptureApproachSequence(actor);
            break;
        case 3: /* the last time */
            f_UpdateEvilPigDefeatAndRewardSequence(actor);
            break;
        }
        if (actor->active == 0 && f_TestEvilPigCaptureActorVisible(actor) != 0) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        /* Tell the others where it is. */
        D_1F800240 = S16_AT(actor, 0x2E);
        D_1F800242 = S16_AT(actor, 0x32);
        D_1F800244 = S16_AT(actor, 0x36);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800E806E;
/* Points the camera above the actor. Returns 1 when the camera is there. */
s32 f_RunCameraFocusOnActor(u8 *p)
{
    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        f_SetCameraMode(8);
        g_CameraState.focusX = *(u16 *)(p + 0x2E);
        g_CameraState.focusY = *(u16 *)(p + 0x32) + 0x4B0;
        g_CameraState.focusZ = *(u16 *)(p + 0x36);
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

extern s16 D_80124F34[];
extern s16 D_800E8046;
/* Lowers the actor 0x10 a frame with an effect under it. Returns 1 near the floor. */
s32 f_LowerActorToBattleFloor(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80124F34[g_GameState.area - 10], p + 0x2C, -0x32);
        goto end;
    case 1:
        y = *(u16 *)(p + 0x32) + 0x10;
        *(s16 *)(p + 0x32) = y;
        *(s16 *)(*(u8 **)(p + 0x38) + 0x2E) = y;
        if (*(s16 *)(p + 0x32) >= D_800E8046 - 0xF0) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

/* Ends the effect that f_LowerActorToBattleFloor started and plays the landing sound. */
s32 f_EndBattleFloorEffect(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x38), 4) = 2;
    f_PlaySoundEffect(0x37, 0x16, 0);
    return 1;
}

extern u8 *g_FileTableEntry11;
extern s16 g_CameraYaw_s16;
extern s16 D_1F8000F0;
/* Reads the backdrop layer header, then scrolls the layer with the camera. */
void f_UpdateTilemapLayerScroll(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
    s32 x, y;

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
            s32 h = 0x8E8;
            u16 l1;
            u16 l0;
            h = (a[0x11] * h) / 144;
            l1 = *(u16 *)(p + 0xE);
            l0 = *(u16 *)(p + 0x10);
            {
                u8 *b0 = p + 0x14;
                u8 *b1;
                u8 *b2;
                *(u8 **)(a + 0x18) = b0;
                *(u16 *)(a + 0x2C) = 0x280;
                *(u16 *)(a + 0x30) = 0x280;
                b1 = b0 + l0;
                b2 = b1 + l1;
                *(s16 *)(a + 0x2E) = 0x8E8;
                a[0x38] = 1;
                *(u8 **)(a + 0x1C) = b2;
                *(u8 **)(a + 0x14) = b1;
                *(u8 **)(a + 0x34) = *(u8 **)(a + 0x1C);
            }
            *(u16 *)(a + 0x32) = h;
        }
        break;
    case 2: break;
    case 1:
        { s32 k = g_CameraYaw_s16; u16 w = *(u16 *)(a + 0x2C); x = ((w + 0x140) >> 1) - ((k * w) >> 12); }
        while (x < 0) {
            x += *(u16 *)(a + 0x30);
        }
        while (x >= *(u16 *)(a + 0x30)) {
            x -= *(u16 *)(a + 0x30);
        }
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 - 0x50;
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

typedef struct {
    u32 tag;
    u32 rgbc;
    u32 xy;
    u16 uv;
    u16 clut;
} T2Sprt16;
extern T2Sprt16 *g_UiPrimitiveCursor_T2Sprt16Ptr;
/* Draws the scrolling backdrop: a screen of 16x16 tiles from a map that wraps round. */
void f_DrawWrappedTilemapLayer(u8 *a)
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
            p->uv = ((t << 4) & 0xF0) | ((t & 0xF0) << 8);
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
    last->tag = (last->tag & 0xFF000000) | g_RenderOrderingTables[0x7FF];
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    q = p;
    p = (T2Sprt16 *)((u32 *)p + 3);
    *(T2Sprt16 **)&g_RenderOrderingTables[0x7FF] = q;
    g_UiPrimitiveCursor_T2Sprt16Ptr = p;
}

extern Range D_80125748[];
extern Range D_80125760[];
extern Range D_8012578C[];
extern Range D_801257C4[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80125748;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_80125760;
        n = 0x9;
        base = 0x19A;
        break;
    case 2:
        t = D_8012578C;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_801257C4;
        n = 9;
        base = 0x272;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_80125160;
void f_LoadAreaAudioResourcesA0D(void) {
    f_OpenSequencedMusicSlot(0xA, &D_80125160, 0x10, g_ResidentMusicVabId);
}

extern u8 D_8012583C[];
extern u16 g_GroundFlags;
/* Updates one of the things that fall from above on Tomba: each waits its own time, then drops where he is at
 * that moment. */
void f_UpdateFallingStalactiteActor(u8 *a)
{
    u8 *p;
    u8 *p2;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0xC) != 0) {
            break;
        }
        S16_AT(a, 0x80) = 0x28;
        S16_AT(a, 0x82) = 0x50;
        S16_AT(a, 0x84) = 0xDC;
        S16_AT(a, 0x86) = 0xDC;
        a[0] = 1;
        S16_AT(a, 0x40) = D_8012583C[a[3]];
        a[4] = 1;
        break;
    case 1:
        switch (a[5]) {
        case 0: /* wait, then appear over his head */
            if (g_UsingItem != 0) {
                break;
            }
            if (--S16_AT(a, 0x40) != 0) {
                break;
            }
            a[0] = 1;
            S16_AT(a, 0x40) = 0x3C;
            a[5]++;
            {
                Tomba *tomba = g_Tomba;
                S16_AT(a, 0x2E) = tomba->x;
                S16_AT(a, 0x32) = tomba->y - 0xA28;
                S16_AT(a, 0x36) = tomba->z;
                a[0x2A] = tomba->zone;
            }
            f_ResolveAreaPlaneSurfaceAngles(a);
            {
                s16 x = g_GroundHeight;
                s16 y = g_GroundFlags;
                a[0x29] = 0;
                S16_AT(a, 0x76) = x;
                S16_AT(a, 0x78) = y;
            }
            f_PlaySoundEffect(6, 0x12, 0);
            break;
        case 1: /* falling */
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            if (g_UsingItem != 0) {
                break;
            }
            S16_AT(a, 0x32) += 0x82;
            if (--S16_AT(a, 0x40) > 0) {
                /* It hit something, or the ground; flag 0x8000 of the ground: it vanishes with no pieces. */
                if (a[0x29] == 0) {
                    if (S16_AT(a, 0x32) >= S16_AT(a, 0x76)) {
                        goto l78;
                    }
                    break;
                }
                f_PlaySoundEffect(0x8C, 0, 0);
                f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, 0xD);
                p = a + 0x2C;
                f_SpawnTransientEffectAtFixedPosition(0xE03, p, -0x14);
                f_SpawnTransientEffectAtFixedPosition(0xE05, p, -0x14);
                S16_AT(a, 0x40) = 1;
                a[5]++;
                break;
            l78:
                if (S16_AT(a, 0x78) & 0x8000) {
                    f_PlaySoundEffect(7, 0, 0);
                    f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x50);
                done:
                    a[0] = 2;
                    a[4] = 3;
                    break;
                }
                f_PlaySoundEffect(0x8C, 0, 0);
                f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, 0xD);
                p2 = a + 0x2C;
                S16_AT(a, 0x32) = S16_AT(a, 0x76);
                f_SpawnTransientEffectAtFixedPosition(0xE03, p2, -0x14);
                f_SpawnTransientEffectAtFixedPosition(0xE05, p2, -0x14);
                S16_AT(a, 0x40) = 8;
                a[5]++;
                break;
            }
            goto done;
        case 2: /* broken pieces */
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            if (--S16_AT(a, 0x40) == 0) {
                a[0] = 2;
                a[4] = 3;
                f_SpawnTransientEffectAtFixedPosition(0xE06, a + 0x2C, -0x14);
            }
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateFallingStalactiteActor();
u8 *f_SpawnFallingStalactiteActor(s32 a)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    if (p == 0) {
        return 0;
    }
    *(void **)(p + 0x1C) = f_UpdateFallingStalactiteActor;
    p[2] = 0x51;
    p[3] = a;
    return p;
}

typedef struct { u16 a, b, c, d; } Box4;
extern Box4 D_80125840[];
void f_UpdateLedgeActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->radius = D_80125840[actor->subtype].a;
        actor->width = D_80125840[actor->subtype].b;
        actor->heightOffset = D_80125840[actor->subtype].c;
        actor->height = D_80125840[actor->subtype].d;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY - actor->y));
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}
