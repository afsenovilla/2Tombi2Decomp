/* BIN/A0F.BIN: the last Evil Pig battle. An area overlay: its actors, its terrain and drawing rules, and its
 * scenes. Only one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"
typedef struct { s16 x, y, w, h; } ClutRect;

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
/* Tomba against the actor's cylinder. -1 = apart, 3 = its underside stopped a jump. */
s32 f_ResolveTombaCylinderVerticalContact(Tomba *tomba, u8 *b) {
    s16 dx, dz, dy, d;
    u16 h, r, bh, ah;
    s32 y;

    dx = tomba->x - S16_AT(b, 0x2E);
    dz = tomba->z - S16_AT(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (tomba->radius + S16_AT(b, 0x80) < r) {
        return -1;
    }
    {
        dy = tomba->y - U16_AT(b, 0x32);
        bh = U16_AT(b, 0x84); ah = tomba->heightOffset; h = bh + ah;
        if ((u16)(dy + h) > tomba->height + S16_AT(b, 0x86)) {
        fail:
            return -1;
        }
        if (dy < 0) {
            d = -h;
        } else {
            d = (S16_AT(b, 0x86) - bh) + (tomba->height - ah);
        }
        if (d <= 0) {
            if (tomba->airState & 1) {
                goto fail;
            }
            b[0x29] = 1;
            POS_Y(tomba) = (S16_AT(b, 0x32) + d) << 16;
            f_ApplyTombaSupportedContactState(tomba);
            return 2;
        }
        y = S16_AT(b, 0x32) + d;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
        if (tomba->airState == 1 && tomba->velY < 0) {
            tomba->velY = 0;
        }
        return 3;
    }
}

extern s32 D_1F800098;
extern void (*D_8009D1D4[])(void);
extern void (*D_8009D22C[])(void);
extern void (*D_8009D314[])(u8 *);
extern void (*D_8009D52C[])(u8 *);
extern void (*D_800A4AF8[])(void);
extern void (*D_800A4B50[])(void);
extern void (*D_800A4AA0[])(u8 *);
extern u8 g_CameraState_u8Array[];
extern u8 D_1F8000DC[];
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

extern s32 D_1F800088;
extern u8 *D_1F800084;
/* Tests Tomba's contact point against an actor part offset along the actor's rotation. It checks radial and
 * vertical bounds, records the contacted part, and applies the vertical correction used by the support
 * solver. */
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

extern u8 g_ActorLoopCount_u8;
/* Resolves contact between the active collider and one rotated actor part, including support state, side
 * classification, and collision response. */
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
    g_ActorLoopCount_u8 = 0;
}

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
/* Contact of Tomba with the end of an arm 110 units long, turned by the angle c+0xC. Returns 0 no contact, 1
 * pushed aside, 2 standing on it, 3 hit it with his head. */
s32 f_LandTombaOnRotatedPart(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 tt;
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
    tt = dz;
    /* beside it */
    if (tomba->health == 0 || tomba->interaction != 0 || (s16)r > actor->radius + tomba->radius - 0x14) {
        if (f_TestWrappedAngleSide(tt, actor->rotY, 0) != 0) {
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
                do {
                    tomba->y = cy - (k + AS_U16(actor->heightOffset));
                } while (0);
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

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListB;
/* Tests the list A actors against the list B actors. */
void f_ResolveListAListBContacts(void)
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
            g_ActorLoopCount_u8 = g_ActorListBCount;
            while (g_ActorLoopCount_u8 != 0) {
                o = *m;
                g_ActorLoopCount_u8--;
                m++;
                if (o->flags & 1) {
                    switch (o->variant) {
                    case 0x17:
                        f_PushActorOutsidePartCylinder(e, o, o->parts[0]);
                        break;
                    case 0x18:
                        if (e->flags == 4 && f_TestActorPairCylinderOverlap(e) != 0) {
                            e->behaviour = 1;
                            e->flags = 10;
                        }
                        break;
                    case 0x64:
                        if (e->variant == 0x6A) {
                            f_ResolveObjectContact(e, o);
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
/* Tests every active world actor against the list A actors of variant 0x6A. */
void f_ResolveActiveActorListAContacts(void)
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
        g_ActorLoopCount_u8 = g_ActorListACount;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if ((e->flags & 1) && e->variant == 0x6A && f_TestActorCylinderOverlap(p, e) != 0) {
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
                    g_ActorLoopCount_u8 = 0;
                }
            }
        }
    }
}

extern u8 g_Tomba[];
s32 f_DispatchAttackSceneryContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    u8 k;
    Tomba *tomba;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    a = g_ActiveWorldActors;
    if (a == NULL) {
        return;
    }
    tomba = g_Tomba;
    for (; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = g_ActorListBCount;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 23:
                        k = a->variant;
                        if ((k == 0 || b != tomba->supportTarget) && b->unk47 != 2 && (k != 0 || b != tomba->supportTarget)) {
                            f_ResolveActiveColliderPartContact(a, b, AS_S32(b->parts[0]), 0x1200);
                        }
                        break;
                    case 7:
                        f_ResolveActiveColliderRotatedPartContact(a, b, AS_S32(b->parts[0]));
                        break;
                    }
                }
            }
        }
    }
}

extern s8 g_SceneState[];
extern u8 g_ScriptedInteractionMode;
/* f_HurtTombaByCopiedWeapon, inlined */
static inline void inl_8010AEE4(Tomba *tomba, Actor *actor) {
    u16 var_v0;

    if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        if (actor->animation & 1) {
            var_v0 = tomba->planeYaw + 0x800;
        } else {
            var_v0 = tomba->planeYaw;
        }
        tomba->hitAngle = (s8) (var_v0 >> 4);
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
    }
}
/* f_DispatchTombaEnemyContacts, inlined */
static inline void inl_8010AF60(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *p;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p->flags & 1) {
            if (p->variant != 0x6A) {
                if (p->variant == 0xD3) {
                    inl_8010AEE4(tomba, p);
                }
            } else {
                f_ResolveTombaEvilPigContact(tomba, p);
            }
        }
    }
}
static inline void inl_list148_8010A7A8(Tomba *tomba)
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
            case 18:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 7:
                f_LandTombaOnRotatedPart(tomba, b, AS_S32(b->parts[0]));
                break;
            case 23:
                if (b->unk47 == 2) {
                    f_ResolveTombaPartCylinderContact(tomba, b, AS_S32(b->parts[0]));
                } else {
                    f_ResolveActorAgainstPartCylinderContact(tomba, b, AS_S32(b->parts[0]));
                }
                break;
            }
        }
    }
}
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void)
{
    Tomba *tomba = g_Tomba;
    u16 v, m;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    case 0:
    case 6:
        break;
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_list148_8010A7A8(tomba);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(tomba);
        inl_8010AF60(tomba);
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_list148_8010A7A8(tomba);
        }
        break;
    }
    f_ResolveActiveActorListAContacts();
    f_DispatchAttackSceneryContacts();
    f_ResolveListAListBContacts();
    if (g_ScriptedInteractionMode == 0 && g_SceneState[5] == 0) {
        v = tomba->groundFlags;
        m = v & 0xF00;
        if (v & 0x8000) {
            tomba->groundFlags = 0;
            g_SceneState[0x16] = 0;
            if (m == 0x700) {
                tomba->flags = 3;
                tomba->state = 2;
                tomba->subState = 5;
                tomba->step = 0;
                tomba->subStep = 0;
            }
        }
    }
}

extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern void *D_1F800080;
/* Looks for an actor that Tomba can hold on to or stand on. */
void *f_FindTombaSupportActor(Tomba *tomba)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;

    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 7:
                if (f_CheckTombaRotatedCircularContact(tomba, p, *(void **)(p + 0xC0)) != 0) {
                    tomba->supportKind = 3;
                    D_1F800080 = p;
                    g_ActorLoopCount_u8 = 0;
                }
                break;
            case 0x17:
                if (p[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(tomba, p, *(void **)(p + 0xC0)) != 0) {
                    u16 x = *(u16 *)(p + 0x80);
                    u16 y;
                    p[0x29] = 1;
                    y = tomba->radius;
                    tomba->supportKind = 1;
                    tomba->unk15C = 0;
                    D_1F800080 = p;
                    g_ActorLoopCount_u8 = 0;
                    tomba->supportDistance = x + y - 0xC;
                }
                break;
            }
        }
    }
    return D_1F800080;
}

extern u16 g_TombaZ_u16;
extern u16 g_TombaX_u16;
void f_HandleTombaTerrainHazard(u8 *a)
{
    u16 v, m;
    if (g_ScriptedInteractionMode == 0 && g_SceneState[5] == 0) {
        v = *(u16 *)(a + 0x6A);
        m = v & 0xF00;
        if (v & 0x8000) {
            *(u16 *)(a + 0x6A) = 0;
            g_SceneState[0x16] = 0;
            if (m == 0x700) {
                a[0] = 3;
                a[4] = 2;
                a[5] = 5;
                a[6] = 0;
                a[7] = 0;
            }
        }
    }
}

/* Adapts the rotated circular-contact test to Tomba's support system and records the resulting support class on
 * successful contact. */
void f_ResolveTombaRotatedCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(tomba, b, *(void **)(b + 0xC0)) != 0) {
        tomba->supportKind = 3;
        D_1F800080 = b;
        g_ActorLoopCount_u8 = 0;
    }
}

/* Lets Tomba hold on to the actor's first part when the support point touches it. */
void f_TryAttachTombaToPart0Support(Tomba *tomba, u8 *b)
{
    u16 t, u;
    if (b[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
        t = *(u16 *)(b + 0x80);
        b[0x29] = 1;
        u = tomba->radius;
        tomba->supportKind = 1;
        tomba->unk15C = 0;
        D_1F800080 = b;
        g_ActorLoopCount_u8 = 0;
        tomba->supportDistance = t + u - 0xC;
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

extern u8 *D_800E7FD8;
void f_ResolveActiveColliderPart0Contact(Actor *actor, Actor *other)
{
    if (other->unk47 != 2 && (actor->variant != 0 || other != D_800E7FD8)) {
        f_ResolveActiveColliderPartContact(actor, other, other->parts[0], 0x1200);
    }
}

s32 f_TestModelPartContact(Tomba *tomba, Actor *actor) {
    return f_LandTombaOnRotatedPart(tomba, actor, AS_S32(actor->parts[0]));
}

void f_HurtTombaByCopiedWeapon(Tomba *tomba, Actor *actor) {
    u16 var_v0;

    if (f_TestActorCylinderOverlap() != 0) {
        if (actor->animation & 1) {
            var_v0 = tomba->planeYaw + 0x800;
        } else {
            var_v0 = tomba->planeYaw;
        }
        tomba->hitAngle = (s8) (var_v0 >> 4);
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
    }
}

void f_DispatchTombaEnemyContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *p;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p->flags & 1) {
            if (p->variant != 0x6A) {
                if (p->variant == 0xD3) {
                    inl_8010AEE4(tomba, p);
                }
            } else {
                f_ResolveTombaEvilPigContact(tomba, p);
            }
        }
    }
}

void f_DispatchTombaSceneryContacts(Tomba *tomba)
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
            case 0x12:
                f_ResolveTombaType12ActorContact(tomba, e);
                break;
            case 7:
                f_LandTombaOnRotatedPart(tomba, e, e->parts[0]);
                break;
            case 0x17:
                if (e->unk47 == 2) {
                    f_ResolveTombaPartCylinderContact(tomba, e, e->parts[0]);
                } else {
                    f_ResolveActorAgainstPartCylinderContact(tomba, e, e->parts[0]);
                }
                break;
            }
        }
    }
}

void f_UpdateTombaAttachedActorTransform(void *arg0, void *arg1) {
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

extern u8 D_800BF840;
extern u16 g_ButtonsHeld;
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
        f_UpdateTombaClingVerticalMotion(a, b, 3);
    }
}

extern u16 g_FrameCounter;
/* Moves Tomba while he clings to a moving support (+0x10). skip: only keep him in place. */
s32 f_UpdateTombaClingToPole(u8 *a, u8 *b, s32 skip) {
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
        return 0;
    }
    S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
    return 1;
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
    if (!(D_800BFA1A & 0x20)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        tomba->state = 4;
    }
}

/* Updates Tomba hanging on an actor of this area. */
s32 f_UpdateTombaClingAttachment(Tomba *tomba, s32 arg1) {
    s32 var_a3;
    void *temp_a1;

    temp_a1 = tomba->supportTarget;
    var_a3 = 0;
    if ((U8_AT(temp_a1, 0xC) == 4) && (U8_AT(temp_a1, 2) == 0x17)) {
        var_a3 = f_UpdateTombaClingToPole(tomba, (s32) temp_a1, arg1);
    }
    return var_a3;
}

