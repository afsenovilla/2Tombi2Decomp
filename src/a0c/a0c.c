/* BIN/A0C.BIN: the Ghost Evil Pig battle. An area overlay: its actors, its terrain and drawing rules, and its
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

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern s32 f_TestTombaSupportPointAgainstPartBounds();
extern s32 f_ClassifyTombaActorCylinderContact();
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
extern s32 f_CalculateYawFromPositionToPoint();
extern s32 f_StepActorYawTowardAngle();
extern s32 f_UpdateItemHandoverSequence();
extern u8 *f_AllocateActorModelPart();
extern u8 *f_AllocateActor();
extern void func_8011A564();
extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
extern void f_HandleLaunchedTownActorChild();
extern void f_SetEffectRenderTransform();
extern s32 f_InitializeSinglePartActorModel(Actor *, s32, s32);
extern s32 f_TestAndQueueActorForRender();
extern void func_8011D100();
extern s32 f_UpdateActorUnscaledModelTransforms();
extern s32 f_DestroyActor();
extern s32 rand();
extern void f_ProjectAndQueueFourVertexPrimitive();
extern void f_SetCameraFocusPosition();
extern void f_PlaySoundEffect();
extern s32 f_TestActorVisibilityWithXYZOffset();
extern s32 f_RunForestEntranceGhostGateCompletionScript();
extern s32 func_8013B738();
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern s32 rcos(s32);
extern s32 rsin(s32);
extern void f_ResetTombaControlState();
extern void SetTexWindow();
extern s32 f_SpawnMovementHintActor();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
extern void f_RunActorScriptInterpreter(Actor *);
extern s32 f_TestAndQueueActorForRender(u8 *);
extern void f_LoadActorScript(Actor *, u8 *);
extern void f_QueueClass2Or9ActorForRender(Actor *);
extern s32 f_StepActorYawTowardAngle(Actor *, s32, s32);
extern void f_AdvanceActorAnimationAndStoreCompletion(Actor *);
s32 f_LandTombaOnPartCylinder(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;
    s16 t;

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
    t = dz;
    if (tomba->interaction != 0 || tomba->health == 0 || (s16)r > actor->radius + tomba->radius - 0x14) {
        if (f_TestWrappedAngleSide(t, actor->rotY, 0) != 0) {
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
    D_1F800253 = 4;
    tomba->y = U16_AT(c, 0x30) + oy;
    if (tomba->velY < 0) {
        tomba->velY = 0;
    }
    return 3;
}

void f_LandTombaOnTiltedPlatform(Tomba *tomba, Actor *actor, u8 *c)
{
    volatile u16 off;
    s32 dz;
    s32 t, t2, r, lim;
    u32 s, cs;
    s16 as, ac;
    s16 v;

    if ((u16)(AS_U16(tomba->x) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    t = AS_U16(tomba->z) - U16_AT(c, 0x34);
    r = AS_U16(actor->radius);
    lim = actor->width;
    as = r + t;
    dz = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = AS_U16(tomba->y) - U16_AT(c, 0x30);
    ac = r + t2;
    if ((u16)ac > lim) {
        return;
    }
    s = (u32)(rcos(S16_AT(c, 0xC)) * actor->radius) >> 12;
    if (actor->subtype != 0) {
        cs = (u32)-(rsin(S16_AT(c, 0xC)) * actor->radius) >> 12;
    } else {
        cs = (u32)(rsin(S16_AT(c, 0xC)) * actor->radius) >> 12;
    }
    as = s;
    ac = cs;
    if ((s16)s < 0) {
        as = -s;
    }
    if ((s16)cs < 0) {
        ac = -cs;
    }
    if (ac == 0) {
        off = 0;
    } else {
        if ((s16)dz < 0) {
            v = -dz;
        } else {
            v = dz;
        }
        if (v > as) {
            return;
        }
        off = ((s16)dz * (s16)cs) / (s16)s;
    }
    {
        s32 ay = tomba->y;
        s32 cy = S16_AT(c, 0x30);
        u16 ucy = U16_AT(c, 0x30);
        if (ay - 0x20 < cy - (s16)off) {
            s32 k = (s16)off + 0x20;
            u16 uh = AS_U16(tomba->heightOffset);
            s32 k2;
            if (cy - k > ay + tomba->heightOffset) {
                return;
            }
            if (tomba->airState & 1) {
                return;
            }
            k2 = off + 0x20;
            tomba->y = ucy - k2 - uh;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->velX = 0;
            if (actor->subtype != 0) {
                actor->unk60 = dz;
                tomba->velZ = (rcos(S16_AT(c, 0xC)) >> 4);
            } else {
                actor->unk60 = -dz;
                tomba->velZ = (-rcos(S16_AT(c, 0xC)) >> 4);
            }
            tomba->velY = rsin(S16_AT(c, 0xC)) >> 4;
            tomba->targetYaw = U16_AT(c, 0xC);
            actor->onGround = 1;
        } else {
            s32 k = (s16)off - 0x20;
            u16 ug = AS_U16(tomba->height);
            u16 uh = AS_U16(tomba->heightOffset);
            s32 k2;
            if (cy - k < ay - (tomba->height - tomba->heightOffset)) {
                return;
            }
            D_1F800253 = 4;
            k2 = off - 0x20;
            tomba->y = ucy - k2 + (ug - uh);
            if (tomba->velY < 0) {
                tomba->velY = 0;
            }
        }
    }
}

extern u8 g_ActorLoopCount;
extern u8 D_80118C38[];
/* Contact of an actor or a weapon with a moving bar that is tilted by the angle c+0xC: puts it on the surface,
 * passes it the bar's speed and lets a weapon take the impact. */
void f_HandleAttackOnTiltedPlatform(Actor *actor, Actor *other, u8 *c)
{
    s16 dz;
    s32 vx, vy;
    s16 ay;
    s32 t;
    s32 flag;
    s32 dir;
    s32 sp;
    s32 v;
    s32 d;
    s32 g, lim;

    /* is it between the ends of the bar? */
    if ((u16)(AS_U16(actor->x) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = AS_U16(actor->z);
    v = U16_AT(c, 0x34);
    d -= v;
    g = AS_U16(other->radius);
    lim = other->width;
    t = g + d;
    dz = d;
    if (lim < (u16)t) {
        return;
    }
    d = AS_U16(actor->y);
    v = U16_AT(c, 0x30);
    d -= v;
    v = g + d;
    /* half of the bar, along and up */
    if (lim < (u16)v) {
        return;
    }
    flag = 0;
    vx = (u32)(rcos(S16_AT(c, 0xC)) * other->radius) >> 12;
    if (other->subtype != 0) {
        vy = (u32)(-(rsin(S16_AT(c, 0xC)) * other->radius)) >> 12;
    } else {
        vy = (u32)(rsin(S16_AT(c, 0xC)) * other->radius) >> 12;
    }
    t = vx;
    v = vy;
    if ((s16)t < 0) {
        t = -t;
    }
    if ((s16)v < 0) {
        v = -v;
    }
    /* the bar is level */
    if ((s16)v == 0) {
        s32 cy, py, r, e, w, f;

        py = AS_U16(actor->y);
        cy = U16_AT(c, 0x30);
        r = AS_U16(actor->heightOffset);
        w = AS_U16(actor->height);
        e = py - cy + 0x40;
        v = r + e;
        v = (u16)v;
        if (actor->height + 0x80 < v) {
            return;
        }
        /* 0x10 = a weapon; what counts as a hit depends on its kind */
        if (actor->contactSide == 0x10) {
            switch (actor->animation >> 1) {
            case 0:
            case 1:
                if ((s16)py > (s16)cy) {
                    e = w - r + 0x40;
                    actor->y = cy + e;
                    flag = 1;
                }
                break;
            case 2:
                if ((s16)py > (s16)cy - 0x40) {
                    e = w - r + 0x40;
                    actor->y = cy + e;
                    flag = 1;
                }
                break;
            case 3:
                e = w - r + 0x40;
                    actor->y = cy + e;
                flag = 1;
                break;
            }
        }
    } else {
        /* it is tilted: the height of the bar at this point */
        s16 t2 = dz;
        s32 q;
        s32 cy, r, e, w, f;

        if (dz < 0) {
            t2 = -dz;
        }
        if (t2 > (s16)t) {
            return;
        }
        q = (dz * (s16)vy) / (s16)vx;
        cy = U16_AT(c, 0x30);
        t = AS_U16(actor->y);
        r = AS_U16(actor->heightOffset);
        w = AS_U16(actor->height);
        e = t - (cy - q) + 0x40;
        v = r + e;
        v = (u16)v;
        if (actor->height + 0x80 < v) {
            return;
        }
        /* the same test with that height */
        if (actor->contactSide == 0x10) {
            switch (actor->animation >> 1) {
            case 0:
            case 1:
                if ((s16)t > (s16)cy - (s16)q) {
                    actor->y = cy - (q - 0x40) + (w - r);
                    flag = 1;
                }
                break;
            case 2:
                if ((s16)t > (s16)cy - (s16)q - 0x40) {
                    actor->y = cy - (q - 0x40) + (w - r);
                    flag = 1;
                }
                break;
            case 3:
                actor->y = cy - (q - 0x40) + (w - r);
                flag = 1;
                break;
            }
        }
    }
    v = (U16_AT(c, 0xC) >> 4) & 0xFF;
    dir = v;
    /* the side of the bar that was hit */
    if (dz < 0) {
        dir = (v + 0x80) & 0xFF;
    }
    /* the direction of the blow, from the kind of weapon */
    if (actor->animation & 8) {
        v = 0x40;
    } else {
        v = D_80118C38[actor->animation & 7];
    }
    v = (v - dir) & 0xFF;
    if (actor->behaviour != 0) {
        sp = 0xE00;
    } else {
        sp = 0xA00;
    }
    /* the bar turns that way */
    if ((u32)v < 0x80) {
        other->speed = sp;
    } else {
        other->speed = -sp;
    }
    /* with 0x200 the weapon bounces */
    if (flag) {
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0x200);
    } else {
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    }
    g_ActorLoopCount = 0;
}

extern u8 *D_1F800084_u8Ptr;
extern u8 *D_1F800080_u8Ptr;
s32 f_FindTiltedPlatformUnderHands(Tomba *tomba, u8 *b, u8 *c)
{
    volatile u16 wa[3];
    s16 dz;
    s32 t, r, lim;
    u32 s, cs;
    s32 as, ac;
    s32 n3;

    if ((u16)(AS_U16(tomba->supportX) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return 0;
    }
    t = AS_U16(tomba->supportZ) - U16_AT(c, 0x34);
    r = U16_AT(b, 0x80);
    lim = S16_AT(b, 0x82);
    dz = t;
    as = r + t;
    if ((u16)as > lim) {
        goto r23;
    }
    n3 = AS_U16(tomba->supportY) - U16_AT(c, 0x30);
    ac = r + n3;
    if ((u16)ac > lim) {
    r23:
        return 0;
    }
    s = (u32)(rcos(S16_AT(c, 0xC)) * S16_AT(b, 0x80)) >> 12;
    if (b[3] != 0) {
        cs = (u32)-(rsin(S16_AT(c, 0xC)) * S16_AT(b, 0x80)) >> 12;
        ac = cs;
    } else {
        cs = (u32)(rsin(S16_AT(c, 0xC)) * S16_AT(b, 0x80)) >> 12;
        ac = cs;
    }
    as = s;
    if ((s16)as < 0) {
        as = -as;
    }
    if ((s16)ac < 0) {
        ac = -ac;
    }
    if ((s16)ac == 0) {
        if ((s16)dz < 0) {
            wa[0] = -dz;
        } else {
            wa[0] = dz;
        }
        if ((s16)wa[0] > (s16)as) {
            return 0;
        }
        wa[2] = 0;
    } else {
        if ((s16)dz < 0) {
            wa[0] = -dz;
        } else {
            wa[0] = dz;
        }
        if ((s16)wa[0] > (s16)as) {
            return 0;
        }
        wa[2] = ((s16)dz * (s16)cs) / (s16)s;
    }
    ac = AS_U16(tomba->supportY) - (U16_AT(c, 0x30) - wa[2]) + 0x40;
    if ((u16)ac > 0x80) {
        return 0;
    }
    wa[0] = as - wa[0];
    if (b[3] == 0) {
        dz = -dz;
    }
    if (wa[0] >= 0x55) {
        return 0;
    }
    if ((s16)dz < 0) {
        if (tomba->facing & 1) {
            return 0;
        }
    } else {
        if (!(tomba->facing & 1)) {
            return 0;
        }
    }
    b[0x29] = 1;
    S16_AT(b, 0x60) = dz;
    tomba->supportOffsetY = -0x40;
    if ((s16)dz > 0) {
        tomba->supportDistance = 0x1E - U16_AT(b, 0x80);
    } else {
        tomba->supportDistance = U16_AT(b, 0x80) - 0x1E;
    }
    D_1F800084_u8Ptr = c;
    D_1F800080_u8Ptr = b;
    tomba->supportKind = 8;
    g_ActorLoopCount = 0;
    t = cs; /* dead: keeps cs the canonical register of the copy in cse */
    return 1;
}

extern s32 D_1F800088;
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
    D_1F800084_u8Ptr = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        tomba->supportDistance = w + 0x1E;
    }
    return 1;
}

