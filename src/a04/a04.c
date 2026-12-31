/* BIN/A04.BIN: Kujara Ranch. An area overlay: its actors, its terrain and drawing rules, and its scenes. Only
 * one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s8 g_SceneState_s8Array[];
extern u8 g_ScriptedInteractionMode_u8;
extern s32 g_ContactAngle_s32;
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

    if (g_ScriptedInteractionMode_u8 != 0 || g_SceneState_s8Array[5] != 0) {
        return;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, 0x20) != 0) {
            if (!(tomba->flags & 4)) {
                t = (rcos(g_ContactAngle_s32 + 0x800) * (tomba->radius + 0x20)) >> 12;
                u = rsin(g_ContactAngle_s32 + 0x800) * (tomba->radius + 0x20);
                tomba->x = actor->x + t;
                tomba->z = actor->z - (u >> 12);
            }
            tomba->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle_s32 + 0x800), tomba->planeYaw, 1) + 2;
        }
    } else if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        actor->onGround = 1;
        g_ScriptedInteractionMode_u8 = 2;
        g_SceneState_s8Array[0x39] = 1;
    }
}

extern s8 D_800BF80D;
extern u8 g_ActorLoopCount;
/* Handles an active collider against actor type 0x65. It tests the expanded contact volume, optionally snaps
 * the collider to the actor according to collider orientation, applies impact, and stops the candidate scan. */
void f_ResolveActiveColliderType65Contact(Actor *actor, Actor *other) {
    u8 *q = (u8 *)&actor->unk60;
    u32 k;
    s32 s;
    s32 c;

    if (g_ScriptedInteractionMode_u8 != 0) {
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
s32 f_ResolveTombaPartCylinderContact(Tomba *tomba, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, y;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + S16_AT(b, 0x80)) {
        return -1;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    bh = U16_AT(b, 0x84); ah = tomba->heightOffset; h = bh + ah;
    if ((u16)(dy + h) > tomba->height + S16_AT(b, 0x86)) {
    fail:
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (U16_AT(b, 0x86) - bh) + (tomba->height - ah);
    }
    ang = ratan2(-dz, dx);
    s = tomba->radius + S16_AT(b, 0x80) - (s16)r;
    k = e - dy;
    g_ContactAngle_s32 = ang;
    if (s < k) {
        if (!(tomba->flags & 4)) {
                        e = (rcos(ang) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
                        t = rsin(g_ContactAngle_s32) * (tomba->radius + S16_AT(b, 0x80));
                        tomba->x = U16_AT(c, 0x2C) + e;
            tomba->z = U16_AT(c, 0x34) - (t >> 12);
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            goto fail;
        }
        b[0x29] = 1;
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

extern u8 D_800BF840;
extern u16 g_ContactAngle_u16;
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C;
void f_HandleTombaPushableContactUnlessHurt(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(tomba->appearanceFlags & 0x200) && f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        actor->hitAngle = 1;
        if (g_ScriptedInteractionMode_u8 == 0) {
            k = AS_U16(tomba->planeYaw) - 0x400;
            d = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4101;
                D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = AS_U16(tomba->planeYaw) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4201;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (tomba->radius + actor->radius + 0x50 >= D_1F80008C) {
            actor->hitAngle = 2;
            if (tomba->radius + actor->radius >= D_1F80008C && !(tomba->flags & 4)) {
                s32 x = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                s32 z = rsin(ang) * (tomba->radius + actor->radius);
                tomba->x = actor->x + x;
                tomba->z = actor->z - (z >> 12);
            }
        }
    }
}

extern u8 g_SceneState_u8Array[];
extern u16 D_800BF812;
extern u8 g_CameraState_u8Array[];
extern u8 g_Camera[];
void f_ClampCameraInInterior(tomba)
Tomba *tomba;
{
    u8 *e = g_CameraState_u8Array;
    u8 *g = g_SceneState_u8Array;

    switch (g[0xF]) {
    case 0: {
        u8 *d = g_Camera;

        if (*(s16 *)(d + 0xA) < 0x2141) {
            *(s16 *)(d + 0xA) = 0x2140;
            e[0x66] |= 1;
        } else if (*(s16 *)(d + 0xA) >= 0x2554) {
            *(s16 *)(d + 0xA) = 0x2554;
            e[0x66] |= 1;
        }
        return;
    }
    case 1: {
        u16 h = *(u16 *)(g + 0xA);

        if (!(tomba->airState & 1) && !(tomba->y < (s16)h - tomba->bodyHeight)) {
            tomba->y = h - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->onGround |= 0x80;
        }
        if (g_ScriptedInteractionMode_u8 == 0 && tomba->y < -0x2E2C && tomba->z >= 0x357B) {
            tomba->z = 0x357A;
        }
        break;
    }
    default: {
        u16 h = D_800BF812;

        if (!(tomba->airState & 1) && !(tomba->y < (s16)h - tomba->bodyHeight)) {
            tomba->y = h - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->onGround |= 0x80;
        }
        break;
    }
    }
}

extern u8 g_AreaSection;
void f_CheckTombaAreaExit(Tomba *tomba) {
    s32 unused[4];
    u8 *g = g_SceneState_u8Array;
    s32 k;

    if (*(s8 *)(g + 5) != 0) {
        return;
    }
    if (g_AreaSection == 7) {
        if ((AS_U16(tomba->groundFlags) & 0xF00) == 0x700) {
            k = AS_U16(tomba->groundFlags) >> 12;
            g_ScriptedInteractionMode_u8 = 2;
            g[7] = 2;
            g[0x31] = 3;
            f_SetDoubleBufferedClearColor(0, 0, 0);
            if (k == 1) {
                S16_AT(g, 0x32) = 0x408;
            } else {
                S16_AT(g, 0x32) = 0x402;
            }
        }
    } else if (tomba->groundFlags & 0x8000) {
        g[0x16] = 0;
        if ((AS_U16(tomba->groundFlags) & 0xF00) == 0x700) {
            tomba->flags = 3;
            tomba->state = 2;
            tomba->groundFlags = 0;
            tomba->subState = 5;
            tomba->step = 0;
            tomba->subStep = 0;
        }
    } else if (tomba->contactAction != 6 && (tomba->appearanceFlags & 0x60) && tomba->interaction == 0 && tomba->zone >= 0x27) {
        g[0x11] = 4;
    }
}

void f_ResolveObjectContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);

    if (r < 0 || actor->flags != 1) {
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        if (AS_S16(tomba->appearanceFlags) & 0x8000) {
            f_ResolveTombaActorCylinderSupport(tomba, actor);
            return;
        }
        f_StartActorImpactOrTombaRebound(actor, -0x7FFF, 3, 0x1E);
        return;
    }
    if (!(r & 1)) {
        if (!(tomba->flags & 4)) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
            tomba->x = (s16) (AS_U16(actor->x) + temp_s0);
            tomba->z = (s16) (AS_U16(actor->z) - (temp_lo >> 0xC));
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        return;
    }
    if (r == 1 && !(tomba->airState & 1)) {
        tomba->y = actor->y - (tomba->heightOffset + actor->heightOffset);
        f_ApplyTombaSupportedContactState(tomba);
    }
}

extern s8 g_ContactAngle[];
extern s8 g_ScriptedInteractionMode[];
void f_HandleTombaPausingEnemyContact(Tomba *tomba, Actor *actor, s32 arg2) {
    s32 temp_lo;
    s32 temp_s0;
    s32 temp_v0;
    u16 temp_v1;

    temp_v1 = tomba->appearanceFlags;
    if (!(temp_v1 & 0x200)) {
        if (temp_v1 & 0x8000) {
            if (actor->flags == 1) {
                f_ResolveTombaRadialContactAndSide();
            }
        } else {
            temp_v0 = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
            if (temp_v0 >= 0) {
                if ((tomba->unk144 == 1) && (temp_v0 < 2)) {
                    f_StartActorImpactOrTombaRebound(actor, 2, 0x10, 0x1E);
                    *((s8 *)g_ScriptedInteractionMode) = 2;
                    return;
                }
                if ((arg2 != 0) && (actor->flags == 5)) {
                    actor->flags = 1U;
                    actor->state = 2;
                    actor->subState = 0;
                    actor->step = 0;
                }
                temp_s0 = (s32) (rcos(*((s32 *)g_ContactAngle)) * (tomba->radius + actor->radius)) >> 0xC;
                temp_lo = rsin(*((s32 *)g_ContactAngle)) * (tomba->radius + actor->radius);
                tomba->x = (s16) (actor->x + temp_s0);
                tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
            }
        }
    }
}

s32 f_ResolveTombaIcePartContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;

    dx = tomba->x - U16_AT(c, 0x2C);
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
    g_ContactAngle_s32 = ang;
    /* From the side: push him out. */
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
        tomba->x = U16_AT(c, 0x2C) + m;
        tomba->z = U16_AT(c, 0x34) - (t >> 12);
        tomba->unk60 = 1;
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        if (f_TestWrappedAngleSide(tomba->rotY, (s16)g_ContactAngle_s32, 0) != 0) {
            /* This thing hits him (action 0x13). */
            if (actor->contactSide == 1) {
                if (tomba->state == 1 && tomba->subState != 0x13) {
                    s32 d = g_ContactAngle_s32;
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
                    s32 d2 = g_ContactAngle_s32;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = d2 >> 4;
                    g_ContactAngle_s32 = (g_ContactAngle_s32 - 0x400) & 0xFFF;
                    if (g_ContactAngle_s32 < 0x800) {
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

extern u8 D_800BFAD5;
static inline s32 inl_8010B8A0(Tomba *tomba, u8 *p) {
    s16 dx = tomba->x - U16_AT(p, 0x2C);
    s16 dz = tomba->z - U16_AT(p, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + 0x64) {
        return 0;
    }
    if ((u16)(tomba->y - S16_AT(p, 0x30) + (tomba->heightOffset + 0x32)) > tomba->height + 0x64) {
        return 0;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    return 1;
}
void f_HandleTombaEnemyWithWeaponContact(Tomba *tomba, Actor *actor) {
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        if (!(tomba->appearanceFlags & 0x200) && (actor->unk62 & 8)) {
            if (inl_8010B8A0(tomba, actor->parts[15]) && D_800BFAD5 == 0) {
                tomba->hitAngle = g_ContactAngle_s32 >> 4;
                f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
            }
        }
    } else {
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
    }
}

void f_HandleTombaSnowballContact(Tomba *tomba, Actor *actor) {
    s32 r;
    s32 x;
    s32 one;
    s32 *d;
    s32 t;
    s32 z;
    s32 u;
    s32 rs_l2; s32 w;
    if (g_ScriptedInteractionMode_u8 != 0) {
        if (f_TestActorCylinderOverlap() != 0) {
            actor->flags = 2;
            actor->state = 2;
            actor->subState = 2;
            actor->step = 0;
        }
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
    if (r < 0) {
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(actor, 1, 3, 0x1E);
        return;
    }
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (tomba->flags & 4) {
        return;
    }
    if (actor->animation != 0) {
        if (tomba->state == 1) {
            if (tomba->subState != 0x13) {
                rs_l2 = g_ContactAngle_s32;
                tomba->subState = 0x13;
                tomba->step = 0;
                tomba->subStep = 0;
                tomba->hitAngle = rs_l2 >> 4;
            }
        }
        actor->flags = 2;
        actor->state = 2;
        actor->subState = 2;
        actor->step = 0;
        actor->hitAngle = (g_ContactAngle_s32 + 0x800) >> 4;
        return;
    }
    one = 1;
    if (r == one) {
        if (tomba->airState & one) {
            return;
        }
        tomba->y = actor->y - (AS_U16(actor->heightOffset) + AS_U16(tomba->heightOffset));
        f_ApplyTombaSupportedContactState(tomba);
        return;
    }
    if (r & 2) {
        do {
            d = &g_ContactAngle_s32;
            x = (rcos(*d) * (tomba->radius + actor->radius)) >> 12;
            z = (rsin(*d) * (tomba->radius + actor->radius)) >> 12;
            tomba->x = actor->x + x;
            w = AS_U16(actor->z) - z;
            tomba->unk60 = one;
            t = *(s16 *)d;
            tomba->z = w;
            u = f_TestWrappedAngleSide(t, tomba->planeYaw, 1) + 2;
        } while (0);
        tomba->contactSide = u;
        actor->behaviour = u;
        if ((tomba->contactSide & 1) == tomba->facing && tomba->animation == 0xC6) {
            tomba->contactSide |= 8;
            actor->behaviour |= 8;
        }
    }
}

void f_HandleTombaAnemoneContact(Tomba *tomba, Actor *actor)
{
    u16 f = tomba->appearanceFlags;
    s32 r;

    if (f & 0x200) {
        return;
    }
    if (f & 0x8000) {
        f_ResolveTombaRadialContactAndSide(tomba, actor);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
    if (r < 0) {
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(actor, -0x7FFC, 0x10, 0x1E);
        return;
    }
    if (r == 1) {
        if (!(tomba->airState & 1)) {
            f_ApplyTombaSupportedContactState(tomba);
            POS_Y(tomba) = (actor->y - (actor->heightOffset + tomba->heightOffset)) << 16;
        }
    } else {
        if (!(tomba->flags & 4)) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
            tomba->x = (s16) (actor->x + temp_s0);
            tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
        }
        tomba->unk60 = 1;
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
    }
}

typedef struct { u8 pad[0x38]; u8 *p38; u8 pad2[0x24]; s16 st[48]; u8 *parts[5]; } Obj;
extern u8 *g_FileTableEntry33;
extern u8 *g_FileTableEntry34;
extern u8 *g_FileTableEntry35;
extern u16 D_801416BC[][4];
extern u16 D_801416E4[][4];
extern u16 D_8014170C[][4];
s32 f_ClassifyPartOffsetSphereContact(Tomba *tomba, Actor *actor, u8 *c, s32 mode)
{
    s16 dx = AS_U16(tomba->x) - (*(u16 *)(c + 0x2C) + AS_U16(actor->unk60));
    s16 dz = AS_U16(tomba->z) - (*(u16 *)(c + 0x34) + AS_U16(actor->unk64));
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 k;
    s16 y0;
    s16 t;

    if ((u16)d > AS_S16(tomba->radius) + 0x5A) {
        return -1;
    }
    dy = AS_U16(tomba->y) - (*(u16 *)(c + 0x30) + AS_U16(actor->unk62));
    h = AS_U16(tomba->heightOffset) + 0x5A;
    if ((u16)(dy + h) > AS_S16(tomba->height) + 0xB4) {
        return -1;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    y0 = dy;
    {
        s32 d2 = d - 0x5A;
        e = AS_U16(tomba->radius) - d2;
    }
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (AS_U16(tomba->height) - AS_U16(tomba->heightOffset)) + 0x5A;
    }
    t = h - dy;
    if (y0 < -((k = AS_U16(tomba->heightOffset)) / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    if (mode != 0) {
        return 3;
    }
    {
        u16 h2 = AS_U16(tomba->height);
        D_1F800253 = 4;
        AS_U16(tomba->y) = *(u16 *)(c + 0x30) + ((h2 - k) + 0x5A);
    }
    if (tomba->airState == 1 && AS_S16(tomba->velY) < 0) {
        AS_S16(tomba->velY) = 0;
    }
    return 3;
}

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern s32 SquareRoot0();
extern s32 ratan2();
extern s32 f_TestWrappedAngleSide();
void f_ResolveTombaSolidObjectContact(Tomba *tomba, Actor *actor)
{
    s16 dx, dz, dy, oy, hh, pen, ady;
    u16 r;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return;
    }
    dy = tomba->y - actor->y;
    {
    u16 bh = actor->heightOffset;
    u16 ah = tomba->heightOffset;
    hh = bh + ah;
    ady = dy;
    if ((u16)(dy + hh) > tomba->height + actor->height) {
        return;
    }
    if (dy < 0) {
        ady = -dy;
        pen = hh;
        oy = -hh;
    } else {
        pen = (actor->height - bh) + (tomba->height - ah);
        oy = pen;
    }
    }
    if (tomba->radius + actor->radius - (s16)r < pen - ady) {
        s32 ang = ratan2(-dz, dx);
        g_ContactAngle_s32 = ang;
        if (!(tomba->flags & 4)) {
            s32 v;
            dz = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
            v = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
            tomba->x = actor->x + dz;
            tomba->z = actor->z - (v >> 12);
        }
        tomba->unk60 = 1;
        tomba->contactSide = f_TestWrappedAngleSide(*(s16 *)&g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        return;
    }
    if (tomba->airState & 1) {
        return;
    }
    POS_Y(tomba) = (actor->y + oy) << 16;
    if ((s16)r < tomba->radius + actor->radius - 0x64) {
        if (tomba->airState == 0) {
            actor->onGround = 1;
            if (tomba->subState == 0x18) {
                tomba->onGround = 1;
                return;
            }
        } else {
            actor->onGround = 2;
            if (tomba->state < 2) {
                if (tomba->subState != 0x18) {
                    tomba->onGround = 1;
                    tomba->airState = 0;
                    {
                    u16 v = tomba->velY;
                    tomba->velY = 0;
                    tomba->unk148 = 0;
                    tomba->subState = 0x18;
                    tomba->step = 0xE;
                    tomba->subStep = 0;
                    tomba->unk50 = -v;
                    }
                }
                return;
            }
        }
    }
    f_ApplyTombaSupportedContactState(tomba);
}

extern u8 D_800BF81E;
static inline void inl_8010C320(Tomba *tomba, Actor *actor) {
    s32 *d = &g_ContactAngle_s32;
    s32 x = (rcos(*d) * (tomba->radius + actor->radius)) >> 12;
    s32 z = (rsin(*d) * (tomba->radius + actor->radius)) >> 12;
    tomba->x = actor->x + x;
    tomba->z = actor->z - z;
}
void f_HandleTombaKokkaBirdContact(Tomba *tomba, Actor *actor) {
    s32 f = 0;
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (tomba->flags >= 4) {
        return;
    }
    if (actor->subtype & 0x80) {
        if (f_ResolveTombaRadialContactAndSide(tomba, actor) != 0) {
            tomba->hitAngle = g_ContactAngle_s32 >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
        }
        return;
    }
    if (f_ClassifyPartOffsetSphereContact(tomba, actor, AS_S32(actor->parts[3]), 1) < 0) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        f = 1;
    }
    if (tomba->flags & 2) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        if (tomba->flags & 4) {
            return;
        }
        inl_8010C320(tomba, actor);
        return;
    }
    if (f == 0 && actor->unk7E != 0) {
        if (g_ScriptedInteractionMode_u8 != 0) {
            return;
        }
        D_800BF81E = 0;
        tomba->flags = 6;
        tomba->subState = 0x18;
        tomba->step = 4;
        actor->hitAngle = 3;
        AS_S32(actor->linked) = (s32)tomba;
        g_ActorLoopCount = 0;
        return;
    }
    tomba->hitAngle = g_ContactAngle_s32 >> 4;
    if (!(tomba->flags & 4)) {
        inl_8010C320(tomba, actor);
    }
    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
}

extern u8 D_8013FF3C[];
extern u8 g_Tomba[];
extern u8 D_8014190C[];
void f_HandleAttackOnKokkaBird(Tomba *tomba, Actor *actor) {
    s32 r = 0;
    s32 k;
    u8 v;

    if (D_800BF80D != 0) {
        return;
    }
    if (actor->subtype & 0x80) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        f_ApplyActiveColliderBlockingResponse(tomba, actor, r, 0x5);
        g_ActorLoopCount = 0;
        return;
    }
    if (f_ClassifyPartOffsetSphereContact(tomba, actor, actor->parts[3], 1) < 0) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        r = 1;
    }
    if (r == 0) {
        k = D_8013FF3C[tomba->variant];
        switch (tomba->variant) {
        case 0:
            k |= 2;
            break;
        case 1:
        case 4:
        case 7:
        case 10:
            k |= 1;
            break;
        default:
            k = 0;
            break;
        case 3:
            k |= 3;
            break;
        case 5:
        case 6:
            k |= 4;
            break;
        case 8:
        case 9:
            k |= 5;
            break;
        }
        r = k & 0xF;
        if (tomba->behaviour != 0) {
            k |= 8;
            r = k & 0xF;
        }
        if (r == 2) {
            v = actor->behaviour;
            if (v == r) {
                tomba->flags = v;
                tomba->hitAngle = v;
                tomba->state = v;
                tomba->subState = v;
                actor->hitAngle = v;
                AS_PTR(actor->linked) = tomba;
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    f_ApplyActiveColliderImpactResponse(tomba, actor, 0, 0);
    g_ActorLoopCount = 0;
}

extern u8 *D_1F800080_u8Ptr;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *f_FindConfiguredItemUseTargetInArea(void) {
    u8 **pp;
    Actor *p;
    Tomba *tomba = g_Tomba;
    pp = g_ActorListAPrevious;
    D_1F800080_u8Ptr = 0;
    for (g_ActorLoopCount = g_ActorListAPreviousCount; g_ActorLoopCount != 0;) {
        p = *pp++;
        g_ActorLoopCount--;
        if ((p->flags & 1) && p->allocClass == 9 && p->variant == 0x17 &&
            f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 3) != 0) {
            D_1F800080_u8Ptr = p;
            g_ActorLoopCount = 0;
            p->hitAngle = 2;
        }
    }
    if (D_1F800080_u8Ptr != 0) {
        return D_1F800080_u8Ptr;
    }
    {
        pp = g_ActorListBPrevious;
        for (g_ActorLoopCount = g_ActorListBPreviousCount; g_ActorLoopCount != 0;) {
            p = *pp++;
            g_ActorLoopCount--;
            if ((p->flags & 1) && p->variant == 0x49 &&
                f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 2) != 0) {
                g_ActorLoopCount = 0;
                D_1F800080_u8Ptr = p;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

s32 f_ClassifyTombaSolidObjectContact(a, b) u8 *a; u8 *b; {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 s, t, k, y;

    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return -1;
    }
    dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
    bh = U16_AT(b, 0x84); ah = U16_AT(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
    fail:
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (U16_AT(b, 0x86) - bh) + (U16_AT(a, 0x86) - ah);
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] = 1;
        f_ApplyTombaSupportedContactState(a);
        S32_AT(a, 0x30) = (S16_AT(b, 0x32) + f) << 16;
        return 2;
    }
    s = S16_AT(a, 0x80) + S16_AT(b, 0x80) - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(a[0] & 4)) {
            e = (rcos(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
            t = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + e;
            S16_AT(a, 0x36) = U16_AT(b, 0x36) - (t >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, S16_AT(a, 0x140), 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] = 1;
        f_ApplyTombaSupportedContactState(a);
        S32_AT(a, 0x30) = (S16_AT(b, 0x32) + f) << 16;
        return 2;
    }
    if (D_1F800098 == 0) {
        y = S16_AT(b, 0x32) + f;
        D_1F800253 = 4;
        S32_AT(a, 0x30) = y << 16;
        if (a[0x145] == 1 && S16_AT(a, 0x4A) < 0) {
            S16_AT(a, 0x4A) = 0;
        }
    }
    return 3;
}

void f_PushTombaInFrontOfSlope(Tomba *tomba, Actor *actor) {
    s16 dx, dz, dy, h, w, r;
    u16 d, ar, br;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    d = SquareRoot0(dx * dx + dz * dz);
    ar = tomba->radius; br = actor->radius;
    if (d > tomba->radius + actor->radius) {
        return;
    }
    dy = tomba->y - actor->y;
    h = actor->heightOffset + tomba->heightOffset;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return;
    }
    w = (ar + (actor->z + br)) - (actor->z - br - ar);
    r = w;
    if (dy < -400) {
        { s16 e = dy + 400; r = w - -(w * e) / h; }
    }
    __asm__ volatile("" ::: "memory");
    if (tomba->z < actor->z + actor->radius + tomba->radius - r) {
        return;
    }
    tomba->z = tomba->radius + (actor->z + actor->radius) - r;
    tomba->unk60 = 1;
    tomba->contactSide = 2;
    actor->hitAngle = 1;
}

/* Collision of Tomba with a flat plank that can be tilted along Z (c+0xC = its angle): he stands on it, hits
 * it from below or is stopped by its ends. */
void f_LandTombaOnTiltedPlank(Tomba *tomba, Actor *actor, u8 *c)
{
    volatile u16 off[2];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s32 mode;
    s16 v;
    s32 t, t2, ts, tc, lim, r;

    /* too far in X, Z or Y */
    if ((u16)(AS_U16(tomba->x) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    t = AS_U16(tomba->z) - U16_AT(c, 0x34);
    r = AS_U16(actor->radius);
    lim = actor->width;
    as = r + t;
    dx = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = AS_U16(tomba->y) - U16_AT(c, 0x30);
    ac = r + t2;
    dy = t2;
    /* (ts, tc) = the end of the plank */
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
    /* mode: 0 rather flat, 1 rather steep, 2 horizontal, 3 vertical */
    if ((s16)as < (s16)ac) {
        mode = 1;
    }
    if ((s16)as == 0) {
        mode = 3;
    } else if ((s16)ac == 0) {
        mode = 2;
    }
    /* the height (or Z) of the plank where Tomba is */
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
    /* flat: from above */
    if (!(mode & 1)) {
        s32 ay = tomba->y;
        s32 cy = S16_AT(c, 0x30);
        u16 ucy = U16_AT(c, 0x30);
        if (ay - 0x40 < cy - (s16)off[0]) {
            s32 k = (s16)off[0] + 0x40;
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
            actor->unk60 = dx;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->velX = 0;
            tomba->velZ = rcos(S16_AT(c, 0xC)) >> 4;
            tomba->velY = rsin(S16_AT(c, 0xC)) >> 4;
            tomba->targetYaw = U16_AT(c, 0xC);
            actor->onGround = 1;
        } else {
            /* from below */
            s32 k = (s16)off[0] - 0x40;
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
        /* steep: like a wall */
        s32 cx = S16_AT(c, 0x34);
        s32 ax = tomba->z;
        u16 ucx = U16_AT(c, 0x34);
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
extern u8 D_8013FF48[];
void f_HandleAttackOnTiltedPlank(Actor *actor, Actor *other, u8 *c)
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
            s32 cy, py, r, e, uf, cq;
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
            cq = cy - q;
            e = py - cq + 0x40;
            g = r + e;
            uf = (u16)g;
            g = AS_U16(actor->height);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            /* contactSide 0x10: it rests on the wall, so lift it. */
            if (actor->contactSide == 0x10) {
                if ((s16)py > (s16)cy - (s16)q) {
                    actor->y = cq + (g - r);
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
                    actor->y = cy + (g - r);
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
        v = D_8013FF48[actor->animation & 7];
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

extern u8 *D_1F800084_u8Ptr;
/* Can Tomba grab a plank that can be tilted (c+0xC = its angle) by its edge? Only from its end and looking
 * at it; 1 = yes. */
s32 f_FindTiltedPlankUnderHands(Tomba *tomba, u8 *b, u8 *c)
{
    volatile u16 w[3];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s16 mode;
    s32 t, t2, ts, tc, lim, r;

    /* too far in X, Z or Y */
    if ((u16)(AS_U16(tomba->supportX) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return 0;
    }
    t = AS_U16(tomba->supportZ) - U16_AT(c, 0x34);
    ac = U16_AT(b, 0x80);
    lim = S16_AT(b, 0x82);
    as = ac + t;
    dx = t;
    if ((u16)as > lim) {
        return 0;
    }
    t2 = AS_U16(tomba->supportY) - U16_AT(c, 0x30);
    ac = ac + t2;
    dy = t2;
    /* (ts, tc) = the end of the plank */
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
    /* mode: 0 rather flat, 1 rather steep, 2 horizontal, 3 vertical */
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
            return 0;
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
            return 0;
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
            return 0;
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
            return 0;
        }
        w[1] = 0;
        break;
    }
    /* only the flat ones, by their height at his hands */
    if (mode & 1) {
        return 0;
    }
    ac = AS_U16(tomba->supportY) - (U16_AT(c, 0x30) - w[2]) + 0x40;
    if ((u16)ac > 0x80) {
        return 0;
    }
    w[0] = as - w[0];
    /* near its end */
    if (w[0] >= 0x55) {
        goto ret0;
    }
    /* looking at it */
    if ((s16)dx < 0) {
        if (tomba->facing & 1) {
            return 0;
        }
    } else {
        /* He holds on to it. */
        if (!(tomba->facing & 1)) {
            return 0;
        }
    }
    b[0x29] = 1;
    S16_AT(b, 0x60) = dx;
    tomba->supportOffsetY = -0x20;
    if ((s16)dx > 0) {
        tomba->supportDistance = 0x1E - U16_AT(b, 0x80);
    } else {
        tomba->supportDistance = U16_AT(b, 0x80) - 0x1E;
    }
    D_1F800084_u8Ptr = c;
    D_1F800080_u8Ptr = b;
    tomba->supportKind = 8;
    g_ActorLoopCount = 0;
    return 1;
ret0:
    return 0;
}

extern s32 f_SelectTombaContactAnimation6AOr6C();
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
    if (tomba->interaction != 0 || tomba->health == 0) {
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
    if ((s16)r > actor->radius + tomba->radius - 0x14) {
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

void f_HandleTombaPushableContact(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        actor->hitAngle = 1;
        if (g_ScriptedInteractionMode_u8 == 0) {
            k = AS_U16(tomba->planeYaw) - 0x400;
            d = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4100;
                D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = AS_U16(tomba->planeYaw) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4200;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (tomba->radius + actor->radius + 0x50 >= D_1F80008C) {
            actor->hitAngle = 2;
            if (tomba->radius + actor->radius >= D_1F80008C && !(tomba->flags & 4)) {
                s32 x = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                s32 z = rsin(ang) * (tomba->radius + actor->radius);
                tomba->x = actor->x + x;
                tomba->z = actor->z - (z >> 12);
            }
        }
    }
}

extern s8 g_ActorLoopCount_u8[];
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
#define SCAN_LIST(e)                                     \
    {                                                    \
        u8 **m;                                          \
        u8 *o;                                           \
        *(u8 *)g_ActorLoopCount_u8 = g_ActorListACount;                        \
        m = g_ActorListA;                                  \
        while (*(u8 *)g_ActorLoopCount_u8 != 0) {                        \
            o = *m;                                      \
            (*(u8 *)g_ActorLoopCount_u8)--;                                \
            m++;                                         \
            if ((o[0] & 1) && o[2] == 8) {               \
                f_SnapActorOntoCylinderTop(e, o);                     \
            }                                            \
        }                                                \
    }
void f_DispatchContactsForPlayerActors(void) {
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
                    SCAN_LIST(e);
                }
                break;
            case 0:
            case 4:
                SCAN_LIST(e);
                break;
            }
        }
    }
}

extern s32 f_TestActorCylinderOverlap();
extern s32 f_TestTombaOverlapsEvilPig(u8 *a);
extern u8 *f_SpawnEvilPigBattleProjectile(u8 *a, s32 kind, s32 dir);
extern s32 rand();
void f_TestActorOnTiltedPlank(Actor *actor, Actor *other, u8 *c)
{
    volatile s32 q;
    s16 dx;
    s16 vx, vy;
    s16 t, ay;
    s32 d;
    s32 g, lim;
    s32 cy, py, ucy;

    if ((u16)(AS_U16(actor->x) - U16_AT(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = AS_U16(actor->z) - U16_AT(c, 0x34);
    g = AS_U16(other->radius);
    lim = other->width;
    t = g + d;
    do {
        dx = d;
    } while (0);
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
        q = (dx * vy) / vx;
    }
    py = actor->y;
    cy = S16_AT(c, 0x30);
    ucy = U16_AT(c, 0x30);
    if (py - 0x40 < cy - q) {
        s32 w, r, e, f, cmp;

        e = q + 0x40;
        f = cy - e;
        cmp = py + (actor->height - actor->heightOffset) < f;
        w = AS_U16(actor->height);
        r = AS_U16(actor->heightOffset);
        if (cmp) {
            return;
        }
        if (actor->velY < 0) {
            return;
        }
        {
            s32 qq = q;
            actor->onGround = 1;
            actor->y = ucy - (qq + 0x40) - (w - r);
        }
    } else {
        s32 r, cmp, e, f;

        e = q - 0x40;
        f = cy - e;
        cmp = f < py - actor->heightOffset;
        r = AS_U16(actor->heightOffset);
        if (cmp) {
            return;
        }
        if (actor->velY >= 0) {
            return;
        }
        {
            s32 qq = q;
            actor->onGround = 0x80;
            qq -= 0x40;
            actor->y = r + (ucy - qq);
        }
    }
}

s32 f_PushActorOutOfObject(Actor *actor, Actor *other)
{
    s16 dx = actor->x - other->x;
    s16 dz = actor->z - other->z;
    s32 d = SquareRoot0(dx * dx + dz * dz);

    if ((u16)d > actor->radius + other->radius) {
        return 0;
    }
    if ((u16)((actor->y - other->y) + (other->heightOffset + (actor->height - actor->heightOffset))) > actor->height + other->height) {
        return 0;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    if (actor->allocClass == 2) {
        actor->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, actor->unk60, 1) + 2;
    }
    {
        s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (actor->radius + other->radius)) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle_s32) * (actor->radius + other->radius);
        actor->x = (s16) (other->x + temp_s0);
        actor->z = (s16) (other->z - (temp_lo >> 0xC));
    }
    return 1;
}

void f_HandleAttackByWeaponKind(Tomba *tomba, Actor *actor)
{
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    if (actor->flags & 8) {
        f_ApplyActiveColliderImpactResponse(tomba, actor, 0, 0);
        return;
    }
    switch (tomba->variant) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(tomba, actor, 0, 0);
        actor->flags = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(tomba, actor, 0, 0);
        actor->flags = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(tomba, actor, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(tomba, actor, 0, 0);
        actor->flags = 2;
        tomba->hitAngle = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(tomba, actor, 0, 0);
        actor->flags = 2;
        break;
    }
}

static inline s32 e814_hit(Actor *actor, Actor *other)
{
    s16 dx = actor->x - (other->x + other->unk60);
    s16 dz = actor->z - (other->z + other->unk64);

    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 h;

    if (actor->radius + other->radius < d) {
        return 0;
    }
    h = actor->height;
    return (u16)((actor->y - (other->y + other->unk62)) + (other->heightOffset + (h - actor->heightOffset))) <= (s16)h + other->height;
}
/* Moves the actor out of the other one, to the side that was touched. */
void f_PushActorToContactSide(Actor *actor, Actor *other)
{
    if (e814_hit(actor, other)) {
        s16 ang;
        s32 t, u;
        if (other->contactSide == 0) {
            ang = actor->unk60;
        } else {
            ang = actor->unk60 + 0x800;
        }
        t = (rcos(ang) * (actor->radius + other->radius)) >> 12;
        u = rsin(ang) * (actor->radius + other->radius);
        actor->x = t + (other->x + other->unk60);
        { s32 w = u >> 12; actor->z = (other->z + other->unk64) - w; }
    }
}

extern u8 **g_ActorListB;
extern s16 g_ActorListBCount_s16;
extern s32 D_1F80008C_s32;
/* Contact between the actors of list A (the ones that move) and those of list B (the scenery). */
void f_DispatchTombaObjectContacts(void)
{
    u8 **l = g_ActorListA;
    u8 **m;
    Actor *a;
    Actor *b;
    s32 r;

    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *l;
        g_ActorLoopCount2--;
        l++;
        /* These do not touch the scenery. */
        if (a->variant == 0x34) {
            continue;
        }
        if (a->flags == 2) {
            continue;
        }
        if (a->flags & 8) {
            continue;
        }
        m = g_ActorListB;
        g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
        while (g_ActorLoopCount != 0) {
            b = *m;
            g_ActorLoopCount--;
            m++;
            if (!(b->flags & 1)) {
                continue;
            }
            /* the balls */
            if (a->variant == 0x1B) {
                switch (b->variant) {
                case 1:
                    f_PushActorOutsidePartCylinder(a, b, AS_S32(b->parts[0]));
                    break;
                case 18:
                case 24:
                case 31:
                case 45:
                case 64:
                case 73:
                    f_PushActorOutOfObject(a, b);
                    break;
                case 43:
                    if (f_ResolveActorPairCylinderContactClass(a, b, 3) >= 0) {
                        a->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, a->unk60, 1) + 2;
                    }
                    break;
                case 49: /* against a wall: r = 2 is on top of it */
                    r = f_ResolveActorPairCylinderContactClass(a, b, 4);
                    if (r < 0) {
                        break;
                    }
                    if (a->subtype == 4) {
                        if (r == 0) {
                            a->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, a->unk60, 1) + 2;
                            break;
                        }
                        if (r != 2) {
                            break;
                        }
                        if (D_1F80008C_s32 < a->radius + b->radius - 0x28) {
                            a->onGround = 1;
                            break;
                        }
                    }
                    a->contactSide = a->mirrored + 2;
                    break;
                case 68:
                    /* This one makes them disappear, unless Tomba is holding them. */
                    if (f_TestActorPairCylinderOverlap(a, b) != 0) {
                        if (g_Tomba[0x78] != 0 && a == *(u8 **)(g_Tomba + 0x10)) {
                            break;
                        }
                        if (a->state < 3) {
                            a->flags = 2;
                            a->state = 3;
                        }
                    }
                    break;
                }
            } else if (a->variant == 0x33) {
                /* a missile and what it breaks */
                if (b->variant == 0x45) {
                    if (f_TestActorPairCylinderOverlap(a, b) != 0) {
                        a->flags = 2;
                        a->state = 2;
                        a->subState = 3;
                        a->step = 0;
                        b->flags = 2;
                        b->state = 2;
                        b->subState = 0;
                    }
                }
            } else {
                /* the rest */
                switch (b->variant) {
                case 12:
                    if (a->variant == 0x27) {
                        f_PushActorToContactSide(a, b);
                    }
                    break;
                case 1:
                    f_PushActorOutsidePartCylinder(a, b, AS_S32(b->parts[0]));
                    break;
                case 8:
                    f_TestActorOnTiltedPlank(a, b, AS_S32(b->parts[0]));
                    break;
                case 49:
                    if (f_ResolveActorPairCylinderContactClass(a, b, 3) == 2) {
                        a->onGround = 1;
                    }
                    break;
                case 18:
                case 24:
                case 31:
                case 43:
                case 45:
                case 64:
                    f_ResolveActorPairContactMode1(a, b);
                    break;
                case 68:
                    if (f_TestActorPairCylinderOverlap(a, b) != 0) {
                        if (g_Tomba[0x78] != 0 && a == *(u8 **)(g_Tomba + 0x10)) {
                            break;
                        }
                        if (a->state < 3) {
                            a->flags = 2;
                            a->state = 3;
                        }
                    }
                    break;
                case 69:
                    if (a->variant == 0x1C && f_TestActorPairCylinderOverlap(a, b) != 0) {
                        a->flags = 2;
                        a->state = 2;
                        a->subState = 2;
                        a->step = 0;
                        a->hitAngle = g_ContactAngle_s32 >> 4;
                    }
                    break;
                }
            }
        }
    }
}

#define HIT(x) ((x)[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, *(s16 *)((x) + 0x60), 1) + 2)

static inline s32 hit3(Actor *actor, Actor *other, s32 n) {
    if (f_ResolveActorPairCylinderContactClass(actor, other, n) < 0) {
        return 0;
    }
    HIT((u8 *)actor);
    return 1;
}
/* Contact between the actors of list A, each pair once, by kind. */
void f_DispatchRanchActorPairContacts(void) {
    u8 **l;
    u8 **m;
    Actor *a;
    Actor *b;
    s32 r;

    u8 n = g_ActorListACount;
    g_ActorLoopCount2 = n;
    if (n >= 2) {
        l = g_ActorListA;
        g_ActorLoopCount2 = n - 1;
        /* a and each of the ones after it */
        while (g_ActorLoopCount2 != 0) {
            a = *l++;
            /* 2 and 7 = cannot be touched */
            if (a->flags != 2 && a->flags != 7) {
                g_ActorLoopCount = g_ActorLoopCount2;
                m = l;
                while (g_ActorLoopCount != 0) {
                    b = *m;
                    g_ActorLoopCount--;
                    m++;
                    if (b->flags != 2 && b->flags != 7) {
                        switch (a->variant) {
                        case 0x27:
                            if (b->variant == 0x30) {
                                f_PushActorOutOfObject(a, b);
                            }
                            break;
                        case 0x30:
                            if (b->variant == 0x27) {
                                f_PushActorOutOfObject(b, a);
                            }
                            break;
                        case 0x1C: /* hit by it, or on top of it */
                            if (b->variant == 0x2A) {
                                r = f_ResolveActorPairCylinderContactClass(a, b, 1);
                                if (r >= 0) {
                                    if (r == 0) {
                                        HIT((u8 *)a);
                                    } else if (r == 2) {
                                        a->onGround = 1;
                                    }
                                }
                            }
                            break;
                        case 0x2A:
                            if (b->variant == 0x1C) {
                                r = f_ResolveActorPairCylinderContactClass(b, a, 1);
                                if (r >= 0) {
                                    if (r == 0) {
                                        HIT((u8 *)b);
                                    } else if (r == 2) {
                                        b->onGround = 1;
                                    }
                                }
                            }
                            break;
                        case 0x1B: /* The balls stop against all of these. */
                            if (b->variant == 0x29) {
                                hit3(a, b, 3);
                            } else if (b->variant == 0x1B) {
                                if (hit3(a, b, 3)) {
                                    b->contactSide = a->contactSide;
                                }
                            } else if (b->variant == 0x11) {
                                hit3(a, b, 3);
                            } else if (b->variant == 8) {
                                hit3(a, b, 3);
                            }
                            break;
                        case 0x11:
                            if (b->variant == 0x1B) {
                                hit3(b, a, 3);
                            } else if (b->variant == 0x29) {
                                if (f_ResolveActorPairCylinderContactClass(b, a, 4) == 2) {
                                    b->onGround = 1;
                                }
                            }
                            break;
                        case 0x29: /* it carries what is on it */
                            switch (b->variant) {
                            case 0x1B:
                                hit3(b, a, 3);
                                break;
                            case 0x11:
                            case 8:
                                if (f_ResolveActorPairCylinderContactClass(a, b, 4) == 2) {
                                    a->onGround = 1;
                                }
                                break;
                            }
                            break;
                        case 8:
                            switch (b->variant) {
                            case 0xD:
                                if (a->flags == 5) {
                                    f_PushActorOutOfObject(b, a);
                                } else if (f_ResolveActorPairCylinderContactClass(b, a, 0) == 2) {
                                    b->onGround = 1;
                                }
                                break;
                            case 0x1B:
                                hit3(b, a, 3);
                                break;
                            case 0x29:
                                if (f_ResolveActorPairCylinderContactClass(b, a, 4) == 2) {
                                    b->onGround = 1;
                                }
                                break;
                            }
                            break;
                        case 0xD:
                            if (b->variant == 8) {
                                if (b->flags == 5) {
                                    f_PushActorOutOfObject(a, b);
                                } else if (f_ResolveActorPairCylinderContactClass(a, b, 0) == 2) {
                                    a->onGround = 1;
                                }
                            }
                            break;
                        }
                    }
                }
            }
            g_ActorLoopCount2--;
        }
    }
}

#define BF870 ((u8 *)&g_GameState)
static inline u8 *GS04(void)
{
    return (u8 *)&g_GameState;
}
/* Contact of Tomba with the actors of list A (the ones that move), by kind (variant). */
void f_DispatchTombaEnemyContacts(Tomba *tomba) {
    u8 **l = g_ActorListA;
    Actor *b;
    s32 r;
    s32 r2;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        /* cannot be touched */
        if (!(b->flags & 1)) {
            continue;
        }
        if (b->allocClass == 9) {
            if (!(AS_S16(tomba->appearanceFlags) & 0x8200)) {
                f_HandleTombaPushableContact(tomba, b);
            }
            continue;
        }
        switch (b->variant) {
        case 0xB:
            f_HandleTombaPushableContactUnlessHurt(tomba, b);
            break;
        case 8:
            f_ResolveTombaType8ActorContact(tomba, b);
            break;
        case 0x11:
            f_HandleTombaKokkaBirdContact(tomba, b);
            break;
        case 0x1C: /* A pig: he can jump on it (r = 3) and grab it. */
            r = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
            if (r < 0) {
                break;
            }
            if (tomba->supportKind == 0xC) {
                f_ResolveTombaActorImpactResponse(tomba, b, r, 4);
            } else if (b->behaviour == 1 && r == 3 && tomba->flags == 1) {
                if (tomba->health == 0) {
                    break;
                }
                if (g_ScriptedInteractionMode_u8 != 0) {
                    break;
                }
                if (tomba->appearanceFlags & 0x200) {
                    break;
                }
                tomba->flags |= 2;
                b->flags = 2;
                b->behaviour = 2;
                tomba->subState = 0x18;
                tomba->step = 0;
                tomba->subStep = 0;
            } else {
                f_ResolveTombaActorImpactResponse(tomba, b, r, 1);
            }
            g_ActorLoopCount = 0;
            break;
        case 0x27:
            f_ResolveTombaType7ActorContact(tomba, b);
            break;
        case 0x1B:
            f_HandleTombaSnowballContact(tomba, b);
            break;
        case 0xD:
            f_HandleTombaEnemyWithWeaponContact(tomba, b);
            break;
        case 0x28:
            if (f_ResolveTombaRadialContactAndSide(tomba, b) != 0) {
                tomba->hitAngle = g_ContactAngle_s32 >> 4;
                if (f_TryApplyTombaActorDamage(tomba, 0, 1, 1) != 0 && !(tomba->unk177 & 2) && (tomba->appearanceFlags & 0x30)) {
                    tomba->subState = 0;
                    tomba->step = 4;
                    tomba->subStep = 0;
                    tomba->flags |= 8;
                }
            }
            break;
        case 0x29: /* only marks that it is touched */
            if (f_ResolveTombaActorCylinderImpact(tomba, b) != 0) {
                b->behaviour = 1;
            }
            break;
        case 0x2A:
            f_HandleTombaAnemoneContact(tomba, b);
            break;
        case 0x30:
            if (tomba->appearanceFlags & 0x200) {
                break;
            }
            /* behaviour != 0: it pushes him away instead */
            if (b->behaviour != 0) {
                if (f_TestActorCylinderOverlap(tomba, b) != 0 && tomba->state == 1 && tomba->subState != 0x13) {
                    s32 t = g_ContactAngle_s32;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = t >> 4;
                }
            } else {
                f_ResolveTombaConfiguredActorContact(tomba, b, 2);
            }
            break;
        case 0x31: /* These hurt. */
            if (tomba->appearanceFlags & 0x200) {
                break;
            }
            if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                tomba->hitAngle = g_ContactAngle_s32 >> 4;
                f_TryApplyTombaActorDamage(tomba, b, 1, 0);
                b->hitAngle = 1;
            }
            break;
        case 0x43:
            if (tomba->appearanceFlags & 0x200) {
                break;
            }
            if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                tomba->hitAngle = g_ContactAngle_s32 >> 4;
                /* The one with flags & 8 does not disappear when it hits him. */
                if (b->flags & 8) {
                    if (GS04()[0x265] == 0) {
                        f_TryApplyTombaActorDamage(tomba, b, 1, 1);
                    }
                } else {
                    if (GS04()[0x265] == 0) {
                        f_TryApplyTombaActorDamage(tomba, b, 1, 0);
                    }
                    b->flags = 2;
                    b->state = 2;
                    b->subState = 2;
                    b->step = 0;
                }
            }
            break;
        case 0x34: /* it tilts the ground under his feet */
            r2 = f_ClassifyTombaSolidObjectContact(tomba, b);
            if (r2 >= 0 && (GS04()[0x19A] & 0xF) >= 2) {
                if (r2 == 1) {
                    tomba->targetYaw = -0x300;
                } else {
                    tomba->targetYaw = -0x100;
                    tomba->contactAction = 0xA;
                }
            }
            break;
        case 0x33:
            f_ResolveObjectContact(tomba, b);
            break;
        case 0x23:
            f_HandleTombaPausingEnemyContact(tomba, b, 1);
            break;
        case 0x24:
        case 0x25:
            f_HandleTombaPausingEnemyContact(tomba, b, 0);
            break;
        case 0x4E:
            if (f_ResolveTombaActorCylinderSupport(tomba, b) == 2 && !(tomba->appearanceFlags & 0x200)) {
                tomba->hitAngle = g_ContactAngle_s32 >> 4;
                f_TryApplyTombaActorDamage(tomba, b, 1, 1);
            }
            break;
        case 0x26:
        case 0x47:
        case 0x56:
        case 0xCF:
            f_ResolveTombaConfiguredActorContact(tomba, b, 0);
            break;
        }
    }
}

extern u8 g_ActorListBCount;
extern s32 f_ResolveTombaIcePartContact();
extern s32 f_ResolveActorAgainstPartCylinderContact();
extern s32 f_ArmTombaFacingInteraction44();
extern void f_LandTombaOnTiltedPlank();
extern s32 f_LandTombaOnPartCylinder();
extern s32 f_ResolveTombaPlaneTransitionActorContact();
extern s32 f_TestAndMarkTombaActorCylinderOverlap();
extern s32 f_ResolveTombaSolidCylinderContact();
extern s32 f_ClassifyTombaSolidObjectContact();
extern s32 f_ResolveTombaType12ActorContact();
extern s32 f_ResolveTombaRadialContactAndSide();
extern void f_ResolveTombaSolidObjectContact();
extern void f_MarkActorOnTombaRadialContact();
extern void f_PushTombaInFrontOfSlope();
extern void f_ResolveTombaType65ActorContact();
extern s32 f_ArmTombaFacingInteraction45();
/* f_GrabSupportWhileSliding, inlined */
static inline void Grab(Tomba *tomba, Actor *actor)
{
    s32 r = f_ResolveActorAgainstPartCylinderContact(tomba, actor, AS_S32(actor->parts[0]));

    if (r == 1 && g_ScriptedInteractionMode_u8 == 0 && tomba->contactAction == 8 && (tomba->appearanceFlags & 0x30)) {
        if (tomba->facing == (tomba->contactSide & 1)) {
            tomba->supportOffsetY = 0x28;
            tomba->supportDistance = actor->radius + tomba->radius - 0xC;
            tomba->supportKind = r;
            tomba->unk15C = 0;
            AS_S32(tomba->supportTarget) = (s32)actor;
            AS_S32(tomba->linked) = AS_S32(actor->parts[0]);
            tomba->airState = 0;
            tomba->unk144 = 0;
            tomba->speed = 0;
            tomba->subState = 4;
            tomba->step = 0;
            tomba->subStep = 0;
            g_SceneState_u8Array[0x16] = 0;
            f_PlaySoundEffect(5, 0, 0);
            g_ActorLoopCount = 0;
        } else if (tomba->facing == 0) {
            tomba->speed = 0x1400;
        } else {
            tomba->speed = -0x1400;
        }
    }
}
/* Contact of Tomba with the actors of list B (the scenery), by kind (variant). */
void f_DispatchTombaSceneryContacts(Tomba *tomba)
{
    Actor *b;
    u8 **p;
    s32 r;

    p = g_ActorListB;
    for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
        b = *p;
        g_ActorLoopCount--;
        p++;
        /* cannot be touched */
        if (!(b->flags & 1)) continue;
        switch (b->variant) {
        case 3:
            f_ResolveTombaIcePartContact(tomba, b, AS_S32(b->parts[0]));
            break;
        case 1:
            Grab(tomba, b);
            break;
        case 14: /* things he can use */
        case 15:
        case 57:
            f_ArmTombaFacingInteraction44(tomba, b);
            break;
        case 8:
            f_LandTombaOnTiltedPlank(tomba, b, AS_S32(b->parts[0]));
            break;
        case 17:
            f_LandTombaOnPartCylinder(tomba, b, AS_S32(b->parts[0]));
            break;
        case 12:
            f_ResolveTombaPlaneTransitionActorContact(tomba, b);
            break;
        case 68: /* inside a building it keeps him above it */
            if (b->flags & 2) break;
            if (f_TestActorCylinderOverlap(tomba, b) == 0) break;
            if (g_SceneState_u8Array[0xE] == 0 || tomba->supportKind == 4) {
                b->onGround = 1;
                break;
            }
            if (b->y > tomba->y) {
                tomba->y = b->y;
            }
            break;
        case 24:
            f_TestAndMarkTombaActorCylinderOverlap(tomba, b);
            break;
        case 45: /* Things that can be pushed: only facing them and pushing. */
            if (f_ResolveTombaSolidCylinderContact(tomba, b) != 1) break;
            if ((tomba->contactSide & 1) != tomba->facing) break;
            if (tomba->animation != 0xC6) break;
            b->contactSide = tomba->contactSide;
            tomba->contactSide |= 8;
            break;
        case 43: /* It tilts the ground under his feet: he slides to one side. */
            r = f_ClassifyTombaSolidObjectContact(tomba, b);
            if (r < 0) break;
            if (r == 1) {
                if (tomba->contactSide & 1) {
                    tomba->targetYaw = 0x300;
                } else {
                    tomba->targetYaw = -0x300;
                }
                break;
            }
            if (b->subtype == 8) {
                tomba->targetYaw = 0x100;
            } else if (b->subtype == 6) {
                tomba->targetYaw = -0x100;
            } else if (f_TestWrappedAngleSide(*(s16 *)&g_ContactAngle_s32, tomba->planeYaw, 1) != 0) {
                tomba->targetYaw = 0x100;
            } else {
                tomba->targetYaw = -0x100;
            }
            tomba->contactAction = 0xA;
            break;
        case 18:
        case 37:
            f_ResolveTombaType12ActorContact(tomba, b);
            break;
        case 53:
            f_ResolveTombaRadialContactAndSide(tomba, b);
            break;
        case 49:
            f_ResolveTombaSolidObjectContact(tomba, b);
            break;
        case 31:
        case 46:
        case 73:
            f_MarkActorOnTombaRadialContact(tomba, b);
            break;
        case 64:
            f_PushTombaInFrontOfSlope(tomba, b);
            break;
        case 69:
            r = f_ResolveTombaSolidCylinderContact(tomba, b);
            if (r < 0) break;
            if (r != 1) break;
            b->behaviour = tomba->contactSide;
            if (b->behaviour & 1) break;
            if ((tomba->contactSide & 1) != tomba->facing) break;
            if (tomba->animation != 0xC6) break;
            tomba->contactSide |= 8;
            b->behaviour |= 8;
            g_SceneState_u8Array[0x16] = 0;
            break;
        case 101:
            f_ResolveTombaType65ActorContact(tomba, b);
            break;
        case 75:
            f_ArmTombaFacingInteraction45(tomba, b);
            break;
        }
    }
}

extern s16 g_ActorListACount_s16;
extern u8 *g_ActiveWorldActors;
/* f_HandleAttackOnShieldedObject, inlined */
static inline void inl_80110BD0(Tomba *tomba, Actor *actor)
{
    if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        if (actor->flags & 4) {
            f_ApplyActiveColliderImpactResponse(tomba, actor, 0, 0);
            actor->hitAngle = 4;
            return;
        }
        if (!(f_ApplyActiveColliderBlockingResponse(tomba, actor, 0, 0) & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}
/* Contact of the weapons and thrown things with the actors of list A, by kind (variant). */
void f_DispatchAttackObjectContacts(void)
{
    Tomba *tomba;
    u8 **p;
    Actor *b;

    if (g_ActorListACount_s16 == 0) {
        return;
    }
    for (tomba = g_ActiveWorldActors; tomba != NULL; tomba = tomba->next) {
        /* only the ones that have not hit anything yet */
        if ((tomba->flags & 1) && tomba->hitAngle == 0) {
            p = g_ActorListA;
            g_ActorLoopCount = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(tomba, b, 0x100);
                        break;
                    case 17:
                        f_HandleAttackOnKokkaBird(tomba, b);
                        break;
                    case 28:
                        f_ResolveActiveColliderConfiguredStaticContact(tomba, b, 2);
                        break;
                    case 39:
                        f_ResolveActiveColliderConfiguredStaticContact(tomba, b, 1);
                        break;
                    case 13:
                        f_ResolveActiveColliderStaticActorContact(tomba, b, 0);
                        break;
                    case 27: /* a rolling ball: some weapons bounce off it, the others hit it */
                        if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                            switch (tomba->variant) {
                            case 0:
                            case 1:
                            case 3:
                            case 7:
                                f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 0);
                                b->flags = 2;
                                g_ActorLoopCount = 0;
                                break;
                            case 2:
                            case 4:
                            case 5:
                            case 6:
                            case 10:
                                f_ApplyActiveColliderImpactResponse(tomba, b, 0, 0);
                                g_ActorLoopCount = 0;
                                break;
                            case 8:
                                do {
                                    f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 0);
                                    b->flags = 2;
                                    tomba->hitAngle = 2;
                                } while (0);
                                g_ActorLoopCount = 0;
                                break;
                            case 9:
                                f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 0);
                                b->flags = 2;
                                break;
                            }
                        }
                        break;
                    case 40: /* The answer depends on what it is doing. */
                        if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                            if (b->behaviour != 0) {
                                f_ApplyActiveColliderImpactResponse(tomba, b, 0, 0);
                            } else {
                                f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 5);
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 41:
                        inl_80110BD0(tomba, b);
                        break;
                    case 49:
                        if (f_TestActorCylinderOverlap(tomba, b) != 0) {
                            s32 r = f_ApplyActiveColliderBlockingResponse(tomba, b, 0, 0);
                            b->hitAngle = 2;
                            if (!(r & 0x80)) {
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 52:
                        f_ResolveActiveColliderStaticActorContact(tomba, b, 1);
                        break;
                    case 67:
                        f_HandleAttackByWeaponKind(tomba, b);
                        break;
                    case 35:
                    case 36:
                    case 37:
                        f_ApplyActiveColliderImpactIfVulnerable(tomba, b);
                        break;
                    case 42:
                    case 48:
                    case 51:
                        f_ResolveActiveColliderActorContact(tomba, b, 0);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 *D_800E7FD8;
extern s32 f_TestActorAgainstPartCylinderBounds();
extern s32 f_ApplyActiveColliderImpactResponse();
extern s32 f_TestActorAgainstPartCylinderOverlap();
extern s32 f_ResolveActiveColliderConfiguredPartContact();
extern void f_HandleAttackOnTiltedPlank();
extern s32 f_ResolveActiveColliderOffsetActorContact();
extern s32 f_ApplyActiveColliderBlockingResponse();
extern void f_ResolveActiveColliderType65Contact();
extern s32 f_ResolveActiveColliderActorContact();
/* f_HandleAttackOnKujaraPart, inlined */
static inline s32 Hit1(Actor *actor, Actor *other, u8 *c)
{
    u8 *p = (u8 *)&actor->unk60;
    s32 r;
    s32 s;
    s32 t;

    if (f_TestActorAgainstPartCylinderOverlap(actor, other, c) == 0) {
        return 0;
    }
    if (other->subtype >= 0x62) {
        r = f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    } else {
        if (actor->contactSide == 0x10) {
            s = (rcos(*(s16 *)(p + 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            t = (rsin(*(s16 *)(p + 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            actor->x = *(s16 *)(c + 0x2C) + s;
            actor->z = *(s16 *)(c + 0x34) - t;
        }
        r = f_ApplyActiveColliderImpactResponse(actor, other, c, 0x1200);
    }
    if (other->subtype != 3) {
        other->hitAngle = 1;
    } else if (r == 0) {
        other->hitAngle = 1;
    }
    g_ActorLoopCount = 0;
    return 1;
}
/* f_HandleAttackOnFreezable, inlined */
static inline void Hit55(Actor *actor, Actor *other)
{
    s32 k;
    s32 v;

    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        return;
    }
    k = D_8013FF3C[actor->variant];
    switch (actor->variant) {
    case 0:
        k |= 2;
        break;
    case 1:
    case 4:
    case 7:
    case 10:
        k |= 1;
        break;
    case 2:
    default:
        k = 0;
        break;
    case 3:
        k |= 3;
        break;
    case 5:
    case 6:
        k |= 4;
        break;
    case 8:
    case 9:
        k |= 5;
        break;
    }
    v = k & 0xF;
    if (actor->behaviour != 0) {
        k |= 8;
        v = k & 0xF;
    }
    if (v == 2) {
        actor->flags = v;
        actor->state = v;
        actor->subState = v;
        AS_PTR(other->linked) = actor;
        other->state = v;
        other->subState = 0;
        other->step = 0;
    }
    g_ActorLoopCount = 0;
}
/* f_BlockAttackAndMark, inlined */
static inline void Hit43(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0) & 0x80) {
            actor->hitAngle = 2;
        }
        g_ActorLoopCount = 0;
    }
}
void f_DispatchAttackSceneryContacts(void)
{
    Actor *a;
    Actor *b;
    u8 **p;
    s32 r;

    if (*(s16 *)&g_ActorListBCount == 0) return;
    for (a = g_ActiveWorldActors; a != 0; a = a->next) {
        if (!(a->flags & 1)) continue;
        if (a->hitAngle != 0) continue;
        p = g_ActorListB;
        for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
            b = *p;
            g_ActorLoopCount--;
            p++;
            if (!(b->flags & 1)) continue;
            switch (b->variant) {
            case 3:
                if (f_TestActorAgainstPartCylinderBounds(a, b, AS_S32(b->parts[0])) != 0) {
                    f_ApplyActiveColliderImpactResponse(a, b, AS_S32(b->parts[0]), 0x400);
                    {
                        s32 t = g_ContactAngle_s32;
                        b->hitAngle = 1;
                        b->animation = t >> 4;
                    }
                    if (a->behaviour != 0) b->hitAngle = 0x81;
                    g_ActorLoopCount = 0;
                }
                break;
            case 1:
                if (a->variant != 0 && b == D_800E7FD8) break;
                Hit1(a, b, b->parts[0]);
                break;
            case 17:
                f_ResolveActiveColliderConfiguredPartContact(a, b, AS_S32(b->parts[0]), 0x200);
                break;
            case 8:
                f_HandleAttackOnTiltedPlank(a, b, AS_S32(b->parts[0]));
                break;
            case 12:
                f_ResolveActiveColliderOffsetActorContact(a, b);
                break;
            case 43:
                Hit43(a, b);
                break;
            case 55:
                Hit55(a, b);
                break;
            case 64:
                if (f_TestActorCylinderOverlap(a, b) != 0) {
                    f_ApplyActiveColliderBlockingResponse(a, b, 0, 5);
                    g_ActorLoopCount = 0;
                }
                break;
            case 69:
                if (f_TestActorCylinderOverlap(a, b) != 0) {
                    r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                    b->hitAngle = 1;
                    if (!(r & 0x80)) {
                        g_ActorLoopCount = 0;
                    }
                }
                break;
            case 101:
                f_ResolveActiveColliderType65Contact(a, b);
                break;
            case 18:
            case 37:
            case 49:
            case 73:
                f_ResolveActiveColliderActorContact(a, b, 0);
                break;
            }
        }
    }
}

extern s16 g_ScriptedButtonsPressed;
extern s16 g_ScriptedButtonsHeld;
/* Looks for an actor that Tomba can hold on to or stand on. */
u8 *f_FindTombaSupportActor(Tomba *tomba)
{
    u8 **l = g_ActorListBPrevious;
    u8 *b;

    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 1:
                if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
                    b[0x29] = 1;
                    tomba->supportDistance = *(u16 *)(b + 0x80) + tomba->radius - 12;
                    if (b[3] == 0x63) {
                        g_ScriptedInteractionMode_u8 = 2;
                        tomba->state = 4;
                        tomba->supportKind = 1;
                        g_ScriptedButtonsPressed = 0;
                        g_ScriptedButtonsHeld = 0;
                    } else if (b[3] == 0 || b[3] == 0x62) {
                        tomba->supportKind = 1;
                    } else {
                        tomba->supportKind = 9;
                    }
                    tomba->unk15C = 0;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                }
                break;
            case 17:
                if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
                    b[0x29] = 1;
                    tomba->supportKind = 3;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                }
                break;
            case 8:
                f_FindTiltedPlankUnderHands(tomba, b, *(void **)(b + 0xC0));
                break;
            case 53:
                if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
                    s16 t;

                    D_800BF81E = 0;
                    b[0x29] = 1;
                    t = *(u16 *)(b + 0x80) + tomba->radius - 12;
                    tomba->supportKind = 0x81;
                    tomba->unk15C = 0;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                    tomba->supportDistance = t;
                }
                break;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern u8 g_InsideWeaponlessInterior;
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void) {
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    switch (g_Tomba[0]) {
    case 8:
        f_ResolveTombaClass5ActorContacts(tomba);
        break;
    default:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        f_ResolveTombaClass5ActorContacts(tomba);
        f_DispatchTombaEnemyContacts(tomba);
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            f_DispatchTombaSceneryContacts(tomba);
        }
    case 0:
    case 6:
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    f_DispatchContactsForPlayerActors();
    f_DispatchTombaObjectContacts();
    f_DispatchRanchActorPairContacts();
    if (g_InsideWeaponlessInterior) {
        f_ClampCameraInInterior(tomba);
    } else if (g_ScriptedInteractionMode_u8 == 0) {
        f_CheckTombaAreaExit(tomba);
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

void f_LowerTombaUnderObject(u8 *a0, u8 *a1)
{
    u8 *b = a1;
    u8 *a = a0;
    if (!(b[0] & 2) && f_TestActorCylinderOverlap() != 0) {
        if (g_InsideWeaponlessInterior == 0 || a[0x164] == 4) {
            b[0x29] = 1;
            return;
        }
        if (*(s16 *)(b + 0x32) > *(s16 *)(a + 0x32)) {
            *(s16 *)(a + 0x32) = *(s16 *)(b + 0x32);
        }
    }
}

void f_ApplyAttackToRanchAnimal(Actor *actor, Actor *other)
{
    switch (actor->variant) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        actor->hitAngle = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        break;
    }
}

void f_CheckAreaExitOrClampCamera(void) {
    if (g_InsideWeaponlessInterior != 0) {
        f_ClampCameraInInterior();
        return;
    }
    if (*(u8 *)0x1F800137 == 0) {
        ((void (*)())f_CheckTombaAreaExit)();
    }
}

void f_HandleAttackHitOnObject(Actor *actor, Actor *other) {
    s32 r;

    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        r = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        other->hitAngle = 1;
        if (!(r & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

/* Tests the target actor's primary part with the resident impact solver. On contact it applies impact, records
 * facing and front/back contact class, and stops the candidate scan. */
void f_ResolveActorPairImpactContact(Actor *actor, Actor *other)
{
    s32 v;

    if (f_TestActorAgainstPartCylinderBounds(actor, other, other->parts[0]) != 0) {
        f_ApplyActiveColliderImpactResponse(actor, other, other->parts[0], 0x400);
        v = g_ContactAngle_s32;
        other->hitAngle = 1;
        other->animation = v >> 4;
        if (actor->behaviour != 0) {
            other->hitAngle = 0x81;
        }
        g_ActorLoopCount = 0;
    }
}

void f_BlowTombaAwayByContact(Tomba *tomba, Actor *actor)
{
    if (f_ResolveTombaRadialContactAndSide(tomba, actor) != 0) {
        tomba->hitAngle = g_ContactAngle_s32 >> 4;
        if (f_TryApplyTombaActorDamage(tomba, 0, 1, 1) != 0 && !(tomba->unk177 & 2) && (tomba->appearanceFlags & 0x30)) {
            tomba->subState = 0;
            tomba->step = 4;
            tomba->subStep = 0;
            tomba->flags |= 8;
        }
    }
}

void f_HandleAttackOnRanchAnimal(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    switch (actor->variant) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        actor->hitAngle = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->flags = 2;
        break;
    }
}

void f_HandleAttackOnShieldedObject(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (other->flags & 4) {
            f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
            other->hitAngle = 4;
            return;
        }
        if (!(f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0) & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

void f_HandleAttackOnBreakable(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (other->behaviour != 0) {
            f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        } else {
            f_ApplyActiveColliderBlockingResponse(actor, other, 0, 5);
        }
        g_ActorLoopCount = 0;
    }
}

void f_HandleTombaPushesObjectSide(Tomba *tomba, Actor *actor)
{
    s32 r = f_ResolveTombaSolidCylinderContact(tomba, actor);
    u8 v;

    if (r < 0) {
        return;
    }
    if (r == 1) {
        actor->behaviour = v = tomba->contactSide;
        if (!(v & 1)) {
            if ((tomba->contactSide & 1) == tomba->facing && tomba->animation == 0xC6) {
                tomba->contactSide |= 8;
                actor->behaviour |= 8;
                D_800BF81E = 0;
            }
        }
    }
}

extern s16 g_ContactAngle_s16;
void f_HandleTombaSlidingContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaSolidObjectContact(tomba, actor);

    if (r < 0) {
        return;
    }
    if (r == 1) {
        if (tomba->contactSide & 1) {
            tomba->targetYaw = 0x300;
        } else {
            tomba->targetYaw = -0x300;
        }
        return;
    }
    if (actor->subtype == 8) {
        tomba->targetYaw = 0x100;
    } else if (actor->subtype != 6 && f_TestWrappedAngleSide(g_ContactAngle_s16, tomba->planeYaw, 1) != 0) {
        tomba->targetYaw = 0x100;
    } else {
        tomba->targetYaw = -0x100;
    }
    tomba->contactAction = 0xA;
}

extern u8 D_800BFA0A;
void f_HandleTombaSlidingContactAfterQuest(void *arg0) {
    s32 temp_v0;

    temp_v0 = f_ClassifyTombaSolidObjectContact();
    if ((temp_v0 >= 0) && ((u32) (D_800BFA0A & 0xF) >= 2U)) {
        if (temp_v0 == 1) {
            S16_AT(arg0, 0x142) = -0x300;
            return;
        }
        S16_AT(arg0, 0x142) = -0x100;
        S8_AT(arg0, 0x16A) = 0xA;
    }
}

extern s32 f_ClassifyTombaActorCylinderContact();
void f_HandleTombaKujaraContact(Tomba *tomba, Actor *actor) {
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        return;
    }
    if (tomba->supportKind == 0xC) {
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 4);
    } else if (actor->behaviour == 1 && r == 3 && tomba->flags == 1) {
        if (tomba->health == 0) {
            return;
        }
        if (g_ScriptedInteractionMode_u8 != 0) {
            return;
        }
        if (tomba->appearanceFlags & 0x200) {
            return;
        }
        tomba->flags |= 2;
        actor->flags = 2;
        actor->behaviour = 2;
        tomba->subState = 0x18;
        tomba->step = 0;
        tomba->subStep = 0;
    } else {
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
    }
    g_ActorLoopCount = 0;
}

void f_BlockAttackByObject(Actor *actor, M2C_UNK arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        f_ApplyActiveColliderBlockingResponse(actor, arg1, 0, 5);
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void f_HandleAttackOnFreezable(u8 *a, u8 *b)
{
    s32 k;
    s32 v;

    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    k = D_8013FF3C[a[2]];
    switch (a[2]) {
    case 0:
        k |= 2;
        break;
    case 1:
    case 4:
    case 7:
    case 10:
        k |= 1;
        break;
    case 2:
    default:
        k = 0;
        break;
    case 3:
        k |= 3;
        break;
    case 5:
    case 6:
        k |= 4;
        break;
    case 8:
    case 9:
        k |= 5;
        break;
    }
    v = k & 0xF;
    if (a[0x5E] != 0) {
        k |= 8;
        v = k & 0xF;
    }
    if (v == 2) {
        a[0] = v;
        a[4] = v;
        a[5] = v;
        *(u8 **)(b + 0x10) = a;
        b[4] = v;
        b[5] = 0;
        b[6] = 0;
    }
    g_ActorLoopCount = 0;
}

void f_BlockAttackAndMark(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0) & 0x80) {
            actor->hitAngle = 2;
        }
        g_ActorLoopCount = 0;
    }
}

void f_HurtTombaByObject(Tomba *tomba, Actor *actor) {
    if (!(tomba->appearanceFlags & 0x200) && f_TestActorCylinderOverlap(tomba, actor) != 0) {
        tomba->hitAngle = g_ContactAngle_s32 >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        actor->hitAngle = 1;
    }
}

void f_BlockAttackAndMarkObject(Actor *actor, Actor *other) {
    s32 r;

    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        r = f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->hitAngle = 2;
        if (!(r & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

void f_HandleTombaPushesObject(void *arg0, void *arg1) {
    u8 temp_a0;

    if (f_ResolveTombaSolidCylinderContact() == 1) {
        temp_a0 = U8_AT(arg0, 0x5F);
        if (((temp_a0 & 1) == U8_AT(arg0, 0x147)) && (U8_AT(arg0, 0x46) == 0xC6)) {
            U8_AT(arg1, 0x5F) = temp_a0;
            U8_AT(arg0, 0x5F) = (u8) (U8_AT(arg0, 0x5F) | 8);
        }
    }
}

void f_AttachTombaToPoleSupport(Tomba *tomba, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, *(void **)(b + 0xC0)) != 0) {
        b[0x29] = 1;
        tomba->supportDistance = *(u16 *)(b + 0x80) + tomba->radius - 12;
        if (b[3] == 0x63) {
            g_ScriptedInteractionMode_u8 = 2;
            tomba->state = 4;
            tomba->supportKind = 1;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        } else if (b[3] == 0 || b[3] == 0x62) {
            tomba->supportKind = 1;
        } else {
            tomba->supportKind = 9;
        }
        tomba->unk15C = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}

void f_AttachTombaToSupportKind81(Tomba *tomba, u8 *b) {
    s16 t;

    if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, PTR_AT(b, 0xC0)) != 0) {
        D_800BF81E = 0;
        b[0x29] = 1;
        t = S16_AT(b, 0x80) + tomba->radius;
        tomba->supportKind = 0x81;
        tomba->unk15C = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t - 0xC;
    }
}

void f_GrabSupportWhileSliding(Tomba *tomba, Actor *actor)
{
    s32 r = f_ResolveActorAgainstPartCylinderContact(tomba, actor, AS_S32(actor->parts[0]));

    if (r == 1 && g_ScriptedInteractionMode_u8 == 0 && tomba->contactAction == 8 && (tomba->appearanceFlags & 0x30)) {
        if (tomba->facing == (tomba->contactSide & 1)) {
            tomba->supportOffsetY = 0x28;
            tomba->supportDistance = actor->radius + tomba->radius - 0xC;
            tomba->supportKind = r;
            tomba->unk15C = 0;
            tomba->supportTarget = actor;
            AS_S32(tomba->linked) = AS_S32(actor->parts[0]);
            tomba->airState = 0;
            tomba->subState = 4;
            tomba->unk144 = 0;
            tomba->speed = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            D_800BF81E = 0;
            f_PlaySoundEffect(5, 0, 0);
            g_ActorLoopCount = 0;
        } else if (tomba->facing == 0) {
            tomba->speed = 0x1400;
        } else {
            tomba->speed = -0x1400;
        }
    }
}

s32 f_TestModelPartContact(Tomba *tomba, Actor *actor) {
    return f_LandTombaOnPartCylinder(tomba, actor, AS_S32(actor->parts[0]));
}

void f_HandleTombaObjectContactByState(Tomba *tomba, Actor *actor)
{
    if (!(tomba->appearanceFlags & 0x200)) {
        if (actor->behaviour != 0) {
            if (f_TestActorCylinderOverlap(tomba, actor) != 0 && tomba->state == 1 && tomba->subState != 0x13) {
                s32 v = g_ContactAngle_s32;
                tomba->subState = 0x13;
                tomba->step = 0;
                tomba->subStep = 0;
                tomba->hitAngle = v >> 4;
            }
        } else {
            f_ResolveTombaConfiguredActorContact(tomba, actor, 2);
        }
    }
}

void f_HurtTombaBySolidObjectTouch(Tomba *tomba, Actor *actor) {
    if (f_ResolveTombaActorCylinderSupport(tomba, actor) == 2 && !(tomba->appearanceFlags & 0x200)) {
        tomba->hitAngle = g_ContactAngle_s32 >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
    }
}

s32 f_HandleAttackOnKujaraPart(Actor *actor, Actor *other, u8 *c)
{
    u8 *p = (u8 *)&actor->unk60;
    s32 r;
    s32 s;
    s32 t;

    if (f_TestActorAgainstPartCylinderOverlap(actor, other, c) == 0) {
        return 0;
    }
    if (other->subtype >= 0x62) {
        r = f_ApplyActiveColliderImpactResponse(actor, other, c, 0);
    } else {
        if (actor->contactSide == 0x10) {
            s = (rcos(*(s16 *)(p + 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            t = (rsin(*(s16 *)(p + 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            actor->x = *(s16 *)(c + 0x2C) + s;
            actor->z = *(s16 *)(c + 0x34) - t;
        }
        r = f_ApplyActiveColliderImpactResponse(actor, other, c, 0x1200);
    }
    if (other->subtype != 3 || r == 0) {
        other->hitAngle = 1;
    }
    g_ActorLoopCount = 0;
    return 1;
}

void f_LandActorsOnObjectTops(Actor *actor)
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

void f_PushActorAsideOnContact(Actor *actor, Actor *other) {
    s32 r = f_ResolveActorPairCylinderContactClass(actor, other, 1);

    if (r < 0) {
        return;
    }
    if (r == 0) {
        actor->contactSide = f_TestWrappedAngleSide(g_ContactAngle_s16, actor->unk60, 1) + 2;
    } else if (r == 2) {
        actor->onGround = 1;
    }
}

extern u16 g_PurifiedAreas;
typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
extern AreaState808 g_SceneState;
s32 f_PushActorAsideOnContactLevel3(Actor *actor, Actor *other) {
    if (f_ResolveActorPairCylinderContactClass(actor, other, 3) < 0) {
        return 0;
    }
    actor->contactSide = f_TestWrappedAngleSide(g_ContactAngle_s16, actor->unk60, 1) + 2;
    return 1;
}

extern s32 f_ResolveActorPairCylinderContactClass();
void f_HandleRanchActorPairContact(Actor *actor, Actor *other) {
    s32 r = f_ResolveActorPairCylinderContactClass(actor, other, 4);
    if (r < 0) {
        return;
    }
    if (actor->subtype == 4) {
        if (r == 0) {
            actor->contactSide = f_TestWrappedAngleSide(g_ContactAngle_s16, actor->unk60, 1) + 2;
            return;
        }
        if (r != 2) {
            return;
        }
        if (D_1F80008C_s32 < actor->radius + other->radius - 0x28) {
            actor->onGround = 1;
            return;
        }
    }
    actor->contactSide = actor->mirrored + 2;
}

void f_HurtTombaByShot(Tomba *tomba, Actor *actor) {
    if (!(tomba->appearanceFlags & 0x200) && (f_TestActorCylinderOverlap() != 0)) {
        tomba->hitAngle = (s8) ((s32) *((s32 *)g_ContactAngle) >> 4);
        if (actor->flags & 8) {
            if (D_800BFAD5 == 0) {
                f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
            }
        } else {
            if (D_800BFAD5 == 0) {
                f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
            }
            actor->flags = 2U;
            actor->state = 2;
            actor->subState = 2;
            actor->step = 0;
        }
    }
}

extern void *g_FileTableEntry10;
extern u8 D_80144360[];
void f_RemoveObjectTouchedByTomba(Actor *actor, Actor *other) {
    Tomba *tomba;

    if (f_TestActorPairCylinderOverlap(actor, other) != 0) {
        tomba = g_Tomba;
        if ((tomba->interaction == 0 || actor != tomba->linked) && actor->state < 3) {
            actor->flags = 2;
            actor->state = 3;
        }
    }
}

extern s32 D_1F800184;
extern u8 D_1F80019C;
extern u16 D_1F800210;
void f_LoadAreaExtraDataTask(void);
/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    f_ResetTombaControlState(tomba);
    g = g_SceneState_u8Array;
    g[0xE] = 1;
    D_1F800184 = 0;
    switch (g[0xF]) {
    case 0:
        tomba->zone = 0x2B;
        tomba->x = 0x1280;
        tomba->y = -0x1DB0;
        tomba->forcedOrientation = 0;
        tomba->supportState = 0;
        tomba->z = 0x2799;
        f_DetachTombaFromSupport(tomba, 0);
        g[0x39] = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 1:
        tomba->forcedOrientation = 8;
        tomba->subState = 0x24;
        tomba->step = 0;
        D_1F80019C = 3;
        D_1F800210 = tomba->planeYaw;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        tomba->forcedOrientation = 8;
        tomba->subState = 0x24;
        tomba->step = 5;
        D_1F80019C = 3;
        D_1F800210 = tomba->planeYaw;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    default:
        tomba->forcedOrientation = 8;
        tomba->subState = 0x24;
        tomba->step = 0;
        D_1F800210 = tomba->planeYaw;
        break;
    }
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

extern u8 g_SceneState_u8Array_9[];
extern u8 g_CameraState_u8Array_4[];
extern u8 g_Tomba_u8Array_3[];
extern s32 D_1F800184_s32_3;
extern s16 D_1F8000DA_s16;
extern u8 g_Camera_u8Array_6[];
/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void)
{
    u8 *g = g_SceneState_u8Array_9;
    u8 *cam = g_CameraState_u8Array_4;
    Tomba *tomba;

    g[0xE] = 0;
    cam[0x64] = 0;
    D_1F800184_s32_3 = 0;
    tomba = g_Tomba_u8Array_3;
    tomba->subState = 0x24;
    tomba->forcedOrientation = 0;
    if (g[0xF] == 0) {
        u8 *c;

        g[0x39] = 0;
        tomba->step = 3;
        tomba->subStep = 1;
        f_ClearTombaInteractionState(tomba);
        tomba->zone = 0xA;
        tomba->x = 0x1280;
        tomba->y = -0x20D8;
        tomba->z = 0x277E;
        tomba->groundFlags = 0;
        tomba->supportKind = 4;
        tomba->facing = 1;
        f_ApplyTombaFacingYaw(tomba);
        f_SetTombaAnimationIfChanged(tomba, 0x1A, 0);
        S16_AT(cam, 0xE) = tomba->y;
        c = g_Camera_u8Array_6;
        S32_AT(cam, 0x18) = 0;
        S32_AT(c, 0x10) = S32_AT(cam, 0xC);
        f_SetCameraPositionVertical(cam, cam + 8);
        f_UpdateFollowCamera(cam);
        f_SetCameraPositionBehindTomba(cam);
        S16_AT(c, 6) = -0x2648;
    } else if (g[0xF] == 1) {
        D_1F8000DA_s16 = 0x2B18;
        tomba->y = -0x2C0C;
        tomba->step = 0;
        tomba->subStep = 0;
    } else if (g[0xF] == 2) {
        tomba->step = 5;
    } else {
        tomba->step = 0;
        tomba->subStep = 0;
    }
    f_ResetTombaControlState(tomba);
    tomba->forcedOrientation = 0;
}

void f_UpdateRanchCameraHeight(u8 *a) {
    Tomba *tomba = g_Tomba;
    s32 y = POS_Y(tomba);
    s32 d = y - S32_AT(a, 0xC);
    s32 r, off;
    s32 v;
    u8 f;
    if (AS_S16(tomba->appearanceFlags) >= 0) {
        r = 0x8C0000;
        off = 0x1CC0000;
    } else {
        r = 0x140000;
        off = 0x2440000;
    }
    d += off;
    f = 0;
    if (d < 0) {
        d += r;
        if (d >= 0) {
            S32_AT(a, 0x18) = 0;
            return;
        }
        f = 1;
    }
    if (!f) {
        if (d > 0x80000) {
            v = S32_AT(a, 0x18);
            if (d < v) {
                if (d > 0x4FFFFF) {
                    S32_AT(a, 0x18) = 0x500000;
                } else {
                    S32_AT(a, 0x18) = d;
                }
            } else {
                if (v < 0) {
                    S32_AT(a, 0x18) = 0;
                }
                S32_AT(a, 0x18) += 0x100000;
            }
        } else {
            S32_AT(a, 0xC) = y + off;
            return;
        }
        S32_AT(a, 0xC) += S32_AT(a, 0x18); return;
    } else if (tomba->airState == 0) {
        r = 0xFFEA0000;
        if (d < r) {
            v = S32_AT(a, 0x18);
            if (v < d) {
                if (r < d) {
                    S32_AT(a, 0x18) = d;
                } else {
                    S32_AT(a, 0x18) = r;
                }
            } else {
                if (v > 0) {
                    S32_AT(a, 0x18) = 0;
                }
                S32_AT(a, 0x18) += 0xFFFEA000;
            }
        } else {
            S32_AT(a, 0x18) = d;
        }
        S32_AT(a, 0xC) += S32_AT(a, 0x18); return;
    } else {
        if (d < (s32)0xFF000000) {
            d += 0x1000000;
            if (d > (s32)0xFFA00000) {
                S32_AT(a, 0x18) = d;
            } else {
                S32_AT(a, 0x18) = 0xFFA00000;
            }
        } else {
            return;
        }
        S32_AT(a, 0xC) += S32_AT(a, 0x18); return;
    }
    
}

extern s16 g_Camera_s16Array_2[];
extern u16 g_Camera_u16Array[];
void f_UpdateRanchCamera(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 e;
    s32 flag;
    s32 d;
    s32 t;
    s32 d2;
    u16 h;
    s16 *c;

    f_UpdateCameraLookAhead(a);
    f_ApproachCameraPositionHorizontal(a, a + 8);
    f_UpdateCameraVerticalTarget(a);
    f_ApproachCameraPositionVertical(a, a + 8);
    {
        s16 *c0 = (s16 *)g_Camera;
        if (c0[9] >= -0x1931) {
            c0[9] = -0x1932;
        }
    }
    if (a[0x76] == 0 && tomba->itemLock == 0) {
        s16 *c2;
        e = 0;
        if (tomba->z > 0x30D4) {
            e = (u32)(tomba->z - 0x30D4) >> 1;
        }
        c2 = g_Camera_s16Array_2;
        h = c2[9];
        if (c2[9] < -((s16)e + 0x1F40)) {
            d = (u16)c2[3];
            flag = 0;
            d += 0x1F40;
            d = e - -d;
            t = d + 10;
        } else {
            d = (u16)c2[3];
            flag = 1;
            d -= h;
            t = d + 10;
        }
        if ((u16)t >= 0x15) {
            s16 *c3;
            d2 = t - 10;
            c3 = (s16 *)g_Camera_u8Array_6;
            S32_AT(c3, 4) -= (s16)d2 << 13;
        } else {
            if (flag == 0) {
                g_Camera_u16Array[3] = -(e + 0x1F40);
            } else {
                s16 *c4 = (s16 *)g_Camera_u16Array;
                c4[3] = c4[9];
            }
            a[0x66] |= 2;
        }
    }
    f_RebuildCameraViewTransform(a);
    c = (s16 *)g_Camera;
    S32_AT(c, 0x44) -= *(s32 *)(a + 0x28) + *(s32 *)(a + 0x34);
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos2068;
extern s16 g_CameraDistance_s16_4;
extern u8 g_Tomba_u8Array_4[];
extern u8 g_SceneState_u8Array_10[];
extern u8 g_InsideWeaponlessInterior_u8_3;
#define COPY2068() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    Pos2068 pos;
    u8 *b = g_Tomba_u8Array_4;

    /* a[0x72] = which way the camera cannot go; c[] = its limits */
    if (b[0x61] != 0) {
        a[0x72] = 0x40;
    } else {
        a[0x72] = 0;
    }
    a[0x64] &= 0x7F;
    /* a[3]: 0 / 1 the normal rules, 2 the entrance road, 20 to 22 special moves of Tomba that change the
     * camera */
    switch (a[3]) {
    case 0:
        a[3]++;
    case 1:
        {
            s16 *c = g_Camera_s16Array_2;

            a[0x74] = 0;
            S16_AT(a, 0x26) = 0;
            c[0xF] = -0x6D6;
            S16_AT(a, 0x56) = 0x100;
            if (b[0x2A] == 1) {
                if (c[5] < 0x113E) {
                    a[0x66] |= 1;
                    c[5] = 0x113D;
                }
                break;
            }
            if (b[0x2A] == 2) {
                a[3]++;
                break;
            }
            c[0xF] = -0x6D6;
        }
        /* by plane */
        switch (b[0x2A]) {
        case 5:
        case 6:
            break;
        case 7:
            if (S16_AT(b, 0x36) >= 0x3C33) {
                a[0x72] |= 2;
            }
            break;
        case 9:
        case 10:
            /* a fixed place at the end of the path */
            if (S16_AT(b, 0x36) >= 0x251C) {
                COPY2068();
                pos.x = 0x1900;
                pos.y = -0x2648;
                pos.z = 0x251C;
                f_ApproachFixedPosition3D(g_Camera_s16Array_2, &pos, 0xE0);
            }
            break;
        case 15:
            if (S16_AT(b, 0x32) < -0x2AF8) {
                if (S16_AT(b, 0x36) < 0x142A) {
                    a[0x72] |= 3;
                }
                {
                    s16 *c = g_Camera_s16Array_2;

                    if (c[5] < 0x170D) {
                        a[0x66] |= 1;
                        c[5] = 0x170C;
                    }
                }
            } else {
                if (S16_AT(b, 0x36) < 0x139E) {
                    a[0x72] |= 3;
                }
                {
                    s16 *c = g_Camera_s16Array_2;

                    if (c[5] < 0x14B5) {
                        a[0x66] |= 1;
                        c[5] = 0x14B4;
                    }
                }
            }
            break;
        case 17:
            {
                s16 *c = g_Camera_s16Array_2;

                if (c[3] >= -0x23AA) {
                    a[0x74] = 2;
                    c[3] = -0x23AA;
                    S16_AT(a, 0x4A) = -0x23AA;
                }
            }
            break;
        case 21:
            a[0x72] |= 6;
            break;
        case 23: /* inside this building it looks from a fixed place */
            {
                u8 *g = g_SceneState_u8Array_10;

                if (g[0xE] != 0 && g[0xF] == 2) {
                    a[0x64] |= 0x80;
                    if (S16_AT(b, 0x36) >= 0x2EE1) {
                        S16_AT(b, 0x36) = 0x2EE0;
                    }
                    S16_AT(a, 0xA) = U16_AT(b, 0x2E);
                    S16_AT(a, 0xE) = U16_AT(b, 0x32);
                    S16_AT(a, 0x12) = U16_AT(b, 0x36);
                    f_ApproachCameraPositionAndRebuildView(a, a + 8);
                    {
                        s16 *c = g_Camera_s16Array_2;

                        c[1] = 0x1045;
                        c[3] = -0x28D9;
                        c[5] = 0x2E1A;
                    }
                    break;
                }
            }
        case 22:
            {
                s16 *c = g_Camera_s16Array_2;

                c[0xF] = -0x8C8;
                COPY2068();
                pos.x = 0x155C;
                pos.y = -0x2AB5;
                pos.z = 0x27DD;
                f_ApproachFixedPosition3D(c, &pos, 0xE0);
            }
            break;
        case 25: /* the building has two limits, the way to it none */
            if (g_InsideWeaponlessInterior_u8_3 != 0) {
                s16 *c = g_Camera_s16Array_2;

                if (c[5] < 0x2EEE) {
                    a[0x66] |= 1;
                    c[5] = 0x2EED;
                } else if (c[5] >= 0x318A) {
                    a[0x66] |= 1;
                    c[5] = 0x318A;
                }
                break;
            }
        case 24:
            {
                s16 *c = g_Camera_s16Array_2;

                c[0xF] = -0x866;
                COPY2068();
                pos.x = 0x11D5;
                pos.y = -0x2D18;
                pos.z = 0x2B18;
                f_ApproachFixedPosition3D(c, &pos, 0xE0);
            }
            break;
        case 44:
            if (S16_AT(b, 0x36) < 0x10CC) {
                S16_AT(a, 0x56) = 0;
            }
            if (S16_AT(b, 0x36) < 0x189C) {
                s16 *c = g_Camera_s16Array_2;

                if (c[3] >= -0x1E78) {
                    a[0x74] = 2;
                    c[3] = -0x1E78;
                    S16_AT(a, 0x4A) = -0x1E78;
                }
            }
            break;
        }
        break;
    case 2: /* the entrance: it goes round him */
        a[0x72] = 0;
        a[0x64] |= 0x80;
        if (b[0x2A] == 1) {
            a[3]--;
            break;
        }
        if (S16_AT(b, 0x36) >= 0x4268) {
            a[0x72] = 2;
        }
        f_UpdateRanchCamera(a);
        f_StepCameraTowardOrbitPosition(a);
        break;
    case 20: /* while he is in state 8, from below */
        if (b[0] != 8) {
            a[3] = 0;
            break;
        }
        if (b[0x2A] < 6) {
            S16_AT(a, 0x26) = -0x708;
            S16_AT(a, 0x56) = -0x240;
            g_CameraDistance_s16_4 = -0x6D6;
        }
        break;
    case 21: /* the same, at a fixed height that it reaches 0x20 a frame */
        {
            s16 *c = g_Camera_s16Array_2;

            c[0xF] = -0x8CA;
            S16_AT(a, 0x26) = 0;
            S16_AT(a, 0x56) = 0;
            if (b[0] != 8) {
                a[3] = 0;
                a[0x74] = 0;
                break;
            }
            a[0x74] = 4;
            if (c[3] < -0x26AC) {
                c[3] += 0x20;
                if (c[3] >= -0x26AC) {
                    c[3] = -0x26AC;
                }
            } else {
                c[3] -= 0x20;
                if (c[3] < -0x26AB) {
                    c[3] = -0x26AC;
                }
            }
        }
        break;
    case 22: /* further away while he slides down the big slope */
        a[0x74] = 0;
        S16_AT(a, 0x56) = 0x100;
        if (b[0x16A] == 6) {
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) += 3;
            if (S16_AT(a, 0x8C) > 0x80) {
                S16_AT(a, 0x8C) = 0x80;
            }
            S16_AT(a, 0x26) += 0xA;
            if (S16_AT(a, 0x26) > 0x1F4) {
                S16_AT(a, 0x26) = 0x1F4;
            }
            {
                s16 *c = g_Camera_s16Array_2;

                c[0xF] = -0xEA6;
                if (c[1] >= 0x1C10) {
                    c[1] = 0x1C10;
                }
            }
        } else {
            S16_AT(a, 0x26) = 0;
            a[3] = 0;
            g_CameraDistance_s16_4 = -0x6D6;
        }
        break;
    }
    {
        s16 *c = g_Camera_s16Array_2;

        /* never below this */
        if (c[3] >= -0x1A90) {
            a[0x74] = 2;
            c[3] = -0x1A90;
            S16_AT(a, 0x4A) = -0x1A90;
        }
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void f_LoadAreaExtraDataTask(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

typedef struct { u8 pad[0x58]; s16 f58; u8 pad2[0xE6]; s16 f140; s16 f142; } T27;
extern u8 *g_CurrentCooperativeWorker;
extern s16 D_1F800210_s16;
void f_LoadAreaExtraDataTask_80115EB0(void);
void f_InitializeRanchTomba(Tomba *tomba)
{
    u8 *g;
    u8 *e;
    s32 k;
    u8 *p;
    u8 t;

    f_SpawnTombaMovementHintController(tomba);
    tomba->active = 1;
    g = g_SceneState_u8Array;
    if (g[0xE] != 0 && (k = g[0xF]) == 1) {
        g_ScriptedInteractionMode_u8 = 2;
        D_1F800184 = 0;
        { s32 c;
        c = 0xC00;
        tomba->forcedOrientation = 8;
        D_1F800210_s16 = c;
        ((T27 *)tomba)->f140 = c;
        ((T27 *)tomba)->f142 = 0;
        ((T27 *)tomba)->f58 = 0;
        S16_AT(g_CurrentCooperativeWorker, 0x4C) = 3;
        S16_AT(g_CurrentCooperativeWorker, 0x4E) = k;
        }
        g[0x10] = 2;
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        D_1F80019C = 3;
        f_StopVoicePlayback();
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_80115EB0, 0x1C, 0, 3);
        D_1F80019C = 0;
        f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
    } else {
        f_UpdateTombaMovementOrientation(tomba);
        tomba->targetYaw = 0;
        tomba->rotZ = 0;
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
        t = g_AreaSection;
        if (t == 0) {
            g_ScriptedInteractionMode_u8 = 2;
            tomba->state = 4;
        } else if ((u8)(t - 7) < 2) {
            g_ScriptedInteractionMode_u8 = 2;
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
        }
    }
    f_SpawnLinkedActorShadow(tomba);
    e = (u8 *)&g_GameState;
    if (!((U16_AT(e, 0x5E6) >> e[0]) & 1)) {
        tomba->areaActionEnabled = 1;
    }
}

extern u8 D_80140360[];
void f_UpdateTombaShiverHeadTurn(u8 *a, s32 f)
{
    register s32 k __asm__("$4");
    s32 t;
    u8 *tbl;

    if (a[2] == 0) {
        a[0x177] |= 1;
    }
    switch (a[7]) {
    case 0:
        S16_AT(a, 0x40) = 0;
        S16_AT(a, 0x150) = 0;
        a[7]++;
    case 1:
        S16_AT(a, 0x14C) = D_80140360[S16_AT(a, 0x40) * 2];
        a[7]++;
        break;
    case 2:
        if (f == 1 && --S16_AT(a, 0x14C) == 0) {
            a[7] = f;
            S16_AT(a, 0x40) = (U16_AT(a, 0x40) + 1) & 7;
        }
        tbl = D_80140360;
        k = (tbl + S16_AT(a, 0x40) * 2)[1];
        if (S16_AT(a, 0x150) != k) {
            {
                s32 n = 0;
                if (k == 1) {
                    n = (u32)n < a[0x147];
                }
                { s32 m = n << 1;
                t = k + m; }
                t <<= 10;
            }
            S16_AT(a, 0x14E) = f_StepWrappedAngleToward((s16)t, S16_AT(a, 0x14E), 0x80);
            if (S16_AT(a, 0x14E) == t) {
                S16_AT(a, 0x150) = (tbl + S16_AT(a, 0x40) * 2)[1];
            }
        }
        break;
    default:
        a[7] = 0;
        break;
    }
}

typedef struct { u8 pad[0x40]; s16 f40; u16 f42; } T2bAct;
extern u16 g_DashButton;
extern u16 g_JumpButton;
extern u16 g_AttackButton;
extern u16 g_ButtonsPressedThisFrame;
void f_UpdateFreezingTombaIceActor();
static inline void T2bSpawn(void)
{
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);

    if (p != 0) {
        S32_AT(p, 0x1C) = (s32)f_UpdateFreezingTombaIceActor;
        p[2] = 0;
        p[3] = 1;
        p[0x28] |= 0x80;
    }
}
static inline void T2bFall(Tomba *tomba)
{
    tomba->subState = 1;
    tomba->step = 0;
    if (tomba->animation == 0xDE) {
        f_UpdateTombaGroundMovementAnimation(tomba, 4);
    } else {
        f_UpdateTombaGroundMovementAnimation(tomba, 1);
    }
    f_SpawnTombaTerrainContactEffect(tomba, POS(tomba), 0);
}
static inline void T2bTail(Tomba *tomba)
{
    if (tomba->subState == 0 && tomba->onGround != 0) {
        D_800BF81E = 1;
    }
}
/* Tomba standing still where it is cold: after a while he shivers, after longer he freezes (step 3) and the
 * player has to press buttons fast to get free. timer2 counts the frames. */
void f_UpdateTombaColdIdle(Tomba *tomba)
{
    s32 r = 0;
    s32 k;
    s32 c;
    s32 t;
    s32 lo;
    s32 m;

    switch (tomba->step) {
    case 0:
        tomba->speed = 0;
        f_SetTombaAnimationIfChanged(tomba, 0xDE, 4);
        tomba->supportY = 0;
        tomba->subStep = 0;
        tomba->timer2 = 0;
        tomba->step++;
    case 1: /* standing */
        if (g_ScriptedInteractionMode_u8 != 0 || (tomba->flags & 2)) {
            tomba->timer2 = 0;
        } else {
            AS_U16(tomba->timer2)++;
        }
        f_ReadTombaDirectionalInput(tomba, 1);
        f_UpdateTombaHorizontalMovementSpeed(tomba, tomba->directionInput);
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        AS_U16(tomba->y) += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        if (f_TryStartTombaContactAction(tomba) == 0 && (r = f_ProcessTombaActionAndJumpInput(tomba)) == 0 && f_TryStartTombaDirectionalPlaneAction(tomba) == 0) {
            if (tomba->directionInput & 2) {
                m = f_AdvanceActorSkeletalAnimation(tomba);
                if (g_ScriptedInteractionMode_u8 == 0) {
                    f_UpdateTombaShiverHeadTurn(tomba, m);
                    /* 90 frames: he shivers */
                    if (tomba->timer2 > 0x5A) {
                        tomba->step = 2;
                        T2bSpawn();
                        tomba->unk177 |= 2;
                    }
                }
            } else {
                T2bFall(tomba);
            }
        }
        if ((tomba->onGround & 0x80) && f_TryStartTombaTerrainPlaneTransition(tomba) == 0 && r == 0) {
            f_TryStartTombaContactPlaneSwitch(tomba);
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        T2bTail(tomba);
        break;
    case 2: /* shivering */
        if (g_ScriptedInteractionMode_u8 != 0 || (tomba->flags & 2)) {
            tomba->timer2 = 0;
            tomba->step = 1;
        } else {
            tomba->unk177 |= 2;
            AS_U16(tomba->timer2)++;
        }
        f_ReadTombaDirectionalInput(tomba, 1);
        f_UpdateTombaHorizontalMovementSpeed(tomba, tomba->directionInput);
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        AS_U16(tomba->y) += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        if ((r = f_ProcessTombaActionAndJumpInput(tomba)) == 0 && f_TryStartTombaDirectionalPlaneAction(tomba) == 0) {
            if (tomba->directionInput & 2) {
                f_AdvanceActorSkeletalAnimation(tomba);
                /* 110 frames: frozen, and it hurts */
                if (tomba->timer2 > 0x6E) {
                    tomba->step = 3;
                    S16_AT(tomba, 0x40) = 0;
                    S16_AT(tomba, 0x7E) = AS_U16(tomba->rotZ);
                    if (D_800BFAD5 == 0) {
                        f_ApplyTombaEnvironmentalDamage(tomba, 1);
                    }
                    tomba->flags |= 8;
                }
            } else {
                T2bFall(tomba);
            }
        }
        if ((tomba->onGround & 0x80) && tomba->step != 3 && f_TryStartTombaTerrainPlaneTransition(tomba) == 0 && r == 0) {
            f_TryStartTombaContactPlaneSwitch(tomba);
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        if (tomba->step == 3) {
            f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        } else {
            f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        }
        T2bTail(tomba);
        break;
    case 3: /* frozen: the low byte counts frames since the last press, the high byte the presses */
        t = U16_AT(tomba, 0x40) + 1;
        S16_AT(tomba, 0x40) = t;
        tomba->unk177 |= 2;
        lo = t & 0xFF;
        k = lo;
        lo = lo < 0x80;
        if (!lo) {
            k = 0x80;
        }
        S16_AT(tomba, 0x40) = (t & -0x100) | k;
        lo = 0;
        ((T2bAct *)tomba)->f42++;
        /* five presses, no more than 10 frames apart */
        if (g_ButtonsPressedThisFrame & ((g_DashButton | 0xF0) | g_JumpButton | g_AttackButton)) {
            tomba->rotZ = U16_AT(tomba, 0x7E) + (((rand() & 0x1F) - 0x10) << 2);
            t = U16_AT(tomba, 0x40);
            if ((t & 0xFF) < 0xA) {
                S16_AT(tomba, 0x40) = (t + 0x100) & -0x100;
                if (S16_AT(tomba, 0x40) >= 0x500) {
                    tomba->step = 0;
                    tomba->unk177 &= 2;
                }
            } else {
                S16_AT(tomba, 0x40) = 0;
            }
        } else {
            tomba->rotZ = U16_AT(tomba, 0x7E);
        }
        AS_U16(tomba->y) += 8;
        if (tomba->onGround == 0) {
            f_ResolveTombaGroundTerrainContact(tomba);
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        T2bTail(tomba);
        break;
    case 4: /* something hits him while he is frozen */
        tomba->unk177 |= 2;
        tomba->timer2 = 0x5B;
        T2bSpawn();
        f_PlaySoundEffect(0x23, 0, 0);
        f_ClearTombaInteractionState(tomba);
        tomba->rotZ = 0;
        tomba->unk61 = 0;
        tomba->supportState = 0;
        f_BeginTombaDamageKnockback(tomba, 0);
        break;
    case 5: /* thrown by it */
        tomba->unk177 |= 2;
        AS_U16(tomba->timer2)++;
        f_UpdateTombaDamageKnockbackAscent(tomba);
        break;
    case 6: /* He lands, still frozen. */
        tomba->unk177 |= 2;
        AS_U16(tomba->timer2)++;
        f_UpdateTombaDamageKnockbackDescent(tomba);
        tomba->unk144 = 0;
        if (tomba->onGround != 0) {
            f_PlayTombaTerrainContactSound(tomba);
            tomba->speed = 0;
            tomba->airState = 0;
            tomba->unk50 = 0;
            tomba->unk148 = 0;
            S16_AT(tomba, 0x40) = 0;
            tomba->step = 3;
            S16_AT(tomba, 0x7E) = AS_U16(tomba->rotZ);
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    }
}

extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void f_UpdateTombaClingOrientation0Input(u8 *a, u8 *b) {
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
        f_UpdateTombaClingVerticalMotion(a, b, 0x81);
    } else if (S16_AT(a, 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

extern u16 g_FrameCounter_u16;
/* f_SlideTombaDownIcyPole, inlined */
static inline void inl_80115FE0(Tomba *tomba, s32 b) {
    f_SetTombaAnimationIfChanged(tomba, 0x3D, 0);
    f_UpdateTombaClingVerticalMotion(tomba, b, 0x85);
    if (!(g_FrameCounter_u16 & 3)) {
        f_PlaySoundEffect(0x27, -3, -0x46);
    }
}
static inline s32 ClingTurn(Tomba *tomba)
{
    tomba->timer2 += tomba->supportTurnSpeed;
    if ((tomba->facing ^ tomba->unk15C) == 0) {
        tomba->rotY -= tomba->supportTurnSpeed;
    } else {
        tomba->rotY += tomba->supportTurnSpeed;
    }
    if (tomba->timer2 > 0x800) {
        if (tomba->facing == 0) {
            tomba->facing = 1;
            tomba->moveSide = 3;
            tomba->directionInput = 3;
            tomba->rotY = tomba->planeYaw + 0x800;
        } else {
            tomba->facing = 0;
            tomba->moveSide = 2;
            tomba->directionInput = 2;
            tomba->rotY = tomba->planeYaw;
        }
        tomba->timer2 = 0;
        tomba->subStep = 3;
        tomba->supportTurnSpeed = 0;
        tomba->flags &= 3;
        return 1;
    }
    return 0;
}
/* Tomba holding on to a pole (f = which kind of hold, g = a scene): a[7] = the step. On the poles of this
 * area before purification he slides down; on the others he climbs as usual. */
void f_UpdateTombaClingToPole(u8 *a, u8 *b, s32 f, s32 g)
{
    u8 *p;
    s16 ang;

    a[0x160] = 0;
    if (f == 0) {
        /* the frozen poles: he slides */
        if (g == 0 && !(g_PurifiedAreas & 0x10) && !(*(u16 *)(a + 0x17E) & 0x40)) {
            /* turning round it */
            switch (a[7]) {
            case 0:
                f_AccelerateTombaClingTurn(a);
                f_AdvanceActorSkeletalAnimation(a);
                f_UpdateTombaClingVerticalMotion(a, b, 0x45);
                break;
            case 1:
                f_AdvanceActorSkeletalAnimation(a);
                if (ClingTurn(a)) {
                    f_UpdateTombaClingVerticalMotion(a, b, 0x85);
                } else {
                    f_UpdateTombaClingVerticalMotion(a, b, 0x45);
                }
                break;
            case 2: /* let go of the buttons */
                a[7] = 0;
                S16_AT(a, 0x154) = 0;
                a[0x5E] = 0;
                S16_AT(a, 0x42) = 0;
                a[0] |= 4;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                break;
            case 3:
                inl_80115FE0(a, b);
                f_AdvanceActorSkeletalAnimation(a);
                break;
            }
        } else {
            /* the others */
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
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                S16_AT(a, 0x40) = 0x5A;
                a[7]++;
            case 3: /* still: after a while he looks round */
                if (--S16_AT(a, 0x40) == 0) {
                    S16_AT(a, 0x40) = 0x5A;
                    a[7]++;
                    if (!(rand() & 1)) {
                        f_SetTombaAnimationIfChanged(a, 0x28, 0);
                    } else {
                        f_SetTombaAnimationIfChanged(a, 0x27, 0);
                    }
                }
                f_UpdateTombaClingOrientation0Input(a, b);
                f_AdvanceActorSkeletalAnimation(a);
                break;
            case 4:
                if (--S16_AT(a, 0x40) == 0) {
                    a[7]--;
                    S16_AT(a, 0x40) = ((rand() & 3) + 3) * 30;
                    if (S16_AT(a, 0x42) < 8) {
                        S16_AT(a, 0x42) = 8;
                    }
                    f_SetTombaAnimationIfChanged(a, 0x29, 4);
                }
                f_UpdateTombaClingOrientation0Input(a, b);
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
                    f_UpdateTombaClingVerticalMotion(a, b, 0x81);
                } else {
                    a[7] = 3;
                    S16_AT(a, 0x42) = 8;
                    f_SetTombaAnimationIfChanged(a, 0x29, 4);
                    S16_AT(a, 0x40) = 0x5A;
                }
                break;
            case 6: /* the next thing by the pad: turn round it, up, down, stop */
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
                        f_UpdateTombaClingVerticalMotion(a, b, 0x81);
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
    }
    p = *(u8 **)(a + 0x10);
    /* He keeps his place next to it. */
    if (*(s32 *)(a + 0x158) != 0) {
        ang = S16_AT(a, 0x56) + 0x800;
        S16_AT(a, 0x2E) = S16_AT(p, 0x2C) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
        S16_AT(a, 0x36) = S16_AT(p, 0x34) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
    }
    S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
}

extern u8 D_800E800B;
/* Tomba during scenes of the area: the steps are set from outside. 0-1, 4-5, 10-11 stand still with one
 * animation; 2 / 3 let go of what he holds; 6 to 9 thrown up into the air; 12 onwards carried by something. */
void f_UpdateTombaRanchSceneSteps(Tomba *tomba) {
    u8 *t;
    s16 ang;
    s32 r;
    u16 w;

    switch (tomba->step) {
    case 0:
        tomba->supportState = 0;
        f_ResetTombaControlState(tomba);
        f_ClearTombaInteractionState(tomba);
        tomba->step++;
        f_SetTombaAnimationIfChanged(tomba, 0x71, 4);
        break;
    case 2: /* let go, hurt */
        f_ApplyTombaEnvironmentalDamage(tomba, 1);
        tomba->recoveryTimer = 0;
        tomba->flags |= 8;
        f_DetachTombaFromSupport(tomba, 0);
        break;
    case 3:
        tomba->flags = 3;
        tomba->recoveryTimer = 0x14;
        f_DetachTombaFromSupport(tomba, 0);
        break;
    case 4:
        tomba->supportState = 0;
        f_ResetTombaControlState(tomba);
        f_ClearTombaInteractionState(tomba);
        tomba->step++;
        f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
        break;
    case 6: /* thrown into the air, spinning */
        S16_AT(tomba, 0x50) = -0x4000;
        if (!(g_PurifiedAreas & 0x10)) {
            f_SpawnShedPropActor(tomba);
        }
        f_SetTombaAnimationIfChanged(tomba, 2, 4);
        tomba->facing = 0;
        tomba->speed = 0xA00;
        f_UpdateTombaModelOrientationFromFacing(tomba);
        tomba->airState = 1;
        tomba->step++;
        break;
    case 7: /* up */
        f_ResolveTombaOverheadTerrainContact(tomba, 1);
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaForwardTerrainContact(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        tomba->rotZ += 0x100;
        w = U16_AT(tomba, 0x50) + 0x300;
        S16_AT(tomba, 0x50) = w;
        if ((s16)w > 0) {
            tomba->flags = 3;
            tomba->airState = 2;
            tomba->step++;
        }
        POS_Y(tomba) += S16_AT(tomba, 0x50) << 8;
        break;
    case 8: /* down, onto the ground */
        f_ResolveTombaOverheadTerrainContact(tomba, 1);
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaForwardTerrainContact(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        tomba->rotZ += 0x100;
        w = U16_AT(tomba, 0x50) + 0x300;
        S16_AT(tomba, 0x50) = w;
        if ((s16)w > 0x3800) {
            S16_AT(tomba, 0x50) = 0x3800;
        }
        POS_Y(tomba) += S16_AT(tomba, 0x50) << 8;
        if (f_ResolveTombaGroundTerrainContact(tomba) != 0) {
            u8 *g;

            tomba->flags = 3;
            g = (u8 *)&g_GameState;
            /* hurt unless he is protected */
            if (g[0x5E5] == 0 && g[0x265] == 0) {
                tomba->hitAngle = AS_U16(tomba->planeYaw) >> 4;
                f_ApplyTombaEnvironmentalDamage(tomba, 1);
                tomba->step++;
            } else {
                tomba->step = 3;
            }
        }
        break;
    case 10:
        tomba->supportState = 0;
        f_ResetTombaControlState(tomba);
        f_ClearTombaInteractionState(tomba);
        tomba->step++;
        f_SetTombaAnimationIfChanged(tomba, 2, 4);
        break;
    case 1:
    case 5:
    case 11:
        f_AdvanceActorSkeletalAnimation(tomba);
        break;
    case 12: /* carried */
        tomba->supportState = 0;
        f_SetTombaAnimationIfChanged(tomba, 0x29, 4);
        tomba->subStep = 0;
        tomba->step++;
    case 13:
        /* He follows the actor that carries him. */
        switch (tomba->subStep) {
        case 0:
            f_AdvanceActorSkeletalAnimation(tomba);
            t = tomba->linked;
            ang = tomba->rotY + 0x800;
            tomba->x = S16_AT(t, 0x2C) + ((rcos(ang) * tomba->supportDistance) >> 0xC);
            tomba->z = S16_AT(t, 0x34) - ((rsin(ang) * tomba->supportDistance) >> 0xC);
            tomba->y = S16_AT(t, 0x30) + tomba->supportOffsetY;
            break;
        case 1:
            if ((s16)(tomba->y += 0x40) > -0x2D6B) {
                tomba->y = -0x2D6A;
            }
            break;
        case 2: /* put down at the other end */
            tomba->x = 0x10FE;
            tomba->y = -0x2D6A;
            tomba->active = 1;
            tomba->z = 0x3D43;
            f_ClearTombaInteractionState(tomba);
            tomba->facing = 1;
            f_ResetTombaControlState(tomba);
            f_ApplyTombaFacingYaw(tomba);
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            if (f_SpawnBallActor_8012C724(tomba) == 0) {
                tomba->flags = 3;
                tomba->recoveryTimer = 0x1E;
                tomba->subState = 0;
                tomba->step = 0;
                tomba->subStep = 0;
            } else {
                tomba->flags = 8;
                tomba->step = 0xB;
                tomba->recoveryTimer = 0;
                D_800E800B = 0x14;
            }
            break;
        }
        break;
    case 14:
        f_ReadTombaDirectionalInput(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_SetTombaJumpLaunchVelocity(tomba, 0);
        tomba->supportState = 0;
        tomba->step++;
        f_ClearTombaInteractionState(tomba);
        tomba->rotZ = 0;
        f_SetTombaAnimationIfChanged(tomba, 0x16, 3);
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    case 15:
        f_ReadTombaDirectionalInput(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        r = f_AdvanceActorSkeletalAnimation(tomba);
        if (r == 1) {
            tomba->subState = 0x17;
            tomba->step = r;
            tomba->subStep = 0;
            tomba->airState = r;
            S16_AT(tomba, 0x50) = 0;
            if (f_IsJumpButtonHeld() != 0) {
                if (tomba->dashing != 0) {
                    tomba->velY -= 0x800;
                } else {
                    tomba->velY -= 0x400;
                }
            }
            f_PlaySoundEffect(0xF, 0, 0);
            f_PlaySoundEffect(0x25, 0, 0);
            f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
            f_SpawnTombaTerrainContactEffect(tomba, POS(tomba), 0);
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    }
}

void f_TurnTombaOffSupport(Tomba *tomba, s32 arg1) {
    s16 temp_s0;
    s16 temp_v1_2;
    s32 temp_lo;
    s32 var_a1;
    u16 temp_v0;
    u8 temp_v1;
    void *temp_s1;

    var_a1 = arg1;
    temp_v1 = tomba->subStep;
    switch (temp_v1) {                              /* irregular */
    case 0:
        tomba->supportTurnSpeed = 0x100U;
        tomba->rotY = 0U;
        tomba->subStep = (u8) (tomba->subStep + 1);
        /* fallthrough */
    case 1:
        temp_v0 = tomba->supportTurnSpeed - 0x20;
        tomba->supportTurnSpeed = temp_v0;
        if ((s16) temp_v0 < 0x20) {
            tomba->supportTurnSpeed = 0x20U;
        }
        temp_v1_2 = tomba->rotY - tomba->supportTurnSpeed;
        tomba->rotY = (u16) temp_v1_2;
        if (temp_v1_2 < -0x3FF) {
            tomba->moveSide = 2;
            tomba->directionInput = 2;
            tomba->rotY = 0xC00U;
            tomba->planeYaw = 0xC00;
            tomba->zone = 1;
            tomba->facing = 0;
            tomba->subState = 4;
            tomba->step = 0;
            tomba->subStep = 0U;
            tomba->unk61 = 0;
            tomba->flags = (u8) (tomba->flags & 3);
        } else {
            temp_s0 = temp_v1_2 + 0x800;
            temp_s1 = tomba->linked;
            temp_lo = rcos(temp_s0) * tomba->supportDistance;
            tomba->x = (s16) (U16_AT(temp_s1, 0x2C) + (temp_lo >> 0xC));
            var_a1 = rsin(temp_s0, temp_lo) * tomba->supportDistance;
            tomba->z = (s16) (U16_AT(temp_s1, 0x34) - (var_a1 >> 0xC));
            tomba->y = (s16) (U16_AT(temp_s1, 0x30) + tomba->supportOffsetY);
        }
        break;
    }
    f_AdvanceActorSkeletalAnimation(tomba, var_a1);
}

/* Tomba slides down the big slope of the hidden Kujara: no controls; faster and faster, the flat part, a
 * jump at the end. */
void f_UpdateTombaSlideFromContact(Tomba *tomba) {
    tomba->contactAction = 6;
    switch (tomba->step) {
    case 0: /* the camera of the slope (22) */
        g_CameraState_u8Array[3] = 0x16;
        *(s16 *)(g_CameraState_u8Array + 0x26) = 0;
        *(s16 *)(g_CameraState_u8Array + 0x8C) = 0;
        f_PlaySoundEffect(0x82, 0, 0);
        f_ClearTombaInteractionState(tomba);
        tomba->facing = 1;
        tomba->directionInput = 1;
        tomba->moveSide = 1;
        tomba->airState = 0;
        tomba->supportState = 0;
        tomba->flags |= 2;
        f_SelectTombaContactAnimation6AOr6C(tomba, 1, 0);
        tomba->velY = 0;
        if (tomba->speed >= -0xFFF) {
            tomba->speed = -0x1000;
        }
        tomba->timer = 0;
        tomba->step++;
    case 1: /* down */
        if (tomba->timer++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            tomba->timer = 0;
        }
        if ((s16)(tomba->speed -= AS_U16(tomba->rotZ) * 4) < -0x4000) {
            tomba->speed = -0x4000;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        if (tomba->onGround != 0 && tomba->targetYaw == 0) {
            tomba->step++;
        }
        break;
    case 2: /* the flat part: slower */
        if (tomba->timer++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            tomba->timer = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        if ((s16)(tomba->speed += AS_U16(tomba->targetYaw) * 4) > -0x1800) {
            tomba->speed = -0x1800;
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        /* The end goes up: he is thrown into the air. */
        if (tomba->onGround != 0 && tomba->targetYaw > 0x280) {
            tomba->flags = 3;
            tomba->recoveryTimer = 0x3C;
            tomba->subStep = 0;
            tomba->velY = -0x2600;
            tomba->step++;
            f_SetTombaAnimationIfChanged(tomba, 0x69, 6);
            tomba->speed = -0x2600;
        }
        break;
    case 3: /* in the air */
        if ((s16)(tomba->speed += 0x80) >= 0) {
            tomba->speed = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        if ((s16)(tomba->velY += 0x200) > 0x3E00) {
            tomba->velY = 0x3E00;
        }
        POS_Y(tomba) += tomba->velY << 8;
        if (tomba->velY > 0) {
            if (tomba->subStep == 0) {
                tomba->unk144 = 1;
                tomba->subStep = 1;
            }
            f_ResolveTombaGroundTerrainContact(tomba);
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
    case 4: /* get up */
        if (f_AdvanceActorSkeletalAnimation(tomba) != 2) {
            tomba->contactAction = 0;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
}

/* Tomba slides standing up on a gentler slope: starts, goes faster, and at its end jumps off by himself. */
void f_UpdateTombaIceSlide(Tomba *tomba) {
    s16 v;
    s16 t;

    switch (tomba->step) {
    case 0:
        f_PlaySoundEffect(0x82, 0, 0);
        tomba->airState = 0;
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        f_SelectTombaContactAnimation6AOr6C(tomba, 1, 0);
        tomba->velY = 0;
        tomba->unk50 = 0;
        tomba->unk148 = 0;
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        tomba->onGround = 0;
        /* which way */
        if (tomba->targetYaw == 0) {
            if (tomba->speed == 0) {
                if (tomba->facing != 0) {
                    tomba->speed = -0x1400;
                } else {
                    tomba->speed = 0x1400;
                }
            } else if (tomba->speed > 0) {
                tomba->speed = tomba->speed + 0x200;
            } else {
                tomba->speed = tomba->speed - 0x200;
            }
        } else if (tomba->targetYaw > 0) {
            tomba->speed = 0x1400;
        } else {
            tomba->speed = -0x1400;
        }
        if (tomba->speed >= 0) {
            tomba->facing = 0;
        } else {
            tomba->facing = 1;
        }
        tomba->timer = 0;
        tomba->moveSide = tomba->directionInput = tomba->facing + 2;
        tomba->step++;
    case 1: /* on the slope */
        if (tomba->timer++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            tomba->timer = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        POS_Y(tomba) += (abs(tomba->speed) / 2) << 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        if (tomba->onGround == 0) {
            tomba->y -= 8;
            POS_Y(tomba) -= (abs(tomba->speed) / 2) << 8;
            f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        } else {
            POS_Y(tomba) += tomba->velY * tomba->speed;
            f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        }
        /* faster and faster, up to 0x2400 */
        if (tomba->targetYaw == 0) {
            if (tomba->speed == 0) {
                if (tomba->facing != 0) {
                    tomba->speed = tomba->speed - 0x200;
                } else {
                    tomba->speed = tomba->speed + 0x200;
                }
            } else if (tomba->speed > 0) {
                tomba->speed = tomba->speed + 0x200;
            } else {
                tomba->speed = tomba->speed - 0x200;
            }
        } else {
            tomba->speed = tomba->speed + (tomba->targetYaw >> 1);
        }
        if (tomba->speed > 0x2400) {
            tomba->speed = 0x2400;
        } else if (tomba->speed < -0x2400) {
            tomba->speed = -0x2400;
        }
        if (tomba->unk148 != 0) {
            tomba->contactAction = 0;
        } else if (tomba->onGround != 0) {
            /* He can jump. */
            if (f_IsJumpButtonPressed() != 0) {
                tomba->contactAction = 0;
                tomba->subState = 2;
                tomba->step = 0;
                tomba->subStep = 0;
            } else if ((tomba->groundFlags & 0xF000) != 0x4000) {
                /* The slope ends: he flies off. */
                tomba->subStep = 0;
                tomba->velY = -0x2000;
                tomba->step++;
                f_SetTombaAnimationIfChanged(tomba, 0x69, 6);
            }
        }
        break;
    case 2: /* in the air */
        v = abs(tomba->speed);
        t = v;
        if (v != 0) {
            t = v - 0x80;
            if (t <= 0) {
                t = 0;
            }
        }
        if (tomba->facing == 0) {
            tomba->speed = t;
        } else {
            tomba->speed = -t;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        if ((s16)(tomba->velY += 0x320) > 0x3E00) {
            tomba->velY = 0x3E00;
        }
        POS_Y(tomba) += tomba->velY << 8;
        /* falling */
        if (tomba->velY > 0) {
            if (tomba->subStep == 0) {
                tomba->unk144 = 1;
                tomba->subStep = 1;
            }
            f_ResolveTombaGroundTerrainContact(tomba);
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
    case 3: /* get up */
        if (f_AdvanceActorSkeletalAnimation(tomba) != 2) {
            tomba->contactAction = 0;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
}

/* Tomba slides on his feet down a steep slope (ice): step 0 starts, 1 goes down faster and faster, 2 is on
 * flatter ground and slows down. */
void f_UpdateTombaIceSlideSteep(Tomba *tomba) {
    s16 v;
    s16 t;
    s16 m;

    switch (tomba->step) {
    case 0:
        f_ClearTombaInteractionState(tomba);
        f_PlaySoundEffect(0x82, 0, 0);
        tomba->airState = 0;
        tomba->supportState = 0;
        tomba->velY = 0;
        f_SelectTombaContactAnimation6AOr6C(tomba, 2, 0);
        tomba->supportY = 0;
        tomba->onGround = 0;
        tomba->timer = 0;
        tomba->timer2 = 0;
        /* which way: the one of the slope, or the one he was going */
        if (tomba->targetYaw == 0) {
            if (tomba->speed == 0) {
                if (tomba->facing != 0) {
                    tomba->speed = -0x1000;
                } else {
                    tomba->speed = 0x1000;
                }
            } else if (tomba->speed > 0) {
                tomba->speed = tomba->speed + 0x400;
            } else {
                tomba->speed = tomba->speed - 0x400;
            }
        } else if (tomba->targetYaw > 0) {
            tomba->speed = 0x1200;
        } else {
            tomba->speed = -0x1200;
        }
        tomba->unk144 = 1;
        tomba->step++;
    case 1: /* on the slope */
        if (tomba->timer++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            tomba->timer = 0;
        }
        /* in the air: straight on, pressed down */
        if (tomba->onGround == 0) {
            m = tomba->speed / 2;
            POS_X(tomba) += tomba->velX * m;
            POS_Z(tomba) += tomba->velZ * m;
            tomba->timer2++;
            if (tomba->forcedOrientation == 0 && tomba->unk61 == 0) {
                f_UpdateTombaForwardTerrainContact(tomba, 0);
            } else {
                tomba->contactSide &= 0xFB;
            }
            tomba->y += 8;
            POS_Y(tomba) += abs(tomba->speed) << 8;
        } else {
            tomba->timer2 = 0;
            f_AdvanceTombaAlongMovementVector(tomba, 1);
            tomba->y += 0xA;
        }
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        /* targetYaw = the pull of the slope */
        if (tomba->targetYaw == 0) {
            if (tomba->speed > 0) {
                tomba->speed = tomba->speed + 0x80;
            } else {
                tomba->speed = tomba->speed - 0x80;
            }
        } else {
            tomba->speed = tomba->speed + (tomba->targetYaw >> 1);
        }
        if (tomba->speed > 0x2400) {
            tomba->speed = 0x2400;
        } else if (tomba->speed < -0x2400) {
            tomba->speed = -0x2400;
        }
        f_ResolveTombaGroundTerrainContact(tomba);
        /* flat ground */
        if (tomba->onGround & 0x80) {
            tomba->timer2 = 0;
            f_PlayTombaTerrainContactSound(tomba);
            if (tomba->unk144 < 2) {
                tomba->unk144 = 0;
            }
            if (f_TryStartTombaContactAction(tomba) == 0) {
                if (tomba->speed >= 0) {
                    tomba->facing = 0;
                } else {
                    tomba->facing = 1;
                }
                tomba->unk177 |= 1;
                tomba->supportY += tomba->speed >> 4;
                tomba->step++;
            }
            f_UpdateTombaModelOrientationFromFacing(tomba);
        } else if (tomba->timer2 > 0x14) {
            /* 20 frames in the air: he falls */
            tomba->speed = tomba->speed / 2;
            f_DetachTombaFromSupport(tomba, 0);
        }
        break;
    case 2: /* on the flat part */
        if (tomba->timer++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            tomba->timer = 0;
        }
        /* pressing a direction brakes */
        if (g_ButtonsHeld & PAD_DIRECTIONS) {
            f_SelectTombaContactAnimation6AOr6C(tomba, 2, 1);
            if (g_ButtonsPressedThisFrame & PAD_DIRECTIONS) {
                v = abs(tomba->speed);
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (tomba->facing == 0) {
                    tomba->speed = t;
                } else {
                    tomba->speed = -t;
                }
            }
        } else {
            f_SelectTombaContactAnimation6AOr6C(tomba, 2, 0);
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        m = abs(tomba->targetYaw);
        /* He brakes more with some clothes on. */
        if (tomba->appearanceFlags & 0x640) {
            if (m <= 0xA0) {
                v = abs(tomba->speed);
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (tomba->facing == 0) {
                    tomba->speed = t;
                } else {
                    tomba->speed = -t;
                }
            } else if (tomba->facing == 0) {
                if ((s16)(tomba->speed = tomba->speed + tomba->targetYaw - 0x40) < 0) {
                    tomba->speed = 0;
                }
            } else {
                if ((s16)(tomba->speed = tomba->speed + tomba->targetYaw + 0x40) > 0) {
                    tomba->speed = 0;
                }
            }
        } else {
            if (m <= 0x80) {
                v = abs(tomba->speed);
                t = v;
                if (v != 0) {
                    t = v - 0x80;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (tomba->facing == 0) {
                    tomba->speed = t;
                } else {
                    tomba->speed = -t;
                }
            } else {
                tomba->speed = tomba->speed + tomba->targetYaw;
                if (tomba->facing == 0) {
                    if (tomba->speed < 0) {
                        tomba->speed = 0;
                    }
                } else if (tomba->speed > 0) {
                    tomba->speed = 0;
                }
            }
        }
        if (tomba->speed > 0x2400) {
            tomba->speed = 0x2400;
        } else if (tomba->speed < -0x2400) {
            tomba->speed = -0x2400;
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        /* still sliding */
        if (tomba->subState == 0x36) {
            tomba->unk177 |= 1;
            tomba->supportY += tomba->speed >> 4;
            /* jump, action, or stop */
            if (tomba->onGround & 0x80) {
                if (f_IsJumpButtonPressed() != 0) {
                    tomba->contactAction = 0;
                    tomba->unk177 = 0;
                    tomba->subState = 2;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    f_UpdateTombaModelOrientationFromFacing(tomba);
                } else if (f_TryStartTombaContactAction(tomba) != 0) {
                    f_UpdateTombaModelOrientationFromFacing(tomba);
                } else if (tomba->speed == 0 || (tomba->contactSide != 0 && (tomba->contactSide & 1) == tomba->facing)) {
                    tomba->contactAction = 0;
                    tomba->unk177 = 0;
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    f_ResetTombaControlState(tomba);
                }
            }
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
}

/* Tomba slides on his belly (the lower animation) down a slope, with the same brakes as standing up. */
void f_UpdateTombaIceSlideOnBelly(Tomba *tomba) {
    s16 v;
    s16 t;
    s16 m;

    switch (tomba->step) {
    case 0:
        f_ClearTombaInteractionState(tomba);
        f_PlaySoundEffect(0x82, 0, 0);
        tomba->airState = 0;
        tomba->supportState = 0;
        tomba->velY = 0;
        f_SelectTombaContactAnimation6AOr6C(tomba, 1, 0);
        tomba->supportY = 0;
        tomba->onGround = 0;
        tomba->timer = 0;
        tomba->timer2 = 0;
        /* a push to start */
        if (tomba->speed >= 0) {
            tomba->speed = tomba->speed + 0x600;
            tomba->facing = 0;
        } else {
            tomba->speed = tomba->speed - 0x600;
            tomba->facing = 1;
        }
        tomba->unk177 |= 1;
        tomba->supportY += tomba->speed >> 4;
        tomba->step++;
    case 1: /* on the slope; a noise every 12 frames */
        if (tomba->timer++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            tomba->timer = 0;
        }
        if (g_ButtonsHeld & PAD_DIRECTIONS) {
            f_SelectTombaContactAnimation6AOr6C(tomba, 1, 1);
            /* pressing a direction brakes */
            if (g_ButtonsPressedThisFrame & PAD_DIRECTIONS) {
                v = abs(tomba->speed);
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (tomba->facing == 0) {
                    tomba->speed = t;
                } else {
                    tomba->speed = -t;
                }
            }
        } else {
            f_SelectTombaContactAnimation6AOr6C(tomba, 1, 0);
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        m = abs(tomba->targetYaw);
        /* With some clothes he brakes more. */
        if (tomba->appearanceFlags & 0x640) {
            if (m <= 0xA0) {
                v = abs(tomba->speed);
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (tomba->facing == 0) {
                    tomba->speed = t;
                } else {
                    tomba->speed = -t;
                }
            } else if (tomba->facing == 0) {
                if ((s16)(tomba->speed = tomba->speed + tomba->targetYaw - 0x40) < 0) {
                    tomba->speed = 0;
                }
            } else {
                if ((s16)(tomba->speed = tomba->speed + tomba->targetYaw + 0x40) > 0) {
                    tomba->speed = 0;
                }
            }
        } else {
            if (m <= 0x80) {
                v = abs(tomba->speed);
                t = v;
                if (v != 0) {
                    t = v - 0x80;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (tomba->facing == 0) {
                    tomba->speed = t;
                } else {
                    tomba->speed = -t;
                }
            } else {
                tomba->speed = tomba->speed + tomba->targetYaw;
                if (tomba->facing == 0) {
                    if (tomba->speed < 0) {
                        tomba->speed = 0;
                    }
                } else if (tomba->speed > 0) {
                    tomba->speed = 0;
                }
            }
        }
        if (tomba->speed > 0x2400) {
            tomba->speed = 0x2400;
        } else if (tomba->speed < -0x2400) {
            tomba->speed = -0x2400;
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        /* jump, action, or stop */
        if (tomba->subState == 0x37) {
            tomba->unk177 |= 1;
            tomba->supportY += tomba->speed >> 4;
            if (tomba->onGround & 0x80) {
                if (f_IsJumpButtonPressed() != 0) {
                    tomba->contactAction = 0;
                    tomba->unk177 = 0;
                    tomba->subState = 2;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    f_UpdateTombaModelOrientationFromFacing(tomba);
                } else if (f_TryStartTombaContactAction(tomba) != 0) {
                    f_UpdateTombaModelOrientationFromFacing(tomba);
                } else if (tomba->speed == 0 || (tomba->contactSide != 0 && (tomba->contactSide & 1) == tomba->facing)) {
                    tomba->contactAction = 0;
                    tomba->unk177 = 0;
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    f_ResetTombaControlState(tomba);
                }
            }
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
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

extern u16 g_WaterHeight;
extern s16 g_GroundHeight_s16;
s32 f_SpawnTombaSnowFootstep(Actor *actor, u8 *b) {
    s16 v[6];
    s32 t;
    switch ((U16_AT(b, 0x6A) >> 8) & 0xF) {
    case 0:
    case 3:
        t = S16_AT(b, 0x6A);
        if (t & 0xF000) {
            return 0;
        }
        if (t == 0) {
            break;
        }
        if (g_ScriptedInteractionMode_u8 != 0) {
            return 0;
        }
        if (actor->hitAngle != 0) {
            return 0;
        }
        if (abs(S16_AT(b, 0x44)) < 0xC11) {
            return 0;
        }
        if (rand() & 0xF0) {
            return 0;
        }
        if (b[0x61] != 0) {
            return 0;
        }
        v[1] = S16_AT(b, 0x2E);
        v[3] = S16_AT(b, 0x32) + U16_AT(b, 0x62);
        v[5] = S16_AT(b, 0x36);
        f_SpawnSnowFireflyActor(v, 2, 0);
        actor->hitAngle = 0xB4;
        break;
    case 1:
        v[1] = actor->x;
        v[3] = g_WaterHeight;
        v[5] = actor->z;
        if (b[0x145] != 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x515, v, -0xA);
            v[3] += 0x50;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x514, v, -0xA);
            f_PlaySoundEffect(7, 0, 0);
            return 2;
        }
        f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        return 1;
    case 2:
        if (f_QueryActorTerrainSurface(actor, actor->y) == 0) {
            break;
        }
        if (S16_AT(b, 0x32) + S16_AT(b, 0x84) - g_GroundHeight_s16 < 0x15) {
            return 4;
        }
        v[1] = actor->x;
        v[3] = g_GroundHeight_s16;
        v[5] = actor->z;
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x515, v, -0xA);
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

u8 *f_SpawnSnowFireflyActor();
s32 f_SpawnTombaSlideSnow(Actor *actor, u8 *b) {
    s16 v[6];
    switch ((U16_AT(b, 0x6A) >> 8) & 0xF) {
    case 0:
        if (b[0x16A] == 10) {
            v[1] = actor->x;
            v[3] = actor->y + 0x28;
            v[5] = actor->z;
            f_SpawnTransientEffectAtFixedPosition(0x513, v, -0x32);
            return 1;
        }
        break;
    case 5:
        if (f_QueryActorTerrainSurface(actor, actor->y)) {
            if (S16_AT(b, 0x32) + S16_AT(b, 0x84) - g_GroundHeight_s16 < 0x15) {
                return 0;
            }
            v[1] = actor->x;
            v[3] = g_GroundHeight_s16 - 0x28;
            v[5] = actor->z;
            f_SpawnTransientEffectAtFixedPosition(0x513, v, -0x32);
            if ((rand() & 7) == 0 && b[0x61] == 0 && g_ScriptedInteractionMode_u8 == 0) {
                f_SpawnSnowFireflyActor(v, 2, 0);
            }
            return 1;
        }
        break;
    case 6:
        v[1] = actor->x;
        v[3] = g_WaterHeight - 0x28;
        v[5] = actor->z;
        f_SpawnTransientEffectAtFixedPosition(0x513, v, -0x32);
        return 1;
    default:
        return 0;
    }
    return 0;
}

typedef struct { s16 x, y, z, pad; } SV;
extern u8 D_80140378[];
extern u8 D_80140370[];
extern SV g_ScratchVectorA_SV;
extern SV g_ScratchVectorB;
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern void ApplyMatrixSV();
void f_UpdateTombaSnowTrail(u8 *a, u8 *b) {
    s16 v[6];
    s16 d;
    s16 t;
    s32 r;

    if (g_PurifiedAreas & 0x10) {
        if (a[0x2B] != 0) {
            a[0x2B]--;
        }
        switch (a[5]) {
        case 0:
            r = f_SpawnTombaSnowFootstep(a, b);
            if (r == 0) {
                break;
            }
            a[5] = r;
            if (r == 2) {
                S16_AT(a, 0xE) = 10;
                break;
            }
            d = abs(S16_AT(b, 0x44));
            if (d > 0x3800) {
                d = 0x3800;
            }
            S16_AT(a, 0xE) = D_80140378[d >> 11];
            if (d > 0x800) {
                a[6] = 0;
                break;
            }
            a[6] = 1;
            break;
        case 1:
        case 3:
            if (--S16_AT(a, 0xE) == 0 || (a[6] != 0 && (abs(S16_AT(b, 0x44)) > 0x800 || b[0x145] != 0))) {
                a[5] = 0;
            }
            break;
        case 2:
            if (--S16_AT(a, 0xE) == 0) {
                a[5] = 0;
            }
            break;
        case 4:
            a[5] = 0;
            break;
        }
        return;
    }
    switch (a[5]) {
    case 0:
        t = abs(S16_AT(b, 0x44));
        d = t;
        if (b[0x145] != 0 || t >= 0x800) {
            if (f_SpawnTombaSlideSnow(a, b)) {
                a[5] = 1;
                if (t > 0x3800) {
                    d = 0x3800;
                }
                S16_AT(a, 0xE) = D_80140370[d >> 11];
            }
        }
        break;
    case 1:
        if (--S16_AT(a, 0xE) == 0) {
            a[5] = 0;
        }
        break;
    }
    switch (a[6]) {
    case 0:
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        if ((b[5] == 0 && b[6] < 3) || b[5] == 1) {
            g_ScratchVectorA_SV.x = 0x46;
            g_ScratchVectorA_SV.y = -0x14;
            g_ScratchVectorA_SV.z = 0;
            ApplyMatrixSV(*(u8 **)(b + 0xC4) + 0x18, &g_ScratchVectorA_SV, &g_ScratchVectorB);
            v[1] = U16_AT(*(u8 **)(b + 0xC4), 0x2C) + g_ScratchVectorB.x;
            v[3] = U16_AT(*(u8 **)(b + 0xC4), 0x30) + g_ScratchVectorB.y;
            v[5] = U16_AT(*(u8 **)(b + 0xC4), 0x34) + g_ScratchVectorB.z;
            f_SpawnTransientEffectAtFixedPosition(0x50B, v, -0x14);
            a[7] = (rand() & 0x1F) + 0x1E;
            a[6]++;
        }
        break;
    case 2:
        if (--a[7] == 0) {
            a[6]--;
        }
        break;
    }
}

void f_LoadAreaExtraDataTask_80115EB0(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

/* Updates Tomba hanging on an actor of this area. */
s32 f_UpdateTombaClingAttachment(Tomba *tomba, void *k)
{
    u8 *t = tomba->supportTarget;

    if (t[2] == 1) {
        if (t[3] >= 0x62) {
            f_UpdateTombaClingToPole(tomba, t, k, 1);
            return 0;
        }
        f_UpdateTombaClingToPole(tomba, t, k, 0);
        if (!(g_PurifiedAreas & 0x10)) {
            if (!(tomba->appearanceFlags & 0x40)) {
                return 1;
            }
        }
    }
    return 0;
}

void f_UpdateFreezingTombaIceActor();
void f_UpdateSantaSackActor();
void f_UpdateBigIcePigActor();
void f_UpdateTrampolineActor();
void f_SpawnFreezingTombaIceActor(void) {
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);

    if (p != NULL) {
        VOIDP_AT(p, 0x1C) = f_UpdateFreezingTombaIceActor;
        p[0x2] = 0;
        p[0x3] = 1;
        p[0x28] = (p[0x28] | 0x80);
    }
}

void f_SlideTombaDownIcyPole(Tomba *tomba, s32 b) {
    f_SetTombaAnimationIfChanged(tomba, 0x3D, 0);
    f_UpdateTombaClingVerticalMotion(tomba, b, 0x85);
    if (!(g_FrameCounter_u16 & 3)) {
        f_PlaySoundEffect(0x27, -3, -0x46);
    }
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
s32 f_TurnTombaAroundPole(u8 *a) {
    s32 x;
    U16_AT(a, 0x42) += U16_AT(a, 0x154);
    x = a[0x147];
    if (a[0x15C] == x) {
        U16_AT(a, 0x56) -= U16_AT(a, 0x154);
    } else {
        U16_AT(a, 0x56) += U16_AT(a, 0x154);
    }
    if (S16_AT(a, 0x42) > 0x800) {
        if (a[0x147] == 0) {
            a[0x147] = 1;
            a[0x149] = 3;
            a[0x14A] = 3;
            U16_AT(a, 0x56) = U16_AT(a, 0x140) + 0x800;
        } else {
            a[0x147] = 0;
            a[0x149] = 2;
            a[0x14A] = 2;
            U16_AT(a, 0x56) = U16_AT(a, 0x140);
        }
        S16_AT(a, 0x42) = 0;
        a[7] = 3;
        S16_AT(a, 0x154) = 0;
        a[0] &= 3;
        return 1;
    }
    return 0;
}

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
    if (b[0xC] == 4 && b[2] == 8) {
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

extern u16 g_GroundHeight;
void f_SpawnWaterEntryEffectsAtActor(u8 *a)
{
    s16 v[8];

    v[1] = *(u16 *)(a + 0x2E);
    v[3] = g_GroundHeight;
    v[5] = *(u16 *)(a + 0x36);
    f_SpawnFlaggedTransientEffectAtFixedPosition(0x515, v, -0xA);
    v[3] += 0x50;
    f_SpawnFlaggedTransientEffectAtFixedPosition(0x514, v, -0xA);
    f_PlaySoundEffect(7, 0, 0);
}

extern u8 g_SceneState_u8Array_11[];
extern u8 g_AreaSection_u8_9;
extern u8 D_80140550[];
extern u8 g_KujaraRanchExteriorPlacements[];
extern u8 *g_KujaraRanchPlacementTablesByScene[];
u8 *f_AllocateActor();
static inline u8 *GB04(void)
{
    return g_SceneState_u8Array_11;
}
/* Walks one sentinel-terminated 16-byte Kujara Ranch placement table, evaluates area and quest gates,
 * allocates matching actors, and copies position, mode, and lifecycle callback fields. */
void f_SpawnKujaraRanchSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    /* section 7 has its own table */
    if (mode == 0) {
        if (g_AreaSection_u8_9 == 7) {
            e = D_80140550;
        } else {
            e = g_KujaraRanchExteriorPlacements;
        }
    } else {
        e = g_KujaraRanchPlacementTablesByScene[mode];
    }
    S16_AT(actor, 0x8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        /* e[0xB]: 1 only before the area is purified, 2 only when time is not stopped */
        if (e[0xB] == 1 && ((U16_AT(GS04(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS04()[3] != 0) {
            goto next;
        }
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* e[0xA] = the condition; e[3] = the subtype */
        switch (e[0xA]) {
        case 0:
            break;
        case 1: /* not an actor: the place Tomba comes back to */
            if (mode == 3) {
                GB04()[0x45] = 1;
            } else {
                GB04()[0x45] = 0;
            }
            U16_AT(GB04(), 8) = U16_AT(e, 4);
            U16_AT(GB04(), 0xA) = U16_AT(e, 6);
            U16_AT(GB04(), 0xC) = U16_AT(e, 8);
            break;
        case 2:
        case 3:
        case 4:
            if (GS04()[0x5A] != 0xFF) {
                break;
            }
            goto next;
        case 12:
            if (!(U16_AT(GS04(), 0x5E6) & 0x10)) {
                goto next;
            }
            if (GS04()[0xC9] & 0x10) {
                goto next;
            }
        case 5:
            if (GS04()[0x3C] == 0) {
                goto next;
            }
            break;
        case 7:
            if (GS04()[0x158] == 0) {
                break;
            }
            goto next;
        case 8:
            if (GS04()[0x5D] == 0) {
                break;
            }
            goto next;
        case 9:
            switch (e[3]) {
            case 0:
                if (GS04()[0x5C] != 0xFF) {
                    break;
                }
                goto next;
            case 1:
                if (GS04()[0x5D] == 0) {
                    goto next;
                }
                break;
            }
            break;
        case 6:
        case 10:
        case 11:
            if (GS04()[0x58] != 0xFF) {
                break;
            }
            goto next;
        case 13:
            if (GS04()[0x144] & 2) {
                goto next;
            }
            if (GS04()[0xB9] != 1) {
                break;
            }
            goto next;
        case 17:
            if (!(GS04()[0x197] & 0x80)) {
                break;
            }
            goto next;
        case 19:
            switch (e[3]) {
            case 0:
                if ((GS04()[0x19A] & 0xF) >= 2) {
                    goto next;
                }
                if (GS04()[0x197] & 0x80) {
                    break;
                }
                goto next;
            case 1:
                if ((GS04()[0x19A] & 0xF0) < 0x11) {
                    goto spawn;
                }
                goto next;
            }
            break;
        case 20:
            if (!(GS04()[0x19C] & 0x80)) {
                break;
            }
            goto next;
        case 21:
            if (((GS04()[0x17C] >> (e[3] << 1)) & 3) < 2) {
                break;
            }
            goto next;
        case 22:
            if (((GS04()[0x17C] >> (e[3] << 1)) & 3) == 2) {
                break;
            }
            goto next;
        case 23:
            if ((s8)GS04()[0xB9] <= 0) {
                goto next;
            }
            if (!(GS04()[0xB9] & 4)) {
                break;
            }
            goto next;
        case 24:
            if ((s8)GS04()[0xB9] <= 0) {
                goto next;
            }
            if (!(GS04()[0xB9] & 0x10)) {
                break;
            }
            goto next;
        case 25:
            if ((s8)GS04()[0xB9] <= 0) {
                goto next;
            }
            if (!(GS04()[0xB9] & 0x40)) {
                break;
            }
            goto next;
        case 26:
            if (!((GS04()[0x1B3] >> e[3]) & 1)) {
                break;
            }
            goto next;
        case 27:
            if (GS04()[0x158] == 1) {
                break;
            }
            goto next;
        case 28:
            if (!(U16_AT(GS04(), 0x5E6) & 0x10)) {
                goto next;
            }
            break;
        case 29:
            if (GS04()[0x296] != 0) {
                goto next;
            }
            if (GS04()[0xA5] != 0xFF) {
                break;
            }
            goto next;
        case 30:
            if (GS04()[0x1DE] < 3) {
                break;
            }
            if (GS04()[0x1D8] == 0) {
                goto next;
            }
            break;
        }
    spawn: /* It is wanted: create it with the callback in the table. */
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
            /* The scene keeps a list of what it created. */
            if (mode != 0) {
                *(u8 **)((u8 *)actor + (S16_AT(actor, 0x8) << 2) + 0xC) = p;
                S16_AT(actor, 0x8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

typedef struct {
    u8 *cur;
    u8 *data;
    s16 x;
    s16 y;
} RanchAnim;
typedef struct {
    s16 x, y, w, h;
} RanchRect;
extern RanchAnim D_80140BAC[];
extern RanchAnim D_8014097C[];
extern u8 D_801442C8[];
/* Initializes or advances the purified/unpurified Kujara Ranch VRAM animation streams selected by
 * PurifiedAreas bit 0x10. */
void f_UpdateKujaraRanchAmbientAnimation(s32 mode) {
    RanchRect r;
    s32 n;
    RanchAnim *e;
    s32 i;
    u8 *d;

    if (g_PurifiedAreas & 0x10) {
        n = 2;
        e = D_80140BAC;
    } else {
        n = 1;
        e = D_8014097C;
    }
    if (mode == 0) {
        for (i = 0; i < n; i++) {
            D_801442C8[i] = 0;
        }
    } else {
        for (i = 0; i < n; i++, e++) {
            if ((s8)--D_801442C8[i] <= 0) {
                if (e->cur[0] == 0xFF) {
                    e->cur -= e->cur[1];
                }
                d = e->data + e->cur[0] * 32;
                D_801442C8[i] = e->cur[1];
                r.x = e->x;
                r.y = e->y;
                r.w = 0x10;
                r.h = 1;
                LoadImage(&r, d);
                e->cur += 2;
            }
        }
    }
}

extern s32 f_UpdateInteriorSceneHandoff();
/* Spawns active Kujara Ranch placement tables and persistent pickups, manages exterior/interior handoff,
 * updates ambient animation, and initializes area render resources. */
void f_UpdateKujaraRanchSceneController(Actor *actor) {
    u8 *s;
    s32 k;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnKujaraRanchSceneActorsFromPlacementTable(actor, 0);
        f_ConfigureSoundEffectVoicePartitions(0);
        s = g_SceneState_u8Array;
        if (s[0xE] != 0 && s[0xF] == 1) {
            actor->subtype = s[0xF] + 1;
            f_SpawnKujaraRanchSceneActorsFromPlacementTable(actor, 2);
            actor->subState = 3;
            actor->subStep = 2;
        }
        f_UpdateKujaraRanchAmbientAnimation(0);
        f_InitializeKujaraRanchUnpurifiedTextureVariants();
        f_SpawnTransientEffect(0x500, 0);
        f_ConfigureSoundEffectVoicePartitions(0);
        k = 6;
        if (g_AreaSection == 7) {
            k = 0x1E;
        }
        f_SpawnPersistentPickupPlacementTable(k, 0);
        f_InitializeKujaraCircularRenderVertexTable();
        break;
    case 1:
        f_SetCommonAudioMixTarget(0x1FFF);
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnKujaraRanchSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        f_UpdateKujaraRanchAmbientAnimation(1);
        f_PruneRetiredInteriorSceneChildren(actor);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

extern s32 f_TestAndQueueActorForRender();
extern u8 g_TombaZone;
static inline s32 cls(s32 v)
{
    s32 r;
    u8 w = v;

    if ((u32)(v - 1) < 7) {
        r = 1;
    } else if (v == 8) {
        r = 5;
    } else if (v == 9) {
        r = 3;
    } else if ((u32)(v - 10) < 3) {
        r = 2;
    } else if ((u32)(v - 13) < 2) {
        r = 6;
    } else if ((u32)(v - 15) < 7) {
        r = 4;
    } else if ((u32)(v - 0x16) < 4 || (u32)(v - 0x27) < 4) {
        r = 8;
    } else if ((u32)(v - 0x21) < 6) {
        r = 1;
    } else {
        { u32 t = w - 0x1A; r = t < 7; }
    }
    return r;
}
/* Maps the actor's approximate-location byte and the player's current approximate location into Kujara Ranch
 * visibility groups. It queues the actor for rendering only when the two groups overlap and returns the
 * render-test result. */
s32 f_TestKujaraRanchActorVisibleForApproxLocation(Actor *actor)
{
    s32 c = cls(actor->zone);
    if (c & cls(g_TombaZone)) {
        return f_TestAndQueueActorForRender(actor, c);
    }
    return 0;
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
extern s16 g_TombaY_s16;
extern u16 *g_FileTableEntry19;
extern u16 *g_FileTableEntry8;
void f_CollectMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    u16 *tb;
    u16 x;
    s32 ang, r, dx, dz;
    s32 t;
    u16 y;
    T2CamD0 *c0;

    c0 = &g_Camera_T2CamD0;
    D_800A3F94 = 0x155;
    t = c0->ry;
    y = c0->y;
    t &= 0xFFF;
    if (g_Tomba_zone >= 0x2C) {
        u16 *tb2 = g_FileTableEntry19;
        D_800A3F90 = 0x5000;
        *(u16 **)(a + 0xC) = tb2;
    } else {
        *(u16 **)(a + 0xC) = g_FileTableEntry8;
        if (g_PurifiedAreas & 0x10) {
            D_800A3F90 = 0x3700;
        } else if ((s16)y >= 0x1A90 && t < 0x400 && g_TombaY_s16 >= -0x257F) {
            D_800A3F90 = 0x3C00;
            D_800A3F94 = 0x1C7;
        } else {
            D_800A3F90 = 0x1B80;
        }
    }
    c = &g_Camera_T2CamD0;
    tb = *(u16 **)(a + 0xC);
    x = tb[0];
    *(u16 *)(a + 8) = x;
    tb = (u16 *)tb[1];
    *(u16 *)(a + 0xA) = (u32)tb;
    ang = (-(s16)c->ry - D_800A3F94) & 0xFFF;
    v0.vx = c->x;
    v0.vy = c->y;
    v1.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    v0.vx -= (rsin(-(s16)c->ry) * 960) >> 12;
    v0.vy -= (rcos(-(s16)c->ry) * 960) >> 12;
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
static inline void tri_span_70a8(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (r >= S16_AT(a, 8)) r = S16_AT(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = *(s16 **)(a + 0xC);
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
        for (y = y0; y < y1; y++) { tri_span_70a8(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span_70a8(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span_70a8(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span_70a8(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
    }
}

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
extern s32 D_1F800080_s32;
extern s32 D_1F800084;
extern s32 D_1F800088;
u32 *f_DrawOverlayGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, b, e;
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
                p->rgb2 = (c << 4) & 0xF0F0F0;
                c >>= 24;
                if (c & 8) {
                    if ((u32)(g_TombaZone - 15) < 3) {
                        goto next;
                    }
                } else if ((c & 0x20) && g_ContactAngle_s32 != 0) {
                    goto next;
                }
                T2_stsz1(&D_1F800080_s32);
                T2_stsz2(&D_1F800084);
                T2_stsz3(&D_1F800088);
                mode = c & 3;
                if (mode == 1) {
                    a = D_1F800080_s32;
                    b = D_1F800084;
                    if (b < a) {
                        e = D_1F800088;
                        if (e < a) {
                            e = a;
                        }
                        *otz = e >> 2;
                    } else {
                        e = D_1F800088;
                        if (e < b) {
                            e = b;
                        }
                        *otz = e >> 2;
                    }
                } else if (mode == 2) {
                    a = D_1F800080_s32;
                    b = D_1F800084;
                    if (a < b) {
                        e = D_1F800088;
                        if (a < e) {
                            e = a;
                        }
                        *otz = e >> 2;
                    } else {
                        e = D_1F800088;
                        if (b < e) {
                            e = b;
                        }
                        *otz = e >> 2;
                    }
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
    next:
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
#define MAX2(x, y) ((x) > (y) ? (x) : (y))
#define MIN2(x, y) ((x) < (y) ? (x) : (y))
u32 *f_DrawOverlayGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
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
                        c >>= 24;
                        if (c & 8) {
                            if ((u32)(g_TombaZone - 0xF) < 3) {
                                goto next;
                            }
                        } else if (c & 0x20) {
                            if (g_ContactAngle_s32 != 0) {
                                goto next;
                            }
                        }
                        mode = c & 3;
                        if (mode != 0) {
                            T2_stsz0(&D_1F800080_s32);
                            T2_stsz1(&D_1F800084);
                            T2_stsz2(&D_1F800088);
                            T2_stsz3(&D_1F80008C_s32);
                            if (mode == 1) {
                                a = MAX2(D_1F800080_s32, D_1F800084);
                                e = MAX2(D_1F800088, D_1F80008C_s32);
                                b = MAX2(a, e);
                            } else {
                                a = MIN2(D_1F800080_s32, D_1F800084);
                                b = MIN2(D_1F800088, D_1F80008C_s32);
                                b = MIN2(a, b);
                            }
                            do {
                                *otz = b >> 2;
                            } while (0);
                        } else {
do {
                            T2_avsz4();
                            T2_stotz(otz);
} while (0);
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
    next:
        f += 11;
    }
    g_UiPrimitiveCursor = p;
    return f;
}

typedef struct { s16 x, y, w, h; } PalRect;
extern void StoreImage();
extern void LoadImage();
extern s32 DrawSync();
/* Reads a 16-pixel VRAM strip, blends nonzero PSX colors toward the supplied tint intensity, and uploads the
 * transformed strip to a destination coordinate. */
s32 f_TintKujaraRanchTextureStrip(s32 x, s32 y, s32 dx, s32 dy, s32 s) {
    PalRect rect;
    u16 buf[16];
    s32 i;
    u16 c, r, g, b;
    u16 stp;

    rect.x = x;
    rect.y = y;
    rect.w = 16;
    rect.h = 1;
    StoreImage(&rect, buf);
    DrawSync(0);
    for (i = 0; i < 16; i++) {
        c = buf[i];
        stp = c & 0x8000;
        if (c != 0) {
            r = c & 0x1F;
            g = (c >> 5) & 0x1F;
            b = (c >> 10) & 0x1F;
            if (stp) {
                r = r * (32 - s);
                g = g * (32 - s);
                b = b * (32 - s);
            } else {
                r = r * (32 - s) + s * 18;
                g = g * (32 - s) + s * 17;
                b = b * (32 - s) + s * 23;
            }
            r >>= 5;
            g >>= 5;
            b >>= 5;
            if (r >= 32) r = 31;
            if (g >= 32) g = 31;
            if (b >= 32) b = 31;
            buf[i] = stp | (b << 10) | (g << 5) | r;
        }
    }
    rect.x = dx;
    rect.y = dy;
    LoadImage(&rect, buf);
    return DrawSync(0);
}

typedef struct {
    u8 b[8];
} Bytes8;
extern u8 D_80140BC4[];
extern Bytes8 D_80109D64;
/* Builds two banks of sixteen tinted Kujara Ranch VRAM strips while the ranch is unpurified. */
void f_InitializeKujaraRanchUnpurifiedTextureVariants(void) {
    Bytes8 unused = D_80109D64;
    s32 i;
    s32 j;
    s32 y;
    s16 x;
    u8 tint;
    s32 y2;

    if (g_PurifiedAreas & 0x10) {
        return;
    }
    for (i = 0; i < 16; i++) {
        y = 0x100;
        j = 0xB5;
        x = ((i & 0xF) << 4) + 0x280;
        tint = D_80140BC4[i];
        for (; j < 0x100; j++, y++) {
            f_TintKujaraRanchTextureStrip(0x2F0, j, x, (s16)y, tint);
        }
    }
    for (i = 0; i < 16; i++) {
        y2 = 0x180;
        j = 0x1B1;
        x = ((i & 0xF) << 4) + 0x280;
        tint = D_80140BC4[i];
        for (; j < 0x200; j++, y2++) {
            f_TintKujaraRanchTextureStrip(0x230, j, x, (s16)y2, tint);
        }
    }
}

typedef struct {
    s16 x, y, w, h;
} Rect7F68;
typedef struct { unsigned addr : 24; unsigned len : 8; } PTag7F68;
typedef struct {
    PTag7F68 tag;
    u32 code[5];
} Move7F68;
extern Move7F68 *g_UiPrimitiveCursor_Move7F68Ptr;
extern u32 *g_RenderOrderingTables;
#define setaddr_(p, _addr) (((PTag7F68 *)(p))->addr = (u32)(_addr))
#define getaddr_(p) (u32)(((PTag7F68 *)(p))->addr)
#define ADDPRIM(ot, p) setaddr_(p, getaddr_(ot)), setaddr_(ot, p)
void f_CopySkyStripsInVram(void)
{
    Rect7F68 r;
    Move7F68 *p;
    Move7F68 *q;
    s32 i;
    s32 j;

    for (i = 0; i < 0x10; i++) {
        j = (i * 0xDD * 4) / 16 + 0x100;
        r.x = ((i & 0xF) << 4) + 0x280;
        p = g_UiPrimitiveCursor_Move7F68Ptr;
        r.y = 0x100;
        r.w = 0x10;
        r.h = 0x4B;
        SetDrawMove(p, &r, 0x2F0, 0xB5);
        g_UiPrimitiveCursor_Move7F68Ptr = p + 1;
        ADDPRIM(&g_RenderOrderingTables[j], p);
        j = (i * 0xDD * 4) / 16 + 0x100;
        r.x = ((i & 0xF) << 4) + 0x280;
        r.y = 0x180;
        r.w = 0x10;
        r.h = 0x4F;
        SetDrawMove(p + 1, &r, 0x230, 0x1B1);
        g_UiPrimitiveCursor_Move7F68Ptr = p + 2;
        ADDPRIM(&g_RenderOrderingTables[j], p + 1);
    }
    q = g_UiPrimitiveCursor_Move7F68Ptr;
    r.x = 0x370;
    r.y = 0x100;
    r.w = 0x10;
    r.h = 0x4B;
    SetDrawMove(q, &r, 0x2F0, 0xB5);
    g_UiPrimitiveCursor_Move7F68Ptr = q + 1;
    ADDPRIM(&g_RenderOrderingTables[0x7FF], q);
    r.x = 0x370;
    r.y = 0x180;
    r.w = 0x10;
    r.h = 0x4F;
    SetDrawMove(q + 1, &r, 0x230, 0x1B1);
    g_UiPrimitiveCursor_Move7F68Ptr = q + 2;
    ADDPRIM(&g_RenderOrderingTables[0x7FF], q + 1);
}

extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u16 g_TombaX_u16;
extern u16 g_TombaZ_u16;
extern u16 D_801442CC;
extern u16 D_801442CE;
extern s16 D_80140BD4[];
extern s16 D_80140BF4;
extern s16 D_80140BF6;
extern s16 D_80140BF8;
void f_DrawRanchSkyParallax(void) {
    s16 xy[2];
    s32 pad[2];
    s32 pp;
    s32 flag;
    u8 *p = g_UiPrimitiveCursor_u8Ptr;
    u8 *g;
    u32 *ot;
    s32 x;
    s32 y, y0, y1;
    u16 cx, cz, ox, oz;
    D_80140BD4[0] = g_TombaX_u16;
    D_80140BD4[2] = g_TombaZ_u16;
    D_80140BD4[4] = D_801442CC;
    D_80140BD4[6] = D_801442CE;
    D_801442CC = g_TombaX_u16;
    D_801442CE = g_TombaZ_u16;
    RotTransPers(D_80140BD4, xy, &pp, &flag);
    if (flag >= 0) {
        g = g_Camera;
        x = (s16)((S16_AT(g, 0x22) - 0x400) * 31 / 100 + ((0x295F - S16_AT(g, 0xA)) >> 2) - 0x140);
        y = (u16)xy[1];
        if (x < 0x140) {
            y0 = y - 0x60;
            y1 = y + 0x30;
            do {
                if (x >= -0xA0) {
                    S32_AT(p, 4) = 0x808080;
                    S32_AT(p, 0x10) = 0x808080;
                    S32_AT(p, 0x1C) = 0x808080;
                    S32_AT(p, 0x28) = 0x808080;
                    p[0xC] = (u8)D_80140BF4 + 0x3F;
                    p[0x18] = (u8)D_80140BF4;
                    p[0x24] = (u8)D_80140BF4 + 0x3F;
                    p[0x30] = (u8)D_80140BF4;
                    S16_AT(p, 8) = x;
                    S16_AT(p, 0x20) = x;
                    S16_AT(p, 0xA) = y0;
                    S16_AT(p, 0x16) = y0;
                    S16_AT(p, 0x22) = y1;
                    S16_AT(p, 0x2E) = y1;
                    p[0xD] = (u8)D_80140BF6;
                    S16_AT(p, 0x14) = x + 0xA0;
                    S16_AT(p, 0x2C) = x + 0xA0;
                    p[0x19] = (u8)D_80140BF6;
                    S16_AT(p, 0xE) = 0x39F7;
                    p[0x25] = (u8)D_80140BF6 + 0x3F;
                    S16_AT(p, 0x1A) = 0x2C;
                    p[0x31] = (u8)D_80140BF6 + 0x3F;
                    p[7] = 0x3E;
                    do {
                        ot = g_RenderOrderingTables;
                        S32_AT(p, 0) = ot[9] | 0x0C000000;
                    } while (0);
                    ot[9] = (u32)p;
                    p += 0x34;
                }
                x += 0xA0;
            } while (x < 0x140);
        }
        g_UiPrimitiveCursor_u8Ptr = p;
        if (--D_80140BF8 <= 0) {
            D_80140BF8 = 2;
            D_80140BF4 += 0x40;
            if (D_80140BF4 >= 0x100) {
                D_80140BF4 = 0;
                D_80140BF6 += 0x40;
                if (D_80140BF6 >= 0x100) {
                    D_80140BF6 = 0;
                }
            }
        }
    }
}

typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; s32 c1; s16 x1, y1; s32 c2; s16 x2, y2; s32 c3; s16 x3, y3; } G4;
extern s16 D_1F8000F0;
void f_DrawRanchHorizonGradient(void) {
    u8 *p;
    u8 *q;
    u32 *ot;
    s32 i;
    s32 y;
    y = -(D_1F8000F0 * 2280) >> 12;
    y += 0x78;
    p = g_UiPrimitiveCursor_u8Ptr;
    S16_AT(p, 0xA) = y - 0x140;
    S16_AT(p, 0x12) = y - 0x140;
    S16_AT(p, 0x1A) = y - 0x78;
    S16_AT(p, 0x22) = y - 0x78;
    S16_AT(p, 0x2E) = y - 0x78;
    S16_AT(p, 0x36) = y - 0x78;
    S16_AT(p, 0x3E) = y;
    S16_AT(p, 0x46) = y;
    S16_AT(p, 0x52) = y;
    S16_AT(p, 0x5A) = y;
    S32_AT(p, 0xC) = 0xEA9898;
    S32_AT(p, 0x4) = 0xEA9898;
    S32_AT(p, 0x1C) = 0xEA9898;
    S32_AT(p, 0x14) = 0xEA9898;
    S32_AT(p, 0x30) = 0xEA9898;
    S32_AT(p, 0x28) = 0xEA9898;
    S32_AT(p, 0x40) = 0xCB4F4F;
    S32_AT(p, 0x38) = 0xCB4F4F;
    S16_AT(p, 0x62) = y + 0xF0;
    S16_AT(p, 0x6A) = y + 0xF0;
    S32_AT(p, 0x54) = 0xCB4F4F;
    S32_AT(p, 0x4C) = 0xCB4F4F;
    S32_AT(p, 0x64) = 0xAC0606;
    S32_AT(p, 0x5C) = 0xAC0606;
    S16_AT(p, 0x76) = y + 0xF0;
    S16_AT(p, 0x7E) = y + 0xF0;
    S16_AT(p, 0x86) = y + 0x1E0;
    S16_AT(p, 0x8E) = y + 0x1E0;
    S32_AT(p, 0x78) = 0xAC0606;
    S32_AT(p, 0x70) = 0xAC0606;
    S32_AT(p, 0x88) = 0xAC0606;
    S32_AT(p, 0x80) = 0xAC0606;
    for (i = 0; i < 4; i++) {
        u32 *ot;
        q = p + i * 0x24;
        q[7] = 0x38;
        *(s16 *)(q + 8) = 0;
        *(s16 *)(q + 0x10) = 0x140;
        *(s16 *)(q + 0x18) = 0;
        *(s16 *)(q + 0x20) = 0x140;
        ot = g_RenderOrderingTables;
        do {
            ((G4 *)q)->tag = ot[0x7FF] | 0x08000000;
        } while (0);
        ot[0x7FF] = (u32)q;
    }
    p += 0x90;
    g_UiPrimitiveCursor_u8Ptr = p;
    SetDrawMode(p, 0, 1, 0, 0);
    ot = g_RenderOrderingTables;
    do {
        *(u32 *)p = ot[0x7FF] | 0x02000000;
    } while (0);
    ot[0x7FF] = (u32)p;
    g_UiPrimitiveCursor_u8Ptr = p + 0xC;
}

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
extern u8 g_EventMythicalTowerOfStrength;
extern s16 g_TombaZ;
u32 *f_DrawDepthCuedOverlayGt3Batch();
u32 *f_DrawDepthCuedOverlayGt4Batch();
extern u8 g_TimeStopped;
extern Mat g_ViewMatrix_Mat;
u32 *f_DrawOverlayGt3Batch();
u32 *f_DrawOverlayGt4Batch();
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
/* Draws the mesh cells of this area that the camera sees. */
void f_DrawAreaEnvironment(u8 *a)
{
    u16 *i;
    u16 *end;
    u32 *tbl;
    u32 *ot;
    u32 *m;
    u32 w;
    u32 *ot_f;
    u16 *end_f;
    u32 *m_f;
    u32 w_f;

    if (g_EventMythicalTowerOfStrength >= 2) {
        g_ContactAngle_s32 = 1;
    } else {
        g_ContactAngle_s32 = 0;
    }
    gte_SetRotMatrix(&g_ViewMatrix_Mat);
    gte_SetTransMatrix(&g_ViewMatrix_Mat);
    if (g_PurifiedAreas & 0x10) {
        i = (u16 *)(a + 0x10);
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot = g_RenderOrderingTables;
        for (; i < end; i++) {
            m = tbl + *i;
            w = *m;
            m = f_DrawOverlayGt3Batch(m + 1, ot, w & 0xFF);
            w >>= 16;
            f_DrawOverlayGt4Batch(m, ot, w & 0xFF);
        }
        if (g_InsideWeaponlessInterior == 0) {
            if (g_Tomba_zone >= 0x2C) {
                f_DrawRanchHorizonGradient();
            } else if (g_TombaZ >= 0x27D9 && g_TombaY_s16 >= -0x1C83) {
                f_DrawRanchSkyParallax();
            }
        }
    } else {
        gte_ldfcdir(0x800, 0x800, 0x800);
        i = (u16 *)(a + 0x10);
        end_f = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = g_RenderOrderingTables;
        for (; i < end_f; i++) {
            m_f = tbl + *i;
            w_f = *m_f;
            m_f = f_DrawDepthCuedOverlayGt3Batch(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            f_DrawDepthCuedOverlayGt4Batch(m_f, ot_f, w_f & 0xFF);
        }
        if (g_InsideWeaponlessInterior == 0) {
            if (g_Tomba_zone >= 0x2C) {
                f_DrawRanchHorizonGradient();
            } else {
                f_CopySkyStripsInVram();
                if (g_TombaZ >= 0x2857 && g_TombaY_s16 >= -0x1C83) {
                    f_DrawRanchSkyParallax();
                }
            }
        }
    }
}

void f_UpdateItemHandoverToObject(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 st = actor->subState;
    Actor *b = actor->unk14;
    switch (st) {
    case 0:
        if (tomba->subState != 0x12) {
            return;
        }
        actor->subState = 1;
        g_ScriptedInteractionMode_u8 = 2;
        f_ResetTombaControlState(tomba);
        actor->unk4E = f_CalculateYawFromPositionToPoint(POS(tomba), b->x, b->z);
        return;
    case 1:
        if (f_StepActorYawTowardAngle(tomba, actor->unk4E, 0x100) != 0) {
            actor->subState++;
        }
        actor->rotY = tomba->rotY;
        break;
    case 2:
        if (f_UpdateItemHandoverSequence(actor, b) == 1) {
            b->unkBF = 1;
            actor->subState++;
        }
        break;
    case 3:
        if (f_UpdateItemHandoverSequence(actor, b) == 2) {
            actor->state = st;
        }
        break;
    }
    f_PositionActorFromModelParts(actor, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
    actor->active = 1;
    f_QueueClass5ActorForRender(actor);
}

void f_UpdateBackEquipmentBucketActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (actor->behaviour == 0) {
            f_InitializeBackEquipmentProxyModel(actor);
        }
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        if (actor->behaviour == 0) {
            f_UpdateItemHandoverToObject(actor);
            return;
        }
        return;
    case 2:
        f_FillEquippedBucketFromSource(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 g_FileTableEntry10_s32;
/* f_InitializeRanchPickupModel37, inlined */
static inline void f_InitializeRanchPickupModel37_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x37) == 0) {
        a[0xB] = 0xF;
        a[0] = 1;
        a[0xD] = 0;
        S16_AT(a, 0x80) = 0x20;
        S16_AT(a, 0x82) = 0x40;
        S16_AT(a, 0x84) = 0x20;
        S16_AT(a, 0x86) = 0x40;
        f_SetPickupWhiteTintEnabled(a, 1);
    }
}
/* f_InitializeRanchPickupSprite10, inlined */
static inline void f_InitializeRanchPickupSprite10_inl(u8 *a) {
    a[0xB] = 0x11;
    S16_AT(a, 0x7A) = 0x1C00;
    S16_AT(a, 0x7C) = 0x1C00;
    S16_AT(a, 0x7E) = 0x1C00;
    S16_AT(a, 0x5A) = 0;
    a[0x47] = 0;
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_80144360, 10);
    a[0x2A] = 7;
    a[0] = 1;
    S16_AT(a, 0x80) = 0x20;
    S16_AT(a, 0x82) = 0x40;
    S16_AT(a, 0x84) = 0x40;
    S16_AT(a, 0x86) = 0x80;
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* f_InitializeRanchPickupSprite11, inlined */
static inline void f_InitializeRanchPickupSprite11_inl(u8 *a) {
    a[0xB] = 0x11;
    S16_AT(a, 0x7A) = 0x1C00;
    S16_AT(a, 0x7C) = 0x1C00;
    S16_AT(a, 0x7E) = 0x1C00;
    S16_AT(a, 0x5A) = 0;
    a[0x47] = 0;
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_80144360, 11);
    a[0] = 1;
    S16_AT(a, 0x80) = 0x20;
    S16_AT(a, 0x82) = 0x40;
    S16_AT(a, 0x84) = 0x20;
    S16_AT(a, 0x86) = 0x40;
}
/* f_CollectPreciousRingPickup, inlined */
static inline void f_CollectPreciousRingPickup_inl(void *arg0) {
    if (f_StartEvent(0x85) >= 0) {
        f_AddItemWithMessage(0x94, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0xC8] |= 0x10;
    }
    S8_AT(arg0, 4) = 3;
}
/* f_CollectSeaAnemoneIcePickup, inlined */
static inline void f_CollectSeaAnemoneIcePickup_inl(void *arg0) {
    if (f_UpdateEvent(0x66) >= 0) {
        f_AddItemWithMessage(0x3F, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0x17B] += 1 << (U8_AT(arg0, 3) * 2);
    }
    S8_AT(arg0, 4) = 3;
}
/* Shared lifecycle for Kujara Ranch quest pickups. Proven modes grant Forgotten Rucksack, Precious Ring, Sea
 * Anemone's Ice, or a normal persistent pickup.\n\nEvent ownership atlas: starts 0x61 Forgotten Rucksack,
 * 0x85 A Large Flower Seed; completes 0x66 Sea Anemone's Ice. */
void f_UpdateKujaraQuestPickupActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            f_InitializeRanchPickupModel37_inl(a);
            break;
        case 1:
            f_InitializeRanchPickupSprite10_inl(a);
            break;
        case 2:
        case 3:
            f_InitializeRanchPickupSprite11_inl(a);
            break;
        case 4:
            a[3] = 0x26;
            f_InitializeSpriteGroundPickupFromRewardSelector(a);
            a[3] = 4;
            a[0] = 1;
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, 0x20, 0, 0);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
                f_UpdatePickupBlinkRenderFlag(a, 1);
            }
            break;
        case 1:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdatePickupBlinkRenderFlag(a, 0);
            }
            break;
        case 2:
        case 3:
            f_TestAndQueueActorForRender(a);
            break;
        case 4:
            f_TestAndQueueActorForRender(a);
            f_UpdatePickupBlinkRenderFlag(a, 0);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            if (f_StartEvent(0x61) >= 0) {
                f_AddItemWithMessage(0x52, 1);
                f_DespawnGrabbedItem(a);
            }
            a[4] = 3;
            break;
        case 1:
            f_CollectPreciousRingPickup_inl(a);
            break;
        case 2:
        case 3:
            f_CollectSeaAnemoneIcePickup_inl(a);
            break;
        case 4:
            if (f_GrantNonGemPickupReward(a) != 0) {
                a[4]++;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_InitializeRanchPickupModel37(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x37) == 0) {
        actor->renderKind = 0xF;
        actor->flags = 1;
        actor->renderMode = 0;
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x20;
        actor->height = 0x40;
        f_SetPickupWhiteTintEnabled(actor, 1);
    }
}

/* Starts Forgotten Rucksack (event 0x61), grants item 0x52, despawns the pickup, and retires its
 * actor.\n\nEvent ownership atlas: starts 0x61 Forgotten Rucksack. */
void f_CollectForgottenRucksackPickup(Actor *actor) {
    if (f_StartEvent(0x61) >= 0) {
        f_AddItemWithMessage(0x52, 1);
        f_DespawnGrabbedItem(actor);
    }
    actor->state = 3;
}

void f_InitializeRanchPickupSprite10(Actor *actor) {
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x1C00;
    S16_AT(actor, 0x7C) = 0x1C00;
    S16_AT(actor, 0x7E) = 0x1C00;
    S16_AT(actor, 0x5A) = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_80144360, 10);
    actor->zone = 7;
    actor->flags = 1;
    actor->radius = 0x20;
    actor->width = 0x40;
    actor->heightOffset = 0x40;
    actor->height = 0x80;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

/* Starts Precious Ring (event 0x85), grants item 0x94, updates Large Flower Seed progress, and retires the
 * pickup.\n\nEvent ownership atlas: starts 0x85 A Large Flower Seed. */
void f_CollectPreciousRingPickup(Actor *actor) {
    if (f_StartEvent(0x85) >= 0) {
        f_AddItemWithMessage(0x94, 1);
        f_DespawnGrabbedItem(actor);
        g_GameState.pad1[0xC8] |= 0x10;
    }
    actor->state = 3;
}

void f_UpdateKujaraQuestPickupActor();
/* Allocates the Kujara quest-pickup actor produced by Sea Anemone defeat, copies the defeated actor's
 * position, and selects reward variant 0 through 3 from its low two reward-type bits. */
u8 *f_SpawnSeaAnemoneDefeatQuestPickup(Actor *actor) {
    u8 t;
    Actor *p = f_AllocateActor(actor, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    t = actor->subtype;
    p->callback = f_UpdateKujaraQuestPickupActor;
    p->subtype = t & 3;
    p->x = actor->x;
    p->y = actor->y;
    p->z = actor->z;
    return p;
}

void f_InitializeRanchPickupSprite11(Actor *actor) {
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x1C00;
    S16_AT(actor, 0x7C) = 0x1C00;
    S16_AT(actor, 0x7E) = 0x1C00;
    S16_AT(actor, 0x5A) = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_80144360, 11);
    actor->flags = 1;
    actor->radius = 0x20;
    actor->width = 0x40;
    actor->heightOffset = 0x20;
    actor->height = 0x40;

}

/* Updates Sea Anemone's Ice (event 0x66), grants item 0x3F, records the indexed anemone stage, and retires
 * the pickup.\n\nEvent ownership atlas: completes 0x66 Sea Anemone's Ice. */
void f_CollectSeaAnemoneIcePickup(Actor *actor) {
    if (f_UpdateEvent(0x66) >= 0) {
        f_AddItemWithMessage(0x3F, 1);
        f_DespawnGrabbedItem(actor);
        g_GameState.pad1[0x17B] += 1 << (actor->subtype * 2);
    }
    actor->state = 3;
}

void f_UpdateThrownRewardFlight(u8 *a)
{
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0xFC0;
        S16_AT(a, 0x32) = -0x2788;
        S16_AT(a, 0x36) = 0x2D50;
        S16_AT(a, 0x44) = 0x1600;
        S16_AT(a, 0x50) = 0x200;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x40) = 8;
        a[5]++;
        f_SetPickupWhiteTintEnabled(a, 0);
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84))) != 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[5]++;
        } else {
            S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            S16_AT(a, 0x4A) += S16_AT(a, 0x50);
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[0] = 1;
            a[5]++;
            f_RestorePreviousCameraMode();
            g_ScriptedInteractionMode_u8 = 0;
        }
        break;
    case 4:
        break;
    }
    f_TestAndQueueActorForRender(a);
    f_UpdatePickupBlinkRenderFlag(a, 0);
}

void f_UpdatePickupTossedFromOwner(Actor *actor)
{
    u8 *p = actor->linked;
    s16 k;

    switch (actor->subState) {
    case 0:
        actor->x = *(s16 *)(p + 0x2E);
        actor->y = *(s16 *)(p + 0x32) - 0xA0;
        actor->z = *(s16 *)(p + 0x36);
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->velY = -0x200;
        actor->speed = 0x1000;
        actor->onGround = 0;
        actor->subState++;
        break;
    case 1:
        if (actor->velY >= 0) {
            actor->flags = 1;
            actor->subState++;
        }
    case 2:
    case 3:
        {
            s32 x, y, z;
            k = actor->speed;
            x = k * actor->velX; 
            {
                s32 rs_t = k * actor->velY;
                y = rs_t;
            }
            z = k * actor->velZ; 
            POS_X(actor) += x; 
            POS_Y(actor) += y; 
            POS_Z(actor) += z; 
            f_ResolveActorAreaPlanePosition(actor);
        }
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

void f_SpawnFirstPersistentPickup(Actor *actor) {
    f_SpawnAreaIndexedPersistentPickup(actor, 0, 0);
}

typedef struct { s16 h[7]; } E8013F238;
extern E8013F238 D_8014128C[];
/* Allocates model part i and fills it from the table row i. */
void f_AddActorModelPartFromTable(Actor *actor, s32 i)
{
    u8 **slot;
    u8 *e = f_AllocateActorModelPart();

    slot = (u8 **)((u8 *)actor + i * 4);
    if ((slot[0x30] = e) != NULL) {
        E8013F238 *tb = D_8014128C; s16 *t = tb[i].h;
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
        f_SetActorPartModel(slot[0x30], 0x12, i);
        actor->partCount = i;
        actor->partFrame = i;
        if (actor->subtype != 0) {
            f_PlaySoundEffect(0x85, 0, 0);
        }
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
static inline u8 *f4608_part(Actor *actor, s32 k)
{
    return ((A4608 *)actor)->part[k];
}
/* Ice growing on Tomba while he shivers: up to four pieces, one every five frames; when he gets warm they
 * break one by one. */
void f_UpdateFreezingTombaIceActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0: /* only while he shivers */
        if (tomba->subState == 0 && tomba->step >= 2) {
            a[4] = 1;
            a[0xB] = 0;
            a[0xD] = 0;
            f_AddActorModelPartFromTable(a, 0);
            a[0x46] = 1;
            S16_AT(a, 0xBC) = 0x1000;
            S16_AT(a, 0xBA) = 0x1000;
            S16_AT(a, 0xB8) = 0x1000;
            break;
        }
        a[4] = 3;
        break;
    case 1:
        switch (a[5]) {
        case 0: /* the last one grows; then the next one starts */
            p = f4608_part(a, a[0x46] - 1);
            S16_AT(p, 0x3A) += 0x333;
            p = f4608_part(a, a[0x46] - 1);
            if (U16_AT(p, 0x3A) >= 0x1000) {
                S16_AT(p, 0x3A) = 0x1000;
            }
            if ((s16)(tomba->timer2 - 90) >= a[0x46] * 5) {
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
            S16_AT(p, 0x3A) += 0x333;
            p = f4608_part(a, a[0x46] - 1);
            if (U16_AT(p, 0x3A) >= 0x1000) {
                S16_AT(p, 0x3A) = 0x1000;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        /* He moved: break them. */
        if (tomba->subState != 0 || tomba->step < 2) {
            a[4] = 2;
            a[5] = 0;
        }
        goto tail;
    case 2:
        /* break the last one into up to six pieces */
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
        case 1: /* three frames for each one */
            if (--S16_AT(a, 0x40) == 0) {
                a[5]--;
            }
            break;
        }
    tail: /* They follow him. */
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

/* The ice round a frozen Sea Anemone: four pieces that grow one after another, and break one by one when it gets
 * free. */
void f_UpdateFrozenSeaAnemoneIceActor(u8 *a)
{
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0xB] = 0;
        a[0xD] = 0;
        f_AddActorModelPartFromTable(a, 0);
        a[0x46] = 1;
        S16_AT(a, 0xBC) = 0x1000;
        S16_AT(a, 0xBA) = 0x1000;
        S16_AT(a, 0xB8) = 0x1000;
        S16_AT(a, 0x42) = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x58) = 0;
        break;
    case 1:
        /* grow: a piece every two frames */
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
        case 2: /* It is drawn when he is. */
            break;
        }
        a[1] = (*(u8 **)(a + 0x10))[1];
        if (a[1] != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    case 2: /* break the last one into up to six pieces */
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
        case 1: /* three frames for each one */
            if (--S16_AT(a, 0x40) == 0) {
                a[5]--;
            }
            break;
        }
        a[1] = 1;
        f_UpdateActorScaledModelTransforms(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateFrozenSeaAnemoneIceActor();
/* Allocates the bidirectionally linked class-2/subtype-3 effect used by completed Sea Anemones. Variant 0 is
 * installed for an already-recorded Anemone; variant 1 is installed after the Sea Anemone's Ice event starts. */
void f_SpawnSeaAnemoneProgressEffectActor(Actor *actor, u8 k)
{
    u8 *e = f_AllocateActorRecordByType(2, 3, 1);

    if (e != NULL) {
        *(void **)(e + 0x1C) = f_UpdateFrozenSeaAnemoneIceActor;
        e[2] = 0;
        e[3] = k;
        AS_PTR(actor->linked) = e;
        *(u8 **)(e + 0x10) = actor;
        *(s16 *)(e + 0x2E) = actor->x;
        *(s16 *)(e + 0x32) = actor->y;
        *(s16 *)(e + 0x36) = actor->z;
    }
}

extern u8 g_InteriorTransition_u8;
/* One leaf of an interior door: opens, waits for the room change and closes again. */
void f_RunInteriorDoorPartSequence(u8 *a, u8 *b) {
    u8 *t;

    switch (a[5]) {
    case 0:
        a[5]++;
        S16_AT(b, 0xE) = S16_AT(b, 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a);
        a[0x5E] = 1;
        break;
    case 1:
        if (g_InteriorTransition_u8 == 2) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) >= 0x19 && f_CloseMirroredInteriorDoorPart(a) != 0) {
            a[0x5E] = 0;
            a[5]++;
        }
        break;
    case 3:
        t = g_SceneState_u8Array;
        if (t[0x10] == 3) {
            a[0x5E] = 1;
            a[5]++;
        } else if (t[0x10] == 7) {
            t[0x10] = 0;
            a[5] = 6;
            f_PlaySoundEffect(0x17, 0, 0);
            a[0x5E] = 1;
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(a) != 0) {
            a[5]++;
        }
        break;
    case 6:
        if (f_OpenInteriorDoorPart(a) != 0) {
            S16_AT(a, 0x40) = 0x18;
            a[5]++;
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 8:
        if (f_CloseInteriorDoorPart(a) != 0) {
            a[5] = 3;
            f_PlaySoundEffect(0x18, 0, 0);
            g_InteriorTransition_u8 = 0;
        }
        break;
    }
}

extern u8 D_80141310[][2];
extern s16 *D_80141304[];
#define PC(a,i) (((u8 **)((a) + 0xC0))[i])
void f_UpdateInteriorRoomActor(Actor *actor) {
    s16 *t;
    s32 i;
    switch (actor->state) {
    case 0:
        actor->partFrame = D_80141310[actor->subtype][0];
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->renderMode = 4;
        actor->renderKind = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->state++;
        t = D_80141304[actor->subtype];
        for (i = 0; i < actor->partFrame; i++) {
            u8 *o = f_AllocateActorModelPart();
            PC((u8 *)actor,i) = o;
            S16_AT(o, 6) = *t++;
            S16_AT(PC((u8 *)actor,i), 0) = *t++;
            S16_AT(PC((u8 *)actor,i), 2) = *t++;
            S16_AT(PC((u8 *)actor,i), 4) = *t++;
            S16_AT(PC((u8 *)actor,i), 8) = *t++;
            S16_AT(PC((u8 *)actor,i), 0xA) = *t++;
            S16_AT(PC((u8 *)actor,i), 0xC) = *t++;
            f_SetActorPartModel(PC((u8 *)actor,i), 0xC, *t++);
        }
        switch (actor->subtype) {
        case 0:
            PC((u8 *)actor,0)[0x3F] = 0x10;
            break;
        case 1:
            PC((u8 *)actor,0)[0x3F] = 0x30;
            break;
        case 2:
            actor->animation = 0;
            actor->unkBF = 1;
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
        case 1:
            break;
        case 2:
            f_RunInteriorDoorPartSequence(actor, PC((u8 *)actor,1));
            break;
        }
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BF9BB;
void f_RotateShedWheelByQuestStep(Actor *actor) {
    u8 *g;

    switch (actor->subState) {
    case 0:
        if (D_800BF9BB == 0) {
            actor->subState = 1;
            actor->unk4E = 0;
        } else {
            actor->subState = 2;
        }
        actor->unkBF = 0;
        break;
    case 1:
        g = (u8 *)&g_GameState;
        if (g[0x14B] >= 3 && (g_FrameCounter_u16 & 1)) {
            actor->unk4E += 2;
            actor->rotX -= actor->unk4E;
            if (actor->unk4E >= 0x40) {
                actor->subState++;
            } else if (actor->unk4E >= 0x20) {
                g[0x14B] = 4;
            }
        }
        break;
    case 2:
        actor->rotX -= 0x40;
        break;
    }
    actor->rotX &= 0xFFF;
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
    if (actor->unkBF == 0) {
        if (actor->rotX <= 0x700) {
            f_PlaySoundEffect(0x18, 0x14, -0x23);
            actor->unkBF = 1;
        }
    } else if (actor->rotX >= 0xF00) {
        f_PlaySoundEffect(0x18, 0x14, -0x23);
        actor->unkBF = 0;
    }
}

extern s8 g_FrameCounter[];
void f_ScrollShedBeltParts(Actor *actor) {
    u16 temp_v0;
    u8 temp_v1;
    void *temp_a0;
    void *temp_a0_2;
    void *temp_v1_2;
    void *temp_v1_3;
    void *temp_v1_4;
    void *temp_v1_5;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BF9BB == 0) {
            actor->subState = 1U;
            actor->unk50 = 0U;
        } else {
            actor->subState = 2U;
        }
        break;
    case 1:
        if (((u8) D_800BF9BB >= 3U) && !(*((u16 *)g_FrameCounter) & 3)) {
            temp_v0 = actor->unk50 + 1;
            actor->unk50 = temp_v0;
            if ((s16) temp_v0 >= 0xC) {
                actor->subState = (u8) (actor->subState + 1);
            }
            temp_a0 = actor->parts[0];
            U16_AT(temp_a0, 0x3A) = (u16) (U16_AT(temp_a0, 0x3A) + actor->unk50);
            temp_a0_2 = actor->parts[1];
            U16_AT(temp_a0_2, 0x3A) = (u16) (U16_AT(temp_a0_2, 0x3A) - actor->unk50);
        }
        break;
    case 2:
        temp_v1_2 = actor->parts[0];
        U16_AT(temp_v1_2, 0x3A) = (u16) (U16_AT(temp_v1_2, 0x3A) + 0xC);
        temp_v1_3 = actor->parts[1];
        U16_AT(temp_v1_3, 0x3A) = (u16) (U16_AT(temp_v1_3, 0x3A) - 0xC);
        break;
    }
    temp_v1_4 = actor->parts[0];
    if ((u16) U16_AT(temp_v1_4, 0x3A) >= 0x780U) {
        U16_AT(temp_v1_4, 0x3A) = 0x708U;
    }
    temp_v1_5 = actor->parts[1];
    if ((u16) U16_AT(temp_v1_5, 0x3A) < 0x691U) {
        U16_AT(temp_v1_5, 0x3A) = 0x708U;
    }
    actor->active = 1;
}

typedef struct { s32 x, y, z; } V181;
extern u8 D_800BFA00;
extern u8 *D_800BF860;
void f_UpdateShedPropMelting(Actor *actor) {
    V181 v;
    u8 *r;
    u8 *p;
    s16 w;
    switch (actor->subState) {
    case 0:
        if (D_800BFA00 == 4) {
            f_PlaySoundEffect(0x95, 0xF, 0);
            v = *(V181 *)(POS(actor));
            *(s16 *)((u8 *)&v + 2) += 0x32;
            *(s16 *)((u8 *)&v + 6) += 0x50;
            r = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x24, &v, -0x96);
            if (r != 0) {
                r[0x28] |= 0x80;
            }
            actor->subState++;
        }
        break;
    case 1:
        if ((*(u16 *)g_FrameCounter & 3) == 0) {
            r = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x503, POS(actor), -0x32);
            if (r != 0) {
                r[0x28] |= 0x80;
            }
        }
        if ((*(u16 *)(actor->parts[1] + 0x3A) -= 0x100) <= 0x80) {
            D_800BF860 = actor;
            D_800BFA00 = 5;
            actor->partFrame--;
            actor->subState++;
        }
        w = (AS_U16(actor->scaleY) * 15) / 10;
        p = actor->parts[1];
        *(s16 *)(p + 0x3C) = w;
        *(s16 *)(p + 0x38) = w;
        break;
    case 2:
        if (D_800BFA00 == 6) {
            actor->state = 2;
        }
        break;
    }
    actor->active = 1;
    f_UpdateActorScaledModelTransforms(actor);
}

void f_UpdateShedInteriorDoor(u8 *a)
{

    if (g_AreaSection == 6) {
        a[0xBF] = 0;
    } else {
        a[0xBF] = 1;
    }
    switch (a[5]) {
    case 0:
        a[5]++;
        *(s16 *)(a + 0x5A) = *(s16 *)(*(u8 **)(a + 0xC0) + 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a, *(u8 **)(a + 0xC0));
        break;
    case 1:
        if (g_InteriorTransition_u8 == 2) {
            *(s16 *)(a + 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++*(s16 *)(a + 0x40) >= 9) {
            if (f_CloseMirroredInteriorDoorPart(a, *(u8 **)(a + 0xC0)) != 0) {
                a[5]++;
            }
        }
        break;
    case 3:
        if (g_InteriorTransition_u8 == 3) {
            a[5]++;
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(a, *(u8 **)(a + 0xC0)) != 0) {
            a[5]++;
        }
        break;
    case 5:
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

extern u8 D_80141AB7;
/* f_InitializeTimedSpriteActor2, inlined */
static inline void func_8011AFD8_inl(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80144360, 4);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}
/* f_InitializeTimedSpriteActor, inlined */
static inline void func_8011B058_inl(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80144360, 5);
    actor->renderMode = 1;
    actor->renderKind = 0x10;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}
/* f_InitializeStaticModelActor, inlined */
static inline void func_8011B0DC_inl(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x15) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}
/* f_InitializeShedBeltParts, inlined */
static inline void f_InitializeShedBeltParts_inl(Actor *actor) {
    void *temp_v0;

    if (g_FreeModelPartCount < 2) {
        actor->state = 3;
        return;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0);
    actor->renderKind = 7;
    S16_AT(actor->parts[0], 2) = -0x40;
    S16_AT(actor->parts[0], 0xC) = -0x700;
    S16_AT(actor->parts[0], 0x3A) = 0x708;
    temp_v0 = f_AllocateActorModelPart();
    AS_VOIDP(actor->parts[1]) = temp_v0;
    S16_AT(temp_v0, 6) = -1;
    S16_AT(actor->parts[1], 0) = 0;
    S16_AT(actor->parts[1], 2) = 0x60;
    S16_AT(actor->parts[1], 4) = 0;
    S16_AT(actor->parts[1], 8) = 0;
    S16_AT(actor->parts[1], 0xA) = 0;
    S16_AT(actor->parts[1], 0xC) = -0x600;
    S16_AT(actor->parts[1], 0x3A) = 0x708;
    actor->rotY = 0xC00;
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->partFrame = 2;
    actor->partCount = 2;
    actor->unk50 = 0;
    f_UpdateActorUnscaledModelTransforms(actor);
    f_SetShedBeltTexture(actor);
}
/* f_InitializeShedPropModel13, inlined */
static inline void f_InitializeShedPropModel13_inl(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 1, 0x13) == 0) {
        actor->rotX = 0x400;
        actor->rotY = 0x800;
        actor->rotZ = -0x100;
        actor->timer = 0x64;
    }
}
/* f_InitializeShedPropSprite7, inlined */
static inline void f_InitializeShedPropSprite7_inl(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80144360, 7);
    actor->renderMode = 1;
    actor->renderKind = 0x11;
    actor->partFrame = 0xE0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x7A) = 0x1000;
    actor->unk7C = 0x1000;
    actor->unk7E = 0x1000;
}
/* f_InitializeShedPropFromTable, inlined */
static inline void f_InitializeShedPropFromTable_inl(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, D_80141AB7) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}
/* f_InitializeShedPropModel12, inlined */
static inline void f_InitializeShedPropModel12_inl(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x12) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->renderMode |= 4;
        actor->parts[0][0x3F] = 0x30;
        actor->animation = 0;
    }
}
/* f_FollowTombaUntilLanding, inlined */
static inline void f_FollowTombaUntilLanding_inl(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    actor->x = tomba->x;
    actor->y = tomba->y;
    actor->z = tomba->z;
    actor->rotY = tomba->planeYaw;
    actor->rotZ = tomba->rotZ;
    if (tomba->onGround != 0) {
        f_SpawnTransientEffectAtFixedPosition(0x506, POS(actor), -0x32);
        actor->state = 3;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}
/* The small pieces of scenery, by kind (a[3]). */
void f_UpdateShedPropActor(u8 *a)
{
    s16 v[6];
    u8 *p;
    u8 *q;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        /* build each one */
        switch (a[3]) {
        case 0:
            func_8011AFD8_inl(a);
            break;
        case 1:
            func_8011B058_inl(a);
            break;
        case 2:
            func_8011B0DC_inl(a);
            break;
        case 3:
            f_InitializeShedBeltParts_inl(a);
            break;
        case 4:
            f_InitializeShedPropModel13_inl(a);
            break;
        case 5: /* the one with a second part, bigger */
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x19) != 0) {
                break;
            }
            if (g_FreeModelPartCount <= 0) {
                a[4] = 3;
                break;
            }
            a[8] = 2;
            a[9] = 2;
            {
                u8 *n = f_AllocateActorModelPart();
                *(u8 **)(a + 0xC4) = n;
                *(s16 *)(n + 6) = -1;
            }
            *(s16 *)(*(u8 **)(a + 0xC4) + 0) = 0x32;
            *(s16 *)(*(u8 **)(a + 0xC4) + 2) = 0;
            *(s16 *)(*(u8 **)(a + 0xC4) + 4) = 0;
            *(s16 *)(*(u8 **)(a + 0xC4) + 8) = 0;
            *(s16 *)(*(u8 **)(a + 0xC4) + 0xA) = 0;
            *(s16 *)(*(u8 **)(a + 0xC4) + 0xC) = 0;
            *(s16 *)(*(u8 **)(a + 0xC4) + 0x38) = 0x1770;
            *(s16 *)(*(u8 **)(a + 0xC4) + 0x3A) = 0x1000;
            *(s16 *)(*(u8 **)(a + 0xC4) + 0x3C) = 0x1770;
            f_SetActorPartModel(*(u8 **)(a + 0xC4), 0x12, 0);
            *(s16 *)(a + 0x56) = -0xFA;
            break;
        case 6:
            f_InitializeShedPropSprite7_inl(a);
            break;
        case 7:
            f_InitializeShedPropFromTable_inl(a);
            break;
        case 8:
            f_InitializeShedPropModel12_inl(a);
            break;
        }
        break;
    case 1:
        /* what each one does */
        switch (a[3]) {
        case 0:
        case 1:
            a[1] = 1;
            f_AdvanceActorTimedFrameSequence(a);
            break;
        case 2:
            f_RotateShedWheelByQuestStep(a);
            break;
        case 3:
            f_ScrollShedBeltParts(a);
            break;
        case 4: /* smoke now and then, until step 3 */
            if (D_800BFA00 >= 3) {
                a[4] = 2;
            } else if (--*(s16 *)(a + 0x40) <= 0) {
                v[1] = *(u16 *)(*(u8 **)(a + 0xC0) + 0x2C) + (*(s16 *)(*(u8 **)(a + 0xC0) + 0x18) >> 5);
                v[3] = *(u16 *)(*(u8 **)(a + 0xC0) + 0x30) + (*(s16 *)(*(u8 **)(a + 0xC0) + 0x1E) >> 5);
                v[5] = *(u16 *)(*(u8 **)(a + 0xC0) + 0x34) + (*(s16 *)(*(u8 **)(a + 0xC0) + 0x24) >> 5);
                q = f_SpawnTransientEffectAtFixedPosition(0x14, v, -0x32);
                if (q != NULL) {
                    q[0x28] |= 0x80;
                }
                *(s16 *)(a + 0x40) = (rand() & 0x3F) + 0x78;
            }
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 5:
            f_UpdateShedPropMelting(a);
            break;
        case 6:
            f_TestAndQueueActorForRender(a);
            break;
        case 7:
            f_FollowTombaUntilLanding_inl(a);
            break;
        case 8:
            f_UpdateShedInteriorDoor(a);
            break;
        }
        break;
    case 2:
        break;
    default:
        f_DestroyActor(a);
        break;
    }
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor2(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80144360, 4);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_ShowTimedFrameSprite(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80144360, 5);
    actor->renderMode = 1;
    actor->renderKind = 0x10;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}

void f_ShowTimedFrameSprite_8011B0B8(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x15) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}

void f_InitializeShedBeltParts(Actor *actor) {
    void *temp_v0;

    if (g_FreeModelPartCount < 2) {
        actor->state = 3;
        return;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0);
    actor->renderKind = 7;
    S16_AT(actor->parts[0], 2) = -0x40;
    S16_AT(actor->parts[0], 0xC) = -0x700;
    S16_AT(actor->parts[0], 0x3A) = 0x708;
    temp_v0 = f_AllocateActorModelPart();
    AS_VOIDP(actor->parts[1]) = temp_v0;
    S16_AT(temp_v0, 6) = -1;
    S16_AT(actor->parts[1], 0) = 0;
    S16_AT(actor->parts[1], 2) = 0x60;
    S16_AT(actor->parts[1], 4) = 0;
    S16_AT(actor->parts[1], 8) = 0;
    S16_AT(actor->parts[1], 0xA) = 0;
    S16_AT(actor->parts[1], 0xC) = -0x600;
    S16_AT(actor->parts[1], 0x3A) = 0x708;
    actor->rotY = 0xC00;
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->partFrame = 2;
    actor->partCount = 2;
    actor->unk50 = 0;
    f_UpdateActorUnscaledModelTransforms(actor);
    f_SetShedBeltTexture(actor);
}

void f_InitializeShedPropModel13(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 1, 0x13) == 0) {
        actor->rotX = 0x400;
        actor->rotY = 0x800;
        actor->rotZ = -0x100;
        actor->timer = 0x64;
    }
}

void f_UpdateShedPropSmoke(u8 *a) {
    s16 v[6];
    u8 *e;
    if (D_800BFA00 >= 3) {
        a[4] = 2;
    } else {
        if (--S16_AT(a, 0x40) > 0) {
            goto end;
        }
        v[1] = U16_AT(PTR_AT(a, 0xC0), 0x2C) + (S16_AT(PTR_AT(a, 0xC0), 0x18) >> 5);
        v[3] = U16_AT(PTR_AT(a, 0xC0), 0x30) + (S16_AT(PTR_AT(a, 0xC0), 0x1E) >> 5);
        v[5] = U16_AT(PTR_AT(a, 0xC0), 0x34) + (S16_AT(PTR_AT(a, 0xC0), 0x24) >> 5);
        e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x14, v, -0x32);
        if (e != NULL) {
            e[0x28] |= 0x80;
        }
        S16_AT(a, 0x40) = (rand() & 0x3F) + 0x78;
    }
end:
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

extern s32 f_InitializeSinglePartActorModel();
extern u8 *f_AllocateActorModelPart();
void f_InitializeShedPropModel19(Actor *actor) {
    u8 *p;
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x19) != 0) {
        return;
    }
    if (g_FreeModelPartCount <= 0) {
        actor->state = 3;
        return;
    }
    actor->partFrame = 2;
    actor->partCount = 2;
    p = f_AllocateActorModelPart();
    actor->parts[1] = p;
    S16_AT(p, 6) = -1;
    S16_AT(actor->parts[1], 0) = 0x32;
    S16_AT(actor->parts[1], 2) = 0;
    S16_AT(actor->parts[1], 4) = 0;
    S16_AT(actor->parts[1], 8) = 0;
    S16_AT(actor->parts[1], 0xA) = 0;
    S16_AT(actor->parts[1], 0xC) = 0;
    S16_AT(actor->parts[1], 0x38) = 0x1770;
    S16_AT(actor->parts[1], 0x3A) = 0x1000;
    S16_AT(actor->parts[1], 0x3C) = 0x1770;
    f_SetActorPartModel(actor->parts[1], 0x12, 0);
    actor->rotY = -0xFA;
}

void f_InitializeShedPropSprite7(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80144360, 7);
    actor->renderMode = 1;
    actor->renderKind = 0x11;
    actor->partFrame = 0xE0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    S16_AT(actor, 0x7A) = 0x1000;
    actor->unk7C = 0x1000;
    actor->unk7E = 0x1000;
}

void f_QueueRenderOnly(void) {
    f_TestAndQueueActorForRender();
}

void f_UpdateShedPropActor();
void f_UpdateDwarfItemBaseActor();
void f_UpdateDwarfHeldItemActor();
void f_UpdateKujaraReflectorRewardPickup();
u8 *f_SpawnShedPropActor(Tomba *tomba) {
    Actor *p = f_AllocateActor(tomba, 1, 3, 16);

    if (p == NULL) {
        return NULL;
    }
    p->callback = f_UpdateShedPropActor;
    p->subtype = 7;
    return p;
}

void f_InitializeShedPropFromTable(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, D_80141AB7) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}

void f_FollowTombaUntilLanding(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    actor->x = tomba->x;
    actor->y = tomba->y;
    actor->z = tomba->z;
    actor->rotY = tomba->planeYaw;
    actor->rotZ = tomba->rotZ;
    if (tomba->onGround != 0) {
        f_SpawnTransientEffectAtFixedPosition(0x506, POS(actor), -0x32);
        actor->state = 3;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_InitializeShedPropModel12(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x12) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->renderMode |= 4;
        actor->parts[0][0x3F] = 0x30;
        actor->animation = 0;
    }
}

void f_UpdateSantaSackActor(Actor *actor)
{
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2F) != 0) {
            break;
        }
        actor->unk88 = -0x5A;
        actor->unk8A = 0x4B;
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->heightOffset = 0x96;
        actor->unk8C = 0;
        actor->height = 0x64;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->state++;
        break;
    case 1:
        if (D_800BFA00 == 2) {
            actor->state = 3;
            break;
        }
        tomba = g_Tomba;
        if (tomba->back == 0) {
            actor->active = tomba->active;
            f_AttachActorToTombaModelPart(actor, (u8 *)&actor->unk88, 0, 0);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnSantaSackActor(void) {
    u8 *p = f_AllocateActorRecordByType(1, 3, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 18;
    p[0x3] = 0;
    VOIDP_AT(p, 0x1C) = f_UpdateSantaSackActor;
    p[0x28] = (p[0x28] | 0x80);
    return p;
}

typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
    u8 r0, g0, b0, code;
} PrimTag;
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u32 pad;
} LineG3;
typedef struct {
    u32 tag;
    u32 code[2];
} DrMode;
extern void SetDrawMode(void *, s32, s32, s32, s32);
#define primSetAddr(p, a) (((PrimTag *)(p))->addr = (u32)(a))
#define primGetAddr(p) ((u32)((PrimTag *)(p))->addr)
#define primAdd(ot, p) primSetAddr(p, primGetAddr(ot)), primSetAddr(ot, p)
void f_DrawFireflyThread(s32 xy0, s32 xy1, s32 otz) {
    LineG3 *p;
    DrMode *q;

    p = (LineG3 *)g_UiPrimitiveCursor_u8Ptr;
    *(s32 *)&p->r1 = 0x405060;
    *(s32 *)&p->r2 = 0x80A0C0;
    ((PrimTag *)p)->len = 7;
    *(s32 *)&p->r0 = 0;
    ((PrimTag *)p)->code = 0x58;
    p->pad = 0x55555555;
    *(s32 *)&p->x0 = xy0;
    *(s32 *)&p->x2 = xy1;
    p->p2 = 0;
    *(s32 *)&p->x1 = (xy0 + xy1) / 2;
    ((PrimTag *)p)->code |= 2;
    primAdd(g_RenderOrderingTables + otz, p);
    g_UiPrimitiveCursor_u8Ptr += sizeof(LineG3);
    q = (DrMode *)g_UiPrimitiveCursor_u8Ptr;
    SetDrawMode(q, 0, 0, 0x120, 0);
    primAdd(g_RenderOrderingTables + otz, q);
    g_UiPrimitiveCursor_u8Ptr += sizeof(DrMode);
}

typedef struct { s16 x, y, z, pad; } SV195;
extern SV195 g_ScratchVectorB_SV195;
extern SV195 g_ScratchVectorA_SV195;
void f_UpdateFireflyNestThreadActor(Actor *actor) {
    u8 *o = actor->linked;
    u8 *m = *(u8 **)(o + 0xC0);
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->renderKind = 0x14;
        switch (actor->subtype) {
        case 0:
            g_ScratchVectorB_SV195.x = 0;
            g_ScratchVectorB_SV195.y = -0x320;
            g_ScratchVectorB_SV195.z = 0;
            break;
        case 1:
            g_ScratchVectorB_SV195.x = 0;
            g_ScratchVectorB_SV195.y = 0x320;
            g_ScratchVectorB_SV195.z = 0;
            break;
        }
        ApplyMatrixSV(m + 0x18, &g_ScratchVectorB_SV195, (u8 *)&actor->unk60);
        actor->unk60 += U16_AT(o, 0x2E);
        actor->unk62 += U16_AT(o, 0x32);
        actor->unk64 += U16_AT(o, 0x36);
        break;
    case 1:
        if (o[4] == 3) {
            actor->state = 3;
            break;
        }
        actor->active = o[1];
        if (actor->active != 0) {
            switch (actor->subtype) {
            case 0:
                g_ScratchVectorA_SV195.x = 0;
                g_ScratchVectorA_SV195.y = -0xCB;
                g_ScratchVectorA_SV195.z = 0;
                break;
            case 1:
                g_ScratchVectorA_SV195.x = 0;
                g_ScratchVectorA_SV195.y = 0xCB;
                g_ScratchVectorA_SV195.z = 0;
                break;
            }
            ApplyMatrixSV(m + 0x18, &g_ScratchVectorA_SV195, (u8 *)&actor->unk68);
            actor->unk68 += U16_AT(m, 0x2C);
            actor->unk6A += U16_AT(m, 0x30);
            actor->unk6C += U16_AT(m, 0x34);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern void f_StartActorTimedFrameSequence();
extern u8 *f_SpawnSnowFireflyActor();
extern s32 rsin(s32);
extern s32 f_DestroyActor();
extern u32 g_FileTableEntry10_u32;
void f_UpdateNestFireflyActor(Actor *actor)
{
    u8 *p;
    u8 *o;
    s16 s;

    switch (actor->state) {
    case 0:
        actor->renderKind = 0x11;
        actor->renderMode = 3;
        actor->tintR = actor->tintG = actor->tintB = 0x40;
        actor->state = 1;
        AS_U32(actor->resource) = g_FileTableEntry10_u32;
        f_StartActorTimedFrameSequence(actor, D_80144360, 6);
        actor->partFrame = 0xE0;
        actor->spriteClut = 0;
        actor->unk5A = 0;
        actor->unk47 = 0;
        S16_AT(actor, 0x7A) = 0x1000;
        actor->unk7C = 0x1000;
        actor->unk7E = 0x1000;
        break;
    case 1:
        p = actor->linked;
        if (p[4] == 3) {
            f_SpawnSnowFireflyActor(POS(actor), 0, actor->subtype);
            actor->state = 3;
            break;
        }
        o = *(u8 **)(p + 0xC0);
        if ((actor->active = p[1]) == 0) {
            break;
        }
        switch (actor->subtype) {
        case 0:
            g_ScratchVectorA_SV.x = 0;
            g_ScratchVectorA_SV.y = 0;
            g_ScratchVectorA_SV.z = -0x78;
            break;
        case 1:
            g_ScratchVectorA_SV.x = 0;
            g_ScratchVectorA_SV.y = 0x8C;
            g_ScratchVectorA_SV.z = -0x28;
            break;
        case 2:
            g_ScratchVectorA_SV.x = 0;
            g_ScratchVectorA_SV.y = -0x8C;
            g_ScratchVectorA_SV.z = -0x28;
            break;
        case 3:
            g_ScratchVectorA_SV.x = -0x50;
            g_ScratchVectorA_SV.y = 0x28;
            g_ScratchVectorA_SV.z = 0;
            break;
        case 4:
            g_ScratchVectorA_SV.x = 0x64;
            g_ScratchVectorA_SV.y = -0x28;
            g_ScratchVectorA_SV.z = 0x50;
            break;
        }
        ApplyMatrixSV(o + 0x18, &g_ScratchVectorA_SV, &g_ScratchVectorB);
        actor->x = U16_AT(o, 0x2C) + g_ScratchVectorB.x;
        actor->y = U16_AT(o, 0x30) + g_ScratchVectorB.y;
        actor->z = U16_AT(o, 0x34) + g_ScratchVectorB.z;
        switch (actor->step) {
        case 0:
            actor->step++;
            actor->unk50 = actor->subtype * 0x300;
            break;
        case 1:
            actor->unk50 = (actor->unk50 + 0x40) & 0xFFF;
            s = (rsin(actor->unk50) >> 2) + 0x1000;
            S16_AT(actor, 0x7A) = s;
            actor->unk7E = s;
            actor->unk7C = s;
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

void f_UpdateFireflyNestThreadActor();
void f_UpdateNestFireflyActor();
u8 *f_SpawnFireflyNestThread(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    p->callback = f_UpdateFireflyNestThreadActor;
    p->subtype = b;
    AS_PTR(p->linked) = actor;
        return p;
    }
    return NULL;
}

extern u8 g_ViewMatrix[];
void f_DrawFireflyNestThread(u8 *a)
{
    s32 pad[2];
    s32 v[3];
    s32 d, s;

    SetRotMatrix(g_ViewMatrix);
    SetTransMatrix(g_ViewMatrix);
    v[2] = f_ProjectPointToScreen(a + 0x60, &v[0]);
    d = f_ProjectPointToScreen(a + 0x68, &v[1]);
    s = d >> 10;
    v[2] = (d >> s) + (s << 9);
    if ((u32)(v[2] - 4) >= 0x7FC) {
        v[2] = -1;
    }
    if (v[2] > 0) {
        f_DrawFireflyThread(v[0], v[1], v[2]);
    }
}

u8 *f_SpawnNestFirefly(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    p->callback = f_UpdateNestFireflyActor;
    p->subtype = b;
    AS_PTR(p->linked) = actor;
        return p;
    }
    return NULL;
}

u8 *f_SpawnDwarfItemBase(Actor *a);
void f_PlaceDwarfItemInHands(Actor *a);
void f_UpdateDwarfHeldItemActor(u8 *a) {
    void *v;

    switch (a[4]) {
    case 0:
        v = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        *(void **)(a + 0x3C) = v;
        f_StartActorTimedFrameSequence(a, D_80144360, 9);
        S16_AT(a, 0x40) = 0xF;
        a[4]++;
        S16_AT(a, 0x5C) = 0;
        a[0x47] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x42) = 0;
        if (a[5] == 2) {
            S16_AT(a, 0x2E) = 0x1194;
            S16_AT(a, 0x32) = -0x1B03;
            S16_AT(a, 0x36) = 0x24B8;
        }
        f_SpawnDwarfItemBase(a);
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        a[1] = 1;
        f_AdvanceActorTimedFrameSequence(a);
        switch (a[5]) {
        case 0:
            f_PlaceDwarfItemInHands(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                S16_AT(a, 0x50) = -0x10;
                S16_AT(a, 0x44) = 0x20;
                S16_AT(a, 0x48) = (0x1194 - S16_AT(a, 0x2E)) >> 5;
                S16_AT(a, 0x4A) = (-0x1B03 - S16_AT(a, 0x32)) >> 5;
                S16_AT(a, 0x4C) = (0x24B8 - S16_AT(a, 0x36)) >> 5;
                a[6]++;
                break;
            case 1:
                S16_AT(a, 0x2E) += S16_AT(a, 0x48);
                S16_AT(a, 0x36) += S16_AT(a, 0x4C);
                S16_AT(a, 0x32) += S16_AT(a, 0x4A);
                S16_AT(a, 0x50)++;
                S16_AT(a, 0x32) += S16_AT(a, 0x50);
                if (--S16_AT(a, 0x44) == 0) {
                    a[5]++;
                }
                break;
            }
            break;
        case 2:
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0xF;
            if (S16_AT(a, 0x42) == 0) {
                f_StartActorTimedFrameSequence(a, D_80144360, 8);
            } else {
                f_StartActorTimedFrameSequence(a, D_80144360, 9);
            }
            S16_AT(a, 0x42) ^= 1;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_PlaceDwarfItemInHands(Actor *actor)
{
    s16 d = -0x3C;
    Tomba *tomba;
    u8 *p1;
    u8 *p2;
    s16 ang;

    if (actor->step == 0) {
        tomba = g_Tomba;
        p1 = tomba->parts[7];
        p2 = tomba->parts[4];
        d = 1;
        ang = tomba->rotY;
    } else {
        tomba = actor->linked;
        p1 = tomba->parts[6];
        p2 = tomba->parts[3];
        ang = tomba->rotY;
    }
    actor->x = (S32_AT(p1, 0x2C) + S32_AT(p2, 0x2C)) / 2;
    actor->y = (S32_AT(p1, 0x30) + S32_AT(p2, 0x30)) / 2 - 0xAA;
    actor->z = (S32_AT(p1, 0x34) + S32_AT(p2, 0x34)) / 2;
    actor->x -= (rcos(ang) * d) >> 12;
    actor->z -= (-rsin(ang) * d) >> 12;
}

u8 *f_SpawnDwarfItemBase(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 1, 3, 40);

    if (p != NULL) {
        p->callback = f_UpdateDwarfItemBaseActor;
        p->poolFlags = (p->poolFlags | 0x80);
    }
    return p;
}

u8 *f_SpawnDwarfHeldItem(Actor *actor, s32 b) {
    Actor *p = f_AllocateActor(actor, 0, 3, 39);

    if (p != NULL) {
        p->callback = f_UpdateDwarfHeldItemActor;
        p->subState = b;
        p->poolFlags = (p->poolFlags | 0x80);
    }
    return p;
}

void f_UpdateDwarfItemBaseActor(Actor *actor)
{
    u8 *p = actor->linked;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x32) != 0) {
            break;
        }
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->state++;
        actor->x = *(s16 *)(p + 0x2E);
        actor->y = *(s16 *)(p + 0x32) + 0xCD;
        actor->z = *(s16 *)(p + 0x36);
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        actor->x = *(s16 *)(p + 0x2E);
        actor->y = *(s16 *)(p + 0x32) + 0xCD;
        actor->z = *(s16 *)(p + 0x36);
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_KujaraSummitProgress;
extern u8 D_800BF841;
void f_UpdateIcicleState1(u8 *a)
{
    u8 *c = g_CameraState_u8Array;
    u8 *d;
    s32 v;

    switch (a[5]) {
    case 0:
        if (g_KujaraSummitProgress & 0x10) {
            S16_AT(a, 0x86) = 0x7D0;
            S16_AT(a, 0xBA) = 0x1400;
            a[5] = 7;
        } else {
            a[5]++;
        }
        break;
    case 1:
        if (a[0x2B] != 0) {
            g_ScriptedInteractionMode_u8 = 2;
            D_800BF841 = 1;
            g_GameState.pad1[0x143] |= 0x10;
            S16_AT(a, 0x40) = 10;
            a[5]++;
            c[0x64] = 8;
            d = g_Camera;
            {
                s16 x = S16_AT(a, 0x2E) - *(s16 *)(d + 0xE);
                s16 z = S16_AT(a, 0x36) - *(s16 *)(d + 0x16);
                *(s16 *)(d + 2) += x;
                *(s16 *)(d + 0xA) += z;
            }
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 2:
        f_SetCameraFocusPosition(a + 0x2C);
        **(s16 **)(a + 0xC0) = (g_FrameCounter_u16 & 1) * 6;
        v = rand();
        *(s16 *)(*(u8 **)(a + 0xC0) + 4) = ((v & 3) - 2) * 6;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x10;
            a[5]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x10;
            a[5]++;
        }
        break;
    case 4:
        *(s16 *)(c + 0x3E) += 100;
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            **(s16 **)(a + 0xC0) = 0;
            *(s16 *)(*(u8 **)(a + 0xC0) + 4) = 0;
            S16_AT(a, 0x40) = 8;
        }
        break;
    case 5:
        S16_AT(a, 0xBA) += 0x80;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x10;
            S16_AT(a, 0x86) = 0x7D0;
            a[5]++;
        }
        break;
    case 6:
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            g_ScriptedInteractionMode_u8 = 0;
            D_800BF841 = 0;
            c[0x64] = 0;
        }
        break;
    case 7:
        break;
    }
}

extern s16 D_80141318[][3];
extern u16 g_TombaY_u16;
void f_UpdateIcicleActor(Actor *actor)
{
    u8 *st;

    switch (actor->state) {
    case 0:
        if (actor->subtype == 3) {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x23) != 0) {
                break;
            }
            st = (u8 *)&g_GameState;
            if ((*(u16 *)(st + 0x5E6) >> st[0]) & 1) {
                *(s32 *)(actor->parts[0] + 0x40) = 0;
                st[0x144] |= 0x10;
            }
        } else {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0) != 0) {
                break;
            }
            *(s32 *)(actor->parts[0] + 0x40) = 0;
        }
        actor->flags = 1;
        actor->state++;
        actor->radius = D_80141318[actor->subtype][0];
        actor->width = actor->radius * 2;
        actor->heightOffset = D_80141318[actor->subtype][1];
        actor->height = D_80141318[actor->subtype][2];
        actor->hitAngle = 0;
        f_UpdateActorUnscaledModelTransforms(actor);
        if (actor->subtype == 0 && (g_PurifiedAreas & 0x10)) {
            actor->height += 0x12C;
        }
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY_u16 - actor->y));
        if (actor->subtype == 3) {
            f_UpdateIcicleState1(actor);
            f_UpdateActorScaledModelTransforms(actor);
            actor->hitAngle = 0;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_80141344[];
/* Advances the plant's idle scale pattern every 16 frames after its initial delay, classifies current contact,
 * and starts the grabbed-motion phase when contact is present. */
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
            S16_AT(a, 0xB8) = D_80141344[S16_AT(a, 0x7A)].x;
            S16_AT(a, 0xBA) = D_80141344[S16_AT(a, 0x7A)].y;
            S16_AT(a, 0xBC) = D_80141344[S16_AT(a, 0x7A)].z;
            S16_AT(a, 0x7A) = (S16_AT(a, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)f_ClassifyAquaticPlantContact(a)) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        S16_AT(a, 0x6C) = 0;
    }
}

#define C0(p) PTR_AT(p, 0xC0)
void f_UpdateAquaticPlantBounce(Actor *actor)
{
    s16 s = actor->scriptArg2;
    u8 *g;

    switch (s) {
    case 0:
        if (actor->hitAngle == 0) {
            return;
        }
        actor->scriptArg2++;
        break;
    case 1:
        if (actor->hitAngle & 0x80) {
            S16_AT(actor, 0x48) = S16_AT(actor, 0x4C) = 0x200;
            g = g_SceneState_u8Array;
            if (S32_AT(g, 0x5C) == 0) {
                f_SpawnAreaIndexedPersistentPickupOnce(actor, 7);
                S32_AT(g, 0x5C) = s;
            }
        } else {
            S16_AT(actor, 0x48) = S16_AT(actor, 0x4C) = 0x180;
        }
        actor->unk52 = -8;
        if (f_TestWrappedAngleSide(actor->animation << 4, actor->rotY, 1)) {
            S16_AT(actor, 0x4C) = -S16_AT(actor, 0x4C);
            actor->unk52 = -actor->unk52;
        }
        actor->hitAngle = 0;
        actor->contactSide = 1;
        if (actor->active) {
            f_PlaySoundEffect(0xF, -5, 0);
        }
        actor->scriptArg2++;
        break;
    case 2:
        S16_AT(C0((u8 *)actor), 0xC) += S16_AT(actor, 0x4C);
        if (S16_AT(C0((u8 *)actor), 0xC) < -S16_AT(actor, 0x48) || S16_AT(actor, 0x48) < S16_AT(C0((u8 *)actor), 0xC)) {
            if (S16_AT(actor, 0x4C) > 0) {
                S16_AT(C0((u8 *)actor), 0xC) = S16_AT(actor, 0x48);
            } else {
                S16_AT(C0((u8 *)actor), 0xC) = -S16_AT(actor, 0x48);
            }
            S16_AT(actor, 0x48) -= 0x18;
            if (S16_AT(actor, 0x48) <= 0) {
                S16_AT(C0((u8 *)actor), 0xC) = 0;
                actor->scriptArg2 = 0;
                break;
            }
            if (S16_AT(actor, 0x48) <= 0xA0) {
                actor->contactSide = 0;
            }
            S16_AT(actor, 0x4C) = -S16_AT(actor, 0x4C);
            actor->unk52 = -actor->unk52;
        }
        S16_AT(actor, 0x4C) += actor->unk52;
        if (S16_AT(actor, 0x4C) > 0 && S16_AT(actor, 0x4C) < 0x60) {
            S16_AT(actor, 0x4C) = 0x60;
        } else if (S16_AT(actor, 0x4C) < 0) {
            if (S16_AT(actor, 0x4C) > -0x60) {
                S16_AT(actor, 0x4C) = -0x60;
            }
        }
        break;
    }
    if (actor->hitAngle) {
        actor->scriptArg2 = 1;
    }
}

/* Oscillates the child model's scale during the plant's grab phase, adjusts Tomba's depth on active contact,
 * and transitions either back to idle or toward the release phase. */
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
            if (actor->unk6C != 0) {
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

/* Main lifecycle for the destructible aquatic plant used by Secret of the Aquatic Plant, including active
 * reactions and destruction completion. */
void f_UpdateAquaticPlantActor(Actor *actor) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeAquaticPlantActor(actor);
        return;
    case 1:                                         /* switch 1 */
        f_TestAndQueueActorForRender(actor);
        temp_v1_2 = actor->subState;
        switch (temp_v1_2) {                        /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            f_UpdateAquaticPlantIdle(actor);
            break;
        case 3:                                     /* switch 2 */
            f_UpdateAquaticPlantGrabMotion(actor);
            break;
        case 4:                                     /* switch 2 */
            f_ReleaseAquaticPlantGrab(actor);
            break;
        }
        f_UpdateAquaticPlantRotationKick(actor);
        f_UpdateAquaticPlantBounce(actor);
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_CompleteAquaticPlantDestruction(actor);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BF9CC;
void f_UpdateAquaticPlantActor();
void f_UpdateKujarasFavoriteRewardActor();
/* Spawns aquatic-plant variant 6 at a Kujara Ranch reward placement while AquaticPlantsDestroyed bit 6 is
 * clear. Returns true only when the actor allocation succeeds. */
s32 f_TrySpawnKujaraRanchAquaticPlant(Actor *actor)
{
    Actor *p;

    if (D_800BF9CC & 0x40) {
        return 0;
    }
    {
        p = f_AllocateActor(actor, 1, 4, 3);
        if (p != NULL) {
            p->subtype = 6;
            p->callback = f_UpdateAquaticPlantActor;
            p->zone = actor->zone;
            p->x = actor->x;
            p->y = actor->y;
            p->z = actor->z;
            return 1;
        }
    }
    return 0;
}

extern s16 g_GroundYaw;
extern s16 g_GroundPitch;
/* Initializes the aquatic plant model, collision, transform, timers, and terrain-aligned orientation. */
void f_InitializeAquaticPlantActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x22) == 0) {
        u8 *c;
        actor->renderKind = 0xF;
        actor->unk62 = 1;
        S16_AT(actor->parts[0], 0x38) = 0x1000;
        S16_AT(actor->parts[0], 0x3A) = 0x1000;
        actor->unk64 = 0x1000;
        actor->unk66 = 0x1000;
        actor->scaleZ = 0x1000;
        actor->scaleY = 0x1000;
        actor->scaleX = 0x1000;
        actor->timer = 0x14;
        c = actor->parts[0];
        actor->flags = 1;
        actor->unk6C = 0;
        actor->scriptArg2 = 0;
        S16_AT(actor, 0x78) = 0;
        S16_AT(actor, 0x7A) = 0;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->contactSide = 0;
        actor->state++;
        S16_AT(c, 0x3C) = S16_AT(c, 0x38);
        f_UpdateAquaticPlantCollisionBounds(actor);
        if (f_ResolveAreaPlaneSurfaceAngles(actor) != 0) {
            u16 z = g_GroundHeight;
            u16 x = g_GroundYaw;
            u16 y = g_GroundPitch;
            actor->y = z;
            actor->rotY = x;
            actor->rotZ = y & 0xFFF;
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}

/* When the plant's active contact flag clears, configures return motion and re-enters the grabbed-motion phase
 * in release mode. */
void f_ReleaseAquaticPlantGrab(Actor *actor)
{
    if (actor->onGround == 0) {
        f_ConfigureAquaticPlantMotion(actor, 1);
        actor->subState = 3;
        actor->step = 1;
        actor->unk6C = 1;
    }
}

/* Spawns plant-break effects, starts Secret of the Aquatic Plant (event 0x7F), increments the destruction
 * count, and queues the ten-plant message.\n\nEvent ownership atlas: starts 0x7F Secret of the Aquatic Plant. */
void f_CompleteAquaticPlantDestruction(Actor *actor) {
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, 0x24);
    f_PlaySoundEffect(0xC, 0, 0);
    actor->y -= 0x96;
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15B] |= 0x40;
        if (++g_GameState.pad1[0x1C0] >= 10) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    actor->state = 3;
}

/* Applies a direction-dependent rotation kick to the child model, damps its angular velocity by eight each
 * update, and resets the kick when a fresh hit arrives. */
void f_UpdateAquaticPlantRotationKick(Actor *actor)
{
    switch (S16_AT(actor, 0x78)) {
    case 1:
        S16_AT(C0((u8 *)actor), 0xC) += S16_AT(C0((u8 *)actor), 0x14);
        S16_AT(C0((u8 *)actor), 0x14) -= 8;
        if (S16_AT(C0((u8 *)actor), 0x14) < -0x20) {
            S16_AT(actor, 0x78) = 0;
            S16_AT(C0((u8 *)actor), 0xC) = 0;
        }
        break;
    case 2:
        S16_AT(C0((u8 *)actor), 0xC) -= S16_AT(C0((u8 *)actor), 0x14);
        S16_AT(C0((u8 *)actor), 0x14) -= 8;
        if (S16_AT(C0((u8 *)actor), 0x14) < -0x20) {
            S16_AT(actor, 0x78) = 0;
            S16_AT(C0((u8 *)actor), 0xC) = 0;
        }
        break;
    }
    if (actor->hitAngle) {
        S16_AT(actor, 0x78) = 0;
        S16_AT(C0((u8 *)actor), 0xC) = 0;
    }
}

/* Configures scale velocity, amplitude, center, and step size for the aquatic plant's idle, grabbed, and fast-
 * return motion modes. */
void f_ConfigureAquaticPlantMotion(Actor *actor, s16 b)
{
    s32 v = (actor->unk62 << 5) + 0x30;

    actor->unk4E = v;
    actor->unk50 = v;
    switch (b) {
    case 0:
        actor->velY = 0x10;
        actor->scriptArg1 = actor->unk66 - (actor->unk66 >> 4);
        actor->timer = actor->unk66 >> 5;
        break;
    case 1:
        actor->scriptArg1 = actor->unk66;
        actor->timer = actor->unk66 >> 5;
        actor->timer += actor->unk66 >> 6;
        actor->velY = 0x20;
        break;
    case 2:
        actor->scriptArg1 = actor->unk66;
        actor->timer = actor->unk66 >> 3;
        actor->unk4E += 0x70;
        actor->unk50 += 0x70;
        actor->velY = 0x40;
        break;
    }
}

/* Returns zero with no active contact; otherwise classifies the contact direction into rotation-kick state 1 or
 * 2 and initializes the child model's angular velocity. */
s32 f_ClassifyAquaticPlantContact(Actor *actor)
{
    s16 v;

    if (actor->onGround != 0) {
    if (S16_AT(actor, 0x78) == 0) {
        v = actor->speed;
        if (v > 0) {
            S16_AT(actor, 0x78) = 1;
            *(s16 *)(actor->parts[0] + 0x14) = 0x20;
        } else if (v < 0) {
            S16_AT(actor, 0x78) = 2;
            *(s16 *)(actor->parts[0] + 0x14) = 0x20;
        }
    }
    return 1;
    }
    return 0;
}

/* Recomputes the plant's horizontal and vertical contact bounds from the child model's current X/Y scale. */
void f_UpdateAquaticPlantCollisionBounds(Actor *actor) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) U16_AT(actor->parts[0], 0x38) >> 5;
    actor->radius = (s16) temp_v0;
    actor->width = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (U16_AT(actor->parts[0], 0x3A) * 0x113) >> 0xC;
    actor->heightOffset = (s16) temp_v0_2;
    actor->height = (s16) (temp_v0_2 + 0x32);
}

extern u8 g_FileTable[];
extern u8 D_8014005C[];
extern u8 D_1F80027A;
void f_UpdatePlankActor(Actor *actor)
{
    s32 d;
    s16 h;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x16) != 0) {
            break;
        }
        actor->rotY = 0xC00;
        actor->radius = 0x1A7;
        actor->width = 0x34E;
        actor->heightOffset = 0x3E;
        actor->flags = 1;
        actor->height = 0x72;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->unk60 = 0;
        actor->unk96 = 0;
        actor->unkBF = 0;
        actor->animation = 0;
        actor->timer = 0;
        actor->state++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) == 0 && (u32)(g_TombaZone - 0xF) < 4 && g_TombaY_s16 < -0x2648) {
            f_MarkAndQueueActorForRenderByClass(actor);
        }
        if (D_1F80027A != 0) {
            break;
        }
        if (actor->active != 0) {
            h = actor->speed;
            if (h != 0) {
                d = h >> 8;
                if (h < -0x20) {
                    actor->speed = h + 0x20;
                } else if (h > 0x20) {
                    actor->speed = h - 0x20;
                } else {
                    actor->speed = 0;
                }
            } else {
                d = 0;
            }
            if (actor->onGround != 0) {
                d += actor->unk60 * 40 / actor->radius;
                d >>= 2;
            }
            if (d != 0) {
                *(s16 *)(actor->parts[0] + 0xC) += d;
                if (d > 0) {
                    if (*(s16 *)(actor->parts[0] + 0xC) >= 0x200) {
                        *(s16 *)(actor->parts[0] + 0xC) = 0x1FF;
                    }
                    if (actor->animation != 1) {
                        actor->unkBF = 0;
                        actor->animation = 1;
                    }
                } else {
                    if (*(s16 *)(actor->parts[0] + 0xC) < -0x1FF) {
                        *(s16 *)(actor->parts[0] + 0xC) = -0x1FF;
                    }
                    if (actor->animation != 0xFF) {
                        actor->unkBF = 0;
                        actor->animation = 0xFF;
                    }
                }
                if (actor->unkBF == 0) {
                    f_PlaySoundEffect(0x89, 0, 0);
                    actor->unkBF = 1;
                }
            } else {
                actor->unkBF = 0;
            }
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

extern u8 g_InteriorTransitionGate;
s32 f_UpdateDropInEntranceSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    switch (actor->step) {
    case 0:
        if (actor->onGround != 0 && (s8)g_SceneState_u8Array[5] == 0) {
            actor->step++;
            g_SceneState_u8Array[0x39] = 1;
            g_SceneState_u8Array[0x10] = 1;
            g_SceneState_u8Array[0xF] = actor->subtype;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            actor->step++;
        }
        break;
    case 2:
        if (g_SceneState_u8Array[0x10] == 2 && g_SceneState_u8Array[7] == 0) {
            actor->step++;
        }
        break;
    case 3:
        if (actor->y + actor->heightOffset + 200 < tomba->y) {
            actor->step++;
        }
        break;
    case 4:
        if (actor->onGround != 0 && g_SceneState_u8Array[7] == 0) {
            actor->step++;
            g_SceneState_u8Array[0x39] = 1;
            g_SceneState_u8Array[0x10] = 3;
        }
        break;
    case 5:
        if (g_SceneState_u8Array[0x10] == 4) {
            actor->step++;
            g_SceneState_u8Array[0x10] = 0;
        }
        break;
    case 6:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    if (actor->step >= 4) {
        actor->onGround = 0;
    }
    return 0;
}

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
extern u16 g_FrameCounter_u16_2;
extern s8 g_TransitionDirection;
extern u8 g_GameplayPhase;
static inline void inl_gate(Actor *actor, Tomba *tomba) {
    s32 done = 0;
    u16 f;

    switch (actor->animation) {
    case 0:
        if ((actor->unk50 -= 0x10) < -0x300) {
            actor->unk50 = -0x300;
            done = 1;
        }
        break;
    case 1:
        if ((actor->unk50 += 0x10) > 0x300) {
            actor->unk50 = 0x300;
            done = 1;
        }
        break;
    }
    f = g_FrameCounter_u16_2;
    actor->rotY = actor->unk5A + actor->unk50;
    if ((f & 0xF) == 0) {
        f_PlaySoundEffect(0xD, -0x1D, 0);
    }
    if (done) {
        actor->subState = 2;
        actor->flags = 2;
        actor->timer = 0xF;
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 0;
        g_TransitionDirection = 0x10;
    }
}
static inline s32 inl_wait(Actor *actor, Tomba *tomba) {
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_QueueResourceMessage(0x42, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        break;
    case 1:
        if (actor->onGround != 0) {
            return 0;
        }
        if ((tomba->facing & 1) != actor->contactSide) {
            return 0;
        }
        actor->step = 0;
        return 1;
    default:
        return 0;
    }
    return 0;
}
void f_UpdateAreaExitDoor(Actor *actor) {
    Tomba *tomba = g_Tomba;

    switch (actor->subState) {
    case 0:
        if (g_EventMythicalTowerOfStrength >= 3) {
            inl_gate(actor, tomba);
        } else if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->subState = 1;
        }
        break;
    case 1:
        if (inl_wait(actor, tomba)) {
            actor->subState = 0;
            break;
        }
        if (g_EventMythicalTowerOfStrength >= 3) {
            inl_gate(actor, tomba);
        }
        break;
    case 2:
        {
            u8 *s = g_SceneState_u8Array;
            actor->subState = 3;
            g_GameplayPhase = 1;
            s[0x31] = 1;
            s[7] = 2;
            S16_AT(s, 0x32) = 0x1100;
            f_SetDoubleBufferedClearColor(0, 0, 0);
        }
        break;
    }
}

void f_UpdateAreaEntryDoor(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s32 done;
    u16 t;

    switch (actor->subState) {
    case 0:
        if (g_AreaSection == 5) {
            actor->flags = 2;
            actor->subState = 1;
            actor->unk50 = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        if (f_CloseInteriorEntranceDoor(actor) != 0) {
            actor->flags = 1;
            actor->subState++;
            g_AreaSection = 1;
        }
        break;
    case 2:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->subState = 3;
            g_ScriptedInteractionMode_u8 = 2;
        }
        break;
    case 3:
        done = 0;
        switch (actor->animation) {
        case 0:
            actor->unk50 -= 0x10;
            if (actor->unk50 < -0x300) {
                actor->unk50 = -0x300;
                done = 1;
            }
            break;
        case 1:
            actor->unk50 += 0x10;
            if (actor->unk50 > 0x300) {
                actor->unk50 = 0x300;
                done = 1;
            }
            break;
        }
        t = g_FrameCounter_u16;
        actor->rotY = actor->unk5A + actor->unk50;
        if (!(t & 0xF)) {
            f_PlaySoundEffect(0xD, -0x1D, 0);
        }
        if (done) {
            u8 *s;
            actor->subState++;
            g_GameplayPhase = 1;
            s = g_SceneState_u8Array;
            s[0x31] = 1;
            s[7] = 2;
            S16_AT(s, 0x32) = 0x1100;
            f_SetDoubleBufferedClearColor(0, 0, 0);
        }
        break;
    }
}

typedef struct {
    s16 f0;
    s16 f2;
    s16 f4;
    u8 f6;
    s16 f8;
    s16 fA;
} DEF4T;
extern u8 D_80141374[];
extern u8 D_8014137C[];
extern DEF4T D_80141384[];
extern u8 g_Tomba_statusFlags;
static inline void def4_go(Actor *actor)
{
    actor->state = 1;
    actor->subState = 0;
    actor->step = 2;
    f_ApplyInteriorEntranceDoorMirroredYaw(actor);
}
/* The entrances of the area: 0 a hole in the ground, 1 and 2 doors (2 needs a status of Tomba's), 3 the
 * Mythical Tower of Strength, 4 the way to another area. */
void f_UpdateDoorActor(Actor *actor)
{
    u8 *g;
    u8 *p;
    s32 st;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_80141374[actor->subtype]) != 0) {
            return;
        }
        actor->state++;
        actor->poolFlags |= 0x80;
        /* the plane, the place and the box of each one */
        if (D_8014137C[actor->subtype] != 0) {
            actor->zone = D_8014137C[actor->subtype];
            if (D_80141384[actor->subtype].f0 != 0) {
                actor->unk60 = D_80141384[actor->subtype].f0 - actor->x;
            } else {
                actor->unk60 = D_80141384[actor->subtype].f0;
            }
            if (D_80141384[actor->subtype].f4 != 0) {
                actor->unk64 = D_80141384[actor->subtype].f4 - actor->z;
            } else {
                actor->unk64 = D_80141384[actor->subtype].f4;
            }
            actor->unk62 = D_80141384[actor->subtype].f2;
            actor->contactSide = D_80141384[actor->subtype].f6;
            actor->width = D_80141384[actor->subtype].f8;
            actor->radius = actor->width / 2;
            {
                s16 t = D_80141384[actor->subtype].fA;
                actor->flags = 1;
                actor->height = t;
            }
            actor->heightOffset = actor->height / 2;
        }
        actor->unk5A = actor->rotY;
        actor->unk50 = 0;
        actor->onGround = 0;
        switch (actor->subtype) {
        case 0:
            actor->unkBF = 0;
            S32_AT(AS_S32(actor->parts[0]), 0x40) = 0;
            actor->unk7E = actor->y;
            break;
        case 1: /* Coming out of it. */
            actor->unkBF = 1;
            {
                u8 *g1 = (u8 *)&g_SceneState;
                actor->animation = 0;
                if (g1[0xE] != 0 && g1[0xF] == 1) {
                    def4_go(actor);
                }
            }
            break;
        case 2:
            actor->animation = 0;
            actor->unkBF = 1;
            actor->unk64 += actor->radius;
            break;
        case 3: /* behaviour: 0 not there yet, 1 closed, 2 opened */
            actor->animation = 1;
            actor->unkBF = 1;
            if (g_EventMythicalTowerOfStrength == 0) {
                actor->behaviour = 0;
            } else if (g_EventMythicalTowerOfStrength < 3) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 2;
            }
            break;
        case 4:
            actor->partFrame = 0;
            break;
        }
        break;
    case 1:
        g = (u8 *)&g_SceneState;
        /* Inside, only the door of this building is drawn. */
        if (g[0xE] != 0) {
            if (g[0xF] == actor->subtype) {
                f_QueueClass4ActorForRender(actor);
            }
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        switch (actor->subtype) {
        case 0:
            if (g_InsideWeaponlessInterior == 0) {
                actor->y = actor->unk7E;
            } else {
                actor->y = actor->unk7E + 0x12C;
            }
            f_UpdateDropInEntranceSequence(actor);
            f_UpdateEntranceContactIndicator(actor, 0x56);
            break;
        case 1:
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x59);
            break;
        case 2:
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(actor);
            }
            f_UpdateEntranceContactIndicator(actor, 0x67);
            break;
        case 3:
            switch (actor->behaviour) {
            case 0:

                switch (actor->subState) {
                case 0: /* The tower appears when the event starts. */
                    if (g_EventMythicalTowerOfStrength == 1) {
                        actor->subState = 1;
                        f_SpawnMovingTransientEffectAtFixedPosition(0x510, POS(actor), -0x20, (u8 *)&actor->rotX);
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                case 1: /* rumbling until it is done */
                    if (g_EventMythicalTowerOfStrength >= 2) {
                        actor->behaviour = 1;
                        actor->subState = 0;
                    }
                    if (!(g_FrameCounter_u16 & 0xF)) {
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                }
                actor->active = 0;
                break;
            case 1:
                f_UpdateAreaExitDoor(actor);
                f_UpdateEntranceContactIndicator(actor, 0x6B);
                break;
            case 2:
                f_UpdateAreaEntryDoor(actor);
                f_UpdateEntranceContactIndicator(actor, 0x6B);
                break;
            }
            break;
        case 4: /* leave the area */
            st = actor->step;
            switch (st) {
            case 0:
                if (actor->onGround != 0) {
                    s8 *g3 = (s8 *)&g_SceneState;
                    if (g3[5] == 0) {
                        actor->step++;
                        g_ScriptedInteractionMode_u8 = 2;
                        g3[0x39] = 1;
                        f_SetDoubleBufferedClearColor(0, 0, 0);
                    }
                }
                break;
            case 1:
                actor->step++;
                g_GameplayPhase = 4;
                {
                    u8 *g4 = (u8 *)&g_SceneState;
                    g4[7] = 2;
                    g4[0x31] = st;
                    S16_AT(g4, 0x32) = 0x817;
                }
                break;
            }
            break;
        }
        if (actor->active != 0) {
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

void f_UpdateDropInEntranceWithMarker(Actor *actor) {
    if (g_InsideWeaponlessInterior == 0) {
        actor->y = (u16) actor->unk7E;
    } else {
        actor->y = (u16) (actor->unk7E + 0x12C);
    }
    f_UpdateDropInEntranceSequence(actor);
    f_UpdateEntranceContactIndicator(actor, 0x56);
}

void f_UpdateDoorTransitionWithMarker59(Actor *actor) {
    f_UpdateInteriorEntranceDoorTransition();
    f_UpdateEntranceContactIndicator(actor, 0x59);
}

void f_UpdateInteriorEntranceIndicator(Actor *actor) {
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition();
    }
    f_UpdateEntranceContactIndicator(actor, 0x67);
}

void f_UpdateFrozenDoor(Actor *actor) {
    switch (actor->behaviour) {
    case 0:
        switch (actor->subState) {
        case 0:
            if (g_EventMythicalTowerOfStrength == 1) {
                actor->subState = 1;
                f_SpawnMovingTransientEffectAtFixedPosition(0x510, POS(actor), -0x20, (u8 *)&actor->rotX);
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        case 1:
            if (g_EventMythicalTowerOfStrength >= 2) {
                actor->behaviour = 1;
                actor->subState = 0;
            }
            if (!(g_FrameCounter_u16 & 0xF)) {
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        }
        actor->active = 0;
        break;
    case 1:
        f_UpdateAreaExitDoor(actor);
        f_UpdateEntranceContactIndicator(actor, 0x6B);
        break;
    case 2:
        f_UpdateAreaEntryDoor(actor);
        f_UpdateEntranceContactIndicator(actor, 0x6B);
        break;
    }
}

extern void f_SetDoubleBufferedClearColor();
void f_UpdateDoorSceneChange(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && g_SceneState_s8Array[5] == 0) {
            a[6]++;
            g_ScriptedInteractionMode_u8 = 2;
            g_SceneState_s8Array[0x39] = 1;
            f_SetDoubleBufferedClearColor(0, 0, 0);
        }
        break;
    case 1:
            a[6]++;
        g_GameplayPhase = 4;
        g_SceneState_s8Array[7] = 2;
        g_SceneState_s8Array[0x31] = 1;
        *(s16 *)(g_SceneState_s8Array + 0x32) = 0x817;
        break;
    }
}

extern s16 D_801413C0[];
#define P (*(s16 **)(a + 0xC0))
void f_UpdateBarActor(u8 *a)
{
    Tomba *tomba;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_801413C0[a[3]]) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x1E;
        *(s16 *)(a + 0x82) = 0x3C;
        *(s16 *)(a + 0x84) = 0x32;
        *(s16 *)(a + 0x86) = 0x64;
        a[0] = 1;
        a[0x29] = 0;
        *(s16 *)(a + 0x56) = 0xC00;
        a[4]++;
        P[5] = -0xC00;
        if (a[3] == 0) {
            *(s16 *)(a + 0x60) = 0x117;
        } else if (a[3] == 1) {
            *(s16 *)(a + 0x60) = 0x158;
        } else {
            *(s16 *)(a + 0x60) = 0x1C0;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        if (a[0x29] != 0) {
            tomba = g_Tomba;
            if (!(tomba->facing & 1)) {
                P[0] = -(rsin(tomba->rotZ) * 8) >> 12;
                P[1] = (u32)rcos(tomba->rotZ) >> 9;
            } else {
                P[0] = -(rsin(-tomba->rotZ) * 8) >> 12;
                P[1] = (u32)rcos(-tomba->rotZ) >> 9;
            }
            P[4] = ratan2(P[1], *(s16 *)(a + 0x60));
            P[5] = -ratan2(P[0], *(s16 *)(a + 0x60));
            P[5] -= 0xC00;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } S808b;
extern S808b g_SceneState_S808b;
extern u16 g_StoredAppearanceAndPhysics;
extern s8 D_800BFA2B;
extern s16 D_801003F8;
/* Starts Ghost Sticker (event 0x7C), takes control of Tomba and the camera, waits for presentation
 * completion, and requests warp 0x0602 with the ghost portrait enabled.\n\nEvent ownership atlas: starts 0x7C
 * Ghost Sticker. */
void f_UpdateGhostStickerWarpSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *q = g_CameraState_u8Array;
    S808b *g;

    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                actor->subState++;
                g_ScriptedInteractionMode_u8 = 2;
                f_ResetTombaControlState(tomba, q);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 0);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        actor->subState++;
        q[0x64] = 1;
        *(s16 *)(q + 0x6E) = 0x80;
        *(s16 *)(q + 0x70) = -0x200;
        *(s16 *)(q + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition((u8 *)actor + 0x2C, q);
        break;
    case 2:
        if (q[0x66] == 3 && f_StepActorYawTowardAngle(tomba, (s16)(tomba->planeYaw + 0x800), 0x100) != 0) {
            S16_AT(actor, 0x40) = 0x18;
            S16_AT(actor, 0x44) = 0;
            actor->subState++;
        }
        break;
    case 3:
        if (S16_AT(actor, 0x40) == 0) {
            if (f_IsEventPresentationComplete() != 0) {
                actor->subState++;
                f_SetDoubleBufferedClearColor(0, 0, 0);
                g_GameplayPhase = 0;
                g = &g_SceneState_S808b;
                g->unk31 = 1;
                g->unk7 = 2;
                g->unk32 = 0x602;
                D_800BFA2B = 1;
            }
        } else {
            S16_AT(actor, 0x40) -= 1;
            S32_AT(tomba, 0x2C) -= tomba->velX * S16_AT(actor, 0x44);
            POS_Z(tomba) -= tomba->velZ * S16_AT(actor, 0x44);
            if (S16_AT(actor, 0x44) < 0x2000) {
                S16_AT(actor, 0x44) += 0x200;
            }
        }
        break;
    case 4:
        break;
    }
}

/* Lifecycle for the Ghost Sticker contact trigger; mode zero dispatches the warp sequence and all modes
 * maintain trigger rendering and cleanup. */
void f_UpdateGhostStickerTriggerActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        actor->flags = 1;
        if (actor->subtype == 0) {
            actor->radius = 0x40;
            actor->width = 0x80;
            actor->heightOffset = 0xC8;
            actor->height = 0x190;
        }
        actor->onGround = 0;
        f_ResolveActorAreaPlanePosition(actor);
        return;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateGhostStickerWarpSequence(actor);
        }
        f_TestAndQueueActorForRender(actor);
        actor->onGround = 0;
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
static inline void setcam(s32 x, s32 y, s32 z) {
    u8 *q = g_CameraState_u8Array;
    S16_AT(q, 0xA) = x;
    S16_AT(q, 0x12) = z;
    S16_AT(q, 0xE) = y;
}
static inline void drop(Actor *actor, Tomba *tomba, s32 y) {
    y -= 0x320;
    actor->z = y;
    tomba->z = y;
}
static inline void launch(Actor *actor, Tomba *tomba, s32 x, s32 y, s32 h, s32 z, s16 n) {
    tomba->onGround = 0;
    actor->timer = n;
    actor->velX = ((0x15C0 - x) << 8) / n;
    actor->unk50 = -0x2000;
    actor->unk4E = 0x200;
    { s32 k = -0x2043 - y; actor->velY = ((k - h) << 8) / actor->timer; }
    actor->velZ = ((0xF9F - z) << 8) / actor->timer;
}
s32 f_UpdateBlueMineCartState0_1(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *q; s32 px;

    switch (a[6]) {
    case 0:
        if (g_AreaSection != 0) {
            return 1;
        }
        {
            a[6]++;
            px = U16_AT(a, 0x36);
            S16_AT(a, 0x60) = px;
            drop(a, tomba, U16_AT(a, 0x36));
        }
        tomba->y = U16_AT(a, 0x32) - AS_U16(tomba->heightOffset);
        setcam(AS_U16(tomba->x), AS_U16(tomba->y), AS_U16(tomba->z));
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        S16_AT(a, 0x52) = 0;
        a[6]++;
        break;
    case 2:
        S16_AT(a, 0x52) += 2;
        if (S16_AT(a, 0x52) > 0x20) {
            S16_AT(a, 0x52) = 0x20;
        }
        S16_AT(a, 0x36) += U16_AT(a, 0x52);
        if (S16_AT(a, 0x36) >= S16_AT(a, 0x60)) {
            a[6]++;
            S16_AT(a, 0x36) = U16_AT(a, 0x60);
            f_PlaySoundEffect(0x9A, 0, 0);
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            f_SetTombaAnimationIfChanged(tomba, 0x14, 4);
            launch(a, tomba, tomba->x, tomba->y, tomba->heightOffset, tomba->z, 0x20);
        }
        tomba->z = U16_AT(a, 0x36);
        U16_AT(PART(a, 1), 0xC) -= S16_AT(a, 0x52) * 8;
        U16_AT(PART(a, 2), 0xC) -= S16_AT(a, 0x52) * 8;
        U16_AT(PART(a, 3), 0xC) -= S16_AT(a, 0x52) * 8;
        U16_AT(PART(a, 4), 0xC) -= S16_AT(a, 0x52) * 8;
        q = PART(a, 1);
        if (S16_AT(q, 0xC) < -0xFFF) {
            S16_AT(q, 0xC) = U16_AT(q, 0xC) & 0xFFF;
            f_PlaySoundEffect(0x99, 0, 0);
            return 0;
        }
        break;
    case 3:
        if (S16_AT(a, 0x50) > 0) {
            a[6]++;
        }
    case 4:
        POS_X(tomba) += S16_AT(a, 0x48) << 8;
        POS_Y(tomba) += S16_AT(a, 0x4A) << 8;
        POS_Z(tomba) += S16_AT(a, 0x4C) << 8;
        POS_Y(tomba) += S16_AT(a, 0x50) << 8;
        S16_AT(a, 0x50) += U16_AT(a, 0x4E);
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
            S16_AT(a, 0x40) = 6;
            f_SetTombaAnimationIfChanged(tomba, 0x16, 5);
        }
        tomba->onGround = 0;
        break;
    case 5:
        if (--S16_AT(a, 0x40) == -1) {
            g_ScriptedInteractionMode_u8 = 0;
            a[0x29] = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 f_UpdateBlueMineCartState1(u8 *a) {
    Tomba *tomba = g_Tomba;
    s8 *p;
    u8 *q;
    s32 y, y2;
    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->z <= S16_AT(a, 0x36) && tomba->forceUpdate == 0) {
            p = (s8 *)g_SceneState_u8Array;
            if (p[5] == 0 && ((u8 *)p)[0x31] == 0) {
                a[6] = 1;
                g_ScriptedInteractionMode_u8 = 2;
                tomba->y = S16_AT(a, 0x32) - (U16_AT(a, 0x84) + tomba->bodyHeight);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 6);
            }
        }
        if (tomba->z < S16_AT(a, 0x36)) {
            tomba->z = S16_AT(a, 0x36);
        }
        break;
    case 1:
        tomba->y = S16_AT(a, 0x32) - (U16_AT(a, 0x84) + tomba->bodyHeight);
        S16_AT(a, 0x52) = 0;
        S16_AT(a, 0x40) = 0x3C;
        a[6]++;
        f_PlaySoundEffect(0x99, 0, 0);
        break;
    case 2:
        tomba->rotY = f_StepWrappedAngleToward(0x400, tomba->rotY, 0x80);
        if (--S16_AT(a, 0x40) == -1) {
            g_GameplayPhase = 2;
            g_ScriptedInteractionMode_u8 = 2;
            g_SceneState_u8Array[7] = 2;
            g_SceneState_u8Array[0x31] = 1;
            S16_AT(g_SceneState_u8Array, 0x32) = 0x208;
            a[6]++;
            f_SetDoubleBufferedClearColor(0, 0, 0);
            break;
        }
        S16_AT(a, 0x52) += 2;
        if (S16_AT(a, 0x52) > 0x20) {
            S16_AT(a, 0x52) = 0x20;
        }
        S16_AT(a, 0x36) -= S16_AT(a, 0x52);
        tomba->z = S16_AT(a, 0x36);
        S16_AT(PTR_AT(a, 0xC4), 0xC) += S16_AT(a, 0x52) * 8;
        S16_AT(PTR_AT(a, 0xC8), 0xC) += S16_AT(a, 0x52) * 8;
        S16_AT(PTR_AT(a, 0xCC), 0xC) += S16_AT(a, 0x52) * 8;
        S16_AT(PTR_AT(a, 0xD0), 0xC) += S16_AT(a, 0x52) * 8;
        q = PTR_AT(a, 0xC4);
        if (S16_AT(q, 0xC) >= 0x1000) {
            S16_AT(q, 0xC) &= 0xFFF;
            f_PlaySoundEffect(0x99, 0, 0);
        }
        break;
    case 3:
        tomba->z = S16_AT(a, 0x36);
        break;
    }
    return 0;
}

typedef struct { s16 v0, v1, v2, v3, v4; } G5;
extern G5 D_801413C8[];
extern u16 g_GroundYaw_u16;
void f_UpdateBlueMineCartActor(Actor *actor) {
    s32 i;
    u8 *q;
    s32 st;
    s32 one; s16 n;

    one = 1;
    switch (actor->state) {
    case 0:
        st = actor->subState;
        switch (st) {
        case 0:
            n = 5;
            actor->partFrame = n;
            if (g_FreeModelPartCount < 5) {
                actor->state = 3;
                break;
            }
            i = 0;
            actor->partCount = 5;
            actor->radius = 0xDC;
            actor->width = 0x1B8;
            actor->renderMode = 0;
            actor->renderKind = 0;
            actor->flags = one;
            actor->heightOffset = 0;
            actor->height = 0x80;
            for (; i < actor->partFrame; i++) {
                q = (u8 *)f_AllocateActorModelPart();
                PART((u8 *)actor, i) = q;
                S16_AT(q, 6) = D_801413C8[i].v0;
                S16_AT(PART((u8 *)actor, i), 0) = D_801413C8[i].v1;
                S16_AT(PART((u8 *)actor, i), 2) = D_801413C8[i].v2;
                S16_AT(PART((u8 *)actor, i), 4) = D_801413C8[i].v3;
                S16_AT(PART((u8 *)actor, i), 8) = 0;
                S16_AT(PART((u8 *)actor, i), 0xA) = 0;
                S16_AT(PART((u8 *)actor, i), 0xC) = 0;
                f_SetActorPartModel(PART((u8 *)actor, i), 0xC, D_801413C8[i].v4);
            }
            f_ResolveActorAreaPlanePosition(actor);
            f_ResolveActorTerrainSurfaceOrientation(actor);
            actor->rotY = g_GroundYaw_u16;
            actor->subState++;
            break;
        case 1:
            if (f_UpdateBlueMineCartState0_1(actor) != 0) {
                actor->state = st;
                actor->subState = 0;
                actor->step = 0;
            }
            f_TestAndQueueActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        }
        break;
    case 1:
        f_UpdateBlueMineCartState1(actor);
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

typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
extern Entry10 D_80141414[];
void D_80040558();
/* Tests one Kujara chest/pickup collected bit and, when uncollected, allocates its table-described persistent
 * reward actor. */
s32 f_TrySpawnKujaraChestRewardFromTable(Actor *actor, s32 i)
{
    Entry10 *t = D_80141414;
    Entry10 *e = &t[i];
    Actor *p;

    if (f_TestWorldOrOtherPickupCollectedBit(e->id, 1)) {
        return 0;
    }
    p = f_AllocateActor(actor, 2, 2, 8);
    if (p != NULL) {
        p->callback = D_80040558;
        p->x = actor->x;
        p->y = actor->y;
        p->z = actor->z;
        p->zone = actor->zone;
        p->behaviour = 1;
        p->unk0E = e->id;
        p->subtype = e->k;
        p->unk68 = e->v6;
        p->unk60 = e->v8;
        if (p->unk68 == 0) {
            p->unk62 = 1;
        } else {
            p->unk62 = 4;
        }
        p->unk64 = 2;
    }
    return 1;
}

#define G GS04()
#define FLAG ((U16_AT(G, 0x5E6) >> g_GameState.area) & 1)
void f_UpdateBigSackPickupActor(Actor *a);
void f_UpdatePlacementRewardModelActor(Actor *arg0);
static inline void inl_8011F700(Actor *actor, s32 k) {
    u8 *m = (u8 *)f_SpawnAreaIndexedPersistentPickup(actor, k, 0);
    S16_AT(m, 0x2E) = actor->x;
    S16_AT(m, 0x32) = actor->y;
    S16_AT(m, 0x36) = actor->z;
}
/* Routes Kujara Ranch placement modes into persistent pickups, chest rewards, Big Sack, Kujara's Favorite,
 * summit progress, and other area-specific reward actors.\n\nEvent ownership atlas: starts 0x17 Kujara's
 * Favorite!. */
void f_SpawnKujaraRanchPlacementReward(Actor *actor) {
    Actor *n;
    u8 *p;
    if (actor->subtype == 4) {
        if (f_TrySpawnKujaraRanchAquaticPlant(actor) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(actor, 1);
    } else if (actor->subtype == 5) {
        if (FLAG) {
            return;
        }
        f_SpawnTrampolineActor(actor);
    } else if (actor->subtype == 7) {
        if (G[0x5B] == 0) {
            f_StartEvent(0x17);
            n = (u8 *)f_AllocateActor(0, 2, 2, 0x30);
            if (n != 0) {
                AS_S32(n->callback) = (s32)f_UpdateKujarasFavoriteRewardActor;
                n->subtype = 0;
                AS_S32(n->linked) = (s32)actor;
            }
            n->x = actor->x;
            n->y = actor->y;
            n->z = actor->z;
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(actor, 2);
    } else if (actor->subtype == 8) {
        p = g_SceneState_u8Array;
        S32_AT(p, 0x4C)++;
        if (actor->state == 0) {
            return;
        }
        if (S32_AT(p, 0x48) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(actor, 3);
    } else if (actor->subtype == 6) {
        G[0x144] |= 1;
    } else if (actor->subtype == 1) {
        if (G[0x58] != 0xFF && G[0x271] == 0) {
            n = (u8 *)f_AllocateActorRecordByType(1, 2, 0);
            if (n == 0) {
                return;
            }
            n->variant = 0x26;
            n->subtype = 0;
            AS_S32(n->callback) = (s32)f_UpdateBigSackPickupActor;
            n->zone = actor->zone;
            n->x = actor->x;
            n->y = actor->y + 0x14;
            n->z = actor->z;
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(actor, 4);
    } else if (actor->subtype == 2) {
        n = (u8 *)f_AllocateActor(0, 1, 2, 0x4E);
        if (n != 0) {
            AS_S32(n->callback) = (s32)f_UpdatePlacementRewardModelActor;
        }
    } else if (actor->subtype == 0) {
        if (f_TrySpawnKujaraChestRewardFromTable(actor, 0) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(actor, 5);
    } else if (actor->subtype == 3) {
        if (f_TrySpawnKujaraChestRewardFromTable(actor, 1) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(actor, 6);
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } P3;
void f_UpdatePlacementRewardBreak(Actor *actor) {
    P3 p;
    u16 t;
    switch (actor->step) {
    case 0:
        actor->step++;
        f_SpawnKujaraRanchPlacementReward(actor);
        f_PlaySoundEffect(0x87, 0, 0);
        if (actor->subtype == 6) {
            p.x = actor->x;
            p.y = actor->y;
            p.z = actor->z;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = actor->z - 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = actor->z + 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x506, POS(actor), -0x50);
        }
    case 1:
        if (actor->subtype == 6) {
            t = g_FrameCounter_u16;
            if (!(t & 3)) {
                p.x = actor->x;
                p.y = actor->y - 0xC8;
                p.z = actor->z + ((t & 0xC) << 5) - 0xC0;
                f_SpawnTransientEffectAtFixedPosition(0x504, &p, -0x64);
            }
        }
        U16_AT(actor->parts[0], 0x3A) -= 0x100;
        if (U16_AT(actor->parts[0], 0x3A) <= 0x100) {
            actor->state = 3;
        }
        break;
    }
    f_UpdateActorScaledModelTransforms(actor);
}

void f_UpdatePlacementRewardBreak_8011FBD4(Actor *actor) {
    P3 p;
    u16 t;
    switch (actor->step) {
    case 0:
        actor->step++;
        f_SpawnKujaraRanchPlacementReward(actor);
        f_PlaySoundEffect(0x87, 0, 0);
        if (actor->subtype == 6) {
            p.x = actor->x;
            p.y = actor->y;
            p.z = actor->z;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = actor->z - 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = actor->z + 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x506, POS(actor), -0x50);
        }
    case 1:
        if (actor->subtype == 6) {
            t = g_FrameCounter_u16;
            if (!(t & 3)) {
                p.x = actor->x;
                p.y = actor->y - 0xC8;
                p.z = actor->z + (t & 0xC) * 48 - 0x120;
                f_SpawnTransientEffectAtFixedPosition(0x504, &p, -0x64);
            }
        }
        U16_AT(actor->parts[0], 0x3A) -= 0x100;
        if (U16_AT(actor->parts[0], 0x3A) <= 0x100) {
            actor->state = 3;
        }
        break;
    }
    f_UpdateActorScaledModelTransforms(actor);
}

extern s16 D_801413FC[];
extern s32 g_Area0SpawnedIndexedPickupMask;
extern s16 g_TombaX;
extern s16 g_CameraYaw_s16;
/* Shared lifecycle for the visible ranch placement props that reveal or spawn rewards, including purification
 * retirement and mode-specific fade effects. */
void f_UpdateKujaraRanchPlacementRewardActor(Actor *actor) {
    u8 *g;
    Actor *n;
    s32 k;
    s32 t;
    switch (actor->state) {
    case 0:
        g = (u8 *)&g_GameState;
        /* Purified: it is not there any more, only what it hid. */
        if ((U16_AT(g, 0x5E6) >> g[0]) & 1) {
            f_SpawnKujaraRanchPlacementReward(actor);
            actor->state = 3;
            break;
        }
        /* already done */
        if (actor->subtype == 6) {
            if (g[0x144] & 1) {
                actor->state = 3;
                break;
            }
        } else if (actor->subtype == 7) {
            /* what Kujara likes, on top of it */
            k = g[0x5B];
            if (k == 1) {
                n = (u8 *)f_AllocateActor(0, 2, 2, 0x30);
                if (n != 0) {
                    n->callback = f_UpdateKujarasFavoriteRewardActor;
                    n->subtype = k;
                    AS_PTR(n->linked) = actor;
                }
                n->x = actor->x;
                n->y = actor->y;
                n->z = actor->z;
            }
        } else if (actor->subtype == 0) {
            if ((s8)g[0xB9] > 0) {
                actor->state = 3;
                break;
            }
        }
        /* the box by the model */
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_801413FC[actor->subtype]) == 0) {
            actor->flags = 1;
            actor->onGround = 0;
            actor->state++;
            t = D_801413FC[actor->subtype];
            if (t == 0) {
                actor->radius = 0x6E;
                actor->width = 0xDC;
                actor->heightOffset = 0x12C;
                actor->height = 0x12C;
            } else if (t == 1) {
                actor->radius = 0x8C;
                actor->width = 0x118;
                actor->heightOffset = 0x1AA;
                actor->height = 0x1AA;
            } else if (t == 0x1F) {
                actor->radius = 0x136;
                actor->width = 0x26C;
                actor->heightOffset = 0x1D4;
                actor->height = 0x1D4;
            }
            if (actor->subtype == 6) {
                f_ResolveActorAreaPlanePosition(actor);
                f_ResolveActorTerrainSurfaceOrientation(actor);
                actor->rotY = g_GroundYaw_u16;
                actor->renderMode |= 4;
                (actor->parts[0])[0x3F] = 0xF0;
            } else {
                actor->zone = 0;
                f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 1, 0);
            }
        }
        break;
    case 1:
        /* number 6 is seen from far away in two places */
        if (actor->subtype == 6 &&
            ((g_TombaZ_u16 >= 0x1A2D && g_TombaZ_u16 < 0x2328 && g_TombaX >= 0x157D && g_CameraYaw_s16 < 0x400) ||
             (g_TombaZ_u16 >= 0x2EE1 && g_TombaZ_u16 < 0x3A98 && g_CameraYaw_s16 >= 0x401))) {
            f_MarkAndQueueActorForRenderByClass(actor);
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        if (actor->active != 0) {
            /* It grows with the number of pickups found. */
            if (actor->subtype == 8) {
                switch (actor->subState) {
                case 0:
                case 1:
                    actor->subState++;
                    break;
                case 2:
                    actor->subState++;
                    if (g_Area0SpawnedIndexedPickupMask == 4) {
                        actor->heightOffset += 0xC8;
                        actor->height += 0xC8;
                        S16_AT(actor->parts[0], 0x3A) = 0x1800;
                    } else if (g_Area0SpawnedIndexedPickupMask == 3) {
                        actor->heightOffset += 0x78;
                        actor->height += 0x78;
                        S16_AT(actor->parts[0], 0x3A) = 0x1400;
                    } else {
                        S16_AT(actor->parts[0], 0x3A) = 0x1000;
                    }
                    break;
                case 3:
                    break;
                }
                f_UpdateActorScaledModelTransforms(actor);
            } else {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
        }
        break;
    case 2: /* broken: what was inside */
        actor->flags = 2;
        f_TestAndQueueActorForRender(actor);
        if (actor->subState == 5) {
            f_UpdatePlacementRewardBreak_8011FBD4(actor);
        } else {
            f_UpdatePlacementRewardBreak(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_CountAlignedPlacementReward(Actor *actor) {
    if (g_PurifiedAreas & 0x10) {
        actor->y += 0x5A;
    }
    f_AlignActorToAreaPlane(actor);
    g_SceneState.unk48++;
}

extern u8 D_80141410[];
void f_RenderCurrentPlacementReward(Actor *actor)
{
    u8 *g = g_SceneState_u8Array;

    if (*(s32 *)(g + 0x4C) != 0 && f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
        if (*(s32 *)(g + 0x48) == D_80141410[actor->subtype]) {
            actor->flags = 1;
        } else {
            actor->flags = 5;
        }
    }
}

void f_SpawnKujarasFavoriteRewardActor(u8 *a, s32 b)
{
    Actor *p = f_AllocateActor(0, 2, 2, 0x30);

    if (p != NULL) {
        p->callback = f_UpdateKujarasFavoriteRewardActor;
        p->subtype = b;
        if (b == 2) {
            p->poolFlags |= 0x80;
        }
        AS_PTR(p->linked) = a;
    }
    p->x = *(s16 *)(a + 0x2E);
    p->y = *(s16 *)(a + 0x32);
    p->z = *(s16 *)(a + 0x36);
}

void f_UpdateShedLiftActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0xD) != 0) {
            break;
        }
        actor->radius = 0xA0;
        actor->height = 0x140;
        actor->heightOffset = 0x140;
        actor->width = 0x140;
        actor->zone = 0x2B;
        actor->flags = 1;
        actor->contactSide = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->onGround = 0;
        actor->state++;
        f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
        f_ApplyActorOrientationToRotation(actor, 1);
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (actor->contactSide != 0) {
                actor->subState = 1;
                actor->timer = 10;
                actor->unk4E = 0;
            }
            break;
        case 1:
            if (actor->contactSide != 0) {
                if (actor->timer == 0) {
                    actor->speed = -0x400;
                    actor->subState++;
                } else {
                    actor->timer -= 1;
                }
            } else {
                actor->subState = 0;
            }
            break;
        case 2:
            actor->speed -= 0x80;
            if (actor->speed < -0x1000) {
                actor->speed = -0x1000;
            }
            f_AdvanceActorAlongVelocity(actor, 1);
            if (f_ResolveActorFacingTerrainContact(actor, (s16)-actor->radius, -0xA0) != 0) {
                actor->subState++;
            }
            actor->y += 0x10;
            f_SettleActorOnTerrain(actor, 0, actor->height - actor->heightOffset);
            break;
        }
        actor->contactSide = 0;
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

extern u8 D_8014143C[];
/* Starts Let's Take the Lift (event 0x16) and drives the lift model/camera activation phases through
 * KujaraLiftProgress 5 and 6.\n\nEvent ownership atlas: starts 0x16 Let's Take the Lift!. */
void f_UpdateLetsTakeTheLiftActivationSequence(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[0] = 1;
        a[6]++;
    case 1:
        if (D_800BF9BB >= 4) {
            *(s16 *)(a + 0x40) = 0x28;
            a[6]++;
        } else if (a[0x29] != 0) {
            f_StartEvent(0x16);
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        f_SetCameraTransform(g_CameraState_u8Array, D_8014143C);
        break;
    case 3:
        *(u16 *)(*(u8 **)(a + 0xC4) + 0x38) -= 0x40;
        if (*(u16 *)(*(u8 **)(a + 0xC4) + 0x38) <= 0x400) {
            *(s16 *)(a + 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 4:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
            D_800BF9BB = 5;
        }
        break;
    case 5:
        if (D_800BF9BB == 6) {
            a[6]++;
        }
        break;
    case 6:
        a[0] = 2;
        a[5] = 2;
        a[6] = 0;
        break;
    }
}

#define E8(o) MEMBER_AT(u8, g_CameraState_u8Array, o)
#define E16(o) MEMBER_AT(u16, g_CameraState_u8Array, o)
/* Repositions the lift, Tomba, and camera while arriving from area section 6, then restores control and
 * switches the active section to 5. */
s32 f_UpdateKujaraLiftArrivalTransition(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *m;

    switch (a[6]) {
    case 0:
        if (g_AreaSection != 6) {
            return 1;
        }
        a[6] = 1;
        S16_AT(a, 0x40) = 8;
        m = *(u8 **)(a + 0xC0);
        U16_AT(m, 2) -= 0x190;
        tomba->x = U16_AT(a, 0x2E);
        tomba->y = U16_AT(a, 0x32) + U16_AT(*(u8 **)(a + 0xC0), 2) - tomba->heightOffset;
        tomba->z = U16_AT(a, 0x36);
        f_SetCameraFocusPosition(POS(tomba));
        E16(0x6C) = 0x6D6;
        E16(0x6E) = 0x40;
        E8(0x64) = 1;
        E16(0x70) = 0x400;
        f_MoveCameraPositionAndRebuildView(g_CameraState_u8Array, g_CameraState_u8Array + 0x38);
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        m = *(u8 **)(a + 0xC0);
        U16_AT(m, 2) += 0xA;
        tomba->y += 0xA;
        f_SetCameraFocusPosition(POS(tomba));
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            E8(0x64) = 0;
            E16(0xA) = tomba->x;
            E16(0xE) = tomba->y;
            E16(0x12) = tomba->z;
        }
        break;
    case 3:
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 4;
        tomba->subStep = 0;
        g_ScriptedInteractionMode_u8 = 0;
        a[0x29] = 0;
        g_AreaSection = 5;
        f_PlaySoundEffect(0x10, 0xE, -0x14);
        return 1;
    }
    if (a[6] != 0) {
        if (g_FrameCounter_u16 % 10 == 0) {
            f_PlaySoundEffect(0x36, -9, -0x3C);
        }
    }
    return 0;
}

extern u8 g_EventLetsTakeTheLift;
extern u8 g_ActiveEventPopupCount;
extern u8 g_PendingEventNotificationCount;
/* Starts the interactive lift departure, updates event 0x16 when appropriate, moves the lift and camera, and
 * requests warp destination 0x0500.\n\nEvent ownership atlas: completes 0x16 Let's Take the Lift!. */
s32 f_UpdateKujaraLiftDepartureSequence(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *g;
    u8 *q;
    switch (a[6]) {
    case 0:
        if (tomba->zone == 0x19 && tomba->z > S16_AT(a, 0x36)) {
            tomba->z = U16_AT(a, 0x36);
            if (tomba->onGround != 0 && tomba->forceUpdate == 0) {
                s8 *h = g_SceneState_s8Array;
                if (h[5] == 0 && ((u8 *)h)[0x31] == 0) {
                    g_ScriptedInteractionMode_u8 = 2;
                    f_SetCameraFocusPosition(POS(tomba));
                    q = g_CameraState_u8Array;
                    q[0x64] = 1;
                    S16_AT(q, 0x6C) = 0x6D6;
                    S16_AT(q, 0x6E) = 0x40;
                    S16_AT(q, 0x70) = 0x400;
                    S16_AT(a, 0x40) = 0xF;
                    f_SetTombaAnimationIfChanged(tomba, 2, 6);
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    tomba->rotY = 0x400;
                    f_SetCameraFocusPosition(POS(tomba));
                    if (g_EventLetsTakeTheLift == 0xFF) {
                        a[6] = 2;
                    } else {
                        a[6]++;
                        f_UpdateEvent(0x16);
                    }
                }
            }
        }
        break;
    case 1:
        if (g_ActiveEventPopupCount == 0 && g_PendingEventNotificationCount == 0) {
            a[6]++;
        }
        break;
    case 2:
        U16_AT(PTR_AT(a, 0xC0), 2) -= 10;
        tomba->y -= 10;
        f_SetCameraFocusPosition(POS(tomba));
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 3:
        g_GameplayPhase = 3;
        g = g_SceneState_u8Array;
        g[7] = 2;
        g[0x31] = 1;
        S16_AT(g, 0x32) = 0x500;
        a[6]++;
        break;
    case 4:
        U16_AT(PTR_AT(a, 0xC0), 2) -= 10;
        tomba->y -= 10;
        f_SetCameraFocusPosition(POS(tomba));
        break;
    }
    if (a[6] >= 2 && (g_FrameCounter_u16 % 10) == 0) {
        return f_PlaySoundEffect(0x36, -9, -0x3C);
    }
}

typedef struct { u16 f0, f2, f4, f6; s16 f8; } LiftPart;
extern LiftPart D_80141428[];
/* Main two-part Kujara lift lifecycle, dispatching arrival initialization, event activation, departure,
 * rendering, and cleanup. */
void f_UpdateKujaraLiftActor(Actor *actor) {
    s32 st;
    s32 s;
    s32 i;
    LiftPart *t;
    s32 two;
    u8 *q;
    st = actor->state;
    switch (st) {
    case 0:
        s = actor->subState;
        switch (s) {
        case 0:
            actor->partFrame = 2;
            two = 2;
            if (g_FreeModelPartCount < two) {
                actor->state = 3;
                break;
            }
            actor->radius = 0xE0;
            actor->width = 0x1C0;
            actor->heightOffset = 0x226;
            actor->height = 0x226;
            actor->scaleX = 0x1000;
            actor->scaleY = 0x1000;
            actor->scaleZ = 0x1000;
            actor->partCount = two;
            actor->flags = two;
            actor->renderMode = 0;
            actor->renderKind = 0;
            actor->onGround = 0;
            actor->rotX = 0;
            actor->rotY = 0;
            actor->rotZ = 0;
            actor->subState++;
            for (i = st; i < actor->partFrame; i++) {
                q = (u8 *)actor + i * 4;
                PTR_AT(q, 0xC0) = (u8 *)f_AllocateActorModelPart();
                U16_AT(PTR_AT(q, 0xC0), 6) = D_80141428[i].f0;
                U16_AT(PTR_AT(q, 0xC0), 0) = D_80141428[i].f2;
                U16_AT(PTR_AT(q, 0xC0), 2) = D_80141428[i].f4;
                U16_AT(PTR_AT(q, 0xC0), 4) = D_80141428[i].f6;
                S16_AT(PTR_AT(q, 0xC0), 8) = 0;
                S16_AT(PTR_AT(q, 0xC0), 0xA) = 0;
                S16_AT(PTR_AT(q, 0xC0), 0xC) = 0;
                S16_AT(PTR_AT(q, 0xC0), 0x38) = 0x1000;
                S16_AT(PTR_AT(q, 0xC0), 0x3A) = 0x1000;
                S16_AT(PTR_AT(q, 0xC0), 0x3C) = 0x1000;
                f_SetActorPartModel(PTR_AT(q, 0xC0), 0xC, D_80141428[i].f8);
            }
            if (D_800BF9BB >= 5) {
                S16_AT(actor->parts[1], 0x38) = 0x400;
            }
            break;
        case 1:
            if (f_UpdateKujaraLiftArrivalTransition(actor) != 0) {
                actor->state = s;
                actor->subState = 0;
                actor->step = 0;
            }
            f_TestAndQueueActorForRender(actor);
            f_UpdateActorScaledModelTransforms(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (D_800BF9BB >= 5) {
                S16_AT(actor->parts[1], 0x38) = 0x400;
                actor->subState = 2;
            } else {
                actor->subState = st;
            }
            break;
        case 1:
            f_UpdateLetsTakeTheLiftActivationSequence(actor);
            break;
        case 2:
            f_UpdateKujaraLiftDepartureSequence(actor);
            break;
        }
        actor->onGround = 0;
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorScaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_AllocateActorModelPart();
void f_UpdateTrampolineActor(Actor *actor)
{
    s32 t;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x18) != 0) {
            break;
        }
        if ((actor->parts[1] = f_AllocateActorModelPart()) == NULL) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 2;
        actor->partCount = 2;
        *(s16 *)(actor->parts[1] + 6) = -1;
        *(s16 *)(actor->parts[1] + 0) = 0;
        *(s16 *)(actor->parts[1] + 2) = 0;
        *(s16 *)(actor->parts[1] + 4) = 0;
        *(s16 *)(actor->parts[1] + 8) = 0;
        *(s16 *)(actor->parts[1] + 0xA) = 0xC00;
        *(s16 *)(actor->parts[1] + 0xC) = 0;
        *(s16 *)(actor->parts[1] + 0x38) = 0x1000;
        *(s16 *)(actor->parts[1] + 0x3A) = 0x1000;
        *(s16 *)(actor->parts[1] + 0x3C) = 0x1000;
        f_SetActorPartModel(actor->parts[1], 0xC, 0x17);
        actor->radius = 0xA0;
        actor->width = 0x140;
        actor->height = 0xE0;
        actor->flags = 1;
        actor->onGround = 0;
        actor->heightOffset = 0;
        actor->rotX = -0x60;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (actor->onGround != 0) {
                actor->subState = 1;
            }
            actor->heightOffset = 0;
            break;
        case 1:
            *(s16 *)(actor->parts[0] + 0x3A) -= 0x200;
            if (*(u16 *)(actor->parts[0] + 0x3A) < 0x200) {
                actor->subState++;
            }
            if (actor->onGround == 1) {
                t = (*(u16 *)(actor->parts[0] + 0x3A) * 7) >> 7;
                actor->heightOffset = (0xE0 - t) / 4;
            }
            break;
        case 2:
            *(s16 *)(actor->parts[0] + 0x3A) += 0x200;
            if (*(u16 *)(actor->parts[0] + 0x3A) >= 0x1000) {
                *(s16 *)(actor->parts[0] + 0x3A) = 0x1000;
                actor->subState = 0;
                actor->onGround = 0;
            }
            if (actor->onGround == 1) {
                t = (*(u16 *)(actor->parts[0] + 0x3A) * 7) >> 7;
                actor->heightOffset = (0xE0 - t) / 4;
            }
            break;
        }
        if (D_800E800B == 0x14) {
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
        } else if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_SpawnTrampolineActor(Actor *actor) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return 0;
    }
    VOIDP_AT(p, 0x1C) = f_UpdateTrampolineActor;
    p[0x2] = 49;
    S16_AT(p, 0x2E) = actor->x;
    S16_AT(p, 0x32) = (actor->y + -100);
    S16_AT(p, 0x36) = actor->z;
    p[0x2A] = actor->zone;
    return 1;
}

extern s16 D_80141448[][3];
void f_UpdatePotOfLifeActor(Actor *actor) {
    s32 s = actor->state;
    s32 i;
    Actor *o;
    switch (s) {
    case 0:
        actor->state = 1;
        AS_S32(actor->resource) = g_FileTableEntry10_s32;
        f_StartActorTimedFrameSequence(actor, D_80144360, 7);
        actor->renderKind = 0x11;
        S16_AT(actor, 0x7A) = 0x1C00;
        actor->unk7C = 0x1C00;
        actor->unk7E = 0x1C00;
        actor->partFrame = 0xE0;
        actor->radius = 0x100;
        actor->width = 0x200;
        actor->heightOffset = 0x40;
        actor->renderMode = 1;
        actor->spriteClut = 0;
        actor->unk5A = 0;
        actor->unk47 = 0;
        actor->flags = 1;
        actor->height = 0x80;
        for (i = 0; i < 2; i++) {
            o = f_AllocateActor(actor, 0, 3, 0x10);
            if (o != 0) {
                o->subtype = 6;
                *(void (**)())((u8 *)&o->callback) = f_UpdateShedPropActor;
                o->x = actor->x + D_80141448[i][0];
                o->y = actor->y + D_80141448[i][1];
                o->z = actor->z + D_80141448[i][2];
            }
        }
        if (g_KujaraSummitProgress & 8) {
            actor->subState = 2;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            {
            Tomba *tomba = g_Tomba;
            if ((S32_AT(tomba, 0x4) & 0xFFFF00) == 0xB1800 && f_TestActorCylinderOverlap(tomba, actor) != 0) {
                actor->subState++;
            }
            }
            break;
        case 1:
            if (f_GrantPotOfLifePickup(actor) != 0) {
                u8 *g = (u8 *)&g_GameState;
                g[0x144] |= 8;
                actor->subState++;
            }
            break;
        case 2:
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

void f_UpdatePullRopeActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (g_PurifiedAreas & 0x10) {
            a[4] = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x1E) == 0) {
            S16_AT(a, 0x80) = 0x20;
            S16_AT(a, 0x82) = 0x40;
            S16_AT(a, 0x84) = 0x2A8;
            S16_AT(a, 0x86) = 0x514;
            a[0] = 1;
            a[0x29] = 0;
            a[4]++;
            S16_AT(a, 0x66) = U16_AT(a, 0x32);
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - U16_AT(a, 0x32))) == 0) {
            break;
        }
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0) {
                a[5] = 1;
                S16_AT(a, 0x40) = 0x12;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 5;
                a[5]++;
                U16_AT(a, 0x32) += 0x14;
            }
            break;
        case 2:
            U16_AT(a, 0x32) += 0x14;
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x14;
                a[5]++;
                f_PlaySoundEffect(0x88, 0, 0);
                f_SpawnEffect507AtPoint(0, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - U16_AT(a, 0x84)), S16_AT(a, 0x36));
                f_SpawnEffect507AtPoint(3, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - U16_AT(a, 0x84) - 0x190), S16_AT(a, 0x36));
                f_SpawnEffect507AtPoint(1, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - U16_AT(a, 0x84)), (s16)(U16_AT(a, 0x36) + 0x64));
                f_SpawnEffect507AtPoint(1, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - U16_AT(a, 0x84) - 0x190), (s16)(U16_AT(a, 0x36) + 0x64));
                f_SpawnEffect507AtPoint(2, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - U16_AT(a, 0x84)), (s16)(U16_AT(a, 0x36) - 0xC8));
                f_SpawnEffect507AtPoint(2, S16_AT(a, 0x2E), (s16)(U16_AT(a, 0x32) - U16_AT(a, 0x84) - 0x190), (s16)(U16_AT(a, 0x36) - 0xC8));
            }
            break;
        case 3:
            if (--S16_AT(a, 0x40) == 0) {
                a[5] = 0;
                S16_AT(a, 0x32) = U16_AT(a, 0x66);
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u16 g_CameraDistance;
void f_UpdateSummitIceRevealSequence(u8 *a) {
    s16 v[6];
    Tomba *tomba = *(u8 **)(a + 0x10);
    u8 *g;
    u8 *e;
    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (!(g[0x144] & 4)) {
            g_ScriptedInteractionMode_u8 = 2;
            f_SetCameraMode(1);
            f_SetCameraFocusPosition(a + 0x2C);
            e = g_CameraState_u8Array;
            S16_AT(e, 0x6E) = 0x120;
            S16_AT(e, 0x70) = 0x200;
            S16_AT(e, 0x6C) = -g_CameraDistance;
        }
        f_SpawnTransientEffectAtFixedPosition((U16_AT(g, 0x5E6) & 0x10) ? 0 : 0x504, a + 0x2C, -0x32);
        S16_AT(a, 0x44) = 0x1C00;
        S16_AT(a, 0x40) = 0x14;
        a[5]++;
        tomba->y = S16_AT(a, 0x32);
        break;
    case 1:
        POS_X(tomba) += tomba->velX * S16_AT(a, 0x44);
        POS_Z(tomba) += tomba->velZ * S16_AT(a, 0x44);
        f_UpdateActorScaledOffsetModelTransforms(tomba);
        if (--S16_AT(a, 0x40) == -1) {
            tomba->state = 3;
            a[5]++;
        }
        break;
    case 2:
        v[1] = 0xFC0;
        v[3] = -0x2788;
        *(volatile s16 *)&v[5] = 0x2D50;
        f_SpawnTransientEffectAtFixedPosition((g_PurifiedAreas & 0x10) ? 0 : 0x504, v, -0x32);
        tomba = (u8 *)&g_GameState;
        if ((s8)U8_AT(tomba, 0xB9) > 0) {
            if (!(U8_AT(tomba, 0xB9) & 8)) {
                f_BeginScriptedInteractionAudio(1, 1);
                U8_AT(tomba, 0xB9) |= 8;
                goto end;
            }
        } else if (!(tomba->unk144 & 4)) {
            f_SpawnFirstPersistentPickup(a);
            tomba->unk144 |= 4;
            f_SetCameraFocusPosition(v);
            goto end;
        }
        f_RestorePreviousCameraMode();
        g_ScriptedInteractionMode_u8 = 0;
    end:
        a[4] = 1;
        a[5] = 0;
        a[0] = 1;
        break;
    }
}

void f_UpdateSummitIceRevealActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->radius = 0x76;
        actor->width = 0xEC;
        actor->heightOffset = 0xC8;
        actor->state = 1U;
        actor->flags = 1;
        actor->height = 0x190;
        actor->onGround = 0;
        actor->hitAngle = 0;
        return;
    case 1:
        f_TestAndQueueActorForRender(actor);
        return;
    case 2:
        f_TestAndQueueActorForRender(actor);
        f_UpdateSummitIceRevealSequence(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        return;
    }
}

extern s8 g_CameraYaw[];
extern s8 g_TombaZ_s8Array[];
void f_UpdateKokkaBirdNestActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 7) == 0) {
            actor->renderKind = 0xF;
            actor->radius = 0x96;
            actor->width = 0x12C;
            actor->height = 0x78;
            actor->heightOffset = 0x78;
            actor->flags = 1;
            actor->onGround = 0;
            actor->zone = 0;
            actor->state = (u8) (actor->state + 1);
            f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
            actor->y = (u16) (actor->y + 0x28);
            return;
        }
    case 2:
        return;
    case 1:
        if ((*((s16 *)g_TombaZ_s8Array) >= 0x300D) && (*((s16 *)g_CameraYaw) < 0x400)) {
            f_MarkAndQueueActorForRenderByClass(actor);
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
            return;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_QueueRenderUnlessNearSummit(void) {
    if ((*(s16 *)0x1F800164 >= 0x300D) && (*(s16 *)0x1F8000F2 < 0x400)) {
        f_MarkAndQueueActorForRenderByClass();
        return;
    }
    f_TestAndQueueActorForRender();
}

typedef struct {
    s32 x, y, z;
} Pos3;
typedef union {
    Pos3 w;
    s16 h[6];
} FixPos;
/* Begins the giant-ice break effect, records KujaraAreaProgress bit 0x80, shrinks the model, and retires it
 * when the scale reaches its threshold. */
void f_UpdateGiantIceMeltingSequence(Actor *actor) {
    FixPos v;
    s32 i;
    s32 n;
    u8 *g;

    switch (actor->step) {
    case 0:
        actor->flags = 2;
        f_PlaySoundEffect(0x95, 0xF, 0);
        f_SpawnBigIcePigActor(actor, 0);
        g = (u8 *)&g_GameState;
        g[0x197] |= 0x80;
        actor->step++;
        break;
    case 1:
        if ((g_FrameCounter_u16 & 3) == 0) {
            n = (rand() & 1) + 2;
            for (i = 0; i < n; i++) {
                v.w = *(Pos3 *)(POS(actor));
                v.h[1] += f_RandomCenteredOffset(0x40);
                v.h[3] += f_RandomCenteredOffset(0x40);
                v.h[5] += f_RandomCenteredOffset(0x40);
                f_SpawnTransientEffectAtFixedPosition(0x503, &v, -0x32);
            }
        }
        AS_U16(actor->scaleX) -= 0x80;
        if (AS_U16(actor->scaleX) <= 0x200) {
            actor->state = 3;
        }
        actor->scaleY = AS_U16(actor->scaleZ) = AS_U16(actor->scaleX);
        break;
    }
}

extern s8 g_TombaZone_s8Array[];
/* Lifecycle for the giant ice obstruction: contact starts Melt the Giant Ice (event 0x15), while its
 * destruction state runs the melting sequence.\n\nEvent ownership atlas: starts 0x15 Melt the Giant Ice!. */
void f_UpdateGiantIceActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x1D) == 0) {
            *M2C_FIELD(actor, s16 **, 0xC0) = -0xE8;
            actor->radius = 0xFA;
            actor->width = 0x1F4;
            actor->heightOffset = 0x4E2;
            actor->hitAngle = 0U;
            actor->onGround = 0;
            actor->flags = 1;
            actor->height = 0x578;
            actor->state = (u8) (actor->state + 1);
            return;
        }
        return;
    case 1:
        if (actor->hitAngle != 0) {
            actor->hitAngle = 0U;
            f_StartEvent(0x15);
        }
        if (((u32) (*((u8 *)g_TombaZone_s8Array) - 0x10) < 6U) && (*((s16 *)g_CameraYaw) < 0x400)) {
            f_MarkAndQueueActorForRenderByClass(actor);
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            return;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        f_UpdateGiantIceMeltingSequence(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u16 g_GroundPitch_u16;
void f_SpawnActorDustEffect(Actor *a, s32 k);
s32 f_PlaceActorOnGroundAhead(Actor *arg0, s16 arg1, s32 arg2);
/* A block that Tomba pushes for 20 frames over an edge: it slides, falls out of sight, and the camera
 * follows it. */
void f_UpdatePushedOffBlockActor(u8 *a)
{
    u8 x;
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x25) == 0) {
            S16_AT(a, 0x84) = 0x78;
            S16_AT(a, 0x82) = 0xF0;
            S16_AT(a, 0x80) = 0x78;
            S16_AT(a, 0x86) = 0xF0;
            a[0] = 1;
            a[4]++;
            f_PlaceActorOnTerrainSurface(a, 0xF0 - S16_AT(a, 0x84), 0, 0);
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x58) = 0;
            a[0x29] = 0;
            a[0x5F] = 0;
            a[0x5E] = 0;
            a[0xBF] = 0;
        }
        break;
    case 1:
        /* a[5]: 0 waits, 1 pushed */
        switch (a[5]) {
        case 0:
            if (f_TestAndQueueActorForRender(a) != 0 && (a[0x5E] & 8)) {
                S16_AT(a, 0x40) = 0x14;
                a[5]++;
            }
            break;
        case 1:
            f_QueueClass4ActorForRender(a);
            a[1] = 1;
            switch (a[6]) {
            case 0:
                if (a[0x5E] & 8) {
                    /* long enough: the camera follows it */
                    if (--S16_AT(a, 0x40) == 0) {
                        f_SetCameraFocusPosition(a + 0x2C);
                        {
                            u8 *p = (u8 *)&g_SceneState;
                            p[0x39] = 1;
                            p[1] = 1;
                        }
                        f_SetCameraMode(8);
                        S16_AT(a, 0x44) = 0xA00;
                        a[6]++;
                    }
                } else {
                    a[5]--;
                }
                break;
            case 1: /* sliding down */
                S16_AT(a, 0x58) += S16_AT(a, 0x44) >> 5;
                f_AdvanceActorAlongVelocity(a, 0);
                f_ResolveActorAreaPlanePositionAndDirection(a);
                f_SpawnActorDustEffect(a, 1);
                x = a[0x29];
                if (x == 0) {
                    S16_AT(a, 0x32) += 0x10;
                    if ((a[0x29] = f_PlaceActorOnGroundAhead(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84)))) != 0) {
                        a[0x29] = 0x81;
                        f_ApplyTerrainProfileOrientationToActor(a);
                        S16_AT(a, 0x62) = g_GroundPitch_u16;
                    }
                }
                /* over the edge */
                if (a[0x29] == 0) {
                    S16_AT(a, 0x4A) = 0x400;
                    a[0xBF] = 2;
                    a[6]++;
                    S16_AT(a, 0x42) = S16_AT(a, 0x44);
                }
                f_SetCameraFocusPosition(a + 0x2C);
                {
                s16 *c = (s16 *)g_Camera;
                c[3] += 10;
                /* The camera does not go lower than this. */
                if (c[3] >= -0x1964) {
                    c[3] = -0x1964;
                }
                }
                break;
            case 2: /* falling */
                S16_AT(a, 0x58) += S16_AT(a, 0x42) >> 5;
                S16_AT(a, 0x44) -= 0x80;
                if (S16_AT(a, 0x44) < 0) {
                    S16_AT(a, 0x44) = 0;
                }
                f_AdvanceActorAlongVelocity(a, 1);
                f_ResolveActorAreaPlanePositionAndDirection(a);
                S16_AT(a, 0x4A) += 0x360;
                if (S16_AT(a, 0x4A) > 0x3800) {
                    S16_AT(a, 0x4A) = 0x3800;
                }
                S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
                if (S16_AT(a, 0x32) >= -0x16A7) {
                    a[0] = 2;
                    a[4] = 2;
                    a[5] = 3;
                    S16_AT(a, 0x44) = 0;
                }
                f_SetCameraFocusPosition(a + 0x2C);
                {
                s16 *c = (s16 *)g_Camera;
                if (c[3] < S16_AT(a, 0x32)) {
                    c[3] += S16_AT(a, 0x4A) >> 10;
                    if (c[3] >= -0x1964) {
                        c[3] = -0x1964;
                    }
                }
                }
                break;
            }
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x5E] = 0;
        a[0x29] = 0;
        a[0x5F] = 0;
        break;
    case 2: /* out of sight: wait a second, and give the controls back */
        {
        s16 *c = (s16 *)g_Camera;
        if (c[3] < S16_AT(a, 0x32)) {
            c[3] += S16_AT(a, 0x4A) >> 9;
            if (c[3] >= -0x1964) {
                c[3] = -0x1964;
            }
        }
        }
        switch (a[5]) {
        case 0:
            f_SetCameraFocusPosition(a + 0x2C);
            a[5]++;
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 1:
            S16_AT(a, 0x58) += S16_AT(a, 0x42) >> 5;
            S16_AT(a, 0x4A) += 0x360;
            if (S16_AT(a, 0x4A) > 0x3800) {
                S16_AT(a, 0x4A) = 0x3800;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (S16_AT(a, 0x32) >= -0x16A7) {
                S16_AT(a, 0x40) = 0x3C;
                a[5]++;
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            if (--S16_AT(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 3: /* It will not be there again. */
            {
                u8 *p = (u8 *)&g_SceneState;
                u8 *q = (u8 *)&g_GameState;
                p[0x39] = 0;
                p[1] = 0;
                g_ScriptedInteractionMode_u8 = 0;
                q[0x19C] |= 0x80;
            }
            f_RestorePreviousCameraMode();
            a[4] = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V251;
/* Runs the Holy Tree transformation effects and model growth, sets summit progress bit 0x20, updates event
 * 0x6F, and restores normal control after presentation.\n\nEvent ownership atlas: completes 0x6F Holy Tree. */
s32 f_UpdateHolyTreeGrowthSequence(u8 *a) {
    V251 v;
    switch (a[7]) {
    case 0:
        if (a[0xBF] == 0) break;
        a[7] = 1;
        S16_AT(a, 0x40) = 0x1E;
        v.a = S16_AT(a, 0x2E);
        v.b = U16_AT(a, 0x32) - 0xC8;
        v.c = S16_AT(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0x50D, &v, -0x32);
        f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x30);
        f_SetActorPartModel(PTR_AT(a, 0xC4), 0xC, 0x31);
        S16_AT(PTR_AT(a, 0xC0), 0x3A) = 0x80;
        {
        u8 *g = (u8 *)&g_GameState;
        g[0x144] |= 0x20;
        }
        S16_AT(a, 0x42) = 0;
        a[0xBF] = 0;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x40;
            a[7]++;
            f_SpawnTransientEffectAtFixedPosition(0x50E, a + 0x2C, -0x32);
        }
        goto snd;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            f_UpdateEvent(0x6F);
            a[7]++;
        } else {
            S16_AT(PTR_AT(a, 0xC0), 0x3A) += 0x100;
        }
    snd:
        if ((U16_AT(a, 0x42) & 0xF) == 0) {
            f_PlaySoundEffect(0x38, 0, 0);
        }
        S16_AT(a, 0x42)++;
        break;
    case 3:
        if (f_IsEventPresentationComplete() != 0) {
            g_ScriptedInteractionMode_u8 = 0;
            S16_AT(a, 0x80) = 0x30;
            S16_AT(a, 0x82) = 0x30;
            a[0x29] = 0;
            a[2] = 1;
            S16_AT(a, 0x84) = 0xFC0;
            S16_AT(a, 0x86) = 0xFC0;
            return 1;
        }
        break;
    }
    S16_AT(PTR_AT(a, 0xC4), 2) = -(U16_AT(PTR_AT(a, 0xC0), 0x3A) * 0x1FC) >> 12;
    return 0;
}

extern u8 D_80141464[];
extern u8 g_EventHolyTree;
/* f_UpdateHolyTreeInteractionState1, inlined */
static inline s32 inl_80122F08(Actor *actor)
{
    s32 s = actor->subStep;

    switch (s) {
    case 0:
        if (!f_TestActorCylinderOverlapWithRadius(g_Tomba, actor, actor->radius * 2 + 8)) {
            return 0;
        }
        if (f_TryPrepareTombaForInteraction()) {
            actor->subStep++;
            f_BeginScriptedInteractionAudio(1, 1);
            return 0;
        }
        break;
    case 1:
        actor->subStep = 2;
        f_InitializeActorScript(actor, 0, D_80141464);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}
/* Handles the Holy Tree contact dialogue before event activation and dispatches the post-event growth
 * sequence. */
void f_UpdateHolyTreeInteractionSequence(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (g_EventHolyTree == 0) {
            actor->step = 1;
        } else {
            actor->step = 2;
        }
        break;
    case 1:
        if (inl_80122F08(actor)) {
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 2:
        if (f_UpdateHolyTreeGrowthSequence(actor)) {
            actor->step = 0;
            actor->subStep = 0;
            actor->subState++;
        }
        break;
    }
}

typedef struct {
    u16 a, b, c, d;
} T296c;
typedef struct {
    u8 pad[0xC0];
    u8 *p[4];
} A296c;
extern u8 g_GameState_u8Array_2[];
extern u16 D_1F8000E2;
extern T296c D_80141454[];
#define SL(a, i) (((A296c *)(a))->p[i])
/* The Holy Tree, which joins two sections of the area (subtype 0x62 above, 0x63 below). It grows once its
 * event is done; then Tomba climbs it from one section to the other without the player. */
void f_UpdateHolyTreeActor(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 i;
    u8 *g;

    switch (actor->state) {
    case 0:
        /* only the one of this section */
        if (actor->subtype == 0x62 && g_AreaSection != 7) {
            actor->state = 3;
            break;
        }
        if (actor->subtype == 0x63 && g_AreaSection == 7) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 2;
        if (g_FreeModelPartCount < 2) {
            actor->state = 3;
            break;
        }
        actor->flags = 1;
        actor->scaleX = 0x1000;
        actor->scaleY = 0x1000;
        actor->scaleZ = 0x1000;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->state++;
        actor->partCount = actor->partFrame;
        for (i = 0; i < actor->partFrame; i++) {
            u8 *q = f_AllocateActorModelPart();
            SL((u8 *)actor, i) = q;
            S16_AT(q, 6) = D_80141454[i].a;
            S16_AT(SL((u8 *)actor, i), 0) = D_80141454[i].b;
            S16_AT(SL((u8 *)actor, i), 2) = D_80141454[i].c;
            S16_AT(SL((u8 *)actor, i), 4) = D_80141454[i].d;
            S16_AT(SL((u8 *)actor, i), 8) = 0;
            S16_AT(SL((u8 *)actor, i), 0xA) = 0;
            S16_AT(SL((u8 *)actor, i), 0xC) = 0;
            S16_AT(SL((u8 *)actor, i), 0x38) = 0x1000;
            S16_AT(SL((u8 *)actor, i), 0x3A) = 0x1000;
            S16_AT(SL((u8 *)actor, i), 0x3C) = 0x1000;
        }
        g = g_GameState_u8Array_2;
        /* The event is not done: the small model. */
        if (!(g[0x144] & 0x20)) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x2E);
            S32_AT(actor->parts[1], 0x40) = 0;
            actor->radius = 0x50;
            actor->width = 0x50;
            actor->heightOffset = 0xC8;
            actor->height = 0xC8;
        } else {
            /* grown */
            f_SetActorPartModel(actor->parts[0], 0xC, 0x30);
            f_SetActorPartModel(actor->parts[1], 0xC, 0x31);
            S16_AT(actor->parts[0], 0x3A) = 0x7FFF;
            actor->radius = 0x30;
            actor->width = 0x30;
            actor->heightOffset = 0xFC0;
            actor->height = 0xFC0;
            actor->subState = 1;
            actor->variant = 1;
            f_UpdateActorScaledModelTransforms(actor);
            /* Coming from the other section, he is already holding it. */
            if (actor->subtype == 0x62) {
                tomba->supportTarget = actor;
                {
                    u8 *q = actor->parts[0];
                    s32 f = tomba->facing;
                    tomba->subState = 4;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->unk15C = 0;
                    tomba->supportKind = 1;
                    AS_PTR(tomba->linked) = q;
                    tomba->directionInput = f | 2;
                }
                tomba->supportDistance = AS_U16(actor->radius) + AS_U16(tomba->radius) - 0xC;
                tomba->supportOffsetY = AS_U16(tomba->y) - U16_AT(actor->parts[0], 0x30);
                actor->onGround = 1;
                actor->subState = 4;
            } else if (actor->subtype == 0x63 && g[1] == 8) {
                tomba->supportTarget = actor;
                {
                    u8 *q = actor->parts[0];
                    s32 f = tomba->facing;
                    tomba->subState = 4;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->unk15C = 0;
                    tomba->supportKind = 1;
                    AS_PTR(tomba->linked) = q;
                    tomba->directionInput = f | 2;
                }
                tomba->supportDistance = AS_U16(actor->radius) + AS_U16(tomba->radius) - 0xC;
                tomba->supportOffsetY = AS_U16(tomba->y) - U16_AT(actor->parts[0], 0x30);
                actor->onGround = 1;
                actor->subState = 5;
                actor->step = 0;
            }
        }
        actor->unkBF = 0;
        actor->contactSide = 0;
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(D_1F8000E2 - AS_U16(actor->y)));
        /* subState: 0 not grown, 1 grown, 2 he goes up to the other section, 4 / 5 he arrives */
        switch (actor->subState) {
        case 0:
            f_UpdateHolyTreeInteractionSequence(actor);
            goto skip;
        case 1:
            /* He touches it: the controls are pressed for him. */
            if (actor->subtype == 0x63 && actor->onGround != 0) {
                actor->subState++;
            }
            break;
        case 2: {
            u8 *w;
            g_ScriptedButtonsHeld = 0x10;
            w = g_SceneState_u8Array;
            /* at the top: change section */
            if (w[0x31] == 0 && tomba->y < -0x2BC0) {
                w[7] = 2;
                w[0x31] = 3;
                S16_AT(w, 0x32) = 0x407;
                f_SetDoubleBufferedClearColor(0, 0, 0);
            }
            goto skip;
        }
        case 4:
            g_ScriptedButtonsHeld = 0x10;
            /* the player has the controls back */
            if (tomba->y < -0x25E4) {
                g_ScriptedInteractionMode_u8 = 0;
                actor->subState = 3;
            }
            break;
        case 5:
            switch (actor->step) {
            case 0:
                g_ScriptedButtonsHeld = 0x40;
                if (tomba->subState != 4) {
                    actor->timer = 5;
                    actor->step++;
                }
                break;
            case 1:
                {
                    s16 t = actor->timer;
                    g_ScriptedButtonsHeld = 0x20;
                    t--;
                    actor->timer = t;
                    if (t != 0) {
                        break;
                    }
                }
                {
                    g_ScriptedInteractionMode_u8 = 0;
                    actor->subState = 1;
                    actor->step = 0;
                }
                break;
            }
            break;
        default:
            goto skip;
        }
        S16_AT(actor->parts[1], 2) = -(U16_AT(actor->parts[0], 0x3A) * 0x1FC) >> 12;
    skip: /* part 1 follows the size of part 0 */
        if (actor->active != 0) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        actor->contactSide = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_UpdateHolyTreeInteractionState1(Actor *actor)
{
    s32 s = actor->subStep;

    switch (s) {
    case 0:
        if (!f_TestActorCylinderOverlapWithRadius(g_Tomba, actor, actor->radius * 2 + 8)) {
            return 0;
        }
        if (f_TryPrepareTombaForInteraction()) {
            actor->subStep++;
            f_BeginScriptedInteractionAudio(1, 1);
            return 0;
        }
        break;
    case 1:
        actor->subStep = 2;
        f_InitializeActorScript(actor, 0, D_80141464);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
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
    y = g_GroundPitch;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    S16_AT(a->parts[0], 0xA) = S16_AT(a->b, 0x7C);
    return 0;
}

void f_InitializeEvilPigDoorState(Actor *actor, s32 b) {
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

extern u8 D_800E806E;
extern u16 D_1F8000D6;
/* Runs the Evil Pig door opening transition: locks scene control, faces the door toward Tomba, rotates its two
 * leaves apart, waits, sets the persistent opened bit, and restores scene control. */
void f_OpenEvilPigDoor(u8 *a) {
    Tomba *tomba;

    switch (a[5]) {
    case 0:
        g_ScriptedInteractionMode_u8 = 2;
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
            g_ScriptedInteractionMode_u8 = 0;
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

extern u16 g_CameraState_u16Array[];
/* Runs the Evil Pig door destruction cutscene. It sets the persistent destroyed bit, locks camera/player state,
 * shakes and bursts all three model parts into effects, then removes the door and restores scene control. */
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
            g_ScriptedInteractionMode_u8 = 2;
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
            g_ScriptedInteractionMode_u8 = 0;
            f_RestorePreviousCameraMode();
        }
        a[1] = 0;
        break;
    }
}

extern ClutCycle D_80141584[];
extern s8 D_801442D0[];
/* Initializes or advances the compact animated-texture stream used by the Evil Pig door scene and uploads its
 * selected frame. */
void f_UpdateEvilPigDoorAnimatedTexture(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_801442D0[i] = 0;
        }
        return;
    }
    e = D_80141584;
    for (i = 0; i < 1; i++, e++) {
        if (--D_801442D0[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801442D0[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

extern u8 g_Tomba_u8;
extern u8 D_80141590[];
extern u8 D_801415B0[];
/* Full Evil Pig Door lifecycle callback. It initializes the door from persistent travel state, updates its
 * animated texture, and routes open, enter, and destruction behavior. */
void f_HandleEvilPigDoorActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            f_UpdateEvilPigDoorAnimatedTexture(0);
            actor->unkBF = 0xD0;
            actor->unk7E = 0x1A;
            actor->unk7C = 0x400;
            S16_AT(actor, 0x7A) = 4;
            S16_AT(actor, 0x78) = 0x29;
            actor->subState++;
        case 1:
            f_InitializeEvilPigDoorState(actor, D_80141590);
            break;
        case 2:
            if (f_ApproximateVectorLength3D(g_TombaX - actor->x, g_TombaY_s16 - actor->y, g_TombaZ - actor->z) <= 1000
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
            f_DestroyEvilPigDoor(actor, D_801415B0);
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

extern u8 D_80141724[];
extern u8 D_8001B4DC[];
extern u8 D_8014179C[];
extern u8 D_8014182C[];
void f_UpdateTinyMouseActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80141724) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0xA0);
        f_StartActorSkeletalAnimation(actor, D_8001B4DC, 0);
        actor->scaleX = 0x800;
        actor->scaleY = 0x800;
        actor->scaleZ = 0x800;
        actor->rotY = 0xC00;
        actor->flags = 9;
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->heightOffset = 0x50;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->height = 0x90;
        actor->hitAngle = 0;
        actor->state++;
        f_SetActorPartModel(actor->parts[11], 0xF, 0xF);
        f_SetActorPartModel(actor->parts[12], 0xF, 0x10);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->step) {
        case 0:
            if (actor->hitAngle == 3) {
                actor->step = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            st = (u8 *)&g_GameState;
            if (st[0x1DE] == 2 && st[0x1D8] == 0) {
                f_InitializeActorScript(actor, D_8001B4DC, D_8014179C);
                st[0x1DE] = 3;
                actor->step += 2;
            } else {
                f_InitializeActorScript(actor, D_8001B4DC, D_8014182C);
                actor->step++;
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
        case 3:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->state = 3;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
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

extern s8 g_InteriorTransition;
s32 f_SetTombaRoomStage7ScriptStep(void) {
    g_InteriorTransition = 7;
    return 1;
}

extern u8 D_80143DC0[];
extern u8 D_80144F14[];
void f_InitializeKomaPigRanchActor(Actor *actor) {
    u8 *p = (u8 *)&actor->unk60;
    u8 *t = g_FileTable;
    u16 v, w;
    u8 k;
    s32 r;
    s32 one;
    if (f_InitializeMultiPartActorModel(actor, 0x10, S32_AT(t, 0x90), D_80143DC0) != 0) {
        return;
    }
    AS_S32(actor->resource) = S32_AT(t, 0x94);
    if (f_ResolveActorAreaPlanePosition(actor) == 0) {
        actor->state = 3;
        return;
    }
    f_ApplyTerrainProfileOrientationToActor(actor);
    v = g_GroundYaw_u16;
    w = g_GroundPitch_u16;
    one = 1;
    actor->rotX = 0;
    actor->rotY = v;
    actor->rotZ = w;
    actor->unk60 = v;
    p[4] = 0;
    S16_AT(p, 2) = 0;
    actor->flags = one;
    actor->contactSide = 0;
    __asm__ volatile("");
    actor->tintCode &= 0xBF;
    __asm__ volatile("");
    k = actor->subtype;
    if (k == 0x80) {
        if (actor->animation != 0) {
            U16_AT(p, 2) &= ~1;
        } else {
            U16_AT(p, 2) |= 1;
        }
        p[0x10] = 0x46;
        actor->flags |= 8;
        f_SetActorRenderTint(actor, 0x20, 0x30, 0xFF);
        r = 0x501;
    } else {
        if ((u8)(k + 0x7F) < 2) {
            if (k == 0x81) {
                actor->flags = 3;
            } else {
                actor->flags = one;
            }
            if (actor->animation != 0) {
                U16_AT(p, 2) |= 1;
            } else {
                U16_AT(p, 2) &= ~1;
            }
            r = 0x10002;
        } else {
            f_InitializeRanchPigFacingFlag(actor);
            r = 1;
        }
        p[0x10] = 0;
    }
    S32_AT(actor, 0x4) = r;
    __asm__ volatile("");
    p[6] = actor->subtype;
    actor->animation = 0;
    f_StartActorSkeletalAnimation(actor, D_80144F14, 0);
    actor->scaleZ = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleX = 0x1000;
    actor->radius = 0x38;
    actor->width = 0x70;
    actor->heightOffset = 0x8C;
    actor->unk4E = 0;
    actor->unk50 = 0;
    actor->height = 0xF0;
    S16_AT(p, 0x1C) = 0;
    S16_AT(p, 0x1E) = 0;
    S32_AT(p, 0xC) = S32_AT(actor->parts[15], 0x40);
    if (g_PurifiedAreas & 0x10) {
        S32_AT(actor->parts[15], 0x40) = 0;
    }
}

extern u8 g_UsingItem;
void f_UpdateKomaPigRanchActor(Actor *actor) {
    u8 *p = (u8 *)&actor->unk60;
    switch (actor->state) {
    case 0:
        f_InitializeKomaPigRanchActor(actor);
        break;
    case 1:
        if (S8_AT(p, 0x10) > 0) {
            if (--S8_AT(p, 0x10) == 0) {
                actor->flags &= 0xF7;
                actor->renderMode &= 0xFD;
            } else if (S8_AT(p, 0x10) < 0x1E) {
                if (p[0x10] & 1) {
                    f_SetActorRenderTint(actor, 0x80, 0x80, 0xFF);
                } else {
                    f_SetActorRenderTint(actor, 0x20, 0x30, 0x80);
                }
            }
            actor->hitAngle = 0;
        } else if (actor->hitAngle != 0) {
            actor->hitAngle--;
            if (g_FrameCounter_u16 & 1) {
                actor->rotY += 0x80;
            } else {
                actor->rotY -= 0x80;
            }
            if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(actor);
            }
            break;
        }
        if (g_ScriptedInteractionMode_u8 != 0 || g_UsingItem != 0) {
            if (f_ReturnOneForRanchPig(actor) != 0) {
                if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) != 0) {
                    f_UpdateActorScaledOffsetModelTransforms(actor);
                }
            }
        } else {
            if (f_ReturnOneForRanchPig(actor) != 0) {
                if (actor->subtype == 0x80) {
                    f_UpdateRanchPigDefeatStates(actor);
                } else {
                    f_UpdateRanchPigMainStates(actor);
                }
                if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) != 0) {
                    if (p[7] == 2) {
                        f_PlaySoundEffect(0x8D, 0, 0);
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
            p[7] = 0;
        }
        if (f_IsRanchPigPastArenaEdge(actor) != 0) {
            S32_AT(actor, 0x4) = 0x202;
        }
        f_KeepRanchPigInsideSection(actor);
        break;
    case 2:
        f_UpdateRanchPigKnockdown(actor);
        f_AdvanceActorSkeletalAnimation(actor);
        f_KeepRanchPigInsideSection(actor);
        break;
    case 3:
        actor->flags = 2;
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
        } else {
            f_DestroyActor(actor);
        }
        break;
    }
}

typedef struct { u8 b0 : 6; u8 b6 : 1; u8 b7 : 1; } Bits1B;
typedef struct { u8 b0 : 1; u8 b1 : 1; u8 b2 : 6; } BitsD;
s32 f_UpdateRanchPigRolledAway(u8 *a);
s32 f_UpdateRanchPigDazed(Actor *a);
s32 f_IsRanchPigPastArenaEdge(Actor *a);
void f_SetRanchPigKnockdownAnimation(Actor *a);
s32 f_SpawnPigBallPickup(Actor *a);
void f_MoveRanchPigByFacing(Actor *a);
/* What happens to a pig after Tomba touches it (subState): 0 / 4 / 6 hit, 5 hit and tinted red, 1 grabbed,
 * 11 becomes an ice candy, 10 a ball, 2 / 7 / 8 thrown away for good. */
void f_UpdateRanchPigKnockdown(Actor *actor)
{
    u16 *m = (u16 *)((u8 *)&actor->unk60);

    switch (actor->subState) {
    case 5: /* tinted red */
        if ((S32_AT(actor, 0x4) & 0xFFFF00) == 0x500) {
            f_SetActorRenderTint(actor, 0xFF, 0x30, 0x30);
        }
    case 0:
    case 4:
    case 6:
        /* hit: jump back, and rest */
        switch (actor->step) {
        case 0:
            /* which side the blow came from */
            if ((u32)(((((actor->hitAngle << 4) - 0x800) & 0xFFF) - m[0] + 0x400) & 0xFFF) >= 0x801) {
                m[1] &= 0xFFFE;
            } else {
                m[1] |= 1;
            }
            f_PlaySoundEffect(0x8B, 0, 0);
            actor->subStep = 0;
            actor->step++;
        case 1:
            if ((s16)f_UpdateRanchPigRolledAway(actor) != 0) {
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 2:
            if ((s16)f_UpdateRanchPigDazed(actor) != 0) {
                actor->flags = 1;
                do { actor->tintCode &= 0xBF; } while (0);
                actor->hitAngle = 0;
                S32_AT(actor, 0x4) = 1;
                actor->renderMode &= 0xFD;
            }
            break;
        }
        if (f_IsRanchPigPastArenaEdge(actor) != 0) {
            S32_AT(actor, 0x4) = 0x202;
        }
        break;
    case 1: /* grabbed */
        if (actor->step == 0) {
            f_AddEvilPigRobePower(8);
            f_SetRanchPigKnockdownAnimation(actor);
            f_PlaySoundEffect(0x8B, 4, 0);
            actor->heightOffset = 0x32;
            actor->height = 0x5A;
            do { actor->tintCode &= 0xBF; } while (0);
            actor->step = 1;
        }
        break;
    case 11: /* It becomes an ice candy. */
        if (f_SpawnIceCandyPickup(actor, AS_S32(actor->parts[0]), 1) != 0) {
            actor->state = 3;
            return;
        }
        actor->subState = 2;
        goto c2;
    case 10: /* It becomes a ball. */
        if ((s16)f_SpawnPigBallPickup(actor) != 0) {
            actor->state = 3;
            return;
        }
        actor->subState = 2;
    case 2:
    case 7:
    case 8:
    c2:
        /* thrown: it flies until it touches something */
        switch (actor->step) {
        case 0:
            f_SetRanchPigKnockdownAnimation(actor);
            f_PlaySoundEffect(0x8B, 0, 0);
            if (f_TestWrappedAngleSide(actor->hitAngle << 4, (s16)m[0], 0) != 0) {
                m[1] &= 0xFFFE;
            } else {
                m[1] |= 1;
            }
            actor->unk4E = -0x2000;
            actor->unk50 = -0x28;
            actor->onGround = 0;
            actor->step = 1;
            break;
        case 1:
            f_MoveRanchPigByFacing(actor);
            actor->y += actor->unk50;
            actor->rotZ += 0xCC;
            if (actor->onGround != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x32, 0x64) != 0) {
                f_SpawnActorImpactEffectPair(POS(actor));
                actor->state = 3;
                return;
            }
            actor->unk50 += 4;
            if (actor->unk50 > 0x3C) {
                actor->unk50 = 0x3C;
            }
            break;
        default:
            actor->state = 3;
            return;
        }
        break;
    }
    /* On top of something it is drawn in front. */
    if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
        if (actor->onGround != 0) {
            actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        } else {
            actor->renderKind &= 0x3F;
        }
    }
    actor->onGround = 0;
}

extern u16 g_GroundFlags_u16;
/* Moves a walking actor against walls and ground: notes the side of a wall and follows the slope. */
s32 f_ResolveWalkingActorTerrain(Actor *actor) {
    u8 *q;
    s16 res;
    s32 r;

    res = 0;
    q = (u8 *)&actor->unk60;
    if (f_ResolveActorAreaPlanePosition(actor) == 0) {
        return 0;
    }
    if ((r = f_ResolveActorRadialTerrainContact(actor, 0x50, -0x1E, actor->rotY)) == 1) {
        res = 2;
        if (U16_AT(q, 2) & r) {
            actor->contactSide = 2;
        } else {
            actor->contactSide = 3;
        }
    }
    if (actor->onGround != 0) {
        f_ApplyAreaPlaneDirectionToActor(actor);
        U16_AT(q, 0) = g_GroundYaw_u16;
    } else {
        r = f_ProbeActorTerrainAlongFacing(actor, 0, 0x50);
        if (r & 1) {
            {
                u16 t1 = g_GroundFlags_u16;
                u16 t2 = g_GroundHeight;
                U16_AT(q, 8) = t1;
                U16_AT(q, 0xA) = t2;
            }
            actor->onGround = 1;
            f_ApplyTerrainProfileOrientationToActor(actor);
            res |= 1;
            U16_AT(q, 0) = g_GroundYaw_u16;
            if (U16_AT(q, 2) & 1) {
                actor->rotZ = (0x1000 - g_GroundPitch_u16) & 0xFFF;
            } else {
                actor->rotZ = g_GroundPitch_u16;
            }
        } else if (r != 0) {
            {
                u16 t1 = g_GroundFlags_u16;
                u16 t2 = g_GroundHeight;
                U16_AT(q, 8) = t1;
                U16_AT(q, 0xA) = t2;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
            U16_AT(q, 0) = g_GroundYaw_u16;
        }
        if (*(s16 *)&g_GroundFlags_u16 & 0x8000) {
            S32_AT(actor, 0x4) = 0x202;
        }
    }
    if (U16_AT(q, 2) & 1) {
        actor->rotY = (g_GroundYaw_u16 - 0x800) & 0xFFF;
    } else {
        actor->rotY = g_GroundYaw_u16;
    }
    return res;
}

extern s16 g_Tomba_appearanceFlags;
extern u8 D_80141864[];
extern u8 D_80141874[];
extern u8 D_80141884[];
extern u8 D_80141894[];
extern u8 D_801418A4[];
extern u8 D_801418B4[];
extern u8 D_801418C4[];
static inline s16 inl_bandA(Actor *actor) {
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
static inline s16 inl_bandB(Actor *actor) {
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
s32 f_PickRanchPigNextAction(Actor *actor) {
    u8 r = 0;
    s32 k = (rand() >> 8) & 0xF;
    Tomba *tomba = g_Tomba;

    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        return 0;
    }
    if (*(s32 *)(actor->parts[15] + 0x40) == 0) {
        if (!(g_PurifiedAreas & 0x10)) {
            r = D_80141894[k];
            goto end;
        }
        goto bandA;
    }
    if (g_PurifiedAreas & 0x10) {
    bandA:
        switch (inl_bandA(actor)) {
        case 0:
            r = D_801418A4[k];
            break;
        case 1:
            r = D_801418B4[k];
            break;
        case 2:
            r = D_801418C4[k];
            break;
        }
    } else {
        switch (inl_bandB(actor)) {
        case 0:
            r = D_80141864[k];
            break;
        case 1:
            r = D_80141874[k];
            break;
        case 2:
            r = D_80141884[k];
            break;
        }
    }
end:
    return r;
}

static inline s16 inl_4e18(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    s8 r;
    s16 res;

    r = (u32)((AS_U16(actor->unk60) - f_CalculateYawFromPositionToPoint(POS(actor), (s16)g_TombaX_u16, (s16)g_TombaZ_u16) + 0x400) & 0xFFF) > 0x800;
    res = 0;
    if (*(u16 *)(q + 2) & 1) {
        if (!r) goto one;
    } else {
        if (r) {
        one:
            res = 1;
        }
    }
    return res;
}
s32 f_PickRanchPigAttackStep(Actor *actor) {
    s16 t;
    f_ResolveWalkingActorTerrain(actor);
    if (g_Tomba_appearanceFlags & 0x8200) {
        t = 0;
    } else {
        t = inl_4e18(actor);
    }
    if (t != 0) {
        actor->step++;
    } else {
        actor->step += 2;
    }
    actor->subStep = 0;
    return t;
}

/* A jump backwards after being hit (2 = it has finished): the animation, up, down, a short slide. */
s32 f_UpdateRanchPigRolledAway(u8 *a)
{
    s16 v[6];
    s32 r = 0;
    s16 *p = (s16 *)(a + 0x60);
    s32 k;
    s32 ang;
    s32 sp;
    s32 n;

    switch (a[7]) {
    case 0:
        if (a[0x46] != 2) {
            a[0x46] = 2;
            f_StartActorSkeletalAnimationBlend(a, D_80144F14, 2, 8);
            S16_AT(a, 0x80) = 0x50;
            S16_AT(a, 0x82) = 0xA0;
            S16_AT(a, 0x84) = 0x8C;
            S16_AT(a, 0x86) = 0xF0;
            p[0xE] = 0;
            p[0xF] = 0;
            p[1] &= 0xFFF7;
        }
        ang = (U16_AT(a, 0x56) - U16_AT(a, 0x60)) & 0xFFF;
        /* away from the side it was hit from */
        if (p[1] & 1) {
            if ((u32)(ang - 0x401) < 0x7FF) {
                S16_AT(a, 0x4E) = 0x33D0;
            } else {
                p[1] ^= 1;
                S16_AT(a, 0x4E) = -0x33D0;
            }
        } else {
            if ((u32)(ang - 0x401) < 0x7FF) {
                p[1] ^= 1;
                S16_AT(a, 0x4E) = -0x33D0;
            } else {
                S16_AT(a, 0x4E) = 0x33D0;
            }
        }
        S16_AT(a, 0x50) = -0x2C;
        S16_AT(a, 0x40) = 0x16;
        S16_AT(a, 0x58) = 0;
        /* stars round its head */
        if (a[0] == 3) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC4), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_ResolveWalkingActorTerrain(a);
        a[7]++;
    case 1: /* up; +0x4E = the speed along the ground, which gets smaller */
        { if (U16_AT(a, 0x62) & 1) { 
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } else { 
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } }
        { S16_AT(a, 0x32) += S16_AT(a, 0x50); 
    if (S16_AT(a, 0x50) < 0x3C) { 
        S16_AT(a, 0x50) += 4; 
    } }
        if (S16_AT(a, 0x4E) < 0) {
            S16_AT(a, 0x4E) += 0x300;
            if (S16_AT(a, 0x4E) >= -0x1144) {
                S16_AT(a, 0x4E) = -0x1145;
            }
        } else {
            S16_AT(a, 0x4E) -= 0x300;
            if (S16_AT(a, 0x4E) < 0x1145) {
                S16_AT(a, 0x4E) = 0x1145;
            }
        }
        /* It turns over in the air. */
        if (S16_AT(a, 0x40) > 0) {
            S16_AT(a, 0x40)--;
        }
        n = 0x400;
        S16_AT(a, 0x58) = -(rsin(n - S16_AT(a, 0x40) * 46) << 13) >> 12;
        f_ResolveWalkingActorTerrain(a);
        if (S16_AT(a, 0x50) >= 0) {
            a[7]++;
            S16_AT(a, 0x58) = (-(rsin(n - S16_AT(a, 0x40) * 46) << 13) + n) >> 12;
            k = 4;
            do {
                p = (s16 *)(a + 0x60);
            } while (0);
            if (a[0x46] != k) {
            a[0x46] = k;
            f_StartActorSkeletalAnimationBlend(a, D_80144F14, 4, 0xB);
            S16_AT(a, 0x80) = 0x50;
            S16_AT(a, 0x82) = 0xA0;
            S16_AT(a, 0x84) = 0x8C;
            S16_AT(a, 0x86) = 0xF0;
            p[0xE] = 0;
            p[0xF] = 0;
            p[1] &= 0xFFF7;
        }
        }
        break;
    case 2: /* down */
        { if (p[1] & 1) { 
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } else { 
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } }
        { S16_AT(a, 0x32) += S16_AT(a, 0x50); 
    if (S16_AT(a, 0x50) < 0x3C) { 
        S16_AT(a, 0x50) += 4; 
    } }
        if (S16_AT(a, 0x40) > 0) {
            S16_AT(a, 0x40)--;
        }
        S16_AT(a, 0x58) = (-(rsin(0x400 - S16_AT(a, 0x40) * 46) << 13) + 0x400) >> 12;
        f_ResolveWalkingActorTerrain(a);
        /* on the ground, with a puff: snow until the area is purified */
        if (a[0x29] != 0) {
            S16_AT(a, 0x50) = 0;
            S16_AT(a, 0x42) = 7;
            a[7]++;
            S16_AT(a, 0x50) = -0xE;
            if (a[4] == 2 && (a[0] & 2)) {
                a[0] = 7;
            }
            { { s16 *pv = v; 
    v[1] = U16_AT(a, 0x2E); 
    v[3] = U16_AT(a, 0x32) + 0x50; 
    v[5] = U16_AT(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
        }
        break;
    case 3: /* the slide */
        { S16_AT(a, 0x32) += S16_AT(a, 0x50); 
    if (S16_AT(a, 0x50) < 0x3C) { 
        S16_AT(a, 0x50) += 4; 
    } }
        if (S16_AT(a, 0x4E) < -0xA0) {
            S16_AT(a, 0x4E) += 0x2580;
            if (S16_AT(a, 0x4E) >= -9) {
                S16_AT(a, 0x4E) = -0xA0;
            }
        } else if (S16_AT(a, 0x4E) > 0xA0) {
            S16_AT(a, 0x4E) -= 0x2580;
            if (S16_AT(a, 0x4E) < 10) {
                S16_AT(a, 0x4E) = 0xA0;
            }
        }
        { if (U16_AT(a, 0x62) & 1) { 
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } else { 
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } }
        f_ResolveWalkingActorTerrain(a);
        if (--S16_AT(a, 0x42) == -1 || a[0x29] != 0) {
            if (a[0x29] != 0) {
                { { s16 *pv = v; 
    v[1] = U16_AT(a, 0x2E); 
    v[3] = U16_AT(a, 0x32) + 0x50; 
    v[5] = U16_AT(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
            }
            r = 1;
        }
        break;
    }
    return r;
}

/* Jump back without turning in the air (compare f_UpdateRanchPigRolledAway): up, down, a short slide. 1 = done. */
s32 f_UpdateRanchPigSlideBack(u8 *a)
{
    s16 v[6];
    s32 r = 0;
    s16 *p;
    s32 k;

    switch (a[7]) {
    case 0: /* the animation */
        f_ResolveWalkingActorTerrain(a);
        k = 2;
        p = (s16 *)(a + 0x60);
        if (a[0x46] != k) {
            a[0x46] = k;
            f_StartActorSkeletalAnimationBlend(a, D_80144F14, 2, 8);
            S16_AT(a, 0x80) = 0x50;
            S16_AT(a, 0x82) = 0xA0;
            S16_AT(a, 0x84) = 0x8C;
            S16_AT(a, 0x86) = 0xF0;
            p[0xE] = 0;
            p[0xF] = 0;
            p[1] &= 0xFFF7;
        }
        S16_AT(a, 0x4E) = -0x33D0;
        S16_AT(a, 0x50) = -0x2C;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x40) = 0x16;
        a[7]++;
    case 1: /* up */
        { if (U16_AT(a, 0x62) & 1) { 
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } else { 
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } }
        { S16_AT(a, 0x32) += S16_AT(a, 0x50); 
    if (S16_AT(a, 0x50) < 0x3C) { 
        S16_AT(a, 0x50) += 4; 
    } }
        if (S16_AT(a, 0x4E) < 0) {
            S16_AT(a, 0x4E) += 0x300;
            if (S16_AT(a, 0x4E) >= -0x1144) {
                S16_AT(a, 0x4E) = -0x1145;
            }
        }
        if (S16_AT(a, 0x40) > 0) {
            S16_AT(a, 0x40)--;
        }
        rsin(0x400 - S16_AT(a, 0x40) * 46);
        S16_AT(a, 0x58) = 0;
        f_ResolveWalkingActorTerrain(a);
        if (S16_AT(a, 0x50) >= 0) {
            a[7]++;
            rsin(0x400 - S16_AT(a, 0x40) * 46);
            S16_AT(a, 0x58) = 0;
        }
        break;
    case 2: /* down */
        { if (U16_AT(a, 0x62) & 1) { 
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } else { 
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } }
        { S16_AT(a, 0x32) += S16_AT(a, 0x50); 
    if (S16_AT(a, 0x50) < 0x3C) { 
        S16_AT(a, 0x50) += 4; 
    } }
        if (S16_AT(a, 0x40) > 0) {
            S16_AT(a, 0x40)--;
        }
        rsin(0x400 - S16_AT(a, 0x40) * 46);
        S16_AT(a, 0x58) = 0;
        f_ResolveWalkingActorTerrain(a);
        /* on the ground, with a puff: snow until the area is purified */
        if (a[0x29] == 0) {
            break;
        }
        S16_AT(a, 0x42) = 0xE;
        S16_AT(a, 0x50) = 0;
        a[7]++;
        S16_AT(a, 0x50) = -0x1C;
        if (a[4] == 2 && (a[0] & 2)) {
            a[0] = 7;
        }
        { { s16 *pv = v; 
    v[1] = U16_AT(a, 0x2E); 
    v[3] = U16_AT(a, 0x32) + 0x50; 
    v[5] = U16_AT(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
    case 3: /* the slide */
        { S16_AT(a, 0x32) += S16_AT(a, 0x50); 
    if (S16_AT(a, 0x50) < 0x3C) { 
        S16_AT(a, 0x50) += 4; 
    } }
        if (S16_AT(a, 0x4E) < -0xA0) {
            S16_AT(a, 0x4E) += 0x2580;
            if (S16_AT(a, 0x4E) >= -9) {
                S16_AT(a, 0x4E) = -0xA0;
            }
        }
        { if (U16_AT(a, 0x62) & 1) { 
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } else { 
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E); 
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E); 
    } }
        f_ResolveWalkingActorTerrain(a);
        if (--S16_AT(a, 0x42) == -1 || a[0x29] != 0) {
            if (a[0x29] != 0) {
                { { s16 *pv = v; 
    v[1] = U16_AT(a, 0x2E); 
    v[3] = U16_AT(a, 0x32) + 0x50; 
    v[5] = U16_AT(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
            }
            r = 1;
            S16_AT(a, 0x4E) = 0;
        }
        break;
    }
    return r;
}

/* f_SetRanchPigAnimation, inlined */
static inline void inl_80127EF0(Actor *actor, s32 anim, s32 blend)
{
    u8 *m = (u8 *)&actor->unk60;

    if (actor->animation == anim) {
        return;
    }
    actor->animation = anim;
    if ((blend & 0xFF) == 0) {
        f_StartActorSkeletalAnimation(actor, D_80144F14, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(actor, D_80144F14, anim, (u8)blend);
    }
    if (anim == 0x13) {
        actor->radius = 0x5A;
        actor->width = 0xB4;
        actor->heightOffset = 0x8C;
        actor->height = 0xC8;
        *(s16 *)(m + 0x1C) = 0;
    } else {
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0x8C;
        actor->height = 0xF0;
        *(s16 *)(m + 0x1C) = 0;
    }
    *(s16 *)(m + 0x1E) = 0;
    if (anim == 9) {
        *(u16 *)(m + 2) |= 8;
    } else {
        *(u16 *)(m + 2) &= 0xFFF7;
    }
}
s32 f_UpdateRanchPigDazed(Actor *actor) {
    s32 r = 0;
    switch (actor->subStep) {
    case 0:
        inl_80127EF0(actor, 4, 3);
        actor->timer2 = 0x5A;
        actor->rotZ = 0;
        actor->subStep = 1;
    case 1:
        if ((actor->timer2)-- > 0) {
            break;
        }
        if (actor->state != 2) {
            r = 1;
            break;
        }
        if (rand() & 0x8000) {
            inl_80127EF0(actor, 0x11, 8);
        } else {
            inl_80127EF0(actor, 0x14, 8);
        }
        actor->timer2 = 0x5A;
        actor->subStep = 2;
    case 2:
        if ((actor->timer2)-- > 0) {
            break;
        }
        r = 1;
        break;
    }
    actor->y += 0x28;
    f_ResolveWalkingActorTerrain(actor);
    return r;
}

s16 f_HoldRanchPigAnimation(Actor *actor, s16 anim, u32 k)
{
    s16 r = 0;
    u32 k_p = k;

    if (actor->subStep == 0) {
        u32 bl = k_p >> 8;
        inl_80127EF0(actor, anim, bl);
        actor->subStep = k_p;
        actor->unk4E = 0;
    }
    if (actor->subStep < 2) {
        r = 1;
        actor->subStep = 0;
        actor->step++;
    } else {
        actor->subStep--;
    }
    actor->y += 0x28;
    f_ResolveWalkingActorTerrain(actor);
    return r;
}

extern u8 D_801418D4[];
static inline s32 side6718(Actor *actor)
{
    u8 *m;
    if (actor->contactSide != 0) {
        m = (u8 *)&actor->unk60;
        if (actor->contactSide == 3) {
            if (U16_AT(m, 2) & 1) {
                goto one;
            }
            goto zero;
        }
        if (U16_AT(m, 2) & 1) {
            goto zero;
        }
one:
        return 1;
    }
zero:
    return 0;
}
s32 f_UpdateRanchPigWalk(Actor *actor)
{
    s16 v[6];
    s32 r = 0;
    u8 *m = (u8 *)&actor->unk60;

    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
    case 1:
        S16_AT(actor, 0x40) = D_801418D4[rand() & 0xF];
        if (g_PurifiedAreas & 0x10) {
            inl_80127EF0(actor, 0x13, 8);
        } else {
            inl_80127EF0(actor, 0x1F, 8);
        }
        actor->velZ = 0;
        actor->velY = 0;
        actor->velX = 0;
        actor->subStep++;
    case 2:
        if (S16_AT(actor, 0x40)-- > 0) {
            if (side6718(actor)) {
                r = 3;
                break;
            }
            if (g_PurifiedAreas & 0x10) {
                actor->unk4E = U16_AT(AS_S32(actor->sequence), 4);
                if (actor->unk4E & 1) {
                    m[7] = 1;
                }
            } else {
                actor->unk4E = 0x800;
            }
            if (AS_U16(actor->unk62) & 1) {
                POS_X(actor) -= actor->velX * actor->unk4E;
                POS_Z(actor) -= actor->velZ * actor->unk4E;
            } else {
                POS_X(actor) += actor->velX * actor->unk4E;
                POS_Z(actor) += actor->velZ * actor->unk4E;
            }
        } else {
            if (inl_bandA(actor) > 0) {
                r = 4;
            } else {
                r = 1;
            }
        }
        break;
    }
    AS_U16(actor->y) += 0x28;
    if (f_ResolveWalkingActorTerrain(actor) & 2) {
        if (side6718(actor)) {
            r = 3;
        }
    }
    if (r != 0) {
        s16 *q = v;
        v[1] = AS_U16(actor->x);
        v[3] = AS_U16(actor->y) + 0x50;
        v[5] = AS_U16(actor->z);
        if (g_PurifiedAreas & 0x10) {
            f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
        }
    }
    return r;
}

extern u8 D_801418F4[];
s32 f_UpdateRanchPigTaunt(u8 *a) {
    s32 r = 0;
    u8 *q = a + 0x60;
    switch (a[7]) {
    case 1:
    case 2:
    case 3:
        break;
    case 0:
    default:
        a[7] = D_801418F4[rand() & 0xF];
        if (a[7] == 2) {
            q[0x11] = 0x1D;
        } else {
            q[0x11] = 0x1E;
        }
        *(s16 *)(a + 0x40) = 0x2D;
        inl_80127EF0(a, 0x1E, 8);
        *(s16 *)(a + 0x4E) = 0;
        break;
    }
    if (--*(s16 *)(a + 0x40) == -1) {
        if (a[7] == 1) {
            r = 1;
        } else {
            inl_80127EF0(a, q[0x11], 8);
            *(s16 *)(a + 0x40) = 0x2D;
            a[7] = 1;
        }
    }
    *(u16 *)(a + 0x32) += 0x28;
    f_ResolveWalkingActorTerrain(a);
    return r;
}

s32 f_UpdateRanchPigTurnAround(Actor *actor, s32 b, s32 c) {
    s16 v[6];
    s32 r = 0;
    u8 *p = (u8 *)&actor->unk60;
    switch (actor->subStep) {
    case 0:
        inl_80127EF0(actor, 8, 3);
        actor->unk4E = 0;
        actor->subStep++;
    case 1:
        if (U16_AT(actor->sequence, 4) == 0) {
            break;
        }
        U16_AT(p, 2) ^= 1;
        actor->rotY += 0x800;
        inl_80127EF0(actor, 0xD, 0);
        actor->subStep++;
        v[1] = actor->x;
        v[3] = actor->y + 0x50;
        v[5] = actor->z;
        { s16 *q = v;
        if (g_PurifiedAreas & 0x10) {
            f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
        } }
    default:
        if (actor->subStep >= 0x14) {
            if (b >= 0) {
                actor->subState = b;
            }
            if (c >= 0) {
                actor->step = c;
            }
            actor->subStep = 0;
            r = 1;
        } else {
            actor->subStep++;
        }
        break;
    }
    actor->y += 0x28;
    f_ResolveWalkingActorTerrain(actor);
    return r;
}

s16 f_WaitRanchPigUntilTombaNear(u8 *a, s32 lim, s32 spd) {
    s16 v[6];
    s16 r = 0;
    s32 d;
    d = f_ApproximateVectorLength2D(S16_AT(a, 0x2E) - g_TombaX, S16_AT(a, 0x36) - g_TombaZ);
    switch (a[7]) {
    case 0:
        S16_AT(a, 0x4E) = 0;
        if (d < lim) {
            r = 1;
            break;
        }
        inl_80127EF0(a, 7, 0);
        S16_AT(a, 0x42) = 0x3C;
        a[7]++;
    case 1:
        if (d < lim || --S16_AT(a, 0x42) <= 0) {
            r = 1;
        }
        if ((U16_AT(a, 0x42) & 7) == 0) {
            s16 *q = v;
            v[1] = U16_AT(a, 0x2E);
            v[3] = U16_AT(a, 0x32) + 0x50;
            v[5] = U16_AT(a, 0x36);
            if (g_PurifiedAreas & 0x10) {
                f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
            } else {
                f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
            }
        }
        U16_AT(a, 0x4E) += (spd - S16_AT(a, 0x4E)) >> 2;
        break;
    }
    if (side6718(a)) {
        r = -1;
    }
    U16_AT(a, 0x32) += 0x28;
    f_ResolveWalkingActorTerrain(a);
    if (U16_AT(a, 0x62) & 1) {
        S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x4E);
        S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x4E);
    } else {
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x4E);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x4E);
    }
    if (r == -1) {
        a[5] = 0xD;
        a[6] = 0;
    } else if (r != 0) {
        a[7] = 0;
        a[6]++;
    }
    return r;
}

/* A pig's jumping attack: crouch and run, stop, jump back over Tomba, land, slide. -1 = it hit something, 1
 * = done. */
s16 f_UpdateRanchPigJumpAttack(Actor *actor)
{
    s16 v[6];
    s16 r = 0;
    u8 *m = (u8 *)&actor->unk60;

    actor->y += actor->unk50;
    switch (actor->subStep) {
    case 0: /* running */
        inl_80127EF0(actor, 0x15, 5);
        actor->unk50 = 0x14;
        actor->unk4E = 0;
        actor->timer2 = 0x23;
        actor->subStep++;
    case 1:
        actor->unk4E += (0x500 - actor->unk4E) >> 6;
        f_ResolveWalkingActorTerrain(actor);
        /* a step finished: turn round */
        if (U16_AT(AS_S32(actor->sequence), 4) != 0) {
            U16_AT(m, 2) ^= 1;
            actor->unk4E = 0;
            actor->rotY += 0x800;
            actor->rotZ = -actor->rotZ;
            inl_80127EF0(actor, 0x16, 0);
            actor->timer2 = 0xE;
            actor->subStep++;
        }
        break;
    case 2: /* ready */
        f_ResolveWalkingActorTerrain(actor);
        if (actor->timer2-- <= 0) {
            inl_80127EF0(actor, 0x17, 3);
            actor->subStep++;
            actor->unk50 = -0x1F;
            actor->unk4E = -0x1B6C;
            actor->subStep++;
        }
        break;
    case 3: /* up */
        actor->unk50 += 4;
        if (actor->unk4E < 0) {
            actor->unk4E += 0x100;
            if (actor->unk4E >= -0x9FF) {
                actor->unk4E = -0xA00;
            }
        }
        if (side6718(actor)) {
            r = -1;
        }
        f_ResolveWalkingActorTerrain(actor);
        if (actor->unk50 >= 0) {
            actor->subStep++;
        }
        break;
    case 4: /* down */
        actor->unk50 += 4;
        if (actor->unk50 < 0x3C) {
            actor->unk50 += 4;
        }
        if (side6718(actor)) {
            r = -1;
        }
        f_ResolveWalkingActorTerrain(actor);
        /* on the ground, with a puff: snow until the area is purified */
        if (actor->onGround == 0) {
            break;
        }
        actor->unk4E = -0x1400;
        actor->unk50 = 0x14;
        actor->timer2 = 0x1E;
        inl_80127EF0(actor, 0x18, 4);
        {
            s16 *q = v;
            v[1] = actor->x;
            v[3] = actor->y + 0x50;
            v[5] = actor->z;
            if (g_PurifiedAreas & 0x10) {
                f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
            } else {
                f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
            }
        }
        actor->subStep++;
    case 5: /* the slide, with a puff every four frames */
        f_ResolveWalkingActorTerrain(actor);
        actor->unk4E += (-0x800 - actor->unk4E) >> 7;
        if ((actor->timer2 & 3) == 0) {
            s16 *q = v;
            v[1] = actor->x;
            v[3] = actor->y + 0x50;
            v[5] = actor->z;
            if (g_PurifiedAreas & 0x10) {
                f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
            } else {
                f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
            }
        }
        if (actor->timer2-- > 0) {
            break;
        }
        actor->timer2 = 0xA;
        actor->unk50 = 0x14;
        inl_80127EF0(actor, 0x19, 5);
        actor->subStep++;
    case 6: /* rest */
        actor->unk4E = -actor->unk4E >> 5;
        f_ResolveWalkingActorTerrain(actor);
        if (actor->timer2-- <= 0) {
            r = 1;
        }
        break;
    }
    /* the movement along the ground */
    if (actor->unk62 & 1) {
        POS_X(actor) -= actor->velX * actor->unk4E;
        POS_Z(actor) -= actor->velZ * actor->unk4E;
    } else {
        POS_X(actor) += actor->velX * actor->unk4E;
        POS_Z(actor) += actor->velZ * actor->unk4E;
    }
    /* It hit something: jump back (13). */
    if (r == -1) {
        actor->subState = 0xD;
        actor->step = 0;
    } else if (r != 0) {
        actor->subStep = 0;
        actor->step++;
    }
    return r;
}

s16 f_UpdateRanchPigJump(Actor *actor) {
    s16 r = 0;
    s32 t;
    if (actor->subStep == 0) {
        inl_80127EF0(actor, 0, 2);
        actor->unk4E = 0;
        actor->unk50 = -0x1E;
        actor->subStep++;
    }
    actor->y += actor->unk50;
    if (actor->unk62 & 1) {
        POS_X(actor) -= actor->velX * actor->unk4E;
        POS_Z(actor) -= actor->velZ * actor->unk4E;
    } else {
        POS_X(actor) += actor->velX * actor->unk4E;
        POS_Z(actor) += actor->velZ * actor->unk4E;
    }
    t = f_ResolveWalkingActorTerrain(actor);
    if (t & 2) {
        r = -1;
    } else if (t & 1) {
        r = 1;
    }
    actor->unk50 += 4;
    if (actor->unk50 >= 0x14) {
        actor->unk50 = 0x14;
    }
    actor->rotZ += 0x88;
    if (r == -1) {
        actor->subState = 0xD;
        actor->step = 0;
    } else if (r != 0) {
        actor->subStep = 0;
        actor->step++;
    }
    return r;
}

void f_UpdateRanchPigIceThrow(Actor *actor) {
    s16 v[3];
    s16 w[6];
    u8 *q = (u8 *)&actor->unk60;
    switch (actor->step) {
    case 0:
        if (*(s32 *)(actor->parts[15] + 0x40) != 0) {
            f_PickRanchPigAttackStep(actor);
            break;
        }
        S32_AT(actor, 0x4) = 0xE01;
        break;
    case 1:
        f_UpdateRanchPigTurnAround(actor, -1, 2);
        break;
    case 2:
        f_HoldRanchPigAnimation(actor, 3, 0x1E28);
        if (*(u16 *)(actor->sequence + 4) != 0) {
            if (*(u16 *)(q + 2) & 1) {
                v[0] = -actor->velX;
                v[2] = -actor->velZ;
            } else {
                v[0] = actor->velX;
                v[2] = actor->velZ;
            }
            v[1] = 0;
            w[1] = actor->x;
            w[3] = actor->y - 0x32;
            w[5] = actor->z;
            f_SpawnSnowFireflyAuxiliaryActor(0, actor, w, v);
            *(s32 *)(actor->parts[15] + 0x40) = 0;
            q[7] = 2;
            actor->step++;
        }
        break;
    case 3:
        f_HoldRanchPigAnimation(actor, 3, 0x1E28);
        break;
    case 4:
        if (f_HoldRanchPigAnimation(actor, 0xD, 0xF14) != 0) {
            S32_AT(actor, 0x4) = 0x101;
        }
        break;
    }
}

u8 *f_SpawnSnowFireflyAuxiliaryActor(s16 kind, Actor *parent, s32 *pos, s16 *vel);
void f_UpdateRanchPigIceBreath(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    u8 *p;
    u8 *e;
    s32 r;
    switch (actor->step) {
    case 0:
        p = actor->parts[15];
        S16_AT(actor, 0x6) = 1;
        actor->timer = 0x19;
        if (*(s32 *)(p + 0x40) != 0) {
            S32_AT(actor, 0x4) = 0x101;
            break;
        }
        *(s32 *)(p + 0x40) = 0;
    case 1:
        f_HoldRanchPigAnimation(actor, 0xA, 0x851);
        if ((actor->timer)-- > 0) {
            break;
        }
        actor->unk14 = f_SpawnSnowFireflyAuxiliaryActor(1, actor, POS(actor), 0);
        actor->timer = 0x5A;
        actor->step++;
        break;
    case 2:
        r = f_HoldRanchPigAnimation(actor, 0xA, 0x851);
        if ((actor->timer)-- <= 0 || (e = actor->unk14) == 0) {
            S16_AT(actor, 0x6) = 4;
            break;
        }
        if (r != 0) {
            e[4] = 3;
            *(s32 *)(actor->parts[15] + 0x40) = *(s32 *)(q + 0xC);
            actor->step++;
            actor->subStep = 0;
            inl_80127EF0(actor, 0xC, 0);
        }
        break;
    case 3:
        if (f_HoldRanchPigAnimation(actor, 0xC, 0x14) != 0) {
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 4:
        if (f_HoldRanchPigAnimation(actor, 0xD, 0x1E28) != 0) {
            S32_AT(actor, 0x4) = 0x101;
        }
        break;
    }
}

extern u8 D_80141904[];
void f_UpdateRanchPigDefeatStates(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    switch (actor->subState) {
    case 1:
    case 2:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    default:
        S32_AT(actor, 0x4) = 0x501;
    case 3:
    case 4:
    case 5:
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
            if (*(s32 *)(actor->parts[15] + 0x40) != 0) {
                if (actor->subState == 3) {
                    q[0x11] = 0x1A;
                } else if (actor->subState == 4) {
                    q[0x11] = 0x1B;
                } else {
                    q[0x11] = 0x1C;
                }
            } else {
                q[0x11] = 0x1C;
            }
        case 1:
            if (f_HoldRanchPigAnimation(actor, q[0x11], 0x85A) != 0) {
                if (rand() & 1) {
                    S32_AT(actor, 0x4) = 1;
                    actor->subState = D_80141904[rand() & 7];
                } else if (*(s32 *)(actor->parts[15] + 0x40) != 0) {
                    S32_AT(actor, 0x4) = 0x601;
                } else {
                    S32_AT(actor, 0x4) = 0xE01;
                }
            }
            break;
        }
        break;
    case 14:
        f_UpdateRanchPigIceBreath(actor);
        break;
    case 6:
        f_UpdateRanchPigIceThrow(actor);
        break;
    }
}

s32 f_SpawnBallActor(Actor *a);
/* Normal states of the pigs of the ranch (s3_4 = 0x101 writes state 1, subState 1): 1 walk, 12 / 13 jump
 * back, 10 and 11 other walks, 9 stand, 3 to 5 gestures, 7 and 8 longer attacks, 6 and 14 special ones, 2
 * goes away. */
void f_UpdateRanchPigMainStates(Actor *actor)
{
    u8 *m = (u8 *)&actor->unk60;
    s16 r;
    s32 k;

    switch (actor->subState) {
    case 0:
        S32_AT(actor, 0x4) = 0x101;
    case 1: /* walk; what it finds decides the next state */
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            switch ((s16)f_UpdateRanchPigWalk(actor)) {
            case 1:
                if ((s8)--m[4] > 0) {
                    S32_AT(actor, 0x4) = 0xA01;
                } else {
                    S32_AT(actor, 0x4) = 0x901;
                    m[4] = (rand() >> 8) & 3;
                }
                break;
            case 2:
            case 3:
                S32_AT(actor, 0x4) = 0xB01;
                break;
            case 4: /* Tomba is near: choose an attack by the distance */
                r = ((s32 (*)())f_PickRanchPigNextAction)(actor, inl_bandA(actor));
                if (r != 0) {
                    S32_AT(actor, 0x4) = (r << 8) | 1;
                } else {
                    S32_AT(actor, 0x4) = 0x901;
                }
                break;
            }
            break;
        }
        break;
    case 12: /* jump back, then rest */
    case 13:
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if (actor->subState == 0xC) {
                k = (s16)f_UpdateRanchPigRolledAway(actor);
            } else {
                k = (s16)f_UpdateRanchPigSlideBack(actor);
            }
            if (k == 0) {
                break;
            }
            S16_AT(actor, 0x6) = 2;
        case 2:
            if ((s16)f_UpdateRanchPigDazed(actor) != 0) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 10:
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_UpdateRanchPigTaunt(actor) != 0) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 11:
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_UpdateRanchPigTaunt(actor) != 0) {
                S16_AT(actor, 0x6) = 2;
            }
            break;
        case 2:
            f_UpdateRanchPigTurnAround(actor, 1, 0);
            break;
        }
        break;
    case 9:
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
        case 1:
            if ((s16)f_HoldRanchPigAnimation(actor, 0xE, 0x82D) != 0) {
                if (rand() & 0x8000) {
                    S32_AT(actor, 0x4) = 0x101;
                }
            }
            break;
        case 2:
            f_UpdateRanchPigTurnAround(actor, 1, 0);
            break;
        }
        break;
    case 3: /* a gesture; which one depends on what it holds in part 15 */
    case 4:
    case 5:
        switch (actor->step) {
        case 0:
            S16_AT(actor, 0x6) = 1;
            if (S32_AT(AS_S32(actor->parts[15]), 0x40) != 0) {
                if (actor->subState == 3) {
                    m[0x11] = 0x1A;
                } else if (actor->subState == 4) {
                    m[0x11] = 0x1B;
                } else {
                    m[0x11] = 0x1C;
                }
            } else {
                m[0x11] = 0x1C;
            }
        case 1:
            if ((s16)f_HoldRanchPigAnimation(actor, m[0x11], 0x832) != 0) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 14:
        f_UpdateRanchPigIceBreath(actor);
        break;
    case 7: /* turn, run, jump on him, rest */
        switch (actor->step) {
        case 0:
            f_PickRanchPigAttackStep(actor);
            break;
        case 1:
            f_UpdateRanchPigTurnAround(actor, -1, 2);
            break;
        case 2:
            f_WaitRanchPigUntilTombaNear(actor, 0x300, 0x1E00);
            break;
        case 3:
            f_UpdateRanchPigJumpAttack(actor);
            break;
        case 4:
            if ((s16)f_HoldRanchPigAnimation(actor, 0xF, 0x83C) != 0) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 8: /* throw what it holds */
        switch (actor->step) {
        case 0:
            if (S32_AT(AS_S32(actor->parts[15]), 0x40) == 0) {
                S32_AT(actor, 0x4) = 0x101;
            } else {
                f_PickRanchPigAttackStep(actor);
            }
            break;
        case 1:
            f_UpdateRanchPigTurnAround(actor, -1, 2);
            break;
        case 2:
            f_HoldRanchPigAnimation(actor, 9, 0xF19);
            break;
        case 3:
            if ((s16)f_HoldRanchPigAnimation(actor, 0xD, 0xF14) != 0) {
                S32_AT(actor, 0x4) = 0x101;
            }
            break;
        }
        break;
    case 6:
        f_UpdateRanchPigIceThrow(actor);
        break;
    case 2: /* run away and disappear */
        switch (actor->step) {
        case 0:
            f_PickRanchPigAttackStep(actor);
            break;
        case 1:
            f_UpdateRanchPigTurnAround(actor, -1, 2);
            break;
        case 2:
            f_UpdateRanchPigJump(actor);
            break;
        case 3:
            if (f_SpawnBallActor(actor) == 0) {
                S32_AT(actor, 0x4) = 0x101;
            } else {
                actor->flags = 2;
                actor->state = 3;
            }
            break;
        }
        break;
    default:
        S32_AT(actor, 0x4) = 0x101;
        break;
    }
}

void f_UpdateKomaPigRanchActor();
void f_UpdateBallActor();
u8 *f_SpawnKomaPigRanchActor(Actor *actor, s32 b, s32 c) {
    u8 t;
    Actor *p = f_AllocateActor(0, 3, 2, 13);

    if (p != NULL) {
        p->callback = f_UpdateKomaPigRanchActor;
        p->subtype = c - 0x7F;
        AS_S32(p->linked) = 0;
        AS_S32(p->unk14) = 0;
        POS_X(p) = POS_X(actor);
        POS_Y(p) = POS_Y(actor);
        POS_Z(p) = POS_Z(actor);
        t = actor->zone;
        p->animation = b;
        p->zone = t;
    }
    return p;
}

s32 f_IsRanchPigPastArenaEdge(Actor *actor) {
    if (actor->zone >= 0x1A) {
        return 1;
    }
    return actor->z < 0xFC1;
}

s32 f_ReturnOneForRanchPig(void) {
    return 1;
}

void f_SetRanchPigKnockdownAnimation(Actor *actor) {
    f_SetRanchPigAnimation(actor, 4, 4);
}

s32 f_InitializeRanchPigFacingFlag(Actor *actor)
{
    u8 *p = (u8 *)&actor->unk60;
    s32 r = (u32)((AS_U16(actor->unk60) - f_CalculateYawFromPositionToPoint(POS(actor), g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    u8 s = r;

    if (r) {
        *(u16 *)(p + 2) |= 1;
    } else {
        *(u16 *)(p + 2) &= ~1;
    }
    return s;
}

void f_SetRanchPigAnimation(Actor *actor, s32 anim, s32 blend)
{
    u8 *m = (u8 *)&actor->unk60;

    if (actor->animation == anim) {
        return;
    }
    actor->animation = anim;
    if ((blend & 0xFF) == 0) {
        f_StartActorSkeletalAnimation(actor, D_80144F14, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(actor, D_80144F14, anim, (u8)blend);
    }
    if (anim == 0x13) {
        actor->radius = 0x5A;
        actor->width = 0xB4;
        actor->heightOffset = 0x8C;
        actor->height = 0xC8;
        *(s16 *)(m + 0x1C) = 0;
    } else {
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0x8C;
        actor->height = 0xF0;
        *(s16 *)(m + 0x1C) = 0;
    }
    *(s16 *)(m + 0x1E) = 0;
    if (anim == 9) {
        *(u16 *)(m + 2) |= 8;
    } else {
        *(u16 *)(m + 2) &= 0xFFF7;
    }
}

void f_MoveRanchPigByFacing(Actor *actor)
{
    if (actor->unk62 & 1) {
        POS_X(actor) -= actor->velX * actor->unk4E;
        POS_Z(actor) -= actor->velZ * actor->unk4E;
    } else {
        POS_X(actor) += actor->velX * actor->unk4E;
        POS_Z(actor) += actor->velZ * actor->unk4E;
    }
}

void f_KeepRanchPigInsideSection(Actor *actor) {
    if ((actor->zone == 0xF) && (actor->z < 0x12F6)) {
        actor->z = 0x12F6;
    }
}

/* Main Sea Anemone lifecycle, dispatching idle, attack/capture, freezing, target movement, animation,
 * rendering, and defeat behavior. */
void f_UpdateSeaAnemoneActor(Actor *actor)
{
    s32 k;

    switch (actor->state) {
    case 0:
        f_InitializeSeaAnemoneActor(actor);
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        if (!(actor->subtype & 0x80)) {
            actor->unk6A = f_AdvanceSeaAnemoneAnimation(actor, 3);
            if (!(actor->behaviour & 2) && !(actor->unk7E & 2) && (s16)f_TestSeaAnemoneTargetRange(actor) != 0) {
                f_RetireSeaAnemoneLinkedEffect(actor);
                actor->behaviour = 2;
                actor->unk6C = 0xFF;
                actor->unk7E = 0;
                actor->subState = 2;
                actor->step = 0;
            }
            switch (actor->subState) {
            case 0:
                f_UpdateSeaAnemoneIdleAttackSequence(actor);
                break;
            case 1:
                f_UpdateSeaAnemoneTombaCaptureSequence(actor);
                break;
            case 2:
                f_UpdateSeaAnemoneFreezeSequence(actor);
                break;
            }
        }
        if (actor->active != 0) {
            f_UpdateSeaAnemoneMultipartTransforms(actor);
            if (actor->scriptCommand != 0) {
                f_AttachSeaAnemoneTargetToMouth(actor);
            }
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        /* the empty cases need distinct labels (dead stores) for retail's 7-entry jump table */
        switch (actor->subState) {
        case 5:
            f_CompleteSeaAnemoneDefeat(actor);
            break;
        case 0:
            k = 0;
            break;
        case 1:
            k = 1;
            break;
        case 2:
            k = 2;
            break;
        case 3:
            k = 3;
            break;
        case 4:
            k = 4;
            break;
        case 6:
            k = 6;
            break;
        }
        if (actor->active != 0) {
            f_UpdateSeaAnemoneMultipartTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_801416BC_u8Array[];
extern u8 D_80145A00[];
extern u8 D_800BF9EC;
/* Initializes the five-part Sea Anemone model, progression-selected animation, collision, terrain pose,
 * target state, and effect fields. */
void f_InitializeSeaAnemoneActor(Actor *actor) {
    u8 *g = g_FileTable;
    if (f_InitializeMultiPartActorModel(actor, 5, S32_AT(g, 0x84), D_801416BC_u8Array) == 0) {
        s32 m = S32_AT(g, 0x80);
        u8 k2;
        s32 w;
        u16 y, r0, r1;
        AS_S32(actor->linked) = 0;
        AS_S32(actor->unk14) = 0;
        AS_S32(actor->resource) = m;
        if ((D_800BF9EC >> (actor->subtype * 2)) & 1) {
            f_StartActorSkeletalAnimation(actor, D_80145A00, 10);
            f_SpawnSeaAnemoneProgressEffectActor(actor, 0);
            actor->subtype |= 0x80;
        } else {
            f_StartActorSkeletalAnimation(actor, D_80145A00, 0);
        }
        actor->flags = 1;
        w = 0x50;
        actor->radius = w;
        actor->width = 0xA0;
        actor->heightOffset = 0x50;
        actor->height = 0x96;
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveAreaPlaneSurfaceAngles(actor);
        y = g_GroundHeight;
        r0 = g_GroundYaw_u16;
        r1 = g_GroundPitch_u16;
        S16_AT(actor, 0x62) = 0x3C;
        actor->unk68 = 0xFF;
        actor->unk6C = 0xFF;
        actor->unk6E = 0x7530;
        k2 = actor->state;
        actor->rotX = 0;
        actor->unk60 = 0;
        actor->unk64 = 0;
        actor->behaviour = 0;
        actor->unk7E = 0;
        actor->hitAngle = 0;
        actor->unkBF = 0;
        actor->unk66 = 0;
        actor->scriptCommand = 0;
        actor->scriptArg1 = 0;
        actor->y = y - 0x46;
        actor->rotY = r0;
        actor->rotZ = r1;
        actor->state = k2 + 1;
    }
}

/* Runs Sea Anemone pickup phase 0: detects an eligible target, opens through its staged animations, and
 * either enters the attack/capture phase or returns to the closed idle pose. */
void f_UpdateSeaAnemoneIdleAttackSequence(u8 *a) {
    Tomba *tomba;
    s32 t;
    switch (a[6]) {
    case 0:
        if ((s16)f_CanAnemoneReachTomba(a, 0) != 0) {
            f_StartSeaAnemoneAnimation(a, 1, 4, 3);
            S16_AT(a, 0x40) = 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (S16_AT(a, 0x6A) == 1) {
            if (--S16_AT(a, 0x40) == 0) {
                f_StartSeaAnemoneAnimation(a, 2, 4, 3);
                a[6]++;
            }
        }
        break;
    case 2:
        if (S16_AT(a, 0x6A) == 1) {
            if (S16_AT(a, 0x7E) != 0) {
                tomba = g_Tomba;
                tomba->subState = 0x18;
                tomba->step = 6;
                tomba->active = 1;
                tomba->scaleX = 0x1000;
                tomba->scaleY = 0x1000;
                tomba->scaleZ = 0x1000;
            }
            f_StartSeaAnemoneAnimation(a, 3, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        t = S16_AT(a, 0x6A);
        if (t == 1) {
            if (S16_AT(a, 0x7E) == 0) {
                f_StartSeaAnemoneAnimation(a, 4, 8, 3);
                f_SetSeaAnemoneMouthTargetOffset(a, 2);
                a[5] = t;
            } else {
                S16_AT(a, 0x7E) = 0;
                f_StartSeaAnemoneAnimation(a, 0, 2, 3);
            }
            a[6] = 0;
        }
        break;
    }
}

extern u8 g_Tomba_active;
s32 f_UpdateSeaAnemoneLinkedCaptureEffect(Actor *arg0, s32 arg1, s32 arg2, s32 arg3);
s16 f_MoveSeaAnemoneTargetTowardMouth();
s32 f_CanAnemoneReachTomba(Actor *a, s32 mode);
static inline void cap6(Actor *actor)
{
    actor->timer = 0x1E;
    actor->step++;
    f_StartSeaAnemoneAnimation(actor, 2, 4, 3);
}
/* Runs Sea Anemone pickup phase 1 against Tomba: creates and positions the capture effect, aims and pulls
 * Tomba toward the mouth, handles interruption or completed capture, hides and restores Tomba, and returns
 * the Anemone to idle. */
void f_UpdateSeaAnemoneTombaCaptureSequence(u8 *a) {
    u8 *c;
    s32 pad[4];

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x7E) = 1;
        S16_AT(a, 0x40) = 0x1F;
        f_PlaySoundEffect(0x94, 0, 0);
        f_PlaySoundEffect(0x95, 0, 0);
        PTR_AT(a, 0x14) = f_SpawnTransientEffect(0x505, 0);
        c = PTR_AT(a, 0xCC);
        f_UpdateSeaAnemoneLinkedCaptureEffect(a, (s16)(U16_AT(c, 0x2C) + U16_AT(a, 0x60)), (s16)(U16_AT(c, 0x30) + U16_AT(a, 0x62)), (s16)(U16_AT(c, 0x34) + U16_AT(a, 0x64)));
        a[6]++;
        break;
    case 1:
        f_UpdateSeaAnemoneAimAnimation(a, 0);
        if (--S16_AT(a, 0x40) == 0) {
            f_PlaySoundEffect(0x95, 0, 0);
            S16_AT(a, 0x40) = 0x1F;
        }
        if (a[0x2B] == 3) {
            f_RetireSeaAnemoneLinkedEffect(a);
            S16_AT(a, 0x7E) = 2;
            a[0x2B] = 0;
            a[6] = 4;
        } else if ((s16)f_CanAnemoneReachTomba(a, 1) == 0) {
            f_RetireSeaAnemoneLinkedEffect(a);
            S16_AT(a, 0x6C) = 0xFF;
            S16_AT(a, 0x7E) = 0;
            a[6]++;
            f_StartSeaAnemoneAnimation(a, 0x12, 4, 3);
            f_SetSeaAnemoneMouthTargetOffset(a, 2);
        } else {
            f_MoveSeaAnemoneTargetTowardMouth(a, 0);
        }
        break;
    case 2:
        if (S16_AT(a, 0x6A) == 1) {
            f_StartSeaAnemoneAnimation(a, 1, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        if (S16_AT(a, 0x6A) == 1) {
            f_StartSeaAnemoneAnimation(a, 0, 2, 3);
            S16_AT(a, 0x62) = 0x3C;
            S16_AT(a, 0x60) = 0;
            S16_AT(a, 0x64) = 0;
            S16_AT(a, 0x6C) = 0xFF;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    case 4:
        if (f_MoveSeaAnemoneTargetTowardMouth(a, 0) != 0) {
            f_StartSeaAnemoneAnimation(a, 0x12, 4, 3);
            S16_AT(a, 0x72) = 1;
            S16_AT(a, 0x40) = 0xC;
            a[6]++;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x40) == 0) {
            g_Tomba_active = 0;
            S16_AT(a, 0x72) = 0;
            f_PlaySoundEffect(8, 0x12, 0);
            a[6]++;
        }
        break;
    case 6:
        if (S16_AT(a, 0x6A) == 1) {
            cap6(a);
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x62) = 0x3C;
            S16_AT(a, 0x6C) = 0xFF;
            S16_AT(a, 0x60) = 0;
            S16_AT(a, 0x64) = 0;
            a[5] = 0;
            a[6] = 2;
        }
        break;
    }
}

s16 f_MoveSeaAnemoneTargetTowardMouth();
/* Runs the Sea Anemone's linked-target and freezing phases; completion starts event 0x66 and records the
 * indexed AnemoneProgress stage.\n\nEvent ownership atlas: starts 0x66 Sea Anemone's Ice. */
void f_UpdateSeaAnemoneFreezeSequence(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);
    s32 one;

    if (a[0xBF] == 0 && p != NULL && a[0x2B] == 0 && (p[0x2B] != 0 || p[0] == 2)) {
        *(u8 **)(a + 0x10) = NULL;
        f_StartSeaAnemoneAnimation(a, 0, 0xC, 3);
        S16_AT(a, 0x62) = 0x3C;
        a[0x5E] = 0;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x64) = 0;
        S16_AT(a, 0x6C) = 0xFF;
        a[5] = 0;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        f_UpdateSeaAnemoneAimAnimation(a, 1);
        a[6]++;
        break;
    case 1:
        if (S16_AT(a, 0x6A) == 1) {
            a[6]++;
        }
    case 2:
        if (a[0x2B] == 2) {
            a[6] = 3;
            a[0x5E]++;
        }
        break;
    case 3:
        if (f_MoveSeaAnemoneTargetTowardMouth(a, 1) != 0) {
            a[0] = 3;
            S16_AT(a, 0x72) = 1;
            if (S16_AT(a, 0x6C) < 3) {
                f_StartSeaAnemoneAnimation(a, 0x10, 4, 3);
            } else {
                f_StartSeaAnemoneAnimation(a, 0x11, 4, 3);
            }
            S16_AT(a, 0x40) = 4;
            a[6]++;
        }
        break;
    case 4:
        if (S16_AT(a, 0x6A) == 1 && --S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 9;
            f_StartSeaAnemoneAnimation(a, 0x12, 2, 3);
            a[6]++;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x40) == 0) {
            a[0xBF] = 1;
            S16_AT(a, 0x72) = 0;
            p[4] = 3;
            *(u8 **)(a + 0x10) = NULL;
            f_PlaySoundEffect(8, 0x12, 0);
        }
        if (S16_AT(a, 0x6A) == 1) {
            f_StartSeaAnemoneAnimation(a, 0x13, 0, 3);
            a[6]++;
        }
        break;
    case 6:
        if ((one = S16_AT(a, 0x6A)) == 1) {
            if (g_InteriorTransitionGate == 0) {
                f_StartSeaAnemoneAnimation(a, 0xA, 4, 3);
                if (f_StartEvent(0x66) >= 0) {
                    g_GameState.pad1[0x17B] |= one << (a[3] * 2);
                    a[0] = one;
                    a[3] |= 0x80;
                }
                f_SpawnSeaAnemoneProgressEffectActor(a, 1);
                a[6]++;
            } else {
                f_StartSeaAnemoneAnimation(a, 0, 0x10, 3);
                S16_AT(a, 0x62) = 0x3C;
                S16_AT(a, 0x60) = 0;
                S16_AT(a, 0x64) = 0;
                S16_AT(a, 0x6C) = 0xFF;
                a[0x5E] = 0;
                a[0x2B] = 0;
                a[0xBF] = 0;
                a[5] = 0;
                a[6] = 0;
            }
        }
        break;
    }
}

s32 f_CanAnemoneReachTomba(Actor *actor, s32 mode) {
    Tomba *tomba = g_Tomba;
    s16 dx, dz;
    u8 *q;

    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        return 0;
    }
    if (D_800BF80D != 0) {
        return 0;
    }
    if (tomba->supportKind != 0) {
        return 0;
    }
    if (g_Tomba[0] & 2) {
        return 0;
    }
    if (actor->subtype == 2) {
        if ((u8)(g_TombaZone - 0xA) >= 3) {
            return 0;
        }
    } else if (g_TombaZone == 1) {
        if (tomba->y >= -0x21C9) {
            return 0;
        }
    } else if (g_TombaZone != 5) {
        return 0;
    }
    if (mode == 0) {
        dx = g_TombaX_u16 - AS_U16(actor->x);
        dz = g_TombaZ_u16 - AS_U16(actor->z);
        if (dx * dx + dz * dz > 0x84400) {
            return 0;
        }
    } else {
        q = actor->parts[3];
        dx = *(u16 *)(q + 0x2C) + actor->unk60 * 2 - g_TombaX_u16;
        dz = *(u16 *)(q + 0x34) + actor->unk64 * 2 - g_TombaZ_u16;
        if (dx * dx + dz * dz > 0x64000) {
            return 0;
        }
    }
    return 1;
}

/* Selects the Sea Anemone aim animation from the vertical angle to Tomba or its linked target and reports
 * whether the aim band changed. */
s32 f_UpdateSeaAnemoneAimAnimation(Actor *actor, s32 f) {
    Tomba *tomba;
    s16 dx, dz, dy;
    s16 d, e;
    s32 ang;

    if (f == 0) {
        tomba = g_Tomba;
    } else {
        tomba = actor->linked;
    }
    dx = actor->x - tomba->x;
    dz = actor->z - tomba->z;
    dy = actor->y - tomba->y;
    d = SquareRoot0(dx * dx + dz * dz);
    e = d;
    if (f_TestWrappedAngleSide(actor->rotY, -ratan2(dz, dx) & 0xFFF, 1) != 0) {
        e = -d;
    }
    ang = (ratan2(dy, e) + 0x100) & 0xFFF;
    if (ang > 0xC00) {
        ang = 0;
    } else if (ang > 0x900) {
        ang = 0x900;
    }
    ang >>= 9;
    if (actor->unk6C == ang) {
        return 0;
    }
    f_StartSeaAnemoneAnimation(actor, D_8014190C[ang], 8, 3);
    f_SetSeaAnemoneMouthTargetOffset(actor, (s16)ang);
    return 1;
}

/* Finds and tracks a compatible target actor and evaluates the staged horizontal, vertical, range, and facing
 * gates used by the anemone interaction. */
s32 f_TestSeaAnemoneTargetRange(Actor *actor) {
    u8 *e = actor->linked;
    s16 dy, dx, dz;

    if (e != NULL) {
        if (e[0x2B] != 0) {
            AS_PTR(actor->linked) = NULL;
            actor->scriptArg1 = 0;
            return 0;
        }
    } else {
        actor->scriptArg1 = 0;
    }
    switch (actor->scriptArg1) {
    case 0:
        e = f_FindSeaAnemoneCaptureTargetActor();
        if (e == NULL) {
            return 0;
        }
        AS_PTR(actor->linked) = e;
        dy = actor->y - (s16)(S16_AT(e, 0x32) - 0x46);
        if (actor->unk6E < (u16)dy) {
            goto fail;
        }
        dx = actor->x - S16_AT(e, 0x2E);
        dz = actor->z - S16_AT(e, 0x36);
        if (e[0x46] == 8) {
            if (dx * dx + dz * dz > 40000) {
                goto fail;
            }
            if (dy < 0x385) {
                return 1;
            }
            actor->scriptArg1++;
            goto ret0;
        }
        if (dy < 0x2A9 && f_TestWrappedAngleSide(S16_AT(e, 0x56), (s16)-ratan2(dz, dx), 1) != 0) {
            if (dx * dx + dz * dz <= 0x9C400) {
                return 1;
            }
            actor->scriptArg1 = 2;
            return 0;
        }
    fail:
        actor->scriptArg1 = -1;
        return 0;
    case 1:
        if ((s16)(actor->y - (s16)(S16_AT(e, 0x32) - 0x46)) >= 0x385) {
            return 0;
        }
        actor->scriptArg1 = 0;
        return 1;
    case 2:
        dx = actor->x - S16_AT(e, 0x2E);
        dz = actor->z - S16_AT(e, 0x36);
        if (dx * dx + dz * dz <= 0x9C400) {
            actor->scriptArg1 = 0;
            return 1;
        }
        return 0;
    }
ret0:
    return 0;
}

s32 f_UpdateSeaAnemoneLinkedCaptureEffect(Actor *arg0, s32 arg1, s32 arg2, s32 arg3);
/* Moves Tomba or the linked target toward the active anemone mouth part and reports arrival, updating
 * linked-target scale and transforms when needed. */
s16 f_MoveSeaAnemoneTargetTowardMouth(Actor *actor, s32 m) {
    u8 *e = 0;
    Tomba *tomba;
    u8 *c;
    s16 x, y, z;
    s16 d;
    s16 k;
    s32 dx, dy, dz;

    if (m != 0) {
        tomba = actor->linked;
    } else {
        tomba = g_Tomba;
    }
    c = actor->parts[3];
    x = U16_AT(c, 0x2C) + AS_U16(actor->unk60);
    y = U16_AT(c, 0x30) + AS_U16(actor->unk62);
    z = U16_AT(c, 0x34) + AS_U16(actor->unk64);
    if (m == 0) {
        e = (u8 *)f_UpdateSeaAnemoneLinkedCaptureEffect(actor, x, y, z);
    }
    x -= AS_U16(tomba->x);
    y -= AS_U16(tomba->y);
    z -= AS_U16(tomba->z);
    d = SquareRoot0(x * x + y * y + z * z);
    if (m != 0) {
        k = 8;
    } else {
        if (d > 0x2D0) {
            k = 0;
        } else if (d > 0x210) {
            k = 8;
        } else if (d > 0x150) {
            k = 0xC;
        } else {
            k = 0x10;
        }
        if (e != 0) {
            U16_AT(e, 0x4E) = (u16)(U16_AT(e, 0x4E) + 1) + k * 2;
        }
    }
    if (d < 0x33) {
        return 1;
    }
    dx = x * k / d;
    dy = y * k / d;
    dz = z * k / d;
    AS_U16(tomba->x) += dx;
    AS_U16(tomba->y) += dy;
    AS_U16(tomba->z) += dz;
    if (m == 0) {
        return 0;
    }
    tomba->rotZ = U16_AT(actor->parts[3], 0xC);
    if (tomba->subtype & 0x80) {
        f_UpdateActorUnscaledModelTransforms(tomba);
    } else {
        f_UpdateActorScaledOffsetModelTransforms(tomba);
    }
    if (AS_U16(tomba->scaleX) > 0xC00) {
        AS_U16(tomba->scaleX) -= 0x40;
        if (AS_U16(tomba->scaleX) < 0xC00) {
            tomba->scaleX = 0xC00;
        }
        tomba->scaleY = AS_U16(tomba->scaleX);
        tomba->scaleZ = AS_U16(tomba->scaleX);
    }
    return 0;
}

#define QU(o) (*(u16 *)(PTR_AT(a, 0xCC) + (o)))
/* Positions Tomba or the linked target from the animated mouth part and contracts a linked actor toward scale
 * 0x0C00. */
void f_AttachSeaAnemoneTargetToMouth(u8 *a) {
    Tomba *tomba;

    if (S16_AT(a, 0x7E) == 2) {
        tomba = g_Tomba;
    } else {
        tomba = PTR_AT(a, 0x10);
    }
    S16_AT(a, 0x62) = (u32)(-rcos(*(s16 *)(PTR_AT(a, 0xCC) + 0xC)) * 5) >> 8;
    S16_AT(a, 0x60) = (u32)(rsin(*(s16 *)(PTR_AT(a, 0xCC) + 0xC)) * 5) >> 8;
    S16_AT(a, 0x64) = (-rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x60)) >> 12;
    S16_AT(a, 0x60) = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x60)) >> 12;
    tomba->x = QU(0x2C) + S16_AT(a, 0x60) * 4;
    tomba->y = QU(0x30) + S16_AT(a, 0x62) * 2;
    tomba->z = QU(0x34) + S16_AT(a, 0x64) * 4;
    if (S16_AT(a, 0x7E) != 2) {
        tomba->rotZ = QU(0xC);
        if (tomba->subtype & 0x80) {
            f_UpdateActorUnscaledModelTransforms(tomba);
        } else {
            f_UpdateActorScaledOffsetModelTransforms(tomba);
        }
    }
    if (AS_U16(tomba->scaleX) > 0xC00) {
        AS_U16(tomba->scaleX) -= 0x40;
        if (AS_U16(tomba->scaleX) < 0xC00) {
            tomba->scaleX = 0xC00;
        }
        tomba->scaleY = AS_U16(tomba->scaleX);
        tomba->scaleZ = AS_U16(tomba->scaleX);
    }
}

typedef struct { u8 pad[0xC0]; u8 *s[8]; } A9628;
#define SLOT9628(i) (*(u8 **)(a + 0xC0 + (i) * 4))
/* Updates the Sea Anemone scaled model and composes per-part rotations and scales across its multipart
 * hierarchy. */
void f_UpdateSeaAnemoneMultipartTransforms(u8 *a)
{
    s32 m[8];
    s32 i;


    f_UpdateActorScaledOffsetModelTransforms(a);
    for (i = 0; i < a[9]; i++) {
        if (i >= a[8]) {
            break;
        }
        f_SetIdentityMatrix(m);
        RotMatrix(SLOT9628(i) + 8, m);
        if (*(s16 *)(SLOT9628(i) + 6) == -1) {
            MulMatrix0(a + 0x98, m, SLOT9628(i) + 0x18);
        } else {
            MulMatrix0((((A9628 *)a)->s[*(s16 *)(SLOT9628(i) + 6)]) + 0x18, m, SLOT9628(i) + 0x18);
        }
    }
    for (i = 0; i < a[8]; i++) {
        f_SetScaleMatrix(m, *(s16 *)(SLOT9628(i) + 0x38), *(s16 *)(SLOT9628(i) + 0x3A), *(s16 *)(SLOT9628(i) + 0x3C));
        MulMatrix(SLOT9628(i) + 0x18, m);
    }
}

/* Reads the active animation frame's low pose nibble and rewrites the Anemone multipart descriptors from one
 * of three pose tables. It caches the selected pose per slot to avoid redundant model-part updates. */
void f_RefreshSeaAnemonePoseModelParts(Obj *a, s32 idx)
{
    s16 k = U16_AT(a->p38, 4);
    u8 *base;
    u16 (*t)[4];
    u8 *p;
    s32 i;
    s32 *o;

    s32 m = k & 0xF;
    k = m;
    if (m == a->st[idx]) {
        return;
    }
    switch (m) {
    case 0:
        base = g_FileTableEntry33;
        t = D_801416BC;
        o = (s32 *)(base + 4);
        for (i = 0; i < 5; i++) {
            p = a->parts[i];
            U16_AT(p, 6) = t[i][0];
            U16_AT(p, 0) = t[i][1];
            U16_AT(p, 2) = t[i][2];
            U16_AT(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 1:
        base = g_FileTableEntry34;
        t = D_801416E4;
        o = (s32 *)(base + 4);
        for (i = 0; i < 5; i++) {
            p = a->parts[i];
            U16_AT(p, 6) = t[i][0];
            U16_AT(p, 0) = t[i][1];
            U16_AT(p, 2) = t[i][2];
            U16_AT(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 2:
        base = g_FileTableEntry35;
        t = D_8014170C;
        o = (s32 *)(base + 4);
        for (i = 0; i < 3; i++) {
            p = a->parts[i];
            U16_AT(p, 6) = t[i][0];
            U16_AT(p, 0) = t[i][1];
            U16_AT(p, 2) = t[i][2];
            U16_AT(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    }
    a->st[idx] = k;
}

typedef struct {
    s16 x, y;
} Pair16;
extern Pair16 D_80141914[];
/* Loads one indexed mouth-target offset pair, rotates it by the Anemone yaw, stores the resulting local X/Z
 * offsets, and remembers the selected offset index. */
void f_SetSeaAnemoneMouthTargetOffset(Actor *actor, s16 k) {
    s32 t;

    actor->unk60 = D_80141914[k].x;
    actor->unk62 = D_80141914[k].y;
    actor->unk64 = (-rsin(actor->rotY) * actor->unk60) >> 12;
    t = rcos(actor->rotY) * actor->unk60;
    actor->unk6C = k;
    actor->unk60 = t >> 12;
}

/* Walks the active actor list and returns the first actor whose packed type flags match the Sea Anemone
 * capture-target value 0x000001. Returns null when no compatible actor is active. */
u8 *f_FindSeaAnemoneCaptureTargetActor(void) {
    Actor *p;

    for (p = g_ActiveWorldActors; p != NULL; p = p->next) {
        if ((U32_AT(p, 0x0) & 0xFF00FF) == 1) {
            return p;
        }
    }
    return NULL;
}

/* Updates the linked Tomba-capture effect's target position, orientation, and animation-derived frame value
 * from the Anemone mouth part. Returns the linked effect actor or null when none exists. */
s32 f_UpdateSeaAnemoneLinkedCaptureEffect(Actor *actor, s32 arg1, s32 arg2, s32 arg3) {
    u16 temp_v1_2;
    u16 temp_v1_3;
    void *temp_v0;
    void *temp_v1;
    void *var_t0;

    temp_v0 = actor->unk14;
    var_t0 = NULL;
    if (temp_v0 != NULL) {
        var_t0 = temp_v0;
        S16_AT(var_t0, 0x2C) = (s16) arg1;
        S16_AT(var_t0, 0x2E) = (s16) arg2;
        S16_AT(var_t0, 0x30) = (s16) arg3;
        U16_AT(var_t0, 0x48) = (u16) U16_AT(actor->parts[3], 8);
        U16_AT(var_t0, 0x4A) = (u16) actor->rotY;
        temp_v1 = actor->parts[3];
        temp_v1_2 = (u16) S16_AT(temp_v1, 0xC);
        if (S16_AT(temp_v1, 0xC) >= 0x801) {
            U16_AT(var_t0, 0x4C) = (u16) (temp_v1_2 - 0x1000);
        } else {
            U16_AT(var_t0, 0x4C) = temp_v1_2;
        }
        temp_v1_3 = U16_AT(var_t0, 0x4C);
        U16_AT(var_t0, 0x4C) = (u16) (temp_v1_3 + ((s32) (temp_v1_3 << 0x10) >> 0x11));
        S32_AT(var_t0, 0x58) = (s32) U16_AT(actor->sequence, 2);
    }
    return (s32) var_t0;
}

/* Retires and clears the Sea Anemone's linked transient-effect actor when one exists. */
void f_RetireSeaAnemoneLinkedEffect(Actor *actor)
{
  void *temp_v1;
  temp_v1 = *((void **) (((signed char *) actor) + 0x14));
  if (temp_v1 != 0)
  {
    *((s8 *) (((signed char *) temp_v1) + 4)) = 2;
    *((void **) (((signed char *) actor) + 0x14)) = 0;
  }
  return 2;
}

typedef struct {
    s16 x, y, w, h;
} RectA;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
typedef struct {
    u8 pad0[0x38];
    u8 *p38;
    u8 pad3C[0x24];
    s16 h60[0x34];
    u8 *pC8;
} ActorDF;
typedef struct {
    s16 x, y, w, h;
} RECT16;
void f_SetAnemonePartModelByScale(ActorDF *a, s32 i) {
    s32 j = i + 1;
    s16 v;

    f_RefreshSeaAnemonePoseModelParts(a, j);
    if (a->h60[j] != 2) {
        a->h60[i] = 0;
    } else {
        v = *(s16 *)(a->p38 + 4) >> 4;
        if (v != a->h60[i]) {
            f_SetActorPartModel(a->pC8, 0x23, v);
            a->h60[i] = v;
        }
    }
}

typedef struct {
    u8 pad[0x60];
    s16 v[8];
} ArrActor60;
/* Starts or blends a Sea Anemone skeletal animation, refreshes its part state, and swaps the indexed dynamic
 * part model when required. */
void f_StartSeaAnemoneAnimation(ArrActor60 *a, s32 k, s32 f, s32 i) {
    s16 n;

    if (f == 0) {
        f_StartActorSkeletalAnimation(a, D_80145A00, k);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_80145A00, k, (s16)f);
    }
    f_RefreshSeaAnemonePoseModelParts(a, i + 1);
    if (a->v[i + 1] != 2) {
        a->v[i] = 0;
        return;
    }
    n = (s16)U16_AT(PTR_AT(a, 0x38), 4) >> 4;
    if (n != a->v[i]) {
        f_SetActorPartModel(PTR_AT(a, 0xC8), 0x23, n);
        a->v[i] = n;
    }
}

/* Advances the Sea Anemone skeletal animation, refreshes part state, updates one dynamic part model, and
 * returns animation status. */
s16 f_AdvanceSeaAnemoneAnimation(ActorDF *a, s32 i) {
    s32 r = f_AdvanceActorSkeletalAnimation();
    s32 j = i + 1;
    s16 v;

    f_RefreshSeaAnemonePoseModelParts(a, j);
    if (a->h60[j] != 2) {
        a->h60[i] = 0;
    } else {
        v = *(s16 *)(a->p38 + 4) >> 4;
        if (v != a->h60[i]) {
            f_SetActorPartModel(a->pC8, 0x23, v);
            a->h60[i] = v;
        }
    }
    return r;
}

/* Retires the linked target, spawns defeat effects, advances indexed AnemoneProgress, and retires the Sea
 * Anemone actor. */
void f_CompleteSeaAnemoneDefeat(Actor *actor) {
    u8 *p = actor->linked;

    if (p != NULL) {
        p[4] = 2;
        actor->linked->subState = 0;
        AS_PTR(actor->linked) = NULL;
    }
    f_SpawnSeaAnemoneDefeatQuestPickup(actor);
    f_SpawnTransientEffectAtFixedPosition(0x24, POS(actor), -10);
    g_GameState.pad1[0x17B] += 1 << ((actor->subtype & 0x7F) * 2);
    actor->state = 3;
}

extern u8 D_8014192C[];
extern u8 D_80141A8C[];
extern u8 D_80141A84[];
extern u8 D_8014193C[];
extern u8 D_8014199C[];
extern u8 D_80141984[];
extern u8 D_800A3E38[];
extern u8 g_KujaraAreaProgress;
extern u8 D_800BFAE3;
/* A person of the ranch: walks between two places, stops and looks; talks to Tomba (three different
 * conversations), and goes away at the end. */
void f_UpdateLeafTravellerState1(u8 *a) {
    s16 v[6];
    s32 st;
    u8 *g;

    st = a[5];
    switch (st) {
    case 0:
        /* a[5] 0 waiting: a[6] walk to the other place, turn, rest */
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a) == 0) {
            break;
        }
        st = 3;
        /* Tomba talks to it. */
        if (a[0x2B] == st) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 4);
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_8014192C);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
            break;
        }
        switch (a[6]) {
        case 0:
            f_SetActorAnimationIfChanged(a, 6, 4);
            if (S16_AT(a, 0x36) >= 0x146E) {
                f_LoadActorScript(a, D_80141A8C);
            } else {
                /* the other end of its walk */
                f_LoadActorScript(a, D_80141A84);
            }
            S16_AT(a, 0x64) = 0xA00;
            S16_AT(a, 0x66) = 1;
            S16_AT(a, 0x68) = 0x80;
            S16_AT(a, 0x6A) = -0x4F76;
            a[6]++;
            break;
        case 1:
            if (f_RunScriptedActorInterpolatedMovementCommand(a) != 0) {
                f_SetActorAnimationIfChanged(a, a[0x7B], 4);
                S16_AT(a, 0x40) = (rand() & 0x1F) + 0x3C;
                if (g_KujaraAreaProgress & 8) {
                    a[6]++;
                } else {
                    a[6] = st;
                }
            }
            break;
        case 2:
            if (f_StepActorYawTowardAngle(a, 0x800, 0xC0) != 0) {
                a[6]++;
            }
            break;
        case 3:
            if (--S16_AT(a, 0x40) == 0) {
                a[6] = 0;
            }
            break;
        }
        break;
    case 1: /* the conversation */
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0: /* the first time, once with the thing it asks for, or without it */
                g = (u8 *)&g_GameState;
                if (!(g[0x197] & 8)) {
                    g[0x197] |= 8;
                    f_LoadActorScript(a, D_8014193C);
                    a[6]++;
                } else if (g[0x273] != 0) {
                    f_LoadActorScript(a, D_8014199C);
                    a[6] = 3;
                } else {
                    f_LoadActorScript(a, D_80141984);
                    a[6] = 2;
                }
                a[0x70] = 2;
                break;
            case 1:
                if (D_800BFAE3 != 0) {
                    f_LoadActorScript(a, D_8014199C);
                    a[6] = 3;
                } else {
                    f_LoadActorScript(a, D_800A3E38);
                    a[6] = 2;
                }
                a[0x70] = 2;
                break;
            case 2:
                a[6] = 0;
                a[5] = 0;
                break;
            case 3:
                a[4] = 3;
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    /* its breath, now and then */
    if (a[1] != 0) {
        if (S16_AT(a, 0x42) == 0) {
            v[1] = U16_AT(*(u8 **)(a + 0xC4), 0x2C) + ((rcos(S16_AT(a, 0x56)) * 70) >> 12);
            v[3] = U16_AT(*(u8 **)(a + 0xC4), 0x30);
            v[5] = U16_AT(*(u8 **)(a + 0xC4), 0x34) - ((rsin(S16_AT(a, 0x56)) * 70) >> 12);
            f_SpawnTransientEffectAtFixedPosition(0x50A, v, -0xA);
            S16_AT(a, 0x42) = (rand() & 0x1F) + 0x14;
        } else {
            U16_AT(a, 0x42)--;
        }
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013FD44[];
extern u8 D_80144404[];
extern u8 D_800A3D18[];
extern u8 D_800A3D90[];
extern u8 g_EventFindAnotherReflector;
extern u8 D_80141A94[];
void f_UpdateLeafTravellerActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x78), D_8013FD44) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x55;
        actor->width = 0xAA;
        actor->heightOffset = 0x90;
        actor->height = 0x120;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotX = 0;
        switch (actor->subtype) {
        case 0:
            actor->zone = 0xF;
            actor->restAnimation = 0xF;
            POS_X(actor) = 0xE860000;
            POS_Y(actor) = 0xDD300000;
            POS_Z(actor) = 0x146E0000;
            if (!(g_KujaraAreaProgress & 8)) {
                actor->rotY = 0;
            } else {
                actor->rotY = 0x800;
            }
            actor->timer2 = 0;
            break;
        case 1:
            POS_X(actor) = 0x9DF0000;
            POS_Y(actor) = 0xD3BC0000;
            POS_Z(actor) = 0x2EDA0000;
            actor->restAnimation = 0;
            actor->zone = 0x19;
            actor->rotY = 0;
            break;
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateLeafTravellerState1(actor);
            break;
        case 1:
            switch (actor->subState) {
            case 0:
                if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) != 0 && actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_800A3D90);
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    if (actor->step == 0) {
                        if (g_EventFindAnotherReflector == 0xFF) {
                            actor->dialogue = 0xF;
                        } else {
                            actor->dialogue = 0xE;
                        }
                        f_LoadActorScript(actor, D_80141A94);
                        actor->scriptStatus = 2;
                        actor->step++;
                    } else {
                        actor->subState = 0;
                    }
                }
                break;
            }
            if (actor->active != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(actor);
            }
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

extern s16 g_GroundFlags_s16;
/* Makes the actor fall (at most 0x3000 a frame) until it lands on terrain. */
u8 f_ApplyActorGravityAndTerrain(Actor *actor)
{
    s32 r;

    if (actor->onGround != 0) {
        goto zero;
    }
    actor->y += 0x10;
    r = f_PlaceActorOnGroundAhead(actor, 0, (s16)(actor->height - actor->heightOffset));
    actor->onGround = r;
    if (r & 0xFF) {
        actor->onGround = r & 1;
        if ((g_GroundFlags_s16 & 0x8000) && (*(u16 *)&g_GroundFlags_s16 & 0xF00) == 0x700) {
            actor->contactSide = 0xFF;
        }
        if (actor->onGround != 0) {
            actor->onGround |= 0x80;
            f_ApplyTerrainProfileOrientationToActor(actor);
            actor->unk62 = g_GroundPitch_u16;
        }
    }
    if (actor->onGround == 0) {
        actor->unk68 += 0x300;
        if (actor->unk68 > 0x3000) {
            actor->unk68 = 0x3000;
        }
        POS_Y(actor) += actor->unk68 << 8;
    } else {
    zero:
        actor->unk68 = 0;
    }
    return actor->onGround;
}

void f_AccelerateBallFromInput(Actor *actor)
{
    s16 d;

    if (actor->mirrored == 0) {
        d = actor->unk62;
        if (g_ButtonsHeld & g_ForwardButton) {
            d += 0x80;
        } else if (g_ButtonsHeld & g_BackwardButton) {
            d -= 0x80;
        }
    } else {
        d = -actor->unk62;
        if (g_ButtonsHeld & g_ForwardButton) {
            d -= 0x80;
        } else if (g_ButtonsHeld & g_BackwardButton) {
            d += 0x80;
        }
    }
    if (d <= 0) {
        d = 0;
    }
    if (actor->mirrored == 0) {
        actor->speed += d;
        if (actor->speed < 0x1000) {
            if (actor->unk66 != 0) {
                actor->speed = 0x1000;
            } else {
                actor->speed += 0x100;
            }
        } else if (actor->speed > 0x1800) {
            actor->speed = 0x1800;
        }
    } else {
        actor->speed -= d;
        if (actor->speed > -0x1000) {
            if (actor->unk66 != 0) {
                actor->speed = -0x1000;
            } else {
                actor->speed -= 0x100;
            }
        } else if (actor->speed < -0x1800) {
            actor->speed = -0x1800;
        }
    }
    if (__builtin_abs(actor->speed) >= 0x1000) {
        actor->unk66 = 1;
    }
}

void f_AccelerateReversedBallFromInput(Actor *actor, s32 f)
{
    s32 d;
    s32 k; s32 v;

    d = actor->unk62 >> 1;
    if (actor->unk62 == 0) {
        d = -0x20;
        if (f & 1) {
            d = 0;
        }
    }
    if (f & 2) {
        k = 0x80;
        if (f & 1) {
            k = 0x40;
        }
        if (g_ButtonsHeld & g_ForwardButton) {
            d += k;
        } else if (g_ButtonsHeld & g_BackwardButton) {
            d -= k;
        } else {
            d -= 0x20;
        }
    }
    actor->speed += d;
    if (actor->speed >= -0x1FFF) {
        if (actor->unk66 == 0) {
            actor->speed -= 0x20;
        } else {
            actor->speed = -0x2000;
        }
    } else if (actor->speed < -0x3400) {
        actor->speed = -0x3400;
    }
    v = actor->speed;
    if (v < 0) {
        v = -v;
    }
    if (v >= 0x2000) {
        actor->unk66 = 1;
    }
}

/* f_TestBallWallContact, inlined */
static inline u8 inl_C9E0(Actor *actor)
{
    if (actor->contactSide == 0) {
        s16 v;
        if (AS_S16(actor->speed) >= 0) {
            v = AS_S16(actor->radius);
        } else {
            v = -AS_S16(actor->radius);
        }
        if (f_ResolveActorRadialTerrainContact(actor, (s16)v, (s16)(AS_S16(actor->height) - AS_S16(actor->heightOffset) - 0x18), (s16)*(s16 *)((u8 *)&actor->unk60)) != 0) {
            actor->contactSide = actor->mirrored + 2;
        }
    }
    return actor->contactSide;
}
/* f_BreakBallOnWall, inlined */
static inline s32 inl_CA80(Actor *actor)
{
    u8 f = actor->contactSide;
    s32 v;

    if ((f & 0x80) || (f != 0 && (f & 1) == actor->mirrored)) {
        actor->flags = 2;
        actor->state = 2;
        actor->step = 0;
        if (actor->contactSide & 0x80) {
            actor->subState = 3;
        } else {
            actor->subState = 2;
            if (actor->mirrored == 0) {
                v = (AS_S16(actor->unk60) + 0x800) >> 4;
            } else {
                v = AS_U16(actor->unk60) >> 4;
            }
            actor->hitAngle = v;
        }
        return 1;
    }
    return 0;
}
void f_MoveBallWithTomba(Actor *actor)
{
    Tomba *tomba;
    s16 r;
    s32 x;
    s32 v;

    AS_U16(actor->rotZ) += (s16)AS_U16(actor->speed) >> 5;
    AS_U16(actor->unk64) += (s16)AS_U16(actor->speed) >> 5;
    tomba = g_Tomba;
    if (tomba->facing == actor->mirrored) {
        AS_U16(tomba->rotZ) += __builtin_abs((s16)AS_U16(actor->speed) >> 5);
    } else {
        AS_U16(tomba->rotZ) -= __builtin_abs((s16)AS_U16(actor->speed) >> 5);
    }
    if (actor->onGround != 0) {
        f_AdvanceActorAlongVelocity(actor, 0);
    } else {
        f_AdvanceActorAlongVelocity(actor, 1);
    }
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    inl_C9E0(actor);
    f_ApplyActorGravityAndTerrain(actor);
    if (inl_CA80(actor)) {
        tomba->flags = 3;
        tomba->state = 2;
        tomba->subState = 2;
        tomba->step = 0;
        tomba->recoveryTimer = 0x78;
        {
            s32 w;
            if (actor->mirrored == 0) {
                w = (actor->unk60 + 0x800) >> 4;
            } else {
                w = AS_U16(actor->unk60) >> 4;
            }
            tomba->hitAngle = w;
        }
    }
    AS_U16(actor->unk6A) -= 4;
    if (actor->unk6A <= 0) {
        actor->unk6A = 0;
        tomba->x = AS_U16(actor->x);
        tomba->y = AS_U16(actor->y);
        tomba->z = AS_U16(actor->z);
    } else {
        tomba->y = AS_U16(actor->y) + ((rsin(actor->unk64) * actor->unk6A) >> 12);
        r = (rcos(actor->unk64) * actor->unk6A) >> 12;
        x = (rcos(actor->rotY) * r) >> 12;
        v = (rsin(actor->rotY) * r) >> 12;
        tomba->x = AS_U16(actor->x) + x;
        tomba->z = AS_U16(actor->z) - v;
    }
    tomba->zone = actor->zone;
}

extern u8 g_CameraUp;
void f_MoveBallAirborneWithTomba(Actor *actor, s32 k)
{
    Tomba *tomba = g_Tomba;

    if (k == 0) {
        AS_U16(actor->rotZ) += (s16)AS_U16(actor->speed) >> 5;
        if (tomba->facing == actor->mirrored) {
            AS_U16(tomba->rotZ) += __builtin_abs((s16)AS_U16(actor->speed) >> 5);
        } else {
            AS_U16(tomba->rotZ) -= __builtin_abs((s16)AS_U16(actor->speed) >> 5);
        }
    } else {
        AS_U16(actor->rotZ) += 0x80;
        if (tomba->facing == actor->mirrored) {
            AS_U16(tomba->rotZ) -= 0x80;
        } else {
            AS_U16(tomba->rotZ) += 0x80;
        }
    }
    f_AdvanceActorAlongVelocity(actor, 1);
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    inl_C9E0(actor);
    {
        s16 t;
        if (k == 0) {
            t = AS_U16(actor->velY) + 0x280;
        } else {
            t = AS_U16(actor->velY) + 0x180;
        }
        actor->velY = t;
        if (t > 0x3E00) {
            actor->velY = 0x3E00;
        }
    }
    POS_Y(actor) += actor->velY << 8;
    if (k == 0) {
        AS_U16(actor->speed) += 0x40;
    } else if (actor->velY > 0) {
        AS_U16(actor->speed) += 0x40;
        if (actor->speed > 0xA00) {
            actor->speed = 0xA00;
        }
    } else {
        tomba->airState = 1;
        goto skip;
    }
    if (actor->velY > 0) {
        g_CameraUp = 0;
        actor->unkBF = 2;
        tomba->airState = 2;
        if (actor->onGround == 0) {
            if ((actor->onGround = f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(AS_U16(actor->height) - AS_U16(actor->heightOffset)))) != 0) {
                actor->onGround &= 1;
                if ((g_GroundFlags_s16 & 0x8000) && (*(u16 *)&g_GroundFlags_s16 & 0xF00) == 0x700) {
                    actor->contactSide = 0xFF;
                }
                if (actor->onGround != 0) {
                    actor->unkBF = 0;
                    actor->contactSide = actor->mirrored + 2;
                    actor->onGround |= 0x80;
                    f_ApplyTerrainProfileOrientationToActor(actor);
                    actor->unk62 = g_GroundPitch_u16;
                }
            }
        } else {
            actor->unkBF = 0;
            if (k == 0) {
                actor->subState++;
            } else {
                actor->contactSide = actor->mirrored + 2;
            }
        }
    } else {
        tomba->airState = 1;
    }
skip:
    if (inl_CA80(actor)) {
        tomba->flags = 3;
        tomba->state = 2;
        tomba->subState = 2;
        tomba->airState = 0;
        tomba->step = 0;
        tomba->recoveryTimer = 0x78;
        {
            s32 w;
            if (actor->mirrored == 0) {
                w = (actor->unk60 + 0x800) >> 4;
            } else {
                w = AS_U16(actor->unk60) >> 4;
            }
            tomba->hitAngle = w;
        }
    }
    tomba->x = AS_U16(actor->x);
    tomba->y = AS_U16(actor->y);
    tomba->z = AS_U16(actor->z);
    tomba->zone = actor->zone;
}

typedef struct { s16 p0, x, p4, y, p8, z; } HV;
typedef struct { u8 pad[0x6C]; u16 f6C; } A6C;
typedef struct { u8 pad[0x44]; u16 f44; } A44;
u8 f_ApplyActorGravityAndTerrain(Actor *a);
extern u16 D_800E7F00;
#define F6C (((A6C *)a)->f6C)
extern u8 D_80141AB4[];
extern u8 D_80141ABC[];
/* f_BreakBallOnWall, inlined */
static inline s32 inl_CA80_af9c(Actor *actor)
{
    u8 f = actor->contactSide;
    s32 v;

    if ((f & 0x80) || (f != 0 && (f & 1) == actor->mirrored)) {
        actor->flags = 2;
        actor->state = 2;
        actor->step = 0;
        if (actor->contactSide & 0x80) {
            actor->subState = 3;
        } else {
            actor->subState = 2;
            if (actor->mirrored == 0) {
                actor->hitAngle = (actor->unk60 + 0x800) >> 4;
            } else {
                actor->hitAngle = actor->unk60 >> 4;
            }
        }
        return 1;
    }
    return 0;
}
/* f_SpawnActorDustEffect, inlined */
static inline void inl_C8AC(Actor *actor, s32 k)
{
    HV v;

    if (k != 0) {
        s32 m;
        if (__builtin_abs(actor->speed) > 0x1800) {
            m = g_FrameCounter_u16 & 3;
        } else {
            m = g_FrameCounter_u16 & 0xF;
        }
        if (m != 0) {
            return;
        }
    }
    v.x = actor->x;
    v.y = actor->y + 0x50;
    v.z = actor->z;
    f_SpawnTransientEffectAtFixedPosition(0x502, &v, -0x32);
}
/* The small balls until Tomba rides them: a[5] 0 still, 1 pushed, 2 he is on it, 3 rolling by itself. */
void f_UpdateBallRiding(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[5]) {
    case 0:
        /* pushed */
        if (a[0x5E] & 8) {
            a[5] = 1;
            a[6] = 0;
            S16_AT(a, 0x42) = 0;
            U16_AT(a, 0x6A) = AS_U16(tomba->radius) + U16_AT(a, 0x80);
            break;
        }
        /* Subtype 2 looks round now and then, */
        if (a[3] == 2) {
            if (S16_AT(a, 0x40) == 0) {
                f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, D_80141AB4[D_80141ABC[S16_AT(a, 0xE)]]);
                U16_AT(a, 0xE) = (U16_AT(a, 0xE) + 1) & 0xF;
                if (U16_AT(a, 0xE) == 0) {
                    U16_AT(a, 0x40) = (rand() & 0x3F) + 0xA;
                }
            } else {
                U16_AT(a, 0x40) = U16_AT(a, 0x40) - 1;
            }
            /* and goes for Tomba when he is near: it becomes a 3. */
            if (!(AS_S16(tomba->appearanceFlags) & 0x8200) && f_TestActorCylinderOverlapWithRadius(tomba, a, 0x384) != 0 && S16_AT(a, 0x36) + 0x190 < g_TombaZ) {
                a[3] = 3;
                S16_AT(a, 0x44) = 0x1500;
                a[0x46] = 1;
                a[0xBE] = 0;
                f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, D_80141AB4[0]);
                break;
            }
        }
        if (a[6] == 0) {
            if (((s32 (*)())f_ApplyActorGravityAndTerrain)(a) != 0) {
                a[6] = 1;
            }
        }
        inl_CA80_af9c(a);
        break;
    case 1: /* It goes at Tomba's speed; after 31 frames he jumps on it. */
        if (a[6] == 0) {
            ((A44 *)a)->f44 = ((A44 *)tomba)->f44;
            U16_AT(a, 0x58) += (s16)((A44 *)tomba)->f44 >> 5;
            f_AdvanceActorAlongVelocity(a, 0);
            f_ResolveActorAreaPlanePositionAndDirection(a);
            inl_C8AC(a, 1);
            inl_C9E0(a);
            f_ApplyActorGravityAndTerrain(a);
            if (inl_CA80_af9c(a)) {
                break;
            }
            U16_AT(a, 0x42)++;
            if (S16_AT(a, 0x42) >= 0x1F) {
                S16_AT(a, 0x42) = 0;
                a[6]++;
                U16_AT(a, 0x6A) = AS_U16(tomba->radius) + U16_AT(a, 0x80);
                tomba->flags = 6;
                tomba->subState = 0x18;
                tomba->step = 0xA;
                tomba->subStep = 0;
                if (S16_AT(a, 0x44) < 0) {
                    a[0xBE] = 1;
                    S16_AT(a, 0x64) = 0;
                } else {
                    a[0xBE] = 0;
                    S16_AT(a, 0x64) = 0x800;
                }
            } else if (!(a[0x5E] & 8)) {
                /* no longer pushed: it goes on by itself */
                S16_AT(a, 0x42) = 0;
                a[5] = 3;
                if (S16_AT(a, 0x44) < 0) {
                    a[0xBE] = 1;
                } else {
                    a[0xBE] = 0;
                }
            }
        } else {
            /* For 16 frames he can still jump off. */
            U16_AT(a, 0x42)++;
            if (S16_AT(a, 0x42) >= 0x10) {
                a[6] = 0;
                a[5]++;
            } else if (f_IsJumpButtonPressed() != 0) {
                g_Tomba[0] = 1;
                tomba->subState = 2;
                tomba->step = 0;
                tomba->subStep = 0;
                a[5] = 3;
                a[6] = 0;
            }
            f_AccelerateBallFromInput(a);
            inl_C8AC(a, 1);
            f_MoveBallWithTomba(a);
        }
        break;
    case 2: /* He cannot get off: five fast presses free him. */
        {
        s32 t;
        s32 w;
        s32 x;
        s32 t2;
        f_AccelerateBallFromInput(a);
        inl_C8AC(a, 1);
        t = F6C + 1;
        F6C = t;
        x = t & 0xFF;
        w = x;
        x = x < 0x80;
        if (!x) {
            w = 0x80;
        }
        t2 = (t & ~0xFF) | w;
        F6C = t2;
        if (g_ButtonsPressedThisFrame & ((g_DashButton | 0xF0) | g_JumpButton | g_AttackButton)) {
            x = t2 & 0xFF;
            if (x < 0xA) {
                F6C = (t2 + 0x100) & ~0xFF;
                if ((s16)F6C >= 0x500) {
                    a[0x5F] = a[0xBE] + 2;
                }
            } else {
                F6C = 0;
            }
        }
        f_MoveBallWithTomba(a);
        }
        break;
    case 3: /* slower each frame */
        {
        s16 d = __builtin_abs(S16_AT(a, 0x44)) - 0x100;
        if (d <= 0) {
            d = 0;
        }
        if (a[0xBE] == 0) {
            S16_AT(a, 0x44) = d;
        } else {
            S16_AT(a, 0x44) = -d;
        }
        U16_AT(a, 0x58) += (s16)U16_AT(a, 0x44) >> 5;
        f_AdvanceActorAlongVelocity(a, 0);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        inl_C8AC(a, 1);
        inl_C9E0(a);
        f_ApplyActorGravityAndTerrain(a);
        if (inl_CA80_af9c(a)) {
            break;
        }
        if (S16_AT(a, 0x44) == 0) {
            a[5] = 0;
            a[6] = 0;
        }
        }
        break;
    }
}

/* f_BreakBallOnWall, inlined */
static inline s32 inl_CA80_92e2(Actor *actor)
{
    u8 f = actor->contactSide;
    s32 v;

    if ((f & 0x80) || (f != 0 && (f & 1) == actor->mirrored)) {
        actor->flags = 2;
        actor->state = 2;
        actor->step = 0;
        if (actor->contactSide & 0x80) {
            actor->subState = 3;
        } else {
            actor->subState = 2;
            if (actor->mirrored == 0) {
                actor->hitAngle = (actor->unk60 + 0x800) >> 4;
            } else {
                actor->hitAngle = actor->unk60 >> 4;
            }
        }
        return 1;
    }
    return 0;
}
void f_UpdateBallRollingFree(u8 *a)
{
    if (a[5] == 0) {
        U16_AT(a, 0x6A) = D_800E7F00 + U16_AT(a, 0x80);
        U16_AT(a, 0x44) += U16_AT(a, 0x62);
        if (a[0xBE] == 0) {
            U16_AT(a, 0x44) += 0x40;
            if (S16_AT(a, 0x44) < 0x1000) {
                S16_AT(a, 0x44) = 0x1000;
            }
        } else {
            U16_AT(a, 0x44) -= 0x40;
            if (S16_AT(a, 0x44) > -0x1000) {
                S16_AT(a, 0x44) = -0x1000;
            }
        }
        U16_AT(a, 0x58) += (s16)U16_AT(a, 0x44) >> 5;
        if (a[0x29] != 0) {
            f_AdvanceActorAlongVelocity(a, 0);
        } else {
            f_AdvanceActorAlongVelocity(a, 1);
        }
        f_ResolveActorAreaPlanePositionAndDirection(a);
        inl_C9E0(a);
        f_ApplyActorGravityAndTerrain(a);
        inl_C8AC(a, 1);
        inl_CA80_92e2(a);
    } else {
        s32 t;
        s16 lo;
        s32 w;
        s32 x;
        s32 t2;
        s32 c;
        u8 b;
        f_AccelerateBallFromInput(a);
        inl_C8AC(a, 1);
        t = F6C + 1;
        F6C = t;
        x = t & 0xFF;
        w = x;
        x = x < 0x80;
        if (!x) {
            w = 0x80;
        }
        t2 = (t & ~0xFF) | w;
        F6C = t2;
        if (g_ButtonsPressedThisFrame & ((g_DashButton | 0xF0) | g_JumpButton | g_AttackButton)) {
            x = t2 & 0xFF;
            if (x < 0xA) {
                F6C = (t2 + 0x100) & ~0xFF;
                if ((s16)F6C >= 0x500) {
                    a[0x5F] = a[0xBE] + 2;
                }
            } else {
                F6C = 0;
            }
        }
        f_MoveBallWithTomba(a);
    }
}

extern u8 D_80141AB4_u8;
extern u8 D_80141AB6;
#define BC_KICK(K) \
    a[5]++; \
    S16_AT(a, 0x4A) = U16_AT(a, 0x44) - (K); \
    U16_AT(a, 0x44) += (K); \
    if (S16_AT(a, 0x44) >= 0) { \
        S16_AT(a, 0x44) = 0; \
    } \
    S16_AT(a, 0x62) = 0; \
    a[0xBF] = 1;
/* f_BreakBallOnWall, inlined */
static inline s32 BcHit(Actor *actor)
{
    u8 f = actor->contactSide;

    if ((f & 0x80) || (f != 0 && (f & 1) == actor->mirrored)) {
        actor->flags = 2;
        actor->state = 2;
        actor->step = 0;
        if (actor->contactSide & 0x80) {
            actor->subState = 3;
        } else {
            actor->subState = 2;
            if (actor->mirrored == 0) {
                actor->hitAngle = (actor->unk60 + 0x800) >> 4;
            } else {
                actor->hitAngle = actor->unk60 >> 4;
            }
        }
        return 1;
    }
    return 0;
}
/* Balls that roll (only before the area is purified). subtype 0-2 are still until Tomba pushes them or, 2,
 * until he comes near; 3 rolls from the start; 4 the big one that falls from above. state 2: Tomba has hit
 * it. */
void f_UpdateBallActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s16 sv[6];
    u8 *p;
    s32 t;
    s32 d;

    switch (a[4]) {
    case 0:
        /* Purified: something else is left in their place. */
        if (g_PurifiedAreas & 0x10) {
            if (a[3] != 0) {
                p = f_AllocateActorRecordByType(3, 2, 0);
                if (p != 0) {
                    S32_AT(p, 0x1C) = (s32)f_UpdateKomaPigRanchActor;
                    p[2] = 0xD;
                    p[3] = 0;
                    p[0x46] = 1;
                    S16_AT(p, 0x2E) = U16_AT(a, 0x2E);
                    S16_AT(p, 0x32) = U16_AT(a, 0x32);
                    S16_AT(p, 0x36) = U16_AT(a, 0x36);
                    S32_AT(p, 0x10) = 0;
                    S32_AT(p, 0x14) = 0;
                    S16_AT(p, 0x54) = 0;
                    S16_AT(p, 0x56) = 0;
                    S16_AT(p, 0x58) = 0;
                }
            }
            a[4] = 3;
            break;
        }
        S16_AT(a, 0x80) = 0x64;
        S16_AT(a, 0x82) = 0xC8;
        S16_AT(a, 0x84) = 0x80;
        S16_AT(a, 0x44) = 0;
        a[0x46] = 0;
        S16_AT(a, 0x86) = 0x100;
        /* the model of each one */
        switch (a[3]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) != 0) {
                return;
            }
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, S16_AT(a, 0x86) - S16_AT(a, 0x84), 0, 0);
            break;
        case 1:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB6) != 0) {
                return;
            }
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, S16_AT(a, 0x86) - S16_AT(a, 0x84), 0, 0);
            break;
        case 2:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB4_u8) != 0) {
                return;
            }
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, S16_AT(a, 0x86) - S16_AT(a, 0x84), 0, 0);
            S16_AT(a, 0x40) = (rand() & 0x1F) + 0x1E;
            S16_AT(a, 0xE) = 0;
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB4_u8) != 0) {
                return;
            }
            /* which way it rolls */
            if (a[0xBE] == 0) {
                S16_AT(a, 0x44) = 0x1500;
            } else {
                S16_AT(a, 0x44) = -0x1500;
            }
            a[0x46] = 1;
            break;
        case 4:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) != 0) {
                return;
            }
            S16_AT(a, 0x42) = 0x1E;
            break;
        }
        a[0] = 1;
        a[4]++;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x62) = 0;
        S16_AT(a, 0x64) = 0;
        S16_AT(a, 0x66) = 0;
        S16_AT(a, 0x68) = 0;
        S16_AT(a, 0x6C) = 0;
        if (a[3] != 4) {
            S16_AT(a, 0x6A) = tomba->radius + U16_AT(a, 0x80);
        }
        break;
    case 1:
        a[1] = 0;
        /* its own movement */
        switch (a[3]) {
        case 0 ... 2:
            f_UpdateBallRiding(a);
            break;
        case 3:
            f_UpdateBallRollingFree(a);
            break;
        case 4: /* the big one: a[5] 0 rolls down, 1 pushed, 2 bounces, 3 falls */
            a[1] = 1;
            switch (a[5]) {
            case 0:
                if (S16_AT(a, 0x42) == 0) {
                    if ((g_FrameCounter_u16 % 20) == 0) {
                        f_PlaySoundEffect(0x86, 0, 0);
                    }
                    /* by where it is on the slope */
                    if (S16_AT(a, 0x36) < 0x3840) {
                        f_AccelerateReversedBallFromInput(a, 2);
                    } else {
                        f_AccelerateReversedBallFromInput(a, 0);
                    }
                    f_MoveBallWithTomba(a);
                    /* puffs behind it, more when it is fast */
                    if (a[0x29] != 0) {
                        t = S16_AT(a, 0x44);
                        if (t < 0) {
                            t = -t;
                        }
                        if (t > 0x1800) {
                            t = g_FrameCounter_u16 & 3;
                        } else {
                            t = g_FrameCounter_u16 & 0xF;
                        }
                        if (t == 0) {
                            sv[1] = U16_AT(a, 0x2E);
                            sv[3] = U16_AT(a, 0x32) + 0x50;
                            sv[5] = U16_AT(a, 0x36);
                            f_SpawnTransientEffectAtFixedPosition(0x502, sv, -0x32);
                        }
                    }
                    /* It hits Tomba: he is thrown. */
                    if (BcHit(a)) {
                        tomba->flags = 3;
                        tomba->state = 2;
                        tomba->subState = 2;
                        tomba->step = 0;
                        tomba->recoveryTimer = 0x78;
                        if (a[0xBE] == 0) {
                            tomba->hitAngle = (S16_AT(a, 0x60) + 0x800) >> 4;
                        } else {
                            tomba->hitAngle = U16_AT(a, 0x60) >> 4;
                        }
                    } else if (a[0] == 1) {
                        /* At the end of the slope Tomba can push it further. */
                        if (S16_AT(a, 0x36) < 0x2B5C) {
                            BC_KICK(0x2000)
                        } else {
                            t = S16_AT(a, 0x44);
                            if (t < 0) {
                                t = -t;
                            }
                            if (t >= 0x2E00 && (u16)(U16_AT(a, 0x36) - 0x2EE1) < 0x9C && S16_AT(a, 0x62) >= 0x100) {
                                BC_KICK(0x1000)
                            }
                        }
                    }
                } else {
                    U16_AT(a, 0x42)--;
                    f_ApplyActorGravityAndTerrain(a);
                }
                break;
            case 1:
                f_AccelerateReversedBallFromInput(a, 3);
                f_MoveBallAirborneWithTomba(a, 0);
                break;
            case 2:
                g_CameraUp = 1;
                a[0xBF] = 1;
                g_CameraState_u8Array[3]++;
                S16_AT(a, 0x4A) = -0x7800;
                a[0xBE] = 1;
                S16_AT(a, 0x44) = 0;
                a[5]++;
                sv[1] = U16_AT(a, 0x2E);
                sv[3] = U16_AT(a, 0x32) + 0x50;
                sv[5] = U16_AT(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(0x502, sv, -0x32);
                break;
            case 3:
                f_MoveBallAirborneWithTomba(a, 1);
                break;
            }
            break;
        }
        a[0x5E] = 0;
        a[0x5F] = 0;
        a[0x29] = 0;
        if (a[1] == 1) {
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
        } else if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        /* a[5] = what was done to it */
        switch (a[5]) {
        case 1: /* Tomba rides it for 16 frames, then he walks on it. */
            S16_AT(a, 0x56) = U16_AT(a, 0x60);
            switch (a[6]) {
            case 0:
                a[0] = 6;
                d = S16_AT(a, 0x32);
                S16_AT(a, 0x58) = 0;
                S16_AT(a, 0x64) = 0xC00;
                a[6]++;
                S16_AT(a, 0x6A) = __builtin_abs(tomba->y - d);
                /* the way he was going */
                if (tomba->speed == 0) {
                    if (tomba->facing == 0) {
                        S16_AT(a, 0x44) = 0x200;
                    } else {
                        S16_AT(a, 0x44) = -0x200;
                    }
                } else if (tomba->speed > 0) {
                    S16_AT(a, 0x44) = 0x200;
                } else {
                    S16_AT(a, 0x44) = -0x200;
                }
                if (S16_AT(a, 0x44) > 0) {
                    a[0xBE] = 0;
                } else {
                    a[0xBE] = 1;
                }
                S16_AT(a, 0x42) = 0;
            case 1:
                if (S16_AT(a, 0x42)++ >= 0x10) {
                    a[0] = 1;
                    a[4] = 1;
                    a[5] = 2;
                    a[6] = 0;
                    tomba->flags = 6;
                    tomba->subState = 0x18;
                    tomba->step = 0xB;
                    tomba->subStep = 0;
                    tomba->unk144 = 0;
                    tomba->interaction = 0;
                    f_SetTombaAnimationIfChanged(tomba, 2, 4);
                }
                f_AccelerateBallFromInput(a);
                f_MoveBallWithTomba(a);
                if ((g_FrameCounter_u16 % 20) == 0) {
                    f_PlaySoundEffect(0x86, 0, 0);
                }
                break;
            case 2:
                break;
            }
            break;
        case 11: /* It becomes an ice candy. */
            if (f_SpawnIceCandyPickup(a, 0, 0) != 0) {
                a[4] = 3;
                break;
            }
            a[5] = 2;
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            /* broken: the pieces fly to one side */
            switch (a[6]) {
            case 0:
                a[0xBE] = f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x60), 0);
                a[6]++;
                sv[1] = U16_AT(a, 0x2E);
                sv[3] = U16_AT(a, 0x32);
                sv[5] = U16_AT(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(0x506, sv, -0x32);
                if (a[5] != 3 && (a[3] & 3)) {
                    if (a[5] == 2) {
                        f_SpawnKomaPigRanchActor(a, a[0xBE], 1);
                    } else {
                        f_SpawnKomaPigRanchActor(a, a[0xBE], 0);
                    }
                    f_PlaySoundEffect(0x84, 0, 0);
                } else {
                    f_PlaySoundEffect(0x87, 0, 0);
                }
            case 1: /* It gets smaller until it is gone. */
                U16_AT(S32_AT(a, 0xC0), 0x3A) -= 0x100;
                if (U16_AT(S32_AT(a, 0xC0), 0x3A) <= 0x100) {
                    a[4] = 3;
                }
                break;
            }
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 f_SpawnBallActor(Actor *actor)
{
    u8 *q = (u8 *)&actor->unk60;
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == 0) {
        return 0;
    }
        *(void **)(p + 0x1C) = f_UpdateBallActor;
        p[2] = 0x1B;
        p[3] = 3;
        *(s16 *)(p + 0x2E) = actor->x;
        *(s16 *)(p + 0x32) = actor->y - 0x64;
        *(s16 *)(p + 0x36) = actor->z;
        p[0x2A] = actor->zone;
        *(s16 *)(p + 0x60) = actor->unk60;
        *(s16 *)(p + 0x56) = actor->unk60;
        p[0xBE] = q[2] & 1;
        f_SpawnTransientEffectAtFixedPosition(0x506, POS(actor), -0x32);
    return 1;
}

s32 f_SpawnBallActor_8012C724(Tomba *tomba) {
    s16 t;
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return 0;
    }
    VOIDP_AT(p, 0x1C) = f_UpdateBallActor;
    p[0x2] = 27;
    p[0x3] = 4;
    S16_AT(p, 0x2E) = tomba->x;
    S16_AT(p, 0x32) = tomba->y;
    S16_AT(p, 0x36) = tomba->z;
    p[0x2A] = tomba->zone;
    t = tomba->planeYaw;
    S16_AT(p, 0x6A) = 0;
    S16_AT(p, 0x56) = S16_AT(p, 0x60) = t;
    p[0xBE] = tomba->facing;
    return 1;
}

typedef struct { s16 a, x, pad, y, pad2, z; } V6;
void f_UpdateBallMelt(Actor *actor) {
    s16 v[8];
    switch (actor->step) {
    case 0:
        actor->animation &= 1;
        actor->step++;
        v[1] = actor->x;
        v[3] = actor->y;
        v[5] = actor->z;
        f_SpawnTransientEffectAtFixedPosition(0x506, v, -0x32);
        if ((actor->subtype & 0x7F) == 0xB) {
            f_SpawnKomaPigRanchActor(actor, 1 - actor->animation, 0);
        }
    case 1:
        *(u16 *)(actor->parts[0] + 0x3A) -= 0x100;
        if (*(u16 *)(actor->parts[0] + 0x3A) <= 0x100) {
            actor->state = 3;
        }
        break;
    }
}

/* Leaves dust behind the actor, more often when it is fast (k != 0). */
void f_SpawnActorDustEffect(Actor *actor, s32 k)
{
    HV v;

    if (k != 0) {
        s32 m;
        if (abs(actor->speed) > 0x1800) {
            m = g_FrameCounter_u16 & 3;
        } else {
            m = g_FrameCounter_u16 & 0xF;
        }
        if (m != 0) {
            return;
        }
    }
    v.x = actor->x;
    v.y = actor->y + 0x50;
    v.z = actor->z;
    f_SpawnTransientEffectAtFixedPosition(0x502, &v, -0x32);
}

void f_UpdateBallBlink(u8 *a, s32 k)
{
    if (k != 0) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, D_80141AB4[0]);
        return;
    }
    if (*(s16 *)(a + 0x40) != 0) {
        *(s16 *)(a + 0x40) -= 1;
        return;
    }
    f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, D_80141AB4[D_80141ABC[*(s16 *)(a + 0xE)]]);
    if ((*(s16 *)(a + 0xE) = (*(s16 *)(a + 0xE) + 1) & 0xF) == 0) {
        *(s16 *)(a + 0x40) = (rand() & 0x3F) + 0xA;
    }
}

u8 f_TestBallWallContact(Actor *actor)
{
    if (actor->contactSide == 0) {
        s16 v;
        if (actor->speed >= 0) {
            v = actor->radius;
        } else {
            v = -actor->radius;
        }
        if (f_ResolveActorRadialTerrainContact(actor, (s16)v, (s16)(actor->height - actor->heightOffset - 0x18), (s16)*(s16 *)((u8 *)&actor->unk60)) != 0) {
            actor->contactSide = actor->mirrored + 2;
        }
    }
    return actor->contactSide;
}

s32 f_BreakBallOnWall(void *arg0) {
    s32 var_v0;
    u8 temp_a1;

    temp_a1 = U8_AT(arg0, 0x5F);
    if ((temp_a1 & 0x80) || ((temp_a1 != 0) && ((temp_a1 & 1) == U8_AT(arg0, 0xBE)))) {
        S8_AT(arg0, 0) = 2;
        S8_AT(arg0, 4) = 2;
        S8_AT(arg0, 6) = 0;
        if (U8_AT(arg0, 0x5F) & 0x80) {
            S8_AT(arg0, 5) = 3;
        } else {
            S8_AT(arg0, 5) = 2;
            if (U8_AT(arg0, 0xBE) == 0) {
                var_v0 = (s32) (S16_AT(arg0, 0x60) + 0x800) >> 4;
            } else {
                var_v0 = (s32) ((u16) S16_AT(arg0, 0x60) >> 4);
            }
            S8_AT(arg0, 0x2B) = (s8) var_v0;
        }
        return 1;
    }
    return 0;
}

typedef struct { u8 pad[0x6C]; s16 h6C; } TS6C;
void f_CountButtonPressesToLeaveBall(u8 *a) {
    s32 v;
    s16 lo;
    s32 b;
    s16 w;

    v = U16_AT(a, 0x6C) + 1;
    S16_AT(a, 0x6C) = v;
    b = v & 0xFF;
    lo = b;
    if (b >= 0x80) {
        lo = 0x80;
    }
    w = v & -0x100;
    w |= lo;
    ((TS6C *)a)->h6C = w;
    if (g_ButtonsPressedThisFrame & (g_DashButton | 0xF0 | g_JumpButton | g_AttackButton)) {
        if ((w & 0xFF) < 0xA) {
            S16_AT(a, 0x6C) = (w + 0x100) & -0x100;
            if (S16_AT(a, 0x6C) >= 0x500) {
                a[0x5F] = a[0xBE] + 2;
            }
        } else {
            S16_AT(a, 0x6C) = 0;
        }
    }
}

extern u8 D_801415BC[];
extern u8 D_80141B0C[];
extern u8 D_80141B00[];
void f_StartKokkaBirdCarriedState(Actor *arg0);
void f_UpdateBlueKokkaBirdActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0x10, *(s32 *)(g + 0x50), D_801415BC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x58);
        actor->renderKind = 0xF;
        f_SetActorAnimationAndPart2Model(actor, 1, 0);
        f_ResetKokkaBirdAtPerch(actor);
        actor->unk64 = 0xC8;
        actor->unk66 = 0x5A;
        actor->scriptArg1 = 3;
        actor->scriptArg2 = 4;
        actor->state++;
        break;
    case 1:
        ((void (*)())f_QueueRenderUnlessNearSummit)(actor);
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode_u8 != 0) {
                break;
            }
            actor->unk7C = f_AdvanceActorSkeletalAnimation(actor);
            actor->unk4E = (actor->unk4E + D_80141B0C[S16_AT(actor, 0x7A)]) & 0xFFF;
            if (actor->unk7C == 1) {
                actor->unk4E = 0;
            }
            switch (actor->subState) {
            case 0:
                f_UpdateBlueKokkaBirdState1_0(actor);
                break;
            case 1:
                f_UpdateKokkaBirdTakeOff(actor);
                break;
            case 2:
                f_UpdateKokkaBirdPatrol(actor);
                break;
            case 3:
                f_UpdateKokkaBirdDescend(actor);
                break;
            case 4:
                f_UpdateKokkaBirdAttackTomba(actor);
                break;
            }
            actor->onGround = 0;
            actor->contactSide = 0;
            if (actor->active != 0 && D_80141B00[S16_AT(actor, 0x7A)] != 0 && *(u16 *)(actor->sequence + 4) == 1) {
                f_PlaySoundEffect(0x8F, 0, 0);
            }
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                f_UpdateKokkaBirdDefeated(actor);
            }
            break;
        case 1:
            f_StartKokkaBirdCarriedState(actor);
            break;
        case 11:
            if (f_SpawnIceCandyPickup(actor, 0, 0) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
        case 2:
        case 7:
        case 8:
            f_UpdateKokkaBirdHitReaction(actor);
            break;
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
            break;
        }
        f_DestroyActor(actor);
        break;
    }
}

extern u16 D_80141ACC[][3];
extern u8 D_800BF9C8;
void f_ResetKokkaBirdAtPerch(Actor *actor) {
    actor->flags = 1;
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->contactSide = 0;
    f_SetActorBoundsScaledByVariant(actor, 0x3C, 0x28, 0x3C);
    actor->x = D_80141ACC[actor->subtype][0];
    actor->y = D_80141ACC[actor->subtype][1];
    actor->z = D_80141ACC[actor->subtype][2];
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->behaviour = 0;
    actor->unk4E = 0;
    if (actor->variant == 0x1C) {
        s32 x = g_GroundYaw_u16;

        actor->mirrored = 1;
        actor->rotY = (x + 0x800) & 0xFFF;
    } else {
        s32 x = g_GroundYaw_u16;

        actor->mirrored = 0;
        actor->rotY = x & 0xFFF;
    }
    actor->unk6C = actor->rotY;
    if (actor->variant == 0x1C && D_800BF9C8 == 0) {
        actor->y -= 0x13C;
        U16_AT(actor, 0x70) = actor->y - 0xF0;
    } else {
        U16_AT(actor, 0x70) = actor->y - 0x190;
    }
    actor->unk6A = 0;
    actor->unk7E = 0;
}

void f_SetActorAnimationAndPart2Model(Actor *a, s32 anim, s32 blend);
void f_PickKokkaBirdIdleAction(Actor *arg0);
void f_UpdateBlueKokkaBirdState1_0(u8 *a)
{
    s32 v;

    f_ResolveActorAreaPlanePosition(a);
    f_ResolveActorFacingTerrainContact(a, *(s16 *)(a + 0x64), 0);
    *(s16 *)(a + 0x32) += *(u16 *)(a + 0x4A);
    if (a[0x29] == 0 && f_ProbeActorTerrainAlongFacing(a, 0, *(s16 *)(a + 0x66)) == 0) {
        f_SetActorAnimationAndPart2Model(a, 0, 0);
        a[5] = 1;
        a[6] = 0;
        *(s16 *)(a + 0x72) = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        f_PickKokkaBirdIdleAction(a);
        break;
    case 1:
        if (a[1] && *(s16 *)(a + 0x42) && *(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
            v = g_TombaZone;
            *(s16 *)(a + 0x42) = 0;
            if (v >= *(s16 *)(a + 0x74) && v <= *(s16 *)(a + 0x76)) {
                f_PlaySoundEffect(0x90, 0, 0);
            }
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateKokkaBirdTakeOff(u8 *a) {
    f_BobActorVertically(a);
    switch (a[6]) {
    case 0:
        if (a[2] == 0x1C && D_800BF9C8 == 0) {
            S16_AT(a, 0x40) = 0xF0;
        } else {
            S16_AT(a, 0x40) = 0x190;
        }
        S16_AT(a, 0x4A) = -0x100;
        S16_AT(a, 0x44) = 0x600;
        S16_AT(a, 0x70) = U16_AT(a, 0x32) - U16_AT(a, 0x40);
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        f_ResolveActorAreaPlanePosition(a);
        if ((s16)f_MoveKokkaBirdVertically(a, 0x1400) != 0) {
            if (S16_AT(a, 0x72) != 0) {
                S16_AT(a, 0x40) = 0xF;
                a[5] = 4;
                a[6] = 0;
                a[7] = 0;
            } else {
                f_SetActorAnimationAndPart2Model(a, 0xA, 8);
                S16_AT(a, 0x40) = 0x1E;
                S16_AT(a, 0x42) = 1;
                a[6]++;
            }
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            if ((s16)f_ClassifyTombaDistance(a, 0) != 0) {
                S16_AT(a, 0x40) = 0xF;
                a[5] = 4;
                a[6] = 0;
                a[7] = 0;
            } else if ((rand() & 0xF) >= 6) {
                a[5] = 2;
                a[6] = 0;
            } else if (S16_AT(a, 0x42) != 0) {
                S16_AT(a, 0x40) = 0x3C;
                U16_AT(a, 0x42)--;
                break;
            } else {
                S16_AT(a, 0x40) = 0x1E;
                if (a[2] == 0x1C) {
                    a[6]++;
                } else {
                    a[6] = 4;
                }
            }
            f_SetActorAnimationAndPart2Model(a, 0, 4);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 3;
            a[6] = 0;
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            if ((s16)f_ClassifyTombaDistance(a, 1) != 0) {
                a[5] = 3;
                a[6] = 0;
            } else {
                f_SetActorAnimationAndPart2Model(a, 0xA, 8);
                S16_AT(a, 0x40) = 0x1E;
                S16_AT(a, 0x42) = 1;
                a[6] = 2;
            }
        }
        break;
    }
}

typedef struct { s16 f0; u16 f2; s16 f4; } T6;
extern T6 D_80141AE0[];
s32 f_IsTombaAwayFromKokkaBird();
void f_SetActorAnimationAndPart2Model(Actor *a, s32 anim, s32 blend);
void f_BobActorVertically(Actor *arg0);
s32 f_TurnActorAround(Actor *a);
s32 f_StepActorAlongVelocity();
s32 f_ClassifyTombaDistance();
static inline void d424_next(Actor *actor)
{
    actor->timer = 0x1E;
    actor->step++;
    f_SetActorAnimationAndPart2Model(actor, 0xA, 8);
}
/* A flying creature goes from one side of its area to the other: a[6] 0 choose where, 1 turn, 2 fly, 3 rest,
 * 4 turn at the end. */
void f_UpdateKokkaBirdPatrol(u8 *a)
{
    s16 dx;
    s16 dz;
    s32 f;

    /* Tomba comes to its plane: go there. */
    if (a[2] != 0x1C && f_IsTombaAwayFromKokkaBird() != 0) {
        a[0x2A] = 0x11;
        f_ResetKokkaBirdAtPerch(a);
        S16_AT(a, 0x6E) = 0;
        f_SetActorAnimationAndPart2Model(a, 1, 8);
        S16_AT(a, 0x40) = 0x1E;
        S16_AT(a, 0x4A) = 8;
        S16_AT(a, 0x42) = 0;
        a[5] = 0;
        a[6] = 1;
        S16_AT(a, 0x72) = 0;
        return;
    }
    f_BobActorVertically(a);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    S16_AT(a, 0x60) = g_GroundYaw;
    switch (a[6]) {
    case 0:
        /* back to its place, */
        if (S16_AT(a, 0x6E) != 0) {
            s32 x0 = (u16)D_80141AE0[a[3]].f0;
            s32 z0 = (u16)D_80141AE0[a[3]].f4;
            dx = x0 - U16_AT(a, 0x2E);
            dz = z0 - U16_AT(a, 0x36);
            if (f_TestWrappedAngleSide((s16)-ratan2(dz, dx), g_GroundYaw, 1) != 0) {
                S16_AT(a, 0x6C) = g_GroundYaw & 0xFFF;
            } else {
                S16_AT(a, 0x6C) = (g_GroundYaw + 0x800) & 0xFFF;
            }
            S16_AT(a, 0x40) = SquareRoot0(dx * dx + dz * dz);
        } else {
            /* or one way or the other at random */
            if (rand() & 1) {
                S16_AT(a, 0x40) = 0x140;
            } else {
                S16_AT(a, 0x40) = 0x280;
            }
            if (a[2] == 0x1C || (rand() & 1)) {
                S16_AT(a, 0x6C) = U16_AT(a, 0x56) & 0xFFF;
            } else {
                S16_AT(a, 0x6C) = (U16_AT(a, 0x56) + 0x800) & 0xFFF;
            }
        }
        S16_AT(a, 0x42) = 0xC;
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        dx = ((s16 (*)())f_TurnActorAround)(a);
        if (dx == 0) {
            break;
        }
        if (dx & 1) {
            a[0xBE] ^= 1;
        }
        if (a[0xBE] != 0) {
            S16_AT(a, 0x44) = -0xC00;
        } else {
            S16_AT(a, 0x44) = 0xC00;
        }
        a[7] = 0;
        a[6]++;
        break;
    case 2: /* fly until it is there or touches something */
        if (a[0xBE] != 0) {
            f = (u16)g_GroundYaw + 0x800;
        } else {
            f = (u16)g_GroundYaw;
        }
        do { S16_AT(a, 0x56) = f & 0xFFF; } while (0);
        f_StepActorAlongVelocity(a, 1);
        U16_AT(a, 0x40) -= U16_AT(a, 0x42);
        if (S16_AT(a, 0x40) < 0 || f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x64), 0) != 0) {
            if (S16_AT(a, 0x6E) != 0 && a[2] == 0x1C) {
                S16_AT(a, 0x6E) = 0;
                if (a[0xBE] == 0) {
                    a[6] = 4;
                    a[7] = 0;
                    U16_AT(a, 0x6C) = U16_AT(a, 0x56) - 0x800;
                } else {
                    a[5] = 3;
                    a[6] = 0;
                }
            } else {
                d424_next(a);
            }
        }
        break;
    case 3: /* Tomba near: attack (a[5] = 4) */
        if (--S16_AT(a, 0x40) != 0) {
            break;
        }
        f_SetActorAnimationAndPart2Model(a, 0, 4);
        if ((s16)f_ClassifyTombaDistance(a, 0) != 0) {
            S16_AT(a, 0x40) = 0xF;
            a[5] = 4;
            a[6] = 0;
            a[7] = 0;
        } else {
            a[6] = 0;
            U16_AT(a, 0x6E) ^= 1;
        }
        break;
    case 4:
        if ((s16)f_TurnActorAround(a) != 0) {
            a[5] = 3;
            a[6] = 0;
            a[0xBE] ^= 1;
        }
        break;
    }
}

void f_UpdateKokkaBirdDescend(Actor *actor) {
    s32 r;
    f_BobActorVertically(actor);
    switch (actor->step) {
    case 0:
        f_SetActorAnimationAndPart2Model(actor, 8, 4);
        if (actor->unk6E != 0) {
            U16_AT(actor, 0x70) = D_80141AE0[actor->subtype].f2 - 0x190;
            actor->timer = U16_AT(actor, 0x70) - actor->y;
        } else {
            actor->timer = D_80141AE0[actor->subtype].f2 - actor->y;
        }
        actor->velY = 0x100;
        actor->speed = 0x600;
        actor->subStep = 0;
        actor->step++;
        break;
    case 1:
        f_ResolveActorAreaPlanePosition(actor);
        r = (s16)f_MoveKokkaBirdVertically(actor, 0x1400);
        if (r == 1) {
            actor->unk6E = 0;
            f_SetActorAnimationAndPart2Model(actor, 1, 8);
            actor->timer = 0x1E;
            actor->timer2 = 0;
            actor->velY = 8;
            actor->subState = 0;
            actor->step = 1;
            actor->scriptCommand = 0;
        } else if (r == 2) {
            if (actor->unk6E != 0) {
                actor->unk6E = 0;
                f_SetActorAnimationAndPart2Model(actor, 0xA, 8);
                actor->timer = 0x1E;
                actor->timer2 = 1;
                actor->subState = 1;
                actor->step = 2;
            } else {
                actor->velY = -0x100;
                actor->scriptCommand = 0;
                actor->speed = 0x600;
                actor->subState = 1;
                actor->step = 1;
                actor->subStep = 0;
                actor->timer = actor->y - U16_AT(actor, 0x70);
            }
        }
        break;
    }
}

s32 f_TurnActorAround(Actor *a);
void f_BobActorVertically(Actor *arg0);
s32 f_MoveKokkaBirdVertically(Actor *a, s32 lim);
s32 f_AimKokkaBirdAtTomba(Actor *a);
void f_StartKokkaBirdDive(Actor *a);
s32 f_StepActorAlongVelocity();
void f_SetActorAnimationAndPart2Model(Actor *a, s32 anim, s32 blend);
s32 f_PullTombaToKokkaBird(Actor *a);
void f_HoldTombaUnderKokkaBird(Actor *a);
void f_SetActorBoundsScaledByVariant();
s32 f_HasTombaStruggledFree(Actor *a);
/* A flying creature attacks Tomba: turn, climb, aim, dive; if it catches him (a[0x5E] = 2) it carries him up
 * and drops him; then back to its height. */
void f_UpdateKokkaBirdAttackTomba(u8 *a)
{
    s32 f = 0;
    s16 t;
    s32 d;

    switch (a[6]) {
    case 0: /* turn towards him */
        f = f_TurnActorAround(a);
        if ((s16)f == 0) {
            break;
        }
        if (f & 1) {
            a[0xBE] ^= 1;
        }
        S16_AT(a, 0x40) = 0xF0;
        S16_AT(a, 0x4A) = -0x100;
        S16_AT(a, 0x44) = 0xC00;
        a[7] = 0;
        a[6]++;
        break;
    case 1: /* climb */
        f_BobActorVertically(a);
        f_ResolveActorAreaPlanePosition(a);
        if ((s16)f_MoveKokkaBirdVertically(a, 0x2800) == 0) {
            break;
        }
        f_AimKokkaBirdAtTomba(a);
        if (a[2] == 0x1C) {
            S16_AT(a, 0x70) = U16_AT(a, 0x32);
        }
        a[7] = 0;
        a[6]++;
        break;
    case 2: /* look at him again: dive at once, or after 15 frames */
        f_BobActorVertically(a);
        f = f_TurnActorAround(a);
        if ((s16)f == 0) {
            break;
        }
        if (f & 1) {
            a[0xBE] ^= 1;
            f_StartKokkaBirdDive(a);
            a[6] = 4;
            a[7] = 0;
        } else {
            S16_AT(a, 0x42) = 0xF;
            a[6]++;
        }
        S16_AT(a, 0x44) = 0x2000;
        break;
    case 3:
        f_BobActorVertically(a);
        if (--S16_AT(a, 0x42) != 0) {
            break;
        }
        f_StartKokkaBirdDive(a);
        a[7] = 0;
        a[6]++;
        break;
    case 4: /* the dive, faster and faster */
        if (g_Tomba_appearanceFlags & 0x8200) {
            a[0x5E] = 0;
        }
        S16_AT(a, 0x44) += 0x40;
        if (S16_AT(a, 0x44) >= 0x2800) {
            S16_AT(a, 0x44) = 0x2800;
        }
        U16_AT(a, 0x58) += U16_AT(a, 0x52);
        /* its angle reaches the one it aimed at */
        if (S16_AT(a, 0x52) > 0) {
            if (S16_AT(a, 0x58) >= S16_AT(a, 0x6A)) {
                S16_AT(a, 0x58) = S16_AT(a, 0x6A);
            }
        } else if (S16_AT(a, 0x52) < 0) {
            if (S16_AT(a, 0x6A) >= S16_AT(a, 0x58)) {
                S16_AT(a, 0x58) = S16_AT(a, 0x6A);
            }
        }
        f_StepActorAlongVelocity(a, 0);
        f_ResolveActorAreaPlanePosition(a);
        U16_AT(a, 0x40) -= S16_AT(a, 0x44) >> 8;
        /* far enough, or it touches something */
        if (S16_AT(a, 0x40) < 0 || a[0x5E] == 2 || a[0x5F] != 0 || f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x64), 0) != 0 || f_ProbeActorTerrainAlongFacing(a, 0, S16_AT(a, 0x66)) == 1) {
            /* It has got Tomba. */
            if (a[0x5E] == 2) {
                f_SetActorAnimationAndPart2Model(a, 8, 0);
                a[6] = 7;
                a[7] = 0;
                U16_AT(a, 0x66) += 0x10E;
            } else {
                f_SetActorAnimationAndPart2Model(a, 0, 4);
                a[6]++;
            }
            if (S16_AT(a, 0x6A) > 0) {
                S16_AT(a, 0x52) = -0x80;
            } else if (S16_AT(a, 0x6A) < 0) {
                S16_AT(a, 0x52) = 0x80;
            } else {
                S16_AT(a, 0x52) = 0;
            }
        }
        break;
    case 5: /* slow down and pull up */
    case 7:
        S16_AT(a, 0x44) -= 0x200;
        if (S16_AT(a, 0x44) <= 0x800) {
            S16_AT(a, 0x44) = 0x800;
            f |= 1;
        }
        U16_AT(a, 0x6A) += U16_AT(a, 0x52);
        if (S16_AT(a, 0x52) > 0) {
            if (S16_AT(a, 0x6A) >= 0) {
                S16_AT(a, 0x6A) = 0;
                f |= 2;
            }
        } else if (S16_AT(a, 0x52) < 0) {
            /* up again, towards the horizontal */
            if (S16_AT(a, 0x6A) <= 0) {
                S16_AT(a, 0x6A) = 0;
                f |= 2;
            }
        }
        S16_AT(a, 0x4A) = rsin(S16_AT(a, 0x6A)) >> 4;
        t = -rcos(S16_AT(a, 0x6A)) >> 8;
        S16_AT(a, 0x48) = (-rcos(S16_AT(a, 0x56)) * t) >> 8;
        S16_AT(a, 0x4C) = (rsin(S16_AT(a, 0x56)) * t) >> 8;
        if (a[0x5E] == 0) {
            S16_AT(a, 0x58) = U16_AT(a, 0x6A);
        }
        f_StepActorAlongVelocity(a, 0);
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x64), 0);
        f_ProbeActorTerrainAlongFacing(a, 0, S16_AT(a, 0x66));
        /* carrying him */
        if (a[0x5E] == 2) {
            if (a[6] == 5) {
                a[6] = 7;
                a[7] = 0;
                U16_AT(a, 0x66) += 0x10E;
            } else if (a[6] == 7) {
                switch (a[7]) {
                case 0:
                    if (f_PullTombaToKokkaBird(a) != 0) {
                        a[7]++;
                    }
                    break;
                case 1:
                    f_HoldTombaUnderKokkaBird(a);
                    break;
                }
            }
        }
        /* slow and horizontal: back to its height */
        if ((f & 3) != 3) {
            break;
        }
        d = U16_AT(a, 0x32) - U16_AT(a, 0x70);
        S16_AT(a, 0x40) = d;
        if ((s16)d >= 0) {
            S16_AT(a, 0x4A) = -0x100;
        } else {
            S16_AT(a, 0x40) = -d;
            S16_AT(a, 0x4A) = 0x100;
        }
        if (a[0x5E] != 2) {
            f_SetActorAnimationAndPart2Model(a, 0, 4);
            f_SetActorBoundsScaledByVariant(a, -1, -1, 0x3C);
            a[0x5E] = 0;
        }
        a[7] = 0;
        a[6]++;
        break;
    case 8: /* Tomba gets free, or it drops him. */
        if (f_HasTombaStruggledFree(a) != 0) {
            g_Tomba[5] = 0x18;
            g_Tomba[6] = 3;
            U16_AT(a, 0x66) -= 0x10E;
            f_SetActorAnimationAndPart2Model(a, 0, 4);
            f_SetActorBoundsScaledByVariant(a, -1, -1, 0x3C);
            a[0] = 1;
            a[0x5E] = 0;
            a[6] = 6;
        } else {
            f_HoldTombaUnderKokkaBird(a);
        }
    case 6: /* back to its height; then it wanders again */
        f_BobActorVertically(a);
        f_ResolveActorAreaPlanePosition(a);
        if ((s16)f_MoveKokkaBirdVertically(a, 0x2800) == 0) {
            break;
        }
        if (a[0x5E] == 2) {
            g_Tomba[5] = 0x18;
            g_Tomba[6] = 2;
            f_SetActorAnimationAndPart2Model(a, 0, 4);
            U16_AT(a, 0x66) -= 0x10E;
            f_SetActorBoundsScaledByVariant(a, -1, -1, 0x3C);
            a[0x5E] = 0;
        }
        a[0] = 1;
        S16_AT(a, 0x6E) = 1;
        a[5] = 2;
        a[6] = 0;
        break;
    }
}

void f_SetActorAnimationAndPart2Model(Actor *a, s32 anim, s32 blend);
static inline void e0a8_aim(Actor *actor)
{
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->unk60 = g_GroundYaw_u16;
    if (f_TestWrappedAngleSide(actor->unk6C, actor->unk60, 1) != 0) {
        actor->mirrored = 0;
    } else {
        actor->mirrored = 1;
    }
    actor->unk6C &= 0xFFF;
    actor->rotY &= 0xFFF;
    if (actor->unk50 > 0) {
        actor->timer = actor->unk6C - actor->rotY;
    } else {
        actor->timer = actor->rotY - actor->unk6C;
    }
    if (actor->timer < 0) {
        actor->timer += 0x1000;
    }
}
static inline void e0a8_hop(Actor *actor)
{
    f_SetActorBoundsScaledByVariant(actor, -1, 0x42, 0x5A);
    if (rand() & 1) {
        actor->unk50 = 0x100;
    } else {
        actor->unk50 = -0x100;
    }
    actor->unk52 = 0x80;
}
static inline void e0a8_done(Actor *actor)
{
    f_SetActorAnimationAndPart2Model(actor, 0, 8);
    actor->flags = 1;
    f_SetActorBoundsScaledByVariant(actor, -1, 0x28, 0x3C);
    actor->speed = 0x1400;
    actor->velY = -0x100;
    actor->subState = 4;
    actor->step = 6;
    actor->state = 1;
    actor->renderMode = 0;
    S16_AT(actor, 0x78) = 0;
    actor->subStep = 0;
    actor->tintCode &= 0xBF;
    actor->timer = actor->y - U16_AT(actor, 0x70);
}
/* A flying creature that has been hit: it falls spinning, lies for up to 100 frames, and gets up. a[7]: 0
 * falling, 1 on the ground, 2 time is up. */
void f_UpdateKokkaBirdDefeated(u8 *a)
{
    s32 f = 0;
    s32 st = a[6];

    switch (st) {
    case 0:
        a[0x2B] = 0;
        a[0x5E] = 0;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x91, 0, 0);
        }
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC8), -0x32, 0);
            a[0x1B] |= 0x40;
        }
        S16_AT(a, 0x42) = 0x64;
        a[6]++;
        if (S16_AT(a, 0x58) > 0) {
            S16_AT(a, 0x58) = U16_AT(a, 0x58) & 0xFFF;
        }
        f_ResolveActorAreaPlanePosition(a);
        /* near the ground it does not spin */
        if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U16_AT(a, 0x66) + 0x32)) == 1) {
            f_SetActorAnimationAndPart2Model(a, 5, 4);
            S16_AT(a, 0x52) = 0;
            S16_AT(a, 0x40) = 0;
            a[7] = 1;
        } else {
            f_SetActorAnimationAndPart2Model(a, 6, 0);
            a[7] = 0;
            e0a8_hop(a);
        }
        S16_AT(a, 0x4A) = 0x10;
        /* the tint by its kind */
        if (a[5] == 5) {
            if (a[2] == 0x1C) {
                f_SetActorRenderTint(a, 0xFF, 0, 0x77);
            } else {
                f_SetActorRenderTint(a, 0x81, 0x80, 0x80);
            }
        }
        break;
    case 1:
        U16_AT(a, 0x58) -= 0x100;
        f_ResolveActorAreaPlanePosition(a);
        U16_AT(a, 0x32) += U16_AT(a, 0x4A);
        f_ResolveActorRadialTerrainContact(a, S16_AT(a, 0x64), 0, S16_AT(a, 0x60));
        /* falling */
        switch (a[7]) {
        case 0:
            if (S16_AT(a, 0x58) < -0x400) {
                U16_AT(a, 0x56) += U16_AT(a, 0x50);
                if (S16_AT(a, 0x58) < -0xBFF) {
                    S16_AT(a, 0x58) = -0xC00;
                }
            }
            if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, S16_AT(a, 0x66)) == 1) {
                f_SetActorAnimationAndPart2Model(a, 5, 4);
                e0a8_aim(a);
                S16_AT(a, 0x52) = 0;
                S16_AT(a, 0x40) = S16_AT(a, 0x40) >> 8;
                U16_AT(a, 0x58) &= 0xFFF;
                a[7]++;
            }
            if (--S16_AT(a, 0x42) == 0) {
                e0a8_aim(a);
                a[7] = 2;
                S16_AT(a, 0x40) = S16_AT(a, 0x40) >> 8;
                U16_AT(a, 0x58) &= 0xFFF;
            }
            break;
        case 1: /* bit 0 = level again, bit 1 = turned the right way */
            if (S16_AT(a, 0x58) <= 0) {
                S16_AT(a, 0x58) = 0;
                f = 1;
            }
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x40)--;
                U16_AT(a, 0x56) += U16_AT(a, 0x50);
            } else {
                f |= 2;
            }
            if (S16_AT(a, 0x42) == 0) {
                if ((f & 3) == 3) {
                    e0a8_done(a);
                    break;
                }
            } else {
                S16_AT(a, 0x42)--;
            }
            /* No ground any more: it falls again. */
            if (a[0x29] == 0 && f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84))) != 1) {
                f_SetActorAnimationAndPart2Model(a, 6, 0);
                e0a8_hop(a);
                a[7] = 0;
            }
            break;
        case 2:
            if (S16_AT(a, 0x58) <= 0) {
                S16_AT(a, 0x58) = 0;
                f = 1;
            }
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x40)--;
                U16_AT(a, 0x56) += U16_AT(a, 0x50);
            } else {
                f |= 2;
            }
            if ((f & 3) == 3) {
                e0a8_done(a);
            }
            break;
        }
        break;
    }
    f_AdvanceActorSkeletalAnimation(a);
}

void f_UpdateKokkaBirdHitReaction(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->behaviour = 0;
        actor->tintCode &= 0xBF;
        if (actor->active != 0) {
            f_PlaySoundEffect(0x91, 0, 0);
        }
        f_SetActorAnimationAndPart2Model(actor, 4, 0);
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 0)) {
            actor->velX = -rcos(actor->rotY) >> 4;
            actor->velZ = rsin(actor->rotY) >> 4;
        } else {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        if (actor->subState == 8) {
            if (actor->variant == 0x1C) {
                f_SetActorRenderTint(actor, 0xFF, 0, 0x77);
            } else {
                f_SetActorRenderTint(actor, 0x81, 0x80, 0x80);
            }
        }
        actor->step++;
        break;
    case 1:
        f_StepActorAlongVelocity(actor, 0);
        actor->rotZ += 0x180;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x5A, 0x5A)) {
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

s32 f_ClassifyTombaDistance(Actor *actor, s32 b) {
    s16 dx;
    s16 dz;
    s32 d;
    s32 k;
    s32 r;
    if ((g_Tomba_appearanceFlags & 0x8200) || g_TombaZone < actor->scriptArg1 || actor->scriptArg2 < g_TombaZone || (u16)(g_TombaY_u16 - actor->y + 0xF0) >= 0x4D9) {
    ret0:
        return 0;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    d = dx * dx + dz * dz;
    if (f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->unk6C, 0)) {
        actor->unk6C = (actor->unk6C + 0x800) & 0xFFF;
    }
    if (d > 0x190000) {
        goto ret0;
    }
    k = 6;
    if (d > 0x64000) {
        k = 12;
    }
    if (b == 0) {
        r = (rand() & 0xF) <= k;
    } else {
        r = 1;
    }
    return r;
}

void f_SetActorAnimationAndPart2Model(Actor *a, s32 anim, s32 blend);
void f_SetActorBoundsScaledByVariant();
void f_StartKokkaBirdDive(Actor *actor)
{
    if (actor->variant == 0x1C && g_TombaY_s16 - 0x82 > actor->y + 0x64 && (rand() & 1)) {
        f_SetActorAnimationAndPart2Model(actor, 7, 4);
        if (!(g_Tomba_appearanceFlags & 0x8200)) {
            actor->behaviour = 1;
        }
        actor->unk52 = 0;
        f_SetActorBoundsScaledByVariant(actor, -1, -1, 0x5A);
    } else {
        f_SetActorAnimationAndPart2Model(actor, 9, 4);
        if (actor->rotZ < actor->unk6A) {
            actor->unk52 = 0x20;
        } else if (actor->rotZ > actor->unk6A) {
            actor->unk52 = -0x20;
        } else {
            actor->unk52 = 0;
        }
    }
    f_PlaySoundEffect(0x90, 0, 0);
    f_AimKokkaBirdAtTomba(actor);
}

s32 f_MoveKokkaBirdVertically(Actor *actor, s32 lim) {
    switch (actor->subStep) {
    case 0:
        if (actor->speed >= (s16)lim) {
            actor->speed = lim;
            actor->subStep++;
        }
    case 1:
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->unk60 = g_GroundYaw_u16;
        POS_Y(actor) += actor->velY * actor->speed;
        f_ResolveActorFacingTerrainContact(actor, actor->unk64, 0);
        if (actor->velY > 0) {
            if (actor->onGround & 1) {
                return 1;
            }
            if (f_ProbeActorTerrainAlongFacing(actor, 0, actor->unk66) == 1) {
                return 1;
            }
        } else {
            if (actor->onGround & 0x80) {
                return 1;
            }
            if (f_SnapActorToTerrainAlongFacing(actor, 0, (s16)-actor->unk66) != 0) {
                return 1;
            }
        }
        actor->timer -= actor->speed >> 8;
        if (actor->timer < 0) {
            return 2;
        }
        break;
    }
    return 0;
}

s32 f_AimKokkaBirdAtTomba(Actor *actor) {
    s32 dy;
    s16 dz;
    s16 dx;
    s32 d;
    s32 h;
    s16 s;
    s16 t;
    u16 rs_l2 = g_TombaX_u16;
    dy = g_TombaY_u16 - AS_U16(actor->y) - 0x64;
    dz = g_TombaZ_u16 - AS_U16(actor->z);
    dx = rs_l2 - AS_U16(actor->x);
    if (f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->unk6C, 0)) {
        actor->unk6C = (AS_U16(actor->unk6C) + 0x800) & 0xFFF;
    }
    if (f_TestWrappedAngleSide(actor->rotY, actor->unk6C, 1)) {
        d = dx * dx + dz * dz;
        h = SquareRoot0(d);
    } else {
        d = 0;
        h = 0;
    }
    actor->timer = SquareRoot0(d + (s16)dy * (s16)dy);
    if (actor->behaviour != 0) {
        dy -= 0x82;
    } else {
        dy += 0x64;
    }
    t = ratan2((s16)dy, (s16)h);
    actor->unk6A = t;
    actor->velY = rsin(t) >> 4;
    s = -rcos(actor->unk6A) >> 8;
    actor->velX = (-rcos(actor->unk6C) * s) >> 8;
    actor->velZ = (rsin(actor->unk6C) * s) >> 8;
    return 1;
}

extern u8 g_Tomba_facing;
s32 f_PullTombaToKokkaBird(Actor *actor) {
    s16 k;
    s32 dx;
    s32 dy;
    s32 dz;
    Tomba *tomba;
    s32 d;
    s32 len;
    s32 r;
    s32 tx, ty, tz;
    if (g_Tomba_facing != 0) {
        k = (actor->mirrored == 0) << 6;
    } else {
        k = -0x20;
        if (actor->mirrored != 0) {
            k = 0x40;
        }
    }
    tomba = g_Tomba;
    POS_X(tomba) += actor->velX * actor->speed;
    POS_Y(tomba) += S16_AT(actor, 0x4A) * actor->speed;
    POS_Z(tomba) += S16_AT(actor, 0x4C) * actor->speed;
    dx = actor->x - ((rcos(S16_AT(actor, 0x56)) * k) >> 12) - tomba->x;
    dy = actor->y - tomba->y + 0xDC;
    dz = actor->z + ((rsin(S16_AT(actor, 0x56)) * k) >> 12) - tomba->z;
    d = dx * dx + dy * dy + dz * dz;
    if (d < 0x9C4) {
        f_HoldTombaUnderKokkaBird(actor);
        return 1;
    }
    d = SquareRoot0(d);
    tx = (dx << 20) / d;
    ty = (dy << 20) / d;
    tz = (dz << 20) / d;
    POS_X(tomba) += tx;
    POS_Y(tomba) += ty;
    POS_Z(tomba) += tz;
    return 0;
}

void f_BobActorVertically(Actor *actor) {
    POS_Y(actor) = (s32) (POS_Y(actor) - (rsin(actor->unk4E) << 6));
}

void f_TurnKokkaBirdTowardTarget(u8 *a)
{
    u16 t;

    if (f_TestWrappedAngleSide(*(s16 *)(a + 0x6C), g_GroundYaw, 1) != 0) {
        a[0xBE] = 0;
    } else {
        a[0xBE] = 1;
    }
    *(s16 *)(a + 0x6C) &= 0xFFF;
    t = *(u16 *)(a + 0x56) & 0xFFF;
    *(u16 *)(a + 0x56) = t;
    if (*(s16 *)(a + 0x50) > 0) {
        *(s16 *)(a + 0x40) = *(u16 *)(a + 0x6C) - t;
    } else {
        *(s16 *)(a + 0x40) = t - *(u16 *)(a + 0x6C);
    }
    if (*(s16 *)(a + 0x40) < 0) {
        *(s16 *)(a + 0x40) += 0x1000;
    }
    *(s16 *)(a + 0x40) = *(s16 *)(a + 0x40) >> 8;
    *(s16 *)(a + 0x58) &= 0xFFF;
}

void f_StartKokkaBirdFlight(Actor *actor)
{
    s32 one = 1;
    f_SetActorAnimationAndPart2Model(actor, 0, 8);
    actor->flags = one;
    f_SetActorBoundsScaledByVariant(actor, -1, 0x28, 0x3C);
    actor->speed = 0x1400;
    actor->velY = -0x100;
    actor->subState = 4;
    actor->step = 6;
    actor->state = one;
    actor->renderMode = 0;
    S16_AT(actor, 0x78) = 0;
    actor->subStep = 0;
    actor->tintCode &= 0xBF;
    actor->timer = actor->y - S16_AT(actor, 0x70);
}

void f_StartKokkaBirdCarriedState(Actor *actor) {
    M2C_UNK var_a0;

    if (actor->step == 0) {
        f_PlaySoundEffect(0x91, 0, 0);
        actor->behaviour = 0;
        actor->tintCode = (u8) (actor->tintCode & 0xBF);
        f_SetActorAnimationAndPart2Model(actor, 3, 0);
        var_a0 = 6;
        if (actor->variant == 0x1C) {
            var_a0 = 0xC;
        }
        f_AddEvilPigRobePower(var_a0);
        f_SetActorBoundsScaledByVariant(actor, -1, 0x14, 0x3C);
        actor->step = (u8) (actor->step + 1);
    }
    if (S16_AT(actor, 0x78) == 0) {
        f_AdvanceActorSkeletalAnimation(actor);
    }
}

void f_PickKokkaBirdIdleAction(Actor *actor) {
    s32 temp_v1;

    temp_v1 = rand() & 0xF;
    if (temp_v1 >= 0xA) {
        if (actor->variant == 0x1C) {
            f_SetActorAnimationAndPart2Model(actor, 0, 0);
            actor->subState = 1;
            actor->scriptCommand = 0;
        }
    } else {
        if (temp_v1 >= 7) {
            f_SetActorAnimationAndPart2Model(actor, 2, 0);
            actor->timer2 = 1;
        } else {
            actor->timer2 = 0;
        }
        actor->timer = 0x3C;
        actor->step = 1;
    }
}

/* Turns the actor half a circle, 0x100 a frame. */
s32 f_TurnActorAround(Actor *actor) {
    s32 t;
    switch (actor->subStep) {
    case 0:
        if (f_TestWrappedAngleSide(actor->unk6C, actor->rotY, 1) != 0) {
            return 2;
        }
        if (actor->mirrored != 0) {
            actor->unk50 = -0x80;
            actor->unk6C = AS_U16(actor->rotY) - 0x800;
        } else {
            actor->unk50 = 0x80;
            actor->unk6C = AS_U16(actor->rotY) + 0x800;
        }
        actor->subStep++;
    case 1:
        t = AS_U16(actor->rotY) + AS_U16(actor->unk50);
        actor->rotY = t;
        if (actor->mirrored != 0) {
            if ((s16)t > actor->unk6C) {
                break;
            }
            return 1;
        }
        if ((s16)t >= actor->unk6C) {
            return 1;
        }
        break;
    default:
        goto rs_ret;
    }
rs_ret:
    return 0;
}

extern u8 D_80144A98[];
extern u8 D_80141AF4[];
/* Starts an animation and changes model part 2 to the one that goes with it. */
void f_SetActorAnimationAndPart2Model(Actor *actor, s32 anim, s32 blend)
{
    s32 v;
    s32 k;

    if (blend == 0) {
        f_StartActorSkeletalAnimation(actor, D_80144A98, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(actor, D_80144A98, anim, (s16)blend);
    }
    S16_AT(actor, 0x7A) = anim;
    actor->unk4E = 0x1000 - blend * D_80141B0C[anim];
    v = D_80141AF4[anim];
    if (v != actor->unk7E) {
        k = 0x15;
        if (actor->variant == 0x1C) {
            k = 0x14;
        }
        f_SetActorPartModel(AS_S32(actor->parts[2]), k, v);
        actor->unk7E = v;
    }
}

/* Moves the actor by velocity * speed; b != 0 keeps Y. */
s32 f_StepActorAlongVelocity(Actor *actor, s32 b) {
    POS_X(actor) += actor->velX * actor->speed;
    POS_Z(actor) += actor->velZ * actor->speed;
    if (b != 0) {
        return 0;
    }
    POS_Y(actor) += actor->velY * actor->speed;
    return 0;
}

void f_HoldTombaUnderKokkaBird(Actor *actor) {
    Tomba *tomba;
    s16 k;
    s32 v;
    if (g_Tomba_facing != 0) {
        k = (actor->mirrored == 0) << 6;
    } else {
        k = -0x20;
        if (actor->mirrored != 0) {
            k = 0x40;
        }
    }
    v = rcos(actor->rotY) * k;
    tomba = g_Tomba;
    tomba->x = actor->x - (v >> 12);
    tomba->y = actor->y + 0xDC;
    tomba->z = actor->z + ((rsin(actor->rotY) * k) >> 12);
}

s32 f_HasTombaStruggledFree(Actor *actor) {
    s16 m;
    u16 k = g_JumpButton; u16 t = g_AttackButton | 0xF0; m = k | t;
    if (g_ButtonsPressedThisFrame & m) {
        actor->timer2++;
    }
    return actor->timer2 >= 3;
}

/* Sets the collision cylinder; variant 0x1C is half as big again. Negative values leave a part as it is. */
void f_SetActorBoundsScaledByVariant(Actor *actor, s32 x, s32 z, s32 w)
{
    if (x >= 0) {
        actor->radius = x;
        if (actor->variant == 0x1C) {
            actor->radius = x + x / 2;
        }
        actor->width = actor->radius * 2;
    }
    if (w >= 0) {
        s16 t;
        if (z >= 0) {
            actor->heightOffset = z;
            if (actor->variant == 0x1C) {
                actor->heightOffset = z + z / 2;
            }
        }
        t = actor->heightOffset + w;
        actor->height = t;
        if (actor->variant == 0x1C) {
            actor->height = t + w / 2;
        }
    }
}

s32 f_IsTombaAwayFromKokkaBird(u8 *a)
{
    if ((u32)(g_TombaZone - 0xF) >= 6) return 1;
    if (g_TombaY_s16 >= -10000 && a[1] == 0) return 1;
    return 0;
}

extern u8 D_80141B18[];
extern u8 D_80141B40[];
extern u8 D_80141B28[];
extern s32 g_FileTableEntry4;
extern u8 D_80017FE8[];
extern s32 g_FileTableEntry14;
void f_UpdateKomaState1(u8 *a) {
    u8 *g;
    if (f_TestKujaraRanchActorVisibleForApproxLocation(a) == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_80141B18);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        } else {
            g = (u8 *)&g_GameState;
            if ((g[0x19A] & 0xF) < 2 && (g[0x197] & 0x80)) {
                a[0] = 2;
                S32_AT(a, 0x3C) = g_FileTableEntry4;
                PTR_AT(a, 0x7C) = D_80017FE8;
                f_SetActorAnimationIfChanged(a, 0xE2, 4);
                a[6] = 0;
                a[5] = 2;
            }
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                { u8 *h = (u8 *)&g_GameState;
                if (h[0x59] == 0xFF) {
                    a[0x7A] = 3;
                    f_LoadActorScript(a, D_80141B28);
                } else if (!(h[0x197] & 2)) {
                    h[0x197] |= 2;
                    f_LoadActorScript(a, D_80141B40);
                } else {
                    a[0x7A] = 2;
                    f_LoadActorScript(a, D_80141B28);
                }
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            if (f_StepActorYawTowardAngle(a, 0x400, 0x80) != 0) {
                a[6]++;
            }
            break;
        case 1:
            if ((D_800BFA0A & 0xF) >= 2) {
                S16_AT(a, 0x40) = 0;
                a[6]++;
            }
            break;
        case 2:
            if (++S16_AT(a, 0x40) >= 0x3C) {
                S32_AT(a, 0x3C) = g_FileTableEntry14;
                PTR_AT(a, 0x7C) = D_80144404;
                f_SetActorAnimationIfChanged(a, 4, 8);
                a[6]++;
            }
            break;
        case 3:
            if (f_StepActorYawTowardAngle(a, 0, 0x80) != 0) {
                a[0] = 9;
                f_SetActorAnimationIfChanged(a, a[0x7B], 8);
                a[5] = 0;
            }
            break;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013FA74[];
static inline s32 fa5c_init(Actor *actor)
{
    u8 *g = g_FileTable;
    s32 r;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x6C), D_8013FA74) == 0) {
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        r = 1;
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x55;
        actor->width = 0xAA;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
    } else {
        r = 0;
    }
    return r;
}
void f_UpdateKomaActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (fa5c_init(actor)) {
            actor->restAnimation = 5;
            POS_X(actor) = 0x0ECD0000;
            POS_Y(actor) = 0xDBDD0000;
            POS_Z(actor) = 0x2A960000;
            actor->zone = 0x14;
            actor->rotY = 0;
            f_SetActorAnimation(actor, actor->restAnimation, 0);
            actor->state++;
        }
        break;
    case 1:
        f_UpdateKomaState1(actor);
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

extern u8 D_8013FAEC[];
extern u8 D_8013FB64[];
s32 f_InitializeFirstReadyOrNotKujaraActor(Actor *actor)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x6C), D_8013FA74) != 0) {
        return 0;
    }
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(actor, D_80144404, D_800A3D18);
    actor->renderKind = 0x40;
    actor->flags = 9;
    actor->radius = 0x55;
    actor->width = 0xAA;
    actor->heightOffset = 0x80;
    actor->height = 0x100;
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    return 1;
}

extern u8 D_80141B60[];
extern u8 D_80141B70[];
extern u8 D_80141BF0[];
extern u8 D_80141C10[];
void f_UpdateImaState1(Actor *actor) {
    u8 *g;


    if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) == 0) {
        return;
    }
    switch (actor->subState) {
    case 0:
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_80141B60);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x24B] == 0) {
                    if (!(g[0x197] & 1)) {
                    g[0x197] |= 1;
                    if (g[0x253] == 0) {
                        f_LoadActorScript(actor, D_80141B70);
                    } else {
                        f_LoadActorScript(actor, D_80141BF0);
                    }
                        goto done;
                    }
                    actor->dialogue = 9;
                } else {
                    actor->dialogue = 0xC;
                }
                f_LoadActorScript(actor, D_80141C10);
            done:
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

static inline s32 fdec_init(Actor *actor)
{
    u8 *g = g_FileTable;
    s32 r;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x70), D_8013FAEC) == 0) {
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        r = 1;
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x55;
        actor->width = 0xAA;
        actor->heightOffset = 0x80;
        actor->height = 0xE0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
    } else {
        r = 0;
    }
    return r;
}
void f_UpdateImaActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (fdec_init(actor)) {
            actor->restAnimation = 2;
            POS_X(actor) = 0x15010000;
            POS_Y(actor) = 0xE2E50000;
            POS_Z(actor) = 0x11EC0000;
            actor->zone = 1;
            actor->rotY = 0;
            f_SetActorAnimation(actor, actor->restAnimation, 0);
            actor->state++;
        }
        break;
    case 1:
        f_UpdateImaState1(actor);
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

s32 f_InitializeSecondReadyOrNotKujaraActor(Actor *actor)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x70), D_8013FAEC) != 0) {
        return 0;
    }
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(actor, D_80144404, D_800A3D18);
    actor->renderKind = 0x40;
    actor->flags = 9;
    actor->radius = 0x55;
    actor->width = 0xAA;
    actor->heightOffset = 0x80;
    actor->height = 0xE0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    return 1;
}

extern u8 D_80141C70[];
extern u8 D_80141C80[];
extern u8 g_EventBringTheBigSack;
static inline s32 init_001c(Actor *actor)
{
    u8 *g = g_FileTable;
    s32 r;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x74), D_8013FB64) == 0) {
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        r = 1;
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x55;
        actor->width = 0xAA;
        actor->heightOffset = 0x80;
        actor->height = 0xD0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
    } else {
        r = 0;
    }
    return r;
}
void f_UpdateRiomaActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (init_001c(actor)) {
            POS_X(actor) = 0x11C60000;
            POS_Y(actor) = 0xDF260000;
            POS_Z(actor) = 0x24CE0000;
            actor->zone = 0xA;
            actor->rotY = 0;
            actor->restAnimation = 0;
            f_SetActorAnimation(actor, 0, 0);
            actor->state++;
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (f_TestKujaraRanchActorVisibleForApproxLocation(actor) == 0) {
                goto skip;
            }
            if (actor->hitAngle == 3) {
                f_BeginScriptedInteractionAudio(1, 1);
                f_LoadActorScript(actor, D_80141C70);
                actor->scriptStatus = 2;
                actor->step = 0;
                actor->subState++;
            }
            break;
        case 1:
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            if (actor->scriptStatus == 0xFF) {
                switch (actor->step) {
                case 0:
                    if (g_EventBringTheBigSack == 0xFF) {
                        actor->dialogue = 0x20;
                    } else {
                        actor->dialogue = 0x1F;
                    }
                    f_LoadActorScript(actor, D_80141C80);
                    actor->scriptStatus = 2;
                    actor->step++;
                    break;
                case 1:
                    actor->subState = 0;
                    break;
                }
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    skip:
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

s32 f_InitializeThirdReadyOrNotKujaraActor(Actor *actor)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x74), D_8013FB64) != 0) {
        return 0;
    }
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(actor, D_80144404, D_800A3D18);
    actor->renderKind = 0x40;
    actor->flags = 9;
    actor->radius = 0x55;
    actor->width = 0xAA;
    actor->heightOffset = 0x80;
    actor->height = 0xD0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    return 1;
}

typedef struct { s32 x; s16 ylo; s16 y; s32 z; } Pos0344;
extern u16 D_800E7EC4;
/* Runs the first hidden Kujara's launch, landing, recovery animation, and completion transition, setting
 * Ready Or Not progress bit 0x02. */
void f_UpdateFirstReadyOrNotKujaraFoundSequence(Actor *actor)
{
    Pos0344 pos;

    switch (actor->step) {
    case 0: /* found: it slides off down the slope */
        f_BeginScriptedInteractionAudio(1, 1);
        actor->mirrored = 1;
        if (actor->animation != 0x6A) {
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 0x6A, 0);
        }
        actor->speed = D_800E7EC4 - 0x1000;
        actor->y += 8;
        f_SettleActorOnTerrain(actor, 0, 0x80);
        f_ApplyActorOrientationToRotation(actor, 1);
        actor->step++;
    case 1: /* faster and faster */
        actor->speed -= actor->rotZ << 2;
        if (actor->speed < -0x4000) {
            actor->speed = -0x4000;
        }
        f_AdvanceActorAlongVelocity(actor, 0);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        actor->y += 8;
        f_SettleActorOnTerrain(actor, 0, 0x80);
        f_ApplyActorOrientationToRotation(actor, 1);
        if (actor->onGround != 0) {
            if (actor->unk62 == 0) {
                actor->step++;
            }
        }
        break;
    case 2: /* on the flat part */
        f_AdvanceActorAlongVelocity(actor, 0);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        actor->y += 8;
        f_SettleActorOnTerrain(actor, 0, 0x80);
        f_ApplyActorOrientationToRotation(actor, 1);
        actor->speed += actor->unk62 << 2;
        if (actor->speed >= -0x17FF) {
            actor->speed = -0x1800;
        }
        /* It goes up at the end: it is thrown into the air. */
        if (actor->onGround != 0 && actor->unk62 > 0x280) {
            actor->speed = -0x2C00;
            actor->velY = -0x2800;
            if (actor->animation != 0x69) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x69, 6);
            }
            actor->step++;
        }
        break;
    case 3: /* in the air */
        actor->speed += 0x70;
        if (actor->speed >= 0) {
            actor->speed = 0;
        }
        f_AdvanceActorAlongVelocity(actor, 1);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        actor->velY += 0x200;
        if (actor->velY > 0x3E00) {
            actor->velY = 0x3E00;
        }
        POS_Y(actor) += actor->velY << 8;
        /* It lands, with snow until the area is purified. */
        if (actor->velY > 0) {
            f_SettleActorOnTerrain(actor, 0, 0x80);
            if (actor->onGround != 0) {
                pos = *(Pos0344 *)(POS(actor));
                pos.y += 0x50;
                actor->flags = 1;
                if (!(g_PurifiedAreas & 0x10)) {
                    f_SpawnTransientEffectAtFixedPosition(0xD, &pos, -0x14);
                    f_PlaySoundEffect(0x8A, 0xB, -0x32);
                } else {
                    f_PlaySoundEffect(3, 0, 0);
                }
                actor->speed = 0;
                actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
                actor->step++;
                if (actor->animation != 0x66) {
                    f_SetActorModelResources(actor, -1, 0);
                    f_SetActorAnimation(actor, 0x66, 4);
                }
            }
        }
        break;
    case 4: /* It gets up: found. */
        if (f_AdvanceActorSkeletalAnimation(actor) != 2) {
            if (actor->animation != 0xE2) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xE2, 0);
            }
            actor->state = 1;
            actor->step = 0;
            actor->subState = 0;
            g_GameState.pad1[0xB8] |= 2;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 g_PresentationBusyFlags;
s32 f_RunScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        PTR_AT(a, 0x14) = f_SpawnSnowFireflyActor(0, 3, a);
        if (PTR_AT(a, 0x14) != 0) {
            S16_AT(a, 0x72) = 0xC8;
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 0x73, 4);
            a[0x78]++;
        }
        break;
    case 1:
        switch (--S16_AT(a, 0x72)) {
        case 0:
            a[0x78]++;
            break;
        case 0xBE:
            f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 4);
            break;
        }
        if (PTR_AT(a, 0x14) == 0 || PTR_AT(a, 0x14)[4] == 3) {
            f_SetActorModelResources(a, 0xE, D_80144404);
            f_SetActorAnimation(a, a[0x7B], 4);
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if (!(g_PresentationBusyFlags & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 g_Tomba_onGround;
extern u8 D_80141CB0[];
extern u8 D_80141D18[];
extern u8 D_80141D30[];
extern u8 D_80141D48[];
/* Runs the first found Kujara's landing and dialogue phases, setting Ready Or Not progress bit 0x04 before
 * retiring the branch actor. */
void f_UpdateFirstReadyOrNotKujaraDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        f_ResolveActorAreaPlanePosition(actor);
        actor->velY += actor->unk50;
        POS_Y(actor) += actor->velY << 8;
        f_SettleActorOnTerrain(actor, 0, 0x80);
        if (actor->onGround != 0) {
            if (!(g_PurifiedAreas & 0x10)) {
                actor->y += 0x50;
                f_SpawnTransientEffectAtFixedPosition(0xD, POS(actor), -0x14);
                actor->y -= 0x50;
                f_PlaySoundEffect(0x8A, 0xB, -0x32);
            } else {
                f_PlaySoundEffect(3, 0, 0);
            }
            actor->velY = 0;
            actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
            if (actor->animation != 0xC3) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xC3, 4);
            }
            actor->rotY -= 0xC8;
            g_GameState.pad1[0xB8] |= 4;
            actor->step++;
        }
        break;
    case 1:
        if (g_Tomba_onGround & 0x80) {
            f_LoadActorScript(actor, D_80141D18);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                actor->dialogue = 0xB;
                f_LoadActorScript(actor, D_80141CB0);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                if (!(g_PurifiedAreas & 0x10)) {
                    f_LoadActorScript(actor, D_80141D30);
                } else {
                    f_LoadActorScript(actor, D_80141D48);
                }
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 2:
                actor->state = 3;
                break;
            }
        }
        break;
    }
}

extern u8 g_EventReadyOrNotHereICome;
/* Main lifecycle for the first Ready Or Not Kujara branch, including hidden and found positions, launch
 * physics, dialogue, animation, and cleanup. */
void f_UpdateFirstReadyOrNotKujaraActor(Actor *actor) {
    Tomba *tomba;
    switch (actor->state) {
    case 0:
        if (f_InitializeFirstReadyOrNotKujaraActor(actor)) {
            actor->restAnimation = 5;
            if (actor->animation != 0xE2) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xE2, 0);
            }
            actor->onGround = 0;
            if (!(g_EventReadyOrNotHereICome & 2)) {
                actor->x = 0x10A7;
                actor->y = -0x1D2E;
                actor->z = 0x1940;
                actor->flags = 5;
                actor->zone = 0x24;
                actor->renderKind &= 0x3F;
                f_PlaceActorOnTerrainSurface(actor, 0x80, 0, 0);
                actor->subState = 0;
            } else {
                actor->x = 0x15C0;
                actor->y = -0x1CE8;
                actor->flags = 1;
                actor->z = 0x12B7;
                actor->zone = 1;
                f_PlaceActorOnTerrainSurface(actor, 0x80, 1, 0);
                actor->subState = 1;
            }
            actor->y += 8;
            f_SettleActorOnTerrain(actor, 0, 0x80);
            f_ApplyActorOrientationToRotation(actor, 1);
            actor->state++;
        }
        break;
    case 1:
        if (actor->subState == 2) {
            f_UpdateFirstReadyOrNotKujaraDialogue(actor);
        }
        if (f_TestKujaraRanchActorVisibleForApproxLocation(actor)) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->onGround = 0;
        actor->hitAngle = 0;
        break;
    case 2:
        if (f_TestKujaraRanchActorVisibleForApproxLocation(actor)) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        switch (actor->subState) {
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            tomba = g_Tomba;
            tomba->y = -0x1DD1;
            tomba->z = 0x1268;
            actor->flags = 9;
            actor->z = 0x132E;
            actor->heightOffset = 0x80;
            actor->height = 0x100;
            actor->y = -0x1DD1;
            actor->mirrored = 1;
            actor->velY = 0;
            actor->unk50 = 0x180;
            f_ApplyActorOrientationToRotation(actor, 0);
            if (actor->animation != 0x19) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x19, 0);
            }
            actor->state = 1;
            actor->subState = 2;
            actor->step = 0;
            actor->renderKind &= 0x3F;
            break;
        case 1:
            if (actor->step == 0) {
                actor->height = 0x60;
                actor->heightOffset = 0;
                if (actor->animation != 0x15) {
                    f_SetActorModelResources(actor, 0xE, D_80144404);
                    f_SetActorAnimation(actor, 0x15, 0);
                }
                actor->step++;
            }
            break;
        case 0:
            f_UpdateFirstReadyOrNotKujaraFoundSequence(actor);
            actor->onGround = 0;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 f_IsEventPresentationComplete();
/* When discovery bits 0x04, 0x10, and 0x40 are all set, updates Ready Or Not (event 0x75), waits for
 * presentation, and selects the caller's completion animation.\n\nEvent ownership atlas: completes 0x75 Ready
 * Or Not! Here I Come!. */
s32 f_TryCompleteReadyOrNotEvent(Actor *actor) {
    s32 k;
    switch (actor->interaction) {
    case 0:
        if ((g_EventReadyOrNotHereICome & 0x54) != 0x54) {
            return 2;
        }
        f_UpdateEvent(0x75);
        actor->interaction++;
        break;
    case 1:
        if (f_IsEventPresentationComplete() != 0) {
            switch (actor->allocClass) {
            case 0x23:
                k = 0xC;
                break;
            case 0x24:
                k = 0xB;
                break;
            default:
                k = 8;
                break;
            }
            f_SetActorAnimationIfChanged(actor, k, 4);
            return 3;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern s8 g_CameraState_mode;
/* Runs the second hidden Kujara's emergence, camera focus, landing, rotation, and return-to-idle sequence. */
void f_UpdateSecondReadyOrNotKujaraFoundSequence(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (g_EventReadyOrNotHereICome & 8) {
            g_CameraState_mode = 8;
            actor->flags = 2;
            f_ResolveActorAreaPlanePositionAndDirection(actor);
            actor->velY = -0xA00;
            actor->speed = -0x2000;
            f_ResolveActorAreaPlanePositionAndDirection(actor);
            if (actor->animation != 0x6C) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x6C, 0);
            }
            actor->step++;
        }
        break;
    case 1:
        f_SetCameraFocusPosition(POS(actor));
        actor->rotY = (actor->rotY + 0xE0) & 0xFFF;
        actor->speed += 0x60;
        if (actor->speed >= 0) {
            actor->speed = 0;
        }
        f_AdvanceActorAlongVelocity(actor, 1);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        actor->velY += 0x140;
        if (actor->velY > 0x1800) {
            actor->velY = 0x1800;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->velY > 0) {
            f_SettleActorOnTerrain(actor, 0, 0x60);
            if (actor->onGround != 0) {
                if (!(g_PurifiedAreas & 0x10)) {
                    f_PlaySoundEffect(0x8A, 0xB, -0x32);
                } else {
                    f_PlaySoundEffect(3, 0, 0);
                }
                actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
                actor->step++;
            }
        }
        break;
    case 2:
        f_SetCameraFocusPosition(POS(actor));
        actor->rotY = (actor->rotY + 0xC0) & 0xFFF;
        actor->speed += 0x60;
        if (actor->speed >= 0) {
            if (actor->rotY >= 0x400) {
                actor->rotY -= 0x1000;
            }
            actor->speed = 0;
            actor->step++;
        }
        f_AdvanceActorAlongVelocity(actor, 1);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        break;
    case 3:
        actor->rotY += 0x80;
        if (actor->rotY >= 0x400) {
            actor->flags = 1;
            if (actor->animation != 0xE2) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xE2, 0);
            }
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            actor->rotY = 0x400;
            actor->subState = 1;
        }
        break;
    }
}

extern u8 D_80141D60[];
extern u8 D_80141D70[];
extern u8 D_80141D90[];
/* Runs the second found Kujara's landing and dialogue phases, setting Ready Or Not progress bit 0x10. */
void f_UpdateSecondReadyOrNotKujaraDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        f_ResolveActorAreaPlanePosition(actor);
        actor->velY += actor->unk50;
        POS_Y(actor) += actor->velY << 8;
        f_SettleActorOnTerrain(actor, 0, 0x60);
        if (actor->onGround != 0) {
            if (!(g_PurifiedAreas & 0x10)) {
                actor->y += 0x50;
                f_SpawnTransientEffectAtFixedPosition(0xD, POS(actor), -0x14);
                actor->y -= 0x50;
                f_PlaySoundEffect(0x8A, 0xB, -0x32);
            } else {
                f_PlaySoundEffect(3, 0, 0);
            }
            actor->velY = 0;
            actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
            if (actor->animation != 0xC3) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xC3, 4);
            }
            actor->rotY -= 0xC8;
            g_GameState.pad1[0xB8] |= 0x10;
            actor->step++;
        }
        break;
    case 1:
        if (g_Tomba_onGround & 0x80) {
            f_LoadActorScript(actor, D_80141D60);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                actor->dialogue = 0xA;
                f_LoadActorScript(actor, D_80141CB0);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                if (!(g_PurifiedAreas & 0x10)) {
                    f_LoadActorScript(actor, D_80141D70);
                } else {
                    f_LoadActorScript(actor, D_80141D90);
                }
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 2:
                actor->state = 3;
                break;
            }
        }
        break;
    }
}

typedef struct { s32 x, y, z; } Vec80131504;
/* Main lifecycle for the second Ready Or Not Kujara branch, including hidden and found positions, emergence,
 * dialogue, rendering, and cleanup. */
void f_UpdateSecondReadyOrNotKujaraActor(Actor *actor) {
    Tomba *tomba;
    switch (actor->state) {
    case 0:
        if (f_InitializeSecondReadyOrNotKujaraActor(actor)) {
            actor->restAnimation = 2;
            if (actor->animation != 0xE2) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xE2, 0);
            }
            actor->onGround = 0;
            actor->step = 0;
            /* still hidden, or already found */
            if (!(g_EventReadyOrNotHereICome & 8)) {
                actor->x = 0xFC0;
                actor->y = -0x2784;
                actor->z = 0x2D1E;
                actor->flags = 2;
                actor->zone = 0x15;
                actor->renderKind &= 0x3F;
                f_ResolveActorAreaPlanePosition(actor);
                actor->rotY = 0xC00;
                actor->subState = 0;
            } else {
                actor->x = 0x1000;
                actor->y = -0x2477;
                actor->z = 0x27DE;
                actor->flags = 1;
                actor->zone = 0x13;
                f_PlaceActorOnTerrainSurface(actor, 0x60, 1, 1);
                f_ApplyActorOrientationToRotation(actor, 1);
                actor->rotY = 0x400;
                actor->subState = 1;
            }
            actor->state++;
        }
        break;
    case 1:
        /* what it is doing */
        switch (actor->subState) {
        case 0:
            f_UpdateSecondReadyOrNotKujaraFoundSequence(actor);
            break;
        case 2:
            f_UpdateSecondReadyOrNotKujaraDialogue(actor);
            break;
        }
        if ((u8)(g_TombaZone - 0x16) < 4) {
            f_TestAndQueueActorForRender(actor);
        } else {
            f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        }
        if (actor->active != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->onGround = 0;
        actor->hitAngle = 0;
        break;
    case 2: /* what Tomba has done to it */
        if (f_TestKujaraRanchActorVisibleForApproxLocation(actor)) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        switch (actor->subState) {
        case 3: /* found by Tomba, who stands next to it */
            f_BeginScriptedInteractionAudio(1, 1);
            tomba = g_Tomba;
            tomba->y = -0x25DA;
            *(Vec80131504 *)(POS(actor)) = *(Vec80131504 *)(POS(tomba));
            actor->z += 0x64;
            tomba->z -= 0x64;
            actor->flags = 9;
            actor->heightOffset = 0x80;
            actor->height = 0xE0;
            actor->mirrored = 1;
            actor->velY = 0;
            actor->unk50 = 0x180;
            f_ApplyActorOrientationToRotation(actor, 0);
            if (actor->animation != 0x19) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x19, 0);
            }
            actor->state = 1;
            actor->subState = 2;
            actor->step = 0;
            actor->renderKind &= 0x3F;
            break;
        case 1: /* hit */
            if (actor->step == 0) {
                actor->height = 0x60;
                actor->heightOffset = 0;
                if (actor->animation != 0x15) {
                    f_SetActorModelResources(actor, 0xE, D_80144404);
                    f_SetActorAnimation(actor, 0x15, 0);
                }
                actor->step++;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80141DB0[];
extern u8 D_80141DC8[];
/* Runs the third found Kujara's landing and dialogue phases, setting Ready Or Not progress bit 0x40. */
void f_UpdateThirdReadyOrNotKujaraDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        f_ResolveActorAreaPlanePosition(actor);
        actor->velY += actor->unk50;
        POS_Y(actor) += actor->velY << 8;
        f_SettleActorOnTerrain(actor, 0, 0x50);
        if (actor->onGround != 0) {
            if (!(g_PurifiedAreas & 0x10)) {
                actor->y += 0x50;
                f_SpawnTransientEffectAtFixedPosition(0xD, POS(actor), -0x14);
                actor->y -= 0x50;
                f_PlaySoundEffect(0x8A, 0xB, -0x32);
            } else {
                f_PlaySoundEffect(3, 0, 0);
            }
            actor->velY = 0;
            actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
            if (actor->animation != 0xC3) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0xC3, 4);
            }
            actor->rotY -= 0xC8;
            g_GameState.pad1[0xB8] |= 0x40;
            actor->step++;
        }
        break;
    case 1:
        if (g_Tomba_onGround & 0x80) {
            f_LoadActorScript(actor, D_80141DB0);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                actor->dialogue = 9;
                f_LoadActorScript(actor, D_80141CB0);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                f_LoadActorScript(actor, D_80141DC8);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 2:
                actor->state = 3;
                break;
            }
        }
        break;
    }
}

/* Main lifecycle for the third Ready Or Not Kujara branch, including placement, found-state transition,
 * dialogue, animation, and cleanup. */
void f_UpdateThirdReadyOrNotKujaraActor(Actor *actor) {
    Tomba *tomba;
    s32 y;
    switch (actor->state) {
    case 0:
        if (f_InitializeThirdReadyOrNotKujaraActor(actor)) {
            actor->flags = 1;
            actor->restAnimation = 0;
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 0xE2, 0);
            actor->zone = 3;
            f_PlaceActorOnTerrainSurface(actor, 0x50, 1, 0);
            actor->state++;
        }
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        if (actor->subState == 1) {
            f_UpdateThirdReadyOrNotKujaraDialogue(actor);
        }
        if (actor->active != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        if (f_TestKujaraRanchActorVisibleForApproxLocation(actor)) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        switch (actor->subState) {
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            tomba = g_Tomba;
            y = -0x20D0;
            tomba->x = 0x14C1;
            tomba->y = y;
            tomba->z = 0x3A3B;
            actor->flags = 9;
            actor->x = 0x1473;
            actor->y = y;
            actor->z = 0x3B26;
            actor->heightOffset = 0x80;
            actor->height = 0xD0;
            actor->mirrored = 1;
            actor->velY = 0;
            actor->unk50 = 0x180;
            f_ApplyActorOrientationToRotation(actor, 0);
            if (actor->animation != 0x19) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x19, 0);
            }
            actor->state = 1;
            actor->subState = 1;
            actor->step = 0;
            actor->renderKind &= 0x3F;
            break;
        case 1:
            if (actor->step == 0) {
                actor->height = 0x60;
                actor->heightOffset = 0;
                if (actor->animation != 0x15) {
                    f_SetActorModelResources(actor, 0xE, D_80144404);
                    f_SetActorAnimation(actor, 0x15, 0);
                }
                actor->step++;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_KujaraLeapsAwayScriptStep(Actor *actor) {
    switch (actor->interaction) {
    case 0:
        actor->renderKind &= 0x3F;
        f_SetActorAnimation(actor, 0x14, 8);
        actor->scriptCommand = -0x1E00;
        actor->speed = 0xC00;
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        actor->interaction++;
        break;
    case 1:
        actor->scriptCommand += 0x240;
        if (actor->scriptCommand > 0x3800) {
            actor->scriptCommand = 0x3800;
        }
        POS_Y(actor) += actor->scriptCommand << 8;
        f_AdvanceActorAlongVelocity(actor, 1);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        if (actor->z >= 0x3CBE) {
            return 1;
        }
        break;
    default:
        goto rs_ret;
    }
rs_ret:
    return 0;
}

extern u8 g_Tomba_back;
extern s32 g_CurrentScriptActor_s8Array;
/* Lifecycle for item 0x2D, Big Sack. Collection clears a conflicting back item, grants the sack, despawns the
 * pickup, and starts event 0x14.\n\nEvent ownership atlas: starts 0x14 Bring the Big Sack!. */
void f_UpdateBigSackPickupActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2F) != 0) {
            break;
        }
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->flags = 1;
        actor->heightOffset = 0xA0;
        actor->height = 0xA0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            if (g_Tomba_back != 0) {
                f_ClearBackItem();
            }
            ((u8 * (*)())f_SpawnSantaSackActor)(g_CurrentScriptActor_s8Array);
            f_AddItemWithMessage(0x2D, 1);
            f_DespawnGrabbedItem(actor);
            f_StartEvent(0x14);
            actor->state = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8014163C[];
s32 f_TestKujaraRanchActorVisibleForApproxLocation();
/* Lifecycle of the flying creatures of the ranch: state 1 its own states, state 2 what Tomba has done to it. */
void f_UpdateRedKokkaBirdActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0x10, *(s32 *)(g + 0x54), D_8014163C) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x58);
        actor->renderKind = 0x0;
        f_SetActorAnimationAndPart2Model(actor, 1, 0);
        actor->zone = 0x11;
        f_ResetKokkaBirdAtPerch(actor);
        actor->scriptCommand = 0x0;
        actor->unk64 = 0x87;
        actor->unk66 = 0x3C;
        actor->scriptArg1 = 0xF;
        actor->scriptArg2 = 0x12;
        actor->state++;
        break;
    case 1:
        ((void (*)())f_TestKujaraRanchActorVisibleForApproxLocation)(actor);
        /* still for a few frames after a hit */
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode_u8 != 0) {
                break;
            }
            actor->unk7C = f_AdvanceActorSkeletalAnimation(actor);
            actor->unk4E = (actor->unk4E + D_80141B0C[S16_AT(actor, 0x7A)]) & 0xFFF;
            /* its wings go up and down with the animation */
            if (actor->unk7C == 1) {
                actor->unk4E = 0;
            }
            /* 0 wait, 1 watch, 2 wander, 3 turn, 4 attack */
            switch (actor->subState) {
            case 0:
                f_UpdateRedKokkaBirdState1_0(actor);
                break;
            case 1:
                f_UpdateKokkaBirdTakeOff(actor);
                break;
            case 2:
                f_UpdateKokkaBirdPatrol(actor);
                break;
            case 3:
                f_UpdateKokkaBirdDescend(actor);
                break;
            case 4:
                f_UpdateKokkaBirdAttackTomba(actor);
                break;
            }
            actor->onGround = 0;
            actor->contactSide = 0;
            /* the noise of its wings */
            if (actor->active != 0 && D_80141B00[S16_AT(actor, 0x7A)] != 0 && *(u16 *)(actor->sequence + 4) == 1) {
                f_PlaySoundEffect(0x8F, 0, 0);
            }
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        /* hit, grabbed, ice candy, thrown away */
        switch (actor->subState) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                f_UpdateKokkaBirdDefeated(actor);
            }
            break;
        case 1:
            f_StartKokkaBirdCarriedState(actor);
            break;
        case 11:
            if (f_SpawnIceCandyPickup(actor, 0, 0) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
        case 2:
        case 7:
        case 8:
            f_UpdateKokkaBirdHitReaction(actor);
            break;
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
            break;
        }
        f_DestroyActor(actor);
        break;
    }
}

extern s8 g_GroundFlags[];
extern s8 D_1F8001BC[];
extern s8 D_1F8001BE[];
extern s8 D_1F8001C0[];
extern s8 D_1F8001C4[];
s32 f_PlaceActorOnGroundAhead(Actor *actor, s16 arg1, s32 arg2) {
    s32 temp_a1;
    s32 temp_lo;
    s32 temp_s1;

    temp_s1 = (s32) (-rsin(actor->rotY) * arg1) >> 0xC;
    temp_lo = rcos(actor->rotY) * arg1;
    *((s16 *)D_1F8001BE) = actor->y + arg2;
    *((s16 *)D_1F8001C0) = actor->z + temp_s1;
    temp_a1 = temp_lo >> 0xC;
    *((s16 *)D_1F8001BC) = actor->x + temp_a1;
    if (f_FindTerrainCellForActorProbe(actor, temp_a1) != 0) {
        if (f_ResolveTerrainProbeVerticalContact() != 0) {
            if ((*((u16 *)g_GroundFlags) & 0xF00) == 0x700) {
                return 2;
            }
            actor->y = (u16) (actor->y + *((u16 *)D_1F8001C4));
            return 1;
        }
        /* Duplicate return node #6. Try simplifying control flow for better match */
        return 0;
    }
    return 0;
}

s32 f_ClassifyTombaDistance();
void f_UpdateRedKokkaBirdState1_0(u8 *a)
{
    s32 v;

    if (((s16 (*)())f_ClassifyTombaDistance)(a, 1)) {
        f_SetActorAnimationAndPart2Model(a, 0, 0);
        a[5] = 1;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        f_PickKokkaBirdIdleAction(a);
        break;
    case 1:
        if (a[1] && *(s16 *)(a + 0x42) && *(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
            v = g_TombaZone;
            *(s16 *)(a + 0x42) = 0;
            if (v >= *(s16 *)(a + 0x74) && v <= *(s16 *)(a + 0x76)) {
                f_PlaySoundEffect(0x90, 0, 0);
            }
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
}

extern u8 D_80143D48[];
extern u8 D_80144DB4[];
extern u8 g_BigIcePigPlacementRecords[];
/* Initializes one of the two Big Ice Pig placements: model, arena coordinates, facing, scale, collision
 * dimensions, terrain plane, and initial action. Bit 7 of the variant requests the visible spawn sequence. */
void f_InitializeBigIcePigActor(Actor *actor) {
    s32 vis;
    u8 *g;
    u8 *rec;
    s32 s;
    s32 t;
    s32 b2;
    s32 m;
    s32 x2;
    b2 = actor->subtype;
    vis = b2 & 0x80;
    b2 &= 0x7F;
    actor->subtype = b2;
    g = g_FileTable;
    rec = g_BigIcePigPlacementRecords + actor->subtype * 12;
    if (f_InitializeMultiPartActorModel(actor, 0xF, S32_AT(g, 0x5C), D_80143D48) == 0) {
        m = S32_AT(g, 0x60);
        S32_AT(actor, 0x7C) = (s32)D_80144DB4;
        AS_S32(actor->resource) = m;
        f_SetActorAnimation(actor, 0, 0);
        actor->animation = 0;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->unkBF = 0;
        actor->zone = rec[0];
        POS_X(actor) = S16_AT(rec, 2) << 16;
        POS_Y(actor) = S16_AT(rec, 4) << 16;
        POS_Z(actor) = S16_AT(rec, 6) << 16;
        switch (actor->subtype) {
        case 0:
            if (D_800BFA0A & 1) {
                actor->scaleX = 0xE00;
            } else {
                actor->scaleX = 0x1200;
            }
            break;
        case 1:
            if (!(D_800BFA0A & 0x10)) {
                actor->scaleX = 0x1200;
            } else {
                actor->scaleX = 0xE00;
            }
            break;
        }
        if (vis) {
            actor->scaleX = 0xE00;
            actor->subState = 3;
        } else {
            actor->subState = 0;
        }
        actor->scaleY = actor->scaleZ = actor->scaleX;
        s = actor->scaleX;
        actor->radius = s * 0x90 / 0x1000;
        actor->width = actor->radius * 2;
        x2 = s * 0x140 / 0x1000;
        actor->heightOffset = x2;
        t = x2 + s * 0x110 / 0x1000;
        actor->height = t;
        f_PlaceActorOnTerrainSurface(actor, t - actor->heightOffset, S16_AT(rec, 0xA), 1);
        f_ApplyActorOrientationToRotation(actor, 1);
        actor->unk64 = -1;
        AS_S32(actor->linked) = 0;
        AS_S32(actor->unk14) = 0;
        actor->flags = 1;
        actor->state++;
    }
}

extern u8 g_BigIcePigActionDecisionThresholds[];
/* Chooses the Big Ice Pig's next action from distance to Tomba, facing side, arena plane, encounter variant,
 * and a table-driven random threshold. The selected actions are idle, plane turn, or projectile attack. */
void f_SelectBigIcePigAction(u8 *a) {
    s16 dx;
    s16 dz;
    s32 d;
    s32 band;
    s32 t;
    s32 r;
    s32 side;
    u8 *tb;
    if (a[1] == 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        dx = U16_AT(a, 0x2E) - g_TombaX_u16;
        dz = U16_AT(a, 0x36) - g_TombaZ_u16;
        d = SquareRoot0(dx * dx + dz * dz);
        t = -1;
        if (d < 600) {
            t = 2;
        } else if (d < 1100) {
            t = 1;
        } else if (d < 1600) {
            t = 0;
        }
        band = t;
        if (a[3] == 1 && a[0x2A] != g_TombaZone) {
            band = -1;
        }
        if (band >= 0) {
            tb = &g_BigIcePigActionDecisionThresholds[band * 3];
            band = rand() & 0xF;
            side = a[0xBE];
            dx = g_TombaX_u16 - U16_AT(a, 0x2E);
            dz = g_TombaZ_u16 - U16_AT(a, 0x36);
            if (side != f_TestWrappedAngleSide(ratan2(-dz, dx) & 0xFFF, S16_AT(a, 0x60), 0)) {
                if (tb[1] >= band) {
                    a[5] = 1;
                }
            } else {
                if (tb[0] >= band) {
                    a[5] = 2;
                } else if (tb[1] >= band) {
                    if (a[3] != 0 && (rand() & 1)) {
                        a[5] = 2;
                    } else {
                        f_SetActorAnimationIfChanged(a, 1, 8);
                    }
                }
            }
            a[7] = 0;
            a[6] = 0;
        }
        if (a[5] == 0) {
            S16_AT(a, 0x40) = (rand() & 0x1F) + 0x10;
            if (a[0x46] != 0) {
                f_SetActorAnimationIfChanged(a, 0, 8);
            }
            a[6]++;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, 0, 8);
            a[6]--;
        }
        break;
    }
}

/* Turns the Big Ice Pig through 180 degrees, toggles its side/plane selector, resolves the new terrain plane
 * and orientation, then returns to action selection. */
void f_UpdateBigIcePigPlaneTurn(Actor *actor) {
    s32 r;
    switch (actor->step) {
    case 0:
        actor->unk62 = 0;
        actor->rotZ = 0;
        if (actor->mirrored == 0) {
            actor->unk64 = actor->unk60 + 0x800;
        } else {
            actor->unk64 = actor->unk60;
        }
        actor->unk64 &= 0xFFF;
        f_SetActorAnimationIfChanged(actor, 2, 8);
        actor->step++;
        break;
    case 1:
        actor->rotY = f_StepWrappedAngleToward(actor->unk64, actor->rotY, 0x60);
        if (actor->unk64 == actor->rotY) {
            actor->unk64 = -1;
            actor->mirrored = 1 - actor->mirrored;
            actor->y += 8;
            if (f_ResolveActorAreaPlanePosition(actor) != 0) {
                if (actor->onGround == 0) {
                    r = f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
                    actor->onGround = r;
                    if ((r & 0xFF) && (r & 1)) {
                        actor->onGround = r | 0x80;
                    }
                }
                if (actor->onGround & 0x80) {
                    f_ApplyTerrainProfileOrientationToActor(actor);
                    actor->unk62 = (u16)g_GroundPitch;
                } else {
                    f_ApplyAreaPlaneDirectionToActor(actor);
                    actor->unk62 = 0;
                }
                actor->unk60 = (u16)g_GroundYaw;
            }
            f_ApplyActorOrientationToRotation(actor, 1);
            f_SetActorAnimationIfChanged(actor, 0, 8);
            actor->step = 0;
            actor->subState = 0;
        }
        break;
    }
}

/* Aims the linked ice projectile toward Tomba. It derives horizontal and vertical velocity from the Big Ice
 * Pig's facing and Tomba's position, selects trajectory class 1 or 2, starts the launch sound, and returns
 * that class. */
s32 f_AimBigIcePigIceProjectile(Actor *actor) {
    u8 *e = actor->linked;
    s16 dx;
    s16 dz;
    s16 d;
    u16 z;
    s32 r;
    u16 t;
    S16_AT(e, 0x48) = rcos(actor->rotY) >> 4;
    S16_AT(e, 0x4C) = -rsin(actor->rotY) >> 4;
    S16_AT(e, 0x60) = -0x1800;
    z = g_TombaZ_u16;
    S16_AT(e, 0x62) = 0x380;
    if (f_TestWrappedAngleSide(ratan2(-(s16)(z - actor->z), (s16)(g_TombaX_u16 - actor->x)) & 0xFFF, actor->unk60, 0) == actor->mirrored) {
        dx = g_TombaX_u16 - U16_AT(e, 0x2E);
        dz = g_TombaZ_u16 - U16_AT(e, 0x36);
        d = SquareRoot0(dx * dx + dz * dz);
        S16_AT(e, 0x4A) = -rsin(-ratan2((s16)(g_TombaY_u16 - U16_AT(e, 0x32)), d)) >> 4;
        if (S16_AT(e, 0x4A) >= 0xB4 && (rand() & 7)) {
            U16_AT(e, 0x4A) <<= 1;
            S16_AT(e, 0x48) >>= 2;
            S16_AT(e, 0x4C) >>= 2;
        } else {
            r = rand();
            t = U16_AT(e, 0x4A) - 0x46;
            U16_AT(e, 0x4A) = t + (r & 0xFF);
        }
        if (S16_AT(e, 0x4A) >= 0x80) {
            actor->unk66 = 2;
        } else {
            actor->unk66 = 1;
        }
    } else {
        S16_AT(e, 0x4A) = 0;
        actor->unk66 = 1;
    }
    f_PlaySoundEffect(0x8E, 0, 0);
    S16_AT(e, 0x44) = 0x3400;
    return actor->unk66;
}

static inline s32 pigchild(Actor *actor)
{
    if (actor->unkBF == 0 || actor->linked == 0) {
        actor->unkBF = 0;
        AS_PTR(actor->linked) = 0;
        f_SetActorAnimationIfChanged(actor, 0, 8);
        actor->step = 0;
        actor->subState = 0;
        return 1;
    }
    return 0;
}
/* Runs the Big Ice Pig projectile attack: windup, linked projectile creation, readiness wait, randomized
 * hold, aimed release, animation synchronization, and cancellation when the child disappears. Blackjack
 * equipment selects the alternate defensive timing branch. */
void f_UpdateBigIcePigProjectileAttack(u8 *a) {
    s32 t;
    switch (a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 3, 8);
        a[6]++;
        break;
    case 1:
        t = a[0x79];
        if (t == 1) {
            PTR_AT(a, 0x10) = (u8 *)f_SpawnBigIcePigIceProjectile(a, 0);
            if (PTR_AT(a, 0x10) != 0) {
                a[0xBF] = t;
            } else {
                a[0xBF] = 0;
            }
            a[6]++;
        }
        break;
    case 2:
        if (!pigchild(a)) {
            if (PTR_AT(a, 0x10)[5] == 1) {
                S16_AT(a, 0x40) = (rand() & 0xF) + 4;
                a[6]++;
            }
        }
        break;
    case 3:
        if (!pigchild(a)) {
            if (--S16_AT(a, 0x40) == 0) {
                f_SetActorAnimationIfChanged(a, 4, 8);
                f_AimBigIcePigIceProjectile(a);
                a[6]++;
            }
        }
        break;
    case 4:
        if (!pigchild(a)) {
            if (U16_AT(PTR_AT(a, 0x38), 2) == S16_AT(a, 0x66)) {
                PTR_AT(a, 0x10)[5] = 2;
                a[0xBF] = 0;
                PTR_AT(a, 0x10) = 0;
                a[6]++;
            }
        }
        break;
    case 5:
        if (g_Tomba[0] != 1) {
            f_SetActorAnimationIfChanged(a, 1, 4);
            S16_AT(a, 0x40) = 0x3C;
            a[6] = 1;
            a[5] = 0;
        } else if (a[0x79] == 1) {
            S16_AT(a, 0x40) = 0x1E;
            f_SetActorAnimationIfChanged(a, 0, 8);
            a[6]++;
        }
        break;
    case 6:
        if (g_Tomba[0] != 1) {
            f_SetActorAnimationIfChanged(a, 1, 4);
            S16_AT(a, 0x40) = 0x3C;
            a[6] = 1;
            a[5] = 0;
        } else if (--S16_AT(a, 0x40) <= 0) {
            a[6] = 0;
            a[5] = 0;
        }
        break;
    }
}

typedef struct { s32 x, y, z; } Vec80132FF4;
/* Runs the forced Big Ice Pig appearance used by the giant-ice sequence. The actor grows from scale 0x0E00 to
 * 0x1200 while emitting ice effects, pauses briefly, then enters the ordinary active lifecycle. */
void f_UpdateBigIcePigSpawnSequence(u8 *a) {
    s16 v[6];
    s32 i, n;
    s32 s, x2, t;
    switch (a[6]) {
    case 0:
        a[0] = 0xB;
        a[0x5E] = 1;
        f_SetActorAnimationIfChanged(a, 1, 8);
        a[6]++;
        break;
    case 1:
        if (!(g_FrameCounter_u16 & 3)) {
            i = 0;
            n = (rand() & 1) + 2;
            for (; i < n; i++) {
                do {
                    *(Vec80132FF4 *)v = *(Vec80132FF4 *)(a + 0x2C);
                } while (0);
                v[1] += f_RandomCenteredOffset(0x40);
                v[3] += f_RandomCenteredOffset(0x40);
                v[5] += f_RandomCenteredOffset(0x40);
                f_SpawnTransientEffectAtFixedPosition(0x503, v, -0x32);
                f_SpawnTransientEffectAtFixedPosition(0x504, v, -0x32);
            }
        }
        S16_AT(a, 0xB8) += 0x20;
        if (U16_AT(a, 0xB8) >= 0x1200) {
            S16_AT(a, 0xB8) = 0x1200;
            S16_AT(a, 0x40) = 0x14;
            a[6]++;
        }
        S16_AT(a, 0xBA) = S16_AT(a, 0xBC) = S16_AT(a, 0xB8);
        s = S16_AT(a, 0xB8);
        S16_AT(a, 0x80) = s * 0x90 / 0x1000;
        S16_AT(a, 0x82) = S16_AT(a, 0x80) * 2;
        x2 = s * 0x140 / 0x1000;
        S16_AT(a, 0x84) = x2;
        S16_AT(a, 0x86) = x2 + s * 0x110 / 0x1000;
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[0x5E] = 0;
            a[0x2B] = 0;
            a[0] = 1;
            a[4] = 1;
            a[7] = 0;
            a[6] = 0;
            a[5] = 0;
        }
        break;
    }
    S16_AT(a, 0x32) += 0x1E;
    if (f_ResolveActorAreaPlanePosition(a) != 0) {
        if (a[0x29] == 0) {
            t = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84)));
            a[0x29] = t;
            if ((t & 0xFF) && (t & 1)) {
                a[0x29] = t | 0x80;
            }
        }
        if (a[0x29] & 0x80) {
            f_ApplyTerrainProfileOrientationToActor(a);
            S16_AT(a, 0x62) = g_GroundPitch;
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
            S16_AT(a, 0x62) = 0;
        }
        S16_AT(a, 0x60) = g_GroundYaw;
    }
}

typedef struct { s32 x, y, z; } Vec801332D0;
extern void f_UpdateKomaPigRanchActor();
/* Handles Big Ice Pig hit shrinkage, linked projectile response, hit-count progression, completion of Melt
 * the Giant Ice, break effects, and retirement.\n\nEvent ownership atlas: completes 0x15 Melt the Giant Ice!. */
void f_UpdateBigIcePigHitSequence(u8 *a) {
    s16 v[6];
    s32 i, n;
    s32 s, x2, t;
    Actor *b;
    switch (a[6]) {
    case 0: /* What it was going to throw flies off, or breaks. */
        if (a[0xBF] != 0 && (b = PTR_AT(a, 0x10)) != 0) {
            if (b->subState < 2 && AS_U16(b->scaleX) >= 0x800) {
                b->velY = 0;
                b->velX = rcos(S16_AT(a, 0x56)) >> 4;
                b->velZ = -rsin(S16_AT(a, 0x56)) >> 4;
                b->unk60 = -0x1800;
                b->unk62 = 0x380;
                b->speed = 0xF80;
                b->subState = 2;
            } else {
                b->state = 2;
            }
        }
        a[0x5E] = 1;
        a[0xBF] = 0;
        PTR_AT(a, 0x10) = 0;
        /* turn to where the blow came from */
        if (S16_AT(a, 0x64) != -1) {
            S16_AT(a, 0x56) = U16_AT(a, 0x64);
            S16_AT(a, 0x64) = -1;
            a[0xBE] = f_TestWrappedAngleSide(S16_AT(a, 0x56), S16_AT(a, 0x60), 0);
            f_ApplyActorOrientationToRotation(a, 1);
        }
        f_PlaySoundEffect(0x95, 0xF, 0);
        f_SetActorAnimationIfChanged(a, 1, 8);
        /* one hit makes it smaller, the next one breaks it */
        if (U16_AT(a, 0xB8) == 0x1200) {
            S16_AT(a, 0x66) = 0xE00;
        } else {
            S16_AT(a, 0x66) = 0xC00;
        }
        /* the number of hits of this pig, in half a byte */
        if (a[3] < 2) {
            u8 *g1 = (u8 *)&g_GameState;
            g1[0x19A] += 1 << (a[3] * 4);
        }
        a[6]++;
        break;
    case 1: /* drops of water while it gets smaller */
        if (!(g_FrameCounter_u16 & 3)) {
            i = 0;
            n = (rand() & 1) + 2;
            for (; i < n; i++) {
                do {
                    *(Vec801332D0 *)v = *(Vec801332D0 *)(a + 0x2C);
                } while (0);
                v[1] += f_RandomCenteredOffset(0x40);
                v[3] += f_RandomCenteredOffset(0x40);
                v[5] += f_RandomCenteredOffset(0x40);
                f_SpawnTransientEffectAtFixedPosition(0x503, v, -0x32);
                f_SpawnTransientEffectAtFixedPosition(0x504, v, -0x32);
            }
        }
        /* the size it has to reach; the box follows it */
        { u16 w = U16_AT(a, 0xB8) - 0x20;
        U16_AT(a, 0xB8) = w;
        if (S16_AT(a, 0x66) >= w) {
            S16_AT(a, 0xB8) = U16_AT(a, 0x66);
            if (S16_AT(a, 0x66) == 0xE00) {
                S16_AT(a, 0x40) = 8;
                a[6]++;
            } else {
                a[6] = 3;
            }
        }
        }
        if (U16_AT(a, 0xB8) == 0) {
            S16_AT(a, 0xB8) = 1;
        }
        S16_AT(a, 0xBA) = S16_AT(a, 0xBC) = S16_AT(a, 0xB8);
        s = S16_AT(a, 0xB8);
        S16_AT(a, 0x80) = s * 0x90 / 0x1000;
        S16_AT(a, 0x82) = S16_AT(a, 0x80) * 2;
        x2 = s * 0x140 / 0x1000;
        S16_AT(a, 0x84) = x2;
        S16_AT(a, 0x86) = x2 + s * 0x110 / 0x1000;
        break;
    case 2: /* back to its normal states */
        if (--S16_AT(a, 0x40) == 0) {
            a[0x5E] = 0;
            a[0x2B] = 0;
            a[0] = 1;
            a[4] = 1;
            a[7] = 0;
            a[6] = 0;
            a[5] = 0;
        }
        break;
    case 3: /* The last hit: the first pig ends event 0x15. */
        if (a[3] == 0 && f_UpdateEvent(0x15) < 0) {
            u8 *g2 = (u8 *)&g_GameState;
            g2[0x19A]--;
        }
        b = (u8 *)f_AllocateActor(0, 3, 2, 0xD);
        /* an ordinary pig comes out of it */
        if (b != 0) {
            f_SpawnTransientEffectAtFixedPosition(0x504, a + 0x2C, -0x32);
            *(void (**)())((u8 *)&b->callback) = f_UpdateKomaPigRanchActor;
            b->zone = a[0x2A];
            b->x = U16_AT(a, 0x2E);
            b->y = U16_AT(a, 0x32);
            b->z = U16_AT(a, 0x36);
            b->subtype = 0x80;
            b->animation = 1 - a[0xBE];
            f_PlaySoundEffect(0x8B, 0, 0);
        }
        a[4] = 3;
        break;
    }
    S16_AT(a, 0x32) += 0x1E;
    /* It stays on the ground all the time. */
    if (f_ResolveActorAreaPlanePosition(a) != 0) {
        if (a[0x29] == 0) {
            t = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84)));
            a[0x29] = t;
            if ((t & 0xFF) && (t & 1)) {
                a[0x29] = t | 0x80;
            }
        }
        if (a[0x29] & 0x80) {
            f_ApplyTerrainProfileOrientationToActor(a);
            S16_AT(a, 0x62) = g_GroundPitch_u16;
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
            S16_AT(a, 0x62) = 0;
        }
        S16_AT(a, 0x60) = g_GroundYaw_u16;
    }
}

/* Main Big Ice Pig lifecycle, dispatching initialization, active behavior phases, hit recovery, animation,
 * transforms, and cleanup for its two placement modes. */
void f_UpdateBigIcePigActor(Actor *actor) {
    s32 st;
    s32 s;
    s32 t;
    st = actor->state;
    switch (st) {
    case 0:
        f_InitializeBigIcePigActor(actor);
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        if (g_ScriptedInteractionMode_u8 == 0 && g_UsingItem == 0) {
            if (actor->hitAngle != 0) {
                actor->hitAngle--;
            } else {
                switch (actor->subState) {
                case 0:
                    f_SelectBigIcePigAction(actor);
                    break;
                case 1:
                    f_UpdateBigIcePigPlaneTurn(actor);
                    break;
                case 2:
                    f_UpdateBigIcePigProjectileAttack(actor);
                    break;
                case 3:
                    f_UpdateBigIcePigSpawnSequence(actor);
                    break;
                }
            }
            if (actor->active != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(actor);
                f_UpdateActorScaledOffsetModelTransforms(actor);
            }
        }
        actor->onGround = 0;
        break;
    case 2:
        f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        switch (actor->subState) {
        case 5:
        case 8:
            f_UpdateBigIcePigHitSequence(actor);
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
            s = actor->scaleX;
            actor->hitAngle = 0;
            actor->flags = 1;
            actor->state = 1;
            actor->radius = (s * 0x90) / 4096;
            actor->width = actor->radius * 2;
            t = (s * 0x140) / 4096;
            actor->heightOffset = t;
            actor->height = t + (s * 0x110) / 4096;
            if (actor->unk64 != -1) {
                actor->step = 1;
                actor->subState = 1;
            } else {
                actor->step = 0;
                actor->subState = 0;
            }
            actor->subStep = 0;
            break;
        }
        if (actor->active != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->onGround = 0;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Allocates a Big Ice Pig actor for the giant-ice sequence. The encounter variant is stored with bit 7 set so
 * initialization enters the visible spawn sequence. */
u8 *f_SpawnBigIcePigActor(Actor *actor, s32 b) {
    u8 *p = f_AllocateActorRecordByType(3, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    VOIDP_AT(p, 0x1C) = f_UpdateBigIcePigActor;
    p[0x2] = 40;
    p[0x3] = (b | 0x80);
    return p;
}

extern u8 D_80141E1C[];
extern u8 D_80143E40[];
void f_SetActorBoundsFromTable(Actor *a, s32 i);
void f_SetActorAnimationAndPartModels();
void f_UpdateArmadilloState1_0(u8 *a);
void f_UpdateArmadilloWalks(u8 *a);
void f_UpdateArmadilloStartsRolling(Actor *a);
void f_UpdateArmadilloState2_6(Actor *a);
void f_UpdateArmadilloState2_8(Actor *a);
/* Lifecycle of the Armadillos: subState 0 sleeps in the snow (only before the area is purified), 1 walks
 * about, 2 attacks. */
void f_UpdateArmadilloActor(Actor *actor)
{
    s8 **t;
    s32 st;
    s16 i;

    st = actor->state;
    switch (st) {
    case 0:
        actor->state = 1;
        actor->onGround = 0;
        actor->contactSide = 0;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->unkBF = 0;
        actor->zone = D_80141E1C[actor->subtype * 2];
        for (i = 2; i < 9; i++) {
            ((struct { u8 pad[0x60]; s16 h[9]; } *)actor)->h[i] = 0;
        }
        f_SetActorBoundsFromTable(actor, 0);
        t = (s8 **)g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 7, t[0x64 / 4], D_80143E40) != 0) {
            return;
        }
        AS_S32(actor->resource) = (s32)t[0x68 / 4];
        S16_AT(actor, 0x6A) = -1;
        actor->renderKind = 0;
        /* purified: they are awake from the start */
        if (g_PurifiedAreas & 0x10) {
            actor->flags = 0x11;
            f_SetActorAnimationAndPartModels(actor, 1);
            actor->timer2 = 0;
            actor->subState = 1;
        } else {
            actor->flags = 0x15;
            f_SetActorAnimationAndPartModels(actor, 0);
        }
        S16_AT(AS_S32(actor->parts[0]), 0xA) = -0x400;
        actor->rotX = 0;
        f_PlaceActorOnTerrainSurface(actor, 0, 1, 0);
        f_ApplyActorOrientationToRotation(actor, 1);
        actor->unk6E = -1;
        actor->unk47 = actor->mirrored;
        break;
    case 1:
        if (actor->subState != 0) {
            f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        }
        /* still for a few frames after a hit */
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
        } else {
            if (g_UsingItem != 0) {
                return;
            }
            if (g_ScriptedInteractionMode_u8 != 0) {
                return;
            }
            actor->unk68 = f_AdvanceActorSkeletalAnimation(actor);
            /* its own states */
            switch (actor->subState) {
            case 0:
                f_UpdateArmadilloState1_0(actor);
                break;
            case 1:
                f_UpdateArmadilloWalks(actor);
                break;
            case 2:
                f_UpdateArmadilloStartsRolling(actor);
                break;
            }
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        /* It does not leave its part of the area. */
        if (actor->z < 0x19FD) {
            actor->z = 0x19FD;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2: /* what Tomba has done to it */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* hit */
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                actor->unk68 = f_AdvanceActorSkeletalAnimation(actor);
                f_UpdateArmadilloState2_6(actor);
                if (actor->z < 0x19FD) {
                    actor->z = 0x19FD;
                }
            }
            break;
        case 1: /* grabbed */
            actor->unk68 = f_AdvanceActorSkeletalAnimation(actor);
            if (actor->step == 0) {
                actor->tintCode &= 0xBF;
                f_SetActorAnimationAndPartModels(actor, 7);
                f_AddEvilPigRobePower(8);
                f_PlaySoundEffect(0x93, 0, 0);
                actor->step++;
            }
            actor->rotZ = 0x800;
            actor->rotY = (AS_U16(actor->rotY) + 0x800) & 0xFFF;
            break;
        case 11: /* It becomes an ice candy. */
            if (f_SpawnIceCandyPickup(actor, 0, 1) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
        case 2: /* thrown away */
        case 7:
        case 8:
            f_UpdateArmadilloState2_8(actor);
            break;
        }
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
        } else {
            f_DestroyActor(actor);
        }
        break;
    }
}

void f_UpdateArmadilloState1_0(u8 *a) {
    s32 st = a[6];
    s32 st2;
    switch (st) {
    case 0:
        if ((s16)f_GetArmadilloDistanceBand(a, 0)) {
            S16_AT(a, 0x42) = 0x3C;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (!(g_FrameCounter_u16 & 3)) {
            f_SpawnJitteredActorEffect(a, 0);
        }
        st2 = a[7];
        switch (st2) {
        case 0:
            if (--S16_AT(a, 0x42) != 0) {
                if ((s16)f_GetArmadilloDistanceBand(a, 1)) {
                    S16_AT(a, 0x42) = 0x3C;
                    S16_AT(a, 0x40) = 0;
                    S16_AT(a, 0x44) = 0x1000;
                    a[7]++;
                }
            } else {
                a[5] = 2;
                a[6] = 0;
            }
            break;
        case 1:
            f_MoveArmadillo(a, 1);
            if (--S16_AT(a, 0x42) == 0) {
                if (S16_AT(a, 0x40) == 0) {
                    if ((s16)f_GetArmadilloDistanceBand(a, 1)) {
                        S16_AT(a, 0x42) = 0x3C;
                        S16_AT(a, 0x40) = st2;
                        S16_AT(a, 0x44) = -0x1000;
                    } else {
                        a[5] = 2;
                        a[6] = 0;
                    }
                } else {
                    a[5] = 2;
                    a[6] = 0;
                }
            }
            break;
        }
        break;
    }
}

/* An Armadillo walking about: a[6] 0 looks for Tomba, 1 choose, 2 stand, 3 turn, 4 walk. */
void f_UpdateArmadilloWalks(u8 *a) {
    s32 r;
    s32 hi;
    s32 t;
    s32 v;
    if (S16_AT(a, 0x42) > 0) {
        S16_AT(a, 0x42)--;
    }
    switch (a[6]) {
    case 0:
        f_SettleArmadilloOnTerrain(a, 0);
        /* t = 1 when he is near and in front, else further */
        if (S16_AT(a, 0x42) == 0) {
            t = (s16)f_GetArmadilloDistanceBand(a, 0);
            if (t != 0) {
                /* by chance: turn and look, attack (a[5] = 2), or go on */
                if (t == 1) {
                    r = 8;
                    hi = 0xE;
                } else {
                    r = 3;
                    hi = 0xB;
                }
                t = rand() & 0xF;
                if (t < (s16)r) {
                    if (f_IsTombaOnActorFacingSide(a)) {
                        S16_AT(a, 0x6E) = 0;
                        a[6] = 3;
                    } else {
                        a[6] = 4;
                        a[7] = 0;
                    }
                    S16_AT(a, 0x40) = (rand() & 0x3F) + 0x3C;
                    break;
                }
                if (t < hi) {
                    a[5] = 2;
                    a[6] = 0;
                    break;
                }
            }
        }
    case 1: /* how long, and what */
        t = rand() & 0xF;
        if (t < 4) {
            S16_AT(a, 0x40) = 0x3C;
        } else if (t < 0xD) {
            S16_AT(a, 0x40) = 0x78;
        } else {
            S16_AT(a, 0x40) = 0xD2;
        }
        t = rand();
        if ((t & 0xF) < 2) {
            f_SetActorAnimationAndPartModels(a, 0);
            a[6] = 2;
        } else if (t & 1) {
            S16_AT(a, 0x6E) = 0;
            a[6] = 3;
        } else {
            a[6] = 4;
            a[7] = 0;
        }
        break;
    case 2:
        f_SettleArmadilloOnTerrain(a, 0);
        if (--S16_AT(a, 0x40) == 0) {
            f_SetActorAnimationAndPartModels(a, 1);
            a[6] = 0;
        }
        break;
    case 3:
        f_SettleArmadilloOnTerrain(a, 0);
        if ((s16)f_TurnActorAroundAtSpeed(a, 0x80)) {
            a[6] = 4;
            a[7] = 0;
            a[0xBE] ^= 1;
        }
        break;
    case 4: /* walk */
        switch (a[7]) {
        case 0:
            if (a[0xBE] == 0) {
                S16_AT(a, 0x44) = 0x600;
            } else {
                S16_AT(a, 0x44) = -0x600;
            }
            a[7]++;
        case 1:
            /* something in its way: turn */
            if (a[0x5F] != 0 && !((a[0x5F] ^ a[0xBE]) & 1)) {
                r = 0x10;
            } else {
                r = f_MoveArmadillo(a, 0);
            }
            if (r & 0x10) {
                S16_AT(a, 0x6E) = 0;
                a[6] = 3;
            } else if (!(r & 3)) {
                /* or if the ground ends in front of it: turn */
                a[6]++;
            } else if (!(r & 2) && f_ClassifyActorTerrainAlongFacing(a, S16_AT(a, 0x80), (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84))) == 0 &&
                       g_GroundHeight_s16 - S16_AT(a, 0x32) >= 0x259) {
                S16_AT(a, 0x6E) = 0;
                a[6] = 3;
            } else if (--S16_AT(a, 0x40) == 0) {
                a[6] = 0;
            }
            break;
        }
        break;
    case 5:
        if ((s16)f_MoveArmadillo(a, 1)) {
            a[6] = 4;
        }
        break;
    }
}

s32 f_MoveArmadillo(Actor *a, s32 flag);
void f_SetActorAnimationAndPartModels();
s32 f_GetArmadilloDistanceBand(Actor *arg0, s32 arg1);
void f_SetActorBoundsFromTable(Actor *a, s32 i);
s32 f_IsTombaOnActorFacingSide(Actor *a);
s32 f_TurnActorAroundAtSpeed(Actor *a, s32 sp);
void f_SettleArmadilloOnTerrain(Actor *a, s32 k);
/* An Armadillo attacks by rolling: it turns to Tomba, jumps into a ball, spins for half a second, rolls at him,
 * stops, and stands up. */
void f_UpdateArmadilloStartsRolling(Actor *actor)
{
    s32 f = 0;
    s32 r;

    switch (actor->step) {
    case 0: /* Is he behind? then turn first */
        actor->unk52 = 0;
        if (f_IsTombaOnActorFacingSide(actor) == 0) {
            actor->step = 2;
            actor->subStep = 0;
            break;
        }
        actor->unk6E = 0;
        actor->step++;
    case 1:
        f_SettleArmadilloOnTerrain(actor, 0);
        if ((s16)f_TurnActorAroundAtSpeed(actor, 0x100) != 0) {
            actor->mirrored ^= 1;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 2: /* the ball: rotZ turns faster and faster */
        if (actor->unk6E < 0) {
            if (f_IsTombaOnActorFacingSide(actor) != 0) {
                actor->unk6E = 0;
            } else {
                f = 1;
            }
        } else if ((s16)f_TurnActorAroundAtSpeed(actor, 0x100) != 0) {
            f = 1;
            actor->mirrored ^= 1;
        }
        actor->unk52 += 0x10;
        actor->rotZ = (actor->rotZ + actor->unk52) & 0xFFF;
        if (actor->unk52 > 0x100) {
            actor->unk52 = 0x100;
        }
        /* subStep: 0 jump, 1 land, 2 spin on the spot, 3 go */
        switch (actor->subStep) {
        case 0:
            f_SettleArmadilloOnTerrain(actor, 1);
            f_SetActorAnimationAndPartModels(actor, 2);
            f_SetActorBoundsFromTable(actor, 1);
            actor->velY = -0x3800;
            actor->unk50 = 0x400;
            actor->timer = 0;
            actor->speed = 0;
            actor->unk52 = 0x40;
            actor->behaviour = 0;
            actor->unkBF = 1;
            actor->flags |= 4;
            f_PlaySoundEffect(7, 0, 0);
            actor->subStep++;
            break;
        case 1:
            if ((s16)f_MoveArmadillo(actor, 1) != 0) {
                actor->timer = 0x1E;
                actor->unkBF = 0;
                actor->subStep = 2;
            } else if (actor->unk68 == 1) {
                f_SetActorAnimationAndPartModels(actor, 3);
                actor->unk52 = 0;
            }
            break;
        case 2:
            f_SettleArmadilloOnTerrain(actor, 1);
            if (!(g_FrameCounter_u16 & 3)) {
                f_SpawnJitteredActorEffect(actor, 1);
            }
            if (actor->timer != 0) {
                actor->timer--;
            } else if (actor->unk68 == 1) {
                f_SetActorAnimationAndPartModels(actor, 5);
                actor->subStep++;
            }
            break;
        case 3:
            f_SettleArmadilloOnTerrain(actor, 1);
            if (f != 0) {
                if (actor->mirrored != 0) {
                    actor->speed = -0x3200;
                } else {
                    actor->speed = 0x3200;
                }
                actor->subStep = 0;
                actor->step++;
            }
            break;
        }
        break;
    case 3: /* It rolls at 0x3200. */
        actor->rotZ = (actor->rotZ + actor->unk52) & 0xFFF;
        if (!(g_FrameCounter_u16 & 3)) {
            f_SpawnJitteredActorEffect(actor, 1);
        }
        /* r & 0x10 = something in its way hit it */
        if (actor->contactSide == 0 || ((actor->contactSide ^ actor->mirrored) & 1)) {
            r = (s16)f_MoveArmadillo(actor, 1);
        } else {
            r = 0x10;
        }
        /* hit: it goes to state 2 */
        if (r & 0x10) {
            actor->state = 2;
            actor->flags = 1;
            actor->subState = 0;
            actor->step = 0;
            if (actor->mirrored == 1) {
                actor->hitAngle = (actor->unk60 >> 8) ^ 0x80;
            } else {
                actor->hitAngle = actor->unk60 >> 8;
            }
            break;
        }
        /* It has hit Tomba: bounce back. */
        if (actor->behaviour != 0) {
            actor->step = 5;
            actor->subStep = 0;
            actor->speed = -(actor->speed >> 3);
            break;
        }
        f = (s16)f_GetArmadilloDistanceBand(actor, 1);
        /* the edge of the ground */
        if (f == 0 && f_ClassifyActorTerrainAlongFacing(actor, 0x12C, (s16)(actor->height - actor->heightOffset)) == 0 && g_GroundHeight_s16 - actor->y > 0x258) {
            actor->subStep = 1;
        }
        /* no longer near him: brake */
        switch (actor->subStep) {
        case 0:
            if (f == 1) {
                actor->subStep = f;
            }
            break;
        case 1:
            if (f == 0 && (r & 3)) {
                actor->timer2 = actor->speed >> 2;
                actor->unk52 = 0;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        }
        break;
    case 4: /* braking */
        f_SpawnJitteredActorEffect(actor, 1);
        f_SpawnJitteredActorEffect(actor, 1);
        f_MoveArmadillo(actor, 1);
        actor->speed -= actor->timer2;
        if ((u16)(actor->speed + 0x1000) <= 0x2000) {
            actor->speed = 0;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 5: /* up again */
        switch (actor->subStep) {
        case 0:
            f_SettleArmadilloOnTerrain(actor, 1);
            f_SetActorAnimationAndPartModels(actor, 3);
            actor->velY = -0x3800;
            actor->unk50 = 0x400;
            actor->unk52 = 0x100;
            actor->behaviour = 0;
            actor->unkBF = 1;
            actor->rotZ -= 0x2000;
            actor->subStep++;
            break;
        case 1:
            if (actor->unk68 == 1) {
                actor->subStep = 2;
                f_SetActorAnimationAndPartModels(actor, 4);
            }
        case 2: /* It stops with its feet down. */
            actor->rotZ += actor->unk52;
            if (actor->rotZ >= 0) {
                actor->rotZ = 0;
                f = 1;
            }
            if ((s16)f_MoveArmadillo(actor, 1) != 0 && f != 0) {
                actor->unkBF = 0;
                f_SetActorBoundsFromTable(actor, 0);
                actor->flags &= 0xFB;
                f_SetActorAnimationAndPartModels(actor, 1);
                actor->timer2 = 0x78;
                actor->subState = 1;
                actor->step = 0;
                actor->subStep = 0;
            }
            break;
        }
        break;
    }
}

void f_UpdateArmadilloState2_6(Actor *actor) {
    s32 r;
    s32 t;
    s32 u;
    switch (actor->step) {
    case 0:
        f_SetActorAnimationAndPartModels(actor, 6);
        f_SetActorBoundsFromTable(actor, 2);
        if (actor->active != 0) {
            f_PlaySoundEffect(0x93, 0, 0);
        }
        if (actor->flags == 3 && !(actor->tintCode & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(actor, AS_S32(actor->parts[1]), -0x32, 0);
            actor->tintCode |= 0x40;
        }
        f_ApplyAreaPlaneDirectionToActor(actor);
        if (actor->unk6E != -1) {
            actor->unk6E = -1;
            if (actor->mirrored != 0) {
                actor->rotY = (g_GroundYaw_u16 + 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw_u16;
            }
        }
        actor->unkBF = 1;
        t = (s16)g_GroundYaw_u16;
        u = actor->hitAngle;
        S16_AT(actor, 0x4A) = -0x3800;
        actor->unk50 = 0x400;
        if (f_TestWrappedAngleSide(u << 4, t, 1) != 0) {
            actor->speed = 0x800;
        } else {
            actor->speed = -0x800;
        }
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 1) != 0) {
            actor->unk52 = -0x100;
        } else {
            actor->unk52 = 0x100;
        }
        actor->hitAngle = 0;
        if (actor->subState == 5) {
            f_SetActorRenderTint(actor, 0xF0, 0x50, 0x50);
        }
        actor->step++;
        break;
    case 1:
        AS_U16(actor->rotZ) -= AS_U16(actor->unk52);
        r = f_MoveArmadillo(actor, 1);
        if (r & 3) {
            if (actor->unk52 > 0) {
                actor->timer = (AS_U16(actor->rotZ) + 0x800) & 0xFFF;
                actor->timer2 = AS_U16(actor->unk52);
            } else {
                actor->timer = 0x1000 - ((AS_U16(actor->rotZ) + 0x800) & 0xFFF);
                actor->timer2 = -AS_U16(actor->unk52);
            }
            actor->step++;
        }
        break;
    case 2:
        f_MoveArmadillo(actor, 1);
        AS_U16(actor->rotZ) -= AS_U16(actor->unk52);
        actor->timer -= AS_U16(actor->timer2);
        if (actor->timer <= 0) {
            actor->rotZ = 0x800;
            actor->speed = 0;
            actor->timer = 0x64;
            actor->step++;
        }
        break;
    case 3:
        r = f_MoveArmadillo(actor, 1);
        if (actor->timer == 0) {
            if (r & 3) {
                actor->step++;
                f_SetActorAnimationAndPartModels(actor, 2);
            }
        } else {
            AS_U16(actor->timer)--;
        }
        break;
    case 4:
        if (actor->unk68 == 1) {
            actor->state = 1;
            actor->subState = 2;
            actor->step = 5;
            actor->subStep = 0;
            actor->renderMode = 0;
            actor->tintCode &= 0xBF;
            f_SetActorBoundsFromTable(actor, 1);
            actor->flags = 0x11;
        }
        break;
    }
}

void f_UpdateArmadilloState2_8(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->tintCode &= 0xBF;
        if (actor->active != 0) {
            f_PlaySoundEffect(0x93, 0, 0);
        }
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x19, 7);
        f_SetActorAnimationAndPartModels(actor, 8);
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 0) != 0) {
            actor->velX = -rcos(actor->rotY) >> 4;
            actor->velZ = rsin(actor->rotY) >> 4;
        } else {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        if (actor->subState == 8) {
            f_SetActorRenderTint(actor, 0xF0, 0x50, 0x50);
        }
        actor->step++;
        break;
    case 1:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        actor->rotZ += 0x180;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x80, 0) != 0) {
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

s32 f_MoveArmadillo(Actor *actor, s32 flag) {
    s32 r;
    s32 t;
    POS_X(actor) += actor->speed * actor->velX;
    POS_Z(actor) += actor->speed * actor->velZ;
    r = 0;
    switch (actor->unkBF) {
    case 1:
        if (actor->velY >= 0) {
            actor->unkBF = 2;
        }
    case 2:
        actor->velY += actor->unk50;
        if (actor->velY > 0x2800) {
            actor->velY = 0x2800;
        }
        actor->y += actor->velY >> 8;
        break;
    default:
        POS_Y(actor) += actor->speed * actor->velY;
        actor->y += 8;
        break;
    }
    f_ResolveActorAreaPlanePosition(actor);
    if (actor->z < 0x19FD && actor->mirrored == 1) {
        r = 0x10;
        actor->z = 0x19FD;
    } else if (f_ResolveActorFacingTerrainContact(actor, actor->radius, 0) != 0) {
        r = 0x10;
    }
    if (actor->unkBF != 1) {
        t = f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (t == 1) {
            r |= 1;
        } else if (t == 2) {
            if (((g_GroundFlags_u16 >> 8) & 0xF) == 7) {
                actor->state = 3;
                return -1;
            }
        } else if (actor->onGround == 1) {
            r |= 2;
        }
        if (actor->unkBF == 0) {
            if (!(r & 3)) {
                actor->unkBF = 2;
                actor->velY = 0;
                actor->unk50 = 0x400;
            }
        } else if (r & 3) {
            if (r & 2) {
                actor->velY = 0;
            }
            actor->unkBF = 0;
        }
    }
    if (r & 1) {
        f_ApplyTerrainProfileOrientationToActor(actor);
    } else {
        f_ApplyAreaPlaneDirectionToActor(actor);
    }
    if (actor->unk6E < 0) {
        if (flag == 0) {
            actor->rotZ = (s16)g_GroundPitch_u16 >> 2;
        }
        if (actor->mirrored != 0) {
            actor->rotY = (g_GroundYaw_u16 + 0x800) & 0xFFF;
            if (flag == 0) {
                actor->rotZ = 0x1000 - actor->rotZ;
            }
        } else {
            actor->rotY = g_GroundYaw_u16;
        }
        actor->unk60 = g_GroundYaw_u16;
        actor->unk6C = actor->rotY;
    }
    return (s16)r;
}

extern u8 D_80145770[];
extern void f_StartActorSkeletalAnimation();
extern void f_SetActorPartModel();
/* Starts an animation; its first frame says which models parts 0 and 1 use. */
void f_SetActorAnimationAndPartModels(Actor *actor, s32 b)
{
    u16 t;
    s16 hi;

    f_StartActorSkeletalAnimation(actor, D_80145770, b);
    t = *(u16 *)(actor->sequence + 4);
    hi = (s16)t >> 4;
    if ((actor->unk6A & 0xF) != (t & 0xF)) {
        f_SetActorPartModel(actor->parts[0], 0x19, t & 0xF);
    }
    if (actor->unk6A >> 4 != hi) {
        f_SetActorPartModel(actor->parts[1], 0x19, hi);
    }
    actor->unk6A = t;
}

extern s8 g_TombaY[];
s32 f_GetArmadilloDistanceBand(Actor *actor, s32 arg1) {
    s32 temp_v1;
    u8 temp_v1_2;

    if ((g_Tomba_appearanceFlags & 0x8200) || ((temp_v1_2 = *((u8 *)g_TombaZone_s8Array), (temp_v1_2 != 1)) && ((u32) (temp_v1_2 - 5) >= 3U)) || ((u32) (((AS_U16(actor->y) - *((u16 *)g_TombaY)) + 0x96) & 0xFFFF) >= 0x259U)) {
        return 0;
    }
    temp_v1 = *((u16 *)g_TombaZ_s8Array) - AS_U16(actor->z);
    if (arg1 != 0) {
        return (u32) ((temp_v1 + 0x12C) & 0xFFFF) < 0x258U;
    }
    if ((u32) ((temp_v1 + 0x1F4) & 0xFFFF) >= 0x3E8U) {
        return ((u32) ((temp_v1 + 0x320) & 0xFFFF) < 0x640U) * 2;
    }
    return 1;
}

extern s16 D_80141E04[][4];
void f_SetActorBoundsFromTable(Actor *actor, s32 i) {
    actor->radius = D_80141E04[i][0];
    actor->width = D_80141E04[i][1];
    actor->heightOffset = D_80141E04[i][2];
    actor->height = D_80141E04[i][3];
}

extern s8 g_TombaX_s8Array[];
/* Is Tomba on the side the actor faces? Always 0 while one of Tomba's 0x8200 appearance flags is set. */
s32 f_IsTombaOnActorFacingSide(Actor *actor) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array - actor->x;
    dz = *(u16 *)g_TombaZ_s8Array - actor->z;
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->rotY, 0) != 0;
}

/* Turns the actor half a circle, sp a frame. */
s32 f_TurnActorAroundAtSpeed(Actor *actor, s32 sp)
{
    switch (actor->unk6E) {
    case 0:
        if (actor->mirrored != 0) {
            actor->unk4E = -sp;
            actor->unk6C = actor->rotY - 0x800;
        } else {
            actor->unk4E = sp;
            actor->unk6C = actor->rotY + 0x800;
        }
        actor->unk6E++;
    case 1:
        actor->rotY += actor->unk4E;
        if (actor->mirrored != 0) {
            if (actor->rotY <= actor->unk6C) {
                actor->rotY = actor->unk6C;
                actor->unk6E = -1;
                actor->rotZ = 0x1000 - actor->rotZ;
                return 1;
            }
        } else {
            if (actor->rotY >= actor->unk6C) {
                actor->rotY = actor->unk6C;
                actor->unk6E = -1;
                actor->rotZ = 0x1000 - actor->rotZ;
                return 1;
            }
        }
        break;
    }
    return 0;
}

extern s32 rand(void);
extern void f_PlaySoundEffect();
/* Spawns an effect at the actor, moved a little at random. */
void f_SpawnJitteredActorEffect(Actor *actor, s16 b)
{
    s32 v[3];

    v[0] = POS_X(actor);
    if (b == 0) {
        v[1] = POS_Y(actor);
    } else {
        v[1] = POS_Y(actor) + (actor->heightOffset << 16);
    }
    v[2] = POS_Z(actor);
    ((s16 *)v)[1] += (rand() & 0x7F) - 0x3F;
    ((s16 *)v)[5] += (rand() & 0x7F) - 0x3F;
    if (g_PurifiedAreas & 0x10) {
        f_SpawnTransientEffectAtFixedPosition(0, v, -0x32);
    } else {
        f_SpawnTransientEffectAtFixedPosition(0xD, v, -0x32);
    }
    f_PlaySoundEffect(0x92, 0, 0);
}

void f_SettleArmadilloOnTerrain(Actor *actor, s32 k)
{
    s32 r;

    actor->y += 8;
    f_ResolveActorAreaPlanePosition(actor);
    f_ResolveActorFacingTerrainContact(actor, actor->radius, 0);
    r = actor->onGround;
    r |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
    if (r) {
        f_ApplyTerrainProfileOrientationToActor(actor);
    } else {
        f_ApplyAreaPlaneDirectionToActor(actor);
    }
    if (actor->unk6E < 0) {
        if (k == 0) {
            actor->rotZ = g_GroundPitch >> 2;
        }
        if (actor->mirrored != 0) {
            actor->rotY = (g_GroundYaw_u16 + 0x800) & 0xFFF;
            if (k == 0) {
                actor->rotZ = 0x1000 - actor->rotZ;
            }
        } else {
            actor->rotY = g_GroundYaw_u16;
        }
        actor->unk60 = g_GroundYaw_u16;
        actor->unk6C = actor->rotY;
    }
}

void f_CompleteKujaraReflectorPegBreak(Actor *arg0);
/* Lifecycle for the first Kujara reflector/peg progression actor; its break states spawn effects and advance
 * the shared peg-progress low byte. */
void f_UpdateKujaraReflectorPegActor(Actor *actor)
{
    s32 v;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 6) != 0) {
            break;
        }
        actor->renderKind = 0xF;
        actor->renderMode |= 4;
        (actor->parts[0])[0x3F] = 0xC;
        actor->radius = 0x7F;
        actor->width = 0xFE;
        actor->heightOffset = 0xBE;
        actor->height = 0x114;
        actor->flags = 1;
        actor->onGround = 0;
        actor->zone = 0;
        actor->state++;
        f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
        break;
    case 1:
        ((void (*)())f_QueueRenderUnlessNearSummit)(actor);
        v = actor->active;
        goto tail;
    case 2:
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
            f_CompleteKujaraReflectorPegBreak(actor);
            actor->state = 3;
            return;
        case 3:
            actor->rotZ += 0x200;
            actor->y += 0x20;
            if (f_ResolveActorAreaPlanePosition(actor) == 0) {
                return;
            }
            if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset))) {
                f_CompleteKujaraReflectorPegBreak(actor);
                actor->state = 3;
                return;
            }
            break;
        }
        v = f_TestAndQueueActorForRender(actor);
    tail:
        if (v) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Spawns the reflector/peg break effects and increments ReflectorKujaraWashForestPegsProgress when the linked
 * completion helper succeeds. */
void f_CompleteKujaraReflectorPegBreak(Actor *actor) {
    s32 temp_s1;

    temp_s1 = POS(actor);
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), temp_s1, 0x700, 0x18);
    f_PlaySoundEffect(0xC, 0, 0);
    actor->y = (u16) (actor->y + 0x64);
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), temp_s1, 0x800, -0x7FE8);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_SpawnKujaraReflectorRewardPickup(actor) != 0) {
        g_GameState.pad1[0x157] += 1;
    }
}

#define M (*(u8 **)(a + 0xFC))
s32 f_SantaHammersSackScriptStep(u8 *a) {
    s16 v[6];
    u8 *p;
    switch (a[0x78]) {
    case 0:
        f_SetActorAnimation(a, 0x11, 4);
        a[0x78]++;
    case 1:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            v[1] = *(u16 *)(M + 0x2C) + ((*(s16 *)(M + 0x18) * 25) >> 10);
            v[3] = *(u16 *)(M + 0x30) + ((*(s16 *)(M + 0x1E) * 25) >> 10);
            v[5] = *(u16 *)(M + 0x34) + ((*(s16 *)(M + 0x24) * 25) >> 10);
            p = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x14, v, -0x32);
            if (p != 0) {
                p[0x28] |= 0x80;
            }
            D_800BFA00 = 4;
            f_PlaySoundEffect(0x32, -5, 0);
            a[0x78]++;
        }
        break;
    case 2:
        if (a[0x79] != 1) {
            return 0;
        }
        f_SetActorAnimation(a, 1, 4);
        a[0x78]++;
        break;
    case 3:
        if (D_800BFA00 == 5) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_SantaEntersWithSackScriptStep(u8 *a)
{
    u8 *g;
    u8 *c;
    u8 *p;
    s32 t;
    s32 t2;
    s16 dx, dz;

    switch (a[0x78]) {
    case 0:
        g = g_SceneState_u8Array;
        t = S32_AT(a, 0x14);
        S32_AT(a, 0x14) = S32_AT(g, 0x58);
        S32_AT(g, 0x58) = t;
        f_SetActorAnimation(a, 0x16, 4);
        S16_AT(a, 0x40) = 0;
        a[0x78]++;
    case 1:
        S16_AT(a, 0x36) = 0x238C - S16_AT(a, 0x40) * 9;
        S16_AT(a, 0x2E) = 0x10C2 - S16_AT(a, 0x40) / 3;
        if (++S16_AT(a, 0x40) >= 0x12) {
            a[0x78]++;
        }
    case 2:
        if (a[0x79] != 1) {
            break;
        }
        c = g_CameraState_u8Array;
        c[0x64] = 1;
        S32_AT(c, 0x38) = 0x12E00000;
        S32_AT(c, 0x3C) = 0xE4B90000;
        S32_AT(c, 0x40) = 0x24270000;
        S16_AT(c, 0x6E) = 0x130;
        S16_AT(c, 0x70) = 0x1060;
        c[0x66] = 0;
        S16_AT(c, 0x6C) = 0x700;
        dx = U16_AT(a, 0x2E) - (u16)g_TombaX;
        dz = U16_AT(a, 0x36) - (u16)g_TombaZ;
        S16_AT(a, 0x64) = ratan2(dz, dx) & 0xFFF;
        S16_AT(a, 0x66) = SquareRoot0(dx * dx + dz * dz);
        S16_AT(a, 0x50) = -0x800;
        S16_AT(a, 0x68) = U16_AT(a, 0x64) + 0x1180;
        f_SetActorAnimation(a, 0x17, 4);
        a[0x78]++;
        break;
    case 3:
        t2 = (ratan2(S16_AT(a, 0x36) - g_TombaZ, g_TombaX - S16_AT(a, 0x2E)) & 0xFFF) + 0x300;
        S16_AT(a, 0x56) += 0x10;
        if (S16_AT(a, 0x56) >= t2) {
            S16_AT(a, 0x56) = t2;
        }
        S16_AT(a, 0x50) += 0x38;
        if (S16_AT(a, 0x50) >= -0x400) {
            S16_AT(a, 0x50) = -0x400;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        if (S16_AT(a, 0x32) < -0x1BBB) {
            S16_AT(a, 0x32) = -0x1BBC;
            S16_AT(a, 0x50) = 0;
            return 1;
        }
        p = *(u8 **)(a + 0x14);
        S16_AT(p, 0x2E) = U16_AT(a, 0x2E) + 0x11;
        S16_AT(p, 0x32) = U16_AT(a, 0x32) + 0x11;
        S16_AT(p, 0x36) = U16_AT(a, 0x36) + 0x11;
        S16_AT(p, 0x56) = U16_AT(a, 0x56);
        S16_AT(p, 0x58) = U16_AT(a, 0x58);
        break;
    }
    return 0;
}

extern u8 *g_CurrentScriptActor;
static inline void dcc_trail(u8 *a)
{
    s16 v[6];
    u8 *c = PTR_AT(a, 0x14);
    u8 *e;
    s32 r;
    s32 q;

    S16_AT(c, 0x2E) = U16_AT(a, 0x2E) + 0x11;
    S16_AT(c, 0x32) = U16_AT(a, 0x32) + 0x11;
    S16_AT(c, 0x36) = U16_AT(a, 0x36) + 0x11;
    S16_AT(c, 0x56) = U16_AT(a, 0x56);
    S16_AT(c, 0x58) = U16_AT(a, 0x58);
    v[1] = U16_AT(a, 0xAC) + (-S16_AT(a, 0x98) >> 4);
    v[3] = U16_AT(a, 0xB0) + (-S16_AT(a, 0x9E) >> 4) + (rand() & 0x1F);
    r = rand() & 0x3F;
    q = U16_AT(a, 0xB4) + (-S16_AT(a, 0xA4) >> 4) + 0x20;
    v[5] = q - r;
    e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x511, v, 0);
    if (e != NULL) {
        e[0x28] |= 0x80;
    }
    e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x512, v, 0);
    if (e != NULL) {
        e[0x28] |= 0x80;
    }
}
s32 f_SantaFliesAwayScriptStep(u8 *a)
{
    u8 *t = g_CurrentScriptActor;
    s32 z;
    s32 m;
    s32 w;
    Tomba *tomba;
    s32 q, r;
    s32 d;

    S16_AT(t, 0x56) = ratan2(-(s16)(U16_AT(a, 0x36) - U16_AT(t, 0x36)), (s16)(U16_AT(a, 0x2E) - U16_AT(t, 0x2E))) & 0xFFF;
    r = ratan2(-(s16)(U16_AT(a, 0x36) - g_TombaZ_u16), (s16)(U16_AT(a, 0x2E) - g_TombaX_u16));
    tomba = g_Tomba;
    tomba->rotY = r & 0xFFF;
    if ((g_FrameCounter_u16 & 0xF) == 0) {
        f_PlaySoundEffect(0x38, 0xD, 0);
    }
    switch (a[0x78]) {
    case 0:
        U16_AT(a, 0x50) += 0x50;
        S16_AT(a, 0x32) = (rsin(S16_AT(a, 0x50)) >> 6) - 0x1BBC;
        U16_AT(a, 0x44) += 0x80;
        if (S16_AT(a, 0x44) >= 0x4000) {
            S16_AT(a, 0x44) = 0x4000;
        }
        U16_AT(a, 0x64) += S16_AT(a, 0x44) >> 8;
        U16_AT(a, 0x66) -= 1;
        S16_AT(a, 0x2E) = g_TombaX_u16 + rcos(S16_AT(a, 0x64)) * S16_AT(a, 0x66) / 4096;
        m = rsin(S16_AT(a, 0x64)) * S16_AT(a, 0x66) / 4096;
        d = g_TombaZ_u16;
        z = d + m;
        q = (s16)g_TombaX_u16 - S16_AT(a, 0x2E);
        d = (s16)z - (s16)d;
        S16_AT(a, 0x36) = z;
        w = ratan2(d, q) + 0x300;
        w -= S16_AT(a, 0x44) >> 7;
        S16_AT(a, 0x56) = w;
        if (S16_AT(a, 0x68) <= S16_AT(a, 0x64)) {
            a[0] = 2;
            S16_AT(a, 0x4A) = 0;
            S16_AT(a, 0x4C) = S16_AT(a, 0x44) / 2;
            a[0x78]++;
        }
        dcc_trail(a);
        break;
    case 1:
        if ((s16)g_TombaZ_u16 <= S16_AT(a, 0x36)) {
            f_StartTombaScriptedAnimation(tomba, 0xC4, 8);
            f_SetActorAnimationIfChanged(g_CurrentScriptActor, 0xD, 8);
            a[0x78]++;
        }
    case 2:
        U16_AT(a, 0x4A) += 0x158;
        if (S16_AT(a, 0x4A) >= 0x5000) {
            S16_AT(a, 0x4A) = 0x5000;
        }
        U16_AT(a, 0x2E) += 0xC;
        S32_AT(a, 0x30) -= S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        U16_AT(a, 0x56) -= 0x20;
        U16_AT(a, 0x58) -= 0x18;
        dcc_trail(a);
        if (S16_AT(a, 0x32) < -0x2327) {
            D_800BFA00 = 6;
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { u8 pad[0x3C]; u8 *p3C; } S808;
extern S808 g_SceneState_S808;
extern u8 g_TombaCutsceneControl;
extern u8 *g_SpawnedPickup;
s32 f_GiveSackToSantaScriptStep(u8 *a)
{
    u8 *b;
    Actor *e;
    S808 *g;
    s16 t;

    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 0);
        e = f_SpawnAreaLinkedItemPickupActor(a, 0x2D);
        g = &g_SceneState_S808;
        g->p3C = e;
        if (e != 0) {
            e->unk60 = 0x30;
            g->p3C[0x5E] = 0;
        }
        f_QueueItemMessage(0x2D, 4);
        f_RemoveItemWithoutMessage(0x2D, 1);
        a[0x78]++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimation(a, 0x13, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            f_SetActorAnimation(a, 0x18, 4);
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            b = g_SpawnedPickup;
            *(s16 *)(b + 0x60) = 0;
            b[5] = 1;
            *(s16 *)(b + 0x58) = 0;
            *(s16 *)(b + 0x2E) = *(s16 *)(*(u8 **)(a + 0xDC) + 0x2C) - ((rsin(0) * 0xA0) >> 12);
            *(s16 *)(b + 0x32) = *(s16 *)(*(u8 **)(a + 0xDC) + 0x30) + ((rcos(*(s16 *)(b + 0x58)) * 0xA0) >> 12);
            *(s16 *)(b + 0x36) = *(s16 *)(*(u8 **)(a + 0xDC) + 0x34);
            a[0x78]++;
        }
        break;
    case 3:
        b = g_SpawnedPickup;
        *(s16 *)(b + 0x2E) = *(s16 *)(*(u8 **)(a + 0xDC) + 0x2C) - ((rsin(*(s16 *)(b + 0x58)) * 0xA0) >> 12);
        *(s16 *)(b + 0x32) = *(s16 *)(*(u8 **)(a + 0xDC) + 0x30) + ((rcos(*(s16 *)(b + 0x58)) * 0xA0) >> 12);
        *(s16 *)(b + 0x36) = *(s16 *)(*(u8 **)(a + 0xDC) + 0x34);
        if ((*(s16 *)(b + 0x58) -= 0x78) < -0xBB7) {
            f_SetActorAnimation(a, 0, 4);
            b[0x5E] = 3;
            b[5] = 0;
            *(s16 *)(b + 0x60) = 0x3C;
            *(s16 *)(b + 0x62) = 0;
            *(s16 *)(b + 0x58) = 0;
            a[0] = 2;
            *(s16 *)(a + 0x80) = 0x8C;
            *(s16 *)(a + 0x40) = 0;
            a[0x78]++;
        }
        break;
    case 4:
        if (++*(s16 *)(a + 0x40) >= 0x1E) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_80141E20[];
extern u8 D_80141E30[];
extern u8 D_80141EC0[];
extern u8 D_80141ED8[];
extern u8 D_80141F50[];
extern u8 D_80142078[];
extern u8 D_80142098[];
/* Runs Santa's Kujara Ranch conversation scripts and Big Sack handoff phases, selecting dialogue from sack
 * ownership and event state. */
void f_UpdateSantaBringTheBigSackConversation(Actor *actor)
{
    u8 *g;
    u8 *t;
    u8 *p;
    u8 v;
    u8 *q;

    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_80141E20);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x271] != 0) {
                    f_LoadActorScript(actor, D_80141ED8);
                } else {
                    if (g[0x190] != 0) {
                        t = D_80141EC0;
                    } else {
                        t = D_80141E30;
                        g[0x190] = 1;
                    }
                    f_LoadActorScript(actor, t);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (g_EventBringTheBigSack == 0xFF) {
                    f_LoadActorScript(actor, D_80141F50);
                    p = g_SpawnedPickup;
                    actor->scriptStatus = 2;
                    actor->unk14 = p;
                    actor->step++;
                } else {
                    actor->subState = 0;
                }
                break;
            case 2:
                f_LoadActorScript(actor, D_80142078);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 3:
                f_LoadActorScript(actor, D_80142098);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 4:
                p = g_SceneState_u8Array;
                if (*(u8 **)(p + 0x58) != NULL) {
                    (*(u8 **)(p + 0x58))[4] = 2;
                    (*(u8 **)(p + 0x58))[5] = 0;
                }
                actor->state = 2;
                v = 0x10;
                goto set;
            }
        }
        if (actor->step == 3) {
            actor->unk50 += 0x20;
            actor->y = rsin(actor->unk50) / 64 - 0x1BBC;
            q = actor->unk14;
            S16_AT(q, 0x2E) = actor->x + 0x11;
            S16_AT(q, 0x32) = actor->y + 0x11;
            S16_AT(q, 0x36) = actor->z + 0x11;
            S16_AT(q, 0x56) = actor->rotY;
            S16_AT(q, 0x58) = actor->rotZ;
        }
        break;
    }
    actor->partFrame = 0x10;
    actor->partCount = 0x10;
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    if (actor->unk47 != 0) {
        actor->partFrame = 0x10;
        actor->partCount = 0x10;
        return;
    }
    v = 0xF;
set:
    actor->partFrame = v;
    actor->partCount = v;
}

extern u8 D_8013FBDC[];
static inline s32 santa_setup(Actor *actor, u8 *g)
{
    u8 *e;

    actor->unk47 = 0;
    if (g_FreeModelPartCount == 0) {
        return 0;
    }
    actor->partCount = 0x10;
    e = f_AllocateActorModelPart();
    actor->parts[15] = e;
    *(s16 *)(e + 6) = 7;
    *(s16 *)(e + 0) = 0;
    *(s16 *)(e + 2) = 0;
    *(s16 *)(e + 4) = 0;
    *(s16 *)(e + 0x38) = 0x1000;
    *(s16 *)(e + 0x3A) = 0x1000;
    *(s16 *)(e + 0x3C) = 0x1000;
    f_SetActorPartModel(e, 1, 0x13);
    AS_S32(actor->resource) = *(s32 *)(g + 0x10);
    PTR_AT(actor, 0x7C) = D_80017FE8;
    if (D_800BFA00 != 0) {
        f_SetActorAnimation(actor, 0xC3, 0);
    } else {
        f_SetActorAnimation(actor, 0xC1, 0);
    }
    POS_X(actor) = 0x11940000;
    POS_Y(actor) = 0xE5440000;
    POS_Z(actor) = 0x24DF0000;
    actor->restAnimation = 0;
    actor->rotY = 0x800;
    return 1;
}
/* Main Santa lifecycle for Bring the Big Sack, including multipart initialization, first-visit state,
 * conversation dispatch, rendering, and cleanup. */
void f_UpdateSantaBringTheBigSackActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_8013FBDC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        actor->flags = 9;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x90;
        actor->renderKind = 0;
        actor->height = 0x110;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        if (actor->subtype == 0 && !santa_setup(actor, g)) {
            break;
        }
        actor->state++;
        break;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateSantaBringTheBigSackConversation(actor);
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        if (actor->subtype == 0) {
            actor->partCount = 0x10;
        }
        f_DestroyActor(actor);
        break;
    }
}

s32 f_RestoreNpcFieldScriptStep(void *arg0) {
    U8_AT(arg0, 0x47) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

extern u8 D_800BFAE2;
extern u8 D_801420B0[];
extern u8 D_801420F0[];
extern u8 D_80142180[];
extern u8 D_801420C0[];
extern u8 D_80142190[];
void f_UpdatePhamState1(Actor *actor) {
    u8 *g;
    s32 f;
    s32 n;
    s32 st = actor->subState;
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_801420B0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        actor->active = st;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                f = g[0x197];
                if (!(f & 0x40)) {
                    if (!(f & 4)) {
                        g[0x197] = f | 4;
                        f_LoadActorScript(actor, D_801420F0);
                    } else {
                        actor->dialogue = 5;
                        f_LoadActorScript(actor, D_80142180);
                    }
                    n = 2;
                } else {
                    if (!(f & 0x10)) {
                        g[0x197] = f | 0x10;
                        actor->dialogue = 6;
                    } else {
                        actor->dialogue = 7;
                    }
                    f_LoadActorScript(actor, D_801420C0);
                    n = actor->step + 1;
                }
                goto set;
            case 1:
                actor->subState = 0;
                break;
            case 2:
                if (D_800BFAE2 != 0) {
                    f_LoadActorScript(actor, D_80142190);
                } else {
                    f_LoadActorScript(actor, D_800A3E38);
                }
                n = 1;
            set:
                actor->step = n;
                actor->scriptStatus = 2;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013FCCC[];
extern u8 D_8013FC54[];
void f_UpdatePhamActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 *tbl;

    switch (actor->state) {
    case 0:
        st = (u8 *)&g_GameState;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013FC54;
        } else {
            tbl = D_8013FCCC;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), tbl) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        actor->flags = 9;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x90;
        actor->renderKind = 0;
        actor->height = 0x154;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        if (actor->subtype == 0) {
            actor->restAnimation = 2;
            POS_X(actor) = 0x09DF0000;
            POS_Y(actor) = 0xD3BC0000;
            POS_Z(actor) = 0x2EDA0000;
            actor->zone = 0x19;
            actor->rotY = 0;
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->state++;
        break;
    case 1:
        if (actor->subtype == 0) {
            f_UpdatePhamState1(actor);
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

s32 f_SpawnRewardAndWaitScriptStep(u8 *a)
{
    u8 *p;

    switch (a[0x78]) {
    case 0:
        f_SpawnKujarasFavoriteRewardActor(a, 2);
        a[0x78]++;
        goto ret0;
    case 1:
        p = g_CurrentScriptActor;
        {
            s16 y = g_TombaZ;
            s16 x = g_TombaX;
            *(s16 *)(p + 0x56) = ratan2(-(s16)(y - *(s16 *)(p + 0x36)), (s16)(x - *(s16 *)(p + 0x2E))) & 0xFFF;
        }
        if (D_800BF9BB == 0x80) {
            return 1;
        }
    ret0:
        return 0;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_80145910[];
void f_UpdateKujaraClimbInPlace(u8 *a)
{
    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 1:
        S16_AT(a, 0x32) -= 4;
        S16_AT(a, 0x36) += 4;
        S16_AT(a, 0x54) += 0x10;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 3);
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0xA;
            a[0xBF] = 1;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 0);
            f_PlaySoundEffect(0x97, 0, -0x14);
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    case 3:
        S16_AT(a, 0x32) += 0xC;
        S16_AT(a, 0x36) -= 0xC;
        S16_AT(a, 0x54) -= 0x30;
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x78;
            a[0xBF] = 0;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 2);
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[6] = 0;
        } else if (!(g_FrameCounter_u16 & 0xF)) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    }
}

void f_UpdateKujaraFirstInCutscene(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (D_800BF9BB == 0) {
            actor->subState++;
            f_StartActorSkeletalAnimation(actor, D_80145910, 0);
            actor->rotX = -0x300;
        } else {
            actor->subState = 6;
            f_StartActorSkeletalAnimation(actor, D_80145910, 4);
            actor->rotY = 0xC00;
            actor->rotX = 0x1C0;
            actor->unk4E = 0;
        }
        break;
    case 1:
        if (D_800BF9BB == 2) {
            actor->subState++;
            f_StartActorSkeletalAnimation(actor, D_80145910, 3);
            actor->rotY = 0x400;
            actor->rotX = 0x1C0;
            f_PlaySoundEffect(0x97, 0, -0x14);
        }
        break;
    case 2:
        if (D_800BF9BB == 3) {
            actor->velY = -0x800;
            actor->unk50 = 0x80;
            actor->subState++;
            actor->unk60 = actor->y;
        }
        break;
    case 3:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY > 0) {
            actor->unk50 = 0x100;
        }
        if (actor->y >= actor->unk60) {
            actor->subState++;
            actor->y = actor->unk60;
        }
        break;
    case 4:
        f_StartActorSkeletalAnimation(actor, D_80145910, 1);
        actor->rotY = 0xC00;
        actor->subState++;
        break;
    case 5:
        if (D_800BF9BB == 4) {
            if (actor->tintR != 0) {
                f_StartActorSkeletalAnimation(actor, D_80145910, 2);
                actor->subState++;
            }
        }
        if ((g_FrameCounter_u16 & 0xF) == 0) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    case 6:
        f_UpdateKujaraClimbInPlace(actor);
        break;
    }
    if (actor->unkBF == 0) {
        actor->tintR = f_AdvanceActorSkeletalAnimation(actor);
    }
}

void f_UpdateKujaraBobbing(u8 *a)
{
    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 0x1E;
        a[6]++;
        f_StartActorSkeletalAnimation(a, D_80145910, 1);
        break;
    case 1:
        *(s16 *)(a + 0x32) -= 1;
        *(s16 *)(a + 0x36) -= 4;
        *(s16 *)(a + 0x54) -= 8;
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x40) = 0xA;
            a[6]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x32) -= 2;
        *(s16 *)(a + 0x36) -= 4;
        *(s16 *)(a + 0x54) -= 0xC;
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x40) = 5;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 2);
        }
        break;
    case 3:
        *(s16 *)(a + 0x32) += 4;
        *(s16 *)(a + 0x36) += 8;
        *(s16 *)(a + 0x54) += 0x18;
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x40) = 0xF;
            a[6]++;
        }
        break;
    case 4:
        *(s16 *)(a + 0x32) += 2;
        *(s16 *)(a + 0x36) += 8;
        *(s16 *)(a + 0x54) += 0x10;
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateKujaraSecondInCutscene(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BF9BB == 0) {
            a[5]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 4);
            *(s16 *)(a + 0x56) = 0xC00;
            *(s16 *)(a + 0x54) = 0x740;
            *(s16 *)(a + 0x36) -= 0x96;
            *(s16 *)(a + 0x32) -= 0x50;
        } else {
            a[5] = 6;
            f_StartActorSkeletalAnimation(a, D_80145910, 2);
            *(s16 *)(a + 0x56) = 0xC00;
        }
        break;
    case 1:
        if (D_800BF9BB == 2) {
            f_StartActorSkeletalAnimation(a, D_80145910, 3);
            *(s16 *)(a + 0x56) = 0xC00;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x40) = 8;
            a[5]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x32) += 0xA;
        *(s32 *)(a + 0x34) += 0x64000;
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 3:
        if (D_800BF9BB == 3) {
            f_StartActorSkeletalAnimation(a, D_80145910, 1);
            *(s16 *)(a + 0x40) = 0x10;
            a[5]++;
        }
        break;
    case 4:
        {
            s16 t;
            *(s32 *)(a + 0x34) += 0x64000;
            t = --*(s16 *)(a + 0x40);
            if (t == -1) {
                a[5]++;
            }
        }
        break;
    case 5:
        if (D_800BF9BB == 4 && a[0x18] != 0) {
            f_StartActorSkeletalAnimation(a, D_80145910, 2);
            a[5]++;
        }
        break;
    case 6:
        f_UpdateKujaraBobbing(a);
        break;
    }
    if (a[0xBF] == 0) {
        a[0x18] = f_AdvanceActorSkeletalAnimation(a);
    }
}

extern u8 D_80143E78[];
void f_UpdateKujaraActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 5, *(s32 *)(g + 0x98), D_80143E78) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x9C);
        f_StartActorSkeletalAnimation(actor, D_80145910, 0);
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->unkBF = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateKujaraFirstInCutscene(actor);
            break;
        case 1:
            f_UpdateKujaraSecondInCutscene(actor);
            break;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Runs Kujara's Favorite reward mode 0: initializes reduced scale, raises and oscillates the actor from its
 * stored origin, grows it to full presentation scale, then switches to idle-hover mode 1. */
void f_UpdateKujarasFavoriteRewardEmergence(Actor *actor) {
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->behaviour = 1;
        actor->unk4E = 0;
        actor->scaleX = 0;
        actor->scaleY = 0;
        actor->scaleZ = 0;
        *(s16 *)(actor->parts[1] + 0x38) = 0x800;
        *(s16 *)(actor->parts[1] + 0x3A) = 0x800;
        *(s16 *)(actor->parts[1] + 0x3C) = 0x800;
    case 1:
        actor->y -= 0xC;
        actor->x = AS_U16(actor->unk60);
        actor->z = AS_U16(actor->unk64);
        actor->speed = (rsin(actor->unk4E) * 0x60) >> 4;
        actor->unk4E += 0x40;
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        if (actor->y < -0x2B75) {
            actor->y = -0x2B76;
            if ((AS_U16(actor->unk4E) & 0xFFF) == 0) {
                actor->subtype = 1;
                actor->subState = 0;
            }
        }
        if (AS_U16(actor->scaleX) < 0x1C00) {
            AS_U16(actor->scaleX) += 0x100;
            AS_U16(actor->scaleY) += 0x100;
            AS_U16(actor->scaleZ) += 0x100;
        }
        break;
    }
    f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(g_TombaY_u16 - AS_U16(actor->y)));
    f_UpdateActorScaledModelTransforms(actor);
}

/* Runs Kujara's Favorite reward mode 1, cycling a four-phase angle counter to hover around the stored origin
 * while rotating its linked decorative model part. */
void f_UpdateKujarasFavoriteRewardIdleHover(u8 *a) {
    s32 d;
    s32 t;
    s32 u;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0xB8) = 0x1C00;
        S16_AT(a, 0xBA) = 0x1C00;
        S16_AT(a, 0xBC) = 0x1C00;
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0xA0;
        a[5] = 1;
        a[0x5E] = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x86) = 0xAE;
    case 1:
        if (++S16_AT(a, 0x4E) >= 0x20) {
            a[5]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x4E) < -0x1F) {
            a[5]++;
        }
        break;
    case 3:
        if (++S16_AT(a, 0x4E) >= 0) {
            a[5] = 1;
        }
        break;
    }
    S16_AT(a, 0x32) = U16_AT(a, 0x62);
    d = -0x2B76 - S16_AT(a, 0x62);
    u = rcos(S16_AT(a, 0x4E)) * d;
    S16_AT(a, 0x2E) = U16_AT(a, 0x60);
    S16_AT(a, 0x36) = U16_AT(a, 0x64);
    S32_AT(a, 0x30) += u << 4;
    t = (rsin(S16_AT(a, 0x4E)) * d) >> 4;
    S32_AT(a, 0x2C) += S16_AT(a, 0x48) * t;
    S32_AT(a, 0x34) += S16_AT(a, 0x4C) * t;
    S16_AT(*(u8 **)(a + 0xC4), 0xC) = -S16_AT(a, 0x4E);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(*(u16 *)g_TombaY - U16_AT(a, 0x32))) != 0) {
        f_UpdateActorScaledModelTransforms(a);
    }
}

/* Runs Kujara's Favorite reward mode 2. It stages Tomba and the reward for the lift animation, queues the
 * item-0x2E message while removing the temporary inventory copy, moves the reward to its destination, and
 * advances KujaraLiftProgress from 1 through 3. */
void f_RunKujarasFavoriteLiftDeliverySequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *h = g_CameraState_u8Array;
    s32 x, y, z;
    s32 n;

    switch (a[5]) {
    case 0:
        if (f_StepActorYawTowardAngle(tomba, -0x400, 0x100) != 0) {
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 1, AS_S32(tomba->parts[7]), 0, a + 0x60);
        break;
    case 1:
        h[0x64] = 8;
        a[5]++;
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x62) = 0;
        S16_AT(a, 0x64) = 0;
    case 2:
        g_ScriptedButtonsHeld = 0x20;
        if (tomba->z >= 0x3189) {
            g_ScriptedButtonsHeld = 0;
            tomba->subState = 0x1E;
            tomba->step = 2;
            tomba->subStep = 0;
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 1, AS_S32(tomba->parts[7]), 0, a + 0x60);
        f_SetCameraFocusPosition(POS(tomba));
        break;
    case 3:
        if (f_StepActorYawTowardAngle(tomba, 0x800, 0x100) != 0) {
            tomba->subState = 0x21;
            tomba->step = 0;
            f_SetTombaAnimationIfChanged(tomba, 0x73, 6);
            S16_AT(a, 0x40) = 0x1E;
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 1, AS_S32(tomba->parts[7]), 0, a + 0x60);
        break;
    case 4:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        break;
    case 5:
        S16_AT(a, 0x40) = 0x20;
        S16_AT(a, 0x48) = ((0x920 - S16_AT(a, 0x2E)) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x4A) = ((-0x2BFC - S16_AT(a, 0x32)) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x4C) = ((0x31A8 - S16_AT(a, 0x36)) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x50) = -0x1800;
        S16_AT(a, 0x52) = 0x180;
        f_QueueItemMessage(0x2E, 6);
        f_RemoveItemWithoutMessage(0x2E, 1);
        D_800BF9BB = 1;
        a[5]++;
    case 6:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        S16_AT(a, 0x50) += U16_AT(a, 0x52);
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            S16_AT(a, 0x40) = 0x2D;
            D_800BF9BB = 2;
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == -1) {
            a[3] = 3;
            a[5] = 0;
            a[6] = 0;
            D_800BF9BB = 3;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    }
    f_TestAndQueueActorForRender(a);
    f_UpdateActorUnscaledModelTransforms(a);
}

/* Runs reward mode 3 after KujaraLiftProgress reaches 6: rotates and moves Tomba through the exit framing,
 * restores the ordinary animation, sets the progress sentinel to 0x80, and retires the reward actor. */
void f_RunKujarasFavoritePostLiftExitSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    switch (actor->subState) {
    case 0:
        if (D_800BF9BB == 6) {
            g_CameraState_mode = 1;
            actor->subState++;
            tomba->subState = 0x1E;
            tomba->step = 2;
            tomba->subStep = 0;
        }
        break;
    case 1:
        if (f_StepActorYawTowardAngle(tomba, 0x400, 0x100) != 0) {
            actor->subState++;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    case 2:
        g_ScriptedButtonsHeld = 0x80;
        if (tomba->z < 0x2F44) {
            g_ScriptedButtonsHeld = 0;
            tomba->subState = 0x1E;
            tomba->step = 2;
            tomba->subStep = 0;
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            actor->subState++;
        }
        f_SetCameraFocusPosition(POS(tomba));
        break;
    case 3:
        if (f_StepActorYawTowardAngle(tomba, 0x800, 0x100) != 0) {
            actor->subState++;
        }
        break;
    case 4:
        D_800BF9BB = 0x80;
        actor->state = 3;
        break;
    }
}

extern s16 g_Tomba_health;
/* f_UpdateKujarasFavoriteRewardState2_3, inlined */
static inline void f_UpdateKujarasFavoriteRewardState2_3_inl(Actor *actor) {
    if (g_Tomba_health != 0) {
        f_AddItemWithMessage(0x2E, 1);
        f_DespawnGrabbedItem(actor);
        f_UpdateEvent(0x17);
        actor->state = 3;
    }
}
/* f_InitializeKujarasFavoriteRewardActor, inlined */
static inline void f_InitializeKujarasFavoriteRewardActor_inl(Actor *actor) {
    void *temp_v0;

    temp_v0 = f_AllocateActorModelPart();
    AS_VOIDP(actor->parts[1]) = temp_v0;
    S16_AT(temp_v0, 6) = -1;
    S16_AT(actor->parts[1], 0) = 0;
    S16_AT(actor->parts[1], 2) = 0;
    S16_AT(actor->parts[1], 4) = 0;
    S16_AT(actor->parts[1], 8) = 0;
    S16_AT(actor->parts[1], 0xA) = 0x400;
    S16_AT(actor->parts[1], 0xC) = 0;
    S16_AT(actor->parts[1], 0x38) = 0x1000;
    S16_AT(actor->parts[1], 0x3A) = 0x1000;
    S16_AT(actor->parts[1], 0x3C) = 0x1000;
    f_SetActorPartModel(actor->parts[1], 0xC, 0x20);
    actor->partFrame = 2;
    actor->partCount = 2;
}
/* Lifecycle for the spawned Kujara's Favorite reward actor; collection grants item 0x2E, despawns it, and
 * updates event 0x17.\n\nEvent ownership atlas: completes 0x17 Kujara's Favorite!. */
void f_UpdateKujarasFavoriteRewardActor(Actor *actor)
{
    s32 one = 1;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x10) == 0) {
            actor->radius = 0x3C;
            actor->width = 0x78;
            actor->heightOffset = 0x6E;
            actor->height = 0x7C;
            actor->behaviour = 0;
            actor->renderKind = 0;
            actor->rotX = 0;
            actor->rotY = 0;
            actor->rotZ = 0;
            actor->state++;
            if (actor->subtype < 2) {
                actor->flags = one;
                actor->unk60 = actor->x;
                actor->unk62 = actor->y;
                actor->unk64 = actor->z;
                f_InitializeKujarasFavoriteRewardActor_inl(actor);
            }
            f_ResolveActorAreaPlanePosition(actor);
            f_ApplyAreaPlaneDirectionToActor(actor);
            actor->rotY = g_GroundYaw;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateKujarasFavoriteRewardEmergence(actor);
            break;
        case 1:
            f_UpdateKujarasFavoriteRewardIdleHover(actor);
            break;
        case 2:
            f_RunKujarasFavoriteLiftDeliverySequence(actor);
            break;
        case 3:
            f_RunKujarasFavoritePostLiftExitSequence(actor);
            break;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            f_UpdateKujarasFavoriteRewardState2_3_inl(actor);
            break;
        case 4:
        case 5:
        case 6:
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateKujarasFavoriteRewardState2_3(Actor *actor) {
    if (g_Tomba_health != 0) {
        f_AddItemWithMessage(0x2E, 1);
        f_DespawnGrabbedItem(actor);
        f_UpdateEvent(0x17);
        actor->state = 3;
    }
}

void f_InitializeKujarasFavoriteRewardActor(void *arg0) {
    void *temp_v0;

    temp_v0 = f_AllocateActorModelPart();
    VOIDP_AT(arg0, 0xC4) = temp_v0;
    S16_AT(temp_v0, 6) = -1;
    S16_AT(VOIDP_AT(arg0, 0xC4), 0) = 0;
    S16_AT(VOIDP_AT(arg0, 0xC4), 2) = 0;
    S16_AT(VOIDP_AT(arg0, 0xC4), 4) = 0;
    S16_AT(VOIDP_AT(arg0, 0xC4), 8) = 0;
    S16_AT(VOIDP_AT(arg0, 0xC4), 0xA) = 0x400;
    S16_AT(VOIDP_AT(arg0, 0xC4), 0xC) = 0;
    S16_AT(VOIDP_AT(arg0, 0xC4), 0x38) = 0x1000;
    S16_AT(VOIDP_AT(arg0, 0xC4), 0x3A) = 0x1000;
    S16_AT(VOIDP_AT(arg0, 0xC4), 0x3C) = 0x1000;
    f_SetActorPartModel(VOIDP_AT(arg0, 0xC4), 0xC, 0x20);
    S8_AT(arg0, 8) = 2;
    S8_AT(arg0, 9) = 2;
}

static inline void Follow801384EC(Actor *actor)
{
    u8 *p = actor->linked;

    actor->x = (S32_AT(PTR_AT(p, 0xD8), 0x2C) + S32_AT(PTR_AT(p, 0xE4), 0x2C)) / 2;
    actor->y = (S32_AT(PTR_AT(p, 0xD8), 0x30) + S32_AT(PTR_AT(p, 0xE4), 0x30)) / 2;
    if (U16_AT(p, 0xB8) == 0x1000) {
        actor->y -= 0x82;
    } else {
        actor->y -= 0x64;
    }
    actor->z = (S32_AT(PTR_AT(p, 0xD8), 0x34) + S32_AT(PTR_AT(p, 0xE4), 0x34)) / 2;
}
static inline void Move801384EC(Actor *actor)
{
    f_AdvanceActorAlongVelocity(actor, 0);
    POS_Y(actor) += actor->unk60 << 8;
    actor->unk60 += actor->unk62;
    f_ResolveActorAreaPlanePosition(actor);
}
/* Updates a Big Ice Pig ice projectile. It grows while attached to the Pig's model, follows the model
 * attachment until release, then applies launch velocity, gravity, area-plane resolution, terrain collision,
 * and a 50-tick lifetime. */
void f_UpdateBigIcePigIceProjectileMotion(u8 *a)
{
    switch (a[5]) {
    case 0:
        {
            u16 x = U16_AT(a, 0xB8);
            s32 v;
            if (S16_AT(a, 0x60) == 0x1800) {
                v = x + 0x140;
            } else {
                v = x + 0x180;
            }
            U16_AT(a, 0xB8) = v;
            if (U16_AT(a, 0xB8) >= S16_AT(a, 0x60)) {
                U16_AT(a, 0xB8) = U16_AT(a, 0x60);
                a[5]++;
            }
        }
        if (U16_AT(a, 0xB8) == 0) {
            U16_AT(a, 0xB8) = 1;
        }
        S16_AT(a, 0xBA) = S16_AT(a, 0xBC) = U16_AT(a, 0xB8);
        S16_AT(a, 0x80) = (U16_AT(a, 0xB8) * 100) / 4096;
        S16_AT(a, 0x82) = S16_AT(a, 0x80) * 2;
        S16_AT(a, 0x84) = (U16_AT(a, 0xB8) * 100) / 4096;
        S16_AT(a, 0x86) = S16_AT(a, 0x84) * 2;
        Follow801384EC(a);
        break;
    case 1:
        Follow801384EC(a);
        break;
    case 2:
        if (PTR_AT(a, 0x10) != 0) {
            PTR_AT(a, 0x10) = 0;
            Move801384EC(a);
        }
        S16_AT(a, 0x40) = 0x32;
        a[5]++;
        break;
    case 3:
        Move801384EC(a);
        if (--S16_AT(a, 0x40) == 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, S16_AT(a, 0x80), 0) != 0) {
            a[4] = 2;
        }
        break;
    }
}

/* Lifecycle dispatcher for the Big Ice Pig's linked ice projectile: model initialization, attached/ballistic
 * motion, visibility and transforms, owner unlinking, break effects, and destruction. */
void f_UpdateBigIcePigIceProjectileActor(Actor *actor)
{
    u8 *p;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_80141AB7) != 0) {
            break;
        }
        actor->flags = 1;
        actor->hitAngle = 0;
        if (*(u16 *)(AS_PTR(actor->linked) + 0xB8) == 0x1200) {
            actor->unk60 = 0x1800;
        } else {
            actor->unk60 = 0x1400;
        }
        actor->scaleZ = 0x200;
        actor->scaleY = 0x200;
        actor->scaleX = 0x200;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x64;
        actor->height = 0xC8;
        actor->state++;
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(actor);
        if (actor->hitAngle != 0) {
            actor->state = 2;
            break;
        }
        if (g_ScriptedInteractionMode_u8 == 0) {
            f_UpdateBigIcePigIceProjectileMotion(actor);
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        p = actor->linked;
        if (p != NULL) {
            p[0xBF] = 0;
            AS_PTR(actor->linked) = NULL;
        }
        if (f_TestKujaraRanchActorVisibleForApproxLocation(actor)) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        f_SpawnTransientEffectAtFixedPosition(0x504, POS(actor), -0x32);
        f_SpawnTransientEffectAtFixedPosition(0x503, POS(actor), -0x32);
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern void f_UpdateBigIcePigIceProjectileActor();
static inline void Attach80138998(u8 *a)
{
    u8 *p = PTR_AT(a, 0x10);

    S16_AT(a, 0x2E) = (S32_AT(PTR_AT(p, 0xD8), 0x2C) + S32_AT(PTR_AT(p, 0xE4), 0x2C)) / 2;
    S16_AT(a, 0x32) = (S32_AT(PTR_AT(p, 0xD8), 0x30) + S32_AT(PTR_AT(p, 0xE4), 0x30)) / 2;
    if (U16_AT(p, 0xB8) == 0x1000) {
        S16_AT(a, 0x32) -= 0x82;
    } else {
        S16_AT(a, 0x32) -= 0x64;
    }
    S16_AT(a, 0x36) = (S32_AT(PTR_AT(p, 0xD8), 0x34) + S32_AT(PTR_AT(p, 0xE4), 0x34)) / 2;
}
/* Allocates and links an ice projectile to the Big Ice Pig, selects actor class 0x31, and initializes its
 * position from the midpoint of the owner's model attachment parts. */
u8 *f_SpawnBigIcePigIceProjectile(Actor *actor, u8 kind)
{
    u8 *a = (u8 *)f_AllocateActorRecordByType(1, 2, 0);

    if (a == 0) {
        return 0;
    }
    *(void (**)())(a + 0x1C) = f_UpdateBigIcePigIceProjectileActor;
    PTR_AT(a, 0x10) = actor;
    a[2] = 0x31;
    a[3] = kind;
    a[0x2A] = actor->zone;
    Attach80138998(a);
    return a;
}

extern s16 D_801421B8[];
/* Advances the Snow Firefly Nest's oscillating blink/frame index and selects the next table-driven hold
 * duration. */
void f_UpdateSnowFireflyNestBlink(u8 *a)
{
    s16 e;

    switch (a[7]) {
    case 0:
        if (S16_AT(a, 0xE) == 0) {
            if (++S16_AT(a, 0x40) >= 6) {
                a[7]++;
            }
        set:
            e = D_801421B8[S16_AT(a, 0x40)];
            S16_AT(a, 0x5C) = ((S16_AT(a, 0x40) + 0xD8) << 6) | 0x3F;
            S16_AT(a, 0xE) = e;
            return;
        }
        S16_AT(a, 0xE)--;
        break;
    case 1:
        if (S16_AT(a, 0xE) == 0) {
            if (--S16_AT(a, 0x40) <= 0) {
                a[7]--;
            }
            goto set;
        }
        S16_AT(a, 0xE)--;
        break;
    }
}

/* Runs the nest's sinusoidal closing motion and returns it to the normal active lifecycle after two phases. */
void f_UpdateSnowFireflyNestClosingMotion(Actor *actor) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_v1;

    temp_v1 = actor->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = (actor->unk4E - 0x100) & 0xFFF;
        actor->unk4E = temp_v0;
        if (temp_v0 == 0) {
            actor->step = (u8) (actor->step + 1);
        }
        actor->y = (s16) (actor->unk66 + ((s32) (rsin((s16) actor->unk4E) * 0x60) >> 0xC));
        return;
    case 1:
        temp_v0_2 = (actor->unk4E - 0x100) & 0xFFF;
        actor->unk4E = temp_v0_2;
        if (temp_v0_2 == 0) {
            actor->step = (u8) (actor->step + 1);
        }
        actor->y = (s16) (actor->unk66 + ((s32) (rsin((s16) actor->unk4E) << 6) >> 0xC));
        return;
    case 2:
        actor->flags = 1;
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0U;
        return;
    }
}

/* f_QueueRenderUnlessNearSummit, inlined */
static inline void f_QueueRenderUnlessNearSummit_inl(Actor *actor) {
    if ((*((s16 *)g_TombaZ_s8Array) >= 0x300C) && (*((s16 *)g_CameraYaw) < 0x400)) {
        f_MarkAndQueueActorForRenderByClass(actor);
        return;
    }
    f_TestAndQueueActorForRender(actor);
}
/* f_UpdateSnowFireflyNestState1, inlined */
static inline void f_UpdateSnowFireflyNestState1_inl(Actor *actor) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {
    case 0:
        if (actor->hitAngle != 0) {
            actor->subState = 1U;
            actor->timer2 = 2U;
            return;
        }
        return;
    case 1:
        temp_v0 = (actor->unk4E + 0x200) & 0xFFF;
        actor->unk4E = temp_v0;
        if (temp_v0 == 0) {
            temp_v0_2 = actor->timer2 - 1;
            actor->timer2 = temp_v0_2;
            if ((temp_v0_2 << 0x10) == 0) {
                actor->subState = 0U;
            }
        }
        actor->y = (s16) (actor->unk66 + ((s32) (rsin((s16) actor->unk4E) << 5) >> 0xC));
        break;
    }
}
/* f_UpdateSnowFireflyNestState2_1, inlined */
static inline void f_UpdateSnowFireflyNestState2_1_inl(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_StartEvent(0x6C);
    case 1:
        actor->unk4E = (actor->unk4E + 0x100) & 0xFFF;
        if (actor->unk4E == 0) {
            actor->step++;
        }
        actor->y = actor->unk66 + ((rsin(actor->unk4E) << 6) >> 12);
        break;
    }
}
/* Main Snow Firefly Nest lifecycle: initializes the nest and five child parts, starts event 0x6C, animates
 * opening/closing, and respawns missing fireflies after completion.\n\nEvent ownership atlas: starts 0x6C
 * Snow Firefly Nest. */
void f_UpdateSnowFireflyNestActor(Actor *actor)
{
    s32 i = 1;


    switch (actor->state) {
    case 0:

        if (g_GameState.pad1[0x19B] & 0x80) {
            for (i = 0; i < 5; i++) {
                if (!((g_GameState.pad1[0x19B] >> i) & 1)) {
                    f_SpawnSnowFireflyActor(POS(actor), 1, i);
                }
            }
            actor->state = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x24) != 0) {
            break;
        }
        actor->radius = 100;
        actor->width = 100;
        actor->heightOffset = 0x6E;
        actor->flags = i;
        actor->height = 0xDC;
        actor->state++;
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveActorTerrainSurfaceOrientation(actor);
        actor->rotY = g_GroundYaw;
        S16_AT(actor->parts[0], 0xC) = 0x300;
        f_SpawnFireflyNestThread(actor, 0);
        f_SpawnFireflyNestThread(actor, 1);
        f_SpawnNestFirefly(actor, 0);
        f_SpawnNestFirefly(actor, 1);
        f_SpawnNestFirefly(actor, 2);
        f_SpawnNestFirefly(actor, 3);
        f_SpawnNestFirefly(actor, 4);
        actor->spriteClut = 0x363F;
        actor->timer = 0;
        actor->unk0E = 0;
        actor->renderMode |= 8;
        actor->unk64 = actor->x;
        actor->unk66 = actor->y;
        actor->unk68 = actor->z;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->unk4E = 0;
        break;
    case 1:
        f_QueueRenderUnlessNearSummit_inl(actor);
        f_UpdateSnowFireflyNestState1_inl(actor);
        if (actor->active != 0) {
            f_UpdateSnowFireflyNestBlink(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        switch (actor->subState) {
        case 0:
            break;
        case 1:
            f_UpdateSnowFireflyNestState2_1_inl(actor);
            break;
        case 2:
            f_UpdateSnowFireflyNestClosingMotion(actor);
            break;
        case 3:
            f_SpawnTransientEffectAtFixedPosition(0x50C, POS(actor), -0x32);
            actor->state = 3;
            f_StartEvent(0x6C);
            break;
        case 4:
        case 5:
        case 6:
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateSnowFireflyNestBlink(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSnowFireflyNestState2_1(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        f_StartEvent(0x6C);
    case 1:
        *(s16 *)(a + 0x4E) = (*(s16 *)(a + 0x4E) + 0x100) & 0xFFF;
        if (*(s16 *)(a + 0x4E) == 0) {
            a[6]++;
        }
        *(s16 *)(a + 0x32) = *(s16 *)(a + 0x66) + ((rsin(*(s16 *)(a + 0x4E)) << 6) >> 12);
        break;
    }
}

void f_UpdateSnowFireflyNestState1(void *arg0) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (U8_AT(arg0, 0x2B) != 0) {
            U8_AT(arg0, 5) = 1U;
            U16_AT(arg0, 0x42) = 2U;
            return;
        }
        return;
    case 1:
        temp_v0 = (U16_AT(arg0, 0x4E) + 0x200) & 0xFFF;
        U16_AT(arg0, 0x4E) = temp_v0;
        if (temp_v0 == 0) {
            temp_v0_2 = U16_AT(arg0, 0x42) - 1;
            U16_AT(arg0, 0x42) = temp_v0_2;
            if ((temp_v0_2 << 0x10) == 0) {
                U8_AT(arg0, 5) = 0U;
            }
        }
        S16_AT(arg0, 0x32) = (s16) (U16_AT(arg0, 0x66) + ((s32) (rsin((s16) U16_AT(arg0, 0x4E)) << 5) >> 0xC));
        break;
    }
}

void f_BurstSnowFireflyNest(void *arg0) {
    f_SpawnTransientEffectAtFixedPosition(0x50C, arg0 + 0x2C, -0x32);
    S8_AT(arg0, 4) = 3;
    f_StartEvent(0x6C);
}

void f_UpdateSummitIceRevealActor();
/* Lifecycle for the unpurified summit ice object; breaking it sets KujaraSummitProgress bit 0x02, emits ice
 * effects, and spawns the revealed actor. */
void f_UpdateKujaraSummitBreakableIceActor(Actor *actor)
{
    u8 *st;
    Actor *e;
    u8 *g;

    switch (actor->state) {
    case 0:
        st = (u8 *)&g_GameState;
        if ((*(u16 *)(st + 0x5E6) >> st[0]) & 1) {
            actor->state = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_80141AB7) != 0) {
            break;
        }
        actor->radius = 0x6E;
        actor->width = 0xDC;
        actor->heightOffset = 0x50;
        actor->flags = 1;
        actor->height = 0x80;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->state++;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        if (actor->step != 0) {
            break;
        }
        g = (u8 *)&g_GameState;
        g[0x144] |= 2;
        actor->state = 3;
        f_SpawnTransientEffectAtFixedPosition(0x504, POS(actor), -0x32);
        f_SpawnTransientEffectAtFixedPosition(0x503, POS(actor), -0x32);
        e = (u8 *)f_AllocateActor(0, 0, 4, 0x37);
        if (e != NULL) {
            e->callback = f_UpdateSummitIceRevealActor;
            e->x = actor->x;
            e->y = actor->y;
            e->z = actor->z;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSummitIceRevealActor();
/* Stackless callback that sets summit progress bit 0x02, retires the ice, emits break effects, and spawns the
 * revealed summit actor. */
void f_ShatterKujaraSummitIceAndSpawnRevealActor(u8 *a)
{
    Actor *p;
    u8 *g;

    if (a[6] == 0) {
        g = (u8 *)&g_GameState;
        g[0x144] |= 2;
        a[4] = 3;
        f_SpawnTransientEffectAtFixedPosition(0x504, a + 0x2C, -0x32);
        f_SpawnTransientEffectAtFixedPosition(0x503, a + 0x2C, -0x32);
        p = f_AllocateActor(0, 0, 4, 0x37);
        if (p != NULL) {
            p->callback = f_UpdateSummitIceRevealActor;
            p->x = *(s16 *)(a + 0x2E);
            p->y = *(s16 *)(a + 0x32);
            p->z = *(s16 *)(a + 0x36);
        }
    }
}

extern u8 D_801421FC[];
extern u8 D_801421C8[];
extern u8 D_801421D8[];
void f_UpdateRanchHandState1(Actor *actor) {
    u8 *g;
    u8 *h;
    s32 v;
    s32 st = actor->subState;
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            return;
        }
        g = (u8 *)&g_GameState;
        if (g[0x14B] == 5) {
            if (g[0x253] != 0) {
                g[0x14B] = 6;
            } else {
                f_LoadActorScript(actor, D_801421FC);
                actor->scriptStatus = 2;
                actor->step = 1;
                actor->subState++;
            }
        } else if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_801421C8);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        actor->active = st;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                h = (u8 *)&g_GameState;
                if (h[0x14B] < 4) {
                    actor->dialogue = 8;
                } else if (h[0x5D] != 0xFF) {
                    actor->dialogue = 0xA;
                } else if ((*(u16 *)(h + 0x5E6) >> h[0]) & 1) {
                    actor->dialogue = 0xC;
                } else {
                    actor->dialogue = 0xB;
                }
                f_LoadActorScript(actor, D_801421D8);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013FE34[];
extern u8 D_8013FDBC[];
void f_UpdateRanchHandActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 *tbl;

    switch (actor->state) {
    case 0:
        st = (u8 *)&g_GameState;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013FDBC;
        } else {
            tbl = D_8013FE34;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x7C), tbl) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80144404, D_800A3D18);
        actor->flags = 9;
        actor->radius = 0x55;
        actor->width = 0xAA;
        actor->heightOffset = 0x90;
        actor->renderKind = 0;
        actor->height = 0x130;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        if (actor->subtype == 0) {
            POS_X(actor) = 0x09AE0000;
            POS_Y(actor) = 0xD3BF0000;
            POS_Z(actor) = 0x33E20000;
            actor->restAnimation = 0;
            actor->zone = 0x19;
            actor->rotY = 0;
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->state++;
        break;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateRanchHandState1(actor);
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

void f_UpdatePlacementRewardModelActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2D) == 0) {
            actor->x = 0x1000;
            actor->y = -0x2454;
            actor->z = 0x26CD;
            actor->radius = 0x3E;
            actor->width = 0x77;
            actor->heightOffset = 0x64;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->flags = 1;
            actor->height = 0xC8;
            actor->state = (u8) (actor->state + 1);
            f_PlaceActorOnTerrainSurface(actor, 0, 1, 0);
            S16_AT(actor->parts[0], 0xA) = (s16) -(s16) actor->rotY;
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

extern u8 g_PigBallMinifiedPig;
/* A ball of pig that bounces about waiting to be caught: after 90 frames off the screen it is lost. */
void f_UpdateRanchPigDroppedPickup(u8 *a)
{
    s32 r;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        S32_AT(a, 0x3C) = g_FileTableEntry10_s32;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        S16_AT(a, 0x5C) = 0;
        a[0x5E] = 0;
        a[3] = 3;
        f_StartActorTimedFrameSequence(a, D_80144360, 3);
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
    case 1:
        if (S16_AT(a, 0x66) != 0) {
            f_AdvanceActorTimedFrameSequence(a);
            if (S16_AT(a, 0xE) == 7) {
                U16_AT(a, 0x64) ^= 1;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        /* a[5]: 0 rest, 1 wait for its animation, 2 in the air */
        switch (a[5]) {
        case 0:
            if (--S16_AT(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 1:
            if (S16_AT(a, 0x64) != 0) {
                a[5] = 2;
                S16_AT(a, 0x4A) = -0x1400;
                a[6] = 0;
                S16_AT(a, 0x50) = 0x100;
                S16_AT(a, 0x66) = U16_AT(a, 0xE) - 1;
            }
            break;
        case 2: /* a jump */
            U16_AT(a, 0x32) += (s32)(U16_AT(a, 0x4A) << 16) >> 24;
            U16_AT(a, 0x4A) += U16_AT(a, 0x50);
            if (S16_AT(a, 0x66) != 0) {
                U16_AT(a, 0x66)--;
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
                /* r = the ground; it is lost on ground of kind 7 */
                if (r != 0) {
                    if (r == 2 && ((g_GroundFlags_u16 >> 8) & 0xF) == 7) {
                        g_PigBallMinifiedPig = 0;
                        a[4] = 3;
                    } else {
                        a[5] = 0;
                        S16_AT(a, 0x40) = (rand() & 0x3F) + 0x1E;
                        S16_AT(a, 0x66) = 1;
                    }
                }
                if (S16_AT(a, 0x4A) > 0x2000) {
                    S16_AT(a, 0x4A) = 0x2000;
                }
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        /* off the screen for too long: lost */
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
    case 2:
        /* caught */
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            g = (u8 *)&g_GameState;
            g[0x164] = 0;
            g[0xC6] |= 8;
            f_AddItemWithMessage(0x42, 1);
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

void f_UpdateRanchPigDroppedPickup();
/* Spawns the temporary Pig Ball pickup at the source actor when Ball to the Pigs bit 0x02 is clear and no Pig
 * Ball actor is already active. Returns nonzero after a successful spawn. */
s32 f_SpawnPigBallPickup(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    Actor *e;

    if (g[0xC6] & 0x8) {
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
    e->callback = f_UpdateRanchPigDroppedPickup;
    e->x = actor->x;
    e->y = actor->y;
    e->z = actor->z;
    e->zone = actor->zone;
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, POS(e), -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

extern u8 D_8013FEAC[];
extern u8 D_80146098[];
extern u8 D_800A3D70[];
void f_AdvanceActorResponseScript2(Actor *a);
void f_UpdateBrownDwarfActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 c;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xA, *(s32 *)(g + 0xA4), D_8013FEAC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0xA8);
        f_InitializeActorScript(actor, D_80146098, D_800A3D70);
        st = (u8 *)&g_GameState;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        c = st[0xC9];
        if (c == 0xFF) {
            actor->behaviour = 5;
            f_SetActorAnimation(actor, 0, 0);
            actor->rotY = 0xC00;
        } else if (c & 0x80) {
            if (st[0x2D9] != 0) {
                actor->behaviour = 4;
                f_SetActorAnimation(actor, 0, 0);
            } else if (st[0x2D8] != 0) {
                if (c & 0x40) {
                    actor->behaviour = 3;
                    f_SetActorAnimation(actor, 0, 0);
                } else {
                    actor->behaviour = 2;
                    f_SetActorAnimation(actor, 1, 0);
                }
            } else {
                actor->behaviour = 1;
                f_SetActorAnimation(actor, 1, 0);
            }
        } else {
            actor->behaviour = 0;
            f_SetActorAnimation(actor, 1, 0);
            actor->rotY = 0x800;
        }
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x78;
        actor->width = 0xF0;
        actor->heightOffset = 0x7A;
        actor->height = 0xF4;
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateBrownDwarfState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript2(actor);
            break;
        case 2:
            f_UpdateBrownDwarfState1_2(actor);
            break;
        }
        actor->hitAngle = 0;
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BFA51;
extern u8 *D_80142454_u8PtrArray[];
void f_UpdateBrownDwarfState1_0(Actor *actor) {
    s32 n;
    if (actor->hitAngle == 3) {
        f_BeginScriptedInteractionAudio(1, 1);
        if (actor->behaviour & 1) {
            f_LoadActorScript(actor, D_800A3D70);
            actor->subState = 1;
        } else {
            f_LoadActorScript(actor, D_80142454_u8PtrArray[actor->behaviour]);
            actor->subState = 2;
            D_800BFA51 = 1;
        }
        actor->scriptStatus = 1;
    } else {
        n = D_800BFA51;
        if (n == 2) {
            f_LoadActorScript(actor, D_80142454_u8PtrArray[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->subState = n;
        }
    }
}

extern void *D_80142454[];
void f_AdvanceActorResponseScript2(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_80142454[actor->behaviour]);
        actor->subState = 2;
        actor->step = 0;
        actor->scriptStatus = 1;
    }
}

void f_UpdateBrownDwarfState1_2(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            g_GameState_u8Array_2[0xC9] |= 0x80;
        case 2:
        case 4:
            actor->behaviour++;
            break;
        }
        actor->subState = 0;
    } else if (actor->behaviour == 4 && actor->step == 1) {
        actor->rotY = ratan2(actor->z - g_TombaZ,
                                    g_TombaX - actor->x) & 0xFFF;
    }
}

s32 f_AdvanceScriptStageScriptStep(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

s32 f_CheckRanchHandQuestAScriptStep(u8 *a) {
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2D8] != 0) {
        a[0x5E] = 2;
        g[0x1E1] = 2;
        return 3;
    }
    return 2;
}

s32 f_CheckRanchHandQuestBScriptStep(u8 *a) {
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2D9] != 0) {
        a[0x5E] = 4;
        g[0x1E1] = 2;
        return 3;
    }
    return 2;
}

extern u8 D_8013FEFC[];
extern u8 D_801461BC[];
void f_AdvanceActorResponseScript(Actor *a);
void f_UpdateGreenDwarfActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 c;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 8, *(s32 *)(g + 0xAC), D_8013FEFC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0xB0);
        f_InitializeActorScript(actor, D_801461BC, D_800A3D70);
        st = (u8 *)&g_GameState;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        c = st[0xC9];
        if (c == 0xFF) {
            actor->behaviour = 5;
            f_SetActorAnimation(actor, 0, 0);
            actor->rotY = 0x400;
            f_SpawnDwarfHeldItem(actor, 2);
        } else if (c & 0x80) {
            if (st[0x2D9] != 0) {
                actor->behaviour = 4;
                f_SetActorAnimation(actor, 0, 0);
            } else if (st[0x2D8] != 0) {
                if (c & 0x40) {
                    actor->behaviour = 3;
                    f_SetActorAnimation(actor, 0, 0);
                } else {
                    actor->behaviour = 2;
                    f_SetActorAnimation(actor, 1, 0);
                }
            } else {
                actor->behaviour = 1;
                f_SetActorAnimation(actor, 1, 0);
            }
        } else {
            actor->behaviour = 0;
            f_SetActorAnimation(actor, 1, 0);
            actor->rotY = 0x800;
        }
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x78;
        actor->width = 0xF0;
        actor->heightOffset = 0x7A;
        actor->height = 0xC2;
        actor->hitAngle = 0;
        actor->state++;
        D_800BFA51 = 0;
        AS_S32(actor->unk14) = 0;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateGreenDwarfState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript(actor);
            break;
        case 2:
            f_UpdateGreenDwarfState1_2(actor);
            break;
        }
        actor->hitAngle = 0;
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80142478[];
void f_UpdateGreenDwarfState1_0(u8 *a) {
    u8 *g;
    if (a[0x2B] == 3) {
        f_BeginScriptedInteractionAudio(1, 1);
        if (a[0x5E] & 1) {
            f_LoadActorScript(a, D_800A3D70);
        } else {
            f_LoadActorScript(a, D_80142478);
            D_800BFA51 = 2;
        }
        a[0x70] = 1;
        a[5] = 1;
        return;
    }
    g = (u8 *)&g_GameState;
    if (g[0x1E1] == 1) {
        f_LoadActorScript(a, D_80142478);
        a[0x70] = 1;
        a[5] = 1;
        g[0x1E1] = 2;
        return;
    }
    if (a[0x5E] < 3) {
        switch (a[6]) {
        case 0:
            if (--S16_AT(a, 0x40) < 0) {
                if (rand() & 1) {
                    S16_AT(a, 0x50) = 0x40;
                } else {
                    S16_AT(a, 0x50) = -0x40;
                }
                S16_AT(a, 0x40) = (rand() & 0xF) + 6;
                a[6]++;
            }
            break;
        case 1:
            U16_AT(a, 0x56) = (U16_AT(a, 0x56) + U16_AT(a, 0x50)) & 0xFFF;
            if (--S16_AT(a, 0x40) < 0) {
                a[6] = 0;
                S16_AT(a, 0x40) = (rand() & 0x3F) + 0x1E;
            }
            break;
        }
    }
}

void f_UpdateGreenDwarfState1_2(Actor *actor) {
    u8 *b;

    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 2:
            {
                u8 *g = (u8 *)&g_GameState;
                g[0xC9] |= 0x40;
            }
        case 0:
        case 4:
            actor->behaviour++;
        default:
            actor->subState = 0;
            break;
        }
        actor->step = 0;
    } else if (actor->behaviour == 4) {
        b = (u8 *)AS_S32(actor->unk14);
        switch (actor->step) {
        case 1:
            if ((AS_S32(actor->unk14) = (s32)f_SpawnDwarfHeldItem(actor, 0)) == 0) {
                return;
            }
            f_QueueItemMessage(0x95, 4);
            f_RemoveItemWithoutMessage(0x95, 1);
            break;
        case 3:
            b[6] = 1;
            break;
        case 5:
            b[5] = 1;
            b[6] = 0;
            break;
        default:
            return;
        }
        actor->step++;
    }
}

extern void *D_801426C0[];
void f_AdvanceActorResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_801426C0[actor->behaviour]);
        actor->subState = 2;
        actor->step = 0;
        actor->scriptStatus = 1;
    }
}

s32 f_AdvanceScriptStageScriptStep_8013A858(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

s32 f_CheckDwarfQuestAScriptStep(u8 *a) {
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2D8] != 0) {
        a[0x5E] = 2;
        g[0xC9] |= 0x80;
        return 3;
    }
    return 2;
}

extern u8 D_800BFB49;
s32 f_CheckDwarfQuestBScriptStep(u8 *a)
{
    if (D_800BFB49 != 0) {
        a[0x5E] = 4;
        return 3;
    }
    return 2;
}

s32 f_IsAnimationDoneScriptStep(void *arg0) {
    return U8_AT(arg0, 0x79) == 1;
}

/* Lifecycle for the second reflector/peg stage pickup; collection grants item 0x9D and advances the shared
 * peg-progress low byte. */
void f_UpdateKujaraReflectorRewardPickup(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x36) != 0) {
            break;
        }
        actor->renderKind = 0xF;
        actor->radius = 0x32;
        actor->width = 0x64;
        actor->heightOffset = 0x78;
        actor->height = 0x78;
        actor->zone = 4;
        actor->flags = 1;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0xA00;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->state++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        f_ResolveActorAreaPlanePosition(actor);
        if (actor->subState == 0) {
            actor->y += 0xA;
            if (f_ProbeActorTerrainAlongFacing(actor, 0, 0x32)) {
                actor->subState++;
            }
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            f_AddItemWithMessage(0x9D, 1);
            f_DespawnGrabbedItem(actor);
            g = (u8 *)&g_GameState;
            g[0x158]++;
            actor->state = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Allocates the reflector reward pickup when a Kujara reflector peg breaks, assigns its reviewed pickup
 * lifecycle, copies the peg position with a small vertical offset, and reports allocation success. */
s32 f_SpawnKujaraReflectorRewardPickup(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 1, 2, 207);

    if (p == NULL) {
        return 0;
    }
    p->callback = f_UpdateKujaraReflectorRewardPickup;
    p->x = actor->x;
    p->y = (actor->y + -50);
    p->z = actor->z;
    return 1;
}

void f_UpdateAreaEffect00(Actor *actor) {
    u8 *p = (u8 *)&actor->unk50;
    s32 r;
    s32 r_f;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subState = 0;
        S16_AT(p, 4) = 0;
        actor->unk50 = 0;
        S16_AT(p, 2) = 0x155;
        S16_AT(p, 8) = 0x1000;
        S16_AT(p, 6) = 0;
        S32_AT(p, 0xC) = 0x505050;
        S16_AT(p, 0x10) = 0;
        S16_AT(p, 0x14) = 0x800;
    case 1:
        actor->active = 1;
        if (g_Tomba_zone < 0x2C && !(g_PurifiedAreas & 0x10)) {
            if (actor->subState == 0) {
                if (S16_AT(p, 2) > 0x155) {
                    U16_AT(p, 2) -= 3;
                }
                if (S16_AT(p, 4) < -8 && (U16_AT(p, 0) & 3) == 0) {
                    U16_AT(p, 4)++;
                }
                r = S16_AT(p, 4);
            } else {
                if (S16_AT(p, 2) < 0x400) {
                    U16_AT(p, 2) += 3;
                }
                if (S16_AT(p, 4) >= -0x27 && (U16_AT(p, 0) & 3) == 0) {
                    U16_AT(p, 4)--;
                }
                r = S16_AT(p, 4);
            }
            actor->xFrac -= 8;
            actor->yFrac += r;
            actor->x += 8;
            if (--S16_AT(p, 0) < 0) {
                if (rand() > 0x6000) {
                    actor->subState = 0;
                } else {
                    actor->subState = 1;
                    f_PlaySoundEffect(0x81, (s8)((rand() & 0xF) - 7), -0x3C);
                }
                r_f = (rand() >> 10) & 0xF;
                if (r_f < 4) {
                    S16_AT(p, 0) = 0x96;
                } else if (r_f < 10) {
                    S16_AT(p, 0) = 0x12C;
                } else {
                    S16_AT(p, 0) = 0x1C2;
                }
            }
        }
        S16_AT(p, 0x10) += 0x33;
        S16_AT(p, 0x12) = ((rsin(S16_AT(p, 0x10)) >> 1) + 0x1000) >> 1;
        S16_AT(p, 0x14) += 0x33;
        S16_AT(p, 0x16) = ((rsin(S16_AT(p, 0x14)) >> 1) + 0x1000) >> 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 vx, vy, vz, pad; } T2SVec;
typedef struct { u32 tag; u32 code; u16 x, y; u32 wh; } T2Tile;
extern T2SVec g_ScratchVectorA_T2SVec;
extern s32 D_1F800014[];
extern u8 D_1F800135;
extern u8 D_800D3E68[];
extern u8 g_ButtonsPressedThisFrame_u8Array[];
/* Draw the falling snow: points at random places (always the same sequence) in a cube of 0x800 that moves
 * with the camera, so that they seem to be still in the world. */
void f_DrawFallingSnow(u8 *a)
{
    s16 v[4];
    u8 *q = a + 0x50;
    u8 *c;
    T2Tile *p = g_UiPrimitiveCursor;
    s32 seed = 0x12D687;
    s32 dx, dy, dz;
    s32 *sz;
    s32 *m;
    s32 i;
    s32 *fl;
    u32 lim;

    sz = &D_1F800080_s32;
    fl = sz;
    /* only if there is room */
    if (D_1F800135 == 0) {
        lim = (u32)D_800D3E68;
    } else {
        lim = (u32)g_ButtonsPressedThisFrame_u8Array;
    }
    lim &= 0xFFFFFF;
    if (!((u32)g_UiPrimitiveCursor < lim - 0x8000)) {
        return;
    }
    c = g_Camera;
    dx = *(s16 *)(c + 0x34);
    dy = *(s16 *)(c + 0x36);
    dz = *(s16 *)(c + 0x38);
    dx <<= 11;
    dy <<= 11;
    dz <<= 11;
    dx >>= 12;
    /* the corner of the cube, in front of the camera */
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
    SetRotMatrix(c + 0x28);
    ApplyRotMatrix(v, D_1F800014);
    m = D_1F800014;
    m -= 5;
    m[5] += *(s32 *)(c + 0x3C);
    m[6] += *(s32 *)(c + 0x40);
    m[7] += *(s32 *)(c + 0x44);
    /* the first point */
    SetTransMatrix(m);
    {
        T2SVec *sv0 = &g_ScratchVectorA_T2SVec;

        g_ScratchVectorA_T2SVec.vx = ((seed >> 16) + dx) & 0x7FF;
        seed = seed * 0x7D2B89DD + 1;
        sv0->vy = ((seed >> 16) + dy) & 0x7FF;
        seed = seed * 0x7D2B89DD + 1;
        sv0->vz = ((seed >> 16) + dz) & 0x7FF;
        seed = seed * 0x7D2B89DD + 1;
        /* as many as the wind has brought */
        for (i = *(s16 *)(q + 2); i >= 0; i--) {
            s32 x, y, z, zz;
            gte_ldv0(&g_ScratchVectorA_T2SVec);
            seed = seed * 0x7D2B89DD + 1;
            __asm__ volatile(".word 0x4A180001;" "nop");
            {
                T2SVec *sv = &g_ScratchVectorA_T2SVec;

                x = ((seed >> 16) + dx) & 0x7FF;
                seed = seed * 0x7D2B89DD + 1;
                y = ((seed >> 16) + dy) & 0x7FF;
                seed = seed * 0x7D2B89DD + 1;
                z = ((seed >> 16) + dz) & 0x7FF;
                zz = v[2] + z;
                /* none under the roof there */
                if (zz > 10000) {
                    if (!(v[1] + y < -0x2327)) {
                        continue;
                    }
                    if (!(zz < 0x2CED)) {
                        continue;
                    }
                }
                g_ScratchVectorA_T2SVec.vx = x;
                sv->vy = y;
                sv->vz = z;
            }
            T2_stflg_cad7(fl);
            if (*fl >= 0) {
                gte_stsxy(&p->x);
                gte_stsz(sz);
                if (p->x < 320) {
                    /* two pixels when near, one when far */
                    if (*sz < 0x600) {
                        p->wh = 0x20002;
                    } else {
                        p->wh = 0x10001;
                    }
                    p->code = 0x60FFFFFF;
                    do {
                        p->tag = g_RenderOrderingTables[0x100] | 0x03000000;
                        g_RenderOrderingTables[0x100] = (u32)p;
                    } while (0);
                    p++;
                }
            }
        }
    }
    g_UiPrimitiveCursor = p;
}

typedef struct { s16 vx, vy, vz, pad; } B118Vec;
typedef struct { s32 v[4]; } B118Ids4;
typedef struct { B118Vec v[9]; } B118Pts9;
typedef struct { B118Vec v[6]; } B118Pts6;
typedef struct { s32 v[6]; } B118Ids6;
typedef struct { B118Vec v[2]; } B118Pts2;
typedef struct { s8 r, g, b; } B118Col;
typedef struct { u8 b[4]; } B118B4;
extern B118Ids4 D_8010A3DC;
extern B118Pts9 D_8010A3EC;
extern B118Pts6 D_8010A434;
extern B118Ids6 D_8010A464;
extern B118Pts2 D_8010A47C;
extern B118Col D_8010A48C;
extern B118B4 D_8010A490;
extern B118Vec D_8010A494;
extern s32 D_1F800090;
extern u8 D_800A1CCC[];
extern u8 D_80143B4C[];
extern u8 D_80143270[];
extern u8 D_80143198[];
/* Draw the effects of the area: lights in the last section (planes 0x2C and up); the snow and six moving
 * sheets before it is purified; other moving ones after that; two flickering lights in planes 2 to 4. */
void f_DrawAreaEffect00(u8 *arg)
{
    u8 *a = arg;
    u8 *q = a + 0x50;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *d = &D_1F800090;

    f_SetEffectProjectionTransform(6);
    /* the last section */
    if (g_Tomba_zone >= 0x2C) {
        B118Ids4 ids = D_8010A3DC;
        B118Pts9 pts = D_8010A3EC;
        B118Vec *pp;
        u32 seed;
        s32 ang;
        s32 i;

        gte_ldfcdir(0, 0, 0);
        *d = 0;
        /* nine fixed lights */
        for (i = 0; i < 9; i++) {
            gte_ldv0(&pts.v[i]);
            if (f_ProjectEffectPoint(0) == 0) {
                *p84 *= 3;
                *p88 = *p84;
                f_DrawEffectPrimitiveListWithoutDepthCue(ids.v[pts.v[i].pad]);
            }
        }
        seed = 0x140B;
        ang = 0;
        {
        s16 v[3];

        v[0] = 0x4E00;
        /* 64 points round a ring, placed by a small random sequence */
        for (i = 0; i < 0x40; i++, ang += 0x40) {
            v[0] = (rcos(ang * 2) * 150 >> 12) + 0x4E00;
            v[1] = (rsin(ang) * 150 >> 12) - 0x17BE;
            v[2] = seed + 0x140B;
            gte_ldv0(v);
            if (f_ProjectEffectPoint(0) == 0) {
                *p88 = *p84;
                f_DrawEffectPrimitiveListWithoutDepthCue(ids.v[i & 3]);
            }
            seed = (seed & 0xFFFF) * 5 + 0x7B;
            while ((seed & 0xFFFF) >= 0x47D6) {
                seed -= 0x47D6;
            }
        }
        }
        return;
    }
    /* not purified: snow, and six sheets that fade in and out */
    if (!(g_PurifiedAreas & 0x10)) {
        f_DrawFallingSnow(a);
        if (a[5] == 0) {
            if (!(*(s16 *)(q + 8) < 0x1000)) {
                goto tail;
            }
            *(u16 *)(q + 8) += 0xCC;
        } else {
            if (*(s16 *)(q + 8) > 0) {
                *(u16 *)(q + 8) -= 0x80;
            }
        }
        *(s16 *)(q + 6) += 4;
        /* the texture moves */
        if (*(s16 *)(q + 6) >= 0x40) {
            *(s16 *)(q + 6) -= 0x40;
        }
        gte_ldfcdir(0, 0, 0);
        *d = *(s16 *)(q + 8) + (rand() & 0x1FF);
        {
            B118Pts6 pts = D_8010A434;
            B118Ids6 ids = D_8010A464;
            s32 i;
            B118Vec *pp;

            for (i = 0; i < 6; i++) {
                f_SetEffectRenderTransform(&pts.v[i], q + 0xC, D_800A1CCC);
                f_DrawPackedGouraudQuadStream(ids.v[i], 0, -0xA0, *(s16 *)(q + 6));
            }
        }
    } else {
        /* purified: two others, with a moving texture */
        if (g_FrameCounter_u16 & 1) {
            *(u16 *)(q + 6) = (*(u16 *)(q + 6) + 0x20) & 0xF8;
        }
        gte_ldfcdir(0, 0, 0);
        {
            B118Pts2 pts = D_8010A47C;
            B118Col col;
            B118Vec *pp;
            s32 i;

            D_1F800090 = 0;
            col = D_8010A48C;
            for (i = 0; i < 2; i++) {
                f_SetEffectRenderTransform(&pts.v[i], &col, D_800A1CCC);
                f_DrawPackedGouraudQuadStream(D_80143B4C, 0, 0, *(s16 *)(q + 6));
            }
        }
    }
tail:
    /* two lights that flicker */
    if ((u32)(g_TombaZone - 2) < 3) {
        B118B4 b4 = D_8010A490;
        B118Vec v8 = D_8010A494;

        gte_ldfcdir(0, 0, 0);
        f_SetEffectRenderTransform(&v8, &b4, D_800A1CCC);
        *d = *(s16 *)(q + 0x12) + (rand() & 0x7F);
        f_DrawPackedGouraudQuadStream(D_80143270, 0, -0x64, 0);
        *d = *(s16 *)(q + 0x16) + (rand() & 0x7F);
        f_DrawPackedGouraudQuadStream(D_80143198, 0, -0x64, 0);
    }
}

typedef struct { s16 x, y, z, w; } P8;
typedef struct { s32 a, b; } W8;
void f_UpdateAreaEffect03(Actor *actor) {
    P8 *p;
    s16 *q;
    s16 i;
    s16 ang;
    Actor *x;
    s32 y, r;
    p = (P8 *)((u8 *)&actor->unk50);
    switch (actor->state) {
    case 0:
        actor->unk4E = 7;
        actor->velZ = rand();
        x = POS_X(actor);
        y = AS_S16(actor->yFrac);
        for (i = 0; i < 7; i++, p++) {
            ((W8 *)p)->a = x;
            ((W8 *)p)->b = y | (((rand() & 0x1F) - 0x50) << 16);
        }
        p = (P8 *)((u8 *)&actor->unk50);
        actor->state = 1;
    case 1:
        if ((POS_Z(actor) = AS_S32(actor->sequence)) == 0) {
            actor->state = 3;
            break;
        }
        ang = AS_U16(actor->velZ);
        for (i = 0; i < 7; i++, p++) {
            p->x += rcos(ang) >> 8;
            p->z += rsin(ang) >> 8;
            ang += 0x249;
            p->y += p->w;
            p->w += 4;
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

typedef struct { s16 x, y, z, w; } VB94C;
void f_UpdateAreaEffect04(Actor *actor)
{
    VB94C *v;
    s16 i;
    s16 x;
    s16 y;
    s16 z;
    s16 x1;
    s16 y1;
    s16 z1;
    u8 t;
    s32 r;

    v = (VB94C *)((u8 *)&actor->unk50);
    switch (actor->state) {
    case 0:
        x = actor->xFrac;
        y = actor->x;
        z = actor->yFrac;
        actor->unk4E = 3;
        for (i = 0; i < 3; i++, v++) {
            v->x = x + (rand() & 0x3F) - 0x20;
            v->y = y + (rand() & 0x3F) - 0x20;
            v->z = z + (rand() & 0x3F) - 0x20;
            v->w = (rand() & 0xFF) + 0x80;
        }
        v = (VB94C *)((u8 *)&actor->unk50);
        S32_AT(actor, 0x4) = 1;
    case 1:
        actor->subStep += rand() >> 10;
        r = f_TestEffectVisibility(actor);
        if ((s8)actor->subStep < 0) {
            actor->subStep += 0x80;
        } else {
            if ((POS_Z(actor) = AS_S32(actor->sequence)) == 0) {
                actor->state = 2;
                break;
            }
            if ((s16)r == 0) {
                f_ResolveEffectEightByteStreamPayload(actor);
            }
        }
        x1 = actor->xFrac;
        y1 = actor->x;
        z1 = actor->yFrac;
        t = actor->subStep++;
        for (i = 0; i < 3; i++) {
            v->x += (v->x - x1) >> (t >> 1);
            v->y = v->y + ((v->y - y1) >> (t >> 1)) - 3;
            v->z += (v->z - z1) >> (t >> 1);
            v++;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_801433FC[];
void f_UpdateAreaEffect05(Actor *actor)
{
    u8 *f = (u8 *)&actor->unk50;
    s32 c;
    u8 t;

    switch (actor->state) {
    case 0:
        AS_S32(actor->resource) = (s32)D_801433FC;
        actor->speed = 0;
        S32_AT(actor, 0x50) = 0x105010;
        actor->onGround = 0;
        S16_AT(f, 4) = 0;
        actor->state = 1;
        break;
    case 1:
    case 2:
        if (actor->state == 2) {
            U16_AT(f, 4) += 0xCC;
            if (S16_AT(f, 4) >= 0x1000) {
                actor->state = 3;
                break;
            }
        }
        if (f_TestEffectVisibility(actor) != 0) {
            c = (S32_AT(f, 8) << 8) >> 16;
            S32_AT(f, 0) = (c << 16) | ((c * 5) << 8) | c;
            t = actor->onGround;
            actor->onGround = t + 4;
            if (actor->onGround >= 0x50) {
                actor->onGround = t - 0x4C;
            }
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s32 t[10]; } Tbl3BCD0;
extern s32 D_8010A4A4[10];
#define SPAWN() \
    pos[1] = U16_AT(a, 0x2C); pos[3] = U16_AT(a, 0x2E); pos[5] = U16_AT(a, 0x30); \
    f_SpawnTransientEffectAtFixedPosition(0x506, pos, -0x32)
void f_UpdateAreaEffect07(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *q = a + 0x50;
    Tbl3BCD0 tbl = *(Tbl3BCD0 *)D_8010A4A4;
    s16 pos[8];

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x44) = 0;
        a[0x29] = 0;
        S32_AT(q, 0) = 0x303030;
        S16_AT(q, 4) = 0;
        S16_AT(q, 6) = 0;
        a[0x2B] = 0x30;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x4C) = 0;
        switch (a[3]) {
        case 0:
        case 3:
            S16_AT(a, 0x4A) = 0xC00 - tomba->planeYaw;
            break;
        case 1:
            S16_AT(a, 0x4A) = 0xC00 - tomba->planeYaw;
            break;
        case 2:
            S16_AT(a, 0x4A) = 0xE00 - tomba->planeYaw;
            break;
        }
        a[4] = 1;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            S16_AT(a, 0x2E) += 0x40;
            if (tomba->y < S16_AT(a, 0x2E)) {
                if (a[3] == 0) {
                    tomba->active = 0;
                    tomba->subStep = 1;
                }
                a[5]++;
            }
            break;
        case 1:
            S16_AT(a, 0x2E) += 0x40;
            if (S16_AT(a, 0x2E) >= -0x2D4C) {
                a[5]++;
                if (a[3] == 0) {
                    SPAWN();
                    tomba->subStep = 2;
                }
            }
            break;
        case 2:
            if (a[3] == 0 && (g_FrameCounter_u16 & 7) == 0) {
                SPAWN();
            }
            a[0x2B] -= 4;
            if (a[0x2B] == 8) {
                if (a[3] != 0) {
                    SPAWN();
                }
                a[4] = 2;
            }
            S32_AT(q, 0) = (a[0x2B] << 8) + 0x300030;
            break;
        }
        if (++S16_AT(q, 6) >= 10) {
            S16_AT(q, 6) = 0;
            if (a[3] == 0) {
                f_PlaySoundEffect(0x88, 0, 0);
            }
        }
        S32_AT(a, 0x3C) = tbl.t[S16_AT(q, 6)];
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateAreaEffect13(Actor *actor)
{
    s16 *q = (s16 *)((u8 *)&actor->unk50);

    switch (actor->state) {
    case 0:
        actor->onGround = 0;
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        S32_AT(actor, 0x4) = 1;
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            actor->unk50 = 0x1000;
            q[1] = 0;
            q[2] = 0;
            actor->subState = 1;
            break;
        case 1:
            if (actor->unk50 > 0) {
                actor->unk50 -= 0x199;
            }
            if (q[2] >= 0x80) {
                actor->subState = 2;
            }
            break;
        case 2:
            if (actor->unk50 < 0x1000) {
                actor->unk50 += 0x199;
            } else {
                actor->state = 2;
            }
            break;
        }
        q[2] += 6;
        actor->velY += 0x22;
        f_TestEffectVisibility(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAreaEffect14(Actor *actor)
{
    s16 *q = (s16 *)((u8 *)&actor->unk50);

    switch (actor->state) {
    case 0:
        actor->onGround = 0;
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        break;
    case 1:
        actor->velY += 0x199;
        switch (actor->subState) {
        case 0:
            actor->unk50 = 0x1000;
            q[1] = 0;
            q[2] = 0;
            actor->subState = 1;
            break;
        case 1:
            if (actor->unk50 > 0) {
                actor->unk50 -= 0x199;
            }
            q[2] += 9;
            if (q[2] >= 0x180) {
                actor->subState = 2;
            }
            break;
        case 2:
            if (actor->unk50 < 0x1000) {
                actor->unk50 += 0x199;
            } else {
                actor->state = 2;
            }
            q[2] += 9;
            break;
        }
        q[1] = (q[1] + 2) & 0x1F;
        f_TestEffectVisibility(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0_Mat;
extern s32 D_1F800014_s32Array[];
extern CamT g_Camera_CamT_2;
extern RingVec D_801442E0[];
/* Draws a flat ring that fades as it grows. */
void f_DrawExpandingFadingRing(u8 *a)
{
    Mat *m = &g_ScratchMatrix0_Mat;
    s32 s = S16_AT(a, 0x50);
    s16 c;
    u32 col;
    u32 *p;
    u32 *q;
    RingVec *v;
    s16 i;
    s32 flg;
    s32 otz;
    u32 *ot;

    /* s = how big (unk50), unk54 = when it ends; first a matrix with only that size */
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[0][0] = s << 4;
    m->m[1][1] = s << 4;
    /* grey, darker each time */
    m->m[2][2] = s << 4;
    c = 0x80 - ((s - 0x14) << 7) / 200;
    col = 0x4A000000 | (c << 16) | (c << 8) | c;
    gte_MulMatrix0(&g_ViewMatrix_Mat, &g_ScratchMatrix0_Mat, &g_ScratchMatrix0_Mat);
    gte_ldv0(a + 0x2C);
    gte_rtv0();
    gte_stlvnl(D_1F800014_s32Array);
    m->t[0] += g_Camera_CamT_2.x;
    m->t[1] += g_Camera_CamT_2.y;
    m->t[2] += g_Camera_CamT_2.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    v = D_801442E0;
    p = g_UiPrimitiveCursor;
    /* one triangle */
    for (i = 0; i < 7; i++, v += 2) {
        gte_ldv3(&v[0], &v[1], &v[2]);
        T2_rtpt4();
        gte_stflg(&flg);
        /* behind the camera */
        if (flg < 0) {
            continue;
        }
        T2_avsz3();
        T2_stotz(&otz);
        otz += S16_AT(a, 0x32);
        otz = (otz >> (otz >> 10)) + ((otz >> 10) << 9);
        /* too far */
        if ((u32)(otz - 4) >= 0x7FC) {
            otz = -1;
        }
        /* the first one, added to the picture */
        if (otz <= 0) {
            continue;
        }
        T2_stsxy3_f3(p);
        p[1] = col;
        p[5] = 0x55555555;
        ot = &g_RenderOrderingTables[otz];
        /* link it and its drawing mode into the list */
        do {
            p[0] = *ot | 0x05000000;
        } while (0);
        *ot = (u32)p;
        p += 6;
        q = p;
        SetDrawMode(q, 0, 1, 0x35, 0);
        ot = &g_RenderOrderingTables[otz];
        do {
            q[0] = *ot | 0x02000000;
        } while (0);
        /* the second one, two points further: subtracted from it */
        *ot = (u32)q;
        q += 3;
        p = q;
        T2_stsxy3_f3(p);
        p[1] = col;
        p[5] = 0x55555555;
        *(s16 *)((u8 *)p + 8) += 2;
        *(s16 *)((u8 *)p + 12) += 2;
        *(s16 *)((u8 *)p + 16) += 2;
        *(s16 *)((u8 *)p + 10) += 1;
        *(s16 *)((u8 *)p + 14) += 1;
        *(s16 *)((u8 *)p + 18) += 1;
        ot = &g_RenderOrderingTables[otz];
        do {
            p[0] = *ot | 0x05000000;
        } while (0);
        *ot = (u32)p;
        p += 6;
        q = p;
        SetDrawMode(q, 0, 1, 0x55, 0);
        ot = &g_RenderOrderingTables[otz];
        do {
            q[0] = *ot | 0x02000000;
        } while (0);
        *ot = (u32)q;
        q += 3;
        p = q;
    }
    g_UiPrimitiveCursor = p;
}

extern u8 D_800A0B38[];
extern u8 D_80143BDC[];
extern u8 D_80143C10[];
void f_UpdateAreaEffect20(Actor *actor)
{
    s16 sp[6];
    s8 *s = (s8 *)((u8 *)&actor->unk50);
    u8 *e;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x50) = D_800A0B38;
        actor->velX = 0;
        actor->velY = 0;
        actor->velZ = 0;
        s[4] = 0;
        actor->onGround = 0;
        actor->state = 1;
        actor->subState = 0;
    case 1:
        AS_PTR(actor->resource) = D_80143BDC + s[4] * 4;
        actor->onGround = D_80143C10[s[4]];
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

s32 f_SpawnEffect507AtPoint(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    void *temp_v0;

    temp_v0 = f_SpawnTransientEffect(0x507, -0x32);
    if (temp_v0 != NULL) {
        S8_AT(temp_v0, 3) = (s8) arg0;
        S16_AT(temp_v0, 0x2C) = (s16) arg1;
        S16_AT(temp_v0, 0x2E) = (s16) arg2;
        S16_AT(temp_v0, 0x30) = (s16) arg3;
    }
    return (s32) temp_v0;
}

typedef struct {
    u8 b[8];
} Tbl8013C9D0;
#define LDV0_8013C9D0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern Tbl8013C9D0 D_8010A49C;
void f_DrawAreaEffect03(Actor *a0)
{
    Actor *a = a0;
    Tbl8013C9D0 tbl = D_8010A49C;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s16 i;
    u8 *v;
    s32 m;
    s32 t;

    do {
        t = POS_Z(a);
    } while (0);
    if (t != 0) {
        f_SetEffectProjectionTransform(6);
        i = 0;
        v = (u8 *)&a->unk50;
        m = POS_Z(a);
        D_1F800090 = 0;
        f_ResolveEffectEightByteStreamPayload(a);
        do {
            LDV0_8013C9D0(v);
            if (f_ProjectEffectPointToScreenAndDepth(a->y) != 0) {
                f_ResolveEffectEightByteStreamPayload(a);
                return;
            }
            *p88 = *p84 = (*p84 * tbl.b[i]) >> 8;
            f_DrawActorSpriteStream(a, m);
            v += 8;
            i++;
        } while (i < a->unk4E);
    }
}

extern s32 D_1F800090_s32Array[];
typedef struct { s8 x, y, z; } Byte3;
extern Byte3 D_8010A4CC;
extern Byte3 D_8010A4D0;
extern u8 D_80143660[];
extern u8 D_80143930[];
void f_DrawAreaEffect05(u8 *p)
{
    s32 *d = D_1F800090_s32Array;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = *(s16 *)(p + 0x54);
    for (i = 0; i < 8; i++) {
        f_SetEffectRenderTransformSpinY(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
        *(s16 *)(p + 0x4E) += 0x200;
    }
}

void f_DrawAreaEffect07(u8 *p)
{
    s32 *d = D_1F800090_s32Array;

    gte_ldfcdir(0, 0, 0);
    *d = *(s16 *)(p + 0x54);
    f_SetEffectRenderTransformSpinY(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

extern M2C_UNK D_80032918;
void f_UpdateAreaEffect11(void *arg0) {
    S8_AT(arg0, 4) = 1;
    S8_AT(arg0, 6) = 9;
    M2C_FIELD(arg0, M2C_UNK **, 0x1C) = &D_80032918;
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern u8 D_8014296C[];
extern s32 D_80142968;
void f_DrawProjectedEffectSpriteStream(u8 *a) {
    AreaSVec v;
    u8 *p;
    s32 r, k;

    p = PTR_AT(a, 0x78);
    if (p == NULL) {
        p = D_8014296C;
    }
    f_SetEffectProjectionTransform(6);
    v.x = S16_AT(a, 0x2E);
    v.y = S16_AT(a, 0x32);
    v.z = S16_AT(a, 0x36);
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
        D_1F800088 = D_1F800084;
        r = rand();
        k = D_80142968;
        r &= 0x7FF;
        D_1F800090 = r;
        PTR_AT(a, 0x78) = f_DrawProjectedSpriteDefinitionStream(p, k);
    }
}

void f_DrawAreaEffect13(u8 *a)
{
    s32 *d = D_1F800090_s32Array;
    u8 *s = a + 0x50;
    Byte3 c;

    c = D_8010A4CC;
    gte_ldfcdir(0, 0, 0);
    {
        s32 v = *(s16 *)(a + 0x50);
        u8 y = *(u16 *)(s + 4) >> 3;

        *d = v;
        c.y = y;
    }
    f_SetEffectRenderTransformSpinY(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_80143660, 0, -0x1E, *(s16 *)(s + 2));
}

void f_DrawAreaEffect14(u8 *a)
{
    s32 *d = D_1F800090_s32Array;
    u8 *s = a + 0x50;
    Byte3 c;

    c = D_8010A4D0;
    gte_ldfcdir(0, 0, 0);
    {
        s32 v = *(s16 *)(a + 0x50);
        u8 y = *(u16 *)(s + 4) >> 3;

        *d = v;
        c.y = y;
    }
    f_SetEffectRenderTransformSpinY(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_80143930, 0, -0x1E, *(s16 *)(s + 2));
}

void f_UpdateMythicalTowerOpeningEffect(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        S32_AT(a, 0x50) = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x32) = -50;
    case 1:
        if (g_FrameCounter_u16 & 1) {
            if (++S16_AT(a, 0x4E) == 25) {
                g_EventMythicalTowerOfStrength = 2;
                a[4] = 2;
            }
        }
        a[1] = 1;
        break;
    case 2:
        U32_AT(a, 0x50) += 0xCC;
        if (U32_AT(a, 0x50) >= 0x1000) {
            a[4] = 3;
        }
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800A1CD4[];
extern u8 D_801435D0[];
void f_DrawMythicalTowerOpeningEffect(u8 *p)
{
    s32 *d = D_1F800090_s32Array;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x50);
    f_SetEffectRenderTransform(p + 0x2C, D_800A1CD4, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_801435D0, *(s16 *)(p + 0x4E), *(s16 *)(p + 0x32), 0);
}

/* Builds a closed fifteen-segment unit-circle vertex table used by a Kujara Ranch custom primitive renderer. */
void f_InitializeKujaraCircularRenderVertexTable(void) {
    s32 i;
    s32 ang;
    RingVec *p;

    p = D_801442E0;
    for (i = 0; i < 15; i++, p++) {
        ang = (i << 12) / 15;
        p->x = rcos(ang) >> 4;
        p->y = 0;
        p->z = rsin(ang) >> 4;
    }
    p->x = D_801442E0[0].x;
    p->y = D_801442E0[0].y;
    p->z = D_801442E0[0].z;
}

void f_UpdateWaterRippleActor(Actor *actor) {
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

extern s32 D_80143D2C;
extern s32 D_80143D30;
static inline void FogVertex(u32 *col, s32 z)
{
    u32 rgb = *col;
    s32 k = z - D_80143D2C;

    if (k < 0) {
        k = 0;
    } else {
        k = (k << 12) / (D_80143D30 - D_80143D2C);
        if (k > 0x1000) {
            k = 0x1000;
        } else if (k < 0) {
            k = 0;
        }
    }
    T2_lddp(k);
    T2_ldrgb(rgb);
    T2_dpcs();
    T2_strgb(col);
}
u32 *f_DrawOverlayGt3Batch_8013D0F8(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, b, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            c = f[1];
            p->rgb1 = c & 0xFFF0F0F0;
            T2_stopz(flg);
            if (*flg > 0) {
do {
                T2_stsxy3_gt3(p);
} while (0);
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) &&
                    (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    p->rgb2 = (c << 4) & 0xFFF0F0F0;
                    T2_stsz1(&sz[0]);
                    T2_stsz2(&sz[1]);
                    T2_stsz3(&sz[2]);
                    mode = (c >> 24) & 3;
                    switch (mode) {
                    case 1:
                        a = sz[0];
                        b = sz[1];
                        if (b < a) {
                            e = sz[2];
                            if (e < a) {
                                e = a;
                            }
                            *otz = e >> 2;
                        } else {
                            e = sz[2];
                            if (e < b) {
                                e = b;
                            }
                            *otz = e >> 2;
                        }
                        break;
                    case 2:
                        a = sz[0];
                        b = sz[1];
                        if (a < b) {
                            e = sz[2];
                            if (a < e) {
                                e = a;
                            }
                            *otz = e >> 2;
                        } else {
                            e = sz[2];
                            if (b < e) {
                                e = b;
                            }
                            *otz = e >> 2;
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
                        FogVertex(&p->rgb0, sz[0]);
                        FogVertex(&p->rgb1, sz[1]);
                        FogVertex(&p->rgb2, sz[2]);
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

/* Draw a batch of textured quads with fog by depth. Mode bits 0-1: depth by the furthest (1) or the nearest
 * (2) corner, else the average. */
u32 *f_DrawOverlayGt4Batch_8013D568(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 b, a, v, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv3p(f);
        c = f[0];
        p->rgb0 = c & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (c << 4) & 0xFFF0F0F0;
        c = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c & 0xFFF0F0F0;
                T2_rtps();
                p->rgb3 = (c << 4) & 0xFFF0F0F0;
                p->uv1 = f[3];
                T2_stflg(flg);
                if (*flg >= 0) {
                    T2_stsxy(&p->x3);
                    /* only if a corner is inside the screen */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        p->uv1 = f[3];
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
                        mode = (c >> 24) & 3;
                        /* the depth to sort by */
                        switch (mode) {
                        case 1:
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
                            do {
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
                        e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        /* the fog of each corner */
                        if (*otz >= 0) {
                            FogVertex(&p->rgb0, sz[0]);
                            FogVertex(&p->rgb1, sz[1]);
                            FogVertex(&p->rgb2, sz[2]);
                            FogVertex(&p->rgb3, sz[3]);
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

u32 *f_DrawModelGt3Batch();
u32 *f_DrawModelGt4Batch();
/* Draws a model with the drawing routines of this area. */
void f_DrawAreaModelBatches(u32 *p, u32 *ot)
{
    u32 *m = p;
    u32 w;
    s32 c;

    p += 4;
    if ((g_PurifiedAreas & 0x10) || g_InsideWeaponlessInterior != 0 || g_Tomba_zone >= 0x2C) {
        w = *m;
        f_DrawModelGt4Batch(f_DrawModelGt3Batch(p, ot, w & 0xFFFF), ot, w >> 16);
    } else {
        c = 0x800;
        gte_ldfcdir(c, c, c);
        w = *m;
        f_DrawDepthCuedOverlayGt4Batch(f_DrawDepthCuedOverlayGt3Batch(p, ot, w & 0xFFFF), ot, w >> 16);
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
} PolyFT4w;
typedef struct {
    s16 vx, vy, vz, pad;
} SVec;
extern void f_ProjectAndQueueFourVertexPrimitive();
void f_DrawRepeatedPartStrip(u8 *a, u8 *b) {
    PolyFT4w prim;
    SVec v[4];
    s32 w;
    s32 step;
    s32 n;
    s32 i;
    u16 t0, t1, t2, t3, t4;

    w = *(s16 *)(a + 0x6C) / 2;
    v[0].vx = -w;
    v[1].vx = w;
    v[2].vx = -w;
    v[3].vx = w;
    step = *(s16 *)(a + 0x6E);
    prim.code = 0x2D;
    prim.tpage = *(u16 *)(a + 0x60);
    prim.clut = *(u16 *)(a + 0x62);
    t0 = *(u16 *)(a + 0x64);
    t1 = *(u16 *)(a + 0x66);
    t2 = *(u16 *)(a + 0x68);
    t3 = *(u16 *)(a + 0x6A);
    prim.r0 = 0x80;
    prim.g0 = 0x80;
    prim.b0 = 0x80;
    v[0].vy = *(u16 *)(b + 0x3A) - step;
    v[0].vz = 0;
    v[1].vy = *(u16 *)(b + 0x3A) - step;
    v[1].vz = 0;
    v[2].vy = *(u16 *)(b + 0x3A);
    v[2].vz = 0;
    t4 = *(u16 *)(b + 0x3A);
    prim.uv0 = t0;
    prim.uv1 = t1;
    prim.uv2 = t2;
    prim.uv3 = t3;
    v[3].vy = t4;
    v[3].vz = 0;
    n = *(u16 *)(b + 0x3A) / step;
    for (i = 0; i < n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(&prim, v, *(s16 *)(a + 0x70));
        v[0].vy -= step;
        v[1].vy -= step;
        v[2].vy -= step;
        v[3].vy -= step;
    }
    v[0].vy = 0;
    v[1].vy = 0;
    f_ProjectAndQueueFourVertexPrimitive(&prim, v, *(s16 *)(a + 0x70));
}

typedef struct { s16 x, y, z, pad; } SVecDD58;
extern SVecDD58 g_ScratchVectorA;
extern u8 g_ScratchMatrix0[];
void f_DrawRepeatedPrimitiveActorParts(u8 *a)
{
    s32 i;
    u8 *o;

    for (i = 0; i < a[8]; i++) {
        o = ((u8 **)(a + 0xC0))[i];
        g_ScratchVectorA.x = *(s16 *)(o + 0x2C);
        g_ScratchVectorA.y = *(s16 *)(o + 0x30);
        g_ScratchVectorA.z = *(s16 *)(o + 0x34);
        MulMatrix0(&g_Camera[0x28], o + 0x18, g_ScratchMatrix0);
        ApplyRotMatrix(&g_ScratchVectorA, g_ScratchMatrix0 + 0x14);
        { u8 *d = g_Camera;
        *(s32 *)(g_ScratchMatrix0 + 0x14) += *(s32 *)(d + 0x3C);
        *(s32 *)(g_ScratchMatrix0 + 0x18) += *(s32 *)(d + 0x40);
        *(s32 *)(g_ScratchMatrix0 + 0x1C) += *(s32 *)(d + 0x44); }
        SetRotMatrix(g_ScratchMatrix0);
        SetTransMatrix(g_ScratchMatrix0);
        f_DrawRepeatedPartStrip(a, o);
    }
}

void f_SetShedBeltTexture(Actor *actor) {
    actor->unk60 = 0xD;
    actor->unk62 = 0x38F7;
    actor->unk64 = -0x6F40;
    actor->unk66 = -0x6F39;
    actor->unk68 = -0x6040;
    actor->unk6A = -0x6039;
    actor->unk6C = 0x28;
    actor->unk6E = 0x78;
    S16_AT(actor, 0x70) = 0;
}

static inline void Swing8013DECC(Actor *actor)
{
    s32 s = (rsin(actor->timer2) + 0x1000) << 15;

    s >>= 16;

    actor->rotX = s >> 5;
    actor->rotZ = (s * 5) >> 2;
    actor->unk50 += 0x200;
    POS_Y(actor) += actor->unk50 << 8;
}
void f_UpdateIceShardState1(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->unk50 = -0x3C00;
        actor->timer2 = -0x400;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->subState = 1;
        actor->flags |= 8;
    case 1:
        actor->timer2 += 0x22;
        if (actor->unk50 > 0) {
            actor->subState++;
            break;
        }
        Swing8013DECC(actor);
        break;
    case 2:
        actor->timer2 += 0x22;
        Swing8013DECC(actor);
        break;
    }
}

void f_UpdateIceShardActor(Actor *actor)
{
    u8 *p;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x21) != 0) {
            break;
        }
        actor->radius = 0x38;
        actor->width = 0x70;
        actor->heightOffset = 0x8C;
        actor->flags = 1;
        actor->onGround = 0;
        actor->height = 0xF0;
        actor->state = 1;
        actor->subState = 0;
    case 1:
        if (g_ScriptedInteractionMode_u8 != 0) {
            break;
        }
        if (actor->subtype == 1) {
            f_UpdateIceShardState1(actor);
        } else {
            switch (actor->subState) {
            case 0:
                actor->timer = 0x1E;
                actor->rotX = 0x400;
                actor->rotY = 0;
                actor->rotZ = 0;
                actor->subState = 1;
            case 1:
                if (!((actor->timer)-- > 0)) {
                    actor->flags = 2;
                    actor->state = 2;
                } else {
                    POS_X(actor) += actor->unk4E << 8;
                    POS_Y(actor) += actor->unk50 << 8;
                    POS_Z(actor) += actor->unk52 << 8;
                }
                break;
            }
        }
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, actor->radius, 0)) {
            actor->flags = 2;
            actor->state = 2;
            break;
        }
        if (f_TestKujaraRanchActorVisibleForApproxLocation(actor)) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2:
        f_SpawnTransientEffectAtFixedPosition(0x503, POS(actor), -0x1E);
    case 3:
        p = actor->linked;
        if (p != NULL) {
            *(s32 *)(p + 0x14) = 0;
        }
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateIceShardFlight(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        U16_AT(arg0, 0x40) = 0x1EU;
        S16_AT(arg0, 0x54) = 0x400;
        S16_AT(arg0, 0x56) = 0;
        S16_AT(arg0, 0x58) = 0;
        U8_AT(arg0, 5) = 1U;
        /* fallthrough */
    case 1:
        temp_v0 = U16_AT(arg0, 0x40);
        U16_AT(arg0, 0x40) = (u16) (temp_v0 - 1);
        if ((temp_v0 << 0x10) <= 0) {
            S8_AT(arg0, 0) = 2;
            S8_AT(arg0, 4) = 2;
            return;
        }
        S32_AT(arg0, 0x2C) = (s32) (S32_AT(arg0, 0x2C) + (S16_AT(arg0, 0x4E) << 8));
        S32_AT(arg0, 0x30) = (s32) (S32_AT(arg0, 0x30) + (S16_AT(arg0, 0x50) << 8));
        S32_AT(arg0, 0x34) = (s32) (S32_AT(arg0, 0x34) + (S16_AT(arg0, 0x52) << 8));
        return;
    }
}

u8 *f_AllocateActorRecordByType();
void f_UpdateIceShardActor();
/* Allocates the mode-selected Snow Firefly auxiliary actor and copies either a fixed position or scaled
 * velocity vector into it. */
u8 *f_SpawnSnowFireflyAuxiliaryActor(s16 kind, Actor *parent, s32 *pos, s16 *vel) {
    u8 *p;


    p = f_AllocateActorRecordByType(2, 2, 0);

    if (p == 0) {
        return 0;
    }
    S32_AT(p, 0x1C) = (s32)f_UpdateIceShardActor;
    S32_AT(p, 0x10) = (s32)parent;
    p[2] = 0x43;
    p[3] = kind;
    p[0x2A] = parent->zone;
    if (kind == 1) {
        S32_AT(p, 0x2C) = pos[0];
        S32_AT(p, 0x30) = pos[1];
        S32_AT(p, 0x34) = pos[2];
    } else {
        S32_AT(p, 0x2C) = pos[0];
        S32_AT(p, 0x30) = pos[1];
        S32_AT(p, 0x34) = pos[2];
        S16_AT(p, 0x4E) = vel[0] * 50;
        S16_AT(p, 0x50) = vel[1] * 50;
        S16_AT(p, 0x52) = vel[2] * 50;
    }
    return p;
}

typedef struct { u16 a, b; } Range;
extern Range D_80143FAC[];
extern Range D_80143FC4[];
extern Range D_8014407C[];
extern Range D_80144094[];
extern Range D_801440E8[];
extern Range D_8014414C[];
extern Range D_8014419C[];
extern Range D_801441A0[];
extern Range D_80144200[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80143FAC;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_80143FC4;
        n = 0x3;
        base = 0xB4;
        break;
    case 2:
        t = D_8014407C;
        n = 0xF;
        base = 0x3A0;
        break;
    case 3:
        t = D_80144094;
        n = 0xE;
        base = 0;
        break;
    case 4:
        t = D_801440E8;
        n = 0x1F;
        base = 0;
        break;
    case 5:
        t = D_8014414C;
        n = 0x17;
        base = 0x385;
        break;
    case 6:
        t = D_8014419C;
        n = 0x14;
        base = 0x303;
        break;
    case 7:
        t = D_801441A0;
        n = 0x1B;
        base = 0x396;
        break;
    case 8:
        t = D_80144200;
        n = 0x2;
        base = 0x61;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern u8 D_800BFA0C;
/* Moves a nest-released Snow Firefly along a terrain-aligned sinusoidal path and switches it to the
 * captured-state mode after nest completion. */
void f_UpdateNestReleasedSnowFireflyMotion(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->zone = 4;
        {
            s32 rs_t = actor->subtype << 9;
            actor->unk4E = rs_t;
        }
        actor->velY = -4 - actor->subtype * 2;
    case 1:
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->y += actor->velY;
        actor->speed = rsin(actor->unk4E);
        actor->unk4E += 0x40;
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_X(actor) -= actor->velX << 9;
        POS_Z(actor) -= actor->velZ << 9;
        f_ResolveActorFacingTerrainContact(actor, actor->radius, 0);
        if (D_800BFA0C & 0x80) {
            actor->behaviour = 1;
            actor->subState = 0;
        }
        break;
    }
}

extern u16 D_801442A8[][3];
/* Initializes a free Snow Firefly from its indexed spawn table and updates its independent vertical and
 * horizontal sinusoidal motion. */
void f_UpdateFreeSnowFireflyMotion(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->x = D_801442A8[actor->subtype][0];
        actor->y = D_801442A8[actor->subtype][1];
        actor->z = D_801442A8[actor->subtype][2];
        actor->unk4E = (rand() & 3) << 10;
        actor->unk50 = actor->subtype << 9;
    case 1:
        actor->unk50 += 0x20;
        POS_Y(actor) += rsin(actor->unk50) << 6;
        *(volatile s16 *)((u8 *)&actor->speed) = (u32)rsin(actor->unk4E) >> 1;
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        actor->unk4E += 0x80;
        break;
    }
}

extern s32 D_800BF858;
extern u8 g_FrameCounter_u8_2;
/* Moves a captured Snow Firefly along the terrain plane and retires stale inactive instances while clearing
 * the singleton flag. */
void f_UpdateCapturedSnowFireflyMotion(Actor *actor)
{
    switch (actor->subState) {

    case 0:
        actor->subState++;
        {
            u8 r = g_FrameCounter_u8_2;
            actor->unk4E = 0;
            actor->velY = -4;
            actor->timer = 0;
            actor->animation = r & 1;
        }
    case 1:
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->y += actor->velY;
        actor->speed = rsin(actor->unk4E);
        {

            s32 z;
            actor->unk4E += 0x40;
            POS_X(actor) += actor->velX * actor->speed;
            POS_Z(actor) += actor->velZ * actor->speed;
        }
        if (actor->animation == 0) {
            POS_X(actor) += actor->velX << 10;
            POS_Z(actor) += actor->velZ << 10;
        } else {
            POS_X(actor) -= actor->velX << 10;
            POS_Z(actor) -= actor->velZ << 10;
        }
        f_ResolveActorFacingTerrainContact(actor, actor->radius, 0);
        actor->timer++;
        break;
    }
    if (actor->active == 0 && actor->timer > 0x96) {
        actor->state = 3;
        D_800BF858 = 0;
    }
}

void f_DrawProjectedEffectSpriteStream();
/* f_UpdateSnowFireflyLinkedDelivery, inlined */
static inline void f_UpdateSnowFireflyLinkedDelivery_inl(Actor *actor) {
    u16 temp_v0;
    u8 temp_v1;
    void *temp_a2;

    temp_v1 = actor->subState;
    temp_a2 = actor->linked;
    switch (temp_v1) {
    case 0:
        actor->timer = 0x3CU;
        actor->unk60 = 0;
        actor->unk62 = -0x20;
        actor->unk64 = 0;
        actor->subState = (u8) (actor->subState + 1);
        /* fallthrough */
    case 1:
        temp_v0 = actor->timer - 1;
        actor->timer = temp_v0;
        if ((temp_v0 << 0x10) == 0) {
            actor->subState = (u8) (actor->subState + 1);
        }
        f_PositionActorFromModelParts(actor, 1, S32_AT(temp_a2, 0xDC), 0, (u8 *)&actor->unk60);
        return;
    case 2:
        f_AddItemWithMessage(0x75, 1, temp_a2);
        f_StartEvent(0x6D);
        actor->state = 3;
        return;
    }
}
/* f_UpdateSnowFireflyState2_3, inlined */
static inline void f_UpdateSnowFireflyState2_3_inl(Actor *actor) {
    u8 temp_a1;
    u8 temp_v0;

    if (g_Tomba_health != 0) {
        if (actor->behaviour == 2) {
            D_800BF858 = 0;
            g_GameState.pad1[0x19C] += 1;
        } else {
            temp_a1 = actor->subtype;
            temp_v0 = g_GameState.pad1[0x19B] | (1 << temp_a1);
            g_GameState.pad1[0x19B] = temp_v0;
            if ((temp_v0 & 0x1F) == 0x1F) {
                f_UpdateEvent(0x6C, temp_a1);
            }
        }
        f_StartEvent(0x6D);
        f_AddItemWithMessage(0x75, 1);
        actor->state = 3;
    }
}
/* Main Snow Firefly lifecycle across nest-released, free, captured, and linked-delivery modes; collection
 * updates events 0x6C/0x6D and grants item 0x75.\n\nEvent ownership atlas: starts 0x6D Collect Snow
 * Fireflies; completes 0x6C Snow Firefly Nest. */
void f_UpdateSnowFireflyActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->renderKind = 0x16;
        VOIDP_AT(actor, 0x7C) = f_DrawProjectedEffectSpriteStream;
        actor->renderMode = 1;
        actor->flags = 1;
        S32_AT(actor, 0x78) = 0;
        actor->radius = 0x28;
        actor->width = 0x50;
        actor->heightOffset = 0x28;
        actor->height = 0x50;
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->behaviour) {
        case 0:
            f_UpdateNestReleasedSnowFireflyMotion(actor);
            break;
        case 1:
            f_UpdateFreeSnowFireflyMotion(actor);
            break;
        case 2:
            f_UpdateCapturedSnowFireflyMotion(actor);
            break;
        case 3:
            f_UpdateSnowFireflyLinkedDelivery_inl(actor);
            break;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
            actor->subState = 3;
            break;
        case 3:
            f_UpdateSnowFireflyState2_3_inl(actor);
            break;
        case 4:
        case 5:
        case 6:
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSnowFireflyActor();
/* Allocates a Snow Firefly actor for the requested movement/delivery mode, enforcing the caught-firefly
 * limits and captured singleton gate. */
u8 *f_SpawnSnowFireflyActor(u8 *a, s32 b, Actor *actor)
{
    Actor *p;
    u8 *g;

    if (b == 2) {
        u8 *s = g_SceneState_u8Array;
        if (*(s32 *)(s + 0x50) != 0) {
            return NULL;
        }
        g = (u8 *)&g_GameState;
        if (g[0x19D] + g[0x19E] >= 11) {
            return NULL;
        }
        if (g[0x19D] >= 10) {
            return NULL;
        }
        *(s32 *)(s + 0x50) = 1;
    }
    p = f_AllocateActor(0, 0, 2, 0x47);
    if (p != NULL) {
        p->callback = f_UpdateSnowFireflyActor;
        p->behaviour = b;
        p->subtype = actor;
        if (b == 3) {
            S32_AT(p, 0x10) = actor;
        } else {
            if (b == 1) {
                return p;
            }
            p->x = *(s16 *)(a + 2);
            p->y = *(s16 *)(a + 6);
            S16_AT(p, 0x36) = *(s16 *)(a + 0xA);
            p->zone = g_Tomba_zone;
        }
    }
    return p;
}

/* Positions a linked-delivery Snow Firefly from its parent model, then grants item 0x75 and starts Collect
 * Snow Fireflies (event 0x6D).\n\nEvent ownership atlas: starts 0x6D Collect Snow Fireflies. */
void f_UpdateSnowFireflyLinkedDelivery(Actor *actor) {
    u16 temp_v0;
    u8 temp_v1;
    void *temp_a2;

    temp_v1 = actor->subState;
    temp_a2 = actor->linked;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->timer = 0x3CU;
        actor->unk60 = 0;
        actor->unk62 = -0x20;
        actor->unk64 = 0;
        actor->subState = (u8) (actor->subState + 1);
        /* fallthrough */
    case 1:
        temp_v0 = actor->timer - 1;
        actor->timer = temp_v0;
        if ((temp_v0 << 0x10) == 0) {
            actor->subState = (u8) (actor->subState + 1);
        }
        f_PositionActorFromModelParts(actor, 1, S32_AT(temp_a2, 0xDC), 0, (u8 *)&actor->unk60);
        return;
    case 2:
        f_AddItemWithMessage(0x75, 1, temp_a2);
        f_StartEvent(0x6D);
        actor->state = 3;
        return;
    }
}

void f_UpdateSnowFireflyState2_3(void *arg0) {
    u8 temp_a1;
    u8 temp_v0;

    if (g_Tomba_health != 0) {
        if (U8_AT(arg0, 0x5E) == 2) {
            D_800BF858 = 0;
            g_GameState.pad1[0x19C] += 1;
        } else {
            temp_a1 = U8_AT(arg0, 3);
            temp_v0 = g_GameState.pad1[0x19B] | (1 << temp_a1);
            g_GameState.pad1[0x19B] = temp_v0;
            if ((temp_v0 & 0x1F) == 0x1F) {
                f_UpdateEvent(0x6C, temp_a1);
            }
        }
        f_StartEvent(0x6D);
        f_AddItemWithMessage(0x75, 1);
        S8_AT(arg0, 4) = 3;
    }
}

extern u8 *g_FileTableEntry11;
/* Reads the backdrop layer header, then scrolls the layer with the camera. */
void f_UpdateTilemapLayerScroll(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
    s32 x, y;
    u16 n;

    if (!(g_PurifiedAreas & 0x10)) {
        return;
    }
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
        { s32 k = g_CameraYaw_s16; u16 w = *(u16 *)(a + 0x2C); x = ((w + 0x140) >> 1) - ((k * w) >> 12); }
        while (x < 0) {
            x += *(u16 *)(a + 0x30);
        }
        while (x >= *(u16 *)(a + 0x30)) {
            x -= *(u16 *)(a + 0x30);
        }
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8;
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
    s16 x, y;
    u8 u, v;
    u16 clut;
} T2Sprt16b;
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
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
/* Draws the scrolling backdrop: a screen of 16x16 tiles from a map that wraps round. */
void f_DrawWrappedTilemapLayer(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U16_AT(a, 0x28);
    u16 sy = U16_AT(a, 0x2A);
    s16 x0, y0;
    s16 row, col, x, y, c;
    T2Sprt16b *p, *start;
    s16 t;
    s16 yy;

    if (!(g_PurifiedAreas & 0x10) || g_Tomba_zone >= 44) {
        return;
    }
    x0 = sx - 0xB0;
    y0 = sy - 0x88;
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
    x0 += 16;
    y0 += 16;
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
    p = g_UiPrimitiveCursor_T2Sprt16bPtr;
    start = p;
    for (y = y0; y < y0 + 0x100; y += 16) {
        c = col;
        for (x = x0; x < x0 + 0x160;) {
            t = *(u16 *)(*(u8 **)(a + 0x14) + (row + c));
            c += 2;
            if (c >= w2) {
                c = 0;
            }
            p->y = sy + (y & ~0xF);
            p->x = sx + (x & ~0xF);
            p->u = (t << 4) & ~0xF;
            p->v = t & ~0xF;
            p->clut = U16_AT(a, 6) + ((t & 0xF00) >> 2);
            p->rgbc = 0x7D808080;
            x += 16;
            ((u8 *)p)[3] = 3;
            ((u8 *)p)[7] = 0x7C;
            p->tag = (u32)(p + 1) | 0x03000000;
            p++;
        }
        row += w2;
        if (row >= size) {
            row -= size;
        }
    }
    p[-1].tag = g_RenderOrderingTables[0x7FF] | 0x03000000;
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
    *(T2Sprt16b **)&g_RenderOrderingTables[0x7FF] = p;
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a04/nonmatchings/a04", f_DrawDepthCuedOverlayGt3Batch);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a04/nonmatchings/a04", f_DrawDepthCuedOverlayGt4Batch);