typedef struct { u16 lo; u16 hi; } Fix;
typedef struct {
    Fix at[3];
    Fix pos[3];
    s16 dir[3];
    u8 pad1E[0x2A];
    u8 m[0x20];
} Cam;
extern Cam g_Camera_Cam;
extern u16 g_CameraDistance;
void f_UpdateEvilPigBattleCameraTracking2(u8 *a, u8 *b, s32 ang)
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
    c = &g_Camera_Cam;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        S32_AT(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = U16_AT(b, 0x2E) + ((rcos(t) * dist) >> 12);
    z = U16_AT(b, 0x36) - ((rsin(t) * dist) >> 12) - g_Camera_Cam.at[2].hi;
    x = x - g_Camera_Cam.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    S32_AT(&g_Camera_Cam, 0) += rcos(t) * dist;
    S32_AT(&g_Camera_Cam, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern u8 g_Camera_u8Array[];
void f_PlaceBattleCameraBesideEvilPig(u8 *a, u8 *b)
{
    s16 ang;
    s32 x, z;
    s16 dx, dz, r, dist;
    s32 k;
    u16 t;
    s16 d16;

    {
        Tomba *tomba = g_Tomba;
        ang = tomba->rotY;
        if (tomba->x > S16_AT(b, 0x2E)) {
            ang -= 0x100;
        } else {
            ang += 0x100;
        }
    }
    {
        u8 *c = g_Camera_u8Array;
        t = U16_AT(b, 0x7C);
        d16 = U16_AT(c, 6) + 0xC8 - t;
        if ((u16)(d16 + 10) >= 0x15) {
            S32_AT(c, 4) -= d16 << 13;
        } else {
            U16_AT(c, 6) = t - 0xC8;
            a[0x66] |= 2;
        }
    }
    k = 0x578;
    x = U16_AT(b, 0x2E) + ((rcos(ang) * k) >> 12);
    {
        u8 *c = g_Camera_u8Array;
        z = U16_AT(b, 0x36) - ((rsin(ang) * k) >> 12) - U16_AT(c, 0xA);
        dz = z;
        dx = x - U16_AT(c, 2);
        r = ratan2(-dz, dx);
        dist = SquareRoot0(dx * dx + dz * dz);
        S32_AT(c, 0) += rcos(r) * dist;
        S32_AT(c, 8) -= rsin(r) * dist;
    }
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosBE48;
extern u8 g_CameraUp;
extern s16 g_CameraDistance_s16_6;
extern u8 D_1F800246_u8_3;
extern u8 *D_1F800248_u8Ptr;
extern u8 *D_1F80024C_u8Ptr_2;
extern u8 g_SceneState_u8Array_22[];
extern u8 g_Camera_u8Array_5[];
void f_PlaceBattleCameraBesideEvilPig(u8 *a, u8 *b);
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    u8 *g;
    u8 *m;
    PosBE48 pos;

    switch (a[3]) {
    case 0:
        S16_AT(a, 0x26) = -0x3E8;
        g_CameraUp = 2;
        S16_AT(a, 0x56) = 0;
        g_CameraDistance_s16_6 = -0x6D6;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8_3 != 0) {
            a[0x64] |= 0x80;
            a[3]++;
            ((void (*)())f_PlaceBattleCameraBesideEvilPig)(a, D_1F800248_u8Ptr, 0);
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_2 + 0x2C);
        }
        break;
    case 2:
        if (D_1F800246_u8_3 == 0) {
            a[0x64] &= 0x7F;
            a[3]++;
            g_CameraUp = 2;
            S16_AT(a, 0x56) = 0;
            g_CameraDistance_s16_6 = -0x8CA;
            f_UpdateCameraFollowTomba();
            S16_AT(a, 0x68) = 0xC;
        } else if (D_1F800246_u8_3 == 1) {
            ((void (*)())f_PlaceBattleCameraBesideEvilPig)(a, D_1F800248_u8Ptr, 0);
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_2 + 0x2C);
        } else if (D_1F800246_u8_3 == 2) {
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_2 + 0x2C);
            pos.x = U16_AT(D_1F800248_u8Ptr, 0x2E);
            pos.y = U16_AT(D_1F800248_u8Ptr, 0x7C) - 0x64;
            pos.z = 0xAF0;
            f_ApproachFixedPosition3D(g_Camera_u8Array_5, &pos, 0);
        } else {
            f_ApproachCameraPositionAndRebuildView(a, D_1F800248_u8Ptr + 0x2C);
            pos.x = U16_AT(D_1F800248_u8Ptr, 0x2E);
            pos.y = U16_AT(D_1F800248_u8Ptr, 0x7C) - 0x64;
            pos.z = 0xAF0;
            f_ApproachFixedPosition3D(g_Camera_u8Array_5, &pos, 0);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x68) == 0) {
            g = g_SceneState_u8Array_22;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        break;
    }
    m = g_Camera_u8Array_5;
    if (S16_AT(m, 6) < -0x3366) {
        a[0x74] = 2;
        S16_AT(m, 6) = -0x3366;
        S16_AT(a, 0x4A) = -0x3366;
    } else {
        a[0x74] = 0;
    }
}

/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
}

/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void) {
}

typedef struct { s16 x, y, z, pad; } SVecC0A8;
extern SVecC0A8 g_ScratchVectorA_SVecC0A8;
extern SVecC0A8 g_ScratchVectorB_SVecC0A8;
extern u8 *D_1F80024C_u8Ptr;
/* Returns whether a copied weapon is within 230 units of the Last Evil Pig model attachment point on all
 * three axes. */
s32 f_TestLastEvilPigCopiedWeaponNearOwner(Actor *actor)
{
    u8 *t;
    u16 x, y, z;
    u8 *p;
    s32 c;

    g_ScratchVectorA_SVecC0A8.x = 0;
    g_ScratchVectorA_SVecC0A8.y = -0x64;
    g_ScratchVectorA_SVecC0A8.z = 0;
    t = D_1F80024C_u8Ptr;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA_SVecC0A8, &g_ScratchVectorB_SVecC0A8);
    p = *(u8 **)(t + 0xE4);
    z = *(u16 *)(p + 0x34) + g_ScratchVectorB_SVecC0A8.z;
    c = (u16)(z - actor->z + 0xE6) < 0x1CD;
    x = *(u16 *)(p + 0x2C) + g_ScratchVectorB_SVecC0A8.x;
    y = *(u16 *)(p + 0x30) + g_ScratchVectorB_SVecC0A8.y;
    if (c && (u16)(x - actor->x + 0xE6) < 0x1CD) {
        return (u16)(y - actor->y + 0xE6) < 0x1CD;
    }
    return 0;
}

typedef struct { s16 x, y, z, pad; } SVec;
extern SVec g_ScratchVectorA;
extern SVec g_ScratchVectorB;
extern u16 g_LastEvilPigCopiedWeaponInitialSpeedById[];
/* f_PlaceCopiedWeaponInHand_8010DAC4, inlined */
static inline void inl_8010DAC4(Actor *actor)
{
    u8 *t = D_1F80024C_u8Ptr;
    if (actor->subtype == 0) {
        g_ScratchVectorA.y = -0xB4;
    } else {
        g_ScratchVectorA.y = -0x3C;
    }
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.z = 0;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    actor->x = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    actor->y = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    actor->z = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}
/* f_SetCopiedWeaponSpeed, inlined */
static inline void inl_8010D924(Actor *actor)
{
    u16 v = g_LastEvilPigCopiedWeaponInitialSpeedById[actor->subtype];
    actor->timer = 2;
    actor->speed = v;
}
/* Initializes a copied Blackjack, Grapple, or Doka Pin actor from the Last Pig model transform,
 * weapon-indexed speed, movement plane, and trail. */
void f_InitializeLastEvilPigCopiedCloseRangeWeaponFlight(Actor *actor)
{
    u8 *b = (u8 *)&actor->unk60;
    switch ((actor->animation >> 1) & 3) {
    case 0:
    case 1:
        *(u16 *)(b + 0xA) = 0;
        break;
    case 2:
        *(u16 *)(b + 0xA) = 0xE40;
        break;
    case 3:
        *(u16 *)(b + 0xA) = 0xC10;
        break;
    }
    actor->animation &= 7;
    actor->rotZ = *(u16 *)(b + 0xA);
    inl_8010D924(actor);
    inl_8010DAC4(actor);
    f_SpawnLinkedActorTrailEffect(actor, actor->subtype);
}

/* Runs contact and speed-reduction subphases for the copied close-range weapon family before return flight. */
void f_UpdateLastEvilPigCopiedCloseRangeImpactRetraction(u8 *a)
{
    u8 *m = a + 0x60;

    switch (a[7]) {
    case 0:
        a[7] = 1;
        *(s16 *)(m + 6) = 3;
    case 1:
        if (a[0x2B] != 0) {
            a[6] = 8;
            *(s16 *)(a + 0x44) = 0;
            return;
        }
        *(s16 *)(a + 0x40) = 1;
        a[7]++;
        return;
    case 2:
        if (a[0x2B] != 0) {
            *(s16 *)(a + 0x44) = 0;
            a[7]++;
            return;
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[7]++;
        }
        return;
    case 3:
        if (a[3] == 0) {
            *(s16 *)(a + 0x44) -= *(s16 *)(m + 0x16);
            if (*(s16 *)(a + 0x44) < 0 || a[0x2B] != 0) {
                *(s16 *)(a + 0x44) = 0;
                a[0] = 2;
                a[6]++;
            }
        } else {
            *(s16 *)(a + 0x44) -= *(s16 *)(m + 0x16);
            if (*(s16 *)(a + 0x44) < 0x46 || a[0x2B] != 0) {
                *(s16 *)(a + 0x44) = 0;
                a[0] = 2;
                a[6]++;
            }
        }
        break;
    }
}