void f_HandleAttackOnPart(Actor *actor, Actor *other, u8 *c)
{
    u8 *m = (u8 *)&actor->unk60;
    s32 r;
    s32 x, z;
    s32 k;

    r = f_ClassifyActiveColliderPartCylinderContact(actor, other, c);
    if (r < 0) {
        return;
    }
    if (actor->contactSide == 0x10) {
        k = actor->animation >> 1;
        if (k == 2) {
            goto c2;
        }
        if (k >= 3) {
            if (k == 3) {
                goto top;
            }
            goto call;
        }
        if (k < 0) {
            goto call;
        }
        goto side;
    c2:
        if (r == 3) {
            goto top;
        }
    side:
        x = (rcos(*(s16 *)(m + 8) + 0x800) * (actor->radius + other->radius)) >> 12;
        z = (rsin(*(s16 *)(m + 8) + 0x800) * (actor->radius + other->radius)) >> 12;
        actor->x = *(u16 *)(c + 0x2C) + x;
        actor->z = *(u16 *)(c + 0x34) - z;
        goto call;
    top:
        actor->y = actor->heightOffset + (*(u16 *)(c + 0x30) + (other->height - other->heightOffset));
    call:
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0x200);
    } else {
        f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    }
}

void f_TestActorOnTiltedPlatform(Actor *actor, Actor *other, u8 *c)
{
    s16 dx;
    s16 vx, vy;
    s16 t, ay;
    volatile s32 q;
    s32 d, v, g, lim;
    s32 py, cy, w, d2, v2;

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
    d2 = AS_U16(actor->y);
    v2 = U16_AT(c, 0x30);
    d2 -= v2;
    v2 = g + d2;
    if (lim < (u16)v2) {
        return;
    }
    vx = (u32)(rcos(S16_AT(c, 0xC)) * other->radius) >> 12;
    if (other->subtype != 0) {
        vy = (u32)(-(rsin(S16_AT(c, 0xC)) * other->radius)) >> 12;
    } else {
        vy = (u32)(rsin(S16_AT(c, 0xC)) * other->radius) >> 12;
    }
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
        q = (dx * vy) / vx;
    }
    py = actor->y;
    cy = S16_AT(c, 0x30);
    if (py - 0x40 < cy - q) {
        s32 e = q + 0x40;
        s32 f = cy - e;
        if (py + (actor->height - actor->heightOffset) < f) {
            return;
        }
        actor->onGround = 1;
    } else {
        s32 e = q - 0x40;
        s32 f = cy - e;
        if (f < py - actor->heightOffset) {
            return;
        }
        actor->onGround = 1;
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListB;
/* f_MarkActorTouchingPart, inlined */
static inline void inl_8010BD2C(Actor *actor, Actor *other, u8 *c)
{
    s16 dx, dz;
    dx = actor->x - S16_AT(c, 0x2C);
    dz = actor->z - S16_AT(c, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) <= actor->radius + other->radius) {
        if ((u16)(actor->y - U16_AT(c, 0x30) + (other->heightOffset + actor->height - actor->heightOffset)) <= actor->height + other->height) {
            actor->onGround = 1;
        }
    }
}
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
                    if (e->variant == 0x58) {
                        switch (o->variant) {
                        case 0x11:
                        case 0x47:
                        case 0x1:
                            inl_8010BD2C(e, o, o->parts[0]);
                            break;
                        case 0x8:
                            f_TestActorOnTiltedPlatform(e, o, o->parts[0]);
                            break;
                        }
                    } else {
                        switch (o->variant) {
                        case 0x18:
                            if (e->flags == 4 && f_TestActorPairCylinderOverlap(e, o) != 0) {
                                e->behaviour = 1;
                                e->flags = 0xA;
                            }
                            break;
                        case 0x64:
                            if (e->variant == 0x67) {
                                f_ResolveObjectContact(e, o);
                            }
                            break;
                        }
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
                    f_ResolveTombaActorImpactResponse(tomba, e, r, 1);
                }
                break;
            case 0x58:
                if (f_TestActorCylinderOverlap(tomba, e) != 0) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, e, 1, 0);
                }
                break;
            case 0x67:
                f_ResolveTombaEvilPigContact(tomba, e);
                break;
            case 0xD1:
                if (f_TestActorCylinderOverlap(tomba, e) != 0) {
                    e->hitAngle = 1;
                }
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
                case 0x58:
                    if (f_ResolveActiveColliderStaticActorContact(p, e, 1) != 0) {
                        e->behaviour = 1;
                    }
                    break;
                case 0x67:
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

typedef struct { u8 pad[0x158]; u8 *f158; } St7E80_158;
extern St7E80_158 g_Tomba_St7E80_158;
void f_DispatchAttackSceneryContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    a = g_ActiveWorldActors;
    if (a == NULL) {
        return;
    }
    for (; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListB;
            g_ActorLoopCount = g_ActorListBCount;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 17:
                        f_ResolveActiveColliderConfiguredPartContact(a, b, AS_S32(b->parts[0]), 0x200);
                        break;
                    case 8:
                        f_HandleAttackOnTiltedPlatform(a, b, AS_S32(b->parts[0]));
                        break;
                    case 1:
                        if (a->variant == 0 || b != g_Tomba_St7E80_158.f158) {
                            f_ResolveActiveColliderPartContact(a, b, AS_S32(b->parts[0]), 0x1200);
                        }
                        break;
                    case 0x47:
                        if (a->variant == 0 || b != g_Tomba_St7E80_158.f158) {
                            f_HandleAttackOnPart(a, b, AS_S32(b->parts[0]));
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 g_ScriptedInteractionMode_u8;
extern s8 g_SceneState[];
extern u8 g_Tomba[];
static inline void inl_list_8010B558(Tomba *tomba)
{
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
            case 0x12:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 0x11:
                f_LandTombaOnPartCylinder(tomba, b, AS_S32(b->parts[0]));
                break;
            case 0x8:
                f_LandTombaOnTiltedPlatform(tomba, b, AS_S32(b->parts[0]));
                break;
            case 0x1:
                f_ResolveActorAgainstPartCylinderContact(tomba, b, AS_S32(b->parts[0]));
                break;
            case 0x47:
                f_ResolveTombaPartCylinderContact(tomba, b, AS_S32(b->parts[0]));
                break;
            }
        }
    }
}
/* f_HandleTombaTerrainHazard, inlined */
static inline void inl_8010BA30(Tomba *tomba)
{
    u16 v, m;
    if (g_ScriptedInteractionMode_u8 == 0 && g_SceneState[5] == 0) {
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
            inl_list_8010B558(tomba);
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
            inl_list_8010B558(tomba);
        }
        break;
    }
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    f_DispatchTombaObjectContacts();
    inl_8010BA30(tomba);
}

extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern void *D_1F800080;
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
        if (p[0] & 1) {
            switch (p[2]) {
            case 0x11:
                if (f_TestTombaSupportPointAgainstPartBounds(tomba, p, *(void **)(p + 0xC0)) != 0) {
                    p[0x29] = 1;
                    tomba->supportKind = 3;
                    D_1F800080 = p;
                    g_ActorLoopCount = 0;
                }
                break;
            case 8:
                f_FindTiltedPlatformUnderHands(tomba, p, *(void **)(p + 0xC0));
                break;
            case 1:
                if (f_TestTombaSupportPointAgainstPartBounds(tomba, p, *(void **)(p + 0xC0)) != 0) {
                    u16 x = *(u16 *)(p + 0x80);
                    u16 y;
                    p[0x29] = 1;
                    y = tomba->radius;
                    tomba->supportKind = 1;
                    tomba->unk15C = 0;
                    D_1F800080 = p;
                    g_ActorLoopCount = 0;
                    tomba->supportDistance = x + y - 0xC;
                }
                break;
            case 0x47:
                if (f_CheckTombaCircularPlatformContact(tomba, p, *(void **)(p + 0xC0)) != 0) {
                    D_1F800080 = p;
                    tomba->unk15C = 0;
                    tomba->supportKind = 1;
                    p[0x29] = 1;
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
    if (g_ScriptedInteractionMode_u8 == 0 && g_SceneState[5] == 0) {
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

s32 f_TestModelPartContact(Tomba *tomba, Actor *actor) {
    return f_LandTombaOnPartCylinder(tomba, actor, AS_S32(actor->parts[0]));
}

s32 f_TestModelPartContact_8010BB20(Tomba *tomba, Actor *actor) {
    return f_ResolveActorAgainstPartCylinderContact(tomba, actor, AS_S32(actor->parts[0]));
}

void f_ResolveTombaPrimaryCircularSupportContact(Tomba *tomba, u8 *b)
{
    u16 t, u;
    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
        t = *(u16 *)(b + 0x80);
        b[0x29] = 1;
        u = tomba->radius;
        tomba->supportKind = 1;
        tomba->unk15C = 0;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t + u - 0xC;
    }
}

void f_AttachTombaToCircularPlatform(Tomba *tomba, u8 *b)
{
    if (f_CheckTombaCircularPlatformContact(tomba, b, *(void **)(b + 0xC0)) != 0) {
        D_1F800080 = b;
        tomba->unk15C = 0;
        tomba->supportKind = 1;
        b[0x29] = 1;
    }
}

/* Hurts Tomba when Tomba touches the actor. */
void f_DamageTombaOnRadialContact(Tomba *tomba, Actor *actor)
{
    if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
    }
}

void f_ResolveTombaActorImpactContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r >= 0) {
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
    }
}

