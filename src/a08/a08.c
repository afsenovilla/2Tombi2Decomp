/* BIN/A08.BIN: Water Temple. An area overlay: its actors, its terrain and drawing rules, and its scenes. Only
 * one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s8 g_SceneState_s8Array[];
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

    if (g_ScriptedInteractionMode != 0 || g_SceneState_s8Array[5] != 0) {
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
        g_SceneState_s8Array[0x39] = 1;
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

extern u8 **g_ActorListCPrevious;
extern u8 g_ActorListCPreviousCount;
static inline s32 cyl_test(Actor *actor, u8 *b)
{
    s16 dx = actor->x - *(u16 *)(b + 0x2E);
    s16 dz = actor->z - *(u16 *)(b + 0x36);
    s32 d = SquareRoot0(dx * dx + dz * dz);

    if ((u16)d > actor->radius + *(s16 *)(b + 0x80)) {
        return 0;
    }
    return (u16)((actor->y - *(u16 *)(b + 0x32)) + ((*(u16 *)(b + 0x84) + actor->height) - actor->heightOffset)) <= actor->height + *(s16 *)(b + 0x86);
}
/* Scans the active actor pointer list for the first object whose header bytes 2/3 are 1/0 and whose
 * horizontal radius and vertical extent overlap the probe actor. Returns that actor or null. The only current
 * caller is the Holy Pedestal activation-effect actor; the exact engine-level meaning of header class 1/0
 * remains unresolved. */
u8 *f_FindOverlappingActiveType1Class0Actor(Actor *actor)
{
    u8 **l = g_ActorListCPrevious;
    u8 *p;

    g_ActorLoopCount_u8 = g_ActorListCPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 1 && p[3] == 0 && cyl_test(actor, p)) {
            return p;
        }
    }
    return NULL;
}

extern u8 D_800BF840;
extern u16 g_ContactAngle_u16;
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C_u16;
void f_HandleTombaPushableContactUnlessHurt(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(tomba->appearanceFlags & 0x200) && f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        actor->hitAngle = 1;
        if (g_ScriptedInteractionMode == 0) {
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
        if (tomba->radius + actor->radius + 0x50 >= D_1F80008C_u16) {
            actor->hitAngle = 2;
            if (tomba->radius + actor->radius >= D_1F80008C_u16) {
                s32 x = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                s32 z = rsin(ang) * (tomba->radius + actor->radius);
                tomba->x = actor->x + x;
                tomba->z = actor->z - (z >> 12);
            }
        }
    }
}

extern u8 g_SceneState[];
extern u8 g_WarpRequested;
extern u8 g_GameplayPhase;
static inline void Snap_abb0(Tomba *tomba, s32 x, s32 z)
{
    tomba->x = x;
    tomba->z = z;
    f_ResetTombaControlState(tomba);
}
s32 f_CheckTempleOutsideExits(Tomba *tomba)
{
    u8 *e = g_SceneState;
    s32 f1;
    s32 f;
    s32 k;
    s32 x;

    f = (s8)e[5];
    f1 = f | e[0x31];
    f = f1 | tomba->forceUpdate;
    k = tomba->zone;
    switch (k) {
    case 1:
        x = tomba->x;
        if (x < 0x1A67) {
            if (tomba->y < -0x1450 && f == 0) {
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x815;
            }
            if (tomba->y < -0x1388) {
                Snap_abb0(tomba, 0x1A66, 0x293B);
            }
        } else if (x < 0x1B35) {
            if (tomba->y >= -0xF13 && f == 0) {
                f_ResetTombaControlState(tomba);
                S16_AT(e, 0x32) = 0x703;
                e[0x31] = k;
                g_GameplayPhase = k;
            }
            if (tomba->y >= -0x10FF) {
                Snap_abb0(tomba, 0x1B34, 0x279B);
            }
        }
        break;
    case 5:
        if (tomba->x >= 0x3480) {
            if (tomba->y >= -0xF13 && f == 0) {
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x809;
            }
            if (tomba->y < -0x4000) {
                tomba->y = -0x4000;
            }
            Snap_abb0(tomba, 0x3480, 0x1040);
        }
        break;
    case 0x25:
        if (tomba->x < 0x1DBC) {
            if (tomba->y < -0x1450 && f == 0) {
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x816;
            }
            Snap_abb0(tomba, 0x1DBB, 0x2ACA);
        }
        break;
    case 0x23:
        if (tomba->x >= 0x332D) {
            if (f1 == 0) {
                g_GameplayPhase = 9;
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x811;
            }
            tomba->unk182 = 0;
            tomba->speed = 0;
        }
        break;
    }
    return g_WarpRequested;
}

u8 f_CheckTempleSection9Exits(Tomba *tomba)
{
    u8 *g = g_SceneState;
    s32 f = tomba->forceUpdate;

    f |= (s8)g[5];
    f |= g[0x31];
    switch (tomba->zone) {
    case 4:
    case 5:
        if (tomba->x < 0x3472) {
            if (tomba->y >= -0xF13 && f == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x802;
            }
            if (tomba->y < -0x4000) {
                tomba->y = -0x4000;
            }
            tomba->x = 0x3471;
            tomba->z = 0x1043;
            f_ResetTombaControlState(tomba);
        }
        break;
    case 0x14:
        if (tomba->z >= 0x1153 && tomba->y >= -0x22CD) {
            if (f == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x812;
            }
            tomba->x = 0x3680;
            tomba->z = 0x1167;
            f_ResetTombaControlState(tomba);
        }
        break;
    }
    return g_WarpRequested;
}

s32 f_CheckTempleInsideExits(Tomba *tomba) {
    s8 *g = (s8 *)g_SceneState;
    s32 b;
    s32 c;
    s32 x;
    c = g[5];
    c |= (u8)g[0x31];
    b = c;
    x = tomba->forceUpdate;
    c |= x;
    switch (tomba->zone) {
    case 1:
        if (tomba->x >= 0x1A4A) {
            if (tomba->y >= -0x1553 && c == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x804;
            }
            tomba->x = 0x1A4A;
            tomba->z = 0x2962;
            f_ResetTombaControlState(tomba);
        }
        break;
    case 0x14:
        if (tomba->z < 0x11DE) {
            if (tomba->y >= -0x22CD) {
                if (c == 0) {
                    g[0x31] = 7;
                    S16_AT(g, 0x32) = 0x80D;
                }
                tomba->x = 0x3680;
                tomba->z = 0x11DD;
                f_ResetTombaControlState(tomba);
            }
        }
        break;
    case 0x23:
        if (tomba->x < 0x320E && tomba->y >= -0x1643) {
            if (b == 0) {
                g_GameplayPhase = 9;
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x803;
            }
            tomba->unk182 = 0;
            tomba->speed = 0;
        }
        break;
    case 0x25:
        if (tomba->x >= 0x1D9B) {
            if (tomba->y >= -0x1553 && c == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x805;
            }
            tomba->x = 0x1D9B;
            tomba->z = 0x2B08;
            f_ResetTombaControlState(tomba);
        }
        break;
    }
    return g_WarpRequested;
}

extern u8 g_AreaSection;
u8 f_CheckTempleSection9Exits(Tomba *a);
void f_CheckTempleAreaExits(Tomba *tomba)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 || tomba->flags == 2) {
        return;
    }
    if (g_AreaSection < 9) {
        if (f_CheckTempleOutsideExits(tomba) != 0) {
            g_ScriptedInteractionMode = 2;
            if (g_GameplayPhase == 9) {
                g[7] = 4;
            } else {
                g[7] = 2;
            }
        }
    } else if (g_AreaSection < 0x10) {
        if (((s32 (*)(u8 *))f_CheckTempleSection9Exits)(tomba) != 0) {
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
        }
    } else {
        if (f_CheckTempleInsideExits(tomba) != 0) {
            g_ScriptedInteractionMode = 2;
            if (g_GameplayPhase == 9) {
                g[7] = 4;
            } else {
                g[7] = 2;
            }
        }
    }
}

typedef struct { u16 x, y, z; } PoolPt;
extern u16 D_1F8001A8;
extern u16 D_1F800194;
extern s16 D_1F800196;
extern u16 g_GroundYaw_u16_2;
extern u16 g_GroundPitch_u16;
extern PoolPt D_801418BC[];
void f_HurtTombaByTempleHazardPoints(Tomba *tomba) {
    s32 i;
    PoolPt *p;
    s16 dx;
    s16 dz;

    if (tomba->zone >= 3) {
        return;
    }
    for (i = 0; i < 3; i++) {
        dx = tomba->x - D_801418BC[i].x;
        dz = tomba->z - D_801418BC[i].z;
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= tomba->radius + 0x28 &&
            (u16)(tomba->heightOffset + (tomba->y - D_801418BC[i].y + 0x50)) <= tomba->height + 0x50) {
            if (tomba->velY < 0 && f_CanTombaTakeDamage(tomba) != 0) {
                tomba->hitAngle = ratan2(-dz, dx) >> 4;
                f_ApplyTombaEnvironmentalDamage(tomba, 1);
            }
            return;
        }
    }
}

extern s16 g_WaterHeight_s16;
extern s16 g_GroundHeight_s16;
extern u8 g_TimeStopped;
extern u8 g_TombaSupportTransitionClass_s8Array;
/* f_DropTombaFromCeiling, inlined */
static inline void f_DropTombaFromCeiling_inl(Tomba *tomba) {
    if (f_ResolveAreaPlaneSurfaceAnglesAtHeight(tomba, tomba->y) != 0) {
        g_WaterHeight_s16 = g_GroundHeight_s16;
    }
    if (g_ScriptedInteractionMode == 0) {
        tomba->state = 1;
    }
    if (tomba->subState == 0x2A) {
        tomba->swimming = 1;
        return;
    }
    if (tomba->interaction != 0 && tomba->subState == 3) {
        tomba->onGround = 1;
        tomba->swimming = 1;
    } else {
        if (tomba->unk144 == 1) {
            tomba->unk144 = 0;
        }
        if (tomba->subState == 6) {
            tomba->subState = 0x32;
            tomba->moveSide = (tomba->moveSide & 1) | 2;
        } else {
            tomba->subState = 0x1D;
            tomba->step = 0;
        }
    }
    tomba->subStep = 0;
    if (tomba->supportState != 0 || tomba->airState == 0) {
        tomba->velY = 0;
    }
    tomba->airState = 0;
}
void f_HandleTempleTerrainHazards(Tomba *tomba) {
    s8 *g;
    s16 v[6]; /* unused: retail's frame has the 16 bytes */
    s32 k;

    if (g_TimeStopped != 0) {
        return;
    }
    g = g_SceneState_s8Array;
    if (g[5] != 0) {
        return;
    }
    if (tomba->flags == 2) {
        return;
    }
    if (tomba->swimming != 0 && (tomba->state != 1 || tomba->subState >= 2)) {
        return;
    }
    f_HurtTombaByTempleHazardPoints(tomba);
    k = tomba->groundFlags & 0xF00;
    if (!(tomba->groundFlags & 0x8000)) {
        return;
    }
    g[0x16] = 0;
    if (k == 0x100 || k == 0x200) {
        if (tomba->state == 2) {
            return;
        }
        if (tomba->airState & 1) {
            return;
        }
        if (tomba->appearanceFlags & 0x100) {
            if (tomba->supportState == 4 && g_TombaSupportTransitionClass_s8Array != 0) {
                return;
            }
            if (tomba->subState == 0x2C) {
                return;
            }
            f_DropTombaFromCeiling_inl(tomba);
            return;
        }
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        tomba->flags = 3;
        tomba->groundFlags = 0;
        tomba->state = 2;
        tomba->subState = 4;
        tomba->step = 0;
        tomba->subStep = 0;
    } else if (k == 0x700) {
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        tomba->flags = 3;
        tomba->state = 2;
        tomba->subState = 5;
        tomba->step = 0;
        tomba->subStep = 0;
    }
}

extern s32 g_ContactAngle_s32;
extern s32 D_1F800098;
/* Resolves Tomba's contact with an interactive cylindrical actor part, including radial bounds, vertical
 * support, side classification, and actor interaction state. */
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
    g_ContactAngle_s32 = ang;
    /* From the side: push him out. */
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
        tomba->x = m + (U16_AT(c, 0x2C) + o);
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

s32 f_TestObjectCylinderContact(Tomba *tomba, Actor *actor)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s16 lim;
    s32 k;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return -1;
    }
    dy = tomba->y - actor->y;
    bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = actor->height - bh + (tomba->height - ah);
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (tomba->airState & 1) {
            return -1;
        }
        POS_Y(tomba) = (actor->y + f) << 16;
        f_ApplyTombaSupportedContactState(tomba);
        return 2;
    }
    if (tomba->x > actor->x) {
        dx = 0x50;
    } else {
        dx = 0xA0;
    }
    if (dy < dx) {
        if (tomba->velY < 0) {
            tomba->velY = 0;
        }
        if ((s16)r < tomba->radius + actor->radius - 0x32 && actor->onGround == 0) {
            tomba->y = actor->y - tomba->heightOffset;
            f_ApplyTombaSupportedContactState(tomba);
            if (tomba->health == 0) {
                return 2;
            }
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
                actor->animation = 2;
            }
            f_ClearTombaInteractionState(tomba);
            tomba->state = 4;
            tomba->supportState = 0;
            tomba->subState = 0x21;
            tomba->step = 0;
            tomba->subStep = 0;
            f_SetTombaAnimationIfChanged(tomba, 4, 3);
            if (tomba->x > actor->x) {
                actor->onGround = 3;
            } else {
                actor->onGround = 2;
            }
        }
        return 2;
    }
    if (tomba->radius + actor->radius - (s16)r < (k = e - dy)) {
        if (!(tomba->flags & 4)) {
            s32 m = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
            s32 t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
            tomba->x = actor->x + m;
            tomba->z = actor->z - (t >> 12);
        }
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        return 1;
    }
    if (tomba->airState & 1) {
        return -1;
    }
    POS_Y(tomba) = (actor->y + f) << 16;
    f_ApplyTombaSupportedContactState(tomba);
    return 2;
}

s32 f_LandTombaOnObjectAnyHeight(Tomba *tomba, Actor *actor)
{
    s16 dx, dz;
    u16 d;
    s16 dy;
    u16 hh;
    s16 oy;

    if (tomba->airState & 1) {
        return -1;
    }
    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    d = SquareRoot0(dx * dx + dz * dz);
    if (tomba->radius + actor->radius < d) {
        return -1;
    }
    dy = tomba->y - actor->y;
    hh = actor->heightOffset + tomba->heightOffset;
    if ((u16)(dy + hh) > tomba->height + actor->height) {
        return -1;
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (actor->height - actor->heightOffset) + (tomba->height - tomba->heightOffset);
    }
    g_ContactAngle = ratan2(-dz, dx);
    actor->onGround = 1;
    POS_Y(tomba) = (actor->y + oy) << 16;
    f_ApplyTombaSupportedContactState(tomba);
    return 2;
}

void f_TestModelPartCylinderContact(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx;
    s16 dz;
    s16 dy;
    s16 h;
    s16 k;

    if (tomba->airState & 1) {
        return;
    }
    dx = tomba->x - *(u16 *)(c + 0x2C);
    dz = tomba->z - *(u16 *)(c + 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + actor->radius) {
        return;
    }
    dy = tomba->y - *(u16 *)(c + 0x30);
    h = actor->heightOffset + tomba->heightOffset;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return;
    }
    if (dy < 0) {
        k = -h;
    } else {
        k = (actor->height - actor->heightOffset) + (tomba->height - tomba->heightOffset);
    }
    g_ContactAngle = ratan2(-dz, dx);
    actor->onGround = 1;
    POS_Y(tomba) = (*(s16 *)(c + 0x30) + k) << 16;
    f_ApplyTombaSupportedContactState(tomba);
}

void f_PushTombaOutOfObjectAtFixedZ(Tomba *tomba, Actor *actor)
{
    s16 dx = tomba->x - actor->x;
    s16 dz = tomba->z - 0x1040;

    if ((u16)SquareRoot0(dx * dx + dz * dz) <= tomba->radius + actor->radius
        && (u16)(tomba->y - actor->y + (tomba->heightOffset + actor->heightOffset)) <= tomba->height + actor->height) {
        g_ContactAngle = ratan2(-dz, dx);
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        if (!(tomba->flags & 4)) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
            tomba->x = (s16) (actor->x + temp_s0);
            tomba->z = (s16) (0x1040 - (temp_lo >> 0xC));
        }
    }
}

extern u8 g_Tomba[];
void f_HandleAttackOnObjectAtFixedZ(Actor *actor, Actor *other)
{
    Tomba *tomba = g_Tomba;
    s16 dx = actor->x - other->x;
    s16 dz = actor->z - 0x1040;
    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 y;

    if (actor->radius + other->radius < d) {
        return;
    }
    y = actor->y - other->y + (actor->heightOffset + other->heightOffset);
    if (y > actor->height + other->height) {
        return;
    }
    if (tomba->state != 1) {
        return;
    }
    if (other->flags == 1 && !(actor->animation & 1)) {
        other->hitAngle = 1;
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        g_ScriptedInteractionMode = 2;
        g_Tomba[0] |= 4;
        return;
    }
    f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
}

extern s32 SquareRoot0();
extern s32 ratan2();
s32 f_ClassifyTombaPartContactSide(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dx = tomba->x - U16_AT(c, 0x2C);
    s16 dz = tomba->z - U16_AT(c, 0x34);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 y0;
    s16 t;
    s32 ang;

    if ((u16)d > tomba->radius + actor->radius) {
        return -1;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    h = actor->heightOffset + tomba->heightOffset;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return -1;
    }
    ang = ratan2(-dz, dx);
    e = tomba->radius + actor->radius - d;
    y0 = dy;
    g_ContactAngle = ang;
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (actor->height - actor->heightOffset) + (tomba->height - tomba->heightOffset);
    }
    t = h - dy;
    if (y0 < -(tomba->heightOffset / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    return 3;
}

static inline void push_inl(Tomba *tomba, Actor *actor) {
    s32 s = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
    s32 c = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
    tomba->x = actor->x + s;
    tomba->z = actor->z - (c >> 12);
}
static inline s32 near_inl(Tomba *tomba, u8 *p) {
    s16 dx = tomba->x - U16_AT(p, 0x2C);
    s16 dz = tomba->z - U16_AT(p, 0x34);

    if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + 0x64) {
        return 0;
    }
    if ((u16)((tomba->y - U16_AT(p, 0x30)) + (u16)(tomba->heightOffset + 0x32)) > tomba->height + 0x64) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
void f_HandleTombaTemplePigContact(Tomba *tomba, Actor *actor) {
    s32 r;

    if (tomba->health == 0) {
        return;
    }
    if (actor->unkBF != 0) {
        return;
    }
    if (actor->subtype & 0x80) {
        r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
        if (r < 0) {
            return;
        }
    } else {
        r = f_ClassifyTombaPartContactSide(tomba, actor, AS_S32(actor->parts[0]));
        if (r < 0) {
            if (tomba->appearanceFlags & 0x200) {
                return;
            }
            if (g_ScriptedInteractionMode != 0) {
                return;
            }
            if (tomba->flags & 6) {
                return;
            }
            if ((u32)(actor->animation - 1) >= 2) {
                return;
            }
            if (near_inl(tomba, actor->parts[5]) == 0) {
                return;
            }
            if (actor->animation == 1 || tomba->health == 1) {
                goto tail;
            }
            if (actor->animation == 2) {
                actor->animation = 3;
                tomba->flags = 2;
                actor->flags = 2;
                tomba->subState = 0x18;
                tomba->step = 0;
                tomba->subStep = 0;
            }
            return;
        }
    }
    switch (tomba->unk144) {
    case 1:
        if (!(actor->flags & 0x18) && r < 2) {
            if (actor->subtype & 0x80) {
                f_StartActorImpactOrTombaRebound(actor, -0x7FFF, 3, 0x1C);
            } else if (actor->behaviour != 0) {
                f_StartActorImpactOrTombaRebound(actor, -0x7FF7, 3, 0x1C);
            }
            return;
        }
        goto def;
    case 2:
        if (!(actor->flags & 0xA)) {
            return;
        }
        if (tomba->appearanceFlags & 0x200) {
            return;
        }
        if (tomba->flags & 4) {
            return;
        }
        push_inl(tomba, actor);
        return;
    default:
    def:
        if (tomba->appearanceFlags & 0x200) {
            return;
        }
        if (!(tomba->flags & 4)) {
            push_inl(tomba, actor);
        }
    tail:
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        break;
    }
}

extern u8 D_1F800253;
static inline s32 c90c_chk(Tomba *tomba, u8 *c)
{
    s16 dx, dz;
    u16 r;

    dx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + 40) {
        return 0;
    }
    {
        s32 dy = AS_U16(tomba->y) - U16_AT(c, 0x30);
        s32 hh = AS_U16(tomba->heightOffset) + 25;
        if ((u16)(dy + hh) > tomba->height + 50) {
            return 0;
        }
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
s32 f_HandleTombaSpikedShellContact(Tomba *tomba, Actor *actor)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;

    if (c90c_chk(tomba, actor->parts[3])) {
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
        return 1;
    }
    dx = AS_U16(tomba->x) - AS_U16(actor->x);
    dz = AS_U16(tomba->z) - AS_U16(actor->z);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return 0;
    }
    dy = AS_U16(tomba->y) - AS_U16(actor->y);
    ah = AS_U16(tomba->heightOffset); bh = AS_U16(actor->heightOffset); h = ah + bh;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = AS_U16(actor->height) - bh + (AS_U16(tomba->height) - ah);
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (tomba->airState & 1) {
            return 0;
        }
    } else if (tomba->radius + actor->radius - (s16)r < e - dy) {
        if (!(tomba->flags & 4)) {
            s32 m = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
            s32 t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
            tomba->x = AS_U16(actor->x) + m;
            tomba->z = AS_U16(actor->z) - (t >> 12);
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            return 0;
        }
        tomba->onGround = 1;
        {
            s32 by = actor->y;
            tomba->velY = 0;
            POS_Y(tomba) = (by + f) << 16;
        }
        actor->onGround = 1;
        if (tomba->state < 2) {
            if (tomba->subState != 0x18) {
                tomba->onGround = 1;
                tomba->airState = 0;
                tomba->unk50 = 0;
                tomba->unk148 = 0;
                tomba->subState = 0x18;
                tomba->step = 0xE;
                tomba->subStep = 0;
            }
        } else {
            f_ApplyTombaSupportedContactState(tomba);
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        {
            s32 by = actor->y;
            D_1F800253 = 4;
            POS_Y(tomba) = (by + f) << 16;
        }
        if (tomba->airState == 1) {
            if (tomba->velY < 0) {
                tomba->velY = 0;
            }
        }
    }
    tomba->hitAngle = g_ContactAngle >> 4;
    f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
    return 3;
}

void f_HandleTombaReboundEnemyContact(Tomba *tomba, Actor *actor)
{
    s32 r;

    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
    if (r < 0) {
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        if (AS_S16(tomba->appearanceFlags) & 0x8000) {
            f_ResolveTombaRadialContactAndSide(tomba, actor);
            return;
        }
        f_StartActorImpactOrTombaRebound(actor, -0x7FFC, 0x10, 0x1E);
        return;
    }
    if (!(tomba->flags & 4)) {
        s32 temp_s0 = (s32) (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
        tomba->x = (s16) (AS_U16(actor->x) + temp_s0);
        tomba->z = (s16) (AS_U16(actor->z) - (temp_lo >> 0xC));
    }
    tomba->unk60 = 1;
    tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
}

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern s32 f_TestWrappedAngleSide();
extern s32 f_PlaySoundEffect();
extern s32 f_SpawnTombaTerrainContactEffect();
/* Tomba against an actor of type 33: from the side he is stopped, from above he bounces on it. */
void f_LandTombaOnFloatingObject(Tomba *tomba, Actor *actor)
{
    s16 dx, dz, dy, oy, hh, pen, ady;
    u16 r;
    s32 t;
    s32 v;
    s32 an;
    s32 sa;

    /* how far, sideways and up or down */
    dx = AS_U16(tomba->x) - AS_U16(actor->x);
    dz = AS_U16(tomba->z) - AS_U16(actor->z);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return;
    }
    dy = AS_U16(tomba->y) - AS_U16(actor->y);
    {
    u16 bh = AS_U16(actor->heightOffset);
    u16 ah = AS_U16(tomba->heightOffset);
    do {
        hh = bh + ah;
    } while (0);
    ady = dy;
    { register s32 s __asm__("$4"); s = (u16)(dy + hh);
    if (s > (s16)(AS_U16(tomba->height)) + actor->height) { return; } }
    if (0) {
        return;
    }
    /* how much they overlap up or down, and to which side */
    if (dy < 0) {
        ady = -dy;
        pen = hh;
        oy = -hh;
    } else {
        pen = (AS_U16(actor->height) - bh) + (AS_U16(tomba->height) - ah);
        oy = pen;
    }
    }
    g_ContactAngle = ratan2(-dz, dx);
    /* clearly from above */
    if (oy < 0 && pen - ady < 0x28) {
        goto vertical;
    }
    /* from the side: the overlap is smaller there */
    if (tomba->radius + actor->radius - (s16)r < pen - ady) {
        if (pen - ady >= 0x92) {
            tomba->unk60 = 1;
        }
        v = f_TestWrappedAngleSide(*(s16 *)&g_ContactAngle, tomba->planeYaw, 1) + 2;
        tomba->contactSide = v;
        if (tomba->flags & 4) {
            return;
        }
        /* put him at its edge, along his plane */
        if (v & 1) {
            an = AS_U16(tomba->planeYaw);
        } else {
            an = AS_U16(tomba->planeYaw) + 0x800;
        }
        if (actor->subtype == 5) {
            sa = an << 16;
            sa >>= 16;
            dx = (u32)(rcos(sa) * (tomba->radius + actor->radius - 6)) >> 12;
            dz = (u32)(rsin(sa) * (tomba->radius + actor->radius - 6)) >> 12;
        } else {
            sa = an << 16;
            sa >>= 16;
            dx = (u32)(rcos(sa) * (tomba->radius + actor->radius)) >> 12;
            dz = (u32)(rsin(sa) * (tomba->radius + actor->radius)) >> 12;
        }
        tomba->x = AS_U16(actor->x) + dx;
        tomba->z = AS_U16(actor->z) - dz;
        return;
    }
vertical:
    POS_Y(tomba) = (actor->y + oy) << 16;
    /* from above or below: put him on it */
    if (tomba->airState & 1) {
        return;
    }
    tomba->speed = (s16)AS_U16(tomba->speed) >> 1;
    /* with animation 0xE5 (coming down hard) he goes through it after three touches */
    if (tomba->animation == 0xE5) {
        if (AS_S8(actor->onGround) < 2) {
            actor->onGround = 2;
            return;
        }
        if (actor->onGround < 2) {
            return;
        }
        if (++AS_S8(actor->onGround) < 4) {
            return;
        }
        f_ApplyTombaSupportedContactState(tomba);
        tomba->subState = 2;
        tomba->step = 1;
        tomba->subStep = 0;
        tomba->airState = 1;
        tomba->unk144 = 0;
        tomba->onGround = 0;
        /* he comes out jumping */
        f_PlaySoundEffect(0x1D, 0, 0);
        tomba->rotZ = 0;
        f_SetTombaAnimationIfChanged(tomba, 0x13, 2);
        if (tomba->swimming == 0) {
            f_SpawnTombaTerrainContactEffect(tomba, POS(tomba), 0);
        } else {
            tomba->swimming = 0;
        }
        f_PlaySoundEffect(0xD, -6, 0);
        return;
    }
    actor->onGround = 1;
    tomba->onGround = 1;
    /* otherwise he bounces */
    if (tomba->state < 2) {
        if (tomba->subState == 0x18) {
            return;
        }
        if (tomba->subState == 0x17 && tomba->velY < 0) {
            return;
        }
        tomba->velY = -0x4000;
        tomba->airState = 0;
        tomba->unk50 = 0;
        tomba->unk148 = 0;
        tomba->subState = 0x18;
        tomba->step = 0xF;
        tomba->subStep = 0;
        return;
    }
    f_ApplyTombaSupportedContactState(tomba);
}

typedef struct { u8 pad[0x17E]; u16 f17E; } TS;
extern s32 f_TestActorCylinderOverlap();
extern s32 f_ResolveTombaRadialContactAndSide();
#define PUSH(ang) \
    { \
        s32 px = (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12; \
        s32 pz = rsin(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80)); \
        S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + px; \
        S16_AT(a, 0x36) = U16_AT(b, 0x36) - (pz >> 12); \
    }
#define LIFTTAIL(top, max, tail) \
    { \
        s32 t = (top); \
        s32 cur; \
        s32 d; \
        s32 y = S16_AT(a, 0x32); \
        cur = U16_AT(a, 0x32); \
        if (y < (s16)t) { \
            d = t - cur; \
            t = d; \
            d <<= 16; d >>= 16; \
            if (d > (max)) { \
                t = (max); \
            } \
            S16_AT(a, 0x32) = cur + t; \
            d = 0; \
            D_1F800253 = 4; \
            if (a[0x145] == 1) { \
                tail; \
            } \
        } \
    }
/* Tomba against the harmful actors of type 90; the kind says the shape. With the clothes of bit 0x100 he is
 * not hurt and can stand on them. */
void f_ResolveObjectContact(u8 *a, u8 *b)
{
    s16 dx, dz;
    s32 dy;
    s32 va, vb;
    s32 k;

    switch (b[3]) {
    case 0: /* kinds 0 and 5: solid only with time stopped */
    case 5:
        if (g_TimeStopped != 0) {
            f_ResolveTombaSolidCylinderContact(a, b);
        }
        break;
    case 1: /* kind 1: harmless with time stopped */
        if (g_TimeStopped != 0) {
            break;
        }
        dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
        dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
        if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
            break;
        }
        dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
        /* only the vertical test changes with the clothes */
        if (U16_AT(a, 0x17E) & 0x100) {
            dy += U16_AT(a, 0x84) + U16_AT(b, 0x84);
            if ((dy & 0xFFFF) > S16_AT(a, 0x86) + S16_AT(b, 0x84)) {
                break;
            }
        } else {
            dy += U16_AT(a, 0x84) + U16_AT(b, 0x84);
            if ((dy & 0xFFFF) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
                break;
            }
        }
        g_ContactAngle = ratan2(-dz, dx);
        /* without them: push him, and hurt him unless he cannot be hurt */
        if (!(((TS *)a)->f17E & 0x100)) {
            if (!(a[0] & 4)) {
                PUSH(g_ContactAngle);
            }
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = g_ContactAngle;
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            S16_AT(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        } else {
            /* with them: he is lifted on top and slows down */
            if (a[0x164] != 0) {
                break;
            }
            S16_AT(a, 0x44) = S16_AT(a, 0x44) >> 1;
            LIFTTAIL(U16_AT(b, 0x32) + (U16_AT(a, 0x86) - U16_AT(a, 0x84)), 6, S16_AT(a, 0x4A) += 0x200);
        }
        break;
    case 2: /* kind 2: a cylinder that pushes him backwards */
        if (g_TimeStopped != 0) {
            break;
        }
        if (a[0x181] != 0) {
            break;
        }
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            break;
        }
        a[0x5F] = 2;
        PUSH(S16_AT(a, 0x140) + 0x800);
        if (!(U16_AT(a, 0x17E) & 0x100)) {
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = g_ContactAngle;
            a[0] = 3;
            a[4] = 2;
            a[5] = 2;
            a[6] = 0;
            S16_AT(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        } else {
            LIFTTAIL(U16_AT(b, 0x32) + (U16_AT(a, 0x86) - U16_AT(a, 0x84)) + (U16_AT(b, 0x86) - U16_AT(b, 0x84)), 0x10, S16_AT(a, 0x4A) = 0);
        }
        break;
    case 3: /* kind 3: he is moved to its side */
        if (g_TimeStopped != 0) {
            break;
        }
        if (a[0x181] != 0) {
            break;
        }
        if (f_ResolveTombaRadialContactAndSide(a, b) == 0) {
            break;
        }
        if (U16_AT(a, 0x17E) & 0x100) {
            if (a[0x164] != 0) {
                break;
            }
            S16_AT(a, 0x44) = S16_AT(a, 0x44) >> 1;
            LIFTTAIL(U16_AT(b, 0x32) + (U16_AT(a, 0x86) - U16_AT(a, 0x84)) + (U16_AT(b, 0x86) - U16_AT(b, 0x84)), 0x10, S16_AT(a, 0x4A) = 0);
        } else {
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = g_ContactAngle;
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            S16_AT(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        }
        break;
    case 4: /* kind 4: as 1, with a cylinder */
        if (g_TimeStopped != 0) {
            break;
        }
        if (a[0x181] != 0) {
            break;
        }
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            break;
        }
        if (!(U16_AT(a, 0x17E) & 0x100)) {
            if (!(a[0] & 4)) {
                PUSH(g_ContactAngle);
            }
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = g_ContactAngle;
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            S16_AT(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        } else {
            if (a[0x164] != 0) {
                break;
            }
            S16_AT(a, 0x44) = S16_AT(a, 0x44) >> 1;
            LIFTTAIL(U16_AT(b, 0x32) + (U16_AT(a, 0x86) - U16_AT(a, 0x84)) + (U16_AT(b, 0x86) - U16_AT(b, 0x84)), 6, S16_AT(a, 0x4A) += 0x200);
        }
        break;
    }
}

extern s32 D_1F800088;
extern s32 D_1F80008C_s32;
extern u8 *D_1F800084_u8Ptr;
extern u8 *D_1F800080_u8Ptr;
void f_TestTombaHandReachesPart(u8 *a, u8 *b) {
    u8 *c;
    s16 dx;
    s16 dz;
    s32 r;

    c = *(u8 **)(b + 0xC0);
    dx = U16_AT(a, 0x14C) - U16_AT(c, 0x2C);
    dz = U16_AT(a, 0x150) - U16_AT(c, 0x34);
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > S16_AT(b, 0x80) + D_1F800088) {
        r = 0;
    } else if ((u16)(U16_AT(a, 0x14E) - U16_AT(c, 0x30) + (U16_AT(b, 0x84) + U16_AT(a, 0x68))) > S16_AT(b, 0x86) + S16_AT(a, 0x68) * 2) {
        r = 0;
    } else {
        { s32 v = ratan2(-dz, dx);
        r = 1;
        D_1F80008C_s32 = v; }
        { u16 p = U16_AT(a, 0x32); u16 q = U16_AT(c, 0x30);
        D_1F800084_u8Ptr = c;
        S16_AT(a, 0x156) = p - q; }
    }
    if (r) {
        u16 t;
        S16_AT(a, 0x156) = 0;
        t = U16_AT(b, 0x80);
        a[0x164] = 2;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount_u8 = 0;
        S16_AT(a, 0x152) = t;
    }
}

void f_HandleAttackPushedOutOfObject(Actor *actor, Actor *other)
{
    u8 *t = (u8 *)&actor->unk60;
    u16 h = other->height;

    other->height = other->heightOffset * 2 + 0x46;
    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        other->height = h;
        return;
    }
    other->height = h;
    if (actor->contactSide == 0x10) {
        switch (actor->animation >> 1) {
        case 0:
        case 1: {
            s32 temp_s0 = (s32) (rcos(*(s16 *)(t + 8) + 0x800) * (actor->radius + other->radius)) >> 0xC;
            s32 temp_lo = rsin(*(s16 *)(t + 8) + 0x800) * (actor->radius + other->radius);
            actor->x = (s16) (other->x + temp_s0);
            actor->z = (s16) (other->z - (temp_lo >> 0xC));
            actor->y = other->y + actor->heightOffset;
            break;
        }
        case 2:
        case 3:
            actor->x = other->x;
            actor->z = other->z;
            actor->y = actor->heightOffset + (other->y + (other->height - other->heightOffset));
            break;
        }
    }
    {
        s32 r = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0x200);

        other->hitAngle = 1;
        if (!(r & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
    }
}

extern u16 D_1F80008C;
extern u16 D_1F80018E_u16;
extern u16 D_1F80018C_u16;
void f_HandleTombaPushableContact(Tomba *tomba, Actor *actor)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
            return;
        }
        k = g_ContactAngle_u16 + 0x800;
        goto near;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) == 0) {
        return;
    }
    k = g_ContactAngle_u16 + 0x800;
    actor->hitAngle = 1;
    if (g_ScriptedInteractionMode == 0) {
        m = AS_U16(tomba->planeYaw) - 0x400;
        g = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E_u16 = 0x4100;
            D_1F80018C_u16 = AS_U16(tomba->planeYaw) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = AS_U16(tomba->planeYaw) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C_u16 = c;
                D_1F80018E_u16 = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (D_1F80008C > tomba->radius + actor->radius + 0x50) {
        return;
    }
    actor->hitAngle = 2;
near:
    if (tomba->radius + actor->radius < D_1F80008C) {
        return;
    }
    x = (rcos((s16)k) * (tomba->radius + actor->radius)) >> 12;
    y = (rsin((s16)k) * (tomba->radius + actor->radius)) >> 12;
    tomba->x = AS_U16(actor->x) + x;
    tomba->z = AS_U16(actor->z) - y;
}

extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *f_FindConfiguredItemUseTargetInArea(void) {
    u8 **pp;
    u8 **qq;
    Actor *p;
    Tomba *tomba = g_Tomba;
    pp = g_ActorListAPrevious;
    D_1F800080_u8Ptr = 0;
    for (g_ActorLoopCount_u8 = g_ActorListAPreviousCount; g_ActorLoopCount_u8 != 0;) {
        p = *pp++;
        g_ActorLoopCount_u8--;
        if ((p->flags & 1) && p->allocClass == 9 && p->variant == 0x17 &&
            f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 2) != 0) {
            D_1F800080_u8Ptr = p;
            g_ActorLoopCount_u8 = 0;
            p->hitAngle = 2;
        }
    }
    if (D_1F800080_u8Ptr != 0) {
        return D_1F800080_u8Ptr;
    }
    {
        qq = g_ActorListBPrevious;
        for (g_ActorLoopCount_u8 = g_ActorListBPreviousCount; g_ActorLoopCount_u8 != 0;) {
            p = *qq++;
            g_ActorLoopCount_u8--;
            if (p->flags & 1) {
                if (p->variant == 0x32) {
                    if (f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius) != 0) {
                        g_ActorLoopCount_u8 = 0;
                        D_1F800080_u8Ptr = p;
                        p->hitAngle = 2;
                    }
                } else if (p->variant == 0x4E) {
                    if (p->behaviour == 1) {
                        g_ActorLoopCount_u8 = 0;
                        D_1F800080_u8Ptr = p;
                    }
                }
            }
        }
    }
    return D_1F800080_u8Ptr;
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
extern s16 g_ActorListBCount_s16;
extern u8 **g_ActorListB;
extern s32 f_ResolveActorPairCylinderContactClass();
void f_DispatchTombaObjectContacts(void)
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
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 12:
                    case 31:
                        f_ResolveActorPairContactMode1(a, b);
                        break;
                    case 0x54:
                        if (f_ResolveActorPairCylinderContactClass(a, b, 4) == 2) {
                            a->onGround = 1;
                        }
                        break;
                    }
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

extern u8 g_MermaidScaleItem;
void f_DispatchTombaEnemyContacts(Tomba *tomba) {
    Actor *b;
    u8 **p;
    s32 r;
    s32 q;

    p = g_ActorListA;
    for (g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16; g_ActorLoopCount_u8 != 0;) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (!(b->flags & 1)) continue;
        if (b->allocClass == 9) {
            f_HandleTombaPushableContact(tomba, b);
            continue;
        }
        switch (b->variant) {
        case 11:
            f_HandleTombaPushableContactUnlessHurt(tomba, b);
            break;
        case 8:
            f_ResolveTombaType8ActorContact(tomba, b);
            break;
        case 42:
            f_HandleTombaReboundEnemyContact(tomba, b);
            break;
        case 95:
            f_HandleTombaTemplePigContact(tomba, b);
            break;
        case 96:
            f_HandleTombaSpikedShellContact(tomba, b);
            break;
        case 91:
            if (f_TestActorCylinderOverlap(tomba, b) == 0) break;
            if (b->subtype == 0 || g_MermaidScaleItem == 0) {
                tomba->hitAngle = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(tomba, b, 1, 0);
                b->flags = 2;
                b->state = 2;
                b->subState = 2;
                b->step = 0;
            } else {
                b->flags = 2;
                b->state = 2;
                b->subState = 2;
                b->step = 0;
            }
            break;
        case 94:
            r = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
            if (r < 0) break;
            if (b->behaviour != 0) {
                if (tomba->appearanceFlags & 0x200) break;
                b->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), b->unk60, 1) + 2;
                tomba->hitAngle = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(tomba, b, 1, 0);
            } else {
                b->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), b->unk60, 1) + 2;
                f_ResolveTombaActorImpactResponse(tomba, b, r, 1);
            }
            break;
        case 92:
            q = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
            if (q < 0) break;
            b->hitAngle = (g_ContactAngle + 0x800) >> 4;
            if (f_ResolveTombaActorImpactResponse(tomba, b, q, 1) == 1) break;
            b->flags = 2;
            b->state = 2;
            b->subState = 2;
            b->step = 0;
            break;
        case 38:
            f_ResolveTombaConfiguredActorContact(tomba, b, 0);
            break;
        case 80:
        case 86:
            f_ResolveTombaConfiguredActorContact(tomba, b, 0);
            break;
        }
    }
}

void f_DispatchTombaSceneryContacts(Tomba *tomba) {
    Actor *b;
    u8 **p;
    s16 dx;
    s16 dz;

    p = g_ActorListB;
    for (g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16; g_ActorLoopCount_u8 != 0;) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (!(b->flags & 1)) continue;
        switch (b->variant) {
        case 3:
            f_ResolveTombaInteractiveCylinderContact(tomba, b, AS_S32(b->parts[0]));
            break;
        case 14:
        case 15:
        case 57:
            f_ArmTombaFacingInteraction44(tomba, b);
            break;
        case 12:
            f_ResolveTombaPlaneTransitionActorContact(tomba, b);
            break;
        case 80:
            if (f_ResolveTombaType12ActorContact(tomba, b) == 1) {
                b->contactSide = 3 - (tomba->contactSide & 1);
            }
            break;
        case 33:
            f_LandTombaOnFloatingObject(tomba, b);
            break;
        case 77:
            f_TestObjectCylinderContact(tomba, b);
            break;
        case 31:
            f_MarkActorOnTombaRadialContact(tomba, b);
            break;
        case 101:
            f_ResolveTombaType65ActorContact(tomba, b);
            break;
        case 79:
            if (b->subtype == 2) goto c24;
        case 50:
        case 89:
            f_ArmTombaFacingInteraction45(tomba, b);
            break;
        case 24:
        c24:
            f_TestAndMarkTombaActorCylinderOverlap(tomba, b);
            break;
        case 18:
        case 78:
        case 84:
        case 88:
            f_ResolveTombaType12ActorContact(tomba, b);
            break;
        case 82:
            f_LandTombaOnObjectAnyHeight(tomba, b);
            break;
        case 103:
            dx = tomba->x - b->x;
            dz = tomba->z - b->z;
            if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > tomba->radius + 0xC8) break;
            if ((u16)(tomba->heightOffset + (tomba->y - b->y + 0x140)) > tomba->height + 0x140) break;
            b->onGround = 1;
            f_ResolveTombaRadialContactAndSide(tomba, b);
            break;
        case 86:
            f_TestModelPartCylinderContact(tomba, b, AS_S32(b->parts[2]));
            break;
        case 87:
            f_PushTombaOutOfObjectAtFixedZ(tomba, b);
            break;
        case 90:
            f_ResolveObjectContact(tomba, b);
            break;
        }
    }
}

extern u8 *g_ActiveWorldActors;
void f_DispatchAttackObjectContacts(void) {
    Actor *a;
    Actor *b;
    u8 **p;
    s32 r;
    s32 q;

    if (g_ActorListACount_s16 == 0) return;
    for (a = g_ActiveWorldActors; a != 0; a = a->next) {
        if (!(a->flags & 1)) continue;
        if (a->hitAngle != 0) continue;
        p = g_ActorListA;
        for (g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16; g_ActorLoopCount_u8 != 0;) {
            b = *p;
            g_ActorLoopCount_u8--;
            p++;
            if (!(b->flags & 1)) continue;
            switch (b->variant) {
            case 8:
                f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                break;
            case 0x5F:
                if (b->unkBF != 0) break;
                if (b->subtype & 0x80) {
                    if (f_TestActorCylinderOverlap(a, b) == 0) break;
                    r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                    b->unk47 = 1;
                    if (r & 0x80) break;
                    goto zero;
                } else {
                    if (f_TestActorAgainstPartCylinderOverlap(a, b, AS_S32(b->parts[5])) != 0) {
                        if (!(f_ApplyActiveColliderImpactResponse(a, b, AS_S32(b->parts[5]), 0) & 0x80)) {
                            g_ActorLoopCount_u8 = 0;
                        }
                    }
                    if (b->behaviour == 0) break;
                    if (f_TestActorAgainstPartCylinderOverlap(a, b, AS_S32(b->parts[0])) == 0) break;
                    if (f_ApplyActiveColliderBlockingResponse(a, b, AS_S32(b->parts[0]), 0) & 0x80) break;
                }
            zero:
                g_ActorLoopCount_u8 = 0;
                break;
            case 0x60:
                if (f_TestActorCylinderOverlap(a, b) == 0) break;
                q = f_ApplyActiveColliderImpactResponse(a, b, 0, 0x400);
                if (q & 0x10) goto zero;
                if (!(q & 0x80)) g_ActorLoopCount_u8 = 0;
                b->hitAngle = (a->animation & 1) + 2;
                break;
            case 0x5B:
                f_ApplyActiveColliderCylinderBlocking(a, b);
                break;
            case 0x5E:
                if (b->behaviour == 0) f_ResolveActiveColliderStaticActorContact(a, b, 0);
                break;
            case 0x5C:
                f_ResolveActiveColliderStaticActorContact(a, b, 1);
                break;
            case 0x50:
                f_ApplyActiveColliderImpactIfVulnerable(a, b);
                break;
            }
        }
    }
}

#define SP_CNT g_ActorLoopCount_u8
void f_DispatchAttackSceneryContacts(void) {
    Actor *a;
    Actor *b;
    u8 **p;

    if (g_ActorListBCount_s16 == 0) return;
    for (a = g_ActiveWorldActors; a != 0; a = a->next) {
        if (!(a->flags & 1)) continue;
        if (a->hitAngle != 0) continue;
        p = g_ActorListB;
        for (SP_CNT = *(u8 *)&g_ActorListBCount_s16; SP_CNT != 0;) {
            b = *p;
            SP_CNT--;
            p++;
            if (!(b->flags & 1)) continue;
            switch (b->variant) {
            case 3:
                if (f_TestActorAgainstPartCylinderBounds(a, b, AS_S32(b->parts[0])) != 0) {
                    f_ApplyActiveColliderImpactResponse(a, b, AS_S32(b->parts[0]), 0x400);
                    { s32 t = g_ContactAngle; b->hitAngle = 1; b->animation = t >> 4; }
                    if (a->behaviour != 0) b->hitAngle = 0x81;
                    SP_CNT = 0;
                }
                break;
            case 12:
                f_ResolveActiveColliderOffsetActorContact(a, b);
                break;
            case 87:
                f_HandleAttackOnObjectAtFixedZ(a, b);
                break;
            case 90:
                { s32 t = b->subtype; if (t < 6) { if (t != 0) f_ResolveActiveColliderActorContact(a, b, 0); } }
                break;
            case 101:
                f_ResolveActiveColliderType65Contact(a, b);
                break;
            case 18:
            case 77:
            case 80:
            case 103:
                f_ResolveActiveColliderActorContact(a, b, 0);
                break;
            case 88:
                f_HandleAttackPushedOutOfObject(a, b);
                break;
            }
        }
    }
}

extern u8 g_InteriorTransitionGate;
/* f_HandleTempleFloorAndExits, inlined */
static inline void f_HandleTempleFloorAndExits_inl(Tomba *tomba)
{
    if (g_SceneState[0xE] != 0 && tomba->forcedOrientation == 8) {
        u16 h = *(u16 *)(g_SceneState + 0xA);

        if (!(tomba->airState & 1) && !(tomba->y < (s16)h - tomba->bodyHeight)) {
            tomba->y = h - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->onGround |= 0x80;
        }
    } else {
        f_HandleTempleTerrainHazards(tomba);
    }
    if (g_ScriptedInteractionMode == 0 && g_InteriorTransitionGate == 0) {
        f_CheckTempleAreaExits(tomba);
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
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(tomba);
        f_DispatchTombaEnemyContacts(tomba);
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            f_DispatchTombaSceneryContacts(tomba);
        }
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    f_SnapListCActorsOntoCylinders();
    f_DispatchTombaObjectContacts();
    f_SkipActorPairContacts();
    f_HandleTempleFloorAndExits_inl(tomba);
}

void f_DropTombaFromCeiling(Tomba *tomba) {
    if (f_ResolveAreaPlaneSurfaceAnglesAtHeight(tomba, tomba->y) != 0) {
        g_WaterHeight_s16 = g_GroundHeight_s16;
    }
    if (g_ScriptedInteractionMode == 0) {
        tomba->state = 1;
    }
    if (tomba->subState == 0x2A) {
        tomba->swimming = 1;
        return;
    }
    if (tomba->interaction != 0 && tomba->subState == 3) {
        tomba->onGround = 1;
        tomba->swimming = 1;
    } else {
        if (tomba->unk144 == 1) {
            tomba->unk144 = 0;
        }
        if (tomba->subState == 6) {
            tomba->subState = 0x32;
            tomba->moveSide = (tomba->moveSide & 1) | 2;
        } else {
            tomba->subState = 0x1D;
            tomba->step = 0;
        }
    }
    tomba->subStep = 0;
    if (tomba->supportState != 0 || tomba->airState == 0) {
        tomba->velY = 0;
    }
    tomba->airState = 0;
}

extern u16 D_800BF812;
void f_LandTombaOnInteriorFloor(Tomba *tomba)
{
    u16 h = D_800BF812;

    if (!(tomba->airState & 1) && !(tomba->y < (s16)h - tomba->bodyHeight)) {
        tomba->y = h - tomba->bodyHeight;
        f_ApplyTombaSupportedContactState(tomba);
        tomba->onGround |= 0x80;
    }
}

void f_HandleTempleFloorAndExits(Tomba *tomba)
{
    if (g_SceneState[0xE] != 0 && tomba->forcedOrientation == 8) {
        u16 h = *(u16 *)(g_SceneState + 0xA);

        if (!(tomba->airState & 1) && !(tomba->y < (s16)h - tomba->bodyHeight)) {
            tomba->y = h - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->onGround |= 0x80;
        }
    } else {
        f_HandleTempleTerrainHazards(tomba);
    }
    if (g_ScriptedInteractionMode == 0 && g_InteriorTransitionGate == 0) {
        f_CheckTempleAreaExits(tomba);
    }
}

void f_HandleTombaContactAndDefeatObject(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);

    if (r >= 0) {
        actor->hitAngle = (*(s32 *)0x1F80009C + 0x800) >> 4;
        if (f_ResolveTombaActorImpactResponse(tomba, actor, r, 1) != 1) {
            actor->flags = 2;
            actor->state = 2;
            actor->subState = 2;
            actor->step = 0;
        }
    }
}

s32 f_TestModelPartContact(Tomba *tomba, Actor *actor) {
    return f_ResolveTombaInteractiveCylinderContact(tomba, actor, AS_S32(actor->parts[0]));
}

/* Tests the target actor's primary part with the resident impact solver. On contact it applies impact,
 * records facing and front/back contact class, and stops the candidate scan. */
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
        g_ActorLoopCount_u8 = 0;
    }
}

void f_LandTombaOnObjectAnyHeightWrapper(void) {
    ((s32 (*)())f_LandTombaOnObjectAnyHeight)();
}

void f_HandleAttackOnTwoPartTarget(Actor *actor, Actor *other)
{
    s32 r;

    if (other->unkBF != 0) {
        return;
    }
    if (other->subtype & 0x80) {
        if (f_TestActorCylinderOverlap(actor) == 0) {
            return;
        }
        r = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        other->unk47 = 1;
        if (!(r & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
    } else {
        if (f_TestActorAgainstPartCylinderOverlap(actor, other, AS_S32(other->parts[5])) != 0) {
            if (!(f_ApplyActiveColliderImpactResponse(actor, other, AS_S32(other->parts[5]), 0) & 0x80)) {
                g_ActorLoopCount_u8 = 0;
            }
        }
        if (other->behaviour == 0) {
            return;
        }
        if (f_TestActorAgainstPartCylinderOverlap(actor, other, AS_S32(other->parts[0])) == 0) {
            return;
        }
        if (!(f_ApplyActiveColliderBlockingResponse(actor, other, AS_S32(other->parts[0]), 0) & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
    }
}

void f_HandleAttackPushingObject(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        s32 r = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0x400);
        if (r & 0x10) {
            g_ActorLoopCount_u8 = 0;
            return;
        }
        if (!(r & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
        other->hitAngle = (actor->animation & 1) + 2;
    }
}

void f_HurtTombaByShotAndRemoveIt(Tomba *tomba, Actor *actor)
{
    if (f_TestActorCylinderOverlap(tomba, actor) != 0) {
        if (actor->subtype == 0 || g_MermaidScaleItem == 0) {
            tomba->hitAngle = *(s32 *)0x1F80009C >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        }
        actor->flags = 2;
        actor->state = 2;
        actor->subState = 2;
        actor->step = 0;
    }
}

extern s32 f_ClassifyTombaActorCylinderContact();
void f_HandleTombaCrabContact(Tomba *tomba, Actor *actor) {
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        return;
    }
    if (actor->behaviour != 0) {
        s32 *p;
        if (tomba->appearanceFlags & 0x200) {
            return;
        }
        p = &g_ContactAngle;
        actor->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)p + 0x800), actor->unk60, 1) + 2;
        tomba->hitAngle = *p >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
    } else {
        actor->contactSide = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), actor->unk60, 1) + 2;
        f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
    }
}

void f_BlockAttackByStaticActor(Actor *a0, Actor *a1)
{
    if (a1->behaviour == 0) {
        f_ResolveActiveColliderStaticActorContact(a0, a1, 0);
    }
}

void f_HandleAttackOnKinds1To5(Actor *a0, Actor *a1)
{
    s32 v = a1->subtype;

    if (v < 6) {
        if (v != 0) {
            f_ResolveActiveColliderActorContact(a0, a1, 0);
        }
    }
}

typedef struct {
    u8 x0;
    u8 pad1;
    s16 x2;
} S4;
typedef struct {
    s16 x0;
    s16 x2;
    u8 pad4[6];
} S10;
typedef struct {
    s16 v[3];
} S16x3;
typedef struct {
    u8 x[8];
} S8;
/* Puts the actor on top of any list A cylinder it stands on. */
void f_SnapActorOntoListACylinders(Actor *a0)
{
    u8 **list;
    Actor *e;

    for (g_ActorLoopCount_u8 = g_ActorListBCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    list = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *list++;
        g_ActorLoopCount_u8--;
        if ((e->flags & 1) && e->variant == 8) {
            f_SnapActorOntoCylinderTop(a0, e);
        }
    }
}

extern s32 D_1F800080;
/* Looks for an actor that Tomba can hold on to or stand on. */
s32 f_FindTombaSupportActor(u8 *a)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 0x58) {
            f_TestTombaHandReachesPart(a, p);
        }
    }
    return D_1F800080;
}

/* Classifies Water Temple terrain-guided swimming transitions. It records source and destination yaw, writes
 * transition mode 0x1000, 0x1100, or 0x2000, and directly enters overlay action 0x2A or 0x2B. */
s32 f_TryStartWaterTempleSwimPlaneChange(Tomba *tomba) {
    u16 k;

    if (g_ScriptedInteractionMode != 0) {
        return 0;
    }
    if ((tomba->unk16C & 0xC000) != 0xC000) {
        return 0;
    }
    f_ResolveActorAreaPlanePosition(tomba);
    if ((S32_AT(tomba, 0x148) & 0xA0000) == 0xA0000) {
        f_ResolveAreaPlaneSideWallContact(tomba, 1);
        if (D_1F8001A8 & 2) {
            tomba->unk61 = 0x20;
            D_1F80018E = 0x1100;
            D_1F800194 = g_GroundPitch_u16 & 0xFFF;
            D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
            if (tomba->subState != 0x2A) {
                tomba->subState = 0x2A;
                tomba->step = 0;
            }
            return 3;
        }
    }
    f_ResolveAreaPlaneSideWallContact(tomba, 0);
    k = D_1F8001A8;
    if (k & 8) {
        D_1F80018E = 0x2000;
        D_1F800194 = g_GroundPitch_u16 & 0xFFF;
        D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
        if (tomba->subState != 0x2B) {
            tomba->subState = 0x2B;
            tomba->step = 0;
        }
        return 2;
    }
    if ((S32_AT(tomba, 0x148) & 0x60000) == 0x60000 && (k & 4)) {
        tomba->unk61 = 0x10;
        D_1F80018E = 0x1000;
        D_1F800194 = g_GroundPitch_u16 & 0xFFF;
        D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
        if (tomba->subState != 0x2A) {
            tomba->subState = 0x2A;
            tomba->step = 0;
        }
        return 1;
    }
    return 0;
}

extern u16 g_FrameCounter_u16;
/* Updates Water Temple swimming buoyancy around the active waterline, applies water status, emits splash and
 * bubble effects, and records whether Tomba's center is above the surface threshold. */
void f_UpdateWaterTempleTombaWaterSurfaceMotion(Tomba *tomba, s32 b) {
    s32 d;
    s16 t;
    s16 v[6];

    /* not while he jumps */
    if (tomba->airState & 1) {
        return;
    }
    /* how high he floats */
    if (tomba->interaction != 0) {
        d = 0x64 - AS_U16(tomba->heightOffset);
    } else if (AS_S16(tomba->appearanceFlags) < 0) {
        d = -0xA;
    } else {
        d = -0x14;
    }
    /* subStep: 0 he has just come in, 1 sinking, 2 stopped, 3 and 4 going up, 5 and 6 floating */
    switch (tomba->subStep) {
    case 0:
        f_ApplyTombaStatusCommand(tomba, 2);
        tomba->unk182 = 0;
        /* where the surface is */
        if (f_ResolveAreaPlaneSurfaceAnglesAtHeight(tomba, tomba->y) != 0) {
            g_WaterHeight_s16 = g_GroundHeight_s16;
        }
        /* it is the dangerous kind: straight up again */
        if ((AS_U16(tomba->groundFlags) & 0xF00) == 0x200) {
            {
                s32 k = 0x1400;
                tomba->unk50 = k;
                tomba->subStep = 2;
                POS_Y(tomba) -= k << 8;
            }
            break;
        }
        t = AS_U16(tomba->velY) - 0x3200;
        /* how far he sinks depends on how fast he fell */
        if (t < 0) {
            tomba->unk50 = 0x1400;
        } else {
            if (t > 0xC00) {
                t = 0xC00;
            }
            tomba->unk50 = t / 2 + 0x1400;
        }
        tomba->subStep++;
    case 1:
        POS_Y(tomba) += tomba->unk50 << 8;
        if ((s16)(tomba->unk50 -= 0x180) <= 0) {
            tomba->subStep++;
        }
        break;
    case 2: /* bubbles */
        if (tomba->interaction == 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x903, POS(tomba), -0xA);
        }
        tomba->subStep++;
    case 3: /* up, faster after the first dive */
    case 4:
        POS_Y(tomba) -= tomba->unk50 << 8;
        if (tomba->subStep == 3) {
            tomba->unk50 = AS_U16(tomba->unk50) + 0x180;
        } else {
            tomba->unk50 = AS_U16(tomba->unk50) + 0x80;
        }
        if (tomba->unk50 >= 0x1000) {
            tomba->unk50 = 0x1000;
        }
        /* at the surface */
        if (g_WaterHeight_s16 + (s16)d >= tomba->y) {
            tomba->y = g_WaterHeight_s16;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, POS(tomba), -0xA);
            tomba->y += d;
            if (tomba->supportState == 0 && tomba->interaction == 0 && !(tomba->directionInput & 2)) {
                tomba->subStep = 6;
            } else {
                tomba->subStep = 5;
            }
            tomba->unk50 = 0;
        }
        break;
    case 5: /* a little down, and up again (state 4) */
        POS_Y(tomba) += tomba->unk50 << 8;
        if ((s16)(tomba->unk50 += 0x80) >= 0x600) {
            tomba->unk50 = 0;
            tomba->subStep--;
        }
        break;
    case 6: /* staying there on his own */
        if (b != 0) {
            b = 3;
        } else {
            b = 7;
        }
        /* below it: go up */
        if (g_WaterHeight_s16 + (s16)d < tomba->y) {
            POS_Y(tomba) -= tomba->unk50 << 8;
            if ((s16)(tomba->unk50 += 0x100) >= 0x1000) {
                tomba->unk50 = 0x1000;
            }
        } else if (tomba->supportState != 0 || (tomba->directionInput & 2)) {
            /* held under, by something or by the player */
            tomba->subStep = 5;
        }
        /* a small wave behind him; b != 0 = more often */
        if (!(g_FrameCounter_u16 & b)) {
            v[1] = AS_U16(tomba->x) + ((rcos(tomba->rotY + 0x800) * 200) >> 12);
            v[3] = g_WaterHeight_s16 + 0x1E;
            v[5] = AS_U16(tomba->z) - ((rsin(tomba->rotY + 0x800) * 200) >> 12);
            f_SpawnFlaggedTransientEffectAtFixedPosition(8, v, -0x50);
        }
        break;
    }
    /* is his head out of the water? */
    if (g_WaterHeight_s16 + tomba->bodyHeight / 2 < tomba->y) {
        tomba->unk148 = 1;
    } else {
        tomba->unk148 = 0;
    }
}

extern u16 g_PurifiedAreas;
/* Updates signed swim depth velocity from Water Temple terrain-contact class and player vertical input. Area
 * purification bit 0x100 selects the acceleration and terminal-speed limits. */
void f_UpdateWaterTempleTombaSwimDepthVelocity(Tomba *tomba) {
    s32 m;
    s32 n;
    s32 k;
    s16 v;

    if (!(g_PurifiedAreas & 0x100)) {
        m = 0x1000;
        n = 0x1800;
    } else {
        m = 0x800;
        n = 0xC00;
    }
    k = (tomba->groundFlags >> 12) & 7;
    if (k >= 6) {
        if (tomba->targetYaw == 0) {
            if (tomba->unk182 == 0) {
                if (k == 6) {
                    tomba->unk182 = 0x200;
                } else {
                    tomba->unk182 = -0x200;
                }
            } else if (k == 6) {
                tomba->unk182 = tomba->unk182 + 0x40;
            } else {
                tomba->unk182 = tomba->unk182 - 0x40;
            }
            {
                s16 t = m;
                if (tomba->unk182 > t) {
                    tomba->unk182 = m;
                } else if (tomba->unk182 < -t) {
                    tomba->unk182 = -m;
                }
            }
        } else {
            if (k == 6) {
                tomba->unk182 = tomba->unk182 + (tomba->targetYaw >> 1);
            } else {
                tomba->unk182 = tomba->unk182 - (tomba->targetYaw >> 1);
            }
            {
                s16 t = n;
                if (tomba->unk182 > t) {
                    tomba->unk182 = n;
                } else if (tomba->unk182 < -t) {
                    tomba->unk182 = -n;
                }
            }
        }
    } else {
        v = abs(tomba->unk182) - 0x100;
        if (v <= 0) {
            tomba->unk182 = 0;
        } else if (tomba->unk182 < 0) {
            tomba->unk182 = -v;
        } else {
            tomba->unk182 = v;
        }
    }
}

extern u16 g_GroundFlags;
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_DashButton;
static inline s32 snap_inl(Tomba *tomba) {
    s32 r;
    u16 t, p, q;

    tomba->unk16C = 0;
    tomba->groundFlags = 0;
    if (f_ResolveAreaPlaneSurfaceAnglesAtHeight(tomba, tomba->y) != 0) {
        if (g_WaterHeight_s16 < g_GroundHeight_s16 - 0x1F4) {
            r = 0;
        } else {
            t = g_GroundHeight_s16;
            p = g_GroundFlags;
            q = D_1F8001A8;
            g_WaterHeight_s16 = t;
            tomba->groundFlags = p;
            tomba->unk16C = q;
            f_ApplyTerrainProfileOrientationToActor(tomba);
            r = 1;
            tomba->targetYaw = g_GroundPitch_u16;
        }
    } else {
        r = 0;
    }
    return r;
}
static inline void swim_inl(Tomba *tomba, s32 b) {
    s32 k;
    s16 v;

    f_AdvanceTombaAlongMovementVector(tomba, 0);
    f_UpdateWaterTempleTombaSwimDepthVelocity(tomba);
    POS_X(tomba) += tomba->velX * tomba->unk182;
    POS_Z(tomba) += tomba->velZ * tomba->unk182;
    POS_Y(tomba) += tomba->velY * tomba->unk182;
    if (tomba->forcedOrientation == 0 && tomba->unk61 == 0) {
        f_UpdateTombaForwardTerrainContact(tomba, 0);
    } else {
        tomba->contactSide &= 0xFB;
    }
    f_UpdateWaterTempleTombaWaterSurfaceMotion(tomba, b);
    f_UpdateTombaMovementOrientation(tomba);
    f_ApplyTombaFacingYaw(tomba);
    if (snap_inl(tomba) == 0) {
        f_DetachTombaFromSupport(tomba, 0);
    } else if (f_ProcessTombaActionAndJumpInput(tomba) == 0) {
        k = 1;
        if (tomba->groundFlags & 0x10) {
            tomba->subState = 0x2B;
            tomba->step = 0;
        } else {
            k = 0;
        }
        if (k == 0) {
            f_TryStartWaterTempleSwimPlaneChange(tomba);
        }
    } else if (tomba->subState == 6 || tomba->subState == 2) {
        v = tomba->speed + tomba->unk182;
        if (v < 0) {
            if (v < -tomba->targetSpeed) {
                v = -tomba->targetSpeed;
            }
        } else if (tomba->targetSpeed < v) {
            v = tomba->targetSpeed;
        }
        tomba->speed = v;
    }
}
/* Runs Water Temple's area-specific swimming action: initialization, directional input, dash phases,
 * horizontal and depth motion, waterline response, terrain support, ordinary action input, and plane-change
 * entry. */
void f_UpdateWaterTempleTombaSwimming(u8 *a) {
    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        a[0x16A] = 0;
        S16_AT(a, 0x182) = 0;
        S16_AT(a, 0x50) = 0;
        a[0x17B] = 1;
        S16_AT(a, 0x58) = 0;
        a[0x145] = 0;
        f_ClearTombaInteractionState(a);
        a[0x181] = 1;
        a[0x146] = 0;
        a[7] = 0;
        a[6]++;
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        f_SetTombaAnimationIfChanged(a, 0xDC, 4);
        S16_AT(a, 0x4A) = 0;
    case 1:
        S16_AT(a, 0x58) = 0;
        f_ReadTombaDirectionalInput(a, 1);
        if (!(a[0x14A] & 2)) {
            a[6]++;
        } else if (a[0x149] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDD, 6);
        }
        f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        swim_inl(a, 0);
        break;
    case 2:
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
        swim_inl(a, 0);
        if ((u16)(g_FrameCounter_u16 % 15) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        f_ApplyTombaMirroredTargetYaw(a);
        break;
    case 3:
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
        swim_inl(a, 1);
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        f_ApplyTombaMirroredTargetYaw(a);
        break;
    }
}

extern s32 D_1F800084;
extern u16 g_ButtonsHeld;
s32 f_ResolveAreaPlaneSurfaceAnglesAtHeight(Actor *a, s16 y);
/* Runs overlay action 0x2A, the swimming form of a plane switch. It aligns to terrain yaw, resolves the
 * destination plane, performs airborne or surface-guided movement, and hands off to the generic plane-switch
 * state, action 0x2B, or ordinary swimming. */
void f_UpdateWaterTempleTombaSwimPlaneSwitcherAction(Actor *arg)
{
    u8 *a = arg;
    s32 s;
    s32 k;

    switch (a[6]) {
    case 0: /* start: the swimming animation */
        S16_AT(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDD, 6);
    case 1: /* turn towards the new direction */
    case 3:
        {
            s32 t = D_1F800194;
            t &= 0xFFF;
            if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(t, S16_AT(a, 0x56), 0x100)) == t) {
                a[6]++;
            }
        }
        f_AdvanceActorSkeletalAnimation(a);
        snap_inl(a);
        break;
    case 2: /* at the crossing: which way does the player choose? */
        f_ReadTombaDirectionalInput(a, 0);
        s = f_TryStartWaterTempleSwimPlaneChange(a);
        /* no way chosen: go on in the same plane */
        if (!(s & 1)) {
            a[0x61] = 0;
            a[6]++;
            a[0x147] = a[0x14A] & 1;
            f_ResetTombaControlState(a);
            if (a[0x147] != 0) {
                D_1F800194 = (U16_AT(a, 0x140) - 0x800) & 0xFFF;
            } else {
                D_1F800194 = U16_AT(a, 0x140);
            }
        } else {
            a[0] |= 4;
            /* which way he faces in the new plane */
            if (D_1F800196 == (s16)D_1F800194) {
                a[0x147] = 0;
            } else {
                a[0x147] = 1;
            }
            f_ResetTombaControlState(a);
            f_ResolveActorAreaPlanePosition(a);
            k = D_1F80018E_u16 & 0x100;
            f_SetTombaZoneFromTerrainCellLink(a, k != 0);
            /* 1 = forwards, the rest = backwards: the exits are in different bits */
            if (s == 1) {
                a[0x61] = 0x11;
                s = a[0x16C] >> 4;
                D_800BF840 = 0x80;
            } else {
                a[0x61] = 0x21;
                s = (U16_AT(a, 0x16C) & 0xF00) >> 8;
                D_800BF840 = 0x81;
            }
            /* swim there */
            if (s & 8) {
                a[6] = 9;
                S16_AT(a, 0x40) = 0xA;
            } else {
                /* or jump out of the water; two heights */
                if (s & 4) {
                    S16_AT(a, 0x40) = -0x3800;
                } else {
                    S16_AT(a, 0x40) = -0x2800;
                }
                a[6] = 6;
            }
            S16_AT(a, 0x140) = D_1F800196;
        }
        f_AdvanceActorSkeletalAnimation(a);
        snap_inl(a);
        break;
    case 4: /* done: back to ordinary swimming */
        S16_AT(a, 0x172) = 0x1E;
        a[5] = 0x1D;
        a[0x61] = 0;
        a[6] = 1;
        a[0] &= 3;
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 5:
        break;
    case 6: /* the jump */
        {
            s32 t = U16_AT(a, 0x40);
            s32 c = a[0x147];
            a[7] = 0;
            S16_AT(a, 0x6A) = 0;
            a[0x181] = 0;
            S16_AT(a, 0x182) = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x4A) = t;
            if (c == 0) {
                S16_AT(a, 0x44) = 0x1400;
            } else {
                S16_AT(a, 0x44) = -0x1400;
            }
        }
        f_SetTombaAnimationIfChanged(a, 0x63, 0);
        a[0x29] = 0;
        a[6]++;
    case 7: /* in the air */
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaForwardTerrainContact(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_UpdateTombaAirborneMotion(a, 0x11);
        if (a[0x144] == 1) {
            a[0x144] = 2;
        }
        if (a[0x145] == 2) {
            f_SetTombaAnimationIfChanged(a, 0x64, 3);
        }
        /* on the way down he can grab something */
        if (S16_AT(a, 0x4A) >= -0x13FF) {
            S32_AT(a, 0x158) = f_FindTombaSupportInteractionTarget(a, 1);
        }
        /* grabbed */
        if (S32_AT(a, 0x158) != 0) {
            S32_AT(a, 0x10) = D_1F800084;
            a[0x145] = 0;
            a[0x144] = 0;
            a[0x14A] = a[0x147] | 2;
            f_PlaySoundEffect(5, 0, 0);
            a[6] = 0xB;
            f_SetTombaAnimationIfChanged(a, 0x40, 2);
            S16_AT(a, 0x40) = 3;
            break;
        }
        /* on the ground: the landing */
        if (a[0x29] != 0) {
            a[0x144] = 0;
            f_SetTombaAnimationIfChanged(a, 0x65, 2);
            S16_AT(a, 0x44) = 0;
            a[5] = 0xA;
            a[6]++;
            break;
        }
        /* back in the water */
        if (a[0x181] != 0) {
            a[0x144] = 0;
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            S16_AT(a, 0x44) = 0;
            a[7] = 0;
            S16_AT(a, 0x40) = 6;
            a[6]++;
            snap_inl(a);
        }
        break;
    case 8: /* a short wait after the fall */
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 3;
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 9: /* swim along the crossing */
        if (a[0x147] & 1) {
            S16_AT(a, 0x44) = -0x1000;
        } else {
            S16_AT(a, 0x44) = 0x1000;
        }
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDB, 6);
        snap_inl(a);
    case 10:
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        f_UpdateTombaMovementOrientation(a);
        snap_inl(a);
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        /* the other crossing has been reached: action 0x2B */
        if (S16_AT(a, 0x40) == 0) {
            if ((S16_AT(a, 0x16C) & 0xC000) == 0xC000) {
                a[0x61] = 0x21;
                a[5] = 0x2B;
                a[6] = 1;
                break;
            }
        } else {
            S16_AT(a, 0x40)--;
        }
        /* out of the crossing */
        if (!(U16_AT(a, 0x6A) & 0x10)) {
            a[6] = 4;
            f_SetTombaAnimationIfChanged(a, 0xDC, 8);
        }
        break;
    case 11: /* hanging: a short wait, then slide */
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) != 0) {
            break;
        }
        f_ResetTombaControlState(a);
        S16_AT(a, 0x6A) = 0;
        f_SetTombaAnimationIfChanged(a, 0x41, 0);
        a[6]++;
        break;
    case 12: /* sliding down the surface */
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 12;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 12;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 12;
        U16_AT(a, 0x2E) += (rcos(S16_AT(a, 0x56)) * 2) >> 12;
        U16_AT(a, 0x36) -= (rsin(S16_AT(a, 0x56)) * 2) >> 12;
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x17E) >= 0) {
            k = 0x4A;
        } else {
            k = 0x25;
        }
        s = f_ResolveActorForwardSurfaceContact(a, k, (s16)-U16_AT(a, 0x68), k);
        if (s == 0) {
            break;
        }
        f_SetTombaVelocityFromSurface(a);
        {
            s32 p = g_GroundYaw_u16_2;
            s32 q = g_GroundPitch_u16;
            S16_AT(a, 0x140) = p;
            S16_AT(a, 0x58) = q + 0x400;
            /* the end of the slide */
            if ((u32)(s - 2) < 2) {
                f_PlaySoundEffect(4, 0, 0);
                a[7] = 0;
                a[6]++;
            } else {
                if (!(g_FrameCounter_u16 & 3)) {
                    f_PlaySoundEffect(5, 3, -0x3C);
                }
            }
        }
        break;
    case 13: /* falling from it */
        f_UpdateTombaClimbOntoLedge(a, 1);
        f_UpdateTombaForwardTerrainContact(a);
        if (a[0x29] != 0) {
            S16_AT(a, 0x4A) = 0;
            a[5] = 0xA;
            a[0x144] = 0;
            S32_AT(a, 0x158) = 0;
            a[0x164] = 0;
            a[7] = 0;
            S16_AT(a, 0x44) = 0;
            a[0x145] = 0;
            a[6]++;
            f_PlayTombaTerrainContactSound(a);
            f_SetTombaAnimationIfChanged(a, 0x16, 6);
        } else if (a[0x181] != 0) {
            S16_AT(a, 0x4A) = 0;
            a[0x144] = 0;
            S32_AT(a, 0x158) = 0;
            a[0x164] = 0;
            a[7] = 0;
            S16_AT(a, 0x44) = 0;
            a[0x145] = 0;
            a[6]++;
            f_PlayTombaTerrainContactSound(a);
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            snap_inl(a);
        }
        break;
    case 14: /* the landing ends, or the player moves */
        if ((g_ButtonsHeld & (PAD_RIGHT | PAD_LEFT)) || f_AdvanceActorSkeletalAnimation(a) != 2) {
            a[6] = 9;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    }
}

/* Runs overlay action 0x2B, the complementary Water Temple swimming plane transition. It aligns, moves or
 * launches Tomba through the transition geometry, updates the generic plane resolver, and returns to
 * swimming. */
void f_UpdateWaterTempleTombaSwimPlaneTransitionAction(u8 *a) {
    s32 s;

    switch (a[6]) {
    case 0:
        /* the bits of the terrain say which way to go */
        if (U16_AT(a, 0x6A) & 0x20) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        S16_AT(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        a[0x61] = 0x21;
        a[0] |= 4;
        /* bit 0x40: jump, otherwise swim */
        if (!(U16_AT(a, 0x6A) & 0x40)) {
            if (a[0x147] != 0) {
                S16_AT(a, 0x44) = -0x1000;
            } else {
                S16_AT(a, 0x44) = 0x1000;
            }
            S16_AT(a, 0x40) = 2;
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0xDB, 6);
            snap_inl(a);
        } else {
            a[6] = 6;
            f_SetTombaAnimationIfChanged(a, 0x63, 2);
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    case 1: /* swim until the border of the other plane */
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        f_UpdateTombaMovementOrientation(a);
        snap_inl(a);
        if ((S16_AT(a, 0x16C) & 0xC000) == 0xC000) {
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x40)--;
            } else {
                /* the border: take its direction from the wall */
                f_ResolveAreaPlaneSideWallContact(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = g_GroundPitch_u16 & 0xFFF;
                    D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
                    a[6]++;
                }
            }
        }
        break;
    case 2: /* let the player choose which way to face */
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDC, 6);
        f_UpdateTombaCameraRelativeDirectionBindings(a, D_1F800196);
        if (a[0x147] = f_ReadTombaDirectionalInput(a, 0) & 1) {
            D_1F800194 = (D_1F800196 - 0x800) & 0xFFF;
        } else {
            D_1F800194 = D_1F800196;
        }
        f_ResetTombaControlState(a);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 3: /* turn */
        f_AdvanceActorSkeletalAnimation(a);
        s = D_1F800194;
        s &= 0xFFF;
        if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(s, S16_AT(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 4: /* put him in the new plane */
        f_ResolveActorAreaPlanePosition(a);
        f_SetTombaZoneFromTerrainCellLink(a, 0);
        S16_AT(a, 0x140) = D_1F800196;
        snap_inl(a);
        f_AdvanceActorSkeletalAnimation(a);
        a[0x61] = 0x20;
        /* another crossing right after this one */
        if (U16_AT(a, 0x6A) & 0x10) {
            a[6] = 0xC;
        } else {
            if (D_1F800196 == (s16)D_1F800194) {
                a[0x147] = 0;
            } else {
                a[0x147] = 1;
            }
            f_ResetTombaControlState(a);
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 11: /* done: back to ordinary swimming */
        f_SetTombaAnimationIfChanged(a, 0xDC, 6);
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x172) = 0x1E;
        a[5] = 0x1D;
        a[0x61] = 0;
        a[6] = 1;
        a[0] &= 3;
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 12: /* swim through the second crossing */
        snap_inl(a);
        if (U16_AT(a, 0x6A) & 0x20) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        S16_AT(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        if (a[0x147] != 0) {
            S16_AT(a, 0x44) = -0x1000;
        } else {
            S16_AT(a, 0x44) = 0x1000;
        }
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDB, 6);
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    case 13:
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        f_UpdateTombaMovementOrientation(a);
        snap_inl(a);
        /* out of it */
        if (!(U16_AT(a, 0x6A) & 0x10)) {
            f_ResetTombaControlState(a);
            a[6] = 0xB;
        }
        break;
    case 6: /* the jump */
        S16_AT(a, 0x6A) = 0;
        a[0x181] = 0;
        a[7] = 0;
        S16_AT(a, 0x58) = 0;
        if (a[0x147] == 0) {
            S16_AT(a, 0x44) = 0x1000;
        } else {
            S16_AT(a, 0x44) = -0x1000;
        }
        S16_AT(a, 0x4A) = -0x3000;
        a[0x29] = 0;
        a[6]++;
    case 7: /* in the air */
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_UpdateTombaAirborneMotion(a, 0x11);
        if (a[0x144] == 1) {
            a[0x144] = 2;
        }
        if (a[0x145] == 2) {
            f_SetTombaAnimationIfChanged(a, 0x67, 8);
        }
        /* landed on the ground */
        if (a[0x29] != 0) {
            a[0x144] = 0;
            a[5] = 0xB;
            f_SetTombaAnimationIfChanged(a, 0x17, 2);
            S16_AT(a, 0x44) = 0;
            a[6]++;
            /* on the border: into the other plane */
            if ((S16_AT(a, 0x16C) & 0xC000) == 0xC000) {
                f_ResolveAreaPlaneSideWallContact(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = g_GroundPitch_u16 & 0xFFF;
                    D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
                    f_SetTombaZoneFromTerrainCellLink(a, 0);
                    a[0x61] = 0x20;
                    S16_AT(a, 0x140) = D_1F800196;
                    S16_AT(a, 0x40) = 2;
                }
            } else {
                /* not there yet: go on */
                if (a[0x147] != 0) {
                    S16_AT(a, 0x44) = -0x1000;
                } else {
                    S16_AT(a, 0x44) = 0x1000;
                }
                a[6] = 1;
                S16_AT(a, 0x40) = 2;
                f_SetTombaAnimationIfChanged(a, 4, 4);
            }
        } else if (a[0x181] != 0) {
            /* landed in the water: the same two ways */
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            S16_AT(a, 0x44) = 0;
            a[7] = 0;
            if ((S16_AT(a, 0x16C) & 0xC000) == 0xC000) {
                a[6]++;
                f_ResolveAreaPlaneSideWallContact(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = g_GroundPitch_u16 & 0xFFF;
                    D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
                    f_SetTombaZoneFromTerrainCellLink(a, 0);
                    a[0x61] = 0x20;
                    S16_AT(a, 0x140) = D_1F800196;
                    S16_AT(a, 0x40) = 2;
                }
            } else {
                if (a[0x147] != 0) {
                    S16_AT(a, 0x44) = -0x1000;
                } else {
                    S16_AT(a, 0x44) = 0x1000;
                }
                a[6] = 1;
                S16_AT(a, 0x40) = 2;
                f_SetTombaAnimationIfChanged(a, 0xDB, 6);
            }
            snap_inl(a);
        }
        break;
    case 8: /* a short wait, then choose which way to face */
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_UpdateTombaCameraRelativeDirectionBindings(a, D_1F800196);
            a[0x147] = f_ReadTombaDirectionalInput(a, 0) & 1;
            f_ResetTombaControlState(a);
            if (a[0x147] != 0) {
                D_1F800194 = (D_1F800196 - 0x800) & 0xFFF;
            } else {
                D_1F800194 = D_1F800196;
            }
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 9: /* turn */
        f_AdvanceActorSkeletalAnimation(a);
        s = D_1F800194;
        s &= 0xFFF;
        if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(s, S16_AT(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 10: /* the new plane; states 11 and 5 end the action */
        a[0x61] = 0x20;
        f_AdvanceActorSkeletalAnimation(a);
        if (D_1F800196 == (s16)D_1F800194) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        f_ResetTombaControlState(a);
        a[6]++;
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    }
}

/* Common Water Temple water-motion step used outside the main input loop. It applies facing, horizontal and
 * depth vectors, waterline response, terrain orientation, and support detachment. */
void f_UpdateWaterTempleTombaAirborneWaterMotion(Tomba *tomba, s32 b) {
    s32 r;
    u16 t, p, q;

    f_ApplyTombaFacingYaw();
    f_AdvanceTombaAlongMovementVector(tomba, 1);
    f_UpdateWaterTempleTombaSwimDepthVelocity(tomba);
    POS_X(tomba) += tomba->velX * tomba->unk182;
    POS_Z(tomba) += tomba->velZ * tomba->unk182;
    POS_Y(tomba) += tomba->velY * tomba->unk182;

    if (tomba->forcedOrientation == 0 && tomba->unk61 == 0) {
        f_UpdateTombaForwardTerrainContact(tomba, 0);
    } else {
        tomba->contactSide &= 0xFB;
    }
    f_UpdateWaterTempleTombaWaterSurfaceMotion(tomba, b);
    f_UpdateTombaMovementOrientation(tomba);
    tomba->unk16C = 0;
    tomba->groundFlags = 0;
    if (f_ResolveAreaPlaneSurfaceAnglesAtHeight(tomba, tomba->y) != 0) {
        if (g_WaterHeight_s16 < g_GroundHeight_s16 - 0x1F4) {
            r = 0;
        } else {
            t = g_GroundHeight_s16;
            p = g_GroundFlags;
            q = D_1F8001A8;
            g_WaterHeight_s16 = t;
            tomba->groundFlags = p;
            tomba->unk16C = q;
            f_ApplyTerrainProfileOrientationToActor(tomba);
            r = 1;
            tomba->targetYaw = g_GroundPitch_u16;
        }
    } else {
        r = 0;
    }
    if (r == 0) {
        f_DetachTombaFromSupport(tomba, 0);
    }
}

extern s32 D_1F800248;
extern u8 *g_CurrentCooperativeWorker_u8Ptr;
/* Initializes Tomba after a Water Temple scene load. Underwater sections enter swimming and snap to the
 * active waterline; interior sections prepare transition state, spawn helpers, and apply interior-specific
 * entry configuration. */
void f_InitializeWaterTempleTombaAfterSceneLoad(Tomba *tomba) {
    u8 *g;
    s32 k;

    D_1F800248 = 0;
    f_SpawnTombaMovementHintController();
    tomba->active = 1;
    tomba->targetYaw = 0;
    tomba->rotZ = 0;
    f_ResetTombaControlState(tomba);
    f_ApplyTombaFacingYaw(tomba);
    f_UpdateTombaMovementOrientation(tomba);
    f_SpawnLinkedActorShadow(tomba);
    g = (u8 *)&g_GameState;
    k = g[1];
    if (k == 3 || k == 0x11) {
        if (k == 0x11 && g[3] != 0) {
            tomba->y = -0x140C;
            return;
        }
        tomba->swimming = 1;
        tomba->subState = 0x1D;
        tomba->step = 1;
        tomba->subStep = 2;
        tomba->unk50 = 0;
        tomba->velY = 0;
        if (snap_inl(tomba) != 0) {
            tomba->y = g_WaterHeight_s16;
        }
        f_SetTombaAnimationIfChanged(tomba, 0xDC, 0);
    } else {
        if (k == 0xC || k == 0x10 || k == 0x13) {
            g_SceneState[0x17] = tomba->facing << 4;
            S16_AT(g_CurrentCooperativeWorker_u8Ptr, 0x4C) = 3;
            S16_AT(g_CurrentCooperativeWorker_u8Ptr, 0x4E) = 1;
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_StopVoicePlayback();
            f_ApplyWaterTempleInteriorEntryState();
            g_SceneState[0x10] = 2;
        }
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
    }
}

extern u16 g_TombaTargetYaw_u16_2;
extern u8 g_TombaCutsceneControl;
/* Runs overlay action 0x2D after a scripted or letterboxed swimming interval. It turns Tomba toward the
 * movement-plane yaw, restores ordinary swimming state, and refreshes waterline terrain contact. */
void f_UpdateWaterTempleTombaPostScriptSwimResumeAction(Tomba *tomba) {
    s32 s;

    switch (tomba->step) {
    case 0:
        tomba->swimming = 1;
        f_SetTombaAnimationIfChanged(tomba, 0xDD, 6);
        tomba->unk50 = 0;
        tomba->velY = 0;
        tomba->step++;
        tomba->facing = f_ReadTombaDirectionalInput(tomba, 0) & 1;
        f_ResetTombaControlState(tomba);
        if (tomba->facing != 0) {
            g_TombaTargetYaw_u16_2 = (tomba->planeYaw - 0x800) & 0xFFF;
        } else {
            g_TombaTargetYaw_u16_2 = tomba->planeYaw;
        }
    case 1:
        s = g_TombaTargetYaw_u16_2;
        s &= 0xFFF;
        if ((tomba->rotY = f_StepWrappedAngleToward(s, tomba->rotY, 0x100)) == s) {
            tomba->step++;
        }
        break;
    case 2:
        g_TombaCutsceneControl = 0;
        tomba->flags = 3;
        tomba->recoveryTimer = 0x1E;
        tomba->state = 1;
        tomba->subState = 0x1D;
        tomba->step = 1;
        f_UpdateTombaMovementOrientation(tomba);
        tomba->unk180 = 6;
        break;
    }
    f_AdvanceActorSkeletalAnimation(tomba);
    f_UpdateWaterTempleTombaWaterSurfaceMotion(tomba, 0);
    snap_inl(tomba);
}

extern u8 g_TransitionDirection_u8;
/* Runs overlay action 0x2C when entering a Water Temple swimming scene. It uses transition direction,
 * advances Tomba into the scene, optionally enters action 0x2B on transition contact, and restores ordinary
 * swimming. */
void f_UpdateWaterTempleTombaSceneEntrySwimAction(u8 *a) {
    s32 k;

    switch (a[6]) {
    case 0:
        g_TombaCutsceneControl = 0;
        f_ClearTombaInteractionState(a);
        if (g_ScriptedInteractionMode == 1) {
            S16_AT(a, 0x40) = 0xE;
        } else {
            S16_AT(a, 0x40) = 0x1C;
        }
        a[0x146] = 0;
        a[0x145] = 0;
        a[0x147] = g_TransitionDirection_u8 >> 4;
        a[6]++;
        f_ResetTombaControlState(a);
        S16_AT(a, 0x50) = 0;
        S16_AT(a, 0x4A) = 0;
        f_SetTombaAnimationIfChanged(a, 0xDB, 0);
        if (a[0x147] != 0) {
            S16_AT(a, 0x44) = -0x1000;
        } else {
            S16_AT(a, 0x44) = 0x1000;
        }
        a[7] = 3;
        f_UpdateTombaModelOrientationFromFacing(a);
        a[0x181] = 1;
        if (snap_inl(a) != 0) {
            S16_AT(a, 0x32) = g_WaterHeight_s16;
        }
        break;
    case 1:
        a[0x14A] = a[0x147];
        f_AdvanceActorSkeletalAnimation(a);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        k = 1;
        if (U16_AT(a, 0x6A) & 0x10) {
            a[5] = 0x2B;
            a[6] = 0;
        } else {
            k = 0;
        }
        if (k == 0) {
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
            }
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        if ((s16)(S16_AT(a, 0x40) % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        snap_inl(a);
        break;
    case 2:
        snap_inl(a);
        a[0] = 3;
        S16_AT(a, 0x172) = 0x1E;
        a[5] = 0x1D;
        a[6] = 1;
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xDD, 6);
        g_TombaCutsceneControl = 1;
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    }
}

extern s16 g_FreeModelPartCount;
extern u8 D_80068FBC[];
u8 *f_AllocateWorldActor();
u8 *f_AllocateActorModelPart();
u8 *f_SpawnThrownActorFromHeldObject(Tomba *tomba, u8 *b, s32 c) {
    u8 *p;
    u8 *r;
    s32 i;

    p = f_AllocateWorldActor();
    if (p == NULL) {
        return NULL;
    }
    p[0x46] = tomba->directionInput;
    S16_AT(p, 0x54) = 0;
    S16_AT(p, 0x56) = tomba->rotY;
    S16_AT(p, 0x58) = 0;
    PTR_AT(p, 0x1C) = D_80068FBC;
    p[0x2A] = tomba->zone;
    p[2] = 0;
    p[3] = c;
    p[0x5E] = 0;
    p[0xB] = b[0xB];
    if (b[3] == 0) {
        if (g_FreeModelPartCount < 6) {
        fail:
            p[4] = 3;
            goto ret0;
        }
        p[8] = p[9] = 5;
    } else {
        if (g_FreeModelPartCount < 7) {
            goto fail;
        }
        p[8] = p[9] = 6;
    }
    S16_AT(p, 0x5C) = S16_AT(b, 0x5C);
    p[0xD] = b[0xD];
    p[0x18] = b[0x18];
    p[0x19] = b[0x19];
    p[0x1A] = b[0x1A];
    S32_AT(p, 0x3C) = S32_AT(b, 0x3C);
    for (i = 0; i < p[9]; i++) {
        r = f_AllocateActorModelPart();
        ((u8 **)(p + 0xC0))[i] = r;
        S16_AT(r, 6) = S16_AT(((u8 **)(b + 0xC0))[i], 6);
        S16_AT(r, 0) = S16_AT(((u8 **)(b + 0xC0))[i], 0);
        S16_AT(r, 2) = S16_AT(((u8 **)(b + 0xC0))[i], 2);
        S16_AT(r, 4) = S16_AT(((u8 **)(b + 0xC0))[i], 4);
        S16_AT(r, 0x38) = S16_AT(((u8 **)(b + 0xC0))[i], 0x38);
        S16_AT(r, 0x3A) = S16_AT(((u8 **)(b + 0xC0))[i], 0x3A);
        S16_AT(r, 0x3C) = S16_AT(((u8 **)(b + 0xC0))[i], 0x3C);
        S16_AT(r, 8) = S16_AT(((u8 **)(b + 0xC0))[i], 8);
        S16_AT(r, 0xA) = S16_AT(((u8 **)(b + 0xC0))[i], 0xA);
        S16_AT(r, 0xC) = S16_AT(((u8 **)(b + 0xC0))[i], 0xC);
        S32_AT(r, 0x40) = S32_AT(((u8 **)(b + 0xC0))[i], 0x40);
    }
    b[4] = 2;
    b[5] = 9;
    b[6] = 0;
    return p;
ret0:
    return NULL;
}

/* Tomba caught by something of the temple: thrown away, set free, or out of it with a jump. */
void f_UpdateTombaTempleCaught(Tomba *tomba) {
    s32 s;
    s32 c;
    s32 v;

    switch (tomba->step) {
    case 0: /* caught: he can do nothing */
        tomba->onGround = 0;
        tomba->supportState = 0;
        tomba->airState = 0;
        tomba->step++;
        f_ResetTombaControlState(tomba);
        f_ClearTombaInteractionState(tomba);
        f_SetTombaAnimationIfChanged(tomba, 0x71, 4);
        f_ApplyTombaHazardDamageAndResetStatus(tomba);
        tomba->recoveryTimer = 0x5A;
        tomba->renderMode |= 0x82;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        break;
    case 2: /* thrown forwards */
        f_ResetTombaControlState(tomba);
        f_UpdateTombaModelOrientationFromFacing(tomba);
        tomba->speed = 0x3000;
        tomba->velY = 0x1000;
        tomba->airState = 2;
        tomba->step++;
    case 3: /* until he hits the ground or the dangerous water */
        f_AdvanceActorSkeletalAnimation(tomba);
        s = (rcos(tomba->rotY) * tomba->speed) >> 4;
        c = rsin(tomba->rotY) * tomba->speed;
        POS_X(tomba) += s;
        POS_Y(tomba) += tomba->velY << 8;
        POS_Z(tomba) -= c >> 4;
        f_UpdateTombaMovementOrientation(tomba);
        f_UpdateTombaModelOrientationFromFacing(tomba);
        f_ResolveTombaGroundTerrainContact(tomba);
        /* then he is hurt */
        if (((tomba->groundFlags & 0x8000) && ((tomba->groundFlags & 0xF00) == 0x100 || (tomba->groundFlags & 0xF00) == 0x200)) || tomba->onGround != 0) {
            tomba->state = 2;
            tomba->subState = 2;
            tomba->flags = 3;
            tomba->step = 0;
            tomba->subStep = 0;
            tomba->airState = 0;
            tomba->recoveryTimer = 0x1E;
            tomba->hitAngle = tomba->rotY >> 4;
        }
        break;
    case 4: /* set free on the ground */
        tomba->unk61 = 0;
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        tomba->airState = 0;
        tomba->rotZ = 0;
        f_SetTombaAnimation(tomba, 2, 0);
        tomba->flags = 3;
        tomba->recoveryTimer = 0x1E;
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    case 14: /* set free with a jump */
        f_SetTombaJumpLaunchVelocity(tomba, 0);
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        tomba->subState = 0x17;
        tomba->rotZ = 0;
        tomba->step = 1;
        tomba->subStep = 0;
        tomba->airState = 1;
        tomba->unk50 = 0;
        /* higher with the button held, and higher still when he is running */
        if (f_IsJumpButtonHeld() != 0) {
            if (tomba->dashing != 0) {
                tomba->velY = tomba->velY - 0xA00;
            } else {
                tomba->velY = tomba->velY - 0x100;
            }
        }
        f_PlaySoundEffect(0xF, 0, 0);
        f_PlaySoundEffect(0x25, 0, 0);
        f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
        f_SpawnTombaTerrainContactEffect(tomba, POS(tomba), 0);
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    case 15: /* pushed off without a jump */
        f_ReadTombaDirectionalInput(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        tomba->rotZ = 0;
        f_SetTombaAnimationIfChanged(tomba, 0x16, 3);
        f_UpdateTombaModelOrientationFromFacing(tomba);
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        tomba->step++;
        break;
    case 16: /* when that movement ends he falls */
        f_ReadTombaDirectionalInput(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        if ((v = f_AdvanceActorSkeletalAnimation(tomba)) == 1) {
            tomba->subState = 0x17;
            tomba->step = v;
            tomba->subStep = 0;
            tomba->airState = v;
            tomba->unk50 = 0;
            f_PlaySoundEffect(0xF, 0, 0);
            f_PlaySoundEffect(0x25, 0, 0);
            f_SetTombaAnimationIfChanged(tomba, 0x12, 4);
            f_SpawnTombaTerrainContactEffect(tomba, POS(tomba), 0);
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    }
}

extern u16 g_JumpButton;
s32 f_UpdateTombaPulledSupportHang(Tomba *tomba, u8 *b)
{
    u8 *p = tomba->linked;
    s32 t, u;
    s16 r;
    s32 t2;

    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(tomba, 3);
    f_AdvanceActorSkeletalAnimation(tomba);
    if (tomba->supportInput == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        t = (rcos(tomba->rotY) * (tomba->supportDistance + tomba->radius + 0x10)) >> 12;
        u = rsin(tomba->rotY) * (tomba->supportDistance + tomba->radius + 0x10);
        tomba->x = S16_AT(p, 0x2C) - t;
        tomba->z = S16_AT(p, 0x34) + (u >> 12);
        S16_AT(tomba, 0x32) = tomba->unk64 + (S16_AT(p, 0x30) + tomba->supportOffsetY) + 0x14;
        return g_ButtonsHeld;
    }
    t = (rcos(tomba->rotY) * tomba->supportDistance) >> 12;
    u = rsin(tomba->rotY) * tomba->supportDistance;
    tomba->x = S16_AT(p, 0x2C) - t;
    tomba->z = S16_AT(p, 0x34) + (u >> 12);
    r = (rsin(tomba->rotZ) * tomba->unk64) >> 12;
    t2 = (rcos(tomba->rotY) * r) >> 12;
    u = rsin(tomba->rotY) * r;
    tomba->x -= t2;
    tomba->z += u >> 12;
    S16_AT(tomba, 0x32) = S16_AT(p, 0x30) + tomba->supportOffsetY;
    S16_AT(tomba, 0x32) += (rcos(tomba->rotZ) * tomba->unk64) >> 12;
    return 0;
}

extern u16 g_WaterHeight;
/* Classifies Tomba's current Water Temple surface contact for the local movement-effect state machine, using
 * terrain queries, vertical motion, and contact flags to select the effect phase. */
s32 f_ClassifyWaterTempleTombaSurfaceContactEffect(Actor *actor, u8 *b) {
    s16 v[8];

    switch ((U16_AT(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v[1] = actor->x;
        v[3] = g_WaterHeight;
        v[5] = actor->z;
        if (b[0x145] != 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, v, -0xA);
            v[3] += 0x50;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, v, -0xA);
            f_PlaySoundEffect(7, 0, 0);
            return 2;
        }
        f_SpawnFlaggedTransientEffectAtFixedPosition(8, v, -0x50);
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
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, v, -0xA);
        if ((s16)abs(S16_AT(b, 0x44)) > 0x1000) {
            v[1] = actor->x;
            v[3] = g_GroundHeight_s16;
            v[5] = actor->z;
            f_SpawnFlaggedTransientEffectAtFixedPosition(8, v, -0x50);
        }
        return 3;
    }
    return 0;
}

extern u8 D_801418D0[];
/* Updates the local Water Temple surface-contact effect actor. It converts classified water and terrain
 * contact into timed ripple and splash phases and repeats effects according to Tomba's swim speed. */
void f_UpdateWaterTempleTombaSurfaceContactEffectActor(u8 *a, u8 *t) {
    s16 pos[6];
    s32 r;
    s16 d;

    switch (a[5]) {
    case 0:
        if (t[0x181] != 0) {
            a[5] = 5;
            break;
        }
        r = f_ClassifyWaterTempleTombaSurfaceContactEffect(a, t);
        if (r == 0) {
            break;
        }
        a[5] = r;
        if (r == 2) {
            S16_AT(a, 0xE) = 10;
            break;
        }
        d = __builtin_abs(S16_AT(t, 0x44));
        if (d > 0x3800) {
            d = 0x3800;
        }
        S16_AT(a, 0xE) = D_801418D0[d >> 11];
        if (d > 0x800) {
            a[6] = 0;
        } else {
            a[6] = 1;
        }
        break;
    case 1:
    case 3:
        if (--S16_AT(a, 0xE) == 0) {
            goto zero;
        }
        if (a[6] == 0) {
            break;
        }
        if (__builtin_abs(S16_AT(t, 0x44)) > 0x800) {
            goto zero;
        }
        if (t[0x145] == 0) {
            break;
        }
        goto zero;
    case 2:
        if (--S16_AT(a, 0xE) != 0) {
            break;
        }
    case 4:
    zero:
        a[5] = 0;
        break;
    case 5:
        d = __builtin_abs(S16_AT(t, 0x44) + S16_AT(t, 0x182));
        if (d > 0x3800) {
            d = 0x3800;
        }
        S16_AT(a, 0xE) = D_801418D0[d >> 11];
        a[5]++;
    case 6:
        if (t[0x181] == 0) {
            goto zero;
        }
        if (--S16_AT(a, 0xE) != 0) {
            break;
        }
        d = __builtin_abs(S16_AT(t, 0x44) + S16_AT(t, 0x182));
        if (d > 0x3800) {
            d = 0x3800;
        }
        S16_AT(a, 0xE) = D_801418D0[d >> 11] + 0x10;
        r = *(u16 *)(t + 0x2E);
        pos[3] = g_WaterHeight;
        pos[1] = r;
        pos[5] = S16_AT(t, 0x36);
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, pos, -10);
        break;
    }
}

/* Fixed-address bridge called by the resident area-0x0B action-0x1D dispatcher. It forwards to the Water
 * Temple swimming state machine. */
void f_HandleWaterTempleTombaSwimmingState(void) {
    ((void (*)())f_UpdateWaterTempleTombaSwimming)();
}

/* Fixed-address bridge called by resident overlay action 0x2A. It forwards to the Water Temple swimming
 * plane-switch state machine. */
void f_HandleWaterTempleTombaSwimPlaneSwitcherState(void) {
    ((void (*)())f_UpdateWaterTempleTombaSwimPlaneSwitcherAction)();
}

/* Fixed-address bridge called by resident overlay action 0x2B. It forwards to the Water Temple swimming
 * plane-transition state machine. */
void f_HandleWaterTempleTombaSwimPlaneTransitionState(void) {
    ((void (*)())f_UpdateWaterTempleTombaSwimPlaneTransitionAction)();
}

void f_StartTombaSwimAndThrowHeldObject(Tomba *tomba, u8 *b)
{
    void *r;

    tomba->interaction = 0;
    r = f_SpawnThrownActorFromHeldObject(tomba, b, 0x90);
    if (r != 0) {
        tomba->interaction = 3;
        AS_VOIDP(tomba->linked) = r;
        return;
    }
    b[4] = 2;
    b[5] = 2;
    b[6] = 0;
    f_SetTombaAnimationIfChanged(tomba, 0x26, 0);
    tomba->airState = 1;
    tomba->subStep = 1;
    tomba->step = 7;
    tomba->onGround = 0;
    tomba->unk144 = 0;
    tomba->unk148 = 0;
    tomba->velY = 0;
    tomba->rotZ = 0x20;
}

/* Updates Tomba on a moving support of this area. */
s32 f_UpdateTombaSupportAttachment(Tomba *tomba)
{
    u8 *b = tomba->supportTarget;

    if (b[0xC] != 4) {
        return 0;
    }
    if (b[2] != 0x58) {
        return 0;
    }
    return f_UpdateTombaPulledSupportHang(tomba, b);
}

extern u16 g_GroundHeight;
/* Spawns Water Temple splash effects 0x909 and 0x90A at an actor's X/Z and the active waterline, then plays
 * water-entry sound 7. */
void f_SpawnWaterTempleWaterEntryEffectsAtActor(Actor *actor)
{
    s16 v[8];

    v[1] = actor->x;
    v[3] = g_GroundHeight;
    v[5] = actor->z;
    f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, v, -0xA);
    v[3] += 0x50;
    f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, v, -0xA);
    f_PlaySoundEffect(7, 0, 0);
}

extern u8 g_CameraState_mode;
extern u8 D_800E8001;
extern u8 D_800BF8AF;
extern s32 D_1F800184;
extern u8 D_1F80019C;
extern u16 D_1F800210;
void f_LoadAreaExtraDataTask(void);
/* Applies Water Temple interior-entry state: weapon restrictions, interior-specific Tomba positions,
 * movement-axis flags, optional cooperative workers, and the current area background track. */
void f_ApplyWaterTempleInteriorEntryState(void) {
    Tomba *tomba;
    u8 *g;
    u8 *gs;

    g_CameraState_mode = 0x80;
    tomba = g_Tomba;
    if (tomba->swimming != 0) {
        f_ResetTombaControlState(tomba);
        g_Tomba[0] = 7;
        tomba->swimming = 1;
        tomba->subState = 0x2C;
        g_TombaCutsceneControl = 0;
    } else {
        f_ResetTombaControlState(tomba);
        tomba->subState = 0x24;
    }
    g = g_SceneState;
    tomba->step = 0;
    g[0xE] = 1;
    D_1F800184 = 0;
    tomba->forcedOrientation = 0;
    D_1F800210 = tomba->planeYaw;
    switch (g[0xF]) {
    case 0:
        tomba->x = 0x1FFB;
        tomba->z = 0x2E3E;
        break;
    case 1:
        tomba->forcedOrientation = 8;
        tomba->x = 0x1A5A;
        tomba->z = 0x294E;
        break;
    case 2:
        if (D_800E8001 == 0) {
            tomba->x = 0x2C0D;
            tomba->z = 0x159B;
        }
        break;
    case 4:
        if (D_800BF8AF != 0) {
            D_1F80019C = 3;
            f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1C, 0, 3);
            D_1F80019C = 0;
        }
        break;
    case 6:
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 5:
        tomba->step = 5;
        tomba->forcedOrientation = 8;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    case 7:
        if (g_GameState.pad1[0] != 0x10) {
            tomba->x = 0x3680;
            tomba->z = 0x15E4;
        }
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    case 9:
        gs = (u8 *)&g_GameState;
        if (gs[1] != 0x13) {
            tomba->x = 0x3328;
            tomba->z = 0x1CD0;
        } else {
            gs[1] = 0x12;
        }
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1E, 0, 3);
        D_1F80019C = 0;
        break;
    }
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

extern u8 g_SceneState_u8Array_18[];
extern u8 g_CurrentInterior_u8_3;
extern u8 g_CameraState_u8Array_9[];
extern u8 g_Tomba_u8Array_7[];
extern s32 D_1F800184_s32_4;
extern s16 g_Camera_s16Array_10[];
/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void)
{
    u8 *g = g_SceneState_u8Array_18;
    u8 *cam = g_CameraState_u8Array_9;
    Tomba *tomba = g_Tomba_u8Array_7;
    s32 k;

    g[0xE] = 0;
    cam[0x64] = 0;
    cam[3] = 0;
    D_1F800184_s32_4 = 0;
    if (tomba->swimming == 0) {
        tomba->subState = 0x24;
        tomba->step = 0;
        tomba->subStep = 0;
        f_ResetTombaControlState(tomba);
    } else {
        tomba->flags = 7;
        tomba->swimming = 1;
        g[6] = 0;
        tomba->subState = 0x2C;
        tomba->step = 0;
        f_ResetTombaControlState(tomba);
    }
    k = g_CurrentInterior_u8_3;
    if (k == 0) {
        tomba->x = 0x1E5B;
        tomba->z = 0x2D6E;
    } else if (k == 1) {
        tomba->x = 0x1AA7;
        tomba->z = 0x28B1;
    } else if (k == 5) {
        tomba->step = 5;
    } else if (k == 7) {
        tomba->x = 0x3680;
        tomba->z = 0x14BD;
    } else if (k == 8) {
        s16 *c = g_Camera_s16Array_10;

        c[1] = 0x3AE2;
        c[3] = -0x2943;
        c[5] = 0x9E4;
    } else if (k == 9) {
        tomba->x = 0x31BE;
        tomba->z = 0x19FC;
    }
    tomba->forcedOrientation = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos3AD8;
typedef struct { s16 x, y, z; } Ent3AD8;
extern u8 g_CurrentInterior;
extern s16 D_80141914[];
extern Ent3AD8 D_801418D8[];
extern u8 g_Camera_u8Array_4[];
#define TAIL3AD8() \
    { \
        s16 *v = (s16 *)&D_801418D8[g_CurrentInterior]; \
        s16 *c = (s16 *)g_Camera_u8Array_4; \
        c[1] = v[0]; \
        c[3] = v[1]; \
        c[5] = v[2]; \
    }
s32 f_UpdateTempleEntranceCamera(u8 *a, u8 *b)
{
    Pos3AD8 pos;
    s32 i;
    s16 *w;

    switch (g_CurrentInterior) {
    case 2:
        a[0x64] |= 0x80;
        pos.x = U16_AT(b, 0x2E);
        pos.z = U16_AT(b, 0x36);
        if (S16_AT(b, 0x32) >= -0xE73) {
            pos.y = -0xE74;
        } else {
            pos.y = S16_AT(b, 0x32);
        }
        f_ApproachCameraPositionAndRebuildView(a, &pos);
        if (b[0x2A] == 8) {
            i = 0;
        } else if (b[0x2A] == 9) {
            i = 3;
        } else {
            i = 6;
        }
        w = &D_80141914[i];
        pos.x = w[0];
        pos.y = w[1];
        pos.z = w[2];
        f_ApproachFixedPosition3D(g_Camera_u8Array_4, &pos, 0);
        a[0x66] = 3;
        return 1;
    case 6:
        a[0x64] |= 0x80;
        pos.x = U16_AT(b, 0x2E);
        pos.z = U16_AT(b, 0x36);
        if (S16_AT(b, 0x32) >= -0xECD) {
            pos.y = -0xECE;
        } else {
            pos.y = S16_AT(b, 0x32);
        }
        f_ApproachCameraPositionAndRebuildView(a, &pos);
        TAIL3AD8()
        a[0x66] = 3;
        return 1;
    case 7:
        a[0x64] |= 0x80;
        pos.x = U16_AT(b, 0x2E);
        pos.z = U16_AT(b, 0x36);
        if (S16_AT(b, 0x32) >= -0x232D) {
            pos.y = -0x232E;
        } else {
            pos.y = S16_AT(b, 0x32);
        }
        f_ApproachCameraPositionAndRebuildView(a, &pos);
        {
            Ent3AD8 *v = &D_801418D8[g_CurrentInterior];
            pos.x = v->x;
            pos.y = v->y;
            pos.z = v->z;
        }
        f_ApproachFixedPosition3D(g_Camera_u8Array_4, &pos, 0);
        a[0x66] = 3;
        return 1;
    case 5:
        a[0x64] |= 0x80;
        if (S16_AT(b, 0x2E) >= 0x4723) {
            S16_AT(b, 0x2E) = 0x4722;
        }
        pos.x = U16_AT(b, 0x2E);
        pos.y = U16_AT(b, 0x32);
        pos.z = U16_AT(b, 0x36);
        f_ApproachCameraPositionAndRebuildView(a, &pos);
        TAIL3AD8()
        a[0x66] = 3;
        return 1;
    case 1:
        if (S16_AT(b, 0x2E) < 0x17AB) {
            S16_AT(b, 0x2E) = 0x17AB;
            S16_AT(b, 0x36) = 0x2EB3;
        }
    case 0:
    case 3:
    case 4:
    case 8:
        a[0x64] |= 0x80;
        f_ApproachCameraPositionAndRebuildView(a, b + 0x2C);
        TAIL3AD8()
        a[0x66] = 3;
        return 1;
    case 9:
    default:
        a[0x64] &= 0x7F;
        return 0;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos3DDC;
extern s16 g_Camera_s16Array_6[];
#define COPY3DDC() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
void f_UpdateTempleOutsideCamera(u8 *a, u8 *b)
{
    Pos3DDC pos;

    switch (a[3]) {
    case 0:
        a[3]++;
        if (b[0x2A] == 1) {
            s16 *c = g_Camera_s16Array_6;

            c[1] = 0x167F;
            c[3] = U16_AT(b, 0x32) - 0x258;
            c[5] = 0x2219;
        } else if (b[0x2A] == 5) {
            s16 *c = g_Camera_s16Array_6;

            c[1] = 0x2EFF;
            c[3] = U16_AT(b, 0x32) - 0x258;
            c[5] = 0xB1C;
        } else if (b[0x2A] == 0x25) {
            s16 *c = g_Camera_s16Array_6;

            c[1] = 0x18BF;
            c[3] = -0x16D2;
            c[5] = 0x253D;
        }
    case 1:
        a[0x72] = 0;
        a[0x64] &= 0x7F;
        switch (b[0x2A]) {
        case 1:
            if (S16_AT(b, 0x2E) < 0x1C29) {
                COPY3DDC();
                pos.x = 0x167F;
                pos.y = U16_AT(b, 0x32) - 0x258;
                pos.z = 0x2219;
                if (f_ApproachFixedPosition3D(g_Camera_s16Array_6, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            }
            break;
        case 3:
        case 4:
        case 5:
            if (S16_AT(b, 0x2E) >= 0x3201) {
                COPY3DDC();
                pos.x = 0x2EFF;
                pos.y = U16_AT(b, 0x32);
                pos.z = 0xB1C;
                if (f_ApproachFixedPosition3D(g_Camera_s16Array_6, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            }
            break;
        case 7:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x6D2;
            break;
        case 8:
        case 9:
        case 10:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x580;
            break;
        case 0x25:
            if (S16_AT(b, 0x2E) < 0x1E54) {
                COPY3DDC();
                pos.x = 0x18BF;
                pos.y = -0x16D2;
                pos.z = 0x253D;
                if (f_ApproachFixedPosition3D(g_Camera_s16Array_6, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            } else if (S16_AT(b, 0x2E) < 0x1FC2) {
                COPY3DDC();
                pos.x = 0x1A93;
                pos.y = -0x1699;
                pos.z = 0x2182;
                if (f_ApproachFixedPosition3D(g_Camera_s16Array_6, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            } else if (S16_AT(b, 0x2E) >= 0x2261) {
                S16_AT(a, 0x26) = -0x2BC;
            }
            break;
        case 0x23:
        case 0x24:
            S16_AT(a, 0x26) = -0x2BC;
            break;
        }
        break;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos4118;
extern s16 g_Camera_s16Array_11[];
#define COPY4118() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
#define AIM4118(X, Y, Z) \
    pos.x = X; \
    pos.y = Y; \
    pos.z = Z; \
    if (f_ApproachFixedPosition3D(g_Camera_s16Array_11, &pos, 0xE0) != 0) { \
        a[0x66] = 3; \
    }
void f_UpdateTempleSection9Camera(u8 *a, u8 *b)
{
    Pos4118 pos;

    switch (a[3]) {
    case 0:
        a[3]++;
        if (b[0x2A] < 6) {
            s16 *c = g_Camera_s16Array_11;

            c[1] = 0x3860;
            c[3] = U16_AT(b, 0x32) - 0x258;
            c[5] = 0x9B5;
        } else if (b[0x2A] == 0xF) {
            s16 *c = g_Camera_s16Array_11;

            c[1] = 0x430F;
            c[3] = -0x25DC;
            c[5] = 0x965;
        }
    case 1:
        a[0x72] = 0;
        a[0x64] &= 0x7F;
        switch (b[0x2A]) {
        case 4:
        case 5:
            a[0x64] |= 0x80;
            S16_AT(a, 0xA) = U16_AT(b, 0x2E);
            if (S16_AT(a, 0xA) < 0x3542) {
                S16_AT(a, 0xA) = 0x3542;
            }
            S16_AT(a, 0xE) = U16_AT(b, 0x32);
            S16_AT(a, 0x12) = U16_AT(b, 0x36);
            f_ApproachCameraPositionAndRebuildView(a, a + 8);
            AIM4118(0x3860, -0x11DC, 0x9B5)
            break;
        case 11:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x400;
            break;
        case 12:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x480;
            break;
        case 15:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x540;
            break;
        case 6:
        case 32:
        case 40:
        case 41:
            if (S16_AT(b, 0x32) < -0x206C) {
                if (S16_AT(b, 0x2E) >= 0x4269) {
                    a[0x64] |= 0x80;
                    S16_AT(a, 0xA) = U16_AT(b, 0x2E);
                    if (S16_AT(a, 0xA) >= 0x4593) {
                        S16_AT(a, 0xA) = 0x4592;
                    }
                    S16_AT(a, 0xE) = U16_AT(b, 0x32);
                    S16_AT(a, 0x12) = U16_AT(b, 0x36);
                    f_ApproachCameraPositionAndRebuildView(a, a + 8);
                    AIM4118(0x430F, U16_AT(b, 0x32) - 0x2D0, 0x965)
                }
            } else if (S16_AT(b, 0x32) >= -0x1900) {
                if (S16_AT(b, 0x32) < -0x11F8) {
                    if (S16_AT(b, 0x2E) >= 0x434D) {
                        COPY4118();
                        AIM4118(0x41FF, -0x16DC, 0x93C)
                    }
                }
            }
            break;
        case 18:
        case 19:
            if (S16_AT(b, 0x2E) < 0x3778) {
                COPY4118();
                AIM4118(0x36B2, -0x25DC, 0x975)
            }
            break;
        case 20:
            S16_AT(a, 0xA) = 0x3680;
            S16_AT(a, 0xE) = -0x230C;
            S16_AT(a, 0x12) = 0x1105;
            a[0x64] |= 0x80;
            f_ApproachCameraPositionAndRebuildView(a, a + 8);
            AIM4118(0x3310, -0x25A4, 0xEA1)
            break;
        }
        break;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos44D4;
extern s16 g_Camera_s16Array_12[];
extern u8 g_InsideWeaponlessInterior;
extern u8 g_EventFindAnotherReflector;
#define COPY44D4() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
#define AIM44D4(X, Y, Z) \
    pos.x = X; \
    pos.y = Y; \
    pos.z = Z; \
    if (f_ApproachFixedPosition3D(g_Camera_s16Array_12, &pos, 0xE0) != 0) { \
        a[0x66] = 3; \
    }
#define SET44D4(X, Y, Z) \
    { \
        s16 *c = g_Camera_s16Array_12; \
        c[1] = X; \
        c[3] = Y; \
        c[5] = Z; \
    }
/* The camera in the last sections of the temple (0x10 and up): in some zones it stands still and only looks
 * at Tomba, in others only its limits change. */
void f_UpdateTempleInsideCamera(u8 *a, u8 *b)
{
    Pos44D4 pos;

    switch (a[3]) {
    case 0:
        a[3]++;
        /* the first point it looks at depends on where Tomba comes in */
        if (b[0x2A] == 1) {
            SET44D4(0x12DC, -0x17C3, 0x2A2A)
        } else if (b[0x2A] == 0x25) {
            SET44D4(0x15D3, -0x1951, 0x29FA)
        } else if (b[0x2A] == 0x26) {
            SET44D4(0x1C70, -0x1A98, 0x25DA)
        } else if (b[0x2A] == 0x27) {
            SET44D4(0x16F3, -0x2375, 0x2986)
        }
    case 1:
        a[0x72] = 0;
        a[0x64] &= 0x7F;
        /* the zone he is in */
        switch (b[0x2A]) {
        case 1:
            a[0x64] |= 0x80;
            if (S16_AT(b, 0x2E) >= 0x1952) {
                S16_AT(a, 0xA) = 0x1951;
                S16_AT(a, 0xE) = -0x15C4;
                S16_AT(a, 0x12) = 0x2BC2;
            } else {
                /* follow him only along a part of the way */
                if (S16_AT(b, 0x2E) < 0x170C) {
                    S16_AT(a, 0xA) = 0x170C;
                    S16_AT(a, 0x12) = 0x2FE7;
                } else {
                    S16_AT(a, 0xA) = U16_AT(b, 0x2E);
                    S16_AT(a, 0x12) = U16_AT(b, 0x36);
                }
                if (S16_AT(b, 0x32) >= -0x15C3) {
                    S16_AT(a, 0xE) = -0x15C4;
                } else {
                    S16_AT(a, 0xE) = U16_AT(b, 0x32);
                }
            }
            f_ApproachCameraPositionAndRebuildView(a, a + 8);
            AIM44D4(0x12DC, -0x17C3, 0x2A2A)
            break;
        case 21: /* outside only */
            if (g_InsideWeaponlessInterior == 0) {
                COPY44D4();
                AIM44D4(0x2945, -0x2447, 0x145F)
                if (g_TimeStopped != 0 && S16_AT(b, 0x2E) >= 0x30E7) {
                    S16_AT(b, 0x2E) = 0x30E6;
                    S16_AT(b, 0x36) = 0x184C;
                }
            }
            break;
        case 26: /* the rest change the limits or the distance */
        case 27:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x52E;
            break;
        case 30:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x380;
            break;
        case 31:
            a[0x72] = 0x40;
            S16_AT(a, 0x8C) = 0x840;
            S16_AT(a, 0x26) = 0;
            break;
        case 33:
            if (S16_AT(b, 0x2E) >= 0x35AA) {
                COPY44D4();
                AIM44D4(0x34A5, -0x1AB8, 0x916)
            }
            break;
        case 37:
            COPY44D4();
            AIM44D4(0x15D3, -0x1951, 0x29FA)
            break;
        case 38:
            a[0x64] |= 0x80;
            if (S16_AT(b, 0x36) < 0x2BF0) {
                S16_AT(a, 0xA) = 0x1B5F;
                S16_AT(a, 0xE) = -0x154C;
                S16_AT(a, 0x12) = 0x2BF0;
            } else {
                S16_AT(a, 0xA) = U16_AT(b, 0x2E);
                S16_AT(a, 0xE) = U16_AT(b, 0x32);
                S16_AT(a, 0x12) = U16_AT(b, 0x36);
            }
            f_ApproachCameraPositionAndRebuildView(a, a + 8);
            AIM44D4(0x1C70, -0x1A98, 0x25DA)
            break;
        case 39:
            a[0x64] |= 0x80;
            /* at the bottom of the stairs it stays; further on it goes with him */
            if (S16_AT(b, 0x36) < 0x3167) {
                S16_AT(a, 0xA) = 0x17DE;
                S16_AT(a, 0xE) = U16_AT(b, 0x32);
                S16_AT(a, 0x12) = 0x3167;
            } else {
                S16_AT(a, 0xA) = U16_AT(b, 0x2E);
                S16_AT(a, 0xE) = U16_AT(b, 0x32);
                S16_AT(a, 0x12) = U16_AT(b, 0x36);
            }
            f_ApproachCameraPositionAndRebuildView(a, a + 8);
            pos.x = 0x16F3;
            pos.z = 0x2986;
            /* look up at him, but never above the door */
            if (S16_AT(a, 0xE) >= -0x1A8F) {
                pos.y = U16_AT(b, 0x32) - 0x12C;
            } else {
                pos.y = -0x2375;
            }
            if (f_ApproachFixedPosition3D(g_Camera_s16Array_12, &pos, 0xE0) != 0) {
                a[0x66] = 3;
            }
            break;
        case 44: /* until the other reflector is found, look at its place */
            if (g_EventFindAnotherReflector != 0xFF) {
                COPY44D4();
                AIM44D4(0x3594, -0x25DC, 0x1B52)
            }
            break;
        }
        break;
    }
}

extern u8 g_Tomba_u8Array_8[];
extern u8 g_SceneState_u8Array_19[];
extern u8 g_AreaSection_u8_7;
extern s16 g_Camera_s16Array_18[];
#define FLOOR4A70() \
    if (g[0xE] == 0) { \
        s16 *c = g_Camera_s16Array_18; \
        if (c[3] >= -0x1130) { \
            a[0x74] = 2; \
            c[3] = -0x1130; \
            S16_AT(a, 0x4A) = -0x1130; \
        } else { \
            a[0x74] = 0; \
        } \
    } else { \
        a[0x74] = 0; \
    }
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    u8 *b = g_Tomba_u8Array_8;
    u8 *g = g_SceneState_u8Array_19;

    if (g[0xE] != 0 && f_UpdateTempleEntranceCamera(a, b) != 0) {
        return;
    }
    S16_AT(a, 0x26) = -0x190;
    S16_AT(a, 0x56) = 0;
    if (g_AreaSection_u8_7 < 9) {
        f_UpdateTempleOutsideCamera(a, b);
        FLOOR4A70()
    } else if (g_AreaSection_u8_7 < 0x10) {
        f_UpdateTempleSection9Camera(a, b);
        FLOOR4A70()
    } else {
        f_UpdateTempleInsideCamera(a, b);
        FLOOR4A70()
    }
}

void f_LoadTempleSectionDataTask();
void f_LoadTempleSectionData(void)
{
    u32 s = g_AreaSection;
    s32 v;
    u8 *g;

    if (s < 9) {
        v = 0x22;
    } else if (s < 0x10) {
        v = 0x26;
    } else if (s < 0x15) {
        v = 0x24;
    } else {
        v = 0x28;
    }
    g = (u8 *)&g_GameState;
    if (g[0x5F0] != v) {
        g[0x5F0] = v;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadTempleSectionDataTask, v, 0, 3);
        D_1F80019C = 0;
    }
}

s32 f_TestAndQueueActorForRender();
s32 f_RenderInTempleSection(Actor *actor, s32 k)
{
    s32 v;
    u32 s = g_AreaSection;

    if (s < 9) {
        v = 0;
    } else if (s < 0x10) {
        v = 1;
    } else if (s < 0x15) {
        v = 2;
    } else {
        v = 3;
    }
    if (v == k) {
        return ((s32 (*)(void *, s32, u32))f_TestAndQueueActorForRender)(actor, k, s);
    }
    return 0;
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void f_LoadAreaExtraDataTask(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

void f_LoadTempleSectionDataTask(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 8);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

extern u8 g_SceneState_u8Array_20[];
extern u8 g_AreaSection_u8_3;
extern u8 g_WaterTempleExteriorSections0To8Placements[];
extern u8 g_WaterTempleExteriorSections9To15Placements[];
extern u8 g_WaterTempleExteriorSections16To20Placements[];
extern u8 g_WaterTempleExteriorSections21PlusPlacements[];
extern u8 *g_WaterTemplePlacementTablesByScene[];
u8 *f_SpawnLastEvilPigAccessActorFromTable(Actor *a, s32 i);
static inline u8 *GS08(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB08(void)
{
    return g_SceneState_u8Array_20;
}
/* Walks a sentinel-terminated 16-byte A08 placement table, applies area and persistent quest gates, allocates
 * surviving actors, and copies position, mode, and lifecycle callback fields. */
void f_SpawnWaterTempleSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    /* outside, the table depends on the section; inside, on the scene */
    if (mode == 0) {
        if (g_AreaSection_u8_3 < 9) {
            e = g_WaterTempleExteriorSections0To8Placements;
        } else if (g_AreaSection_u8_3 < 0x10) {
            e = g_WaterTempleExteriorSections9To15Placements;
        } else if (g_AreaSection_u8_3 < 0x15) {
            e = g_WaterTempleExteriorSections16To20Placements;
        } else {
            e = g_WaterTempleExteriorSections21PlusPlacements;
        }
    } else {
        e = g_WaterTemplePlacementTablesByScene[mode];
    }
    S16_AT(actor, 0x8) = 0;
    /* 0xFF ends the table */
    if (e[0] == 0xFF) {
        return;
    }
    /* one entry: 3 type bytes, subtype, position, condition (0xA), when (0xB), callback (0xC) */
    do {
        /* when = 1: not if the area is already purified; 2: not in the other state of the area */
        if (e[0xB] == 1 && ((U16_AT(GS08(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS08()[3] != 0) {
            goto next;
        }
        /* at most 15 actors in an interior */
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* the condition: `break` = place it, `goto next` = skip it */
        switch (e[0xA]) {
        case 0:
            break;
        case 1: /* not an actor: the start position of the scene */
            if (mode == 6 || mode == 8) {
                GB08()[0x45] = 1;
            } else {
                GB08()[0x45] = 0;
            }
            U16_AT(GB08(), 8) = U16_AT(e, 4);
            U16_AT(GB08(), 0xA) = U16_AT(e, 6);
            U16_AT(GB08(), 0xC) = U16_AT(e, 8);
            break;
        case 2: /* bit already taken */
            if (!(GS08()[0x15D] & 2)) {
                break;
            }
            goto next;
        case 3:
            /* the fields below are events (0xFF = done), bits of things already taken, and steps of a quest */
            if (GS08()[0x1C3] == 1) {
                break;
            }
            goto next;
        case 4:
            if (GS08()[0x1C8] == 0) {
                break;
            }
            goto next;
        case 5:
            if (GS08()[0xA5] != 0xFF) {
                break;
            }
            if (GS08()[0x7F] != 0xFF) {
                break;
            }
            goto next;
        case 6:
            if (!(GS08()[0x1CF] & 0x20)) {
                break;
            }
            goto next;
        case 7:
            if (GS08()[0x26B] != 0) {
                goto next;
            }
            if (GS08()[0x6F] != 0xFF) {
                break;
            }
            goto next;
        case 8: /* only the first kind, and until step 2 */
            if (e[3] != 0) {
                break;
            }
            if (GS08()[0x1CB] < 2) {
                break;
            }
            goto next;
        case 9:
            if (GS08()[3] == 0) {
                goto next;
            }
            if (!((GS08()[0x1CD] >> e[3]) & 1)) {
                break;
            }
            goto next;
        case 10:
            if (GS08()[0x72] != 0xFF) {
                break;
            }
            goto next;
        case 11:
            if (GS08()[0x1CB] < 2) {
                goto next;
            }
            if (!(GS08()[0x1CF] & 0x40)) {
                break;
            }
            goto next;
        case 12:
            switch (e[3]) {
            case 0:
                if (GS08()[0x71] != 0xFF) {
                    break;
                }
                goto next;
            case 1:
                if (GS08()[0x71] == 0xFF) {
                    goto spawn;
                }
                goto next;
            }
            break;
        case 13: /* only the entrance to the Last Evil Pig is built, by its own function */
            if (GS08()[0x71] != 0xFF) {
                goto next;
            }
            p = f_SpawnLastEvilPigAccessActorFromTable(0, 0);
            if (p != NULL) {
                p->x = 0x3425;
                p->y = -0x15FE;
                p->z = 0x1033;
                p->rotY = 0x114;
            }
            goto next;
        case 14:
            switch (e[3]) {
            case 2:
                if (GS08()[0x1C8] == 2) {
                    break;
                }
                goto next;
            case 3:
                if (GS08()[0x1C8] == 0) {
                    goto next;
                }
                break;
            }
            break;
        case 15:
            switch (e[3]) {
            case 0:
                if (GS08()[0x6E] != 0xFF) {
                    break;
                }
                goto next;
            case 1:
                if (GS08()[0x6E] == 0xFF) {
                    goto spawn;
                }
                goto next;
            }
            break;
        case 16:
            if (!(GS08()[0x1D7] & 0x80)) {
                goto next;
            }
            break;
        case 17:
            if (!(GS08()[0x1D9] & 4)) {
                break;
            }
            goto next;
        case 18:
            if (GS08()[0x1DE] < 4) {
                break;
            }
            goto next;
        case 19:
            if (GS08()[0x1DE] >= 3) {
                break;
            }
            goto next;
        case 20:
            if (GS08()[0x1C1] < 10) {
                break;
            }
            goto next;
        case 22:
            if (GS08()[0xCD] & 0x80) {
                goto next;
            }
        case 21:
            if (GS08()[0x3F] == 0) {
                goto next;
            }
            break;
        case 23:
            if (GS08()[0x74] == 0) {
                break;
            }
            goto next;
        case 24:
            if (GS08()[0x1E4] == 0) {
                break;
            }
            goto next;
        case 25:
            if (GS08()[0x73] != 0xFF) {
                break;
            }
            goto next;
        case 26:
            if (GS08()[3] == 0) {
                goto next;
            }
            break;
        }
    spawn: /* place it, and remember it when it belongs to an interior */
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

extern ClutCycle D_80142EA8[];
extern s8 D_801485CC[];
/* Initializes or advances five Water Temple animated VRAM streams. Both known callers are in the reviewed
 * Water Temple scene controller. */
void f_StreamWaterTempleAnimatedVramTiles(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 24;
        p = &D_801485CC[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    if (g_TimeStopped) {
        return;
    }
    e = D_80142EA8;
    for (i = 0; i < 25; i++, e++) {
        if (--D_801485CC[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801485CC[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

extern u8 g_EventWakeUpTheGiantFish;
extern s16 g_TombaX_s8Array;
extern s16 g_TombaZ_s8Array;
/* Spawns Water Temple exterior and interior placement tables, persistent pickups, and scene resources while
 * managing interior handoff, child pruning, and controller teardown. */
void f_UpdateWaterTempleSceneController(Actor *actor) {
    u8 *g;
    Tomba *tomba;
    s32 k;
    s32 n;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnWaterTempleSceneActorsFromPlacementTable(actor, 0);
        if (g_AreaSection < 9) {
            k = 0x17;
        } else if (g_AreaSection < 0x10) {
            k = 0x1A;
        } else {
            k = 0x1C;
        }
        f_SpawnPersistentPickupPlacementTable(k, 0);
        g = g_SceneState;
        if (g[0xE] != 0 && (n = g[0xF], (u32)(n - 7) < 3)) {
            actor->subtype = n + 1;
            f_SpawnWaterTempleSceneActorsFromPlacementTable(actor, actor->subtype);
            actor->subState = 3;
        }
        f_GrayOutAreaPalettesWhileTimeStopped();
        f_SpawnTransientEffect(0x901, 0);
        f_StreamWaterTempleAnimatedVramTiles(0);
        f_InitializeUnitCircleLookup();
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnWaterTempleSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        if (g_EventWakeUpTheGiantFish != 0xFF) {
            tomba = g_Tomba;
            if (tomba->zone == 0x15 && g_TombaX_s8Array >= 0x313D && g_TombaZ_s8Array >= 0x18F8) {
                tomba->x = 0x313C;
                tomba->z = 0x18F7;
            }
        }
        f_StreamWaterTempleAnimatedVramTiles(1);
        f_PruneRetiredInteriorSceneChildren(actor);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

typedef struct { u16 x, y, z; s16 range, shift, base, mul; u8 state; u8 b1; s32 h; u8 lo; u8 hi; } AmbZone8;
extern AmbZone8 D_80142FD4[];
extern u8 g_Tomba_zone;
extern u16 g_TombaX_u16;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16;
void f_UpdateTempleAmbientSoundsWorker(Actor *actor) {
    s32 vol = 0x7FFC;
    u8 zone = g_Tomba_zone;
    s16 i;
    AmbZone8 *s;
    u32 w;
    u32 d;
    s32 v;
    s16 dx, dy, dz;
    u8 *g;

    switch (actor->state) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(6);
        for (i = 0; (u16)i < 5; i++) {
            D_80142FD4[i].state = 0;
            D_80142FD4[i].b1 = 0;
        }
        actor->state = 1;
    case 1:
        for (i = 0, g = g_SceneState; (u16)i < 5; i++) {
            s = &D_80142FD4[i];
            w = 0;
            if (zone >= s->lo && zone <= s->hi && g[0xE] == 0 && g_TimeStopped == 0) {
                dx = s->x - g_TombaX_u16;
                dy = s->y - g_TombaY_u16;
                dz = s->z - g_TombaZ_u16;
                if (i != 3) {
                    d = f_ApproximateVectorLength3D(dx, dy, dz);
                } else {
                    d = f_ApproximateVectorLength2D(dx, dz);
                }
                w = 0;
                if (d < s->range) {
                    v = s->base - (d >> s->shift);
                    if (v >= 0) {
                        if (v >= 0x80) v = 0x7F;
                        w = f_ComputeDirectionalStereoVolume(v, ratan2(dz, dx));
                    }
                    vol -= (s->mul * v) >> 7;
                }
                if (i == 4 && *(s32 *)(g + 0x48) == 0) w = 0;
            }
            if (g_ScriptedInteractionMode == 1) { w >>= 1; w &= 0x3FFF3FFF; }
            switch (s->state) {
            case 0:
                s->state = 1;
                if (s->h != 0) f_StopSoundEffectHandle(s->h);
                switch (i) {
                case 0: s->h = f_PlaySoundEffect(0x82, 0, -0x7F); break;
                case 1: s->h = f_PlaySoundEffect(0x81, 0, -0x7F); break;
                case 2: s->h = f_PlaySoundEffect(0x81, 0, -0x7F); break;
                case 3: s->h = f_PlaySoundEffect(0x82, 0, -0x7F); break;
                case 4: s->h = f_PlaySoundEffect(0x80, 0, -0x7F); break;
                }
                break;
            case 1:
                if (f_SetSoundEffectHandleVolume(s->h, w >> 16, w & 0xFFFF) == 0) {
                    s->state = 0;
                } else {
                    f_RefreshSoundEffectHandleLifetime(s->h);
                }
                break;
            }
        }
        vol >>= 2;
        if (vol < 0) vol = 0;
        f_SetCommonAudioMixTarget(vol);
        break;
    case 2:
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

extern u8 g_EventTooDarkToSee;
extern s16 g_ScriptedButtonsHeld;
void f_HoldTombaInRoom3Worker(Actor *actor) {
    Tomba *tomba = g_Tomba;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        break;
    case 1:
        if (g_EventTooDarkToSee == 0xFF) {
            actor->state = 3;
            break;
        }
        switch (actor->subState) {
        case 0:
            {
                u8 *g0 = g_SceneState;

                if (g0[0xE] != 0 && g0[0xF] == 3 && S32_AT(g0, 0x4C) != 0) {
                    actor->subState = 1;
                    g_ScriptedButtonsHeld = 0x20;
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                }
            }
            break;
        case 1:
            {
                u8 *g1 = g_SceneState;

                if (g1[7] == 2) {
                    actor->subState = 2;
                    S32_AT(g1, 0x4C) = 0;
                }
            }
            break;
        case 2:
            {
                u8 *g2 = g_SceneState;

                if (g2[0xE] == 0 && g2[7] == 0) {
                    actor->subState = 0;
                    g_ScriptedInteractionMode = 0;
                }
            }
            break;
        }
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

extern s32 f_UpdateEvent();
/* Adds the current instrument piece normally, or when it completes a three-of-four set, updates Open the
 * Water Gate, removes the four component items, grants Mermaid's Harp, and queues resource message
 * 0x71.\n\nEvent ownership atlas: completes 0x2C The Broken-Up Mermaid Harp!. */
void f_CompleteOpenWaterGateInstrumentSet(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 n;
    n = g[0x2E4] != 0;
    if (g[0x2E5] != 0) {
        n++;
    }
    if (g[0x2E6] != 0) {
        n++;
    }
    if (g[0x2E7] != 0) {
        n++;
    }
    if (n == 3) {
        if (f_UpdateEvent(0x2C) < 0) {
            return;
        }
        f_AddItemWithMessage(S16_AT(a, 0x68), 1);
        f_RemoveItemWithoutMessage(0xA0, 1);
        f_RemoveItemWithoutMessage(0xA1, 1);
        f_RemoveItemWithoutMessage(0xA2, 1);
        f_RemoveItemWithoutMessage(0xA3, 1);
        f_AddItemWithoutMessage(0xA4, 1);
        f_QueueResourceMessage(0x71, 0x41);
    } else {
        f_AddItemWithMessage(S16_AT(a, 0x68), 1);
    }
}

/* Updates the Crystal Claw pickup variant. During its scripted phase it moves toward fixed Water Temple
 * coordinates with a small vertical arc, then restores ordinary pickup activity for the native item-0x9E
 * grant path. */
void f_UpdateCrystalClawPickupMovement(u8 *a)
{
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
        f_UpdatePickupBlinkRenderFlag(a, 1);
    }
    if (a[5] == 1) {
        switch (a[6]) {
        case 0:
            S16_AT(a, 0x50) = -0x20;
            S16_AT(a, 0x40) = 0x20;
            S16_AT(a, 0x48) = (0x30C6 - S16_AT(a, 0x2E)) >> 5;
            S16_AT(a, 0x4A) = (-0xEA8 - S16_AT(a, 0x32)) >> 5;
            S16_AT(a, 0x4C) = (0x11DC - S16_AT(a, 0x36)) >> 5;
            a[6]++;
            break;
        case 1:
            U16_AT(a, 0x2E) += U16_AT(a, 0x48);
            U16_AT(a, 0x36) += U16_AT(a, 0x4C);
            U16_AT(a, 0x32) += U16_AT(a, 0x4A);
            U16_AT(a, 0x50) += 2;
            U16_AT(a, 0x32) += U16_AT(a, 0x50);
            if (--S16_AT(a, 0x40) == 0) {
                a[0] = 1;
                a[5] = 0;
            }
            break;
        }
    }
}

extern s32 g_FileTableEntry24;
extern s8 D_800BFA33;
extern s32 g_FileTableEntry10;
extern u8 D_801486EC[];
extern u8 g_TombaZone_s8Array;
extern u8 D_800BFA54;
/* f_InitializeTemplePickupModel, inlined */
static inline void f_InitializeTemplePickupModel_inl(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0x17, 5) == 0) {
        s16 *p = *(s16 **)(a + 0xC0);
        *(s32 *)(a + 0x3C) = g_FileTableEntry24;
        *p -= 0x64;
        if (a[5] == 0) {
            a[0] = 1;
        }
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x14;
        *(s16 *)(a + 0x86) = 0x32;
        f_SetPickupWhiteTintEnabled(a, 1);
    }
}
/* f_InitializeTemplePickupSprite16, inlined */
static inline void f_InitializeTemplePickupSprite16_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    S16_AT(a, 0x5A) = 0;
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_801486EC, 16);
    a[0] = 1;
    S16_AT(a, 0x80) = 0x14;
    S16_AT(a, 0x82) = 0x28;
    S16_AT(a, 0x84) = 0x14;
    S16_AT(a, 0x86) = 0x28;
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* f_InitializeTemplePickupSprite1, inlined */
static inline void f_InitializeTemplePickupSprite1_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    S16_AT(a, 0x5A) = 0;
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_801486EC, 1);
    S16_AT(a, 0x68) = 0xA1;
    a[0] = 1;
    S16_AT(a, 0x80) = 0x28;
    S16_AT(a, 0x82) = 0x50;
    S16_AT(a, 0x84) = 0x28;
    S16_AT(a, 0x86) = 0x50;
    S16_AT(a, 0x60) = S16_AT(a, 0x32);
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* f_InitializeTemplePickupSprite7, inlined */
static inline void f_InitializeTemplePickupSprite7_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    S16_AT(a, 0x5A) = 0;
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_801486EC, 7);
    S16_AT(a, 0x68) = 0xA5;
    a[0] = 1;
    S16_AT(a, 0x80) = 0x28;
    S16_AT(a, 0x82) = 0x50;
    S16_AT(a, 0x84) = 0xA;
    S16_AT(a, 0x86) = 0x14;
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* f_InitializeTemplePickupSprite3, inlined */
static inline void f_InitializeTemplePickupSprite3_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    S16_AT(a, 0x5A) = 0;
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 0;
    S32_AT(a, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_801486EC, 3);
    S16_AT(a, 0x68) = 0xA3;
    a[0x2A] = 0x1A;
    S16_AT(a, 0x80) = 0x64;
    S16_AT(a, 0x82) = 0xC8;
    S16_AT(a, 0x84) = 0x28;
    S16_AT(a, 0x86) = 0x50;
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* f_UpdateWaterTempleQuestItemPickupState1, inlined */
static inline void f_UpdateWaterTempleQuestItemPickupState1_inl(u8 *p)
{
    f_TestAndQueueActorForRender(p);
    if (g_TombaZone_s8Array == 0x1A) {
        p[0] = 1;
    } else {
        p[0] = 2;
    }
    f_UpdatePickupBlinkRenderFlag(p, 0);
}
/* f_CollectRoundCogPickup, inlined */
static inline void f_CollectRoundCogPickup_inl(void *arg0) {
    if (f_StartEvent(0x2B) >= 0) {
        f_AddItemWithMessage(0x27, 1);
        f_DespawnGrabbedItem(arg0);
    }
    S8_AT(arg0, 4) = 3;
}
/* f_Collect100YearAmuletPickup, inlined */
static inline void f_Collect100YearAmuletPickup_inl(void *arg0) {
    if (f_StartEvent(0x89) >= 0) {
        f_GrantNonGemPickupReward(arg0);
        g_GameState.pad1[0xCC] |= 0x80;
    }
    S8_AT(arg0, 4) = 3;
}
/* Shared lifecycle for Water Temple quest pickups. Modes cover Crystal, Round Cog, the water-tank reward,
 * 100-Year Amulet, and Low-Pitch Pearl, including their event and persistent-state updates.\n\nEvent
 * ownership atlas: starts 0x2B Open the Water Gate, 0x89 100-Year-Old Man. */
void f_UpdateWaterTempleQuestItemPickupActor(u8 *a)
{
    u16 t;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            f_InitializeTemplePickupModel_inl(a);
            break;
        case 1:
            f_InitializeTemplePickupSprite16_inl(a);
            break;
        case 2:
            f_InitializeTemplePickupSprite1_inl(a);
            break;
        case 3:
            f_InitializeTemplePickupSprite7_inl(a);
            break;
        case 4:
            f_InitializeTemplePickupSprite3_inl(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateCrystalClawPickupMovement(a);
            break;
        case 1:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdatePickupBlinkRenderFlag(a, 0);
            }
            break;
        case 2:
            f_TestAndQueueActorForRender(a);
            t = (*(u16 *)(a + 0x40) + 0x40) & 0xFFF;
            *(u16 *)(a + 0x40) = t;
            *(s16 *)(a + 0x32) = *(u16 *)(a + 0x60) + (rsin(t) >> 8);
            f_UpdatePickupBlinkRenderFlag(a, 0);
            break;
        case 3:
            f_TestAndQueueActorForRender(a);
            f_UpdatePickupBlinkRenderFlag(a, 0);
            break;
        case 4:
            f_UpdateWaterTempleQuestItemPickupState1_inl(a);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            f_AddItemWithMessage(0x9E, 1);
            f_DespawnGrabbedItem(a);
            D_800BFA33 = 2;
            a[4] = 3;
            break;
        case 1:
            f_CollectRoundCogPickup_inl(a);
            break;
        case 2:
            f_GrantNonGemPickupReward(a);
            g_GameState.pad1[0x1CE] |= 0x40;
            a[4] = 3;
            break;
        case 3:
            f_Collect100YearAmuletPickup_inl(a);
            break;
        case 4:
            f_GrantNonGemPickupReward(a);
            D_800BFA54 = 1;
            a[4] = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_InitializeTemplePickupModel(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0x17, 5) == 0) {
        s16 *p = *(s16 **)((u8 *)&actor->parts[0]);
        AS_S32(actor->resource) = g_FileTableEntry24;
        *p -= 0x64;
        if (actor->subState == 0) {
            actor->flags = 1;
        }
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x14;
        actor->height = 0x32;
        f_SetPickupWhiteTintEnabled(actor, 1);
    }
}

void f_CollectTempleCrystal(Actor *actor) {
    f_AddItemWithMessage(0x9E, 1);
    f_DespawnGrabbedItem(actor);
    D_800BFA33 = 2;
    actor->state = 3;
}

void f_UpdateWaterTempleQuestItemPickupActor();
s32 f_SpawnWaterTempleQuestItemPickupActor(Actor *actor)
{
    Actor *p = f_AllocateActor(actor, 1, 5, 3);

    if (p == NULL) {
        return 0;
    }
    p->callback = f_UpdateWaterTempleQuestItemPickupActor;
    p->subtype = 0;
    p->subState = 1;
    p->x = *(s16 *)(actor->parts[5] + 0x2C);
    p->y = *(s16 *)(actor->parts[5] + 0x30);
    p->z = *(s16 *)(actor->parts[5] + 0x34);
    return 1;
}

void f_InitializeTemplePickupSprite16(Actor *actor) {
    actor->renderKind = 0x10;
    actor->unk47 = 0;
    S16_AT(actor, 0x5A) = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    S32_AT(actor, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 16);
    actor->flags = 1;
    actor->radius = 0x14;
    actor->width = 0x28;
    actor->heightOffset = 0x14;
    actor->height = 0x28;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

void f_RenderBlinkingPickup_801163B0(Actor *actor) {
    if (f_TestAndQueueActorForRender() != 0) {
        f_UpdatePickupBlinkRenderFlag(actor, 0);
    }
}

/* Starts Crystal Panel Blocks a Hole, grants Round Cog item 0x27 with its acquired message, despawns the
 * grabbed pickup, and retires the actor.\n\nEvent ownership atlas: starts 0x2B Open the Water Gate. */
void f_CollectRoundCogPickup(Actor *actor) {
    if (f_StartEvent(0x2B) >= 0) {
        f_AddItemWithMessage(0x27, 1);
        f_DespawnGrabbedItem(actor);
    }
    actor->state = 3;
}

void f_InitializeTemplePickupSprite1(Actor *actor) {
    actor->renderKind = 0x10;
    actor->unk47 = 0;
    S16_AT(actor, 0x5A) = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 1);
    actor->unk68 = 0xA1;
    actor->flags = 1;
    actor->radius = 0x28;
    actor->width = 0x50;
    actor->heightOffset = 0x28;
    actor->height = 0x50;
    actor->unk60 = actor->y;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

void f_UpdateHoveringPickup(Actor *actor) {
    u16 temp_a0;

    f_TestAndQueueActorForRender();
    temp_a0 = (actor->timer + 0x40) & 0xFFF;
    actor->timer = temp_a0;
    actor->y = (s16) (actor->unk60 + (rsin(temp_a0) >> 8));
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}

void f_CollectTempleHiddenPickup(void *arg0) {
    f_GrantNonGemPickupReward();
    g_GameState.pad1[0x1CE] |= 0x40;
    S8_AT(arg0, 4) = 3;
}

void f_InitializeTemplePickupSprite7(Actor *actor) {
    actor->renderKind = 0x10;
    actor->unk47 = 0;
    S16_AT(actor, 0x5A) = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 7);
    actor->unk68 = 0xA5;
    actor->flags = 1;
    actor->radius = 0x28;
    actor->width = 0x50;
    actor->heightOffset = 0xA;
    actor->height = 0x14;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

void f_QueueBlinkingPickupForRender(Actor *actor) {
    f_TestAndQueueActorForRender();
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}

/* Starts 100-Year-Old Man, grants the pickup through the native non-gem path, records event bit 0x80, and
 * retires the actor.\n\nEvent ownership atlas: starts 0x89 100-Year-Old Man. */
void f_Collect100YearAmuletPickup(Actor *actor) {
    if (f_StartEvent(0x89) >= 0) {
        f_GrantNonGemPickupReward(actor);
        g_GameState.pad1[0xCC] |= 0x80;
    }
    actor->state = 3;
}

void f_InitializeTemplePickupSprite3(Actor *actor) {
    actor->renderKind = 0x10;
    actor->unk47 = 0;
    S16_AT(actor, 0x5A) = 0;
    S16_AT(actor, 0x5C) = 0;
    actor->renderMode = 0;
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 3);
    actor->unk68 = 0xA3;
    actor->zone = 0x1A;
    actor->radius = 0x64;
    actor->width = 0xC8;
    actor->heightOffset = 0x28;
    actor->height = 0x50;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

void f_UpdateClamshellLidActor();
extern u8 g_EventOpenTheWaterGate;
void f_UpdateWaterTempleQuestItemPickupState1(Actor *actor)
{
    f_TestAndQueueActorForRender(actor);
    if (g_TombaZone_s8Array == 0x1A) {
        actor->flags = 1;
    } else {
        actor->flags = 2;
    }
    f_UpdatePickupBlinkRenderFlag(actor, 0);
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
            z = k * actor->velZ;
            y = k * actor->velY;
            POS_X(actor) -= x;
            POS_Z(actor) -= z;
            POS_Y(actor) += y;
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

typedef struct { s16 x, y, z, pad; } SVec3;
typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { s16 x, y; } XY69;
#define G69_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define G69_rtps() __asm__ volatile(".word 0x4A180001")
#define G69_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define G69_stsxy2(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define G69_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern s32 D_1F800080_s32_2;
extern s32 D_801485E8[];
extern SVec3 g_ScratchVectorA;
extern u32 *g_RenderOrderingTables;
extern void *g_UiPrimitiveCursor;
extern Mat g_ScratchMatrix0_Mat;
extern u16 g_Camera[];
extern s32 D_801450D8;
/* Draws 32 bubbles that drift in the water around the camera. Each one has a fixed place in a cube of 0x800
 * that is repeated everywhere, and a line joins it to where it was on the screen the last time. */
void f_DrawAreaEffect01(u8 *arg0)
{
    /* px = where each one was on the screen (0x7FFF = nowhere) */
    u8 *a = arg0;
    s32 *zp;
    s32 *fl = &D_1F800080;
    s16 *px;
    s32 c1, c2, c3;
    u8 *cam;
    u8 *p;
    s32 i;
    s32 dx, dy, dz;
    s32 ox, oy, oz;
    s32 seed;
    SVec3 v;
    s32 rx, ry, rz, x, y, z;
    u32 *ot;

    zp = &D_1F800080_s32_2;
    px = (s16 *)D_801485E8;
    cam = (u8 *)g_Camera;
    p = g_UiPrimitiveCursor;
    seed = S32_AT(a, 0x50);
    dx = S16_AT(cam, 0x34);
    dy = S16_AT(cam, 0x36);
    dz = S16_AT(cam, 0x38);
    dx <<= 11;
    /* the centre of the cube, in front of the camera */
    dy <<= 11;
    dz <<= 11;
    dx >>= 12;
    dy >>= 12;
    dz >>= 12;
    v.x = U16_AT(cam, 2) - 0x400;
    v.y = U16_AT(cam, 6) - 0x400;
    v.z = U16_AT(cam, 0xA) - 0x400;
    v.x += dx;
    v.z += dz;
    v.y += dy;
    /* how much has moved since the last frame */
    dx = S16_AT(a, 0x2C) - v.x;
    dy = S16_AT(a, 0x2E) - v.y;
    dz = S16_AT(a, 0x30) - v.z;
    ox = S16_AT(a, 0x48);
    oy = S16_AT(a, 0x4A);
    oz = S16_AT(a, 0x4C);
    SetRotMatrix(cam + 0x28);
    ApplyRotMatrix(&v, g_ScratchMatrix0_Mat.t);
    g_ScratchMatrix0_Mat.t[0] += S32_AT(cam, 0x3C);
    g_ScratchMatrix0_Mat.t[1] += S32_AT(cam, 0x40);
    g_ScratchMatrix0_Mat.t[2] += S32_AT(cam, 0x44);
    SetTransMatrix(&g_ScratchMatrix0_Mat);
    __asm__("" : "+r"(zp));
    /* one bubble: its place from the random numbers, always the same ones */
    for (i = 32; i > 0; i--, px += 2) {
        rx = seed >> 16;
        g_ScratchVectorA.x = (x = rx + dx) & 0x7FF;
        seed = seed * D_801450D8 + 1;
        ry = seed >> 16;
        y = ry + dy;
        g_ScratchVectorA.y = y & 0x7FF;
        seed = seed * D_801450D8 + 1;
        rz = seed >> 16;
        z = rz + dz;
        g_ScratchVectorA.z = z & 0x7FF;
        G69_ldv0(&g_ScratchVectorA);
        seed = seed * D_801450D8 + 1;
        G69_rtps();
        G69_stflg(fl);
        /* behind the camera */
        if (*fl < 0) {
            *(s32 *)px = 0x7FFF7FFF;
            continue;
        }
        G69_stsxy2(p + 8);
        G69_stsz3(zp);
        {
            s32 zz = *zp;
            s32 q2;
            s32 e;
            __asm__("");
            q2 = zz >> 2;
            e = zz >> 12;
            *zp = (q2 >> e) + (e << 9);
        }
        /* the depth, for the drawing list */
        if ((u32)(*zp - 4) >= 0x7FC) {
            *zp = -1;
        }
        /* too far or too near */
        if (*zp < 0) {
            *(s32 *)px = 0x7FFF7FFF;
            continue;
        }
        c1 = x ^ (rx + ox);
        c2 = y ^ (ry + oy);
        c3 = z ^ (rz + oz);
        c1 &= 0x800;
        c2 &= 0x800;
        c3 &= 0x800;
        /* it has gone out at one side of the cube and in at the other: no line this time */
        if (c1 || c2 || c3) {
            *(s32 *)px = 0x7FFF7FFF;
            continue;
        }
        /* the line, doubled in length */
        if (*px != 0x7FFF) {
            S32_AT(p, 4) = 0x52FFFFFF;
            S32_AT(p, 0xC) = 0x808080;
            {
                s32 d0 = *px - S16_AT(p, 8);
                s32 d1 = px[1] - S16_AT(p, 0xA);
                d0 <<= 1;
                d1 <<= 1;
                U16_AT(p, 0x10) = U16_AT(p, 8) + d0;
                U16_AT(p, 0x12) = U16_AT(p, 0xA) + d1;
            }
            /* link it and its drawing mode into the list */
            do {
            {
                s32 zi = *zp; u32 *o1 = g_RenderOrderingTables + zi;
                S32_AT(p, 0) = *o1 | 0x04000000;
                *o1 = (u32)p;
            }
            } while (0);
            *px = U16_AT(p, 8);
            px[1] = U16_AT(p, 0xA);
            p += 0x14;
            __asm__("" : "+r"(p));
            SetDrawMode(p, 0, 1, 0x15, 0);
            do {
            {
                s32 zi = *zp; u32 *o2 = g_RenderOrderingTables + zi;
                S32_AT(p, 0) = *o2 | 0x02000000;
                *o2 = (u32)p;
            }
            } while (0);
            p += 0xC;
        } else {
            /* remember the place for the next frame */
            *px = U16_AT(p, 8);
            px[1] = U16_AT(p, 0xA);
        }
    }
    g_UiPrimitiveCursor = p;
    S16_AT(a, 0x48) = dx;
    S16_AT(a, 0x4A) = dy;
    S16_AT(a, 0x4C) = dz;
}

extern u8 D_80144BEC[];
void f_UpdateAreaEffect03(u8 *a) {
    Tomba *tomba = g_Tomba;
    s32 v, n, w, k;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
        S32_AT(a, 0x58) = tomba->facing;
        S16_AT(a, 0x4E) = 0;
        S32_AT(a, 0x3C) = (s32)D_80144BEC;
        S16_AT(a, 0x32) = -0x14;
    case 1:
        if (tomba->swimming == 0) {
            a[4] = 2;
        }
        if (++a[5] == 3) {
            a[5] = 0;
            a[0x29] += 0x20;
        }
        {
            u16 x = g_TombaX_u16;
            u16 z = g_TombaZ_u16;
            u16 y;
            S16_AT(a, 0x2C) = x;
            y = g_TombaY_u16;
            S16_AT(a, 0x30) = z;
            S16_AT(a, 0x2E) = y + 0x14;
        }
        S16_AT(a, 0x2C) += (tomba->matrix[0] * 15) >> 11;
        S16_AT(a, 0x2E) += (tomba->matrix[3] * 15) >> 11;
        S16_AT(a, 0x30) += (tomba->matrix[6] * 15) >> 11;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x4A) = tomba->rotY;
        S16_AT(a, 0x4C) = tomba->rotZ;
        if (S32_AT(a, 0x58) != tomba->facing) {
            S32_AT(a, 0x58) = tomba->facing;
            S16_AT(a, 0x4E) = 0;
        }
        S16_AT(a, 0x4E) += (__builtin_abs((s16)tomba->speed >> 1) - S16_AT(a, 0x4E)) >> 3;
        n = S16_AT(a, 0x4E) >> 9;
        n += 5;
        if (n >= 0x10) {
            n = 0xF;
        }
        v = (n + 0x10) << 16;
        __asm__ volatile("");
        w = n | 0x1000;
        S32_AT(a, 0x50) = v | w;
        w = __builtin_abs(tomba->speed);
        w -= 0x28;
        if (w > 0x1000) {
            w = 0;
        } else if (w < 0) {
            w = 0x1000;
        } else {
            w = 0x1000 - w;
        }
        S32_AT(a, 0x54) = w;
        a[1] = tomba->active;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u16 a, b; } Pair6F70;
extern u16 D_80143CF8[];
extern u8 D_80143CFC[];
void f_UpdateAreaEffect04(Actor *actor) {
    u8 *o = actor->linked;
    s32 p; u8 t; s32 y; s32 x;
    switch (actor->state) {
    case 0:
        S16_AT(actor, 0x32) = -0x28;
        y = (s32)D_80143CF8;
        x = *(u16 *)y;
        AS_S32(actor->sequence) = 0;
        y = ((u16 *)y)[1];
        actor->state = 1;
        actor->step = 0x32;
        actor->subState = 0;
        S32_AT(actor, 0x50) = 0;
        S32_AT(actor, 0x58) = 0x1000;
        actor->speed = x;
        S16_AT(actor, 0x46) = y;
    case 1:
    case 2:
        p = AS_S32(actor->sequence);
        POS_Z(actor) = p;
        if (p == 0) {
            p = (s32)D_80143CFC;
            AS_S32(actor->sequence) = p;
            POS_Z(actor) = p;
        }
        if (actor->state == 1) {
            switch (actor->subState) {
            case 0:
                S32_AT(actor, 0x50) += 0x22;
                U32_AT(actor, 0x58) >>= 1;
                if (U32_AT(actor, 0x50) >= 0x400) {
                    S32_AT(actor, 0x54) = 0;
                    actor->subState++;
                }
                break;
            case 1:
                x = S32_AT(actor, 0x54);
                S32_AT(actor, 0x50) = ((rsin(x) << 9) >> 12) + 0x400;
                S32_AT(actor, 0x54) += 0x199;
                break;
            }
            if (o[4] >= 2 || (t = actor->step--, t == 0)) {
                actor->state = 2;
            } else {
                actor->x = U16_AT(o, 0x32) - 0x6E;
                actor->xFrac = U16_AT(o, 0x2E) - ((S16_AT(o, 0x98) * 5) >> 9);
                actor->yFrac = U16_AT(o, 0x36) - ((S16_AT(o, 0xA4) * 5) >> 9);
            }
        } else {
            S32_AT(actor, 0x58) += 0x200;
            y = S32_AT(actor, 0x50);
            if ((u32)y < 0x81) {
                actor->state = 3;
                return;
            }
            S32_AT(actor, 0x50) = y - 0x66;
        }
        actor->active = o[1];
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80144508[];
void f_UpdateAreaEffect05(Actor *actor) {
    s32 st;
    u8 *p;

    st = actor->state;
    p = actor->linked;
    switch (st) {
    case 0:
        actor->state++;
        actor->subState = 0x2D;
        AS_PTR(actor->resource) = D_80144508;
        actor->onGround = 0;
        actor->unk4E = 0;
        actor->y = -0x14;
        do {
            st = actor->state;
        } while (0);
    case 1:
    case 2:
        actor->active = 1;
        if (st == 1) {
            actor->unk4E += (0x100 - actor->unk4E) >> 3;
            if (p[4] >= 2) {
                actor->state = 2;
            } else {
                u8 c = actor->subState;
                actor->subState += 0xFF;
                if (c == 0) {
                    actor->state = 2;
                }
            }
        } else {
            actor->unk4E += -actor->unk4E >> 3;
            if (actor->unk4E <= 0x20) {
                actor->state = 3;
            }
        }
        { s32 w = actor->unk4E * 3; st = w >> 5;
        st += 3;
        w = (st + 0x10) << 16;
        st |= 0x1000;
        S32_AT(actor, 0x50) = w | st; }
        S32_AT(actor, 0x54) = (0x100 - actor->unk4E) << 2;
        actor->onGround += 3;
        if (actor->onGround >= 0x38) {
            actor->onGround -= 0x38;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 vx, vy, vz, pad; } SV_7a9b;
extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern s32 D_1F800090_s32;
void f_DrawGeyserQuadStream(u8 *s, s32 dv, s16 dz, s32 du)
{
    SV_7a9b v[4];
    s32 flag;
    s32 otz;
    u8 *t = g_UiPrimitiveCursor_u8Ptr;
    s32 *dq = &D_1F800090_s32;
    s32 *flg = &flag;
    u32 *ot;
    s32 n;
    s32 uv;

    do {
        n = *(s32 *)(s + 4);
        v[0].vx = s[0x1C] << 8;
        v[0].vy = (s32)(s[0x1E] << 24) >> 16;
        v[0].vz = (s32)(s[0xF] << 24) >> 16;
        v[1].vx = s[0x1D] << 8;
        v[1].vy = s[0x1F] << 8;
        v[1].vz = s[0x13] << 8;
        v[2].vx = s[0x20] << 8;
        v[2].vy = s[0x22] << 8;
        v[2].vz = s[0x17] << 8;
        gte_ldv3(&v[0], &v[1], &v[2]);
        v[3].vx = s[0x21] << 8;
        v[3].vy = s[0x23] << 8;
        v[3].vz = s[0x1B] << 8;
        __asm__ volatile(".word 0x4A280030");
        gte_stflg(flg);
        if (flag < 0) {
            continue;
        }
        gte_stsxy3_gt4(t);
        gte_ldv0(&v[3]);
        *(s32 *)(t + 0xC) = *(s32 *)s;
        __asm__ volatile(".word 0x4A180001");
        gte_stflg(flg);
        if (flag < 0) {
            continue;
        }
        gte_stsxy(t + 0x2C);
        *(s32 *)(t + 0x18) = n & 0x7FFFFF;
        __asm__ volatile(".word 0x4B68002E");
        gte_stotz(&otz);
        otz += dz;
        otz = (otz >> (otz >> 10)) + ((otz >> 10) << 9);
        if ((u32)(otz - 4) >= 0x7FC) {
            otz = -1;
        }
        if (otz < 0) {
            continue;
        }
        uv = *(s32 *)(s + 8);
        *(s32 *)(t + 0x24) = uv;
        *(s32 *)(t + 0x30) = uv >> 16;
        t[0xC] += du;
        t[0x18] += du;
        t[0xD] += dv;
        t[0x19] += dv;
        t[0x24] += du;
        t[0x30] += du;
        t[0x25] += dv;
        t[0x31] += dv;
        gte_lddp(*dq);
        gte_ldrgb3(s + 0xC, s + 0x10, s + 0x14);
        gte_dpct();
        gte_strgb3(t + 4, t + 0x10, t + 0x1C);
        if (n & 0x40000000) {
            t[7] = 0x3E;
        } else {
            t[7] = 0x3C;
        }
        gte_ldrgb(s + 0x18);
        gte_dpcs();
        gte_strgb(t + 0x28);
        do {
            { u32 *b = g_RenderOrderingTables; ot = b + otz; }
            *(u32 *)t = *ot | 0xC000000;
            *ot = (u32)t;
        } while (0);
        t += 0x34;
    } while (s += 0x24, n > 0);
    g_UiPrimitiveCursor_u8Ptr = t;
}

typedef struct { s8 r, g, b; } C3;
typedef struct { s32 w[6]; } TA;
typedef struct { s32 w[9]; } TB;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern C3 D_801098D4;
extern TA D_801098D8;
extern TB D_801098F0;
extern u8 D_80145000[];
extern u8 D_800A1CD4[];
extern u8 D_800A1CCC[];
void f_DrawGeyserColumn(u8 *a)
{
    SV_7a9b pos;
    SV_7a9b rot;
    C3 col;
    TA ta;
    TB tb;
    s16 *q = (s16 *)(a + 0x60);
    s32 *dq = &D_1F800090_s32;
    s32 i;
    s32 k;
    u8 m;

    col = D_801098D4;
    ta = D_801098D8;
    tb = D_801098F0;
    pos.vx = U16_AT(a, 0x2E);
    pos.vy = U16_AT(a, 0x32);
    pos.vz = U16_AT(a, 0x36);
    col.g = (q[2] << 6) / 312;
    gte_ldfcdir(0, 0, 0);
    i = 0;
    k = q[4];
    S16_AT(a, 0x58) = 0;
    *dq = k;
    for (; i < 4; i++) {
        f_SetEffectTransformWithYaw(&pos, &col, a + 0x54);
        f_DrawGeyserQuadStream(D_80145000, ((u8 *)q)[1], 0, ((u8 *)q)[0]);
        U16_AT(a, 0x5A) += 0x400;
    }
    gte_ldfcdir(0, 0, 0x1000 - q[4]);
    i = 0;
    *dq = (q[4] >> 2) + 0xC00;
    S16_AT(a, 0x58) = 0x800;
    m = 0x80;
    col.g = m;
    for (; i < 4; i++) {
        f_SetEffectTransformWithYaw(&pos, &col, a + 0x54);
        f_DrawGeyserQuadStream(D_80145000, m - ((u8 *)q)[1], 0, m - ((u8 *)q)[0]);
        U16_AT(a, 0x5A) += 0x400;
    }
    *dq = q[4];
    f_SetEffectRenderTransform(&pos, D_800A1CD4, D_800A1CCC);
    f_DrawPackedGouraudQuadStream(ta.w[((u8 *)q)[2]], 0, 0, 0);
    rot.vx = 0;
    rot.vz = 0;
    rot.vy = ratan2(pos.vx - g_Camera_s16Array_10[1], pos.vz - g_Camera_s16Array_10[5]);
    { s16 c = 0x22; pos.vy = pos.vy + c - (u16)q[2]; }
    f_SetEffectRenderTransform(&pos, D_800A1CD4, &rot);
    f_DrawPackedGouraudQuadStream(tb.w[((u8 *)q)[3]], 0, 0, 0);
}

typedef struct { s16 x, y, z, pad; } SVecL;
extern u8 D_8009D5FC[];
extern s32 D_8009D5F8;
extern u8 D_80143C5C[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define GTE_LDDQ60_SPLIT() \
    { \
        __asm__ volatile("addiu $10, $0, 6; ctc2 $10, $27" : : : "$10"); \
        __asm__ volatile("addiu $10, $0, 0; ctc2 $10, $28" : : : "$10"); \
    }
/* Draws sparks at a fixed place of the temple: two lines of them, and ten more that fly around the first
 * one. */
void f_DrawAreaEffect08(Actor *a0)
{
    SVecL u;
    SVecL v;
    SVecL w;
    Actor *a = a0;
    s32 seed;
    s32 *p90 = &D_1F800090_s32;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    u8 *tbl;
    s32 i;
    s32 j;
    s32 l;
    s32 r, n, ang, k, h;
    s32 t;
    s32 m;
    s32 c;

    GTE_LDDQ60_SPLIT();
    tbl = D_80143C5C;
    c = (u16)(g_FrameCounter_u16 % 6u);
    /* the first line; odd ones to one side */
    for (i = 0; i < 8; i++) {
        if (i & 1) {
            u.x = (i * -0x432) / 8;
            u.z = (i * 0x217) / 8;
        } else {
            u.x = (i * 0x440) / 8;
            u.z = (i * -0x21F) / 8;
        }
        u.y = i * 0x28;
        u.x += 0x33CA;
        u.y -= 0x2970;
        u.z += 0x1E0F;
        f_SetEffectRenderTransform(&u, D_800A1CD4, (u8 *)&a->velX);
        LDV0(&u);
        /* a sprite of six frames, each spark one frame further */
        if (f_ProjectEffectPointToScreenAndDepth(a->y) == 0) {
            *p90 = 0;
            *p84 <<= 2;
            *p88 = *p84;
            f_DrawActorSpriteStream(a, tbl + c * 8);
        }
        c++;
        if (c >= 6) {
            c = 0;
        }
    }
    /* later, a second line that goes up */
    if (a->subState >= 0x24) {
        GTE_LDDQ60_SPLIT();
        tbl = D_80143C5C;
        c = (u16)(g_FrameCounter_u16 % 6u);
        for (j = 0; j < 8; j++) {
            u.x = 0x2DC2;
            u.y = (j * -0x677) / 8 - 0x21FF;
            u.z = 0x2134;
            f_SetEffectRenderTransform(&u, D_800A1CD4, (u8 *)&a->velX);
            LDV0(&u);
            if (f_ProjectEffectPointToScreenAndDepth(a->y) == 0) {
                *p90 = 0;
                *p84 <<= 1;
                *p88 = *p84;
                f_DrawActorSpriteStream(a, tbl + c * 8);
            }
            c++;
            if (c >= 6) {
                c = 0;
            }
        }
    }
    seed = 0x12D687;
    GTE_LDDQ60_SPLIT();
    tbl = D_8009D5FC;
    /* the ones that fly around; their random numbers are always the same */
    for (l = 0; l < 10; l++) {
        r = seed & 0x3F;
        seed = seed * 5 + 1;
        n = seed & 0x3F;
        seed = seed * 5 + 1;
        ang = seed;
        seed = seed * 5 + 1;
        t = seed + (g_FrameCounter_u16 << 8);
        seed = seed * 5 + 1;
        t &= 0xFFF;
        h = 0x30 - n;
        k = (t * 13) >> 12;
        m = r * k;
        /* from which point of the line it comes */
        if (l & 1) {
            w.x = (l * -0x432) / 10;
            w.z = (l * 0x217) / 10;
        } else {
            w.x = (l * 0x440) / 10;
            w.z = (l * -0x21F) / 10;
        }
        w.y = l << 5;
        w.x += 0x33C8;
        w.y -= 0x28DA;
        w.z += 0x1E0B;
        v.x = w.x + ((rcos(ang) * m) >> 12);
        v.z = w.z + ((rsin(ang) * m) >> 12);
        /* further out and lower as it gets older */
        v.y = w.y + (h + k * 3) * k;
        {
            SVecL *pv = &v;

            f_SetEffectRenderTransform(pv, D_800A1CD4, (u8 *)&a->velX);
            LDV0(pv);
            /* draw it */
            if (f_ProjectEffectPointToScreenAndDepth(a->y) == 0) {
                *p90 = 0;
                *p88 = *p84;
                f_DrawProjectedSpriteDefinitionStream(tbl + k * 16, D_8009D5F8);
            }
        }
    }
}

typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ViewMatrix_Mat;
extern s32 D_1F800014_s32Array[];
extern CamT g_Camera_CamT_2;
extern RingVec D_80148668[];
/* Draws a ring of seven triangles that grows from a point, each one twice, the light one and its dark shadow
 * a little lower; it fades as it grows. */
void f_DrawExpandingFadingRing(u8 *arg0)
{
    u8 *a = arg0;
    Mat *m = &g_ScratchMatrix0_Mat;
    s32 s = S16_AT(a, 0x50);
    s16 c;
    s32 dq;
    u32 col;
    u32 *p;
    u32 *q;
    RingVec *v;
    s16 i;
    s32 flg;
    s32 otz;
    u32 *ot;

    dq = ((s - 0x14) << 7) / S16_AT(a, 0x54);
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
    c = 0x80 - dq;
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
    v = D_80148668;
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
extern u8 D_801450DC[];
extern u8 D_80145110[];
void f_UpdateAreaEffect10(Actor *actor)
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
        AS_PTR(actor->resource) = D_801450DC + s[4] * 4;
        actor->onGround = D_80145110[s[4]];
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
    s8 t;
    s8 b1;
    s16 h2;
    u8 b4;
    u8 b5;
    s16 h6;
    s16 h8;
    s16 pad;
    s16 arr[12];
} St8514;
void f_UpdateAreaEffect11(Actor *actor) {
    St8514 *p = (St8514 *)((u8 *)&actor->unk50);
    s32 i;
    s32 one;

    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        S32_AT(actor, 0x4) = 1;
    case 1:
        if (g_Tomba_zone != 0x27) {
            actor->active = 0;
            break;
        }
    case 2:
        if (actor->state == 2) {
            one = 1;
            switch (actor->subState) {
            case 0:
                do {
                    actor->subState = one;
                } while (0);
            case 1:
                p->h2 += (0x800 - p->h2) >> 3;
                p->b1 += (0x10 - p->b1) >> 3;
                break;
            }
        } else {
            switch (actor->subState) {
            case 0:
                p->t = 0;
                for (i = 0; i < 12; i++) {
                    p->arr[i] = ~(rand() & 0x3FF);
                }
                actor->subState++;
            case 1:
                if (p->b1 >= 0x31) {
                    actor->subState++;
                }
                break;
            case 2:
                if (--p->t < 0) {
                    p->t = 0x28;
                    p->b4 = 0x10;
                    p->h6 = 0;
                    p->b5 = p->b1;
                }
                break;
            }
            p->h2 -= p->h2 >> 3;
            p->b1 += (0x38 - p->b1) >> 3;
        }
        if ((s8)p->b5 > 0) {
            p->b4++;
            p->b5 -= 2;
            p->h6 += 0x88;
        }
        for (i = 0; i < 12; i++) {
            if (p->arr[i] < 0) {
                p->arr[i] -= 0x1E;
                if (p->arr[i] < -0x384) {
                    if (actor->state == 1) {
                        p->arr[i] = ~(rand() & 0x1F);
                    } else {
                        p->arr[i] = 0;
                    }
                }
            }
        }
        actor->velY += 0xD;
        p->h8 -= 0x3A;
        actor->active = 1;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 b[4]; } C4;
typedef struct { s32 w[4]; } X4;
typedef struct { s32 n; u8 d[4]; } SD;
extern C4 D_80109A10;
extern X4 D_80109A14;
extern C4 D_80109A24;
extern u8 D_80109980[];
extern u8 D_80109914[];
extern SD D_801099EC;
/* Draws the column of light around a point: the walls, a spiral that goes up and twelve sparks with a tail. */
void f_DrawAreaEffect11(u8 *a)
{
    u8 *s = a + 0x50;
    s32 *p90 = &D_1F800090_s32;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    C4 col = D_80109A10;
    SV_7a9b pts[0x24];
    s32 cols[0x24];
    u8 flags[0x28];
    s32 i;
    s32 ang;
    s32 r;
    s32 t;
    s32 h;
    s32 y;
    s32 u;
    s32 angx;

    gte_ldfcdir(0, 0, 0);
    i = 0;
    /* s[5]: the light on the ground, four quarters */
    if ((s8)s[5] > 0) {
        col.b[0] = col.b[2] = s[4] << 1;
        col.b[1] = s[5];
        *p90 = S16_AT(s, 6);
        for (; i < 4; i++) {
            do {
                f_SetEffectRenderTransform(a + 0x2C, &col, a + 0x48);
            f_DrawPackedGouraudQuadStream(D_80109980, 0, S16_AT(a, 0x32), 0);
            } while (0);
            U16_AT(a, 0x4A) += 0x400;
        }
    }
    r = rand();
    i = 0;
    u = S16_AT(s, 2) + (r & 0x1FF);
    col.b[0] = col.b[2] = 0x20;
    *p90 = u;
    col.b[1] = s[1];
    /* the four walls; they tremble */
    for (; i < 4; i++) {
        do {
            f_SetEffectRenderTransform(a + 0x2C, &col, a + 0x48);
        f_DrawPackedGouraudQuadStream(D_80109914, 0, S16_AT(a, 0x32), 0);
        } while (0);
        U16_AT(a, 0x4A) += 0x400;
    }
    ang = S16_AT(s, 8);
    /* the spiral: 36 points, darker towards the end */
    for (i = 0; i < 0x24; i++, ang += 0x155) {
        pts[i].vx = U16_AT(a, 0x2C) + ((rcos(ang) * 400) >> 12);
        pts[i].vz = U16_AT(a, 0x30) + ((rsin(ang) * 400) >> 12);
        pts[i].vy = U16_AT(a, 0x2E) - i * (((s8)s[1] * 5) >> 4);
        if (i < 2) {
            cols[i] = 0;
        } else {
            u = ((0x24 - i) * 148) / 36;
            u = (u32)(u * (0x1000 - *p90)) >> 12;
            cols[i] = (u << 16) | (u << 8) | u;
        }
        flags[i] = 5;
    }
    f_DrawTaperedRibbon(pts, 0x24, cols, flags);
    /* the sparks: how high each one is, in the table at s + 0xC */
    f_SetEffectProjectionTransform(6);
    ang = S16_AT(a, 0x4A);
    for (i = 0; i < 12; i++) {
        X4 x = D_80109A14;
        C4 c = D_80109A24;

        { s16 *hp = (s16 *)(s + 0xC); h = hp[i]; }
        if (h < 0) {
            pts[0].vx = U16_AT(a, 0x2C) + ((rcos(ang) * 400) >> 12);
            pts[0].vz = U16_AT(a, 0x30) + ((rsin(ang) * 400) >> 12);
            y = U16_AT(a, 0x2E);
            pts[1].vx = pts[0].vx;
            pts[1].vz = pts[0].vz;
            pts[2].vx = pts[0].vx;
            pts[2].vz = pts[0].vz;
            y += h;
            pts[0].vy = y;
            pts[1].vy = y + 0x12C;
            pts[2].vy = y + 0x258;
            LDV0(pts);
            /* draw it, darker the higher it is */
            if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
                *p90 = (rand() & 0x1FF) - h * 8;
                t = 0xFFF - *p90;
                if (t < 0) {
                    t = 0;
                }
                if (t >= 0x1000) {
                    t = 0xFFF;
                }
                t >>= 4;
                x.w[0] = (t << 16) | (t << 8) | t;
                x.w[1] = ((u32)x.w[0] >> 1) & 0x7F7F7F;
                x.w[2] = ((u32)x.w[1] >> 1) & 0x3F3F3F;
                *p84 >>= 1;
                /* its tail */
                *p88 = *p84;
                f_DrawProjectedSpriteDefinitionStream(D_801099EC.d, D_801099EC.n);
                f_DrawTaperedRibbon(pts, 3, &x, &c);
            }
        }
        ang += 0x155;
    }
}

extern s16 D_1F8000D2;
/* Two rays of light that grow until they meet (f_DrawAreaEffect12 draws them); once the event is done they stay. */
void f_UpdateAreaEffect12(Actor *actor) {
    u8 *b = (u8 *)&actor->unk50;
    s32 t;
    s32 r;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        actor->subStep = 0;
        S16_AT(b, 2) = 0x1000;
        S16_AT(b, 0xC) = 0;
        S16_AT(b, 0x18) = 0;
        b[7] = 0;
        b[0x13] = 0;
        /* already done: only the rays */
        if (g_EventFindAnotherReflector == 0xFF) {
            actor->state = 2;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        /* subState = the light they come from, step and subStep = one ray each */
        switch (actor->subState) {
        case 0:
            actor->subState = 1;
        case 1: /* the light gets stronger */
            if (S16_AT(b, 2) > 0) {
                S16_AT(b, 2) -= 0x44;
            } else {
                actor->subState++;
            }
            break;
        case 2: /* trembles until both rays are out */
            r = rsin(g_FrameCounter_u16);
            S16_AT(b, 2) = (r >> 4) + (rand() & 0x1FF);
            if (actor->step >= 3 && actor->subStep >= 3) {
                actor->subState++;
            }
            break;
        case 3: /* fades */
            if (S16_AT(b, 2) < 0x1000) {
                S16_AT(b, 2) += 0x199;
            } else {
                actor->subState++;
            }
            break;
        case 4:
            if (actor->step >= 4 && actor->subStep >= 4) {
                actor->state = 2;
                actor->subState = 0;
            }
            break;
        }
        /* the first ray: its colour follows the light */
        switch (actor->step) {
        case 0:
            t = 0x1000 - S16_AT(b, 2);
            if (t < 0) {
                t = 0;
            } else if (t >= 0x1000) {
                t = 0xFFF;
            }
            b[4] = b[8] = (t * 0xE0) >> 12;
            b[5] = b[9] = (t * 0x50) >> 12;
            b[6] = b[0xA] = (t * 0x98) >> 12;
            if (actor->subState >= 2) {
                actor->step++;
            }
            break;
        case 1: /* it grows */
            S16_AT(b, 0xC) += 0x2D;
            if (S16_AT(b, 0xC) >= 0x1000) {
                S16_AT(b, 0xC) = 0x1000;
                actor->step++;
            }
            break;
        case 2: /* its colour fades */
            b[9] -= b[9] >> 2;
            b[0xA] -= b[0xA] >> 2;
            b[4] >>= 1;
            b[5] >>= 1;
            b[6] >>= 1;
            if (b[6] < 0x10) {
                actor->step++;
            }
            break;
        case 3: /* it glitters */
            b[8] = rand() | 0x80;
            if (actor->subState >= 3) {
                actor->step++;
            }
            break;
        case 4:
            break;
        }
        /* the second ray, the same */
        switch (actor->subStep) {
        case 0:
            t = 0x1000 - S16_AT(b, 2);
            if (t < 0) {
                t = 0;
            } else if (t >= 0x1000) {
                t = 0xFFF;
            }
            b[0x10] = b[0x14] = (t * 0xE0) >> 12;
            b[0x11] = b[0x15] = (t * 0x50) >> 12;
            b[0x12] = b[0x16] = (t * 0x98) >> 12;
            if (actor->subState >= 2) {
                actor->subStep++;
            }
            break;
        case 1:
            S16_AT(b, 0x18) += 0x2D;
            if (S16_AT(b, 0x18) >= 0x1000) {
                S16_AT(b, 0x18) = 0x1000;
                actor->subStep++;
            }
            break;
        case 2:
            b[0x15] -= b[0x15] >> 2;
            b[0x16] -= b[0x16] >> 2;
            b[0x10] >>= 1;
            b[0x11] >>= 1;
            b[0x12] >>= 1;
            if (b[0x12] < 0x10) {
                actor->subStep++;
            }
            break;
        case 3:
            b[0x14] = rand() | 0x80;
            if (actor->subState >= 3) {
                actor->subStep++;
            }
            break;
        case 4:
            break;
        }
        actor->active = 1;
        break;
    case 2: /* afterwards: both at full length */
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        /* not drawn from here */
        if (D_1F8000D2 >= 0x394F) {
            actor->active = 0;
            break;
        }
        switch (actor->subState) {
        case 0:
            S32_AT(b, 4) = 0;
            S32_AT(b, 0x10) = 0;
            S32_AT(b, 8) = 0;
            S32_AT(b, 0x14) = 0;
            S16_AT(b, 0xC) = 0x1000;
            S16_AT(b, 0x18) = 0x1000;
            actor->subState = 1;
        case 1: /* they glitter */
            b[8] = b[0x14] = (rand() & 0x7F) - 0x80;
            break;
        }
        actor->active = 1;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { SV_7a9b v[4]; } V4;
typedef struct { s32 w[3]; } X3;
extern C4 D_80109A70;
extern V4 D_80109A74;
extern X3 D_80109A94;
extern C3 D_80109AA0;
extern u8 D_8014464C[];
void f_DrawAreaEffect12(u8 *a)
{
    u8 *s = a + 0x50;
    s32 *p90 = &D_1F800090_s32;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    C4 col = D_80109A70;
    V4 v = D_80109A74;
    SV_7a9b w[3];

    gte_ldfcdir(0, 0, 0);
    *p90 = S16_AT(s, 2);
    f_SetEffectRenderTransformZYX(&v.v[0], &col, &v.v[1]);
    f_DrawPackedGouraudQuadStream(D_8014464C, 0, -0x64, 0);
    f_SetEffectRenderTransformZYX(&v.v[2], &col, &v.v[3]);
    f_DrawPackedGouraudQuadStream(D_8014464C, 0, -0x64, 0);
    {
        X3 x = D_80109A94;
        C3 c = D_80109AA0;
        s32 t;

        x.w[0] = x.w[1] = S32_AT(s, 4);
        t = S16_AT(s, 0xC);
        if (t >= 0x1000) {
            t = 0x1000;
        }
        w[0].vx = (t * 150) / 4096 + 0x3B2F;
        w[0].vy = -0x250C;
        w[0].vz = (t * 300) / 4096 + 0x1DCF;
        w[1].vx = 0x37AD;
        w[1].vy = -0x2370;
        w[1].vz = 0x1E7A;
        f_DrawTaperedRibbon(w, 2, &x, &c);
        f_SetEffectProjectionTransform(6);
        LDV0(w);
        if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
            { s32 u = S32_AT(s, 8); *p88 = *p84; f_DrawGradientEllipseRing(0, 0xF, u, 0x28); }
        }
        x.w[0] = x.w[1] = S32_AT(s, 0x10);
        t = S16_AT(s, 0x18);
        if (t >= 0x1000) {
            t = 0x1000;
        }
        w[0].vx = (t * -150) / 4096 + 0x3D10;
        w[0].vy = -0x250C;
        w[0].vz = (t * -300) / 4096 + 0x21A0;
        w[1].vx = 0x3A4E;
        w[1].vy = -0x2370;
        w[1].vz = 0x23DE;
        f_DrawTaperedRibbon(w, 2, &x, &c);
        f_SetEffectProjectionTransform(6);
        LDV0(w);
        if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
            { s32 u = S32_AT(s, 0x14); *p88 = *p84; f_DrawGradientEllipseRing(0, 0xF, u, 0x28); }
        }
    }
}

void f_DrawAreaEffect13(u8 *a)
{
    u8 *a_p = a;
    SVecL v;
    s16 *b = (s16 *)(a_p + 0x50);
    s32 *p84 = &D_1F800084;
    s32 *p90 = &D_1F800090_s32;
    s32 *p88 = &D_1F800088;
    u8 *tbl = D_8009D5FC;
    s32 i;
    s32 dx;
    s32 dz;
    s32 dy;
    s32 r;
    s32 s;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    i = 0;
    dx = b[0] - *(s16 *)(a_p + 0x2C);
    dz = b[2] - *(s16 *)(a_p + 0x30);
    dy = *(s16 *)(a_p + 0x2E) - b[1];
    for (; i < *(s16 *)(a_p + 0x4E) << 9; i += 0x200) {
        r = rand() & 0xFF;
        r = i - -r;
        r += g_FrameCounter_u16 << 6;
        r &= 0x3FF;
        s = rsin(r | 0x400);
        v.x = *(u16 *)(a_p + 0x2C) + ((dx * r) >> 10);
        v.z = *(u16 *)(a_p + 0x30) + ((dz * r) >> 10);
        v.y = (u16)b[1] + ((s * dy) >> 12);
        __asm__ volatile("");
        r = (r * 13) >> 10;
        LDV0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
            *p90 = 0;
            *p88 = *p84;
            f_DrawProjectedSpriteDefinitionStream(tbl + r * 8, D_8009D5F8);
        }
    }
}

extern u8 D_80144200[];
extern s32 D_801441FC;
void f_DrawPedestalSparkles(u8 *a)
{
    SVecL v;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    u8 *tbl = D_80144200;
    s32 s;
    s32 k;
    s32 i;
    u32 n;
    u32 ang;

    if (a[2] != 0x10) {
        s32 t = *(s16 *)(a + 0x60);
        if (t == 0) {
            return;
        }
        s = t;
    } else {
        s = *(s16 *)(a + 0x80);
    }
    k = 0x80 - s;
    if (k < 0) {
        k = 0;
    }
    k <<= 5;
    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    i = 0;
    do {
        v.x = *(u16 *)(a + 0x2E);
        ang = (i + (g_FrameCounter_u16 << 6)) & 0x3FF;
        v.z = *(u16 *)(a + 0x36);
        v.y = *(u16 *)(a + 0x32) + ((ang * 25) >> 7);
        n = ang >> 6;
        LDV0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(3) == 0) {
            *p90 = k;
            *p88 = *p84;
            *p84 = (*p84 * s) >> 8;
            f_DrawProjectedSpriteDefinitionStream(tbl + n * 8, D_801441FC);
        }
        i += 0x155;
    } while (i < 0x400);
}

extern u8 g_Camera_u8Array[];
extern u8 D_801387C0[];
extern u8 D_80138160[];
extern u8 D_8014511C[];
extern u8 D_801450B4[];
void f_UpdateAreaEffect15(Actor *actor)
{
    u8 *p;
    u8 *s;
    s32 *q = (s32 *)((u8 *)&actor->unk50);

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x40) = D_8014511C;
        AS_PTR(actor->resource) = D_8014511C;
        PTR_AT(actor, 0x50) = D_801450B4;
        actor->state = 1;
        actor->subState = 0;
        actor->onGround = 0;
    case 1:
        switch (actor->subState) {
        case 0:
            if (actor->x < q[1]) {
                actor->subState = 1;
            } else {
                actor->x -= 0x1A;
                AS_S16(actor->xFrac) += -0x10 + (rand() >> 11);
                AS_S16(actor->yFrac) += -0x10 + (rand() >> 11);
            }
            break;
        case 1:
            p = PTR_AT(actor, 0x40);
            AS_PTR(actor->resource) = p;
            if (p == NULL) {
                actor->state = 2;
            }
            break;
        }
        if (f_TestEffectVisibility(actor) == 0) {
            f_ResolveEffectFourByteStreamPayload(actor);
            break;
        }
        s = g_Camera_u8Array;
        S16_AT(actor, 0x48) = -S16_AT(s, 0x20);
        S16_AT(actor, 0x4A) = -S16_AT(s, 0x22);
        actor->velZ = -S16_AT(s, 0x24);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

#define gte_lddq60() __asm__ volatile("addiu $10, $0, 6; ctc2 $10, $27; addiu $10, $0, 0; ctc2 $10, $28" : : : "$10")
void f_DrawAreaEffect18(u8 *a0)
{
    SVecL u;
    SVecL v;
    SVecL w;
    u8 *a = a0;
    s32 seed = 0x12D687;
    s32 *p90 = &D_1F800090_s32;
    SVecL *pv;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    u8 *tbl = D_8009D5FC;
    s32 i;
    s32 r, n, ang, k, h;
    s32 t;
    s32 m;

    gte_lddq60();
    *p90 = *(s32 *)(a + 0x50) - 0x1F4;
    for (i = 0; i < 0x50; i++) {
        r = seed & 0x3F;
        seed = seed * 5 + 1;
        n = seed & 0xF;
        seed = seed * 5 + 1;
        ang = (seed & 0xFF) - 0x200;
        seed = seed * 5 + 1;
        w.y = -0xD80;
        t = seed + (g_FrameCounter_u16 << 8);
        seed = seed * 5 + 1;
        t &= 0xFFF;
        w.x = i * 286 / 80;
        k = (t * 13) >> 12;
        w.z = i * 573 / 80;
        m = (r + 0x20) * k;
        h = 0x28 - n;
        w.x += 0x25AC;
        w.z += 0x1600;
        v.x = w.x + ((rcos(ang) * m) >> 12);
        v.z = w.z + ((rsin(ang) * m) >> 12);
        v.y = w.y + (h + k) * k;
        pv = &v;
        f_SetEffectRenderTransform(pv, D_800A1CD4, a + 0x48);
        LDV0(pv);
        if (f_ProjectEffectPointToScreenAndDepth(-0x28) == 0) {
            *p88 = *p84;
            f_DrawProjectedSpriteDefinitionStream(tbl + k * 16, D_8009D5F8);
        }
    }
}

extern s16 g_TombaY;
typedef struct { s16 v[9]; } FxParam914;
typedef struct { FxParam914 e[10]; } FxTable914;
extern FxTable914 D_80109AA4;
/* f_SpawnEffect914AtPoint, inlined (its parameters in another order) */
static inline void Spawn914(s16 *pos, s32 k, s32 life)
{
    FxTable914 t;
    u8 *e;
    u8 *q;

    e = (u8 *)f_SpawnTransientEffectAtShortPosition(0x914, pos, -0x1E);
    q = e + 0x50;
    t = D_80109AA4;
    if (e != NULL) {
        *(s16 *)(q + 2) = t.e[k].v[0];
        *(s16 *)(q + 4) = t.e[k].v[1];
        *(s16 *)(q + 6) = t.e[k].v[2];
        *(s16 *)(q + 8) = t.e[k].v[3];
        *(s16 *)(q + 0xC) = t.e[k].v[4];
        *(s16 *)(q + 0xE) = t.e[k].v[5];
        *(s16 *)(q + 0x10) = t.e[k].v[6];
        *(s16 *)(q + 0x12) = t.e[k].v[7];
        *(s16 *)(q + 0) = t.e[k].v[8];
        *(s16 *)(q + 0xA) = life;
    }
}
void f_UpdateAreaEffect21(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    s32 t;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x32) = -0x5A;
        *(s16 *)(a + 0x48) = rand() | 1;
        *(s16 *)(a + 0x4A) = rand() | 1;
        *(s16 *)(a + 0x4C) = 5;
        *(s16 *)(a + 0x4E) = 0;
        a[4] = 1;
    case 1:
        t = ++*(s16 *)(a + 0x4E);
        if (t == 0x1E || t == 0xDB) {
            s16 p[4];
            p[0] = *(s16 *)(*(u8 **)(o + 0xD0) + 0x2C);
            p[1] = -0x2208;
            p[2] = *(s16 *)(*(u8 **)(o + 0xD0) + 0x34);
            Spawn914(p, 1, 0x10);
        }
        if (t >= 0x258) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateAreaEffect22(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    s32 t;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x32) = -0x5A;
        *(s16 *)(a + 0x48) = rand() | 1;
        *(s16 *)(a + 0x4A) = rand() | 1;
        *(s16 *)(a + 0x4E) = 0;
        a[4] = 1;
    case 1:
        t = ++*(s16 *)(a + 0x4E);
        if (t >= 0x3C) {
            a[4] = 2;
        } else if (t == 8 || t == 0x32) {
            s16 p[4];
            p[0] = *(s16 *)(o + 0x2E);
            p[1] = -0x2172;
            p[2] = *(s16 *)(o + 0x36);
            Spawn914(p, 4, 0xC);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateAreaEffect24(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    s32 t;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x32) = -0x5A;
        *(s16 *)(a + 0x48) = rand() | 1;
        *(s16 *)(a + 0x4A) = rand() | 1;
        *(s16 *)(a + 0x4E) = 0;
        a[4] = 1;
    case 1:
        t = ++*(s16 *)(a + 0x4E);
        if ((u32)(t - 0x30) < 0x6A && (t - 0x30) % 14 == 0) {
            f_PlaySoundEffect(0x33, -7, 0xF);
        }
        if (t == 0x16) {
            s16 p[4];
            p[0] = *(s16 *)(o + 0x2E);
            p[1] = -0x2208;
            p[2] = *(s16 *)(o + 0x36);
            Spawn914(p, 1, 0x40);
        }
        if ((u32)(t - 0x22) < 0x7D) {
            s16 p[4];
            if (((t - 0x22) & 7) == 0) {
                p[0] = *(s16 *)(o + 0x2E);
                p[1] = *(s16 *)(o + 0x32);
                p[2] = *(s16 *)(o + 0x36);
                Spawn914(p, 0, 4);
            }
            if (((t - 0x22) & 1) == 0) {
                p[0] = *(s16 *)(o + 0x2E);
                p[1] = *(s16 *)(o + 0x32) - 0x190;
                p[2] = *(s16 *)(o + 0x36) - 0x64;
                Spawn914(p, 2, 4);
            }
        }
        if ((u32)(t - 0x9C) < 0x2D && ((t - 0x9C) & 0xF) == 0) {
            s16 p[4];
            p[1] = g_TombaY - 0x320;
            p[0] = g_TombaX_s8Array + (rand() & 0x1FF) - 0x100;
            p[2] = g_TombaZ_s8Array + (rand() & 0x1FF) + 0x200;
            Spawn914(p, 0, 0xF);
        }
        if (t >= 0xD2) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 v[4]; } FxPos914;
extern FxPos914 D_80109B58;
void f_UpdateAreaEffect25(u8 *a)
{
    s32 t;

    switch (a[4]) {
    case 0:
        *(void **)(a + 0x10) = NULL;
        *(s16 *)(a + 0x32) = -0x5A;
        *(s16 *)(a + 0x48) = rand() | 1;
        *(s16 *)(a + 0x4A) = rand() | 1;
        *(s16 *)(a + 0x4E) = 0;
        a[4] = 1;
    case 1:
        t = ++*(s16 *)(a + 0x4E);
        if (t == 0xBD || t == 0xCC) {
            FxPos914 p = D_80109B58;
            Spawn914(p.v, 3, 0x40);
        }
        if (t == 0xC2) {
            *(void **)(a + 0x10) = (void *)f_SpawnTransientEffect(0x908, -0x14);
        }
        if (t >= 0x167 && *(u8 **)(a + 0x10) != NULL) {
            (*(u8 **)(a + 0x10))[4] = 2;
        }
        if ((u32)(t - 0xE4) < 0x85) {
            s16 p[4];
            if (((t - 0xC2) & 3) == 0) {
                p[0] = 0x2F48;
                p[1] = -0x25E0;
                p[2] = 0x2134;
                Spawn914(p, 6, 6);
            }
        }
        if (t >= 0x16D && ((t - 0x16D) & 7) == 0) {
            s16 p[4];
            p[1] = g_TombaY - 0x4B0;
            p[0] = g_TombaX_s8Array + (rand() & 0x1FF) - 0x180;
            p[2] = g_TombaZ_s8Array + (rand() & 0x1FF) - 0x180;
            Spawn914(p, 0, 0xF);
        }
        if (*(s16 *)(a + 0x4E) >= 0x1AE) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_DrawAreaEffect20(u8 *a0)
{
    u8 *a = a0;
    SV_7a9b pos;
    u8 *tbl = D_8009D5FC;
    s32 sq;
    s32 sc;
    s32 yaw = S16_AT(a, 0x48);
    s32 seed;
    s32 *dq = &D_1F800090_s32;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    u8 *s = a + 0x50;
    register s32 k __asm__("$4");
    s32 kt;
    s32 h;
    s32 n;
    s32 x, y, z, c, sn, rx, rz, d, sp, px, pz;
    s32 r2;
    s32 r;

    h = S16_AT(a, 0x4E);
    sc = (h * 5) >> 9;
    sq = sc * sc;
    seed = S32_AT(a, 0x48);
    if (U16_AT(s, 0) & 1) {
        kt = h * 13; __asm__("" : "+r"(kt)); k = kt >> 13;
    } else {
        kt = h * 13; __asm__("" : "+r"(kt)); k = kt >> 12;
    }
    if (U16_AT(s, 0) & 2) {
        sq = -sc >> 14;
        gte_ldfcdir(0, 0, 0xF00);
        *dq = 0x400;
    } else {
        gte_ldfcdir(0, 0, 0);
        *dq = 0;
    }
    __asm__("" : : "r"(h));
    {
    register s32 kp __asm__("$2");
    kp = k * 16;
    tbl += kp;
    }
    f_SetEffectProjectionTransform(6);
    for (n = S16_AT(s, 0xA); n > 0; n--) {
        r = seed >> 8;
        seed = seed * 5 + 1;
        x = seed >> 8;
        seed = seed * 5 + 1;
        z = seed >> 8;
        seed = seed * 5 + 1;
        { s16 m = U16_AT(s, 0xE); r &= m; r -= m >> 1; }
        { s16 m = U16_AT(s, 0xC); x &= m; x -= m >> 1; __asm__("" : "=r"(y) : "0"(r) : "memory"); }
        { s16 m = U16_AT(s, 0x10); z &= m; z -= m >> 1; }
        c = rcos(0xED2);
        rx = x * c - z * rsin(0xED2);
        sn = rsin(0xED2);
        c = rcos(0xED2);
        rz = x * sn + z * c;
        r = seed >> 26;
        seed = seed * 5 + 1;
        r2 = seed >> 8;
        seed = seed * 5 + 1;
        {
            s32 rs_t = (seed >> 8) & 0xF;
            sp = rs_t;
        }
        d = r - S16_AT(s, 8);
        { s16 m = U16_AT(s, 4); yaw += S16_AT(s, 2) + (r2 & m) - (m >> 1); }
        sp += S16_AT(s, 6);

        px = (rsin(yaw) * sp) >> 12;
        pz = (rcos(yaw) * sp) >> 12;
        rx >>= 12;
        rz >>= 12;
        if (U16_AT(s, 0) & 2) {
            pz = 0;
            d = 0;
            px = 0;
        }
        pos.vx = U16_AT(a, 0x2C) + rx + px * sc;
        pos.vy = U16_AT(a, 0x2E) + y + d * sc + sq;
        pos.vz = U16_AT(a, 0x30) + rz + pz * sc;
        LDV0(&pos);
        if (f_ProjectEffectPointToScreenAndDepth(-0x50) == 0) {
            *p84 = (*p84 * S16_AT(s, 0x12)) >> 8;
            *p88 = *p84;
            f_DrawProjectedSpriteDefinitionStream(tbl, D_8009D5F8);
        }
    }
}

typedef struct {
    u8 b[6][4];
} FlickerTbl;
extern FlickerTbl D_80109B60;
/* Short effect that flickers and then removes itself. */
void f_UpdateFlickeringEffectActor(u8 *a) {
    FlickerTbl t = D_80109B60;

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

s32 f_SpawnRippleEffect(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    void *temp_v0;

    temp_v0 = f_SpawnTransientEffectAtFixedPosition(0x917, arg0, (s16) arg1);
    if (temp_v0 != NULL) {
        S16_AT(temp_v0, 0x50) = (s16) arg2;
        S16_AT(temp_v0, 0x54) = (s16) arg3;
    }
    return (s32) temp_v0;
}

extern void f_DestroyActor();
static inline void b398_clear(void)
{
    s32 *p = D_801485E8;
    s32 i;

    for (i = 0; i < 32; i++) {
        *p = 0x7FFF7FFF;
    }
}
void f_UpdateAreaEffect01(Actor *actor)
{
    s32 i;
    s32 *p;

    switch (actor->state) {
    case 0:
        b398_clear();
        actor->state = 1;
    case 1:
        if (g_PurifiedAreas & 0x100) {
            actor->active = 0;
        } else if (g_InsideWeaponlessInterior != 0) {
            actor->active = 0;
            p = D_801485E8;
        for (i = 0; i < 32; i++) {
                *p = 0x7FFF7FFF;
            }
        } else {
            actor->active = 1;
            actor->xFrac -= 0xC;
            actor->x += 0x65;
            actor->yFrac += 0x38;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 D_1F800090[];
void f_UpdateWaterTempleQuestPropActor();
/* Draws the effect's current quads at its place, rotation and scale. */
void f_DrawEffectGouraudQuadStream(u8 *p)
{
    u8 buf[0x30];
    s32 *d;
    s32 v, a, b;

    f_SetEffectRenderTransform(p + 0x2C, p + 0x50, p + 0x48);
    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    v = *(s32 *)(p + 0x54);
    a = *(s32 *)(p + 0x3C);
    b = *(s16 *)(p + 0x32);
    *d = v;
    f_DrawPackedGouraudQuadStream(a, 0, b, p[0x29]);
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawAreaEffect04(Actor *actor) {
    Actor *b = actor;
    s32 t;
    s32 r;
    s32 x;
    register s32 w __asm__("$3");
    s32 pad[2];
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    if (POS_Z(actor) == 0) return;
    f_SetEffectProjectionTransform(6);
    t = POS_Z(actor);
    AREA_gte_ldv0(POS(actor));
    if (f_ProjectEffectPointToScreenAndDepth(actor->y) == 0) {
        r = rsin(S32_AT(actor, 0x50));
        {
        register s32 k __asm__("$4");
        s32 y;
        x = (k = *p84) * r; //P
        w = S32_AT(actor, 0x58); //P
        y = k * (0x1000 - w); //P
        D_1F800090_s32 = w; //P
        *p88 = (x << 1) >> 12; //P
        *p84 = (u32)y >> 12; //P
        }
        t = f_DrawActorSpriteStream(actor, t);
    }
    AS_S32(b->sequence) = t;
}

/* Draws the effect's current quads at its place, rotation and scale. */
void f_DrawEffectGouraudQuadStream2(u8 *p)
{
    u8 buf[0x30];
    s32 *d;
    s32 v, a, b;

    f_SetEffectRenderTransform(p + 0x2C, p + 0x50, p + 0x48);
    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    v = *(s32 *)(p + 0x54);
    a = *(s32 *)(p + 0x3C);
    b = *(s16 *)(p + 0x32);
    *d = v;
    f_DrawPackedGouraudQuadStream(a, 0, b, p[0x29]);
}

typedef struct {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
} SV;
extern u8 D_80144C10[];
void f_DrawEnemyShot(u8 *p)
{
    SV v;

    v.a = *(s16 *)(p + 0x2E);
    v.b = *(s16 *)(p + 0x32);
    v.c = *(s16 *)(p + 0x36);
    f_SetEffectRenderTransform(&v, D_800A1CD4, p + 0x54);
    D_1F800090_s32 = 0;
    f_DrawPackedGouraudQuadStream(D_80144C10, 0, -0xA, p[0x60]);
}

typedef struct { s32 a, b; } Pair9F44;
typedef struct { Pair9F44 e[14]; } Tbl9F44;
extern Tbl9F44 D_80109864;
void f_UpdateAreaEffect06(u8 *a)
{
    Tbl9F44 t = D_80109864;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x4E) = rand();
        a[4] = 1;
        a[7] = 0xFF;
    case 1:
        if (++a[7] >= 0xE) {
            a[4] = 2;
            break;
        }
        {
            Pair9F44 *e;
            *(s32 *)(a + 0x34) = *(s32 *)(a + 0x38);
            e = &t.e[a[7]];
            *(s32 *)(a + 0x3C) = e->a;
            *(s32 *)(a + 0x50) = e->b;
        }
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_DrawAreaEffect06(Actor *actor) {
    s32 *d = D_1F800090;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransformSpinX(POS(actor), (u8 *)&actor->unk50, (u8 *)&actor->velX);
        f_DrawPackedGouraudQuadStream(AS_S32(actor->resource), 0, actor->y, 0);
        actor->unk4E += 0x400;
    }
    f_DrawEffectSprite(actor);
}

void f_UpdateAreaEffect08(Actor *actor)
{
    u32 v;
    switch (actor->state) {
    case 0:
        actor->y = -330;
        actor->state = 1;
        actor->subState = 0;
    case 1:
        v = actor->subState;
        actor->active = 1;
        if (v < 36) {
            actor->subState = v + 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_InitializeUnitCircleLookup(void) {
    s32 i;
    s32 ang;
    RingVec *p;

    p = D_80148668;
    for (i = 0; i < 15; i++, p++) {
        ang = (i << 12) / 15;
        p->x = rcos(ang) >> 4;
        p->y = 0;
        p->z = rsin(ang) >> 4;
    }
    p->x = D_80148668[0].x;
    p->y = D_80148668[0].y;
    p->z = D_80148668[0].z;
}

void f_UpdateAreaEffect09(Actor *actor) {
    RiseMotion *m = (RiseMotion *)((u8 *)&actor->unk50);

    switch (actor->state) {
    case 0:
        m->pos = 20;
        actor->state = 1;
        m->vel = 10;
        S16_AT(m, 4) = 200;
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

typedef struct { s16 pos; s16 vel; s16 max; } RiseMotion3;
void f_UpdateAreaEffect23(Actor *actor) {
    RiseMotion3 *m = (RiseMotion3 *)((u8 *)&actor->unk50);

    switch (actor->state) {
    case 0:
        actor->state = 1;
        m->vel = 10;
    case 1:
        f_TestEffectVisibility(actor);
        m->pos += m->vel;
        if (m->pos > m->max) {
            actor->state = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAreaEffect13(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->unk4E = 0;
    case 1:
        if (actor->unk4E < 8 && (g_FrameCounter_u16 & 1)) {
            actor->unk4E += 1;
        }
        actor->active = 1;
        break;
    case 2:
        if (actor->unk4E <= 0) {
            goto kill;
        }
        if (g_FrameCounter_u16 & 1) {
            actor->unk4E -= 1;
        }
        actor->active = 1;
        break;
    case 3:
    kill:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } AreaSVec;
extern u8 D_80143D48[];
extern s32 D_80143D44;
void f_DrawProjectedEffectSpriteStream(u8 *a) {
    AreaSVec v;
    u8 *p;
    s32 r, k;

    p = PTR_AT(a, 0x78);
    if (p == NULL) {
        p = D_80143D48;
    }
    f_SetEffectProjectionTransform(6);
    v.x = S16_AT(a, 0x2E);
    v.y = S16_AT(a, 0x32);
    v.z = S16_AT(a, 0x36);
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
        D_1F800088 = D_1F800084;
        r = rand();
        k = D_80143D44;
        r &= 0x7FF;
        D_1F800090_s32 = r;
        PTR_AT(a, 0x78) = f_DrawProjectedSpriteDefinitionStream(p, k);
    }
}

void f_UpdateAreaEffect18(Actor *arg) {
    Actor *a = arg;
    u8 *o = arg = a->linked;
    u8 *p = *(u8 **)(o + 0x10);

    switch (a->state) {
    case 0:
        a->y = -0x5A;
        a->state = 1;
    case 1:
        a->xFrac = 0x2687;
        a->x = -0xE14;
        a->yFrac = 0x16FC;
        if (o[5] >= 4) {
            a->state = 2;
        } else {
            s32 t = S16_AT(p, 0x32);
            a->active = 1;
            S32_AT(a, 0x50) = (0x140 - t) * 13;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_SpawnEffect914AtPoint(s32 k, s16 *pos, s32 life)
{
    Spawn914(pos, k, life);
}

void f_UpdateAreaEffect19(Actor *actor)
{
    u8 *o = actor->linked;

    switch (actor->state) {
    case 0:
        actor->state = 1;
    case 1:
        actor->xFrac = *(s16 *)(o + 0x2E);
        actor->x = *(s16 *)(o + 0x32);
        actor->yFrac = *(s16 *)(o + 0x36);
        f_SpawnTransientEffectAtShortPosition(0x914, POS(actor), -0x1E);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAreaEffect20(Actor *actor)
{
    u16 *f = (u16 *)((u8 *)&actor->unk50);
    s32 c;

    switch (actor->state) {
    case 0:
        actor->y = -0x5A;
        actor->velX = rand() | 1;
        actor->velY = rand() | 1;
        actor->unk4E = 0;
        actor->state = 1;
    case 1:
        if (*f & 4) {
            actor->unk4E += 0x199;
        } else {
            actor->unk4E += 0x88;
        }
        if (*f & 1) {
            c = actor->unk4E < 0x2000;
        } else {
            c = actor->unk4E < 0x1000;
        }
        if (!c) {
            actor->state = 2;
        } else {
            f_TestEffectVisibility(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_SpawnTemplePigSplash(void *a, void *b, s32 x, s32 y)
{
    u8 *e;
    u8 *q;

    e = f_SpawnTransientEffectAtShortPosition(0x914, b, -0x1E);
    q = e + 0x50;
    if (e != NULL) {
        *(s16 *)(q + 2) = y;
        *(s16 *)(q + 4) = 0x7FF;
        *(s16 *)(q + 6) = 3;
        *(s16 *)(q + 8) = 6;
        *(s16 *)(q + 0xC) = 0x3F;
        *(s16 *)(q + 0xE) = 0x1F;
        *(s16 *)(q + 0x10) = 0x3F;
        *(s16 *)(q + 0x12) = 0x100;
        *(s16 *)(e + 0x50) = 2;
        *(s16 *)(q + 0xA) = x;
    }
}

typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
extern s8 g_FrameCounter[];
typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_8014527C[];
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
            S16_AT(a, 0xB8) = D_8014527C[S16_AT(a, 0x7A)].x;
            S16_AT(a, 0xBA) = D_8014527C[S16_AT(a, 0x7A)].y;
            S16_AT(a, 0xBC) = D_8014527C[S16_AT(a, 0x7A)].z;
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
            g = g_SceneState;
            if (S32_AT(g, 0x50) == 0) {
                f_SpawnAreaIndexedPersistentPickupOnce(actor, 0);
                S32_AT(g, 0x50) = s;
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

/* Main Water Temple aquatic-plant lifecycle, dispatching active, hit, destruction, render, and cleanup
 * phases; destruction starts Secret of the Aquatic Plant. */
void f_UpdateWaterTempleAquaticPlantActor(Actor *actor) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeWaterTempleAquaticPlantActor(actor);
        return;
    case 1:                                         /* switch 1 */
        f_TestAndQueueActorForRender(actor);
        if (g_TimeStopped == 0) {
            temp_v1_2 = actor->subState;
            switch (temp_v1_2) {                    /* switch 2; irregular */
            case 0:                                 /* switch 2 */
                f_UpdateAquaticPlantIdle(actor);
                break;
            case 3:                                 /* switch 2 */
                f_UpdateAquaticPlantGrabMotion(actor);
                break;
            case 4:                                 /* switch 2 */
                f_ReleaseAquaticPlantGrab(actor);
                break;
            }
            f_UpdateAquaticPlantRotationKick(actor);
            f_UpdateAquaticPlantBounce(actor);
            actor->onGround = 0;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_DestroyWaterTempleAquaticPlant(actor);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(actor);
        break;
    }
}

void f_InitializeWaterTempleAquaticPlantActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x67) == 0) {
        u8 *c;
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
        if (f_ResolveActorTerrainSurfaceOrientation(actor) != 0) {
            u16 x = g_GroundYaw_u16_2;
            u16 y = g_GroundPitch_u16;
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

/* Spawns the aquatic-plant destruction effects, starts Secret of the Aquatic Plant, sets the Water Temple
 * plant bit, increments the global destroyed count, and queues message 0x6E after the tenth plant.\n\nEvent
 * ownership atlas: starts 0x7F Secret of the Aquatic Plant. */
void f_DestroyWaterTempleAquaticPlant(Actor *actor) {
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, -0x7FDC);
    f_PlaySoundEffect(0xC, 0, 0);
    actor->y -= 0x96;
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15C] |= 2;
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

/* Configures scale velocity, amplitude, center, and step size for the aquatic plant's idle, grabbed, and
 * fast-return motion modes. */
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

void f_UpdateAquaticPlantCollisionBounds(Actor *actor) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) U16_AT(actor->parts[0], 0x38) >> 5;
    actor->radius = (s16) temp_v0;
    actor->width = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (U16_AT(actor->parts[0], 0x3A) * 0x113) >> 0xC;
    actor->heightOffset = (s16) temp_v0_2;
    actor->height = (s16) (temp_v0_2 * 2);
}

extern u8 D_800BFA3A;
extern s32 D_800BF860;
void f_UpdateCrankHandlePlacement(Actor *actor)
{
    u8 *g;
    u8 *p;

    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x6F] == 0xFF) {
            if (g[0x6E] != 0xFF) {
                f_SetActorPartModel(AS_PTR(actor->parts[0]), 0xC, 0x2C);
                actor->subState = 10;
            } else {
                actor->subState = 11;
            }
        } else {
            actor->subState++;
        }
        break;
    case 1:
        if (D_800BFA3A == 2) {
            f_PlaySoundEffect(0x1A, 0x1B, 0);
            D_800BF860 = 0;
            f_SetActorPartModel(AS_PTR(actor->parts[0]), 0xC, 0x2C);
            actor->subState++;
        }
        break;
    case 2:
        p = g_SceneState;
        if (*(s32 *)(p + 0x58) != 0) {
            AS_S32(actor->linked) = *(s32 *)(p + 0x58);
            *(s32 *)(p + 0x58) = 0;
            actor->subState++;
        }
        break;
    case 3:
        *(s16 *)(AS_PTR(actor->parts[1]) + 8) = (0xA00 - (*(u16 *)(*(u8 **)(AS_PTR(actor->linked) + 0x38) + 2) << 9)) & 0xFFF;
        if (D_800BFA3A == 10) {
            *(s16 *)(AS_PTR(actor->parts[1]) + 8) = 0;
            actor->subState = 10;
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x1A, 0xE, -0x1E);
        }
        break;
    case 10:
        if (g_GameState.pad1[0x6D] == 0xFF) {
            f_SetActorPartModel(AS_PTR(actor->parts[0]), 0xC, 0x2F);
            actor->subState++;
        }
        break;
    }
}

extern u8 D_800BFA46;
extern u8 *D_800BF860_u8Ptr;
static inline s32 Chk_cea4(Actor *actor, s32 off, s32 i, s32 id)
{
    if ((D_800BFA46 >> i) & 1) {
        f_SetActorPartModel(PTR_AT(actor, off), 0xC, id);
        return 1;
    }
    return 0;
}
void f_UpdateCrankGearPlacement(Actor *actor) {
    s32 n;
    u8 *q;
    u8 *p;
    u8 *g;

    f_TestAndQueueActorForRenderWithXYZOffset(actor, 0x15E, 0x3C, 0x14);
    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x1D6] & 0x10) {
            break;
        }
        if (*(volatile u8 *)(g + 0x1D6) & 1) {
            f_SetActorPartModel(actor->parts[4], 0xC, 0x34);
            n = 1;
        } else {
            n = 0;
        }
        n += Chk_cea4(actor, 0xCC, 1, 0x33);
        n += Chk_cea4(actor, 0xC8, 2, 0x32);
        n += Chk_cea4(actor, 0xC4, 3, 0x31);
        g_GameState.pad1[0x1D5] |= 0x10;
        if (n == 4) {
            D_800BF860_u8Ptr = 0;
            actor->subState++;
        }
        break;
    case 1:
        q = g_SceneState;
        if (S32_AT(q, 0x58) != 0) {
            AS_S32(actor->linked) = S32_AT(q, 0x58);
            S32_AT(q, 0x58) = 0;
            actor->unk60 = 0;
            actor->subState++;
        }
        break;
    case 2:
        p = actor->linked;
        S16_AT(actor->parts[6], 8) = (0xA00 - (U16_AT(PTR_AT(p, 0x38), 2) << 9)) & 0xFFF;
        S16_AT(actor->parts[5], 8) = S16_AT(actor->parts[6], 8) >> 1;
        if (D_800BFA46 & 0x20) {
            S16_AT(actor->parts[6], 8) = 0;
            actor->subState = 10;
            break;
        }
        if (actor->unk60 == 0 && U16_AT(PTR_AT(p, 0x38), 2) >= 2) {
            actor->unk60 = 1;
        }
        if (!(g_FrameCounter_u16 & 7) && actor->unk60 != 0) {
            f_PlaySoundEffect(0x1A, 0xE, -0x1E);
        }
        break;
    }
}

#define PT_e2d4(a, i) (*(u8 **)((a) + 0xC0 + (i) * 4))
extern u8 D_80145324[][2];
extern s16 *D_8014531C[];
void f_UpdateWaterTempleCrankActor(Actor *actor)
{
    s16 *d;
    s32 i;
    u8 *g;

    switch (actor->state) {
    case 0:
        actor->partFrame = D_80145324[actor->subtype][0];
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->state++;
        actor->renderMode = 0;
        actor->renderKind = 0;
        d = D_8014531C[actor->subtype];
        for (i = 0; i < actor->partFrame; i++) {
            PT_e2d4((u8 *)actor, i) = f_AllocateActorModelPart();
            S16_AT(PT_e2d4((u8 *)actor, i), 6) = *d++;
            S16_AT(PT_e2d4((u8 *)actor, i), 0) = *d++;
            S16_AT(PT_e2d4((u8 *)actor, i), 2) = *d++;
            S16_AT(PT_e2d4((u8 *)actor, i), 4) = *d++;
            S16_AT(PT_e2d4((u8 *)actor, i), 8) = 0;
            S16_AT(PT_e2d4((u8 *)actor, i), 0xA) = 0;
            S16_AT(PT_e2d4((u8 *)actor, i), 0xC) = 0;
            f_SetActorPartModel(PT_e2d4((u8 *)actor, i), 0xC, *d++);
        }
        if (actor->subtype == 1) {
            g = (u8 *)&g_GameState;
            if (g[0x6E] == 0xFF) {
                g[0x1D6] = (g[0x1D6] | 8) & 0xEF;
            }
        }
        actor->renderMode |= 4;
        if (actor->subtype == 0) {
            PT_e2d4((u8 *)actor, 0)[0x3F] = 0x28;
        } else {
            PT_e2d4((u8 *)actor, 0)[0x3F] = 0x50;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateCrankHandlePlacement(actor);
            break;
        case 1:
            f_UpdateCrankGearPlacement(actor);
            break;
        }
        if (actor->active != 0) {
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

extern void f_SetActorPartModel();
s32 f_SetCrankPartModel(u8 *a, s32 i)
{
    if ((D_800BFA46 >> i) & 1) {
        switch (i) {
        case 0:
            f_SetActorPartModel(*(u8 **)(a + 0xD0), 0xC, 0x34);
            break;
        case 1:
            f_SetActorPartModel(*(u8 **)(a + 0xCC), 0xC, 0x33);
            break;
        case 2:
            f_SetActorPartModel(*(u8 **)(a + 0xC8), 0xC, 0x32);
            break;
        case 3:
            f_SetActorPartModel(*(u8 **)(a + 0xC4), 0xC, 0x31);
            break;
        }
        return 1;
    }
    return 0;
}

s32 f_UpdateTempleDoorTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *e;
    u8 *e0;
    u8 *e2;
    u8 *e4;

    switch (actor->step) {
    case 0:
        if (actor->onGround != 0 && tomba->forceUpdate == 0) {
            if (tomba->onGround != 0) {
                actor->step++;
                f_BeginInteriorEntryTransition(actor);
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
            } else if (tomba->swimming != 0) {
                actor->flags = 2;
                actor->step++;
                if (actor->unkBF != 0) {
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
                f_ResetTombaControlState(tomba);
                e0 = g_SceneState;
                e0[0x10] = 1;
                e0[0xF] = actor->subtype;
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
            }
        }
        break;
    case 1:
        if (f_OpenInteriorEntranceDoor(actor) != 0 && g_InsideWeaponlessInterior != 0) {
            actor->step++;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
        }
        break;
    case 2:
        e2 = g_SceneState;
        if (e2[0x10] == 2 && e2[7] == 0) {
            actor->flags = 1;
            actor->step++;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset += 0x320;
            actor->height += 0x320;
        }
        break;
    case 3:
        if (actor->onGround != 0 && tomba->forceUpdate == 0) {
            if (tomba->onGround != 0) {
                if (g_InteriorTransitionGate == 0) {
                    actor->step++;
                    f_BeginInteriorExitTransition(actor);
                    if (g_ScriptedInteractionMode == 0) {
                        g_ScriptedInteractionMode = 2;
                    }
                }
            } else if (tomba->swimming != 0) {
                e = g_SceneState;
                if (e[7] == 0) {
                    actor->flags = 2;
                    actor->step++;
                    if (actor->unkBF != 0) {
                        f_PlaySoundEffect(0x17, 0, 0xF);
                    }
                    f_ResetTombaControlState(tomba);
                    e[0x10] = 3;
                    if (g_ScriptedInteractionMode == 0) {
                        g_ScriptedInteractionMode = 2;
                    }
                }
            }
        }
        break;
    case 4:
        e4 = g_SceneState;
        if (e4[0x10] == 4 && e4[7] == 0) {
            actor->step++;
            e4[0x10] = 0;
        }
        break;
    case 5:
        if (f_CloseInteriorEntranceDoor(actor) != 0) {
            actor->flags = 1;
            actor->step = 0;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset -= 0x320;
            actor->height -= 0x320;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs the mode-2 Water Temple interior transition that coordinates proximity, input readiness, letterboxing,
 * interior entry/exit state, the area-0 spawn mask, facing reversal, and contact-bound expansion. Returns
 * true after Tomba leaves the entrance region and the state resets. */
s32 f_RunWaterTempleMaskedInteriorTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    u8 *q;
    u8 *c;

    switch (actor->step) {
    case 0: /* outside: he has to be swimming, and not in the middle of a crossing */
        if (tomba->zone != actor->zone) {
            goto common;
        }
        if (tomba->swimming == 0) {
            return 0;
        }
        if (tomba->unk61 != 0) {
            return 0;
        }
        {
            s32 one;
            u8 *h;
            u8 *sp;
            s32 m;

            actor->flags = 2;
            actor->step++;
            f_ResetTombaControlState(tomba);
            h = g_SceneState;
            sp = &g_ScriptedInteractionMode;
            one = 1;
            m = actor->contactSide;
            h[0x10] = one;
            h[0x17] = (one - m) * 16;
            h[0xF] = actor->subtype;
            if (*sp == 0) {
                *sp = 2;
            }
            *(s32 *)(h + 0x48) = one;
            actor->unk68 = one;
        }
        break;
    case 1: /* wait for the scene inside */
        if (actor->unk68 != 0) {
            if (*(volatile u8 *)&g_InsideWeaponlessInterior == 0) {
                return 0;
            }
            actor->step++;
        } else {
            if (g_InsideWeaponlessInterior == 0) {
                return 0;
            }
            actor->step++;
        }
        break;
    case 2: /* inside */
        g = g_SceneState;
        if (g[0x10] != 2 || g[7] != 0) {
            return 0;
        }
        actor->flags = 1;
        actor->step++;
        actor->unk68 = 0;
        actor->contactSide = 1 - actor->contactSide;
        actor->heightOffset += 0x320;
        actor->height += 0x320;
        break;
    case 3:
        /* wait until he swims back */
        if (actor->onGround == 0 || tomba->forceUpdate != 0) {
            goto common;
        }
        if (tomba->swimming != 0) {
            q = g_SceneState;
            if (q[7] != 0) {
                return 0;
            }
            actor->flags = 2;
            actor->step++;
            f_ResetTombaControlState(tomba);
            q[0x10] = 3;
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
            *(s32 *)(q + 0x48) = 1;
            actor->unk68 = 1;
        }
        break;
    common: /* or the scene was left in another way (0x48 = it is in use) */
        c = g_SceneState;
        if (*(s32 *)(c + 0x48) == 0) {
            return 0;
        }
        actor->step++;
        *(s32 *)(c + 0x48) = 0;
        break;
    case 4: /* the fade is over */
        g = g_SceneState;
        if (g[0x10] == 4) {
            if (g[7] != 0) {
                return 0;
            }
            actor->step++;
            g[0x10] = 0;
        } else {
            if (g[0x10] != 0) {
                return 0;
            }
            actor->step++;
        }
        break;
    case 5: /* outside again */
        actor->flags = 1;
        actor->step++;
        actor->unk68 = 0;
        actor->contactSide = 1 - actor->contactSide;
        actor->heightOffset -= 0x320;
        actor->height -= 0x320;
        break;
    case 6: /* ready again when he goes away */
        if (tomba->zone != actor->zone) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs the animated mode-2 interior door variant. It begins entry or exit transitions, opens and closes the
 * door model, mirrors its yaw after side changes, coordinates the area-0 spawn mask, and returns true after
 * the full cycle resets. */
s32 f_RunWaterTempleAnimatedInteriorDoorTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    u8 *q;
    u8 *c;

    switch (actor->step) {
    case 0: /* outside: Tomba has come to the door */
        if (tomba->zone != actor->zone) {
            goto common;
        }
        if (tomba->subState != 0) {
            return 0;
        }
        {
            s32 one;
            u8 *h;
            s32 m;

            actor->step++;
            g_ScriptedInteractionMode = 2;
            h = g_SceneState;
            one = 1;
            m = actor->contactSide;
            h[0x10] = 5;
            h[0x17] = (one - m) * 16;
            h[0xF] = actor->subtype;
            f_BeginInteriorEntryTransition(actor);
            *(s32 *)(h + 0x48) = one;
            actor->onGround = actor->unk68 = one;
        }
        break;
    case 1: /* open it; when the scene inside is ready, go on */
        if (actor->unk68 != 0) {
            if (f_OpenInteriorEntranceDoor(actor) != 0 && g_InsideWeaponlessInterior != 0) {
                actor->step++;
                f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            }
        } else if (g_InsideWeaponlessInterior != 0) {
            actor->unk50 = 0x400;
            actor->step++;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
        }
        break;
    case 2: /* inside */
        g = g_SceneState;
        if (g[0x10] != 2 || g[7] != 0) {
            return 0;
        }
        actor->flags = 1;
        actor->step++;
        actor->unk68 = 0;
        actor->contactSide = 1 - actor->contactSide;
        actor->heightOffset += 0x320;
        actor->height += 0x320;
        break;
    case 3:
        /* wait until he comes back to the door */
        if (actor->onGround == 0 || tomba->forceUpdate != 0) {
            goto common;
        }
        /* leave */
        if (tomba->onGround != 0) {
            q = g_SceneState;
            if (q[7] != 0) {
                return 0;
            }
            actor->step++;
            f_BeginInteriorExitTransition(actor);
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
            *(s32 *)(q + 0x48) = 1;
            actor->unk68 = 1;
        }
        break;
    common: /* or the scene was left in another way (0x48 = it is in use) */
        c = g_SceneState;
        if (*(s32 *)(c + 0x48) == 0) {
            return 0;
        }
        actor->step++;
        *(s32 *)(c + 0x48) = 0;
        break;
    case 4: /* the fade is over */
        g = g_SceneState;
        if (g[0x10] == 4) {
            if (g[7] != 0) {
                return 0;
            }
            actor->step++;
            g[0x10] = 0;
        } else {
            if (g[0x10] != 0) {
                return 0;
            }
            actor->step++;
        }
        break;
    case 5:
        /* close it */
        if (actor->unk68 != 0) {
            if (f_CloseInteriorEntranceDoor(actor) != 0) {
                actor->flags = 1;
                actor->step++;
                actor->unk68 = 0;
                actor->contactSide = 1 - actor->contactSide;
                actor->heightOffset -= 0x320;
                actor->height -= 0x320;
            }
            break;
        }
        actor->unkBF = 0;
        /* he did not go through it: close it at once */
        while (f_CloseInteriorEntranceDoor(actor) == 0) {
        }
        actor->unkBF = 1;
        actor->flags = 1;
        actor->step = 0;
        actor->contactSide = 1 - actor->contactSide;
        actor->heightOffset -= 0x320;
        actor->height -= 0x320;
        return 1;
    case 6:
        /* ready again when he goes away */
        if (tomba->zone != actor->zone) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern s32 rand();
/* Waits for RoundCogCutscene to pass state 4, shakes the mode-2 barrier model for sixteen frames, emits two
 * break-effect bursts and sounds, then clears the model-part payload and marks the barrier inactive. */
void f_RunRoundCogBarrierBreakEffect(u8 *a) {
    u8 *p;
    u8 *q;
    s32 r;
    switch (a[5]) {
    case 0:
        if (D_800BFA3A >= 5) {
            a[5] = 1;
            S16_AT(a, 0x42) = 0x10;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
        }
        S16_AT(PTR_AT(a, 0xC0), 2) = (g_FrameCounter_u16 & 1) * 6;
        r = ((rand() & 3) - 2) * 6;
        q = PTR_AT(a, 0xC0);
        S16_AT(q, 4) = r;
        S16_AT(q, 0) = r;
        break;
    case 2:
        p = a + 0x2C;
        f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), p, 0xA00, 8);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), p, 0x800, 0x18);
        f_PlaySoundEffect(0xC, 0, 0);
        S32_AT(PTR_AT(a, 0xC0), 0x40) = 0;
        a[0xBF] = 0;
        a[5]++;
        break;
    }
}

/* Runs the Water Temple Crying Door contact, status reaction, message, sound, and interior transition
 * sequence while starting The Crying Door event.\n\nEvent ownership atlas: starts 0x57 The Crying Door . */
void f_RunWaterTempleCryingDoorTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    switch (actor->subState) {
    case 0:
        if (tomba->zone != actor->zone) break;
        if (tomba->subState != 0) break;
        actor->subState++;
        g_ScriptedInteractionMode = 2;
        f_StartEvent(0x57);
        break;
    case 1:
        if (tomba->forceUpdate != 0) break;
        if (tomba->statusFlags & 2) {
            actor->subState = 2;
            tomba->subState = 0x39;
            tomba->step = 2;
        } else if (tomba->statusFlags & 1) {
            actor->subState = 5;
            tomba->subState = 0x38;
            tomba->step = 2;
        } else {
            actor->subState = 6;
        }
        break;
    case 3:
        actor->onGround = 1;
        actor->subState++;
        g_TransitionDirection_u8 = (1 - actor->contactSide) << 4;
        f_QueueResourceMessage(0x50, 0x41);
        f_PlaySoundEffect(0x91, 0, 0);
    case 4:
        if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
            actor->subState = 7;
        }
        break;
    case 2:
    case 5:
        if (g_TombaCutsceneControl == 0) break;
        actor->subState++;
        break;
    case 6:
        if (g_TimeStopped == 0) {
            f_QueueResourceMessage(0x51, 0x41);
            f_PlaySoundEffect(0x19, 0, 0);
        }
        actor->subState++;
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 0;
        {
        u8 t = actor->contactSide;
        g_ScriptedInteractionMode = 0;
        g_TransitionDirection_u8 = t << 4;
        }
        break;
    case 7:
        if (tomba->zone != actor->zone) {
            actor->subState = 0;
        }
        break;
    }
}

/* Runs the compact interior entry/exit state machine dispatched by Water Temple entrance mode 6, coordinating
 * control reset, transition direction, letterboxing, facing reversal, and contact-bound expansion. */
void f_RunWaterTempleMode6InteriorTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (actor->step) {
    case 0:
        if (tomba->zone == actor->zone && tomba->swimming != 0 && tomba->unk61 == 0) {
            u8 *h;
            u8 *sp;
            s32 one;
            s32 m;

            actor->flags = 2;
            actor->step++;
            f_ResetTombaControlState(tomba);
            h = g_SceneState;
            sp = &g_ScriptedInteractionMode;
            one = 1;
            m = actor->contactSide;
            h[0x10] = one;
            h[0x17] = (one - m) * 16;
            h[0xF] = actor->subtype;
            if (*sp == 0) {
                *sp = 2;
            }
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            actor->step++;
        }
        break;
    case 2:
        g = g_SceneState;
        if (g[0x10] == 2 && g[7] == 0) {
            actor->flags = 1;
            actor->step++;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset += 0x320;
            actor->height += 0x320;
        }
        break;
    case 3:
        if (actor->onGround != 0 && tomba->forceUpdate == 0 && tomba->swimming != 0) {
            u8 *h = g_SceneState;
            if (h[7] == 0) {
                actor->flags = 2;
                actor->step++;
                f_ResetTombaControlState(tomba);
                h[0x10] = 3;
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
            }
        }
        break;
    case 4:
        g = g_SceneState;
        if (g[0x10] == 4 && g[7] == 0) {
            actor->step++;
            g[0x10] = 0;
        }
        break;
    case 5:
        actor->flags = 1;
        actor->step++;
        actor->contactSide = 1 - actor->contactSide;
        actor->heightOffset -= 0x320;
        actor->height -= 0x320;
        break;
    case 6:
        if (tomba->zone != actor->zone) {
            actor->step = 0;
        }
        break;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V175;
extern s8 g_TransitionDirection;
/* Runs entrance mode 8. On contact it starts letterboxing, emits three dust effects around Tomba, records
 * transition direction, and advances the shared interior-door transition until Tomba leaves the trigger
 * region. */
void f_RunWaterTempleDustEntranceTransition(Actor *actor) {
    V175 v;
    Tomba *tomba = g_Tomba;
    u8 *g = g_SceneState;
    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
        actor->z = actor->unk8C - 0x48;
    } else {
        actor->z = actor->unk8C;
    }
    switch (actor->subState) {
    case 0:
        if (tomba->zone != actor->zone) break;
        if (tomba->subState != 0) break;
        actor->subState = 1;
        g_ScriptedInteractionMode = 2;
        v.a = tomba->x;
        if (tomba->statusFlags & 4) {
            v.b = tomba->y - 0x50;
        } else {
            v.b = tomba->y - 0x8C;
        }
        v.c = tomba->z;
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x1E);
        v.b = tomba->y;
        v.a = tomba->x - 0x3C;
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x1E);
        v.a = tomba->x + 0x3C;
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x1E);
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
}

extern u8 g_Tomba_facing;
static inline s32 DoorReject_e608(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        g_ScriptedInteractionMode = 0;
        f_QueueResourceMessage(0x2B, 0x41);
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
/* Runs entrance mode 10. It normalizes the door after the relevant area transition, blocks an unpurified
 * approach with resource message 0x2B, and, once purified-area bit 1 is set, opens the door and starts warp
 * destination 0x011E. */
void f_RunWaterTemplePurificationWarpDoor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    s8 *q;
    s32 v;

    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0] == 0x14) {
            a[0] = 2;
            S16_AT(a, 0x50) = 0x400;
            a[5]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            S16_AT(a, 0x42) = 8;
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
            g_GameState.pad1[0] = 0x12;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (!(g_PurifiedAreas & 2)) {
                a[5]++;
            } else {
                q = (s8 *)g_SceneState;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    g_ScriptedInteractionMode = 2;
                    f_ResetTombaControlState(tomba);
                    a[0] = 2;
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
            }
        }
        break;
    case 4:
        if (DoorReject_e608(a) != 0) {
            a[5] = 0;
        }
        break;
    case 5:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
            g_GameplayPhase = 1;
            g = g_SceneState;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x11E;
        }
        break;
    }
}

extern u8 g_CameraState_u8Array[];
extern u8 D_800BFA32;
extern s16 D_801003F8;
/* Runs the camera sequence after all five Pig Nose Panel bits set the tower-open flag. It frames and opens
 * the paired tower model parts, moves Tomba into position, restores the previous camera, and releases control
 * after the final camera transition. */
void f_RunPigNosePanelTowerOpeningSequence(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[5]) {
    case 0:
        if (!(D_800BFA32 & 0x80)) break;
        a[0] = 2;
        a[5]++;
        f_SetCameraMode(1);
        S16_AT(c, 0x6E) = 0x100;
        S16_AT(c, 0x70) = 0x400;
        S16_AT(c, 0x6C) = D_801003F8 * 5;
        S16_AT(c, 0x3A) = U16_AT(a, 0x2E);
        S16_AT(c, 0x3E) = U16_AT(a, 0x32) - 0xC8;
        S16_AT(c, 0x42) = U16_AT(a, 0x36);
        break;
    case 1:
        if (c[0x66] != 3) break;
        a[5]++;
        c[0x76] = 1;
        S16_AT(a, 0x42) = 0x1E;
        S16_AT(a, 0x7E) = 0;
        break;
    case 2:
        if (--S16_AT(a, 0x42) == -1) {
            S16_AT(a, 0x42) = 0x46;
            a[5]++;
            c[0x76] = 0;
        }
        goto tick;
    case 3:
        if (--S16_AT(a, 0x42) == -1) {
            S16_AT(a, 0x42) = 0x1E;
            a[5]++;
            tomba->x = 0x4340;
            tomba->y = -0x230C;
            tomba->z = 0x1100;
            tomba->zone = 0xF;
            f_SetTombaAnimationIfChanged(tomba, 0xC4, 8);
        } else {
            *(*(u16 **)(a + 0xC0)) -= 9;
            *(*(u16 **)(a + 0xC4)) += 9;
        }
        S16_AT(c, 0x6E) -= 8;
        S16_AT(c, 0x3E) -= 0xA;
    tick:
        if (!(U16_AT(a, 0x7E) & 0xF)) f_PlaySoundEffect(0xD, -0x1D, -0x14);
        S16_AT(a, 0x7E)++;
        break;
    case 4:
        if (--S16_AT(a, 0x42) == -1) {
            S16_AT(a, 0x42) = 0x10;
            a[5]++;
            c[0x64] = 2;
            S16_AT(c, 0x6E) = 0x100;
            S16_AT(c, 0x70) = 0x400;
            f_SetCameraFocusPosition(POS(tomba));
        }
        break;
    case 5:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
            f_RestorePreviousCameraMode();
            f_SetTombaAnimationIfChanged(tomba, 2, 4);
        }
        break;
    case 6:
        if (c[0x66] != 3) break;
        a[5]++;
        g_ScriptedButtonsHeld = 0;
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        break;
    case 7:
        g_ScriptedButtonsHeld = 0x80;
        break;
    }
}

extern void f_ResetTombaControlState(e);
/* Runs entrance mode 12 as a guarded one-shot warp trigger. After transition readiness and contact checks, it
 * disables control, enables letterboxing, and starts warp destination 0x1300. */
void f_RunWaterTempleMode12WarpTrigger(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        actor->flags = 2;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            actor->flags = 1;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            g = g_SceneState;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                actor->subState = 3;
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
                f_ResetTombaControlState(tomba);
                actor->flags = 2;
                g_GameplayPhase = 1;
                g[7] = 2;
                g[0x31] = 1;
                *(s16 *)(g + 0x32) = 0x1300;
            }
        }
        break;
    }
}

/* Emits eight randomized transient debris effects around both sides of the mode-13 raft actor. The mode
 * argument selects a vertical fall or rotation-relative outward spread. */
void f_SpawnWaterTempleRaftDebrisEffects(Actor *actor, s32 mode) {
    s16 v[8];
    s32 j;
    s16 ang2;
    s32 i;
    s16 r;
    s32 dx;
    s32 dz;
    s16 h;
    s32 t;

    j = 0;
    ang2 = actor->rotY + 0x400;
    for (; j < 4; j++) {
        for (i = 0; i < 2; i++) {
            r = (rand() & 0x3F) + 0xC8;
            if (i != 0) {
                r = -r;
            }
            dx = (rcos(actor->rotY) * r) >> 12;
            dz = (-rsin(actor->rotY) * r) >> 12;
            h = rand() & 0x1FF;
            v[1] = actor->x + dx;
            v[5] = actor->z + dz;
            if (mode == 0) {
                v[3] = actor->y - h;
            } else {
                t = (rcos(ang2) * h) >> 12;
                {
                    s32 u = (-rsin(ang2) * h) >> 12;
                    v[1] -= t;
                    v[5] -= u;
                }
                v[3] = actor->y - (h >> 4);
            }
            if (i != 0) {
                r = -0xA;
            } else {
                r = -0x1E;
            }
            f_SpawnFlaggedTransientEffectAtFixedPosition(0, v, r);
        }
    }
}

extern u8 D_800BFA44;
/* Runs the initial mode-13 raft sequence after WaterPigBagAndRaftGuyProgress bit 7 is set. It emits debris in
 * two patterns, lowers the model into place, records deployment bit 6, then converts the actor to its
 * post-deployment travel behavior after letterboxing ends. */
void f_RunWaterTempleRaftDeploymentSequence(u8 *a)
{
    u8 *m;
    u8 *g;

    switch (a[5]) {
    case 0:
        if (D_800BFA44 & 0x80) {
            *(s16 *)(a + 0x40) = 5;
            a[5]++;
        }
        break;
    case 1:
        if (!(g_FrameCounter_u16 & 7)) {
            f_SpawnWaterTempleRaftDebrisEffects(a, 0);
            if (--*(s16 *)(a + 0x40) <= 0) {
                *(s16 *)(a + 0x4E) = 0;
                a[5]++;
            }
        }
        break;
    case 2:
        *(s16 *)(a + 0x4E) += 2;
        m = *(u8 **)(a + 0xC0);
        *(s16 *)(m + 8) -= *(s16 *)(a + 0x4E);
        g = *(u8 **)(a + 0xC0);
        if (*(s16 *)(g + 8) < -0x3FF) {
            *(s16 *)(g + 8) = -0x400;
            *(s16 *)(a + 0x40) = 5;
            f_SpawnWaterTempleRaftDebrisEffects(a, 1);
            a[5]++;
        }
        break;
    case 3:
        if (!(g_FrameCounter_u16 & 3)) {
            f_SpawnWaterTempleRaftDebrisEffects(a, 1);
            if (--*(s16 *)(a + 0x40) <= 0) {
                g_GameState.pad1[0x1D3] |= 0x40;
                a[5]++;
            }
        }
        break;
    case 4:
        if (g_ScriptedInteractionMode == 0) {
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
            a[0x5E] = 1;
            a[5] = 0;
            a[2] = 0x18;
            a[8] = 0;
        }
        break;
    }
}

/* Runs the post-deployment mode-13 raft travel trigger. After contact and transition-readiness checks it
 * disables control, starts warp destination 0x000A, and records unlocked-door bit 0. */
void f_RunWaterTempleRaftTravelWarp(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        actor->flags = 2;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            actor->flags = 1;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            g = g_SceneState;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                actor->subState = 3;
                f_ResetTombaControlState(tomba);
                g_ScriptedInteractionMode = 2;
                actor->flags = 2;
                g_GameplayPhase = 1;
                g[7] = 2;
                g[0x31] = 1;
                *(s16 *)(g + 0x32) = 0xA;
                {
                    u8 *h = (u8 *)&g_GameState;
                    h[0x16B] |= 1;
                }
            }
        }
        break;
    }
}

typedef struct { s16 x, y, z; u8 b6; s16 w, h; } TEnt08;
extern u8 D_80145328[];
extern u8 D_80145338[];
extern TEnt08 D_80145348[];
extern u8 g_Tomba_statusFlags;
extern u8 D_801453F8[];
void f_UpdateTempleTowerActor();
/* Table-driven lifecycle for Water Temple entrances, interior doors, transition triggers, and special gate
 * variants, including the Giant Fish and Round Cog progression branches. */
void f_UpdateWaterTempleEntranceAndDoorActor(Actor *actor) {
    u8 k;

    switch (actor->state) {
    case 0:
        /* kind 0x66 is a plain copy of kind 2 (unk66 = 0x63) */
        if (actor->subtype == 2) {
            actor->unk66 = 0;
        } else if (actor->subtype == 0x66) {
            actor->subtype = 2;
            actor->unk66 = 0x63;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_80145328[actor->subtype]) != 0) {
            break;
        }
        actor->state++;
        actor->poolFlags |= 0x80;
        k = D_80145338[actor->subtype];
        /* the zone and the walking strip in front of the door, from the tables */
        if (k != 0) {
            actor->zone = k;
            if (D_80145348[actor->subtype].x != 0) {
                actor->unk60 = (u16)D_80145348[actor->subtype].x - AS_U16(actor->x);
            } else {
                actor->unk60 = D_80145348[actor->subtype].x;
            }
            if (D_80145348[actor->subtype].z != 0) {
                actor->unk64 = (u16)D_80145348[actor->subtype].z - U16_AT(actor, 0x36);
            } else {
                actor->unk64 = D_80145348[actor->subtype].z;
            }
            actor->unk62 = D_80145348[actor->subtype].y;
            actor->contactSide = D_80145348[actor->subtype].b6;
            actor->width = D_80145348[actor->subtype].w;
            actor->radius = actor->width / 2;
            {
                u16 hh = D_80145348[actor->subtype].h;
                actor->flags = 1;
                actor->height = hh;
            }
            actor->heightOffset = actor->height / 2;
        }
        actor->unk50 = 0;
        actor->unkBF = 1;
        actor->unk5A = U16_AT(actor, 0x56);
        /* what is special in each door */
        switch (actor->subtype) {
        case 0:
        case 1:
            actor->animation = 1;
            actor->unk88 = AS_U16(actor->x);
            actor->unk8C = U16_AT(actor, 0x36);
            break;
        case 2:
            actor->animation = 1;
            actor->unk68 = 0;
            /* the copy: another place and another model */
            if (actor->unk66 == 0x63) {
                actor->unk62 = -0xC0;
                actor->zone = 9;
                actor->unk60 = 0x2C77 - AS_U16(actor->x);
                actor->contactSide = 0;
                actor->unk64 = 0x166D - U16_AT(actor, 0x36);
                f_SetActorPartModel(actor->parts[0], 0xC, 0x19);
            } else if (D_800BFA3A >= 5) {
                /* the Round Cog has already broken this barrier */
                S32_AT(actor->parts[0], 0x40) = 0;
                actor->unkBF = 0;
                actor->subState = 3;
            }
            break;
        case 3:
        case 4:
            actor->animation = 1;
            break;
        case 5:
            actor->animation = 0;
            /* with time stopped (g_TimeStopped) the door has another model */
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x71);
            }
            break;
        case 6:
            actor->animation = 1;
            actor->unkBF = 0;
        case 12:
            actor->partFrame = 0;
            break;
        case 7:
            actor->animation = 1;
            actor->unkBF = 0;
            actor->partFrame = 0;
            {
                u8 *g = g_SceneState;
                /* Tomba has just come in through this door: go on from the inside. */
                if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                    actor->state = 1;
                    actor->subState = 0;
                    actor->step = 2;
                    f_ApplyInteriorEntranceDoorMirroredYaw(actor);
                }
            }
            actor->unk88 = AS_U16(actor->x);
            actor->unk8C = U16_AT(actor, 0x36);
            break;
        case 8:
            actor->animation = 1;
            actor->unkBF = 0;
            actor->partFrame = 0;
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                    actor->state = 1;
                    actor->subState = 2;
                    actor->step = 2;
                    f_ApplyInteriorEntranceDoorMirroredYaw(actor);
                }
            }
            actor->unk8C = U16_AT(actor, 0x36);
            break;
        case 9:
            actor->animation = 1;
            actor->unkBF = 0;
            actor->partFrame = 0;
            /* locked until the Giant Fish is awake */
            if (g_EventWakeUpTheGiantFish != 0xFF) {
                actor->flags = 2;
                actor->behaviour = 0;
            } else {
                actor->behaviour = 1;
                {
                    u8 *g = g_SceneState;
                    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                        actor->state = 1;
                        actor->subState = 0;
                        actor->step = 2;
                        f_ApplyInteriorEntranceDoorMirroredYaw(actor);
                        }
                    }
            }
            break;
        case 10:
            actor->animation = 1;
            actor->unkBF = 1;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x70);
            }
            break;
        case 11:
            /* the tower door: two leaves and an effect on the first one */
            if (g_FreeModelPartCount < 2) {
                actor->state = 3;
                break;
            }
            f_InitializeSinglePartActorModel(actor, 0xC, 0x3C);
            f_AppendWaterTempleActorModelPart(actor, D_801453F8, 4, 0xC, 0x3D);
            S16_AT(actor, 0x54) = 0;
            S16_AT(actor, 0x56) = 0;
            S16_AT(actor, 0x58) = 0;
            /* already open: the leaves start apart */
            if (D_800BFA32 & 0x80) {
                actor->subState = 0x63;
                actor->flags = 2;
                U16_AT(actor->parts[0], 0) -= 0x276;
                U16_AT(actor->parts[1], 0) += 0x276;
            }
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0x28;
            actor->parts[1][0x3F] = 0x28;
            {
                Actor *o = f_AllocateActor(actor->parts[0], 1, 4, 0x4F);
                if (o != NULL) {
                    o->callback = f_UpdateTempleTowerActor;
                    o->subtype = 2;
                }
            }
            break;
        case 13:
            /* the raft: kind 1 = already in place */
            if (D_800BFA44 & 0x80) {
                actor->behaviour = 1;
                actor->variant = 0x1F;
                actor->partFrame = 0;
            } else {
                actor->behaviour = 0;
                actor->variant = 0x1F;
            }
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0x10;
            S16_AT(actor, 0x56) = 0x127;
            actor->radius = 0x30;
            actor->width = 0x60;
            actor->heightOffset = 0x240;
            actor->height = 0x240;
            break;
        }
        break;
    case 1: /* inside an interior only the door in use is drawn */
        {
            u8 *g = g_SceneState;
            if (g[0xE] != 0) {
                if (g[0xF] == actor->subtype) {
                    f_QueueClass4ActorForRender(actor);
                }
            } else {
                f_TestAndQueueActorForRender(actor);
            }
        }
        switch (actor->subtype) {
        case 0:
            {
                u8 *g = g_SceneState;
                /* this door moves when the view is from the inside */
                if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                    actor->x = AS_U16(actor->unk88) + 0x163;
                    S16_AT(actor, 0x36) = AS_U16(actor->unk8C) + 0xB2;
                } else {
                    actor->x = AS_U16(actor->unk88);
                    S16_AT(actor, 0x36) = AS_U16(actor->unk8C);
                }
            }
            f_UpdateInteriorEntranceDoorTransition(actor);
            break;
        case 1:
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                    actor->x = AS_U16(actor->unk88) - 0x54;
                    S16_AT(actor, 0x36) = AS_U16(actor->unk8C) + 0xAB;
                } else {
                    actor->x = AS_U16(actor->unk88);
                    S16_AT(actor, 0x36) = AS_U16(actor->unk8C);
                }
            }
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x7D);
            break;
        case 2:
            /* kind 2 is the barrier itself, its copy an animated door */
            if (actor->unk66 == 0) {
                f_RunRoundCogBarrierBreakEffect(actor);
                f_RunWaterTempleMaskedInteriorTransition(actor);
            } else {
                f_RunWaterTempleAnimatedInteriorDoorTransition(actor);
            }
            f_UpdateEntranceContactIndicator(actor, 0x7E);
            break;
        case 3:
            {
                Tomba *tomba = g_Tomba;
                /* a door that opens by itself when Tomba comes to its zone */
                switch (actor->subState) {
                case 0:
                    if (tomba->zone == actor->zone && tomba->subState == 0) {
                        actor->subState = 1;
                        g_ScriptedInteractionMode = 2;
                    }
                    break;
                case 1:
                    actor->subState = 2;
                    g_TransitionDirection_u8 = (1 - actor->contactSide) << 4;
                    actor->onGround = 1;
                case 2:
                    if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
                        actor->subState++;
                    }
                    break;
                case 3:
                    /* ready again once he has left */
                    if (tomba->zone != actor->zone) {
                        actor->subState = 0;
                    }
                    break;
                }
            }
            break;
        case 4:
            f_RunWaterTempleCryingDoorTransition(actor);
            break;
        case 5:
            /* only for a small Tomba (status bit 4) */
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(actor);
            }
            f_UpdateEntranceContactIndicator(actor, 0x67);
            break;
        case 6:
            f_RunWaterTempleMode6InteriorTransition(actor);
            break;
        case 7:
            {
                u8 *g = g_SceneState;
                s32 z;
                if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                    z = AS_U16(actor->unk8C) + 0x100;
                } else {
                    z = AS_U16(actor->unk8C);
                }
                S16_AT(actor, 0x36) = z;
            }
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(actor);
            }
            f_UpdateEntranceContactIndicator(actor, 0x84);
            break;
        case 8:
            f_RunWaterTempleDustEntranceTransition(actor);
            break;
        case 9:
            switch (actor->behaviour) {
            case 0:
                {
                    u8 *gs = (u8 *)&g_GameState;
                    /* the event is done: the door can be used from now on */
                    if (gs[0x72] == 0xFF && gs[3] == 0) {
                        actor->flags = 1;
                        actor->behaviour = 1;
                    }
                }
                break;
            case 1:
                {
                    u8 *g = g_SceneState;
                    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                        actor->x = 0x3312;
                        S16_AT(actor, 0x36) = 0x1CA4;
                    } else {
                        actor->x = 0x31E0;
                        S16_AT(actor, 0x36) = 0x1A36;
                    }
                }
                f_UpdateInteriorEntranceDoorTransition(actor);
                f_UpdateEntranceContactIndicator(actor, 0x82);
                break;
            }
            break;
        case 10:
            f_RunWaterTemplePurificationWarpDoor(actor);
            break;
        case 11:
            /* drawn also from two zones where the usual test would hide it */
            if (actor->active == 0 && (g_TombaZone_s8Array == 6 || g_TombaZone_s8Array == 0xC)) {
                actor->active = 1;
                f_QueueClass4ActorForRender(actor);
            }
            f_RunPigNosePanelTowerOpeningSequence(actor);
            break;
        case 12:
            f_RunWaterTempleMode12WarpTrigger(actor);
            break;
        case 13:
            /* first the raft is put in the water, then it takes Tomba away */
            switch (actor->behaviour) {
            case 0:
                f_RunWaterTempleRaftDeploymentSequence(actor);
                break;
            case 1:
                f_RunWaterTempleRaftTravelWarp(actor);
                break;
            }
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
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

void f_UpdateMovedDoorTransition(Actor *actor)
{
    u8 *s = g_SceneState;
    s16 x, z;

    if (s[0xE] && s[0xF] == actor->subtype) {
        x = actor->unk88 + 0x163;
        z = actor->unk8C + 0xB2;
    } else {
        x = actor->unk88;
        z = actor->unk8C;
    }
    actor->x = x;
    actor->z = z;
    f_UpdateInteriorEntranceDoorTransition(actor);
}

void f_UpdateMovedDoorWithMarker7D(Actor *actor)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
        actor->x = actor->unk88 - 0x54;
        actor->z = actor->unk8C + 0xAB;
    } else {
        actor->x = actor->unk88;
        actor->z = actor->unk8C;
    }
    f_UpdateInteriorEntranceDoorTransition(actor);
    f_UpdateEntranceContactIndicator(actor, 0x7D);
}

void f_UpdateBarrierDoorWithMarker7E(Actor *actor) {
    if (actor->unk66 == 0) {
        ((void (*)())f_RunRoundCogBarrierBreakEffect)();
        f_RunWaterTempleMaskedInteriorTransition(actor);
    } else {
        f_RunWaterTempleAnimatedInteriorDoorTransition(actor);
    }
    f_UpdateEntranceContactIndicator(actor, 0x7E);
}

void f_UpdateSceneryDoorTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 k = actor->subState;

    switch (k) {
    case 0:
        if (tomba->zone == actor->zone && tomba->subState == 0) {
            actor->subState = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        actor->subState = 2;
        g_TransitionDirection = (k - actor->contactSide) * 16;
        actor->onGround = k;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(actor, tomba) != 0) {
            actor->subState++;
        }
        break;
    case 3:
        if (tomba->zone != actor->zone) {
            actor->subState = 0;
        }
        break;
    }
}

void f_UpdateInteriorEntranceIndicator(Actor *actor) {
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition();
    }
    f_UpdateEntranceContactIndicator(actor, 0x67);
}

void f_UpdateMovedDoorWithMarker84(Actor *actor)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
        actor->z = actor->unk8C + 0x100;
    } else {
        actor->z = actor->unk8C;
    }
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition(actor);
    }
    f_UpdateEntranceContactIndicator(actor, 0x84);
}

void f_UpdateDoorOpenedByItem(Actor *actor) {
    u8 *g;
    u8 *g2;
    switch (actor->behaviour) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x72] == 0xFF && g[3] == 0) {
            actor->flags = 1;
            actor->behaviour = 1;
        }
        break;
    case 1:
        g2 = g_SceneState;
        if (g2[0xE] != 0 && g2[0xF] == actor->subtype) {
            actor->x = 0x3312;
            actor->z = 0x1CA4;
        } else {
            actor->x = 0x31E0;
            actor->z = 0x1A36;
        }
        f_UpdateInteriorEntranceDoorTransition(actor);
        f_UpdateEntranceContactIndicator(actor, 0x82);
        break;
    }
}

void f_UpdateTempleTowerActor();
void f_SpawnTempleTowerActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 4, 0x4F);

    if (r) {
        r->callback = f_UpdateTempleTowerActor;
        r->subtype = 2;
    }
}

/* f_SpawnTempleTowerActor, inlined */
static inline void f_SpawnTempleTowerActor_inl(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 4, 0x4F);

    if (r) {
        r->callback = f_UpdateTempleTowerActor;
        r->subtype = 2;
    }
}
void f_InitializeTempleDoubleDoor(Actor *actor)
{
    if (g_FreeModelPartCount < 2) {
        actor->state = 3;
        return;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0x3C);
    f_AppendWaterTempleActorModelPart(actor, D_801453F8, 4, 0xC, 0x3D);
    S16_AT(actor, 0x54) = 0;
    S16_AT(actor, 0x56) = 0;
    S16_AT(actor, 0x58) = 0;
    if (D_800BFA32 & 0x80) {
        actor->subState = 0x63;
        actor->flags = 2;
        **(u16 **)((u8 *)&actor->parts[0]) -= 0x276;
        **(u16 **)((u8 *)&actor->parts[1]) += 0x276;
    }
    actor->renderMode |= 4;
    (actor->parts[0])[0x3F] = 0x28;
    (actor->parts[1])[0x3F] = 0x28;
    f_SpawnTempleTowerActor_inl(actor->parts[0]);
}

void f_UpdateRaftEntrance(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->behaviour;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_RunWaterTempleRaftDeploymentSequence(actor);
        break;
    case 1:
        f_RunWaterTempleRaftTravelWarp(actor);
        break;
    }
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
}

extern PartPose D_80145400[3];
extern PartPose D_80145418[3];
/* Configures the Magic Flower's three model parts from one of two coordinate/model-index tables and records
 * whether the watered model state is active. */
void f_SetMagicFlowerModelState(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            f_SetActorPartModel(a->parts[i], c, i);
            a->parts[i][0] = D_80145400[i].x;
            a->parts[i][1] = D_80145400[i].y;
            a->parts[i][2] = D_80145400[i].z;
        } else {
            f_SetActorPartModel(a->parts[i], c, i + 3);
            a->parts[i][0] = D_80145418[i].x;
            a->parts[i][1] = D_80145418[i].y;
            a->parts[i][2] = D_80145418[i].z;
        }
    }
    a->pose = b;
}

extern u8 D_8001B7B0[];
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

extern u8 g_FileTable[];
extern u8 g_UsingItem;
extern u8 D_80145400_u8Array[];
/* Full Magic Flower lifecycle callback. It projects watered-state bits into model state, handles Tomba
 * interaction and custom messages 0x61/0x62, runs the watering sequence, and refreshes collision and model
 * state. */
void f_HandleMagicFlowerActor(u8 *a)
{
    s32 s = a[4];
    u8 *g;

    switch (s) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 3, *(s32 *)(g + 0x7C), D_80145400_u8Array) == 0) {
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

typedef struct {
    s16 x, y, w, h;
} Rect16;
extern u8 *D_800A29B8;
extern u8 *D_800A2854[];
void f_UpdateFirstGameSaveStoneState1_2(void) {
    Rect16 r;
    u8 *s;
    s32 w;
    s32 h;

    s = D_800A29B8;
    w = f_MeasureTwoLineText(s);
    if (w < 0) {
        h = 0x20;
        w = -w;
    } else {
        h = 0x10;
    }
    r.x = 0xA0 - w * 4;
    r.y = 0x3C;
    r.w = w * 8;
    r.h = h + 0x2C;
    f_DrawTallMenuText(r.x, 0x3C, 0, s, 0);
    f_DrawTallMenuText(0x80, (s16)(r.y + h + 4), 0, D_800A2854[4], 0);
    f_DrawTallMenuText(0x80, (s16)(r.y + h + 0x18), 0, D_800A2854[5], 0);
    f_DrawPauseMenuButtonIcon(0x4000, 0xBC, r.y + h + 0xC, 0);
    f_DrawPauseMenuButtonIcon(0x2000, 0xBC, r.y + h + 0x20, 0);
    if (r.x > 0x78) {
        r.x = 0x78;
        r.w = 0x50;
    }
    f_DrawUiFrame(&r, 7, 1, 1);
}

extern u8 D_800BFA4F;
extern u8 D_80145430[];
extern u8 D_80145448[];
extern u8 D_80145460[];
extern u8 D_80145478[];
s32 f_UpdateFirstGameSaveStoneState1_3(Actor *actor) {
    s32 s;
    switch (actor->step) {
    case 0:
        actor->step = 1;
        actor->timer2 = 4;
    case 1:
        s = actor->timer2;
        if (s == 4) {
            if (D_800BFA4F & 1) {
                actor->step++;
                f_InitializeActorScript(actor, 0, D_80145430);
                actor->scriptStatus = 1;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else if (s == 3) {
            if (D_800BFA4F & 2) {
                actor->step++;
                f_InitializeActorScript(actor, 0, D_80145448);
                actor->scriptStatus = 1;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else if (s == 2) {
            if (D_800BFA4F & 4) {
                actor->step++;
                f_InitializeActorScript(actor, 0, D_80145460);
                actor->scriptStatus = 1;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else if (s == 1) {
            if (D_800BFA4F & 8) {
                actor->step += 2;
                f_InitializeActorScript(actor, 0, D_80145478);
                actor->scriptStatus = s;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else {
            actor->step = 0;
            return 1;
        }
        actor->timer2--;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) return 0;
        actor->step--;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) return 0;
        actor->step = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

extern u8 D_8014005C[];
extern u8 g_EventNishikiBirdServants;
extern u8 D_800BFA4E;
extern u8 D_800E807E_u8;
extern u8 *D_800A29B4;
extern u8 D_1F800136;
extern u8 *g_CurrentCooperativeWorker;
/* f_DrawWarpSectionName, inlined */
static inline void draw_name(u8 *name)
{
    struct { s16 x; s16 y; s16 w; s16 h; } r;
    s32 n = f_MeasureTwoLineText(name);
    s32 x;

    if (n < 0) {
        r.h = 0x20;
        n = -n;
    } else {
        r.h = 0x10;
    }
    x = 0xA0 - n * 4;
    r.x = x;
    r.y = 0x50;
    r.w = n * 8;
    f_DrawTallMenuText((s16)x, 0x50, 0, (s32)name, 0);
    f_DrawUiFrame(&r, 7, 1, 0);
}
/* The stone that reads the first game's save: standing on it, Tomba can have the memory cards checked for
 * Tomba! data, and what is found there gives him rewards, one message each. The first time it falls from
 * above. */
void f_UpdateFirstGameSaveStoneActor(u8 *a)
{
    s16 t;
    u8 *st;
    u8 *p;

    switch (a[4]) {
    case 0: /* the way in */
        switch (a[5]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x29) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0x8C;
            *(s16 *)(a + 0x82) = 0x118;
            *(s16 *)(a + 0x84) = 0xED;
            *(s16 *)(a + 0x86) = 0xED;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[0x2B] = 0;
            /* the event is done: already on the ground */
            if (g_EventNishikiBirdServants == 0xFF) {
                a[4] = 1;
                a[0] = 1;
                break;
            }
            a[5]++;
            *(s16 *)(a + 0x8A) = *(s16 *)(a + 0x32);
            *(s16 *)(a + 0x32) -= 0x200;
            break;
        case 1: /* wait for the scene (step 0xF) */
            if (D_800BFA4E >= 0xF) {
                a[5] = 2;
                *(s16 *)(a + 0x4A) = 0;
                *(s16 *)(a + 0x50) = 0x200;
            }
            break;
        case 2: /* fall */
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
            if (*(s16 *)(a + 0x4A) > 0x2000) {
                *(s16 *)(a + 0x4A) = 0x2000;
            }
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            if (*(s16 *)(a + 0x32) >= *(s16 *)(a + 0x8A)) {
                *(s16 *)(a + 0x32) = *(s16 *)(a + 0x8A);
                p = f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
                p[0x28] |= 0x80;
                f_PlaySoundEffect(0x32, -0xE, 0);
                *(s16 *)(a + 0x40) = 0xF;
                a[5]++;
                D_800E807E_u8 = 1;
            }
            f_UpdateActorUnscaledModelTransforms(a);
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            break;
        case 3: /* a moment later the scene goes on */
            if (--*(s16 *)(a + 0x40) == -1) {
                a[4] = 1;
                a[5] = 0;
                a[0] = 1;
                D_800BFA4E = 0x14;
                D_800E807E_u8 = 0;
            }
            f_UpdateActorUnscaledModelTransforms(a);
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            break;
        }
        break;
    case 1: /* on the ground */
        switch (a[5]) {
        case 5:
            a[0] = 1;
            a[5] = 0;
        case 0:
            /* Tomba is on it (unk2B == 3) */
            if (a[0x2B] == 3) {
                a[5]++;
                st = (u8 *)&g_GameState;
                if (st[0x1DE] < 0x28) {
                    st[0x1DE] = 0x28;
                }
            }
            break;
        case 1: /* "Tomba MEMORY CARD"; circle goes on */
            draw_name(D_800A29B4);
            if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
                a[5]++;
                f_PlaySoundEffect(0x11, 0, 0);
            }
            break;
        case 2: /* "Checking Tomba save data. Continue?" */
            f_UpdateFirstGameSaveStoneState1_2();
            /* yes: another worker shows the card screen (f_UpdateMaxDataMenu); D_800BFA4F = what it found */
            if (g_ButtonsPressedThisFrame & PAD_CROSS) {
                a[5]++;
                D_1F800136 = 2;
                g_CurrentCooperativeWorker[0x6B] = 10;
                *(s16 *)(g_CurrentCooperativeWorker + 0x50) = 0;
                D_800BFA4F = 0;
            } else if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
                /* no */
                a[5] += 2;
                f_PlaySequencedMusic(1);
            }
            break;
        case 3: /* the rewards */
            if (f_UpdateFirstGameSaveStoneState1_3(a) != 0) {
                a[5]++;
            }
            break;
        case 4: /* not usable for one frame, then from the start */
            a[0] = 2;
            a[5]++;
            break;
        }
        a[0x2B] = 0;
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_InitializeMaxDataMenu(void);
void f_UpdateMaxDataMenu(void);
void f_RunMaxDataMenuWorker(void)
{
    switch (U16_AT(g_CurrentCooperativeWorker, 0x50)) {
    case 0:
        f_InitializeMaxDataMenu();
        break;
    case 1:
        f_UpdateMaxDataMenu();
        break;
    case 2:
        f_PlaySoundEffect(0x11, 0, 0);
        g_CurrentCooperativeWorker[0x6B] = 0xB;
        S16_AT(g_CurrentCooperativeWorker, 0x50) = 0;
        break;
    case 3:
        f_PlaySoundEffect(0x11, 0, 0);
        g_CurrentCooperativeWorker[0x6B] = 2;
        S16_AT(g_CurrentCooperativeWorker, 0x50) = 0;
        break;
    }
}

s32 f_MergeMaxDataFlags(void *arg0) {
    if (U8_AT(arg0, 0x452) == 0xFF) {
        g_GameState.pad1[0x3B] = 1;
        g_GameState.pad1[0x1DE] |= 1;
    }
    if (U8_AT(arg0, 0x4FA) == 0xFF) {
        g_GameState.pad1[0x3C] = 1;
        g_GameState.pad1[0x1DE] |= 2;
    }
    if (U8_AT(arg0, 0x449) == 0xFF) {
        g_GameState.pad1[0x3D] = 1;
        g_GameState.pad1[0x1DE] |= 4;
    }
    if (U8_AT(arg0, 0x44E) == 0xFF) {
        g_GameState.pad1[0x3E] = 1;
        g_GameState.pad1[0x1DE] |= 8;
    }
    return 1;
}

void f_CountMaxDataFlags(u8 *p, u8 *a, u8 *b)
{
    u8 n, m;
    s32 i;

    m = n = 0;
    for (i = 0; i < 0x100; i++) {
        u8 v = (p + i)[0x444];
        if (v != 0) {
            n++;
            if (v == 0xFF) {
                m++;
            }
        }
    }
    *a = n;
    *b = m;
}

extern u8 D_800BFA35;
void f_UpdateMinittaTunnelState1_0(u8 *a)
{
    s16 v[6];
    s32 i;
    s32 y;
    s32 r;
    s32 zo;
    s32 xo;

    switch (a[6]) {
    case 0:
        if (D_800BFA35 != 0) {
            a[6] = 1;
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x3A);
            S16_AT(a, 0x64) = 0;
            S16_AT(a, 0x60) = U16_AT(a, 0x32);
            S16_AT(a, 0x62) = U16_AT(a, 0x2E);
            a[6]++;
        }
        break;
    case 2:
        if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0xC, -0x1E, 0);
            for (i = 0, y = -0x1AF0, zo = -0xC8, xo = -0x140; i < 10; i++, xo += 0x40) {
                switch ((S16_AT(a, 0x64) + i) & 3) {
                case 0:
                    v[1] = U16_AT(a, 0x2E) + xo;
                    v[3] = y;
                    v[5] = U16_AT(a, 0x36) - 0xC8;
                    f_SpawnTransientEffectAtFixedPosition(0, v, -0x14);
                    break;
                case 1:
                    v[1] = U16_AT(a, 0x2E) + xo;
                    v[3] = y;
                    v[5] = U16_AT(a, 0x36) + 0xC8;
                    f_SpawnTransientEffectAtFixedPosition(0, v, -0x14);
                    break;
                case 2:
                    if (i < 5) {
                        v[1] = U16_AT(a, 0x2E) - 0x140;
                        v[3] = y;
                        v[5] = U16_AT(a, 0x36) + zo;
                        f_SpawnTransientEffectAtFixedPosition(0, v, -0x14);
                    }
                    break;
                case 3:
                    if (i < 5) {
                        v[1] = U16_AT(a, 0x2E) + 0x140;
                        v[3] = y;
                        v[5] = U16_AT(a, 0x36) + zo;
                        f_SpawnTransientEffectAtFixedPosition(0, v, -0x14);
                    }
                    break;
                }
                zo += 0x40;
            }
            S16_AT(a, 0x64)++;
        }
        S16_AT(a, 0x60) -= 2;
        if (S16_AT(a, 0x60) < -0x1B00) {
            S16_AT(a, 0x60) = -0x1B00;
            a[6]++;
        }
        S16_AT(a, 0x32) = S16_AT(a, 0x60) - (4 - (rand() & 7));
        S16_AT(a, 0x2E) = S16_AT(a, 0x62) - (4 - (rand() & 7));
        f_StartControllerVibration(0, 0, 0x81, 2);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 3:
        ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0x1E;
        D_800BFA35 = 2;
        a[0] = 1;
        a[6] = 0;
        S16_AT(a, 0x32) = U16_AT(a, 0x60);
        S16_AT(a, 0x2E) = U16_AT(a, 0x62);
        a[5]++;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    }
}

extern u8 D_800BF841;
extern u16 D_801FE0E0;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
extern u8 g_DiscReadPending_u8;
/* The gate that changes Tomba's size: he comes out of it small on one side and of normal size on the other. */
void f_UpdateMinittaTunnelActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    s32 i;

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x80) = 0x140;
        S16_AT(a, 0x82) = 0x280;
        S16_AT(a, 0x84) = 0x1A0;
        S16_AT(a, 0x86) = 0x1A0;
        a[4] = 1;
        /* not open yet */
        if (D_800BFA35 == 0) {
            S16_AT(a, 0x32) = -0x1960;
            a[0] = 2;
            f_InitializeSinglePartActorModel(a, 0xC, 0x39);
        } else {
            a[0] = 1;
            S16_AT(a, 0x32) = -0x1B00;
            f_InitializeSinglePartActorModel(a, 0xC, 0x3A);
            a[5] = 1;
        }
        a[0xD] |= 4;
        ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0x3C;
        a[0x29] = 0;
        a[0x46] = 0;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        if (g_TombaZone_s8Array == 6) {
            f_MarkAndQueueActorForRenderByClass(a);
        } else {
            f_TestAndQueueActorForRender(a);
        }
        /* 0 opening (f_UpdateMinittaTunnelState1_0), 1 waiting, 2 and 3 going through, 4 and 5 at the other side, 6 making
         * him small */
        switch (a[5]) {
        case 0:
            f_UpdateMinittaTunnelState1_0(a);
            break;
        case 1:
            /* Tomba touches it: bit 0 = to the left */
            if (a[0x29] != 0) {
                a[5]++;
                ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0xF6;
                D_800BFA35 = 3;
                S16_AT(a, 0x40) = 0;
                if (a[0x29] & 1) {
                    tomba->facing = 1;
                } else {
                    tomba->facing = 0;
                }
                f_UpdateTombaModelOrientationFromFacing(tomba);
            }
            break;
        case 2:
            /* to the left: in the middle he gets his normal size */
            if (a[0x29] & 1) {
                if (S16_AT(a, 0x40) < 7) {
                    S16_AT(a, 0x40)++;
                    if (S16_AT(a, 0x40) >= 7) {
                        f_PlaySoundEffect(0x89, 0, 0);
                    }
                }
                tomba->x -= 0xC;
                if (tomba->x < S16_AT(a, 0x2E)) {
                    a[5]++;
                    f_ApplyTombaStatusCommand(tomba, 7);
                }
            } else {
                /* to the right: in the middle he becomes small */
                if (S16_AT(a, 0x40) < 7) {
                    S16_AT(a, 0x40)++;
                    if (S16_AT(a, 0x40) >= 7) {
                        f_PlaySoundEffect(0x8A, 0, 0);
                    }
                }
                tomba->x += 0xC;
                /* already small: just go on */
                if (S16_AT(a, 0x2E) < tomba->x) {
                    if (tomba->statusFlags & 4) {
                        a[5]++;
                    } else {
                        a[5] = 6;
                        a[6] = 0;
                        f_ApplyTombaStatusCommand(tomba, 6);
                    }
                }
            }
            break;
        case 3: /* out at the other side */
            if (a[0x29] & 1) {
                tomba->x -= 0xC;
                if (tomba->x < S16_AT(a, 0x2E) - S16_AT(a, 0x80) - tomba->radius - 0x32) {
                    a[5]++;
                }
            } else {
                tomba->x += 0xC;
                if (S16_AT(a, 0x2E) + S16_AT(a, 0x80) + tomba->radius + 0x32 < tomba->x) {
                    a[5]++;
                }
            }
            break;
        case 4:
            S16_AT(a, 0x40) = 0x14;
            f_SetTombaAnimationIfChanged(tomba, 2, 6);
            a[5]++;
            break;
        case 5:
            /* give the control back */
            if (--S16_AT(a, 0x40) == 0) {
                if (a[0x46] != 0) {
                    g_ScriptedInteractionMode = 0;
                }
                D_800BFA35 = 2;
                a[5] = 1;
                a[0x46] = 0;
                a[0x29] = 0;
                ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0x1E;
            }
            break;
        case 6: /* small, he can only wear some clothes: the others come off */
            if (S16_AT(a, 0x40) < 7) {
                S16_AT(a, 0x40)++;
                if (S16_AT(a, 0x40) >= 7) {
                    f_PlaySoundEffect(0x8A, 0, 0);
                }
            }
            switch (a[6]) {
            case 0:
                /* take off what he wears, unless it is one of these */
                if (tomba->back != 0) {
                    f_ClearBackItem();
                }
                g = (u8 *)&g_GameState;
                g[0x5E5] = 0;
                if (!(tomba->appearanceFlags & 0x2210)) {
                    D_800BF841 = 1;
                    f_StopVoicePlayback();
                    tomba->active = 0;
                    tomba->clothes = 0;
                    g[0x1F] = 0;
                    f_ApplyTombaClothesAppearanceAndPhysics(tomba);
                    a[6]++;
                } else {
                    a[5] = 3;
                }
                break;
            case 2:
                if (D_801FE0E0 != 0) {
                    f_StopVoicePlayback();
                    break;
                }
            case 1:
                a[6]++;
                break;
            case 3: /* load the graphics of the new look */
                i = tomba->appearanceFlags & 0xF;
                if (f_StartCooperativeDiscRead(D_800ED014, g_CurrentAreaResourceOffsets[i * 2] >> 11, g_CurrentAreaResourceOffsets[i * 2 + 1] - g_CurrentAreaResourceOffsets[i * 2])) {
                    a[6]++;
                }
                break;
            case 4:
                /* loaded: rebuild his model */
                if (g_DiscReadPending_u8 != 0) {
                    if (g_ScriptedInteractionMode != 1) {
                        f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
                    }
                    f_RebuildTombaAppearanceModelParts(tomba);
                    tomba->active = 1;
                    D_800BF841 = 0;
                    a[5] = 3;
                    a[6] = 0;
                }
                break;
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

extern u8 g_ItemUseState;
extern u8 g_HolyPedestalCompleteEventScript[];
/* Runs the post-use Ice Statue placement sequence for the Holy Pedestal. It waits for item-use presentation
 * to end, selects Tomba command 4/0x21/0, rotates Tomba toward -0x400, waits 16 frames, sets
 * IceStatuePlacedDown bit 0, runs the Holy Pedestal completion script, ends scripted audio, and returns true
 * when the script finishes. */
s32 f_RunHolyPedestalIceStatuePlacementSequence(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (g_ItemUseState != 0) {
            return 0;
        }
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        a[6]++;
        break;
    case 1:
        if (f_StepActorYawTowardAngle(tomba, -0x400, 0x100) != 0) {
            S16_AT(a, 0x40) = 0x10;
            a[6]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) != -1) {
            return 0;
        }
        a[6]++;
        g = (u8 *)&g_GameState;
        g[0x1C0] |= 1;
        f_InitializeActorScript(a, 0, g_HolyPedestalCompleteEventScript);
        a[0x70] = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

extern u8 g_EventHolyPedestal;
extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 g_HolyPedestalStartEventScript[];
u8 *f_AllocateActor();
void f_UpdateHolyPedestalActivationEffectActor();
static inline s32 wt_step0(Actor *actor)
{
    Tomba *tomba;

    switch (actor->step) {
    case 0:
        if (actor->onGround != 0) {
            tomba = g_Tomba;
            actor->step = 1;
            f_ResetTombaControlState(tomba);
            tomba->x = actor->x;
            tomba->z = actor->z;
            g_Area0SpawnedIndexedPickupMask = 1;
            f_BeginScriptedInteractionAudio(1, 2);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, 0, g_HolyPedestalStartEventScript);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 wt_lower(Actor *actor)
{
    if (actor->timer2 != 0) {
        actor->timer2 -= 1;
    } else {
        actor->y -= 8;
        if (actor->y < -0xF5F) {
            actor->y = -0xF60;
            return 1;
        }
    }
    return 0;
}
/* Lifecycle controller for the Water Temple Holy Pedestal. It initializes model 0x3B and its activation
 * effect, derives its initial phase from event 0x74, starts event 0x74 through the ordinary interaction
 * script, raises and lowers the platform while contacted, accepts only used item 0x88 (Ice Statue), spawns
 * quest-prop mode 0x11, then runs the statue-placement/completion sequence. Event-complete state keeps the
 * raised pedestal and placed statue visible. */
void f_UpdateHolyPedestalActor(Actor *actor)
{
    Actor *p;
    u8 *st;
    u8 *st2;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3B) != 0) {
            break;
        }
        actor->radius = 0x5D;
        actor->width = 0xBA;
        actor->flags = 1;
        actor->heightOffset = 0;
        actor->height = 0x40;
        actor->onGround = 0;
        /* the effect that shows it is in use is another actor */
        actor->timer2 = 0;
        actor->state++;
        p = f_AllocateActor(0, 1, 2, 0xCE);
        if (p != NULL) {
            p->callback = f_UpdateHolyPedestalActivationEffectActor;
            p->x = 0x445C;
            p->y = -0x1529;
            p->z = 0x1040;
        }
        /* the event is done: raised, with the statue on it */
        if (g_EventHolyPedestal == 0xFF) {
            actor->subState = 3;
            actor->y = -0xEC0;
            g_Area0SpawnedIndexedPickupMask = 1;
            p = f_AllocateActor(0, 1, 3, 0x10);
            if (p != NULL) {
                p->callback = f_UpdateWaterTempleQuestPropActor;
                p->subtype = 0x11;
            }
        } else if (g_EventHolyPedestal != 0) {
            /* started: down, waiting */
            actor->y = -0xF60;
            actor->subState = 1;
        } else {
            actor->y = -0xF60;
            actor->subState = 0;
        }
        break;
    case 1:
        st = g_SceneState;
        /* while another item is used it does nothing */
        if (st[2] != 0 && st[3] != 0x88) {
            f_TestAndQueueActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        }
        switch (actor->subState) {
        case 0:
            /* the first talk */
            if (wt_step0(actor)) {
                actor->subState++;
            }
            break;
        case 1: /* Tomba stands on it: it goes up, and waits there for the Ice Statue */
            actor->behaviour = 0;
            if (actor->onGround != 0) {
                actor->timer2 = 0x1E;
                if (actor->y == -0xEC0) {
                    actor->behaviour = 1;
                } else {
                    actor->y += 8;
                    if (actor->y >= -0xEC0) {
                        actor->y = -0xEC0;
                        actor->behaviour = 1;
                        f_PlaySoundEffect(0x1A, -8, 0);
                    }
                }
                st2 = g_SceneState;
                *(s32 *)(st2 + 0x48) = 1;
                /* the statue is used: put it there */
                if (st2[2] != 0 && st2[3] == 0x88) {
                    f_BeginScriptedInteractionAudio(1, 2);
                    actor->subState++;
                    p = f_AllocateActor(0, 1, 3, 0x10);
                    if (p != NULL) {
                        p->callback = f_UpdateWaterTempleQuestPropActor;
                        p->subtype = 0x11;
                    }
                }
            } else if (wt_lower(actor)) {
                /* he has left: down again */
                g_Area0SpawnedIndexedPickupMask = 0;
            }
            break;
        case 2: /* the scene of the statue */
            if (f_RunHolyPedestalIceStatuePlacementSequence(actor)) {
                actor->subState++;
            }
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

void f_UpdateHolyPedestalActivationEffectActor();
/* Allocates the Holy Pedestal activation-effect actor at fixed coordinates (0x445C, 0xEAD7, 0x1040). The live
 * pedestal lifecycle currently contains an inlined copy of this wrapper and no incoming reference to this
 * standalone copy is known. */
void f_SpawnHolyPedestalActivationEffectActor(void)
{
    Actor *r = f_AllocateActor(0, 1, 2, 0xCE);

    if (r) {
        r->callback = f_UpdateHolyPedestalActivationEffectActor;
        r->x = 0x445C;
        r->y = -0x1529;
        r->z = 0x1040;
    }
}

void f_UpdateWaterTempleQuestPropActor();
extern s16 D_801459AC[];
extern u8 *g_SpawnedPickup;
/* Allocates Water Temple quest-prop mode 0x11, the Ice Statue presentation used by the Holy Pedestal. The
 * live pedestal lifecycle currently contains inlined copies of this wrapper and no incoming reference to this
 * standalone copy is known. */
void f_SpawnHolyPedestalIceStatueActor(void)
{
    Actor *r = f_AllocateActor(0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWaterTempleQuestPropActor;
        r->subtype = 0x11;
    }
}

/* Script callback that refreshes the pedestal's 30-frame hold timer and raises its Y coordinate by 8 toward
 * 0xF140. On arrival it sets the phase flag, plays sound 0x1A, and returns true; otherwise it returns false. */
s32 f_RaiseHolyPedestalPlatform(u8 *p)
{
    *(s16 *)(p + 0x42) = 0x1E;
    if (*(s16 *)(p + 0x32) == -0xEC0) {
        p[0x5E] = 1;
    } else {
        *(s16 *)(p + 0x32) += 8;
        if (*(s16 *)(p + 0x32) < -0xEC0) {
            return 0;
        }
        *(s16 *)(p + 0x32) = -0xEC0;
        p[0x5E] = 1;
        f_PlaySoundEffect(0x1A, -8, 0);
    }
    return 1;
}

/* Runs the initial Holy Pedestal interaction: on contact it locks Tomba to the pedestal coordinates, enables
 * the activation state, begins scripted audio, executes the event-0x74 start script, then restores audio
 * state and returns true. The live lifecycle currently contains an inlined copy and no incoming reference to
 * this standalone copy is known. */
s32 f_RunHolyPedestalInitialInteraction(Actor *actor)
{
    s32 s = actor->step;
    Tomba *tomba;

    switch (s) {
    case 0:
        if (actor->onGround == 0) {
            break;
        }
        actor->step = 1;
        tomba = g_Tomba;
        f_ResetTombaControlState(tomba);
        tomba->x = actor->x;
        tomba->z = actor->z;
        g_Area0SpawnedIndexedPickupMask = 1;
        f_BeginScriptedInteractionAudio(1, 2);
        return 0;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, 0, g_HolyPedestalStartEventScript);
        actor->scriptStatus = s;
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

extern u8 D_800BFAE9;
extern void f_BeginScriptedInteractionAudio(s32, s32);
extern void f_SetTombaAnimationIfChanged(Actor *, s32, s32);
extern void f_StartEvent(s32);
void f_SpawnWaterTempleQuestPropActorType12(s16 a0);
extern void f_RemoveItemWithMessage(s32, s32);
extern void f_QueueResourceMessage(s32, s32);
extern void f_SetActorPartModel(void *, s32, s32);
extern void f_EndScriptedInteractionAudio();
/* Script callback for inserting a Pig Nose Panel: starts Adventurer's Clue, consumes item 0x35, sets the
 * indexed tower-hole bit, changes the panel model, and opens the tower after all five bits are set.\n\nEvent
 * ownership atlas: starts 0x3B Golden Tower. */
s32 f_InsertPigNosePanelIntoTempleTower(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[6]) {
    case 99:
        a[6] = 0;
        a[0] = 1;
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        if (D_800BFAE9 != 0) {
            S16_AT(a, 0x40) = 0x2D;
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 2);
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            tomba->unk61 = 0;
            f_SetTombaAnimationIfChanged(tomba, 0x72, 0);
            f_StartEvent(0x3B);
            f_SpawnWaterTempleQuestPropActorType12(a[3]);
            f_RemoveItemWithMessage(0x35, 1);
            return 0;
        }
        S16_AT(a, 0x40) = 0x1E;
        f_QueueResourceMessage(0x72, 0x41);
        a[6] = 4;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
            f_SetTombaAnimationIfChanged(tomba, 0x73, 0);
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
            if (a[3] == 2) {
                f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 0x40);
            } else {
                f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 0x3F);
            }
            g_GameState.pad1[0x1C1] |= 1 << a[3];
            f_PlaySoundEffect(0x1A, 0xA, 0, &g_GameState);
        }
        break;
    case 3:
        {
            u32 v = g_GameState.pad1[0x1C1];
            if ((v & 0x1F) == 0x1F) {
                g_GameState.pad1[0x1C1] = v | 0x80;
                a[6] = 0;
                return 1;
            }
            a[6] = 0;
            a[0] = 2;
            f_EndScriptedInteractionAudio(v, &g_GameState);
        }
        return 1;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            if (a[3] != 2) {
                a[0] = 2;
                a[6] = 99;
            } else {
                a[6]++;
            }
        }
        break;
    case 5:
        if (a[0x2B] == 0) {
            a[0] = 2;
            a[6] = 99;
        }
        break;
    }
    return 0;
}

extern u16 g_StoredAppearanceAndPhysics;
void f_UpdateTempleTowerActor(Actor *actor)
{
    u8 *p;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        if (actor->subtype == 2) {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x40) != 0) {
                break;
            }
            S16_AT(actor, 0x54) = 0;
            S16_AT(actor, 0x56) = 0;
            S16_AT(actor, 0x58) = 0;
            if (!((D_800BFA32 >> actor->subtype) & 1)) {
                *(s32 *)(actor->parts[0] + 0x40) = 0;
                actor->radius = 0x50;
                actor->width = 0xA0;
                actor->flags = 1;
                actor->heightOffset = 0x68;
                actor->height = 0x68;
            }
            actor->renderMode |= 4;
            (actor->parts[0])[0x3F] = 0x10;
        } else if (!((D_800BFA32 >> actor->subtype) & 1)) {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3E) != 0) {
                break;
            }
            actor->radius = 0xC8;
            actor->width = 0x190;
            actor->flags = 1;
            actor->heightOffset = 0x100;
            actor->height = 0x100;
            actor->subState = 0;
        } else {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3F) != 0) {
                break;
            }
            actor->subState = 1;
        }
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        if (actor->subtype == 2) {
            p = actor->linked;
            actor->x = *(s16 *)(p + 0x2C);
            actor->y = *(s16 *)(p + 0x30) - 0x6B;
            actor->z = *(s16 *)(p + 0x34);
            if (actor->onGround != 0) {
                tomba = g_Tomba;
                if (tomba->onGround != 0 && !(tomba->statusFlags & 4) && !(g_StoredAppearanceAndPhysics & 0x200) && f_TryPrepareTombaForInteraction() != 0) {
                    actor->hitAngle = 3;
                    tomba->facing = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(POS(tomba), actor->x, actor->z), tomba->planeYaw, 0);
                    f_ApplyTombaFacingYaw(tomba);
                }
            }
        }
        if (actor->subState == 0 && f_InsertPigNosePanelIntoTempleTower(actor) != 0) {
            actor->subState++;
        }
        if (g_TombaZone_s8Array == 6 || g_TombaZone_s8Array == 0xF) {
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
        } else {
            f_TestAndQueueActorForRender(actor);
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

extern u8 D_800BFA3F;
/* f_UpdateWaterTankRoomPropState1, inlined */
static inline void f_UpdateWaterTankRoomPropState1_inl(Actor *actor) {
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
    if (D_800BFA3F & 0x20) {
        f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0x800, 8);
        actor->state = 3;
    }
}
/* Small Water Temple room-prop lifecycle whose visibility and model state are tied to
 * MermaidWaterTankRoomStuff. */
void f_UpdateWaterTankRoomPropActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->radius = 0xA0;
        actor->width = 0x140;
        actor->heightOffset = 0x20;
        actor->flags = 1;
        actor->height = 0x40;
        f_InitializeSinglePartActorModel(actor, 0xC, 0x24);
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x11E;
        actor->state++;
        break;
    case 1:
        f_UpdateWaterTankRoomPropState1_inl(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateWaterTankRoomPropState1(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_QueueClass4ActorForRender();
    if (D_800BFA3F & 0x20) {
        f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), arg0 + 0x2C, 0x800, 8);
        S8_AT(arg0, 4) = 3;
    }
}

extern u8 D_800BFA42;
void f_UpdateGeyserTopPlatform(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        if (a[3] < 3) {
            f_InitializeSinglePartActorModel(a, 0xC, 0x12);
        } else {
            f_InitializeSinglePartActorModel(a, 0xC, 0x5D);
        }
        *(s16 *)(a + 0x80) = 0x53;
        *(s16 *)(a + 0x82) = 0xA6;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x84) = 0;
        *(s16 *)(a + 0x86) = 0x3F;
        a[4]++;
        break;
    case 1:
        if (a[3] < 3) {
            *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
            *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32) - *(s16 *)(p + 0x84);
            *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
            if ((a[3] + 1) * 2 == D_800BFA42) {
                a[4] = 2;
                *(s16 *)(a + 0x4A) = 0;
            }
        } else {
            *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
            *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32) - *(s16 *)(p + 0x84);
            *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
        }
        *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) = rsin(((a[3] << 3) + g_FrameCounter_u16) << 7) >> 7;
        if (p[1] != 0) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        switch (a[5]) {
        case 0:
            *(s16 *)(a + 0x4A) += 0x300;
            if (*(s16 *)(a + 0x4A) > 0x3E00) {
                *(s16 *)(a + 0x4A) = 0x3E00;
            }
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            if (*(s16 *)(a + 0x32) >= -0x137D) {
                *(s16 *)(a + 0x4A) = 0;
                a[5]++;
                *(s16 *)(a + 0x40) = 0x14;
                g_GroundHeight_s16 = -0x137E;
                f_SpawnWaterTempleWaterEntryEffectsAtActor(a);
            }
            break;
        case 1:
            *(s16 *)(a + 0x4A) += 0x200;
            if (*(s16 *)(a + 0x4A) > 0x3E00) {
                *(s16 *)(a + 0x4A) = 0x3E00;
            }
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            if (--*(s16 *)(a + 0x40) == 0) {
                a[4] = 3;
            }
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateGeyserTopPlatform();
void f_SpawnGeyserTopPlatform(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 4, 0x53);

    if (r) {
        r->callback = f_UpdateGeyserTopPlatform;
        r->subtype = a0->subtype;
    }
}

u8 *f_SpawnRoundCogGateLinkedProp(Actor *a0);
/* Runs mechanism mode 0 for the Round Cog water gate. Starting at RoundCogCutscene state 4, it raises the
 * gate, spawns and links a quest-prop mode 0x14 companion, lowers that prop with accelerating sound cadence,
 * advances states 5 and 10, and installs the final gate model/state. */
void f_RunRoundCogWaterGateSequence(u8 *a) {
    u8 *p;
    u8 *q;

    f_TestAndQueueActorForRenderMode1(a);
    if (f_TestAndQueueActorForRender(a) == 0) {
        if (a[0x2A] == 9 || (u32)(g_TombaX_u16 - 0x2328) < 0xBB9) f_MarkAndQueueActorForRenderByClass(a);
    }
    switch (a[5]) {
    case 0:
        if (D_800BFA3A == 4) {
            a[5] = 1;
            q = f_SpawnTransientEffectAtShortPosition(0x912, 0, -0x1E);
            if (q != 0) S32_AT(q, 0x10) = (s32)a;
        }
        break;
    case 1:
        S32_AT(a, 0x30) += 0x48000;
        if (S16_AT(a, 0x32) >= -0xDC0) {
            p = f_SpawnRoundCogGateLinkedProp(a);
            if (p != 0) {
                S16_AT(a, 0x60) = 7;
                S32_AT(a, 0x10) = (s32)p;
                a[5]++;
            } else {
                S16_AT(a, 0x32) = -0xDC0;
            }
        }
        goto tick;
    case 2:
        p = (u8 *)S32_AT(a, 0x10);
        S32_AT(p, 0x30) += 0xFFFA0000;
        if (S16_AT(p, 0x32) < 0xA1) {
            D_800BFA3A = 5;
            a[5]++;
        }
        { s32 w = S32_AT(a, 0x30) + 0x48000; s32 t = g_FrameCounter_u16 & 7; S32_AT(a, 0x30) = w;
        if (!t) f_PlaySoundEffect(3, -0x1E, -0x28); }
        if (g_FrameCounter_u16 % S16_AT(a, 0x60) == 0) {
            if (++S16_AT(a, 0x60) >= 10) S16_AT(a, 0x60) = 7;
            f_PlaySoundEffect(0x88, 7, 0);
        }
        break;
    case 3:
        p = (u8 *)S32_AT(a, 0x10);
        S32_AT(p, 0x30) += 0xFFFA0000;
        if (S16_AT(p, 0x32) < 0) {
            S16_AT(p, 0x32) = 0;
        } else if (g_FrameCounter_u16 % S16_AT(a, 0x60) == 0) {
            if (++S16_AT(a, 0x60) >= 10) S16_AT(a, 0x60) = 7;
            f_PlaySoundEffect(0x88, 7, 0);
        }
        S32_AT(a, 0x30) += 0x48000;
        if (S16_AT(a, 0x32) >= -0xCC0) {
            a[0] = 2;
            D_800BFA3A = 10;
            f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x59);
            S16_AT(a, 0x32) = -0xCC0;
            a[0xD] |= 4;
            ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0xF6;
            a[5] = 10;
            break;
        }
    tick:
        if (!(g_FrameCounter_u16 & 7)) f_PlaySoundEffect(3, -0x1E, -0x28);
        break;
    }
}

extern u8 g_EventCaptureEvilWaterPig;
extern u8 D_801455C0[];
/* Runs Water Temple mechanism mode 7 after the Water Pig Bag pickup sets progress bit 1. It hides the
 * mechanism, holds Tomba at the bag interaction coordinates, waits for the player action or timeout, then
 * runs a scripted vibration and randomized camera-shake sequence. Completed Capture Evil Water Pig state
 * suppresses it. */
void f_RunWaterPigBagMechanismSequence(u8 *a)
{
    u8 *c = g_CameraState_u8Array;
    Tomba *tomba; s32 r; s32 t;

    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        if (g_EventCaptureEvilWaterPig != 0) {
            a[0] = 2;
            S16_AT(a, 0xBA) = 0;
            a[5] = 0xA;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        if (D_800BFA44 & 2) {
            a[0] = 2;
            S16_AT(a, 0x40) = 0xC8;
            a[5]++;
        }
        break;
    case 2:
        tomba = g_Tomba;
        tomba->x = 0x3F01;
        tomba->z = 0x1E3F;
        if (tomba->state == 4 || --S16_AT(a, 0x40) < 0) {
            f_InitializeActorScript(a, 0, D_801455C0);
            a[0x70] = 2;
            a[0x47] = 0;
            a[5]++;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[5] = 0xA;
        }
        if (a[0x47] != 0) {
            if ((u16)((u32)*(u16 *)g_FrameCounter % 45) == 0) {
                f_PlaySoundEffect(0x33, -0x28, 0);
            }
            f_StartControllerVibration(0, 0, 0xC1, 2);
            U16_AT(c, 0x3A) = U16_AT(a, 0x4E);
            U16_AT(c, 0x3E) = U16_AT(a, 0x50);
            U16_AT(c, 0x42) = U16_AT(a, 0x52);
            if (a[0x47] != 0x5A) {
                r = rand(); U16_AT(c, 0x3A) += 7; U16_AT(c, 0x3A) -= r & 0xF;
                r = rand(); U16_AT(c, 0x3E) += 7; U16_AT(c, 0x3E) -= r & 0xF;
                r = rand(); U16_AT(c, 0x42) += 7; U16_AT(c, 0x42) -= r & 0xF;
            } else {
                a[0x47] = 0;
            }
        }
        break;
    }
}

extern u8 D_800BFA43;
extern s32 D_800E7F5C;
extern s16 g_ScratchVectorA_s16Array[];
/* Mode-selected Water Temple mechanism lifecycle used by multiple reflector/gate placements and controlled by
 * Open the Water Gate, Great Temple cutscenes, and interior state. */
void f_UpdateWaterTempleMechanismActor(Actor *actor) {
    s32 s;

    switch (actor->state) {
    case 0:
        actor->flags = 1;
        actor->rotZ = 0;
        actor->rotX = 0;
        /* kind 0 = the water gate, 1 and 6 = its wheels, 2 to 5 = the wheels inside, 7 = the Water Pig bag's */
        switch (actor->subtype) {
        case 0:
            actor->radius = 0x1C0;
            actor->width = 0x380;
            actor->heightOffset = 0x40;
            actor->height = 0x240;
            /* already open */
            if (g_EventOpenTheWaterGate == 0xFF) {
                f_InitializeSinglePartActorModel(actor, 0xC, 0x59);
                actor->flags = 2;
                actor->y = -0xCC0;
                actor->subState = 0xA;
                actor->renderMode |= 4;
                actor->parts[0][0x3F] = 0xEC;
            } else {
                f_InitializeSinglePartActorModel(actor, 0xC, 0x1E);
            }
            break;
        case 1:
        case 6:
        case 7:
            actor->radius = 0x40;
            actor->rotY = 0;
            actor->width = 0x80;
            actor->heightOffset = 0x80;
            actor->height = 0x80;
            f_InitializeSinglePartActorModel(actor, 0xC, 0x26);
            break;
        case 4:
        case 5:
            actor->flags = 2;
        case 2:
        case 3:
            actor->radius = 0x20;
            actor->width = 0x40;
            actor->rotY = 0;
            actor->heightOffset = 0x80;
            actor->height = 0x80;
            f_InitializeSinglePartActorModel(actor, 0xC, 0x4B);
            break;
        }
        actor->state++;
        break;
    case 1:
        /* what each kind does */
        switch (actor->subtype) {
        case 0:
            f_RunRoundCogWaterGateSequence(actor);
            break;
        case 1:
        case 6:
            f_TestAndQueueActorForRender(actor);
            /* a wheel: it turns only while the gate moves (D_800BFA43 == 3) */
            switch (actor->subState) {
            case 0:
                if (D_800BFA43 < 7) {
                    actor->subState = 1;
                } else {
                    actor->subState = 0xA;
                }
                break;
            case 1:
                if (D_800BFA43 == 3) {
                    actor->subState = 2;
                }
                break;
            case 2:
                if (D_800BFA43 != 3) {
                    actor->subState = 0xA;
                } else {
                    /* the two of them turn opposite ways */
                    if (actor->subtype == 1) {
                        actor->rotY = actor->rotY - 0x10;
                    } else {
                        actor->rotY = actor->rotY + 0x10;
                    }
                    actor->rotY = actor->rotY & 0xFFF;
                }
                break;
            }
            break;
        case 7:
            f_RunWaterPigBagMechanismSequence(actor);
            break;
        case 2:
        case 3:
            /* only inside the interior */
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                break;
            }
            f_TestAndQueueActorForRender(actor);
            switch (actor->subState) {
            case 0:
                if (D_800BFA43 < 7) {
                    actor->subState = 1;
                } else {
                    actor->subState = 0xA;
                }
                break;
            case 1:
                if (D_800BFA43 == 3) {
                    actor->subState = 2;
                }
                break;
            case 2:
                if (D_800BFA43 != 3) {
                    actor->subState = 0xA;
                } else {
                    if (actor->subtype == 2) {
                        actor->rotY = actor->rotY - 0x10;
                    } else {
                        actor->rotY = actor->rotY + 0x10;
                    }
                    actor->rotY = actor->rotY & 0xFFF;
                }
                break;
            }
            break;
        case 4: /* the wheel in Tomba's hands, then in its place */
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            switch (actor->subState) {
            case 0:
                {
                    Tomba *tomba = g_Tomba;
                    f_PositionActorFromModelParts(actor, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
                }
                break;
            case 1:
                {
                    s16 *v = g_ScratchVectorA_s16Array;
                    v[0] = 0;
                    v[1] = 0;
                    v[2] = 0;
                    f_PositionActorFromModelParts(actor, 1, D_800E7F5C, 0, v);
                }
                break;
            case 2:
                break;
            }
            break;
        case 5: /* dropped: it falls and stays as an ordinary wheel */
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            s = actor->subState;
            switch (s) {
            case 0:
                actor->x = 0x3A4C;
                actor->y = -0x22F1;
                actor->z = 0x23FA;
                actor->velY = -0x2800;
                actor->subState++;
                break;
            case 1:
                actor->velY += 0x380;
                if (actor->velY > 0x2800) {
                    actor->velY = 0x2800;
                }
                POS_Y(actor) += actor->velY << 8;
                /* on the ground */
                if (actor->velY >= 0 && actor->y >= -0x22F1) {
                    f_PlaySoundEffect(0x38, 0x16, 0);
                    f_PlaySoundEffect(0x2A, 0x14, 0);
                    actor->y = -0x22F1;
                    actor->flags = s;
                    actor->subtype = 3;
                }
                break;
            }
            break;
        }
        if (actor->active != 0) {
            if (actor->subtype != 7) {
                f_UpdateActorUnscaledModelTransforms(actor);
            } else {
                f_UpdateActorScaledModelTransforms(actor);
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

void f_UpdateCogRotationByStep(Actor *actor) {
    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0:
        if (D_800BFA43 < 7) {
            actor->subState = 1;
        } else {
            actor->subState = 0xA;
        }
        break;
    case 1:
        if (D_800BFA43 == 3) {
            actor->subState = 2;
        }
        break;
    case 2:
        if (D_800BFA43 != 3) {
            actor->subState = 0xA;
            break;
        }
        if (actor->subtype == 1) {
            actor->rotY = actor->rotY - 0x10;
        } else {
            actor->rotY = actor->rotY + 0x10;
        }
        actor->rotY = actor->rotY & 0xFFF;
        break;
    }
}

s32 f_RestoreNpcFieldScriptStep(void *arg0) {
    U8_AT(arg0, 0x47) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

s32 f_DeflatePigBagScriptStep(void *arg0) {
    u16 temp_v0;

    temp_v0 = U16_AT(arg0, 0xBA) - 0x60;
    U16_AT(arg0, 0xBA) = temp_v0;
    if ((temp_v0 << 0x10) <= 0) {
        U16_AT(arg0, 0xBA) = 0U;
        return 1;
    }
    return 0;
}

void f_UpdateWaterTempleMechanismActor();
u8 *f_SpawnWaterTempleMechanismActor(Actor *a0, u8 a1)
{
    u8 *r = f_AllocateActorRecordByType(1, 4, 0);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x54;
    r[3] = a1;
    *(void **)(r + 0x1C) = f_UpdateWaterTempleMechanismActor;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
}

void f_UpdateInteriorCogRotation(Actor *actor)
{
    if (g_InsideWeaponlessInterior == 0) {
        actor->state = 3;
        return;
    }
    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0:
        if (D_800BFA43 < 7) {
            actor->subState = 1;
        } else {
            actor->subState = 10;
        }
        break;
    case 1:
        if (D_800BFA43 == 3) {
            actor->subState = 2;
        }
        break;
    case 2:
        if (D_800BFA43 != 3) {
            actor->subState = 10;
        } else {
            if (actor->subtype == 2) {
                actor->rotY -= 0x10;
            } else {
                actor->rotY += 0x10;
            }
            actor->rotY &= 0xFFF;
        }
        break;
    }
}

void f_PositionMechanismInHands(Actor *actor)
{
    Tomba *tomba;
    SVec3 *v;
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
    switch (actor->subState) {
    case 0:
        tomba = g_Tomba;
        f_PositionActorFromModelParts(actor, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        break;
    case 1:
        g_ScratchVectorA.x = 0;
        v = &g_ScratchVectorA;
        v->y = 0;
        v->z = 0;
        f_PositionActorFromModelParts(actor, 1, D_800E7F5C, 0, v);
        break;
    case 2:
        break;
    }
}

void f_UpdateMechanismPartDrop(Actor *actor)
{
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
    switch (actor->subState) {
    case 0:
        actor->x = 0x3A4C;
        actor->y = -0x22F1;
        actor->z = 0x23FA;
        actor->velY = -0x2800;
        actor->subState++;
        break;
    case 1:
        actor->velY += 0x380;
        if (actor->velY > 0x2800) {
            actor->velY = 0x2800;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->velY >= 0 && actor->y >= -0x22F1) {
            f_PlaySoundEffect(0x38, 0x16, 0);
            f_PlaySoundEffect(0x2A, 0x14, 0);
            actor->y = -0x22F1;
            actor->flags = 1;
            actor->subtype = 3;
        }
        break;
    }
}

extern u16 D_80145658[];
void f_InitializeWaterPumpActor(Actor *actor)
{
    u8 *g;

    if (g_FreeModelPartCount < 3) {
        actor->state = 3;
        return;
    }
    if (g_EventOpenTheWaterGate != 0xFF) {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x61);
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x72);
    }
    f_AppendWaterTempleActorModelPart(actor, D_80145658, 4, 0xC, 0x62);
    f_AppendWaterTempleActorModelPart(actor, D_80145658 + 4, 4, 0xC, 0x63);
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->rotY = 0x127;
    actor->flags = 1;
    actor->radius = 0xC0;
    actor->width = 0x180;
    actor->height = 0x100;
    g = (u8 *)&g_GameState;
    actor->heightOffset = 0;
    actor->timer = 0;
    g[0x1CF] &= 0x7F;
    if (!(g[0x1CF] & 8)) {
        actor->subState = 0;
    } else {
        actor->subState = 1;
    }
    actor->state++;
}

typedef struct {
    s16 x, y, z;
} Vec3h;
extern u8 D_80145650[];
void f_ShakeWaterPump(u8 *a) {
    s16 *p;
    s16 *t;
    u8 *g;

    if (S16_AT(a, 0x40) == 0) {
        return;
    }
    t = (s16 *)D_80145650;
    p = (s16 *)S32_AT(a, 0xC4);
    p[0] = t[5];
    p[1] = t[6];
    p[2] = t[7];
    if (--S16_AT(a, 0x40) == 0) {
        u8 *g2 = (u8 *)&g_GameState;
        g2[0x1CF] &= 0x7F;
        return;
    }
    p[0] += 7 - (rand() & 0xF);
    p[1] += 7 - (rand() & 0xF);
    p[2] += 7 - (rand() & 0xF);
    g = (u8 *)&g_GameState;
    if (g[0x6F] != 0xFF) {
        if ((g_FrameCounter_u16 & 7) == 0) {
            f_PlaySoundEffect(8, -0xE, 0);
        }
    } else {
        if ((g_FrameCounter_u16 & 7) == 0) {
            f_PlaySoundEffect(0x88, 7, -0x28);
        }
        if (!(g[0x1CF] & 0x80)) {
            g[0x1CF] |= 0x80;
        }
    }
}

/* f_UpdateWaterPumpState1_1, inlined */
static inline s32 f_UpdateWaterPumpState1_1_inl(Actor *actor) {
    u8 *p;
    if (actor->onGround != 0) {
        p = actor->parts[2];
        if (S16_AT(p, 2) < -0x1C0) {
            S16_AT(p, 2) += 8;
            if (S16_AT(p, 2) >= -0x1C0) {
                f_PlaySoundEffect(0x1A, 0xA, 0);
                S16_AT(actor->parts[2], 2) = -0x1C0;
            }
        } else {
            actor->timer = 0xF;
        }
        return 1;
    }
    p = actor->parts[2];
    if (S16_AT(p, 2) >= -0x1FF) {
        S16_AT(p, 2) -= 8;
        if (S16_AT(p, 2) < -0x1FF) {
            f_PlaySoundEffect(0x1A, 0x10, -0x1E);
            S16_AT(actor->parts[2], 2) = -0x200;
        }
    }
    return 0;
}
void f_UpdateWaterPumpState1(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (f_UpdateWaterPumpState1_1_inl(actor) != 0) {
            u8 *g = (u8 *)&g_GameState;
            if (g[0xCE] == 0xFF && g[0x6F] == 0xFF) {
                g[0x1CF] |= 8;
                actor->subState++;
            }
        }
        break;
    case 1:
        f_UpdateWaterPumpState1_1_inl(actor);
        break;
    }
    f_ShakeWaterPump(actor);
}

extern u8 D_1F80027A;
void f_UpdateWaterPumpActor(Actor *actor)
{
    s32 s = actor->state;
    switch (s) {
    case 0:
        f_InitializeWaterPumpActor(actor);
        break;
    case 1:
        actor->active = s;
        f_QueueClass4ActorForRender(actor);
        if (D_1F80027A == 0) {
            f_UpdateWaterPumpState1(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->onGround = 0;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_UpdateWaterPumpState1_1(void *arg0) {
    s16 temp_v0;
    s16 temp_v0_2;
    s32 var_v0;
    void *temp_a0;
    void *temp_a0_2;

    if (U8_AT(arg0, 0x29) != 0) {
        temp_a0 = VOIDP_AT(arg0, 0xC8);
        if (S16_AT(temp_a0, 2) < -0x1C0) {
            temp_v0 = (u16) S16_AT(temp_a0, 2) + 8;
            S16_AT(temp_a0, 2) = temp_v0;
            var_v0 = 1;
            if (temp_v0 >= -0x1C0) {
                f_PlaySoundEffect(0x1A, 0xA, 0);
                S16_AT(VOIDP_AT(arg0, 0xC8), 2) = -0x1C0;
                goto block_5;
            }
            /* Duplicate return node #10. Try simplifying control flow for better match */
            return var_v0;
        }
        S16_AT(arg0, 0x40) = 0xF;
block_5:
        return 1;
    }
    temp_a0_2 = VOIDP_AT(arg0, 0xC8);
    var_v0 = 0;
    if (S16_AT(temp_a0_2, 2) >= -0x1FF) {
        temp_v0_2 = (u16) S16_AT(temp_a0_2, 2) - 8;
        S16_AT(temp_a0_2, 2) = temp_v0_2;
        if (temp_v0_2 < -0x1FF) {
            f_PlaySoundEffect(0x1A, 0x10, -0x1E);
            S16_AT(VOIDP_AT(arg0, 0xC8), 2) = -0x200;
        }
        var_v0 = 0;
    }
    return var_v0;
}

extern u8 D_1F8000DC[];
extern u8 D_80145668[];
extern u16 g_CameraRotX;
static inline void cam_setup(void)
{
    u8 *e = g_CameraState_u8Array;

    e[0x64] = 1;
    *(s16 *)(e + 0x6E) = 0x130;
    *(s16 *)(e + 0x6C) = 0x480;
    e[0x66] = 0;
    *(s32 *)(e + 0x38) = g_TombaX_s8Array << 16;
    *(s32 *)(e + 0x3C) = (g_TombaY - 0x8C) << 16;
    *(s32 *)(e + 0x40) = g_TombaZ_s8Array << 16;
    *(s16 *)(e + 0x70) = g_CameraRotX + *(u16 *)(e + 0x52) + 0x180;
}
void f_UpdateHammerActor(u8 *a)
{
    s32 dx;
    s32 dz;

    switch (a[4]) {
    case 0:
        f_InitializeSinglePartActorModel(a, 0xC, 0x44);
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0x2B] = 0;
        if (!(D_800BFA42 & 0x80)) {
            *(s16 *)(a + 0x80) = 0x40;
            *(s16 *)(a + 0x82) = 0x80;
            *(s16 *)(a + 0x84) = 0x80;
            a[0] = 1;
            *(s16 *)(a + 0x86) = 0x100;
            a[4]++;
        } else {
            *(s16 *)(a + 0x56) = 0xC00;
            a[6] = 10;
            a[4] = 2;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        if (a[0x2B] != 0) {
            a[4] = 2;
            a[5] = 0;
            a[6] = 0;
        }
        if (a[1] != 0) {
            dx = g_TombaX_s8Array - *(s16 *)(a + 0x2E);
            dz = g_TombaZ_s8Array - *(s16 *)(a + 0x36);
            if (SquareRoot0(dx * dx + dz * dz) < 0x44D) {
                a[0] = 1;
                break;
            }
        }
        a[0] = 3;
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        switch (a[6]) {
        case 0:
            D_800BF841 = 1;
            f_BeginScriptedInteractionAudio(1, 1);
            a[0] = 2;
            *(s16 *)(a + 0x56) = 0x1000;
            a[6]++;
            break;
        case 1:
            *(s16 *)(a + 0x56) -= 0xA0;
            if (*(s16 *)(a + 0x56) < 0xC00) {
                f_PlaySoundEffect(0x2F, -0xC, 0);
                *(s16 *)(a + 0x56) = 0xC00;
                f_SetCameraMode(7);
                f_SetCameraFocusPosition(D_1F8000DC);
                f_StartCameraTransformInterpolation(g_CameraState_u8Array, D_80145668, 0x30);
                a[6]++;
            }
            break;
        case 2:
            if (f_UpdateCameraTransformInterpolation(g_CameraState_u8Array) == 1) {
                D_800BFA42 = 2;
                a[6]++;
            }
            break;
        case 3:
            if (D_800BFA42 == 0x82) {
                *(s16 *)(a + 0x40) = 0;
                a[6]++;
            }
            break;
        case 4:
            if (++*(s16 *)(a + 0x40) >= 0x1E) {
                cam_setup();
                a[6]++;
            }
            break;
        case 5:
            if (D_800BFA42 == 0x85) {
                cam_setup();
                a[6] = 10;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_InitializeHammer(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x44);
    S16_AT(actor, 0x58) = 0;
    S16_AT(actor, 0x56) = 0;
    S16_AT(actor, 0x54) = 0;
    actor->hitAngle = 0;
    if (!(D_800BFA42 & 0x80)) {
        actor->flags = 1;
        actor->radius = 0x40;
        actor->width = 0x80;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->state++;
    } else {
        S16_AT(actor, 0x56) = 0xC00;
        actor->step = 0xA;
        actor->state = 2;
    }
}

void f_UpdateCrabSpikeActor();
s32 f_GetHammerDistanceToTomba(u8 *p)
{
    s32 dx = g_TombaX_s8Array - *(s16 *)(p + 0x2E);
    s32 dz = g_TombaZ_s8Array - *(s16 *)(p + 0x36);

    return SquareRoot0(dx * dx + dz * dz);
}

void f_UpdateFlyingSpikerSpikeActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeSinglePartActorModel(actor, 0xC, 0x68);
        actor->radius = 0x40;
        actor->width = 0x80;
        actor->height = 0x40;
        actor->flags = 1;
        actor->heightOffset = 0;
        actor->scaleY = 0x800;
        actor->state++;
        break;
    case 1:
        if (f_QueueSpikerWhenVisible(actor)) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateFlyingSpikerSpikeActor();
s32 f_SpawnFlyingSpikerSpikeActor(Actor *actor)
{
    Actor *p = f_AllocateActor(actor, 1, 4, 0x58);

    if (p != NULL) {
        p->callback = f_UpdateFlyingSpikerSpikeActor;
        p->subtype = actor->subtype;
        p->zone = actor->zone;
        p->x = actor->unk7C;
        p->y = actor->y;
        p->z = actor->unk7E;
        p->rotY = actor->unk60;
        p->rotX = 0;
        p->rotZ = 0;
        return 1;
    }
    return 0;
}

extern u8 g_EventClosedClamshell;
void f_UpdateClamshellLidActor(Actor *actor)
{
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        f_InitializeSinglePartActorModel(actor, 0xC, 0x23);
        actor->x = 0x2D04;
        actor->y = -0xF90;
        actor->z = 0x19EE;
        actor->rotY = -0x2D8;
        actor->radius = 0x3AC;
        actor->width = 0x758;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->rotZ = 0;
        actor->hitAngle = 0;
        actor->state++;
        if (g_EventClosedClamshell == 0xFF) {
            actor->subState = 2;
            actor->rotX = -0x400;
        } else {
            actor->flags = 1;
            actor->rotX = 0;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        switch (actor->subState) {
        case 2:
            break;
        case 0:
            if (actor->hitAngle == 3) {
                tomba = g_Tomba;
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                tomba->unk61 = 0;
                f_BeginScriptedInteractionAudio(1, 2);
                actor->behaviour = 1;
                actor->subState++;
            }
            break;
        case 1:
            if (actor->behaviour == 0) {
                if (g_EventClosedClamshell == 0xFF) {
                    actor->flags = 2;
                    actor->subState = 2;
                } else {
                    actor->subState = 0;
                }
            }
            break;
        }
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorSequentialAxisModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Allocates the linked class-1/subtype-4 actor used by the Closed Clamshell quest, assigns its lifecycle
 * callback, links it to the clamshell owner, and marks it as overlay-owned. */
u8 *f_SpawnClosedClamshellLinkedActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 4, 0x59);

    if (r) {
        r->callback = f_UpdateClamshellLidActor;
        r->behaviour = 0;
        r->poolFlags |= 0x80;
    }
    return r;
}

typedef struct {
    u16 v[4];
} Box4;
extern Box4 D_80145674[];
extern u8 D_801456A4[];
void f_UpdateLedgeActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->flags = 1;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->renderKind = 0;
        actor->radius = D_80145674[actor->subtype].v[0];
        actor->width = D_80145674[actor->subtype].v[1];
        actor->heightOffset = D_80145674[actor->subtype].v[2];
        actor->height = D_80145674[actor->subtype].v[3];
        actor->zone = D_801456A4[actor->subtype];
        actor->hitAngle = 0;
        if (f_ResolveActorAreaPlanePosition(actor) != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            actor->unk60 = g_GroundYaw_u16_2;
            actor->rotY = g_GroundYaw_u16_2;
        }
        actor->unk7C = 0;
        actor->unk7E = 0;
        break;
    case 1:
        if (g_TimeStopped != 0) {
            f_TestAndQueueActorForRenderWithXYZOffset(actor, 0, (s16)(g_TombaY_u16 - actor->y), 0);
        } else {
            f_TestAndQueueActorForRender(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
extern s16 g_GroundYaw_s16;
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
    x = g_GroundYaw_s16;
    y = g_GroundPitch;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    S16_AT(a->parts[0], 0xA) = S16_AT(a->b, 0x7C);
    return 0;
}

/* Initializes one indexed Evil Pig door used by The Other Side of the Waterfall after travel. It suppresses
 * destroyed doors and selects the open, closed, or transition-ready state from the current area and the
 * opened-door mask. */
void f_InitializeWaterfallEvilPigDoorState(Actor *actor, s32 b) {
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
/* Runs the indexed Waterfall Evil Pig door opening cutscene: enables letterboxing, frames the door, chooses
 * opening direction from Tomba's side, rotates the paired door parts apart, records the opened bit, and
 * restores the camera. */
void f_RunWaterfallEvilPigDoorOpeningSequence(u8 *a) {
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

/* Runs the open Waterfall door traversal: determines Tomba's approach side, moves and shrinks Tomba into the
 * door while resolving terrain, then starts the door-selected warp destination. */
void f_RunWaterfallDoorTransitionWarp(Actor *actor) {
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
        g_SceneState[0x31] = 1;
        S16_AT(g_SceneState, 0x32) = actor->unkBF << 4;
        break;
    }
}

extern u16 g_CameraState_u16Array[];
/* Runs destruction of an indexed Waterfall Evil Pig door. It records the destroyed bit, applies the supplied
 * camera points, emits break effects from all door pieces, retires the actor, and restores the prior camera
 * mode. */
void f_RunWaterfallEvilPigDoorDestructionSequence(u8 *a, u16 *b) {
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
            g_Camera[1] = b[0];
            g_Camera[3] = b[1];
            g_Camera[5] = b[2];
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

extern ClutCycle D_8014579C[];
extern s8 D_801486E8[];
/* Resets or advances the single animated VRAM strip used by the Waterfall door actor, decoding frame/delay
 * pairs and uploading a 16-by-1 pixel row to the configured VRAM rectangle. */
void f_StreamWaterfallDoorAnimatedVramStrip(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_801486E8[i] = 0;
        }
        return;
    }
    e = D_8014579C;
    for (i = 0; i < 1; i++, e++) {
        if (--D_801486E8[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801486E8[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

extern u8 g_EventOtherSideOfTheWaterfall;
extern u8 g_Tomba_u8;
extern u8 D_801457A8[];
extern u8 D_801457C8[];
extern s16 g_TombaX;
extern s16 g_TombaY_s16;
extern s16 g_TombaZ;
/* Waterfall-side quest actor coordinating weapon contact, fixed Tomba positions, letterbox state, and The
 * Other Side of the Waterfall progression. */
void f_UpdateOtherSideOfWaterfallQuestActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            f_StreamWaterfallDoorAnimatedVramStrip(0);
            actor->unkBF = 0xB0;
            actor->unk7E = 0x18;
            actor->unk7C = 0x400;
            S16_AT(actor, 0x7A) = 0xC;
            S16_AT(actor, 0x78) = 0x1B;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->subState++;
        case 1:
            f_InitializeWaterfallEvilPigDoorState(actor, D_801457A8);
            break;
        case 2:
            if (g_EventOtherSideOfTheWaterfall == 0xFF && g_ScriptedInteractionMode == 0) {
                actor->subState = 3;
            }
            break;
        case 3:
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
            f_StreamWaterfallDoorAnimatedVramStrip(1);
            f_UpdateActorScaledModelTransforms(actor);
        }
        switch (actor->behaviour) {
        case 0:
            f_RunWaterfallEvilPigDoorOpeningSequence(actor);
            actor->onGround = 0;
            break;
        case 1:
            f_RunWaterfallDoorTransitionWarp(actor);
            actor->onGround = 0;
            break;
        case 2:
            f_RunWaterfallEvilPigDoorDestructionSequence(actor, D_801457C8);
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

extern u8 g_EventTheEvilWaterPigPlate;
extern u8 g_Tomba_clothes;
/* Lifecycle for the Evil Water Pig plate. Contact starts its event; using Water Pig clothes 0x16 updates the
 * event, records destroyed-statue bit 4, focuses the camera, plays destruction effects, and retires the
 * plate.\n\nEvent ownership atlas: starts 0x36 The Evil Water Pig Plate!; completes 0x36 The Evil Water Pig
 * Plate!. */
void f_UpdateEvilWaterPigPlateActor(Actor *actor)
{
    s16 sp[8];

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x6F) == 0) {
            actor->radius = 0x50;
            actor->width = 0xA0;
            actor->heightOffset = 0x140;
            actor->height = 0x140;
            actor->flags = 1;
            actor->hitAngle = 0;
            actor->onGround = 0;
            actor->rotX = 0;
            actor->rotY = 0xC00;
            actor->rotZ = 0;
            actor->state++;
        }
        break;
    case 1:
        if (actor->onGround != 0 && g_EventTheEvilWaterPigPlate == 0) {
            f_StartEvent(0x36);
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        break;
    case 2:
        switch (actor->step) {
        case 0:
            if (g_Tomba_clothes != 0x16) {
                actor->flags = 1;
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
                actor->onGround = 0;
                if (f_TestAndQueueActorForRender(actor) != 0) {
                    f_UpdateActorUnscaledModelTransforms(actor);
                }
            } else {
                actor->step = 1;
                f_UpdateEvent(0x36);
                g_GameState.pad1[0x1CC] |= 1 << actor->subtype;
                f_SetCameraMode(8, &g_GameState);
                sp[1] = actor->x;
                sp[3] = actor->y - actor->heightOffset / 2;
                sp[5] = actor->z;
                f_SetCameraFocusPosition(sp);
                f_SpawnTransientEffectAtFixedPosition(0x37, sp, -0x20);
                f_SpawnEffectTemplateInstances(*(s32 *)(actor->parts[0] + 0x40), sp, 0x700, 8);
                f_PlaySoundEffect(0xC, 0, 0);
                f_SpawnEffectTemplateInstances(*(s32 *)(actor->parts[0] + 0x40), POS(actor), 0x700, 8);
                f_PlaySoundEffect(0xC, 0, 0);
            }
            break;
        case 1:
            if (g_UsingItem == 0) {
                actor->state = 3;
                f_RestorePreviousCameraMode();
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_InteriorTransition;
void f_UpdateTempleRoomDoorAndWater(u8 *a)
{
    u8 *b;

    switch (a[6]) {
    case 0:
        if (D_800BFA3F & 0x10) {
            *(s16 *)(*(u8 **)(a + 0xD0) + 2) -= 4;
            a[6]++;
        }
        break;
    case 1:
        if ((*(s16 *)(*(u8 **)(a + 0xD0) + 2) -= 4) < -0x2DC) {
            *(s16 *)(*(u8 **)(a + 0xD0) + 2) = -0x2DC;
            a[6] = 0xA;
        }
        break;
    }
    if (D_800E8001 != 0) {
        a[0xBF] = 0;
    } else {
        a[0xBF] = 1;
    }
    b = *(u8 **)(a + 0xC4);
    switch (a[5]) {
    case 0:
        a[5]++;
        *(s16 *)(b + 0xE) = *(s16 *)(b + 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a, b);
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            *(s16 *)(a + 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++*(s16 *)(a + 0x40) >= 0x19) {
            if (f_CloseMirroredInteriorDoorPart(a, b) != 0) {
                a[5]++;
            }
        }
        break;
    case 3:
        if (g_InteriorTransition == 3) {
            a[5]++;
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(a, b) != 0) {
            a[5]++;
        }
        break;
    case 5:
        break;
    }
    if (D_800E8001 != 0) {
        *(s16 *)(*(u8 **)(a + 0xC4) + 0xA) = 0;
    }
}

void f_UpdateTempleRoomSlidingDoor(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA43 != 5) {
            break;
        }
        actor->renderMode |= 4;
        (actor->parts[1])[0x3F] = 0x46;
        (actor->parts[2])[0x3F] = 0x46;
        actor->subState++;
        break;
    case 1:
        U16_AT(actor->parts[1], 2) -= 4;
        U16_AT(actor->parts[2], 2) += 4;
        if (S16_AT(actor->parts[2], 2) < 0xC8) {
            break;
        }
        D_800BFA43 = 6;
        S16_AT(actor->parts[1], 2) = -0x188;
        S16_AT(actor->parts[2], 2) = 0xC8;
        actor->subState++;
        break;
    case 2:
        if (D_800BFA43 != 7) {
            break;
        }
        actor->partFrame = 1;
        actor->subState = 0xA;
        actor->renderMode &= ~4;
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } A6090;
#define PT(a, i) (((A6090 *)(a))->parts[i])
extern u8 D_8014595C[][2];
extern s16 *D_80145934[];
extern u8 D_8014597C[];
#define DOORSEQ(a) \
    { \
        u8 *p = PT(a, 1); \
        switch ((a)[5]) { \
        case 0: \
            (a)[5]++; \
            S16_AT(p, 0xE) = S16_AT(p, 0xA); \
            f_InitializeInteriorDoorPartOpenYaw(a); \
            break; \
        case 1: \
            if (g_InteriorTransition == 2) { \
                S16_AT(a, 0x40) = 0; \
                (a)[5]++; \
            } \
            break; \
        case 2: \
            S16_AT(a, 0x40)++; \
            if (S16_AT(a, 0x40) >= 0x19) { \
                if (f_CloseMirroredInteriorDoorPart(a) != 0) { \
                    (a)[5]++; \
                } \
            } \
            break; \
        case 3: \
            if (g_InteriorTransition == 3) { \
                (a)[5]++; \
            } \
            break; \
        case 4: \
            if (f_OpenInteriorDoorPart(a) != 0) { \
                (a)[5]++; \
            } \
            break; \
        case 5: \
            break; \
        } \
    }
static inline s32 Talk6090(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(actor, 0, D_8014597C);
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Table-driven Water Temple interior environment and door lifecycle. Builds mode-selected multipart geometry
 * and reacts to interior transitions, Open the Water Gate, Round Cog, darkness, and Great Temple cutscenes. */
void f_UpdateWaterTempleInteriorEnvironmentActor(Actor *actor)
{
    s16 *d;
    s32 i;
    u8 *g;

    switch (actor->state) {
    case 0: /* the parts: how many, their places and models, from two tables */
        actor->partFrame = D_8014595C[actor->subtype][0];
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->state++;
        actor->renderMode = 0;
        actor->renderKind = 0;
        S16_AT(actor, 0x54) = 0;
        actor->rotZ = 0;
        d = D_80145934[actor->subtype];
        for (i = 0; i < actor->partFrame; i++) {
            PT((u8 *)actor, i) = f_AllocateActorModelPart();
            S16_AT(PT((u8 *)actor, i), 6) = *d++;
            S16_AT(PT((u8 *)actor, i), 0) = *d++;
            S16_AT(PT((u8 *)actor, i), 2) = *d++;
            S16_AT(PT((u8 *)actor, i), 4) = *d++;
            S16_AT(PT((u8 *)actor, i), 8) = *d++;
            S16_AT(PT((u8 *)actor, i), 0xA) = *d++;
            S16_AT(PT((u8 *)actor, i), 0xC) = *d++;
            f_SetActorPartModel(PT((u8 *)actor, i), 0xC, *d++);
        }
        actor->unkBF = 1;
        /* what is different in each scene */
        switch (actor->subtype) {
        case 0:
            S16_AT(actor, 0x56) = 0x2CC;
            actor->animation = 1;
            break;
        case 1:
            S16_AT(actor, 0x56) = -0x127;
            actor->animation = 1;
            break;
        case 2:
            g = (u8 *)&g_GameState;
            /* the reflector, the gate and the panel as the events left them */
            if (g[0x6F] != 0xFF) {
                f_SetActorPartModel(PT((u8 *)actor, 3), 0xC, 0x74);
            }
            if (g[0x1CA] >= 5) {
                S32_AT(PT((u8 *)actor, 2), 0x40) = 0;
            }
            if (g[0x1CF] & 0x10) {
                S16_AT(PT((u8 *)actor, 4), 2) = -0x2DC;
                actor->step = 0xA;
            }
            S16_AT(actor, 0x56) = 0x127;
            actor->animation = 1;
            break;
        case 3:
        case 4:
            actor->animation = 1;
            S16_AT(actor, 0x56) = 0;
            break;
        case 5:
            actor->animation = 0;
            S16_AT(actor, 0x56) = 0x400;
            break;
        case 6:
            S16_AT(actor, 0x56) = -0x2D8;
            actor->unkBF = 0;
            break;
        case 7:
        case 8:
            S16_AT(actor, 0x56) = 0;
            actor->unkBF = 0;
            break;
        case 9:
            S16_AT(actor, 0x56) = 0x127;
            /* the water gate is already open */
            if (D_800BFA43 >= 7) {
                actor->partFrame = 1;
                actor->subState = 0xA;
            }
            actor->unkBF = 0;
            break;
        }
        break;
    case 1:
        /* kinds 0 to 5: the doors open and close with the scene */
        switch (actor->subtype) {
        case 0:
            DOORSEQ((u8 *)actor)
            break;
        case 1:
            DOORSEQ((u8 *)actor)
            break;
        case 2:
            f_UpdateTempleRoomDoorAndWater(actor);
            break;
        case 3: /* kind 3 is only drawn once the darkness has gone */
            DOORSEQ((u8 *)actor)
            if (g_EventTooDarkToSee == 0xFF) {
                actor->active = 1;
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            return;
        case 4:
            DOORSEQ((u8 *)actor)
            break;
        case 5:
            DOORSEQ((u8 *)actor)
            break;
        case 6:
        case 7:
            break;
        case 8:
            /* behind the waterfall: speaks to Tomba the first time */
            switch (actor->subState) {
            case 0:
                if (g_EventOtherSideOfTheWaterfall == 0xFF) {
                    actor->subState = 2;
                } else {
                    actor->subState = 1;
                }
                break;
            case 1:
                if (Talk6090(actor)) {
                    actor->subState++;
                }
                break;
            case 2:
                break;
            }
            break;
        case 9:
            f_UpdateTempleRoomSlidingDoor(actor);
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

void f_RunTempleRoomIntroScript(Actor *actor)
{
    s32 s = actor->subState;
    s32 r;

    switch (s) {
    case 0:
        if (g_EventOtherSideOfTheWaterfall == 0xFF) {
            actor->subState = 2;
        } else {
            actor->subState = 1;
        }
        break;
    case 1:
        switch (actor->step) {
        case 0:
            if (g_InteriorTransitionGate != 0) {
                r = 0;
                goto done;
            }
            actor->step = s;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(actor, 0, D_8014597C);
            actor->scriptStatus = s;
            break;
        case 1:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus != 0xFF) {
                r = 0;
                goto done;
            }
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            r = 1;
            goto done;
        default:
            r = 0;
            goto done;
        }
        r = 0;
    done:
        if (r) {
            actor->subState++;
        }
        break;
    case 2:
        break;
    }
}

#define PART(a) (*(u8 **)((a) + ((a)[8] << 2) + 0xC0))
/* Appends one multipart-model entry to a Water Temple actor from up to seven descriptor halfwords,
 * initializes unit scale, and assigns the selected model group and index. Returns nonzero while the required
 * resource group is unavailable. */
s32 f_AppendWaterTempleActorModelPart(Actor *a0, u16 *src, s32 n, s32 d, s32 e)
{
    s16 buf[7];
    Actor *a = a0;
    s32 i;

    if (g_FreeModelPartCount <= 0) {
        return 1;
    }
    for (i = 0; i < 7; i++) {
        if (i < n) {
            buf[i] = *src++;
        } else {
            buf[i] = 0;
        }
    }
    PART((u8 *)a) = f_AllocateActorModelPart();
    *(s16 *)(PART((u8 *)a) + 6) = buf[0];
    *(s16 *)(PART((u8 *)a) + 0) = buf[1];
    *(s16 *)(PART((u8 *)a) + 2) = buf[2];
    *(s16 *)(PART((u8 *)a) + 4) = buf[3];
    *(s16 *)(PART((u8 *)a) + 8) = buf[4];
    *(s16 *)(PART((u8 *)a) + 0xA) = buf[5];
    *(s16 *)(PART((u8 *)a) + 0xC) = buf[6];
    *(s16 *)(PART((u8 *)a) + 0x38) = 0x1000;
    *(s16 *)(PART((u8 *)a) + 0x3A) = 0x1000;
    *(s16 *)(PART((u8 *)a) + 0x3C) = 0x1000;
    f_SetActorPartModel(PART((u8 *)a), d, e);
    a->partFrame++;
    a->partCount++;
    return 0;
}

extern u8 D_800BFA3B;
extern s32 g_CurrentScriptActor_s8Array;
/* Runs quest-prop mode 6 through GiantFishCutscene states 0x10-0x12. It initializes diagonal motion, starts
 * the linked script actor and Tomba animations at the first threshold, and moves the prop to zero before
 * advancing the cutscene. */
void f_RunGiantFishCutsceneMode6Motion(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA3B == 0x10) {
            actor->velX = rcos(0x52E) >> 4;
            actor->velZ = rsin(-0x52E) >> 4;
            actor->speed = 0xC00;
            actor->subState++;
        }
        break;
    case 1:
        if (S16_AT(actor, 0x36) < 0x640) {
            f_SetActorAnimation(g_CurrentScriptActor_s8Array, 4, 4);
            f_StartTombaScriptedAnimation(g_Tomba, 0xB4, 4);
            actor->subState++;
        }
    case 2:
        actor->active = 1;
        f_AdvanceActorAlongVelocity(actor, 1);
        if (S16_AT(actor, 0x36) < 0x44C) {
            D_800BFA3B = 0x11;
            actor->subState++;
        }
        break;
    case 3:
        actor->active = 1;
        f_AdvanceActorAlongVelocity(actor, 1);
        if (S16_AT(actor, 0x2E) <= 0 || S16_AT(actor, 0x36) <= 0) {
            S16_AT(actor, 0x36) = 0;
            S16_AT(actor, 0x2E) = 0;
            D_800BFA3B = 0x12;
            actor->subState = 0xA;
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        break;
    case 10:
        actor->active = 1;
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

/* Runs quest-prop mode 7 through GiantFishCutscene states 0x0C-0x0F. It raises the prop to its fixed height,
 * waits across cutscene phases, retires it at state 0x0F, and emits four periodic effect groups while active. */
void f_RunGiantFishCutsceneMode7Motion(Actor *actor) {
    s16 v[3];
    s32 st = actor->subState;
    switch (st) {
    case 0:
        if (D_800BFA3B == 0xC) {
            actor->subState = 1;
        }
        break;
    case 1:
        actor->y += 0x10;
        if (actor->y >= 0x27B) {
            D_800BFA3B = 0xD;
            actor->y = 0x27B;
            actor->subState++;
        }
        break;
    case 2:
        if (D_800BFA3B == 0xE) {
            actor->subState = 3;
        }
        break;
    case 3:
        if (D_800BFA3B != 0xF) {
            actor->y += 0x10;
        } else {
            actor->state = st;
        }
        break;
    }
    if (actor->subState != 0 && (*(u16 *)g_FrameCounter & 7) == 0) {
        v[1] = -0x2138;
        v[0] = 0x31F2;
        v[2] = 0x1E4A;
        f_SpawnEffect914AtPoint(5, v, 2);
        v[0] = 0x3515;
        v[2] = 0x1CBA;
        f_SpawnEffect914AtPoint(5, v, 2);
        v[0] = 0x3062;
        v[2] = 0x1B27;
        f_SpawnEffect914AtPoint(5, v, 2);
        v[0] = 0x3385;
        v[2] = 0x1997;
        f_SpawnEffect914AtPoint(5, v, 2);
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}

extern s32 g_Travelling;
extern u8 D_800BFB22;
/* Runs the Taboo Fruit pedestal interaction: locks presentation state, emits effects, moves Tomba, spawns the
 * fruit reward actor, waits for ownership, updates Taboo Fruit, and restores control.\n\nEvent ownership
 * atlas: completes 0x72 Taboo Fruit. */
void f_RunTabooFruitPedestalSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s16 v[6];
    Actor *e;

    switch (a[5]) {
    case 0:
        /* without that power (g_Travelling & 0x3000) only a message, once for each time he steps on it */
        if (!(g_Travelling & 0x3000)) {
            Tomba *g2 = g_Tomba;
            switch (a[6]) {
            case 0:
                if (g2->onGround != 0 && a[0x5F] != 0) {
                    f_QueueResourceMessage(0x51, 0x41);
                    a[6]++;
                }
                break;
            case 1: /* he has stepped off */
                if (g2->onGround == 0 && a[0x5F] == 0) {
                    a[6] = 0;
                }
                break;
            }
        } else if (tomba->onGround != 0 && a[0x5F] != 0) {
            /* with it, the scene begins */
            a[0] = 2;
            a[5]++;
            g_ScriptedInteractionMode = 2;
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            f_SetTombaAnimationIfChanged(tomba, 2, 4);
        }
        break;
    case 1: /* the cover breaks in pieces */
        v[1] = U16_AT(S32_AT(a, 0xC4), 0x2C);
        v[3] = U16_AT(S32_AT(a, 0xC4), 0x30);
        v[5] = U16_AT(S32_AT(a, 0xC4), 0x34);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x400, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x800, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x600, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x800, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x400, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x800, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x600, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC4), 0x40), v, 0x800, 1);
        f_PlaySoundEffect(0xC, 0, 0);
        S32_AT(S32_AT(a, 0xC4), 0x40) = 0;
        S16_AT(a, 0x40) = 0x18;
        S16_AT(a, 0x44) = 0;
        a[5]++;
        break;
    case 2: /* he is pushed back */
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 8;
            a[5]++;
        }
        POS_X(tomba) += tomba->velX * S16_AT(a, 0x44);
        POS_Z(tomba) += tomba->velZ * S16_AT(a, 0x44);
        if (S16_AT(a, 0x44) < 0x1000) {
            S16_AT(a, 0x44) += 0xF0;
        }
        break;
    case 3: /* the pedestal breaks */
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 8;
            a[5]++;
            f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC0), 0x40), a + 0x2C, 0x600, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC0), 0x40), a + 0x2C, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(S32_AT(S32_AT(a, 0xC0), 0x40), a + 0x2C, 0xA00, 8);
            f_PlaySoundEffect(0xC, 0, 0);
        }
        break;
    case 4: /* what was on it is free */
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 4;
            a[5]++;
            S32_AT(S32_AT(a, 0xC0), 0x40) = 0;
            U8_AT(S32_AT(a, 0x10), 4) = 2;
            U8_AT(S32_AT(a, 0x10), 5) = 0;
        }
        break;
    case 5: /* the fruit appears */
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 8;
            a[5]++;
            e = f_AllocateActor(a, 0, 5, 4);
            if (e != 0) {
                AS_S32(e->callback) = (s32)D_8004C930;
                e->x = S16_AT(a, 0x2E);
                e->y = S16_AT(a, 0x32) - S16_AT(a, 0x84) / 2;
                e->z = S16_AT(a, 0x36);
                e->subtype = 0x27;
            }
        }
        break;
    case 6: /* he has it: the event is done */
        if (D_800BFB22 != 0) {
            a[5]++;
            f_UpdateEvent(0x72);
            U8_AT(S32_AT(a, 0x10), 4) = 3;
        }
        break;
    case 7: /* give the control back */
        if (f_IsEventPresentationComplete() != 0) {
            g_ScriptedInteractionMode = 0;
            a[4] = 3;
        }
        break;
    }
    f_TestAndQueueActorForRender(a);
    a[0x29] = 0;
    a[0x5F] = 0;
}

static inline u8 *f39_t(void) {
    return g_Tomba;
}
/* Runs quest-prop mode 0x13 for the Crystal Panel and mermaid water tank. It manages the panel prompt/effect,
 * consumes item 0x9F when the tank state requests installation, detaches and flies the panel to its final
 * socket, then records MermaidWaterTankRoomStuff bit 2. */
void f_RunCrystalPanelWaterTankInstallation(u8 *a) {
    u8 *g;
    u8 *p;
    s16 *q;
    u8 *p1;
    u8 *g2;
    u8 *t;

    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
        return;
    }
    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x1CF] & 1) {
            p1 = (u8 *)S32_AT(a, 0x10);
            if (p1 != 0) p1[4] = 2;
            a[5]++;
            break;
        }
        if (S16_AT(a, 0x40) != 0) S16_AT(a, 0x40)--;
        switch (a[6]) {
        case 0:
            if (!(g[0x1CF] & 0x80)) break;
            if (S16_AT(a, 0x40) == 0) {
                f_QueueResourceMessage(0x6C, 0x41);
                S16_AT(a, 0x40) = 0x5A;
            }
            p = f_SpawnFlaggedTransientEffectAtFixedPosition(0x90D, a + 0x2C, -0x14);
            if (p == 0) break;
            q = (s16 *)(p + 0x50);
            q[0] = U16_AT(a, 0x2E);
            q[1] = U16_AT(a, 0x32) + 0x96;
            q[2] = U16_AT(a, 0x36);
            S32_AT(a, 0x10) = (s32)p;
            a[6]++;
            break;
        case 1:
            if (g[0x1CF] & 0x80) break;
            p = (u8 *)S32_AT(a, 0x10); p[4] = 2;
            S32_AT(a, 0x10) = 0;
            a[6] = 0;
            break;
        }
        break;
    case 1:
        a[1] = 1;
        if (D_800BFA3F & 2) {
            f_StartTombaScriptedAnimation(g_Tomba, 0x8098, 4);
            a[0xD] |= 4;
            ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0xF6;
            f_RemoveItemWithMessage(0x9F, 1);
            S16_AT(a, 0x40) = 0xF;
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, S32_AT(f39_t(), 0xDC), S32_AT(f39_t(), 0xD0), 0);
        break;
    case 2:
        a[1] = 1;
        if (--S16_AT(a, 0x40) == 0) a[5]++;
        f_PositionActorFromModelParts(a, 0, S32_AT(f39_t(), 0xDC), S32_AT(f39_t(), 0xD0), 0);
        S16_AT(a, 0x2E) -= 0x23;
        S16_AT(a, 0x32) -= 0x1E;
        break;
    case 3:
        a[1] = 1;
        S16_AT(a, 0x40) = 0x1E;
        S16_AT(a, 0x50) = -0x3000;
        S16_AT(a, 0x48) = ((0x2E6D - S16_AT(a, 0x2E)) << 8) / 30;
        S16_AT(a, 0x4A) = ((-0xEC0 - S16_AT(a, 0x32)) << 8) / 30;
        S16_AT(a, 0x4C) = ((0x168E - S16_AT(a, 0x36)) << 8) / 30;
        a[5]++;
        break;
    case 4:
        a[1] = 1;
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        S16_AT(a, 0x50) += 0x340;
        if (--S16_AT(a, 0x40) == 0) {
            f_PlaySoundEffect(0x2C, 0xE, 0);
            g2 = (u8 *)&g_GameState;
            g2[0x1CF] |= 4;
            S16_AT(a, 0x2E) = 0x2E6D;
            S16_AT(a, 0x32) = -0xEC0;
            S16_AT(a, 0x36) = 0x168E;
            a[5] = 10;
        }
        break;
    case 10:
        f_TestAndQueueActorForRender(a);
        break;
    }
    if (a[1] != 0) f_UpdateActorUnscaledModelTransforms(a);
}

/* Runs quest-prop mode 0x17 across signed RaftGuyCutscene states 0x81-0x84. It positions and renders the prop
 * with periodic effects, derives a departure heading, then moves it past the terminal boundary and destroys
 * it. */
void f_RunRaftGuyCutscenePropDeparture(Actor *actor) {
    s16 ang;

    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (D_800BFA42 != 0x81) break;
        actor->x = 0x3280;
        actor->y = -0x1380;
        actor->z = 0x1100;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x51C;
        actor->subState++;
        break;
    case 1:
        actor->active = 1;
        if (D_800BFA42 == 0x84) {
            actor->subState++;
        }
        if ((g_FrameCounter_u16 & 7) == 0) {
            actor->y -= 0x1E;
            f_SpawnTransientEffectAtFixedPosition(0x90A, POS(actor), -0x14);
            actor->y += 0x1E;
        }
        break;
    case 2:
        actor->active = 1;
        ang = -ratan2((s16)(0x11D7 - actor->z), (s16)(0x30D4 - actor->x));
        actor->velX = rcos(ang) >> 4;
        actor->velZ = -rsin(ang) >> 4;
        actor->speed = 0x800;
        actor->subState++;
        break;
    case 3:
        actor->active = 1;
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        if (actor->x <= 0x30D4) {
            actor->state = 3;
        }
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
extern PartInit D_801459C4[];
/* Initializes quest-prop mode 0x19 as a two-part Too Dark to See barrier using models 0x55 and 0x56. It
 * configures collision/render state and moves the second part to its completed position when the event has
 * already started. */
void f_InitializeTooDarkToSeeBarrierProp(PartsOwner *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 4;
    a->pad[0xB] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_801459C4[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_801459C4[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_801459C4[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_801459C4[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x55);
        a->parts[i][0x3F] = 8;
    }
    *(s16 *)(a->pad + 0x56) = 0x400;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    if (g_EventTooDarkToSee == 0xFF) {
        a->pad[5] = 2;
        *(s16 *)(a->parts[1] + 8) = -0x700;
    }
}

extern PartInit D_801459D4[];
/* Initializes quest-prop mode 0x1A as the two-part Too Dark to See reveal actor, allocating model parts 0x64
 * and 0x65 and establishing its transform state. */
void f_InitializeTooDarkToSeeRevealProp(PartsOwner *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_801459D4[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_801459D4[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_801459D4[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_801459D4[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x64);
    }
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0x400;
    *(s16 *)(a->pad + 0x58) = 0;
}

typedef struct { s16 x, y, w, h; } Rect40;
extern u8 D_800BFA50;
extern u8 D_80145A64[];
extern u8 D_801459E4[];
u8 *f_SpawnTooDarkToSeeCutsceneEffect(u8 *a, s32 b);
static inline s32 f40_fade(Actor *actor) {
    s32 c;

    switch (actor->step) {
    case 0:
        actor->timer += 8;
        if (actor->timer >= 0x100) {
            actor->timer = 0xFF;
            actor->step++;
        }
        break;
    case 1:
        if (D_800BFA50 == 0x15) actor->step = 2;
        break;
    case 2:
        actor->timer -= 8;
        if (actor->timer <= 0) return 1;
        break;
    }
    c = U8_AT(actor, 0x40);
    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 1, 4);
    return 0;
}
/* Runs the mode-0x1A Too Dark to See reveal: delays and moves the attached prop, spawns effect variants 0-19
 * in timed waves, advances cutscene states 0x0A and 0x16, animates a one-row VRAM strip, and fades the screen
 * to black before retiring. */
void f_RunTooDarkToSeeRevealSequence(u8 *a) {
    Tomba *tomba = g_Tomba;
    Rect40 r;
    s32 i;
    s32 v;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xC;
        S16_AT(a, 0x42) = 0;
        a[5]++;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x3C;
            a[5]++;
        }
        return;
    case 2:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        S16_AT(a, 0x36) += 0x14;
        if (--S16_AT(a, 0x40) == -1) a[5]++;
        break;
    case 3:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        S16_AT(a, 0x36) += 0x14;
        U16_AT(S32_AT(a, 0xC4), 8) -= 0x40;
        if (S16_AT(S32_AT(a, 0xC4), 8) < -0x6FF) {
            a[5]++;
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 0);
            S16_AT(a, 0x40) = 8;
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 1);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 2);
            S16_AT(a, 0x40) = 8;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 3);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 4);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 5);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 6);
            S16_AT(a, 0x40) = 8;
        }
        break;
    case 6:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            for (i = 7; i < 0x14; i++) f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, i);
            S16_AT(a, 0x40) = 0x5A;
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            D_800BFA50 = 0xA;
        }
        break;
    case 8:
        if (D_800BFA50 == 0x14) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 9:
        if (f40_fade(a)) {
            D_800BFA50 = 0x16;
            a[4] = 3;
        }
        return;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
    if (!(g_FrameCounter_u16 & 3)) {
        if (a[5] < 7) {
            if (++S16_AT(a, 0x42) >= 6) S16_AT(a, 0x42) = 0;
        } else {
            S16_AT(a, 0x42) = 0;
        }
        v = D_80145A64[S16_AT(a, 0x42)];
        r.w = 0x10;
        r.h = 1;
        r.x = 0x3F0;
        r.y = 0xE7;
        LoadImage(&r, D_801459E4 + v * 32);
    }
}

extern u8 D_800BFA31;
extern M2C_UNK D_801459BC;
extern s8 g_EventCrystalPanelBlocksAHole;
void f_DrawPedestalSparkles();
extern u16 D_1F8000E2;
extern u8 D_800BFA30;
static inline void f_InitializeWaterLevelModel_inl(u8 *p)
{
    u8 v = D_800BFA31;

    if (v < 4) {
        f_InitializeSinglePartActorModel(p, 0xC, 0x13);
    } else if (v < 7) {
        f_InitializeSinglePartActorModel(p, 0xC, 0x14);
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x15);
    }
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void func_80128D60_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_801486EC, 0x9);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}
static inline void f_InitializeTemplePropModel20_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x20);
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        p[5] = 10;
    } else {
        *(s16 *)(p + 0x2E) = 0x3FC;
        *(s16 *)(p + 0x36) = 0x7F0;
    }
}
static inline void f_LowerPropAtQuestStepE_inl(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA3B == 0xE) {
            a[5]++;
        }
        break;
    case 1:
        if ((*(s16 *)(a + 0x32) += 0x10) >= 0x1F4) {
            D_800BFA3B = 0xF;
            a[4] = 3;
        }
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}
static inline void f_InitializeTemplePropModel1F_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x1F);
    f_UpdateActorUnscaledModelTransforms(p);
    if (g_EventOpenTheWaterGate == 0xFF) {
        p[5] = 1;
    }
}
static inline void f_InitializeTwoPartTempleProp_inl(void *arg0) {
    if ((D_800BFB22 != 0) || (g_FreeModelPartCount < 2)) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0x4D);
    f_AppendWaterTempleActorModelPart(arg0, &D_801459BC, 4, 0xC, 0x4E);
    S8_AT(arg0, 0) = 1;
    S16_AT(arg0, 0x80) = 0xF8;
    S16_AT(arg0, 0x82) = 0x1F0;
    S16_AT(arg0, 0x84) = 0x220;
    S16_AT(arg0, 0x86) = 0x220;
    S8_AT(arg0, 0x29) = 0;
    S8_AT(arg0, 0x5F) = 0;
    f_ResolveActorAreaPlanePosition(arg0);
    f_ResolveActorTerrainSurfaceOrientation(arg0);
    U16_AT(arg0, 0x60) = g_GroundYaw_u16_2;
    f_UpdateActorUnscaledModelTransforms(arg0);
    S32_AT(arg0, 0x10) = f_SpawnTransientEffectAtFixedPosition(0x90B, arg0 + 0x2C, -0x20);
}
static inline void f_InitializeTemplePropModel6C_inl(u8 *p)
{
    if (f_InitializeSinglePartActorModel(p, 0xC, 0x6C) == 0) {
        *(s16 *)(p + 0x56) = 0xACD;
        *(s16 *)(p + 0x58) = 0xC5C;
        *(s16 *)(p + 0x2E) = 0x224D;
        *(s16 *)(p + 0x32) = -0x1580;
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x36) = 0x325E;
    }
}
static inline void f_InitializeSolidTempleProp_inl(u8 *p)
{
    if (f_InitializeSinglePartActorModel(p, 0xC, 0x58) == 0) {
        p[0xD] |= 4;
        (*(u8 **)(p + 0xC0))[0x3F] = 0x1E;
        p[0] = 1;
        *(s16 *)(p + 0x80) = 0x78;
        *(s16 *)(p + 0x82) = 0xF0;
        *(s16 *)(p + 0x84) = 0x1C0;
        *(s16 *)(p + 0x86) = 0x1C0;
        f_UpdateActorUnscaledModelTransforms(p);
    }
}
static inline void f_InitializeCarriedTempleProp_inl(u8 *p)
{
    if (f_InitializeSinglePartActorModel(p, 0xC, 0x57) == 0) {
        if (g_EventHolyPedestal == 0xFF) {
            p[5] = 1;
            *(s16 *)(p + 0x2E) = 0x40C9;
            *(s16 *)(p + 0x32) = -0xEB8;
            *(s16 *)(p + 0x36) = 0x10ED;
        } else {
            p[5] = 0;
        }
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x56) = 0;
        *(s16 *)(p + 0x58) = 0;
    }
}
static inline void f_UpdateCarriedTempleProp_inl(u8 *a)
{
    u8 *t = g_Tomba;

    if (a[5] == 0) {
        f_PositionActorFromModelParts(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        if (D_800BFA30 & 1) {
            *(s16 *)(a + 0x2E) = 0x40C9;
            *(s16 *)(a + 0x32) = -0xEB8;
            *(s16 *)(a + 0x36) = 0x10ED;
            a[5]++;
        }
    }
    f_UpdateActorUnscaledModelTransforms(a);
    f_TestAndQueueActorForRender(a);
}
static inline void f_InitializeTemplePropModel6B_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x6B) == 0) {
        S16_AT(a, 0x56) = 0x4FC;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x40) = 0;
        S32_AT(a, 0x10) = 0;
        if (*(u8 *)&g_EventCrystalPanelBlocksAHole == 0xFF) {
            a[5] = 10;
            a[0xD] |= 4;
            PTR_AT(a, 0xC0)[0x3F] = 0xF6;
        }
    }
}
static inline void func_801297E8_inl(u8 *p, s32 k)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_801486EC, k);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
}
static inline void f_InitializePedestalSparkles_inl(void *arg0) {
    S8_AT(arg0, 0xB) = 0x20;
    M2C_FIELD(arg0, M2C_UNK **, 0x18) = &f_DrawPedestalSparkles;
    S16_AT(arg0, 0x2E) = 0x3053;
    S16_AT(arg0, 0x32) = -0x1116;
    S16_AT(arg0, 0x36) = 0x17C3;
    S16_AT(arg0, 0x84) = 0xC8;
    S16_AT(arg0, 0x80) = 0;
    S16_AT(arg0, 0x82) = 0;
    S16_AT(arg0, 0x86) = 0x190;
}
static inline void f_UpdatePedestalSparkleSize_inl(u8 *a)
{
    s32 s = a[5];
    a[1] = 1;
    switch (s) {
    case 0:
        if (D_800BFA3F & 0x80) {
            a[5] = s + 1;
            return;
        }
        if (*(s16 *)(a + 0x80) != 0) {
            *(s16 *)(a + 0x80) = (s16)(*(s16 *)(a + 0x80) - 1) - (*(s16 *)(a + 0x80) >> 2);
        }
        break;
    case 1:
        if (!(D_800BFA3F & 0x80)) {
            a[5] = 0;
            return;
        }
        if (*(s16 *)(a + 0x80) < 0x100) {
            *(s16 *)(a + 0x80) = (s16)(*(s16 *)(a + 0x80) + 1) + ((0x100 - *(s16 *)(a + 0x80)) >> 2);
        }
        break;
    }
}
static inline void f_InitializeInvisibleContactProp_inl(void *arg0) {
    S8_AT(arg0, 0) = 1;
    S16_AT(arg0, 0x80) = 0x40;
    S16_AT(arg0, 0x82) = 0x80;
    S16_AT(arg0, 0x84) = 0x190;
    S16_AT(arg0, 0x86) = 0x320;
}
/* Large mode-selected lifecycle shared by Water Temple quest props and pickups, including aquatic-plant
 * milestones, Giant Fish scenery, the Taboo Fruit pedestal, darkness machinery, and reflector-related
 * objects. */
void f_UpdateWaterTempleQuestPropActor(u8 *a)
{
    u8 *p;
    u8 *g;
    s32 s;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        /* set up: each kind has its own model */
        switch (a[3]) {
        case 0:
        case 1:
        case 2:
        case 3:
            f_InitializeSinglePartActorModel(a, 0xC, D_801459AC[a[3]]);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 4:
            f_InitializeWaterLevelModel_inl(a);
            break;
        case 5:
            func_80128D60_inl(a);
            break;
        case 6:
            f_InitializeTemplePropModel20_inl(a);
            break;
        case 7:
            /* kinds 7 and 8 are only there until the Giant Fish wakes up */
            if (g_EventWakeUpTheGiantFish == 0xFF) {
                a[4] = 3;
            } else {
                f_InitializeSinglePartActorModel(a, 0xC, 0x21);
            }
            break;
        case 8:
            if (g_EventWakeUpTheGiantFish == 0xFF) {
                a[4] = 3;
            } else {
                f_InitializeSinglePartActorModel(a, 0xC, 0x22);
            }
            break;
        case 9:
            f_InitializeTemplePropModel1F_inl(a);
            break;
        case 10:
            f_InitializeTwoPartTempleProp_inl(a);
            break;
        case 11:
            f_InitializeTemplePropModel6C_inl(a);
            break;
        case 12:
        case 13:
            break;
        case 14:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x2B) == 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 15:
            break;
        case 16:
            f_InitializeSolidTempleProp_inl(a);
            break;
        case 17:
            f_InitializeCarriedTempleProp_inl(a);
            break;
        case 18:
            func_801297E8_inl(a, 0xC);
            break;
        case 19:
            f_InitializeTemplePropModel6B_inl(a);
            break;
        case 20:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x6E) == 0) {
                S16_AT(a, 0x58) = 0;
                S16_AT(a, 0x56) = 0;
                S16_AT(a, 0x54) = 0;
            }
            break;
        case 21:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x6D) == 0) {
                S16_AT(a, 0x58) = 0;
                S16_AT(a, 0x56) = 0;
                S16_AT(a, 0x54) = 0;
            }
            break;
        case 22:
            func_801297E8_inl(a, 5);
            break;
        case 23:
            /* already used */
            if (D_800BFA42 != 0) {
                a[4] = 3;
            } else {
                f_InitializeSinglePartActorModel(a, 0xC, 0x6C);
            }
            break;
        case 24:
            f_InitializePedestalSparkles_inl(a);
            break;
        case 25:
            f_InitializeTooDarkToSeeBarrierProp(a);
            break;
        case 26:
            f_InitializeTooDarkToSeeRevealProp(a);
            break;
        case 27:
            f_InitializeInvisibleContactProp_inl(a);
            break;
        }
        break;
    case 1:
        /* the work of each kind */
        switch (a[3]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - S16_AT(a, 0x32)));
            break;
        case 5:
            {
                u8 d = D_800BFA4E;
                s32 one = 1;
                u8 *r = *(u8 **)(a + 0x10);
                /* the scene says when Tomba gets it; until then it stays in his hands */
                if (d == one) {
                    f_AddItemWithMessage(0x54, one);
                    f_DespawnGrabbedItem(a);
                    a[4] = 3;
                } else {
                    f_PositionActorFromModelParts(a, 0, *(s32 *)(r + 0xD8), *(s32 *)(r + 0xCC), 0);
                    a[1] = one;
                }
            }
            break;
        case 6:
            f_RunGiantFishCutsceneMode6Motion(a);
            break;
        case 7:
            f_RunGiantFishCutsceneMode7Motion(a);
            break;
        case 8:
            f_LowerPropAtQuestStepE_inl(a);
            break;
        case 9:
            switch (a[5]) {
            case 0:
                /* shown from this step of the quest on */
                if (D_800BFA3A >= 0xB) {
                    a[5] = 1;
                }
                break;
            case 1:
                a[1] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
                break;
            }
            break;
        case 11:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
            } else if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 10:
            f_RunTabooFruitPedestalSequence(a);
            break;
        case 12:
        case 13:
            break;
        case 14:
            a[1] = 1;
            break;
        case 15:
            break;
        case 16:
            f_TestAndQueueActorForRender(a);
            break;
        case 17:
            f_UpdateCarriedTempleProp_inl(a);
            break;
        case 18:
            /* its quest is done: gone */
            if ((D_800BFA32 >> S16_AT(a, 0x60)) & 1) {
                a[4] = 3;
            } else {
                a[1] = 1;
                f_UpdateUsedItemAttachmentPresentation(a);
                S16_AT(a, 0x2E) += 0x20;
            }
            break;
        case 19:
            f_RunCrystalPanelWaterTankInstallation(a);
            break;
        case 20:
            /* the same, at step 0xB */
            if (D_800BFA3A == 0xB) {
                a[4] = 3;
            } else {
                a[1] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 21:
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 22:
            s = a[5];
            a[1] = 1;
            /* 0 = held by Tomba, 1 = held by another actor, between its two hands */
            switch (s) {
            case 0:
                {
                    u8 *t = g_Tomba;
                    f_PositionActorFromModelParts(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
                }
                break;
            case 1:
                {
                    u8 *q = *(u8 **)(a + 0x10);
                    S16_AT(a, 0x2E) = (*(s32 *)(*(u8 **)(q + 0xD0) + 0x2C) + *(s32 *)(*(u8 **)(q + 0xDC) + 0x2C)) / 2;
                    S16_AT(a, 0x32) = (*(s32 *)(*(u8 **)(q + 0xD0) + 0x30) + *(s32 *)(*(u8 **)(q + 0xDC) + 0x30)) / 2 - 0x28;
                    S16_AT(a, 0x36) = (*(s32 *)(*(u8 **)(q + 0xD0) + 0x34) + *(s32 *)(*(u8 **)(q + 0xDC) + 0x34)) / 2;
                }
                break;
            case 2:
                break;
            }
            break;
        case 23:
            f_RunRaftGuyCutscenePropDeparture(a);
            break;
        case 24:
            f_UpdatePedestalSparkleSize_inl(a);
            break;
        case 25:
            g = (u8 *)&g_GameState;
            /* a door that goes up once the event is done and the count reaches 0x1E */
            if (g[0xB2] == 0xFF) {
                switch (a[5]) {
                case 0:
                    if (g[0x1E0] >= 0x1E) {
                        a[5] = 1;
                        f_PlaySoundEffect(0x1A, 0x1B, 0);
                    }
                    break;
                case 1:
                    S16_AT(*(u8 **)(a + 0xC4), 8) -= 0x40;
                    if (S16_AT(*(u8 **)(a + 0xC4), 8) < -0x6FF) {
                        a[5]++;
                        g[0x1E0] = 0x1F;
                    }
                    break;
                case 2:
                    break;
                }
                a[1] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 26:
            f_RunTooDarkToSeeRevealSequence(a);
            break;
        case 27:
            /* gone when the other reflector has been found */
            if (g_EventFindAnotherReflector == 0xFF) {
                a[4] = 3;
            } else {
                a[1] = 1;
                f_QueueClass4ActorForRender(a);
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

void f_InitializeTempleQuestPropModel(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, D_801459AC[actor->subtype]);
    f_UpdateActorUnscaledModelTransforms(actor);
}

s32 f_TestAndQueueActorForRenderWithYOffset(Actor *, s16);
s32 f_QueueRenderAtWaterHeight(Actor *a0)
{
    return f_TestAndQueueActorForRenderWithYOffset(a0, D_1F8000E2 - a0->y);
}

void f_InitializeWaterLevelModel(Actor *actor)
{
    u8 v = D_800BFA31;

    if (v < 4) {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x13);
    } else if (v < 7) {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x14);
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x15);
    }
    f_UpdateActorUnscaledModelTransforms(actor);
}

s32 f_QueueRenderAtWaterHeight_80128CE4(Actor *a0)
{
    return f_TestAndQueueActorForRenderWithYOffset(a0, D_1F8000E2 - a0->y);
}

void f_UpdateWaterTempleQuestPropActor();
u8 *f_SpawnWaterTempleQuestPropActorType5(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0x80, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWaterTempleQuestPropActor;
        r->subtype = 5;
    }
    return r;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 0x9);
    actor->renderKind = 0x10;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}

void f_UpdateHeldItemUntilGiven(Actor *actor) {
    void *temp_v1;

    temp_v1 = actor->linked;
    if (D_800BFA4E == 1) {
        f_AddItemWithMessage(0x54, 1);
        f_DespawnGrabbedItem(actor);
        actor->state = 3;
        return;
    }
    f_PositionActorFromModelParts(actor, 0, S32_AT(temp_v1, 0xD8), S32_AT(temp_v1, 0xCC), 0);
    actor->active = 1;
}

void f_InitializeTemplePropModel20(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x20);
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        actor->subState = 10;
    } else {
        actor->x = 0x3FC;
        actor->z = 0x7F0;
    }
}

void f_InitializeQuestPropModel21(Actor *actor)
{
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        actor->state = 3;
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x21);
    }
}

void f_InitializeQuestPropModel22(Actor *actor)
{
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        actor->state = 3;
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x22);
    }
}

void f_LowerPropAtQuestStepE(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA3B == 0xE) {
            actor->subState++;
        }
        break;
    case 1:
        if ((actor->y += 0x10) >= 0x1F4) {
            D_800BFA3B = 0xF;
            actor->state = 3;
        }
        break;
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_InitializeTemplePropModel1F(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x1F);
    f_UpdateActorUnscaledModelTransforms(actor);
    if (g_EventOpenTheWaterGate == 0xFF) {
        actor->subState = 1;
    }
}

void f_ShowQuestPropFromStep11(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA3A >= 0xB) {
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    }
}

void D_8004C930();
u8 *f_SpawnTabooFruitEffect(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 0, 5, 4);

    if (p != NULL) {
        p->callback = D_8004C930;
        p->x = actor->x;
        p->y = actor->y - actor->heightOffset / 2;
        p->z = actor->z;
        p->subtype = 39;
    }
    return p;
}

void f_InitializeTwoPartTempleProp(Actor *actor) {
    if ((D_800BFB22 != 0) || (g_FreeModelPartCount < 2)) {
        actor->state = 3;
        return;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0x4D);
    f_AppendWaterTempleActorModelPart(actor, &D_801459BC, 4, 0xC, 0x4E);
    actor->flags = 1;
    actor->radius = 0xF8;
    actor->width = 0x1F0;
    actor->heightOffset = 0x220;
    actor->height = 0x220;
    actor->onGround = 0;
    actor->contactSide = 0;
    f_ResolveActorAreaPlanePosition(actor);
    f_ResolveActorTerrainSurfaceOrientation(actor);
    actor->unk60 = (u16) *(u16 *)0x1F8001A0;
    f_UpdateActorUnscaledModelTransforms(actor);
    AS_S32(actor->linked) = f_SpawnTransientEffectAtFixedPosition(0x90B, POS(actor), -0x20);
}

u8 *f_SpawnWaterTempleQuestPropActorTypeB(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWaterTempleQuestPropActor;
        r->subtype = 0xB;
        r->poolFlags |= 0x80;
    }
    return r;
}

void f_InitializeTemplePropModel6C(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x6C) == 0) {
        actor->rotY = 0xACD;
        actor->rotZ = 0xC5C;
        actor->x = 0x224D;
        actor->y = -0x1580;
        actor->rotX = 0;
        actor->z = 0x325E;
    }
}

void f_RenderPropInsideInterior(Actor *actor) {
    if (g_InsideWeaponlessInterior == 0) {
        actor->state = 3;
        return;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_InitializeQuestPropModel2B(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2B) == 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_MarkActorVisible(void *arg0) {
    S8_AT(arg0, 1) = 1;
}

void f_InitializeSolidTempleProp(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x58) == 0) {
        actor->renderMode |= 4;
        (actor->parts[0])[0x3F] = 0x1E;
        actor->flags = 1;
        actor->radius = 0x78;
        actor->width = 0xF0;
        actor->heightOffset = 0x1C0;
        actor->height = 0x1C0;
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_QueueRenderOnly_80129374(void) {
    f_TestAndQueueActorForRender();
}

void f_PlaceTempleQuestProp(void *arg0) {
    S16_AT(arg0, 0x2E) = 0x40C9;
    S16_AT(arg0, 0x32) = -0xEB8;
    S16_AT(arg0, 0x36) = 0x10ED;
}

void f_InitializeCarriedTempleProp(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x57) == 0) {
        if (g_EventHolyPedestal == 0xFF) {
            actor->subState = 1;
            actor->x = 0x40C9;
            actor->y = -0xEB8;
            actor->z = 0x10ED;
        } else {
            actor->subState = 0;
        }
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}

void f_UpdateCarriedTempleProp(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    if (actor->subState == 0) {
        f_PositionActorFromModelParts(actor, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        if (D_800BFA30 & 1) {
            actor->x = 0x40C9;
            actor->y = -0xEB8;
            actor->z = 0x10ED;
            actor->subState++;
        }
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    f_TestAndQueueActorForRender(actor);
}

void f_SpawnWaterTempleQuestPropActorType12(s16 a0)
{
    Actor *r = f_AllocateActor(0, 0, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWaterTempleQuestPropActor;
        r->subtype = 0x12;
        r->unk60 = a0;
    }
}

typedef struct {
    u8 pad0[0x4E];
    s16 x4E;
    u8 pad50[6];
    s16 x56;
    u8 pad58[0x14];
    s16 x6C;
    s16 x6E;
    u8 pad70[0x4E];
    u8 xBE;
} T4814;
typedef struct {
    s16 pad0;
    s16 a;
    s16 pad4;
    s16 b;
    s16 pad8;
    s16 c;
} S13AE38;
/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor2(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 0xC);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}

void f_UpdateInsertedPanelPresentation(Actor *actor) {
    if (((s32) D_800BFA32 >> actor->unk60) & 1) {
        actor->state = 3;
        return;
    }
    actor->active = 1;
    f_UpdateUsedItemAttachmentPresentation(actor);
    actor->x = (u16) (actor->x + 0x20);
}

void f_InitializeTemplePropModel6B(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x6B) == 0) {
        actor->rotY = 0x4FC;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x54) = 0;
        S16_AT(actor, 0x40) = 0;
        S32_AT(actor, 0x10) = 0;
        if (*(u8 *)&g_EventCrystalPanelBlocksAHole == 0xFF) {
            actor->subState = 10;
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0xF6;
        }
    }
}

/* Allocates the companion actor used by the Round Cog gate sequence, configures it as Water Temple quest-prop
 * mode 0x14, links it back to the gate, and initializes its local position. */
u8 *f_SpawnRoundCogGateLinkedProp(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r->subtype = 0x14;
    r->callback = f_UpdateWaterTempleQuestPropActor;
    AS_VOIDP(r->linked) = a0;
    r->z = 0;
    r->x = 0;
    r->y = 0x140;
    return r;
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x6E) == 0) {
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
    }
}

void f_ShowQuestPropUntilStep11(void *arg0) {
    if (D_800BFA3A == 0xB) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    S8_AT(arg0, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor2(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x6D) == 0) {
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
    }
}

void f_ShowUnscaledModel(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
}

u8 *f_SpawnWaterTempleQuestPropActorType16(Actor *a0)
{
    Actor *r = f_AllocateActor(0, 0, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWaterTempleQuestPropActor;
        AS_VOIDP(r->linked) = a0;
        r->subtype = 0x16;
        r->poolFlags |= 0x80;
    }
    return r;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor3(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_801486EC, 5);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
}

void f_PositionQuestPropInHands(Actor *actor) {
    u8 *e;
    Tomba *tomba;

    actor->active = 1;
    switch (actor->subState) {
    case 0:
        tomba = g_Tomba;
        f_PositionActorFromModelParts(actor, 0, tomba->parts[7], tomba->parts[4], 0);
        break;
    case 1:
        e = actor->linked;
        actor->x = (S32_AT(PTR_AT(e, 0xD0), 0x2C) + S32_AT(PTR_AT(e, 0xDC), 0x2C)) / 2;
        actor->y = (S32_AT(PTR_AT(e, 0xD0), 0x30) + S32_AT(PTR_AT(e, 0xDC), 0x30)) / 2 - 0x28;
        actor->z = (S32_AT(PTR_AT(e, 0xD0), 0x34) + S32_AT(PTR_AT(e, 0xDC), 0x34)) / 2;
        break;
    case 2:
        break;
    }
}

void f_InitializeQuestPropModel6C(Actor *actor)
{
    if (D_800BFA42) {
        actor->state = 3;
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x6C);
    }
}

void f_InitializePedestalSparkles(void *arg0) {
    S8_AT(arg0, 0xB) = 0x20;
    M2C_FIELD(arg0, M2C_UNK **, 0x18) = &f_DrawPedestalSparkles;
    S16_AT(arg0, 0x2E) = 0x3053;
    S16_AT(arg0, 0x32) = -0x1116;
    S16_AT(arg0, 0x36) = 0x17C3;
    S16_AT(arg0, 0x84) = 0xC8;
    S16_AT(arg0, 0x80) = 0;
    S16_AT(arg0, 0x82) = 0;
    S16_AT(arg0, 0x86) = 0x190;
}

void f_UpdatePedestalSparkleSize(u8 *a)
{
    s32 s = a[5];
    a[1] = 1;
    switch (s) {
    case 0:
        if (D_800BFA3F & 0x80) {
            a[5] = s + 1;
            return;
        }
        if (*(s16 *)(a + 0x80) != 0) {
            *(s16 *)(a + 0x80) = (s16)(*(s16 *)(a + 0x80) - 1) - (*(s16 *)(a + 0x80) >> 2);
        }
        break;
    case 1:
        if (!(D_800BFA3F & 0x80)) {
            a[5] = 0;
            return;
        }
        if (*(s16 *)(a + 0x80) < 0x100) {
            *(s16 *)(a + 0x80) = (s16)(*(s16 *)(a + 0x80) + 1) + ((0x100 - *(s16 *)(a + 0x80)) >> 2);
        }
        break;
    }
}

void f_UpdateQuestPropLidOpening(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0xB2] != 0xFF) {
        return;
    }
    switch (actor->subState) {
    case 0:
        if (g[0x1E0] >= 0x1E) {
            actor->subState = 1;
            f_PlaySoundEffect(0x1A, 0x1B, 0);
        }
        break;
    case 1:
        *(s16 *)(actor->parts[1] + 8) -= 0x40;
        if (*(s16 *)(actor->parts[1] + 8) < -0x6FF) {
            actor->subState++;
            g[0x1E0] = 0x1F;
        }
        break;
    case 2:
        break;
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_InitializeInvisibleContactProp(void *arg0) {
    S8_AT(arg0, 0) = 1;
    S16_AT(arg0, 0x80) = 0x40;
    S16_AT(arg0, 0x82) = 0x80;
    S16_AT(arg0, 0x84) = 0x190;
    S16_AT(arg0, 0x86) = 0x320;
}

void f_ShowQuestPropUntilItemTaken(void *arg0) {
    if (g_EventFindAnotherReflector == 0xFF) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    S8_AT(arg0, 1) = 1;
    f_QueueClass4ActorForRender();
}

extern s16 g_TombaZ_s16_2;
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
/* GT3 batch with every vertex colour faded towards the far colour by dp. */
u32 *f_DrawDepthCuedGt3Batch(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *otz = (s32 *)0x1F800004;
    u32 c;
    u32 mode;
    s32 b;
    s32 d0, d1, d2;
    u32 *o;

    rgb = 0x34808080;
    T2_ldrgb(&rgb);
    /* One triangle = 9 words. */
    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        /* behind the camera or facing away: skip */
        if (*(s32 *)0x1F800000 >= 0) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz((s32 *)0x1F800000);
            if (*(s32 *)0x1F800000 > 0) {
                T2_stsxy3_gt3(p);
                /* off the screen: skip */
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    T2_stsz1(&D_1F800084);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C_s32);
                    mode = (c >> 24) & 3;
                    /* depth by the furthest corner, the nearest, or the average */
                    switch (mode) {
                    case 1:
                    case 3:
                        if (D_1F800084 > D_1F800088) {
                            b = D_1F80008C_s32;
                            if (b < D_1F800084) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_s32;
                            if (b < D_1F800088) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        if (D_1F800084 < D_1F800088) {
                            b = D_1F80008C_s32;
                            if (D_1F800084 < b) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_s32;
                            if (D_1F800088 < b) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    default:
                        T2_avsz3();
                        T2_stotz(otz);
                        break;
                    }
                    b = *otz >> 10;
                    *otz = (*otz >> b) + (b << 9);
                    /* on the ordering table */
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        /* how far each corner fades: the same for all (dp), or by its distance to Tomba */
                        if (dp != 0) {
                            d0 = d1 = d2 = dp;
                        } else {
                            d0 = f_ApproximateVectorLength3D(((s16 *)f)[8] - g_TombaX, ((s16 *)f)[9] - g_TombaY, ((s16 *)f)[10] - g_TombaZ_s16_2) * 2;
                            d1 = f_ApproximateVectorLength3D(((s16 *)f)[12] - g_TombaX, ((s16 *)f)[13] - g_TombaY, ((s16 *)f)[11] - g_TombaZ_s16_2) * 2;
                            d2 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[16] - g_TombaZ_s16_2) * 2;
                            if (d0 > 0x4000) {
                                d0 = 0x4000;
                            }
                            if (d1 > 0x4000) {
                                d1 = 0x4000;
                            }
                            if (d2 > 0x4000) {
                                d2 = 0x4000;
                            }
                        }
                        T2_lddp(d0);
                        T2_ldrgb(p->rgb0);
                        T2_dpcs();
                        T2_strgb(&p->rgb0);
                        T2_lddp(d1);
                        T2_ldrgb(p->rgb1);
                        T2_dpcs();
                        T2_strgb(&p->rgb1);
                        T2_lddp(d2);
                        T2_ldrgb(p->rgb2);
                        T2_dpcs();
                        T2_strgb(&p->rgb2);
                        /* link it */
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
extern void *g_UiPrimitiveCursor_voidPtr;
/* GT4 batch with every vertex colour faded towards the far colour by dp. */
u32 *f_DrawDepthCuedGt4Batch(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *otz = (s32 *)0x1F800004;
    u32 c;
    u32 w;
    u32 mode;
    s32 a, b, v;
    s32 d0, d1, d2, d3;
    u32 *o;

    rgb = 0x3C808080;
    T2_ldrgb(&rgb);
    /* One quad = 11 words: two colours, four texture words, vertices. */
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        /* behind the camera or facing away: skip */
        if (*(s32 *)0x1F800000 >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz((s32 *)0x1F800000);
            if (*(s32 *)0x1F800000 > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c & 0xF0F0F0;
                T2_rtps();
                p->rgb3 = (c << 4) & 0xF0F0F0;
                p->uv1 = f[3];
                T2_stflg((s32 *)0x1F800000);
                if (*(s32 *)0x1F800000 >= 0) {
                    T2_stsxy(&p->x3);
                    /* off the screen: skip */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        T2_stsz0(&D_1F800084);
                        /* bits 0-1 of the top byte of the second colour: depth by the furthest corner, the
                         * nearest, or the average */
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C_s32);
                        T2_stsz3(&D_1F800090_s32);
                        switch (mode & 3) {
                        case 1:
                        case 3:
                            {
                                s32 *p4 = &D_1F800084;
                                {
                                    s32 *p8 = &D_1F800088;
                                    a = (*p8);
                                }
                                if (a < *p4) {
                                    a = *p4;
                                }
                            }
                            b = D_1F800090_s32;
                            if (b < D_1F80008C_s32) {
                                b = D_1F80008C_s32;
                            }
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
                            {
                                s32 *p4 = &D_1F800084;
                                a = D_1F800088;
                                if (*p4 < a) {
                                    a = *p4;
                                }
                            }
                            b = D_1F800090_s32;
                            if (D_1F80008C_s32 < b) {
                                b = D_1F80008C_s32;
                            }
                            if (a < b) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        default: /* further away: coarser steps */
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        b = *otz >> 10;
                        *otz = (*otz >> b) + (b << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        /* on the ordering table */
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* how far each corner fades: the same for all (dp), or by its distance to Tomba */
                            if (dp != 0) {
                                d0 = d1 = d2 = d3 = dp;
                            } else {
                                d0 = f_ApproximateVectorLength3D(((s16 *)f)[10] - g_TombaX, ((s16 *)f)[11] - g_TombaY, ((s16 *)f)[12] - g_TombaZ) * 2;
                                d1 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[13] - g_TombaZ) * 2;
                                d2 = f_ApproximateVectorLength3D(((s16 *)f)[16] - g_TombaX, ((s16 *)f)[17] - g_TombaY, ((s16 *)f)[18] - g_TombaZ) * 2;
                                d3 = f_ApproximateVectorLength3D(((s16 *)f)[20] - g_TombaX, ((s16 *)f)[21] - g_TombaY, ((s16 *)f)[19] - g_TombaZ) * 2;
                                if (d0 > 0x4000) {
                                    d0 = 0x4000;
                                }
                                if (d1 > 0x4000) {
                                    d1 = 0x4000;
                                }
                                if (d2 > 0x4000) {
                                    d2 = 0x4000;
                                }
                                if (d3 > 0x4000) {
                                    d3 = 0x4000;
                                }
                            }
                            T2_lddp(d0);
                            T2_ldrgb(p->rgb0);
                            T2_dpcs();
                            T2_strgb(&p->rgb0);
                            T2_lddp(d1);
                            T2_ldrgb(p->rgb1);
                            T2_dpcs();
                            T2_strgb(&p->rgb1);
                            T2_lddp(d2);
                            T2_ldrgb(p->rgb2);
                            T2_dpcs();
                            T2_strgb(&p->rgb2);
                            T2_lddp(d3);
                            T2_ldrgb(p->rgb3);
                            T2_dpcs();
                            T2_strgb(&p->rgb3);
                            /* link it */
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
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

typedef struct {
    s16 x, y, w, h;
} RECT16;
/* Turns the palettes in a VRAM rectangle grey, 16 colours at a time. */
void f_ConvertVramRectToGrayscale(RECT16 *a) {
    RECT16 r;
    u16 buf[16];
    s32 i, j, k;
    u16 c;
    u16 g;
    s32 cr, cg, cb;

    r.w = 16;
    r.h = 1;
    for (i = 0; i < a->w; i += 16) {
        r.x = a->x + i;
        r.y = a->y;
        for (j = 0; j < a->h; j++) {
            StoreImage(&r, buf);
            DrawSync(0);
            for (k = 0; k < 16; k++) {
                c = buf[k];
                cg = c >> 5;
                cb = c >> 10;
                cr = c & 0x1F;
                g = cr * 77 + (cg & 0x1F) * 150 + (cb & 0x1F) * 29;
                g >>= 8;
                c &= 0x8000;
                if (g >= 32) {
                    g = 31;
                }
                buf[k] = c | (g << 10) | (g << 5) | g;
            }
            LoadImage(&r, buf);
            DrawSync(0);
            r.y++;
        }
    }
}

extern u8 g_EventMythicalTowerOfWisdom;
extern u8 D_80145A6C;
extern u8 D_80145A6D;
extern u16 D_80145A6E;
extern Mat g_ViewMatrix;
u32 *f_DrawWaterTempleOverlayGt3Batch();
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
    u32 *m_f;
    u32 w_f;

    if (a[6] == 0) {
        return;
    }
    gte_SetRotMatrix(&g_ViewMatrix);
    gte_SetTransMatrix(&g_ViewMatrix);
    i = (u16 *)(a + 0x10);
    if (g_TimeStopped) {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot = g_RenderOrderingTables;
        gte_ldfcdir(0, 0, 0);
        for (; i < end; i++) {
            m = tbl + *i;
            w = *m;
            f_DrawDepthCuedGt4Batch(f_DrawDepthCuedGt3Batch(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = g_RenderOrderingTables;
        for (; i < end; i++) {
            m_f = tbl + *i;
            w_f = *m_f;
            m_f = f_DrawWaterTempleOverlayGt3Batch(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            f_DrawWaterTempleOverlayGt4Batch(m_f, ot_f, w_f & 0xFF);
        }
    }
    D_80145A6C += 0x40;
    if (D_80145A6C >= 0xC0) {
        D_80145A6C = 0;
        D_80145A6D += 0x40;
        if (D_80145A6D >= 0xC0) {
            D_80145A6D = 0;
        }
    }
    D_80145A6E = D_80145A6C | (D_80145A6D << 8);
}

extern s16 g_TombaX_s16_3;
extern s16 *D_1F80028C;
/* Draws a model; while time is stopped, faded by its distance from Tomba. */
void f_DrawTimeStopAwareModelBatches(u32 *a0, void *a1)
{
    u32 *s1;
    s32 s0;
    u32 w;
    s16 *o;

    s1 = a0;
    a0 += 4;

    if (g_TimeStopped) {
        o = (s16 *)D_1F80028C;
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = f_ApproximateVectorLength3D(x - g_TombaX_s16_3, y - g_TombaY, z - g_TombaZ_s16_2) << 1; }
        gte_ldfcdir(0, 0, 0);
        w = *s1;
        f_DrawDepthCuedGt4Batch(f_DrawDepthCuedGt3Batch(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        w = *s1;
        f_DrawWaterTempleOverlayGt4Batch(f_DrawWaterTempleOverlayGt3Batch(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

extern S8 D_80145A70[];
/* Turns the area's palettes grey while time is stopped. */
void f_GrayOutAreaPalettesWhileTimeStopped(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 6; i++) {
            f_ConvertVramRectToGrayscale(&D_80145A70[i]);
        }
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
extern u16 *g_FileTableEntry19_u16Ptr;
extern u16 *g_FileTableEntry8;
void f_CollectMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    u16 *tb;
    u16 x;
    s32 k;
    s32 ang, r, dx, dz;
    u16 t;

    if (g_AreaSection < 9) {
        k = 0;
    } else if (g_AreaSection < 18) {
        k = 1;
    } else {
        k = 2;
    }
    switch (k) {
    case 0:
        *(u16 **)(a + 0xC) = g_FileTableEntry8;
        break;
    case 1:
        *(u16 **)(a + 0xC) = g_FileTableEntry8;
        break;
    case 2:
        *(u16 **)(a + 0xC) = g_FileTableEntry8;
        break;
    }
    c = &g_Camera_T2CamD0;
    tb = *(u16 **)(a + 0xC);
    x = tb[0];
    *(u16 *)(a + 8) = x;
    x = tb[1];
    MEMBER_AT(u16, a, 0xA) = x;
    D_800A3F90 = 0x3E80;
    t = c->ry;
    D_800A3F94 = 0x1C7;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v0.vx = c->x;
    v0.vy = c->y;
    r = rsin(ang);
    v1.vx = v0.vx + ((r * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    v0.vx -= (rsin(-(s16)c->ry) * 1600) >> 12;
    v0.vy -= (rcos(-(s16)c->ry) * 1600) >> 12;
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
static inline void tri_span_8012AEC0(u8 *a, s32 y, s32 l, s32 r) {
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
        for (y = y0; y < y1; y++) { tri_span_8012AEC0(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span_8012AEC0(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span_8012AEC0(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span_8012AEC0(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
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

extern u8 D_8014184C[];
extern u8 D_800BF9F3;
extern u8 D_80149D08[];
extern u8 g_EventWithTheNishikiBird;
extern u8 g_NishikiWingCutscene;
/* Multipart Nishiki bird lifecycle controlling tint, idle animation, nest progress, and the With the Nishiki
 * Bird completion interaction.\n\nEvent ownership atlas: completes 0x40 With the Nishiki Bird. */
void f_UpdateNishikiTempleBirdActor(u8 *a)
{
    u8 *g;
    s16 r;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x90), D_8014184C) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x94);
        a[0xB] = 0;
        a[4]++;
        /* there are two; the bits say which wing each one has */
        if (a[3] == 0) {
            a[0x5E] = D_800BF9F3 & 4;
        } else {
            a[0x5E] = (D_800BF9F3 >> 4) & 4;
        }
        if (a[0x5E] == 0) {
            f_SetActorRenderTint(a, 0x40, 0x80, 0x8A);
        } else {
            f_SetActorRenderTint(a, 0x8A, 0x60, 0x50);
        }
        *(s16 *)(a + 0x56) = 0x800;
        *(s16 *)(a + 0xBC) = 0x800;
        *(s16 *)(a + 0xBA) = 0x800;
        *(s16 *)(a + 0xB8) = 0x800;
        f_StartActorSkeletalAnimation(a, D_80149D08, 1);
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x40) = a[3] << 4;
        f_UpdateActorScaledOffsetModelTransforms(a);
        /* the first one starts the event when it has not been done */
        if (a[3] == 0 && g_EventWithTheNishikiBird != 0xFF) {
            a[5] = 1;
        }
        *(s16 *)(a + 0x62) = *(s16 *)(a + 0x32);
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        r = f_AdvanceActorSkeletalAnimation(a);
        *(s16 *)(a + 0x60) = r;
        /* 0 resting, 1 the event, 2 the scene of the nest */
        switch (a[5]) {
        case 0:
            /* step 10 of the scene: both get up */
            if (D_800BFA4E == 10) {
                a[5] = 2;
                a[6] = 0;
                *(s16 *)(a + 0x40) = rand() & 0xF;
                break;
            }
            switch (a[6]) {
            case 0:
                /* rest for a while, then a movement */
                if (--*(s16 *)(a + 0x40) > 0) {
                    break;
                }
                if (rand() & 1) {
                    f_StartActorSkeletalAnimationBlend(a, D_80149D08, 2, 2);
                    *(s16 *)(a + 0x40) = ((rand() >> 3) & 3) + 1;
                    a[6]++;
                } else {
                    *(s16 *)(a + 0x40) = rand() & 0xFF;
                }
                break;
            case 1:
                /* repeat it a few times */
                if (r == 1) {
                    if (--*(s16 *)(a + 0x40) > 0) {
                        break;
                    }
                    f_StartActorSkeletalAnimationBlend(a, D_80149D08, 1, 2);
                    *(s16 *)(a + 0x40) = rand() & 0xFF;
                    a[6] = 0;
                }
                break;
            }
            break;
        case 1:
            /* complete it, and give back the wing */
            if (g_ScriptedInteractionMode == 0) {
                g_NishikiWingCutscene = 0x81;
                f_UpdateEvent(0x40);
                a[5] = 0;
            }
            break;
        case 2:
            f_AdvanceActorSkeletalAnimation(a);
            /* bend */
            switch (a[6]) {
            case 0:
                if (--*(s16 *)(a + 0x40) > 0) {
                    break;
                }
                f_StartActorSkeletalAnimationBlend(a, D_80149D08, 0, 4);
                a[6]++;
                break;
            case 1: /* go down while the scene goes on */
                *(s16 *)(a + 0x32) -= 6;
                if (*(s16 *)(a + 0x32) <= *(s16 *)(a + 0x62) - 0x40) {
                    *(s16 *)(a + 0x32) = *(s16 *)(a + 0x62) - 0x40;
                }
                if (D_800BFA4E == 0xF) {
                    *(s16 *)(a + 0x40) = rand() & 0xF;
                    a[6]++;
                }
                break;
            case 2:
                if (--*(s16 *)(a + 0x40) > 0) {
                    break;
                }
                a[6]++;
                break;
            case 3: /* and up again */
                *(s16 *)(a + 0x32) += 6;
                if (*(s16 *)(a + 0x32) >= *(s16 *)(a + 0x62)) {
                    *(s16 *)(a + 0x32) = *(s16 *)(a + 0x62);
                    a[5] = 0;
                    a[6] = 0;
                    f_StartActorSkeletalAnimationBlend(a, D_80149D08, 1, 8);
                }
                break;
            }
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
extern Entry10 D_80145AA0[];
void f_UpdateLastEvilPigAccessActor();
/* Tests the descriptor's persistent pickup bit, then allocates and configures a Last Evil Pig access actor
 * from a 10-byte Water Temple table entry. Used by both the scene spawner and the raft-side NPC lifecycle. */
u8 *f_SpawnLastEvilPigAccessActorFromTable(Actor *actor, s32 i)
{
    Entry10 *t = D_80145AA0;
    Entry10 *e = &t[i];
    Actor *p;

    if (f_TestWorldOrOtherPickupCollectedBit(e->id, 1)) {
        return NULL;
    }
    p = f_AllocateActor(actor, 2, 2, 8);
    if (p != NULL) {
        p->callback = f_UpdateLastEvilPigAccessActor;
        p->behaviour = 0;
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
        p->zone = 0;
        return p;
    }
    return NULL;
}

extern u8 g_RedKeyItem;
static inline void EvilTalk(Actor *actor)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == actor->unk6A) {
        if (actor->poolFlags & 0x80) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
    } else if (!(actor->poolFlags & 0x80) && f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}
/* Interior-aware access actor using the shared grabbed-object lifecycle; its Red Key branch starts Capture
 * the Last Evil Pig.\n\nEvent ownership atlas: starts 0x38 A Red Treasure Chest. */
void f_UpdateLastEvilPigAccessActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeChestModel(actor, actor->subtype) != 0) {
            actor->radius = 0x40;
            actor->width = 0x80;
            actor->state = 1;
            actor->flags = 1;
            actor->heightOffset = 0x96;
            actor->height = 0x96;
            actor->animation = 0;
            actor->onGround = 0;
            actor->hitAngle = 0;
            actor->contactSide = 0;
            actor->behaviour = 1;
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            f_UpdateChestHitWait(actor);
            break;
        case 1:
            f_ShakeActorPart0(actor);
            break;
        case 2:
            f_UpdatePersistentChestOpeningAndSpawnDrop(actor);
            break;
        case 3:
            f_UpdateFallingChest(actor);
            break;
        case 4:
            f_BreakLandedChest(actor);
            break;
        }
        EvilTalk(actor);
        actor->onGround = 0;
        actor->contactSide = 0;
        break;
    case 2:
        switch (actor->subState) {
        case 0:
            break;
        case 1:
            if (actor->subtype == 0 && g_RedKeyItem == 0) {
                f_StartEvent(0x38);
            }
            break;
        case 2:
            f_CheckChestKeyAndStartOpening(actor);
            break;
        case 3:
            f_ShakeActorPart0(actor);
            break;
        case 4:
            break;
        }
        EvilTalk(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80145AAC[];
extern u8 D_8001B4DC[];
extern u8 D_800A3D18[];
extern u8 D_80145B34[];
extern u8 D_800A3CF0[];
extern u8 D_80145B24[];
/* A character of the temple who speaks to Tomba; when bit 0x40 of D_800BFA46 is set he goes to another
 * place. */
void f_UpdateTempleTinyMouse(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80145AAC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x8C);
        f_InitializeActorScript(actor, D_8001B4DC, D_800A3D18);
        actor->restAnimation = 5;
        S16_AT(actor, 0xB8) = 0x800;
        actor->flags = 9;
        S16_AT(actor, 0x80) = 0x5A;
        S16_AT(actor, 0x82) = 0xB4;
        S16_AT(actor, 0x84) = 0x50;
        S16_AT(actor, 0x86) = 0x90;
        S16_AT(actor, 0xBA) = 0x800;
        S16_AT(actor, 0xBC) = 0x800;
        /* where he is depends on that bit */
        if (!(D_800BFA46 & 0x40)) {
            actor->subtype = 0;
            actor->rotY = 0x800;
            f_SetActorAnimation(actor, 8, 0);
        } else {
            actor->rotY = 0x400;
            actor->x = 0x4661;
            actor->y = -0x1B34;
            actor->z = 0x10D0;
            f_SetActorAnimation(actor, 5, 0);
            actor->subtype = 1;
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0: /* waiting for it */
            switch (actor->subState) {
            case 0:
                f_TestAndQueueActorForRender(actor);
                if (D_800BFA46 & 0x40) {
                    f_LoadActorScript(actor, D_80145B34);
                    actor->scriptStatus = 2;
                    actor->subState++;
                }
                break;
            case 1: /* the way to the other place, with a script */
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subtype = 1;
                    actor->subState = 0;
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        case 1: /* there: he speaks to Tomba */
            switch (actor->subState) {
            case 0:
                f_TestAndQueueActorForRender(actor);
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 3);
                    f_LoadActorScript(actor, D_800A3CF0);
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState = 1;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    switch (actor->step) {
                    case 0: /* what he says */
                        actor->dialogue = 0x13;
                        f_LoadActorScript(actor, D_80145B24);
                        actor->scriptStatus = 2;
                        actor->step = 1;
                        break;
                    case 1:
                        actor->subState = 0;
                        break;
                    }
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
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

s32 f_UpdateTinyMouseLeaving(Actor *actor)
{
    s32 s = actor->subState;

    switch (s) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (D_800BFA46 & 0x40) {
            f_LoadActorScript(actor, D_80145B34);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subtype = 1;
            actor->subState = 0;
        }
        break;
    }
    return f_AdvanceActorAnimationAndStoreCompletion(actor);
}

void f_UpdateTinyMouseTalk(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_800A3CF0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0x13;
                f_LoadActorScript(actor, D_80145B24);
                actor->scriptStatus = 2;
                actor->step = 1;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80145BC0[];
extern u8 D_80145C50[];
extern u8 D_80145C88[];
extern u8 D_80145D08[];
extern u8 D_80145D50[];
/* Runs Nishiki nest reward mode 0 across the With the Nishiki Bird and Nishiki Bird Servants states. It
 * selects area/event-specific scripts, handles contact dialogue, and retires the terminal nest actor after
 * its final script. */
void f_RunNishikiBirdNestInteraction(Actor *actor)
{
    u8 *g;

    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x84] == 0xFF) {
            actor->subState = 1;
            g[1] = 0x12;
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
            if (g[0x84] == 0) {
                f_InitializeActorScript(actor, D_8001B4DC, D_80145BC0);
            } else {
                f_InitializeActorScript(actor, D_8001B4DC, D_80145C50);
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
            if (actor->hitAngle == 3) {
                actor->step = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            actor->step = 2;
            if (g_EventNishikiBirdServants == 0) {
                f_InitializeActorScript(actor, D_8001B4DC, D_80145C88);
            } else {
                f_InitializeActorScript(actor, D_8001B4DC, D_80145D08);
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
    case 2:
        switch (actor->step) {
        case 0:
            if (actor->hitAngle == 3) {
                actor->step = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            actor->step = 2;
            f_InitializeActorScript(actor, D_8001B4DC, D_80145D50);
            actor->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->state = 3;
            }
            break;
        }
        break;
    }
}

extern u8 D_80145EC0[];
extern u8 D_80145EE0[];
/* Runs the Nishiki servant interaction used by nest reward mode 1. Late dialogue counts the enabled Tomba 1
 * Dwarf, Witch, Yan, and Old Man event flags to select none, partial, or all-complete variants; returns true
 * when dialogue ends. */
s32 f_RunNishikiBirdServantInteraction(Actor *actor) {
    u8 *g;
    s32 n;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        actor->step = 2;
        g = (u8 *)&g_GameState;
        if (g[0x1DE] < 0x28) {
            f_InitializeActorScript(actor, D_8001B4DC, D_80145EC0);
        } else {
            f_InitializeActorScript(actor, D_8001B4DC, D_80145EE0);
            n = g[0x3C] != 0;
            if (g[0x3D] != 0) {
                n++;
            }
            if (g[0x3E] != 0) {
                n++;
            }
            if (g[0x3F] != 0) {
                n++;
            }
            switch (n) {
            case 0:
                actor->dialogue = 0x13;
                break;
            case 4:
                actor->dialogue = 0x15;
                break;
            default:
                actor->dialogue = 0x14;
                break;
            }
        }
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BFA48;
extern u8 D_80145E80[];
static inline s32 nest_step(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (D_800BFA4E >= 0x1E) {
            actor->step = 1;
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8001B4DC, D_80145E80);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Shared nest and attendant lifecycle selected by Nishiki progress, bird count, current area, and the Nishiki
 * bird events. */
void f_UpdateNishikiBirdNestActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80145AAC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x8C);
        actor->flags = 9;
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->heightOffset = 0x50;
        actor->height = 0x90;
        actor->scaleX = 0x800;
        actor->scaleY = 0x800;
        actor->scaleZ = 0x800;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        if (actor->subtype == 0) {
            st = (u8 *)&g_GameState;
            if (st[0x1DE] >= 3) {
                actor->subState = 2;
                actor->rotY = 0xD00;
                f_StartActorSkeletalAnimation(actor, D_8001B4DC, 6);
            } else {
                actor->subState = 0;
                if (st[1] == 0x10 || st[0x84] == 0xFF) {
                    actor->rotY = 0xF00;
                } else {
                    actor->rotY = 0x800;
                }
                f_StartActorSkeletalAnimation(actor, D_8001B4DC, 5);
            }
        } else {
            if (D_800BFA48 == 0) {
                f_SetActorPartModel(actor->parts[11], 0xF, 0xF);
                f_SetActorPartModel(actor->parts[12], 0xF, 0x10);
            } else if (D_800BFA48 == 1) {
                f_SetActorPartModel(actor->parts[11], 0xF, 0x13);
                f_SetActorPartModel(actor->parts[12], 0xF, 0x14);
            } else {
                f_SetActorPartModel(actor->parts[11], 0xF, 0x11);
                f_SetActorPartModel(actor->parts[12], 0xF, 0x12);
            }
            if (g_EventNishikiBirdServants != 0xFF) {
                actor->subState = 0;
            } else {
                actor->subState = 1;
                actor->x = 0x373D;
                actor->y = -0x22D0;
                actor->z = 0x1784;
            }
            actor->rotY = 0x800;
            f_StartActorSkeletalAnimation(actor, D_8001B4DC, 5);
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_RunNishikiBirdNestInteraction(actor);
            break;
        case 1:
            switch (actor->subState) {
            case 0:
                if (nest_step(actor)) {
                    actor->subState++;
                }
                break;
            case 1:
                f_RunNishikiBirdServantInteraction(actor);
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(actor);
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

s32 f_SpawnTempleQuestPropType5ScriptStep(Actor *actor) {
    f_SpawnWaterTempleQuestPropActorType5(actor);
    return 1;
}

s32 f_SelectNishikiDialogueScriptStep(u8 *p)
{
    if (D_800BFA48 == 0) {
        p[0x7A] = 1;
    } else if (D_800BFA48 == 1) {
        p[0x7A] = 2;
    } else {
        p[0x7A] = 3;
    }
    return 1;
}

extern s8 D_800E807E;
s32 f_StartNestCameraShakeScriptStep(void) {
    D_800E807E = 1;
    return 1;
}

s32 f_StopNestCameraShakeScriptStep(void) {
    D_800E807E = 0;
    return 1;
}

void f_UpdateNishikiServantTalk(Actor *actor)
{
    s32 s;
    s32 r;

    switch (actor->subState) {
    case 0:
        s = actor->step;
        switch (s) {
        case 0:
            if (D_800BFA4E < 30) {
                r = 0;
                goto done;
            }
            actor->step = 1;
            r = 0;
            goto done;
        case 1:
            actor->step = 2;
            f_InitializeActorScript(actor, D_8001B4DC, D_80145E80);
            actor->scriptStatus = s;
            break;
        case 2:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus != 0xFF) {
                r = 0;
                goto done;
            }
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            r = 1;
            goto done;
        default:
            r = 0;
            goto done;
        }
        r = 0;
    done:
        if (r) {
            actor->subState++;
        }
        break;
    case 1:
        f_RunNishikiBirdServantInteraction(actor);
        break;
    }
}

extern u8 D_8014159C[];
extern u8 D_80148790[];
extern u8 D_800A3D90_u8Array[];
extern u8 D_80145EF8[];
void f_AdvanceStarvingTravelerResponseScript(Actor *a);
void f_FinishStarvingTravelerInteraction(Actor *a);
/* Scripted traveler lifecycle selected by Forgotten Rucksack and Starving Traveler state, including the
 * Rucksack ownership branch and post-event dialogue. */
void f_UpdateStarvingTravelerActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x6C), D_8014159C) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80148790, D_800A3D90_u8Array);
        st = (u8 *)&g_GameState;
        if (st[0xA5] == 0xFF) {
            f_SetActorPartModel(actor->parts[0], 0x1B, 0xF);
            f_SetActorAnimation(actor, 0, 0);
            actor->behaviour = 5;
        } else {
            f_SetActorAnimation(actor, 0xB, 0);
            if (st[0xA4] == 0xFF) {
                if (st[0x296] != 0) {
                    actor->behaviour = 4;
                } else {
                    actor->behaviour = 3;
                }
            } else if (st[0xA4] != 0) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 0;
            }
        }
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x78;
        actor->height = 0xF0;
        actor->rotY = 0x6D2;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        if (g_TombaZone_s8Array == 0x27) {
            actor->subState = 3;
            f_LoadActorScript(actor, D_80145EF8);
            actor->scriptStatus = 1;
            actor->flags = 2;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_BeginStarvingTravelerInteraction(actor);
            break;
        case 1:
            f_AdvanceStarvingTravelerResponseScript(actor);
            break;
        case 2:
            f_UpdateStarvingTravelerMealReaction(actor);
            break;
        case 3:
            f_FinishStarvingTravelerInteraction(actor);
            break;
        }
        actor->hitAngle = 0;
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

extern s32 g_FileTableEntry14;
void f_UpdateTravelerFoodActor(Actor *actor)
{
    u8 *p = actor->linked;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0x1B, 0x10) != 0) {
            break;
        }
        AS_S32(actor->resource) = g_FileTableEntry14;
        *(s16 *)(actor->parts[0] + 0) -= 0x2D;
        *(s16 *)(actor->parts[0] + 4) += 0x28;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        actor->rotY = *(s16 *)(p + 0x56);
        actor->y = *(s16 *)(p + 0x32);
        actor->timer = 0;
    case 1:
        switch (actor->subState) {
        case 0:
            tomba = g_Tomba;
            S16_AT(actor, 0x2E) = *(s16 *)(tomba->parts[4] + 0x2C);
            actor->z = *(s16 *)(*(u8 * volatile *)((u8 *)&tomba->parts[4]) + 0x34);
            break;
        case 2:
            actor->rotY += 0x70;
            if (actor->rotY >= *(s16 *)(p + 0x56) + 0x1000) {
                actor->rotY = *(s16 *)(p + 0x56) + 0x1000;
            }
            actor->timer += 1;
        case 1:
            S16_AT(actor, 0x2E) = *(s16 *)(*(u8 **)(p + 0xDC) + 0x2C);
            actor->z = *(s16 *)(*(u8 **)(p + 0xDC) + 0x34);
            S16_AT(actor, 0x2E) -= (rcos(*(s16 *)(p + 0x56)) * actor->timer) >> 12;
            actor->z -= (-rsin(*(s16 *)(p + 0x56)) * actor->timer) >> 12;
            break;
        case 3:
            actor->state = 3;
            return;
        }
        if (p[1] != 0) {
            actor->active = 1;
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

extern s32 f_TrySelectStarvingTravelerMealItem();
extern u8 *f_SpawnAreaLinkedItemPickupActor();
/* Begins the Starving Traveler's contact or item-use interaction. In item-use mode it rejects blocked player
 * states, validates and records an accepted meal, spawns the held-item presentation actor, and pins Tomba at
 * the scripted interaction position before starting the shared dialogue preamble. */
void f_BeginStarvingTravelerInteraction(Actor *actor) {
    Tomba *tomba;
    u8 *s;
    Actor *e;
    switch (actor->hitAngle) {
    case 2:
        tomba = g_Tomba;
        if (AS_S16(tomba->appearanceFlags) & 0x8200) {
            return;
        }
        s = g_SceneState;
        if (s[2] != 1) {
            return;
        }
        if (f_TrySelectStarvingTravelerMealItem(actor) == 0) {
            return;
        }
        e = f_SpawnAreaLinkedItemPickupActor(actor, s[3]);
        PTR_AT(s, 0x3C) = e;
        if (e != NULL) {
            e->behaviour = 0;
        }
        tomba->x = 0x16C1;
        tomba->z = 0x307C;
    case 3:
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(actor, D_800A3D90_u8Array);
        actor->scriptStatus = 1;
        actor->subState = 1;
        break;
    }
}

extern void *D_801461F0[];
/* After the dialogue preamble finishes, loads the response script selected by the traveler's behavior state
 * and advances the interaction to its response phase. */
void f_AdvanceStarvingTravelerResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_801461F0[actor->behaviour]);
        actor->subState = 2;
        actor->step = 0;
        actor->scriptStatus = 1;
    }
}

/* Updates the Starving Traveler's scripted response. Accepted-food behavior keeps a six-frame cadence for the
 * eating sound while the response script is active; completed behavior states advance or hide the actor as
 * directed by the script. */
void f_UpdateStarvingTravelerMealReaction(u8 *a) {
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
        case 2:
        case 4:
            a[0x5E]++;
        default:
            a[5] = 0;
            break;
        }
    }
    if (a[0x5E] == 2) {
        switch (a[6]) {
        case 1:
            S16_AT(a, 0x42) = 6;
            a[6]++;
            break;
        case 2:
            if (--S16_AT(a, 0x42) <= 0) {
                S16_AT(a, 0x42) = 6;
                f_PlaySoundEffect(8, 6, -0x1E);
            }
            break;
        }
    }
}

/* Finishes a Starving Traveler response after its script completes, selects the appropriate idle animation,
 * plays the completion sound, and returns the actor to the ordinary interaction phase. */
void f_FinishStarvingTravelerInteraction(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        if (actor->step == 0) {
            if (actor->behaviour == 5) {
                f_SetActorAnimationIfChanged(actor, 0, 4);
            } else {
                f_SetActorAnimationIfChanged(actor, 0xB, 4);
            }
            f_PlaySoundEffect(3, 0, 0);
        }
        actor->subState = 0;
        actor->flags = 9;
    }
}

s32 f_SetTravelerFedModelScriptStep(void *arg0) {
    f_SetActorPartModel(S32_AT(arg0, 0xC0), 0x1B, 0xF);
    return 1;
}

extern u8 g_EventStarvingTraveler;
/* Validates the currently used item for the Starving Traveler. It accepts meal IDs 0x59-0x5C and 0x66-0x68,
 * stores the selected ID at actor +0x60, selects accepted-food behavior 2, and otherwise stores 0xFFFF and
 * returns false. */
s32 f_TrySelectStarvingTravelerMealItem(Actor *actor)
{
    u8 *g;
    if (g_EventStarvingTraveler == 0xFF) {
        return 0;
    }
    g = g_SceneState;
    actor->unk60 = g[3];
    switch (g[3]) {
    case 0x59 ... 0x5C:
    case 0x66 ... 0x68:
        actor->behaviour = 2;
        break;
    default:
        actor->unk60 = -1;
        return 0;
    }
    return 1;
}

extern u8 D_800BFB06;
s32 f_CheckTravelerQuestScriptStep(u8 *a)
{
    if (D_800BFB06 != 0) {
        a[0x5E] = 4;
        return 3;
    }
    return 2;
}

s32 f_GiveFoodToTravelerScriptStep(Actor *actor)
{
    if ((AS_S32(actor->unk14) = f_SpawnTravelerFood(actor)) != 0) {
        f_RemoveItemWithoutMessage(0x52, 1);
        return 1;
    }
    return 0;
}

s32 f_AdvanceTravelerFoodScriptStep(void *arg0) {
    void *temp_v1;

    if (S16_AT(arg0, 0x72) == 0) {
        U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    } else {
        temp_v1 = VOIDP_AT(arg0, 0x14);
        U8_AT(temp_v1, 5) = (u8) (U8_AT(temp_v1, 5) + 1);
    }
    return 1;
}

s32 f_ShowFoodGivenMessageScriptStep(void) {
    f_QueueItemMessage(0x52, 4);
    return 1;
}

s32 f_IsTombaNearTravelerScriptStep(void)
{
    Tomba *tomba = g_Tomba;

    if (tomba->onGround == 0x81 && g_TombaY >= -0x157C) {
        if (AS_S16(tomba->appearanceFlags) & 0x8200) {
            return 3;
        }
        return 2;
    }
    return 0;
}

void f_UpdateTravelerFoodActor();
u8 *f_SpawnTravelerFood(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 1, 3, 0x26);

    if (r != NULL) {
        r->callback = f_UpdateTravelerFoodActor;
    }
    return r;
}

void f_UpdateBirdEggActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x60) != 0) {
            break;
        }
        actor->radius = 0x7F;
        actor->width = 0xFE;
        actor->heightOffset = 0xBE;
        actor->height = 0x114;
        actor->renderKind = 0;
        actor->flags = 1;
        actor->onGround = 0;
        actor->zone = 0x2B;
        actor->state++;
        break;
    case 2:
        switch (actor->subState) {
        case 0:
        case 1:
            break;
        case 2:
            f_UpdateBirdEggState2_3(actor);
            actor->state = 3;
            return;
        case 3:
            actor->rotZ += 0x200;
            actor->y += 0x20;
            if (f_ResolveActorAreaPlanePosition(actor) == 0) {
                return;
            }
            if (actor->onGround != 0 || f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset))) {
                f_UpdateBirdEggState2_3(actor);
                actor->state = 3;
                return;
            }
            break;
        }
    case 1:
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateBirdEggState2_3(Actor *actor) {
    s32 temp_s1;

    temp_s1 = POS(actor);
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), temp_s1, 0x700, 0x18);
    f_PlaySoundEffect(0xC, 0, 0);
    actor->y = (u16) (actor->y + 0x64);
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), temp_s1, 0x800, -0x7FE8);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_SpawnWaterTempleMechanismActor(actor, 5) != 0) {
        g_GameState.pad1[0x1C7] += 1;
    }
}

/* Rare Crab pickup lifecycle. Collection grants item 0x3C, sets rare-creature progress bit 2, despawns the
 * grabbed pickup, and retires the actor. */
void f_UpdateRareCrabPickupActor(u8 *a) {
    s32 x, y, z;
    s16 v;
    s32 t;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        S32_AT(a, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_801486EC, 0xA);
        a[0xB] = 0x10;
        S16_AT(a, 0x80) = 0x20;
        S16_AT(a, 0x82) = 0x40;
        S16_AT(a, 0x84) = 0x30;
        a[0xD] = 0;
        S16_AT(a, 0x5C) = 0;
        S16_AT(a, 0x5A) = 0;
        a[0x47] = 0;
        a[0] = 1;
        S16_AT(a, 0x86) = 0x70;
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyTerrainProfileOrientationToActor(a);
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) break;
        switch (a[5]) {
        case 0:
            a[5] = 1;
            S16_AT(a, 0x44) = 0;
            S16_AT(a, 0x4E) = 0;
        case 1:
            S16_AT(a, 0x4E) += 0x20;
            S16_AT(a, 0x44) = (rcos(S16_AT(a, 0x4E)) * 12) >> 4;
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) * abs(S16_AT(a, 0x44));
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            S16_AT(a, 0x32) += 8;
            f_ResolveActorAreaPlanePosition(a);
            f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84)));
            if (S16_AT(a, 0x44) == 0) {
                S16_AT(a, 0x40) = 0x1E;
                a[5]++;
            }
            break;
        case 2:
            if (--S16_AT(a, 0x40) == -1) {
                a[5]--;
                a[0x47] = 1 - a[0x47];
            }
            break;
        }
        f_AdvanceActorTimedFrameSequence(a);
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) f_AdvanceActorTimedFrameSequence(a);
        t = a[5];
        if (t == 1) break;
        if (t == 0) break;
        if (t < 4) {
            f_AddItemWithMessage(0x3C, 1);
            f_DespawnGrabbedItem(a);
            g = (u8 *)&g_GameState;
            g[0x1D9] |= 4;
            a[4] = 3;
        }
        break;
        f_DestroyActor(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_FloatDroppedPickupOnWater(Actor *actor) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_s1;

    f_ResolveActorAreaPlanePosition();
    temp_s1 = actor->subState;
    switch (temp_s1) {                              /* irregular */
    case 0:
        temp_v0 = actor->y - 0xA;
        actor->y = temp_v0;
        if (actor->unk64 >= (s16) temp_v0) {
            actor->y = (u16) actor->unk64;
            actor->subState = 2U;
            return;
        }
        return;
    case 1:
        temp_v0_2 = actor->y + 0xA;
        actor->y = temp_v0_2;
        if ((s16) temp_v0_2 >= actor->unk64) {
            actor->y = (u16) actor->unk64;
            actor->subState = 2U;
            return;
        }
        if ((actor->onGround != 0) || (f_ProbeActorTerrainAlongFacing(actor, 0, 0x1E) == temp_s1)) {
            actor->subState = 3U;
            return;
        }
        break;
    case 2:
        if (actor->velY == 0) {
            f_SpawnRippleEffect(POS(actor), -0xA, 0x14, 0x64);
        }
        actor->y = (u16) ((u16) actor->unk64 + (rsin(actor->velY) >> 7));
        actor->velY = (s16) (((u16) actor->velY + 0x40) & 0xFFF);
        break;
    }
}

extern u8 g_PigBallMinifiedPig;
void f_UpdateTemplePigDroppedPickup(u8 *a) {
    s32 s = a[4];
    switch (s) {
    case 0:
        a[4] = 1;
        *(s32 *)(a + 0x3C) = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        S16_AT(a, 0x5C) = 0;
        a[0x5E] = 1;
        a[3] = 5;
        f_StartActorTimedFrameSequence(a, D_801486EC, 0);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        S16_AT(a, 0x80) = 0x1E;
        S16_AT(a, 0x82) = 0x3C;
        S16_AT(a, 0x84) = 0x3C;
        a[0] = 1;
        S16_AT(a, 0x86) = 0x5A;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x60) = 0;
        f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
        S16_AT(a, 0x64) = g_GroundHeight;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x64)) {
            a[5] = 1;
        }
        break;
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        f_FloatDroppedPickupOnWater(a);
        f_TestAndQueueActorForRender(a);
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
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3: {
            u8 *g = (u8 *)&g_GameState;
            g[0x164] = 0;
            g[0xC6] |= 0x20;
            f_AddItemWithMessage(0x44, 1);
            f_DespawnGrabbedItem(a);
            a[4] = 3;
            break;
        }
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 f_ProjectProbeWithinTerrainCell();
extern u16 *D_1F8001E0_u16Ptr;
extern s16 *D_1F8001EC;
extern s16 *D_1F8001D8;
extern u8 *D_1F8001DC;
extern u8 *D_1F8001E8;
extern s16 D_1F8001BE;
extern s16 D_1F8001C2;
s32 f_FindCeilingAbovePoint(void)
{
    s32 none = 1;
    s16 k = f_ProjectProbeWithinTerrainCell();
    s32 i;
    u16 n;
    u16 save;

    D_1F8001EC = D_1F8001D8 + D_1F8001E0_u16Ptr[1] * 4;
    n = D_1F8001E0_u16Ptr[2];
    for (i = 0; i < n; i++) {
        if ((D_1F8001EC[0] & 1) && (D_1F8001EC[0] & 0xF00) == 0x100) {
            if (*D_1F8001E0_u16Ptr & 8) {
                g_GroundHeight = D_1F8001EC[1] + ((D_1F8001EC[2] * D_1F8001C2) >> 6);
            } else {
                g_GroundHeight = D_1F8001EC[1] + (D_1F8001EC[2] * (D_1F8001C2 - k)) / (s16)(k ^ 0x3F);
            }
            if ((s16)g_GroundHeight + 300 < D_1F8001BE) {
                if (none) {
                    g_GroundFlags = D_1F8001EC[0];
                    D_1F8001E8 = D_1F8001DC + (u16)D_1F8001EC[3] * 3;
                    return 1;
                }
                g_GroundHeight = save;
                return 1;
            }
            save = g_GroundHeight;
            none = 0;
            g_GroundFlags = D_1F8001EC[0];
            D_1F8001E8 = D_1F8001DC + (u16)D_1F8001EC[3] * 3;
        }
        D_1F8001EC += 4;
    }
    if (none) {
        g_GroundFlags = 0;
        g_GroundHeight = 0;
        return 0;
    }
    return 1;
}

extern s16 D_1F8001BC;
extern s16 D_1F8001BE_s16;
extern s16 D_1F8001C0;
extern u8 *D_1F8001E0;
/* Puts the actor on its track and reads the slope of the surface at height y into g_GroundYaw and
 * g_GroundPitch. Returns 0 when there is none. */
s32 f_ResolveAreaPlaneSurfaceAnglesAtHeight(Actor *actor, s16 y) {
    u8 *p;
    s8 h;
    s32 x;
    s32 z;

    if (g_TimeStopped != 0) {
        return 0;
    }
    D_1F8001BC = actor->x;
    D_1F8001BE_s16 = y;
    D_1F8001C0 = actor->z;
    do {
        f_ProjectActorOntoAreaPlane(actor);
        f_SelectAreaPlaneCollisionTables(actor->zone);
        if (f_FindAreaPlaneCollisionCell() == 0) {
            return 0;
        }
        if (!(*(u16 *)D_1F8001E0 & 0x4000)) {
            break;
        }
        actor->zone = *D_1F8001E0;
    } while (*(u16 *)D_1F8001E0 & 0x4000);
    if (f_FindCeilingAbovePoint() == 0) {
        return 0;
    }
    p = D_1F8001E8;
    {
        s16 hh = (s8)p[1];
        z = (s8)p[2];
        x = (s8)p[0];
        g_GroundYaw_u16_2 = -ratan2(z, x) & 0xFFF;
        g_GroundPitch_u16 = ratan2(hh, (s16)SquareRoot0(x * x + z * z));
    }
    return 1;
}

s32 f_IsPlaneVisibleFromTomba(u8 c)
{
    s32 r;
    s32 t;

    if (g_AreaSection < 9) {
        r = 0;
    } else if (g_AreaSection < 0x10) {
        return 1;
    } else if (g_AreaSection < 0x15) {
        r = 2;
    } else {
        return 1;
    }
    switch (r) {
    case 0:
        if (c == 7) {
            if (g_TombaX_s8Array < 0x1D4C) {
                goto zero;
            }
            t = g_TombaX_s8Array < 0x2AF9;
        chk1:
            if (t) {
                goto one;
            }
        zero:
            return 0;
        }
        if (c < 0xB) {
            t = g_TombaZone_s8Array < 0xB;
            goto chk1;
        }
        if (g_TombaZone_s8Array >= 0xB) {
            goto one;
        }
        if (g_TombaZone_s8Array == 7) {
            goto one;
        }
        goto zero;
    case 2:
        switch (c) {
        case 0x14:
        case 0x16:
        case 0x17:
            t = g_TombaX_s8Array < 0x32C8;
        chk0:
            if (!t) {
                goto one;
            }
            goto zero;
        case 0x15:
        case 0x18:
        case 0x19:
            t = g_TombaY < -0x1C1F;
            goto chk1;
        case 0x1A:
        case 0x1B:
            t = g_TombaZone_s8Array < 0x1A;
            goto chk0;
        case 0x1C:
        case 0x1D:
            t = g_TombaY < -0x18FF;
            goto chk1;
        case 0x1F:
            if ((u32)(g_TombaZone_s8Array - 0x1C) < 2) {
                goto one;
            }
            if (g_TombaZone_s8Array == 0x23) {
                goto one;
            }
            goto zero;
        case 0x1E:
        case 0x21:
        case 0x22:
        case 0x23:
            if (g_TombaZone_s8Array < 0x1C) {
                return 0;
            }
        }
    }
one:
    return 1;
}

s32 f_QueueRenderIfPlaneVisible(Actor *actor)
{
    if (f_IsPlaneVisibleFromTomba(actor->zone) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(actor);
}

void f_UpdateTemplePigDroppedPickup();
/* Spawns the temporary Pig Ball pickup at the source actor when Ball to the Pigs bit 0x02 is clear and no Pig
 * Ball actor is already active. Returns nonzero after a successful spawn. */
s32 f_SpawnPigBallPickup(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    Actor *e;

    if (g[0xC6] & 0x20) {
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
    e->callback = f_UpdateTemplePigDroppedPickup;
    e->x = actor->x;
    e->y = actor->y;
    e->z = actor->z;
    e->zone = actor->zone;
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, POS(e), -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

extern s32 g_FileTableEntry22;
void f_DrawEnemyShot();
/* Something thrown by an enemy (f_SpawnEnemyShotActor makes it): kind 0 is a solid thing that flies straight on, 1 to 3
 * are balls with an effect that fall, each one lower than the last. */
void f_UpdateEnemyShotActor(Actor *actor)
{
    u8 *c = (u8 *)&actor->unk60;
    s32 unused[2];

    switch (actor->state) {
    case 0: /* set up */
        actor->flags = 1;
        if (actor->subtype != 0) {
            actor->radius = 0x19;
            actor->width = 0x32;
            actor->height = 0x32;
            actor->renderKind = 0x20;
            VOIDP_AT(actor, 0x18) = f_DrawEnemyShot;
            actor->heightOffset = 0x19;
            U8_AT(actor, 0x60) = 0;
            actor->timer2 = 0x1E;
        } else {
            if (f_InitializeSinglePartActorModel(actor, 0x15, 3) != 0) {
                break;
            }
            AS_S32(actor->resource) = g_FileTableEntry22;
            *(s16 *)(actor->parts[0] + 0) -= 0x32;
            actor->radius = 0x32;
            actor->width = 0x64;
            actor->heightOffset = 0xF;
            actor->height = 0x37;
        }
        actor->rotX = 0;
        /* how fast and how much it falls */
        switch (actor->subtype) {
        case 0:
            actor->rotZ = 0xEFA;
            actor->speed = 0x2D00;
            actor->velY = 0;
            actor->unk50 = 0;
            break;
        case 1:
            actor->speed = 0x2F00;
            actor->velY = -0xE4;
            actor->unk50 = 0x10;
            break;
        case 2:
            actor->speed = 0x2F00;
            actor->velY = -0x2AA;
            actor->unk50 = 0x30;
            break;
        case 3:
            actor->speed = 0x2F00;
            actor->velY = -0x554;
            actor->unk50 = 0x50;
            break;
        }
        actor->velX = rcos(actor->rotY) >> 4;
        actor->velZ = -rsin(actor->rotY) >> 4;
        actor->hitAngle = 0;
        actor->state = 1;
    case 1:
        /* stopped while a scene runs */
        if (g_ScriptedInteractionMode != 0) {
            f_TestAndQueueActorForRender(actor);
            break;
        }
        /* or for some frames after a blow */
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
            f_TestAndQueueActorForRender(actor);
            break;
        }
        /* the balls fall */
        if (actor->subtype != 0) {
            actor->velY += actor->unk50;
            actor->y += actor->velY >> 4;
            actor->rotZ = actor->velY >> 1;
        }
        POS_X(actor) += actor->speed * actor->velX;
        POS_Z(actor) += actor->speed * actor->velZ;
        /* out of view: gone */
        if (f_TestAndQueueActorForRender(actor) == 0) {
            actor->flags = 2;
            actor->state = 3;
            break;
        }
        f_ResolveActorAreaPlanePosition(actor);
        /* a wall */
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) != 0) {
            actor->flags = 2;
            actor->state = 3;
            if (actor->subtype != 0) {
                f_SpawnMovingTransientEffectAtFixedPosition(0x906, POS(actor), -0x1E, (u8 *)&actor->rotX);
                f_PlaySoundEffect(0x88, 0x19, -0x32);
            }
            break;
        }
        /* the ball's picture */
        if (actor->subtype != 0) {
            c[0] += 0x28;
            if (c[0] >= 0xF0) {
                c[0] = 0;
            }
        } else {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2: /* it has hit something */
        actor->flags = 2;
        actor->state = 3;
        if (actor->subtype != 0) {
            f_SpawnMovingTransientEffectAtFixedPosition(0x906, POS(actor), -0x1E, (u8 *)&actor->rotX);
            f_PlaySoundEffect(0x88, 0x19, -0x32);
        }
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 *f_AllocateActorRecordByType(s32, s32, s32);
void f_UpdateEnemyShotActor(Actor *a);
u8 *f_SpawnEnemyShotActor(s16 kind, Actor *owner, u16 *pos)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = f_UpdateEnemyShotActor;
    *(u8 **)(p + 0x10) = owner;
    p[2] = 0x5B;
    p[3] = kind;
    p[0x2A] = owner->zone;
    *(s16 *)(p + 0x2E) = pos[0];
    *(s16 *)(p + 0x32) = pos[1];
    *(s16 *)(p + 0x36) = pos[2];
    *(s16 *)(p + 0x56) = owner->rotY;
    return p;
}

extern u16 g_FrameCounter_u16_3;
extern u16 g_CameraYaw_u16_3;
void f_UpdateGeyserState1(Actor *actor)
{
    u8 *s = (u8 *)&actor->unk60;
    s16 d;

    U8_AT(actor, 0x60) += 0x40;
    if (U8_AT(actor, 0x60) >= 0xC0) {
        U8_AT(actor, 0x60) = 0;
        s[1] += 0x40;
        if (s[1] >= 0xC0) {
            s[1] = 0;
        }
    }
    if (g_FrameCounter_u16_3 & 1) {
        s[2]++;
        if (s[2] >= 6) {
            s[2] = 0;
        }
    }
    s[3]++;
    if (s[3] >= 9) {
        s[3] = 0;
    }
    if (actor->onGround & 0x80) {
        U16_AT(s, 4) += (S16_AT(s, 6) - S16_AT(s, 4)) >> 3;
    } else if ((s8)actor->onGround >= 2) {
        U16_AT(s, 4) += (S16_AT(s, 6) - S16_AT(s, 4)) >> 3;
    } else {
        U16_AT(s, 4) += (S16_AT(s, 6) - S16_AT(s, 4)) >> 4;
    }
    actor->heightOffset = U16_AT(s, 4) + 0x40;
    S16_AT(actor, 0x86) = U16_AT(s, 4) + 0x1D0;
    S16_AT(actor, 0x54) = 0;
    actor->rotY = -g_CameraYaw_u16_3;
    actor->rotZ = 0;
}

extern s32 SquareRoot0(s32);
void f_UpdateGeyserHeight(u8 *a)
{
    u8 *s = a + 0x60;
    Tomba *tomba;
    s16 dx, dz;

    switch (a[7]) {
    case 0:
        tomba = g_Tomba;
        dx = tomba->x - U16_AT(a, 0x2E);
        dz = tomba->z - U16_AT(a, 0x36);
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= tomba->radius &&
            (u16)(tomba->y - U16_AT(a, 0x32) + 600 + (tomba->heightOffset + U16_AT(a, 0x84))) <= tomba->height + S16_AT(a, 0x86) + 600) {
            a[0x29] = 0x80;
        }
        if (a[0x29] != 0) {
            S16_AT(a, 0x40) = 30;
            a[7]++;
            if (a[0x29] & 0x80) {
                if (a[3] < 3) {
                    S16_AT(s, 6) = 600;
                } else {
                    S16_AT(s, 6) = 700;
                }
            } else if (a[0x29] == 1) {
                S16_AT(s, 6) = 300;
            } else {
                S16_AT(s, 6) = 0;
            }
        } else if ((g_FrameCounter_u16 + a[3] * 4) & 0x10) {
            S16_AT(s, 6) = 150;
        } else {
            S16_AT(s, 6) = 200;
        }
        break;
    case 1:
        if ((s8)a[0x29] >= 2) {
            S16_AT(s, 6) = 0;
            S16_AT(a, 0x40) = 40;
            a[7]++;
        } else if (--S16_AT(a, 0x40) == 0) {
            a[0x29] = 0;
            a[7]--;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[0x29] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern u8 D_80146208[];
void f_DrawGeyserColumn();
void f_UpdateGeyserActor(u8 *a)
{
    u8 *w = a + 0x60;

    switch (a[4]) {
    case 0:
        if (a[3] < 3 && (D_800BFA42 & 0x80)) {
            a[4] = 3;
            break;
        }
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = f_DrawGeyserColumn;
        S16_AT(w, 4) = 0xC8;
        S16_AT(w, 6) = 0xC8;
        w[0] = 0;
        w[1] = 0;
        w[2] = 0;
        w[3] = 0;
        S16_AT(w, 8) = 0;
        S16_AT(a, 0x80) = 0x46;
        S16_AT(a, 0x82) = 0x8C;
        S16_AT(a, 0x84) = U16_AT(w, 4) + 0x40;
        S16_AT(a, 0x86) = U16_AT(w, 4) + 0x1D0;
        a[0] = 1;
        a[4] = 1;
        a[0x29] = 0;
        S16_AT(a, 0x44) = 0;
        f_SpawnGeyserTopPlatform(a);
        a[0x2A] = D_80146208[a[3]];
        break;
    case 1:
        if (a[3] < 3) {
            switch (a[5]) {
            case 0:
                if (D_800BFA42 == 0) {
                    f_UpdateGeyserHeight(a);
                } else {
                    a[0x29] = 0;
                    a[5]++;
                }
                break;
            case 1:
                f_UpdateGeyserHeight(a);
                if ((a[3] + 1) * 2 == D_800BFA42) {
                    a[4] = 2;
                    a[5] = 0;
                    a[0x29] = 2;
                }
                break;
            }
        } else {
            f_UpdateGeyserHeight(a);
        }
        f_UpdateGeyserState1(a);
        f_QueueRenderIfPlaneVisible(a);
        break;
    case 2:
        switch (a[5]) {
        case 0:
            S16_AT(w, 8) += 0x199;
            if (S16_AT(w, 8) >= 0x1000) {
                S16_AT(a, 0x40) = 0x14;
                a[5]++;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                D_800BFA42 = a[3] * 2 + 4;
                if (a[3] == 2) {
                    S16_AT(a, 0x40) = 0x14;
                    a[5]++;
                } else {
                    a[4] = 3;
                }
            }
            break;
        case 2:
            if (--S16_AT(a, 0x40) == 0) {
                D_800BFA42 = 0x80;
                a[4] = 3;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 f_TestTombaOnGeyser(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s16 dx, dz;
    dx = tomba->x - S16_AT(a, 0x2E);
    dz = tomba->z - S16_AT(a, 0x36);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius) {
        return 0;
    }
    if ((u16)(tomba->y - S16_AT(a, 0x32) + 0x258 + (tomba->heightOffset + S16_AT(a, 0x84))) > tomba->height + S16_AT(a, 0x86) + 0x258) {
        return 0;
    }
    a[0x29] = 0x80;
    return 1;
}

void f_UpdateGeyserByPuzzleStep(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BFA42 != 0) {
            actor->onGround = 0;
            actor->subState = (u8) (actor->subState + 1);
            return;
        }
        f_UpdateGeyserHeight(actor);
        return;
    case 1:
        f_UpdateGeyserHeight(actor);
        if (((actor->subtype + 1) * 2) == D_800BFA42) {
            actor->state = 2;
            actor->subState = 0U;
            actor->onGround = 2;
        }
        return;
    }
}

typedef struct { s32 pad[3]; s32 ch[8]; } Par_eec8;
extern u8 D_800E7FC5;
/* Something carried by the stream once Sink the White Platform is done: it slides along, tips over the edge,
 * falls and floats up again; kind 1 starts lower down. */
void f_UpdateFloatingLogActor(Actor *actor) {
    s32 t;
    s32 r;
    u16 tt;

    switch (actor->state) {
    case 0: /* each kind has its own start and its own edge */
        f_InitializeSinglePartActorModel(actor, 0xC, 0x6A);
        U16_AT(actor->parts[0], 2) -= 0x46;
        actor->radius = 0x96;
        actor->width = 0x12C;
        actor->heightOffset = 0x46;
        actor->height = 0x8C;
        actor->state++;
        if (actor->subtype == 0) {
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 5;
            actor->x = 0x24BA;
            actor->y = -0x24C4;
            actor->z = 0x22A4;
            actor->zone = 0x1C;
            actor->rotY = 0x2D2;
            /* a slow one and a fast one (unk47) */
            if (actor->unk47 == 0) {
                actor->speed = 0xE00;
            } else {
                s32 k = 0x1800;
                actor->speed = k;
            }
            actor->unk7C = -0x1C40;
            actor->unk7E = 0x25EC;
            actor->animation = 1;
            actor->mirrored = 0;
            actor->flags = 2;
        } else {
            actor->x = 0x3318;
            actor->y = -0x1380;
            actor->z = 0x10B4;
            actor->zone = 0x23;
            actor->rotY = 0x12E;
            if (actor->unk47 == 0) {
                actor->speed = -0xE00;
            } else {
                s32 k = -0x1800;
                actor->speed = k;
            }
            actor->mirrored = 1;
            actor->unk7C = -0xC00;
            actor->unk7E = 0x1F54;
            actor->animation = 0;
            actor->flags = 1;
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->velX = rcos(actor->rotY) >> 4;
        actor->velY = 0;
        actor->velZ = -rsin(actor->rotY) >> 4;
        actor->unk50 = 0;
        S16_AT(actor, 0x7A) = actor->y;
        break;
    case 1:
        f_QueueRenderLogIfVisible(actor);
        /* stops while an item is used or a scene runs */
        if (g_UsingItem != 0) {
            return;
        }
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        /* sliding, 1 tipping over, 2 falling, 3 under the water, 4-5 coming up */
        switch (actor->subState) {
        case 0: /* a splash now and then, and move */
            f_FloatLogOnWater(actor, 0x32, 0xC8);
            POS_X(actor) += actor->velX * actor->speed;
            POS_Y(actor) += actor->velY * actor->speed;
            POS_Z(actor) += actor->velZ * actor->speed;
            actor->y += 8;
            /* the edge (unk7E) */
            if (actor->subtype == 0) {
                if (actor->x >= actor->unk7E) {
                    actor->x = actor->unk7E;
                    actor->velY = 0;
                    actor->unk52 = 0x40;
                    actor->subState++;
                    break;
                }
            } else {
                if (actor->x <= actor->unk7E) {
                    actor->x = actor->unk7E;
                    actor->velY = 0;
                    actor->unk52 = -0x40;
                    actor->subState++;
                    break;
                }
            }
            /* follow the slope of the ground */
            if (actor->animation != 0) {
                break;
            }
            f_ResolveActorAreaPlanePosition(actor);
            f_ResolveAreaPlaneSurfaceAnglesAtHeight(actor, actor->y);
            if (S16_AT(actor, 0x7A) >= g_GroundHeight_s16 - 0x1F4) {
                S16_AT(actor, 0x7A) = g_GroundHeight_s16;
                f_ApplyTerrainProfileOrientationToActor(actor);
                {
                    u16 x = g_GroundYaw_u16_2;
                    u16 y = g_GroundPitch;
                    actor->unk60 = x;
                    actor->rotY = x;
                    actor->unk62 = y;
                }
            }
            if (actor->rotZ < g_GroundPitch) {
                actor->rotZ += 0x20;
                if (actor->rotZ >= g_GroundPitch) {
                    actor->rotZ = g_GroundPitch;
                }
            } else if (g_GroundPitch < actor->rotZ) {
                actor->rotZ -= 0x20;
                if (g_GroundPitch >= actor->rotZ) {
                    actor->rotZ = g_GroundPitch;
                }
            }
            break;
        case 1: /* turn until it points down */
            actor->rotZ += actor->unk52;
            if (actor->subtype == 0) {
                if (actor->rotZ >= 0x400) {
                    actor->rotZ = 0x400;
                    actor->flags = 2;
                    actor->subState++;
                    break;
                }
            } else {
                if (actor->rotZ < -0x3FF) {
                    actor->rotZ = -0x400;
                    actor->flags = 2;
                    actor->subState++;
                    break;
                }
            }
        case 2: /* fall */
            actor->velY += 0x200;
            if (actor->velY >= 0x2800) {
                actor->velY = 0x2800;
            }
            actor->y += actor->velY >> 8;
            /* into the water */
            if (actor->y >= actor->unk7C - 0x96) {
                if (actor->subtype == 0) {
                    f_SpawnLogSplash(actor, 0xA);
                    if (actor->animation == 0) {
                        actor->unk7C += 0x140;
                    }
                }
                actor->subState = 3;
            }
            break;
        case 3:
            actor->y += actor->velY >> 8;
            /* the first fall: go on; the second one: the end */
            if (actor->y >= actor->unk7C) {
                if (actor->animation != 0) {
                    actor->animation = 0;
                    actor->subState++;
                } else {
                    actor->state = 3;
                }
            }
            break;
        case 4: /* coming up */
            if (actor->velY <= 0) {
                actor->flags = 1;
                actor->renderMode = 0;
                actor->subState++;
                actor->parts[0][0x3F] = 0;
            }
        case 5:
            actor->velY -= 0x200;
            if (actor->velY < -0x1FFF) {
                actor->velY = -0x2000;
            }
            actor->rotZ -= actor->unk52;
            if (actor->rotZ < -0xFF) {
                actor->rotZ = -0x100;
            }
            actor->y += actor->velY >> 8;
            POS_X(actor) += (actor->velX * actor->speed) >> 1;
            POS_Z(actor) += (actor->velZ * actor->speed) >> 1;
            f_ResolveActorAreaPlanePosition(actor);
            /* on the surface: the second half, up to another edge */
            if (actor->y <= actor->unk7C) {
                actor->y = actor->unk7C;
                tt = actor->unk7C;
                do {
                actor->unk7C = -0x1380;
                actor->unk7E = 0x32C8;
                actor->velY = 0;
                actor->unk50 = 0;
                actor->subState = 0;
                } while (0);
                S16_AT(actor, 0x7A) = tt;
            }
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2: /* taken or hit */
        f_TestAndQueueActorForRender(actor);
        if (actor->subState == 1) {
            /* the broken model, when the actor that has it says so */
            if (actor->step == 0 && D_800E7FC5 != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x69);
                actor->step++;
            }
        } else {
            /* thrown away */
            f_UpdateFloatingLogHit(actor);
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3: /* free its place in the actor that launches them */
        ((Par_eec8 *)AS_PTR(actor->linked))->ch[actor->behaviour] = 0;
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateFloatingLogHit(Actor *actor) {
    s32 g;
    s32 r;
    s32 t;
    switch (actor->step) {
    case 0:
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x69);
        if (actor->mirrored == 0) {
            t = AS_U16(actor->unk60);
        } else {
            t = AS_U16(actor->unk60) + 0x800;
        }
        g = (s16)t;
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, g, 0) != 0) {
            actor->velX = -rcos(g) >> 4;
            actor->velZ = rsin(g) >> 4;
        } else {
            actor->velX = rcos(g) >> 4;
            actor->velZ = -rsin(g) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        actor->timer = 0x14;
        actor->flags = 2;
        actor->step++;
        break;
    case 1:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        actor->rotZ += 0x180;
        f_ResolveActorAreaPlanePosition(actor);
        if (actor->timer != 0) {
            actor->timer--;
        } else {
            r = (s16)f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x5A, 0x5A);
            if (r != 0) {
                if (r != -1 || (g_GroundFlags & 0xF00) != 0x700) {
                    if (actor->active != 0) {
                        f_PlaySoundEffect(0x1B, 0, 0);
                        f_SpawnActorImpactEffectPair(POS(actor));
                    }
                }
                actor->state = 3;
                break;
            }
        }
        actor->velY += 0x30;
        if (actor->velY > 0x1000) {
            actor->velY = 0x1000;
        }
        break;
    }
}

extern u8 g_EventSinkTheWhitePlatform;
extern u8 D_80146210[];
/* f_SpawnFloatingLog, inlined */
static inline u8 *fcd8_inl(Actor *a0, u8 a1)
{
    extern void f_UpdateFloatingLogActor();
    Actor *r = f_AllocateActor(a0, 1, 2, 0x5C);

    if (r) {
        r->callback = f_UpdateFloatingLogActor;
        r->subtype = a0->subtype;
        r->behaviour = a1;
    }
    return r;
}
static inline s32 fd38_ok2(Actor *actor)
{
    if (actor->subtype == 0) {
        if (g_TombaZone_s8Array < 0x18) {
            return 0;
        }
    } else if (g_TombaZone_s8Array < 11 && g_TombaZone_s8Array != 7) {
        return 0;
    }
    return 1;
}
/* f_FindFreeLogSlot, inlined */
static inline s32 fd38_inl(Actor *actor)
{
    s32 i;

    if (!fd38_ok2(actor)) {
        return -1;
    }
    if (actor->subtype != 0 && g_TombaX_s8Array >= 0x2C61) {
        return -1;
    }
    for (i = 0; i < 5; i++) {
        if (*(s32 *)((u8 *)actor + 0xC + i * 4) == 0) {
            return i;
        }
    }
    return -1;
}
void f_SpawnRandomTempleSplashesWorker(Actor *actor)
{
    u8 *g;
    u8 *e;
    u8 *r;
    s32 i;
    u32 s;

    switch (actor->state) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[3] != 0) {
            actor->subtype = 2;
        } else {
            s = g[1];
            if (s < 9) {
                actor->subtype = 1;
            } else if (s < 0x10) {
                actor->subtype = 2;
            } else if (s < 0x15) {
                actor->subtype = 0;
            } else {
                actor->subtype = 2;
            }
        }
        S16_AT(actor, 0xA) = rand() & 0xF;
        actor->state++;
        break;
    case 1:
        if (actor->subtype == 2) {
            break;
        }
        e = g_SceneState;
        if (e[1] != 0) {
            break;
        }
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        if (e[0xE] == 1) {
            break;
        }
        if (g_EventSinkTheWhitePlatform != 0xFF) {
            break;
        }
        switch (actor->subState) {
        case 0:
            for (i = 4; i >= 0; i--) {
                S32_AT(actor, 0xC + i * 4) = 0;
            }
            S16_AT(actor, 0x8) = 0;
            actor->subState++;
            break;
        case 1:
            if (--S16_AT(actor, 0x8) > 0) {
                break;
            }
            i = fd38_inl(actor);
            if (i >= 0) {
                r = fcd8_inl(actor, i);
                ((struct { s32 pad[3]; u8 *s[5]; } *)actor)->s[i] = r;
                if (r != 0) {
                    r[0x47] = D_80146210[S16_AT(actor, 0xA)];
                    S16_AT(actor, 0xA) = (U16_AT(actor, 0xA) + 1) & 0xF;
                    if (r[0x47] == D_80146210[S16_AT(actor, 0xA)]) {
                        S16_AT(actor, 0x8) = 0x78;
                    } else if (r[0x47] == 0) {
                        S16_AT(actor, 0x8) = 0xF0;
                    } else {
                        S16_AT(actor, 0x8) = 0x5A;
                    }
                    break;
                }
            }
            S16_AT(actor, 0x8) = 0x96;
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

s32 f_QueueRenderLogIfVisible(Actor *actor)
{
    if (f_IsLogSectionVisible(actor->subtype) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(actor);
}

s32 f_IsLogSectionVisible(u8 a)
{
    u8 v;

    if (a == 0) {
        if (g_TombaZone_s8Array < 0x18) {
            return 0;
        }
    } else {
        v = g_TombaZone_s8Array;
        if (v < 11 && v != 7) {
            return 0;
        }
    }
    return 1;
}

extern s32 f_SpawnRippleEffect();
extern s32 rsin(s32);
s32 f_FloatLogOnWater(Actor *actor, s32 x, s32 y)
{
    u8 *q;
    s16 t = actor->unk50 & 0xFFF;

    if (actor->active != 0) {
        if (t == 0 || t == 0x800) {
            q = (u8 *)f_SpawnRippleEffect(POS(actor), -10, (s16)x, (s16)y);
            if (q != NULL) {
                *(u16 *)(q + 0x2E) = U16_AT(actor, 0x7A);
            }
        }
    }
    actor->unk50 += 0x40;
    actor->y = U16_AT(actor, 0x7A) + (rsin(t) >> 7);
    if (t == 0 || t == 0x800) {
        return 1;
    }
    return 0;
}

void f_SpawnLogSplash(Actor *actor, s32 a1)
{
    SV v;

    if (actor->active) {
        v.a = actor->x;
        v.c = actor->z;
        v.b = actor->unk7C;
        f_SpawnEffect914AtPoint(9, &v, a1);
        f_PlaySoundEffect(7, 7, -0x28);
    }
}

void f_UpdateFloatingLogActor();
u8 *f_SpawnFloatingLog(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(a0, 1, 2, 0x5C);

    if (r) {
        r->callback = f_UpdateFloatingLogActor;
        r->subtype = a0->subtype;
        r->behaviour = a1;
    }
    return r;
}

static inline s32 fd38_ok(u8 *a)
{
    if (a[3] == 0) {
        if (g_TombaZone_s8Array < 0x18) {
            return 0;
        }
    } else if (g_TombaZone_s8Array < 11 && g_TombaZone_s8Array != 7) {
        return 0;
    }
    return 1;
}
s32 f_FindFreeLogSlot(u8 *a)
{
    s32 i;

    if (!fd38_ok(a)) {
        return -1;
    }
    if (a[3] != 0 && g_TombaX_s8Array >= 0x2C61) {
        return -1;
    }
    for (i = 0; i < 5; i++) {
        if (*(s32 *)(a + 0xC + i * 4) == 0) {
            return i;
        }
    }
    return -1;
}

extern u8 D_80148E68[];
extern u8 D_800A3D40[];
/* Initializes the main Closed Clamshell actor and selects its behavior and animation from Secret of the
 * Aquatic Plant, destroyed-plant count, and Closed Clamshell event state. */
void f_InitializeClosedClamshellMainActor(Actor *actor)
{
    u8 *g;
    u8 c;

    f_InitializeActorScript(actor, D_80148E68, D_800A3D40);
    actor->rotY = 0x800;
    g = (u8 *)&g_GameState;
    c = g[0xC3];
    if (c == 0xFF) {
        if (g[0x88] == c) {
            actor->behaviour = 4;
        } else {
            actor->behaviour = 3;
        }
        f_SetActorAnimation(actor, 1, 0);
    } else if (g[0x1C1] >= 10) {
        actor->behaviour = 2;
        f_SetActorAnimation(actor, 1, 0);
    } else {
        if (c & 0x80) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 0;
        }
        f_SetActorAnimation(actor, 0, 0);
    }
    S16_AT(actor, 0x80) = 0xA5;
    S16_AT(actor, 0x82) = 0x14A;
    S16_AT(actor, 0x84) = 0x96;
    S16_AT(actor, 0x86) = 0x1C2;
    if (D_800BFA31 >= 10) {
        actor->x = 0x19A0;
        actor->y = -0x1559;
        actor->z = 0x2D50;
    }
}

typedef struct {
    s16 x, y, z, p;
} SV_4634;
extern SV_4634 g_ScratchVectorA_SV;
s32 f_RunScriptStep(u8 *a) {
    u8 *o = PTR_AT(a, 0x14);
    switch (a[0x78]) {
    case 0:
        switch (U16_AT(a, 0x72) & 0xF) {
        case 0:
            a[0x78] = 1;
            break;
        case 1:
            a[0x78] = 2;
            S16_AT(o, 0x4E) = -8;
            S16_AT(o, 0x50) = -0x30;
            f_PlaySoundEffect(0x17, 0xD, 0);
            break;
        case 2:
            a[0x78] = 2;
            S16_AT(o, 0x4E) = -0x10;
            S16_AT(o, 0x50) = -0x2AA;
            break;
        }
        break;
    case 1:
        S16_AT(o, 0x54) += 0xC;
        if (S16_AT(o, 0x54) >= 0) {
            S16_AT(o, 0x54) = 0;
            f_PlaySoundEffect(0x18, 0x1A, 0);
                if (U16_AT(a, 0x72) & 0x80) {
                    return 3;
                }
                return 1;
        }
        break;
    case 2:
        S16_AT(o, 0x54) += U16_AT(o, 0x4E);
        if (S16_AT(o, 0x50) >= S16_AT(o, 0x54)) {
            S16_AT(o, 0x54) = U16_AT(o, 0x50);
            if (U16_AT(a, 0x72) & 0x80) {
                return 3;
            }
            return 1;
        }
        break;
    }
    return 0;
}

/* tools/dispatch.py draft of f_UpdateClosedClamshellQuestActor (a08, 0x2fc bytes): 3 inlined bodies
 * register maps (body -> here): 
 *   inl_8013073C (a08:f_InitializeClosedClamshellQuestActor, cover 0.95, regs 0.98): s0->s1
 *   inl_80130500 (a08:f_UpdateClamshellTravelerQuest, cover 0.90, regs 0.96): s0->s1
 *   inl_8013080C (a08:f_UpdateClamshellInsideQuest, cover 0.90, regs 0.92): s0->s1
 * notes:
 *   inl_8013073C: replaces 80130164-80130210
 *   inl_80130500: the copy at 80130234 branches out to .L80130344: a value-returning helper used in a condition (beqz on its result stands in for each exit; check which result goes where)
 *   inl_80130500: replaces 80130234-801302C0
 *   inl_8013080C: code inside the copy is also reached from outside (.L8013033C 8013033C, .L80130344 80130344: a tail gcc cross-jumped, or a case entering it): that path is missing from the draft; write it out in full (gcc merges the identical tails again), from tools/decomp.py's draft
 *   inl_8013080C: replaces 801302C4-80130348
 * next: fix the draft's types and the helper calls' arguments, then
 *   python3 -I tools/ccheck.py THIS.c --prog a08 --func f_UpdateClosedClamshellQuestActor --sbs
 *   python3 -I tools/install_c.py THIS.c --prog a08 */

extern s32 g_FileTableEntry15;
extern s32 g_FileTableEntry19;
extern s32 g_FileTableEntry20;
extern M2C_UNK D_8014168C;
/* f_InitializeClosedClamshellQuestActor, inlined */
static inline void inl_8013073C(Actor *actor)
{
    u8 *g;

    AS_S32(actor->unk14) = f_SpawnClosedClamshellLinkedActor(actor);
    f_InitializeActorScript(actor, D_80148E68, D_800A3D40);
    f_SetActorAnimation(actor, 1, 0);
    actor->rotY = 0x140;
    g = (u8 *)&g_GameState;
    if (g[0x88] == 0xFF) {
        actor->behaviour = 3;
    } else if (g[0x88] == 0) {
        actor->behaviour = 0;
        actor->flags = 2;
    } else if (g[0x267]) {
        actor->behaviour = 2;
        actor->flags = 2;
    } else {
        actor->behaviour = 1;
        actor->flags = 2;
    }
    actor->radius = 0xAE;
    actor->width = 0x15C;
    actor->heightOffset = 0x96;
    actor->height = 0x12C;
}
/* f_UpdateClamshellTravelerQuest, inlined */
static inline void inl_80130500(Actor *actor) {
    u8 temp_v1;

    f_TestAndQueueActorForRender(actor);
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    temp_v1 = actor->subState;
    switch (temp_v1) {                               
    case 0:
        f_UpdateClosedClamshellApproachInteraction(actor);
        break;
    case 1:
        f_LoadClosedClamshellStateScript(actor);
        break;
    case 2:
        f_AdvanceClosedClamshellStateAfterScript(actor);
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}
/* f_UpdateClamshellInsideQuest, inlined */
static inline void inl_8013080C(Actor *actor) {
    u8 temp_v1;

    actor->active = 1;
    f_QueueClass2Or9ActorForRender(actor);
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    temp_v1 = actor->subState;
    switch (temp_v1) {                               
    case 0:
        f_BeginClosedClamshellLinkedInteraction(actor);
        break;
    case 1:
        f_LoadClosedClamshellLinkedStateScript(actor);
        break;
    case 2:
        f_AdvanceClosedClamshellLinkedStateAfterScript(actor);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
}
/* Scripted closed-clamshell lifecycle selected by Mermaid Scale ownership and Closed Clamshell event state,
 * with linked movement and dialogue phases. */
void f_UpdateClosedClamshellQuestActor(Actor *actor)
{
    s32 v;
    s32 k;
    s32 m;
    s32 v_f;

    switch (actor->state) {
    case 0:
        if (actor->subtype == 0) {
            v = f_InitializeMultiPartActorModel(actor, 0xB, g_FileTableEntry19, &D_8014168C);
        } else {
            v = f_InitializeMultiPartActorModel(actor, 0xB, g_FileTableEntry15, &D_8014168C);
        }
        if (v == 0) {
            v_f = g_FileTableEntry20;
            actor->flags = 9;
            k = actor->subtype;
            actor->hitAngle = 0;
            actor->onGround = 0;
            actor->rotX = 0;
            actor->rotZ = 0;
            AS_S32(actor->resource) = v_f;
            actor->state++;
            switch (k) {
            case 0:
                f_InitializeClosedClamshellMainActor(actor);
                break;
            case 1:
                inl_8013073C(actor);
                break;
            }
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            inl_80130500(actor);
            break;
        case 1:
            inl_8013080C(actor);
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

extern u8 D_801463C4[];
extern void f_BeginScriptedInteractionAudio();
extern void f_LoadActorScript();
/* Starts the main clamshell interaction on contact and toggles its active class as Tomba enters or leaves the
 * required approximate location. */
void f_UpdateClosedClamshellApproachInteraction(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_801463C4);
            actor->scriptStatus = 1;
            actor->subState = 1;
        } else if (g_TombaZone_s8Array != 1) {
            actor->flags = 2;
            actor->step++;
        }
        break;
    case 1:
        if (g_TombaZone_s8Array == 1) {
            actor->flags = 9;
            actor->step = 0;
        }
        break;
    }
}

extern void *D_801463B0[];
/* After the current script ends, loads the main clamshell script indexed by pickup behavior and advances the
 * actor into its script-completion phase. */
void f_LoadClosedClamshellStateScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_801463B0[actor->behaviour]);
        actor->subState = 2;
        actor->step = 0;
        actor->scriptStatus = 1;
    }
}

/* Advances the main clamshell state after its script finishes, records the first Secret of the Aquatic Plant
 * interaction bit, and selects the completed Closed Clamshell branch when appropriate. */
void f_AdvanceClosedClamshellStateAfterScript(Actor *actor)
{
    u8 k = actor->scriptFlags;

    if (k == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            g_GameState.pad1[0xC2] |= 0x80;
            actor->behaviour++;
            break;
        case 2:
            if (g_EventClosedClamshell == k) {
                actor->behaviour = 4;
            } else {
                actor->behaviour = 3;
            }
            break;
        }
        actor->subState = 0;
        actor->step = 0;
    }
}

void f_UpdateClamshellTravelerQuest(Actor *actor) {
    u8 temp_v1;

    f_TestAndQueueActorForRender();
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_UpdateClosedClamshellApproachInteraction(actor);
        break;
    case 1:
        f_LoadClosedClamshellStateScript(actor);
        break;
    case 2:
        f_AdvanceClosedClamshellStateAfterScript(actor);
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}

extern u8 D_80146604[];
extern u8 D_8014661C[];
/* Begins the linked Closed Clamshell actor's interaction, selecting its script from the linked shell state
 * and the completed-event behavior mode. */
void f_BeginClosedClamshellLinkedInteraction(Actor *actor)
{
    u8 s = actor->behaviour;

    if (s == 3) {
        if (actor->hitAngle != s) {
            return;
        }
        f_BeginScriptedInteractionAudio(1, 2);
        f_LoadActorScript(actor, D_80146604);
    } else {
        if ((actor->unk14)[0x5E] == 0) {
            return;
        }
        if (s == 0) {
            f_LoadActorScript(actor, D_8014661C);
        } else {
            f_LoadActorScript(actor, D_80146604);
        }
    }
    actor->scriptStatus = 1;
    actor->subState = 1;
}

extern void *D_801465F4[];
/* After the current linked-actor script ends, loads the script indexed by pickup behavior and advances into
 * the linked completion phase. */
void f_LoadClosedClamshellLinkedStateScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_801465F4[actor->behaviour]);
        actor->subState = 2;
        actor->step = 0;
        actor->scriptStatus = 1;
    }
}

/* Advances the linked Closed Clamshell actor after script completion, propagates state to the main shell, and
 * clears the global item-use latch. */
void f_AdvanceClosedClamshellLinkedStateAfterScript(Actor *actor)
{
    u8 *q;

    if (actor->scriptFlags == 0xFF) {
        q = actor->unk14;
        switch (actor->behaviour) {
        case 2:
            actor->flags = 9;
        case 0:
            actor->behaviour++;
        case 1:
            q[0x5E] = 0;
            g_UsingItem = 0;
            break;
        }
        actor->subState = 0;
    }
}

s32 f_CheckClamshellQuestScriptStep(u8 *a)
{
    if (g_MermaidScaleItem != 0) {
        a[0x5E] = 0x2;
        return 3;
    }
    return 2;
}

void f_InitializeClosedClamshellQuestActor(Actor *actor)
{
    u8 *g;

    AS_S32(actor->unk14) = f_SpawnClosedClamshellLinkedActor(actor);
    f_InitializeActorScript(actor, D_80148E68, D_800A3D40);
    f_SetActorAnimation(actor, 1, 0);
    actor->rotY = 0x140;
    g = (u8 *)&g_GameState;
    if (g[0x88] == 0xFF) {
        actor->behaviour = 3;
    } else if (g[0x88] == 0) {
        actor->behaviour = 0;
        actor->flags = 2;
    } else if (g[0x267]) {
        actor->behaviour = 2;
        actor->flags = 2;
    } else {
        actor->behaviour = 1;
        actor->flags = 2;
    }
    actor->radius = 0xAE;
    actor->width = 0x15C;
    actor->heightOffset = 0x96;
    actor->height = 0x12C;
}

void f_UpdateClamshellInsideQuest(Actor *actor) {
    u8 temp_v1;

    actor->active = 1;
    f_QueueClass2Or9ActorForRender();
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_BeginClosedClamshellLinkedInteraction(actor);
        break;
    case 1:
        f_LoadClosedClamshellLinkedStateScript(actor);
        break;
    case 2:
        f_AdvanceClosedClamshellLinkedStateAfterScript(actor);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
}

s32 f_GiantFishJumpsOutScriptStep(Actor *actor) {
    u8 *g;

    switch (actor->interaction) {
    case 0:
        g = (u8 *)&g_GameState;
        actor->unk47 = 0;
        g[0x1CF] |= 0x10;
    case 1:
        actor->y -= 4;
        if (actor->y < -0xFEF) {
            actor->rotY = -ratan2((s16)(0x1768 - actor->z), (s16)(0x2E6B - actor->x));
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
            actor->velY = -0x2800;
            actor->unk50 = 0x1A0;
            actor->speed = 0xC00;
            actor->y = -0xFF0;
            f_SetActorAnimation(actor, 0xB, 8);
            f_PlaySoundEffect(2, 3, 0);
            actor->y += 0x46;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, POS(actor), -10);
            actor->y -= 0x46;
            actor->interaction++;
        }
        break;
    case 2:
        if (actor->y >= -0xE54) {
            f_PlaySoundEffect(7, 2, 0);
            actor->y += 0x46;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, POS(actor), -10);
            actor->y -= 0x46;
            actor->interaction++;
        }
    case 3:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        if (actor->x <= 0x2E6B) {
            actor->x = 0x2E6B;
            actor->z = 0x1768;
        }
        actor->velY += actor->unk50;
        if (actor->velY >= 0x2800) {
            actor->velY = 0x2800;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->y < -0xD8C) break;
        actor->x = 0x2E6B;
        actor->y = -0xD8C;
        actor->z = 0x1768;
        f_SetActorAnimation(actor, 0, 8);
        actor->interaction++;
        break;
    case 4:
        {
        s16 k = -0xE54;
        s16 e;
        s32 d;
        d = (s16)(k - actor->y) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        actor->y += e;
        if (actor->y < -0xE53) {
            actor->y = k;
            return 1;
        }
        }
        break;
    }
    return 0;
}

extern u8 g_PresentationBusyFlags;
s32 f_GiveSkeletonKeyToFishScriptStep(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *b;

    switch (actor->interaction) {
    case 0:
        b = f_SpawnWaterTempleQuestPropActorType16(actor);
        if (b != 0) {
            actor->unk14 = b;
            f_StartTombaScriptedAnimation(tomba, 0xCF, 2);
            f_QueueItemMessage(0x10, 4);
            f_RemoveItemWithoutMessage(0x10, 1);
            actor->interaction++;
        }
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimation(actor, 7, 4);
            actor->interaction++;
        }
        break;
    case 2:
        if ((actor->sequence)[4] != 0) {
            (actor->unk14)[5] = 1;
            f_StartTombaScriptedAnimation(tomba, 2, 4);
            actor->interaction++;
        }
        break;
    case 3:
        if (actor->animationDone != 1) {
            return 0;
        }
        f_SetActorAnimation(actor, 9, 4);
        actor->interaction++;
        break;
    case 4:
        if (!(g_PresentationBusyFlags & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { s32 x, y, z; } V3_0ce0;
u8 *f_SpawnLinkedItemPickupActor();
s32 f_FishReturnsItemScriptStep(u8 *a) {
    Tomba *tomba;
    Actor *p;
    s32 v;
    u8 *g;
    Actor *e;
    u8 *n;

    tomba = g_Tomba;
    p = *(u8 **)(a + 0x14);
    switch (a[0x78]) {
    case 0:
        if (a[0x79] == 1) {
            v = AS_U16(p->y);
            p->subState = 2;
            S16_AT(a, 0x40) = 0;
            S16_AT(a, 0x60) = v - 0x78;
            a[0x78]++;
        }
        break;
    case 1:
        p->y -= 4;
        if (S16_AT(a, 0x60) >= p->y) {
            p->y = S16_AT(a, 0x60);
            S16_AT(a, 0x40) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) < 0x15) {
            return 0;
        }
        n = f_SpawnTransientEffectAtFixedPosition(0x91A, POS(p), -10);
        if (n != 0) {
            f_PlaySoundEffect(0x90, 0x11, 0);
            f_StartActorTimedFrameSequence(p, D_801486EC, 6);
            n[0x28] |= 0x80;
            S16_AT(a, 0x40) = 0;
        }
        a[0x78]++;
        break;
    case 3:
        if (++S16_AT(a, 0x40) < 0x15) {
            return 0;
        }
        S16_AT(a, 0x60) = U16_AT(a, 0x60) + 0x78;
        a[0x78]++;
        break;
    case 4:
        p->y += 4;
        if (p->y < S16_AT(a, 0x60)) {
            return 0;
        }
        p->y = S16_AT(a, 0x60);
        p->subState = 1;
        f_SetActorAnimation(a, 7, 4);
        a[0x78]++;
        break;
    case 5:
        if (a[0x79] != 1) {
            return 0;
        }
        f_StartTombaScriptedAnimation(tomba, 0xCF, 2);
        a[0x78]++;
        break;
    case 6:
        g = g_SceneState;
        if (g[6] != 0) {
            p->subState = 0;
            f_StartTombaScriptedAnimation(tomba, 2, 4);
            p->state = 3;
            f_SetActorAnimation(a, 0, 4);
            e = f_SpawnLinkedItemPickupActor(a, 0x11);
            if (e != 0) {
                *(V3_0ce0 *)(POS(e)) = *(V3_0ce0 *)(POS(tomba));
            }
            *(u8 **)(g + 0x3C) = e;
            a[0x78]++;
        }
        break;
    case 7:
        if (!(g_PresentationBusyFlags & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_TombaClimbsOutOfTankScriptStep(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(tomba, 0xBE, 4);
        a[0x78]++;
    case 1:
        if (((u8 *)AS_S32(tomba->sequence))[4] != 2) {
            return 0;
        }
        f_PlaySoundEffectWithPitchOffset(3, 0);
        f_PlaySoundEffect(0x2D, -0x12, 0);
        g = (u8 *)&g_GameState;
        g[0x1CF] |= 0x20;
        a[0x78]++;
        break;
    case 2:
        S16_AT(a, 0x40) = 0;
        tomba->x = 0x2D3B;
        tomba->subState = 0;
        tomba->subStep = 0;
        tomba->step = 0;
        tomba->z = 0x17F6;
        a[0x78]++;
        break;
    case 3:
        if (++S16_AT(a, 0x40) < 9) {
            return 0;
        }
        f_PlaySoundEffect(7, 0, 0);
        return 1;
    }
    return 0;
}

extern u8 g_EventTheBrokenUpMermaidHarp;
extern u8 D_800A3D70[];
extern u8 D_80146694[];
extern u8 D_80146654[];
extern u8 D_801467FC[];
extern u8 D_80146644[];
extern u8 D_801468F4[];
extern u8 D_80146954[];
extern u8 D_8014682C[];
extern u8 D_80146674[];
extern u8 D_8014683C[];
/* Runs the interior water-tank Giant Fish interaction, routing Crystal Panel, mermaid, Broken Mermaid Harp,
 * water-gate, and water-tank progress through the appropriate scripts and positions. */
void f_UpdateWaterTankGiantFishInteraction(Actor *actor) {
    s32 d;
    s32 t;
    u8 *r;

    actor->active = 1;
    f_QueueClass2Or9ActorForRender(actor);
    switch (actor->subState) {
    case 0: {
        /* where to go on, from the state of the quest */
        u8 *g = (u8 *)&g_GameState;
        actor->unk47 = 1;
        if (g[0xCE] != 0xFF) {
            actor->subState = 1;
            break;
        }
        /* bits of 0x1CF: 8 = the panel is on, 0x10 = the talk after it, 0x20 = moved to its place */
        if (!(g[0x1CF] & 0x20)) {
            if (!(g[0x1CF] & 0x10)) {
                actor->subState = 3;
            } else {
                actor->x = 0x2E6B;
                actor->y = -0xE54;
                actor->z = 0x1768;
                actor->subState = 6;
            }
        } else {
            actor->x = 0x2DBB;
            actor->y = -0xE54;
            actor->z = 0x1698;
            actor->subState = 8;
        }
        break;
    }
    case 1: /* Tomba speaks to it, before the panel */
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 2: /* what it says depends on the events */
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            break;
        }
        switch (t = actor->step) {
        case 0: {
            u8 *g = (u8 *)&g_GameState;
            if (g[0x6E] == 0) {
                f_LoadActorScript(actor, D_80146694);
                if (g[0x2E3] == 0) {
                    actor->step = 1;
                } else {
                    actor->step = 2;
                }
            } else if (g[0x2E3] == 0) {
                actor->dialogue = 0xC;
                f_LoadActorScript(actor, D_80146654);
                actor->step = 1;
            } else {
                f_LoadActorScript(actor, D_801467FC);
                actor->step = 2;
            }
            actor->scriptStatus = 2;
            break;
        }
        case 2:
            if (g_EventOpenTheWaterGate == 0xFF) {
                actor->dialogue = 0xF;
            } else {
                actor->dialogue = 0xE;
            }
            f_LoadActorScript(actor, D_80146644);
            actor->scriptStatus = 2;
            actor->step++;
            break;
        case 1:
        case 3:
            actor->subState = t;
            break;
        }
        break;
    case 3: {
        /* the panel has just been put: a scene */
        u8 *g = (u8 *)&g_GameState;
        if (g[0x1CF] & 8) {
            if (g[0xCE] != 0xFF) {
                break;
            }
            f_ResetTombaControlState(g_Tomba);
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_801468F4);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 5;
        } else if (actor->hitAngle == 3) {
            /* otherwise the same talk as before */
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 4;
        }
        break;
    }
    case 4:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            break;
        }
        switch (actor->step) {
        case 0:
            if (g_EventOpenTheWaterGate == 0xFF) {
                actor->dialogue = 0xF;
            } else {
                actor->dialogue = 0xE;
            }
            f_LoadActorScript(actor, D_80146644);
            actor->scriptStatus = 2;
            actor->step++;
            break;
        case 1:
            actor->subState = 3;
            break;
        }
        break;
    case 5: /* the scene */
        if (actor->step == 0) {
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->unk47 = 1;
                actor->subState = 6;
            }
        }
        break;
    case 6: /* speak to it after the scene */
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 7;
        }
        break;
    case 7:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            break;
        }
        switch (actor->step) {
        case 0:
            f_LoadActorScript(actor, D_80146954);
            actor->scriptStatus = 2;
            actor->step++;
            break;
        case 1:
            actor->subState = 8;
            break;
        }
        break;
    case 8: /* the last talk: about the harp */
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 9;
        }
        break;
    case 9:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            break;
        }
        switch (actor->step) {
        case 0:
            if (g_EventTheBrokenUpMermaidHarp == 0) {
                f_LoadActorScript(actor, D_8014682C);
                actor->step = 1;
            } else {
                actor->dialogue = 9;
                f_LoadActorScript(actor, D_80146674);
                actor->step = 2;
            }
            actor->scriptStatus = 2;
            break;
        case 1:
            f_LoadActorScript(actor, D_8014683C);
            actor->scriptStatus = 2;
            actor->step = 2;
            break;
        case 2:
            actor->subState = 8;
            break;
        }
        break;
    }
    switch (actor->animation) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 9: /* bubbles from time to time while it lies still */
        if (!(g_FrameCounter_u16 & 0x1F) && actor->unk47 != 0) {
            if (actor->subState < 6) {
                d = -0x3C;
            } else {
                d = 0x64;
            }
            actor->y += d;
            r = (u8 *)f_SpawnRippleEffect(POS(actor), -0xA, 0x14, 0xC8);
            actor->y -= d;
            if (r != 0) {
                r[0x28] |= 0x80;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

s32 f_SleepingFishRisesScriptStep(u8 *a) {
    u8 *o;

    switch (a[0x78]) {
    case 0:
        o = f_SpawnTransientEffectAtShortPosition(0x916, 0, -0x1E);
        if (o != NULL) {
            S32_AT(o, 0x10) = (s32)a;
        }
        a[0x78]++;
        break;
    case 1:
        S16_AT(a, 0x32) += 0x10;
        if (S16_AT(a, 0x32) < -0x2104) break;
        S16_AT(a, 0x32) = -0x2104;
        S16_AT(a, 0x40) = 0;
        a[0x78]++;
        break;
    case 2:
        if (++S16_AT(a, 0x40) < 0x1E) break;
        S16_AT(a, 0x2E) = 0x35B1;
        S16_AT(a, 0x36) = 0x164C;
        a[0x78]++;
        break;
    case 3:
        {
        s16 k = -0x21CC;
        s16 e;
        s32 d;
        d = (s16)(k - U16_AT(a, 0x32)) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        S16_AT(a, 0x32) += e;
        if (S16_AT(a, 0x32) < -0x21CB) {
            S16_AT(a, 0x56) = -ratan2((s16)(0x169C - U16_AT(a, 0x36)), (s16)(0x3481 - U16_AT(a, 0x2E)));
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4A) = -0x2800;
            S16_AT(a, 0x50) = 0x1A0;
            S16_AT(a, 0x44) = 0xC00;
            S16_AT(a, 0x32) = k;
            f_PlaySoundEffect(7, 2, 0);
            f_SetActorAnimation(a, 0xB, 8);
            a[0x78]++;
        }
        }
        break;
    case 4:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x2E) <= 0x3481) {
            S16_AT(a, 0x2E) = 0x3481;
            S16_AT(a, 0x36) = 0x169C;
        }
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x3800) {
            S16_AT(a, 0x4A) = 0x3800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x4A) >= 0 && S16_AT(a, 0x32) >= -0x22C2) {
            S16_AT(a, 0x2E) = 0x3481;
            S16_AT(a, 0x32) = -0x22C2;
            S16_AT(a, 0x36) = 0x169C;
            f_SetActorAnimation(a, 1, 8);
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_SleepingFishLeapsScriptStep(Actor *actor) {
    s32 d;

    switch (actor->interaction) {
    case 0:
        actor->rotY = -ratan2((s16)(0x1750 - actor->z), (s16)(0x3332 - actor->x));
        actor->velX = rcos(actor->rotY) >> 4;
        actor->velZ = -rsin(actor->rotY) >> 4;
        actor->velY = -0x1800;
        actor->unk50 = 0x1A0;
        actor->speed = 0xC00;
        f_SetActorAnimation(actor, 0xB, 8);
        actor->interaction++;
        break;
    case 1:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        if (actor->x <= 0x3332) {
            actor->x = 0x3332;
            actor->z = 0x1750;
        }
        actor->velY += actor->unk50;
        if (actor->velY >= 0x3800) {
            actor->velY = 0x3800;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->y < -0x2104) break;
        actor->x = 0x3332;
        actor->y = -0x2104;
        actor->z = 0x1750;
        f_SetActorAnimation(actor, 0, 8);
        f_PlaySoundEffect(7, 2, 0);
        actor->y += 0x46;
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, POS(actor), -10);
        actor->y -= 0x46;
        actor->interaction++;
        break;
    case 2:
        {
        s16 k = -0x21CC;
        s16 e;
        d = (s16)(k - actor->y) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        actor->y += e;
        if (actor->y < -0x21CB) {
            actor->y = k;
            return 1;
        }
        }
        break;
    }
    return 0;
}

extern u8 D_800BFB58;
extern u8 D_801468DC[];
extern u8 D_80146ACC[];
/* Runs the exterior Giant Fish before Wake Up the Giant Fish completes, including Mermaid's Harp gating,
 * scripted movement into place, cutscene vibration/camera shake, and transition to the awake behavior. */
void f_UpdateSleepingGiantFishInteraction(Actor *actor) {
    u8 *g;
    u8 *e;
    s16 m;
    s16 k;
    s16 d;
    s16 half;
    s32 n;
    s32 q;
    s32 t;

    n = actor->subState;
    switch (n) {
    case 0: /* where it lies depends on the event */
        g = (u8 *)&g_GameState;
        actor->unkBF = 0;
        if (g[0x72] == 0xFF) {
            S16_AT(actor, 0x2E) = 0x3481;
            actor->z = -0x22C2;
            S16_AT(actor, 0x32) = 0x169C;
            actor->subState = 4;
        } else {
            S16_AT(actor, 0x2E) = 0x3332;
            actor->z = 0x1750;
            if (g[0x72] == 0) {
                S16_AT(actor, 0x32) = -0x2104;
                actor->subState = 1;
            } else {
                S16_AT(actor, 0x32) = -0x21CC;
                actor->subState = 2;
            }
        }
        actor->step = 0;
        break;
    case 1: /* it comes up when the quest says so, and says something */
        q = actor->step;
        switch (q) {
        case 0:
            if (D_800BFA3B != 1) {
                return;
            }
            actor->step = 1;
            break;
        case 1: /* up to its place, slower at the end */
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            k = -0x21CC;
            d = (s16)(k - U16_AT(actor, 0x32)) >> 4;
            if (d >= -0xF) {
                d = -0x10;
            }
            S16_AT(actor, 0x32) += d;
            if (S16_AT(actor, 0x32) < -0x21CB) {
                S16_AT(actor, 0x32) = k;
                if (g_EventTheBrokenUpMermaidHarp == 0) {
                    f_LoadActorScript(actor, D_8014683C);
                } else {
                    f_LoadActorScript(actor, D_801468DC);
                }
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 2:
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                D_800BFA3B = 2;
                actor->step = 0;
                actor->subState++;
            }
            break;
        }
        break;
    case 2: /* Tomba speaks to it */
        if (f_TestAndQueueActorForRender(actor)) {
            t = actor->hitAngle;
            if (t == 3) {
                f_BeginScriptedInteractionAudio(1, 2);
                f_LoadActorScript(actor, D_800A3D90_u8Array);
                actor->scriptStatus = 2;
                actor->step = 0;
                actor->subState = t;
                actor->unkBF = 0;
            }
        }
        break;
    case 3: /* without the harp only a talk; with it, the event */
        f_RunActorScriptInterpreter(actor);
        switch (actor->step) {
        case 0:
            n = 1;
            actor->active = n;
            if (actor->scriptStatus == 0xFF) {
                if (D_800BFB58 != 0) {
                    f_LoadActorScript(actor, D_80146ACC);
                    actor->contactSide = n;
                    actor->step = 2;
                } else {
                    actor->dialogue = 9;
                    f_LoadActorScript(actor, D_80146674);
                    actor->step = n;
                }
                actor->scriptStatus = 2;
            }
            break;
        case 1:
            actor->active = 1;
            if (actor->scriptStatus == 0xFF) {
                actor->subState = 2;
            }
            break;
        case 2:
            actor->active = 1;
            /* the harp has been played */
            if (D_800BFA3B >= 0xB) {
                actor->step++;
            }
            break;
        case 3: /* It moves: the camera and the pad shake, more and more. */
            actor->active = actor->contactSide;
            switch (D_800BFA3B) {
            case 11:
                m = 7;
                f_StartControllerVibration(0, 1, 0x80, 2);
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                m = 0xF;
                f_StartControllerVibration(0, 0, 0xA0, 6);
                break;
            case 16:
            case 17:
            case 18:
            case 19:
                m = 0x1F;
                f_StartControllerVibration(0, 0, 0xF0, 4);
                break;
            case 20:
            default:
                m = 0;
                actor->step++;
                break;
            }
            /* shake the camera around its place */
            if (D_800BFA3B < 0x15) {
                e = g_CameraState_u8Array;
                S16_AT(e, 0x3A) = AS_U16(actor->unk4E);
                S16_AT(e, 0x3E) = AS_U16(actor->unk50);
                S16_AT(e, 0x42) = AS_U16(actor->unk52);
                half = m >> 1;
                if (m != 0) {
                    S16_AT(e, 0x3A) += half - (m & rand());
                    S16_AT(e, 0x3E) += half - (m & rand());
                    S16_AT(e, 0x42) += half - (m & rand());
                }
            }
            break;
        case 4: /* awake */
            actor->active = 1;
            if (actor->scriptStatus == 0xFF) {
                actor->subState = 0;
                actor->behaviour = 2;
            }
            break;
        }
        if (actor->active != 0) {
            f_QueueClass2Or9ActorForRender(actor);
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    if (actor->unkBF != 0) {
        actor->partFrame = 0xC;
    }
}

extern u8 D_80146684[];
/* Runs the post-wake Giant Fish dialogue and chooses its response from Find Another Reflector completion and
 * Water Temple purification state. */
void f_UpdateAwakeGiantFishInteraction(Actor *actor) {
    u8 *g;

    switch (actor->subState) {
    case 0:
        actor->x = 0x3332;
        actor->y = -0x21CC;
        actor->restAnimation = 0;
        actor->z = 0x1750;
        actor->subState++;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D90_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x73] != 0xFF) {
                    actor->dialogue = 0xB;
                } else if (*(u16 *)(g + 0x5E6) & 0x100) {
                    actor->dialogue = 0xD;
                } else {
                    actor->dialogue = 0xC;
                }
                f_LoadActorScript(actor, D_80146684);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 1;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern s32 g_FileTableEntry18;
extern u8 D_8014168C_u8Array[];
/* Main multipart Giant Fish lifecycle, dispatching initialization, scripted animation, wake-up behavior,
 * rendering, and cleanup around Wake Up the Giant Fish. */
void f_UpdateGiantFishActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subtype) {
        case 0:
            if (f_InitializeMultiPartActorModel(actor, 0xB, g_FileTableEntry18, D_8014168C_u8Array) != 0) {
                return;
            }
            actor->radius = 0xAA;
            actor->width = 0x154;
            actor->heightOffset = 0x154;
            actor->height = 0x3AC;
            break;
        case 1:
            if (f_InitializeMultiPartActorModel(actor, 0xC, g_FileTableEntry18, D_8014168C_u8Array) != 0) {
                return;
            }
            f_SetActorPartModel(*(u8 **)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0), 0x12, 0xB);
            actor->radius = 0x96;
            actor->width = 0x12C;
            actor->heightOffset = 0x12C;
            actor->height = 0x384;
            break;
        }
        AS_S32(actor->resource) = g_FileTableEntry20;
        f_InitializeActorScript(actor, D_80148E68, D_800A3D18);
        actor->restAnimation = 0;
        f_SetActorAnimation(actor, 0, 0);
        actor->flags = 9;
        actor->rotY = 0x92E;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotX = 0;
        if (actor->subtype == 1) {
            if (g_EventWakeUpTheGiantFish != 0xFF) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 2;
            }
        } else {
            actor->behaviour = 0;
        }
        actor->subtype = 2;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateWaterTankGiantFishInteraction(actor);
            break;
        case 1:
            f_UpdateSleepingGiantFishInteraction(actor);
            break;
        case 2:
            f_UpdateAwakeGiantFishInteraction(actor);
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

extern u8 D_800BFB53;
s32 f_CheckTankFishQuestScriptStep(void)
{
    if (D_800BFB53 != 0) {
        return 0x3;
    }
    return 0x2;
}

extern s16 g_TombaTargetYaw;
s32 f_WaitTombaOnPedestalScriptStep(u8 *a) {
    Tomba *tomba = g_Tomba;
    s16 v;
    switch (a[0x78]) {
    case 0:
        f_SetTombaAnimation(tomba, 2, 4);
        g_ScriptedButtonsHeld = 0;
        g_TombaTargetYaw = 0;
        tomba->subState = 0x1F;
        tomba->step = 0;
        S16_AT(a, 0x72) = 0;
        a[0x78]++;
        break;
    case 1:
        if (D_800BFA3F & 0x80) {
            if (++S16_AT(a, 0x72) >= 0x10) {
                return 1;
            }
        } else {
            S16_AT(a, 0x72) = 0;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_800BF81E;
extern s32 D_1F80023C;
s32 f_TakeOffOutfitScriptStep(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[0x78]) {
    case 0:
        if (!(tomba->appearanceFlags & 0x180)) {
            return 1;
        }
        D_800BF81E = 0;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        tomba->subStep = 0;
        D_1F80023C = S32_AT(tomba, 0x4);
        f_QueueItemMessage(tomba->clothes, 3);
        tomba->clothes = 0;
        tomba->subState = 0x3A;
        tomba->step = 0;
        a[0x78]++;
        break;
    case 1:
        if (tomba->subState == 0x21) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_TombaChangesOutfitScriptStep(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[0x78]) {
    case 0:
        D_800BF81E = 0;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        tomba->subStep = 0;
        D_1F80023C = S32_AT(tomba, 0x4);
        if (tomba->clothes == 0) {
            f_QueueItemMessage(0x11, 0);
        } else {
            f_QueueTwoPartPopupMessage(tomba->clothes, 0x11);
        }
        tomba->clothes = 0x11;
        tomba->subState = 0x3A;
        tomba->step = 0;
        a[0x78]++;
        break;
    case 1:
        if (tomba->subState == 0x21) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_SetFishHiddenScriptStep(void *arg0) {
    if (S16_AT(arg0, 0x72) != 0) {
        S8_AT(arg0, 0xBF) = 1;
    } else {
        S8_AT(arg0, 0xBF) = 0;
    }
    return 1;
}

s32 f_SetFishAnimationScriptStep(void *arg0) {
    U8_AT(arg0, 0x7B) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

s32 f_SpawnFishBubblesScriptStep(s32 arg0) {
    void *temp_v0;

    temp_v0 = f_SpawnTransientEffectAtShortPosition(0x919, 0, -0x1E);
    if (temp_v0 != NULL) {
        S32_AT(temp_v0, 0x10) = arg0;
    }
    return 1;
}

s32 f_SetFishStateScriptStep(void *arg0) {
    U8_AT(arg0, 0x5F) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

extern u8 D_801416E4[];
extern u8 D_80146DDC[];
s32 f_IsTombaOnActorFacingSide2(Actor *a);
s32 f_QueueTemplePigWhenVisible(Actor *a0);
void f_UpdateKomaPigWaterTempleState1_4(u8 *a);
void f_UpdateKomaPigWaterTempleState1_5(Actor *arg0);
void f_UpdateKomaPigWaterTempleGrabbedByTomba(Actor *arg0);
/* A pig that swims in the water of the temple. */
void f_UpdateKomaPigWaterTempleActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0: /* the model, its zone, and its place of rest (unk7C, unk7E) */
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x64), D_801416E4) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x68);
        f_SetActorPartModel(actor->parts[1], 0x19, 0x10);
        f_SetActorAnimationAndBounds(actor, 0, 0);
        actor->unk6E = -1;
        actor->state++;
        actor->flags = 1;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->contactSide = 0;
        actor->behaviour = 0;
        actor->unkBF = 0;
        actor->animation = 0;
        actor->unk47 = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->scriptArg1 = 0;
        S16_AT(actor, 0x78) = 0;
        actor->zone = D_80146DDC[actor->subtype];
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveAreaPlaneSurfaceAnglesAtHeight(actor, actor->y);
        actor->y = g_GroundHeight_s16 + 0x28;
        S16_AT(actor, 0x7A) = g_GroundHeight_s16;
        actor->unk7C = actor->x;
        actor->unk7E = actor->z;
        f_ApplyTerrainProfileOrientationToActor(actor);
        actor->unk60 = g_GroundYaw_s16;
        actor->rotY = g_GroundYaw_s16;
        actor->mirrored = 0;
        /* look towards Tomba */
        if (f_IsTombaOnActorFacingSide2(actor) != 0) {
            actor->rotY = (g_GroundYaw_s16 + 0x800) & 0xFFF;
            actor->mirrored ^= 1;
        }
        break;
    case 1:
        f_QueueTemplePigWhenVisible(actor);
        /* a pause after a blow */
        if (actor->hitAngle != 0) {
            actor->hitAngle--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
                break;
            }
            actor->unk6A = f_AdvanceActorSkeletalAnimation(actor);
            /* 0 asleep, 1 on guard, 2 walks, 3 swims, 4-5 turning round, 6 throws something, 7 rushes, 8
             * jumps, 9 comes up, 10 waits */
            switch (actor->subState) {
            case 0:
                f_UpdateKomaPigWaterTempleComesUp(actor);
                break;
            case 1:
                f_UpdateKomaPigWaterTempleIdle1(actor);
                break;
            case 2:
                f_UpdateKomaPigWaterTempleMovement1(actor);
                break;
            case 3:
                f_UpdateKomaPigWaterTempleDives(actor);
                break;
            case 4:
                f_UpdateKomaPigWaterTempleState1_4(actor);
                break;
            case 5:
                f_UpdateKomaPigWaterTempleState1_5(actor);
                break;
            case 6:
                f_UpdateKomaPigWaterTempleShoots(actor);
                break;
            case 7:
                f_UpdateKomaPigWaterTempleSlidesOnItsBelly(actor);
                break;
            case 8:
                f_UpdateKomaPigWaterTempleState1_8(actor);
                break;
            case 9:
                f_UpdateKomaPigWaterTempleJumpsOutOfTheWater(actor);
                break;
            case 10:
                f_UpdateKomaPigWaterTempleState1_10(actor);
                break;
            }
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        break;
    case 2: /* hit: how it ends depends on subState */
        switch (actor->subState) {
        case 0: /* stunned */
        case 4:
        case 5:
        case 6:
            f_QueueTemplePigWhenVisible(actor);
            if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
                break;
            }
            if (actor->scriptArg1 == 0) {
                f_AdvanceActorSkeletalAnimation(actor);
            }
            f_UpdateTemplePigKnockdown(actor);
            break;
        case 1: /* grabbed or pushed */
            f_TestAndQueueActorForRender(actor);
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateKomaPigWaterTempleGrabbedByTomba(actor);
            break;
        case 10: /* leaves its Pig Ball */
            if ((s16)f_SpawnPigBallPickup(actor) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
            goto c2;
        case 11: /* leaves an Ice Candy */
            if (f_SpawnIceCandyPickup(actor, actor->parts[0], 2) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
        case 2:
        case 7:
        case 8:
        c2: /* thrown away */
            f_TestAndQueueActorForRender(actor);
            f_UpdateKomaPigWaterTempleState2_8(actor);
            break;
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        /* one frame more, so that its ring of stars goes first */
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
            break;
        }
        f_DestroyActor(actor);
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
s32 f_ClassifyTombaDistanceInFront(Actor *a);
extern u8 D_80146DE4[][16];
extern u8 D_80146E14[][16];
void f_UpdateKomaPigWaterTempleIdle1(u8 *a) {
    s32 r, k, t;

    if (f_CheckTemplePigWaterLevel(a) == -1) return;
    r = f_ClassifyTombaDistanceInFront(a);
    f_BobActorOnWater(a, 0x14, 0xC8);
    switch (a[6]) {
    case 0:
        f_SetActorAnimationAndBounds(a, 2, 2);
        S16_AT(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) > 0) break;
        f_SetActorAnimationAndBounds(a, 1, 2);
        S16_AT(a, 0x40) = 0x5A;
        if (f_IsTombaOnActorFacingSide2(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
        } else {
            a[6] = 3;
        }
        break;
    case 2:
        if (f_StepActorHalfTurn(a) != 0) {
            a[6]++;
        }
        break;
    case 3:
        if (f_IsTombaOnActorFacingSide2(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6] = 2;
            break;
        }
        if (r == 0) {
            if (--S16_AT(a, 0x40) != 0) break;
            a[5] = 10;
            a[6] = 2;
            S16_AT(a, 0x40) = 0x5A;
            break;
        }
        a[6] = 0;
        k = rand() & 0xF;
        if (a[0x2A] == 0x1C && a[0xBE] == 0 && S16_AT(a, 0x32) < -0x1D4B) {
            r = 3;
            k = 0xF;
            a[0x47] = 1;
        }
        a[5] = D_80146DE4[r - 1][k];
        S16_AT(a, 0x40) = D_80146E14[r - 1][k];
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
void f_UpdateKomaPigWaterTempleMovement1(u8 *a) {
    s32 st = a[6];
    s32 f = 0;

    switch (st) {
    case 0:
        if (f_CheckTemplePigWaterLevel(a) == -1) break;
        S16_AT(a, 0x44) = 0xC00;
        f_SetActorAnimationAndBounds(a, 3, 6);
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) < 11) {
            f = 1;
        } else if (a[0x5F] & 2) {
            f = (a[0xBE] ^ (a[0x5F] & 1)) ^ 1;
        }
        f |= (s16)f_AdvanceActorAndTestTerrainAhead(a);
        if (f_HoverActorAboveGround(a, 0, 0, 8) == -1) break;
        f_AlignActorYawToGround(a);
        if (f) {
            S16_AT(a, 0x40) = 10;
            f_SetActorAnimationAndBounds(a, 1, 10);
            a[6]++;
        }
        break;
    case 2:
        S16_AT(a, 0x44) -= 0x100;
        f_AdvanceActorAndTestTerrainAhead(a);
        if (f_HoverActorAboveGround(a, 0, 0, 8) == -1) break;
        f_AlignActorYawToGround(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 10;
            a[6] = 0;
            S16_AT(a, 0x40) = 2;
        }
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
s32 f_ClassifyTombaDistanceInFront(Actor *a);
void f_UpdateKomaPigWaterTempleDives(u8 *a) {
    s32 st = a[6];
    s32 f = 0;

    switch (st) {
    case 0:
        if (f_CheckTemplePigWaterLevel(a) == -1) break;
        f_SetActorAnimationAndBounds(a, 0xD, 6);
        a[0x5E] = 1;
        a[6]++;
        f_SpawnActorFootstepEffect(a, 0, 3);
        break;
    case 1:
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x7A) + 0xC8) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0xC8;
        S16_AT(a, 0x44) = 0x1800;
        S16_AT(a, 0x42) = 0xF;
        f_SetActorAnimationAndBounds(a, 4, 6);
        a[6]++;
        break;
    case 2:
        f_ClassifyTombaDistanceInFront(a);
        if (S16_AT(a, 0x70) < 0x259 && --S16_AT(a, 0x42) <= 0) {
            f_SetActorAnimationAndBounds(a, 1, 6);
            S16_AT(a, 0x78) = 0;
            S16_AT(a, 0x40) = 0;
            a[5] = 8;
            a[6] = 2;
            break;
        }
        if (--S16_AT(a, 0x40) <= 0) {
            f = 1;
        } else if (a[0x5F] & 2) {
            f |= (a[0xBE] ^ (a[0x5F] & 1)) ^ 1;
        }
        f |= (s16)f_AdvanceActorAndTestTerrainAhead(a);
        if (f_HoverActorAboveGround(a, 0xC8, 0, 8) == -1) break;
        f_AlignActorYawToGround(a);
        if (f) {
            a[5] = 9;
            a[6] = 0;
        }
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
extern u16 D_80146E4C[];
extern u16 D_80146E54[];
void f_UpdateKomaPigWaterTempleShoots(u8 *a) {
    s32 pos[3];
    s16 v[3];
    u8 *o;
    s16 r;

    if (f_CheckTemplePigWaterLevel(a) == -1) return;
    f_BobActorOnWater(a, 0x14, 0xC8);
    switch (a[6]) {
    case 0:
        f_SetActorAnimationAndBounds(a, 7, 6);
        S16_AT(a, 0x40) = 0x2D;
        a[6]++;
        S16_AT(pos, 2) = S16_AT(a, 0x2E) + ((rcos(S16_AT(a, 0x56)) * 90) >> 12);
        S16_AT(pos, 6) = S16_AT(a, 0x32) - 0x28;
        S16_AT(pos, 10) = S16_AT(a, 0x36) + ((-rsin(S16_AT(a, 0x56)) * 90) >> 12);
        o = f_SpawnMovingTransientEffectAtFixedPosition(0x905, pos, -10, a + 0x54);
        if (o != NULL) {
            S32_AT(o, 0x10) = (s32)a;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) != 0) break;
        S16_AT(a, 0x40) = 0xF;
        f_UpdateKomaPigWaterTempleState1_6_1(a);
        a[6]++;
        break;
    case 2:
        if (--S16_AT(a, 0x40) != 0) break;
        v[1] = S16_AT(a, 0x32) - D_80146E4C[S16_AT(a, 0x72)];
        r = D_80146E54[S16_AT(a, 0x72)];
        v[0] = S16_AT(a, 0x2E) + ((rcos(S16_AT(a, 0x56)) * r) >> 12);
        v[2] = S16_AT(a, 0x36) + ((-rsin(S16_AT(a, 0x56)) * r) >> 12);
        f_SpawnEnemyShotActor((s16)(S16_AT(a, 0x72) + 1), a, v);
        if (a[1] != 0) {
            f_PlaySoundEffect(0x88, 0x1D, 0x1E);
        }
        a[5] = 10;
        a[6] = 0;
        S16_AT(a, 0x40) = 6;
        break;
    case 3:
        if (S16_AT(a, 0x6A) != 1) break;
        a[5] = 10;
        a[6] = 0;
        S16_AT(a, 0x40) = 6;
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
s32 f_ClassifyTombaDistanceInFront(Actor *a);
void f_UpdateKomaPigWaterTempleSlidesOnItsBelly(u8 *a) {
    s32 f;

    switch (a[6]) {
    case 0:
        if (f_CheckTemplePigWaterLevel(a) == -1) break;
        f_SetActorAnimationAndBounds(a, 4, 6);
        S16_AT(a, 0x40) = 1;
        a[6]++;
        break;
    case 1:
        if (f_CheckTemplePigWaterLevel(a) == -1) break;
        if ((s16)f_BobActorOnWater(a, 0x64, 0x12C) == 0) break;
        if (--S16_AT(a, 0x40) > 0) break;
        S16_AT(a, 0x44) = 0x1E00;
        S16_AT(a, 0x40) = 0x32;
        a[6]++;
        break;
    case 2:
        f = (s16)f_AdvanceActorAndTestTerrainAhead(a);
        if (f_HoverActorAboveGround(a, 0, 1, 5) == -1) break;
        f_AlignActorYawToGround(a);
        if (a[0x5F] & 2) {
            f |= (a[0xBE] ^ (a[0x5F] & 1)) ^ 1;
        }
        if (f & 2) break;
        if (f == 0) {
            if (--S16_AT(a, 0x40) <= 0) {
                f = 1;
            } else if (f_IsTombaOnActorFacingSide2(a) != 0) {
                f_ClassifyTombaDistanceInFront(a);
                if (S16_AT(a, 0x70) >= 0xC8) {
                    f = 1;
                }
            }
            if (f == 0) break;
        }
        f_SetActorAnimationAndBounds(a, 0xC, 0xA);
        S16_AT(a, 0x6E) = 0;
        a[6]++;
        break;
    case 3:
        f_SpawnActorFootstepEffect(a, 3, 1);
        S16_AT(a, 0x44) -= 0x100;
        f_AdvanceActorAndTestTerrainAhead(a);
        if (f_HoverActorAboveGround(a, 0, 1, 5) == -1) break;
        f_AlignActorYawToGround(a);
        if (f_StepActorHalfTurn(a) != 0) {
            S16_AT(a, 0x44) = -S16_AT(a, 0x44);
            a[6]++;
        }
        break;
    case 4:
        f_SpawnActorFootstepEffect(a, 3, 2);
        S16_AT(a, 0x44) += 0x100;
        if (S16_AT(a, 0x44) >= 0) {
            S16_AT(a, 0x44) = -0x80;
        }
        f_AdvanceActorAndTestTerrainAhead(a);
        f = f_HoverActorAboveGround(a, 0, 1, 5);
        if (f == -1) break;
        f_AlignActorYawToGround(a);
        if (f != 0) {
            a[5] = 10;
            a[6] = 0;
            S16_AT(a, 0x40) = 4;
        }
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
s32 f_ClassifyTombaDistanceInFront(Actor *a);
extern s16 g_GroundFlags_s16;
/* The swimming pig comes near under the water and jumps out over Tomba, once or several times. */
void f_UpdateKomaPigWaterTempleState1_8(u8 *a) {
    s32 r;

    switch (a[6]) {
    case 0: /* go down */
        if (f_CheckTemplePigWaterLevel(a) == -1) break;
        f_SetActorAnimationAndBounds(a, 0xD, 6);
        a[0x5E] = 1;
        S16_AT(a, 0x40) = 0x2D;
        a[6]++;
        f_SpawnActorFootstepEffect(a, 0, 3);
        break;
    case 1: /* deep enough */
        S16_AT(a, 0x40)--;
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x7A) + 0xC8) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0xC8;
        f_SetActorAnimationAndBounds(a, 1, 6);
        a[6]++;
        break;
    case 2: /* wait there; hit = jump at once */
        if (a[0x47] != 0) {
            if (a[0xBE] != 0) {
                a[6] = 5;
                break;
            }
            S16_AT(a, 0x6E) = 0;
            a[6] = 4;
            break;
        }
        if (--S16_AT(a, 0x40) > 0) break;
        f_ClassifyTombaDistanceInFront(a);
        /* too far: come up instead (state 9) */
        if (S16_AT(a, 0x70) >= 0x12D) {
            a[5] = 9;
            a[6] = 1;
            break;
        }
        a[6]++;
    case 3: /* turn to Tomba first */
        if (f_IsTombaOnActorFacingSide2(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
            break;
        }
        a[6] = 5;
        break;
    case 4:
        if (f_StepActorHalfTurn(a) != 0) {
            a[6]++;
        }
        break;
    case 5: /* the jump: the slope of the way decides its direction */
        if (a[0x47] == 0) {
            S16_AT(a, 0x58) = f_GetPitchToTomba(a);
        } else {
            S16_AT(a, 0x58) = 0x100;
        }
        S16_AT(a, 0x4A) = -0x2400;
        S16_AT(a, 0x44) = (u32)(rsin(S16_AT(a, 0x58)) * 3) >> 1;
        a[0xBF] = 1;
        f_SetActorAnimationAndBounds(a, 0xF, 4);
        S16_AT(a, 0x40) = 1;
        a[6]++;
    case 6: /* out of the water */
        if (S16_AT(a, 0x7A) >= S16_AT(a, 0x32) - 0x8C) {
            f_SpawnActorFootstepEffect(a, 0xA, 0);
            a[0x5E] = 0;
            a[6]++;
        }
    case 7: /* going up */
        f_AdvanceActorAndTestTerrainAhead(a);
        S16_AT(a, 0x4A) += 0x180;
        if (S16_AT(a, 0x4A) >= 0) {
            f_SetActorAnimationAndBounds(a, 0x10, 4);
            S16_AT(a, 0x58) = 0;
            a[6] = 8;
            a[0xBF]++;
        } else if (f_SnapActorToTerrainAlongFacing(a, 0, -0x8C) != 0) {
            f_SetActorAnimationAndBounds(a, 0x10, 4);
            S16_AT(a, 0x4A) = 0;
            S16_AT(a, 0x58) = 0;
            a[6] = 8;
            a[0xBF]++;
        }
        f_AlignActorYawToGround(a);
        break;
    case 8: /* falling */
        f_AdvanceActorAndTestTerrainAhead(a);
        S16_AT(a, 0x4A) += 0x180;
        if (S16_AT(a, 0x4A) >= 0x1000) {
            S16_AT(a, 0x4A) = 0x1000;
        }
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x50);
        /* a wall */
        if (r == 1 || a[0x29] != 0) {
            if (S16_AT(a, 0x40) == 0) {
                /* turn back if that is not the way home (unk7C, unk7E) */
                if (f_TestWrappedAngleSide((s16)-ratan2((s16)(U16_AT(a, 0x7C) - U16_AT(a, 0x2E)), (s16)(U16_AT(a, 0x7E) - U16_AT(a, 0x36))), S16_AT(a, 0x56), 1) != 0) {
                    a[0xBE] ^= 1;
                    S16_AT(a, 0x56) = (S16_AT(a, 0x56) + 0x800) & 0xFFF;
                }
                S16_AT(a, 0x40)--;
            } else if (S16_AT(a, 0x40) > 0) {
                /* bounce, twice at most */
                S16_AT(a, 0x40)--;
            }
            a[0xBF] = 1;
            S16_AT(a, 0x4A) = -0x1400;
            a[6] = 7;
            if (a[1] != 0) {
                f_PlaySoundEffect(0xF, -5, 0);
            }
        } else if (r == 2) {
            /* down on something */
            /* ground of kind 7: gone */
            if (((*(u16 *)&g_GroundFlags_s16) & 0xF00) == 0x700) {
                a[4] = 3;
                return;
            }
            f_SpawnActorFootstepEffect(a, 0xA, 0);
            /* unk47 = it landed too high, it will have to jump again */
            if (a[0x2A] == 0x1C && S16_AT(a, 0x32) < -0x1D4C) {
                f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
                a[0x47] = 1;
            } else if (a[3] >= 4 && g_GroundHeight_s16 >= -0x1388) {
                if (a[1] != 0) {
                    f_PlaySoundEffect(0x1B, 0, 0);
                    f_SpawnActorImpactEffectPair(a + 0x2C);
                }
                a[4] = 3;
            } else {
                a[0x47] = 0;
            }
            S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
            a[6]++;
        }
        f_AlignActorYawToGround(a);
        break;
    case 9: /* slow down under the water */
        S16_AT(a, 0x44) -= 0x100;
        if (S16_AT(a, 0x44) <= 0) {
            S16_AT(a, 0x44) = 0;
        }
        f_AdvanceActorAndTestTerrainAhead(a);
        S16_AT(a, 0x4A) -= 0x140;
        if (S16_AT(a, 0x4A) > 0) break;
        a[0xBF] = 0;
        f_SetActorAnimationAndBounds(a, 1, 6);
        a[6]++;
        break;
    case 10: /* come up again, or repeat it */
        if (f_CheckTemplePigWaterLevel(a) == -1) break;
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) > S16_AT(a, 0x7A) + 0x28) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0x28;
        f_SpawnActorFootstepEffect(a, 0, 3);
        if (a[0x47] == 0) {
            a[5] = 0xA;
            a[6] = 1;
        } else {
            a[6] = 0;
        }
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
void f_UpdateKomaPigWaterTempleJumpsOutOfTheWater(u8 *a) {
    u8 *o;

    if (f_CheckTemplePigWaterLevel(a) == -1) return;
    switch (a[6]) {
    case 0:
        f_SetActorAnimationAndBounds(a, 1, 6);
        a[6]++;
        break;
    case 1:
        if (S16_AT(a, 0x7A) >= S16_AT(a, 0x32) - 0x8C) {
            f_SpawnActorFootstepEffect(a, 0, 3);
            a[6]++;
        }
    case 2:
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) > S16_AT(a, 0x7A) + 0x28) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0x28;
        f_SetActorAnimationAndBounds(a, 5, 6);
        S16_AT(a, 0x40) = 0x3C;
        a[0x5E] = 0;
        a[6] = 3;
        break;
    case 3:
        f_BobActorOnWater(a, 0x14, 0xC8);
        if (U16_AT(S32_AT(a, 0x38), 4) != 1) break;
        o = f_SpawnTransientEffectAtFixedPosition(0x904, a + 0x2C, -10);
        if (o != NULL) {
            S32_AT(o, 0x10) = (s32)a;
        }
        a[6]++;
        break;
    case 4:
        f_BobActorOnWater(a, 0x14, 0xC8);
        if (--S16_AT(a, 0x40) > 0) break;
        if (S16_AT(a, 0x78) == 0) {
            a[5] = 10;
            a[6] = 0;
            S16_AT(a, 0x40) = 6;
        } else {
            a[5] = 0;
            a[6] = 0;
            f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 0x10);
            f_SetActorAnimationAndBounds(a, 0, 6);
            S16_AT(a, 0x78) = 0;
        }
        break;
    }
}

s32 f_CheckTemplePigWaterLevel();
s32 f_ClassifyTombaDistanceInFront(Actor *a);
void f_UpdateKomaPigWaterTempleState1_10(u8 *a) {
    s32 st;
    s16 dx, dz;

    if (f_CheckTemplePigWaterLevel(a) == -1) return;
    f_BobActorOnWater(a, 0x14, 0xC8);
    st = a[6];
    switch (st) {
    case 0:
        f_SetActorAnimationAndBounds(a, 2, S16_AT(a, 0x40));
    case 1:
        S16_AT(a, 0x40) = 0x5A;
        a[6] = 2;
        break;
    case 2:
        if (f_ClassifyTombaDistanceInFront(a) != 0) goto hit;
        if (--S16_AT(a, 0x40) != 0) break;
        dx = U16_AT(a, 0x7C) - U16_AT(a, 0x2E);
        dz = U16_AT(a, 0x7E) - U16_AT(a, 0x36);
        S16_AT(a, 0x78) = 1;
        S16_AT(a, 0x40) = SquareRoot0(dx * dx + dz * dz) / 24;
        if (f_TestWrappedAngleSide((s16)-ratan2(dx, dz), S16_AT(a, 0x56), 0) != 0) {
            a[5] = 3;
            a[6] = 0;
        } else {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
        }
        break;
    hit:
        a[5] = 1;
        a[6] = 1;
        S16_AT(a, 0x40) = 0x1E;
        break;
    case 3:
        if (f_StepActorHalfTurn(a) != 0) {
            a[5] = 3;
            a[6] = 0;
        }
        break;
    }
}

#define SPH(x) (*(s16 *)(x))
#define SPHU(x) (*(u16 *)(x))
/* The swimming pig stunned: it falls to the water, floats there for a while and wakes up. */
void f_UpdateTemplePigKnockdown(u8 *a) {
    s32 r;
    u16 v;

    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0: /* the ring of stars and the face */
        if (a[1] != 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 0xF);
        f_SetActorAnimationAndBounds(a, 0x12, 0);
        f_ApplyAreaPlaneDirectionToActor(a);
        /* stop a turn it had not finished */
        if (S16_AT(a, 0x6E) != -1) {
            v = (*(u16 *)&g_GroundYaw_s16);
            S16_AT(a, 0x6E) = -1;
            S16_AT(a, 0x60) = v;
            if (a[0xBE] != 0) {
                S16_AT(a, 0x56) = (v + 0x800) & 0xFFF;
            } else {
                S16_AT(a, 0x56) = v;
            }
        }
        S16_AT(a, 0x50) = 0x100;
        a[0xBF] = 2;
        S16_AT(a, 0x40) = 0x64;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x44) = 0;
        a[0x2B] = 0;
        /* blue and stopped, or red */
        switch (a[5]) {
        case 4:
            f_SetActorRenderTint(a, 0x60, 0x60, 0x81);
            S16_AT(a, 0x74) = 1;
            break;
        case 5:
            f_SetActorRenderTint(a, 0xFF, 0x40, 0x40);
            S16_AT(a, 0x74) = 0;
            break;
        }
        /* it was already in the water */
        if (S16_AT(a, 0x32) >= S16_AT(a, 0x7A)) {
            a[6] = 3;
            a[0x46] = 0;
            f_SetActorAnimationAndBounds(a, 0x11, 8);
            break;
        }
        a[6]++;
        break;
    case 1: /* falling */
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x1800) {
            S16_AT(a, 0x4A) = 0x1800;
        }
        S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 7;
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x50);
        /* against something: caught there */
        if (r == 1 || a[0x29] != 0) {
            a[0x46] = 1;
            a[6] = 4;
        } else if (r == 2) {
            /* ground of kind 7: gone */
            if (((*(u16 *)&g_GroundFlags_s16) & 0xF00) == 0x700) {
                a[4] = 3;
                return;
            }
            /* into deep water: gone */
            if (a[3] >= 4 && g_GroundHeight_s16 >= -0x1388) {
                if (a[1] != 0) {
                    f_PlaySoundEffect(0x1B, 0, 0);
                    f_SpawnActorImpactEffectPair(a + 0x2C);
                }
                a[4] = 3;
                return;
            }
            f_SpawnActorFootstepEffect(a, 0, 3);
            /* it landed too high (see f_UpdateKomaPigWaterTempleState1_8) */
            if (a[0x2A] == 0x1C && S16_AT(a, 0x32) < -0x1D4C) {
                a[0x47] = 1;
            } else {
                a[0x47] = 0;
            }
            a[0x46] = 0;
            S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
            f_SetActorAnimationAndBounds(a, 0x11, 8);
            S16_AT(a, 0x50) = 0x180;
            a[6]++;
        }
        f_AlignActorYawToGround(a);
        break;
    case 2: /* up again to the surface */
        S16_AT(a, 0x4A) -= S16_AT(a, 0x50);
        S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 7;
        if (S16_AT(a, 0x4A) > 0) break;
        a[6]++;
        break;
    case 3:
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) > S16_AT(a, 0x7A) + 0x28) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0x28;
        a[6]++;
        break;
    case 4: /* float for a while */
        if (a[0x46] == 0) {
            f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
            if ((u16)(U16_AT(a, 0x7A) - (*(u16 *)&g_GroundHeight_s16) + 0x140) < 0x281) {
                S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
                f_BobActorOnWater(a, 0x64, 0x12C);
            } else {
                S16_AT(a, 0x4A) = 0;
                a[6] = 1;
                f_SetActorAnimationAndBounds(a, 0x12, 4);
            }
        } else {
            S16_AT(a, 0x32) += 8;
            if (f_ProbeActorTerrainAlongFacing(a, 0, 0x50) == 2 && g_GroundHeight_s16 <= S16_AT(a, 0x32) && ((*(u16 *)&g_GroundFlags_s16) & 0xF00) == 0x100) {
                a[0x46] = 0;
                S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
            }
        }
        /* awake */
        if (--S16_AT(a, 0x40) != 0) break;
        a[0] = 1;
        a[4] = 1;
        f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 1);
        if (a[0x46] == 0) {
            /* on guard, or jump again */
            if (a[0x47] == 0) {
                a[5] = 1;
                a[6] = 1;
                f_SetActorAnimationAndBounds(a, 1, 6);
                S16_AT(a, 0x40) = 0x1E;
            } else {
                a[5] = 8;
                a[6] = 0;
            }
        } else {
            /* it falls down first */
            a[5] = 8;
            a[6] = 8;
            f_SetActorAnimationAndBounds(a, 0x10, 8);
            S16_AT(a, 0x44) = 0x800;
            S16_AT(a, 0x40) = 0;
            a[0xBF] = 2;
        }
        a[7] = 0;
        a[0xD] = 0;
        S16_AT(a, 0x74) = 0;
        a[0x1B] &= 0xBF;
        break;
    }
}

void f_UpdateKomaPigWaterTempleState2_8(Actor *actor) {
    s32 dx, dy, dz;

    switch (actor->step) {
    case 0:
        actor->zone = g_TombaZone_s8Array;
        actor->tintCode &= 0xBF;
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x19, 0xF);
        f_SetActorAnimationAndBounds(actor, 0x14, 0);
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 0) != 0) {
            actor->velX = -rcos(actor->rotY) >> 4;
            actor->velZ = rsin(actor->rotY) >> 4;
        } else {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        switch (actor->subState) {
        case 7:
            f_SetActorRenderTint(actor, 0x60, 0x60, 0x81);
            break;
        case 8:
            f_SetActorRenderTint(actor, 0xFF, 0x40, 0x40);
            break;
        }
        if (actor->active != 0) {
            f_PlaySoundEffect(0x86, 0, 0);
        }
        actor->timer = 0x14;
        actor->step++;
        break;
    case 1:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        actor->rotZ += 0x180;
        f_ResolveActorAreaPlanePosition(actor);
        if (actor->timer != 0) {
            actor->timer--;
        } else if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x5A, 0x5A) != 0) {
            if (actor->active != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(POS(actor));
            }
            actor->state = 3;
            break;
        }
        actor->velY += 0x30;
        if (actor->velY > 0x1000) {
            actor->velY = 0x1000;
        }
        break;
    }
}

/* Turns the actor half a circle, 0x80 a frame. Returns 1 when it has turned round. */
s32 f_StepActorHalfTurn(T4814 *a)
{
    switch (a->x6E) {
    case 0:
        if (a->xBE) {
            a->x4E = -0x80;
            a->x6C = a->x56 - 0x800;
        } else {
            a->x4E = 0x80;
            a->x6C = a->x56 + 0x800;
        }
        a->x6E++;
    case 1:
        a->x56 += a->x4E;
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

extern s16 g_Tomba_appearanceFlags;
extern s32 f_IsTemplePigSectionVisible();
/* 0 = Tomba is not in front or too far, then 1, 2, 3 the closer Tomba is. */
s32 f_ClassifyTombaDistanceInFront(Actor *actor)
{
    s16 dx, dz;
    s16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (!f_IsTemplePigSectionVisible(actor)) {
        return 0;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    d = SquareRoot0(dx * dx + dz * dz);
    S16_AT(actor, 0x70) = d;
    if (d >= 0x5DD) {
        return 0;
    }
    if (d >= 0x3E9) {
        return 1;
    }
    if (d >= 0x191) {
        return 2;
    }
    return 3;
}

/* Moves the actor and tests the terrain ahead. Returns 1 at a wall or a long drop. */
s32 f_AdvanceActorAndTestTerrainAhead(Actor *actor)
{
    s16 v;
    s16 ang;

    if (actor->mirrored == 0) {
        v = actor->speed;
        ang = actor->unk60;
    } else {
        v = -actor->speed;
        ang = (actor->unk60 + 0x800) & 0xFFF;
    }
    POS_X(actor) += actor->velX * v;
    POS_Z(actor) += actor->velZ * v;
    if (actor->unkBF) {
        actor->y += actor->velY >> 7;
    } else {
        POS_Y(actor) += actor->velY * v;
        actor->y += 8;
    }
    f_ResolveActorAreaPlanePosition(actor);
    if (f_ResolveActorRadialTerrainContact(actor, 0x64, 0, ang)) {
        return 1;
    }
    if (f_TestActorRadialTerrainContact(actor, 0x12C, 0, ang)) {
        return 1;
    }
    f_ClassifyActorTerrainAtOffset(actor, 0x1F4, 0x8C, ang);
    return actor->y < g_GroundHeight_s16 - 0x1F4;
}

void f_SpawnActorFootstepEffect(Actor *actor, s32 k, s32 mode) {
    s16 w[6];
    s16 v[3];
    s16 ang;
    if (actor->active == 0) {
        return;
    }
    switch (mode) {
    case 0:
        v[0] = actor->x;
        v[2] = actor->z;
        v[1] = U16_AT(actor, 0x7A);
        f_SpawnEffect914AtPoint(9, v, k);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    case 1:
    case 2:
        if (*(u16 *)g_FrameCounter & 1) {
            if (mode & 2) {
                mode = 0;
            }
            if (actor->mirrored == 0) {
                mode ^= 1;
            }
            if (mode != 0) {
                ang = actor->unk60 + 0x800;
            } else {
                ang = actor->unk60;
            }
            v[0] = actor->x + ((rcos(ang) << 6) >> 12);
            v[2] = actor->z - ((rsin(ang) << 6) >> 12);
            v[1] = U16_AT(actor, 0x7A);
            f_SpawnTemplePigSplash(0xA, v, k, ang);
        }
        if ((*(u16 *)g_FrameCounter & 3) == 0) {
            f_PlaySoundEffect(7, 5, -0x4B);
        }
        break;
    case 3:
        w[1] = actor->x;
        w[5] = actor->z;
        w[3] = U16_AT(actor, 0x7A);
        f_SpawnRippleEffect(w, -0xA, 0x14, 0x64);
        f_PlaySoundEffect(0x88, 8, -0x32);
        break;
    }
}

extern u8 D_80149190[];
extern s16 D_80146E7C;
extern s16 D_80146E88[][3];
s32 f_StartTemplePigFallWhenWaterDrops(Actor *actor) {
    s16 *t;

    f_ResolveAreaPlaneSurfaceAnglesAtHeight(actor, actor->y);
    if (S16_AT(actor, 0x7A) < g_GroundHeight_s16 - 0x1F4) {
        actor->subState = 8;
        actor->step = 8;
        actor->timer = 0;
        f_StartActorSkeletalAnimationBlend(actor, D_80149190, 0x10, 4);
        {
            s32 i = D_80146E7C;
            s16 (*tbl)[3] = D_80146E88;

            t = tbl[i];
        }
        actor->radius = t[0];
        actor->width = t[0] * 2;
        actor->heightOffset = t[1];
        actor->height = t[2];
        if (actor->unk6E != -1) {
            actor->unk6E = -1;
        }
        if (S16_AT(actor, 0x7A) < -0x1B57) {
            actor->mirrored = 1;
        } else if (S16_AT(actor, 0x7A) < -0x157C) {
            actor->mirrored = 0;
        } else {
            actor->mirrored = 1;
        }
        if (actor->mirrored != 0) {
            actor->rotY = (actor->unk60 + 0x800) & 0xFFF;
        } else {
            actor->rotY = actor->unk60;
        }
        actor->speed = 0x1000;
        actor->velY = 0;
        actor->unkBF = 2;
        return 1;
    }
    S16_AT(actor, 0x7A) = g_GroundHeight_s16;
    return 0;
}

s32 f_CheckTemplePigWaterLevel();
void f_UpdateKomaPigWaterTempleComesUp(u8 *a) {
    s32 r;

    if (f_CheckTemplePigWaterLevel(a) == -1) return;
    r = f_ClassifyTombaDistanceInFront(a);
    f_BobActorOnWater(a, 100, 300);
    switch (a[6]) {
    case 0:
        if (r > 0) {
            a[6] = 1;
            S16_AT(a, 0x40) = 0x4B;
        }
        break;
    case 1:
        if (r <= 0) {
            a[6] = 0;
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 6;
            f_SetActorPartModel(*(s32 *)(a + 0xC4), 0x19, 1);
            f_SetActorAnimationAndBounds(a, 1, 6);
            a[6]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 1;
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateKomaPigWaterTempleState1_4(u8 *a)
{
    if (f_CheckTemplePigWaterLevel(a) != -1) {
        f_BobActorOnWater(a, 0x14, 0xC8);
        switch (a[6]) {
        case 0:
            f_SetActorAnimationAndBounds(a, 2, 4);
            a[6]++;
            break;
        case 1:
            if (--*(s16 *)(a + 0x40) == 0) {
                a[5] = 0xA;
                a[6] = 1;
            }
            break;
        }
    }
}

void f_UpdateKomaPigWaterTempleState1_5(Actor *actor) {
    u16 temp_v0;
    u8 temp_v1;

    if (f_CheckTemplePigWaterLevel() != -1) {
        f_BobActorOnWater(actor, 0x64, 0x12C);
        temp_v1 = actor->step;
        switch (temp_v1) {                          /* irregular */
        case 0:
            f_SetActorPartModel(AS_S32(actor->parts[1]), 0x19, 0x10);
            f_SetActorAnimationAndBounds(actor, 0, 6);
            actor->step = (u8) (actor->step + 1);
            return;
        case 1:
            temp_v0 = actor->timer - 1;
            actor->timer = temp_v0;
            if ((temp_v0 << 0x10) == 0) {
                f_SetActorPartModel(AS_S32(actor->parts[1]), 0x19, 1);
                actor->subState = 0xA;
                actor->step = 0U;
                actor->timer = 6U;
            }
            break;
        }
    }
}

void f_UpdateKomaPigWaterTempleGrabbedByTomba(Actor *actor) {
    if (actor->step == 0) {
        actor->tintCode = (u8) (actor->tintCode & 0xBF);
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x19, 0xF);
        f_SetActorAnimationAndBounds(actor, 0x12, 4);
        f_AddEvilPigRobePower(8);
        f_PlaySoundEffect(0x85, 0, 0);
        actor->step = (u8) (actor->step + 1);
    }
}

s32 f_CheckTemplePigWaterLevel(Actor *a0)
{
    f_ResolveActorAreaPlanePosition(a0);
    if (f_StartTemplePigFallWhenWaterDrops(a0) != 0) {
        return -1;
    }
    return 0;
}

void f_UpdateKomaPigWaterTempleState1_6_1(Actor *actor) {
    s16 temp_v0;

    if (((s32 (*)())f_ClassifyTombaDistanceInFront)() < 2) {
        if (S16_AT(actor, 0x70) < 0x47F) {
            actor->scriptCommand = 1;
        } else {
            goto block_4;
        }
    } else {
        temp_v0 = f_GetPitchToTomba(actor);
        if (temp_v0 < 0x1FE) {
block_4:
            actor->scriptCommand = 2;
        } else if (temp_v0 < 0x352) {
            actor->scriptCommand = 1;
        } else {
            actor->scriptCommand = 0;
        }
    }
    f_SetActorAnimationAndBounds(actor, actor->scriptCommand + 8, 4);
}

s32 f_GetPitchToTomba(Actor *actor)
{
    s16 dx = g_TombaX_s8Array - actor->x;
    s16 dz = g_TombaZ_s8Array - actor->z;
    s16 dy = g_TombaY - actor->y;
    return (ratan2((s16)dy, (s16)SquareRoot0(dx * dx + dz * dz)) + 0x400) & 0xFFF;
}

extern s8 g_TombaZ_s8Array_2[];
extern s8 g_TombaX_s8Array_2[];
/* Is Tomba on the side the actor faces? Always 0 while one of Tomba's 0x8200 appearance flags is set. */
s32 f_IsTombaOnActorFacingSide2(Actor *actor) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array_2 - actor->x;
    dz = *(u16 *)g_TombaZ_s8Array_2 - actor->z;
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->rotY, 0) != 0;
}

s32 f_QueueTemplePigWhenVisible(Actor *a0)
{
    if (f_IsTemplePigSectionVisible(a0) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(a0);
}

s32 f_IsTemplePigSectionVisible(Actor *actor)
{
    u8 s;
    switch (actor->subtype) {
    case 0:
    case 1:
        if (g_TombaZone_s8Array < 11) {
            break;
        }
        return 0;
    case 2:
    case 3:
        s = g_TombaZone_s8Array;
        if (s < 11) {
            if (s != 7) {
                return 0;
            }
        }
        break;
    case 4:
    case 5:
        if (g_TombaZone_s8Array < 25) {
            return 0;
        }
        break;
    }
    return 1;
}

extern u16 D_80146E44[];
/* Makes the actor bob a little above the ground. */
s32 f_HoverActorAboveGround(Actor *actor, s32 x, s32 k, s32 sh)
{
    s16 v;
    s16 w;
    u16 m;

    if (f_StartTemplePigFallWhenWaterDrops(actor) != 0) {
        return -1;
    }
    m = *(u16 *)g_FrameCounter;
    MEMBER_AT(u16, actor, 0x32) = g_GroundHeight + (x + 0x28);
    v = m & D_80146E44[(s16)k];
    w = v << (s16)k;
    U16_AT(actor, 0x32) += rsin(v << (k + 6)) >> sh;
    if (v == 0 || w == 0x20) {
        return 1;
    }
    return 0;
}

extern s8 g_GroundYaw[];
/* Takes the heading from the ground; the actor faces along it, or the other way when mirrored. */
void f_AlignActorYawToGround(Actor *actor) {
    u16 temp_a0;

    if (actor->unkBF != 0) {
        f_ApplyAreaPlaneDirectionToActor();
    } else {
        f_ApplyTerrainProfileOrientationToActor(actor);
    }
    temp_a0 = *((u16 *)g_GroundYaw);
    actor->unk60 = temp_a0;
    if (actor->unk6E == -1) {
        if (actor->mirrored == 0) {
            actor->rotY = temp_a0;
            return;
        }
        actor->rotY = (u16) ((temp_a0 + 0x800) & 0xFFF);
    }
}

/* Makes the actor bob on water and leaves a ripple twice in every 64 frames. */
s32 f_BobActorOnWater(Actor *actor, s32 x, s32 y)
{
    u8 *q;
    s16 t = g_FrameCounter_u16 & 0x3F;

    if (actor->active != 0) {
        if (t == 0 || t == 0x20) {
            q = (u8 *)f_SpawnRippleEffect(POS(actor), -10, (s16)x, (s16)y);
            if (q != NULL) {
                *(u16 *)(q + 0x2E) = U16_AT(actor, 0x7A);
            }
        }
    }
    AS_U16(actor->y) = U16_AT(actor, 0x7A) + ((rsin(t << 6) >> 7) + 0x28);
    if (t == 0 || t == 0x20) {
        return 1;
    }
    return 0;
}

extern s16 D_80146E5C[];
/* Starts an animation and takes the collision cylinder that goes with it. */
void f_SetActorAnimationAndBounds(Actor *actor, s32 k, s32 m)
{
    s16 *p;
    s32 i = m;

    if (i == 0) {
        f_StartActorSkeletalAnimation(actor, D_80149190, k);
    } else {
        f_StartActorSkeletalAnimationBlend(actor, D_80149190, k, (s16)i);
    }
    i = D_80146E5C[k];
    {
        s16 (*tbl)[3] = D_80146E88;
        p = tbl[i];
    }
    actor->radius = p[0];
    actor->width = p[0] * 2;
    actor->heightOffset = p[1];
    actor->height = p[2];
}

extern u8 D_800BFA33_u8;
extern u8 D_8014175C[];
extern u8 D_80149588[];
extern u8 D_80146E9C[];
u8 *f_SpawnCrabSpikeActor(Actor *a0);
s32 f_IsTombaOnActorFacingSide(Actor *a);
/* A crab that holds a spike (f_UpdateCrabSpikeActor). Kind 0 carries the thing Tomba needs; once taken it is
 * an ordinary one. */
void f_UpdateCrabActor(u8 *a) {
    s32 st = a[4];
    u8 *g;
    u8 *o;
    s32 t;

    switch (st) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x12, S32_AT(g, 0x5C), D_8014175C) != 0) break;
        S32_AT(a, 0x3C) = S32_AT(g, 0x60);
        /* already taken: the other look */
        if (a[3] == 0) {
            if (D_800BFA33_u8 != 0) {
                a[3] = 1;
            }
        }
        /* the other models for the head and hands */
        if (a[3] != 0) {
            f_SetActorPartModel(S32_AT(a, 0xCC), 0x17, 0x13);
            f_SetActorPartModel(S32_AT(a, 0xD0), 0x17, 0x14);
            f_SetActorPartModel(S32_AT(a, 0xD4), 0x17, 0x15);
        }
        a[4]++;
        f_StartActorSkeletalAnimation(a, D_80149588, 0);
        S16_AT(a, 0x80) = 0x78;
        S16_AT(a, 0x82) = 0xF0;
        S16_AT(a, 0x84) = 0x64;
        S16_AT(a, 0x86) = 0x78;
        a[0x47] = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x68) = 0;
        S16_AT(a, 0x74) = 0;
        a[0x2A] = D_80146E9C[a[3]];
        f_ResolveActorAreaPlanePosition(a);
        f_ProbeActorTerrainAlongFacing(a, 0, 0x212);
        f_ApplyTerrainProfileOrientationToActor(a);
        {
        u16 ang = *(u16 *)&g_GroundYaw_s16;
        a[0xBE] = 0;
        S16_AT(a, 0x60) = ang;
        S16_AT(a, 0x56) = ang;
        }
        /* look towards Tomba */
        if (f_IsTombaOnActorFacingSide(a) != 0) {
            S16_AT(a, 0x56) = (g_GroundYaw_s16 + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        a[0x46] = 1;
        a[0xBF] = 1;
        o = f_SpawnCrabSpikeActor(a);
        S32_AT(a, 0x10) = (s32)o;
        /* what it holds is another actor; unk5E = it has nothing */
        if (o != NULL) {
            a[0x5E] = 0;
        } else {
            a[0x5E] = 1;
        }
        f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
        S16_AT(a, 0x7A) = g_GroundHeight_s16;
        S16_AT(a, 0x7C) = U16_AT(a, 0x2E);
        S16_AT(a, 0x7E) = U16_AT(a, 0x36);
        break;
    case 1:
        f_QueueCrabWhenVisible(a);
        /* a pause after a blow */
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem != 0) break;
            if (g_ScriptedInteractionMode != 0) break;
            /* Tomba is in zone 0xA: give up what it was doing and hide in the water */
            if (a[5] != 0 && g_TombaZone_s8Array == 0xA) {
                t = S16_AT(a, 0x6E);
                a[0] = 2;
                a[6] = 3;
                a[5] = 0;
                a[0x46] = 1;
                if (t == -1) {
                    a[0xBF] = 1;
                    f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 0x10);
                    f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
                    S16_AT(a, 0x7A) = g_GroundHeight_s16;
                }
            }
            S16_AT(a, 0x6A) = f_AdvanceActorSkeletalAnimation(a);
            /* hidden, 1 on guard, 2-4 attacks */
            switch (a[5]) {
            case 0:
                f_UpdateCrabState1_0(a);
                break;
            case 1:
                f_UpdateCrabState1_1(a);
                break;
            case 2:
                f_UpdateCrabAttack1(a);
                break;
            case 3:
                f_UpdateCrabAttack2(a);
                break;
            case 4:
                f_UpdateCrabAttack3(a);
                break;
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
            f_PullTombaIntoCrabClaw(a);
        }
        a[0x47] = 0;
        break;
    case 2: /* hit: how it ends depends on subState */
        switch (a[5]) {
        case 0: /* stunned, for a while */
        case 4:
        case 5:
        case 6:
            f_QueueCrabWhenVisible(a);
            if (g_UsingItem != 0) break;
            if (g_ScriptedInteractionMode != 0) break;
            if (S16_AT(a, 0x74) == 0) {
                f_AdvanceActorSkeletalAnimation(a);
            }
            f_StartCrabHitReaction(a);
            break;
        case 1: /* grabbed or pushed */
            f_QueueCrabWhenVisible(a);
            f_AdvanceActorSkeletalAnimation(a);
            f_UpdateCrabCarriedState(a);
            break;
        case 0xB: /* leaves an Ice Candy */
            if (f_SpawnIceCandyPickup(a, S32_AT(a, 0xC0), 2) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2: /* thrown away */
        case 7:
        case 8:
            f_QueueCrabWhenVisible(a);
            f_UpdateCrabDefeated(a);
            break;
        case 0xFF: /* a piece of it that is left behind for a moment */
            f_QueueCrabWhenVisible(a);
            switch (a[6]) {
            case 0:
                if (--S16_AT(a, 0x40) == 0) {
                    a[6]++;
                }
                break;
            case 1:
                S16_AT(a, 0x32) += 0xA;
                if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                    f_SpawnCrabEffects(a, 6, 0);
                    a[4] = 3;
                }
                break;
            }
            break;
        case 9: /* breaks at once, leaving that piece and what it carried */
            f_SpawnCrabLostShell(a);
            if (a[3] == 0 && f_SpawnWaterTempleQuestItemPickupActor(a) != 0) {
                S32_AT(S32_AT(a, 0xD4), 0x40) = 0;
                D_800BFA33_u8 = 1;
            }
            a[4] = 3;
            return;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        if (a[0x1B] & 0x40) {
            a[0x1B] &= 0xBF;
        } else {
            f_DestroyActor(a);
        }
        break;
    }
}

s32 f_GetCrabDistanceBand(Actor *a);
void f_SpawnCrabWalkRipple(Actor *a);
void f_SpawnCrabEffects(Actor *a, s32 idx, s32 kind);
s32 f_IsTombaOnActorFacingSide(Actor *a);
s32 f_StepActorHalfTurn3(T4814 *a);
void f_UpdateCrabState1_0(u8 *a) {
    s32 d = 0;
    s32 r = f_GetCrabDistanceBand(a);
    f_SpawnCrabWalkRipple(a);
    switch (a[6]) {
    case 0:
        if (r > 0) {
            a[6] = 1;
            S16_AT(a, 0x40) = 1;
        }
        break;
    case 1:
        if (r > 0) {
            if (--S16_AT(a, 0x40) == 0) {
                a[7] = 0;
                a[6]++;
            }
        } else {
            a[6] = 0;
        }
        break;
    case 2:
        switch (a[7]) {
        case 0:
            if (S16_AT(a, 0x6E) != -1) break;
            S16_AT(a, 0x40) = 6;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 1, 6);
            a[7]++;
        case 1:
            if (S16_AT(a, 0x7A) >= S32_AT(S32_AT(a, 0xC0), 0x30) - 0x8C) {
                a[0] = 1;
                f_SpawnCrabEffects(a, 0, 1);
                a[7]++;
            }
        case 2:
            d = 1;
            if (--S16_AT(a, 0x40) == 0) {
                a[0] = d;
                a[5] = d;
                a[6] = 0;
                a[7] = 0;
                a[0xBF] = 0;
            }
            break;
        }
        break;
    case 3:
        if (g_TombaZone_s8Array == 0xA) {
            S16_AT(a, 0x40) = 0x3C;
        } else if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
    if (d == 0) {
        if (S16_AT(a, 0x6E) == -1) {
            if (f_IsTombaOnActorFacingSide(a) != 0) {
                S16_AT(a, 0x6E) = 0;
            }
        } else {
            f_StepActorHalfTurn3(a);
        }
    }
}

s32 f_IsTombaOnActorFacingSide(Actor *a);
/* The crab on guard: looks around, walks, turns, attacks or gets out of the way. */
void f_UpdateCrabState1_1(u8 *a) {
    /* r = how near Tomba is: 0 out of reach, -1 far, 1 and 2 near */
    s32 r = f_GetCrabDistanceBand(a);
    s32 k;
    s32 v;

    switch (a[6]) {
    case 0: /* on guard, 1 walking, 2 standing for a while, 3 jumping back */
        switch (a[7]) {
        case 0:
            if (rand() & 1) {
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 3, 4);
                S16_AT(a, 0x40) = 0x1E;
            } else {
                S16_AT(a, 0x40) = 0;
            }
            a[7]++;
            break;
        case 1:
            /* Tomba comes at it with a weapon: jump back */
            if (f_UpdateCrabState1_1_2(a) != 0) {
                a[6] = 3;
                a[7] = 0;
                break;
            }
            if (--S16_AT(a, 0x40) > 0) break;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 1, 8);
            S16_AT(a, 0x40) = 0x96;
            a[7]++;
            break;
        case 2:
            /* he is behind: turn round */
            if (f_IsTombaOnActorFacingSide(a) != 0) {
                f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
                v = *(u16 *)&g_GroundHeight_s16;
                S16_AT(a, 0x40) = 6;
                S16_AT(a, 0x7A) = v;
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 6);
                a[7]++;
                break;
            }
            /* far away for long enough: hide in the water */
            if (r < 0) {
                if (--S16_AT(a, 0x40) != 0) break;
                a[0] = 2;
                a[0xBF] = 1;
                f_ResolveAreaPlaneSurfaceAnglesAtHeight(a, S16_AT(a, 0x32));
                {
                    u16 y = *(u16 *)&g_GroundHeight_s16;
                    a[5] = 0;
                    a[6] = 0;
                    S16_AT(a, 0x7A) = y;
                }
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 8);
                break;
            }
            /* near: walk or wait */
            if (r < 2) {
                S16_AT(a, 0x68) = 1;
                k = rand() & 0xF;
                if (k < 2) {
                    a[6] = 1;
                    a[7] = 0;
                    S16_AT(a, 0x40) = 0x5A;
                } else if (k < 6) {
                    a[6] = 1;
                    a[7] = 0;
                    S16_AT(a, 0x40) = 0x3C;
                } else if (k < 0xB) {
                    a[6] = 2;
                    S16_AT(a, 0x40) = 0x5A;
                    f_StartActorSkeletalAnimationBlend(a, D_80149588, 1, 8);
                } else {
                    a[6] = 2;
                    S16_AT(a, 0x40) = 0x5A;
                    f_StartActorSkeletalAnimationBlend(a, D_80149588, 2, 8);
                }
            } else {
                /* nearer: walk a little, or one of three attacks */
                k = rand() & 0xF;
                S16_AT(a, 0x68) = 0;
                if (k < 2) {
                    a[6] = 1;
                    a[7] = 0;
                    S16_AT(a, 0x40) = 0x1E;
                } else {
                    if (k < 8) {
                        a[5] = 2;
                    } else if (k < 0xC) {
                        a[5] = 3;
                    } else {
                        a[5] = 4;
                    }
                    a[6] = 0;
                }
            }
            break;
        case 3: /* going down into the water to turn round */
            if (S32_AT(S32_AT(a, 0xC0), 0x30) + 0x14 >= S16_AT(a, 0x7A)) {
                a[0] = 2;
                f_SpawnCrabEffects(a, 0, 2);
                a[7]++;
            }
        case 4:
            if (--S16_AT(a, 0x40) != 0) break;
            a[0] = 2;
            a[0xBF] = 1;
            S16_AT(a, 0x6E) = 0;
            a[7] = 5;
            break;
        case 5: /* turning */
            f_SpawnCrabWalkRipple(a);
            if (f_StepActorHalfTurn3(a) == 0) break;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 1, 6);
            a[0] = 1;
            a[0xBF] = 0;
            S16_AT(a, 0x40) = 6;
            a[7]++;
            break;
        case 6: /* coming up */
            if (S16_AT(a, 0x7A) >= S32_AT(S32_AT(a, 0xC0), 0x30) - 0x8C) {
                a[0] = 1;
                f_SpawnCrabEffects(a, 0, 1);
                a[7]++;
            }
        case 7:
            if (--S16_AT(a, 0x40) != 0) break;
            S16_AT(a, 0x40) = 0x96;
            a[7] = 2;
            break;
        }
        break;
    case 1:
        /* walk up and down */
        switch (a[7]) {
        case 0:
            S16_AT(a, 0x44) = 0x1200;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 4, 4);
            a[7]++;
        case 1:
            /* the end of its strip: go back */
            if ((s16)f_MoveCrab(a) != 0) {
                S16_AT(a, 0x44) = -S16_AT(a, 0x44);
                if (S16_AT(a, 0x44) > 0) {
                    f_StartActorSkeletalAnimationBlend(a, D_80149588, 4, 4);
                } else {
                    f_StartActorSkeletalAnimationBlend(a, D_80149588, 5, 4);
                }
            }
            break;
        }
    case 2:
        /* Tomba has come nearer: choose again */
        if (S16_AT(a, 0x68) != 0 && r == 2) {
            S16_AT(a, 0x40) = 0x1E;
            a[6] = 0;
            a[7] = r;
            break;
        }
        if (f_UpdateCrabState1_1_2(a) != 0) {
            a[6] = 3;
            a[7] = 0;
            break;
        }
        if (--S16_AT(a, 0x40) != 0) break;
        a[6] = 0;
        a[7] = 0;
        break;
    case 3: /* the jump back */
        switch (a[7]) {
        case 0:
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x15, 2);
            a[7]++;
            break;
        case 1:
            /* hit while it jumps: pushed back */
            if (a[0x47] != 0) {
                S16_AT(a, 0x40) = 8;
                a[7] = 2;
                S16_AT(a, 0x44) = -0x1000;
                break;
            }
            if (S16_AT(a, 0x6A) != 1) break;
            S16_AT(a, 0x40) = 0x96;
            a[6] = 0;
            a[7] = 2;
            break;
        case 2:
            if ((s16)f_MoveCrab(a) != 0) {
                S16_AT(a, 0x44) = 0;
                a[7]++;
            }
        case 3:
            if (--S16_AT(a, 0x40) != 0) break;
            S16_AT(a, 0x40) = 0x96;
            a[6] = 0;
            a[7] = 2;
            break;
        }
        break;
    }
}

void f_UpdateCrabAttack1(u8 *a)
{
    s32 v;

    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 0xF;
        *(s16 *)(a + 0x42) = 3;
        f_StartActorSkeletalAnimationBlend(a, D_80149588, 6, 4);
        a[6]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            f_UpdateCrabState1_2_1(a);
            *(s16 *)(a + 0x40) = 7;
            a[6]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = 0x200;
            a[6]++;
        }
    case 3:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 2) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x8E, 0, 0);
            }
            a[6]++;
        }
    case 4:
        if ((s16)f_MoveCrab(a) != 0) {
            *(s16 *)(a + 0x44) = 0;
        }
        v = *(s16 *)(a + 0x6A);
        if (v == 1) {
            if (--*(s16 *)(a + 0x42) == 0) {
                a[5] = v;
                a[6] = 0;
                a[7] = 0;
            } else {
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 6, 4);
                *(s16 *)(a + 0x40) = 4;
                a[6] = v;
            }
        }
        break;
    }
}

void f_UpdateCrabAttack2(u8 *a)
{
    Tomba *tomba;
    s32 v;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = 0x14;
        f_StartActorSkeletalAnimationBlend(a, D_80149588, 0xC, 4);
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            if (D_800E8001 != 0) {
                S16_AT(a, 0x72) = 1;
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0xD, 4);
            } else {
                S16_AT(a, 0x72) = 0;
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0xE, 4);
            }
            a[6]++;
        }
        break;
    case 2:
        if (U16_AT(S32_AT(a, 0x38), 4) == 1) {
            a[0x46] = 2;
            a[6]++;
        }
        break;
    case 3:
        if (a[0x46] == 3) {
            a[0x46] = 4;
            a[6] = 6;
        } else if (S16_AT(a, 0x6A) == 1) {
            S16_AT(a, 0x40) = 0x2D;
            if (S16_AT(a, 0x72) != 0) {
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0xF, 4);
            } else {
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x10, 4);
            }
            if (a[1] != 0) {
                f_PlaySoundEffect(0x8E, 0, 0);
            }
            a[6]++;
        }
        break;
    case 4:
        if (a[0x46] == 3) {
            a[0x46] = 4;
            a[6] = 5;
        } else if (--S16_AT(a, 0x40) == 0) {
            a[0x46] = 1;
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 5:
        if (a[0x46] == 5) {
            a[6]++;
        }
        break;
    case 6:
        if (S16_AT(a, 0x6A) == 1) {
            S16_AT(a, 0x40) = 0x1A;
            if (S16_AT(a, 0x72) != 0) {
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x11, 4);
            } else {
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x12, 4);
            }
            if (a[1] != 0) {
                f_PlaySoundEffect(0x8E, 0, 0);
            }
            a[6]++;
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == 0) {
            a[0x46] = 1;
            tomba = g_Tomba;
            tomba->step = 2;
            tomba->facing = a[0xBE];
            a[0] = 1;
            a[6]++;
        }
        break;
    case 8:
        v = S16_AT(a, 0x6A);
        if (v == 1) {
            a[5] = v;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SV_d501;
void f_PullTombaIntoCrabClaw(Actor *actor) {
    SV_d501 in;
    SV_d501 out;
    u8 *m;
    Tomba *tomba;
    s16 dx, dz, d;
    s16 ang;
    s32 qx, qy, qz;
    Tomba *t2;
    s32 rr;

    if (actor->animation < 4) return;
    in.x = 0x64;
    in.y = 0;
    in.z = 0;
    m = (u8 *)AS_S32(actor->parts[5]);
    ApplyMatrixSV(m + 0x18, &in, &out);
    out.x += U16_AT(m, 0x2C);
    out.y += U16_AT(m, 0x30);
    out.z += U16_AT(m, 0x34);
    if (actor->animation == 4) {
        tomba = g_Tomba;
        dz = out.x - actor->x;
        dx = out.x - tomba->x;
        if (dz * dx >= 0 || dx + 0x32 < 0x65) {
            actor->animation = 5;
            tomba->x = out.x;
            tomba->y = out.y;
            tomba->z = out.z;
        } else {
            out.y -= tomba->y;
            out.z -= tomba->z;
            d = SquareRoot0(dx * dx + out.y * out.y + out.z * out.z);
            qx = dx * 30 / d;
            qy = out.y * 30 / d;
            qz = out.z * 30 / d;
            tomba->x += qx;
            tomba->y += qy;
            tomba->z += qz;
        }
    } else {
        dx = out.x - actor->x;
        dz = out.z - actor->z;
        d = SquareRoot0(dx * dx + dz * dz);
        rr = ratan2((s16)(out.y - actor->y), d) & 0xFFF;
        ang = rr;
        if (actor->mirrored == 0) {
            ang = 0x1000 - rr;
        }
        t2 = g_Tomba;
        if (t2->facing != 1) {
            ang = 0x1000 - ang;
        }
        t2->rotZ = ang;
        t2->x = out.x;
        t2->y = out.y;
        t2->z = out.z;
    }
}

void f_UpdateCrabAttack3(Actor *actor) {
    switch (actor->step) {
    case 0:
        f_StartActorSkeletalAnimationBlend(actor, D_80149588, 0x14, 4);
        actor->step++;
        break;
    case 1:
        if (U16_AT(actor->sequence, 4) == 1) {
            actor->speed = 0x800;
            actor->step++;
        }
        break;
    case 2:
        if (S32_AT(actor->parts[5], 0x30) >= S16_AT(actor, 0x7A)) {
            f_SpawnCrabEffects(actor, 5, 3);
            actor->step++;
        }
    case 3:
        if ((s16)f_MoveCrab(actor) != 0) {
            actor->speed = 0;
        }
        if (U16_AT(actor->sequence, 4) == 2) {
            if (actor->active != 0) {
                f_PlaySoundEffect(0x8E, 0, 0);
            }
            actor->step = 4;
        }
        break;
    case 4:
        if (actor->unk6A == 1) {
            actor->subState = 1;
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    }
}

void f_StartCrabHitReaction(u8 *a) {
    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0:
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_StartActorSkeletalAnimation(a, D_80149588, 0x17);
        S16_AT(a, 0x40) = 0x64;
        a[0x46] = 1;
        a[0x2B] = 0;
        switch (a[5]) {
        case 4:
            f_SetActorRenderTint(a, 0x40, 0x70, 0xA0);
            S16_AT(a, 0x74) = 1;
            break;
        case 5:
            f_SetActorRenderTint(a, 0x90, 0x80, 0x81);
            S16_AT(a, 0x74) = 0;
            break;
        }
        if (a[1] != 0) {
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[0] = 1;
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
            a[0xD] = 0;
            a[0x1B] &= 0xBF;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 1, 4);
            S16_AT(a, 0x74) = 0;
        }
        break;
    }
}

void f_UpdateCrabDefeated(Actor *actor)
{
    s32 i;

    switch (actor->step) {
    case 0:
        actor->tintCode &= 0xBF;
        f_StartActorSkeletalAnimation(actor, D_80149588, 0x18);
        for (i = 6; i < 0x12; i++) {
            S32_AT(PTR_AT(actor, 0xC0 + i * 4), 0x40) = 0;
        }
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 0) != 0) {
            actor->velX = -rcos(actor->rotY) >> 4;
            actor->velZ = rsin(actor->rotY) >> 4;
        } else {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        switch (actor->subState) {
        case 7:
            f_SetActorRenderTint(actor, 0x40, 0x70, 0xA0);
            break;
        case 8:
            f_SetActorRenderTint(actor, 0x90, 0x80, 0x81);
            break;
        }
        f_SpawnCrabLostShell(actor);
        if (actor->subtype == 0 && f_SpawnWaterTempleQuestItemPickupActor(actor) != 0) {
            S32_AT(actor->parts[5], 0x40) = 0;
            D_800BFA33 = 1;
        }
        if (actor->active != 0) {
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        actor->step++;
        break;
    case 1:
        actor->rotZ += 0x180;
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x5A, 0x5A) != 0) {
            f_SpawnCrabEffects(actor, 0, 0);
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

extern void f_UpdateCrabActor();
extern u8 *f_AllocateActor();
extern s32 f_InitializeMultiPartActorModel();
s32 f_SpawnCrabLostShell(Actor *actor) {
    Actor *e = f_AllocateActor(actor, 3, 2, 0x5F);
    u8 *t;
    s32 i;
    if (e == NULL) {
        goto ret0;
    }
    *(void (**)())((u8 *)&e->callback) = f_UpdateCrabActor;
    t = g_FileTable;
    if (f_InitializeMultiPartActorModel(e, 0x12, S32_AT(t, 0x5C), D_8014175C) != 0) {
        e->state = 3;
        goto ret0;
    }
    e->state = 2;
    e->subState = 0xFF;
    S16_AT(e, 0x40) = 0xF;
    AS_S32(e->resource) = S32_AT(t, 0x60);
    f_StartActorSkeletalAnimation(e, D_80149588, 0x19);
    e->renderMode = actor->renderMode;
    e->tintR = actor->tintR;
    e->tintG = actor->tintG;
    e->tintB = actor->tintB;
    for (i = 0; i < 6; i++) {
        S32_AT((e->parts)[i], 0x40) = 0;
    }
    e->x = AS_U16(actor->x);
    e->y = AS_U16(actor->y);
    e->z = AS_U16(actor->z);
    e->rotX = 0;
    e->rotY = AS_U16(actor->rotY);
    e->rotZ = 0;
    e->zone = actor->zone;
    e->subtype = actor->subtype;
    return 1;
ret0:
    return 0;
}

void f_UpdateCrabState1_2_1(Actor *actor)
{
    s16 dx = g_TombaX_s8Array - actor->x;
    s16 dz = g_TombaZ_s8Array - actor->z;
    s16 dy = g_TombaY - actor->y;
    s32 ang;
    s32 k;

    ang = (ratan2((s16)dy, (s16)SquareRoot0(dx * dx + dz * dz)) + 0x400) & 0xFFF;
    k = 0;
    if (ang >= 0x1FE) {
        if (ang < 0x352) {
            k = 1;
        } else if (ang < 0x4A7) {
            k = 2;
        } else {
            k = 4;
            if (ang < 0x5FB) {
                k = 3;
            }
        }
    }
    f_StartActorSkeletalAnimation(actor, D_80149588, k + 7);
}

/* Turns the actor half a circle, 0x80 a frame. Returns 1 when it has turned round. */
s32 f_StepActorHalfTurn3(T4814 *a)
{
    switch (a->x6E) {
    case 0:
        if (a->xBE) {
            a->x4E = -0x80;
            a->x6C = a->x56 - 0x800;
        } else {
            a->x4E = 0x80;
            a->x6C = a->x56 + 0x800;
        }
        a->x6E++;
    case 1:
        a->x56 += a->x4E;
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

s32 f_GetCrabDistanceBand(Actor *actor)
{
    s16 dx, dz;
    s16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (g_TombaZone_s8Array != actor->zone) {
        return 0;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    d = SquareRoot0(dx * dx + dz * dz);
    S16_AT(actor, 0x70) = d;
    if (d >= 0x641) {
        return -1;
    }
    if (d >= 0x2D1) {
        return 0;
    }
    if (d >= 0x281) {
        return 1;
    }
    return 2;
}

s32 f_MoveCrab(Actor *actor) {
    s16 v;
    s16 dx, dz;
    s32 x, y, z;
    u16 t;

    if (actor->mirrored == 0) {
        v = actor->speed;
    } else {
        v = -actor->speed;
    }
    POS_X(actor) += actor->velX * v;
    POS_Y(actor) += actor->velY * v;
    POS_Z(actor) += actor->velZ * v;
    actor->y += 8;
    f_ResolveActorAreaPlanePosition(actor);
    if (actor->subtype != 3) {
        {
            s16 k;
            if (actor->speed > 0) {
                k = 0x12C;
            } else {
                k = -0x12C;
            }
            v = f_ResolveActorFacingTerrainContact(actor, k, 0x12C);
        }
    } else {
        dx = actor->unk7C - actor->x;
        dz = actor->unk7E - actor->z;
        if (dx * dx + dz * dz > 0x40000) {
            v = (u32)(v * dx) >> 31;
        } else {
            v = 0;
        }
    }
    f_ProbeActorTerrainAlongFacing(actor, 0, 0x212);
    f_ApplyTerrainProfileOrientationToActor(actor);
    t = *(u16 *)g_GroundYaw;
    actor->unk60 = t;
    if (actor->mirrored == 0) {
        actor->rotY = t;
    } else {
        actor->rotY = (t + 0x800) & 0xFFF;
    }
    return v;
}

void f_UpdateCrabCarriedState(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->tintCode &= 0xBF;
        f_AddEvilPigRobePower(0xC);
    case 0x80:
        f_PlaySoundEffect(0x8F, 0, 0);
        actor->animation = 1;
        f_StartActorSkeletalAnimationBlend(actor, D_80149588, 0x16, 4);
        actor->step++;
        break;
    case 0x81:
        if (actor->behaviour != 0) {
            actor->unkBF = 1;
            f_StartActorSkeletalAnimationBlend(actor, D_80149588, 0, 8);
            f_ResolveAreaPlaneSurfaceAnglesAtHeight(actor, actor->y);
            {
            u16 y = g_GroundHeight;
            actor->step = 3;
            actor->state = 1;
            actor->subState = 0;
            actor->timer = 0x3C;
            S16_AT(actor, 0x7A) = y;
            }
        }
        break;
    }
}

/* Is Tomba on the side the actor faces? Always 0 while one of Tomba's 0x8200 appearance flags is set. */
s32 f_IsTombaOnActorFacingSide(Actor *actor) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array_2 - actor->x;
    dz = *(u16 *)g_TombaZ_s8Array_2 - actor->z;
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->rotY, 0) != 0;
}

s32 f_QueueCrabWhenVisible(Actor *actor)
{
    switch (actor->subtype) {
    case 0:
    case 1:
        if (g_TombaZone_s8Array >= 11) {
            return 0;
        }
        if (g_TombaX_s8Array < 0x23F0) {
            return 0;
        }
        break;
    case 2:
        if (g_TombaY < -0x157C) {
            return 0;
        }
        break;
    case 3:
        if (g_TombaZone_s8Array < 7) {
            return 0;
        }
        break;
    }
    return f_TestAndQueueActorForRender(actor);
}

extern u8 *f_SpawnTransientEffectAtFixedPosition();
extern s32 rcos(s32);
void f_SpawnCrabWalkRipple(Actor *actor)
{
    u8 *q;

    if (actor->active != 0 && !(g_FrameCounter_u16 & 7)) {
        q = f_SpawnTransientEffectAtFixedPosition(0x90F, POS(actor), -10);
        if (q != NULL) {
            *(u16 *)(q + 0x2E) = *(u16 *)(actor->parts[0] + 0x30);
            *(u16 *)(q + 0x2C) += (rcos(actor->rotY) * 120) >> 12;
            *(u16 *)(q + 0x30) += (-rsin(actor->rotY) * 120) >> 12;
            *(s32 *)(q + 0x54) = S16_AT(actor, 0x7A);
        }
    }
}

s32 f_UpdateCrabState1_1_2(Actor *actor)
{
    Tomba *tomba;
    s32 lim;

    if (actor->behaviour != 0) {
        return 0;
    }
    tomba = g_Tomba;
    if (tomba->facing != actor->mirrored) {
        if (tomba->supportState & 1) {
            s32 n = tomba->unk176;
            lim = 1000;
            if (n < 9) {
                if (n >= 6) {
                    lim = 600;
                }
            }
            if (lim >= S16_AT(actor, 0x70)) return 1;
        }
    }
    return 0;
}

void f_SpawnCrabEffects(Actor *actor, s32 idx, s32 kind) {
    s32 pos[3];
    s16 v[3];

    if (actor->active == 0) {
        return;
    }
    switch (kind) {
    case 0:
        U16_AT(pos, 2) = AS_U16(actor->x);
        U16_AT(pos, 10) = AS_U16(actor->z);
        U16_AT(pos, 6) = U16_AT(S32_AT(&((u8 *)actor)[idx << 2], 0xC0), 0x30);
        f_PlaySoundEffect(0x1B, 0, 0);
        f_SpawnActorImpactEffectPair(pos);
        break;
    case 1:
        v[0] = AS_U16(actor->x);
        v[2] = AS_U16(actor->z);
        v[1] = U16_AT(actor, 0x7A);
        f_SpawnEffect914AtPoint(8, v, 0xA);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    case 2:
        v[0] = AS_U16(actor->x);
        v[2] = AS_U16(actor->z);
        v[1] = U16_AT(actor, 0x7A);
        f_SpawnEffect914AtPoint(8, v, 0xA);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    case 3:
        v[0] = U16_AT(S32_AT(&((u8 *)actor)[idx << 2], 0xC0), 0x2C);
        v[2] = U16_AT(S32_AT(&((u8 *)actor)[idx << 2], 0xC0), 0x34);
        v[1] = U16_AT(actor, 0x7A);
        f_SpawnEffect914AtPoint(8, v, 0x10);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    }
}

#define P0(p) (*(u8 **)((u8 *)(p) + 0xC0))
#define FOLLOW(a, o)                       \
    U16_AT(a, 0x2E) = U16_AT(P0(o), 0x2C);           \
    U16_AT(a, 0x32) = U16_AT(P0(o), 0x30);           \
    U16_AT(a, 0x36) = U16_AT(P0(o), 0x34);           \
    U16_AT(a, 0x56) = U16_AT(o, 0x56);               \
    U16_AT(P0(a), 0xC) = U16_AT(P0(o), 0xC);         \
    U16_AT(a, 0x60) = U16_AT(o, 0x60);               \
    a[0xBE] = o[0xBE];                     \
    a[0xBF] = o[0xBF];                     \
    if (a[4] == 1) {                       \
        o[0x47] = a[0x47];                 \
        o[0x2B] = a[0x2B];                 \
    }
/* The spike the crab (f_UpdateCrabActor) holds: it follows its hands and takes the blows for it; when hit it flies
 * away and the crab is left without it. */
void f_UpdateCrabSpikeActor(u8 *a)
{
    u8 *o;
    u8 *q;

    switch (a[4]) {
    case 0: /* its model, and its first place */
        a[4] = 1;
        if (f_InitializeSinglePartActorModel(a, 0x17, 0x12) != 0) {
            break;
        }
        S32_AT(a, 0x3C) = g_FileTableEntry24;
        a[0xD] |= 4;
        P0(a)[0x3F] = 0xFD;
        o = (u8 *)S32_AT(a, 0x10);
        S16_AT(a, 0x80) = 0x78;
        S16_AT(a, 0x82) = 0xF0;
        S16_AT(a, 0x84) = 0x8C;
        a[0] = 1;
        S16_AT(a, 0x86) = 0xA0;
        a[0x47] = 0;
        a[0x2B] = 0;
        if (o == NULL) {
            break;
        }
        FOLLOW(a, o);
        if (o[1] != 0) {
            a[1] = 1;
            goto die;
        }
        break;
    case 1: /* held */
        o = (u8 *)S32_AT(a, 0x10);
        if (o != NULL) {
            FOLLOW(a, o);
            if (o[1] != 0) {
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
                f_UpdateActorUnscaledModelTransforms(a);
            }
        }
        a[0x47] = 0;
        break;
    case 2: /* hit */
        q = (u8 *)S32_AT(a, 0x10);
        switch (a[5]) {
        case 1: /* grabbed by Tomba */
            switch (a[6]) {
            case 0: /* the crab is dragged with it */
                q[6] = 0x80;
                q[4] = 2;
                q[5] = 1;
                q[0] = 2;
                S16_AT(a, 0x84) = 0xA0;
                S16_AT(a, 0x86) = 0xB4;
                a[0xD] |= 4;
                P0(a)[0x3F] = 3;
                a[6]++;
            case 1: /* for one frame it still follows the crab */
                o = (u8 *)S32_AT(a, 0x10);
                if (o == NULL) {
                    break;
                }
                FOLLOW(a, o);
                if (o[1] != 0) {
                    a[1] = 1;
                    goto die;
                }
                break;
            case 2: /* out of its hands */
                S32_AT(q, 0x10) = 0;
                q[0x5E] = 1;
                a[0x2A] = q[0x2A];
                U16_AT(a, 0x56) = U16_AT(q, 0x56);
                S32_AT(a, 0x10) = 0;
                a[6]++;
            case 3:
                if (f_TestAndQueueActorForRender(a) != 0) {
                die:
                    f_QueueClass2Or9ActorForRender(a);
                    f_UpdateActorUnscaledModelTransforms(a);
                }
                break;
            }
            break;
        case 0: /* thrown away */
        case 2:
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_QueueClass2Or9ActorForRender(a);
                f_UpdateActorUnscaledModelTransforms(a);
            }
            switch (a[6]) {
            case 0:
                S32_AT(q, 0x10) = 0;
                q[0x5E] = 1;
                a[0x2A] = q[0x2A];
                U16_AT(a, 0x56) = U16_AT(q, 0x56);
                S32_AT(a, 0x10) = 0;
                /* away from the blow */
                if (f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 0) != 0) {
                    S16_AT(a, 0x48) = -rcos(S16_AT(a, 0x56)) >> 4;
                    S16_AT(a, 0x4C) = rsin(S16_AT(a, 0x56)) >> 4;
                } else {
                    S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
                    S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
                }
                S16_AT(a, 0x4A) = -0x200;
                S16_AT(a, 0x44) = 0x1000;
                S16_AT(a, 0x40) = 0x14;
                a[6]++;
                break;
            case 1: /* flying, until it breaks against something */
                U16_AT(a, 0x58) += 0x180;
                S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
                S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
                S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
                f_ResolveActorAreaPlanePosition(a);
                if (S16_AT(a, 0x40) != 0) {
                    S16_AT(a, 0x40)--;
                } else if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x5A, 0x5A) != 0) {
                    if (a[1] != 0) {
                        f_PlaySoundEffect(0x1B, 0, 0);
                        f_SpawnActorImpactEffectPair(a + 0x2C);
                    }
                set3:
                    a[4] = 3;
                    break;
                }
                S16_AT(a, 0x4A) += 0x30;
                if (S16_AT(a, 0x4A) > 0x1000) {
                    S16_AT(a, 0x4A) = 0x1000;
                }
                break;
            }
            break;
        case 0xB: /* gone at once */
            goto set3;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_FollowLinkedCrab(Actor *actor) {
    void *temp_a0;

    temp_a0 = actor->linked;
    if (temp_a0 != NULL) {
        actor->x = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0x2C);
        actor->y = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0x30);
        actor->z = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0x34);
        actor->rotY = (u16) U16_AT(temp_a0, 0x56);
        U16_AT(actor->parts[0], 0xC) = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0xC);
        actor->unk60 = (u16) U16_AT(temp_a0, 0x60);
        actor->mirrored = (u8) U8_AT(temp_a0, 0xBE);
        actor->unkBF = (u8) U8_AT(temp_a0, 0xBF);
        if (actor->state == 1) {
            U8_AT(temp_a0, 0x47) = (u8) actor->unk47;
            U8_AT(temp_a0, 0x2B) = (u8) actor->hitAngle;
        }
        if (U8_AT(temp_a0, 1) != 0) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
    }
}

u8 *f_SpawnCrabSpikeActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 2, 0x5F);

    if (r) {
        r->callback = f_UpdateCrabSpikeActor;
        r->subtype = a0->subtype | 0x80;
    }
    return r;
}

extern u8 D_801417EC[];
extern u8 D_80149A50_u8Array[];
extern u8 D_80146EA0[];
s32 f_IsTombaOnActorFacingSide3(Actor *a);
s32 f_QueueSpikerWhenVisible(Actor *a0);
void f_UpdateFlyingSpikerMovement1(Actor *arg0);
/* The Flying Spiker floats in the air: goes up and down at its place and throws things at Tomba. */
void f_UpdateFlyingSpikerActor(Actor *actor)
{
    u8 *g;
    s32 f = 0;
    s32 s;

    switch (actor->state) {
    case 0: /* the model, its zone and its place */
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 5, *(s32 *)(g + 0x54), D_801417EC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x58);
        S16_AT(actor, 0x80) = 0x6E;
        actor->width = 0xDC;
        actor->heightOffset = 0xAA;
        actor->flags = 1;
        actor->height = 0xCD;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        f_StartActorSkeletalAnimation(actor, D_80149A50_u8Array, 0);
        actor->zone = D_80146EA0[actor->subtype];
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->unk60 = g_GroundYaw_s16;
        actor->rotY = g_GroundYaw_s16;
        actor->mirrored = 0;
        /* look towards Tomba */
        if (f_IsTombaOnActorFacingSide3(actor) != 0) {
            actor->rotY = (g_GroundYaw_s16 + 0x800) & 0xFFF;
            actor->mirrored ^= 1;
        }
        actor->velY = 0;
        actor->unk4E = 0;
        actor->unk6E = -1;
        S16_AT(actor, 0x7A) = actor->y;
        actor->unk7C = actor->x;
        actor->unk7E = actor->z;
        break;
    case 1:
        f_QueueSpikerWhenVisible(actor);
        S16_AT(actor, 0x6A) = f_AdvanceActorSkeletalAnimation(actor);
        if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
            break;
        }
        /* touched from above, or hit */
        if (actor->onGround != 0) {
            actor->subState = 3;
            actor->step = 0;
        } else if (actor->hitAngle & 2) {
            actor->subState = 2;
            actor->step = 0;
        }
        /* 0 at its place, 1 throws, 2 hit, 3 touched from above */
        switch (actor->subState) {
        case 0:
            f_UpdateFlyingSpikerFlies(actor);
            break;
        case 1:
            f_UpdateFlyingSpikerShoots(actor);
            break;
        case 2:
            f = 1;
            f_UpdateFlyingSpikerMovement1(actor);
            break;
        case 3:
            f = 1;
            f_UpdateFlyingSpikerFliesDown(actor);
            break;
        }
        /* the floating: a circle, a little at a time */
        if (f == 0) {
            actor->velY += 0x40;
            POS_Y(actor) += rsin(actor->velY) << 6;
            actor->unk4E += 0x18;
            f = rcos(actor->unk4E) >> 3;
            POS_X(actor) += actor->velX * f;
            POS_Z(actor) += actor->velZ * f;
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2: /* beaten: it leaves an Ice Candy, or breaks */
        f_QueueSpikerWhenVisible(actor);
        if (actor->subState == 0xB && f_SpawnIceCandyPickup(actor, actor->parts[0], 0) != 0) {
            actor->state = 3;
            break;
        }
        if (actor->active != 0) {
            f_PlaySoundEffect(0x8C, 0, 0);
            f_SpawnActorImpactEffectPair(POS(actor));
        }
        f_SpawnFlyingSpikerSpikeActor(actor);
        actor->state = 3;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateFlyingSpikerFlies(u8 *a) {
    s32 k;
    s32 d;

    switch (a[6]) {
    case 0:
        a[7] = 0;
        S16_AT(a, 0x40) = 0x3C;
        a[6]++;
    case 1:
        if (f_UpdateFlyingSpikerState1_0_4(a) == 0) {
            S16_AT(a, 0x40) = 0x3C;
            break;
        }
        if (--S16_AT(a, 0x40) != 0) break;
        if (S16_AT(a, 0x6E) == -1) {
            a[5] = 1;
            a[6] = 0;
            return;
        }
        a[6]++;
        break;
    case 2:
        if (S16_AT(a, 0x6E) != -1) break;
        a[5] = 1;
        a[6] = 0;
        return;
    case 3:
        a[7] = 0;
        S16_AT(a, 0x40) = 0x5A;
        a[6]++;
    case 4:
        if (f_UpdateFlyingSpikerState1_0_4(a) != 0 || --S16_AT(a, 0x40) == 0) {
            a[6] = 1;
            S16_AT(a, 0x40) = 0x3C;
        }
        break;
    }
    switch (a[7]) {
    case 0:
        k = rand() & 0xF;
        if (k < 7) {
            S16_AT(a, 0x42) = 0x4B;
            a[7]++;
            if (rand() & 1) {
                S16_AT(a, 0x44) = 0x1800;
            } else {
                S16_AT(a, 0x44) = 0x1000;
            }
            d = S16_AT(a, 0x32) - S16_AT(a, 0x7A);
            if (d > 0xA0 || (d >= -0xA0 && (rand() & 1))) {
                S16_AT(a, 0x44) = -S16_AT(a, 0x44);
            }
        } else if (k < 0xB) {
            a[7] = 2;
            f_StartActorSkeletalAnimation(a, D_80149A50_u8Array, 2);
        } else {
            a[7] = 3;
            S16_AT(a, 0x42) = 0x5A;
            f_StartActorSkeletalAnimationBlend(a, D_80149A50_u8Array, 1, 2);
        }
        break;
    case 1:
        S32_AT(a, 0x30) += S16_AT(a, 0x44) << 7;
        if (S16_AT(a, 0x32) >= S16_AT(a, 0x7A) + 0x140) {
            S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0x140;
            S16_AT(a, 0x44) = -S16_AT(a, 0x44);
        } else if (S16_AT(a, 0x32) <= S16_AT(a, 0x7A) - 0x140) {
            S16_AT(a, 0x32) = S16_AT(a, 0x7A) - 0x140;
            S16_AT(a, 0x44) = -S16_AT(a, 0x44);
        }
        if (--S16_AT(a, 0x42) != 0) break;
        S16_AT(a, 0x42) = 0xF;
        a[7] = 5;
        break;
    case 2:
        if (S16_AT(a, 0x6A) != 1) break;
        a[7] = 0;
        f_StartActorSkeletalAnimationBlend(a, D_80149A50_u8Array, 0, 2);
        break;
    case 3:
        if (--S16_AT(a, 0x42) != 0) break;
        f_StartActorSkeletalAnimationBlend(a, D_80149A50_u8Array, 0, 4);
        if ((rand() & 0xF) < 0xA) {
            S16_AT(a, 0x6E) = 0;
            a[7]++;
        } else {
            a[7] = 0;
        }
        break;
    case 4:
        if (f_StepActorHalfTurn2(a) != 0) {
            a[7] = 0;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x42) != 0) break;
        a[7] = 0;
        break;
    }
}

typedef struct { s16 x, y, z; } Vec_8b08;
void f_UpdateFlyingSpikerShoots(u8 *a)
{
    Vec_8b08 v;

    switch (a[6]) {
    case 0:
        if (f_IsTombaOnActorFacingSide3(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
        } else {
            a[6] = 2;
        }
        f_StartActorSkeletalAnimationBlend(a, D_80149A50_u8Array, 0, 2);
        break;
    case 1:
        if (f_StepActorHalfTurn2(a) == 0) {
            break;
        }
        a[6]++;
    case 2:
        f_StartActorSkeletalAnimation(a, D_80149A50_u8Array, 3);
        S16_AT(a, 0x40) = 0x3C;
        a[6]++;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 2;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80149A50_u8Array, 5);
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            v.x = *(u16 *)(*(u8 **)(a + 0xCC) + 0x2C);
            v.y = *(u16 *)(*(u8 **)(a + 0xCC) + 0x30);
            v.z = *(u16 *)(*(u8 **)(a + 0xCC) + 0x34);
            f_SpawnEnemyShotActor(0, a, &v);
            if (a[1] != 0) {
                f_PlaySoundEffect(0x8D, 0, 0);
            }
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x40) == 0) {
            f_StartActorSkeletalAnimation(a, D_80149A50_u8Array, 7);
            a[5] = 0;
            a[6] = 3;
            a[7] = 0;
        }
        break;
    }
}

void f_UpdateFlyingSpikerFliesDown(Actor *actor)
{
    if (actor->unk6E != -1) {
        f_StepActorHalfTurn2(actor);
    }
    switch (actor->step) {
    case 0:
        f_StartActorSkeletalAnimation(actor, D_80149A50_u8Array, 8);
        actor->speed = 0x1800;
        actor->step++;
        break;
    case 1:
        actor->speed -= 0x80;
        if (actor->speed >= 0) {
            POS_Y(actor) += actor->speed << 7;
            if (actor->y < S16_AT(actor, 0x7A) + 0x140) {
                goto check;
            }
            actor->y = U16_AT(actor, 0x7A) + 0x140;
        }
        actor->speed = 0;
        actor->step = 2;
    case 2:
    check:
        if (actor->unk6A == 1) {
            actor->subState = 0;
            actor->step = 3;
            actor->subStep = 0;
        }
        break;
    }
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
} T8E10;
/* Turns the actor half a circle, 0x80 a frame. Returns 1 when it has turned round. */
s32 f_StepActorHalfTurn2(T8E10 *a)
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

extern M2C_UNK D_80149A50;
void f_UpdateFlyingSpikerMovement1(Actor *actor) {
    s8 temp_v0;
    u16 temp_v0_2;
    u16 var_v0;
    u8 temp_v1;

    temp_v1 = actor->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->timer = 0x1EU;
        f_StartActorSkeletalAnimation(actor, &D_80149A50, 9);
        S16_AT(actor->parts[4], 0x38) = 0x1000;
        S16_AT(actor->parts[4], 0x3A) = 0x1000;
        S16_AT(actor->parts[4], 0x3C) = 0x1000;
        temp_v0 = (actor->hitAngle & 1) ^ 1;
        actor->mirrored = temp_v0;
        if (temp_v0 != 0) {
            var_v0 = (actor->unk60 + 0x800) & 0xFFF;
        } else {
            var_v0 = actor->unk60;
        }
        actor->rotY = var_v0;
        actor->unk6E = -1;
        actor->step = (u8) (actor->step + 1);
        /* fallthrough */
    case 1:
        temp_v0_2 = actor->timer - 1;
        actor->timer = temp_v0_2;
        if ((temp_v0_2 << 0x10) == 0) {
            actor->subState = 0;
            actor->step = 3U;
            actor->subStep = 0;
            f_StartActorSkeletalAnimationBlend(actor, &D_80149A50, 0, 4);
        }
        return;
    }
}

s32 f_QueueSpikerWhenVisible(Actor *a0)
{
    if (f_IsSpikerSectionVisible(a0) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(a0);
}

extern s32 f_IsSpikerSectionVisible();
s32 f_UpdateFlyingSpikerState1_0_4(Actor *actor)
{
    s16 dx, dz;
    s32 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (f_IsSpikerSectionVisible(actor) && (u16)(g_TombaY_u16 - actor->y + 0xC8) < 0x191) {
        dx = g_TombaX_u16 - actor->x;
        dz = g_TombaZ_u16 - actor->z;
        d = SquareRoot0(dx * dx + dz * dz);
        S16_AT(actor, 0x70) = d;
        return (s16)d < 0x5DD;
    }
    return 0;
}

s32 f_IsSpikerSectionVisible(Actor *actor)
{
    switch (actor->subtype) {
    case 0:
        if (g_TombaZone_s8Array >= 4) {
            return 0;
        }
        break;
    case 1:
        if (g_TombaZone_s8Array < 11 && g_TombaZone_s8Array != 7) {
            return 0;
        }
        break;
    case 3:
        if (g_TombaX_s8Array >= 0x2EE1) {
            return 0;
        }
        break;
    case 4:
        if (g_TombaZone_s8Array < 0x19) {
            return 0;
        }
        break;
    }
    return 1;
}

/* Is Tomba on the side the actor faces? Always 0 while one of Tomba's 0x8200 appearance flags is set. */
s32 f_IsTombaOnActorFacingSide3(Actor *actor) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array_2 - actor->x;
    dz = *(u16 *)g_TombaZ_s8Array_2 - actor->z;
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->rotY, 0) != 0;
}

extern u8 D_800A3E38[];
extern u8 D_80146EA8[];
extern u8 D_80146EB8[];
extern u8 D_80146EE0[];
extern u8 D_80146F78[];
/* Runs the Water Temple mermaid interaction, selecting dialogue from A Mermaid in a Water Temple, Open the
 * Water Gate, Round Cog cutscene, and Round Cog ownership state. */
void f_RunWaterTempleMermaidInteraction(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    s32 s;
    u8 *m;
    if (g[0x6E] == 0xFF) {
        actor->state = 3;
        return;
    }
    s = actor->subState;
    switch (s) {
    case 0:
        f_QueueRenderIfPlaneVisible(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D90_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = s;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_80146EA8);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (g[0x6F] == 0xFF) goto c;
                if (g[0x1CA] == 0) {
                    f_LoadActorScript(actor, D_80146EE0);
                    actor->step = 2;
                } else {
                    if (g[0x26B] != 0) {
                        f_LoadActorScript(actor, D_80146F78);
                    } else {
                        actor->dialogue = 6;
                        f_LoadActorScript(actor, D_80146EB8);
                    }
                    actor->step = 3;
                }
                actor->scriptStatus = 2;
                break;
            c:
                actor->dialogue = 0xC;
                f_LoadActorScript(actor, D_80146EB8);
                actor->step = 3;
                actor->scriptStatus = 2;
                break;
            case 2:
                if (g[0x26B] != 0) {
                    f_LoadActorScript(actor, D_80146F78);
                } else {
                    f_LoadActorScript(actor, D_800A3E38);
                }
                actor->step = 3;
                actor->scriptStatus = 2;
                break;
            case 3:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 g_EventTinyTombaMinaTomba;
extern u8 D_80147108[];
extern u8 D_80146ED8[];
extern u8 D_80146EC8[];
extern u8 D_801471D0[];
extern u8 D_80147210[];
extern u8 D_80147250[];
extern u8 D_80147290[];
extern u8 D_801472A8[];
/* Runs the Tiny Tomba/Mina Tomba interaction and selects item-specific scripts for Star-Shaped Cog, Hexagon
 * Gear, and Triangle Gear, with Minitta Tunnel and event-state fallbacks. */
void f_RunTinyTombaMinaTombaGearInteraction(Actor *actor)
{
    u8 *g;
    s32 r;
    s32 v;

    switch (actor->subState) {
    case 0:
        if (g_InsideWeaponlessInterior != 0) {
            return;
        }
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
        }
        f_RunActorScriptInterpreter(actor);
        if (actor->animation == 0x17 && !(*(u16 *)g_FrameCounter & 0xF)) {
            f_PlaySoundEffect(0x35, 0x14, 0);
        }
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_80146EA8);
                actor->scriptStatus = 2;
                actor->step = 1;
                break;
            case 1:
                v = g_EventTinyTombaMinaTomba;
                if (v == 0) {
                    f_LoadActorScript(actor, D_80147108);
                    actor->scriptStatus = 2;
                    actor->step = 3;
                } else if (v != 0xFF) {
                    actor->dialogue = 7;
                    f_LoadActorScript(actor, D_80146ED8);
                    actor->scriptStatus = 2;
                    actor->step = 2;
                } else {
                    actor->dialogue = 0x14;
                    f_LoadActorScript(actor, D_80146EC8);
                    actor->scriptStatus = 2;
                    actor->step = 3;
                }
                break;
            case 2:
                g = (u8 *)&g_GameState;
                if (g[0x268] != 0) {
                    actor->unk47 = 0;
                    f_LoadActorScript(actor, D_801471D0);
                    r = 0;
                } else if (g[0x269] != 0) {
                    actor->unk47 = 1;
                    f_LoadActorScript(actor, D_80147210);
                    r = 0;
                } else if (g[0x26A] != 0) {
                    actor->unk47 = 2;
                    f_LoadActorScript(actor, D_80147250);
                    r = 0;
                } else if ((g[0x1D6] & 0xF) != 0xF) {
                    f_LoadActorScript(actor, D_80147290);
                    r = 1;
                } else {
                    f_LoadActorScript(actor, D_801472A8);
                    r = 2;
                }
                switch (r) {
                case 1:
                case 2:
                    actor->step = 3;
                    break;
                }
                actor->scriptStatus = 2;
                break;
            case 3:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141434[];
/* Two-mode scripted NPC lifecycle. Mode 0 handles the Water Temple mermaid and Round Cog/water-gate dialogue;
 * mode 1 handles Tiny Tomba/Mina Tomba and the three gear items. */
void f_UpdateWaterTempleMermaidAndGearNpcActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x70), D_80141434) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80148790, D_800A3D18);
        actor->restAnimation = 1;
        f_SetActorAnimation(actor, 1, 0);
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0xC0;
        actor->height = 0x180;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        switch (actor->subtype) {
        case 0:
            if (D_800BFA3A != 0) {
                actor->rotY = 0x52E;
            } else {
                actor->rotY = 0xE60;
            }
            break;
        case 1:
            actor->rotY = 0x400;
            break;
        }
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_RunWaterTempleMermaidInteraction(actor);
            break;
        case 1:
            f_RunTinyTombaMinaTombaGearInteraction(actor);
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

s32 f_StoreActorPointerScriptStep(s32 arg0) {
    D_800BF860 = arg0;
    return 1;
}

s32 f_IsMermaidSignalClearedScriptStep(void) {
    return D_800BF860 == 0;
}

s32 f_PlaceTempleGearScriptStep(void *arg0) {
    g_GameState.pad1[0x1D5] = (g_GameState.pad1[0x1D5] | (1 << U8_AT(arg0, 0x47))) & 0xEF;
    f_PlaySoundEffect(0x1A, 0x1B, 0);
    return 1;
}

extern s16 g_ForwardButton;
s32 f_WaitTombaStandingScriptStep(u8 *a)
{
    Tomba *tomba;
    switch (a[0x78]) {
    case 0:
        g_ScriptedButtonsHeld = 0;
        g_TombaTargetYaw = 0;
        tomba = g_Tomba;
        tomba->subState = 0x1F;
        tomba->step = 0;
        a[0x78]++;
        break;
    case 1:
        g_ScriptedButtonsHeld = g_ForwardButton;
        if (D_800BFA35 == 3) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u16 g_ForwardButton_u16;
s32 f_WalkTombaThroughFadeScriptStep(u8 *a) {
    Tomba *tomba = g_Tomba;
    switch (a[0x78]) {
    case 0:
        g_ScriptedButtonsHeld = 0;
        g_TombaTargetYaw = 0;
        tomba->subState = 0x1F;
        tomba->step = 0;
        a[0x78] = 1;
        break;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            g_ScriptedButtonsHeld = g_ForwardButton_u16;
        } else {
            g_ScriptedButtonsHeld = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if (g_InteriorTransitionGate == 0) {
            return 1;
        }
        tomba->x = 0x45BA;
        tomba->y = -0x1B3F;
        tomba->z = 0x1040;
        tomba->zone = 6;
        break;
    default:
        return 0;
    }
    return 0;
}

extern s32 g_FileTableEntry4;
extern u8 D_80017FE8[];
s32 f_RaftGuyJumpsOntoRaftScriptStep(Actor *actor) {
    switch (actor->interaction) {
    case 0:
        actor->renderKind &= 0x3F;
        g_CameraState_mode = 8;
        actor->rotY = -ratan2((s16)(0x10F3 - AS_U16(actor->z)), (s16)(0x3275 - AS_U16(actor->x)));
        actor->velX = rcos(actor->rotY) >> 4;
        actor->velZ = -rsin(actor->rotY) >> 4;
        actor->velY = -0x1800;
        actor->unk50 = 0x1A0;
        actor->speed = 0xC00;
        {
            s32 t = g_FileTableEntry4;
            S32_AT(actor, 0x7C) = (s32)D_80017FE8;
            AS_S32(actor->resource) = t;
        }
        f_SetActorAnimation(actor, 0x66, 0);
        actor->interaction++;
        break;
    case 1:
        if (actor->velY > 0) {
            f_SetActorAnimation(actor, 0x67, 8);
            actor->interaction++;
        }
    case 2:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        if (actor->x <= 0x3275) {
            actor->x = 0x3275;
            actor->z = 0x10F3;
        }
        actor->velY += actor->unk50;
        if (actor->velY >= 0x3800) {
            actor->velY = 0x3800;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->y >= -0x1410) {
            f_PlaySoundEffect(0x17, -8, 0);
            actor->x = 0x3275;
            actor->y = -0x1410;
            actor->z = 0x10F3;
            actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
            f_SetActorAnimation(actor, 0x68, 8);
            return 1;
        }
        break;
    }
    f_SetCameraFocusPosition(POS(actor));
    return 0;
}

s32 f_RaftGuyRidesRaftScriptStep(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        D_800BFA42 = 0x84;
        *(s16 *)(a + 0x56) = -ratan2((s16)(0x11D7 - *(u16 *)(a + 0x36)), (s16)(0x30D4 - *(u16 *)(a + 0x2E)));
        *(s16 *)(a + 0x48) = rcos(*(s16 *)(a + 0x56)) >> 4;
        *(s16 *)(a + 0x4C) = -rsin(*(s16 *)(a + 0x56)) >> 4;
        *(s16 *)(a + 0x44) = 0x800;
        a[0x78]++;
        break;
    case 1:
        if (*(s16 *)(a + 0x2E) < 0x3138) {
            D_800BFA42 = 0x85;
            a[0x78]++;
        }
    case 2:
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * *(s16 *)(a + 0x44);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x44);
        if (*(s16 *)(a + 0x2E) < 0x30D5) {
            *(s16 *)(a + 0x2E) = 0x30D4;
            *(s16 *)(a + 0x36) = 0x11D7;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_801474AC[];
extern u8 D_8014744C[];
extern u8 D_80147434[];
/* Runs the raft-side Sink the White Platform interaction, including the resumed cutscene state, fixed Tomba
 * placement, linked raft-part motion, and transition of the persistent Raft Guy cutscene byte. */
void f_RunRaftGuySinkWhitePlatformInteraction(Actor *actor)
{
    u8 *b;
    Tomba *tomba;

    b = actor->unk14;
    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (D_800BFA42 == 0x80) {
            D_800BF841 = 0;
            tomba = g_Tomba;
            tomba->x = 0x3545;
            tomba->y = -0x168C;
            tomba->z = 0x1040;
            tomba->zone = 0x21;
            tomba->state = 4;
            tomba->subState = 0x18;
            tomba->step = 4;
            f_LoadActorScript(actor, D_801474AC);
            actor->scriptStatus = 2;
            actor->step = 2;
            actor->subState = 1;
        } else if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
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
            switch (actor->step) {
            case 0:
                if (g_EventSinkTheWhitePlatform == 0) {
                    f_LoadActorScript(actor, D_8014744C);
                } else {
                    actor->dialogue = 1;
                    f_LoadActorScript(actor, D_80147434);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 0;
                break;
            case 2:
                actor->state = 3;
                break;
            }
        }
        break;
    }
    switch (actor->contactSide) {
    case 0:
        S16_AT(b, 0x2E) = actor->x;
        S16_AT(b, 0x32) = actor->y + 0x12C;
        S16_AT(b, 0x36) = actor->z;
        break;
    case 1:
        S16_AT(b, 0x2E) = (S32_AT(actor->parts[4], 0x2C) + S32_AT(actor->parts[7], 0x2C)) / 2;
        S16_AT(b, 0x32) = (S32_AT(actor->parts[4], 0x30) + S32_AT(actor->parts[7], 0x30)) / 2;
        S16_AT(b, 0x36) = (S32_AT(actor->parts[4], 0x34) + S32_AT(actor->parts[7], 0x34)) / 2;
        S16_AT(b, 0x56) = (actor->rotY - 0x400) & 0xFFF;
        S16_AT(b, 0x2E) += (rcos(actor->rotY) * 40) >> 12;
        S16_AT(b, 0x36) += (-rsin(actor->rotY) * 40) >> 12;
        S16_AT(b, 0x2E) += 3 - (rand() & 7);
        S16_AT(b, 0x32) += 7 - (rand() & 0xF);
        S16_AT(b, 0x36) += 3 - (rand() & 7);
        break;
    case 2:
        S16_AT(b, 0x2E) = 0x3425;
        S16_AT(b, 0x36) = 0x1033;
        S16_AT(b, 0x32) += 0x10;
        if (S16_AT(b, 0x32) >= -0x15FE) {
            f_PlaySoundEffect(0xE, -0x10, 0);
            D_800BFA42 = 0x83;
            S16_AT(b, 0x32) = -0x15FE;
            actor->contactSide = 3;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_801475E4[];
/* Runs the alternate raft-side NPC interaction, records the first raft introduction bit, and selects later
 * dialogue from Nishiki Bird, Potato Bug, and Evil Water Pig progress. */
void f_RunWaterTempleRaftProgressInteraction(Actor *actor) {
    u8 *g;

    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                if (!(g[0x1D4] & 1)) {
                    g[0x1D4] |= 1;
                    f_LoadActorScript(actor, D_801475E4);
                } else {
                    if (g[0x84] != 0xFF) {
                        actor->dialogue = 8;
                    } else if (g[0xAF] != 0xFF) {
                        actor->dialogue = 9;
                    } else if (g[0x74] != 0xFF) {
                        actor->dialogue = 0xA;
                    } else {
                        actor->dialogue = 0xB;
                    }
                    f_LoadActorScript(actor, D_80147434);
                }
                actor->step = 1;
                actor->scriptStatus = 2;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0x2A8, 0x100) != 0) {
                    actor->subState = 0;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141524[];
/* Two-mode scripted raft-side NPC lifecycle. One branch coordinates Sink the White Platform and the Raft Guy
 * cutscene; the other records the Water Pig Bag/raft introduction state and quest-dependent dialogue. */
void f_UpdateWaterTempleRaftNpcActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        f_SetActorPartModel(actor->parts[0], 0x1E, 0xF);
        f_SetActorPartModel(actor->parts[8], 0x1E, 0x10);
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80148790, D_800A3D18);
        actor->restAnimation = 0;
        f_SetActorAnimation(actor, 0, 0);
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0xC0;
        actor->height = 0x156;
        actor->rotZ = 0;
        actor->rotX = 0;
        switch (actor->subtype) {
        case 0:
            actor->rotY = 0x400;
            AS_VOIDP(actor->unk14) = f_SpawnLastEvilPigAccessActorFromTable(actor, 0);
            break;
        case 1:
            f_SpawnWaterTempleQuestPropActorTypeB(actor);
            actor->rotY = 0x2A8;
            actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
            break;
        }
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_RunRaftGuySinkWhitePlatformInteraction(actor);
            break;
        case 1:
            f_RunWaterTempleRaftProgressInteraction(actor);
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

extern void f_SetActorAnimation();
s32 f_RaftGuyAppearsScriptStep(Actor *actor)
{
    switch (actor->interaction) {
    case 0:
        f_SetActorAnimation(actor, 0xA, 0);
        actor->contactSide = 1;
        actor->interaction++;
        break;
    case 1:
        if (actor->animationDone == 1) {
            actor->x = 0x3465;
            actor->y = -0x168C;
            actor->rotY = 0x514;
            actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
            D_800BFA42 = 0x82;
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_RaftGuyWaitsForRaftScriptStep(Actor *actor)
{
    switch (actor->interaction) {
    default:
        return 0;
    case 0:
        actor->contactSide = 2;
        actor->interaction++;
        break;
    case 1:
        if (actor->contactSide == 3) {
            f_SetActorAnimation(actor, 0, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* Runs the three-phase arrival motion embedded in the Too Dark to See completion script. It switches from
 * animation 99 to 100, applies accelerating fixed-point Z motion while lowering Y, clamps Z to 0xF0E2, and
 * returns true at the destination. */
s32 f_RunTooDarkToSeeNpcArrivalMotion(Actor *actor)
{
    switch (actor->interaction) {
    case 0:
        actor->interaction = 1;
        f_SetActorAnimationIfChanged(actor, 0x63, 0);
        actor->velY = -0x1800;
        actor->unk50 = 0x200;
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->z -= 8;
        actor->velY += actor->unk50;
        if (actor->velY > 0) {
            actor->interaction++;
            f_SetActorAnimationIfChanged(actor, 0x64, 8);
        }
        break;
    case 2:
        POS_Y(actor) += actor->velY << 8;
        actor->z -= 8;
        actor->velY += actor->unk50;
        if (actor->y >= -0xF1E) {
            actor->y = -0xF1E;
            return 1;
        }
        break;
    }
    return 0;
}

extern s32 D_800BF854;
extern u8 D_800BFB04;
extern u8 g_TooDarkToSeeQuestStartScript[];
extern u8 g_TooDarkToSeeStartFollowupNormalScript[];
extern u8 g_TooDarkToSeeStartFollowupAlternateScript[];
extern u8 g_TooDarkToSeeQuestStartFallbackScript[];
extern u8 g_TooDarkToSeeCompletionAndWisdomRewardScript[];
/* Runs the initial Too Dark to See interaction. Its first script starts event 0x6E; appearance and travel
 * flags select a follow-up branch; owning Snow Firefly Box item 0x50 on the ordinary branch loads the
 * completion script and returns 2 so the actor enters the turn-in sequence. Other branches run fallback
 * dialogue, close scripted audio, and wait for camera state 3. */
s32 f_RunTooDarkToSeeQuestStartAndBoxTurnIn(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeQuestStartScript);
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            g = (u8 *)&g_GameState;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeStartFollowupAlternateScript);
                actor->unkBF = 1;
            } else {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeStartFollowupNormalScript);
                actor->unkBF = 0;
            }
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFB04 != 0 && actor->unkBF == 0) {
                actor->step = 0;
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeCompletionAndWisdomRewardScript);
                actor->scriptStatus = 1;
                return 2;
            }
            actor->step++;
            f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeQuestStartFallbackScript);
            actor->scriptStatus = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 4:
        if (D_800E806E == 3) {
            actor->step++;
            D_800BF854 = 1;
        }
        break;
    }
    return 0;
}

extern u8 g_TooDarkToSeeInProgressDialogueAlternateScript[];
extern u8 g_TooDarkToSeeInProgressDialogueNormalScript[];
extern u8 g_TooDarkToSeeBoxTurnInEntryScript[];
extern u8 g_TooDarkToSeePostQuestAfterHolyPedestalDialogueScript[];
extern u8 g_TooDarkToSeePostQuestBeforeHolyPedestalDialogueScript[];
/* f_RunTooDarkToSeeInProgressDialogue, inlined */
static inline void f_RunTooDarkToSeeInProgressDialogue_inl(Actor *actor)
{
    s32 s = actor->step;
    u8 *g;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            {
                s32 one = 1;
                actor->step = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            g = (u8 *)&g_GameState;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeInProgressDialogueAlternateScript);
            } else {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeInProgressDialogueNormalScript);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
            g_ScriptedInteractionMode = 2;
            D_800BF854 = s;
        }
        break;
    }
}
/* f_RunTooDarkToSeeBoxTurnInEntryScript, inlined */
static inline s32 f_RunTooDarkToSeeBoxTurnInEntryScript_inl(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        {
            s32 one = 1;
            actor->step = one;
            f_BeginScriptedInteractionAudio(one, 2);
        }
        f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeBoxTurnInEntryScript);
        actor->scriptStatus = 1;
        break;
    case 1:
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
/* f_RunTooDarkToSeePostQuestDialogue, inlined */
static inline void f_RunTooDarkToSeePostQuestDialogue_inl(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            {
                s32 one = 1;
                actor->step = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            if (g_EventHolyPedestal == 0xFF) {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeePostQuestAfterHolyPedestalDialogueScript);
            } else {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeePostQuestBeforeHolyPedestalDialogueScript);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* Lifecycle for the Water Temple NPC that owns Too Dark to See. It derives its phase from event 0x6E and Snow
 * Firefly Box ownership, starts or resumes the box turn-in scripts, runs the completion and movement
 * sequence, and selects post-quest dialogue according to Holy Pedestal event 0x74. */
void f_UpdateTooDarkToSeeQuestNpcActor(Actor *actor)
{
    s32 one = 1;
    u8 *g;
    u8 *h;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_StartActorSkeletalAnimation(actor, D_80148790, 0);
        actor->flags = 9;
        actor->radius = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0xC0;
        actor->height = 0x156;
        actor->rotY = 0x800;
        h = (u8 *)&g_GameState;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
        if (h[0xB2] == 0xFF) {
            actor->subState = 3;
            actor->y = -0xF1E;
            actor->z = 0x1602;
        } else if (h[0xB2] == 0) {
            actor->subState = 0;
        } else if (!(*(u16 *)(h + 0x2E) & 0x200) && !(h[0x11] & 4) && h[0x294] != 0) {
            actor->subState = 2;
        } else {
            actor->subState = one;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            if (f_RunTooDarkToSeeQuestStartAndBoxTurnIn(actor) == 2) {
                actor->subState = 2;
                actor->step = 1;
            }
            break;
        case 1:
            f_RunTooDarkToSeeInProgressDialogue_inl(actor);
            break;
        case 2:
            if (f_RunTooDarkToSeeBoxTurnInEntryScript_inl(actor) != 0) {
                actor->subState++;
            }
            break;
        case 3:
            f_RunTooDarkToSeePostQuestDialogue_inl(actor);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
        actor->hitAngle = 0;
        if (g_EventTooDarkToSee != 0xFF) {
            actor->active = 0;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_HalfSpellOfWisdomItem;
/* Selects scripted-presentation variant 10 when no half Spell of Wisdom is owned, otherwise variant 15, then
 * returns true. The Too Dark to See completion script invokes this immediately before spawning item 0x74, the
 * half Spell of Wisdom reward. */
s32 f_SelectWisdomHalfRewardPresentationVariant(u8 *p)
{
    if (g_HalfSpellOfWisdomItem == 0) {
        p[0x7A] = 0xA;
    } else {
        p[0x7A] = 0xF;
    }
    return 1;
}

/* Allocates Water Temple quest-prop mode 0x1A, the reviewed Too Dark to See reveal actor, as a child of the
 * quest NPC. On successful allocation it marks the child area-owned, removes one Snow Firefly Box item 0x50
 * with the native message, and returns true. */
s32 f_SpawnTooDarkToSeeRevealPropAndConsumeSnowFireflyBox(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 2, 3, 0x10);

    if (r != 0) {
        r->callback = f_UpdateWaterTempleQuestPropActor;
        r->subtype = 0x1A;
        r->poolFlags |= 0x80;
        f_RemoveItemWithMessage(0x50, 1);
        return 1;
    }
    return 0;
}

/* Configures the completion-script interaction position from Tomba X, Tomba Z minus 200, and fixed Y 0x15ED,
 * switches the current script actor to control mode 3, and returns true. */
s32 f_ConfigureTooDarkToSeeRewardInteractionPosition(Actor *a0)
{
    S13AE38 v;
    Tomba *tomba;

    tomba = g_Tomba;
    v.a = tomba->x;
    v.b = tomba->y - 0xC8;
    v.c = 0x15ED;
    f_SetScriptActorInteractionOffset(a0, 1, &v);
    f_SetCurrentScriptActorMode(3);
    return 1;
}

/* Returns whether the current script actor's signed control-mode byte at offset 3 is zero. Too Dark to See
 * uses it as a completion-script wait predicate after requesting control mode 3. */
s32 f_IsCurrentScriptActorControlModeIdle(void) {
    return U8_AT(*(void **)0x1F800214, 3) == 0;
}

/* Standalone form of the Too Dark to See in-progress dialogue state machine. It selects ordinary or alternate
 * dialogue from appearance and travel flags, runs the actor script, closes scripted audio, enables letterbox
 * exit state 2, and sets shared completion latch 0x800BF854. */
void f_RunTooDarkToSeeInProgressDialogue(Actor *actor)
{
    s32 s = actor->step;
    u8 *g;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            {
                s32 one = 1;
                actor->step = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            g = (u8 *)&g_GameState;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeInProgressDialogueAlternateScript);
            } else {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeInProgressDialogueNormalScript);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
            g_ScriptedInteractionMode = 2;
            D_800BF854 = s;
        }
        break;
    }
}

/* Standalone wrapper for the Too Dark to See resumed box-turn-in entry script. It begins scripted audio, runs
 * the entry script that transitions into the event completion sequence, closes audio when finished, and
 * returns true. */
s32 f_RunTooDarkToSeeBoxTurnInEntryScript(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        {
            s32 one = 1;
            actor->step = one;
            f_BeginScriptedInteractionAudio(one, 2);
        }
        f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeeBoxTurnInEntryScript);
        actor->scriptStatus = 1;
        break;
    case 1:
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

/* Standalone post-quest dialogue state machine for the Too Dark to See NPC. On interaction it selects
 * dialogue according to whether Holy Pedestal event 0x74 is complete, runs the script, and restores scripted
 * audio state. */
void f_RunTooDarkToSeePostQuestDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            {
                s32 one = 1;
                actor->step = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            if (g_EventHolyPedestal == 0xFF) {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeePostQuestAfterHolyPedestalDialogueScript);
            } else {
                f_InitializeActorScript(actor, D_80148790, g_TooDarkToSeePostQuestBeforeHolyPedestalDialogueScript);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_8014796C[];
void f_UpdateBlueBeardFirstMeeting(Actor *actor) {
    if (g_TombaZone_s8Array == 0x2B) {
        actor->flags = 3;
    } else {
        actor->flags = 2;
    }
    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0:
        if (!(g_Tomba_appearanceFlags & 0x8200) && g_TombaZone_s8Array == 0x2B && g_TombaX_s8Array >= 0x37AA) {
            actor->subState = 1;
        }
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_8014796C);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            D_800BFA43 = 1;
            actor->flags = 9;
            actor->heightOffset = 0xC0;
            actor->height = 0x180;
            actor->step = 0;
            actor->subState = 0;
            actor->behaviour = 1;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_800BFA38;
extern u8 D_80147A3C[];
extern u8 D_8014795C[];
void f_UpdateBlueBeardInRoom2B(Actor *actor) {
    if (g_TombaZone_s8Array == 0x2B) {
        actor->flags = 9;
    } else {
        actor->flags = 2;
    }
    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (D_800BFA38 != 0) {
                    f_LoadActorScript(actor, D_80147A3C);
                    actor->step = 2;
                } else {
                    actor->dialogue = 4;
                    f_LoadActorScript(actor, D_8014795C);
                    actor->step = 1;
                }
                actor->scriptStatus = 2;
                break;
            case 2:
                D_800BFA43 = 2;
                actor->behaviour = 2;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

s32 f_ThrowPanelIntoPlaceScriptStep(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x14);

    s32 dx, dy, dz;

    switch (a[0x78]) {
    case 0:
        o[5] = 0;
        f_StartTombaScriptedAnimation(g_Tomba, 0x8098, 4);
        S16_AT(a, 0x40) = 0xF;
        a[0x78]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) != 0) {
            return 0;
        }
        f_QueueItemMessage(0x9D, 1);
        f_RemoveItemWithoutMessage(0x9D, 1);
        o[5] = 2;
        a[0x78]++;
        break;
    case 2:
        dx = (0x37A9 - S16_AT(o, 0x2E)) << 8;
        dy = (-0x22F1 - S16_AT(o, 0x32)) << 8;
        dz = (0x1E92 - S16_AT(o, 0x36)) << 8;
        S16_AT(a, 0x40) = 0x1E;
        S16_AT(a, 0x50) = -0x3000;
        a[0x78]++;
        S16_AT(a, 0x48) = dx / 30;
        S16_AT(a, 0x4A) = dy / 30;
        S16_AT(a, 0x4C) = dz / 30;
        break;
    case 3:
        S32_AT(o, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(o, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(o, 0x34) += S16_AT(a, 0x4C) << 8;
        S32_AT(o, 0x30) += S16_AT(a, 0x50) << 8;
        S16_AT(a, 0x50) += 0x340;
        if (--S16_AT(a, 0x40) == 0) {
            f_PlaySoundEffect(0x38, 0x16, 0);
            f_PlaySoundEffect(0x2A, 0x14, 0);
            S16_AT(o, 0x2E) = 0x37A9;
            S16_AT(o, 0x32) = -0x22F1;
            S16_AT(o, 0x36) = 0x1E92;
            o[5] = 0;
            o[3] = 2;
            o[0] = 1;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_80147944[];
s32 f_PurifyTempleCutsceneScriptStep(u8 *a)
{
    u8 *c = g_CameraState_u8Array;
    s32 m;
    s32 h;

    if (S16_AT(a, 0x42) != 0) {
        S16_AT(a, 0x42)++;
    }
    switch (a[0x78]) {
    case 0:
        m = f_SpawnFlaggedTransientEffectAtFixedPosition(0x90C, a + 0x2C, -0xA);
        if (m != 0) {
            S16_AT(a, 0x42) = 1;
            a[0x78]++;
        }
        break;
    case 1:
        if (S16_AT(a, 0x42) < 0x2E) {
            if (!(S16_AT(a, 0x42) & 7)) {
                f_PlaySoundEffect(0x31, -0x14, 0);
            }
        } else {
            D_800BFA43 = 3;
            a[0x78]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x42) == 0x73) {
            f_SetCameraFocusPosition(D_1F8000DC);
            f_StartCameraTransformInterpolation(c, D_80147944, 0x1E);
            a[0x78]++;
        } else if (!(S16_AT(a, 0x42) & 0xF)) {
            f_PlaySoundEffect(0x1C, -0x12, 0);
        }
        break;
    case 3:
        if (f_UpdateCameraTransformInterpolation(c) != 0) {
            S16_AT(a, 0x4E) = U16_AT(c, 0x3A);
            S16_AT(a, 0x50) = U16_AT(c, 0x3E);
            S16_AT(a, 0x52) = U16_AT(c, 0x42);
            a[0x78]++;
        }
    case 4:
        if (S16_AT(a, 0x42) == 0xA0) {
            f_PlaySoundEffect(0x2F, -0xA, 0);
            D_800BFA43 = 4;
            a[0x78] = 5;
        } else if (!(S16_AT(a, 0x42) & 0xF)) {
            f_PlaySoundEffect(0x1C, -0x12, 0);
        }
        break;
    case 5:
        switch (S16_AT(a, 0x42)) {
        case 0xAF:
            a[0x78]++;
        case 0xA5:
            f_PlaySoundEffect(0x30, -0xF, 0);
            break;
        }
        break;
    case 6:
        if (S16_AT(a, 0x42) >= 0xDC) {
            D_800BFA43 = 5;
            a[0x78]++;
        }
        break;
    case 7:
        if (S16_AT(a, 0x42) >= 0x136) {
            return 1;
        }
        break;
    }
    if ((u16)(U16_AT(a, 0x42) - 0xC8) < 0x6F) {
        f_StartControllerVibration(0, 0, 0x81, 2);
        if (!(S16_AT(a, 0x42) & 7) && S16_AT(a, 0x42) < 0x128) {
            f_PlaySoundEffect(0x2F, -0xA, 0);
        }
        m = 3;
        if (S16_AT(a, 0x42) < 0x100) {
            m = 7;
        }
        h = (s16)m >> 1;
        if ((s16)m != 0) {
            S16_AT(c, 0x3A) = U16_AT(a, 0x4E) + (h - (m & rand()));
            S16_AT(c, 0x3E) = U16_AT(a, 0x50) + (h - (m & rand()));
            S16_AT(c, 0x42) = U16_AT(a, 0x52) + (h - (m & rand()));
        }
    }
    return 0;
}

extern u8 D_800BFB51;
extern u8 D_80147AF4[];
void f_UpdateBlueBeardInRoom2D(Actor *actor) {
    if (g_TombaZone_s8Array == 0x2D) {
        actor->flags = 9;
    } else {
        actor->flags = 2;
    }
    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (D_800BFB51 != 0) {
                    f_LoadActorScript(actor, D_80147AF4);
                    actor->step = 2;
                } else {
                    actor->dialogue = 0xC;
                    f_LoadActorScript(actor, D_8014795C);
                    actor->step = 1;
                }
                actor->scriptStatus = 2;
                break;
            case 2:
                actor->behaviour = 3;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

void f_UpdateBlueBeardAfterPurify(Actor *actor) {
    if (g_TombaZone_s8Array == 0x2D) {
        actor->flags = 9;
    } else {
        actor->flags = 2;
    }
    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (g_PurifiedAreas & 0x100) {
                    actor->dialogue = 0x11;
                } else {
                    actor->dialogue = 0x10;
                }
                f_LoadActorScript(actor, D_8014795C);
                actor->step = 1;
                actor->scriptStatus = 2;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_801414AC[];
void f_UpdateWaterTempleBlueBeardActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_801414AC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80148790, D_800A3D18);
        actor->restAnimation = 0;
        f_SetActorAnimation(actor, 0, 0);
        actor->flags = 9;
        S16_AT(actor, 0x80) = 0x8C;
        S16_AT(actor, 0x82) = 0x118;
        S16_AT(actor, 0x84) = 0xC0;
        S16_AT(actor, 0x86) = 0x180;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x54) = 0;
        S16_AT(actor, 0x42) = 0;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        switch (D_800BFA43) {
        case 0:
            actor->flags = 2;
            S16_AT(actor, 0x84) = 0x7D0;
            S16_AT(actor, 0x86) = 0x890;
            actor->rotY = 0x92E;
            actor->behaviour = 0;
            break;
        case 1:
            actor->x = 0x3911;
            actor->y = -0x231C;
            actor->z = 0x23A8;
            actor->rotY = 0xD2A;
            actor->behaviour = 1;
            break;
        case 2:
        default:
            actor->flags = 2;
            actor->x = 0x3731;
            actor->y = -0x231C;
            actor->z = 0x2008;
            actor->rotY = 0x52A;
            if (D_800BFA43 == 2) {
                actor->behaviour = 2;
            } else {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x90C, POS(actor), -0xA);
                actor->behaviour = 3;
            }
            break;
        }
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateBlueBeardFirstMeeting(actor);
            break;
        case 1:
            f_UpdateBlueBeardInRoom2B(actor);
            break;
        case 2:
            f_UpdateBlueBeardInRoom2D(actor);
            break;
        case 3:
            f_UpdateBlueBeardAfterPurify(actor);
            break;
        }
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

s32 f_HoldUpPanelScriptStep(Actor *actor)
{
    void *r;
    switch (actor->interaction) {
    default:
        return 0;
    case 0:
        r = f_SpawnWaterTempleMechanismActor(actor, 4);
        if (r != 0) {
            D_800BFA38 = 2;
            AS_VOIDP(actor->unk14) = r;
            f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
            actor->interaction++;
        }
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_StartLinkedActorScriptStep(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x14), 5) = 1;
    return 1;
}

s32 f_ForgePanelHammerScriptStep(Actor *actor) {
    u8 *c = g_SpawnedPickup;
    s32 r;

    switch (actor->interaction) {
    case 0:
        f_SetActorAnimation(actor, 0x11, 4);
        f_StartTombaScriptedAnimation(g_Tomba, 0x80B4, 4);
        actor->interaction++;
        break;
    case 1:
        if (*(u16 *)(actor->sequence + 4) != 0) {
            f_StartControllerVibration(0, 0, 0xA0, 4);
            if (actor->scriptCommand == 0) {
                f_PlaySoundEffect(0x31, 8, 0);
            } else {
                f_PlaySoundEffect(0xF, 5, 0);
            }
            actor->interaction = 2;
        }
        break;
    case 2:
        r = rand() & 0xF;
        *(s16 *)(c + 0x2E) = AS_U16(actor->velX) + 7 - r;
        r = rand() & 0xF;
        *(s16 *)(c + 0x32) = AS_U16(actor->velY) + 7 - r;
        r = rand() & 0xF;
        *(s16 *)(c + 0x36) = AS_U16(actor->velZ) + 7 - r;
        if (actor->animationDone == 1) {
            *(s16 *)(c + 0x2E) = AS_U16(actor->velX);
            *(s16 *)(c + 0x32) = AS_U16(actor->velY);
            *(s16 *)(c + 0x36) = AS_U16(actor->velZ);
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_ForgePanelFinishScriptStep(u8 *a) {
    u8 *b = g_SpawnedPickup;
    switch (a[0x78]) {
    case 0:
        f_SetActorAnimation(a, 0x12, 4);
        f_StartTombaScriptedAnimation(g_Tomba, 0x80B4, 4);
        a[0x78]++;
        break;
    case 1:
        if (U16_AT(*(u8 **)(a + 0x38), 4) != 0) {
            f_StartControllerVibration(0, 0, 0xF0, 8);
            S16_AT(a, 0x72) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if ((U16_AT(a, 0x72) & 3) == 0) {
            f_PlaySoundEffect(0x31, 6, 0);
        }
        if (++S16_AT(a, 0x72) >= 7) {
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] == 1) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x91A, b + 0x2C, -0xA);
            f_SetActorPartModel(*(s32 *)(b + 0xC0), 0xC, 0x6B);
            S16_AT(b, 0x2E) = U16_AT(a, 0x48) + 0x32;
            S16_AT(b, 0x32) = U16_AT(a, 0x4A);
            S16_AT(b, 0x36) = U16_AT(a, 0x4C);
            S16_AT(b, 0x54) = 0xBB8;
            return 1;
        }
        break;
    }
    if (a[0x78] >= 2) {
        S16_AT(b, 0x2E) = U16_AT(a, 0x48) + 7 - (rand() & 0xF);
        S16_AT(b, 0x32) = U16_AT(a, 0x4A) + 7 - (rand() & 0xF);
        S16_AT(b, 0x36) = U16_AT(a, 0x4C) + 7 - (rand() & 0xF);
    }
    return 0;
}

extern u8 D_800BFA36;
extern u8 D_80147C3C[];
extern u8 D_800A3E58[];
extern u8 D_80147C2C[];
extern u8 D_80147C64[];
/* Runs the Crystal Panel maker's crafting interaction, branching on Crystal ownership and advancing
 * MakingCrystalPanelCutscene into the crafting behavior. */
void f_RunCrystalPanelMakerCraftingInteraction(Actor *actor) {
    u8 *g;
    s32 n;
    s32 st = actor->subState;
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D90_u8Array);
            actor->scriptStatus = 2;
            if (D_800BFA36 == 0) {
                actor->step = 0;
            } else {
                actor->step = 1;
            }
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = st;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) break;
        n = actor->step;
        switch (n) {
        case 0:
            f_LoadActorScript(actor, D_80147C3C);
            actor->scriptStatus = 2;
            actor->step = 1;
            break;
        case 1:
            g = (u8 *)&g_GameState;
            if (g[0x2E2] == 0) {
                if (g[0x1C6] == 0) {
                    g[0x1C6] = 1;
                    f_LoadActorScript(actor, D_800A3E58);
                } else {
                    actor->dialogue = 3;
                    f_LoadActorScript(actor, D_80147C2C);
                }
            } else {
                g[0x1C6] = 2;
                f_LoadActorScript(actor, D_80147C64);
            }
            actor->step = 2;
            actor->scriptStatus = 2;
            break;
        case 2:
            if (f_StepActorYawTowardAngle(actor, 0x6D2, 0x100) != 0) {
                if (D_800BFA36 == 2) {
                    actor->behaviour = 1;
                }
                actor->subState = 0;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

/* Runs the Crystal Panel maker's post-crafting dialogue, selecting text from the mermaid, white-platform,
 * reflector, and Evil Water Pig quest states. */
void f_RunCrystalPanelMakerPostCraftInteraction(Actor *actor) {
    u8 *g;

    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(actor, D_800A3D90_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x6E] != 0xFF) {
                    actor->dialogue = 0xA;
                } else if (g[0x71] != 0xFF) {
                    actor->dialogue = 0xC;
                } else if (g[0x73] == 0) {
                    actor->dialogue = 0xD;
                } else if (g[0x73] != 0xFF) {
                    actor->dialogue = 0xB;
                } else if (g[0x74] != 0xFF) {
                    actor->dialogue = 0xD;
                } else {
                    actor->dialogue = 0xE;
                }
                f_LoadActorScript(actor, D_80147C2C);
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
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

/* Scripted Crystal Panel maker lifecycle. It branches on Crystal ownership and MakingCrystalPanelCutscene,
 * then switches to post-crafting dialogue after the panel is made. */
void f_UpdateCrystalPanelMakerNpcActor(Actor *actor)
{
    u8 *g;
    s32 k;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        f_SetActorPartModel(actor->parts[1], 0x1E, 0x11);
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80148790, D_800A3D18);
        actor->restAnimation = 2;
        f_SetActorAnimation(actor, 2, 0);
        k = 0x80;
        actor->renderKind = k;
        actor->flags = 9;
        actor->width = 0x100;
        actor->heightOffset = 0xA0;
        actor->height = 0x136;
        actor->rotY = 0x6D2;
        actor->radius = k;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x54) = 0;
        if (D_800BFA36 != 2) {
            actor->behaviour = 0;
        } else {
            actor->behaviour = 1;
        }
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_RunCrystalPanelMakerCraftingInteraction(actor);
            break;
        case 1:
            f_RunCrystalPanelMakerPostCraftInteraction(actor);
            break;
        }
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

s32 f_PlacePanelOnBenchScriptStep(u8 *p)
{
    u8 *a = g_SpawnedPickup;

    a[5] = 1;
    a[0x5E] = 0;
    *(s16 *)(a + 0x60) = 0;
    a[6] = 0;
    *(s16 *)(p + 0x48) = *(s16 *)(a + 0x2E) = 0x1A90;
    *(s16 *)(p + 0x4A) = *(s16 *)(a + 0x32) = -0x125E;
    *(s16 *)(p + 0x4C) = *(s16 *)(a + 0x36) = 0x2CEC;
    return 1;
}

extern u8 D_80141614[];
void f_Update100YearOldManState1_0(Actor *arg0);
void f_AdvanceActorResponseScript(Actor *a);
void f_Advance100YearOldManScriptState(Actor *p);
/* Scripted 100-Year-Old Man lifecycle selected by event and 100-Year Amulet ownership, including pre-event,
 * turn, dialogue, and completion phases. */
void f_Update100YearOldManActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 v;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80141614) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80148790, D_800A3D90_u8Array);
        f_SetActorAnimation(actor, 0xB, 0);
        actor->rotY = 0x140;
        st = (u8 *)&g_GameState;
        v = st[0xCD];
        if (v == 0xFF) {
            actor->behaviour = 3;
            f_SetActorAnimationIfChanged(actor, 0, 0);
        } else if (!(v & 0x40)) {
            actor->behaviour = 0;
        } else if (st[0x2E9] != 0) {
            actor->behaviour = 2;
        } else {
            actor->behaviour = 1;
        }
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x50;
        actor->height = 0x90;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotY = 0x800;
        actor->rotZ = 0;
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_Update100YearOldManState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript(actor);
            break;
        case 2:
            f_Advance100YearOldManScriptState(actor);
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

extern M2C_UNK D_800A3D90;
void f_Update100YearOldManState1_0(Actor *actor) {
    if (actor->hitAngle == 3) {
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(actor, &D_800A3D90);
        actor->scriptStatus = 1;
        actor->subState = 1;
    }
}

extern void *D_80147E24[];
void f_AdvanceActorResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_80147E24[actor->behaviour]);
        actor->subState = 2;
        actor->scriptStatus = 1;
    }
}

/* Script callback for the 100-Year-Old Man actor. After script completion it records the event's intermediate
 * bit, advances the actor's script mode, and resets its interaction phase. */
void f_Advance100YearOldManScriptState(Actor *actor)
{
    u8 *g;

    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            g = (u8 *)&g_GameState;
            g[0xCD] |= 0x40;
        case 2:
            actor->behaviour++;
            break;
        }
        actor->subState = 0;
    }
}

extern u8 D_800BFB59;
s32 f_CheckPanelMakerQuestScriptStep(u8 *a)
{
    if (D_800BFB59 != 0) {
        a[0x5E] = 0x2;
        return 3;
    }
    return 2;
}

extern s16 D_80147E98[][5];
s32 f_GiantFishSwimsToPointScriptStep(Actor *actor)
{
    s16 v[3];
    s16 *t = D_80147E98[actor->scriptCommand];
    u8 *r;
    u8 *q;
    s32 hy, tx, ty, tz, tw;

    switch (actor->interaction) {
    case 0:
        if (actor->scriptCommand == 1) {
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(POS(actor));
            r = f_SpawnTransientEffectAtShortPosition(0x913, 0, -0x1E);
            if (r != 0) {
                *(u8 **)(r + 0x10) = actor;
            }
            AS_PTR(actor->linked) = r;
        } else {
            f_PlaySoundEffect(2, -7, 0);
            AS_S32(actor->linked) = 0;
        }
        f_SetActorAnimation(actor, 2, 4);
        ty = t[1];
        hy = actor->y;
        tz = t[2];
        tw = t[3];
        actor->unk4E = ((t[0] - actor->x) << 8) / t[4];
        actor->unk50 = ((ty - hy) << 8) / t[4];
        actor->unk52 = ((tz - actor->z) << 8) / t[4];
        actor->velZ = ((tw - actor->rotZ) << 8) / t[4];
        actor->timer = t[4];
        actor->interaction++;
    case 1:
        if (actor->scriptCommand == 0 && actor->timer == t[4] - 7) {
            v[0] = U16_AT(AS_S32(actor->parts[6]), 0x2C);
            v[1] = -0x2208;
            v[2] = U16_AT(AS_S32(actor->parts[6]), 0x34);
            f_SpawnEffect914AtPoint(7, v, 0x10);
        }
        if (actor->timer == 0) {
            f_SetActorAnimation(actor, 0, 4);
            actor->x = t[0];
            actor->y = t[1];
            actor->z = t[2];
            actor->rotZ = t[3];
            q = (u8 *)AS_S32(actor->linked);
            if (q != 0) {
                q[4] = 2;
            }
            return 1;
        }
        if (actor->scriptCommand == 1 && actor->y >= -0x2AF8) {
            f_SetCameraFocusPosition(POS(actor));
        }
        actor->timer--;
        POS_X(actor) += actor->unk4E << 8;
        POS_Y(actor) += actor->unk50 << 8;
        POS_Z(actor) += actor->unk52 << 8;
        actor->rotZ += actor->velZ >> 8;
        break;
    }
    return 0;
}

s32 f_GiantFishSwimsAwayScriptStep(Actor *actor) {
    u8 *o;
    s32 dx, dy, dz, dw;
    switch (actor->interaction) {
    case 0:
        o = f_SpawnTransientEffectAtShortPosition(0x918, 0, -0x1E);
        if (o != 0) {
            *(u8 **)(o + 0x10) = actor;
        }
        f_PlaySoundEffect(7, 0xF, 0);
        f_SetActorAnimation(actor, 2, 4);
        dx = 0x3335 - actor->x;
        dy = -0x21BC - actor->y;
        dz = 0x1D15 - actor->z;
        dw = 0xD20 - actor->rotY;
        actor->unk4E = (dx << 8) / 32;
        actor->unk50 = (dy << 8) / 32;
        actor->unk52 = (dz << 8) / 32;
        actor->velZ = (dw << 8) / 32;
        actor->velY = -0x2C00;
        actor->timer = 0x20;
        actor->interaction++;
    case 1:
        if (actor->timer == 0) {
            f_SetActorAnimation(actor, 0, 4);
            actor->x = 0x3335;
            actor->y = -0x21BC;
            actor->z = 0x1D15;
            actor->rotZ = 0xD20;
            f_PlaySoundEffect(7, 2, 0);
            return 1;
        }
        actor->timer--;
        POS_X(actor) += actor->unk4E << 8;
        POS_Y(actor) += actor->unk50 << 8;
        POS_Z(actor) += actor->unk52 << 8;
        actor->rotY += actor->velZ >> 8;
        POS_Y(actor) += actor->velY << 8;
        actor->velY += 0x380;
        if (actor->y >= -0x21BB) {
            actor->y = -0x21BC;
        }
        if (actor->velY >= 0) {
            actor->rotZ += 0x18;
            if (actor->rotZ > 0x1000) {
                actor->rotZ = 0x1000;
            }
        }
        break;
    }
    return 0;
}

extern u8 D_80147E40[];
extern u8 D_80147EAC[];
void f_UpdateGiantFishWakeupState1(Actor *actor) {
    u8 *o;
    s32 s;
    switch (actor->subState) {
    case 0:
        if (g_EventWakeUpTheGiantFish == 0) {
            actor->subState = 1;
        } else {
            actor->subState = 2;
        }
        actor->step = 0;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->step) {
        case 0:
            if (g_Tomba_appearanceFlags & 0x8200) break;
            if (g_TombaZone_s8Array != 0x15) break;
            if (g_TombaZ_s8Array < 0x16A8) break;
            actor->step = 1;
            break;
        case 1:
            if (f_TryPrepareTombaForInteraction() != 0) {
                f_BeginScriptedInteractionAudio(1, 2);
                f_LoadActorScript(actor, D_80147E40);
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 2:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step = 0;
                actor->subState++;
            }
            break;
        }
        break;
    case 2:
        s = actor->step;
        switch (s) {
        case 0:
            if (g_TombaZone_s8Array == 0x15) {
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
            } else {
                f_TestAndQueueActorForRender(actor);
            }
            if (D_800BFA3B == 3) {
                o = f_SpawnTransientEffectAtShortPosition(0x915, 0, -0x1E);
                if (o != 0) {
                    *(u8 **)(o + 0x10) = actor;
                }
                f_LoadActorScript(actor, D_80147EAC);
                actor->scriptStatus = 2;
                f_SetActorPartModel(AS_S32(actor->parts[6]), 0x21, 6);
                actor->step++;
            }
            break;
        case 1:
            actor->active = s;
            f_QueueClass2Or9ActorForRender(actor);
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->state = 3;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141814[];
extern u8 D_80149E30[];
/* Scripted Giant Fish wake-up actor. It waits for the matching location and event state, prepares Tomba
 * interaction, runs the wake-up presentation, swaps the fish model, and retires afterward. */
void f_UpdateGiantFishWakeupActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 7, *(s32 *)(g + 0x84), D_80141814) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x88);
        f_SetActorPartModel(actor->parts[6], 0x21, 7);
        f_InitializeActorScript(actor, D_80149E30, D_800A3D18);
        f_SetActorAnimation(actor, 0, 0);
        actor->flags = 2;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotY = 0x568;
        actor->rotZ = 0;
        actor->state++;
        break;
    case 1:
        f_UpdateGiantFishWakeupState1(actor);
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

/* Counts +0x72 down. Returns 1 at zero or when a scene takes control of Tomba. */
s32 f_TickActorDelay(void *arg0) {
    u16 temp_v0;

    if ((g_TombaCutsceneControl != 0) || (temp_v0 = U16_AT(arg0, 0x72), U16_AT(arg0, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

s32 f_GiantFishTurnsAroundScriptStep(Actor *actor) {
    s32 k = 0x66;
    s32 t;
    if (actor->scriptCommand == 0) {
        k = 0x2C;
    }
    switch (actor->interaction) {
    case 0:
        f_PlaySoundEffect(7, -6, 0);
        actor->unk64 = AS_U16(actor->rotY) + 0x800;
        if (actor->scriptCommand == 0) {
            f_SetActorAnimation(actor, 1, 4);
        } else {
            f_SetActorAnimation(actor, 2, 4);
        }
        actor->interaction++;
        break;
    case 1:
        t = AS_U16(actor->rotY) + k;
        actor->rotY = t;
        if ((s16)t >= actor->unk64) {
            actor->rotY = t & 0xFFF;
            f_SetActorAnimation(actor, 0, 4);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

s32 f_MakeGiantFishTransparentScriptStep(u8 *p)
{
    s32 i = 0;

    p[0xD] |= 4;
    for (; i < p[9]; i++) {
        (*(u8 **)(p + 0xC0 + i * 4))[0x3F] = 0xF1;
    }
    return 1;
}

s32 f_SetGiantFishRollScriptStep(void *arg0) {
    U16_AT(arg0, 0x58) = (u16) U16_AT(arg0, 0x72);
    return 1;
}

typedef struct { u16 a, b; } Range;
extern Range D_80147FB4[];
extern Range D_80147FCC[];
extern Range D_8014800C[];
extern Range D_80148080[];
extern Range D_801480C0[];
extern Range D_80148100[];
extern Range D_80148148[];
extern Range D_80148188[];
extern Range D_801481F0[];
extern Range D_8014820C[];
extern Range D_80148288[];
extern Range D_80148330[];
extern Range D_80148368[];
extern Range D_801483A4[];
extern Range D_801483D0[];
extern Range D_80148414[];
extern Range D_8014846C[];
extern Range D_801484C4[];
extern Range D_8014851C[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80147FB4;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_80147FCC;
        n = 0xC;
        base = 0;
        break;
    case 2:
        t = D_8014800C;
        n = 0xC;
        base = 0x2CF;
        break;
    case 3:
        t = D_80148080;
        n = 0xE;
        base = 0x43F;
        break;
    case 4:
        t = D_801480C0;
        n = 0x1C;
        base = 0x3F6;
        break;
    case 5:
        t = D_80148100;
        n = 0x19;
        base = 0x310;
        break;
    case 6:
        t = D_80148148;
        n = 0x15;
        base = 0x3E3;
        break;
    case 7:
        t = D_80148188;
        n = 0x1E;
        base = 0x379;
        break;
    case 8:
        t = D_801481F0;
        n = 0x6;
        base = 0x472;
        break;
    case 9:
        t = D_8014820C;
        n = 0xA;
        base = 0x143;
        break;
    case 10:
        t = D_80148288;
        n = 0x2;
        base = 0x61;
        break;
    case 11:
        t = D_80148330;
        n = 0xD;
        base = 0x3B3;
        break;
    case 12:
        t = D_80148368;
        n = 0x18;
        base = 0x1B4;
        break;
    case 13:
        t = D_801483A4;
        n = 0x7;
        base = 0x3EF;
        break;
    case 14:
        t = D_801483D0;
        n = 0x12;
        base = 0x2CA;
        break;
    case 15:
        t = D_80148414;
        n = 0x1D;
        base = 0x36C;
        break;
    case 16:
        t = D_8014846C;
        n = 0x11;
        base = 0x31C;
        break;
    case 17:
        t = D_801484C4;
        n = 0x18;
        base = 0x3AA;
        break;
    case 18:
        t = D_8014851C;
        n = 0x2;
        base = 0x42D;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern u16 D_8014853C[];
/* Runs the six-phase motion used by Too Dark to See cutscene-effect variants: randomized delay and drift, a
 * short accelerated arc toward the scene anchor, then a persistent oscillation around the scratchpad scene
 * position. */
void f_UpdateTooDarkToSeeCutsceneEffectMotion(u8 *a)
{
    s32 x;
    s32 z;
    s16 n;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x50) = 0;
        *(s16 *)(a + 0x40) = 0x3C;
        a[5]++;
        a[3] = rand() & 7;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x50) = 0;
            a[5]++;
            *(s16 *)(a + 0x40) = a[3] * 10;
        } else {
            *(s16 *)(a + 0x32) -= 4;
            *(s32 *)(a + 0x30) -= rsin(*(s16 *)(a + 0x50)) * 0xC0;
            *(s16 *)(a + 0x50) += 0x80;
            *(s16 *)(a + 0x36) += D_8014853C[a[3]];
        }
        break;
    case 2:
        if (*(s16 *)(a + 0x40) != 0) {
            *(s32 *)(a + 0x30) -= rsin(*(s16 *)(a + 0x50)) << 7;
            *(s16 *)(a + 0x50) += 0x100;
            *(s16 *)(a + 0x40) -= 1;
        } else {
            a[5]++;
        }
        break;
    case 3:
        a[5]++;
        MEMBER_AT(s16, a, 0x50) = -0x1800;
        MEMBER_AT(s16, a, 0x52) = 0x400;
        MEMBER_AT(s16, a, 0x40) = 8;
        MEMBER_AT(s16, a, 0x4A) = ((g_TombaY - *(s16 *)(a + 0x32) - 0xFA) * 16) / *(s16 *)(a + 0x40);
        MEMBER_AT(s16, a, 0x4C) = ((g_TombaZ_s8Array - *(s16 *)(a + 0x36)) * 16) / *(s16 *)(a + 0x40);
    case 4:
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 12;
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) << 12;
        *(s16 *)(a + 0x50) += *(s16 *)(a + 0x52);
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 5:
        a[5]++;
        if (rand() & 1) {
            *(s16 *)(a + 0x52) = 0;
        } else {
            *(s16 *)(a + 0x52) = 0x800;
        }
        *(s16 *)(a + 0x50) = 0;
        break;
    case 6:
        x = *(u16 *)&g_TombaY;
        z = *(u16 *)&g_TombaZ_s8Array;
        *(s16 *)(a + 0x32) = x - 0xFA;
        *(s16 *)(a + 0x36) = z;
        *(s32 *)(a + 0x30) += rsin(*(s16 *)(a + 0x50)) << 11;
        if (a[3] & 1) {
            *(s16 *)(a + 0x44) = (rsin(*(s16 *)(a + 0x52)) * 0xC0) >> 4;
        } else {
            *(s16 *)(a + 0x44) = (rsin(*(s16 *)(a + 0x52)) * 0xA0) >> 4;
        }
        *(s16 *)(a + 0x50) += 0x28;
        *(s16 *)(a + 0x52) += 0x18;
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x44);
        break;
    }
}

void f_DrawProjectedEffectSpriteStream();
/* Lifecycle for one Too Dark to See reveal effect. It initializes the effect renderer and motion, keeps it
 * visible, adds escalating sound for variant 0 after cutscene state 0x13, and retires other variants once the
 * sequence passes that state. */
void f_UpdateTooDarkToSeeCutsceneEffectActor(u8 *a) {
    switch (a[4]) {
    case 0:
        a[0xB] = 0x16;
        a[0xD] = 1;
        S32_AT(a, 0x78) = 0;
        S32_AT(a, 0x7C) = (s32)f_DrawProjectedEffectSpriteStream;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x42) = 0;
        a[4]++;
        break;
    case 1:
        f_UpdateTooDarkToSeeCutsceneEffectMotion(a);
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (D_800BFA50 >= 0x14) {
            if (a[3] == 0 && S16_AT(a, 0x60) < 7) {
                if ((++U16_AT(a, 0x42) & 3) == 0) {
                    f_PlaySoundEffect(0x38, (s8)(S16_AT(a, 0x60) * 2 + 0xA), 0);
                    S16_AT(a, 0x60)++;
                }
            } else {
                a[4] = 3;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateTooDarkToSeeCutsceneEffectActor();
/* Allocates one Too Dark to See cutscene-effect actor, assigns its variant and lifecycle callback, and copies
 * the high halfwords of the supplied fixed-point XYZ position into the actor. */
u8 *f_SpawnTooDarkToSeeCutsceneEffect(u8 *a, s32 b) {
    Actor *p = f_AllocateActor(0, 0, 2, 71);

    if (p != NULL) {
        p->callback = f_UpdateTooDarkToSeeCutsceneEffectActor;
        p->subtype = b;
        p->poolFlags = (p->poolFlags | 0x80);
        p->x = U16_AT(a, 0x2);
        p->y = U16_AT(a, 0x6);
        p->z = U16_AT(a, 0xA);
    }
    return p;
}

/* Updates the Holy Pedestal's fixed activation field. It eases radius and intensity in or out with the shared
 * activation flag, renders effect 0x907 every 16 frames, and after 31 overlapping frames advances the matched
 * active type-1/class-0 actor to lifecycle 2, phase 3. It is spawned directly by the pedestal lifecycle. */
void f_UpdateHolyPedestalActivationEffectActor(Actor *actor)
{
    u8 *o;

    switch (actor->state) {
    case 0:
        actor->renderKind = 0x20;
        VOIDP_AT(actor, 0x18) = f_DrawPedestalSparkles;
        S16_AT(actor, 0x86) = 0x1A4;
        S16_AT(actor, 0x84) = 0;
        S16_AT(actor, 0x40) = 0;
        if (g_Area0SpawnedIndexedPickupMask != 0) {
            actor->unk60 = 0x100;
            actor->state = 1;
            actor->radius = 0x32;
            actor->flags = 1;
        } else {
            actor->state = 2;
            actor->radius = 0;
            actor->unk60 = 0;
            actor->flags = 2;
        }
        actor->width = AS_U16(actor->radius) * 2;
        break;
    case 1:
        if (g_Area0SpawnedIndexedPickupMask == 0) {
            actor->state = 2;
            actor->flags = 2;
        }
        if (actor->unk60 < 0x100) {
            actor->unk60 += ((0x100 - actor->unk60) >> 2) + 1;
        }
        if (actor->radius < 0x32) {
            actor->radius += ((0x32 - actor->radius) >> 2) + 1;
        }
        if (f_TestAndQueueActorForRender(actor) != 0 && !(*(u16 *)g_FrameCounter & 0xF)) {
            f_SpawnTransientEffectAtFixedPosition(0x907, POS(actor), -0x14);
        }
        if (actor->active != 0 && actor->radius >= 0xB && (o = f_FindOverlappingActiveType1Class0Actor(actor)) != 0) {
            S16_AT(actor, 0x40)++;
            if (S16_AT(actor, 0x40) >= 0x1F) {
                o[0] = 2;
                o[4] = 2;
                o[5] = 3;
                o[6] = 0;
            }
        } else {
            S16_AT(actor, 0x40) = 0;
        }
        break;
    case 2:
        S16_AT(actor, 0x40) = 0;
        if (g_Area0SpawnedIndexedPickupMask != 0) {
            actor->state = 1;
        }
        if (actor->unk60 != 0) {
            actor->unk60 -= (actor->unk60 >> 2) + 1;
        }
        if (actor->radius != 0) {
            actor->radius -= (actor->radius >> 2) + 1;
        }
        f_TestAndQueueActorForRender(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    u8 x0;
    u8 x1;
    u8 x2;
    u8 x3;
    s32 x4;
    void *x8;
    void *xC;
    u8 *x10;
    u8 *x14;
    s16 x18;
    s16 x1A;
    s32 x1C;
    s32 x20;
    s32 x24;
    s32 x28;
    s32 x2C;
    s32 x30;
    s32 x34;
    s32 x38;
    u8 x3C;
    u8 x3D;
    u8 x3E;
    u8 x3F;
    u8 x40;
    u8 x41;
    u8 x42;
    u8 x43;
    u8 x44;
    u8 x45;
    u8 x46;
    u8 x47;
    u8 x48[2];
    u8 x4A[2];
    u8 x4C[2];
    u8 x4E[2];
    u8 x50;
    u8 x51;
    u8 sel;
    u8 x53;
    s16 x54;
    s16 x56;
    s16 x58;
    u8 x5A;
    u8 x5B;
} CrdMenu;
extern CrdMenu D_800BF498;
static inline u8 crd_card_event_wait(void)
{
    if (TestEvent(D_800BF498.x1C) == 1) {
        return 1;
    }
    if (TestEvent(D_800BF498.x20) == 1) {
        return 2;
    }
    if (TestEvent(D_800BF498.x24) == 1) {
        return 3;
    }
    if (TestEvent(D_800BF498.x28) == 1) {
        return 4;
    }
    if (++D_800BF498.x43 >= 0xFF) {
        return 2;
    }
    return 0;
}
typedef struct { s16 x; s16 y; u16 w; s16 h; } CrdRect;
typedef struct { u8 b[0x5F4]; } CrdSaveBlk;
/* Asks the card in the current port for its state, one step a frame. */
u8 f_PollMemoryCardPort(CrdMenu *a)
{
    s32 port = a->x3D << 4;
    s32 one = 1;
    u8 r;
    switch (a->x40) {
    case 0:
        _card_info(port);
        a->x40 = one;
        a->x43 = 0;
        a->x41 = 0xFF;
        break;
    case 1:
        r = crd_card_event_wait();
        if (r == 0) {
            break;
        }
        switch (r) {
        case 4:
            if (((u8 *)a + a->x3D)[0x4A] == 0) {
                a->x42 = 0;
                break;
            }
            TestEvent(D_800BF498.x2C);
            TestEvent(D_800BF498.x30);
            TestEvent(D_800BF498.x34);
            TestEvent(D_800BF498.x38);
            _card_clear(port);
            while (1) {
                if (TestEvent(D_800BF498.x2C) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x30) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x34) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x38) == 1) {
                    break;
                }
            }
            a->x42 = 1;
            ((u8 *)a + a->x3D)[0x48] = 0;
            ((u8 *)a + a->x3D)[0x4E] = 0xFF;
            break;
        case 1:
            a->x42 = 0;
            break;
        case 2 ... 3:
            a->x42 = 0xFE;
            ((u8 *)a + a->x3D)[0x48] = 0;
            ((u8 *)a + a->x3D)[0x4E] = 0xFF;
            break;
        }
        a->x41 = a->x42;
        ((u8 *)a + a->x3D)[0x4A] = a->x41;
        a->x40 = 0;
        a->x3D = 1 - a->x3D;
        break;
    case 2:
        break;
    }
    return a->x41;
}

extern u8 D_800BED90[];
void f_StartMaxDataFileLoad(CrdMenu *a)
{
    s32 ok;
    s32 i;
    u8 *dst;
    char *n;
    u8 *e;

    ok = 0;
    if (a->x51++ < 0xB) {
        return;
    }
    if (a->x46 != 0xFF) {
        dst = a->x14;
        e = D_800BED90 + a->x46 * 0x384;
        n = (char *)e + 3;
        for (i = 0; i < 7; i++) {
            a->x4 = open(n, 0x8001);
            if (a->x4 != -1) {
                if (lseek(a->x4, 0x200, 0) != -1) {
                    TestEvent(D_800BF498.x1C);
                    TestEvent(D_800BF498.x20);
                    TestEvent(D_800BF498.x24);
                    TestEvent(D_800BF498.x28);
                    read(a->x4, dst, 0xA00);
                    ok = 1;
                    goto done;
                }
                close(a->x4);
            }
        }
        ok = 0;
    }
done:
    if (ok == 0) {
        f_ResetMemoryCardStatusSlots(a, a->x46);
        a->x3E = 2;
        a->x3F = 0x64;
        a->x40 = 0;
        return;
    }
    a->x3F = 0x67;
}

static inline u8 crd_card_event(void)
{
    if (TestEvent(D_800BF498.x1C) == 1) {
        return 1;
    }
    if (TestEvent(D_800BF498.x20) == 1) {
        return 2;
    }
    if (TestEvent(D_800BF498.x24) == 1) {
        return 3;
    }
    if (TestEvent(D_800BF498.x28) == 1) {
        return 4;
    }
    return 0;
}
static inline u8 crd_sum_ok(u8 *p)
{
    s32 i;
    u8 sum = 0;
    for (i = 0; i < 0x9FF; i++) {
        sum ^= *p++;
    }
    if (*p == sum) {
        return 1;
    }
    return 0;
}
void f_FinishMaxDataFileLoad(CrdMenu *a)
{
    u8 *p, *b;
    u8 *e;
    s32 i;
    u8 sum;
    u8 port;
    a->x3E = crd_card_event();
    if (a->x3E == 0) {
        return;
    }
    close(a->x4);
    if (a->x3E == 1 && a->x46 != 0xFF) {
        if (crd_sum_ok(a->x14)) {
            f_MergeMaxDataFlags(a->x14);
            e = D_800BED90 + a->x46 * 0x384;
            f_CountMaxDataFlags(a->x14, e + 0x32, e + 0x30);
            a->x3F = 0x64;
            a->x40 = 0;
            return;
        }
    }
    port = 0xFF;
    if (a->x46 != 0xFF) {
        port = a->x46 << 4;
    }
    if (a->x3E == 4 && port != 0xFF) {
        TestEvent(D_800BF498.x2C);
        TestEvent(D_800BF498.x30);
        TestEvent(D_800BF498.x34);
        TestEvent(D_800BF498.x38);
        _card_clear(port);
        while (1) {
            if (TestEvent(D_800BF498.x2C) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x30) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x34) == 1) {
                break;
            }
            if (TestEvent(D_800BF498.x38) == 1) {
                break;
            }
        }
    } else {
        a->x5A = 0x32;
    }
    if (++a->x5A < 0x33) {
        a->x3E = 0;
        a->x51 = 0;
        a->x3F = 0x66;
        return;
    }
    a->x3E = 2;
    a->x3F = 0x64;
    a->x40 = 0;
}

typedef struct {
    u8 idx;
    u8 used;
    u8 x2;
    char path[0x21];
    s16 x24;
    u8 pad26[0xE];
    u32 x34;
    u32 x38;
} CrdEnt;
typedef struct {
    char name[20];
    s32 attr;
    s32 size;
    void *next;
    s32 head;
    char system[4];
} CrdDir;
#define CRD_ENT ((CrdEnt (*)[15])D_800BED90)
extern char D_8010A480[];
extern char D_8010A48C[];
extern char D_8010A4A0[];
/* Looks for the first game's saves on a memory card and keeps the best of them. */
void f_ReadMaxDataFileList(CrdMenu *a)
{
    char path[0x20];
    u8 hdr[0x80];
    CrdEnt ent[15];
    CrdDir dir;
    s32 port = a->x46 << 4;
    s32 i;
    s32 fd;
    s32 ok;
    s32 n;
    u8 *e;
    CrdEnt *dst;
    u8 *tbl;
    char *pp;
    char *nm;
    u8 *h;
    s32 idx;

    /* read the directory */
    switch (a->x1) {
    case 0:
        /* forget the last search */
        for (i = 0; i < 15; i++) {
            tbl = (u8 *)&CRD_ENT[a->x46][i];
            memset(tbl, 0, 0x3C);
            tbl = (u8 *)ent;
            e = tbl + i * 0x3C;
            memset(e, 0, 0x3C);
            ((CrdEnt *)e)->idx = i;
            ((CrdEnt *)e)->used = 0;
        }
        sprintf(path, D_8010A480, (u8)port);
        n = 0x12;
        /* every file whose name begins as Tomba!'s does */
        if (firstfile(path, &dir) != 0) {
            nm = (char *)&dir;
            do {
                if (strncmp(D_8010A48C, nm, 0x12) == 0) {
                    sprintf(path, D_8010A4A0, (u8)port, nm);
                    pp = path;
                    /* read its header; seven tries */
                    for (i = 0; i < 7; i++) {
                        fd = open(pp, 1);
                        if (fd != -1) {
                            if (lseek(fd, 0x200, 0) != -1) {
                                if (read(fd, hdr, 0x80) != -1) {
                                    close(fd);
                                    ok = 1;
                                    goto done;
                                }
                            }
                            close(fd);
                        }
                    }
                    ok = 0;
                done:
                    /* it can not be read: give up with this card */
                    if (ok == 0) {
                        f_ResetMemoryCardStatusSlots(a, a->x46);
                        a->x3E = 2;
                        a->x3F = 0x64;
                        a->x40 = 0;
                        a->x1 = 0;
                        return;
                    }
                    h = hdr;
                    /* the number at the end of the name says which one it is */
                    if (nm[n] == '0') {
                        e = tbl + atoi(&nm[n + 1]) * 0x3C;
                    } else {
                        e = tbl + atoi(&nm[n]) * 0x3C;
                    }
                    ((CrdEnt *)e)->used = 1;
                    ((CrdEnt *)e)->x2 = 1;
                    /* what the header says about it */
                    strcpy(e + 3, path);
                    ((CrdEnt *)e)->x24 = h[0x13];
                    ((CrdEnt *)e)->x34 = *(u32 *)(h + 8);
                    ((CrdEnt *)e)->x38 = *(u32 *)(h + 0xC);
                }
            } while (nextfile(&dir) != 0);
        }
        e = (u8 *)CRD_ENT[a->x46];
        ((u8 *)a + a->x46)[0x4E] = 0;
        /* the best one: the highest x38, then x34, then x24 */
        for (i = 0; i < 15; i++) {
            if (ent[i].used == 1) {
                if (((u8 *)a + a->x46)[0x4E] == 0) {
                    *(CrdEnt *)e = ent[i];
                    ((u8 *)a + a->x46)[0x4E] = 1;
                } else if (((CrdEnt *)e)->x38 < ent[i].x38) {
                    *(CrdEnt *)e = ent[i];
                } else if (((CrdEnt *)e)->x38 == ent[i].x38) {
                    if (((CrdEnt *)e)->x34 < ent[i].x34) {
                        *(CrdEnt *)e = ent[i];
                    } else if (((CrdEnt *)e)->x34 == ent[i].x34) {
                        if (((CrdEnt *)e)->x24 < ent[i].x24) {
                            *(CrdEnt *)e = ent[i];
                        }
                    }
                }
            }
        }
        a->x1++;
        break;
    case 1: /* is the card still there? */
        _card_info((u8)port);
        a->x43 = 0;
        a->x1++;
        break;
    case 2: /* wait for the answer */
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        if (a->x3E != 1) {
            f_ResetMemoryCardStatusSlots(a, a->x46);
            a->x3E = 2;
        }
        a->x3F = 0x64;
        a->x40 = 0;
        a->x1 = 0;
        break;
    }
}

extern s32 D_800A2928;
void f_ReturnMaxDataMenuToStart(u8 *p, u8 a1);
#define CRD_MSG_EB(id, msg)                  \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            strcpy(s->xC, msg);       \
            s->x18 = w;                      \
        }                                    \
        if (s->x1A != m) {                   \
            *s->x10 = 0;                     \
            s->x1A = m;                      \
        }                                    \
    }
/* Finds out whether there is a card in the port, and gets it ready to be read. */
void f_CheckMaxDataCard(CrdMenu *a)
{
    s32 port = a->x46 << 4;

    switch (a->x1) {
    case 0: /* ask */
        _card_info((u8)port);
        a->x43 = 0;
        ((u8 *)a + a->x46)[0x4C] = 0;
        a->x1++;
        break;
    case 1: /* the answer */
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        switch (a->x3E) {
        case 1: /* 1 = there is one; nothing else to do when it was already known */
            if (((u8 *)a + a->x46)[0x4E] != 0xFF) {
                a->x3F = 0x64;
                a->x40 = 0;
                break;
            }
        case 4: /* 4 = another card: clear the old state and wait until that is done */
            TestEvent(D_800BF498.x2C);
            TestEvent(D_800BF498.x30);
            TestEvent(D_800BF498.x34);
            TestEvent(D_800BF498.x38);
            _card_clear((u8)port);
            while (1) {
                if (TestEvent(D_800BF498.x2C) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x30) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x34) == 1) {
                    break;
                }
                if (TestEvent(D_800BF498.x38) == 1) {
                    break;
                }
            }
            if (a->x3E != 1) {
                ((u8 *)a + a->x46)[0x48] = 0;
            }
            ((u8 *)a + a->x46)[0x4E] = 0xFF;
            a->x3E = 0;
            a->x1++;
            break;
        case 2: /* 2 = the card does not answer */
            a->x3F = 0x64;
            a->x40 = 0;
            CRD_MSG_EB(0x35, D_800A2928);
            f_ReturnMaxDataMenuToStart((u8 *)a, 0x1E);
            break;
        default:
            f_ResetMemoryCardStatusSlots(a, a->x46);
            a->x3E = 2;
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        }
        break;
    case 2: /* read its directory */
        TestEvent(D_800BF498.x1C);
        TestEvent(D_800BF498.x20);
        TestEvent(D_800BF498.x24);
        TestEvent(D_800BF498.x28);
        _card_load((u8)port);
        a->x43 = 0;
        a->x1++;
        break;
    case 3: /* the answer */
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        switch (a->x3E) {
        case 4: /* it has been changed again: from the start, once */
            if (((u8 *)a + a->x46)[0x4C] == 0) {
                a->x3E = 0;
                _card_info((u8)port);
                a->x43 = 0;
                ((u8 *)a + a->x46)[0x4C]++;
                a->x1 = 1;
                break;
            }
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        case 2: /* it does not answer */
            CRD_MSG_EB(0x35, D_800A2928);
            f_ReturnMaxDataMenuToStart((u8 *)a, 0x1E);
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        case 3: /* it has no format */
            ((u8 *)a + a->x46)[0x4A] = 0xFC;
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        default:
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        }
        break;
    }
}

extern s32 D_800A299C;
extern s32 D_800A2998;
#define MSG_8013F03C(id, msg)                \
    {                                        \
        CrdMenu *s;                     \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            strcpy(s->xC, msg);       \
            s->x18 = w;                      \
        }                                    \
        if (s->x1A != m) {                   \
            *s->x10 = 0;                     \
            s->x1A = m;                      \
        }                                    \
    }
void f_AskToCheckMaxData(u8 *a)
{
    if ((s8)(a + a[0x46])[0x4E] > 0) {
        MSG_8013F03C(0x52, D_800A299C);
        a[0x53] = 0;
        a[0] = 0x69;
    } else {
        MSG_8013F03C(0x51, D_800A2998);
        a[3] = 0x65;
        a[0] = 0x6C;
    }
}

typedef struct { u8 a; u8 b; s16 c; s32 pad; } QHud;
typedef struct { s16 x, y, w, h; } RHud;
typedef struct { u16 v[4]; } S4_32bc;
typedef struct { u8 b[16]; } P16;
typedef struct { u8 b[12]; } P12;
extern u8 D_8010A4AC[];
extern u8 D_8010A4B4[];
extern u16 D_8010A4BC[];
extern void *D_800A2854_voidPtrArray[];
extern void *D_800A3A4C[];
extern void *D_80017334[];
extern void *g_FileTable_voidPtrArray[];
void f_DrawMaxDataMenuFrame(u8 *a)
{
    QHud q;
    RHud r;
    u8 *p;
    u32 *p2;
    s32 i, j;

    f_DrawTallMenuText(0x14, 0x12, 0, D_8010A4AC, 5);
    f_DrawUiFrame(D_8010A4B4, 0x40, 0, 5);
    f_DrawPauseMenuButtonIcon(0x4000, 0x14, 0x3C, 5);
    f_DrawPauseMenuButtonIcon(0x8000, 0x60, 0x3C, 5);
    f_DrawPauseMenuButtonIcon(0x2000, 0xAC, 0x3C, 5);
    f_DrawPauseMenuButtonIcon(0x1000, 0xF8, 0x3C, 5);
    f_DrawSmallMenuText(0x1C, 0x38, 0x12, D_800A2854_voidPtrArray[42], 5);
    f_DrawSmallMenuText(0x68, 0x38, 0x12, D_800A3A4C[6], 5);
    if (a[0] == 0x6B) {
        f_DrawSmallMenuText(0xB4, 0x38, 0x12, D_800A3A4C[6], 5);
    } else {
        f_DrawSmallMenuText(0xB4, 0x38, 0x12, D_800A2854_voidPtrArray[41], 5);
    }
    if (a[0] == 0x65) {
        f_DrawSmallMenuText(0x100, 0x38, 0x12, D_800A2854_voidPtrArray[43], 5);
    } else {
        f_DrawSmallMenuText(0x100, 0x38, 0x12, D_800A3A4C[6], 5);
    }
    p = (u8 *)(*(P16 **)&g_UiPrimitiveCursor_u8Ptr)++;
    p[3] = 3;
    *(u32 *)(p + 4) = 0x10101;
    p[7] = 0x62;
    *(u16 *)(p + 8) = D_8010A4BC[0];
    *(u16 *)(p + 0xA) = D_8010A4BC[1];
    *(u16 *)(p + 0xC) = D_8010A4BC[2];
    *(u16 *)(p + 0xE) = D_8010A4BC[3];
    do {
        u32 *ot = g_RenderOrderingTables;
        *(u32 *)p = ot[5] | 0x03000000;
        ot[5] = (u32)p;
    } while (0);
    p2 = (u32 *)(*(P12 **)&g_UiPrimitiveCursor_u8Ptr)++;
    SetDrawMode(p2, 0, 0, 0, 0);
    do {
        u32 *ot = g_RenderOrderingTables;
        *p2 = ot[5] | 0x02000000;
        ot[5] = (u32)p2;
    } while (0);
    for (j = 0; j < 5; j++) {
        for (i = 0; i < 7; i++) {
            r.x = i * 0x30 + 0x18;
            q.a = 0;
            q.b = 6;
            q.c = 0;
            r.h = 0;
            r.w = 0;
            r.y = j * 0x30 + 0x18;
            f_DrawPackedUiSpriteFrame(&r, D_80017334[0xF0], g_FileTable_voidPtrArray[0], &q);
        }
    }
}

extern u8 D_8010A4C4[];
/* crd_measure (crd), inlined */
static inline void crd_measure(u8 *s, s32 *w, s32 *n)
{
    s32 c = 0;
    *n = 1;
    *w = 0;
    while (*s != 0) {
        if (*s == '\n') {
            if (*w < c) {
                *w = c;
            }
            c = 0;
            (*n)++;
        } else {
            c++;
        }
        s++;
    }
    if (*w < c) {
        *w = c;
    }
}
void f_DrawMaxDataMessage(CrdMenu *a)
{
    CrdRect r;
    s32 w, n;
    u8 *s;

    if (*a->x10 != 0) {
        f_DrawTallMenuText(0x64, 8, 0, a->x10, 4);
        f_DrawUiFrame(D_8010A4C4, 0x40, 0, 4);
    }
    s = a->xC;
    if (*s != 0) {
        crd_measure(s, &w, &n);
        r.x = 0xA0 - w * 4;
        r.y = 0x52;
        r.w = w * 8;
        r.h = n * 16;
        f_DrawTallMenuText(r.x, 0x52, 0, D_800BF498.xC, 4);
        f_DrawUiFrame(&r, 0x40, 0, 4);
    }
}

void f_DrawMaxDataSlotChoice(u8 *a)
{
    s16 ids[2] = { 0x2E, 0x2F };
    CrdRect r;
    s32 i, col, mode;
    u8 *str;
    if (*(u8 *)D_800BF498.xC != 0) {
        return;
    }
    r.h = 0x10;
    for (i = 0; i < 2; i++) {
        if ((a + i)[0x4A] >= 3) {
            continue;
        }
        str = D_800A2854[ids[i]];
        r.x = 0x50 - strlen(str) * 4;
        if (i != 0) {
            r.x += 0xA0;
        }
        r.y = 0x64;
        r.w = 0;
        if (a[0x44] == i + 1) {
            col = 0;
            mode = 0x40;
        } else {
            col = 6;
            mode = 0x60;
        }
        f_DrawTallMenuText((s16)(r.x + r.w), r.y, col, str, 3);
        r.w *= 2;
        r.w += strlen(str) << 3;
        f_DrawUiFrame(&r, mode, 0, 3);
    }
}

extern u8 *D_800A2904;
extern u8 *D_800A2908;
/* One menu label (crd's crd_draw_label) */
static inline void crd_draw_label(u8 *str, CrdRect *r, s32 sel)
{
    s32 col, mode;
    if (sel) {
        col = 0;
        mode = 0x40;
    } else {
        col = 6;
        mode = 0x60;
    }
    f_DrawTallMenuText((s16)(r->x + r->w), r->y, col, str, 3);
    r->w *= 2;
    r->w += strlen(str) << 3;
    f_DrawUiFrame(r, mode, 0, 3);
}
void f_DrawMaxDataMenu(u8 *a)
{
    CrdRect r;

    f_DrawMaxDataMenuFrame(a);
    f_DrawMaxDataMessage(a);
    switch (a[0]) {
    case 0x65:
        f_DrawMaxDataSlotChoice(a);
        break;
    case 0x69:
        r.x = 0x78;
        r.y = 0x80;
        r.w = 0;
        r.h = 0x10;
        crd_draw_label(D_800A2904, &r, a[0x53] == 0);
        r.x = 0xB0;
        r.y = 0x80;
        r.w = 4;
        r.h = 0x10;
        crd_draw_label(D_800A2908, &r, a[0x53] == 1);
        break;
    }
}

void f_WaitForMaxDataCardCheck(u8 *a) {
    switch (a[1]) {
    case 0:
        a[0x50] = 0;
        a[1]++;
        break;
    case 1:
        a[0x50]++;
        if (a[0x50] >= 5) {
            a[1]++;
        }
        break;
    case 2:
        if (a[0x4A] != 0xFC && a[0x4A] != 1 && a[0x4B] != 0xFC && a[0x4B] != 1) {
            a[1] = 0;
            a[0] = 0x65;
        }
        break;
    }
    if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
        f_ResetMemoryCardStatusSlots(a, 0);
        f_ResetMemoryCardStatusSlots(a, 1);
        S16_AT(g_CurrentCooperativeWorker, 0x50) = 2;
    }
    if (g_ButtonsPressedThisFrame & PAD_TRIANGLE) {
        f_ResetMemoryCardStatusSlots(a, 0);
        f_ResetMemoryCardStatusSlots(a, 1);
        S16_AT(g_CurrentCooperativeWorker, 0x50) = 3;
    }
}

#define CRD_MSG(id, msg)                     \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            strcpy(s->xC, msg);       \
            s->x18 = w;                      \
        }                                    \
        if (s->x1A != m) {                   \
            *s->x10 = 0;                     \
            s->x1A = m;                      \
        }                                    \
    }
#define CRD_MSG2(id, msg)                    \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        m = -1;                              \
        s = &D_800BF498;                     \
        w = id;                              \
        if (s->x18 != m) {                   \
            *(u8 *)s->xC = 0;                \
            s->x18 = m;                      \
        }                                    \
        if (s->x1A != w) {                   \
            strcpy(s->x10, msg);      \
            s->x1A = w;                      \
        }                                    \
    }
extern s32 D_800A2914;
extern s32 D_800A2918;
extern s32 D_800A292C;
void f_ChooseMaxDataSlot(u8 *a)
{
    u8 mask;
    u16 p;
    mask = a[0x4A] < 3;
    if (a[0x4B] < 3) {
        mask |= 2;
    }
    if (mask != 0) {
        if (a[0x44] == 0) {
            a[0x44] = 1;
        }
        if ((g_ButtonsPressedThisFrame & PAD_LEFT) && (mask & 1) && a[0x44] != 1) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x44] = 1;
        }
        if ((g_ButtonsPressedThisFrame & PAD_RIGHT) && (mask & 2) && a[0x44] != 2) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x44] = 2;
        }
        if (!(a[0x44] & mask)) {
            a[0x44] = mask;
        }
        CRD_MSG2(0x36, D_800A292C);
    } else {
        a[0x44] = 0;
        CRD_MSG(0x31, D_800A2918);
    }
    if (g_ButtonsPressedThisFrame & PAD_CIRCLE) {
        f_ResetMemoryCardStatusSlots(a, 0);
        f_ResetMemoryCardStatusSlots(a, 1);
        *(u16 *)(g_CurrentCooperativeWorker + 0x50) = 2;
    }
    p = g_ButtonsPressedThisFrame;
    if (p & 0x1000) {
        f_ResetMemoryCardStatusSlots(a, 0);
        f_ResetMemoryCardStatusSlots(a, 1);
        *(u16 *)(g_CurrentCooperativeWorker + 0x50) = 3;
        return;
    }
    if ((p & 0x4000) && a[0x44] != 0) {
        f_PlaySoundEffect(0x11, 0, 0);
        a[0x45] = a[0x44];
        a[0x46] = a[0x44] - 1;
        CRD_MSG(0x30, D_800A2914);
        a[0] = 0x66;
        a[1] = 0;
        a[0x3F] = 0x6A;
    }
}

extern s32 D_800A291C;
#define MSG_8013FCD4(id, msg)                \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            strcpy(s->xC, msg);       \
            s->x18 = w;                      \
        }                                    \
        if (s->x1A != m) {                   \
            *s->x10 = 0;                     \
            s->x1A = m;                      \
        }                                    \
    }
void f_CheckMaxDataCardContents(u8 *a)
{
    if (a[0x3E] == 0) {
        return;
    }
    switch (a[0x3E]) {
    case 1:
        if ((a + a[0x46])[0x4E] == 0xFF) {
            MSG_8013FCD4(0x30, D_800A2914);
            a[0] = 0x67;
            a[1] = 0;
            a[0x3F] = 0x68;
        } else {
            do {
                f_AskToCheckMaxData(a);
            } while (0);
        }
        break;
    case 4:
        MSG_8013FCD4(0x32, D_800A291C);
        a[3] = 0x65;
        a[0] = 0x6C;
        break;
    case 2:
        MSG_8013FCD4(0x35, D_800A2928);
        a[0x50] = 0x1E;
        goto common;
    default:
        a[0x50] = 0x1E;
    common:
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[3] = 0x64;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0] = 0x6D;
        break;
    }
}

extern s32 D_800A29A0;
void f_ConfirmMaxDataCheck(u8 *a)
{
    s32 p;
    s32 r;

    if ((a + a[0x46])[0x4A] != 0) {
        CRD_MSG(0x30, D_800A2914);
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[3] = 0x64;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0] = 0x6D;
        return;
    }
    if (g_ButtonsPressedThisFrame & PAD_LEFT) {
        if (a[0x53] != 0) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x53] = 0;
        }
    }
    if (g_ButtonsPressedThisFrame & PAD_RIGHT) {
        if (a[0x53] == 0) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x53] = 1;
        }
    }
    p = g_ButtonsPressedThisFrame;
    r = -1;
    if (p & 0x4000) {
        r = a[0x53];
    } else if (p & 0x2000) {
        r = 1;
    }
    switch (r) {
    case 0:
        f_PlaySoundEffect(0x11, 0, 0);
        CRD_MSG(0x53, D_800A29A0);
        a[0] = 0x6A;
        a[0x3F] = 0x65;
        break;
    case 1:
        f_PlaySoundEffect(0x14, 0, 0);
        CRD_MSG(0x30, D_800A2914);
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        a[0x46] = 0xFF;
        a[3] = 0x64;
        a[0x50] = 0;
        a[0x47] = 0;
        a[0] = 0x6D;
        a[0x44] = a[0x45];
        break;
    }
}

extern u8 *D_800A29A8;
extern u8 *D_800A29A4;
void f_WaitForMaxDataCheck(u8 *a)
{
    s32 k;
    u8 j;
    k = a[0x3E];
    j = k;
    if (k == 0) {
    } else if (j == 1) {
        f_PlaySoundEffect(0x90, 0, 0);
        CRD_MSG(0x55, D_800A29A8);
        a[0x50] = 0x14;
        a[1] = 0;
        a[0] = 0x6B;
    } else {
        CRD_MSG(0x54, D_800A29A4);
        a[0x50] = 0x1E;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[3] = 0x64;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0] = 0x6D;
    }
}

extern char *D_800A29AC;
extern char *D_800A29B0;
/* strcpy(p++, " ") in the original: the string is D_8010A4CC in the rodata */
typedef struct { char c[2]; } CrdStr2;
extern CrdStr2 D_8010A4CC;
static inline char *CrdNum(char *out, s32 v, s32 width)
{
    char buf[32];
    char *p = buf;
    s32 d;

    do {
        d = v % 10;
        if (d < 0) {
            d = -d;
        }
        *p++ = d + '0';
        v /= 10;
    } while (v != 0);
    while (p - buf < width) {
        *(CrdStr2 *)p++ = D_8010A4CC;
    }
    for (p--; p >= buf; p--) {
        *out++ = *p;
    }
    return out;
}
void f_ShowMaxDataResult(u8 *a)
{
    u8 *e;
    char *o;

    e = D_800BED90 + a[0x46] * 0x384;
    strcpy((char *)S32_AT(a, 0xC), D_800A29AC);
    S16_AT(a, 0x18) = 0x56;
    ((char *)S32_AT(a, 0xC))[2] = 0x20;
    o = CrdNum((char *)S32_AT(a, 0xC) + 3, S32_AT(e, 0x38), 0);
    *o++ = 0xA;
    strcpy(o, D_800A29B0);
    CrdNum(o + 0x11, U16_AT(e, 0x30), 3);
    CrdNum(o + 0x15, U16_AT(e, 0x32), 3);
    S16_AT(a, 0x1A) = -1;
    *(char *)S32_AT(a, 0x10) = 0;
}

void f_CheckMaxDataCardStillPresent(u8 *a)
{
    CrdMenu *s;
    s32 w, m, ff;
    ff = 0xFF;
    if (a[0x46] != ff && (a + a[0x46])[0x4A] != 0) {
        w = 0x30;
        s = &D_800BF498;
        m = -1;
        if (s->x18 != w) {
            strcpy(s->xC, D_800A2914);
            s->x18 = w;
        }
        if (s->x1A != m) {
            *s->x10 = 0;
            s->x1A = m;
        }
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = ff;
        a[3] = 0x64;
        a[0x46] = ff;
        a[0x47] = 0;
        a[0] = 0x6D;
    } else if (g_ButtonsPressedThisFrame & (PAD_CIRCLE | PAD_CROSS)) {
        f_PlaySoundEffect(0x11, 0, 0);
        a[1] = 0;
        a[0] = a[3];
    }
}

void f_WaitForMaxDataCardRecheck(u8 *a)
{
    CrdMenu *s;
    s32 w, m;
    s32 k;
    u8 j;
    k = a[0x3E];
    j = k;
    if (k == 0) {
    } else if (j == 1) {
        w = 0x30;
        s = &D_800BF498;
        m = -1;
        if (s->x18 != w) {
            strcpy(s->xC, D_800A2914);
            s->x18 = w;
        }
        if (s->x1A != m) {
            *s->x10 = 0;
            s->x1A = m;
        }
        a[0] = 0x66;
        a[1] = 0;
        a[0x3F] = 0x6A;
    } else {
        a[0x50] = 0;
        a[0x44] = 0;
        a[0x4B] = 0xFC;
        a[0x4A] = 0xFC;
        (a + a[0x46])[0x48] = 0;
        (a + a[0x46])[0x4E] = 0xFF;
        a[3] = 0x64;
        a[0x46] = 0xFF;
        a[0x47] = 0;
        a[0] = 0x6D;
    }
}

extern u8 D_800D3267[];
extern u8 D_800E7D9E[];
#define MSG_80140834(id, msg)                \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            strcpy(s->xC, msg);       \
            s->x18 = w;                      \
        }                                    \
        if (s->x1A != m) {                   \
            *s->x10 = 0;                     \
            s->x1A = m;                      \
        }                                    \
    }
void f_InitializeMaxDataMenu(void)
{
    CrdMenu *m = &D_800BF498;
    u8 *p;

    m->x47 = 0;
    m->x45 = 0;
    m->x44 = 0;
    m->x46 = 0xFF;
    m->x3C = 2;
    m->x3D = 0;
    m->x3F = 0x64;
    m->x40 = 0;
    m->x41 = 0xFF;
    m->x3 = 0;
    m->x2 = 0;
    m->x1 = 0;
    D_800BF498.x0 = 0x64;
    m->x14 = D_800D3267;
    p = D_800E7D9E;
    m->x10 = p - 0xC9;
    m->x8 = 0;
    m->xC = p;
    D_800E7D9E[0] = 0;
    p[-0xC9] = 0;
    m->x18 = -2;
    m->x1A = -2;
    m->x53 = 0;
    m->x5B = 0xFF;
    f_ResetMemoryCardStatusSlots(m, 0);
    f_ResetMemoryCardStatusSlots(m, 1);
    *(s16 *)(g_CurrentCooperativeWorker + 0x50) = 1;
    MSG_80140834(0x30, D_800A2914);
}

/* One frame of the screen that looks for the first game's save. */
void f_UpdateMaxDataMenu(void)
{
    u8 *a = (u8 *)&D_800BF498;
    s32 r;

    a[0x3E] = 0;
    /* a[0x3F]: what is being done with the card */
    if (a[0x41] != 0xFF) {
        switch (a[0x3F]) {
        case 0x65:
            a[0x5A] = 0;
        case 0x68:
        case 0x6A:
            a[0x51] = 0;
            a[0x40] = 2;
            a[0x3F]++;
            break;
        case 0x66:
            f_StartMaxDataFileLoad(a);
            break;
        case 0x67:
            f_FinishMaxDataFileLoad(a);
            break;
        case 0x69:
            f_ReadMaxDataFileList(a);
            break;
        case 0x6B:
            f_CheckMaxDataCard(a);
            break;
        }
    }
    f_PollMemoryCardPort(a);
    /* a[0]: what the screen shows */
    switch (a[0]) {
    case 0x64:
        f_WaitForMaxDataCardCheck(a);
        break;
    case 0x65:
        f_ChooseMaxDataSlot(a);
        break;
    case 0x66:
        f_CheckMaxDataCardContents(a);
        break;
    case 0x67: /* the search is over */
        if (a[0x3E] == 0) {
            break;
        }
        /* 1 = something found; the rest = start again with the other card */
        switch (a[0x3E]) {
        case 1:
            f_AskToCheckMaxData(a);
            break;
        default:
            a[0x50] = 0x1E;
            a[0x44] = 0;
            a[0x4B] = 0xFC;
            a[0x4A] = 0xFC;
            (a + a[0x46])[0x48] = 0;
            (a + a[0x46])[0x4E] = 0xFF;
            a[3] = 0x64;
            a[0x46] = 0xFF;
            a[0x47] = 0;
            a[0] = 0x6D;
            break;
        }
        break;
    case 0x68:
        break;
    case 0x69:
        f_ConfirmMaxDataCheck(a);
        break;
    case 0x6A:
        f_WaitForMaxDataCheck(a);
        break;
    case 0x6B: /* the end: wait, then cross goes back */
        switch (a[1]) {
        case 0:
            if (a[0x50] != 0) {
                a[0x50]--;
            } else {
                f_ShowMaxDataResult(a);
                a[1]++;
            }
            break;
        case 1:
            if (g_ButtonsPressedThisFrame & PAD_CROSS) {
                f_ResetMemoryCardStatusSlots(a, 0);
                f_ResetMemoryCardStatusSlots(a, 1);
                S16_AT(g_CurrentCooperativeWorker_u8Ptr, 0x50) = 3;
            }
            break;
        }
        break;
    case 0x6C:
        f_CheckMaxDataCardStillPresent(a);
        break;
    case 0x6D: /* a short wait before the next page (a[3]) */
        if (a[0x50] != 0) {
            a[0x50]--;
        } else if (a[0x41] != 0xFF) {
            a[1] = 0;
            a[0] = a[3];
        }
        break;
    case 0x6E:
        f_WaitForMaxDataCardRecheck(a);
        break;
    }
    f_DrawMaxDataMenu(a);
}

void f_ReturnMaxDataMenuToStart(u8 *p, u8 a1)
{
    p[0x50] = a1;
    p[0x44] = 0;
    p[0x4B] = 0xFC;
    p[0x4A] = 0xFC;
    (p + p[0x46])[0x48] = 0;
    (p + p[0x46])[0x4E] = 0xFF;
    p[3] = 100;
    p[0x46] = 0xFF;
    p[0x47] = 0;
    p[0] = 0x6D;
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

/* Water Pig Bag pickup lifecycle. Collection fixes Tomba's presentation position, records raft progress bit
 * 1, grants item 0x1B, starts Find Another Reflector, despawns the pickup, and retires the actor.\n\nEvent
 * ownership atlas: starts 0x30 Capture Evil Water Pig!. */
void f_UpdateWaterPigBagPickupActor(Actor *actor)
{
    Tomba *tomba;
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x41) != 0) {
            break;
        }
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->heightOffset = 0xA0;
        actor->flags = 1;
        actor->height = 0x88;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        switch (actor->subState) {
        case 1:
            if (actor->step == 0) {
                actor->heightOffset = 0x5A;
                actor->height = 0x50;
                actor->step++;
            }
            break;
        case 2:
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            tomba = g_Tomba;
            g = (u8 *)&g_GameState;
            tomba->x = 0x3F01;
            tomba->z = 0x1E3F;
            g[0x1D4] |= 2;
            f_AddItemWithMessage(0x1B, 1);
            f_DespawnGrabbedItem(actor);
            f_StartEvent(0x30);
            actor->state = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a08/nonmatchings/a08", f_DrawWaterTempleOverlayGt3Batch);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a08/nonmatchings/a08", f_DrawWaterTempleOverlayGt4Batch);