/* f_UpdateLastEvilPigCopiedCloseRangeWeaponFlightState2, inlined */
static inline s32 inl_8010DA1C(Actor *actor)
{
    s32 r;
    if (f_ResolveActorAreaPlanePosition(actor) < 0) {
        f_ApplyAreaPlaneDirectionToActor(actor);
        r = 1;
    } else {
        f_ApplyAreaPlaneDirectionToActor(actor);
        if (actor->hitAngle != 0) {
            r = 0;
        } else {
            r = f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) > 0;
        }
    }
    if (r != 0) {
        actor->flags = 2;
        actor->hitAngle = 2;
        f_PlaySoundEffect(0xE, 0, 0);
        f_SpawnImpactTransientEffect(2, POS(actor), 0, (u8 *)&actor->unk68);
        return 1;
    }
    return 0;
}
static inline s32 close_pitch(Actor *actor, u8 *own)
{
    u8 *m = (u8 *)&actor->unk60;
    u8 *p = *(u8 **)(own + 0xE4);
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = S16_AT(p, 0x2C) - actor->x;
    dy = S16_AT(p, 0x30) - actor->y;
    dz = S16_AT(p, 0x34) - actor->z;
    s2 = rcos(-S16_AT(m, 8));
    c2 = rsin(-S16_AT(m, 8));
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Adapted copy of Tomba's Grapple-family flight machine. It launches from the Last Pig, handles terrain,
 * retracts, homes back to the Pig, and signals actor completion. */
void f_UpdateLastEvilPigCopiedCloseRangeWeaponFlight(Actor *actor)
{
    u8 *b = (u8 *)&actor->unk60;
    u8 *own = D_1F80024C_u8Ptr;
    s32 g;
    s32 s;

    switch (actor->step) {
    case 0:
        f_InitializeLastEvilPigCopiedCloseRangeWeaponFlight(actor);
        actor->step++;
        break;
    case 1:
        inl_8010DAC4(actor);
        f_PlaySoundEffect(0xB, -3, 0x14);
        actor->flags = 1;
        actor->step++;
        f_HandleGrappleWeaponTerrainImpact(actor);
        break;
    case 2:
        inl_8010DAC4(actor);
        actor->subStep = 0;
        actor->step++;
        inl_8010DA1C(actor);
        break;
    case 3:
        f_UpdateLastEvilPigCopiedCloseRangeImpactRetraction(actor);
        break;
    case 4:
        actor->step++;
        U16_AT(b, 0xA) -= 0x500;
    case 5:
        S16_AT(b, 6) = 2;
        U16_AT(b, 0xA) -= 0x40;
        actor->speed += 0x28;
        if (actor->speed > 0x3C) {
            actor->timer = 0;
            actor->step++;
        }
        break;
    case 6:
        S16_AT(b, 0x12) = 1;
        S16_AT(b, 0x14) = f_CalculateYawFromPositionToPoint(POS(actor), S16_AT(*(u8 **)(own + 0xE4), 0x2C), S16_AT(*(u8 **)(own + 0xE4), 0x34));
        S16_AT(b, 0xA) = close_pitch(actor, own);
        actor->speed += 0x32;
        if (actor->speed > 0x1A4) {
            actor->speed = 0x1A4;
        }
        if (f_TestLastEvilPigCopiedWeaponNearOwner(actor) == 0) {
            break;
        }
    case 7:
    case 8:
        actor->flags = 2;
        actor->state++;
        return;
    }
    if (U16_AT(own, 4) != 0x501) {
        actor->flags = 2;
        actor->state = 3;
        return;
    }
    if (actor->step < 3) {
        return;
    }
    if (actor->animation & 1) {
        g = 0x800 - U16_AT(b, 0xA);
    } else {
        g = U16_AT(b, 0xA);
    }
    if (S16_AT(b, 0x12) == 0) {
        s32 ang = (s16)g;
        POS_Y(actor) += (rsin(ang) * actor->speed) << 4;
        s = (rcos(ang) * actor->speed) >> 4;
        POS_X(actor) += actor->velX * s;
        POS_Z(actor) += actor->velZ * s;
        inl_8010DA1C(actor);
    } else {
        s32 ang = (s16)g;
        POS_Y(actor) += (rsin(ang) * actor->speed) << 4;
        s = (rcos(ang) * actor->speed) >> 4;
        if (s < 0) {
            s = -s;
        }
        POS_X(actor) += (rcos(S16_AT(b, 0x14)) * s) >> 4;
        POS_Z(actor) -= (rsin(S16_AT(b, 0x14)) * s) >> 4;
    }
}

/* Initializes a copied boomerang from the Last Pig model transform, weapon-indexed speed, plane orientation,
 * trail, and contact timers. */
void f_InitializeLastEvilPigCopiedBoomerangFlight(Actor *actor)
{
    u8 *b = (u8 *)&actor->unk60;
    u8 *t;

    switch ((actor->animation >> 1) & 3) {
    case 0:
    case 1:
        *(u16 *)(b + 0xA) = 0;
        break;
    case 2:
        *(u16 *)(b + 0xA) = 0xE40;
        break;
    case 3:
        *(u16 *)(b + 0xA) = 0xC20;
        break;
    }
    actor->animation &= 7;
    inl_8010D924(actor);
    f_SpawnLinkedActorTrailEffect(actor, actor->subtype);
    actor->rotY = *(u16 *)(b + 8);
    actor->timer2 = 2;
    t = D_1F80024C_u8Ptr;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = -0xC8;
    g_ScratchVectorA.z = 0;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    actor->x = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    actor->y = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    actor->z = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}

/* Runs the copied boomerang's contact, deceleration, pitch adjustment, and transition into return flight. */
void f_UpdateLastEvilPigCopiedBoomerangImpactRetraction(u8 *a)
{
    u8 *m = a + 0x60;

    switch (a[7]) {
    case 0:
        a[7] = 1;
    case 1:
        if (a[0x2B] >= 2) {
            *(u16 *)(a + 0x44) = 0;
            a[7] = 3;
            return;
        }
        a[7]++;
        break;
    case 2:
        if (a[0x2B] == 1) {
            *(u16 *)(a + 0x42) = 2;
            a[0x2B] = 0;
        } else if (a[0x2B] >= 2) {
            *(u16 *)(a + 0x44) = 0;
        }
        a[7]++;
        break;
    case 3:
        *(u16 *)(a + 0x44) -= *(u16 *)(m + 0x16);
        *(u16 *)(m + 0xA) -= 0x80;
        if (a[0x2B] == 1) {
            if (--*(s16 *)(a + 0x42) == 0) {
                a[0x2B] = 0;
                *(u16 *)(a + 0x42) = 2;
            }
        }
        if (*(s16 *)(a + 0x44) < 0 || a[0x2B] >= 2) {
            a[0x2B] = 2;
            *(u16 *)(a + 0x44) = 0;
            a[7] = 0;
            a[6]++;
            switch ((a[0x46] >> 1) & 3) {
            case 0:
            case 1:
                *(u16 *)(m + 0xA) = 0xC00;
                break;
            case 2:
                *(u16 *)(m + 0xA) = 0x980;
                break;
            case 3:
                *(u16 *)(m + 0xA) = 0x700;
                break;
            }
        }
        break;
    }
}

/* Resolves copied-boomerang terrain impact and emits the appropriate variant effects, sounds, and
 * terminal-contact state. */
s32 f_HandleLastEvilPigCopiedBoomerangTerrainImpact(Actor *actor)
{
    u8 s;

    if (f_ResolveTombaWeaponTerrainContact(actor, 0, 0) == 0) {
        return 0;
    }
    if (actor->speed > 0) {
        actor->speed = 0;
    }
    actor->flags = 2;
    actor->hitAngle = 2;
    switch (actor->subtype) {
    case 4:
    case 5:
        f_PlaySoundEffect(0x2C, 0, 0);
        f_PlaySoundEffect(0x2D, 0, 0);
        f_SpawnEffectTemplateInstances(*(s32 *)(actor->parts[0] + 0x40), POS(actor), 0x400, 0x15);
        f_PlaySoundEffect(0xC, 0, 0);
        break;
    }
    f_PlaySoundEffect(0x2F, 0, 0);
    f_SpawnImpactTransientEffect(2, POS(actor), 0, (u8 *)&actor->unk68);
    if (actor->subtype != 3) {
        s = actor->flags;
        if (s == 2) {
            actor->hitAngle = s;
            actor->state = s;
        }
    }
    return 1;
}

static inline void boom_place(Actor *actor)
{
    u8 *t;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = -0xC8;
    g_ScratchVectorA.z = 0;
    t = D_1F80024C_u8Ptr;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    actor->x = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    actor->y = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    actor->z = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}
static inline s32 boom_pitch(Actor *actor, u8 *own)
{
    u8 *m = (u8 *)&actor->unk60;
    u8 *p = *(u8 **)(own + 0xE4);
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = S16_AT(p, 0x2C) - actor->x;
    dy = S16_AT(p, 0x30) - actor->y;
    dz = S16_AT(p, 0x34) - actor->z;
    s2 = rcos(-S16_AT(m, 8));
    c2 = rsin(-S16_AT(m, 8));
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Adapted copy of Tomba's boomerang flight machine. It launches, turns back, accelerates toward the Last Pig,
 * handles terrain, and signals completion on return. */
void f_UpdateLastEvilPigCopiedBoomerangFlight(u8 *a)
{
    u8 *b = a + 0x60;
    u8 *own = D_1F80024C_u8Ptr;
    s32 ang;
    s32 g;
    s32 c;
    s32 s;

    switch (a[6]) {
    case 0:
        f_InitializeLastEvilPigCopiedBoomerangFlight(a);
        a[6]++;
        break;
    case 1:
        boom_place(a);
        f_PlaySoundEffect(0xB, 3, 0x14);
        a[0] = 1;
        S16_AT(a, 0x54) = 0;
        a[6]++;
        f_HandleLastEvilPigCopiedBoomerangTerrainImpact(a);
        break;
    case 2:
        a[7] = 0;
        a[6]++;
        S16_AT(b, 6) = 0;
        f_HandleLastEvilPigCopiedBoomerangTerrainImpact(a);
        break;
    case 3:
        f_UpdateLastEvilPigCopiedBoomerangImpactRetraction(a);
        if (a[3] != 3 && a[0] == 2) {
            a[4] = a[0x2B] = a[0];
        }
        break;
    case 4:
        a[6]++;
        S16_AT(b, 0x10) = 0x40;
    case 5:
        if (a[0x2B] == 1) {
            if (--S16_AT(a, 0x42) == 0) {
                a[0x2B] = 0;
                S16_AT(a, 0x42) = 2;
            }
        }
        S16_AT(a, 0x44) += 0x12;
        if (S16_AT(a, 0x44) > 0x50) {
            a[0x2B] = 2;
            S16_AT(a, 0x40) = 0;
            a[6]++;
        }
        if (a[3] != 3 && a[0] == 2) {
            a[4] = a[0x2B] = a[0];
        }
        S16_AT(b, 0xA) = f_StepWrappedAngleToward((s16)boom_pitch(a, own), S16_AT(b, 0xA), S16_AT(b, 0x10));
        U16_AT(b, 0x10) += U16_AT(a, 0x44);
        break;
    case 6:
        S16_AT(b, 0xA) = boom_pitch(a, own);
        S16_AT(b, 0x12) = 1;
        S16_AT(b, 0x14) = f_CalculateYawFromPositionToPoint(a + 0x2C, S16_AT(*(u8 **)(own + 0xE4), 0x2C), S16_AT(*(u8 **)(own + 0xE4), 0x34));
        S16_AT(a, 0x44) += 0x32;
        if (S16_AT(a, 0x44) > 0x1A4) {
            S16_AT(a, 0x44) = 0x1A4;
        }
        if (f_TestLastEvilPigCopiedWeaponNearOwner(a) == 0) {
            break;
        }
    case 7:
        a[0] = 2;
        a[4]++;
        return;
    }
    if (a[6] < 3) {
        return;
    }
    S16_AT(a, 0x58) += 0x280;
    if (a[0x46] & 1) {
        g = 0x800 - U16_AT(b, 0xA);
    } else {
        g = U16_AT(b, 0xA);
    }
    ang = (s16)g;
    c = rsin(ang) * 80 / 100;
    if (S16_AT(b, 0x12) == 0) {
        S32_AT(a, 0x30) += (c * S16_AT(a, 0x44)) << 4;
        s = (rcos(ang) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * s;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * s;
        f_HandleLastEvilPigCopiedBoomerangTerrainImpact(a);
    } else {
        S32_AT(a, 0x30) += (c * S16_AT(a, 0x44)) << 4;
        s = (rcos(ang) * S16_AT(a, 0x44)) >> 4;
        if (s < 0) {
            s = -s;
        }
        S32_AT(a, 0x2C) += (rcos(S16_AT(b, 0x14)) * s) >> 4;
        S32_AT(a, 0x34) -= (rsin(S16_AT(b, 0x14)) * s) >> 4;
    }
}

extern void *g_FileTableEntry10;
extern u8 D_80129EC0[];
extern u8 g_LastEvilPigCopiedWeaponProjectileModels[];
/* Initializes model, collision bounds, scale, movement state, and area-plane orientation for a Last Pig
 * copied weapon actor. */
void f_InitializeLastEvilPigCopiedWeaponActor(Actor *actor)
{
    s16 *p = (s16 *)((u8 *)&actor->unk60);
    s16 v;

    switch (actor->subtype) {
    case 0:
        actor->renderKind = 0x10;
        actor->renderMode = 0;
        S16_AT(actor, 0x5C) = 0;
        actor->resource = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80129EC0, 0);
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        break;
    case 1:
        f_InitializeSinglePartActorModel(actor, 1, g_LastEvilPigCopiedWeaponProjectileModels[actor->subtype]);
        actor->renderKind = 0;
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        break;
    case 2:
        f_InitializeSinglePartActorModel(actor, 1, g_LastEvilPigCopiedWeaponProjectileModels[actor->subtype]);
        actor->renderKind = 0;
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        break;
    case 3:
        f_InitializeSinglePartActorModel(actor, 1, g_LastEvilPigCopiedWeaponProjectileModels[actor->subtype]);
        actor->renderKind = 0;
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        break;
    case 4:
        f_InitializeSinglePartActorModel(actor, 1, g_LastEvilPigCopiedWeaponProjectileModels[actor->subtype]);
        actor->renderKind = 0;
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        break;
    case 5:
        f_InitializeSinglePartActorModel(actor, 1, g_LastEvilPigCopiedWeaponProjectileModels[actor->subtype]);
        actor->renderKind = 0;
        actor->radius = 0x46;
        actor->width = 0x8C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        break;
    }
    p[9] = 0;
    actor->onGround = 0;
    actor->rotX = 0;
    actor->rotZ = 0;
    if (actor->subtype == 5) {
        actor->scaleX = 0x1C00;
        actor->scaleY = 0x1C00;
        actor->scaleZ = 0x1C00;
    } else {
        actor->scaleX = 0x1800;
        actor->scaleY = 0x1800;
        actor->scaleZ = 0x1800;
    }
    actor->hitAngle = 0;
    actor->speed = 0;
    actor->behaviour = 0;
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
}

extern s16 D_1F800266;
/* f_UpdateLastEvilPigCopiedHammerAttackState1, inlined */
static inline void inl_8010DC78(Actor *actor)
{
    s16 v[6];
    if (actor->flags < 2 && (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0x5A) > 0 || f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) > 0)) {
        actor->flags = 2;
        v[1] = actor->x;
        v[3] = actor->y + 0x5A;
        v[5] = actor->z;
        f_SpawnTransientEffectAtFixedPosition(actor->subtype + 0xD, v, -0x50);
        f_SpawnImpactTransientEffect(2, v, 0, (u8 *)&actor->unk68);
        f_PlaySoundEffect(0x32, -3, 0x14);
    }
}
/* Runs copied Hammer, Fire Hammer, or Torch Hammer as a short owner-attached strike, testing terrain after
 * windup and emitting weapon-indexed impact effects. */
void f_UpdateLastEvilPigCopiedHammerAttackActor(u8 *a)
{
    u8 *b = a + 0x60;
    u8 *t = D_1F80024C_u8Ptr;

    switch (a[4]) {
    case 0:
        a[0xB] = 0xFF;
        *(s16 *)(a + 0x80) = 0x96;
        *(s16 *)(a + 0x82) = 0x12C;
        *(s16 *)(a + 0x84) = 0xD2;
        *(s16 *)(a + 0x86) = 0x168;
        a[0] = 1;
        a[0x2B] = 0;
        *(s16 *)(a + 0x40) = 0xA;
        a[4]++;
        f_PlaySoundEffect(0xA, -3, 0x14);
        *(s16 *)(a + 0x56) = *(s16 *)(t + 0x56);
        *(s16 *)(b + 8) = *(s16 *)(t + 0x56);
        *(s16 *)(b + 0xA) = 0x400;
        f_SpawnLinkedActorTrailEffect(a, a[3]);
    case 1:
        if (a[3] == 6) {
            g_ScratchVectorA.y = -0xC8;
        } else if (a[3] == 7) {
            g_ScratchVectorA.y = -0xC8;
        } else {
            g_ScratchVectorA.y = -0xFA;
        }
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.z = 0;
        ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
        *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
        *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
        *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
        if (*(s16 *)(a + 0x40) < 5) {
            inl_8010DC78(a);
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[0] = 2;
            a[4] = 2;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
    case 3:
        D_1F800266 = 1;
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_LastEvilPigCopiedWeaponRetractionRateById[];
/* Lifecycle dispatcher for the Last Pig's copied Blackjack, Grapple, and Doka Pin actors. */
void f_UpdateLastEvilPigCopiedCloseRangeWeaponActor(Actor *actor)
{
    u8 *m = (u8 *)&actor->unk60;

    switch (actor->state) {
    case 0:
        f_InitializeLastEvilPigCopiedWeaponActor(actor);
        *(s16 *)(m + 8) = actor->rotY;
        actor->state++;
        *(s16 *)(m + 6) = 0;
        *(s16 *)(m + 0xA) = 0;
        *(s16 *)(m + 0xC) = 0;
        actor->flags = 2;
        *(s16 *)(m + 0x16) = g_LastEvilPigCopiedWeaponRetractionRateById[actor->subtype];
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateLastEvilPigCopiedCloseRangeWeaponFlight(actor);
        if (actor->subtype != 0) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        break;
    case 2:
    case 3:
        D_1F800266 = 1;
        f_DestroyActor(actor);
        break;
    }
}

/* Lifecycle dispatcher for the Last Pig's copied Boomerang, Ice Boomerang, and Glacier Boomerang actors. */
void f_UpdateLastEvilPigCopiedBoomerangActor(Actor *actor)
{
    u8 *m = (u8 *)&actor->unk60;

    switch (actor->state) {
    case 0:
        f_InitializeLastEvilPigCopiedWeaponActor(actor);
        actor->state++;
        *(s16 *)(m + 8) = actor->rotY;
        actor->rotY = 0;
        *(s16 *)(m + 0xA) = 0;
        *(s16 *)(m + 6) = 1;
        actor->flags = 2;
        actor->rotX = 0x400;
        actor->hitAngle = 0;
        *(s16 *)(m + 0x16) = g_LastEvilPigCopiedWeaponRetractionRateById[actor->subtype];
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateLastEvilPigCopiedBoomerangFlight(actor);
        f_UpdateActorScaledModelTransforms(actor);
        break;
    case 2:
    case 3:
        D_1F800266 = 1;
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_StoredEquippedWeapon;
extern u8 D_800BF9EB;
extern s16 D_1F800268;
void f_SetCopiedWeaponSpeed(u8 *a)
{
    u16 v = g_LastEvilPigCopiedWeaponInitialSpeedById[a[3]];
    *(u16 *)(a + 0x40) = 2;
    *(u16 *)(a + 0x44) = v;
}

void f_SetCopiedWeaponLifetime(u8 *a)
{
    *(u16 *)(a + 0x76) = g_LastEvilPigCopiedWeaponRetractionRateById[a[3]];
}

s32 f_IsCopiedWeaponBlocked(Actor *actor)
{
    return f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) > 0;
}

s32 f_TestCopiedWeaponFlightEnd(Actor *actor, s32 b, s32 c)
{
    if (f_ResolveActorAreaPlanePosition(actor) < 0) {
        f_ApplyAreaPlaneDirectionToActor(actor);
        return 1;
    }
    f_ApplyAreaPlaneDirectionToActor(actor);
    if (c != 0) {
        return 0;
    }
    if (b == 0 && actor->hitAngle != 0) {
        return 0;
    }
    return f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) > 0;
}

s32 f_UpdateLastEvilPigCopiedCloseRangeWeaponFlightState2(Actor *actor)
{
    s32 r;
    if (f_ResolveActorAreaPlanePosition(actor) < 0) {
        f_ApplyAreaPlaneDirectionToActor(actor);
        r = 1;
    } else {
        f_ApplyAreaPlaneDirectionToActor(actor);
        if (actor->hitAngle != 0) {
            r = 0;
        } else {
            r = f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) > 0;
        }
    }
    if (r != 0) {
        actor->flags = 2;
        actor->hitAngle = 2;
        f_PlaySoundEffect(0xE, 0, 0);
        f_SpawnImpactTransientEffect(2, POS(actor), 0, (u8 *)&actor->unk68);
        return 1;
    }
    return 0;
}

extern s16 g_TombaX;
extern s16 g_TombaY;
extern s16 g_TombaZ;
void f_PlaceCopiedWeaponInHand_8010DAC4(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    if (a[3] == 0) {
        g_ScratchVectorA.y = -0xB4;
    } else {
        g_ScratchVectorA.y = -0x3C;
    }
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.z = 0;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}

void f_PlaceCopiedWeaponInHand(u8 *a)
{
    u8 *t;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = -0xC8;
    g_ScratchVectorA.z = 0;
    t = D_1F80024C_u8Ptr;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}

void f_EndCopiedWeaponAfterHit(void *arg0) {
    u8 temp_v1;

    if (U8_AT(arg0, 3) != 3) {
        temp_v1 = U8_AT(arg0, 0);
        if (temp_v1 == 2) {
            U8_AT(arg0, 0x2B) = temp_v1;
            U8_AT(arg0, 4) = temp_v1;
        }
    }
}

void f_UpdateLastEvilPigCopiedHammerAttackState1(Actor *actor)
{
    s16 v[6];
    if (actor->flags < 2 && (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0x5A) > 0 || f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) > 0)) {
        actor->flags = 2;
        v[1] = actor->x;
        v[3] = actor->y + 0x5A;
        v[5] = actor->z;
        f_SpawnTransientEffectAtFixedPosition(actor->subtype + 0xD, v, -0x50);
        f_SpawnImpactTransientEffect(2, v, 0, (u8 *)&actor->unk68);
        f_PlaySoundEffect(0x32, -3, 0x14);
    }
}

