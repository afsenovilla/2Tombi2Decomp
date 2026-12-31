/* BIN/A0B.BIN: an Evil Pig battle. An area overlay: its actors, its terrain and drawing rules, and its scenes.
 * Only one area is in memory at a time, so the same address holds other code in another area. */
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

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern u8 D_1F800253;
/* Contact of Tomba with a bar tilted by the angle c+0xC: he stands on it, hits it with his head, or is pushed
 * to one side when it is steep. */
void f_LandTombaOnTiltedPlatform(Tomba *tomba, u8 *b, u8 *c)
{
    volatile s32 off[2];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s32 mode;
    s16 v;
    s32 t, t2, ts, tc, lim, r;

    if (tomba->zone != 1) {
        return;
    }
    if ((u16)(AS_U16(tomba->z) - U16_AT(c, 0x34) + 0x258) > 0x258) {
        return;
    }
    t = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    r = U16_AT(b, 0x80);
    lim = S16_AT(b, 0x82);
    as = r + t;
    dx = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = AS_U16(tomba->y) - U16_AT(c, 0x30);
    ac = r + t2;
    dy = t2;
    if ((u16)ac > lim) {
        return;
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
    /* 0 closer to flat, 1 closer to upright, 2 flat, 3 upright: off = the bar's surface at his place. */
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
    /* Flat: above or below him. */
    if (!(mode & 1)) {
        s32 ay = tomba->y;
        s32 cy = S16_AT(c, 0x30);
        u16 ucy = U16_AT(c, 0x30);
        if (ay - 0x40 < cy - off[0]) {
            s32 k = off[0] + 0x40;
            u16 uh = AS_U16(tomba->heightOffset);
            s32 k2;
            if (cy - k > ay + tomba->heightOffset) {
                return;
            }
            if (tomba->airState & 1) {
                return;
            }
            k2 = off[0] + 0x40;
            tomba->y = ucy - k2 - uh;
            S16_AT(b, 0x60) = dx;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->velX = rcos(S16_AT(c, 0xC)) >> 4;
            tomba->velZ = 0;
            tomba->velY = rsin(S16_AT(c, 0xC)) >> 4;
            tomba->targetYaw = U16_AT(c, 0xC);
            b[0x29] = 1;
        } else {
            s32 k = off[0] - 0x40;
            u16 ug = AS_U16(tomba->height);
            u16 uh = AS_U16(tomba->heightOffset);
            s32 k2;
            if (cy - k < ay - (tomba->height - tomba->heightOffset)) {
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
        s32 cx = S16_AT(c, 0x2C);
        s32 ax = tomba->x;
        u16 ucx = U16_AT(c, 0x2C);
        /* Steep: to his left or right. */
        if (cx + off[1] < ax) {
            s32 k = off[1] + 0x60;
            u16 ug = AS_U16(tomba->width);
            u16 uh = AS_U16(tomba->radius);
            s32 k2;
            if (cx + k < ax - (tomba->width - tomba->radius)) {
                return;
            }
            k2 = off[1] + 0x60;
            tomba->x = ucx + k2 + (ug - uh);
        } else {
            s32 k = off[1] - 0x60;
            u16 uh = AS_U16(tomba->radius);
            s32 k2;
            if (cx + k > ax + tomba->radius) {
                return;
            }
            k2 = off[1] - 0x60;
            tomba->x = ucx + k2 - uh;
        }
    }
}

extern u8 g_Tomba_zone;
extern u8 g_ActorLoopCount_u8;
extern u8 D_80118274[];
/* Contact of an actor or a weapon with a moving bar that is tilted by the angle c+0xC: puts it on the surface,
 * passes it the bar's speed and lets a weapon take the impact. */
void f_HandleAttackOnTiltedPlatform(Actor *actor, Actor *other, u8 *c)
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

    if (g_Tomba_zone != 1) {
        return;
    }
    if ((u16)(AS_U16(actor->z) - U16_AT(c, 0x34) + 0x258) > 0x258) {
        return;
    }
    d = AS_U16(actor->x);
    v = U16_AT(c, 0x2C);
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
            e = AS_U16(actor->x) - (U16_AT(c, 0x2C) - q) + 0x40;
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
            e = AS_U16(actor->x) - U16_AT(c, 0x2C) + 0x40;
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
        v = D_80118274[actor->animation & 7];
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
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0x1200);
    } else {
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    }
    g_ActorLoopCount_u8 = 0;
}

extern u8 *D_1F800080_u8Ptr;
extern u8 *D_1F800084_u8Ptr;
/* Whether Tomba's hands (+0x14C) reach the edge of a tilted bar he faces; when they do he takes hold of it. */
s32 f_FindTiltedPlatformUnderHands(u8 *a, u8 *b, u8 *c)
{
    volatile u16 w[3];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s16 mode;
    s32 t, t2, ts, tc, lim, r;

    if (a[0x2A] != 1) {
        goto ret0;
    }
    if ((u16)(U16_AT(a, 0x150) - U16_AT(c, 0x34) + 0x258) > 0x258) {
        return 0;
    }
    t = U16_AT(a, 0x14C) - U16_AT(c, 0x2C);
    ac = U16_AT(b, 0x80);
    lim = S16_AT(b, 0x82);
    as = ac + t;
    dx = t;
    if ((u16)as > lim) {
        return 0;
    }
    t2 = U16_AT(a, 0x14E) - U16_AT(c, 0x30);
    ac = ac + t2;
    dy = t2;
    if ((u16)ac > lim) {
        return 0;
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
    /* 0 closer to flat, 1 closer to upright, 2 flat, 3 upright: w[2] = the bar's height at his place. */
    switch (mode) {
    case 0:
        if ((s16)dx < 0) {
            w[1] = -dx;
        } else {
            w[1] = dx;
        }
        if ((s16)w[1] > (s16)as) {
            return 0;
        }
        w[2] = ((s16)dx * (s16)cs) / (s16)s;
        break;
    case 1:
        if ((s16)dy < 0) {
            w[1] = -dy;
        } else {
            w[1] = dy;
        }
        if ((s16)w[1] > (s16)ac) {
            return 0;
        }
        w[0] = ((s16)dy * (s16)s) / -(s16)cs;
        break;
    case 2:
        if ((s16)dx < 0) {
            w[1] = -dx;
        } else {
            w[1] = dx;
        }
        if ((s16)w[1] > (s16)as) {
            return 0;
        }
        w[2] = 0;
        break;
    case 3:
        t = ts;
        t = tc;
        if ((s16)dy < 0) {
            w[1] = -dy;
        } else {
            w[1] = dy;
        }
        if ((s16)w[1] > (s16)ac) {
            return 0;
        }
        w[0] = 0;
        break;
    }
    /* A steep bar cannot be held. */
    if (mode & 1) {
        return 0;
    }
    ac = U16_AT(a, 0x14E) - (U16_AT(c, 0x30) - w[2]) + 0x40;
    if ((u16)ac > 0x80) {
        return 0;
    }
    w[1] = as - w[1];
    if (w[1] >= 0x55) {
        goto ret0;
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
    /* Caught: remember where on the bar, and the bar itself. */
    b[0x29] = 1;
    S16_AT(b, 0x60) = dx;
    S16_AT(a, 0x156) = 0;
    if ((s16)dx > 0) {
        S16_AT(a, 0x152) = 0x1E - U16_AT(b, 0x80);
    } else {
        S16_AT(a, 0x152) = U16_AT(b, 0x80) - 0x1E;
    }
    D_1F800084_u8Ptr = c;
    D_1F800080_u8Ptr = b;
    a[0x164] = 8;
    g_ActorLoopCount_u8 = 0;
    return 1;
ret0:
    return 0;
}

extern s32 f_TestActorCylinderOverlap();
extern s32 f_TestWrappedAngleSide();
void f_HandleTombaBattleProjectileContact(Tomba *tomba, u8 *b) {
    s32 x;
    s32 r;
    s32 n;
    s32 m, g;
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    x = (rcos(g_ContactAngle) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
    r = rsin(g_ContactAngle) * (tomba->radius + S16_AT(b, 0x80));
    g = *(s16 *)&g_ContactAngle;
    tomba->x = U16_AT(b, 0x2E) + x;
    tomba->z = U16_AT(b, 0x36) - (r >> 12);
    tomba->contactSide = f_TestWrappedAngleSide(g, tomba->planeYaw, 1) + 2;
    tomba->hitAngle = g_ContactAngle >> 4;
    f_TryApplyTombaActorDamage(tomba, b, 1, 0);
    if (b[0] != 1) {
        return;
    }
    b[4] = 1;
    b[6] = 0;
    if (b[0x5E] != 0 && --b[0x5E] != 0) {
        f_SetIceProjectileModelByHits(b);
        b[5] = 1;
        b[0] = 3;
    } else {
        b[4] = 2;
        b[5] = 0;
        b[0] = 2;
    }
    n = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), S16_AT(b, 0x60), 1);
    if (n == b[0xBE]) {
        b[0x2B] = 1;
        b[0x5F] = n + 2;
    } else {
        b[0x2B] = 0;
    }
}

extern u16 g_ContactAngle_u16;
void f_SetIceProjectileModelByHits(Actor *a);
void f_HandleAttackOnIceProjectile(Actor *actor, Actor *other)
{
    if (!f_TestActorCylinderOverlap(actor, other)) {
        return;
    }
    if (other->flags & 2) {
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        return;
    }
    f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
    other->state = 1;
    other->step = 0;
    if (actor->behaviour != 0 || actor->variant != 2) {
        switch (other->subState) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (other->behaviour == 0) {
                goto dead;
            }
            other->behaviour--;
            break;
        case 2:
        case 3:
        case 7:
        case 8:
        case 11:
            if (other->behaviour == 0) {
                goto dead;
            }
            if (other->behaviour >= 2) {
                other->behaviour -= 2;
            } else {
                other->behaviour = 0;
            }
            break;
        }
        if (other->behaviour != 0) {
            f_SetIceProjectileModelByHits(other);
            other->subState = 1;
        } else {
        dead:
            other->state = 2;
            other->subState = 0;
        }
        other->flags = 3;
    } else {
        other->subState = 1;
        other->flags = 1;
    }
    if (f_TestWrappedAngleSide((s16)(g_ContactAngle_u16 + 0x800), other->unk60, 1) == other->mirrored) {
        other->hitAngle = 1;
    } else {
        other->hitAngle = 0;
    }
}

void f_TestActorOnTiltedPlatform(Actor *actor, Actor *other, u8 *c)
{
    volatile s32 q;
    s16 dx;
    s16 vx, vy;
    s16 t, ay;
    s32 d;
    s32 g, lim;
    s32 cy, py, ucy;

    if ((u16)(AS_U16(actor->z) - U16_AT(c, 0x34) + 0x258) > 0x258) {
        return;
    }
    d = AS_U16(actor->x) - U16_AT(c, 0x2C);
    g = AS_U16(other->radius);
    lim = other->width;
    t = g + d;
    dx = d;
    if (lim < (u16)t) {
        return;
    }
    g += AS_U16(actor->y) - U16_AT(c, 0x30);
    if (lim < (u16)g) {
        return;
    }
    __asm__ volatile("" : : "r"(other));
    vx = (rcos(S16_AT(c, 0xC)) * other->radius) >> 12;
    vy = -(rsin(S16_AT(c, 0xC)) * other->radius) >> 12;
    t = vx;
    ay = vy;
    if (vx < 0) {
        t = -vx;
    }
    if (vy < 0) {
        ay = -vy;
    }
    if (ay == 0) {
        q = 0;
    } else {
        s16 t2;

        if (dx < 0) {
            t2 = -dx;
        } else {
            t2 = dx;
        }
        if (t2 > t) {
            return;
        }
        q = (-dx * vy) / vx;
    }
    cy = S16_AT(c, 0x30);
    py = actor->y;
    ucy = U16_AT(c, 0x30);
    if (py < cy + q) {
        s32 w, r, e, f, cmp;

        e = q - 0x40;
        f = cy + e;
        cmp = py + (actor->height - actor->heightOffset) < f;
        w = AS_U16(actor->height);
        r = AS_U16(actor->heightOffset);
        if (cmp) {
            return;
        }
        {
            s32 qq = q;
            actor->onGround = 1;
            actor->y = ucy + (qq - 0x40) - (w - r);
        }
    } else {
        s32 r, cmp;

        cmp = cy + q < py - actor->heightOffset;
        r = AS_U16(actor->heightOffset);
        if (cmp) {
            return;
        }
        {
            s32 qq = q;
            actor->onGround = 1;
            actor->y = r + (ucy + qq);
        }
    }
}