extern s8 g_ActorLoopCount_u8[];
void f_ResolveActorPairBlockingContact(Actor *actor, M2C_UNK arg1) {
    if ((f_TestActorCylinderOverlap() != 0) && !(f_ApplyActiveColliderBlockingResponse(actor, arg1, 0, 0) & 0x80)) {
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void f_MarkObjectTouchedByTomba(s32 arg0, void *arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        S8_AT(arg1, 0x2B) = 1;
    }
}

void f_MarkActorTouchingPart(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz;
    dx = S16_AT(a, 0x2E) - S16_AT(c, 0x2C);
    dz = S16_AT(a, 0x36) - S16_AT(c, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) <= S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        if ((u16)(U16_AT(a, 0x32) - U16_AT(c, 0x30) + (U16_AT(b, 0x84) + U16_AT(a, 0x86) - U16_AT(a, 0x84))) <= S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
            a[0x29] = 1;
        }
    }
}

void f_DispatchTombaSceneryContacts(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    Actor *e;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        e = *l;
        g_ActorLoopCount--;
        l++;
        if (e->flags & 1) {
            switch (e->variant) {
            case 0x12:
                f_ResolveTombaType12ActorContact(tomba, e);
                break;
            case 0x11:
                f_LandTombaOnPartCylinder(tomba, e, e->parts[0]);
                break;
            case 8:
                f_LandTombaOnTiltedPlatform(tomba, e, e->parts[0]);
                break;
            case 1:
                f_ResolveActorAgainstPartCylinderContact(tomba, e, e->parts[0]);
                break;
            case 0x47:
                f_ResolveTombaPartCylinderContact(tomba, e, e->parts[0]);
                break;
            }
        }
    }
}

void f_UpdateTombaOnRotatedSupport(Tomba *tomba, u8 *b)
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

extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
extern u8 D_800BF840;
void f_UpdateTombaClingOrientation1Input(u8 *a)
{
    if (++*(s16 *)(a + 0x42) >= 6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x38, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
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
    } else if (*(s16 *)(a + 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

void f_UpdateTombaClingOrientation1(u8 *a, u8 *b, s32 skip)
{
    u8 *p;
    s16 ang;

    a[0x160] = 1;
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
                break;
            }
            ((void (*)())f_UpdateTombaClingOrientation1Input)(a, b);
            f_AdvanceActorSkeletalAnimation(a);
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
            ((void (*)())f_UpdateTombaClingOrientation1Input)(a, b);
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
            ((void (*)())f_UpdateTombaClingOrientation1Input)(a, b);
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

void f_UpdateTombaClingOrientation0State3(u8 *a, u8 *b) {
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
    }
}

extern u16 g_FrameCounter;
void f_UpdateTombaClingOrientation0(u8 *a, u8 *b, s32 skip)
{
    u8 *p;
    s16 ang;

    /* b = what he clings to. f: only keep him in place. */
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
            f_UpdateTombaClingOrientation0State3(a, b);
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
            f_UpdateTombaClingOrientation0State3(a, b);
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
    if (!(D_800BFA1A & 4)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        tomba->state = 4;
    }
}

extern u16 g_JumpButton;
s32 f_UpdateTombaSwingOnSupport(Tomba *tomba, u8 *b)
{
    u8 *o = tomba->linked;
    s32 d;
    b[0x29] = 1;
    *(s16 *)(b + 0x60) = -tomba->supportDistance;
    f_UpdateTombaSupportSwingMotion(tomba, 1);
    f_AdvanceActorSkeletalAnimation(tomba);
    if (tomba->supportInput == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        tomba->rotZ = 0;
        f_UpdateTombaOnRotatedSupport(tomba, b);
        return g_ButtonsHeld;
    }
    f_UpdateTombaOnRotatedSupport(tomba, b);
    d = *(s16 *)(o + 0xC);
    if (d < 0) {
        d = -d;
    }
    if (d > 0x200) {
        tomba->rotZ = 0;
        return 0x40;
    }
    return 0;
}

/* Updates Tomba on a moving support of this area. */
s32 f_UpdateTombaSupportAttachment(Tomba *tomba)
{
    u8 *b = tomba->supportTarget;
    u8 *o;
    s32 d;
    if (b[2] == 8) {
    o = tomba->linked;
    b[0x29] = 1;
    *(s16 *)(b + 0x60) = -tomba->supportDistance;
    f_UpdateTombaSupportSwingMotion(tomba, 1);
    f_AdvanceActorSkeletalAnimation(tomba);
    if (tomba->supportInput == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        tomba->rotZ = 0;
        f_UpdateTombaOnRotatedSupport(tomba, b);
        return g_ButtonsHeld;
    }
    f_UpdateTombaOnRotatedSupport(tomba, b);
    d = *(s16 *)(o + 0xC);
    if (d < 0) {
        d = -d;
    }
    if (d > 0x200) {
        tomba->rotZ = 0;
        return 0x40;
    }
    }
    return 0;
}

/* Updates Tomba hanging on an actor of this area. */
void f_UpdateTombaClingAttachment(Tomba *tomba, void *b)
{
    u8 *c = tomba->supportTarget;
    if (c[2] == 0x47) {
        f_UpdateTombaClingOrientation1(tomba, c, b);
    } else if (c[2] == 1) {
        f_UpdateTombaClingOrientation0(tomba, c, b);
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
        if (tomba->x < S16_AT(b, 0x2E)) {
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

typedef struct { s16 xl, x, yl, y, zl, z; } PosD2D8;
extern u8 g_CameraUp;
extern s16 g_CameraDistance_s16_8;
extern u8 D_1F800246_u8_2;
extern u8 *D_1F800248_u8Ptr_2;
extern u8 *D_1F80024C_u8Ptr_3;
extern u8 g_SceneState_u8Array_21[];
extern u8 g_Camera_u8Array_2[];
void f_PlaceBattleCameraBesideEvilPig(u8 *a, u8 *b);
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    Tomba *tomba;
    u8 *g;
    PosD2D8 pos;

    tomba = g_Tomba;
    switch (a[3]) {
    case 0:
        S16_AT(a, 0x26) = 0xC8;
        g_CameraUp = 2;
        S16_AT(a, 0x56) = 0;
        g_CameraDistance_s16_8 = -0x8CA;
        a[3]++;
    case 1:
        {
            u8 *m = g_Camera_u8Array_2;

            S16_AT(m, 2) = 0x1600;
            S16_AT(m, 0xA) = 0x12C0;
        }
        a[0x64] |= 0x80;
        if (D_1F800246_u8_2 != 0) {
            a[3]++;
        }
        if (f_ApproachCameraPositionHorizontal(a, POS(tomba)) != 0) {
            a[0x66] |= 1;
        }
        f_UpdateCameraVerticalTarget(a);
        f_ApproachCameraPositionVertical(a, a + 8);
        f_ClampCameraHeightForArea(a);
        if (a[0x76] == 0 && tomba->itemLock == 0) {
            f_ApproachCameraHeightForTomba(a);
        }
        f_RebuildCameraViewTransform(a);
        if (a[0x77] == 0) {
            f_UpdateCameraClimbOffset(a);
        }
        {
            u8 *m = g_Camera_u8Array_2;

            S32_AT(m, 0x44) -= S32_AT(a, 0x28) + S32_AT(a, 0x34);
        }
        break;
    case 2:
        if (D_1F800246_u8_2 == 0) {
            S16_AT(a, 0x68) = 0xC;
            a[0x64] &= 0x7F;
            a[3]++;
        } else if (D_1F800246_u8_2 == 1) {
            ((void (*)())f_PlaceBattleCameraBesideEvilPig)(a, D_1F800248_u8Ptr_2, 0);
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_3 + 0x2C);
        } else if (D_1F800246_u8_2 == 2) {
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_3 + 0x2C);
            pos.x = 0x15C8;
            pos.y = U16_AT(D_1F800248_u8Ptr_2, 0x7C) - 0x64;
            pos.z = 0x1701;
            f_ApproachFixedPosition3D(g_Camera_u8Array_2, &pos, 0);
        } else {
            f_ApproachCameraPositionAndRebuildView(a, D_1F800248_u8Ptr_2 + 0x2C);
            pos.x = 0x15C8;
            pos.y = U16_AT(D_1F800248_u8Ptr_2, 0x7C) - 0x64;
            pos.z = 0x1701;
            f_ApproachFixedPosition3D(g_Camera_u8Array_2, &pos, 0);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x68) == 0) {
            g = g_SceneState_u8Array_21;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        break;
    }
    if (D_1F800246_u8_2 == 0) {
        u8 *m = g_Camera_u8Array_2;

        if (S16_AT(m, 6) < -0x1370) {
            a[0x74] = 2;
            S16_AT(m, 6) = -0x1370;
            S16_AT(a, 0x4A) = -0x1370;
        } else {
            a[0x74] = 0;
        }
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
/* Walks one sentinel-terminated A0C placement table, allocates its actors, and copies position, mode, and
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

/* Initializes the A0C battle scene and audio, spawns the resident script actor, handles scene handoff, prunes
 * retired children, and retires during teardown. */
void f_UpdateEvilPigBattleSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(actor, 0U);
        f_ConfigureSoundEffectVoicePartitions(0);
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
extern SelPt g_GhostEvilPigArenaTargets[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaY_u16;
/* Scans 80 A0C arena target records, applies area-specific planar or 3D filtering, retains four nearby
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
        for (i = 0; i < 0x50; i++) {
            /* Two arenas have a part of their own (path 1): only points of the part Tomba is in. */
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_GhostEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_GhostEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_GhostEvilPigArenaTargets[i].x;
            dz = g_TombaZ_u16 - g_GhostEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            /* Keep the four nearest points within 1600 units: fill the free places, then replace one that is
             * further. */
            if (d < 0x640 && dy < g_GhostEvilPigArenaTargets[i].y) {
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
        for (i = 0; i < 0x50; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_GhostEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_GhostEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_GhostEvilPigArenaTargets[i].x;
            dy = g_TombaY_u16 - g_GhostEvilPigArenaTargets[i].y;
            dz = g_TombaZ_u16 - g_GhostEvilPigArenaTargets[i].z;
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
extern ArenaPt g_GhostEvilPigArenaTargets_ArenaPtArray[];
extern s16 g_TombaX;
extern s16 g_TombaZ;
extern s16 g_TombaY_s16_2;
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
            t = g_GhostEvilPigArenaTargets_ArenaPtArray; e = &t[k];
            S16_AT(a, 0x2E) = e->x;
            S16_AT(a, 0x32) = e->y;
            S16_AT(a, 0x36) = e->z;
            a[0x2A] = e->k;
            if (D_800E7FC5 == 0 && S16_AT(a, 0x32) > g_TombaY_s16_2) {
                U16_AT(a, 0x32) = *(u16 *)&g_TombaY_s16_2;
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
            t2 = g_GhostEvilPigArenaTargets_ArenaPtArray; e2 = &t2[k];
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
            t3 = g_GhostEvilPigArenaTargets_ArenaPtArray; e3 = &t3[k];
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
extern s32 D_8011BF9C[];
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
            f_SpawnTransientEffect(D_8011BF9C[g_GameState.area - 10], 0);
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

typedef struct { s16 x, y, w, h; } ClutRect;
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
                            g_ScriptedInteractionMode_u8 = 2;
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
extern u8 D_80118C78[];
extern s16 D_8011AC28[];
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
            f_SetCameraTransform(g_CameraState_u8Array, D_80118C78);
            t = &D_8011AC28[S16_AT(a, 0x6A) * 3];
            U16_AT(a, 0x2E) = t[0];
            U16_AT(a, 0x32) = t[1];
            U16_AT(a, 0x36) = t[2];
            S16_AT(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

typedef struct { s16 x, y, z, n; } Pt0714;
extern Pt0714 D_8011BFB4[];
s32 f_MoveNpcAlongPointsScriptStep(u8 *a)
{
    Pt0714 *p = &D_8011BFB4[S16_AT(a, 0x72)];

    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x4E) = ((p->x - S16_AT(a, 0x2E)) << 8) / p->n;
        S16_AT(a, 0x50) = ((p->y - S16_AT(a, 0x32)) << 8) / p->n;
        S16_AT(a, 0x52) = ((p->z - S16_AT(a, 0x36)) << 8) / p->n;
        S16_AT(a, 0x40) = p->n;
        a[0x78]++;
        break;
    case 1:
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x2E) = p->x;
            S16_AT(a, 0x32) = p->y;
            S16_AT(a, 0x36) = p->z;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs A0C attack state 5: faces to one side, plays animation 0x0C, launches a random one-to-four sequence of
 * mode-0 ricochet projectiles, then returns to the attack router. */
void f_UpdateGhostEvilPigRandomRicochetVolley(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        a[6]++;
        a[7] = (rand() & 0x300) >> 8;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
        break;
    case 2:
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
    case 3:
        if (U16_AT(*(u8 **)(a + 0x38), 2) == 0x10) {
            a[6]++;
            f_PlaySoundEffect(0xA, 0, 0);
            f_SpawnGhostEvilPigRicochetProjectile(a, 0);
            S16_AT(a, 0x40) = 0x28;
        }
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            if (a[7] != 0) {
                a[7]--;
                a[6] = 1;
            } else {
                S16_AT(a, 0x40) = 0x3C;
            }
        }
        break;
    case 5:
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

/* Runs A0C attack state 6: turns to its selected side, plays animation 0x0E, launches the homing grasp actor,
 * waits for it to retire, and returns to attack selection. */
void f_UpdateGhostEvilPigGraspAttack(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (D_1F80025B != 0) {
            a[5] = 7;
            break;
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
            f_SetActorAnimationIfChanged(a, 0xE, 5);
            a[6]++;
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            f_SpawnGhostEvilPigGraspActor(a);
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
            if (S16_AT(a, 0x64) != 2) {
                a[5] = 0;
            }
            a[6] = 0;
            S16_AT(a, 0x64) = 0;
        }
        break;
    }
}

/* Runs A0C attack state 7: faces to one side, plays animation 0x0C, launches three mode-1 ricochet
 * projectiles with short spacing, then returns to the attack router. */
void f_UpdateGhostEvilPigTripleRicochetVolley(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        a[7] = 3;
        a[6]++;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), S16_AT(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
        break;
    case 2:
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
    case 3:
        if (U16_AT(*(u8 **)(a + 0x38), 2) == 0x10) {
            a[6]++;
            f_PlaySoundEffect(0xA, 0, 0);
            f_SpawnGhostEvilPigRicochetProjectile(a, 1);
            S16_AT(a, 0x40) = 0x14;
        }
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            if (a[7] != 0) {
                a[7]--;
                a[6] = 1;
            } else {
                S16_AT(a, 0x40) = 0x3C;
            }
        }
        break;
    case 5:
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
extern u8 D_8011C0AC[];
extern u8 D_8011BFC4[];
extern u8 D_80126CD8[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
static inline void set_state(Actor *actor, void *fn)
{
    actor->callback = fn;
    actor->subState = 0;
    f_SetActorAnimation(actor, 0, 0);
}
/* Main A0C Ghost Evil Pig lifecycle. Initializes the Pig and shadow, runs first-entry presentation,
 * dispatches shared and Ghost-specific attacks, and routes collision into capture logic. */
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
            if (f_InitializeMultiPartActorModel(a, 0x12, *(void **)(t + 0x48), D_8011C0AC) != 0) {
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
            if (D_800BFA1A & 4) {
                *(void **)(a + 0x7C) = D_80126CD8;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            S16_AT(a, 0x56) = 0x5B4;
            a[0x7B] = 0;
            f_InitializeActorScript(a, D_80126CD8, D_8011BFC4);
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
                f_UpdateGhostEvilPigRandomRicochetVolley(a);
                break;
            case 6:
                f_UpdateGhostEvilPigGraspAttack(a);
                break;
            case 7:
                f_UpdateGhostEvilPigTripleRicochetVolley(a);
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
/* Runs the first-entry camera path and Pig Bag offering, restores the combat callback, and records Ghost
 * battle-started bit 0x04. */
void f_UpdateEvilPigBattleIntroduction(Actor *actor)
{
    s16 *t;

    switch (actor->subState) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(actor);
        break;
    case 1:
        if (actor->unk6A != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_80118C78 + actor->unk6A * 12);
            t = &D_8011AC28[actor->unk6A * 3];
            actor->x = t[0];
            actor->y = t[1];
            actor->z = t[2];
            actor->unk6A++;
            if (*(s16 *)(D_80118C78 + actor->unk6A * 12) == 0) {
                actor->unk6A = -1;
            }
        }
        switch (actor->step) {
        case 0:
        case 1:
            actor->step++;
            break;
        case 2:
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
            actor->callback = f_UpdateEvilPigBattleActor;
            actor->subState = 1;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            g = (u8 *)&g_GameState;
            actor->rotZ = 0;
            g[0x1AA] |= 4;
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

typedef struct { s16 x, y, z, pad; } TrailPt;
extern TrailPt D_80126968[];
extern s32 D_80126A68[];
extern u8 D_80126AE8[];
void f_UpdateAreaEffect01(Actor *actor)
{
    u8 *p = actor->linked;
    s16 *q = (s16 *)((u8 *)&actor->unk50);
    s32 i;

    switch (actor->state) {
    case 0:
        actor->unk50 = 0x1000;
        actor->state = 1;
        actor->subState = 0;
        q[1] = 0x1E;
        q[2] = 0;
        actor->y = -0x32;
        actor->xFrac = U16_AT(p, 0x2E);
        actor->x = U16_AT(p, 0x32);
        actor->yFrac = U16_AT(p, 0x36);
        for (i = 0; i < 0x20; i++) {
            D_80126968[i].x = actor->xFrac + (rand() & 0xFF) - 0x80;
            D_80126968[i].y = actor->x + (rand() & 0xFF) - 0x80;
            D_80126968[i].z = actor->yFrac + (rand() & 0xFF) - 0x80;
            if (i < 3) {
                D_80126A68[i] = 0;
            } else {
                D_80126A68[i] = 0x206080;
            }
            D_80126AE8[i] = 0x21 - i;
        }
    case 1:
        actor->active = p[1];
        actor->xFrac = U16_AT(p, 0x2E);
        actor->x = U16_AT(p, 0x32);
        actor->yFrac = U16_AT(p, 0x36);
        for (i = 0x1F; i > 0; i--) {
            D_80126968[i].x = D_80126968[i - 1].x;
            D_80126968[i].y = D_80126968[i - 1].y;
            D_80126968[i].z = D_80126968[i - 1].z;
        }
        D_80126968[0].x = actor->xFrac;
        D_80126968[0].y = actor->x;
        D_80126968[0].z = actor->yFrac;
        if (q[1] < 0xB4) {
            q[1] += 10;
        }
        if (q[0] > 0) {
            q[0] -= 0x200;
        }
        q[2] = (q[2] + 1) & 0x1F;
        q[3] += 0x44;
        break;
    case 2:
        q[1] += 10;
        actor->unk50 += 0x100;
        if (actor->unk50 >= 0x1000) {
            actor->state = 3;
            break;
        }
        q[2] = (q[2] + 1) & 0x1F;
        actor->active = 1;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 D_1F800080_s32;
extern s32 D_1F800084_s32;
extern s32 D_1F80008C;
extern s32 D_1F800090_s32;
extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u32 *g_RenderOrderingTables;
/* Draws a ribbon through a list of points, with a width at each one, facing the screen. */
void f_DrawTexturedRibbon(s32 *pts, s32 count, s32 *uvs, u8 *widths)
{
    s32 *otz = &D_1F800080_s32;
    s32 *flg = &D_1F800080_s32;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p8C = &D_1F80008C;
    s32 *q8C = &D_1F80008C;
    s32 *r8C = &D_1F80008C;
    u8 *p = g_UiPrimitiveCursor_u8Ptr;
    s32 *p90 = &D_1F800090_s32;
    s32 i;
    s32 *pp;
    s32 fl;
    s32 dx, dy, ex, ey;
    s32 ang;
    s32 v;
    u32 *e;
    u32 *e_f;

    i = 0;
    f_SetEffectProjectionTransform(6);
    fl = 1;
    dy = 0;
    dx = 0;
    ey = 0;
    ex = 0;
    D_1F800084_s32 = 0;
    D_1F800088 = 0;
    pp = pts;
    /* one point; the last two bits of fl say whether this one and the one before can be drawn */
    do {
        do {
            fl <<= 1;
        } while (0);
        if (pp[0] == 0) {
            fl |= 1;
        } else {
            gte_ldv0(pp);
            gte_rtps();
            gte_stflg(flg);
            if (*flg < 0) {
                fl |= 1;
            } else {
                gte_stsz(otz);
                v = *otz;
                /* its depth */
                { register s32 t __asm__("$2"); t = v >> 2; v >>= 12; *otz = (t >> v) + (v << 9); }
                if ((u32)(*otz - 4) >= 0x7FC) {
                    *otz = -1;
                }
                if (*otz <= 0) {
                    fl |= 1;
                } else {
                    gte_stsxy(p90);
                    gte_stopz(p88);
                }
            }
        }
        /* across the line from the last point to this one: the width, smaller with the distance */
        if (i != 0) {
            ang = ratan2(S16_AT(p90, 2) - S16_AT(p8C, 2), S16_AT(p90, 0) - S16_AT(p8C, 0)) + 0x400;
            dx = (*widths * rcos(ang) + 0x800) >> 12;
            dy = (*widths * rsin(ang) + 0x800) >> 12;
            if (i == 1) {
                ex = (dx * *p84) >> 16;
                ey = (dy * *p84) >> 16;
            }
            dx = (dx * *p88) >> 16;
            dy = (dy * *p88) >> 16;
        }
        fl &= 3;
        /* two quads, one for each half: dark at the edges, bright in the middle */
        if (fl == 0 && *otz > 0 && *otz < 0x800) {
            *(volatile u16 *)(p + 8) = U16_AT(q8C, 0) - ex;
            *(volatile u16 *)(p + 0xA) = U16_AT(q8C, 2) - ey;
            *(volatile u16 *)(p + 0x10) = U16_AT(p90, 0) - dx;
            *(volatile u16 *)(p + 0x12) = U16_AT(p90, 2) - dy;
            S32_AT(p, 0x18) = *q8C;
            S32_AT(p, 0x20) = *p90;
            *(u16 *)(p + 0x2C) = U16_AT(q8C, 0) + ex;
            *(u16 *)(p + 0x2E) = U16_AT(q8C, 2) + ey;
            *(u16 *)(p + 0x34) = U16_AT(p90, 0) + dx;
            *(u16 *)(p + 0x36) = U16_AT(p90, 2) + dy;
            S32_AT(p, 0x3C) = *q8C;
            S32_AT(p, 0x44) = *p90;
            S32_AT(p, 0x30) = 0;
            S32_AT(p, 0x28) = 0;
            S32_AT(p, 0xC) = 0;
            S32_AT(p, 4) = 0;
            do {
                S32_AT(p, 0x14) = S32_AT(p, 0x38) = uvs[0];
            } while (0);
            do {
                S32_AT(p, 0x1C) = S32_AT(p, 0x40) = uvs[1];
            } while (0);
            do {
                p[0x2B] = p[7] = 0x3A;
            } while (0);
            e = g_RenderOrderingTables + *otz;
            /* link them, and their drawing mode */
            do {
                S32_AT(p, 0) = *e | 0x08000000;
            } while (0);
            *e = (u32)p;
            e = g_RenderOrderingTables + *otz;
            do {
                S32_AT(p, 0x24) = *e | 0x08000000;
            } while (0);
            *e = (u32)(p + 0x24);
            do {
                __asm__ volatile("");
                p += 0x48;
                SetDrawMode(p, 0, 1, 0x75, 0);
            } while (0);
            { s32 z = *otz; e_f = g_RenderOrderingTables + z; }
            S32_AT(p, 0) = *e_f | 0x02000000;
            *e_f = (u32)p;
            p += 0xC;
            __asm__("" : "+r"(p));
        }
        ex = dx;
        ey = dy;
        widths++;
        uvs++;
        /* this point is the last one now */
        pp += 2;
        *r8C = *p90;
        *p84 = *p88;
        i++;
    } while (i < count);
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    g_UiPrimitiveCursor_u8Ptr = p;
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern s32 D_80126B08[];
extern u8 D_80126968_u8Array[];
#define GX0(V, A, J) { s32 b_ = (J) * 16; s32 t_ = ((rcos(A) * ((J) * 2 - 1)) >> 12) - 8; V = b_ + t_; } (void)0
#define GX1(V, A, J) { s32 b_ = (J) * 16 + 16; s32 t_ = ((rcos(A) * ((J) * 2 + 1)) >> 12) - 8; V = b_ + t_; } (void)0
#define GY0(V, A, K) { s32 b_ = (K) * 16; s32 t_ = ((rsin(A) * ((K) * 2 - 1)) >> 12) - 8; V = b_ + t_; } (void)0
#define GY1(V, A, K) { s32 b_ = (K) * 16 + 16; s32 t_ = ((rsin(A) * ((K) * 2 + 1)) >> 12) - 8; V = b_ + t_; } (void)0

/* Load-bearing forms (AGENTS.md "Round 72 forms", "Round 78 forms"): the two do-while(0) wraps (sched barriers)
 * with the kn assignment between them; the empty asm naming y1 twice (local-alloc priority); the empty asm naming kn (kn
 * stays alive while the loop test reads k, so the dependence of the test on the k store that sched1 records is
 * still there in sched2: the k store comes before the slti); one comma statement from the py1 product to the four
 * divisions in a statement expression (the division temporaries are numbered before the py1 product, which breaks
 * the global-alloc tie t2 / t3; all four inside, so the block notes stay out of the magic constant life). */
void f_DrawAreaEffect01(u8 *a)
{
    u8 *p = g_UiPrimitiveCursor_u8Ptr;
    u8 *s = a + 0x50;
    s32 *otz = &D_1F800080_s32;
    s32 *p84 = &D_1F800084_s32;
    s32 *p8C = &D_1F80008C;
    s32 t, uo, vo;
    s32 i, k, kn; s32 tp;
    s32 n0, n1, n2, n3;
    s32 c;
    s32 a00, a01, a10, a11;
    s32 x0, x1, x2, x3, y0, y1, y2, y3;
    u32 *e;
    s32 pad[8];
    s32 uq0, uq1, vq0, vq1;
    s32 px0, px1, px2, px3, py0, py1, py2;

    t = (s16)U16_AT(s, 4) >> 1;
    /* which of the 16 pictures of the texture */
    uo = (t & 3) << 6;
    vo = (t & 0xC) << 4;
    f_SetEffectProjectionTransform(6);
    gte_ldv0(D_80126968_u8Array);
    /* the centre, behind the camera */
    if (f_ProjectEffectPointToScreenAndDepth(S16_AT(a, 0x32)) != 0) {
        return;
    }
    gte_ldfcdir(0, 0, 0);
    /* the size on the screen */
    { s32 m = (D_1F800084_s32 * S16_AT(s, 2)) >> 8;
    D_1F800090_s32 = S16_AT(a, 0x50);
    D_1F800084_s32 = D_1F800088 = m; }
    i = 0;
    a = (u8 *)D_80126B08;
    /* the edge trembles */
    for (; i < 0x31; i++, a += 4) {
        if (i & 1) { s32 r = rand() >> 9; { s32 v = S32_AT(a, 0) + 0x44; S32_AT(a, 0) = v + r; } }
        else { s32 r = rand() >> 9; { s32 v = S32_AT(a, 0) - 0x44; S32_AT(a, 0) = v - r; } }
    }
    c = (0x1000 - S16_AT(s, 0)) >> 5;
    /* a net of 7 x 7 quads from the 50 points */
    for (i = -3; i < 4; i++) {
        k = -3;
        do {
            n0 = (k + 3) * 7 + 3;
            a00 = D_80126B08[n0 + i];
            n1 = (k + 3) * 7 + 4;
            a01 = D_80126B08[n1 + i];
            n2 = (k + 4) * 7 + 3;
            a10 = D_80126B08[n2 + i];
            n3 = (k + 4) * 7 + 4;
            a11 = D_80126B08[n3 + i];
            /* its four corners on the screen */
            GX0(x0, a00, i);
            GX0(x2, a10, i);
            GX1(x1, a01, i);
            GX1(x3, a11, i);
            GY0(y0, a00, k);
            GY0(y1, a01, k);
            GY1(y2, a10, k);
            GY1(y3, a11, k);
            px0 = (x0 * *p84) >> 16;
            px1 = (x1 * *p84) >> 16;
            px2 = (x2 * *p84) >> 16;
            px3 = (x3 * *p84) >> 16;
            py0 = (y0 * *p84) >> 16;
            py1 = (y1 * *p84) >> 16,
            py2 = (y2 * *p84) >> 16,
            U16_AT(p, 8) = U16_AT(p8C, 0) + px0,
            U16_AT(p, 0x14) = U16_AT(p8C, 0) + px1,
            U16_AT(p, 0x20) = U16_AT(p8C, 0) + px2,
            U16_AT(p, 0x2C) = U16_AT(p8C, 0) + px3,
            U16_AT(p, 0xA) = U16_AT(p8C, 2) + py0,
            U16_AT(p, 0x16) = U16_AT(p8C, 2) + py1,
            U16_AT(p, 0x22) = U16_AT(p8C, 2) + py2,
            U16_AT(p, 0x2E) = U16_AT(p8C, 2) + ((y3 * *p84) >> 16),
            ({
                uq0 = ((i + 3) * 64) / 7;
                uq1 = ((i + 3) * 64 + 64) / 7 - 1;
                vq0 = ((k + 3) * 64) / 7;
                vq1 = ((k + 3) * 64 + 64) / 7 - 1;
            });
            p[0xC] = p[0x24] = uq0;
            p[0x18] = p[0x30] = uq1;
            p[0xD] = p[0x19] = vq0;
            p[0x25] = p[0x31] = vq1;
            p[0x2A] = c;
            tp = 0x2E;
            /* all of it in one grey (c), darker as it ends */
            do {
            p[0x29] = c;
            __asm__("" : : "r"(y1), "r"(y1));
            p[4] = p[5] = p[6] = p[0x10] = p[0x11] = p[0x12] = p[0x1C] = p[0x1D] = p[0x1E] = p[0x28] = c;
            U16_AT(p, 0x1A) = tp;
            U16_AT(p, 0xE) = 0x3FFE;
            p[7] = 0x3E;
            p[0xC] += uo;
            p[0x18] += uo;
            p[0x24] += uo;
            p[0x30] += uo;
            p[0xD] += vo;
            p[0x19] += vo;
            p[0x25] += vo;
            p[0x31] += vo;
            } while (0);
            kn = k + 1;
            do {
            __asm__("" : : "r"(kn));
            e = g_RenderOrderingTables + *otz;
            S32_AT(p, 0) = *e | 0x0C000000;
            *e = (u32)p;
            } while (0);
            p += 0x34;
            k++;
        } while (k < 4);
    }
    g_UiPrimitiveCursor_u8Ptr = p;
    f_DrawTexturedRibbon(D_80126968_u8Array, 0x20, D_80126A68, D_80126AE8);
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
extern s32 D_1F800084[];
extern s32 D_1F800090[];
extern u8 D_8011DBC0[];
extern u8 D_8011DB78[];
extern u8 D_8011DC50[];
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
        f_DrawScaledGt4SpriteStream(D_8011DBC0, D_8011DC50[b[5] >> 1], 0);
        f_DrawScaledGt4SpriteStream(D_8011DB78, D_8011DC50[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_801091E8;
extern ByteTab8 D_80109200;
extern u8 D_8011DB54[];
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
    p = D_801091E8;
    t = D_80109200;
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
        f_DrawPackedGouraudQuadStream(D_8011DB54, e[3], 0, 0);
    }
}

extern S8 D_80126BD8[];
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
            D_80126BD8[i].a = actor->xFrac;
            D_80126BD8[i].b = actor->x;
            D_80126BD8[i].c = actor->yFrac;
            D_80126BD8[i].d = 0;
        }
        actor->state = 1;
        actor->subState = 0;
    case 1:
        if (D_1F800250 == 0) {
            actor->state = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80126BD8[i].a = D_80126BD8[i - 1].a;
            D_80126BD8[i].b = D_80126BD8[i - 1].b;
            D_80126BD8[i].c = D_80126BD8[i - 1].c;
            D_80126BD8[i].d = D_80126BD8[i - 1].d;
        }
        D_80126BD8[0].a = actor->xFrac;
        D_80126BD8[0].b = actor->x;
        D_80126BD8[0].c = actor->yFrac;
        D_80126BD8[0].d = 1;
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

extern s32 D_801268C8[];
extern u8 D_80126948[];
/* Draws the last 32 positions as a ribbon that narrows and fades. */
void f_DrawFadingPositionTrail(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80126BD8[i].d == 0) {
            D_801268C8[i] = 0;
            if (i != 0) {
                D_801268C8[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_801268C8[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_801268C8[i] = 0;
            D_80126948[i] = 0x10;
        } else {
            D_801268C8[i] = (b << 16) | (g << 8) | c;
            D_80126948[i] = 0x21 - i;
        }
    }
    f_DrawTaperedRibbon(D_80126BD8, i, D_801268C8, D_80126948);
}

extern u8 D_8011DC64[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void f_UpdateAreaEffect06(u8 *a)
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
            *(u8 **)(a + 0x34) = D_8011DC64;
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

extern void *g_UiPrimitiveCursor;
extern u8 *D_8011DC98[];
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
                f_DrawProjectedSpriteDefinitionStream(D_8011DC98, D_8011DC98[-1]);
            }
        }
    }
}

extern s32 D_8011C6F0;
void f_DrawRicochetProjectile(u8 *a)
{
    s16 w[4];
    u8 *t = *(u8 **)(a + 0x78);

    if (t == 0) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    w[0] = U16_AT(a, 0x2E);
    w[1] = U16_AT(a, 0x32);
    w[2] = U16_AT(a, 0x36);
    gte_ldv0(w);
    if (f_ProjectEffectPointToScreenAndDepth(-0x14) == 0) {
        volatile s32 *p = &D_8011C6F0;
        volatile s32 *q = D_1F800084;
        register s32 v __asm__("$6");
        s32 k;
        u8 *h;

        /* sched1 keeps the a0 copy after the two address highs only as a birthing set whose source lives on */
        __asm__("" : "=r"(h) : "0"(t));
        __asm__("" : : "r"(t));
        v = *q;
        k = *p;
        *(volatile s32 *)D_1F800090 = 0;
        D_1F800088 = v;
        f_DrawProjectedSpriteDefinitionStream(h, k);
    }
}

extern s32 f_TestEffectVisibility();
void f_UpdateAreaEffect02(Actor *actor) {
    s32 r;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subStep = 0;
        POS_Z(actor) = AS_S32(actor->sequence);
        actor->step = (rand() >> 10) + 0x12;
    case 1:
        actor->subStep += rand() >> 9;
        r = f_TestEffectVisibility(actor);
        if ((s8)actor->subStep < 0) {
            actor->subStep += 0x80;
            break;
        }
        if ((POS_Z(actor) = AS_S32(actor->sequence)) == 0) {
            actor->state = 2;
            break;
        }
        if ((s16)r == 0) {
            f_ResolveEffectEightByteStreamPayload(actor);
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
extern void *g_RenderOrderingTables_voidPtr;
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
    ot = g_RenderOrderingTables_voidPtr;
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

extern s8 g_ScriptedInteractionMode[];
extern s8 g_TombaY[];
void f_UpdateLampPostActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 1) == 0) {
            actor->radius = 0x20;
            actor->width = 0x40;
            actor->flags = 1;
            actor->heightOffset = 0;
            actor->height = 0x87C;
            actor->state = (u8) (actor->state + 1);
            f_UpdateActorUnscaledModelTransforms(actor);
            return;
        }
    case 2:
        return;
    case 1:
        if (*((u8 *)g_ScriptedInteractionMode) != 0) {
            f_TestAndQueueActorForRender(actor);
            return;
        }
        f_TestAndQueueActorForRenderWithYOffset(actor, (s16) (*((u16 *)g_TombaY) - actor->y));
        return;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

#define M(a) (*(u8 **)((a) + 0xC0))
void f_UpdateTiltingPlatformActor(Actor *actor)
{
    s32 d = 0;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 3) != 0) {
            break;
        }
        actor->radius = 0x17F;
        actor->width = 0x2FE;
        actor->flags = 1;
        actor->heightOffset = 0x50;
        actor->height = 0xAA;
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

void f_UpdateSwingSwordActor(Actor *actor)
{
    Tomba *pl;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 2) != 0) {
            break;
        }
        actor->radius = 0x1E;
        actor->width = 0x3C;
        actor->heightOffset = 0x32;
        actor->height = 0x64;
        actor->unk60 = 0xA6;
        actor->flags = 1;
        actor->onGround = 0;
        actor->rotY = 0x800;
        actor->state++;
        S16_AT(M((u8 *)actor), 0xA) = 0x800;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        if (actor->onGround != 0) {
            pl = g_Tomba;
            if (!(pl->facing & 1)) {
                S16_AT(M((u8 *)actor), 0) = -(rsin(pl->rotZ) << 3) >> 12;
                S16_AT(M((u8 *)actor), 2) = (u32)rcos(pl->rotZ) >> 9;
            } else {
                S16_AT(M((u8 *)actor), 0) = -(rsin(-pl->rotZ) << 3) >> 12;
                S16_AT(M((u8 *)actor), 2) = (u32)rcos(-pl->rotZ) >> 9;
            }
            S16_AT(M((u8 *)actor), 8) = ratan2(S16_AT(M((u8 *)actor), 2), actor->unk60);
            S16_AT(M((u8 *)actor), 0xA) = -ratan2(S16_AT(M((u8 *)actor), 0), actor->unk60);
            S16_AT(M((u8 *)actor), 0xA) -= 0x800;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateLampActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0) == 0) {
            actor->radius = 0x8C;
            actor->width = 0x118;
            actor->heightOffset = 0xCB;
            actor->flags = 1;
            actor->height = 0x190;
            actor->state = (u8) (actor->state + 1);
            return;
        }
    case 2:
        return;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
            return;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s16 D_80125A3C[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using the fixed A0C
 * vertex map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_80125A3C;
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

extern u8 *D_8011EC6C[];
extern u8 *D_8011FA00[];
extern u8 *D_80121504[];
extern u8 *D_80124548[];
extern u8 *D_801258E4[];
extern u8 *D_80125A24[];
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011EC6C[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 8) {
            EP_FRAME((u8 *)actor) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_8011FA00[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 7) {
            EP_FRAME((u8 *)actor) = 0;
            actor->subStep = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80121504[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80121504[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 14) {
            EP_FRAME((u8 *)actor) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80125A24[EP_FRAME((u8 *)actor)]);
        if (++EP_FRAME((u8 *)actor) >= 6) {
            EP_FRAME((u8 *)actor) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_80124548[EP_FRAME((u8 *)actor)]);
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL((u8 *)actor), D_801258E4[EP_FRAME((u8 *)actor)]);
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
extern u8 D_80125DA8[];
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
        f_InitializeActorScript(actor, 0, D_80125DA8);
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
extern u8 D_801259FC[];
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
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_801259FC) == 0) {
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
extern u8 D_80125F34[];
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
            g_ScriptedInteractionMode_u8 = 2;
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
                g_ScriptedInteractionMode_u8 = 1;
                f_InitializeActorScript(a, 0, D_80125F34);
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
static inline void f6a38_circle(Actor *actor)
{
    actor->x = ((rcos(actor->scriptArg2) * 1200) >> 12) + 0x1600;
    actor->z = 0x12C0 - ((rsin(actor->scriptArg2) * 1200) >> 12);
}
/* Main A0C capture-controller lifecycle. Initializes the model and camera focus, dispatches approach and
 * defeat phases, renders when visible, and publishes its position. */
void f_UpdateEvilPigCaptureControllerActor(Actor *actor)
{
    switch (actor->state) {
    case 0: /* the bag; above the arena until the introduction asks for it */
        switch (actor->subState) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 5) != 0) {
                break;
            }
            actor->flags = 1;
            actor->onGround = 0;
            actor->scriptArg2 = 0x400;
            actor->radius = 0x190;
            actor->width = 0x320;
            actor->heightOffset = 0x64;
            actor->height = 0xC8;
            S16_AT(actor, 0x7A) = 0x1600;
            actor->unk7C = -0xFA0;
            actor->unk7E = 0x12C0;
            S16_AT(actor, 0x60) = 0;
            actor->unk62 = 0x400;
            actor->unk64 = 0;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->scriptArg1 = 0;
            S16_AT(actor, 0x78) = 0x320;
            actor->timer = 0;
            D_1F800248 = actor;
            actor->x = ((rcos(actor->scriptArg2) * 1200) >> 12) + 0x1600;
            S16_AT(actor, 0x36) = 0x12C0 - ((rsin(actor->scriptArg2) * 1200) >> 12);
            if (D_800BFA1A & 4) {
                actor->state++;
            } else {
                actor->subState++;
                S16_AT(actor, 0x32) -= 0x7D0;
            }
            actor->rotY = actor->unk62;
            break;
        case 1:
            f_SetCameraFocusPosition(POS(actor));
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 2: /* coming down, with the camera on it */
            S16_AT(actor, 0x32) += 0x10;
            if (actor->unk7C < S16_AT(actor, 0x32)) {
                S16_AT(actor, 0x32) = actor->unk7C;
                f_RestorePreviousCameraMode();
                f_UpdateCameraFollowTomba();
                actor->subState++;
            } else {
                f_SetCameraFocusPosition(POS(actor));
            }
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 3: /* floating until the introduction ends */
            if (g_ScriptedInteractionMode_u8 == 0) {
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
            f6a38_circle(actor);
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
                s16 t = g_Tomba_yInt + 0x12C;
                s16 d = t - actor->unk7C;
                if ((u16)(d + 0x20) > 0x40) {
                    s16 m = __builtin_abs(d);
                    s16 n;
                    if (m > 0x200) {
                        m = 0x200;
                    }
                    if (d < 0) n = -m; else n = m;
                    actor->unk7C += n >> 4;
                } else {
                    actor->unk7C = t;
                }
            }
            break;
        case 1: /* open, waiting for the throw */
            if (D_800BF841 == 0) {
                f6a38_circle(actor);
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
        D_1F800240 = actor->x;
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

extern s16 D_80125F8C[];
extern s16 D_800E8046;
/* Lowers the actor 0x10 a frame with an effect under it. Returns 1 near the floor. */
s32 f_LowerActorToBattleFloor(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80125F8C[g_GameState.area - 10], p + 0x2C, -0x32);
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

void f_MoveCaptureControllerOnCircle(void *arg0) {
    S16_AT(arg0, 0x2E) = (s16) (((s32) (rcos(S16_AT(arg0, 0x76)) * 0x4B0) >> 0xC) + 0x1600);
    S16_AT(arg0, 0x36) = (s16) (0x12C0 - ((s32) (rsin(S16_AT(arg0, 0x76)) * 0x4B0) >> 0xC));
}

extern Range D_801267C8[];
extern Range D_801267E0[];
extern Range D_80126800[];
extern Range D_80126838[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_801267C8;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_801267E0;
        n = 0x1E;
        base = 0x1C5;
        break;
    case 2:
        t = D_80126800;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_80126838;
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
extern M2C_UNK D_801261E0;
void f_LoadAreaAudioResourcesA0C(void) {
    f_OpenSequencedMusicSlot(0xA, &D_801261E0, 0x10, g_ResidentMusicVabId);
}

typedef struct {
    u8 pad0[0x50];
    s16 x50;
    u8 pad52[4];
    s16 x56;
    u8 pad58[0x14];
    s16 x6C;
    s16 x6E;
    u8 pad70[0x4E];
    u8 xBE;
} T787C;

extern u8 D_8011C13C[];
extern u8 D_801270BC[];
extern u8 D_1F80025A;
void f_AimActorVelocityAtTomba(Actor *a);
s32 f_StepActorHalfTurn(T787C *a);
s32 f_TestTombaOnActorFacingSide(Actor *a);
/* Updates a small ghost that waits, turns to Tomba and swoops at him up to three times before it leaves. */
void f_UpdateGhostMinionActor(u8 *a)
{
    u8 *g;
    s32 k;
    s32 t;
    s32 f;

    switch (a[4]) {
    case 0: /* build it */
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 7, *(s32 *)(g + 0x58), D_8011C13C) != 0) {
            break;
        }
        t = *(s32 *)(g + 0x5C);
        f = a[4] + 1;
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0x64;
        S16_AT(a, 0x86) = 0xC8;
        a[0x2B] = 0;
        a[0x29] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x58) = 0;
        *(s32 *)(a + 0x3C) = t;
        a[4] = f;
        f_StartActorSkeletalAnimation(a, D_801270BC, 0, t);
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        {
            u16 v = g_GroundYaw;
            a[0xBE] = 0;
            *(u16 *)(a + 0x60) = v;
            *(u16 *)(a + 0x56) = v;
        }
        if (f_TestTombaOnActorFacingSide(a) != 0) {
            *(u16 *)(a + 0x56) = (g_GroundYaw + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        S16_AT(a, 0x6E) = -1;
        S16_AT(a, 0x40) = 0xF;
        S16_AT(a, 0x52) = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x42) = 3;
        break;
    case 1: /* alive */
        switch (a[5]) {
        case 0:
            if (--S16_AT(a, 0x40) > 0) {
                return;
            }
            a[0] = 1;
            a[5]++;
        case 1:
            f_TestAndQueueActorForRender(a);
            k = f_AdvanceActorSkeletalAnimation(a);
            f = D_1F800259;
            S16_AT(a, 0x6A) = k;
            if (f != 0) {
                a[0] = 2;
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
            } else if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                switch (a[6]) {
                case 0: /* wait, then turn if Tomba is behind */
                    if (--S16_AT(a, 0x40) <= 0) {
                        if (f_TestTombaOnActorFacingSide(a) != 0) {
                            S16_AT(a, 0x6E) = 0;
                            a[6]++;
                        } else {
                            a[6] = 2;
                            S16_AT(a, 0x40) = 0x7F;
                            f_AimActorVelocityAtTomba(a);
                        }
                    }
                    f_MoveGhostMinion(a);
                    break;
                case 1: /* half a turn */
                    if (f_StepActorHalfTurn(a) != 0) {
                        S16_AT(a, 0x40) = 0x7F;
                        a[6]++;
                        f_AimActorVelocityAtTomba(a);
                    }
                    f_MoveGhostMinion(a);
                    break;
                case 2: /* one swoop, 127 frames; three at most */
                    if (--S16_AT(a, 0x40) == 0) {
                        if (--S16_AT(a, 0x42) <= 0) {
                            a[0] = 2;
                            a[4] = 2;
                            a[5] = 0;
                        } else {
                            S16_AT(a, 0x40) = 0xF;
                        }
                        a[6] = 0;
                    }
                    *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
                    *(s32 *)(a + 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
                    *(s32 *)(a + 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
                    f_MoveGhostMinion(a);
                    break;
                }
            }
            break;
        }
        S16_AT(a, 0x52) += 0x40;
        a[0x2B] = 0;
        a[0x29] = 0;
        S16_AT(a, 0x4E) += 0x18;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2: /* hit (sub-state 1), or leaving */
        f_TestAndQueueActorForRender(a);
        S16_AT(a, 0x6A) = f_AdvanceActorSkeletalAnimation(a);
        if (a[5] == 1) {
            if (a[6] == 0) {
                S16_AT(a, 0x84) = 0x3C;
                S16_AT(a, 0x86) = 0xA0;
                f_StartActorSkeletalAnimationBlend(a, D_801270BC, 3, 4);
                a[6]++;
            }
        } else {
            switch (a[6]) {
            case 0:
                S16_AT(a, 0x40) = 0xA;
                a[0] = 2;
                a[6]++;
                if (a[1] != 0) {
                    f_PlaySoundEffect(0x8B, 0, 0);
                    f_SpawnTransientEffectAtFixedPosition(0xD00, a + 0x2C, -0xA);
                } else {
                    a[4] = 3;
                }
            case 1:
                if (--S16_AT(a, 0x40) < 0) {
                    a[4] = 3;
                }
                break;
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        D_1F80025A--;
        f_DestroyActor(a);
        break;
    }
}

/* Points the actor's velocity at Tomba. */
void f_AimActorVelocityAtTomba(Actor *actor)
{
    s16 dx, dz, dy;
    s16 ang;
    s16 v;
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    dy = g_TombaY_u16 - actor->y;
    ang = ratan2(dy, (s16)SquareRoot0(dx * dx + dz * dz)) + 0x400;
    actor->velY = -rcos(ang);
    v = rsin(ang);
    if (actor->mirrored != 0) {
        actor->speed = -v;
    } else {
        actor->speed = v;
    }
    f_StartActorSkeletalAnimationBlend(actor, D_801270BC, 1, 4);
}

/* Turns the actor half a circle, 0x80 a frame. Returns 1 when it has turned round. */
s32 f_StepActorHalfTurn(T787C *a)
{
    switch (a->x6E) {
    case 0:
        if (a->xBE) {
            a->x50 = -0x80;
            a->x6C = a->x56 - 0x800;
        } else {
            a->x50 = 0x80;
            a->x6C = a->x56 + 0x800;
        }
        a->x6E++;
    case 1:
        a->x56 += a->x50;
        if (a->xBE) {
            if (a->x6C < a->x56) {
                break;
            }
            a->x56 = a->x6C;
            a->x6E = -1;
            a->xBE ^= 1;
            return 1;
        } else {
            if (a->x56 < a->x6C) {
                break;
            }
            a->x56 = a->x6C;
            a->x6E = -1;
            a->xBE ^= 1;
            return 1;
        }
    }
    return 0;
}

extern u8 D_1F800258;
void f_MoveGhostMinion(Actor *actor) {
    s32 s;
    POS_Y(actor) += rsin(actor->unk52) << 6;
    s = rcos(actor->unk4E) >> 3;
    POS_X(actor) += actor->velX * s;
    POS_Z(actor) += actor->velZ * s;
    f_ResolveActorAreaPlanePosition(actor);
    D_1F800258 = 0;
    f_ResolveActorFacingTerrainContact(actor, 0x6C, 0);
    if (D_1F800258 == 0) {
        f_ResolveActorFacingTerrainContact(actor, 0x6C, 0x64);
        if (D_1F800258 == 0) {
            f_ResolveActorFacingTerrainContact(actor, 0x6C, -0x78);
        }
    }
    if (f_SnapActorToTerrainAlongFacing(actor, 0x64, -0x8C) == 0) {
        f_SnapActorToTerrainAlongFacing(actor, -0x64, -0x8C);
    }
    if (f_ProbeActorTerrainAlongFacing(actor, 0x64, 0x78) == 0) {
        f_ProbeActorTerrainAlongFacing(actor, -0x64, 0x78);
    }
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->unk60 = g_GroundYaw;
    if (actor->unk6E == -1) {
        if (actor->mirrored == 0) {
            actor->rotY = g_GroundYaw;
        } else {
            actor->rotY = g_GroundYaw + 0x800;
        }
    }
}

void f_UpdateGhostMinionActor();
s32 f_UpdateGhostEvilPigRicochetProjectileState2(Actor *actor)
{
    Actor *n;

    if (D_1F80025A < 4) {
        __asm__ volatile("" : : : "$4"); /* retail copies a0 from s0 again here */
        n = f_AllocateActor(actor, 3, 2, 0x40);
        if (n != 0) {
            goto body;
        }
    }
    return 0;
body:
    n->callback = f_UpdateGhostMinionActor;
    n->x = actor->x;
    n->y = actor->y;
    n->z = actor->z;
    n->zone = actor->zone;
    f_SpawnTransientEffectAtFixedPosition(0xD00, POS(n), -0xA);
    f_PlaySoundEffect(0x8B, 0, 0);
    D_1F80025A++;
    return 1;
}

/* Is Tomba on the side the actor faces? */
s32 f_TestTombaOnActorFacingSide(Actor *actor) {
    u16 z = g_TombaZ_u16;
    u16 x = g_TombaX_u16;
    return f_TestWrappedAngleSide((s16)-ratan2((s16)(z - actor->z), (s16)(x - actor->x)), actor->rotY, 0) != 0;
}

typedef struct { s16 a, b; } P4;
extern P4 D_801268B0[];
extern u8 D_8011C6F4[];
void f_DrawRicochetProjectile();
void f_InitializeGhostEvilPigRicochetProjectileActor(Actor *actor) {
    s16 *q;
    s32 k;
    s32 r;
    s16 dx, dz;
    s32 t;

    q = (s16 *)((u8 *)&actor->unk60);
    r = rand();
    actor->renderKind = 0x16;
    actor->renderMode = 1;
    actor->flags = 1;
    actor->onGround = 0;
    actor->contactSide = 0;
    actor->hitAngle = 0;
    actor->unkBF = 0;
    S32_AT(actor, 0x7C) = (s32)f_DrawRicochetProjectile;
    S32_AT(actor, 0x78) = (s32)D_8011C6F4;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->radius = 0x3C;
    actor->width = 0x78;
    actor->heightOffset = 0x3C;
    actor->height = 0x78;
    actor->unk50 = 0;
    actor->unk60 = 0;
    actor->behaviour = actor->subtype;
    q[2] = 0x12C;
    q[1] = 0;
    k = (r * 6) >> 15;
    if (f_ResolveActorAreaPlanePosition(actor) == -1) {
        actor->state = 3;
    } else {
        actor->state = 1;
    }
    if (actor->subtype != 0) {
        dx = g_TombaX_u16 - actor->x;
        dz = g_TombaZ_u16 - actor->z;
        r = SquareRoot0(dx * dx + dz * dz);
        actor->unk50 = -0x1D5;
        if (actor->mirrored != 0) {
            actor->unk4E = (-(s16)r * 18) / 30;
        } else {
            actor->unk4E = ((s16)r * 18) / 30;
        }
    } else {
        if (actor->mirrored == 0) {
            actor->unk4E = D_801268B0[k].a;
        } else {
            actor->unk4E = -D_801268B0[k].a;
        }
        actor->unk50 = D_801268B0[k].b;
    }
}

extern s16 g_GroundFlags;
/* f_MoveRicochetProjectile, inlined */
static inline void inl_801181CC(Actor *actor) {
    s16 temp_s1;
    s32 temp_lo;
    s32 temp_s2;

    temp_s1 = actor->unk60;
    temp_s2 = rcos(temp_s1) * actor->unk4E;
    temp_lo = -rsin(temp_s1) * actor->unk4E;
    POS_Y(actor) = (s32) (POS_Y(actor) + (actor->unk50 << 0xC));
    actor->unk50 = (s16) ((u16) actor->unk50 + 0x2D);
    POS_X(actor) = (s32) (POS_X(actor) + temp_s2);
    POS_Z(actor) = (s32) (POS_Z(actor) + temp_lo);
}
static inline void inl_ricochet_move(Actor *actor)
{
    u16 t;

    inl_801181CC(actor);
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    t = g_GroundYaw;
    actor->unk60 = t;
    actor->rotY = t;
    if (actor->onGround == 0) {
        actor->onGround = f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0);
        if (actor->onGround != 0 && (g_GroundFlags & 0x8000)) {
            actor->behaviour = 1;
        }
    }
}
/* Updates a Ghost Pig projectile through gravity and area-plane terrain, emits D00/D02 effects, optionally
 * chains up to four secondary actors, and retires on impact or capture teardown. */
void f_UpdateGhostEvilPigRicochetProjectile(Actor *actor)
{
    u8 *p;

    switch (actor->state) {
    case 0:
        f_InitializeGhostEvilPigRicochetProjectileActor(actor);
        break;
    case 1:
        if (D_1F800259 != 0) {
            actor->flags = 2;
            actor->state = 2;
            actor->behaviour = 1;
        } else if (g_UsingItem == 0) {
            switch (actor->subState) {
            case 0:
                inl_ricochet_move(actor);
                if (*(volatile u8 *)((u8 *)&actor->onGround) == 0) {
                    if (actor->unk50 > 0x80) {
                        if (actor->behaviour != 0 || D_1F80025A >= 4) {
                            actor->behaviour = 1;
                            actor->subState++;
                        } else {
                            goto hit;
                        }
                    }
                } else {
                    goto hit;
                }
                break;
            case 1:
                inl_ricochet_move(actor);
                if (*(volatile u8 *)((u8 *)&actor->onGround) != 0) {
                hit:
                    actor->flags = 2;
                    actor->state = 2;
                }
                break;
            }
            actor->rotZ += 0x111;
        }
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        if (actor->behaviour == 0 && D_1F80025A < 4) {
            f_UpdateGhostEvilPigRicochetProjectileState2(actor);
        }
        f_SpawnTransientEffectAtFixedPosition(0xD02, POS(actor), -0x14);
        actor->state++;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 f_TestRicochetProjectileTerrain(Actor *actor)
{
    if (actor->onGround == 0) {
        actor->onGround = f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0);
        if (actor->onGround != 0 && (g_GroundFlags & 0x8000)) {
            actor->behaviour = 1;
        }
    }
    return actor->onGround;
}

void f_MoveRicochetProjectile(void *arg0) {
    s16 temp_s1;
    s32 temp_lo;
    s32 temp_s2;

    temp_s1 = S16_AT(arg0, 0x60);
    temp_s2 = rcos(temp_s1) * S16_AT(arg0, 0x4E);
    temp_lo = -rsin(temp_s1) * S16_AT(arg0, 0x4E);
    S32_AT(arg0, 0x30) = (s32) (S32_AT(arg0, 0x30) + (S16_AT(arg0, 0x50) << 0xC));
    S16_AT(arg0, 0x50) = (s16) ((u16) S16_AT(arg0, 0x50) + 0x2D);
    S32_AT(arg0, 0x2C) = (s32) (S32_AT(arg0, 0x2C) + temp_s2);
    S32_AT(arg0, 0x34) = (s32) (S32_AT(arg0, 0x34) + temp_lo);
}

extern SVec g_ScratchVectorB;
void f_UpdateGhostEvilPigRicochetProjectile(Actor *a);
/* Allocates a Ghost Pig ricochet projectile at the combat actor's model part, copies plane and side state,
 * and selects its mode-specific trajectory behavior. */
u8 *f_SpawnGhostEvilPigRicochetProjectile(Actor *actor, s32 k)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    *(void **)(p + 0x1C) = f_UpdateGhostEvilPigRicochetProjectile;
    p[2] = 0x58;
    w = &g_ScratchVectorB;
    p[3] = k;
    g_ScratchVectorA.x = 0x32;
    v->y = 0;
    v->z = 0;
    ApplyMatrixSV(actor->parts[16] + 0x18, v, w);
    *(u16 *)(p + 0x2E) = *(u16 *)(actor->parts[16] + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(actor->parts[16] + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(actor->parts[16] + 0x34) + w->z;
    p[0x2A] = actor->zone;
    p[0xBE] = actor->mirrored;
    return p;
}

void f_UpdateGhostEvilPigGraspState1_1(Actor *actor)
{
    s32 dx, dy, dz, s, c;
    {
        s16 *p0 = &g_TombaX;
        s16 *p1 = &g_TombaY_s16_2;
        s16 *p2 = &g_TombaZ;
        dx = *p0 - actor->x;
        dy = *p1 - actor->y;
        dz = *p2 - actor->z;
    }
    s = rcos(-actor->rotY);
    c = rsin(-actor->rotY);

    actor->unk64 = f_StepWrappedAngleToward((s16)ratan2(dy, (s * dx + c * dz) >> 12), actor->unk64, 0x40);
    actor->speed += 0xE0;
    if (actor->speed > 0x1800) {
        actor->speed = 0x1800;
    }
}

extern u16 g_ButtonsPressedThisFrame;
static inline void gpga_move(Actor *actor)
{
    s16 s, y;
    s32 c;

    s = (rcos(actor->unk64) * actor->speed) >> 12;
    c = rsin(actor->unk64);
    y = (c * actor->speed) >> 12;
    POS_X(actor) += actor->velX * s;
    POS_Z(actor) += actor->velZ * s;
    POS_Y(actor) += y << 8;

    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
}
/* Updates the Ghost Pig homing grasp: follows terrain toward Tomba, applies damage, latches to Tomba, tracks
 * repeated button input for escape, and retires its linked D01 effect. */
void f_UpdateGhostEvilPigGraspActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s16 m;
    s8 *g;
    s16 lo;
    s16 lo_f;

    switch (a[4]) {
    case 0: /* build it, with the effect that goes with it (+0x10) */
        a[0xB] = 0xFF;
        a[0xD] = 1;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        S16_AT(a, 0x62) = 300;
        S16_AT(a, 0x42) = 0;
        if (f_ResolveActorAreaPlanePosition(a) == 0) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        f_ApplyAreaPlaneDirectionToActor(a);
        {
            u16 v = g_GroundYaw;
            S16_AT(a, 0x44) = 0x100;
            U16_AT(a, 0x60) = v;
            U16_AT(a, 0x56) = v;
        }
        if (a[0xBE] != 0) {
            S16_AT(a, 0x64) = 0x800;
        } else {
            S16_AT(a, 0x64) = 0;
        }
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0x50;
        S16_AT(a, 0x86) = 0xA0;
        S32_AT(a, 0x10) = f_SpawnTransientEffect(0xD01, 0);
        if (S32_AT(a, 0x10) != 0) {
            S32_AT(S32_AT(a, 0x10), 0x10) = (s32)a;
        }
        break;
    case 1: /* 300 frames to catch him */
        if (D_1F800259 != 0) {
            goto out;
        }
        g = g_SceneState;
        if (g[5] != 0) {
            goto out;
        }
        if (((u8 *)g)[1] != 0) {
            goto done;
        }
        if (--S16_AT(a, 0x62) == 0) {
            a[0] = 2;
            a[4] = 2;
            break;
        }
        switch (a[5]) {
        case 0: /* speed up towards Tomba */
            S16_AT(a, 0x44) += 0xE0;
            if (S16_AT(a, 0x44) > 0x1000) {
                S16_AT(a, 0x44) = 0x1000;
                a[0] = 1;
                a[5]++;
            }
            gpga_move(a);
            {
                u16 v = g_GroundYaw;
                U16_AT(a, 0x60) = v;
                U16_AT(a, 0x56) = v;
            }
            break;
        case 1:
            gpga_move(a);
            {
                u16 v = g_GroundYaw;
                U16_AT(a, 0x60) = v;
                U16_AT(a, 0x56) = v;
            }
            f_UpdateGhostEvilPigGraspState1_1(a);
            if (a[0x2B] != 0) {
                a[5] = 2;
                S16_AT(a, 0x40) = 0x96;
            }
            break;
        case 2: /* it has him: it hurts him every 150 frames */
            if (f_ApproachFixedPosition3D(a + 0x2C, POS(tomba), 0) != 0) {
                a[5]++;
            }
            if (tomba->supportKind == 0 && __builtin_abs(tomba->speed) > 0x1400) {
                tomba->speed = tomba->speed >> 1;
            }
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x96;
                tomba->hitAngle = tomba->rotY >> 4;
                f_TryApplyTombaActorDamage(tomba, a, 1, 1);
            }
            S16_AT(a, 0x42)++;
            lo = S16_AT(a, 0x42) & 0xFF;
            if (lo >= 0x80) {
                lo = 0x80;
            }
            {
                s16 n;
                m = S16_AT(a, 0x42) & ~0xFF;
                n = m | lo;
                MEMBER_AT(s16, a, 0x42) = n;
                /* Five presses of the directions, less than 10 frames apart, shake it off. */
                if (g_ButtonsPressedThisFrame & PAD_DIRECTIONS) {
                    if ((n & 0xFF) < 0xA) {
                        S16_AT(a, 0x42) = (n + 0x100) & ~0xFF;
                    if (S16_AT(a, 0x42) >= 0x500) {
                    out:
                        a[0] = 2;
                        a[4] = 2;
                    }
                } else {
                    S16_AT(a, 0x42) = 0;
                }
            }
            }
            break;
        case 3: /* the same while he hangs from something */
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x96;
                tomba->hitAngle = tomba->rotY >> 4;
                f_TryApplyTombaActorDamage(tomba, a, 1, 1);
            }
            if (tomba->supportKind == 0) {
                tomba->speed = tomba->speed >> 1;
            }
            {
                u16 px = g_TombaX_u16;
                u16 py = g_TombaY_u16;
                u16 pz = g_TombaZ_u16;
                U16_AT(a, 0x2E) = px;
                U16_AT(a, 0x32) = py;
                U16_AT(a, 0x36) = pz;
            }
            S16_AT(a, 0x42)++;
            lo_f = S16_AT(a, 0x42) & 0xFF;
            if (lo_f >= 0x80) {
                lo_f = 0x80;
            }
            {
                s16 n;
                m = S16_AT(a, 0x42) & ~0xFF;
                n = m | lo_f;
                MEMBER_AT(s16, a, 0x42) = n;
                if (g_ButtonsPressedThisFrame & PAD_DIRECTIONS) {
                    if ((n & 0xFF) < 0xA) {
                        S16_AT(a, 0x42) = (n + 0x100) & ~0xFF;
                    if (S16_AT(a, 0x42) >= 0x500) {
                        a[0] = 2;
                        a[4] = 2;
                    }
                } else {
                    S16_AT(a, 0x42) = 0;
                }
            }
            }
            break;
        }
    done:
        f_TestAndQueueActorForRender(a);
        break;
    case 2: /* gone, and its effect with it */
        if (S32_AT(a, 0x10) != 0) {
            ((u8 *)S32_AT(a, 0x10))[4] = 2;
        }
        a[4] = 3;
        break;
    case 3:
        D_1F80025B--;
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateGhostEvilPigGraspActor(u8 *a);
/* Allocates the Ghost Pig grasp actor at model part 0xC4, copies its plane and side state, and increments the
 * active-grasp counter used by attack selection. */
u8 *f_SpawnGhostEvilPigGraspActor(Actor *actor)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    w = &g_ScratchVectorB;
    *(void **)(p + 0x1C) = f_UpdateGhostEvilPigGraspActor;
    p[2] = 0xD1;
    p[3] = 0;
    g_ScratchVectorA.x = 0xC8;
    v->y = 0;
    v->z = 0;
    {
        u8 *m = actor->parts[1];
        D_1F80025B++;
        ApplyMatrixSV(m + 0x18, v, w);
    }
    *(u16 *)(p + 0x2E) = *(u16 *)(actor->parts[1] + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(actor->parts[1] + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(actor->parts[1] + 0x34) + w->z;
    p[0x2A] = actor->zone;
    p[0xBE] = actor->mirrored;
    return p;
}

void f_InitializeGhostEvilPigGrasp(Actor *actor)
{
    u8 *e;
    u16 t;
    actor->renderKind = 0xFF;
    actor->renderMode = 1;
    actor->onGround = 0;
    actor->contactSide = 0;
    actor->hitAngle = 0;
    actor->behaviour = 0;
    actor->unkBF = 0;
    actor->unk62 = 0x12C;
    actor->timer2 = 0;
    if (f_ResolveActorAreaPlanePosition() == 0) {
        actor->state = 3;
        return;
    }
    actor->state = 1;
    f_ApplyAreaPlaneDirectionToActor(actor);
    t = g_GroundYaw;
    actor->speed = 0x100;
    actor->unk60 = t;
    actor->rotY = t;
    if (actor->mirrored != 0) {
        actor->unk64 = 0x800;
    } else {
        actor->unk64 = 0;
    }
    actor->radius = 0x50;
    actor->width = 0xA0;
    actor->heightOffset = 0x50;
    actor->height = 0xA0;
    e = f_SpawnTransientEffect(0xD01, 0);
    AS_PTR(actor->linked) = e;
    if (e != NULL) {
        *(u8 **)(e + 0x10) = actor;
    }
}