extern void *g_LastEvilPigCopiedWeaponProjectileCallbacks[];
/* Allocates a copied weapon actor, copies Last Pig position and plane state, stores weapon identity, and
 * selects one of the three family lifecycle callbacks. */
void f_SpawnLastEvilPigCopiedWeaponActor(Actor *actor, s32 b, s32 c)
{
    u8 *p = f_AllocateActorRecordByType(3, 2, 0);
    u8 t;
    if (p != 0) {
        *(s16 *)(p + 0x2E) = actor->x;
        *(s16 *)(p + 0x32) = actor->y;
        *(s16 *)(p + 0x36) = actor->z;
        p[0x46] = b;
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x58) = 0;
        *(s16 *)(p + 0x56) = actor->rotY;
        *(void **)(p + 0x1C) = g_LastEvilPigCopiedWeaponProjectileCallbacks[c];
        t = actor->zone;
        p[2] = 0xD3;
        p[3] = c;
        p[0x2A] = t;
    }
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
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s16 x, y, z; } V3;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks one sentinel-terminated A0F placement table, allocates its actors, and copies position, mode, and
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

typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;
extern ClutCycle D_8011AE60[];
extern s8 D_801297A8[];
extern u8 g_TimeStopped;
/* Resets or advances the A0F frame streams and uploads the selected texture strips to VRAM for the Last Evil
 * Pig battle scene. */
void f_UpdateEvilPigBattleTextureAnimation(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 11;
        p = &D_801297A8[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    e = D_8011AE60;
    for (i = 0; i < 12; i++, e++) {
        if (--D_801297A8[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801297A8[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Initializes the A0F battle scene and audio, spawns the resident script actor, handles scene handoff, prunes
 * retired children, and retires during teardown. */
void f_UpdateEvilPigBattleSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(actor, 0U);
        f_UpdateEvilPigBattleTextureAnimation(0);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        f_InitializeParticleSphere();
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
void f_UpdateEvilPigBattleCameraTracking(u8 *a, Actor *actor, s32 ang)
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
    c = &g_Camera_Cam;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        S32_AT(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = actor->x + ((rcos(t) * dist) >> 12);
    z = actor->z - ((rsin(t) * dist) >> 12) - g_Camera_Cam.at[2].hi;
    x = x - g_Camera_Cam.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    S32_AT(&g_Camera_Cam, 0) += rcos(t) * dist;
    S32_AT(&g_Camera_Cam, 8) -= rsin(t) * dist;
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
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), (s16)g_Camera_Cam.at[0].hi, (s16)g_Camera_Cam.at[2].hi) - 0x400;
            actor->rotZ = 0;
            actor->velY = 0;
            **(s16 **)((u8 *)&actor->parts[0]) = 0x28;
        }
        break;
    case 1:
        actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), (s16)g_Camera_Cam.at[0].hi, (s16)g_Camera_Cam.at[2].hi) - 0x400;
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
extern SelPt g_LastEvilPigArenaTargets[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaY_u16;
/* Scans 119 A0F arena target records, applies area-specific planar or 3D filtering, retains four nearby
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
        for (i = 0; i < 0x77; i++) {
            /* Two arenas have a part of their own (path 1): only points of the part Tomba is in. */
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_LastEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_LastEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_LastEvilPigArenaTargets[i].x;
            dz = g_TombaZ_u16 - g_LastEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            /* Keep the four nearest points within 1600 units: fill the free places, then replace one that is
             * further. */
            if (d < 0x640 && dy < g_LastEvilPigArenaTargets[i].y) {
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
        for (i = 0; i < 0x77; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_LastEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_LastEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_LastEvilPigArenaTargets[i].x;
            dy = g_TombaY_u16 - g_LastEvilPigArenaTargets[i].y;
            dz = g_TombaZ_u16 - g_LastEvilPigArenaTargets[i].z;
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
extern ArenaPt g_LastEvilPigArenaTargets_ArenaPtArray[];
extern s16 g_GroundHeight;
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
            t = g_LastEvilPigArenaTargets_ArenaPtArray; e = &t[k];
            S16_AT(a, 0x2E) = e->x;
            S16_AT(a, 0x32) = e->y;
            S16_AT(a, 0x36) = e->z;
            a[0x2A] = e->k;
            if (D_800E7FC5 == 0 && S16_AT(a, 0x32) > g_TombaY) {
                U16_AT(a, 0x32) = *(u16 *)&g_TombaY;
            }
            f_ResolveAreaPlaneSurfaceAngles(a);
            if (S16_AT(a, 0x32) > g_GroundHeight) {
                U16_AT(a, 0x32) = *(u16 *)&g_GroundHeight;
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
            t2 = g_LastEvilPigArenaTargets_ArenaPtArray; e2 = &t2[k];
            S16_AT(a, 0x2E) = e2->x;
            S16_AT(a, 0x32) = e2->y;
            S16_AT(a, 0x36) = e2->z;
            a[0x2A] = e2->k;
            f_ResolveAreaPlaneSurfaceAngles(a);
            if (S16_AT(a, 0x32) > g_GroundHeight) {
                U16_AT(a, 0x32) = *(u16 *)&g_GroundHeight;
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
            t3 = g_LastEvilPigArenaTargets_ArenaPtArray; e3 = &t3[k];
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

extern s16 g_TombaY_s16;
extern u8 D_1F800250;
extern s32 D_8011F084[];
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
            f_SpawnTransientEffect(D_8011F084[g_GameState.area - 10], 0);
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

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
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
                f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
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
            f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
            break;
        }
        case 3: /* inside the bag, out of sight */
            a[1] = 2;
            S16_AT(a, 0xB8) = 0x1000;
            S16_AT(a, 0xBA) = 0x1000;
            S16_AT(a, 0xBC) = 0x1000;
            f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
            break;
        case 4: /* bounced off something (4), or spat out of the bag (6): falls and fades out */
        case 6:
            if (a[6] == 6) {
                f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, S16_AT(a, 0x6A));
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

extern u8 *D_1F800260;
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
        if (D_1F80024C_u8Ptr != p && D_1F800260 == 0) {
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
        if (r == 1 && actor->y <= g_GroundHeight) {
            s16 y = g_GroundHeight;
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
extern u8 D_8011AEF0[];
extern s16 D_8011D770[];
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
            f_SetCameraTransform(g_CameraState_u8Array, D_8011AEF0);
            t = &D_8011D770[S16_AT(a, 0x6A) * 3];
            U16_AT(a, 0x2E) = t[0];
            U16_AT(a, 0x32) = t[1];
            U16_AT(a, 0x36) = t[2];
            S16_AT(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

extern u8 *D_1F800254;
s32 f_EvilPigDissolvesScriptStep(Actor *actor)
{
    u8 *p;

    switch (actor->interaction) {
    case 0:
        p = D_1F800254;
        p[5] = 0;
        p[4] = 2;
        actor->unk47 = 0;
        actor->tintB = 0x10;
        actor->tintG = 0x10;
        actor->tintR = 0x10;
        actor->renderMode |= 2;
        f_SetActorAnimationIfChanged(actor, 2, 6);
        f_PlaySoundEffect(0x81, 0, 0);
        actor->interaction++;
        break;
    case 1:
        actor->tintR += 8;
        if ((s8)actor->tintR < 0) {
            f_SetActorAnimationIfChanged(actor, 4, 4);
            actor->tintR = 0x80;
            actor->renderMode &= 0xFD;
            actor->interaction++;
        }
        actor->tintB = actor->tintR;
        break;
    case 2:
        if (actor->animationDone == 1) {
            f_SetActorAnimationIfChanged(actor, 0, 4);
            return 1;
        }
        break;
    }
    return 0;
}

extern s16 g_TombaX_s16_2;
extern s32 g_LastEvilPigCopiedWeaponAnimationsByAim[];
/* Chooses the Last Pig copied-weapon aim category from Tomba's relative elevation and the copied weapon
 * index, then starts the corresponding attack animation. */
void f_SelectLastEvilPigCopiedWeaponAnimation(Actor *actor)
{
    s32 dx, dy, dz, c, ang;
    s16 v;

    if (actor->subtype < 6) {
        {
            s16 *rs_p0 = &g_TombaX_s16_2;
            s16 *rs_p1 = &g_TombaY;
            s16 *rs_p2 = &g_TombaZ;
            dx = (*rs_p0) - actor->x;
            dy = (*rs_p1) - actor->y;
            dz = (*rs_p2) - actor->z;
        }
        c = rcos(-actor->rotY);
        ang = ratan2(dy, (c * dx + rsin(-actor->rotY) * dz) >> 12) & 0xFFF;
        if ((u32)(ang - 0xB80) <= 0x100) {
            v = 6;
        } else {
            v = ((u32)(ang - 0xC81) < 0x280) << 2;
        }
        D_1F800268 = v;
    } else {
        D_1F800268 = 2;
    }
    f_SetActorAnimationIfChanged(actor, g_LastEvilPigCopiedWeaponAnimationsByAim[D_1F800268 >> 1], 4);
}

extern u16 g_LastEvilPigCopiedWeaponReachByWeapon[];
/* Tests Tomba against the copied weapon's indexed horizontal reach and the active vertical collision bounds
 * before the Last Pig commits to the attack. */
s32 f_TestLastEvilPigCopiedWeaponRange(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s16 dx, dz;
    s16 reach;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    reach = g_LastEvilPigCopiedWeaponReachByWeapon[actor->subtype];
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > tomba->radius + reach) {
        return 0;
    }
    return (u16)(tomba->y - actor->y + 0x3E8 + (tomba->heightOffset + actor->heightOffset)) <= tomba->height + actor->height + 0x3E8;
}

extern s16 D_1F800264;
/* Runs A0F attack state 5: copies Tomba's stored weapon index, selects an aim animation, swaps the Pig's
 * weapon model part, launches the indexed projectile, performs recoil movement, restores the normal model,
 * and returns to attack selection. */
void f_UpdateLastEvilPigCopiedWeaponAttack(u8 *a)
{
    s32 k;
    s32 g;
    s32 k1;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0: /* choose the side; a[3] is the weapon Tomba has */
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
    case 1: /* turn, then take the weapon out */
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
        k1 = g & 0xFFF;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(k1, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == k1) {
            a[3] = g_StoredEquippedWeapon;
            if (a[3] >= 9) {
                a[3] = 0;
            }
            if (f_TestLastEvilPigCopiedWeaponRange(a) != 0) {
                D_1F800266 = 0;
                f_SelectLastEvilPigCopiedWeaponAnimation(a);
                a[6]++;
            } else {
                a[5] = 0;
                a[6] = 0;
                S16_AT(a, 0x64) = 0;
            }
        }
        break;
    case 2: /* aim; at the animation's marked frame put it in his hand and throw it */
        {
            s32 w = U16_AT(*(u8 **)(a + 0x38), 2);
            s32 n = w;
            s16 *p;
            if (n == 0) {
                n = 9;
            } else {
                if (w == 3) {
                    n = a[3] - 3;
                }
                n += 0x12;
            }
            p = &D_1F800264;
            if (*p != n) {
                *p = n;
                f_SetActorPartModel(*(u8 **)(a + 0xE4), 0x12, n);
            }
            if (w >= 2) {
                a[6]++;
                f_PlaySoundEffect(0x86, 0, 0);
                {
                    s32 f = p[2];
                    f |= a[0xBE];
                    f_SpawnLastEvilPigCopiedWeaponActor(a, f, a[3]);
                }
                S16_AT(a, 0x40) = 0x3C;
            }
        }
        break;
    case 3: /* wait for it to come back, and put it away */
        {
            s16 *p = &D_1F800264;
            if (p[1] != 0 || --S16_AT(a, 0x40) == 0) {
                p[1] = 0;
                a[6]++;
                if (a[0x46] == 0xC) {
                    f_SetActorAnimationIfChanged(a, 0x11, 5);
                } else {
                    f_SetActorAnimationIfChanged(a, 0, 5);
                }
                if (D_1F800264 != 9) {
                    D_1F800264 = 9;
                    f_SetActorPartModel(*(u8 **)(a + 0xE4), 0x12, 9);
                }
                S16_AT(a, 0x40) = 0x3C;
            }
        }
        break;
    case 4: /* rest; Tomba too close pushes him back */
        if (S16_AT(a, 0x64) != 0 && f_TestTombaOverlapsEvilPig(a) != 0) {
            if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
                a[0xBE] = 1;
            } else {
                a[0xBE] = 0;
            }
            if (a[0xBE] == 0) {
                k = U16_AT(a, 0x60) & 0xFFF;
            } else {
                k = (U16_AT(a, 0x60) + 0x800) & 0xFFF;
            }
            S16_AT(a, 0x44) = -0x3000;
            S32_AT(a, 0x2C) += (rcos(k) * S16_AT(a, 0x44)) >> 4;
            S32_AT(a, 0x34) -= (rsin(k) * S16_AT(a, 0x44)) >> 4;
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
            S16_AT(a, 0x40) = 0xA;
            a[6]++;
            break;
        }
        if (S16_AT(a, 0x40) < 0x23 && f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            if (S16_AT(a, 0x64) == 2) {
                a[6] = 0;
                S16_AT(a, 0x64) = 1;
            } else {
                a[5] = 0;
                a[6] = 0;
                S16_AT(a, 0x64) = 0;
            }
        }
        break;
    case 5: /* sliding back */
        if (a[0xBE] == 0) {
            k = U16_AT(a, 0x60) & 0xFFF;
        } else {
            k = (U16_AT(a, 0x60) + 0x800) & 0xFFF;
        }
        S16_AT(a, 0x44) += 0x100;
        if (S16_AT(a, 0x44) > 0) {
            S16_AT(a, 0x44) = 0;
        }
        S32_AT(a, 0x2C) += (rcos(k) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x34) -= (rsin(k) * S16_AT(a, 0x44)) >> 4;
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
        if (S16_AT(a, 0x40) == 0) {
            a[6] = 0;
            S16_AT(a, 0x64) = 0;
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    }
}

static inline s16 charge_pitch(Actor *actor, s16 x, s16 y, s16 z)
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
/* Runs A0F attack state 6: faces Tomba, derives a bounded vertical launch angle, starts effect 0x1004,
 * performs repeated terrain-aware charges, and exits after its cycle or area-plane conditions are met. */
void f_UpdateLastEvilPigRepeatedChargeAttack(u8 *a)
{
    s32 s, c;
    s32 g;
    s32 k1;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0: /* choose the side, away from a wall */
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        if (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE]) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        a[6]++;
        a[7] = 0;
        if (a[0xBE] == 0) {
            g = U16_AT(a, 0x60);
        } else {
            g = U16_AT(a, 0x60) + 0x800;
        }
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x100);
        break;
    case 1: /* turn, and aim at Tomba, up or down as well */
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
        k1 = g & 0xFFF;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(k1, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == k1) {
            f_SetActorAnimationIfChanged(a, 0x10, 5);
            S16_AT(a, 0x44) = 0x4000;
            {
                s16 m;
                s16 t = charge_pitch(a, g_TombaX, g_TombaY_s16, g_TombaZ);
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
            D_1F800250 = 1;
            f_SpawnTransientEffect(0x1004, 0);
            f_PlaySoundEffect(0x8B, 0, 0);
            S16_AT(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2: /* charge until time is up or a wall stops him */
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
        if (a[0xBE] == 0) {
            g = U16_AT(a, 0x60);
        } else {
            g = U16_AT(a, 0x60) + 0x800;
        }
        MEMBER_AT(s16, a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x40);
        g = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0;
        if (a[0xBE] != g) {
            S16_AT(a, 0x40) = 1;
        }
        if (--S16_AT(a, 0x40) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE])) {
            a[6]++;
        }
        break;
    case 3: /* brake */
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x56), 0x80);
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
            s16 m = __builtin_abs(S16_AT(a, 0x44)) - 0x380;
            if (m < 0) {
                D_1F800250 = 0;
                a[7]++;
                m = 0;
                if (g_Tomba_zone == 1) {
                    if (a[0x2A] != 1) {
                        a[7] = 6;
                    }
                } else {
                    if (a[0x2A] == 1) {
                        a[7] = 6;
                    }
                }
                /* Four charges at most, while Tomba is on the same path. */
                if (a[7] >= 4) {
                    a[6]++;
                    f_SetActorAnimationIfChanged(a, 0, 5);
                } else {
                    a[6] = 1;
                    if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
                        a[0xBE] = 1;
                    } else {
                        a[0xBE] = 0;
                    }
                }
            }
            if (S16_AT(a, 0x44) < 0) {
                S16_AT(a, 0x44) = -m;
            } else {
                S16_AT(a, 0x44) = m;
            }
        }
        break;
    case 4: /* rest */
        if (a[7] == 6) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (S16_AT(a, 0x64) != 2) {
            a[5] = 0;
            a[6] = 0;
        } else {
            a[6] = 0;
        }
        a[7] = 0;
        S16_AT(a, 0x64) = 0;
        break;
    }
}

extern u8 g_SceneState_u8Array[];
extern u8 g_FileTable_u8Array[];
extern u8 D_8011F198[];
extern u8 D_8011F09C[];
extern u8 D_80129AD4[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
static inline void set_state(Actor *actor, void *fn)
{
    actor->callback = fn;
    actor->restAnimation = 0;
    actor->subState = 0;
    f_SetActorAnimation(actor, 0, 0);
}
/* Main A0F Last Evil Pig lifecycle. Initializes the Pig and shadow, runs first-entry presentation, dispatches
 * shared and Last-specific attacks, and routes collision into capture logic. */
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
            if (f_InitializeMultiPartActorModel(a, 0x13, *(void **)(t + 0x48), D_8011F198) != 0) {
                break;
            }
            D_1F800264 = 9;
            (&D_1F800264)[1] = 0;
            S16_AT(a, 0xB8) = 0xC00;
            S16_AT(a, 0xBA) = 0xC00;
            S16_AT(a, 0xBC) = 0xC00;
            S16_AT(a, 0x80) = 0x46;
            S16_AT(a, 0x82) = 0x8C;
            S16_AT(a, 0x84) = 0x8C;
            S16_AT(a, 0x86) = 0xF0;
            a[0x1B] = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x40) = 0;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[1] = 0;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            a[0xD] |= 1;
            p = f_AllocateActorRecordByType(0, 6, 1);
            if (p != NULL) {
                *(void **)(p + 0x1C) = f_UpdateEvilPigShadowActor;
                p[0xB] = 0x20;
                *(u8 **)(p + 0x10) = a;
                *(void **)(p + 0x18) = D_8002AB5C;
                p[0x28] |= 0x80;
            }
            *(void **)(a + 0x3C) = *(void **)(t + 0x4C);
            D_1F80024C_u8Ptr = a;
            /* The introduction is only for the first fight here. */
            if (D_800BFA1A & 0x20) {
                *(void **)(a + 0x7C) = D_80129AD4;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_80129AD4, D_8011F09C);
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
            S16_AT(a, 0x6E) = 5;
            a[0x2A] = 0;
            f_SetActorAnimation(a, 0, 0);
            a[0] = 2;
            S16_AT(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            break;
        }
        break;
    case 1: /* fighting */
        a[1] = 1;
        S16_AT(a, 0x80) = 0x46;
        S16_AT(a, 0x82) = 0x8C;
        S16_AT(a, 0x84) = 0x8C;
        S16_AT(a, 0x86) = 0xF0;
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
                f_UpdateLastEvilPigCopiedWeaponAttack(a);
                break;
            case 6:
                f_UpdateLastEvilPigRepeatedChargeAttack(a);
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
        if (S16_AT(a, 0x6E) >= 3) {
            if (D_1F800264 != 9) {
                D_1F800264 = 9;
                f_SetActorPartModel(*(void **)(a + 0xE4), 0x12, 9);
            }
        }
        f_UpdateEvilPigHitAndCaptureState(a, pl);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateEvilPigBattleActor();
/* Runs the first-entry camera path and Pig Bag offering, restores the combat callback, and records Last
 * battle-started bit 0x20. */
void f_UpdateEvilPigBattleIntroduction(Actor *actor)
{
    s16 *t;

    switch (actor->subState) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(actor);
        break;
    case 1:
        if (actor->unk6A != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_8011AEF0 + actor->unk6A * 12);
            t = &D_8011D770[actor->unk6A * 3];
            actor->x = t[0];
            actor->y = t[1];
            actor->z = t[2];
            actor->unk6A++;
            if (*(s16 *)(D_8011AEF0 + actor->unk6A * 12) == 0) {
                actor->unk6A = -1;
            }
        }
        switch (actor->step) {
        case 0:
            actor->active = 1;
            D_1F800254 = f_SpawnTransientEffectAtFixedPosition(0x1003, POS(actor), 0);
            actor->step++;
        case 1:
        {
            u8 *p = D_1F800254;
            U16_AT(p, 0x2C) = actor->x;
            U16_AT(p, 0x2E) = actor->y;
            U16_AT(p, 0x30) = actor->z;
            actor->active = 1;
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
            if (actor->unk6A == -1) {
                actor->unk47 = 1;
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        }
        case 2:
            actor->active = actor->unk47;
            f_RunActorScriptInterpreter(actor);
            if ((s8)actor->scriptStatus <= 0) {
                actor->step++;
            }
            break;
        case 3:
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
            g[0x1AA] |= 0x20;
            break;
        }
        }
        if (actor->active == 0) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    }
}