extern s8 g_SceneState[];
extern u8 D_1F800259;
extern s32 D_1F800090;
extern s32 D_1F800094;
extern u8 D_800BF848;
extern u8 D_800BFAD5;
extern u8 g_ScriptedInteractionMode;
void f_PushTombaUpByWind(Tomba *tomba, Actor *actor)
{
    s8 *g = g_SceneState;
    s32 d;
    u16 w;
    u16 h;
    s32 v;
    u8 c;
    u16 x;
    s32 f;

    if (g[5] != 0 || D_1F800259 != 0 || ((u8 *)g)[1] != 0 || ((u8 *)g)[2] != 0 || (tomba->flags & 0xC)) {
        return;
    }
    w = AS_U16(actor->heightOffset);
    h = AS_U16(actor->height);
    if (tomba->appearanceFlags & 0x40) {
        actor->heightOffset = w + 0x190;
        actor->height += 0x190;
    } else {
        actor->heightOffset = w + 0xC8;
        actor->height += 0xC8;
    }
    if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        u8 *g2 = (u8 *)g_SceneState;
        g2[0x16] = 0;
        { s32 q = AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset) + 0x12C; s32 r = AS_U16(actor->y) - AS_U16(tomba->y); d = q - r; }
        if (D_1F800090 != 0) {
            g2[0x40] = *(u8 *)&D_1F800090;
        } else {
            g2[0x40] = 1;
            if (tomba->interaction == 0) {
                f_PlaySoundEffect(0x25, 0, 0);
            }
        }
        { s32 t = tomba->speed >> 2; f = D_1F800094; tomba->speed -= t; }
        if (f != 0) {
            tomba->unk50 = 0;
            tomba->velY = 0;
            POS_Y(tomba) -= (s16)d << 12;
        } else {
            tomba->velY -= d * 2;
            v = tomba->velY;
            if (v > 0x280) {
                tomba->velY = 0x280;
            } else if ((s16)d < 0x1F4) {
                if (v < -0x3E00) {
                    tomba->velY = -0x3E00;
                }
            } else if (v < -0x2800) {
                tomba->velY = -0x2800;
            }
            c = tomba->animation;
            if ((u8)(c - 0x13) < 3 || c == 0xCA || c == 0xE5 || c == 0xE6) {
                if (D_1F800090 == 0 || tomba->airState != 1) {
                    f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
                } else {
                    D_800BF848 = 4;
                }
            }
        }
        actor->unk64++;
        if (actor->unk64 >= 0x3D && tomba->health != 0 && g_ScriptedInteractionMode == 0 && !(tomba->unk177 & 2) && tomba->interaction == 0
            && !(tomba->appearanceFlags & 0x400)) {
            if (D_800BFAD5 == 0 && f_TryApplyTombaActorDamage(tomba, 0, 1, 1) != 0) {
                tomba->subStep = 0;
            } else {
                tomba->subStep = 1;
            }
            tomba->state = 2;
            tomba->subState = 6;
            tomba->step = 0;
            tomba->flags |= 0xC;
            actor->flags = 2;
            actor->timer = 0;
        }
        actor->behaviour = 1;
        actor->heightOffset = w;
        actor->height = h;
    } else {
        actor->unk64 = 0;
    }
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
                    case 8:
                        f_TestActorOnTiltedPlatform(e, o, o->parts[0]);
                        break;
                    case 0x18:
                        if (e->flags == 4 && f_TestActorPairCylinderOverlap(e) != 0) {
                            e->behaviour = 1;
                            e->flags = 10;
                        }
                        break;
                    case 0x64:
                        if (e->variant == 0x66) {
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
        g_ActorLoopCount_u8 = g_ActorListACount;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if (e->flags & 1) {
                switch (e->variant) {
                case 0x55:
                    break;
                case 0x4F:
                    f_HandleAttackOnIceProjectile(p, e);
                    break;
                case 0x66:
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
                            g_ActorLoopCount_u8 = 0;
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
        g_ActorLoopCount_u8 = g_ActorListBCount;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if (e->flags & 1) {
                switch (e->variant) {
                case 0x12:
                    f_ResolveActiveColliderActorContact(p, e, 0);
                case 8:
                    f_HandleAttackOnTiltedPlatform(p, e, e->parts[0]);
                    break;
                }
            }
        }
    }
}

extern u8 g_Tomba[];
/* f_DispatchTombaSceneryContacts, inlined */
static inline void inl_8010B680(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 8) {
            f_LandTombaOnTiltedPlatform(tomba, p, *(void **)(p + 0xC0));
        }
    }
}
static inline void inl_list13C_8010B128(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *p;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p->flags & 1) {
            switch (p->variant) {
            case 0x4F:
                f_HandleTombaBattleProjectileContact(tomba, p);
                break;
            case 0x55:
                f_PushTombaUpByWind(tomba, p);
                break;
            case 0x66:
                f_ResolveTombaEvilPigContact(tomba, p);
                break;
            }
        }
    }
}
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void)
{
    Tomba *tomba = g_Tomba;
    u16 v;
    s32 m;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    case 0:
    case 6:
        break;
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_8010B680(tomba);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(tomba);
        inl_list13C_8010B128(tomba);
        if (AS_U32(tomba->supportTarget) < 2) {
            inl_8010B680(tomba);
        }
        break;
    }
    f_DispatchAttackObjectContacts();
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
            } else if (m == 0x900) {
                tomba->hitAngle = (tomba->rotY + 0x800) >> 4;
                f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
            }
        }
    }
}

void f_HurtTombaOnHazardTerrain(Tomba *tomba)
{
    u16 v;
    s32 m;
    if (g_SceneState[5] == 0) {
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
            } else if (m == 0x900) {
                tomba->hitAngle = (tomba->rotY + 0x800) >> 4;
                f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
            }
        }
    }
}

void f_CheckTombaAreaExit(Tomba *tomba)
{
    u16 v;
    s32 m;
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
            } else if (m == 0x900) {
                tomba->hitAngle = (tomba->rotY + 0x800) >> 4;
                f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
            }
        }
    }
}

void f_DispatchTombaEnemyContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            switch (e->variant) {
            case 0x4F:
                f_HandleTombaBattleProjectileContact(tomba, e);
                break;
            case 0x55:
                f_PushTombaUpByWind(tomba, e);
                break;
            case 0x66:
                f_ResolveTombaEvilPigContact(tomba, e);
                break;
            }
        }
    }
}

void f_DispatchTombaSceneryContacts(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 8) {
            f_LandTombaOnTiltedPlatform(tomba, p, *(void **)(p + 0xC0));
        }
    }
}

/* Looks for an actor that Tomba can hold on to or stand on. */
s32 f_FindTombaSupportActor(void) {
    return 0;
}

extern u16 g_ButtonsPressedThisFrame;
extern u8 D_800BF81E;
extern u16 g_DashButton;
extern u16 g_JumpButton;
extern u16 g_AttackButton;
void f_UpdateTombaFrozenStruggle(Tomba *tomba) {
    s16 hh;
    s32 x;
    s32 v;
    s16 w;
    s32 t;
    s16 m;
    s32 n;
    s32 r;
    tomba->unk177 |= 2;
    switch (tomba->step) {
    case 0:
        tomba->flags = 1;
        tomba->timer = 0;
        tomba->unk7E = AS_U16(tomba->rotZ);
        tomba->step++;
    case 1:
        t = AS_U16(tomba->timer) + 1;
        tomba->timer = t;
        m = t & 0xFF;
        if (m >= 0x80) {
            m = 0x80;
        }
        hh = t & ~0xFF;
        tomba->timer = hh | m;
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        AS_U16(tomba->y) += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        x = tomba->speed;
        w = ((x < 0) ? -x : x) - 0xE0;
        if (w <= 0) {
            w = 0;
        }
        if (x >= 0) {
            tomba->speed = w;
        } else {
            tomba->speed = -w;
        }
        if (g_ButtonsPressedThisFrame & (g_DashButton | 0xF0 | g_JumpButton | g_AttackButton)) {
            r = rand();
            tomba->rotZ = AS_U16(tomba->unk7E) + ((r & 0x1F) - 0x10) * 4;
            n = AS_U16(tomba->timer);
            if ((n & 0xFF) < 0xA) {
                tomba->timer = (n + 0x100) & ~0xFF;
                if (tomba->timer >= 0x500) {
                    tomba->flags = 1;
                    tomba->unk177 &= 2;
                    f_ResetTombaControlState(tomba);
                    tomba->state = 1;
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                }
            } else {
                tomba->timer = 0;
            }
        } else {
            tomba->rotZ = AS_U16(tomba->unk7E);
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        if (tomba->onGround != 0) {
            D_800BF81E = 1;
        }
        break;
    }
}

extern u8 g_UsingItem;
void f_UpdateFreezingTombaIceActor();
/* f_SlowTombaOnIce, inlined */
static inline void inl_8010BDF4(Tomba *tomba) {
    s16 temp_a1;
    s16 temp_v0;
    s16 var_v0;
    s16 var_v1;

    temp_a1 = tomba->speed;
    var_v0 = temp_a1;
    if (temp_a1 < 0) {
        var_v0 = -var_v0;
    }
    temp_v0 = var_v0 - 0xE0;
    var_v1 = temp_v0;
    if ((temp_v0 << 0x10) <= 0) {
        var_v1 = 0;
    }
    if (temp_a1 >= 0) {
        tomba->speed = var_v1;
        return;
    }
    tomba->speed = (s16) -var_v1;
}
void f_UpdateTombaFrozen(Tomba *tomba)
{
    s8 k;
    u8 *e;
    s32 s;

    tomba->unk177 |= 2;
    f_AdvanceActorSkeletalAnimation();
    switch (tomba->step) {
    case 0:
        if (tomba->subStep == 0) {
            f_PlaySoundEffect(0x23, 0, 0);
            f_SpawnFlaggedTransientEffectAtFixedPosition(6, POS(tomba), -0x50);
        }
        g_UsingItem = 0;
        tomba->subStep = 0;
        tomba->unk61 = 0;
        tomba->supportState = 0;
        tomba->rotZ = 0;
        f_ClearTombaInteractionState(tomba);
        k = tomba->facing + 2;
        tomba->directionInput = k;
        tomba->moveSide = k;
        f_SetTombaAnimationIfChanged(tomba, 2, 4);
        e = f_AllocateActorRecordByType(2, 3, 1);
        if (e != NULL) {
            *(void **)(e + 0x1C) = f_UpdateFreezingTombaIceActor;
            e[2] = 0;
            e[0x28] |= 0x80;
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        s = tomba->airState;
        if (s == 1) {
            tomba->step = 1;
            break;
        }
        if (s == 2) {
            tomba->step = s;
            break;
        }
        tomba->airState = 0;
        tomba->state = 1;
        tomba->subState = 0x1A;
        tomba->step = 0;
        tomba->subStep = 0;
        break;
    case 1:
        inl_8010BDF4(tomba);
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        tomba->velY += 0x400;
        if (tomba->velY > 0) {
            tomba->airState = 2;
            tomba->step++;
        }
        POS_Y(tomba) += tomba->velY << 8;
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    case 2:
        inl_8010BDF4(tomba);
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        tomba->velY += 0x400;
        if (tomba->velY > 0x3E00) {
            tomba->velY = 0x3E00;
        }
        POS_Y(tomba) += tomba->velY << 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        if (tomba->onGround != 0) {
            f_PlayTombaTerrainContactSound(tomba);
            f_UpdateTombaModelOrientationFromFacing(tomba);
            tomba->state = 1;
            tomba->unk148 = 0;
            tomba->unk50 = 0;
            tomba->airState = 0;
            tomba->subState = 0x1A;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    }
}

extern u8 D_8011827C[];
static inline s32 inl_spawn(Actor *actor, u8 *b)
{
    s16 pad[8];
    extern s16 g_GroundHeight;
    s16 v[8];

    if (((*(u16 *)(b + 0x6A) >> 8) & 0xF) == 10) {
        if (f_QueryActorTerrainSurface(actor, actor->y)) {
            v[1] = actor->x;
            v[3] = g_GroundHeight;
            v[5] = actor->z;
            f_SpawnTransientEffectAtFixedPosition(0xD, v, -0x32);
            return 1;
        }
        return 0;
    }
    return 0;
}
void f_UpdateTombaTerrainTrail(u8 *a, u8 *b)
{
    s16 s;

    switch (a[5]) {
    case 0:
        s = (*(s16 *)(b + 0x44) < 0) ? -*(s16 *)(b + 0x44) : *(s16 *)(b + 0x44);
        if (b[0x145] == 0 && s < 0x800) {
            break;
        }
        if (inl_spawn(a, b)) {
            a[5] = 1;
            if (s > 0x3800) {
                s = 0x3800;
            }
            *(s16 *)(a + 0xE) = D_8011827C[s >> 11];
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0xE) == 0) {
            a[5] = 0;
        }
        break;
    }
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
    if (!(D_800BFA1A & 2)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        tomba->state = 4;
    }
}

void f_SlowTombaOnIce(void *arg0) {
    s16 temp_a1;
    s16 temp_v0;
    s16 var_v0;
    s16 var_v1;

    temp_a1 = S16_AT(arg0, 0x44);
    var_v0 = temp_a1;
    if (temp_a1 < 0) {
        var_v0 = -var_v0;
    }
    temp_v0 = var_v0 - 0xE0;
    var_v1 = temp_v0;
    if ((temp_v0 << 0x10) <= 0) {
        var_v1 = 0;
    }
    if (temp_a1 >= 0) {
        S16_AT(arg0, 0x44) = var_v1;
        return;
    }
    S16_AT(arg0, 0x44) = (s16) -var_v1;
}

u8 *f_SpawnFreezingTombaIceActor(void) {
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);
    if (p != NULL) {
    VOIDP_AT(p, 0x1C) = f_UpdateFreezingTombaIceActor;
    p[2] = 0;
    p[0x28] |= 0x80;
    return p;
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
extern Cam g_Camera;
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
static inline void cam_inl(u8 *a)
{
    if ((u8)(g_Tomba_zone - 0xE) < 7) {
        g_CameraUp = 0;
        *(s16 *)&g_CameraDistance = -0x514;
        S16_AT(a, 0x26) = -0x100;
    } else {
        g_CameraUp = 2;
        *(s16 *)&g_CameraDistance = -0x79E;
        S16_AT(a, 0x26) = -0x320;
    }
}
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    u8 *g;

    switch (a[3]) {
    case 0:
        g_CameraUp = 2;
        S16_AT(a, 0x56) = 0;
        *(s16 *)&g_CameraDistance = -0x79E;
        S16_AT(a, 0x26) = -0x320;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8 != 0) {
            a[0x64] |= 0x80;
            a[3]++;
            f_UpdateEvilPigBattleCameraTracking2(a, g_Tomba, 0);
            f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
            break;
        }
        cam_inl(a);
        break;
    case 2:
        if (D_1F800246_u8 == 0) {
            S16_AT(a, 0x56) = 0;
            a[0x64] &= 0x7F;
            a[3]++;
            cam_inl(a);
            S16_AT(a, 0x26) = -0x320;
            f_UpdateCameraFollowTomba();
            S16_AT(a, 0x68) = 0xC;
            break;
        }
        if (D_1F800246_u8 == 1) {
            f_UpdateEvilPigBattleCameraTracking2(a, g_Tomba, 0);
        }
        f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        break;
    case 3:
        if (--S16_AT(a, 0x68) == 0) {
            g = (u8 *)g_SceneState;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        cam_inl(a);
        break;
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
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s16 x, y, z; } V3;
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks one sentinel-terminated A0B placement table, allocates each actor, and copies its position, mode, and
 * lifecycle callback. The active table contains only the resident area-script actor; the alternate table is
 * empty. */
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

/* Initializes the Evil Pig battle scene actor, audio mix, and transient effect; handles interior-scene
 * handoff and child pruning; retires the controller during teardown. */
void f_UpdateEvilPigBattleSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(actor, 0U);
        f_SpawnTransientEffect(0xC05, 0);
        f_ConfigureSoundEffectVoicePartitions(1);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnEvilPigBattleSceneActorsFromPlacementTable(actor, actor->subtype);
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

/* Tests Tomba's active collision volume against the Evil Pig's horizontal radius and vertical bounds. Returns
 * true when the two actor volumes overlap. */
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
/* Consumes the current area's 16-byte attack-selector stream, choosing its higher- or lower-health row from
 * the Pig's remaining-hit count, then initializes the selected attack state. */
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
extern SelPt D_8011A26C_SelPtArray[];
extern u8 D_1F80025C[];
extern u16 g_TombaX_u16_2;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16_2;
/* Scans 58 arena target points, filters them for the current area's planar or 3D geometry, retains the four
 * nearest candidates, and selects one according to the requested attack mode. */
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
        for (i = 0; i < 0x3A; i++) {
            /* Two arenas have a part of their own (path 1): only points of the part Tomba is in. */
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (D_8011A26C_SelPtArray[i].f != 1) {
                        continue;
                    }
                } else if (D_8011A26C_SelPtArray[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - D_8011A26C_SelPtArray[i].x;
            dz = g_TombaZ_u16_2 - D_8011A26C_SelPtArray[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            /* Keep the four nearest points within 1600 units: fill the free places, then replace one that is
             * further. */
            if (d < 0x640 && dy < D_8011A26C_SelPtArray[i].y) {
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
        for (i = 0; i < 0x3A; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (D_8011A26C_SelPtArray[i].f != 1) {
                        continue;
                    }
                } else if (D_8011A26C_SelPtArray[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - D_8011A26C_SelPtArray[i].x;
            dy = g_TombaY_u16 - D_8011A26C_SelPtArray[i].y;
            dz = g_TombaZ_u16_2 - D_8011A26C_SelPtArray[i].z;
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
extern u8 D_800E7FC5;
extern ArenaPt D_8011A26C[];
extern s16 g_TombaX;
extern s16 g_TombaZ;
extern s16 g_TombaY;
extern s16 g_GroundHeight;
extern u8 D_1F80025B;
/* Runs the Evil Pig relocation attack: fades or launches the Pig out, selects an arena target, repositions it
 * with area-specific height correction, restores visibility, and routes the next attack state. */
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
            t = D_8011A26C; e = &t[k];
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
            t2 = D_8011A26C; e2 = &t2[k];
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
            t3 = D_8011A26C; e3 = &t3[k];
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
extern s32 D_8011A55C[];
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
/* Runs the directional Evil Pig rush state, including facing selection, launch animation/effect, terrain
 * contact, deceleration, Tomba overlap response, and next-attack routing. */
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
            f_SpawnTransientEffect(D_8011A55C[g_GameState.area - 10], 0);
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

/* Runs a timed Evil Pig animation and sound state that faces Tomba, interrupts on overlap near its endpoint,
 * and otherwise returns to attack selection. */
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
/* Handles the Evil Pig's hit/capture lifecycle with Tomba: collision damage, camera focus, scripted movement,
 * model scaling, control locks, special Water Pig pickup-mask handling, and transition into the capture
 * controller. */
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

extern u8 *D_1F80024C_u8Ptr;
extern u8 *D_1F800260;
extern u16 g_GroundYaw;
extern u16 g_GroundPitch;
/* Tracks the linked Evil Pig, queries the arena floor, derives shadow position and scale from height, and
 * retires when the owning Pig is no longer active. */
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
extern u8 D_801182BC[];
extern s16 D_801197E0[];
extern s32 g_EvilPigBagItemsByArea[];
void f_UpdateEvilPigBagDisplayActor();
/* Runs the pre-fight Tomba presentation that raises the area-indexed Pig Bag, removes item 0x17..0x1C with
 * its native message, animates the bag actor, and advances the scripted battle camera. */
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
            f_SetCameraTransform(g_CameraState_u8Array, D_801182BC);
            t = &D_801197E0[S16_AT(a, 0x6A) * 3];
            U16_AT(a, 0x2E) = t[0];
            U16_AT(a, 0x32) = t[1];
            U16_AT(a, 0x36) = t[2];
            S16_AT(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

extern u8 *g_CurrentScriptActor_s8Array;
s32 f_TurnNpcTowardTargetScriptStep(Actor *actor)
{
    u16 v = actor->scriptCommand;
    u16 spd = v & 0xFFFE;
    Actor *o;
    u8 *t;
    s32 ang;

    if (!(v & 1)) {
        o = actor;
    } else {
        o = g_CurrentScriptActor_s8Array;
    }
    t = D_1F800248;
    switch (actor->interaction) {
    case 0:
        ang = ratan2(o->z - *(s16 *)(t + 0x36), *(s16 *)(t + 0x2E) - o->x) & 0xFFF;
        actor->unk64 = ang;
        if (((ang - o->rotY) & 0xFFF) < (s16)spd || (s16)spd <= 0) {
            o->rotY = ang;
            return 1;
        }
        actor->interaction++;
        break;
    case 1:
        return f_StepActorYawTowardAngle(o, actor->unk64, (s16)spd);
    }
    return 0;
}

extern u8 D_1F80025A;
extern u8 *f_SpawnEvilPigBattleProjectile(Actor *a, s32 kind, s32 dir);
/* Runs the shared projectile-producing Evil Pig attack, including side selection, launch motion, terrain
 * response, projectile creation, and return to the attack router. */
void f_UpdateEvilPigProjectileAttack(u8 *a)
{
    s32 k;
    s32 g;
    s32 k1;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0: /* which side Tomba is on */
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        /* there are already two in the battle: do nothing this time */
        if (D_1F80025A >= 2) {
            S16_AT(a, 0x40) = 1;
            a[6] = 3;
            break;
        }
        a[6]++;
    case 1: /* turn to that side */
        if (a[0xBE] == 0) {
            g = U16_AT(a, 0x60);
        } else {
            g = U16_AT(a, 0x60) + 0x800;
        }
        k1 = g & 0xFFF;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(k1, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == k1) {
            f_SetActorAnimationIfChanged(a, 0xC, 5);
            S16_AT(a, 0x44) = -0x2000;
            a[6]++;
        }
        break;
    case 2: /* a step back while the arm goes back */
        if (a[0xBE] == 0) {
            k = U16_AT(a, 0x60) & 0xFFF;
        } else {
            k = (U16_AT(a, 0x60) + 0x800) & 0xFFF;
        }
        S16_AT(a, 0x44) += 0x80;
        if (S16_AT(a, 0x44) > 0) {
            S16_AT(a, 0x44) = 0;
        }
        S32_AT(a, 0x2C) += (rcos(k) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x34) -= (rsin(k) * S16_AT(a, 0x44)) >> 4;
        /* a wall behind */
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
        /* the ground behind */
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
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, S16_AT(a, 0x56), 0x100);
        /* frame 9 of the movement: throw it */
        if (U16_AT(*(u8 **)(a + 0x38), 2) == 9) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            f_SpawnEvilPigBattleProjectile(a, 0, a[0xBE]);
            S16_AT(a, 0x40) = 0x28;
        }
        break;
    case 3: /* wait */
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            S16_AT(a, 0x40) = 0x3C;
        }
        break;
    case 4: /* Tomba is upon the pig: the next attack at once */
        if (S16_AT(a, 0x40) < 0xA && f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            /* the next one: another attack, or this one again */
            if (S16_AT(a, 0x64) != 2) {
                a[5] = 0;
                a[6] = 0;
            } else {
                a[6] = 0;
            }
            S16_AT(a, 0x64) = 0;
        }
        break;
    }
}

/* Runs the Last Pig-specific projectile attack, spawning its distinct projectile actor at the animation
 * marker and returning to the shared attack router. */
void f_UpdateLastEvilPigProjectileAttack(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        if (D_1F80025A != 0) {
            S16_AT(a, 0x64) = 3;
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
            break;
        }
        a[6]++;
        break;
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
            f_SetActorAnimationIfChanged(a, 0xD, 5);
            a[6]++;
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[6]++;
            f_PlaySoundEffect(0x8C, 0, 0);
            f_SpawnLastEvilPigBattleProjectile(a);
            S16_AT(a, 0x40) = 0x28;
        }
        break;
    case 3:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            S16_AT(a, 0x40) = 0x1E;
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

extern u8 g_SceneState_u8Array[];
extern u8 g_FileTable_u8Array[];
extern u8 D_8011A634[];
extern u8 D_8011A574[];
extern u8 D_80124F20[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
extern s32 D_1F800254;
static inline s32 set_pos(Actor *actor, s16 *v)
{
    actor->x = v[0];
    actor->y = v[1];
    actor->z = v[2];
    return f_SpawnEvilPigBattleProjectile(actor, 1, 0);
}
/* Main shared Evil Pig lifecycle. Initializes the multipart Pig and shadow, runs the first-fight introduction
 * when required, selects area/health-indexed attacks, dispatches six combat states, and hands hit/capture
 * behavior to the capture state machine. */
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
            if (f_InitializeMultiPartActorModel(a, 0x11, *(void **)(t + 0x48), D_8011A634) != 0) {
                break;
            }
            S16_AT(a, 0x80) = 0x5A;
            S16_AT(a, 0x82) = 0xB4;
            S16_AT(a, 0x84) = 0xAA;
            S16_AT(a, 0x86) = 0x10E;
            a[0x1B] = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x54) = 0;
            a[0x47] = 0;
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
            if (D_800BFA1A & 2) {
                *(void **)(a + 0x7C) = D_80124F20;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_80124F20, D_8011A574);
            a[0x7B] = 0;
            *(void **)(a + 0x1C) = f_UpdateEvilPigBattleIntroduction;
            a[5] = 0;
            f_SetActorAnimation(a, 0, 0);
            D_1F800254 = set_pos(a, D_801197E0);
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
        S16_AT(a, 0x80) = 0x5A;
        S16_AT(a, 0x82) = 0xB4;
        S16_AT(a, 0x84) = 0xAA;
        S16_AT(a, 0x86) = 0x10E;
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
                f_UpdateEvilPigProjectileAttack(a);
                break;
            case 6:
                f_UpdateLastEvilPigProjectileAttack(a);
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

typedef struct { s32 x, y, z; } Vec3;
void f_UpdateEvilPigBattleActor();
extern u8 *D_1F800254_u8Ptr;
/* Runs the first-entry battle camera path and Pig Bag offering, moves the Pig into its starting position,
 * restores the normal battle lifecycle, and records EvilPigFightsStarted bit 1. */
void f_UpdateEvilPigBattleIntroduction(Actor *actor)
{
    s16 *t;
    u8 *p;
    Half v[3];
    s32 s0;
    s32 s;

    switch (actor->subState) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(actor);
        break;
    case 1: /* the scene; +0x6A counts the steps of the camera's path */
        /* The camera follows its path to the end. */
        if (actor->unk6A != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_801182BC + actor->unk6A * 12);
            t = &D_801197E0[actor->unk6A * 3];
            actor->x = t[0];
            actor->y = t[1];
            actor->z = t[2];
            actor->unk6A++;
            if (*(s16 *)(D_801182BC + actor->unk6A * 12) == 0) {
                actor->unk6A = -1;
            }
        }
        p = D_1F800254_u8Ptr;
        switch (actor->step) {
        case 0: /* wait for the camera to be near */
            actor->active = 2;
            *(Vec3 *)(p + 0x2C) = *(Vec3 *)(POS(actor));
            if (actor->unk6A >= 0x168) {
                actor->step++;
                p[4] = 2;
            }
            break;
        case 1:
            actor->velY = -0x4000;
            actor->speed = 0x3000;
            actor->step++;
            actor->unk64 = actor->x;
            actor->unk66 = actor->y;
            actor->unk68 = actor->z;
        case 2: /* leap */
        {
            s16 ang;
            actor->x = actor->unk64;
            actor->y = actor->unk66;
            actor->z = actor->unk68;
            ang = f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
            actor->rotY = ang;
            s0 = (rcos(ang) * actor->speed) >> 4;
            s = rsin(actor->rotY) * actor->speed;
            POS_X(actor) += s0;
            POS_Y(actor) += actor->velY << 8;
            POS_Z(actor) -= s >> 4;
            if ((actor->velY += 0x200) > 0) {
                actor->step++;
            }
            actor->speed -= 0x80;
            if (actor->speed < 0) {
                actor->speed = 0;
            }
            actor->unk64 = actor->x;
            actor->unk66 = actor->y;
            actor->unk68 = actor->z;
            break;
        }
        case 3: /* fly to his place */
            actor->x = actor->unk64;
            actor->y = actor->unk66;
            actor->z = actor->unk68;
            v[0].hi = 0x2C7E;
            v[1].hi = -0x2101;
            v[2].hi = 0x2011;
            if (f_ApproachFixedPosition3D(POS(actor), v, 0xE0) != 0) {
                actor->step++;
            }
            actor->unk64 = actor->x;
            actor->unk66 = actor->y;
            actor->unk68 = actor->z;
            actor->rotY = f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ);
            break;
        case 4: /* wait for the end of the path */
            actor->x = actor->unk64;
            actor->y = actor->unk66;
            actor->z = actor->unk68;
            if (actor->unk6A == -1) {
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 5: /* talk */
            f_RunActorScriptInterpreter(actor);
            if ((s8)actor->scriptStatus <= 0) {
                actor->step++;
            }
            break;
        case 6: /* start the fight, and remember that this scene was seen */
        {
            u8 *g;
            actor->flags = 1;
            actor->callback = f_UpdateEvilPigBattleActor;
            actor->subState = 1;
            actor->step = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            actor->x = 0x9C0;
            actor->y = -0x578;
            actor->z = 0xEED;
            g = (u8 *)&g_GameState;
            actor->rotZ = 0;
            g[0x1AA] |= 2;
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

typedef struct {
    u8 a, b, c;
    s8 d;
} E0540;
void f_UpdateAreaEffect01(Actor *actor)
{
    s32 alive = 0;
    E0540 *q = (E0540 *)((u8 *)&actor->unk50);
    s32 i;

    switch (actor->state) {
    case 0:
        for (i = 0; i < 0xE; i++) {
            q[i].a = rand();
            q[i].b = rand();
            q[i].c = rand();
            q[i].d = 0;
        }
        actor->state = 1;
    case 1:
        for (i = 0; i < 0xE; i++) {
            if (q[i].d >= 0) {
                alive = 1;
                if (rand() & 0x400) {
                    q[i].d += alive;
                }
                q[i].d++;
                if (q[i].d >= 0x16) {
                    q[i].d = -1;
                }
            }
        }
        if (alive == 0) {
            actor->state = 2;
            break;
        }
        f_TestEffectVisibility(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SVec06a4;
typedef struct { u8 x, y, z; s8 t; } Pt06a4;
extern s32 D_1F800084_s32;
extern s32 D_1F800088;
extern u8 D_8011A8DC[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawAreaEffect01(Actor *actor)
{
    SVec06a4 v;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    u8 *tbl = D_8011A8DC;
    s32 i;
    s32 k;
    Pt06a4 *b;
    s32 t;
    s32 *p90;

    f_SetEffectProjectionTransform(6);
    p90 = &D_1F800090;
    b = (Pt06a4 *)((u8 *)&actor->unk50);
    gte_ldfcdir(0, 0, 0);
    i = 0;
    k = 0x80;
    *p90 = 0;
    for (; i < 14; i++) {
        if (b[i].t >= 0) {
            v.x = actor->xFrac + ((s8)b[i].x << 1);
            v.y = actor->x + ((s8)b[i].y << 1);
            v.z = actor->yFrac + ((s8)b[i].z << 1);
            LDV0(&v);
            if (f_ProjectEffectPointToScreenAndDepth(actor->y) == 0) {
                t = (*p84 * k) >> 8;
                *p88 = t;
                *p84 = t;
                f_DrawActorSpriteStream(actor, tbl + (b[i].t << 3));
            }
        }
        k += 0x10;
    }
}

typedef struct { u8 t; s8 st; u8 pad[2]; s32 w; } RingSlot;
typedef struct { s16 x, y, z, pad; } SV4;
void f_UpdateAreaEffect02(Actor *actor)
{
    u8 *p = actor->linked;
    RingSlot *e = (RingSlot *)((u8 *)&actor->unk50);
    s32 i;
    SV4 v;

    switch (actor->state) {
    case 0:
        for (i = 0; i < 4; i++) {
            e[i].t = i * 0x22;
            e[i].st = 0;
            e[i].w = 0;
        }
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        actor->subStep = 10;
        actor->unk4E = 0;
        break;
    case 2:
        actor->subState -= 2;
        actor->step -= 5;
        if (actor->step < 10) {
            actor->step = 10;
        }
        if (actor->subState < 3) {
            actor->state = 3;
            break;
        }
    case 1:
        for (i = 0; i < 4; i++) {
            e[i].t += 4;
            if ((s8)e[i].t < 0) {
                switch (e[i].st) {
                case 0:
                    e[i].st++;
                    break;
                case 1:
                case 2:
                    break;
                default:
                    if (actor->state == 1) {
                        e[i].st = 0;
                        e[i].w = 0;
                        e[i].t += 0x80;
                    } else {
                        e[i].t = 0;
                    }
                    break;
                }
            }
        }
        actor->unk4E -= 0x2D;
        if (actor->state == 1) {
            u8 c = actor->subStep--;
            if (c == 0) {
                v.x = actor->xFrac + (rand() & 0x1FF) - 0x100;
                v.z = actor->yFrac + (rand() & 0x1FF) - 0x100;
                v.y = actor->x - (rand() & 0x1FF) - 0xC8;
                f_SpawnTransientEffectAtShortPosition(0xC03, &v, -0x1E);
                actor->subStep = (rand() & 3) + 3;
            }
            if ((s8)actor->step >= 0) {
                actor->step += 12;
            }
            actor->subState = U16_AT(p, 0xB8) >> 6;
            actor->xFrac = U16_AT(p, 0x2E);
            actor->x = U16_AT(p, 0x32);
            actor->yFrac = U16_AT(p, 0x36);
        }
        actor->active = 1;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SV98;
typedef struct { u32 tag; u32 code; s32 xy; } Tile98;
typedef struct { u8 t; s8 st; u8 pad[2]; s32 w; } Ring98;
extern s32 D_1F800080;
extern u32 *g_RenderOrderingTables_u32Ptr;
extern Tile98 *g_UiPrimitiveCursor_Tile98Ptr;
extern u8 D_8011AA44[];
extern u8 D_8011A9E4[];
extern s32 D_8011AA40;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define T2_rtps_b648() __asm__ volatile("nop;nop;.word 0x4A180001")
#define gte_stsxy(r0) __asm__ volatile("swc2	$14, 0( %0 )" : : "r"(r0) : "memory")
/* Draws a whirl of wind: four rings that turn and fade, a ribbon round them and dots of dust. */
void f_DrawAreaEffect02(u8 *a)
{
    SV98 v;
    SV98 pts[12];
    s32 cols[12];
    u8 wd[12];
    s32 *p84 = &D_1F800084_s32;
    s32 *p90 = &D_1F800090;
    s32 *p88 = &D_1F800088;
    s32 *sz = &D_1F800080;
    Ring98 *b = (Ring98 *)(a + 0x50);
    s32 ys, as, hk, rk;
    s32 i, ang, acc, ang2;
    s32 *c;
    Tile98 *pp;
    s16 sa, sb;
    s32 n;

    if (a[4] == 1) {
        s32 k = a[5];
        ys = k * 8;
        as = (k * 800) / 64;
        hk = (k * 600) / 64;
        rk = k * 4;
    } else {
        ys = 0x200;
        as = 0x320;
        hk = 0x258;
        rk = a[5] * 4;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldfcdir(0, 0, 0);
    /* The rings. */
    for (i = 0; i < 4; i++) {
        u8 *t;
        s32 q, x;
        ang = b[i].t;
        if (ang == 0) {
            continue;
        }
        ang *= 48;
        ang += S16_AT(a, 0x4E);
        t = (u8 *)b[i].w;
        if (t == 0) {
            s32 m = b[i].st;
            if (m == 0) {
                t = D_8011AA44;
            } else if (m == 1) {
                t = D_8011A9E4;
                b[i].st = 2;
            } else {
                b[i].st = 0x40;
                continue;
            }
        }
        v.x = U16_AT(a, 0x2C) + ((rcos(ang) << 5) >> 12);
        v.z = U16_AT(a, 0x30) + ((rsin(ang) << 5) >> 12);
        v.y = U16_AT(a, 0x2E) - ((b[i].t * ys) >> 7);
        gte_ldv0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(S16_AT(a, 0x32)) != 0) {
            continue;
        }
        x = b[i].t * b[i].t;
        q = (x >> 7) * 2 + 0x40;
        if (a[4] == 2) {
            *p90 = q + ((0x40 - a[5]) << 6);
        } else {
            *p90 = q;
        }
        x = (*p84 * q) >> 8;
        *p88 = x;
        *p84 = x;
        b[i].w = f_DrawProjectedSpriteDefinitionStream(t, D_8011AA40);
    }
    c = cols;
    ang2 = S16_AT(a, 0x4E);
    i = 0;
    acc = 0;
    /* The points of the ribbon, narrow at both ends. */
    for (; i < 12; i++) {
        s32 sn = rcos(ang2);
        pts[i].x = U16_AT(a, 0x2C) + ((sn << 5) >> 12);
        pts[i].z = U16_AT(a, 0x30) + ((rsin(ang2) << 5) >> 12);
        pts[i].y = U16_AT(a, 0x2E) - acc / 12;
        if (i == 0 || i == 11) {
            *c = 0;
        } else if (i == 1 || i == 10) {
            *c = 0x303030;
        } else if (i == 2 || i == 9) {
            *c = 0x606060;
        } else {
            s32 g = ((rcos(ang2) >> 4) & 0x7F) + 0x80;
            *c = (g << 16) | (g << 8) | g;
        }
        wd[i] = (((i * i) / 8 + 6) * a[6]) >> 7;
        c++;
        acc += as;
        ang2 += 0x200;
    }
    f_DrawTaperedRibbon(pts, 12, cols, wd);
    pp = g_UiPrimitiveCursor_Tile98Ptr;
    f_SetEffectProjectionTransform(6);
    gte_ldv0m(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(-0x14) != 0) {
        return;
    }
    sa = 0;
    sb = 0;
    acc = (a[6] * 75) >> 6;
    U16_AT(a, 0x48) += 0x14;
    U16_AT(a, 0x4A) += 1;
    while (acc-- > 0) {
        s32 r, x, z, an2;
        sa = sa * 5 + 1;
        r = (sa + S16_AT(a, 0x48)) & 0x3FF;
        sb = sb * 123 + 1;
        i = r * r * rk;
        if (i < 0) {
            i += 0xFFFFF;
        }
        i >>= 20;
        i += 0x3C;
        ang = S16_AT(a, 0x4E);
        ang += r;
        ang *= 4;
        ang += sb;
        x = (rcos(ang) * i) >> 12;
        z = (rsin(ang) * i) >> 12;
        v.x = U16_AT(a, 0x2C) + x;
        v.z = U16_AT(a, 0x30) + z;
        v.y = U16_AT(a, 0x2E) - ((r * hk) >> 10);
        an2 = (r * 0x1800) / 600;
        an2 += S16_AT(a, 0x4E);
        v.x += (rcos(an2) << 5) >> 12;
        v.z += (rsin(an2) << 5) >> 12;
        gte_ldv0(&v);
        T2_rtps_b648();
        gte_stsxy(&pp->xy);
        pp->code = 0x68FFFFFF;
        do {
            u32 *o = g_RenderOrderingTables_u32Ptr;
            o += *sz;
            pp->tag = *o | 0x02000000;
            *o = (u32)pp;
        } while (0);
        pp++;
    }
    g_UiPrimitiveCursor_Tile98Ptr = pp;
}

typedef struct { s16 vx, vy, vz, pad; } T2SVec;
typedef struct { u32 tag; u32 code; u16 x, y; u32 wh; } T2Tile;
extern u8 g_Camera_u8Array[];
extern T2SVec g_ScratchVectorA_T2SVec;
extern s32 D_1F800014[];
extern s32 D_8011C030;
extern void *g_UiPrimitiveCursor;
void f_DrawAreaEffect05(u8 *a)
{
    s16 v[4];
    u8 *c = g_Camera_u8Array;
    T2Tile *p = g_UiPrimitiveCursor;
    s32 seed = *(s32 *)(a + 0x50);
    s32 dx, dy, dz;
    s32 *sz;
    s32 *m;
    s32 i;
    s32 *fl;

    dx = *(s16 *)(c + 0x34);
    dy = *(s16 *)(c + 0x36);
    dz = *(s16 *)(c + 0x38);
    dx <<= 11;
    dy <<= 11;
    dz <<= 11;
    dx >>= 12;
    dy >>= 12;
    dz >>= 12;
    v[0] = *(u16 *)(c + 2) - 0x400;
    v[1] = *(u16 *)(c + 6) - 0x400;
    v[2] = *(u16 *)(c + 0xA) - 0x400;
    v[0] += dx;
    v[2] += dz;
    v[1] += dy;
    dx = *(s16 *)(a + 0x2C) - v[0];
    dy = *(s16 *)(a + 0x2E) - v[1];
    dz = *(s16 *)(a + 0x30) - v[2];
    sz = &D_1F800080;
    SetRotMatrix(c + 0x28);
    ApplyRotMatrix(v, D_1F800014);
    m = D_1F800014;
    m -= 5;
    m[5] += *(s32 *)(c + 0x3C);
    m[6] += *(s32 *)(c + 0x40);
    m[7] += *(s32 *)(c + 0x44);
    fl = sz;
    SetTransMatrix(m);
    {
        T2SVec *sv0 = &g_ScratchVectorA_T2SVec;

        g_ScratchVectorA_T2SVec.vx = ((seed >> 16) + dx) & 0x7FF;
        seed = seed * D_8011C030 + 1;
        sv0->vy = ((seed >> 16) + dy) & 0x7FF;
        seed = seed * D_8011C030 + 1;
        sv0->vz = ((seed >> 16) + dz) & 0x7FF;
        seed = seed * D_8011C030 + 1;
        for (i = 0x200; i >= 0; i--) {
            gte_ldv0(&g_ScratchVectorA_T2SVec);
            seed = seed * D_8011C030 + 1;
            __asm__ volatile(".word 0x4A180001;" "nop");
            {
                T2SVec *sv = &g_ScratchVectorA_T2SVec;

                g_ScratchVectorA_T2SVec.vx = ((seed >> 16) + dx) & 0x7FF;
                seed = seed * D_8011C030 + 1;
                sv->vy = ((seed >> 16) + dy) & 0x7FF;
                seed = seed * D_8011C030 + 1;
                sv->vz = ((seed >> 16) + dz) & 0x7FF;
            }
            T2_stflg_cad7(fl);
            if (*fl >= 0) {
                gte_stsxy(&p->x);
                gte_stsz(sz);
                if (p->x < 320) {
                    if (*sz < 0x600) {
                        p->wh = 0x20002;
                    } else {
                        p->wh = 0x10001;
                    }
                    p->code = 0x60FFFFFF;
                    do {
                        p->tag = g_RenderOrderingTables_u32Ptr[0x100] | 0x03000000;
                        g_RenderOrderingTables_u32Ptr[0x100] = (u32)p;
                    } while (0);
                    p++;
                }
            }
        }
    }
    g_UiPrimitiveCursor = p;
}

extern u8 *g_FileTableEntry12;
typedef struct { u8 a, b, c, d; } Ent;
void f_UpdateAreaEffect06(u8 *a)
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
            e[i].c = rand() & 0x1F;
            if (k == 0) {
                e[i].a = rand() & 0x7F;
            } else if (k == 1) {
                e[i].a = (rand() & 0x7F) + 0x30;
            } else {
                e[i].a = (rand() & 0x7F) + 0x60;
            }
            ;
        }
        a[4] = 1;
        a[5] = 0;
        a[7] = 0x19;
        *(s16 *)(a + 0x48) = rand();
        *(s16 *)(a + 0x4A) = rand();
        *(s16 *)(a + 0x4C) = rand();
        b = g_FileTableEntry12;
        h = (s32 *)(b + 4);
        *(u8 **)(a + 0x3C) = b + h[4];
        *(u8 **)(a + 0x34) = b + h[5];
        *(u8 **)(a + 0x38) = b + h[6];
    case 1:
        if (--a[7] == 0) {
            a[4] = 2;
            break;
        }
        e = (Ent *)base;
        for (i = 0; i < 0xE; i++) {
            e[i].c += 4;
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
extern T2Bytes4 D_801091CC;
extern s32 g_RenderOrderingTables_s32;
void f_DrawAreaEffect06(u8 *a)
{
    T2Bytes4 c;
    T2Vec3s pos, rot;
    s32 i = 0;
    u8 *e = a + 0x50;
    s32 ang;
    s32 r, sx, sz, k, o;

    c = D_801091CC;
    ang = S16_AT(a, 0x4C);
    do {
        r = e[i * 4 + 2] * 16;
        sx = rcos(ang) * e[i * 4 + 1];
        sz = rsin(ang) * e[i * 4 + 1];
        pos.x = U16_AT(a, 0x2C) + ((sx * r) >> 20);
        pos.z = U16_AT(a, 0x30) + ((sz * r) >> 20);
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

extern s32 D_1F800084[];
extern s32 D_1F800090_s32Array[];
extern u8 D_8011BFA0[];
extern u8 D_8011BF58[];
extern u8 D_8011C034[];
void f_DrawSparkBurstGlow(u8 *a)
{
    s32 s;
    u8 *b = a;
    s32 *p = D_1F800084;
    s32 *d = D_1F800090_s32Array;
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
        f_DrawScaledGt4SpriteStream(D_8011BFA0, D_8011C034[b[5] >> 1], 0);
        f_DrawScaledGt4SpriteStream(D_8011BF58, D_8011C034[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_801091D0;
extern ByteTab8 D_801091E8;
extern u8 D_8011BF34[];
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
    d = D_1F800090_s32Array;
    p = D_801091D0;
    t = D_801091E8;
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
        f_DrawPackedGouraudQuadStream(D_8011BF34, e[3], 0, 0);
    }
}

extern S8 D_80124E20[];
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
            D_80124E20[i].a = actor->xFrac;
            D_80124E20[i].b = actor->x;
            D_80124E20[i].c = actor->yFrac;
            D_80124E20[i].d = 0;
        }
        actor->state = 1;
        actor->subState = 0;
    case 1:
        if (D_1F800250 == 0) {
            actor->state = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80124E20[i].a = D_80124E20[i - 1].a;
            D_80124E20[i].b = D_80124E20[i - 1].b;
            D_80124E20[i].c = D_80124E20[i - 1].c;
            D_80124E20[i].d = D_80124E20[i - 1].d;
        }
        D_80124E20[0].a = actor->xFrac;
        D_80124E20[0].b = actor->x;
        D_80124E20[0].c = actor->yFrac;
        D_80124E20[0].d = 1;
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

extern s32 D_80124D80[];
extern u8 D_80124E00[];
/* Draws the last 32 positions as a ribbon that narrows and fades. */
void f_DrawFadingPositionTrail(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80124E20[i].d == 0) {
            D_80124D80[i] = 0;
            if (i != 0) {
                D_80124D80[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_80124D80[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_80124D80[i] = 0;
            D_80124E00[i] = 0x10;
        } else {
            D_80124D80[i] = (b << 16) | (g << 8) | c;
            D_80124E00[i] = 0x21 - i;
        }
    }
    f_DrawTaperedRibbon(D_80124E20, i, D_80124D80, D_80124E00);
}

extern u16 g_FrameCounter;
extern u8 D_8011C048[];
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
            *(u8 **)(a + 0x34) = D_8011C048;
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
        p->tag = g_RenderOrderingTables_u32Ptr[4] | 0x09000000;
        g_RenderOrderingTables_u32Ptr[4] = (u32)p;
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
        p->tag = g_RenderOrderingTables_u32Ptr[4] | 0x09000000;
        g_RenderOrderingTables_u32Ptr[4] = (u32)p;
        return p + 1;
    }

}

extern u8 *D_8011C07C[];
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
    d = D_1F800090_s32Array;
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
                f_DrawProjectedSpriteDefinitionStream(D_8011C07C, D_8011C07C[-1]);
            }
        }
    }
}

void f_UpdateAreaEffect00(Actor *actor)
{
    s16 v;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        v = (rand() & 0x1FF) + 0x180;
        actor->velY = v;
        actor->velX = v;
    case 1:
        if ((AS_VOIDP(actor->zFrac) = actor->sequence) == 0) {
            actor->state = 2;
        } else if (f_TestEffectVisibility(actor) == 0) {
            f_ResolveEffectEightByteStreamPayload(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_DrawAreaEffect00(Actor *actor)
{
    Actor *b = actor;
    register s32 t __asm__("$17") = POS_Z(actor);
    s32 *p = D_1F800084;

    if (t == 0) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldv0m(POS(b));
    if (f_ProjectEffectPointToScreenAndDepth(actor->y) != 0) {
        f_ResolveEffectEightByteStreamPayload(actor);
        return;
    }
    {
        s32 kk = *p >> 8;
        s32 xx = kk * b->velY;
        s32 yy = kk * b->velX;
        D_1F800090 = 0;
        D_1F800088 = xx;
        *p = yy;
    }
    AS_S32(b->sequence) = f_DrawActorSpriteStream(b, t);
}

extern s32 rand();
void f_UpdateAreaEffect05(Actor *actor) {
    s32 r;
    s32 t;
    s32 old;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        S32_AT(actor, 0x50) = 0xFEDCBA7;
        S32_AT(actor, 0x54) = 1;
    case 1:
        t = S32_AT(actor, 0x54);
        actor->active = 1;
        actor->x += 8;
        old = t--;
        S32_AT(actor, 0x54) = t;
        if (old == 0) {
            r = (rand() >> 10) & 0xF;
            if (r < 4) {
                S32_AT(actor, 0x54) = 0x3C;
            } else if (r < 10) {
                S32_AT(actor, 0x54) = 0x78;
            } else {
                S32_AT(actor, 0x54) = 0xB4;
            }
            f_PlaySoundEffect(0x8B, (s8)((rand() & 0xF) - 7), -0xA);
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

    D_800A3F90 = 0x5000;
    t = c->ry;
    D_800A3F94 = 0x25E;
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
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 -0x20;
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
    last->tag = (last->tag & 0xFF000000) | g_RenderOrderingTables_u32Ptr[0x7FF];
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    q = p;
    p = (T2Sprt16 *)((u32 *)p + 3);
    *(T2Sprt16 **)&g_RenderOrderingTables_u32Ptr[0x7FF] = q;
    g_UiPrimitiveCursor_T2Sprt16Ptr = p;
}

typedef struct { s16 h[7]; } E8013F238;
extern E8013F238 D_8011C120[];
/* Allocates model part i and fills it from the table row i. */
void f_AddActorModelPartFromTable(Actor *actor, s32 i)
{
    u8 **slot;
    u8 *e = f_AllocateActorModelPart();

    slot = (u8 **)((u8 *)actor + i * 4);
    if ((slot[0x30] = e) != NULL) {
        E8013F238 *tb = D_8011C120; s16 *t = tb[i].h;
        *(s16 *)(e + 6) = t[0];
        *(s16 *)(slot[0x30] + 0) = t[1];
        *(s16 *)(slot[0x30] + 2) = t[2];
        do {
            *(s16 *)(slot[0x30] + 4) = t[3];
        } while (0);
        *(s16 *)(slot[0x30] + 8) = 0;
        *(s16 *)(slot[0x30] + 0xA) = 0;
        *(s16 *)(slot[0x30] + 0xC) = 0;
        *(s16 *)(slot[0x30] + 0x38) = 0x1000;
        *(s16 *)(slot[0x30] + 0x3A) = 0;
        i++;
        *(s16 *)(slot[0x30] + 0x3C) = 0x1000;
        f_SetActorPartModel(slot[0x30], 0x16, i);
        actor->partCount = i;
        actor->partFrame = i;
        f_PlaySoundEffect(0x91, 0, 0);
    } else {
        actor->state = 3;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *part[8];
} A4608;
extern s16 g_FreeModelPartCount;
extern s32 *D_800E7E74;
u8 *f_AllocateTemplateEffectSlot();
static inline u8 *f4608_part(Actor *actor, s32 k)
{
    return ((A4608 *)actor)->part[k];
}
/* Updates the four parts that turn up one by one on Tomba while flag 2 of his +0x177 is set, and burst one by
 * one when it is cleared. */
void f_UpdateFreezingTombaIceActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (g_ScriptedInteractionMode != 0 || !(tomba->unk177 & 2) || (tomba->appearanceFlags & 0x400)) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        a[0xB] = 0;
        a[0xD] = 0;
        f_AddActorModelPartFromTable(a, 0);
        a[0x46] = 1;
        S16_AT(a, 0xBC) = 0x1000;
        S16_AT(a, 0xBA) = 0x1000;
        S16_AT(a, 0xB8) = 0x1000;
        S16_AT(a, 0x42) = 0;
        break;
    case 1: /* each part grows, then the next one comes */
        switch (a[5]) {
        case 0:
            p = f4608_part(a, a[0x46] - 1);
            S16_AT(p, 0x3A) += 0x800;
            p = f4608_part(a, a[0x46] - 1);
            if (U16_AT(p, 0x3A) >= 0x1000) {
                S16_AT(p, 0x3A) = 0x1000;
            }
            S16_AT(a, 0x42)++;
            if (S16_AT(a, 0x42) >= a[0x46] * 2) {
                S16_AT(f4608_part(a, a[0x46] - 1), 0x3A) = 0x1000;
                f_AddActorModelPartFromTable(a, a[0x46]);
                a[0x46]++;
                if (a[0x46] >= 4) {
                    a[5]++;
                }
            }
            break;
        case 1:
            p = f4608_part(a, a[0x46] - 1);
            S16_AT(p, 0x3A) += 0x800;
            p = f4608_part(a, a[0x46] - 1);
            if (U16_AT(p, 0x3A) >= 0x1000) {
                S16_AT(p, 0x3A) = 0x1000;
                a[5]++;
            }
            break;
        case 2:
            break;
        }
        if (g_ScriptedInteractionMode != 0 || !(tomba->unk177 & 2) || (tomba->appearanceFlags & 0x400)) {
            a[4] = 2;
            a[5] = 0;
        }
        goto tail;
    case 2: /* burst the last one, wait 3 frames, and so on */
        switch (a[5]) {
        case 0:
            f_PlaySoundEffect(0x2D, 0xB, -0x32);
            k = a[0x46] - 1;
            n = f_CountEffectTemplates(S32_AT(f4608_part(a, k), 0x40));
            for (i = 0; i < 6; i++) {
                if (i >= n) {
                    break;
                }
                q = f_AllocateTemplateEffectSlot();
                if (q != 0) {
                    q[1] = 1;
                    S16_AT(q, 0xC) = 0x800;
                    q[2] = i;
                    S16_AT(q, 0x1E) = U16_AT(f4608_part(a, k), 0x2C);
                    S16_AT(q, 0x22) = U16_AT(f4608_part(a, k), 0x30);
                    S16_AT(q, 0x26) = U16_AT(f4608_part(a, k), 0x34);
                    f_InitializeEffectSlotFromTemplateIndex(q, S32_AT(f4608_part(a, k), 0x40), i);
                }
            }
            g_FreeModelPartCount++;
            *--D_800E7E74 = (s32)((A4608 *)a)->part[k];
            a[9]--;
            a[0x46]--;
            if (a[0x46] == 0) {
                a[4] = 3;
            } else {
                S16_AT(a, 0x40) = 3;
                a[5]++;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                a[5]--;
            }
            break;
        }
    tail:
        do {
            S16_AT(a, 0x2E) = tomba->x;
            S16_AT(a, 0x32) = tomba->y;
            S16_AT(a, 0x36) = tomba->z;
        } while (0);
        S16_AT(a, 0x54) = tomba->rotX;
        S16_AT(a, 0x56) = tomba->rotY;
        S16_AT(a, 0x58) = tomba->rotZ;
        f_UpdateActorScaledModelTransforms(a);
        a[1] = tomba->active;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define M(a) (*(u8 **)((a) + 0xC0))
void f_UpdateTiltingBarrelPlatformActor(Actor *actor)
{
    s32 d = 0;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 1) != 0) {
            break;
        }
        actor->radius = 0x2E9;
        actor->width = 0x5D2;
        actor->flags = 1;
        actor->heightOffset = 0;
        actor->height = 0x96;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->unk60 = 0;
        actor->unk96 = 0;
        actor->unkBF = 0;
        actor->animation = 0;
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        if (actor->speed != 0) {
            d = actor->speed >> 8;
            if (actor->speed < -0x20) {
                actor->speed += 0x20;
            } else if (actor->speed > 0x20) {
                actor->speed -= 0x20;
            } else {
                actor->speed = 0;
            }
        }
        if (actor->onGround != 0) {
            d += actor->unk60 * 48 / actor->radius;
            d >>= 2;
        }
        if (d != 0) {
            S16_AT(M((u8 *)actor), 0xC) += d;
            if (d > 0) {
                if (S16_AT(M((u8 *)actor), 0xC) >= 0x200) {
                    S16_AT(M((u8 *)actor), 0xC) = 0x1FF;
                }
                if (actor->animation != 1) {
                    actor->unkBF = 0;
                    actor->animation = 1;
                }
            } else {
                if (S16_AT(M((u8 *)actor), 0xC) < -0x1FF) {
                    S16_AT(M((u8 *)actor), 0xC) = -0x1FF;
                }
                if (actor->animation != 0xFF) {
                    actor->unkBF = 0;
                    actor->animation = 0xFF;
                }
            }
            if (actor->unkBF == 0) {
                actor->unkBF = 1;
            }
        } else {
            actor->unkBF = 0;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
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

typedef struct { u16 a, b, c, d; } Box4;
extern Box4 D_8011C158[];
void f_UpdateLedgeActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->radius = D_8011C158[actor->subtype].a;
        actor->width = D_8011C158[actor->subtype].b;
        actor->heightOffset = D_8011C158[actor->subtype].c;
        actor->height = D_8011C158[actor->subtype].d;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->hitAngle = 0;
        actor->unk7C = 0;
        actor->unk7E = 0;
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s16 D_80123EF8[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using a fixed vertex
 * map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_80123EF8;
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

extern u8 *D_8011D128[];
extern u8 *D_8011DEBC[];
extern u8 *D_8011F9C0[];
extern u8 *D_80122A04[];
extern u8 *D_80123DA0[];
extern u8 *D_80123EE0[];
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011D128[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 8) {
            EP_FRAME((u8 *)actor) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011DEBC[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 7) {
            EP_FRAME((u8 *)actor) = 0;
            actor->subStep = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011F9C0[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011F9C0[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 14) {
            EP_FRAME((u8 *)actor) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80123EE0[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80122A04[EP_FRAME((u8 *)actor)]);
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80123DA0[EP_FRAME((u8 *)actor)]);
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
extern u8 D_80124264[];
extern void *g_EvilPigIntroScriptsByArea[];
extern void *g_FirstEvilPigCaptureScriptsByArea[];
extern void *g_RepeatEvilPigCaptureScriptsByArea[];
/* Runs the area-indexed capture dialogue/animation scripts before a robe reward. Its final branch differs
 * depending on whether any of the first five Evil Pigs had already been defeated. */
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
        f_InitializeActorScript(actor, 0, D_80124264);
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
            f_InitializeActorScript(actor, 0, g_RepeatEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
        } else {
            f_InitializeActorScript(actor, 0, g_FirstEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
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
/* Positions the reward actor relative to the shared capture transform and runs the area-indexed script used
 * when all five ordinary Evil Pig robes have been collected. */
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
extern u8 D_80123EB8[];
extern u8 D_80017FC0[];
extern u8 g_GameplayPhase;
typedef struct { u8 pad[0x5E6]; u16 f5E6; } GameState5E6;
#define G ((u8 *)&g_GameState)
/* Initializes and presents the area-indexed robe reward, grants item 0x12..0x16 with its native message,
 * records the corresponding EvilPigsDefeated bit, runs capture scripts, and warps out while marking the
 * matching area purified. */
void f_UpdateEvilPigRobeRewardActor(u8 *a)
{
    s32 one = 1;
    u8 v;
    u8 *g;
    u8 *q;
    s32 k;

    switch (a[4]) {
    case 0: /* build the robe of this arena */
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_80123EB8) == 0) {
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

/* Approaches the target Evil Pig in vertical and horizontal axes at a bounded rate and returns true when the
 * capture actor is within 0x40 units. */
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
/* Updates capture-actor deformation, facing, hover motion, and sound/state handoff while the shared capture
 * presentation flag is active. */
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
/* Moves the capture actor into the Evil Pig, drives the linked Pig and model-part states through capture,
 * starts the defeat presentation when the remaining-hit counter reaches zero, and resets for another attempt
 * otherwise. */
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
extern u8 D_801243F0[];
extern u8 D_80117FA4[];
void f_UpdateEvilPigRobeRewardActor();
/* Completes an Evil Pig capture: runs dissolve effects, updates the area-indexed defeat event selector,
 * applies special Flame/Earth progress, restores Tomba at the area spawn, then creates the robe reward actor
 * or enters the Last Pig ending branch.\n\nEvent ownership atlas: completes 0x13 Capture Evil Flame Pig!,
 * 0x1B Capture Evil Ice Pig!, 0x22 Capture Evil Ghost Pig!, 0x29 Capture Evil Earth Pig!, 0x30 Capture Evil
 * Water Pig!, 0x37 Capture the Last Evil Pig!. */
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
                f_InitializeActorScript(a, 0, D_801243F0);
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

/* Tests whether the capture actor lies within the battle camera's distance and forward-view cone, queues it
 * for class-4 rendering when visible, and returns the result. */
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
static inline void f6520_circle(Actor *actor)
{
    actor->x = 0x238C;
    actor->z = 0x2F00;
    actor->scriptArg2 = (actor->scriptArg2 + 0x10) & 0xFFF;
    actor->unk62 = (actor->unk62 + 8) & 0xFFF;
}
/* Main capture-controller lifecycle. Initializes the capture model and camera focus, tracks its hover/facing
 * state, dispatches approach and defeat phases, renders when visible, and publishes its position for the
 * shared battle presentation. */
void f_UpdateEvilPigCaptureControllerActor(u8 *a)
{
    switch (a[4]) {
    case 0: /* the bag; above the arena until the introduction asks for it */
        switch (a[5]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 3) != 0) {
                break;
            }
            S16_AT(a, 0x80) = 0x190;
            S16_AT(a, 0x82) = 0x320;
            S16_AT(a, 0x84) = 0x64;
            S16_AT(a, 0x86) = 0xC8;
            S16_AT(a, 0x62) = 0x400;
            S16_AT(a, 0x78) = 0x2BC;
            a[0] = 1;
            a[0x29] = 0;
            S16_AT(a, 0x60) = 0;
            S16_AT(a, 0x64) = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x76) = 0;
            S16_AT(a, 0x7A) = 0x238C;
            S16_AT(a, 0x7C) = -0x1E78;
            S16_AT(a, 0x7E) = 0x2F00;
            S16_AT(a, 0x40) = 0;
            S16_AT(a, 0x56) = S16_AT(a, 0x62);
            S16_AT(a, 0x32) = -0x1E78;
            S16_AT(a, 0x2E) = 0x238C;
            S16_AT(a, 0x36) = 0x2F00;
            D_1F800248 = a;
            if (D_800BFA1A & 2) {
                a[4]++;
            } else {
                a[5]++;
                S16_AT(a, 0x32) -= 0x7D0;
            }
            f_SetCameraFocusPosition(a + 0x2C);
            break;
        case 1:
            break;
        case 2: /* coming down, with the camera on it */
            S16_AT(a, 0x32) += 0x10;
            if (S16_AT(a, 0x7C) < S16_AT(a, 0x32)) {
                S16_AT(a, 0x32) = S16_AT(a, 0x7C);
                f_RestorePreviousCameraMode();
                a[5]++;
            } else {
                f_SetCameraFocusPosition(a + 0x2C);
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 3: /* floating until the introduction ends */
            if (g_ScriptedInteractionMode == 0) {
                a[4] = 1;
                a[5] = 0;
            }
            S16_AT(a, 0x32) = U16_AT(a, 0x7C) + (rsin(S16_AT(a, 0x60)) >> 4);
            S16_AT(a, 0x60) = (U16_AT(a, 0x60) + 0x40) & 0xFFF;
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        }
        break;
    case 1: /* fighting; it circles round the arena */
        switch (a[5]) {
        case 0: /* idle: turn to the side, or to Tomba when he holds the Pig (then sub-state 1) */
            f6520_circle(a);
            f_UpdateEvilPigCaptureDeformation(a);
            if (D_1F800246_u8 == 0) {
                S16_AT(a, 0x56) = S16_AT(a, 0x62);
            } else {
                a[7] = 1;
                a[5]++;
                S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)(f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) - 0x400), S16_AT(a, 0x56), 0x80);
            }
            S16_AT(S32_AT(a, 0xC0), 8) += 0x40;
            S16_AT(S32_AT(a, 0xC0), 8) &= 0xFFF;
            S16_AT(a, 0x32) = U16_AT(a, 0x7C) + (rsin(S16_AT(a, 0x60)) >> 4);
            S16_AT(a, 0x60) = (U16_AT(a, 0x60) + 0x40) & 0xFFF;
            {
                s16 d = g_Tomba_yInt - S16_AT(a, 0x7C);
                if ((u16)(d + 0x20) > 0x40) {
                    s16 m = __builtin_abs(d);
                    s16 n;
                    if (m > 0x200) {
                        m = 0x200;
                    }
                    if (d < 0) n = -m; else n = m;
                    S16_AT(a, 0x7C) += n >> 4;
                } else {
                    S16_AT(a, 0x7C) = g_Tomba_yInt;
                }
            }
            break;
        case 1: /* open, waiting for the throw */
            if (D_800BF841 == 0) {
                f6520_circle(a);
            }
            f_UpdateEvilPigCaptureActorPresentation(a);
            break;
        case 2: /* swallowing */
            f_UpdateEvilPigCaptureApproachSequence(a);
            break;
        case 3: /* the last time */
            f_UpdateEvilPigDefeatAndRewardSequence(a);
            break;
        }
        if (a[1] == 0 && f_TestEvilPigCaptureActorVisible(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        /* Tell the others where it is. */
        D_1F800240 = S16_AT(a, 0x2E);
        D_1F800242 = S16_AT(a, 0x32);
        D_1F800244 = S16_AT(a, 0x36);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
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

extern s16 D_80124448[];
extern s16 D_800E8046;
/* Lowers the actor 0x10 a frame with an effect under it. Returns 1 near the floor. */
s32 f_LowerActorToBattleFloor(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80124448[g_GameState.area - 10], p + 0x2C, -0x32);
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

void f_InitializeEvilPigBattleProjectile(Actor *actor) {
    s16 *p = (s16 *)((u8 *)&actor->unk60);
    s32 v;
    s32 w;
    if (f_InitializeSinglePartActorModel(actor, 0xC, 7) != 0) return;
    actor->onGround = 0;
    actor->contactSide = 0;
    actor->hitAngle = 0;
    actor->behaviour = 4;
    actor->timer = 0;
    actor->unkBF = 0;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk50 = 0;
    p[6] = 0;
    if (actor->subtype == 0) {
        if (f_ResolveActorAreaPlanePosition(actor) == 0) {
            actor->state = 3;
        } else {
            actor->flags = 1;
            actor->state = 1;
            f_ApplyAreaPlaneDirectionToActor(actor);
            actor->rotY = g_GroundYaw;
            actor->unk60 = g_GroundYaw;
            p[2] = 0x12C;
            p[1] = 0;
            actor->heightOffset = 0x8D;
            actor->radius = 0x8D;
            actor->width = 0x11A;
            actor->height = 0x11A;
            p[7] = actor->heightOffset;
        }
    } else {
        actor->radius = 0x15E;
        actor->state = 1;
        actor->heightOffset = 0x15E;
        actor->width = 0x2BC;
        v = actor->heightOffset;
        actor->height = 0x2BC;
        actor->rotY = 0x400;
        w = v * 29;
        actor->scaleZ = w;
        actor->scaleY = w;
        actor->scaleX = w;
        f_UpdateActorScaledOffsetModelTransforms(actor);
        p[8] = 0;
    }
    p[3] = actor->x;
    p[4] = actor->y;
    p[5] = actor->z;
}

typedef struct { s16 x, y, z; } SV3b;
extern s16 g_GroundFlags;
u8 f_UpdateEvilPigBattleProjectileState1_0(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk60;
    s32 k;
    s32 n;
    s16 ang;
    SV3b v;

    if (actor->onGround == 0) {
        actor->onGround = f_ProbeActorTerrainAtOffset(actor, 0, (s16)(actor->height - actor->heightOffset), actor->unk60);
        if (actor->onGround != 0) {
            u16 c0, c1;
            s32 c2;
            f_ApplyTerrainProfileOrientationToActor(actor);
            c0 = g_GroundYaw;
            c1 = g_GroundPitch;
            c2 = g_GroundFlags;
            actor->unk60 = c0;
            U16_AT(q, 2) = c1;
            if (c2 & 0x8000) {
                S16_AT(q, 4) = 0;
            }
        }
        if (*(volatile u8 *)((u8 *)&actor->onGround) == 0) {
            actor->unk50 += 0x30;
            if (actor->unk50 > 0x300) {
                actor->unk50 = 0x300;
            }
            goto end;
        }
    }
    k = rsin(S16_AT(q, 2)) >> 7;
    if (__builtin_abs(k) > 0x10) {
        if (k >= 0) {
            k = 0x10;
        } else {
            k = -0x10;
        }
    }
    if (k == 0) {
        if (actor->mirrored == 0) {
            k = 4;
        } else {
            k = -4;
        }
    }
    if (actor->mirrored == 0) {
        n = actor->speed + k;
        if (n < 0x200) {
            actor->speed = actor->speed + 4;
        } else {
            actor->speed = n;
            if ((s16)n > 0x300) {
                actor->speed = 0x300;
            }
        }
    } else {
        n = actor->speed + k;
        if (n >= -0x1FF) {
            actor->speed = actor->speed - 4;
        } else {
            actor->speed = n;
            if ((s16)n < -0x300) {
                actor->speed = -0x300;
            }
        }
    }
    actor->unk50 = 0x200;
    if ((g_FrameCounter & 3) == 0) {
        v.x = actor->x;
        v.y = actor->y + actor->heightOffset;
        v.z = actor->z;
        ang = S16_AT(q, 0);
        {
            s32 px = (rcos(ang) * actor->radius) >> 14;
            s32 pz = (-rsin(ang) * actor->radius) >> 14;
            v.x += px;
            v.z += pz;
        }
        f_SpawnTransientEffectAtShortPosition(0xC00, &v, -0x50);
    }
end:
    return actor->onGround;
}

extern s16 g_Tomba_health;
/* Lifecycle for the shared Evil Pig attack projectile spawned by the projectile attack; initializes its model
 * and motion, resolves terrain contact, renders it, and retires it on completion. */
void f_UpdateEvilPigBattleProjectile(u8 *a)
{
    u8 *q = a + 0x60;
    s32 k;
    s32 k2;
    s16 ang;
    s32 m, n;
    u8 *r;
    u8 *p;
    Fix v[3];

    switch (a[4]) {
    case 0:
        f_InitializeEvilPigBattleProjectile(a);
        break;
    case 1: /* a[3] = 0: the real one; anything else only for show */
        if (a[3] == 0) {
        if (g_UsingItem != 0 || g_Tomba_health == 0) {
            goto done;
        }
        switch (a[5]) {
        case 2:
            if (--S16_AT(a, 0x40) == 0) {
                a[0] = 1;
                a[5] = 0;
                if (a[0x46] != 0) {
                    if (a[0xBE] == 0) {
                        S16_AT(a, 0x44) += 0x80;
                    } else {
                        S16_AT(a, 0x44) -= 0x80;
                    }
                }
            }
        case 0: /* growing while it rolls; it turns by the distance it covers */
            if (S16_AT(q, 0xE) < 0x15E) {
                S16_AT(q, 0xE) += 2;
            }
            if (S16_AT(a, 0x84) < 0x118) {
                S16_AT(a, 0x80) = S16_AT(a, 0x84) += 2;
            }
            if (S16_AT(a, 0x80) < 0xC8) {
                S16_AT(a, 0x80) += 1;
            }
            S16_AT(a, 0x82) = U16_AT(a, 0x80) << 1;
            S16_AT(a, 0x86) = U16_AT(a, 0x84) << 1;
            S16_AT(a, 0xB8) = S16_AT(a, 0xBA) = S16_AT(a, 0xBC) = S16_AT(q, 0xE) * 29;
            U16_AT(q, 6) = U16_AT(a, 0x2E);
            U16_AT(q, 8) = U16_AT(a, 0x32);
            U16_AT(q, 0xA) = U16_AT(a, 0x36);
            r = a + 0x60;
            if (a[0x5F] == 0) {
                ang = S16_AT(a, 0x60);
                m = rcos(ang) * S16_AT(a, 0x44);
                n = -rsin(ang) * S16_AT(a, 0x44);
                S32_AT(a, 0x2C) += m;
                S32_AT(a, 0x34) += n;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 12;
            p = r;
            if (a[0x5F] == 0) {
                s16 w;
                if (S16_AT(a, 0x44) >= 0) {
                    w = U16_AT(a, 0x80);
                } else {
                    w = -U16_AT(a, 0x80);
                }
                if (f_ResolveActorRadialTerrainContact(a, w, 0, S16_AT(p, 0)) != 0) {
                    a[0x5F] = a[0xBE] | 4;
                }
            }
            f_UpdateEvilPigBattleProjectileState1_0(a);
            if (f_ResolveActorAreaPlanePosition(a) < 0) {
                S16_AT(q, 4) = 0;
            }
            S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(q, 0), S16_AT(a, 0x56), 0x20);
            k = ((u16)f_IntegerSquareRootRounded((S16_AT(q, 6) - S16_AT(a, 0x2E)) * (S16_AT(q, 6) - S16_AT(a, 0x2E)) +
                                    (S16_AT(q, 8) - S16_AT(a, 0x32)) * (S16_AT(q, 8) - S16_AT(a, 0x32)) +
                                    (S16_AT(q, 0xA) - S16_AT(a, 0x36)) * (S16_AT(q, 0xA) - S16_AT(a, 0x36))) << 10) / S16_AT(a, 0x84);
            if (a[0xBE] != 0) {
                S16_AT(a, 0x58) -= k;
            } else {
                S16_AT(a, 0x58) += k;
            }
            if (k != 0) {
                S16_AT(q, 0xC) += k;
                if (S16_AT(q, 0xC) > 0xC00) {
                    f_PlaySoundEffect(0x8E, 0, 0);
                    S16_AT(q, 0xC) = 0;
                }
            }
            if ((a[0x5F] & 4) || S16_AT(q, 4) == 0) {
                a[0] = 2;
                a[4] = 2;
                a[6] = 0;
            } else {
                S16_AT(q, 4)--;
            }
            break;
        case 1:
            S16_AT(a, 0x40) = 0x14;
            a[5]++;
            if (a[0x2B] != 0) {
                S16_AT(a, 0x44) = 0;
            }
            a[0x46] = a[0x2B];
            goto done;
        }
    done:
        a[0x29] = 0;
        a[0x5F] = 0;
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
            break;
        }
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
            k2 = ((u16)f_IntegerSquareRootRounded((S16_AT(q, 6) - S16_AT(a, 0x2E)) * (S16_AT(q, 6) - S16_AT(a, 0x2E)) +
                                    (S16_AT(q, 8) - S16_AT(a, 0x32)) * (S16_AT(q, 8) - S16_AT(a, 0x32)) +
                                    (S16_AT(q, 0xA) - S16_AT(a, 0x36)) * (S16_AT(q, 0xA) - S16_AT(a, 0x36))) << 10) / S16_AT(a, 0x84);
            S16_AT(a, 0x58) -= k2;
            if (k2 != 0) {
                S16_AT(q, 0xC) += k2;
                S16_AT(q, 0x10) += k2;
                if (S16_AT(q, 0xC) > 0xC00) {
                    f_PlaySoundEffect(0x8E, 0, 0);
                    S16_AT(q, 0xC) = 0;
                }
                if (S16_AT(q, 0x10) > 0x400) {
                    S16_AT(q, 0x10) = 0;
                    v[0].hi = U16_AT(a, 0x2E);
                    v[1].hi = U16_AT(a, 0x32) + U16_AT(a, 0x84);
                    v[2].hi = U16_AT(a, 0x36);
                    f_SpawnTransientEffectAtFixedPosition(0xC00, v, -0x50);
                }
                S16_AT(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, S16_AT(q, 6), S16_AT(q, 0xA));
            }
            U16_AT(q, 6) = U16_AT(a, 0x2E);
            U16_AT(q, 8) = U16_AT(a, 0x32);
            U16_AT(q, 0xA) = U16_AT(a, 0x36);
        break;
    case 2: /* it broke or left */
        switch (a[6]) {
        case 0:
            f_SpawnTransientEffectAtFixedPosition(0xC01, a + 0x2C, -0x50);
            f_SpawnTransientEffectAtFixedPosition(0xC06, a + 0x2C, -0x50);
            f_PlaySoundEffect(0x8D, 0, 0);
            a[6]++;
            break;
        case 1:
        case 2:
            a[6]++;
            break;
        case 3:
            a[4] = 3;
            break;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 3: /* the attack is over */
        if (a[3] == 0) {
            D_1F80025A--;
        }
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z; } SVecS;
extern SVecS g_ScratchVectorA_SVecS;
extern SVecS g_ScratchVectorB_SVecS;
void f_UpdateEvilPigBattleProjectile(u8 *a);
/* Allocates the shared Evil Pig projectile, selects its mode and direction, seeds its position from the Pig
 * model or actor origin, and returns the new actor. */
u8 *f_SpawnEvilPigBattleProjectile(Actor *actor, s32 kind, s32 dir)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVecS *v;
    SVecS *w;

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = f_UpdateEvilPigBattleProjectile;
    p[2] = 0x4F;
    p[3] = kind;
    if ((kind & 0xFF) == 0) {
        v = &g_ScratchVectorA_SVecS;
        w = &g_ScratchVectorB_SVecS;
        g_ScratchVectorA_SVecS.x = -0x1F4;
        v->y = 0;
        v->z = 0;
        ApplyMatrixSV(actor->parts[9] + 0x18, v, w);
        *(u16 *)(p + 0x2E) = *(u16 *)(actor->parts[9] + 0x2C) + g_ScratchVectorB_SVecS.x;
        *(u16 *)(p + 0x32) = *(u16 *)(actor->parts[9] + 0x30) + w->y;
        *(u16 *)(p + 0x36) = *(u16 *)(actor->parts[9] + 0x34) + w->z;
        if (dir != 0) {
            *(s16 *)(p + 0x44) = -0x100;
            p[0xBE] = 1;
        } else {
            *(s16 *)(p + 0x44) = 0x100;
            p[0xBE] = 0;
        }
        D_1F80025A++;
    } else {
        *(u16 *)(p + 0x2E) = actor->x;
        *(u16 *)(p + 0x32) = actor->y;
        *(u16 *)(p + 0x36) = actor->z;
    }
    p[0x2A] = actor->zone;
    return p;
}

extern s32 D_8012460C[];
void f_SetIceProjectileModelByHits(Actor *actor)
{
    f_SetActorPartModel(actor->parts[0], 0xC, D_8012460C[actor->behaviour - 1]);
    f_PlaySoundEffect(0x8D, 0, 0);
}

u8 f_TestBattleProjectileWall(Actor *actor)
{
    s16 *p = (s16 *)((u8 *)&actor->unk60);
    s16 v;
    if (actor->contactSide == 0) {
        if (actor->speed >= 0) {
            v = actor->radius;
        } else {
            v = -actor->radius;
        }
        if (f_ResolveActorRadialTerrainContact(actor, v, 0, *p) != 0) {
            actor->contactSide = actor->mirrored | 4;
        }
    }
    return actor->contactSide;
}

void f_MoveBattleProjectile(void *arg0) {
    s16 temp_s0;
    s32 temp_lo;
    s32 temp_s2;

    if (U8_AT(arg0, 0x5F) == 0) {
        temp_s0 = S16_AT(arg0, 0x60);
        temp_s2 = rcos(temp_s0) * S16_AT(arg0, 0x44);
        temp_lo = -rsin(temp_s0) * S16_AT(arg0, 0x44);
        S32_AT(arg0, 0x2C) = (s32) (S32_AT(arg0, 0x2C) + temp_s2);
        S32_AT(arg0, 0x34) = (s32) (S32_AT(arg0, 0x34) + temp_lo);
    }
    S32_AT(arg0, 0x30) = (s32) (S32_AT(arg0, 0x30) + (S16_AT(arg0, 0x50) << 0xC));
}

extern Range D_80124C94[];
extern Range D_80124CAC[];
extern Range D_80124CD0[];
extern Range D_80124D08[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80124C94;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_80124CAC;
        n = 0x1B;
        base = 0x300;
        break;
    case 2:
        t = D_80124CD0;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_80124D08;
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
extern M2C_UNK D_801246AC;
void f_LoadAreaAudioResourcesA0B(void) {
    f_OpenSequencedMusicSlot(0xA, &D_801246AC, 0x10, g_ResidentMusicVabId);
}

/* f_ProbeProjectileGround, inlined */
static inline u8 inl_801180E8(Actor *actor)
{
    s16 ang;
    if (actor->onGround == 0) {
        if (actor->mirrored == 0) {
            ang = actor->unk60;
        } else {
            ang = actor->unk60 + 0x800;
        }
        actor->onGround = f_ProbeActorTerrainAtOffset(actor, 0, 0, ang);
        if (actor->onGround != 0) {
            if (g_GroundFlags & 0x8000) {
                actor->timer = 0;
            }
            actor->onGround &= 1;
            if (actor->onGround != 0) {
                f_ApplyTerrainProfileOrientationToActor(actor);
                actor->unk60 = g_GroundYaw;
            }
        }
    }
    return actor->onGround;
}
/* f_TestProjectileWall, inlined */
static inline s32 inl_801181AC(Actor *actor)
{
    s16 h = -0x1E;
    s16 ang;
    s16 d = 0x3C;
    if (actor->mirrored == 0) {
        ang = actor->unk60;
    } else {
        ang = actor->unk60 + 0x800;
    }
    if (f_ResolveActorRadialTerrainContact(actor, d, h, ang) == 0 && f_ResolveActorRadialTerrainContact(actor, d, (s16)(0x64 - h), ang) == 0) {
        return 0;
    }
    actor->contactSide = 1;
    return 1;
}
/* Lifecycle for the Last Pig-specific projectile, including terrain-aware movement, presentation, and
 * cleanup. */
void f_UpdateLastEvilPigBattleProjectile(u8 *a)
{
    s16 v;
    s32 w;
    s16 t;
    u8 *o;
    u16 b;

    switch (a[4]) {
    case 0: /* small at first; the effect that draws it is another actor */
        a[0xB] = 0xFF;
        *(u16 *)(a + 0xB8) = 0x200;
        *(s16 *)(a + 0x80) = 0xF;
        *(s16 *)(a + 0x82) = 0x1E;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x5E] = 0;
        a[0] = 1;
        *(s16 *)(a + 0x64) = 0;
        *(s16 *)(a + 0x66) = 0;
        *(s16 *)(a + 0x40) = 0x140;
        v = (u32)(*(u16 *)(a + 0xB8) * 5) >> 5;
        *(s16 *)(a + 0x86) = v;
        *(s16 *)(a + 0x84) = v;
        f_ResolveActorAreaPlanePositionAndDirection(a);
        *(u16 *)(a + 0x4A) = 0;
        o = f_SpawnTransientEffect(0xC02, 0);
        if (o != NULL) {
            *(u8 **)(o + 0x10) = a;
            *(u8 **)(a + 0x10) = o;
            a[4] = 1;
        } else {
            *(u8 **)(a + 0x10) = NULL;
            a[4] = 3;
        }
        break;
    case 1: /* the battle is over (D_1F800259): the end */
        if (D_1F800259 != 0) {
            a[0] = 2;
            a[4] = 2;
        } else if (g_UsingItem == 0) {
            /* 0 falling, 1 rolling on the ground */
            switch (a[5]) {
            case 0:
                w = *(s16 *)(a + 0x44);
                if (w < 0) {
                    w = -w;
                }
                w += 0x80;
                if ((s16)w >= 0x301) {
                    t = 0x300;
                } else {
                    t = w;
                }
                /* the side it was thrown to */
                if (a[0xBE] == 0) {
                    *(s16 *)(a + 0x44) = t;
                } else {
                    *(s16 *)(a + 0x44) = -t;
                }
                *(u16 *)(a + 0x4A) += 0x300;
                if (*(s16 *)(a + 0x4A) >= 0x2001) {
                    *(u16 *)(a + 0x4A) = 0x2000;
                }
                *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
                inl_801181AC(a);
                if ((a[0x5F] | a[0x5E]) == 0) {
                    f_AdvanceActorAlongVelocity(a, 1);
                }
                if (f_ResolveActorAreaPlanePositionAndDirection(a) < 0) {
                    *(s16 *)(a + 0x40) = 0;
                }
                /* on the ground */
                if (inl_801180E8(a) != 0) {
                    *(u16 *)(a + 0x4A) = 0;
                    a[5]++;
                }
                break;
            case 1: /* faster and faster */
                w = *(s16 *)(a + 0x44);
                if (w < 0) {
                    w = -w;
                }
                w += 0x200;
                if ((s16)w >= 0x1C01) {
                    t = 0x1C00;
                } else {
                    t = w;
                }
                if (a[0xBE] == 0) {
                    *(s16 *)(a + 0x44) = t;
                } else {
                    *(s16 *)(a + 0x44) = -t;
                }
                inl_801181AC(a);
                if ((a[0x5F] | a[0x5E]) == 0) {
                    f_AdvanceActorAlongVelocity(a, 0);
                }
                if (f_ResolveActorAreaPlanePositionAndDirection(a) < 0) {
                    *(s16 *)(a + 0x40) = 0;
                }
                *(u16 *)(a + 0x32) += 0xA;
                /* follow the ground down */
                if (inl_801180E8(a) == 0) {
                    *(u16 *)(a + 0x32) += 0x14;
                }
                break;
            }
            /* its time is over */
            if (*(s16 *)(a + 0x40) == 0) {
                a[0] = 2;
                a[4] = 2;
            } else {
                /* a sound every 32 frames while it grows */
                if (!(--*(s16 *)(a + 0x40) & 0x1F)) {
                    f_PlaySoundEffect(0x8C, 0, 0);
                }
                *(u16 *)(a + 0xB8) += 0x20;
                if (*(u16 *)(a + 0xB8) >= 0x1401) {
                    *(u16 *)(a + 0xB8) = 0x1400;
                }
            }
            b = *(u16 *)(a + 0xB8);
            /* its size for the contacts */
            do {
                w = (b * 0xF) >> 9;
                *(s16 *)(a + 0x80) = w;
                *(s16 *)(a + 0x82) = w * 2;
            } while (0);
            w = (u32)(b * 5) >> 5;
            *(s16 *)(a + 0x86) = w;
            *(s16 *)(a + 0x84) = w;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 2: /* end the effect first */
        o = *(u8 **)(a + 0x10);
        if (o != NULL) {
            o[4] = 2;
            *(u8 **)(a + 0x10) = NULL;
            break;
        }
    case 3: /* one less in the battle */
        D_1F80025A--;
        f_DestroyActor(a);
        break;
    }
}

extern SVec g_ScratchVectorB;
void f_UpdateLastEvilPigBattleProjectile(u8 *a);
/* Allocates the Last Pig-specific projectile at model part 1, copies the owning Pig's area-plane state, and
 * returns the new actor. */
u8 *f_SpawnLastEvilPigBattleProjectile(Actor *actor)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    *(void **)(p + 0x1C) = f_UpdateLastEvilPigBattleProjectile;
    p[2] = 0x55;
    w = &g_ScratchVectorB;
    p[3] = 0;
    g_ScratchVectorA.x = 0x12C;
    v->y = 0;
    v->z = 0;
    ApplyMatrixSV(actor->parts[1] + 0x18, v, w);
    *(u16 *)(p + 0x2E) = *(u16 *)(actor->parts[1] + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(actor->parts[1] + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(actor->parts[1] + 0x34) + w->z;
    p[0x2A] = actor->zone;
    p[0xBE] = actor->mirrored;
    D_1F80025A++;
    return p;
}

u8 f_ProbeProjectileGround(Actor *actor)
{
    s16 ang;
    if (actor->onGround == 0) {
        if (actor->mirrored == 0) {
            ang = actor->unk60;
        } else {
            ang = actor->unk60 + 0x800;
        }
        actor->onGround = f_ProbeActorTerrainAtOffset(actor, 0, 0, ang);
        if (actor->onGround != 0) {
            if (g_GroundFlags & 0x8000) {
                actor->timer = 0;
            }
            actor->onGround &= 1;
            if (actor->onGround != 0) {
                f_ApplyTerrainProfileOrientationToActor(actor);
                actor->unk60 = g_GroundYaw;
            }
        }
    }
    return actor->onGround;
}

s32 f_TestProjectileWall(Actor *actor)
{
    s16 h = -0x1E;
    s16 ang;
    s16 d = 0x3C;
    if (actor->mirrored == 0) {
        ang = actor->unk60;
    } else {
        ang = actor->unk60 + 0x800;
    }
    if (f_ResolveActorRadialTerrainContact(actor, d, h, ang) == 0 && f_ResolveActorRadialTerrainContact(actor, d, (s16)(0x64 - h), ang) == 0) {
        return 0;
    }
    actor->contactSide = 1;
    return 1;
}