void f_SetHeldCopiedWeaponModel(u8 *a, s32 k)
{
    if (k == 0) {
        k = 9;
    } else {
        if (k == 3) {
            k = a[3] - 3;
        }
        k += 0x12;
    }
    if (D_1F800264 != k) {
        D_1F800264 = k;
        f_SetActorPartModel(*(void **)(a + 0xE4), 0x12, k);
    }
}

s32 f_PickThrowAnimationByPitch(u8 *a)
{
    s16 *p0 = &g_TombaX;
    s16 *p1 = &g_TombaY;
    s16 *p2 = &g_TombaZ;
    s32 dx = *p0 - *(s16 *)(a + 0x2E);
    s32 dy = *p1 - *(s16 *)(a + 0x32);
    s32 dz = *p2 - *(s16 *)(a + 0x36);
    s32 s = rcos(-*(s16 *)(a + 0x56));
    s32 c = rsin(-*(s16 *)(a + 0x56));
    u32 ang = ratan2(dy, (s * dx + c * dz) >> 12) & 0xFFF;
    if (ang - 0xB80 <= 0x100) {
        return 6;
    }
    return (ang - 0xC81 < 0x280) ? 4 : 0;
}

void f_PickCopiedWeapon(u8 *a)
{
    a[3] = g_StoredEquippedWeapon;
    if (a[3] >= 9) {
        a[3] = 0;
    }
}

void f_ThrowCopiedWeapon(Actor *actor)
{
    s32 t = D_1F800268;
    t |= actor->mirrored;
    f_SpawnLastEvilPigCopiedWeaponActor(actor, t, actor->subtype);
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
extern u8 *f_AllocateActor();
extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
extern u8 *f_AllocateActorModelPart();
extern void f_HandleLaunchedTownActorChild();
extern void *g_UiPrimitiveCursor;
extern void f_SetEffectRenderTransform();
extern void *g_RenderOrderingTables_voidPtr;
extern u8 D_8012085C[];
extern ROtz D_1F800080_ROtz;
extern RXY D_1F800084_RXY;
extern RSV g_ScratchVectorA_RSV;
void f_DrawGouraudRibbonSegment(RSV *va, RSV *vb)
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
    t = D_8012085C;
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
        u32 *e = (u32 *)g_RenderOrderingTables_voidPtr + otz->v;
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
        u32 *e = (u32 *)g_RenderOrderingTables_voidPtr + otz->v;
        p->tag = *e | 0x09000000;
        *e = (u32)p;
    } while (0);
    p++;
    SetDrawMode(p, 0, 1, 0x75, 0);
    do {
        u32 *e = (u32 *)g_RenderOrderingTables_voidPtr + otz->v;
        p->tag = *e | 0x02000000;
        *e = (u32)p;
    } while (0);
    p = (RG4 *)((u32 *)p + 3);
    g_UiPrimitiveCursor = p;
}

typedef struct { u8 v[6][4]; } Tab64;
extern Tab64 D_801091F8;
void f_UpdateAreaEffect05(u8 *a)
{
    Tab64 t = D_801091F8;
    u32 r, h;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[6] = 0xA;
        a[5] = 0;
        a[7] = 0;
        *(s16 *)(a + 0x32) = -0xC8;
    case 1:
    case 2:
        if (a[4] == 1) {
            r = rand() & 0x3F;
            h = r >> 1;
            switch (a[5]) {
            case 0:
                if (--a[6] == 0xFF) {
                    a[5] = 1;
                    a[6] = 0xA;
                }
                break;
            case 1:
                if (--a[6] == 0xFF) {
                    a[4] = 2;
                }
                break;
            }
            U32_AT(a, 0x60) = h + 0x200;
            U32_AT(a, 0x64) = r + 0x300;
            U32_AT(a, 0x68) = r + 0x300;
            U32_AT(a, 0x6C) = h + 0x200;
        } else {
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
        }
        U32_AT(a, 0x50) = (U32_AT(a, 0x60) * t.v[a[7]][0]) >> 4;
        U32_AT(a, 0x54) = (U32_AT(a, 0x64) * t.v[a[7]][1]) >> 4;
        U32_AT(a, 0x58) = (U32_AT(a, 0x68) * t.v[a[7]][2]) >> 4;
        U32_AT(a, 0x5C) = (U32_AT(a, 0x6C) * t.v[a[7]][3]) >> 4;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s16 D_80129854[];
extern s32 D_80129954[];
/* Fills 32 particles with points of a random sphere and warm colours. */
void f_InitializeParticleSphere(void)
{
    s16 *p = D_80129854;
    s32 *c = D_80129954;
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

void f_UpdateAreaEffect06(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        S32_AT(actor, 0x54) = rand() >> 9;
        S32_AT(actor, 0x58) = rand() >> 9;
        S32_AT(actor, 0x5C) = rand() >> 9;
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
        actor->velX += actor->rotX;
        actor->velY += actor->rotZ;
        actor->velZ += actor->spriteClut;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0_Mat_2;
extern Mat g_ViewMatrix;
extern s32 D_1F800014[];
extern CamT g_Camera_CamT;
extern s32 D_1F800080_s32;
extern u32 *g_UiPrimitiveCursor_u32Ptr_2;
extern u32 *g_RenderOrderingTables;
extern u32 D_80129954_u32Array[];
#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
void f_DrawAreaEffect06(u8 *a)
{
    s16 *v = D_80129854;
    u32 *c = D_80129954_u32Array;
    Mat *m = &g_ScratchMatrix0_Mat_2;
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
    gte_MulMatrix0(&g_ViewMatrix, &g_ScratchMatrix0_Mat_2, &g_ScratchMatrix0_Mat_2);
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

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern s32 D_1F800084_s32Array[];
extern s32 D_1F800090[];
extern u8 D_801207CC[];
extern u8 D_80120784[];
extern u8 D_8012086C[];
void f_DrawSparkBurstGlow(u8 *a)
{
    s32 s;
    u8 *b = a;
    s32 *p = D_1F800084_s32Array;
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
        f_DrawScaledGt4SpriteStream(D_801207CC, D_8012086C[b[5] >> 1], 0);
        f_DrawScaledGt4SpriteStream(D_80120784, D_8012086C[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_80109210;
extern ByteTab8 D_80109228;
extern u8 D_80120760[];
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
    p = D_80109210;
    t = D_80109228;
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
        f_DrawPackedGouraudQuadStream(D_80120760, e[3], 0, 0);
    }
}

extern S8 D_801299D4[];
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
            D_801299D4[i].a = actor->xFrac;
            D_801299D4[i].b = actor->x;
            D_801299D4[i].c = actor->yFrac;
            D_801299D4[i].d = 0;
        }
        actor->state = 1;
        actor->subState = 0;
    case 1:
        if (D_1F800250 == 0) {
            actor->state = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_801299D4[i].a = D_801299D4[i - 1].a;
            D_801299D4[i].b = D_801299D4[i - 1].b;
            D_801299D4[i].c = D_801299D4[i - 1].c;
            D_801299D4[i].d = D_801299D4[i - 1].d;
        }
        D_801299D4[0].a = actor->xFrac;
        D_801299D4[0].b = actor->x;
        D_801299D4[0].c = actor->yFrac;
        D_801299D4[0].d = 1;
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

extern s32 D_801297B4[];
extern u8 D_80129834[];
/* Draws the last 32 positions as a ribbon that narrows and fades. */
void f_DrawFadingPositionTrail(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_801299D4[i].d == 0) {
            D_801297B4[i] = 0;
            if (i != 0) {
                D_801297B4[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_801297B4[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_801297B4[i] = 0;
            D_80129834[i] = 0x10;
        } else {
            D_801297B4[i] = (b << 16) | (g << 8) | c;
            D_80129834[i] = 0x21 - i;
        }
    }
    f_DrawTaperedRibbon(D_801299D4, i, D_801297B4, D_80129834);
}

extern u8 D_80120880[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void f_UpdateAreaEffect03(u8 *a)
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
            *(u8 **)(a + 0x34) = D_80120880;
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

extern u8 *D_801208B4[];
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
    p84 = D_1F800084_s32Array;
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
                f_DrawProjectedSpriteDefinitionStream(D_801208B4, D_801208B4[-1]);
            }
        }
    }
}

extern u8 g_ActorPool0FreeCount;
void f_UpdateAreaEffect04(Actor *actor)
{
    u8 *t = D_1F80024C_u8Ptr;
    u32 y;
    switch (actor->state) {
    case 0:
        actor->state = 1;
    case 1:
        if (D_1F800250 == 0) {
            actor->state = 2;
        }
        actor->xFrac = S16_AT(t, 0x2E);
        actor->x = S16_AT(t, 0x32);
        y = g_ActorPool0FreeCount;
        actor->yFrac = S16_AT(t, 0x36);
        if (y >= 0x10) {
            f_SpawnTransientEffectAtShortPosition(0x1006, POS(actor), 0);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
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
extern u8 D_8012092E;
extern u8 D_80120930;
extern u8 D_80120938;
extern u8 D_8012093A;
/* Draws n textured triangles (0x24 bytes each) of a scenery model. The bits of the top byte of the second word:
 * 1 / 2 sort by the furthest / nearest corner, 4 and 8 move the texture by one of the two running offsets and
 * put the triangle at the back. */
u32 *f_DrawScrollingTextureGt3Batch(u32 *f, u32 *ot, s32 n)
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
                        /* move the texture */
                        if (mode & 4) {
                            ((u8 *)&p->uv0)[0] += D_8012092E;
                            ((u8 *)&p->uv1)[0] += D_8012092E;
                            ((u8 *)&p->uv2)[0] += D_8012092E;
                            ((u8 *)&p->uv0)[1] += D_80120930;
                            ((u8 *)&p->uv1)[1] += D_80120930;
                            ((u8 *)&p->uv2)[1] += D_80120930;
                            *otz = 0x7FB;
                        } else if (mode & 8) {
                            ((u8 *)&p->uv0)[0] += D_80120938;
                            ((u8 *)&p->uv1)[0] += D_80120938;
                            ((u8 *)&p->uv2)[0] += D_80120938;
                            ((u8 *)&p->uv0)[1] += D_8012093A;
                            ((u8 *)&p->uv1)[1] += D_8012093A;
                            ((u8 *)&p->uv2)[1] += D_8012093A;
                            *otz = 0x7FD;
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
u32 *f_DrawScrollingTextureGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sa[4];
    s32 sb[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, a2, b, v, e;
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
                                b = sa[2];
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
                            a2 = sb[1];
                            if (sb[0] < a2) {
                                a2 = sb[0];
                            }
                            b = sb[3];
                            if (sb[2] < b) {
                                b = sb[2];
                            }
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
                        e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* move the texture */
                            if (mode & 4) {
                                ((u8 *)&p->uv0)[0] += D_8012092E;
                                ((u8 *)&p->uv1)[0] += D_8012092E;
                                ((u8 *)&p->uv2)[0] += D_8012092E;
                                ((u8 *)&p->uv3)[0] += D_8012092E;
                                ((u8 *)&p->uv0)[1] += D_80120930;
                                ((u8 *)&p->uv1)[1] += D_80120930;
                                ((u8 *)&p->uv2)[1] += D_80120930;
                                ((u8 *)&p->uv3)[1] += D_80120930;
                                *otz = 0x7FB;
                            } else if (mode & 8) {
                                ((u8 *)&p->uv0)[0] += D_80120938;
                                ((u8 *)&p->uv1)[0] += D_80120938;
                                ((u8 *)&p->uv2)[0] += D_80120938;
                                ((u8 *)&p->uv3)[0] += D_80120938;
                                ((u8 *)&p->uv0)[1] += D_8012093A;
                                ((u8 *)&p->uv1)[1] += D_8012093A;
                                ((u8 *)&p->uv2)[1] += D_8012093A;
                                ((u8 *)&p->uv3)[1] += D_8012093A;
                                *otz = 0x7FD;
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

typedef struct { s16 x, y, w, h; } T2Rect;
extern s16 D_80120928;
extern s16 D_8012092A;
extern s16 D_80120932;
extern s16 D_80120934;
#define TWA(INIT, p, r, X, Y, W, H) do { INIT; (r).x = (X); (r).y = (Y); (r).w = (W); (r).h = (H); (p)[3] = 2; *(u32 *)((p) + 4) = 0xE2000000 | (((u8)(r).y >> 3) << 15) | (((u8)(r).x >> 3) << 10) | ((((-(r).h) & 0xFF) >> 3) << 5) | (((-(r).w) & 0xFF) >> 3); *(u32 *)((p) + 8) = 0; } while (0)
#define TWB(INIT, p, r, X, Y, W, H) do { INIT; (r).w = (W); (r).h = (H); (r).x = (X); (r).y = (Y); (p)[3] = 2; *(u32 *)((p) + 4) = 0xE2000000 | (((u8)(r).y >> 3) << 15) | (((u8)(r).x >> 3) << 10) | ((((-(r).h) & 0xFF) >> 3) << 5) | (((-(r).w) & 0xFF) >> 3); *(u32 *)((p) + 8) = 0; } while (0)
#define T2_Link(p, k, c)                                                                                                   do {                                                                                                                       u32 *o_ = g_RenderOrderingTables;                                                                                                  *(u32 *)(p) = o_[k] | (c);                                                                                             o_[k] = (u32)(p);                                                                                                  } while (0)
/* Draws the mesh cells of this area that the camera sees. */
void f_DrawAreaEnvironment(u8 *a)
{
    T2Rect r;
    u8 *p;
    u16 *i;
    u16 *end;
    u32 *ot;
    u32 *tbl;
    u32 *e;
    u32 w;
    s16 v;
    u8 *p_f;

    if (a[6] != 0) {
        TWA(p = g_UiPrimitiveCursor, p, r, 0, 0, 0, 0);
        do { T2_Link(p, 0x7FB, 0x02000000); } while (0);
        p += 0xC;
        TWA(, p, r, 0, 0, 0, 0);
        T2_Link(p, 0x7FD, 0x02000000);
        p += 0xC;
        i = (u16 *)(a + 0x10);
        g_UiPrimitiveCursor = p;
        ot = g_RenderOrderingTables;
        tbl = *(u32 **)(a + 0xC);
        end = (u16 *)(a + 0x10 + a[6] * 2);
        gte_SetRotMatrix(&g_ViewMatrix);
        gte_SetTransMatrix(&g_ViewMatrix);
        for (; i < end; i++) {
            e = tbl + *i;
            w = *e;
            e = f_DrawScrollingTextureGt3Batch(e + 1, ot, w & 0xFF);
            w >>= 16;
            f_DrawScrollingTextureGt4Batch(e, ot, w & 0xFF);
        }
        TWB(p_f = g_UiPrimitiveCursor, p_f, r, D_80120928, D_8012092A, 0x40, 0x40);
        do { do { T2_Link(p_f, 0x7FB, 0x02000000); } while (0); } while (0);
        TWB(p_f += 0xC, p_f, r, D_80120932, D_80120934, 0x40, 0x40);
        T2_Link(p_f, 0x7FD, 0x02000000);
        p_f += 0xC;
        g_UiPrimitiveCursor = p_f;
        if ((D_80120928 += 0x40) >= 0xC0) {
            D_80120928 -= 0xC0;
            if ((D_8012092A += 0x40) >= 0xC0) {
                D_8012092A -= 0xC0;
            }
        }
        *(u16 *)&D_8012092E = (*(u16 *)&D_8012092E - 2) & 0x3F;
        *(u16 *)&D_80120930 &= 0x3F;
        if (g_FrameCounter & 1) {
            if ((D_80120932 += 0x40) >= 0xC0) {
                D_80120932 -= 0xC0;
                if ((D_80120934 += 0x40) >= 0xC0) {
                    D_80120934 -= 0xC0;
                }
            }
            *(u16 *)&D_80120938 = (*(u16 *)&D_80120938 - 1) & 0x3F;
            *(u16 *)&D_8012093A &= 0x3F;
        }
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

extern s32 D_800A3F90;
extern s32 D_800A3F94;
void f_CollectMeshCellsInTriangle();
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    s32 v[6];
    u8 *c = g_Camera_u8Array;
    s32 ang;
    u16 t;

    D_800A3F90 = 0x7D00;
    t = *(u16 *)(c + 0x22);
    D_800A3F94 = 0x25E;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v[0] = *(s16 *)(c + 2);
    v[1] = *(s16 *)(c + 0xA);
    v[2] = v[0] + ((rsin(ang) * D_800A3F90) >> 12);
    v[3] = v[1] + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - *(s16 *)(c + 0x22)) & 0xFFF;
    v[4] = v[0] + ((rsin(ang) * D_800A3F90) >> 12);
    v[5] = v[1] + ((rcos(ang) * D_800A3F90) >> 12);
    v[0] /= 640;
    v[1] /= 640;
    v[2] /= 640;
    v[3] /= 640;
    v[4] /= 640;
    v[5] /= 640;
    a[6] = 0;
    f_CollectMeshCellsInTriangle(a, &v[0], &v[2], &v[4]);
}

typedef struct {
    s32 vx, vy;
} T2Pt32;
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

extern u8 *g_FileTableEntry11;
extern s16 g_CameraYaw_s16;
extern s16 D_1F8000F0_s16;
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
        y = ((D_1F8000F0_s16 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8;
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

typedef struct { u16 x, y, z; } V3_6ABC;
typedef struct { s16 a, b, c, d; } E_6ABC;
extern E_6ABC D_8012097C[];
void f_DrawRopeRollerRope(Actor *actor) {
    V3_6ABC cur;
    V3_6ABC p0;
    V3_6ABC p1;
    s32 ang = 0;
    s32 i = 0;
    s32 acc2 = 0;
    s32 acc1 = 0;
    E_6ABC *e = &D_8012097C[actor->subtype];
    s32 y = actor->y;
    s32 x = actor->x;
    s32 eb = e->b;
    s32 ea = e->a;
    s32 ec = e->c;
    s32 dy, d1, d2;
    cur.z = 0x1751;
    eb += 0x5E;
    dy = y - eb;
    d1 = x - ea;
    d2 = x - ec;
    for (; i < 4; i++) {
        cur.y = e->b + ((rsin(ang) * dy) >> 12);
        cur.x = e->a + acc1 / 4;
        if (i != 0) {
            f_DrawGouraudRibbonSegment(&cur, &p0);
        }
        p0.x = cur.x;
        p0.y = cur.y;
        p0.z = cur.z;
        cur.x = e->c + acc2 / 4;
        if (i != 0) {
            f_DrawGouraudRibbonSegment(&cur, &p1);
        }
        ang += 0x100;
        acc2 += d2;
        acc1 += d1;
        p1.x = cur.x;
        p1.y = cur.y;
        p1.z = cur.z;
    }
    f_DrawGouraudRibbonSegment(&p1, &p0);
}

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } NA;
typedef struct { s16 v[4]; } T8;
extern s16 g_FreeModelPartCount;
extern T8 D_8012093C[];
extern T8 D_8012095C[];
void f_UpdateRopeRollerActor(Actor *actor)
{
    NA *a = (NA *)actor;
    s16 *q = (s16 *)((u8 *)&actor->unk60);
    s32 i;
    u8 *s;

    switch (actor->state) {
    case 0:
        if (g_FreeModelPartCount < 4) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 4;
        actor->partCount = 4;
        actor->radius = 0x1E;
        actor->width = 0x3C;
        actor->heightOffset = 0x32;
        actor->height = 0x64;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->flags = 1;
        actor->state++;
        for (i = 0; i < actor->partFrame; i++) {
            s = f_AllocateActorModelPart();
            a->parts[i] = s;
            *(s16 *)(s + 6) = -1;
            *(s16 *)(a->parts[i] + 0) = D_8012093C[i].v[0];
            *(s16 *)(a->parts[i] + 2) = D_8012093C[i].v[1];
            *(s16 *)(a->parts[i] + 4) = D_8012093C[i].v[2];
            *(s32 *)(a->parts[i] + 8) = 0;
            *(s32 *)(a->parts[i] + 0xC) = 0;
            f_SetActorPartModel(a->parts[i], 0xC, D_8012093C[i].v[3]);
        }
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->onGround = 0;
        actor->x = D_8012095C[actor->subtype].v[0];
        actor->y = D_8012095C[actor->subtype].v[1];
        actor->z = D_8012095C[actor->subtype].v[2];
        q[0] = actor->y;
        break;
    case 1:
        f_DoNothing(actor);
        f_MarkAndQueueActorForRenderByClass(actor);
        if (actor->active != 0) {
            f_UpdateRopeRollerMotion(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
            f_DrawRopeRollerRope(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x0, x1, z0, z1; } Box6E5C;
extern Box6E5C D_8012096C[];
static inline void Decay6E5C(s16 *q)
{
    if (q[1] > 0) {
        q[2] += 0x88;
        if (--q[1] > 0) {
            return;
        }
    }
    q[1] = 0;
}
static inline void Wave6E5C(Actor *actor)
{
    s16 *q = (s16 *)((u8 *)&actor->unk60);

    actor->y = actor->unk60 + ((rsin(q[2]) * q[1]) >> 12);
}
static inline void Parts6E5C(Actor *actor, s16 v)
{
    s16 t;

    S16_AT(actor->parts[0], 0xC) = v;
    S16_AT(actor->parts[1], 0xC) = v;
    t = -(v * 3) >> 1;
    S16_AT(actor->parts[2], 0xC) = t;
    S16_AT(actor->parts[3], 0xC) = t;
}
/* Updates something Tomba can hang from: four parts in a chain that sway. A wide swing carries the whole thing,
 * inside a box of its own (D_8012096C). */
void f_UpdateRopeRollerMotion(Actor *actor)
{
    Tomba *tomba;
    s16 *p;
    Box6E5C *r;

    p = (s16 *)((u8 *)&actor->unk60);
    tomba = g_Tomba;
    switch (actor->subState) {
    case 0: /* nobody on it: a small wave */
        if (actor->onGround != 0) {
            goto c2;
        }
        {
            s16 *q = (s16 *)((u8 *)&actor->unk60);

            Decay6E5C(q);
            Wave6E5C(actor);
            if (q[1] == 0) {
                actor->subState = 1;
                actor->step = 0;
                actor->timer2 = 0x400;
            }
        }
        break;
    case 1:
        if (actor->onGround != 0) {
            goto c2;
        }
        if (actor->hitAngle != 0) {
            if (g_TombaX_s16_2 < actor->x) {
                actor->speed = -0x200;
            } else {
                actor->speed = 0x200;
            }
            actor->subState = 8;
            actor->onGround = 0;
        } else {
            p[2] += 0x33;
            p[1] = (u32)rcos(actor->timer2) >> 7;
            actor->timer2 += 0x22 + (rand() >> 9);
        }
        Wave6E5C(actor);
        break;
    case 2: /* Tomba on it: it bends to the side he faces */
    c2:
        p[2] = 0x200;
        actor->unk62 = 0x32;
        actor->timer2 = 0;
        actor->subState = 3;
    case 3:
        Decay6E5C((s16 *)((u8 *)&actor->unk60));
        Wave6E5C(actor);
        if (actor->onGround == 0) {
            actor->subState = 7;
            break;
        }
        actor->speed = tomba->speed;
        if (tomba->facing != 0) {
            Parts6E5C(actor, -tomba->rotZ);
        } else {
            u16 v = tomba->rotZ;
            s16 t = -(tomba->rotZ * 3) >> 1;

            S16_AT(actor->parts[0], 0xC) = v;
            S16_AT(actor->parts[1], 0xC) = v;
            S16_AT(actor->parts[2], 0xC) = t;
            S16_AT(actor->parts[3], 0xC) = t;
        }
        if (tomba->supportMotionLevel >= 3) {
            actor->subState = 4;
        }
        break;
    case 4: /* a wide swing: it moves with him, and stays inside its box */
        actor->subState = 5;
    case 5:
        if (actor->onGround == 0) {
            actor->subState = 7;
            break;
        }
        actor->speed = tomba->speed;
        r = &D_8012096C[actor->subtype];
        if (tomba->facing == 0) {
            actor->x += (rcos(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12;
            actor->z += (rsin(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12;
            p[2] = tomba->rotZ;
        } else {
            actor->x -= (rcos(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12;
            actor->z -= (rsin(actor->rotY) * (tomba->supportMotionLevel - 2) * 6) >> 12;
            p[2] = -tomba->rotZ;
        }
        if (actor->x < r->x0) {
            actor->x = r->x0;
        } else if (actor->x > r->x1) {
            actor->x = r->x1;
        }
        if (actor->z < r->z0) {
            actor->z = r->z0;
        } else if (actor->z > r->z1) {
            actor->z = r->z1;
        }
        if (tomba->supportMotionLevel < 3) {
            actor->subState = 3;
        }
        if (tomba->facing != 0) {
            Parts6E5C(actor, -tomba->rotZ);
        } else {
            u16 v = tomba->rotZ;
            s16 t = -(tomba->rotZ * 3) >> 1;

            S16_AT(actor->parts[0], 0xC) = v;
            S16_AT(actor->parts[1], 0xC) = v;
            S16_AT(actor->parts[2], 0xC) = t;
            S16_AT(actor->parts[3], 0xC) = t;
        }
        {
            s16 *q = (s16 *)((u8 *)&actor->unk60);

            q[1] = 0x32;
        }
        Wave6E5C(actor);
        break;
    case 6:
        break;
    case 7: /* he has gone: it swings out until it is still */
        actor->subState = 8;
        if (tomba->facing != 0) {
            actor->speed = -actor->speed;
        }
    case 8:
        Decay6E5C((s16 *)((u8 *)&actor->unk60));
        Wave6E5C(actor);
        if (actor->onGround != 0) {
            actor->subState = 2;
            actor->hitAngle = 0;
            break;
        }
        {
            s16 ang;
            s16 spd;

            ang = S16_AT(actor->parts[0], 0xC);
            spd = actor->speed;
            ang &= 0xFFF;
            if (spd > 0) {
                spd -= 10;
                if (spd < 0) {
                    spd = 0;
                }
            } else {
                spd += 10;
                if (spd > 0) {
                    spd = 0;
                }
            }
            if (ang > 0x800) {
                ang += spd;
                if (ang < 0x1000) {
                    if (spd < 0x96) {
                        spd += 0x1E;
                    }
                    goto store;
                }
            } else {
                ang += spd;
                if (ang > 0) {
                    goto dec;
                }
            }
            if (__builtin_abs(spd) < 0x5A) {
                ang = 0;
                spd = 0;
                actor->subState = 0;
                actor->hitAngle = 0;
            }
            goto store;
        dec:
            if (spd > -0x96) {
                spd -= 0x1E;
            }
        store:
            actor->speed = spd;
            Parts6E5C(actor, ang);
        }
        break;
    }
}

void f_DoNothing(void) {
}

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x0, y0;
    u16 uv0;
    u16 clut;
    s16 x1, y1;
    u16 uv1;
    u16 tpage;
    s16 x2, y2;
    u16 uv2;
    u16 pad1;
    s16 x3, y3;
    u16 uv3;
    u16 pad2;
} SprFT4;
typedef struct { s16 vx, vy, vz, pad; } SVec_7dd5;
extern void f_ProjectAndQueueFourVertexPrimitive();
#define B(o) (((u8 *)PP)[o])
void f_DrawActorTexturedCard(u8 *a)
{
    SVec_7dd5 *VV = (SVec_7dd5 *)0x1F800028;
    SprFT4 *PP = (SprFT4 *)0x1F800000;
    Tomba *tomba = g_Tomba;
    u8 *o;
    s32 h;
    s32 i;
    s32 nh;
    s32 n;
    u16 u0, u1, u2, u3;
    u16 t0, t1;

    o = *(u8 **)(a + 0xC0);
    h = S16_AT(a, 0x6C);
    h = h / 2;
    PP->code = 0x2D;
    nh = -h;
    VV[0].vx = nh;
    VV[1].vx = h;
    VV[2].vx = nh;
    VV[3].vx = h;
    PP->tpage = U16_AT(a, 0x60);
    PP->clut = U16_AT(a, 0x62);
    t0 = U16_AT(a, 0x68);
    t1 = U16_AT(a, 0x6A);
    PP->uv0 = t0;
    PP->uv1 = t1;
    B(0x1C) = B(0xC);
    B(0x24) = B(0x14);
    B(0x1D) = B(0xD) + 10;
    B(0x25) = B(0x15) + 10;
    VV[0].vy = U16_AT(o, 0x3A);
    VV[0].vz = 0;
    VV[1].vy = U16_AT(o, 0x3A);
    VV[1].vz = 0;
    VV[2].vy = U16_AT(o, 0x3A) + 0x32;
    VV[2].vz = 0x14;
    VV[3].vy = U16_AT(o, 0x3A) + 0x32;
    VV[3].vz = 0x14;
    f_ProjectAndQueueFourVertexPrimitive(PP, (void *)0x1F800028, 0);
    do {
        u0 = U16_AT(a, 0x64);
    } while (0);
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
    PP->uv3 = u3;
    for (i = 0; i <= n + 2; i++) {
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
            if (a[0x29] != 0) {
                s32 y = *(s32 *)(o + 0x30);
                s32 py = g_TombaY;
                if (py >= y + VV[0].vy && py < y + VV[2].vy) {
                    if (!(tomba->facing & 1)) {
                        tomba->supportDistance = U16_AT(a, 0x82) - (U16_AT(a, 0x80) + r);
                    } else {
                        tomba->supportDistance = U16_AT(a, 0x80) + r;
                    }
                }
            }
        }
        f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
        VV[0].vy -= 0x50;
        VV[1].vy -= 0x50;
        VV[2].vy -= 0x50;
        VV[3].vy -= 0x50;
    }
    f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
}

extern AreaSVec g_ScratchVectorA_AreaSVec;
extern AreaScratchD0 g_Camera;
extern AreaMatrix g_ScratchMatrix0;
/* Draws the actor with the matrix of its first model part times the camera's. */
void f_DrawActorWithPart0Transform(u8 *a) {
    g_ScratchVectorA_AreaSVec.x = S16_AT(PTR_AT(a, 0xC0), 0x2C);
    g_ScratchVectorA_AreaSVec.y = S16_AT(PTR_AT(a, 0xC0), 0x30);
    g_ScratchVectorA_AreaSVec.z = S16_AT(PTR_AT(a, 0xC0), 0x34);
    MulMatrix0(&g_Camera.m, PTR_AT(a, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA_AreaSVec, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    f_DrawActorTexturedCard(a);
}

extern s16 D_80120998;
typedef struct {
    s16 f0, f2, f4, f6, f8, fA, fC, pad0E[2], f12, pad14, f16;
    u8 pad18[0x22];
    s16 f3A;
    u8 pad3C[4];
    s32 f40;
} Sub;
void f_InitializeHangingChainActor(Actor *actor)
{
    s16 t;
    actor->partFrame = 1;
    if (g_FreeModelPartCount <= 0) {
        actor->state = 3;
        return;
    }
    t = 1;
    actor->partCount = t;
    actor->flags = t;
    actor->renderKind = 2;
    actor->unk60 = 0xA;
    actor->unk62 = 0x3FEB;
    actor->unk64 = -0x1C00;
    actor->unk66 = -0x1BF1;
    actor->unk68 = -0xC00;
    actor->unk6A = -0xBF1;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->behaviour = 0;
    actor->unkBF = 0;
    actor->unk6C = 0x50;
    actor->unk6E = 0;
    actor->unk7C = 0;
    actor->unk7E = 0;
    S16_AT(actor, 0x7A) = 0;
    actor->state++;
    *(Sub **)((u8 *)&actor->parts[0]) = f_AllocateActorModelPart();
    (*(Sub **)((u8 *)&actor->parts[0]))->f6 = -1;
    (*(Sub **)((u8 *)&actor->parts[0]))->f0 = 0;
    (*(Sub **)((u8 *)&actor->parts[0]))->f4 = 0;
    (*(Sub **)((u8 *)&actor->parts[0]))->f8 = 0;
    (*(Sub **)((u8 *)&actor->parts[0]))->fA = 0;
    (*(Sub **)((u8 *)&actor->parts[0]))->fC = 0;
    (*(Sub **)((u8 *)&actor->parts[0]))->f40 = 0;
    actor->unk88 = D_80120998;
    actor->unk8A = (&D_80120998)[1];
    actor->unk8C = (&D_80120998)[2];
    actor->rotX = (&D_80120998)[3];
    actor->rotY = (&D_80120998)[4];
    actor->rotZ = (&D_80120998)[5];
    (*(Sub **)((u8 *)&actor->parts[0]))->f3A = (&D_80120998)[6];
    actor->radius = (&D_80120998)[7];
    actor->width = (&D_80120998)[8];
    actor->heightOffset = (&D_80120998)[9];
    actor->height = (&D_80120998)[10];
    (*(Sub **)((u8 *)&actor->parts[0]))->f2 = 0x140;
    actor->velY = 0;
    actor->unk50 = 0x200;
    (*(Sub **)((u8 *)&actor->parts[0]))->f16 = (*(Sub **)((u8 *)&actor->parts[0]))->f3A;
    (*(Sub **)((u8 *)&actor->parts[0]))->f12 = 0;
    t = (*(Sub **)((u8 *)&actor->parts[0]))->f2;
    actor->unk47 = 3;
    S16_AT(actor, 0x78) = t;
    S16_AT(actor, 0x32) -= (*(Sub **)((u8 *)&actor->parts[0]))->f3A;
    actor->rotY = -g_CameraYaw;
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_UpdateHangingChainActor(Actor *actor)
{
    s32 n;
    s32 x;

    switch (actor->state) {
    case 0:
        f_InitializeHangingChainActor(actor);
        break;
    case 1:
        if (actor->hitAngle != 0) {
            n = (u16)(*(u16 *)(actor->parts[0] + 0x3A) / 320);
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            actor->unk7C = 0;
            actor->unk7E = n * 8;
        } else {
            x = (AS_U16(actor->unk7C) + 0x1E0) & 0xFFF;
            actor->unk7C = x;
            if (x < 0x1E0 && actor->unk7E != 0) {
                actor->unk7E -= 8;
            }
        }
        switch (actor->subState) {
        case 0:
            if (actor->onGround != 0) {
                actor->subState = 1;
                n = (u16)(*(u16 *)(actor->parts[0] + 0x3A) / 320);
                if (n == 0) {
                    n = 1;
                } else if (n >= 5) {
                    n = 4;
                }
                actor->unk7C = 0;
                actor->unk7E = n * 8;
            }
            break;
        case 1:
            if (actor->onGround == 0) {
                actor->subState = 0;
            }
            break;
        }
        actor->rotY = -g_CameraYaw;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_FaceCameraAndTransform(void *arg0) {
    S16_AT(arg0, 0x56) = (s16) -(s16) *(u16 *)0x1F8000F2;
    f_UpdateActorUnscaledModelTransforms();
}

void f_UpdateHangingChainTouch(u8 *a)
{
    s32 n;
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            n = (u16)(*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) / 320);
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            *(s16 *)(a + 0x7C) = 0;
            *(s16 *)(a + 0x7E) = n * 8;
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            a[5] = 0;
        }
        break;
    }
}

void f_UpdateHangingChainSway(u8 *a)
{
    s32 n;
    s32 v;
    if (a[0x2B] != 0) {
        n = (u16)(*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) / 320);
        if (n == 0) {
            n = 1;
        } else if (n >= 5) {
            n = 4;
        }
        *(s16 *)(a + 0x7C) = 0;
        *(s16 *)(a + 0x7E) = n * 8;
    } else {
        v = (*(u16 *)(a + 0x7C) + 0x1E0) & 0xFFF;
        *(s16 *)(a + 0x7C) = v;
        if (v < 0x1E0 && *(s16 *)(a + 0x7E) != 0) {
            *(s16 *)(a + 0x7E) -= 8;
        }
    }
}

extern u8 D_8011F230[];
extern u8 D_80129EC8[];
extern u8 D_801209E0[];
extern u8 g_GameplayPhase;
void f_UpdateTabbyActor(Actor *actor)
{
    u8 *g;
    u8 *p;
    s16 h;
    s32 k;
    u8 *g_f;
    u8 *g_s9;

    switch (actor->state) {
    case 0:
        g_s9 = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g_s9 + 0x54), D_8011F230) == 0) {
        AS_S32(actor->resource) = *(s32 *)(g_s9 + 0x58);
        f_InitializeActorScript(actor, D_80129EC8, D_801209E0);
        actor->scriptStatus = 2;
        actor->restAnimation = 3;
        f_SetActorAnimation(actor, 0xA, 0);
        actor->radius = 0x32;
        actor->width = 0x64;
        actor->heightOffset = 0xA0;
        actor->height = 0x140;
        actor->x = 0x1DC0;
        actor->y = -0x354D;
        actor->z = 0x15E0;
        actor->flags = 3;
        actor->unk47 = 0;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x400;
        actor->timer = 0;
        actor->state++;
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            actor->active = 1;
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->subState++;
            }
            if (actor->unk47 != 0) {
                p = g_CameraState_u8Array;
                S16_AT(p, 0x3A) = actor->unk4E;
                S16_AT(p, 0x3E) = S16_AT(actor, 0x50);
                S16_AT(p, 0x42) = S16_AT(actor, 0x52);
                switch (actor->unk47) {
                case 1:
                    k = 7;
                    break;
                case 2:
                    k = 0x1F;
                    break;
                default:
                    k = 0;
                    actor->unk47 = 0;
                    break;
                }
                h = (s16)k >> 1;
                if ((s16)k != 0) {
                    S16_AT(p, 0x3A) += h - (k & rand());
                    S16_AT(p, 0x3E) += h - (k & rand());
                    S16_AT(p, 0x42) += h - (k & rand());
                }
            }
            break;
        case 1:
            g_GameplayPhase = 7;
            g = g_SceneState_u8Array;
            g[0x31] = 1;
            S16_AT(g, 0x32) = 0x1500;
            g_f = (u8 *)&g_GameState;
            S16_AT(g_f, 0x2E) = 0;
            g_f[0x1F] = 0;
            actor->state = 3;
            break;
        }
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_RestoreNpcFieldScriptStep(void *arg0) {
    U8_AT(arg0, 0x47) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
s32 f_TabbyTurnsBackScriptStep(u8 *a)
{
    s32 e;
    s32 i;
    switch (a[0x78]) {
    case 0:
        e = f_SpawnTransientEffectAtFixedPosition(0x1005, a + 0x2C, -10);
        if (e != 0) {
            f_PlaySoundEffect(0x84, 0x18, 0);
            *(s32 *)(a + 0x10) = e;
            *(s16 *)(a + 0x40) = 0;
            a[0x78]++;
        }
        break;
    case 1:
        if (++*(s16 *)(a + 0x40) >= 10) {
            for (i = 0; i < a[9]; i++) {
                f_SetActorPartModel(((PartsOwner *)a)->parts[i], 0x14, i);
            }
            *(s16 *)(a + 0x56) = 0x60E;
            f_SetActorAnimation(a, 6, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 f_SpawnSecondTabbyScriptStep(Actor *actor)
{
    void *p = f_SpawnSecondTabby(actor);
    if (p != 0) {
        D_800BF9EB = 0;
        AS_VOIDP(actor->unk14) = p;
        return 1;
    }
    return 0;
}

extern s8 g_StreamedAudioSeekHold_s8Array[];
s32 f_ClearSharedScriptFlagScriptStep(void) {
    *((s8 *)g_StreamedAudioSeekHold_s8Array) = 0;
    return 1;
}

/* extern */
M2C_UNK f_RunActorScriptInterpreter(Actor *);
/* extern */
M2C_UNK f_SetActorAnimation(Actor *, M2C_UNK, M2C_UNK);
/* extern */
M2C_UNK f_AdvanceActorAnimationAndStoreCompletion(Actor *);
/* extern */
M2C_UNK f_UpdateActorScaledOffsetModelTransforms(Actor *);
/* extern */
s32 f_InitializeMultiPartActorModel(Actor *, M2C_UNK, s32, M2C_UNK *);
/* extern */
M2C_UNK f_DestroyActor(void *);
/* extern */
extern M2C_UNK D_8001B354;
extern M2C_UNK D_800A43E8;
extern M2C_UNK g_FileTable_unk;
extern M2C_UNK D_80120C20;
void f_UpdateSecondTabbyActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = (u8 *)&g_FileTable_unk;
        if (f_InitializeMultiPartActorModel(actor, 0x12, *(s32 *)(g + 0x14), &D_800A43E8) == 0) {
            AS_S32(actor->resource) = (s32) *(s32 *)(g + 0x18);
            M2C_FIELD(actor, M2C_UNK **, 0x7C) = &D_8001B354;
            actor->restAnimation = 0;
            f_SetActorAnimation(actor, 0, 0);
            f_InitializeActorScript(actor, &D_8001B354, &D_80120C20);
            actor->scriptStatus = 2U;
            actor->x = 0x1AE0;
            actor->y = -0x354D;
            actor->z = 0x1370;
            actor->rotZ = 0;
            actor->rotX = 0;
            actor->rotY = 0xDBC;
            actor->state++;
            return;
        }
        break;
    case 1:
        if (actor->subState == 0) {
            actor->active = 1;
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->state = 3U;
            }
        }
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            return;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSecondTabbyActor();
u8 *f_SpawnSecondTabby(Actor *actor)
{
    Actor *p = f_AllocateActor(actor, 4, 3, 0x24);
    if (p != 0) {
        p->callback = f_UpdateSecondTabbyActor;
        p->subtype = 1;
        AS_VOIDP(p->linked) = actor;
    }
    return p;
}

extern s16 D_801289B8[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using the fixed A0F
 * vertex map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_801289B8;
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

extern u8 *D_80121BE8[];
extern u8 *D_8012297C[];
extern u8 *D_80124480[];
extern u8 *D_801274C4[];
extern u8 *D_80128860[];
extern u8 *D_801289A0[];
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80121BE8[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 8) {
            EP_FRAME((u8 *)actor) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8012297C[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 7) {
            EP_FRAME((u8 *)actor) = 0;
            actor->subStep = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80124480[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80124480[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 14) {
            EP_FRAME((u8 *)actor) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801289A0[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801274C4[EP_FRAME((u8 *)actor)]);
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80128860[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 10) {
            EP_FRAME((u8 *)actor) = 9;
            return 1;
        }
        break;
    }
    return 0;
}

extern LVec g_ScratchVectorOut;
extern u16 g_Tomba_yaw;
extern u8 D_80128D24[];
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
        f_InitializeActorScript(actor, 0, D_80128D24);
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
        ApplyMatrix(g_Camera_Cam.m, &g_ScratchVectorA, &g_ScratchVectorOut);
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
        ApplyMatrix(g_Camera_Cam.m, &g_ScratchVectorA, &g_ScratchVectorOut);
        actor->x = g_Camera_Cam.pos[0].hi + g_ScratchVectorOut.x;
        actor->y = g_Camera_Cam.pos[1].hi + g_ScratchVectorOut.y;
        actor->z = g_Camera_Cam.pos[2].hi + g_ScratchVectorOut.z;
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
extern u8 D_80128978[];
extern u8 D_80017FC0[];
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
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_80128978) == 0) {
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

extern u8 D_1F800259;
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
extern u8 D_80128EB0[];
void f_UpdateTabbyActor();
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
                f_InitializeActorScript(a, 0, D_80128EB0);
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
                    AS_S32(r->callback) = (s32)f_UpdateTabbyActor;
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
    Cam *c = &g_Camera_Cam;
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
static inline void f9cc0_circle(Actor *actor)
{
    actor->z = 0x1468;
    actor->x = ((rsin(actor->scriptArg2) * 832) >> 12) + 0x1DC0;
    actor->scriptArg2 = (actor->scriptArg2 + 0x10) & 0xFFF;
    actor->unk62 = (actor->unk62 + 8) & 0xFFF;
}
/* Main A0F capture-controller lifecycle. Initializes the model and camera focus, dispatches approach and
 * defeat phases, renders when visible, and publishes its position. */
void f_UpdateEvilPigCaptureControllerActor(Actor *actor)
{
    switch (actor->state) {
    case 0: /* the bag; above the arena until the introduction asks for it */
        switch (actor->subState) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 3) != 0) {
                break;
            }
            actor->radius = 0x190;
            actor->width = 0x320;
            actor->heightOffset = 0x64;
            actor->height = 0xC8;
            actor->unk62 = 0x400;
            S16_AT(actor, 0x78) = 0x340;
            S16_AT(actor, 0x7A) = 0x1DC0;
            actor->unk7C = -0x2454;
            S16_AT(actor, 0x32) = -0x2454;
            actor->scriptArg2 = 0;
            actor->flags = 1;
            actor->onGround = 0;
            S16_AT(actor, 0x60) = 0;
            actor->unk64 = 0;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->unk7E = 0x1468;
            actor->timer = 0;
            D_1F800248 = actor;
            actor->rotY = actor->unk62;
            S16_AT(actor, 0x2E) = ((rsin(actor->scriptArg2) * 832) >> 12) + 0x1DC0;
            S16_AT(actor, 0x36) = 0x1468;
            if (D_800BFA1A & 0x20) {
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
            f9cc0_circle(actor);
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
                f9cc0_circle(actor);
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
        if (actor->active == 0 && f_TestAndQueueActorForRender(actor) != 0) {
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

extern s16 D_80128F08[];
extern s16 D_800E8046;
/* Lowers the actor 0x10 a frame with an effect under it. Returns 1 near the floor. */
s32 f_LowerActorToBattleFloor(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80128F08[g_GameState.area - 10], p + 0x2C, -0x32);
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

extern Range D_8012971C[];
extern Range D_80129734[];
extern Range D_8012976C[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8012971C;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_80129734;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_8012976C;
        n = 10;
        base = 951;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_80129134;
void f_LoadAreaAudioResourcesA0F(void) {
    f_OpenSequencedMusicSlot(0xA, &D_80129134, 0x10, g_ResidentMusicVabId);
}

/* Moves the camera to a scripted transform, at once or over some frames. Returns 1 when done. */
s32 f_RunScriptedCameraMove(u8 *a)
{
    u8 *g = g_CameraState_u8Array;
    u8 s = a[0x78];
    s32 pad[4];

    switch (s) {
    case 0:
        if (!(*(u16 *)(a + 0x72) & 1)) {
            f_SetCameraMode(7);
        } else {
            g[0x64] = 7;
        }
        if (*(s16 *)(a + 0x66) == 0) {
            f_SetCameraTransform(g, *(s32 *)(a + 0x74));
            if (*(s16 *)(a + 0x64) != 0) {
                *(s16 *)(a + 0x4E) = *(s16 *)(g + 0x3A);
                *(s16 *)(a + 0x50) = *(s16 *)(g + 0x3E);
                *(s16 *)(a + 0x52) = *(s16 *)(g + 0x42);
            }
            return 1;
        }
        f_SetCameraFocusPosition(D_1F8000DC);
        f_StartCameraTransformInterpolation(g, *(s32 *)(a + 0x74), *(s16 *)(a + 0x66));
        if (*(s16 *)(a + 0x64) != 0) {
            *(s16 *)(a + 0x4E) = *(s16 *)(g + 0x3A);
            *(s16 *)(a + 0x50) = *(s16 *)(g + 0x3E);
            *(s16 *)(a + 0x52) = *(s16 *)(g + 0x42);
        }
        if (*(s16 *)(a + 0x68) != 0) {
            return 1;
        }
        a[0x78]++;
        break;
    case 1:
        if (*(s16 *)(a + 0x64) != 0) {
            *(s16 *)(g + 0x3A) = *(s16 *)(a + 0x4E);
            *(s16 *)(g + 0x3E) = *(s16 *)(a + 0x50);
            *(s16 *)(g + 0x42) = *(s16 *)(a + 0x52);
        }
        {
            s32 r = f_UpdateCameraTransformInterpolation(g);
            if (*(s16 *)(a + 0x64) != 0) {
                *(s16 *)(a + 0x4E) = *(s16 *)(g + 0x3A);
                *(s16 *)(a + 0x50) = *(s16 *)(g + 0x3E);
                *(s16 *)(a + 0x52) = *(s16 *)(g + 0x42);
            }
            if (r == s) {
                return 1;
            }
        }
        break;
    
    }
    return 0;
}

s32 f_WalkTombaToPointScriptStep(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *o;
    u16 k;
    s16 n;
    s16 h;
    u8 snd;
    s32 vol;

    o = *(u8 **)(a + 0x6C);
    k = U16_AT(o, 0xA);
    switch (a[0x78]) {
    case 0:
        tomba->subState = 0x21;
        tomba->step = 0;
        n = S16_AT(a, 0x64) >> 8;
        if (n == 0) {
            n = 10;
        }
        S16_AT(a, 0x48) = U16_AT(a, 0x74) - tomba->x;
        S16_AT(a, 0x4C) = U16_AT(a, 0x76) - tomba->z;
        S16_AT(a, 0x64) = (s16)SquareRoot0(S16_AT(a, 0x4C) * S16_AT(a, 0x4C) + S16_AT(a, 0x48) * S16_AT(a, 0x48)) / n;
        if (S16_AT(a, 0x64) == 0) {
            S16_AT(a, 0x64) = 1;
        }
        S16_AT(a, 0x64) = 0x1000 / S16_AT(a, 0x64);
        S16_AT(a, 0x44) = 0x1000;
        n = k;
        if (n == -1) {
            tomba->rotY = ratan2(-S16_AT(a, 0x4C), S16_AT(a, 0x48)) & 0xFFF;
        } else if (n == 0) {
            a[0x78] = 2;
            return 0;
        }
        S16_AT(a, 0x66) = ratan2(-S16_AT(a, 0x4C), S16_AT(a, 0x48)) & 0xFFF;
        a[0x78]++;
    case 1:
        if (f_StepActorYawTowardAngle(tomba, S16_AT(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        if ((s16)k == 1) {
            return 0;
        }
    case 2:
        f_SetTombaAnimationIfChanged(tomba, U16_AT(a, 0x72) & 0xFFF, 4);
        S16_AT(a, 0x44) -= U16_AT(a, 0x64);
        if (S16_AT(a, 0x44) <= 0) {
            S16_AT(a, 0x44) = 0;
        }
        tomba->x = U16_AT(o, 4) - S16_AT(a, 0x44) * S16_AT(a, 0x48) / 0x1000;
        tomba->z = U16_AT(o, 6) - S16_AT(a, 0x44) * S16_AT(a, 0x4C) / 0x1000;
        if (S16_AT(a, 0x44) == 0) {
            if (!(S16_AT(a, 0x72) & 0x8000)) {
                f_SetTombaAnimation(tomba, 2, 4);
            }
            return 1;
        }
        h = S16_AT(a, 0x68);
        if (h != 0) {
            snd = S16_AT(a, 0x6A);
            vol = (S16_AT(a, 0x6A) & 0xFF00) >> 8;
            if (h & 0x3F) {
                if (!(g_FrameCounter & h)) {
                    f_PlaySoundEffect(snd, 0, (s8)vol);
                }
            } else if (h & 0x80) {
                if ((tomba->sequence)[4] != 0) {
                    if (!(h & 0x40)) {
                        S16_AT(a, 0x68) = h | 0x40;
                        f_PlaySoundEffect(snd, 0, (s8)vol);
                    }
                } else {
                    S16_AT(a, 0x68) = h & 0xFFBF;
                }
            }
        }
        break;
    }
    return 0;
}
