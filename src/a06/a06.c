/* BIN/A06.BIN: Donglin Forest. An area overlay: its actors, its terrain and drawing rules, and its scenes. Only
 * one area is in memory at a time, so the same address holds other code in another area. */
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
extern u8 g_ActorLoopCount;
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
        g_ActorLoopCount = 0;
    } else if (!(f_ApplyActiveColliderImpactResponse(actor, other, 0, 0) & 0x80)) {
        g_ActorLoopCount = 0;
    }
}

extern u8 D_1F800253;
/* Tomba against the actor's cylinder. -1 = apart, 3 = its underside stopped a jump. */
s32 f_ResolveTombaCylinderVerticalContact(Tomba *tomba, Actor *actor) {
    s16 dx, dz, dy, d;
    u16 h, r, bh, ah;
    s32 y;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    r = SquareRoot0(dx * dx + dz * dz);
    if (tomba->radius + actor->radius < r) {
        return -1;
    }
    {
        dy = tomba->y - actor->y;
        bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
        if ((u16)(dy + h) > tomba->height + actor->height) {
        fail:
            return -1;
        }
        if (dy < 0) {
            d = -h;
        } else {
            d = (actor->height - bh) + (tomba->height - ah);
        }
        if (d <= 0) {
            if (tomba->airState & 1) {
                goto fail;
            }
            actor->onGround = 1;
            POS_Y(tomba) = (actor->y + d) << 16;
            f_ApplyTombaSupportedContactState(tomba);
            return 2;
        }
        y = actor->y + d;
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
    g_ContactAngle = ang;
    if (s < k) {
        if (!(tomba->flags & 4)) {
                        e = (rcos(ang) * (tomba->radius + S16_AT(b, 0x80))) >> 12;
                        t = rsin(g_ContactAngle) * (tomba->radius + S16_AT(b, 0x80));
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
extern s16 D_1F80018C_s16;
extern s16 D_1F80018E_s16;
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
        if (g_ScriptedInteractionMode == 0) {
            k = AS_U16(tomba->planeYaw) - 0x400;
            d = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E_s16 = 0x4101;
                D_1F80018C_s16 = AS_U16(tomba->planeYaw) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = AS_U16(tomba->planeYaw) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C_s16 = m;
                    D_1F80018E_s16 = 0x4201;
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
extern u8 g_EventUseRockCrabsForBalance;
extern u8 g_GameplayPhase;
#define WARP(v) \
    g_ScriptedInteractionMode = 2; \
    g[7] = 2; \
    g[0x31] = 3; \
    S16_AT(g, 0x32) = v;
void f_CheckForestAreaEdges(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    u8 *st;
    s32 busy;
    u32 area;

    busy = tomba->forceUpdate;
    busy |= ((s8 *)g)[5];
    st = (u8 *)&g_GameState;
    busy |= g[0x31];
    area = st[1];
    if (area < 6) {
        if (tomba->zone == 3) {
            if (busy == 0 && tomba->x < 0x47D6 && tomba->y >= -0x595 && tomba->swimming != 0) {
                WARP(0x606)
            }
        } else if (tomba->zone == 6) {
            if (tomba->x < 0x4394) {
                if (busy == 0) {
                    WARP(0x609)
                } else {
                    tomba->x = 0x4394;
                }
            }
        }
    } else if (area < 9) {
        if (tomba->x >= 0x476D) {
            if (busy == 0) {
                WARP(0x604)
            } else {
                tomba->x = 0x476C;
            }
        } else if (tomba->x < 0x3865) {
            if (busy == 0) {
                WARP(0x60A)
            } else {
                tomba->x = 0x3865;
            }
        }
    } else if (area < 0x11) {
        if (tomba->zone == 6) {
            if (tomba->x >= 0x4237) {
                if (st[3] == 0 && busy == 0) {
                    WARP(0x605)
                }
                tomba->x = 0x4236;
                tomba->z = 0x20CA;
                f_ResetTombaControlState(tomba);
            }
        } else if (tomba->zone == 7) {
            if (tomba->x >= 0x35C1 && tomba->y >= -0x595 && tomba->swimming != 0 && busy == 0) {
                WARP(0x608)
            }
        }
    } else {
        if (tomba->zone == 0x11) {
            if (tomba->supportState == 4 && tomba->z >= 0x6031) {
                if (tomba->y < -0x1A2C) {
                    if (tomba->y >= -0x1C1F) {
                        tomba->supportState = 0;
                    }
                }
                tomba->z = 0x6031;
            }
        }
        if (tomba->zone == 0x13 && g_EventUseRockCrabsForBalance == 0xFF && tomba->z >= 0x7775 && tomba->y < -0x1D4C && busy == 0) {
            g_ScriptedInteractionMode = 2;
            g_GameplayPhase = 1;
            g_SceneState_u8Array[0x31] = 1;
            g_SceneState_u8Array[7] = 2;
            S16_AT(g_SceneState_u8Array, 0x32) = 0x700;
        }
    }
}

typedef struct { u16 x, y, z; } PoolPt;
extern PoolPt D_80142294[];
void f_HurtTombaByForestHazardPoints(Tomba *tomba) {
    s32 i;
    PoolPt *p;
    s16 dx;
    s16 dz;

    if (tomba->zone != 2) {
        return;
    }
    for (i = 0; i < 2; i++) {
        dx = tomba->x - D_80142294[i].x;
        dz = tomba->z - D_80142294[i].z;
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= tomba->radius + 0x28 &&
            (u16)(tomba->heightOffset + (tomba->y - D_80142294[i].y + 0x50)) <= tomba->height + 0xA0) {
            if (tomba->velY < 0 && f_CanTombaTakeDamage(tomba) != 0) {
                tomba->hitAngle = ratan2(-dz, dx) >> 4;
                f_ApplyTombaEnvironmentalDamage(tomba, 1);
            }
            return;
        }
    }
}

extern u16 g_PurifiedAreas;
extern u8 g_TombaSupportTransitionClass;
extern u16 D_801422A0[];
void f_HandleForestTerrainHazards(Tomba *tomba) {
    s8 *g;
    s32 k;
    s32 i;
    u16 w;

    if (tomba->flags == 6) {
        return;
    }
    g = g_SceneState;
    if (g[5] != 0) {
        return;
    }
    if (D_1F800253 == 2) {
        tomba->groundFlags = -0x7700;
    }
    if (!(tomba->appearanceFlags & 0x200)) {
        f_HurtTombaByForestHazardPoints(tomba);
    }
    k = tomba->groundFlags & 0xF00;
    if (!(tomba->groundFlags & 0x8000)) {
        return;
    }
    g[0x16] = 0;
    if (k == 0x100 || k == 0x200) {
        if (tomba->subState == 0x18) {
            return;
        }
        if (tomba->state >= 2) {
            return;
        }
        if ((g_PurifiedAreas & 0x40) && (tomba->appearanceFlags & 0x100)) {
            if (tomba->swimming != 0) {
                return;
            }
            if (tomba->supportState == 4 && g_TombaSupportTransitionClass != 0) {
                return;
            }
            if (tomba->subState == 6) {
                tomba->groundFlags = 0;
                tomba->subState = 0x32;
                tomba->moveSide = (tomba->moveSide & 1) | 2;
            } else {
                tomba->subState = 0x1D;
                tomba->step = 0;
            }
            tomba->state = 1;
            tomba->contactAction = 0;
            tomba->subStep = 0;
            if (tomba->unk144 == 1) {
                tomba->unk144 = 0;
            }
            return;
        }
        tomba->flags = 3;
        tomba->state = 2;
        tomba->subState = 4;
        tomba->step = 0;
        tomba->subStep = 0;
    } else if (k == 0x700) {
        tomba->flags = 3;
        tomba->groundFlags = 0;
        tomba->state = 2;
        tomba->subState = 5;
        tomba->step = 0;
        tomba->subStep = 0;
    } else if (k == 0x900) {
        tomba->subState = 3;
        tomba->groundFlags = 0;
        tomba->state = 2;
        tomba->step = 0;
        tomba->subStep = 0;
        tomba->flags |= 4;
        i = tomba->z >= 0x3A98;
        S16_AT(tomba, 0x7A) = D_801422A0[i * 4];
        tomba->unk7C = D_801422A0[i * 4 + 1];
        tomba->unk7E = D_801422A0[i * 4 + 2];
        w = D_801422A0[i * 4 + 3];
        tomba->zone = w >> 8;
        tomba->facing = w & 1;
    }
}

extern u8 g_InteriorTransitionGate;
void f_HandleForestFloorAndEdges(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    u16 y;

    if (g[0xE] != 0 && tomba->forcedOrientation == 8) {
        y = *(u16 *)(g + 0xA);
        if (g[0xF] == 0xA && tomba->z >= 0x6218) {
            tomba->z = 0x6217;
        }
        if (!(tomba->airState & 1) && tomba->y >= (s16)y - tomba->bodyHeight) {
            tomba->y = y - tomba->bodyHeight;
            f_ApplyTombaSupportedContactState(tomba);
            tomba->onGround |= 0x80;
        }
    } else if (g_ScriptedInteractionMode == 0) {
        f_HandleForestTerrainHazards(tomba);
    }
    if (g_ScriptedInteractionMode == 0 && g_InteriorTransitionGate == 0) {
        f_CheckForestAreaEdges(tomba);
    }
}

extern u8 g_Tomba[];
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
        if ((p->flags & 1) && p->allocClass == 9 && (p->variant == 0x17 || p->variant == 0x3D) &&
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
            if ((p->flags & 1) && p->variant == 0x33 &&
                f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius) != 0) {
                D_1F800080_u8Ptr = p;
                g_ActorLoopCount = 0;
                p->hitAngle = 2;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

void f_HandleTombaKnockbackEnemyContact(Tomba *tomba, Actor *actor) {
    u16 f = tomba->appearanceFlags;
    s32 r;
    s32 s;
    s32 c;
    s16 ang;
    if (f & 0x200) {
        return;
    }
    if (f & 0x8000) {
        if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
            return;
        }
        if ((tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2) & 1) {
            ang = tomba->planeYaw;
        } else {
            ang = tomba->planeYaw + 0x800;
        }
        s = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        c = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = actor->x + s;
        tomba->z = actor->z - (c >> 12);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
    if (r < 0) {
        return;
    }
    if (actor->flags != 1) {
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(actor, -0x7FFF, 3, 0x1E);
        return;
    }
    if (r & 1) {
        return;
    }
    if (!(tomba->flags & 4)) {
        s = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
        c = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
        tomba->x = actor->x + s;
        tomba->z = actor->z - (c >> 12);
    }
    tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
}

static inline s32 land_inl_4199(Tomba *tomba, Actor *actor, u8 *c, s16 f, s16 rr)
{


    actor->onGround = 1;
    if (actor->behaviour == 0) {
        if (actor->subtype == 2 && g_ScriptedInteractionMode == 0 && tomba->airState == 2 && tomba->state < 2) {
            if (f_IsJumpButtonHeld() != 0) {
                tomba->airState = 0;
                tomba->unk148 = 0;
                tomba->unk50 = 0;
                tomba->subState = 0x17;
                tomba->step = 0;
                tomba->subStep = 0;

                goto done;
            }
            if (tomba->subState != 0x17 || tomba->velY > 0x2C00) {
                tomba->airState = 0;
                tomba->unk148 = 0;
                tomba->unk50 = 0;
                tomba->subState = 0x17;
                tomba->step = 0;
                tomba->subStep = 0;

                goto done;
            }
        }
        f_ApplyTombaSupportedContactState(tomba);

        goto done;
    }
    f_ApplyTombaSupportedContactState(tomba);
    if (rr <= tomba->radius && tomba->flags == 1 && !(tomba->appearanceFlags & 0x200)) {
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 1);

        goto done;
    }
    if (f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) != 0) {
        tomba->targetYaw = 0x100;
    } else {
        tomba->targetYaw = -0x100;
    }
    tomba->contactAction = 10;

done:
    POS_Y(tomba) = (S16_AT(c, 0x30) + f) << 16;
    return 2;
}
s32 f_ResolveTombaHarmfulPartContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 s, t, k, m, ret;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return -1;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (actor->height - bh) + (tomba->height - ah);
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x28) {
        if (tomba->airState & 1) {
            return -1;
        }
        return land_inl_4199(tomba, actor, c, f, r);
    }
    s = tomba->radius + actor->radius - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(tomba->flags & 4)) {
            m = (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 12;
            t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
            tomba->x = U16_AT(c, 0x2C) + m;
            tomba->z = U16_AT(c, 0x34) - (t >> 12);
        }
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            return -1;
        }
        return land_inl_4199(tomba, actor, c, f, r);
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    {
        s32 y = S16_AT(c, 0x30) + f;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
    }
    if (tomba->airState == 1 && tomba->velY < 0) {
        tomba->velY = 0;
    }
    if (actor->behaviour == 0 && (s16)r <= tomba->radius) {
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
    }
    return 3;
}

typedef struct { u8 pad[0xC0]; u8 *xC0[1]; } PC0;
#define PART_65b7(b) (((PC0 *)(b))->xC0[D_801422B0[(b)[3]]])
extern u8 D_801422B0[];
void f_HandleAttackOnChainPart(Actor *actor, Actor *other)
{
    u8 *q = (u8 *)&actor->unk60;
    s32 r;
    s32 t;
    s32 v;
    s32 t_f;

    r = f_ClassifyActiveColliderPartCylinderContact(actor, other, PART_65b7((u8 *)other));
    if (r < 0) {
        return;
    }
    if (actor->contactSide == 0x10) {
        switch (actor->animation >> 1) {
        case 0:
        case 1:
            t = (rcos(S16_AT(q, 8) + 0x800) * other->radius) >> 12;
            v = rsin(S16_AT(q, 8) + 0x800) * other->radius;
            actor->x = U16_AT(PART_65b7((u8 *)other), 0x2C) + t;
            actor->z = U16_AT(PART_65b7((u8 *)other), 0x34) - (v >> 12);
            break;
        case 2:
            if (r == 3) {
                actor->y = actor->heightOffset + (U16_AT(PART_65b7((u8 *)other), 0x30) + (other->height - other->heightOffset));
            } else {
                t_f = (rcos(S16_AT(q, 8) + 0x800) * other->radius) >> 12;
                v = rsin(S16_AT(q, 8) + 0x800) * other->radius;
                actor->x = U16_AT(PART_65b7((u8 *)other), 0x2C) + t_f;
                actor->z = U16_AT(PART_65b7((u8 *)other), 0x34) - (v >> 12);
            }
            break;
        case 3:
            actor->y = actor->heightOffset + (U16_AT(PART_65b7((u8 *)other), 0x30) + (other->height - other->heightOffset));
            break;
        }
    }
    if (f_ApplyActiveColliderImpactResponse(actor, other, PART_65b7((u8 *)other), 0x200) & 0x80) {
        if (other->onGround == 0) {
            other->onGround = 1;
        }
    } else {
        other->hitAngle = 1;
    }
    g_ActorLoopCount = 0;
}

typedef struct { u8 pad[0xC0]; u8 *xC0[16]; } SC240;
extern s32 D_1F800088;
extern s32 D_1F80008C_s32;
extern u8 *D_1F800084;
void f_TestTombaHandReachesPart(Tomba *tomba, u8 *b) {
    u8 *c;
    s16 dx;
    s16 dz;
    s32 r;

    if (b[0x5E] != 0) {
        return;
    }
    c = ((SC240 *)b)->xC0[D_801422B0[b[3]]];
    dx = tomba->supportX - U16_AT(c, 0x2C);
    dz = tomba->supportZ - U16_AT(c, 0x34);
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > S16_AT(b, 0x80) + D_1F800088) {
        r = 0;
    } else if ((u16)(tomba->unk68 + (tomba->supportY - (U16_AT(c, 0x30) - (U16_AT(b, 0x86) - U16_AT(b, 0x84))))) > tomba->unk68 * 2 + 0x20) {
        r = 0;
    } else {
        { s32 v = ratan2(-dz, dx);
        r = 1;
        D_1F80008C_s32 = v; }
        { u16 p = tomba->y; u16 q = U16_AT(c, 0x30);
        D_1F800084 = c;
        tomba->supportOffsetY = p - q; }
    }
    if (r) {
        u16 t;
        tomba->supportOffsetY = -0x8C;
        t = U16_AT(b, 0x80);
        tomba->supportKind = 2;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = t;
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
    g_ContactAngle = ang;
    /* From the side: push him out. */
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
        tomba->x = U16_AT(c, 0x2C) + m;
        tomba->z = U16_AT(c, 0x34) - (t >> 12);
        tomba->unk60 = 1;
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        if (f_TestWrappedAngleSide(tomba->rotY, (s16)g_ContactAngle, 0) != 0) {
            /* This thing hits him (action 0x13). */
            if (actor->contactSide == 1) {
                if (tomba->state == 1 && tomba->subState != 0x13) {
                    s32 d = g_ContactAngle;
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
                    s32 d2 = g_ContactAngle;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = d2 >> 4;
                    g_ContactAngle = (g_ContactAngle - 0x400) & 0xFFF;
                    if (g_ContactAngle < 0x800) {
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

#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern s16 D_1F800196;
s32 f_KeepTombaOnTiltedLeaf(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 dz;
    s32 idx;
    s32 side;
    s16 lim;
    s16 t;
    s16 sx;
    s16 y;
    s32 sy;
    s32 ang;

    idx = 3;
    dz = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    side = 2;
    if (tomba->forcedOrientation & 1) {
        if (tomba->forcedOrientation == 3) {
            lim = (u32)(rcos(S16_AT(c, 0xA)) * 787) >> 12;
        } else {
            lim = (u32)(rcos(S16_AT(c, 0xA)) * 137) >> 10;
        }
        if (dz < 0) {
            lim = -lim;
            idx = 2;
        }
        t = (rcos(S16_AT(c, 8)) * lim) >> 12;
        if (dz >= 0) {
            if (t < dz) {
                dz = t;
                side = 1;
                tomba->x = U16_AT(c, 0x2C) + t;
            }
        } else {
            if (dz < t) {
                dz = t;
                side = 0;
                tomba->x = U16_AT(c, 0x2C) + t;
            }
        }
    }
    sx = -(rsin(S16_AT(c, 0xA)) * dz) >> 12;
    sy = (rsin(S16_AT(c, 8)) * dz) >> 12;
    tomba->z = U16_AT(c, 0x34) + sx;
    if (tomba->forcedOrientation == 3) {
        y = U16_AT(PARTS((u8 *)actor)[idx], 0x30) - AS_U16(tomba->bodyHeight) - AS_U16(actor->heightOffset);
    } else {
        y = U16_AT(c, 0x30) - sy - (AS_U16(tomba->bodyHeight) + 0x64);
    }
    if (tomba->y < y) {
        return;
    }
    if (tomba->airState & 1) {
        return 0;
    }
    if (tomba->forcedOrientation == 1) {
        D_800BF840 = 0x46;
    }
    tomba->y = y;
    f_ApplyTombaSupportedContactState(tomba);
    ang = U16_AT(c, 8);
    if ((ang & 0xFFF) > 0x800) {
        tomba->targetYaw = ang - 0x1000;
    } else {
        tomba->targetYaw = ang;
    }
    actor->onGround = 4;
    {
        s32 f = g_ScriptedInteractionMode;
        actor->speed = -dz;
        if (f != 0) {
            return;
        }
    }
    if (tomba->forcedOrientation != 1) {
        return;
    }
    if (tomba->interaction != 0) {
        return;
    }
    if (tomba->animation == 0x14) {
        return;
    }
    if (side != tomba->facing) {
        return;
    }
    D_1F800196 = AS_U16(tomba->planeYaw);
    tomba->unk61 = 0x41;
    tomba->state = 1;
    tomba->subState = 0xE;
    tomba->step = 0;
    tomba->subStep = 0;
    tomba->supportState = 0;
    tomba->flags |= 4;
}

extern u8 *D_1F800184_u8Ptr;
extern s16 D_1F800188;
extern s16 D_1F80018A;
static inline void land_inl(Tomba *tomba, s32 y)
{
    POS_Y(tomba) = y << 16;
    f_ApplyTombaSupportedContactState(tomba);
}
s32 f_ResolveTombaLeafPartContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, m;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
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
        f = e = (actor->height - bh) + (tomba->height - ah);
    }
    ang = ratan2(-dz, dx);
    s = tomba->radius + actor->radius - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
        tomba->x = U16_AT(c, 0x2C) + m;
        tomba->z = U16_AT(c, 0x34) - (t >> 12);
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        if (actor->behaviour >= 2 && tomba->state == 1 && tomba->subState != 0x13) {
            s32 d = g_ContactAngle;
            tomba->subState = 0x13;
            tomba->step = 0;
            tomba->subStep = 0;
            tomba->hitAngle = d >> 4;
        }
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            return 0;
        }
        land_inl(tomba, S32_AT(c, 0x30) + f);
        if ((s16)r < 0x51) {
            s16 v;
            D_1F80018E_s16 = 1;
            D_1F800184_u8Ptr = actor;
            D_1F800188 = MEMBER_AT(u16, c, 0x2C);
            D_1F80018A = U16_AT(c, 0x34);
            D_1F800196 = D_1F80018C_s16 = (actor->rotY + U16_AT(actor->parts[1], 0xA) + 0x400) & 0xFFF;
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        s32 y = S32_AT(c, 0x30) + f;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
        if (tomba->velY < 0) {
            tomba->velY = 0;
        }
    }
    return 3;
}

typedef struct { u8 pad[0x80]; s16 f80; } SA;
#define A80(p) (((SA *)(p))->f80)
s32 f_ResolveTombaOffsetSphereContact(Tomba *tomba, u8 *c, s16 rad, s32 flags)
{
    s16 dx, dz, dy, e, f;
    s32 ah, hh;
    u16 r;
    s32 cz;
    u8 *sc;
    s32 h;
    s32 s, k, m, t, hi, ang, zz;

    cz = 0;
    hi = flags & 0x8000;
    h = flags & 0x7FFF;
    if (!hi) {
        cz = 0xC8;
    }
    dx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
    zz = cz + U16_AT(c, 0x34);
    dz = AS_U16(tomba->z) - zz;
    cz = zz;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > A80((u8 *)tomba) + rad) {
        return -1;
    }
    dy = AS_U16(tomba->y) - U16_AT(c, 0x30);
    ah = AS_U16(tomba->heightOffset); hh = h + ah;
    if ((u16)(dy + hh) > tomba->height + h * 2) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = hh;
        f = -hh;
    } else {
        f = e = h + (AS_U16(tomba->height) - ah);
    }
    ang = ratan2(-dz, dx);
    s = A80((u8 *)tomba) + rad - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k) {
        if (!(tomba->flags & 4)) {
            m = (rcos(ang) * (A80((u8 *)tomba) + rad)) >> 12;
            t = rsin(g_ContactAngle) * (A80((u8 *)tomba) + rad);
            tomba->x = U16_AT(c, 0x2C) + m;
            tomba->z = cz - (t >> 12);
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            return -1;
        }
        POS_Y(tomba) = (S16_AT(c, 0x30) + f) << 16;
        f_ApplyTombaSupportedContactState(tomba);
        return 2;
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    {
        s32 y = S16_AT(c, 0x30) + f;
        D_1F800253 = 4;
        POS_Y(tomba) = y << 16;
    }
    if (tomba->airState == 1 && tomba->velY < 0) {
        tomba->velY = 0;
    }
    return 3;
}

extern s32 D_1F800184;
void f_HandleTombaLeafRideContact(Tomba *tomba, Actor *actor)
{
    if (tomba->flags == 6) {
        return;
    }
    actor->onGround = 0;
    if (tomba->forcedOrientation != 0) {
        if (D_1F800184 == (s32)actor) {
            f_KeepTombaOnTiltedLeaf(tomba, actor, actor->parts[1]);
            if (actor->scriptCommand != 0 && (f_ResolveTombaOffsetSphereContact(tomba, actor->parts[4], 0x64, 0x28) == 2 || f_ResolveTombaOffsetSphereContact(tomba, actor->parts[6], 0x64, -0x7F88) >= 0)) {
                tomba->hitAngle = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
            }
        }
    } else {
        switch (f_ResolveTombaLeafPartContact(tomba, actor, actor->parts[2])) {
        case 2:
            actor->onGround = 1;
            if (D_1F80018E_s16 != 0) {
                D_1F80018E_s16 = 0x10;
            }
            break;
        case 0:
            if (f_ResolveTombaLeafPartContact(tomba, actor, actor->parts[3]) == 2) {
                actor->onGround = 0x81;
                if (D_1F80018E_s16 != 0) {
                    D_1F80018E_s16 = 0x20;
                }
            }
            break;
        }
    }
}

/* Tests Tomba against a circular actor part using horizontal radius and vertical range, stores the contacted
 * part and correction offsets, and terminates the current scan on success. */
s32 f_CheckTombaCircularPlatformContact2(Tomba *tomba, u8 *b, u8 *c)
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
    D_1F800084 = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        tomba->supportDistance = w + 0x1E;
    }
    return 1;
}

typedef struct { u8 pad[0xC0]; u8 *parts[8]; } PO;
#define PT_ff7a(p, i) (((PO *)(p))->parts[i])
extern u8 g_SeesawMovementAxis;
/* f_PushLeafRideByAttack, inlined */
static inline s32 inl_8011146C(Actor *actor, Actor *other, u8 *c)
{
    s16 dx = AS_U16(actor->x) - U16_AT(c, 0x2C);
    s16 dz = AS_U16(actor->z) - U16_AT(c, 0x34);
    s32 v;
    s32 t;

    if ((u16)SquareRoot0(dx * dx + dz * dz) > actor->radius + 0x244) {
        return 0;
    }
    t = (rsin(S16_AT(c, 8)) * dx) >> 12;
    if (actor->y < (s16)(U16_AT(c, 0x30) - t - (AS_U16(actor->heightOffset) + 0x50))) {
        return 0;
    }
    if (other->scriptCommand != 0) {
        return 1;
    }
    other->onGround = 4;
    v = 0x800;
    if (actor->behaviour != 0) {
        v = 0x1200;
    }
    if (dz > 0) {
        other->velX = -v;
    } else {
        other->velX = v;
    }
    return 1;
}
/* f_TestActorOffsetSphereContact, inlined */
static inline s32 inl_8011159C(Actor *actor, u8 *p, s16 r, s32 f)
{
    s32 t = f & 0x8000;
    s32 off = 0;
    s32 h = f & 0x7FFF;
    s16 dx;
    s16 dz;
    s32 d;

    if (!t) {
        off = 0xC8;
    }
    dx = AS_U16(actor->x) - *(u16 *)(p + 0x2C);
    dz = AS_U16(actor->z) - (*(u16 *)(p + 0x34) + off);
    d = SquareRoot0(dx * dx + dz * dz);
    if ((u16)d > actor->radius + r) {
        return 0;
    }
    if ((u16)((AS_U16(actor->y) - *(u16 *)(p + 0x30)) + (AS_U16(actor->heightOffset) + h)) > actor->height + h * 2) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
/* An actor (actor) against the seesaw or the thing that turns (other): the part it touches, and where it is
 * put. */
void f_HandleAttackOnLeafRide(Actor *actor, Actor *other)
{
    u8 *m = (u8 *)&actor->unk60;
    s32 i;
    s32 r;
    s32 x, z;
    s32 k;

    /* the seesaw that Tomba is on: its beam and its two ends */
    if (g_SeesawMovementAxis != 0 && D_1F800184_u8Ptr == other) {
        if (inl_8011146C(actor, other, PT_ff7a((u8 *)other, 1))) {
            f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
            g_ActorLoopCount = 0;
            return;
        }
        if (other->scriptCommand != 0) {
            if (inl_8011159C(actor, PT_ff7a((u8 *)other, 4), 0x64, 0x28)) {
                f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
                g_ActorLoopCount = 0;
                return;
            }
            if (inl_8011159C(actor, PT_ff7a((u8 *)other, 6), 0x64, 0x8078)) {
                f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
                PT_ff7a((u8 *)other, 6)[0x3E] = (actor->animation & 1) + 2;
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    i = 2;
    r = f_ClassifyActiveColliderPartCylinderContact(actor, other, PT_ff7a((u8 *)other, 2));
    /* which of its two parts */
    if (r < 0) {
        i = 3;
        r = f_ClassifyActiveColliderPartCylinderContact(actor, other, PT_ff7a((u8 *)other, 3));
        if (r < 0) {
            return;
        }
    }
    if (g_SeesawMovementAxis != 0) {
        f_ApplyActiveColliderImpactResponse(actor, other, PT_ff7a((u8 *)other, i), 0);
    } else {
        /* the kind of the actor: what it does to it */
        switch (actor->animation) {
        case 0:
        case 1:
        case 2:
        case 3:
            r = 1;
            break;
        case 6:
        case 7:
            r = 3;
            break;
        case 8:
            r = 2;
            break;
        case 4:
        case 5:
            break;
        }
        /* contactSide 0x10: put next to it (side) or on top of it (top) */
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
            S16_AT(actor, 0x2E) = *(u16 *)(PT_ff7a((u8 *)other, i) + 0x2C) + x;
            actor->z = *(u16 *)(PT_ff7a((u8 *)other, i) + 0x34) - z;
            goto call;
        top:
            S16_AT(actor, 0x2E) = *(u16 *)(PT_ff7a((u8 *)other, i) + 0x2C);
            actor->z = *(u16 *)(PT_ff7a((u8 *)other, i) + 0x34);
            actor->y = AS_U16(actor->heightOffset) + (*(u16 *)(PT_ff7a((u8 *)other, i) + 0x30) + (AS_U16(other->height) - AS_U16(other->heightOffset)));
            goto call;
        } else {
            /* other actors push it: which way, and from what angle */
            switch (r) {
            case 1:
                {
                    s32 raw = AS_U16(actor->y) - U16_AT(PT_ff7a((u8 *)other, i), 0x30);
                    s16 d = raw;
                    s16 ad = raw;
                    if (d < 0) {
                        ad = -raw;
                    }
                    if (ad < (other->heightOffset >> 2)) {
                        other->unk47 = 5;
                    } else if (d < 0) {
                        other->unk47 = 7;
                    } else {
                        other->unk47 = 6;
                    }
                    other->animation = g_ContactAngle >> 4;
                }
                break;
            case 2:
                other->unk47 = 3;
                break;
            case 3:
                other->unk47 = 2;
                break;
            }
            if (actor->behaviour != 0) {
                other->unk47 |= 0x80;
            }
            other->hitAngle = i;
        }
    call:
        f_ApplyActiveColliderImpactResponse(actor, other, PT_ff7a((u8 *)other, i), 0x1200);
    }
    f_PlaySoundEffect(0x82, 0, 0);
    g_ActorLoopCount = 0;
}

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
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
    if (tomba->health == 0 || tomba->interaction != 0 || (s16)r > actor->radius + tomba->radius - 0x14) {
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

void f_HandleAttackPushedOutOfObject(Actor *actor, Actor *other)
{
    u8 *q = (u8 *)&actor->unk60;
    s32 r;
    s32 t;
    s32 v;

    if (!f_TestActorCylinderOverlap(actor, other)) {
        return;
    }
    r = f_ClassifyActorCylinderContact(actor, other);
    if (r < 0) {
        return;
    }
    if (actor->contactSide == 0x10) {
        switch (actor->animation >> 1) {
        case 0:
        case 1:
            t = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            v = rsin(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius);
            actor->x = other->x + t;
            actor->z = other->z - (v >> 12);
            break;
        case 2:
            if (r == 3) {
            actor->y = actor->heightOffset + (other->y + (other->height - other->heightOffset));
            } else {
            t = (rcos(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius)) >> 12;
            v = rsin(S16_AT(q, 8) + 0x800) * (actor->radius + other->radius);
            actor->x = other->x + t;
            actor->z = other->z - (v >> 12);
            }
            break;
        case 3:
            actor->y = actor->heightOffset + (other->y + (other->height - other->heightOffset));
            break;
        }
    }
    if (other->variant == 0x3B && other->behaviour == 0) {
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
    } else {
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0x100);
    }
    if (other->behaviour == 1) {
        u16 w = U16_AT(q, 8);
        other->state = 2;
        other->subState = 0;
        other->step = 0;
        other->hitAngle = w >> 4;
    }
    g_ActorLoopCount = 0;
}

s32 f_PushTombaOutOfPartCylinder(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, t2;

    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return -1;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
    } else {
        e = (actor->height - bh) + (tomba->height - ah);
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
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle, tomba->planeYaw, 1) + 2;
    } else if (!(tomba->flags & 4)) {
        e = (rcos(ang) * tomba->radius) >> 12;
        t2 = rsin(g_ContactAngle) * tomba->radius;
        tomba->x = tomba->x + e;
        tomba->z = tomba->z - (t2 >> 12);
    }
    return 1;
}

void f_HandleTombaFlameContact(Tomba *tomba, Actor *actor) {
    s32 r;
    s32 s;
    s32 c;
    s32 s2;
    s32 c2;
    if (actor->behaviour == 0) {
        if (tomba->appearanceFlags & 0x200) {
            return;
        }
        if (actor->subtype == 0) {
            if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
                return;
            }
            if (!(tomba->flags & 4)) {
                s = (rcos(tomba->planeYaw) * (tomba->radius + actor->radius)) >> 12;
                c = rsin(tomba->planeYaw) * (tomba->radius + actor->radius);
                tomba->x = actor->x + s;
                tomba->z = actor->z - (c >> 12);
            }
            tomba->hitAngle = tomba->planeYaw >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        } else {
            if (f_TestActorCylinderOverlap(tomba, actor) == 0) {
                return;
            }
            tomba->hitAngle = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        }
    } else {
        r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
        if (r < 0) {
            return;
        }
        if (actor->subtype == 0) {
            if (f_ResolveTombaActorImpactResponse(tomba, actor, r, 3) == 2 && !(tomba->flags & 4)) {
                s2 = (rcos(tomba->planeYaw) * (tomba->radius + actor->radius)) >> 12;
                c2 = rsin(tomba->planeYaw) * (tomba->radius + actor->radius);
                tomba->x = actor->x + s2;
                tomba->z = actor->z - (c2 >> 12);
            }
        } else {
            f_ResolveTombaActorImpactResponse(tomba, actor, r, 2);
        }
    }
}

static inline s32 inl_cyl(Tomba *tomba, u8 *c)
{
    s16 dx, dz;
    u16 d;
    s16 dy, hh;

    dx = tomba->x - *(u16 *)(c + 0x2C);
    dz = tomba->z - *(u16 *)(c + 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (tomba->radius + 0x64 < d) {
        return 0;
    }
    dy = tomba->y - *(u16 *)(c + 0x30);
    hh = tomba->heightOffset + 0x28;
    if ((u16)(dy + hh) > tomba->height + 0x50) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
void f_HurtTombaByObjectOrParts(Tomba *tomba, Actor *actor)
{
    s32 i;
    s32 rs_k;
    rs_k = 0xC0;

    if (f_TestActorCylinderOverlap(tomba, actor)) {
        tomba->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
        return;
    }
    if (actor->behaviour) {
        for (i = 8; i < 0x10; i++) {
            if (i >= actor->partFrame) {
                return;
            }
            rs_k = 0xC0;
            if (inl_cyl(tomba, *(u8 **)((u8 *)actor + rs_k + i * 4))) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
                    return;
            }
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } ActE548;
extern u8 g_WeaponCooldown;
static inline s32 hit_e548(Actor *actor, u8 *c, s32 rad)
{
    s16 dx;
    s16 dz;

    dx = actor->x - *(u16 *)(c + 0x2C);
    dz = actor->z - *(u16 *)(c + 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > actor->radius + rad) {
        return 0;
    }
    if ((u16)((actor->y - *(u16 *)(c + 0x30)) + (u16)(actor->heightOffset + 0x28)) > actor->height + 0x50) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
void f_HandleAttackOnMultiPartObject_8010E548(Actor *actor, Actor *other)
{
    s32 i;

    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 1);
        g_ActorLoopCount = 0;
        return;
    }
    if (other->behaviour == 0) {
        return;
    }
    if (hit_e548(actor, other->parts[15], 0x78)) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x81) & 0x80) {
            g_WeaponCooldown = 1;
            actor->hitAngle = 2;
        }
        g_ActorLoopCount = 0;
    }
    for (i = 8; i < 0xF; i++) {
        if (i >= other->partFrame) {
            break;
        }
        if (hit_e548(actor, ((ActE548 *)other)->parts[i], 0x64)) {
            if (f_ApplyActiveColliderImpactResponse(actor, other, 0, 1) & 0x80) {
                g_Tomba[0x79] = 1;
                actor->hitAngle = 2;
            }
            g_ActorLoopCount = 0;
            return;
        }
    }
}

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
        k = k - cy + 0x8C;
        h = *(volatile u16 *)((u8 *)&tomba->unk68);
        k = (u16)(h + k);
        if ((s16)h + 0x118 < k) {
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
    D_1F800084 = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        tomba->supportDistance = w + 0x1E;
    }
    return 1;
}

/* Tomba against a round body at the end of a rod that swings (c = the rod, c.s1_C = its angle): 0 nothing, 1
 * beside it, 2 on it, 3 under it. */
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

/* Resolves contact between the active collider and one rotated actor part, including support state, side
 * classification, and collision response. Its control-flow shape and helper calls match the reviewed A00
 * implementation. */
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
    g_ActorLoopCount = 0;
}

extern u16 D_1F80018E;
extern u16 D_1F80018C;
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
    k = g_ContactAngle_u16 + 0x800;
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

typedef struct {
    u8 pad0[0xC0];
    s32 xC0[1];
} S11130C;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
void f_DispatchTombaObjectContacts(Actor *actor)
{
    u8 **l = g_ActorListB;
    Actor *p;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p->flags & 1) && p->variant == 0x3B && f_ResolveActorPartCylinderContactClass(actor, p, ((S11130C *)p)->xC0[D_801422B0[p->subtype]], 0) != 0) {
            g_ActorLoopCount = 0;
        }
    }
    l = g_ActorListA;
    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p->flags & 1) && p->variant == 8 && f_SnapActorOntoCylinderTop(actor, p) == 2) {
            g_ActorLoopCount = 0;
        }
    }
}

s32 f_KeepPotatoBugOnTiltedLeaf(Actor *actor, u8 *b, u8 *c) {
    s32 side;
    s16 dz;
    s16 lim;
    s16 t;
    s16 sx;
    s16 y;
    s32 sy;

    dz = actor->x - U16_AT(c, 0x2C);
    side = 2;
    if (actor->unkBF == 0) {
        lim = (u32)(rcos(S16_AT(c, 0xA)) * 145) >> 10;
    } else {
        lim = (u32)(rcos(S16_AT(c, 0xA)) * 25) >> 7;
    }
    if (dz < 0) {
        lim = -lim;
    }
    t = (rcos(S16_AT(c, 8)) * lim) >> 12;
    if (dz >= 0) {
        if (t < dz) {
            dz = t;
            side = 1;
            actor->x = U16_AT(c, 0x2C) + t;
        }
    } else {
        if (dz < t) {
            dz = t;
            side = 0;
            actor->x = U16_AT(c, 0x2C) + t;
        }
    }
    sx = -(rsin(S16_AT(c, 0xA)) * dz) >> 12;
    sy = (rsin(S16_AT(c, 8)) * dz) >> 12;
    actor->z = U16_AT(c, 0x34) + sx;
    y = U16_AT(c, 0x30) - sy - (s16)(actor->height - actor->heightOffset + 0x64);
    if (actor->y < y) {
        return 0;
    }
    actor->y = y;
    actor->onGround = 1;
    actor->contactSide = side;
    return 1;
}

extern u8 g_ActorLoopCount2;
void f_DispatchPickupObjectContacts(void)
{
    u8 **l = g_ActorListA;
    u8 **m;
    Actor *a;
    Actor *b;
    s32 i;

    g_ActorLoopCount2 = g_ActorListACount;
    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *l;
        g_ActorLoopCount2--;
        l++;
        if (a->variant == 0x48 || a->flags == 2 || (a->flags & 8)) {
            continue;
        }
        m = g_ActorListB;
        g_ActorLoopCount = g_ActorListBCount;
        while (g_ActorLoopCount != 0) {
            b = *m;
            g_ActorLoopCount--;
            m++;
            if (b->flags & 1) {
                switch (b->variant) {
                case 0:
                    if (f_ResolveActorPartCylinderContactClass(a, b, b->parts[2], 0) != 0 || f_ResolveActorPartCylinderContactClass(a, b, b->parts[3], 0) != 0) {
                        g_ActorLoopCount = 0;
                    }
                    break;
                case 2:
                case 17:
                    f_ResolveActorPartCylinderContactClass(a, b, b->parts[0], 0);
                    break;
                case 12:
                case 31:
                case 67:
                    if (a->variant != 8 && f_ResolveActorPairContactMode1(a, b) == 2) {
                        a->onGround = 1;
                    }
                    break;
                case 59:
                    f_ResolveActorPartCylinderContactClass(a, b, ((S11130C *)b)->xC0[D_801422B0[b->subtype]], 0);
                    break;
                case 11:
                    for (i = 0; i < b->partFrame - 1; i++) {
                        if (f_PushActorOutsidePartCylinder(a, b, ((void **)((u8 *)&b->parts[0]))[i]) != 0) {
                            break;
                        }
                    }
                    break;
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
            for (g_ActorLoopCount = g_ActorLoopCount2; g_ActorLoopCount != 0; g_ActorLoopCount--) {
            }
        }
    }
}

extern s32 f_ClassifyTombaActorCylinderContact();
extern s32 rsin(s32);
extern s32 rcos(s32);
static inline u8 *GS91C(void)
{
    return (u8 *)&g_GameState;
}
/* Contacts of Tomba with the actors of list A in this area, by their kind (b->variant). */
void f_DispatchTombaEnemyContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *b;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (!(b->flags & 1)) {
            continue;
        }
        /* the travelers and other people */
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
        case 0x3B: /* a creature that can be hit from above or grabbed */
            {
                u16 f = tomba->appearanceFlags;
                s32 r;
                if (f & 0x200) {
                    break;
                }
                if (f & 0x8000) {
                    f_ResolveTombaActorCylinderSupport(tomba, b);
                    break;
                }
                r = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
                if (r < 0) {
                    break;
                }
                if (tomba->unk144 == 1 && r < 2) {
                    f_StartActorImpactOrTombaRebound(b, 8, 0x10, 0x20);
                    break;
                }
                if (!(tomba->flags & 4)) {
                    s32 t = (rcos(g_ContactAngle) * (tomba->radius + b->radius)) >> 12;
                    s32 u = rsin(g_ContactAngle) * (tomba->radius + b->radius);
                    tomba->x = AS_U16(b->x) + t;
                    tomba->z = AS_U16(b->z) - (u >> 12);
                }
            }
            break;
        case 0x3C:
            f_ResolveTombaConfiguredActorContact(tomba, b, 2);
            break;
        case 0x3F: /* one that catches him */
            if (tomba->flags == 6) {
                break;
            }
            if (!(tomba->appearanceFlags & 0x200)) {
                if (b->behaviour == 0) {
                    if (f_TestActorCylinderOverlap(tomba, b) != 0 && tomba->state == 1 && tomba->subState != 0x13) {
                        s32 v = g_ContactAngle;
                        tomba->subState = 0x13;
                        tomba->step = 0;
                        tomba->subStep = 0;
                        tomba->hitAngle = v >> 4;
                    }
                } else {
                    f_ResolveTombaConfiguredActorContact(tomba, b, 2);
                }
            }
            break;
        case 0x45: /* hurts him */
            {
            s32 r = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
            if (r >= 0) {
                if (tomba->unk144 == 1 && r < 2) {
                    f_StartActorImpactOrTombaRebound(b, 1, 3, 0x1C);
                    break;
                }
                tomba->hitAngle = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(tomba, b, 1, 0);
            }
            }
            break;
        case 0x40:
            f_HandleTombaFlameContact(tomba, b);
            break;
        case 0x44:
            f_HurtTombaByObjectOrParts(tomba, b);
            break;
        case 0x46: /* takes status bit 8 off, and hurts unless state byte 0x266 is set */
            if (GS91C()[0x5E5] != 0) {
                break;
            }
            if (tomba->appearanceFlags & 0x200) {
                break;
            }
            if (f_TestActorCylinderOverlap(tomba, b) == 0) {
                break;
            }
            f_ApplyTombaStatusCommand(tomba, 1);
            if (GS91C()[0x266] != 0) {
                break;
            }
            tomba->hitAngle = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(tomba, b, 1, 1);
            break;
        case 0x41:
            {
                s32 r = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
                if (r >= 0) {
                    f_ResolveTombaActorImpactResponse(tomba, b, r, 1);
                }
            }
            break;
        case 0x48: /* the forest Koma Pig, which gets into him: with less than 2 health it only hurts */
            if (!(tomba->appearanceFlags & 0x200) && tomba->interaction == 0 && tomba->unk144 < 2 && !(tomba->flags & 6) && g_ScriptedInteractionMode == 0
                && f_TestActorCylinderOverlap(tomba, b) != 0) {
                if (tomba->health < 2) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, b, 1, 1);
                } else {
                    b->onGround = 1;
                    b->flags = 2;
                    tomba->flags = 6;
                    tomba->subState = 0x18;
                    tomba->step = 0;
                    tomba->subStep = 0;
                }
                g_ActorLoopCount = 0;
            }
            break;
        case 0x3E: /* the potato bug */
            {
            s32 r;
            if (tomba->appearanceFlags & 0x200) {
                break;
            }
            if (tomba->appearanceFlags & 0x8000) {
                f_ResolveTombaActorCylinderSupport(tomba, b);
                break;
            }
            r = f_ClassifyTombaActorCylinderContact(tomba, b, 1);
            if (r < 0) {
                break;
            }
            if (b->flags & 8) {
                b->hitAngle = 1;
                b->flags = 4;
                break;
            }
            if (tomba->unk144 == 1 && r < 2) {
                f_StartActorImpactOrTombaRebound(b, 7, 0x10, 0x20);
                tomba->directionInput = 2;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            }
            break;
        case 1:
            f_HandleTombaKnockbackEnemyContact(tomba, b);
            break;
        case 0x47:
        case 0x50:
        case 0x56:
            f_ResolveTombaConfiguredActorContact(tomba, b, 0);
            break;
        }
    }
}

/* f_HandleTombaHarmfulPartContact, inlined */
static inline void inl_801112BC(Tomba *a0, S11130C *a1)
{
    if (a0->flags != 6) {
        f_ResolveTombaHarmfulPartContact(a0, (u8 *)a1, (u8 *)a1->xC0[D_801422B0[((u8 *)a1)[3]]]);
    }
}
void f_DispatchTombaSceneryContacts(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    Actor *b;
    s32 i;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (b->flags & 1) {
            switch (b->variant) {
            case 0:
                f_HandleTombaLeafRideContact(tomba, b);
                break;
            case 3:
                if (tomba->flags != 6 && tomba->interaction != 7) {
                    f_ResolveTombaIcePartContact(tomba, b, b->parts[0]);
                }
                break;
            case 14:
            case 15:
                f_ArmTombaFacingInteraction44(tomba, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(tomba, b);
                break;
            case 24:
                f_TestAndMarkTombaActorCylinderOverlap(tomba, b);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, b);
                break;
            case 17:
                f_LandTombaOnPartCylinder(tomba, b, b->parts[0]);
                break;
            case 32:
                if (f_ResolveTombaSolidCylinderContact(tomba, b) == 1 && b->behaviour != 0 && (tomba->contactSide & 1) == tomba->facing && tomba->animation == 0xC6) {
                    b->contactSide = tomba->contactSide;
                    tomba->contactSide |= 8;
                }
                break;
            case 60:
                f_PushTombaOutOfPartCylinder(tomba, b, b->parts[0]);
                break;
            case 2:
                f_LandTombaOnRotatedPart(tomba, b, b->parts[0]);
                break;
            case 59:
                inl_801112BC(tomba, (S11130C *)b);
                break;
            case 101:
                f_ResolveTombaType65ActorContact(tomba, b);
                break;
            case 58:
                f_ResolveTombaCylinderVerticalContact(tomba, b);
                break;
            case 18:
            case 26:
            case 67:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 66:
                if (f_ResolveTombaRadialContactAndSide(tomba, b) != 0) {
                    tomba->hitAngle = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(tomba, b, 1, 1);
                }
                break;
            case 11:
                for (i = 0; i < b->partFrame - 1; i++) {
                    if (f_ResolveActorAgainstPartCylinderContact(tomba, b, ((void **)((u8 *)&b->parts[0]))[i]) != 0) {
                        break;
                    }
                }
                break;
            case 51:
            case 75:
                f_ArmTombaFacingInteraction45(tomba, b);
                break;
            case 103:
                {
                    s16 dx = tomba->x - b->x;
                    s16 dz = tomba->z - b->z;
                    s32 d = SquareRoot0(dx * dx + dz * dz);

                    if ((u16)d > tomba->radius + 0xC8) {
                        break;
                    }
                    if ((u16)(tomba->heightOffset + (tomba->y - b->y + 0x140)) > tomba->height + 0x140) {
                        break;
                    }
                    b->onGround = 1;
                    f_ResolveTombaRadialContactAndSide(tomba, b);
                }
                break;
            }
        }
    }
}

extern s16 g_ActorListACount_s16;
extern u8 *g_ActiveWorldActors;
extern u8 g_EventPotatoBugEatsLeaves;
extern u8 D_80142288[];
/* Contacts of the creatures with the actors of list A in this area, by the kind of the second one
 * (b->variant). */
void f_DispatchAttackObjectContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;

    if (g_ActorListACount_s16 == 0) {
        return;
    }
    /* every creature that can be touched */
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListA;
            g_ActorLoopCount = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                        break;
                    case 0x3B:
                    case 0x3C:
                        f_HandleAttackPushedOutOfObject(a, b);
                        break;
                    case 0x3F:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    case 0x45: /* one that stops them */
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80) {
                                a->hitAngle = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x41:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x801) & 0x80) {
                                a->hitAngle = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x40:
                        /* what each kind does to it; only number 4 matters here */
                        if (b->behaviour == 0) {
                            s32 k = D_80142288[a->variant];
                            switch (a->variant) {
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
                            if (a->behaviour != 0) {
                                k |= 8;
                            }
                            /* stopped by it */
                            if ((k & 7) == 4 && f_TestActorCylinderOverlap(a, b) != 0) {
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                g_ActorLoopCount = 0;
                            }
                        } else {
                            if (f_TestActorCylinderOverlap(a, b) != 0 && !(f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80)) {
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 0x44:
                        f_HandleAttackOnMultiPartObject_8010E548(a, b);
                        break;
                    case 0x46:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 2) & 0x80) {
                                a->hitAngle = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x48: /* the forest Koma Pig: goes back to being only drawn */
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80) {
                                a->hitAngle = 2;
                            }
                            b->flags = 2;
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x3E: /* the potato bug */
                        if (f_ResolveActiveColliderActorContact(a, b, 0) && g_EventPotatoBugEatsLeaves != 0xFF) {
                            b->flags = 4;
                        }
                        break;
                    case 0x50:
                        f_ApplyActiveColliderImpactIfVulnerable(a, b);
                        break;
                    }
                }
            }
        }
    }
}

extern s16 g_ActorListBCount_s16;
static inline u8 *TombaBase(void)
{
    return g_Tomba;
}
/* Contacts of the creatures with the objects of the area (list B), by the kind of the object. */
void f_DispatchAttackSceneryContacts(void)
{
    Actor *a;
    u8 **l;
    Actor *b;
    s32 i;
    s32 t;

    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    /* every creature that can be touched */
    for (a = g_ActiveWorldActors; a != 0; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            l = g_ActorListB;
            g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount != 0) {
                b = *l;
                g_ActorLoopCount--;
                l++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 0: /* the seesaw, except with the one Tomba holds */
                        if (a->variant == 0 || b != *(u8 **)(TombaBase() + 0x158)) {
                            f_HandleAttackOnLeafRide(a, b);
                        }
                        break;
                    case 3: /* a part that swings: pushed, and throws them */
                        if (f_TestActorAgainstPartCylinderBounds(a, b, PT_ff7a((u8 *)b, 0)) != 0) {
                            f_ApplyActiveColliderImpactResponse(a, b, PT_ff7a((u8 *)b, 0), 0x400);
                            t = g_ContactAngle;
                            b->hitAngle = 1;
                            b->animation = t >> 4;
                            if (a->behaviour != 0) {
                                b->hitAngle = 0x81;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0xC:
                        __asm__ volatile("" : : "r"(a));
                        __asm__ volatile("");
                        __asm__ volatile("");
                        __asm__ volatile("");
                        __asm__ volatile("");
                        __asm__ volatile("");
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 0x11:
                        f_ResolveActiveColliderConfiguredPartContact(a, b, PT_ff7a((u8 *)b, 0), 0x200);
                        break;
                    case 2:
                        f_ResolveActiveColliderRotatedPartContact(a, b, PT_ff7a((u8 *)b, 0));
                        break;
                    case 0x1A: /* broken by some of them */
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x81) & 0x80) {
                                a->hitAngle = 2;
                                b->flags = 2;
                            }
                            b->hitAngle = 1;
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x3C: /* pushed away, except the one Tomba holds */
                        if (a->variant == 0 || b != *(u8 **)(TombaBase() + 0x158)) {
                            f_ResolveActiveColliderActorContact(a, b, 0x100);
                        }
                        break;
                    case 0x3B:
                        f_HandleAttackOnChainPart(a, b);
                        break;
                    case 0x65:
                        f_ResolveActiveColliderType65Contact(a, b);
                        break;
                    case 0xB: /* several parts */
                        for (i = 0; i < b->partFrame - 1; i++) {
                            if (f_TestActorAgainstPartCylinderOverlap(a, b, PT_ff7a((u8 *)b, i)) != 0) {
                                goto hit;
                            }
                        }
                        break;
                    case 0x12:
                    case 0x42:
                    case 0x43:
                    case 0x67:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    hit: /* one of its parts has been touched */
                        f_ApplyActiveColliderImpactResponse(a, b, PT_ff7a((u8 *)b, i), 0);
                        g_ActorLoopCount = 0;
                        break;
                    case 0x20: /* broken */
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x80) & 0x80) {
                                a->hitAngle = 2;
                                b->flags = 2;
                                b->state = 2;
                                b->subState = 6;
                                b->step = 0;
                            }
                            b->hitAngle = 1;
                            g_ActorLoopCount = 0;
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
/* f_DispatchContactsForPlayerActors, inlined */
static inline void f_DispatchContactsForPlayerActors_inl(void)
{
    u8 **list = g_ActorListC;
    Actor *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a->flags & 2)) {
            switch (a->variant) {
            case 1:
                if (a->subtype != 1) {
                    break;
                }
            case 0:
            case 4:
                f_DispatchTombaObjectContacts(a);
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
    case 0:
    case 6:
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        do {
            f_ResolveTombaClass5ActorContacts(tomba);
        } while (0);
        f_DispatchTombaEnemyContacts(tomba);
        if (tomba->flags == 6) {
            break;
        }
    case 2:
        if (AS_U32(tomba->supportTarget) < 2) {
            f_DispatchTombaSceneryContacts(tomba);
        }
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    f_DispatchContactsForPlayerActors_inl();
    f_DispatchPickupObjectContacts();
    f_SkipActorPairContacts();
    f_HandleForestFloorAndEdges(tomba);
}

/* Looks for an actor that Tomba can hold on to or stand on. */
u8 *f_FindTombaSupportActor(Tomba *tomba)
{
    u8 **pp = g_ActorListBPrevious;
    u8 *p;
    s32 i;

    for (g_ActorLoopCount = g_ActorListBPreviousCount; g_ActorLoopCount != 0;) {
        p = *pp++;
        g_ActorLoopCount--;
        if (!(p[0] & 1)) {
            continue;
        }
        switch (p[2]) {
        case 0:
            if (f_CheckTombaCircularPlatformContact2(tomba, p, S32_AT(p, 0xC8)) != 0) {
                D_1F800080_u8Ptr = p;
                tomba->unk15C = 0;
                tomba->supportKind = 1;
                p[0x29] = 1;
            } else if (f_CheckTombaCircularPlatformContact2(tomba, p, S32_AT(p, 0xCC)) != 0) {
                D_1F800080_u8Ptr = p;
                tomba->unk15C = 1;
                tomba->supportKind = 1;
                p[0x29] = 0x81;
            }
            break;
        case 11:
            for (i = 0; i < p[8] - 1; i++) {
                if (f_TestTombaSupportPointAgainstPartBounds(tomba, p, ((s32 *)(p + 0xC0))[i]) != 0) {
                    goto found5;
                }
            }
            break;
        case 17:
            if (f_TestTombaSupportPointAgainstPartBounds(tomba, p, S32_AT(p, 0xC0)) != 0) {
                p[0x29] = 1;
                tomba->supportKind = 3;
                    D_1F800080_u8Ptr = p;
                    g_ActorLoopCount = 0;
                    break;
            }
            break;
        case 60:
            if (p[0x5E] == 0 && f_CheckTombaCircularPlatformContact(tomba, p, S32_AT(p, 0xC0)) != 0) {
                D_1F800080_u8Ptr = p;
                tomba->unk15C = 0;
                tomba->supportKind = 0xB;
                p[0x29] = 1;
            }
            break;
        case 2:
            if (f_CheckTombaRotatedCircularContact(tomba, p, S32_AT(p, 0xC0)) != 0) {
                tomba->supportKind = 3;
                goto hit;
            }
            break;
        found5:
            tomba->supportKind = 5;
            tomba->unk15C = 1;
        hit:
            D_1F800080_u8Ptr = p;
            g_ActorLoopCount = 0;
            break;
        case 59:
            f_TestTombaHandReachesPart(tomba, p);
            break;
        }
    }
    return D_1F800080_u8Ptr;
}

extern s8 g_TombaSupportTransitionClass_s8Array[];
void f_StartTombaHazardReaction(void *arg0) {
    if ((U8_AT(arg0, 0x181) == 0) && ((U8_AT(arg0, 0x146) != 4) || (*((u8 *)g_TombaSupportTransitionClass_s8Array) == 0))) {
        if (U8_AT(arg0, 5) == 6) {
            S16_AT(arg0, 0x6A) = 0;
            U8_AT(arg0, 5) = 0x32U;
            U8_AT(arg0, 0x149) = (u8) ((U8_AT(arg0, 0x149) & 1) | 2);
        } else {
            U8_AT(arg0, 5) = 0x1DU;
            S8_AT(arg0, 6) = 0;
        }
        S8_AT(arg0, 4) = 1;
        S8_AT(arg0, 0x16A) = 0;
        S8_AT(arg0, 7) = 0;
        if (U8_AT(arg0, 0x144) == 1) {
            U8_AT(arg0, 0x144) = 0U;
        }
    }
}

extern s32 f_TestTombaSupportPointAgainstPartBounds();
s32 f_AttachTombaToMultiPartSupport(Tomba *tomba, u8 *b) {
    s32 i;
    for (i = 0; i < b[8] - 1; i++) {
        if (f_TestTombaSupportPointAgainstPartBounds(tomba, b, ((s32 *)(b + 0xC0))[i]) != 0) {
            tomba->supportKind = 5;
            tomba->unk15C = 1;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            return 1;
        }
    }
    return 0;
}

void f_SetAreaSectionByPosition(void *arg0, s32 arg1) {
    s16 temp_a0;

    if (arg1 == 0) {
        if (g_GameState.pad1[2] != 0) {
            g_GameState.pad1[0] = 0xF;
            return;
        }
        g_GameState.pad1[0] = 1;
        return;
    }
    if ((u8) g_GameState.pad1[0] < 6U) {
        if (S16_AT(arg0, 0x2E) >= 0x55F1) {
            g_GameState.pad1[0] = 2;
            return;
        }
        g_GameState.pad1[0] = 3;
        return;
    }
    if ((u8) g_GameState.pad1[0] < 0x10U) {
        temp_a0 = S16_AT(arg0, 0x2E);
        if (temp_a0 < 0x2260) {
            g_GameState.pad1[0] = 0xD;
            return;
        }
        if (temp_a0 < 0x2E7C) {
            g_GameState.pad1[0] = 0xC;
            return;
        }
        g_GameState.pad1[0] = 0xB;
    }
}

void f_ClampTombaInInterior(Tomba *tomba)
{
    u8 *g = g_SceneState_u8Array;
    s32 h = *(u16 *)(g + 0xA);

    if (g[0xF] == 0xA && tomba->z >= 0x6218) {
        tomba->z = 0x6217;
    }
    if (!(tomba->airState & 1) && tomba->y >= (s16)h - tomba->bodyHeight) {
        tomba->y = h - tomba->bodyHeight;
        f_ApplyTombaSupportedContactState(tomba, h);
        tomba->onGround |= 0x80;
    }
}

/* Tests Tomba against each part of the actor until one touches. */
void f_ResolveTombaActorPartContacts(Actor *actor, Actor *other)
{
    s32 i;

    for (i = 0; i < other->partFrame - 1; i++) {
        if (f_PushActorOutsidePartCylinder(actor, other, ((void **)((u8 *)&other->parts[0]))[i]) != 0) {
            break;
        }
    }
}

/* Tests Tomba against each part of the actor until one touches. */
void f_ResolveTombaActorPartContacts2(Tomba *tomba, Actor *actor)
{
    s32 i;

    for (i = 0; i < actor->partFrame - 1; i++) {
        if (f_ResolveActorAgainstPartCylinderContact(tomba, actor, ((void **)((u8 *)&actor->parts[0]))[i]) != 0) {
            break;
        }
    }
}

void f_HandleAttackOnMultiPartObject(Actor *actor, Actor *other)
{
    s32 i;

    for (i = 0; i < other->partFrame - 1; i++) {
        if (f_TestActorAgainstPartCylinderOverlap(actor, other, ((void **)((u8 *)&other->parts[0]))[i]) != 0) {
            f_ApplyActiveColliderImpactResponse(actor, other, ((void **)((u8 *)&other->parts[0]))[i], 0);
            g_ActorLoopCount = 0;
            return;
        }
    }
}

void f_ResolveObjectContact(void *arg0, void *arg1) {
    u8 temp_a0;

    if ((f_ResolveTombaSolidCylinderContact() == 1) && (U8_AT(arg1, 0x5E) != 0)) {
        temp_a0 = U8_AT(arg0, 0x5F);
        if (((temp_a0 & 1) == U8_AT(arg0, 0x147)) && (U8_AT(arg0, 0x46) == 0xC6)) {
            U8_AT(arg1, 0x5F) = temp_a0;
            U8_AT(arg0, 0x5F) = (u8) (U8_AT(arg0, 0x5F) | 8);
        }
    }
}

void f_UpdateDonglinInteriorQuestObjectActor();
extern s32 g_UiPrimitiveCursor;
void f_HandleTombaHarmfulPartContact(Tomba *a0, S11130C *a1)
{
    if (a0->flags != 6) {
        f_ResolveTombaHarmfulPartContact(a0, a1, a1->xC0[D_801422B0[((u8 *)a1)[3]]]);
    }
}

void f_ResolveContactWithSelectedPart(Actor *a0, S11130C *a1)
{
    f_ResolveActorPartCylinderContactClass(a0, a1, a1->xC0[D_801422B0[((u8 *)a1)[3]]], 0);
}

void f_UpdateMoreBlueQuestPickup();
/* Hurts Tomba when Tomba touches the actor. */
void f_DamageTombaOnRadialContact(Tomba *a0, Actor *a1)
{
    if (f_ResolveTombaRadialContactAndSide(a0, a1)) {
        a0->hitAngle = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a0, a1, 1, 1);
    }
}

void f_TestFirstPartContact(Tomba *a0, Actor *a1)
{
    if (a0->flags != 6 && a0->interaction != 7) {
        f_ResolveTombaIcePartContact(a0, a1, AS_S32(a1->parts[0]));
    }
}

void f_AttachTombaToTwoPartPlatform(Tomba *tomba, u8 *b) {
    if (f_CheckTombaCircularPlatformContact2(tomba, b, PTR_AT(b, 0xC8)) != 0) {
        D_1F800080_u8Ptr = b;
        tomba->unk15C = 0;
        tomba->supportKind = 1;
        b[0x29] = 1;
    } else if (f_CheckTombaCircularPlatformContact2(tomba, b, PTR_AT(b, 0xCC)) != 0) {
        D_1F800080_u8Ptr = b;
        tomba->unk15C = 1;
        tomba->supportKind = 1;
        b[0x29] = 0x81;
    }
}

s32 f_PushLeafRideByAttack(u8 *a, u8 *b, u8 *c)
{
    s16 dx = U16_AT(a, 0x2E) - U16_AT(c, 0x2C);
    s16 dz = U16_AT(a, 0x36) - U16_AT(c, 0x34);
    s32 v;
    s32 t;

    if ((u16)SquareRoot0(dx * dx + dz * dz) > S16_AT(a, 0x80) + 0x244) {
        return 0;
    }
    t = (rsin(S16_AT(c, 8)) * dx) >> 12;
    if (S16_AT(a, 0x32) < (s16)(U16_AT(c, 0x30) - t - (U16_AT(a, 0x84) + 0x50))) {
        return 0;
    }
    if (S16_AT(b, 0x72) != 0) {
        return 1;
    }
    b[0x29] = 4;
    v = 0x800;
    if (a[0x5E] != 0) {
        v = 0x1200;
    }
    if (dz > 0) {
        S16_AT(b, 0x48) = -v;
    } else {
        S16_AT(b, 0x48) = v;
    }
    return 1;
}

s32 f_TestActorOffsetSphereContact(u8 *a, u8 *p, s16 r, s32 f)
{
    s32 t = f & 0x8000;
    s32 off = 0;
    s32 h = f & 0x7FFF;
    s16 dx;
    s16 dz;
    s32 d;

    if (!t) {
        off = 0xC8;
    }
    dx = *(u16 *)(a + 0x2E) - *(u16 *)(p + 0x2C);
    dz = *(u16 *)(a + 0x36) - (*(u16 *)(p + 0x34) + off);
    d = SquareRoot0(dx * dx + dz * dz);
    if ((u16)d > *(s16 *)(a + 0x80) + r) {
        return 0;
    }
    if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(p + 0x30)) + (*(u16 *)(a + 0x84) + h)) > *(s16 *)(a + 0x86) + h * 2) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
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
        g_ActorLoopCount = 0;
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

s32 f_TestModelPartContact(Tomba *tomba, Actor *actor) {
    return f_LandTombaOnPartCylinder(tomba, actor, AS_S32(actor->parts[0]));
}

void f_HandleTombaReboundObjectContact(Tomba *tomba, Actor *actor)
{
    u16 f = tomba->appearanceFlags;
    s32 r;

    if (f & 0x200) {
        return;
    }
    if (f & 0x8000) {
        f_ResolveTombaActorCylinderSupport(tomba, actor);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(actor, 8, 0x10, 0x20);
        return;
    }
    if (!(tomba->flags & 4)) {
        s32 temp_s0 = (s32) (rcos(g_ContactAngle) * (tomba->radius + actor->radius)) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle) * (tomba->radius + actor->radius);
        tomba->x = (s16) (actor->x + temp_s0);
        tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
    }
}

void f_HandleTombaObjectContactByState(Tomba *tomba, Actor *actor)
{
    if (tomba->flags != 6 && !(tomba->appearanceFlags & 0x200)) {
        if (actor->behaviour == 0) {
            if (f_TestActorCylinderOverlap(tomba, actor) != 0 && tomba->state == 1 && tomba->subState != 0x13) {
                s32 v = g_ContactAngle;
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

s32 f_TestModelPartContact_80111988(Tomba *tomba, Actor *actor) {
    return f_PushTombaOutOfPartCylinder(tomba, actor, AS_S32(actor->parts[0]));
}

void f_HandleTombaBiteableObjectContact(Tomba *tomba, Actor *actor) {
    s32 r;
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (tomba->appearanceFlags & 0x8000) {
        f_ResolveTombaActorCylinderSupport(tomba, actor);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        return;
    }
    if (actor->flags & 8) {
        actor->hitAngle = 1;
        actor->flags = 4;
        return;
    }
    if (tomba->unk144 == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(actor, 7, 0x10, 0x20);
        tomba->directionInput = 2;
        f_BeginScriptedInteractionAudio(1, 3);
    }
}

void f_RemoveObjectOnActiveContact(Actor *a0, Actor *a1)
{
    if (f_ResolveActiveColliderActorContact(a0, a1, 0) && g_EventPotatoBugEatsLeaves != 0xFF) {
        a1->flags = 4;
    }
}

void f_HurtTombaOrReboundEnemy(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);

    if (r >= 0) {
        if (tomba->unk144 == 1 && r < 2) {
            f_StartActorImpactOrTombaRebound(actor, 1, 3, 0x1C);
            return;
        }
        tomba->hitAngle = *(s32 *)0x1F80009C >> 4;
        f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
    }
}

void f_ResolveTombaActorImpactContact(Tomba *a0, Actor *a1)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a0, a1, 1);

    if (r >= 0) {
        f_ResolveTombaActorImpactResponse(a0, a1, r, 1);
    }
}

void f_HandleTombaGrabbedByGhost(Tomba *tomba, Actor *actor)
{
    if (!(tomba->appearanceFlags & 0x200) && tomba->interaction == 0 && tomba->unk144 < 2 && !(tomba->flags & 6) && g_ScriptedInteractionMode == 0
        && f_TestActorCylinderOverlap(tomba, actor) != 0) {
        if (tomba->health < 2) {
            tomba->hitAngle = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(tomba, actor, 1, 1);
        } else {
            actor->onGround = 1;
            actor->flags = 2;
            tomba->flags = 6;
            tomba->subState = 0x18;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        g_ActorLoopCount = 0;
    }
}

void f_HandleAttackByWeaponElement(Actor *actor, Actor *other)
{
    s32 k;

    if (other->behaviour == 0) {
        k = D_80142288[actor->variant];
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
        if (actor->behaviour != 0) {
            k |= 8;
        }
        if ((k & 7) == 4 && f_TestActorCylinderOverlap(actor, other) != 0) {
            f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
            g_ActorLoopCount = 0;
        }
    } else {
        if (f_TestActorCylinderOverlap(actor, other) != 0 && !(f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1) & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

s32 f_TestActorPartCylinderOverlap(u8 *a, u8 *c, s16 r, s16 h)
{
    s16 dx, dz;
    u16 d;
    s16 dy, hh;

    dx = *(u16 *)(a + 0x2E) - *(u16 *)(c + 0x2C);
    dz = *(u16 *)(a + 0x36) - *(u16 *)(c + 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (d > *(s16 *)(a + 0x80) + r) {
        return 0;
    }
    dy = *(u16 *)(a + 0x32) - *(u16 *)(c + 0x30);
    hh = *(u16 *)(a + 0x84) + h;
    if ((u16)(dy + hh) > *(s16 *)(a + 0x86) + h * 2) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}

typedef struct {
    s16 pad0;
    s16 a;
    s16 pad4;
    s16 b;
    s16 pad8;
    s16 c;
} S13AE38;
extern u8 *D_8014CE6C_u8Ptr;
extern u16 D_8014CE68;
void f_AttachTombaToCircularPlatform(Tomba *a0, u8 *a1)
{
    if (a1[0x5E] == 0 && f_CheckTombaCircularPlatformContact(a0, a1, *(s32 *)(a1 + 0xC0))) {
        D_1F800080_u8Ptr = a1;
        a0->supportKind = 0xB;
        a0->unk15C = 0;
        a1[0x29] = 1;
    }
}

extern s8 g_ActorLoopCount_u8[];
void f_HandleAttackWithKnockback(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap() != 0) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x81) & 0x80) {
            actor->hitAngle = 2;
            other->flags = 2;
        }
        other->hitAngle = 1;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

s32 f_TestModelPartContact_80111FA4(Tomba *tomba, Actor *actor) {
    return f_LandTombaOnRotatedPart(tomba, actor, AS_S32(actor->parts[0]));
}

/* Adapts the rotated circular-contact test to Tomba's support system and records the resulting support class
 * on successful contact. */
void f_ResolveTombaRotatedCircularSupportContact(Tomba *tomba, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(tomba, b, *(void **)(b + 0xC0)) != 0) {
        tomba->supportKind = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

s32 f_ResolveActorPairBlockingContact(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 2) & 0x80) {
        actor->hitAngle = 2;
    }
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

s32 f_ResolveActorPairBlockingContact2(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1) & 0x80) {
        actor->hitAngle = 2;
    }
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

s32 f_ResolveActorPairBlockingContact3(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap(actor, other) == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x801) & 0x80) {
        actor->hitAngle = 2;
    }
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

s32 f_BlockAttackAndTriggerObject(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap() == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1) & 0x80) {
        actor->hitAngle = 2;
    }
    other->flags = 2;
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

void f_DispatchContactsForPlayerActors(void) {
    u8 **list = g_ActorListC;
    Actor *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a->flags & 2)) {
            switch (a->variant) {
            case 1:
                if (a->subtype != 1) {
                    break;
                }
            case 0:
            case 4:
                f_DispatchTombaObjectContacts(a);
                break;
            }
        }
    }
}

extern u8 g_EventMoreBlueForThePicture;
void f_HandleAttackOnTwoPartObject(Actor *a0, Actor *a1)
{
    if (f_ResolveActorPartCylinderContactClass(a0, a1, AS_S32(a1->parts[2]), 0) || f_ResolveActorPartCylinderContactClass(a0, a1, AS_S32(a1->parts[3]), 0)) {
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void f_HandleAttackAndDefeatObject(Actor *actor, Actor *other) {
    if (f_TestActorCylinderOverlap() != 0) {
        if (f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x80) & 0x80) {
            actor->hitAngle = 2;
            other->flags = 2;
            other->state = 2;
            other->subState = 6;
            other->step = 0;
        }
        other->hitAngle = 1;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

extern s16 g_WaterHeight;
extern u16 g_FrameCounter_u16;
/* Updates Tomba's water-surface movement, buoyancy, splash cadence, sound, and surface effects in Donglin
 * Forest. The routine is a structural homolog of the reviewed A00 water-surface controller. */
void f_UpdateDonglinTombaWaterSurfaceMotion(Tomba *tomba, s32 arg1)
{
    s16 sp[8];
    s16 d;
    s16 t;

    s32 k;

    /* not while he jumps */
    if (tomba->airState & 1) {
        return;
    }
    d = -0x14;
    /* d = how high he floats */
    if (AS_S16(tomba->appearanceFlags) < 0) {
        d = -0xA;
    }
    switch (tomba->subStep) {
    case 0: /* into the water: the faster he falls the deeper he goes */
        f_ApplyTombaStatusCommand(tomba, 2);
        t = AS_U16(tomba->velY) - 0x3200;
        if (t < 0) {
            tomba->unk50 = 0x1400;
        } else {
            if (t > 0xC00) {
                t = 0xC00;
            }
            tomba->unk50 = t / 2 + 0x1400;
        }
        tomba->subStep++;
    case 1: /* going down */
        POS_Y(tomba) += tomba->unk50 << 8;
        t = AS_U16(tomba->unk50) - 0x180;
        tomba->unk50 = t;
        if (t <= 0) {
            tomba->subStep++;
        }
        break;
    case 2: /* splash, by area */
        if (g_GameState.area == 0) {
            k = 0x10E;
        } else if (g_GameState.area == 6) {
            k = 0x70E;
        } else if (g_GameState.area == 0xE) {
            k = 0xF0D;
        } else {
            goto s2;
        }
        f_SpawnFlaggedTransientEffectAtFixedPosition(k, POS(tomba), -0xA);
    s2:
        tomba->subStep++;
    case 3: /* going up */
    case 4:
        POS_Y(tomba) -= tomba->unk50 << 8;
        if (tomba->subStep == 3) {
            AS_U16(tomba->unk50) += 0x180;
        } else {
            AS_U16(tomba->unk50) += 0x80;
        }
        if (tomba->unk50 >= 0x1000) {
            tomba->unk50 = 0x1000;
        }
        /* at the surface */
        if (g_WaterHeight + d >= tomba->y) {
            tomba->y = *(u16 *)&g_WaterHeight;
            if (g_GameState.area == 0) {
                f_SpawnTransientEffectAtFixedPosition(0x10D, POS(tomba), -0xA);
            } else if (g_GameState.area == 6) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, POS(tomba), -0xA);
            } else if (g_GameState.area == 0xE) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, POS(tomba), -0xA);
            }
            AS_U16(tomba->y) += d;
            if (tomba->supportState == 0 && !(tomba->directionInput & 2)) {
                tomba->subStep = 6;
            } else {
                tomba->subStep = 5;
            }
            tomba->unk50 = 0;
        }
        break;
    case 5: /* a small sway while he swims */
        POS_Y(tomba) += tomba->unk50 << 8;
        t = AS_U16(tomba->unk50) + 0x80;
        tomba->unk50 = t;
        if (t >= 0x600) {
            tomba->unk50 = 0;
            tomba->subStep--;
        }
        break;
    case 6: /* still */
        if (g_WaterHeight + d < tomba->y) {
            POS_Y(tomba) -= tomba->unk50 << 8;
            t = AS_U16(tomba->unk50) + 0x100;
            tomba->unk50 = t;
            if (t >= 0x1000) {
                tomba->unk50 = 0x1000;
            }
            if (g_WaterHeight + d >= tomba->y) {
                tomba->y = *(u16 *)&g_WaterHeight;
                if (g_GameState.area == 0) {
                    f_SpawnTransientEffectAtFixedPosition(0x10D, POS(tomba), -0xA);
                } else if (g_GameState.area == 6) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, POS(tomba), -0xA);
                } else if (g_GameState.area == 0xE) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, POS(tomba), -0xA);
                }
                tomba->unk50 = 0;
                AS_U16(tomba->y) += d;
            }
        } else if (tomba->supportState != 0 || (tomba->directionInput & 2)) {
            tomba->subStep = 5;
        }
        if (arg1 != 0) {
            arg1 = 7;
        } else {
            arg1 = 3;
        }
        /* ripples behind him */
        if (!(g_FrameCounter_u16 & arg1)) {
            sp[1] = AS_U16(tomba->x) + ((rcos(tomba->rotY + 0x800) * 100) >> 12);
            sp[3] = *(u16 *)&g_WaterHeight + 0x1E;
            sp[5] = AS_U16(tomba->z) - ((rsin(tomba->rotY + 0x800) * 100) >> 12);
            f_SpawnTransientEffectAtFixedPosition(8, sp, -0x50);
        }
        break;
    }
    /* unk148 = his head is under the water */
    if (g_WaterHeight + tomba->bodyHeight / 2 < tomba->y) {
        tomba->unk148 = 1;
    } else {
        tomba->unk148 = 0;
    }
}

extern u16 g_ButtonsPressedThisFrame;
extern u16 g_DashButton;
extern u16 g_GroundFlags;
extern u16 D_1F8001A8;
/* Runs Donglin Forest's swimming action state machine: animation, directional input, dash timing, swim
 * velocity, water-surface motion, and exits back to ordinary movement. */
void f_UpdateDonglinTombaSwimming(u8 *a) {
    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0: /* start */
        a[0x16A] = 0;
        S16_AT(a, 0x50) = 0;
        a[0x17B] = 1;
        S16_AT(a, 0x58) = 0;
        a[0x145] = 0;
        f_ClearTombaInteractionState(a);
        a[0x181] = 1;
        a[0x146] = 0;
        a[7] = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDC, 4);
    case 1: /* still, or in one direction only by the current */
        f_ReadTombaDirectionalInput(a, 1);
        if (!(a[0x14A] & 2)) {
            a[6]++;
        } else if (a[0x149] & 2) {
            f_SetTombaAnimationIfChanged(a, 0xDD, 6);
        }
        f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_UpdateDonglinTombaWaterSurfaceMotion(a, 0);
        f_ProcessTombaActionAndJumpInput(a);
        S16_AT(a, 0x16C) = 0;
        S16_AT(a, 0x6A) = 0;
        /* The ground below him, for whoever asks. */
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
        }
        break;
    case 2: /* swimming; a dash gives a stroke */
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
        f_UpdateDonglinTombaWaterSurfaceMotion(a, 0);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_ProcessTombaActionAndJumpInput(a);
        S16_AT(a, 0x16C) = 0;
        S16_AT(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 15) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    case 3: /* stroke: each press within 8 frames makes him faster */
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
        f_UpdateDonglinTombaWaterSurfaceMotion(a, 1);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_ProcessTombaActionAndJumpInput(a);
        S16_AT(a, 0x16C) = 0;
        S16_AT(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    }
}

typedef struct { u8 pad[0x58]; s16 h58; u8 pad2[0x140 - 0x5A]; s16 h140; s16 h142; } TS;
extern u8 g_AreaSection;
extern u8 *g_CurrentCooperativeWorker;
void f_InitializeForestTomba(Tomba *tomba) {
    u8 *g;
    u8 *e;
    s32 k;

    f_SpawnTombaMovementHintController(tomba);
    tomba->active = 1;
    g = (u8 *)g_SceneState;
    if (g[0xE] != 0) {
        if (g[0xF] == 9) {
            g[0x17] = tomba->facing << 4;
            ((TS *)tomba)->h140 = 0xE00;
            ((TS *)tomba)->h142 = 0;
            ((TS *)tomba)->h58 = 0;
            S16_AT(g_CurrentCooperativeWorker, 0x4C) = 3;
            S16_AT(g_CurrentCooperativeWorker, 0x4E) = 1;
            f_ApplyTombaFacingYaw(tomba);
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_StopVoicePlayback();
            f_EnterWeaponlessInterior();
            goto end;
        }
        if (g[0xF] == 4) {
            g[0x10] = 2;
            g[0x17] = tomba->facing << 4;
            ((TS *)tomba)->h140 = 0x400;
            ((TS *)tomba)->h142 = 0;
            ((TS *)tomba)->h58 = 0;
            S16_AT(g_CurrentCooperativeWorker, 0x4C) = 3;
            S16_AT(g_CurrentCooperativeWorker, 0x4E) = 1;
            f_ApplyTombaFacingYaw(tomba);
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_StopVoicePlayback();
            f_EnterWeaponlessInterior();
            g_AreaSection = 0x13;
            goto end;
        }
    }
    e = (u8 *)&g_GameState;
    k = e[1];
    if (k == 0) {
        g_ScriptedInteractionMode = 2;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
    } else if (k == 2 && e[0x1BB] != 0) {
        g_ScriptedInteractionMode = k;
    }
    f_UpdateTombaMovementOrientation(tomba);
    tomba->targetYaw = 0;
    tomba->rotZ = 0;
    f_ResetTombaControlState(tomba);
    f_ApplyTombaFacingYaw(tomba);
    f_SetTombaAnimationIfChanged(tomba, 2, 0);
end:
    f_SpawnLinkedActorShadow(tomba);
}

void f_UpdateTombaSlideJump(Tomba *tomba) {
    s16 h;

    switch (tomba->step) {
    case 0:
        f_ClearTombaInteractionState(tomba);
        tomba->airState = 0;
        tomba->supportState = 0;
        tomba->velY = 0;
        f_SelectTombaContactAnimation6AOr6C(tomba, 2, 0);
        tomba->onGround = 0;
        tomba->timer2 = 0;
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
    case 1:
        if (tomba->onGround == 0 && tomba->swimming == 0) {
            h = tomba->speed / 2;
            tomba->timer2++;
            POS_X(tomba) += tomba->velX * h;
            POS_Z(tomba) += tomba->velZ * h;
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
        if (tomba->onGround & 0x80) {
            if (tomba->unk144 < 2) {
                tomba->unk144 = 0;
            }
            f_PlayTombaTerrainContactSound(tomba);
            tomba->contactAction = 0;
            tomba->unk177 = 0;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            f_ResetTombaControlState(tomba);
        } else if (tomba->timer2 >= 5) {
            tomba->speed = tomba->speed / 2;
            f_DetachTombaFromSupport(tomba, 0);
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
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
extern u16 g_JumpButton_u16;
extern u16 g_AttackButton_u16;
extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton_s16;
extern s16 g_BackwardButton_s16;
void f_SwingTombaAroundVineEnd(Tomba *tomba)
{
    u8 k;
    s32 m;

    tomba->unk177 |= 1;
    S16_AT(tomba, 0x154) -= 0x20;
    if (S16_AT(tomba, 0x154) < 0x20) {
        S16_AT(tomba, 0x154) = 0x20;
    }
    U16_AT(tomba, 0x42) += U16_AT(tomba, 0x154);
    m = tomba->facing;
    if (tomba->unk15C == m) {
        AS_U16(tomba->supportY) -= U16_AT(tomba, 0x154);
        tomba->rotY = AS_U16(tomba->planeYaw) + 0x800;
    } else {
        AS_U16(tomba->supportY) += U16_AT(tomba, 0x154);
    }
    if (S16_AT(tomba, 0x42) > 0x400) {
        if (g_ButtonsPressedThisFrame & g_JumpButton_u16) {
            tomba->behaviour |= 1;
        }
        if (!(tomba->statusFlags & 7) && (g_ButtonsPressedThisFrame & g_AttackButton_u16)) {
            tomba->behaviour |= 2;
        }
    }
    if (S16_AT(tomba, 0x42) > 0x800) {
        tomba->unk177 = 0;
        if (tomba->facing == 0) {
            tomba->facing = 1;
            tomba->moveSide = 3;
            tomba->directionInput = 3;
            tomba->supportY = 0;
            tomba->rotY = AS_U16(tomba->planeYaw) + 0x800;
        } else {
            tomba->moveSide = 2;
            tomba->directionInput = 2;
            tomba->facing = 0;
            tomba->supportY = 0x800;
            tomba->rotY = AS_U16(tomba->planeYaw);
        }
        if (tomba->health <= 0 || ((k = tomba->flags) & 2)) {
            S16_AT(tomba, 0x42) = 0;
            tomba->subStep = 2;
            tomba->flags &= 3;
        } else if (tomba->behaviour & 1) {
            tomba->flags = k & 3;
            tomba->behaviour = 0;
            f_StartTombaInteractionReleaseJump(tomba);
        } else if (tomba->behaviour & 2) {
            tomba->flags = k & 3;
            tomba->behaviour = 0;
            f_StartTombaHangingAttack(tomba);
        } else {
            S16_AT(tomba, 0x154) = 0;
            S16_AT(tomba, 0x42) = 0;
            if ((g_ButtonsHeld & g_ForwardButton_s16) && tomba->facing == 0) {
                tomba->subStep = 0;
            } else if ((g_ButtonsHeld & g_BackwardButton_s16) && tomba->facing == 1) {
                tomba->subStep = 0;
            } else {
                tomba->subStep = 2;
                tomba->flags &= 3;
            }
        }
    }
}

extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void f_UpdateTombaClingOrientation1Input(u8 *a, u8 *b)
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

typedef struct { s16 x, y, z, pad; } ClingSVec;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } ClingMat;
extern ClingSVec g_ScratchVectorA_ClingSVec;
extern ClingSVec g_ScratchVectorB;
extern ClingMat g_ScratchMatrix0_ClingMat;
extern ClingMat g_ScratchMatrix2_ClingMat;
/* f_SwingTombaAroundVineStart, inlined */
static inline void inl_80114654(Tomba *tomba)
{
    tomba->unk177 |= 1;
    tomba->supportTurnSpeed += 0x20;
    if (tomba->supportTurnSpeed > 0x200) {
        tomba->supportTurnSpeed = 0x200;
    }
    tomba->timer2 += tomba->supportTurnSpeed;
    if ((tomba->facing ^ tomba->unk15C) == 0) {
        tomba->supportY -= tomba->supportTurnSpeed;
        tomba->rotY = tomba->planeYaw + 0x800;
    } else {
        tomba->supportY += tomba->supportTurnSpeed;
    }
    if (tomba->timer2 > 0x400) {
        f_PlaySoundEffect(0x1B, 0, 0);
        D_800BF840 = 0x88;
        tomba->subStep++;
    }
}
/* Tomba holding on to something round (f = which kind of hold, 0 = this one): a[7] = the step; kind 0x3C is
 * the one that turns, and has its own versions. Then he is put in his place on it. */
void f_UpdateTombaClingToVine(u8 *a, u8 *b, s32 f)
{
    u8 *p;
    s16 ang;

    a[0x160] = 1;
    if (f == 0) {
        /* climbing round it */
        switch (a[7]) {
        case 0:
            if (b[2] == 0x3C) {
                inl_80114654(a);
            } else {
                f_AccelerateTombaClingTurn(a);
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 1:
            if (b[2] == 0x3C) {
                f_SwingTombaAroundVineEnd(a);
            } else {
                f_DecelerateTombaClingTurn(a);
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 2: /* stop */
            if (b[2] == 0x3C) {
                if (a[0x147] == 0) {
                    S16_AT(a, 0x14E) = 0x800;
                } else {
                    S16_AT(a, 0x14E) = 0;
                }
            }
            a[0x5E] = 0;
            S16_AT(a, 0x42) = 0;
            f_SetTombaAnimationIfChanged(a, 0x31, 4);
            S16_AT(a, 0x40) = 0x5A;
            a[7]++;
        case 3: /* still: after a while he looks round */
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x5A;
                a[7]++;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x30, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x2E, 0);
                }
            }
            /* it is moving: another animation */
            if (b[0x5E] == 1) {
                a[7] = 5;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x32, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x2D, 0);
                }
            } else {
                f_UpdateTombaClingOrientation1Input(a, b);
                f_AdvanceActorSkeletalAnimation(a);
            }
            break;
        case 4: /* looking round */
            if (--S16_AT(a, 0x40) == 0) {
                a[7]--;
                if (S16_AT(a, 0x42) < 8) {
                    S16_AT(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                S16_AT(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            f_UpdateTombaClingOrientation1Input(a, b);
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
            f_UpdateTombaClingOrientation1Input(a, b);
            break;
        case 6: /* which way to go round */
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
    /* his place on the one that turns: by its matrix */
    if (b[2] == 0x3C) {
        if (*(s32 *)(a + 0x158) != 0) {
            if (a[0x177] != 0 || a[0x147] != 0) {
                ang = -S16_AT(p, 0xC);
            } else {
                ang = S16_AT(p, 0xC);
            }
            S16_AT(a, 0x58) = ang;
            g_ScratchVectorB.x = S16_AT(a, 0x152);
            g_ScratchVectorB.y = S16_AT(a, 0x156);
            g_ScratchVectorB.z = 0;
            g_ScratchVectorA_ClingSVec.x = 0;
            g_ScratchVectorA_ClingSVec.y = S16_AT(a, 0x14E);
            g_ScratchVectorA_ClingSVec.z = 0;
            RotMatrix_gte(&g_ScratchVectorA_ClingSVec, &g_ScratchMatrix0_ClingMat);
            MulMatrix0(p + 0x18, &g_ScratchMatrix0_ClingMat, &g_ScratchMatrix2_ClingMat);
            ApplyMatrix(&g_ScratchMatrix2_ClingMat, &g_ScratchVectorB, g_ScratchMatrix2_ClingMat.t);
            S16_AT(a, 0x2E) = S16_AT(p, 0x2C) + g_ScratchMatrix2_ClingMat.t[0];
            S16_AT(a, 0x32) = S16_AT(p, 0x30) + g_ScratchMatrix2_ClingMat.t[1];
            S16_AT(a, 0x36) = S16_AT(p, 0x34) + g_ScratchMatrix2_ClingMat.t[2];
        }
    } else {
        /* the others: by angle and distance */
        if (*(s32 *)(a + 0x158) != 0) {
            ang = S16_AT(a, 0x56) + 0x800;
            S16_AT(a, 0x2E) = S16_AT(p, 0x2C) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
            S16_AT(a, 0x36) = S16_AT(p, 0x34) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
        }
        S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
    }
}

/* Reconstructs Tomba's world position from an attached support actor's pitch, origin, and local offsets. The
 * implementation is byte-identical to the reviewed A00 helper. */
void f_UpdateDonglinTombaAttachedActorTransform(void *arg0, void *arg1) {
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

extern u8 g_Camera_u8Array[];
/* Updates Tomba climbing in this area. */
void f_UpdateTombaVerticalClimb(Tomba *tomba) {
    s32 k;

    switch (tomba->step) {
    case 0:
        f_ResetTombaControlState(tomba);
        f_SetTombaAnimationIfChanged(tomba, 0x40, 0);
        tomba->subStep = 0;
        tomba->step++;
    case 1:
        if (g_ButtonsHeld & PAD_UP) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(5, 3, -0x3C);
            }
            k = 0;
            f_SetTombaAnimationIfChanged(tomba, 0x41, 0);
            f_AdvanceActorSkeletalAnimation(tomba);
        } else if (g_ButtonsHeld & PAD_DOWN) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(5, -2, -0x3C);
            }
            k = 1;
            f_SetTombaAnimationIfChanged(tomba, 0x42, 0);
            f_AdvanceActorSkeletalAnimation(tomba);
        } else {
            f_AdvanceActorSkeletalAnimation(tomba);
            f_SetTombaAnimationIfChanged(tomba, 0x40, 4);
            k = 2;
        }
        if (f_UpdateTombaVerticalClimbTraversal(tomba, k) != 0 && f_IsJumpButtonPressed() != 0) {
            tomba->subState = 4;
            tomba->step = 2;
            tomba->supportKind = 0;
            AS_S32(tomba->supportTarget) = 0;
            tomba->subStep = 0;
            tomba->rotZ = 0;
            tomba->timer = 8;
            f_PlaySoundEffect(0x1D, 0, 0);
            f_ReadTombaDirectionalInput(tomba, 0);
            tomba->moveSide = (tomba->directionInput & 1) + 2;
            f_SetTombaAnimationIfChanged(tomba, 0x14, 0);
        }
        {
            u8 *cam = (u8 *)&g_Camera_u8Array;
            s16 d = *(s16 *)(cam + 0x12) - *(s16 *)(cam + 6);
            if (d > 0) {
                if (d >= 0x7D0) {
                    *(s16 *)(cam + 6) += d - 0x7D0;
                }
            } else if (d < -0x258) {
                *(s16 *)(cam + 6) += d + 0x258;
            }
        }
        break;
    }
}

typedef struct { s16 p0, x, p1, y, p2, z; } FV;
extern u16 g_WaterHeight_u16;
extern s16 g_GroundHeight_s16;
s32 f_SpawnTerrainSplash(Actor *actor, u8 *b) {
    FV v;

    switch ((U16_AT(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v.x = actor->x;
        v.y = g_WaterHeight_u16;
        v.z = actor->z;
        if (b[0x145] != 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, &v, -0xA);
            v.y += 0x50;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x709, &v, -0xA);
            f_PlaySoundEffect(7, 0, 0);
            return 2;
        }
        f_SpawnFlaggedTransientEffectAtFixedPosition(8, &v, -0x50);
        return 1;
    case 2:
        if (f_QueryActorTerrainSurface(actor, actor->y) != 0) {
            if (S16_AT(b, 0x32) + S16_AT(b, 0x84) - g_GroundHeight_s16 < 0x15) {
                return 4;
            }
            v.x = actor->x;
            v.y = g_GroundHeight_s16;
            v.z = actor->z;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, &v, -0xA);
            if ((s16)__builtin_abs(S16_AT(b, 0x44)) > 0x1000) {
                v.x = actor->x;
                v.y = g_GroundHeight_s16;
                v.z = actor->z;
                f_SpawnFlaggedTransientEffectAtFixedPosition(8, &v, -0x50);
            }
            return 3;
        }
        break;
    case 8:
        if (g_ScriptedInteractionMode != 0) {
            return 0;
        }
        if (actor->hitAngle != 0) {
            return 0;
        }
        if (__builtin_abs(S16_AT(b, 0x44)) < 0xC11) {
            return 0;
        }
        if (rand() & 0xF) {
            return 0;
        }
        if (b[0x61] != 0) {
            return 0;
        }
        v.x = U16_AT(b, 0x2E);
        v.y = U16_AT(b, 0x32) + U16_AT(b, 0x62);
        v.z = U16_AT(b, 0x36);
        f_SpawnDonglinSnowFireflyActor(&v, 2, 0);
        actor->hitAngle = 0xB4;
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_801422B4[];
void f_UpdateTerrainSplashWorker(u8 *a, u8 *p) {
    s16 v[6];
    s32 r;
    s16 d;

    if (a[0x2B] != 0) {
        a[0x2B]--;
    }
    switch (a[5]) {
    case 0:
        if (p[0x181] != 0 && a[0x5F] != 0) {
            break;
        }
        a[0x5F] = p[0x181];
        r = f_SpawnTerrainSplash(a, p);
        if (r == 0) {
            break;
        }
        a[5] = r;
        if (r == 2) {
            S16_AT(a, 0xE) = 0xA;
            break;
        }
        d = __builtin_abs(S16_AT(p, 0x44));
        if (d > 0x3800) {
            d = 0x3800;
        }
        S16_AT(a, 0xE) = D_801422B4[d >> 11];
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
        if (__builtin_abs(S16_AT(p, 0x44)) > 0x800) {
            goto zero;
        }
        if (p[0x145] != 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (--S16_AT(a, 0xE) != 0) {
            break;
        }
    case 4:
    zero:
        a[5] = 0;
        break;
    }
    switch (a[7]) {
    case 0:
        if (D_1F800253 == 1) {
            D_1F800253 = 0;
            a[7]++;
            v[1] = S16_AT(p, 0x2E);
            v[3] = U16_AT(p, 0x32) - (U16_AT(p, 0x86) - U16_AT(p, 0x84));
            v[5] = S16_AT(p, 0x36);
            f_SpawnDriftingSprites((u8 *)v, 0);
            a[0x46] = 0x3C;
        }
        break;
    case 1:
        if (--a[0x46] == 0) {
            a[7]--;
        }
        break;
    }
}

void f_UpdateTombaWaterHazard(Tomba *tomba) {
    u8 temp_v1;

    temp_v1 = tomba->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        tomba->supportState = 0;
        f_ResetTombaControlState(tomba);
        f_ClearTombaInteractionState(tomba);
        tomba->step = (u8) (tomba->step + 1);
        f_SetTombaAnimationIfChanged(tomba, 0x57, 4);
        f_ApplyTombaHazardDamageAndResetStatus(tomba);
        tomba->recoveryTimer = 0x5A;
        tomba->renderMode = (u8) (tomba->renderMode | 0x82);
        return;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        return;
    case 2:
        tomba->flags = 3;
        tomba->recoveryTimer = 0x14;
        f_ResolveTombaGroundTerrainContact(tomba);
        if (tomba->onGround == 0) {
            f_DetachTombaFromSupport(tomba, 0);
            return;
        }
        tomba->subState = 0;
        tomba->step = 0U;
        tomba->subStep = 0;
        return;
    }
}

void f_UpdateDonglinTombaSwimmingWrapper(void) {
    ((void (*)())f_UpdateDonglinTombaSwimming)();
}

void f_UpdateTombaAirborneWaterMotion(Tomba *tomba, void *b)
{
    f_AdvanceTombaAlongMovementVector(tomba, 1);
    f_UpdateDonglinTombaWaterSurfaceMotion(tomba, b);
    f_UpdateTombaMovementOrientation(tomba);
}

void f_SwingTombaAroundVineStart(u8 *a)
{
    a[0x177] |= 1;
    *(s16 *)(a + 0x154) += 0x20;
    if (*(s16 *)(a + 0x154) > 0x200) {
        *(s16 *)(a + 0x154) = 0x200;
    }
    *(u16 *)(a + 0x42) += *(u16 *)(a + 0x154);
    if ((a[0x147] ^ a[0x15C]) == 0) {
        *(u16 *)(a + 0x14E) -= *(u16 *)(a + 0x154);
        *(u16 *)(a + 0x56) = *(u16 *)(a + 0x140) + 0x800;
    } else {
        *(u16 *)(a + 0x14E) += *(u16 *)(a + 0x154);
    }
    if (*(s16 *)(a + 0x42) > 0x400) {
        f_PlaySoundEffect(0x1B, 0, 0);
        D_800BF840 = 0x88;
        a[7]++;
    }
}

/* Updates Tomba hanging on an actor of this area. */
void f_UpdateTombaClingAttachment(Tomba *a0, s32 a1)
{
    u8 *q = a0->supportTarget;

    if (q[0xC] == 4 && (q[2] == 0 || q[2] == 0x3C)) {
        f_UpdateTombaClingToVine(a0, q, a1);
    }
}

/* Updates Tomba on a moving support of this area. */
s32 f_UpdateTombaSupportAttachment(Tomba *tomba)
{
    u8 *b = tomba->supportTarget;

    if (b[0xC] != 4) {
        return 0;
    }
    if (b[2] != 0x3B) {
        return 0;
    }
    return f_UpdateTombaPulledSupportHang(tomba, b);
}

extern u16 g_GroundHeight;
void f_SpawnWaterEntryEffectsAtActor(u8 *a)
{
    s16 v[6];

    v[1] = *(u16 *)(a + 0x2E);
    v[3] = g_GroundHeight;
    v[5] = *(u16 *)(a + 0x36);
    f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, v, -10);
    v[3] += 0x50;
    f_SpawnFlaggedTransientEffectAtFixedPosition(0x709, v, -10);
    f_PlaySoundEffect(7, 0, 0);
}

extern u8 g_CameraState_mode_u8;
extern u8 D_1F80019C;
extern u16 D_1F800210;
void f_RunResourceChunkLoadWorker(void);
/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    g_CameraState_mode_u8 = 0x80;
    f_ResetTombaControlState(tomba);
    g = g_SceneState_u8Array;
    g[0xE] = 1;
    D_1F800184 = 0;
    tomba->subState = 0x24;
    tomba->step = 0;
    switch (g[0xF]) {
    case 0:
    case 9:
        tomba->forcedOrientation = 8;
        D_1F800210 = tomba->planeYaw;
        break;
    case 1:
        tomba->forcedOrientation = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_RunResourceChunkLoadWorker, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        tomba->z = 0x1CE8;
        tomba->step = 8;
        tomba->forcedOrientation = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_RunResourceChunkLoadWorker, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 4:
        tomba->zone = 0x13;
        tomba->forcedOrientation = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_RunResourceChunkLoadWorker, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    case 6:
        tomba->forcedOrientation = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_RunResourceChunkLoadWorker, 0x1E, 0, 3);
        D_1F80019C = 0;
        break;
    case 8:
        tomba->forcedOrientation = 8;
        D_1F80019C = 3;
        D_1F800210 = tomba->planeYaw;
        f_StartCooperativeWorker(f_RunResourceChunkLoadWorker, 0x16, 0, 3);
        D_1F80019C = 0;
        break;
    case 10:
        tomba->step = 5;
        tomba->forcedOrientation = 8;
        D_1F80019C = 3;
        D_1F800210 = tomba->planeYaw;
        f_StartCooperativeWorker(f_RunResourceChunkLoadWorker, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    default:
        tomba->forcedOrientation = 0;
        break;
    }
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

typedef struct { s16 l0, x, l1, y, l2, z; } V3Hi;
void f_UpdateForestEntranceCamera(u8 *c, u8 *a)
{
    V3Hi v;
    u8 *d;

    S16_AT(c, 0x26) = 0xFA;
    d = g_Camera_u8Array;
    S16_AT(d, 0x1E) = -0x960;
    switch (c[3]) {
    case 0:
        c[3] = 1;
        if (a[0x2A] == 1) {
            S16_AT(d, 0x2) = 0x6FEA;
            S16_AT(d, 0x6) = -0x8F9;
            S16_AT(d, 0xA) = 0x4AC9;
        }
    case 1:
        c[0x64] &= 0x7F;
        if (a[0x2A] == 1) {
            if (S16_AT(a, 0x36) > 0x4E20) {
                c[0x64] |= 0x80;
                S16_AT(c, 0xA) = S16_AT(a, 0x2E);
                S16_AT(c, 0xE) = S16_AT(a, 0x32);
                S16_AT(c, 0x12) = S16_AT(a, 0x36);
                f_ApproachCameraPositionAndRebuildView(c, c + 8);
                v.x = 0x6FEA;
                v.y = -0x8F9;
                v.z = 0x4AC9;
                f_ApproachFixedPosition3D(g_Camera_u8Array, &v, 0xE0);
            } else if (S16_AT(a, 0x2E) > 0x64C8) {
                S16_AT(c, 0x26) = 0;
            }
        } else {
            c[3]++;
        }
        break;
    case 2:
        c[0x72] = 0;
        switch (a[0x2A]) {
        case 1:
            c[3]--;
            break;
        case 2:
            if (S16_AT(a, 0x32) < -0x1C20 && S16_AT(a, 0x36) > 0x3E1C) {
                c[0x72] = 2;
            }
            break;
        case 3:
            if (S16_AT(a, 0x32) < -0x1EA0 && S16_AT(a, 0x36) < 0x2A76) {
                c[0x72] = 3;
            }
            break;
        case 4:
        case 5:
            c[0x72] = 3;
            break;
        }
        break;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos4C1C;
extern s16 g_Camera_s16Array[];
extern s16 g_CameraDistance_s16_5;
extern u8 D_1F80027A_u8;
extern u8 g_AreaSection_u8;
extern u8 g_InsideWeaponlessInterior_u8_2;
extern u8 g_TimeStopped_u8_2;
void f_PlayForestSectionMusic(s32 i);
#define COPY4C1C() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
#define SLOW4C1C() \
    a[0x77] = 0; \
    g_CameraDistance_s16_5 = -0x7CE; \
    S16_AT(a, 0x26) = -0x3E0
/* Camera of this area, run after the normal camera update: limits, distance and fixed points by Tomba's
 * plane (b[0x2A]); planes 10 and 11 also change the music at the two ends. */
void f_UpdateForestCameraBySection(u8 *a, u8 *b)
{
    a[0x72] = 0;
    S16_AT(a, 0x56) = 0x100;
    a[0x64] &= 0x7F;
    g_CameraDistance_s16_5 = -0x6D6;
    S32_AT(a, 0x24) = 0;
    switch (a[3]) {
    case 0: /* which music is on */
        if (g_AreaSection_u8 < 0xF) {
            a[3] = 1;
        } else {
            a[3] = 2;
        }
    case 1:
    case 2:
        switch (b[0x2A]) {
        case 7: /* one limit in X */
            {
                s16 *c = g_Camera_s16Array;

                if (c[1] < 0x2134) {
                    a[0x66] |= 1;
                    c[1] = 0x2134;
                }
            }
            break;
        case 9: /* fixed point */
            {
                Pos4C1C pos;

                COPY4C1C();
                pos.x = 0x2077;
                pos.y = -0xECE;
                pos.z = 0x1552;
                f_ApproachFixedPosition3D(g_Camera_s16Array, &pos, 0xE0);
                a[0x66] = 3;
            }
            break;
        case 8:
        case 10:
            S16_AT(a, 0x56) = 0x200;
        case 11:
            a[0x72] = 3;
            break;
        case 13: /* fixed point */
            {
                Pos4C1C pos;

                COPY4C1C();
                pos.x = 0x1D9A;
                pos.y = -0x184D;
                pos.z = 0x1CB8;
                f_ApproachFixedPosition3D(g_Camera_s16Array, &pos, 0x200);
                a[0x66] = 3;
            }
            /* the two ends, 0x11 and 0x21 */
            if (g_TimeStopped_u8_2 == 0) {
                if (b[0x61] == 0x11) {
                    if (a[3] == 1 && D_1F80027A_u8 == 0) {
                        a[3] = 2;
                        f_PlayForestSectionMusic(1);
                    }
                } else if (b[0x61] == 0x21) {
                    if (a[3] == 2 && D_1F80027A_u8 == 0) {
                        a[3] = 1;
                        f_PlayForestSectionMusic(3);
                    }
                }
                g_AreaSection_u8 = 0x11;
            }
            break;
        case 0:
            a[0x72] = 3;
            S16_AT(a, 0x56) = 0;
            goto slow;
        case 12:
            g_AreaSection_u8 = 9;
            break;
        case 14: /* plane 14: fixed point at its start, slow in the middle, limits at the end */
            if (S16_AT(b, 0x36) < 0x25E4) {
                Pos4C1C pos;

                COPY4C1C();
                pos.x = 0x1E4A;
                pos.y = -0x1763;
                pos.z = 0x2A44;
                f_ApproachFixedPosition3D(g_Camera_s16Array, &pos, 0x200);
                a[0x66] = 3;
            } else {
                if (S16_AT(b, 0x36) >= 0x47E1 && S16_AT(b, 0x36) < 0x547E) {
                    SLOW4C1C();
                    S16_AT(a, 0x56) = 0;
                }
                if (S16_AT(b, 0x32) < -0x15D3) {
                    s16 *c = g_Camera_s16Array;

                    if (c[5] >= 0x5C95) {
                        a[0x66] |= 1;
                        c[5] = 0x5C94;
                    }
                } else {
                    s16 *c = g_Camera_s16Array;

                    if (c[5] >= 0x5D98) {
                        a[0x66] |= 1;
                        c[5] = 0x5D97;
                    }
                }
            }
            break;
        case 15:
        case 16:
        slow:
            SLOW4C1C();
            break;
        case 17: /* limits by section */
            if (g_AreaSection_u8 == 0x14 || g_AreaSection_u8 < 0x13) {
                if (S16_AT(b, 0x36) >= 0x5D71) {
                    s16 *c = g_Camera_s16Array;

                    if (c[5] >= 0x5CE1) {
                        a[0x66] |= 1;
                        c[5] = 0x5CE0;
                    }
                } else {
                    SLOW4C1C();
                }
                break;
            }
        case 18: /* the top, outside */
            S16_AT(a, 0x56) = 0x80;
            {
                s16 *c = g_Camera_s16Array;

                c[0xF] = -0x6A4;
                if (c[5] < 0x64E2) {
                    c[5] = 0x64E2;
                    a[0x66] |= 1;
                } else if (c[5] >= 0x66DB) {
                    c[5] = 0x66DA;
                    a[0x66] |= 1;
                }
            }
            break;
        case 19: /* the same place, and the interior */
            if (g_InsideWeaponlessInterior_u8_2 == 0) {
                s16 *c;

                S16_AT(a, 0x56) = 0x80;
                c = g_Camera_s16Array;
                c[0xF] = -0x6A4;
                if (c[5] >= 0x66DB) {
                    c[5] = 0x66DA;
                    a[0x66] |= 1;
                }
            } else {
                s16 *c = g_Camera_s16Array;

                if (c[5] < 0x6DEE) {
                    c[5] = 0x6DEE;
                    a[0x66] |= 1;
                } else if (c[5] >= 0x732C) {
                    c[5] = 0x732B;
                    a[0x66] |= 1;
                }
            }
            break;
        }
        break;
    }
    /* outside: limits in height */
    if (g_InsideWeaponlessInterior_u8_2 == 0) {
        if (b[0x2A] < 0xF) {
            s16 *c = g_Camera_s16Array;

            if (c[3] >= -0x7D0) {
                a[0x74] = 2;
                c[3] = -0x7D0;
                S16_AT(a, 0x4A) = -0x7D0;
            } else if (c[3] < -0x1E77) {
                a[0x74] = 8;
                c[3] = -0x1E78;
                S16_AT(a, 0x4A) = -0x1E78;
            } else {
                a[0x74] = 0;
            }
        } else {
            s16 *c = g_Camera_s16Array;

            if (c[3] >= -0x1388) {
                a[0x74] = 2;
                c[3] = -0x1388;
                S16_AT(a, 0x4A) = -0x1388;
            } else if (c[3] < -0x1E77) {
                a[0x74] = 8;
                c[3] = -0x1E78;
                S16_AT(a, 0x4A) = -0x1E78;
            } else {
                a[0x74] = 0;
            }
        }
    } else {
        a[0x74] = 0;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos51D8;
typedef struct { s16 x, y, z; } Ent51D8;
extern u8 g_SceneState_u8Array_4[];
extern u8 g_CurrentInterior_u8;
extern u8 g_Tomba_x_u8Array[];
extern u8 g_CameraState_u8Array_7[];
extern Ent51D8 D_801422BC_Ent51D8Array[];
extern s16 g_Camera_s16Array_14[];
extern u8 g_Tomba_u8Array_6[];
extern u8 g_AreaSection_u8_5;
extern u8 g_InsideWeaponlessInterior_u8_4;
#define FLOOR51D8() \
    if (g_InsideWeaponlessInterior_u8_4 == 0) { \
        s16 *c = g_Camera_s16Array_14; \
        if (c[3] >= -0x7D0) { \
            a[0x74] = 2; \
            c[3] = -0x7D0; \
            S16_AT(a, 0x4A) = -0x7D0; \
        } else { \
            a[0x74] = 0; \
        } \
    } else { \
        a[0x74] = 0; \
    }
/* f_ApproachInteriorCameraPosition, inlined */
static inline s32 Inl51D8(u8 *a, u8 *b)
{
    Pos51D8 pos;
    u8 *g = g_SceneState_u8Array_4;

    switch (g[0xF]) {
    case 8:
        S16_AT(b, 0x2E) = 0x2380;
        if (S16_AT(b, 0x36) < 0x34B8) {
            S16_AT(b, 0x36) = 0x34B8;
        }
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 10:
        f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x_u8Array);
        {
            Ent51D8 *v = &D_801422BC_Ent51D8Array[g_CurrentInterior_u8];

            pos.x = v->x;
            pos.y = v->y;
            pos.z = v->z;
        }
        f_ApproachFixedPosition3D(g_Camera_s16Array_14, &pos, 0);
        a[0x66] = 3;
        return 1;
    case 4:
    case 7:
    case 9:
    default:
        {
            u8 *t = g_CameraState_u8Array_7;

            t[0x64] &= 0x7F;
        }
        return 0;
    }
}
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    u8 *b = g_Tomba_u8Array_6;
    u8 *g = g_SceneState_u8Array_4;

    if (g[0xE] != 0 && Inl51D8(a, b)) {
        return;
    }
    if (g_AreaSection_u8_5 < 6) {
        f_UpdateForestEntranceCamera(a, b);
        FLOOR51D8()
    } else if (g_AreaSection_u8_5 < 9) {
        a[0x72] = 0;
        switch (a[3]) {
        case 0:
            a[3] = 1;
        case 1:
            if (S16_AT(b, 0x2E) >= 0x45ED) {
                a[0x72] = 2;
            } else if (S16_AT(b, 0x2E) < 0x396C) {
                a[0x72] = 3;
            }
            break;
        }
        FLOOR51D8()
    } else {
        f_UpdateForestCameraBySection(a, b);
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void f_RunResourceChunkLoadWorker(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void)
{
    u8 *s = g_SceneState_u8Array;
    Tomba *tomba;
    u8 k;

    s[0xE] = 0;
    g_CameraState_mode_u8 = 0;
    D_1F800184 = 0;
    tomba = g_Tomba;
    tomba->subState = 0x24;
    tomba->step = 0;
    tomba->subStep = 0;
    k = s[0xF];
    if (k == 2) {
        tomba->step = 9;
    } else if (k == 4) {
        tomba->zone = 0x13;
        tomba->z = 0x6A54;
    } else if (k == 10) {
        tomba->step = 5;
    }
    f_ResetTombaControlState(tomba);
    tomba->forcedOrientation = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos54D4;
typedef struct { s16 x, y, z; } Ent54D4;
extern u8 g_SceneState_u8Array_15[];
extern u8 g_CurrentInterior_u8_2;
extern u8 g_Tomba_x_u8Array_2[];
extern u8 g_CameraState_u8Array_8[];
extern Ent54D4 D_801422BC[];
extern s16 g_Camera_s16Array_17[];
s32 f_ApproachInteriorCameraPosition(u8 *a, u8 *b)
{
    Pos54D4 pos;
    u8 *g = g_SceneState_u8Array_15;

    switch (g[0xF]) {
    case 8:
        S16_AT(b, 0x2E) = 0x2380;
        if (S16_AT(b, 0x36) < 0x34B8) {
            S16_AT(b, 0x36) = 0x34B8;
        }
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 10:
        f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x_u8Array_2);
        {
            Ent54D4 *v = &D_801422BC[g_CurrentInterior_u8_2];

            pos.x = v->x;
            pos.y = v->y;
            pos.z = v->z;
        }
        f_ApproachFixedPosition3D(g_Camera_s16Array_17, &pos, 0);
        a[0x66] = 3;
        return 1;
    case 4:
    case 7:
    case 9:
    default:
        {
            u8 *t = g_CameraState_u8Array_8;

            t[0x64] &= 0x7F;
        }
        return 0;
    }
}

void f_SelectForestCameraZone(u8 *p, u8 *a1)
{
    s16 x;

    p[0x72] = 0;
    switch (p[3]) {
    case 0:
        p[3] = 1;
    case 1:
        x = *(s16 *)(a1 + 0x2E);
        if (x >= 0x45ED) {
            p[0x72] = 2;
        } else if (x < 0x396C) {
            p[0x72] = 3;
        }
        break;
    }
}

extern u8 g_SceneState_u8Array_16[];
extern u8 g_AreaSection_u8_6;
extern u8 g_DonglinForestExteriorSections0To5Placements[];
extern u8 g_DonglinForestExteriorSections6To8Placements[];
extern u8 g_DonglinForestExteriorSections9PlusPlacements[];
extern u8 *g_DonglinForestPlacementTablesByScene[];
u8 *f_SpawnLastEvilPigAccessActor(Actor *a, s32 i);
u8 *f_AllocateActor();
static inline u8 *GS06(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB06(void)
{
    return g_SceneState_u8Array_16;
}
/* Walks a sentinel-terminated 16-byte A06 placement table, applies area and persistent-event gates, allocates
 * surviving actors, and copies position, mode, and lifecycle callback fields.\n\nEvent ownership atlas:
 * completes 0x56 The Laughing Door, 0x57 The Crying Door . */
void f_SpawnDonglinForestSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    if (mode == 0) {
        /* outside there are three tables, by section */
        if (g_AreaSection_u8_6 < 6) {
            e = g_DonglinForestExteriorSections0To5Placements;
        } else if (g_AreaSection_u8_6 < 9) {
            e = g_DonglinForestExteriorSections6To8Placements;
        } else {
            e = g_DonglinForestExteriorSections9PlusPlacements;
        }
    } else {
        e = g_DonglinForestPlacementTablesByScene[mode];
    }
    S16_AT(actor, 0x8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    /* One entry: 0-2 type, 3 subtype, 4-9 position, 0xA condition, 0xB gate, 0xC update function. */
    do {
        /* gate 1: only before the area is purified; gate 2: not while time is stopped */
        if (e[0xB] == 1 && ((U16_AT(GS06(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS06()[3] != 0) {
            goto next;
        }
        /* There is room for fifteen linked actors. */
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* the condition of the entry */
        switch (e[0xA]) {

        case 0:
            break;
        case 1: /* not an actor: a position to keep; going in also finishes the event of the door */
            if (mode == 0xB) {
                GB06()[0x45] = 1;
            } else {
                GB06()[0x45] = 0;
            }
            U16_AT(GB06(), 8) = U16_AT(e, 4);
            U16_AT(GB06(), 0xA) = U16_AT(e, 6);
            U16_AT(GB06(), 0xC) = U16_AT(e, 8);
            if (mode == 1 || mode == 4) {
                f_UpdateEvent(0x57);
            } else if (mode == 3 || mode == 7) {
                f_UpdateEvent(0x56);
            }
            break;
        case 2: /* the ghosts: a caught one is spawned as such, until there are three */
            if ((GS06()[0x1A4] & 7) == 7) {
                goto next;
            }
            if (!((GS06()[0x1A4] >> e[3]) & 1)) {
                break;
            }
            f_SpawnCapturedForestGhostQuestActor(0, e[3]);
            goto next;
        case 3: /* by events and state bytes */
            if (GS06()[0x61] != 0xFF) {
                break;
            }
            goto next;
        case 8:
            if (GS06()[0xAD] != 0xFF) {
                goto next;
            }
            if (GS06()[0xAE] != 0xFF) {
                break;
            }
            goto next;
        case 9:
            if (!((GS06()[0x1B3] >> e[3]) & 1)) {
                break;
            }
            goto next;
        case 10:
            if (!(GS06()[0x15D] & 1)) {
                break;
            }
            goto next;
        case 11:
            if (GS06()[3] == 0) {
                goto next;
            }
            if (!((GS06()[0x1CD] >> e[3]) & 1)) {
                break;
            }
            goto next;
        case 12:
            if (GS06()[0x275] != 0) {
                goto next;
            }
            if (GS06()[0x65] != 0xFF) {
                break;
            }
            goto next;
        case 6:
            if (GS06()[0x65] != 0xFF) {
                break;
            }
            goto next;
        case 13:
            if (!((GS06()[0x15B] >> S16_AT(e, 4)) & 1)) {
                break;
            }
            goto next;
        case 14:
            if (GS06()[0x1DE] < 3) {
                break;
            }
            if (GS06()[0x1D8] != 1) {
                break;
            }
            goto next;
        case 15:
            f_SpawnLastEvilPigAccessActor(0, 0);
            goto next;
        }
        p = f_AllocateActor(actor, e[0], e[1], e[2]);
        /* Position, subtype and function go into the new actor. */
        if (p != NULL) {
            POS_X(p) = S16_AT(e, 4) << 16;
            POS_Y(p) = S16_AT(e, 6) << 16;
            POS_Z(p) = S16_AT(e, 8) << 16;
            p->subtype = e[3];
            p->rotX = 0;
            p->rotY = 0;
            p->rotZ = 0;
            AS_S32(p->callback) = *(s32 *)(e + 0xC);
            /* Remember it, so the interior can free it. */
            if (mode != 0) {
                *(u8 **)((u8 *)actor + (S16_AT(actor, 0x8) << 2) + 0xC) = p;
                S16_AT(actor, 0x8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

void f_PlayRandomForestCalls(Actor *actor) {
    u8 *g8 = (u8 *)g_SceneState;
    u8 *g;
    s32 r;
    s32 k;
    if (g8[0xE] != 0) {
        return;
    }
    g = (u8 *)&g_GameState;
    if ((*(u16 *)(g + 0x5E6) >> g[0]) & 1) {
        return;
    }
    switch (actor->subStep) {
    case 0:
        if (g8[7] == 0) {
            actor->subStep = 1;
            S16_AT(actor, 0xA) = rand() & 0x7F;
        }
        break;
    case 1:
        if (--S16_AT(actor, 0xA) == -1) {
            actor->subStep++;
        }
        break;
    case 2:
        actor->subStep++;
        r = rand() % 3;
        if (r == 0) {
            f_PlaySoundEffect(0x96, 9, 0);
        } else if (r == 1) {
            f_PlaySoundEffect(0x96, 4, 0);
        } else {
            f_PlaySoundEffect(0x96, -3, 0);
        }
        r = rand() % 3;
        S16_AT(actor, 0xA) = (r + 2) * 150;
        break;
    case 3:
        if (--S16_AT(actor, 0xA) == -1) {
            actor->subStep = 2;
        }
        break;
    }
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
extern u8 g_TimeStopped;
extern RanchAnim D_80142F50[];
extern RanchAnim D_80142A5C[];
extern u8 D_8014CE5C[];
void f_AnimateForestPalettes(s32 mode) {
    RanchRect r;
    s32 n;
    RanchAnim *e;
    s32 i;
    u8 *d;

    if (g_PurifiedAreas & 0x40) {
        n = 5;
        e = D_80142F50;
    } else {
        n = 1;
        e = D_80142A5C;
    }
    if (mode == 0) {
        for (i = 0; i < n; i++) {
            D_8014CE5C[i] = 0;
        }
    } else if (g_TimeStopped == 0) {
        for (i = 0; i < n; i++, e++) {
            if ((s8)--D_8014CE5C[i] <= 0) {
                if (e->cur[0] == 0xFF) {
                    e->cur -= e->cur[1];
                }
                d = e->data + e->cur[0] * 32;
                D_8014CE5C[i] = e->cur[1];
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

extern void SetDrawMode(void *, s32, s32, s32, s32);
void f_InitializeUnitCircleLookup(void);
void f_GrayOutAreaPalettesWhileTimeStopped(void);
/* Spawns Donglin Forest exterior and interior placements, persistent pickups, and scene resources while
 * managing interior handoff and controller teardown. */
void f_UpdateDonglinForestSceneController(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnDonglinForestSceneActorsFromPlacementTable(actor, 0);
        f_AnimateForestPalettes(0);
        f_GrayOutAreaPalettesWhileTimeStopped();
        if (g_AreaSection < 6) {
            f_SpawnPersistentPickupPlacementTable(0xA, 0);
        } else if (g_AreaSection >= 9) {
            f_SpawnPersistentPickupPlacementTable(0x12, 0);
        }
        f_InitializeUnitCircleLookup();
        g = g_SceneState_u8Array;
        if (g[0xE] != 0) {
            u32 k = g[0xF];
            switch ((u8)k) {
            case 4:
            case 9:
                actor->subtype = k + 1;
                f_SpawnDonglinForestSceneActorsFromPlacementTable(actor, actor->subtype);
                actor->subState = 3;
                break;
            }
        }
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnDonglinForestSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        f_PlayRandomForestCalls(actor);
        f_AnimateForestPalettes(1);
        f_PruneRetiredInteriorSceneChildren(actor);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

extern s32 D_800BF854;
extern s32 f_CalculateYawFromPositionToPoint();
extern s32 f_StepActorYawTowardAngle();
extern s32 f_UpdateItemHandoverSequence();
void f_UpdateForestItemHandover(Actor *actor) {
    Actor *o = actor->unk14;
    Tomba *tomba = g_Tomba;
    switch (actor->subState) {
    case 0:
        if (tomba->subState != 0x12) {
            return;
        }
        actor->subState = 1;
        f_ResetTombaControlState(tomba);
        tomba->unk61 = 0;
        actor->unk4E = f_CalculateYawFromPositionToPoint(POS(tomba), o->x, o->z);
        return;
    case 1:
        if (f_StepActorYawTowardAngle(tomba, actor->unk4E, 0x100)) {
            actor->subState++;
            f_StartEvent(0x7D);
            D_800BF854 = 0x80;
        }
        actor->rotY = tomba->rotY;
        break;
    case 2:
        if (D_800BF854 == 0) {
            actor->subState = 3;
        }
        break;
    case 3:
        if (f_UpdateItemHandoverSequence(actor, o) == 2) {
            D_800BF854 = 1;
            actor->state = 3;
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
            f_UpdateForestItemHandover(actor);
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

void f_FollowOwnerThirdPart(Actor *actor)
{
    u8 *o = actor->linked;

    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->flags = 1;
    case 1:
        actor->x = *(s16 *)(*(u8 **)(o + 0xC8) + 0x2C);
        actor->y = *(s16 *)(*(u8 **)(o + 0xC8) + 0x30) - 0xC8;
        actor->z = *(s16 *)(*(u8 **)(o + 0xC8) + 0x34);
        break;
    }
    f_TestAndQueueActorForRender(actor);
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

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } A64CC;
#define PT_98fa(a, i) (((A64CC *)(a))->parts[i])
extern u8 D_80144230[][2];
extern s16 *D_80144204[];
extern s16 g_FreeModelPartCount;
extern u8 D_800BFA22;
extern u8 g_AreaSection_u8_10;
u8 *f_AllocateActorModelPart();
static inline void Done64CC(Actor *actor)
{
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}
/* Table-driven interior environment lifecycle. Selects room-specific model parts and reacts to Treasure
 * House, Rock Crab balance, and current-area state. */
void f_UpdateDonglinInteriorEnvironmentActor(Actor *actor)
{
    s16 *d;
    s32 i;

    switch (actor->state) {
    case 0:
        actor->partFrame = D_80144230[actor->subtype][0];
        /* no room for its pieces */
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->renderMode = 4;
        actor->renderKind = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        d = D_80144204[actor->subtype];
        /* the pieces, from the table of the room */
        for (i = 0; i < actor->partFrame; i++) {
            PT_98fa((u8 *)actor, i) = f_AllocateActorModelPart();
            S16_AT(PT_98fa((u8 *)actor, i), 6) = *d++;
            S16_AT(PT_98fa((u8 *)actor, i), 0) = *d++;
            S16_AT(PT_98fa((u8 *)actor, i), 2) = *d++;
            S16_AT(PT_98fa((u8 *)actor, i), 4) = *d++;
            S16_AT(PT_98fa((u8 *)actor, i), 8) = *d++;
            S16_AT(PT_98fa((u8 *)actor, i), 0xA) = *d++;
            S16_AT(PT_98fa((u8 *)actor, i), 0xC) = *d++;
            f_SetActorPartModel(PT_98fa((u8 *)actor, i), 0xC, *d++);
            PT_98fa((u8 *)actor, i)[0x3F] = 0;
        }
        /* which way its doors start */
        switch (actor->subtype) {
        case 0:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->rotY = 0;
            break;
        case 1:
            actor->animation = 0;
            actor->unkBF = 0;
            actor->rotY = -0x244;
            break;
        case 2:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->rotY = 0;
            break;
        case 3:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->rotY = 0;
            break;
        case 4:
            actor->animation = 0;
            actor->unkBF = 0;
            actor->rotY = 0x800;
            break;
        case 5:
            actor->animation = 0;
            actor->unkBF = 0;
            actor->rotY = 0x800;
            break;
        case 6:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->rotY = -0x271;
            break;
        case 7:
            actor->unkBF = 0;
            break;
        case 8:
            actor->unkBF = 0;
            actor->rotY = 0x800;
            break;
        case 9:
            actor->unkBF = 0;
            actor->rotY = -0x200;
            break;
        case 10:
            actor->animation = 0;
            actor->unkBF = 1;
            actor->rotY = 0;
            break;
        }
        break;
    case 1:
        /* by room */
        switch (actor->subtype) {
        case 0: /* two doors */
            actor->animation = 1;
            actor->unk60 = actor->subState;
            f_RunInteriorDoorPartSequence(actor, PT_98fa((u8 *)actor, 1));
            S16_AT(PT_98fa((u8 *)actor, 2), 0xA) = S16_AT(PT_98fa((u8 *)actor, 1), 0xA);
            actor->animation = 0;
            actor->subState = actor->unk60;
            f_RunInteriorDoorPartSequence(actor, PT_98fa((u8 *)actor, 3));
            S16_AT(PT_98fa((u8 *)actor, 4), 0xA) = S16_AT(PT_98fa((u8 *)actor, 3), 0xA);
            Done64CC(actor);
            break;
        case 4: /* one part changes when the guard's cutscene ends */
            switch (actor->subState) {
            case 0:
                if (g_EventUseRockCrabsForBalance == 0xFF) {
                    f_SetActorPartModel(PT_98fa((u8 *)actor, 1), 0xC, 0x34);
                    actor->subState = 2;
                } else {
                    actor->subState = 1;
                }
                break;
            case 1:
                if (D_800BFA22 >= 0x2B) {
                    f_SetActorPartModel(PT_98fa((u8 *)actor, 1), 0xC, 0x34);
                    actor->subState++;
                }
                break;
            case 2:
                break;
            }
            actor->active = 1;
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        case 7:
            if (g_AreaSection_u8_10 != 0x13) {
                break;
            }
        case 1:
        case 5: /* rooms with nothing that moves */
        case 8:
        case 9:
            actor->active = 1;
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        case 2: /* one double door */
        case 3:
        case 6:
            f_RunInteriorDoorPartSequence(actor, PT_98fa((u8 *)actor, 1));
            S16_AT(PT_98fa((u8 *)actor, 2), 0xA) = S16_AT(PT_98fa((u8 *)actor, 1), 0xA);
            Done64CC(actor);
            break;
        case 10: /* one door */
            f_RunInteriorDoorPartSequence(actor, PT_98fa((u8 *)actor, 1));
            Done64CC(actor);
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

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } A223;
extern u8 *D_800BF864;
extern s16 D_80144CD4[][5];
extern u8 *f_AllocateActorModelPart();
extern u8 *f_AllocateActor();
void f_UpdateHangingChainActor();
#define PT_5190(a,i) (((A223 *)(a))->parts[i])
void f_InitializeThreePartForestObject(Actor *actor) {
    s32 i;
    s32 k;
    Actor *n;
    actor->partFrame = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        actor->state = k;
        return;
    }
    actor->partCount = k;
    actor->renderMode = 4;
    actor->renderKind = 0;
    actor->rotX = 0;
    actor->rotY = 0x800;
    actor->rotZ = 0;
    for (i = 0; i < actor->partFrame; i++) {
        PT_5190((u8 *)actor,i) = f_AllocateActorModelPart();
        S16_AT(PT_5190((u8 *)actor,i), 6) = D_80144CD4[i][0];
        S16_AT(PT_5190((u8 *)actor,i), 0) = D_80144CD4[i][1];
        S16_AT(PT_5190((u8 *)actor,i), 2) = D_80144CD4[i][2];
        S16_AT(PT_5190((u8 *)actor,i), 4) = D_80144CD4[i][3];
        S16_AT(PT_5190((u8 *)actor,i), 8) = 0;
        S16_AT(PT_5190((u8 *)actor,i), 0xA) = 0;
        S16_AT(PT_5190((u8 *)actor,i), 0xC) = 0;
        f_SetActorPartModel(PT_5190((u8 *)actor,i), 0xC, D_80144CD4[i][4]);
    }
    actor->unk8A = actor->y;
    actor->y -= 0x1F4;
    S16_AT(PT_5190((u8 *)actor,0), 8) = -0x100;
    S16_AT(PT_5190((u8 *)actor,1), 8) = 0x100;
    S16_AT(PT_5190((u8 *)actor,2), 8) = 0x100;
    D_800BF864 = actor;
    if (g_EventUseRockCrabsForBalance == 0xFF) {
        f_SpawnRockCrabHandoffActor(actor);
        actor->y = -0x1F80;
        S16_AT(PT_5190((u8 *)actor,0), 8) = 0;
        S16_AT(PT_5190((u8 *)actor,1), 8) = 0;
        S16_AT(PT_5190((u8 *)actor,2), 8) = 0;
        actor->subState = 0x63;
    }
    n = f_AllocateActor(actor, 1, 4, 0x17);
    if (n != 0) {
        n->callback = f_UpdateHangingChainActor;
        n->subtype = 1;
        n->poolFlags |= 0x80;
        n->x = actor->x;
        n->y = actor->y;
        n->z = actor->z;
    }
}

void f_UpdateForestObjectOpensAndDrops(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA22 >= 0x18) {
            a[5]++;
        }
        break;
    case 1:
        *(s16 *)(*(u8 **)(a + 0xC0) + 8) += 8;
        *(s16 *)(*(u8 **)(a + 0xC4) + 8) -= 8;
        *(s16 *)(*(u8 **)(a + 0xC8) + 8) -= 8;
        if (*(s16 *)(*(u8 **)(a + 0xC0) + 8) == 0) {
            *(s16 *)(a + 0x40) = 0xC;
            a[5]++;
            f_QueueResourceMessage(0x41, 0x41);
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x4A) = 0;
            a[5]++;
            D_800BFA22 = 0x19;
        }
        *(s16 *)(*(u8 **)(a + 0xC0) + 2) = (g_FrameCounter_u16 & 1) * 6;
        **(s16 **)(a + 0xC0) = ((rand() & 3) - 2) * 6;
        break;
    case 3:
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        if ((*(s16 *)(a + 0x4A) += 0x100) > 0x1000) {
            *(s16 *)(a + 0x4A) = 0x1000;
        }
        if (*(s16 *)(a + 0x32) > *(s16 *)(a + 0x8A)) {
            *(s16 *)(a + 0x32) = *(s16 *)(a + 0x8A);
            a[5]++;
            D_800BFA22 = 0x1A;
        }
        break;
    case 4:
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
typedef struct { s16 v[5]; } PartInit5;
extern PartInit5 D_80144CF4[];
void f_InitializeTwoPartQuestObject(PartsOwner *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 6;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0x400;
    *(s16 *)(a->pad + 0x58) = 0;
    f_SetPickupWhiteTintEnabled(a, 1);
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80144CF4[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80144CF4[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80144CF4[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80144CF4[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, D_80144CF4[i].v[4]);
        a->parts[i][0x3F] = 0xF0;
    }
}

typedef struct {
    s16 x, y, z, p;
} SV;
extern SV g_ScratchVectorA_SV;
extern u8 *D_800BF868;
void f_UpdateQuestObjectOpenedByScript(Actor *actor) {
    u8 *p;
    u8 *o;
    SV *v;
    switch (actor->step) {
    case 0:
        f_UpdatePickupBlinkRenderFlag(actor, 1);
        if (D_800BFA22 >= 0x1B) {
            actor->step++;
        }
        break;
    case 1:
        p = actor->parts[0];
        if (S16_AT(p, 0xC) >= -0x7FF) {
            S16_AT(p, 0xC) -= 0x40;
        } else {
            actor->step++;
        }
        break;
    case 2:
        if (D_800BFA22 >= 0x2D) {
            actor->step++;
            f_SpawnDonglinInteriorQuestObjectActorTypeF(actor);
        }
        break;
    case 3:
        if (D_800BFA22 >= 0x32) {
            actor->step++;
            S16_AT(actor->parts[0], 0xC) = 0;
            actor->rotZ = 0x800;
        }
        break;
    case 4:
        if (D_800BFA22 >= 0x33) {
            actor->state = 3;
        }
        o = D_800BF868;
        g_ScratchVectorA_SV.x = 0;
        v = &g_ScratchVectorA_SV;
        v->y = -0x14;
        v->z = 0;
        f_PositionActorFromModelParts(actor, 1, S32_AT(o, 0xDC), S32_AT(o, 0xD0), v);
        break;
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}

#define PT_3932(a, i) (((u8 **)((a) + 0xC0))[i])
extern u16 D_80144D08[][5];
extern u8 g_GameState_u8Array_4[];
void f_InitializeScaledThreePartObject(Actor *actor)
{
    s32 i;
    u8 *m;
    u8 *g;

    actor->partFrame = 3;
    if (g_FreeModelPartCount < actor->partFrame) {
        actor->state = 3;
        return;
    }
    actor->partCount = 3;
    actor->scaleX = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleZ = 0x1000;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->renderMode |= 4;
    actor->y -= 0x64;
    for (i = 0; i < actor->partFrame; i++) {
        m = PT_3932((u8 *)actor, i) = f_AllocateActorModelPart();
        U16_AT(m, 6) = D_80144D08[i][0];
        U16_AT(PT_3932((u8 *)actor, i), 0) = D_80144D08[i][1];
        U16_AT(PT_3932((u8 *)actor, i), 2) = D_80144D08[i][2];
        U16_AT(PT_3932((u8 *)actor, i), 4) = D_80144D08[i][3];
        U16_AT(PT_3932((u8 *)actor, i), 8) = 0;
        U16_AT(PT_3932((u8 *)actor, i), 0xA) = 0;
        U16_AT(PT_3932((u8 *)actor, i), 0xC) = 0;
        f_SetActorPartModel(PT_3932((u8 *)actor, i), 0xC, (s16)D_80144D08[i][4]);
        PT_3932((u8 *)actor, i)[0x3F] = 0xE0;
        S16_AT(PT_3932((u8 *)actor, i), 0x38) = 0x1000;
        S16_AT(PT_3932((u8 *)actor, i), 0x3A) = 0x1000;
        S16_AT(PT_3932((u8 *)actor, i), 0x3C) = 0x1000;
        U16_AT(PT_3932((u8 *)actor, i), 2) += 0x64;
    }
    U16_AT(PT_3932((u8 *)actor, 0), 0x12) = D_80144D08[1][2] - D_80144D08[0][2];
    U16_AT(PT_3932((u8 *)actor, 1), 0x12) = D_80144D08[2][2] - D_80144D08[1][2];
    g = g_GameState_u8Array_4;
    if (g[0x1DC] == 0) {
        actor->flags = 1;
        actor->radius = 0x168;
        actor->width = 0x2D0;
        actor->subState = 0;
        actor->heightOffset = 0xDAC;
        actor->height = 0xDAC;
    } else if (g[0x1DC] == 1) {
        actor->subState = 1;
        S16_AT(PT_3932((u8 *)actor, 0), 0x3A) = 0;
        S32_AT(PT_3932((u8 *)actor, 0), 0x40) = 0;
        U16_AT(PT_3932((u8 *)actor, 1), 2) = 0;
        U16_AT(PT_3932((u8 *)actor, 2), 2) = U16_AT(PT_3932((u8 *)actor, 1), 0x12);
        actor->radius = 0x168;
        actor->width = 0x2D0;
        actor->flags = 1;
        actor->heightOffset = 0xDAC;
        actor->height = 0xDAC;
    } else if (g[0x1DC] == 2) {
        actor->subState = 2;
        S16_AT(PT_3932((u8 *)actor, 0), 0x3A) = 0;
        S32_AT(PT_3932((u8 *)actor, 0), 0x40) = 0;
        S16_AT(PT_3932((u8 *)actor, 1), 0x3A) = 0;
        S32_AT(PT_3932((u8 *)actor, 1), 0x40) = 0;
        U16_AT(PT_3932((u8 *)actor, 2), 2) = 0;
        actor->radius = 0x168;
        actor->width = 0x2D0;
        actor->flags = 1;
        actor->heightOffset = 0xDAC;
        actor->height = 0xDAC;
    } else if (g[0x1AD] & 1) {
        actor->state = 3;
    } else {
        actor->state = 2;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V174;
extern u8 D_800BFA4C;
extern u8 g_CameraState_u8Array[];
extern u8 D_800E807E;
s32 f_ShrinkQuestObjectStage1(u8 *a) {
    V174 v;
    u8 *e;
    u8 *g;
    s32 s = a[6];
    switch (s) {
    case 0:
        if (D_800BFA4C == 0) break;
        a[6] = 1;
        g = g_Camera_u8Array;
        v.a = *(u16 *)(g + 0xE);
        v.b = *(u16 *)(g + 0x12) - 0xC8;
        v.c = *(u16 *)(g + 0x16);
        f_SpawnTransientEffectAtFixedPosition(0x708, &v, -0x96);
        f_SpawnTransientEffectAtFixedPosition(0x714, &v, -0x96);
        f_SpawnTransientEffectAtFixedPosition(0x70D, &v, -0x96);
        *(s16 *)(a + 0x40) = 5;
        e = g_CameraState_u8Array;
        e[0x76] = 1;
        e[0x64] = 8;
        *(s16 *)(e + 0x3E) -= 0xC8;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        *(s16 *)(*(u8 **)(a + 0xC0) + 0x3A) -= 0x100;
        *(s16 *)(*(u8 **)(a + 0xC4) + 2) = (*(s16 *)(*(u8 **)(a + 0xC0) + 0x12) * *(u16 *)(*(u8 **)(a + 0xC0) + 0x3A)) >> 12;
        *(s16 *)(*(u8 **)(a + 0xC8) + 2) = *(u16 *)(*(u8 **)(a + 0xC4) + 2) + *(u16 *)(*(u8 **)(a + 0xC4) + 0x12);
        if (*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) == 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            a[6]++;
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
            *(s16 *)(a + 0x80) = 0x168;
            *(s16 *)(a + 0x82) = 0x2D0;
            a[0] = s;
            *(s16 *)(a + 0x84) = 0xDAC;
            *(s16 *)(a + 0x86) = 0xDAC;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[6] = 0;
            g_ScriptedInteractionMode = 0;
            g_SceneState[0x39] = 0;
            g_SceneState[1] = 0;
            D_800E807E = 0;
            f_RestorePreviousCameraMode();
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_ShrinkQuestObjectStage2(u8 *a) {
    V174 v;
    u8 *e;
    u8 *g;
    switch (a[6]) {
    case 0:
        if (D_800BFA4C < 2) break;
        a[6] = 1;
        g = g_Camera_u8Array;
        v.a = *(u16 *)(g + 0xE);
        v.b = *(u16 *)(g + 0x12) - 0xC8;
        v.c = *(u16 *)(g + 0x16);
        f_SpawnTransientEffectAtFixedPosition(0x708, &v, -0x96);
        f_SpawnTransientEffectAtFixedPosition(0x714, &v, -0x96);
        f_SpawnTransientEffectAtFixedPosition(0x70D, &v, -0x96);
        *(s16 *)(a + 0x40) = 5;
        e = g_CameraState_u8Array;
        e[0x76] = 1;
        e[0x64] = 8;
        *(s16 *)(e + 0x3E) -= 0xC8;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        *(s16 *)(*(u8 **)(a + 0xC4) + 0x3A) -= 0x100;
        *(s16 *)(*(u8 **)(a + 0xC8) + 2) = (*(s16 *)(*(u8 **)(a + 0xC4) + 0x12) * *(u16 *)(*(u8 **)(a + 0xC4) + 0x3A)) >> 12;
        if (*(u16 *)(*(u8 **)(a + 0xC4) + 0x3A) == 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            a[6]++;
            *(s32 *)(*(u8 **)(a + 0xC4) + 0x40) = 0;
            *(s16 *)(a + 0x80) = 0x168;
            *(s16 *)(a + 0x82) = 0x2D0;
            a[0] = 1;
            *(s16 *)(a + 0x84) = 0xDAC;
            *(s16 *)(a + 0x86) = 0xDAC;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[6] = 0;
            g_ScriptedInteractionMode = 0;
            g_SceneState[0x39] = 0;
            g_SceneState[1] = 0;
            D_800E807E = 0;
            f_RestorePreviousCameraMode();
            return 1;
            /* unreachable: retail reserves 32 bytes of outgoing arguments (a dead call with 8 argument words; which one is not known) */
            f_PositionActorFromModelParts(a, 0, 0, 0, 0, 0, 0, 0);
        }
        break;
    }
    return 0;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V173;
s32 f_ShrinkQuestObjectStage3(u8 *a) {
    V173 v;
    u8 *e;
    u8 *g;
    switch (a[6]) {
    case 0:
        if (D_800BFA4C < 3) break;
        a[6] = 1;
        g = g_Camera_u8Array;
        v.a = *(u16 *)(g + 0xE);
        v.b = *(u16 *)(g + 0x12) - 0xC8;
        v.c = *(u16 *)(g + 0x16);
        f_SpawnTransientEffectAtFixedPosition(0x708, &v, -0x96);
        f_SpawnTransientEffectAtFixedPosition(0x714, &v, -0x96);
        f_SpawnTransientEffectAtFixedPosition(0x70D, &v, -0x96);
        *(s16 *)(a + 0x40) = 5;
        e = g_CameraState_u8Array;
        e[0x76] = 1;
        e[0x64] = 8;
        *(s16 *)(e + 0x3E) -= 0xC8;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        *(s16 *)(*(u8 **)(a + 0xC8) + 0x3A) -= 0x100;
        if (*(u16 *)(*(u8 **)(a + 0xC8) + 0x3A) == 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            a[6]++;
            *(s32 *)(*(u8 **)(a + 0xC8) + 0x40) = 0;
            a[0] = 2;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[6] = 0;
            g_ScriptedInteractionMode = 0;
            g_SceneState[0x39] = 0;
            g_SceneState[1] = 0;
            D_800E807E = 0;
            f_RestorePreviousCameraMode();
            return 1;
            /* unreachable: retail reserves 32 bytes of outgoing arguments (a dead call with 8 argument words; which one is not known) */
            f_PositionActorFromModelParts(a, 0, 0, 0, 0, 0, 0, 0);
        }
        break;
    }
    return 0;
}

extern u8 D_800BFA20;
extern s32 D_80144D58[];
#define FADE() f_DrawFullscreenOverlay((a[0x40] << 16) | (a[0x40] << 8) | a[0x40], 1, 4)
void f_UpdateQuestObjectFlashScene(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BFA20 >= 2) {
            S16_AT(a, 0x40) = 0;
            a[6]++;
        }
        break;
    case 1:
        f_DrawFullscreenOverlay(D_80144D58[S16_AT(a, 0x40)], 1, 4);
        if (g_FrameCounter_u16 & 1) {
            S16_AT(a, 0x40) = (S16_AT(a, 0x40) + 1) & 7;
        }
        if (D_800BFA20 >= 3 && S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0x20;
            a[6]++;
        }
        break;
    case 2:
        FADE();
        if (S16_AT(a, 0x40) < 0x40) {
            S16_AT(a, 0x40) += 8;
        } else if (D_800BFA20 >= 4) {
            a[6]++;
        }
        break;
    case 3:
        FADE();
        if (S16_AT(a, 0x40) < 0x80) {
            S16_AT(a, 0x40) += 8;
        } else if (D_800BFA20 >= 5) {
            a[6]++;
        }
        break;
    case 4:
        FADE();
        if (S16_AT(a, 0x40) < 0xF8) {
            S16_AT(a, 0x40) += 8;
        } else if (D_800BFA20 >= 6) {
            f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, 0x49);
            a[6] = 0;
            a[5]++;
        }
        break;
    }
}

void f_UpdateQuestObjectWhiteOut(Actor *actor) {
    s16 temp_v0;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = actor->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((u8) D_800BFA20 >= 8U) {
            actor->step = 1U;
            actor->timer = 0x1E;
            return;
        }
        return;
    case 1:
        f_DrawFullscreenOverlay(0xFFFFFF, 1, 4);
        temp_v0 = (u16) actor->timer - 1;
        actor->timer = temp_v0;
        if (temp_v0 == -1) {
            actor->timer = 0xF0;
            actor->step = (u8) (actor->step + 1);
            return;
        }
        break;
    case 2:
        temp_v1_2 = (u8) actor->timer;
        f_DrawFullscreenOverlay((temp_v1_2 << 0x10) | (temp_v1_2 << 8) | temp_v1_2, 1, 4);
        if (actor->timer >= 0x21) {
            actor->timer = (s16) ((u16) actor->timer - 0x20);
            return;
        }
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x48);
        D_800BFA20 = 9;
        actor->step = 0U;
        actor->subState = (u8) (actor->subState + 1);
        break;
    }
}

extern PartInit D_80144D78[];
void f_InitializeTwoPartModel4A(PartsOwner *a)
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
        *(s16 *)(q + 6) = D_80144D78[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80144D78[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80144D78[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80144D78[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x4A);
    }
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
}

typedef struct { s16 x, y, w, h; } Rect_7cf4;
extern u8 D_80144E08[];
extern u8 D_80144D88[];
void f_UpdateObjectHandedOver(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *o = *(u8 **)(a + 0x10);
    Rect_7cf4 r;
    u8 *e;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 8;
        a[5]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        if (D_800BFA20 >= 7) {
            a[5]++;
        }
        a[1] = 1;
        break;
    case 3:
        f_PositionActorFromModelParts(a, 0, *(s32 *)(o + 0xDC), *(s32 *)(o + 0xD0), 0);
        if (D_800BFA20 >= 8) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        a[1] = 1;
        break;
    case 4:
        f_PositionActorFromModelParts(a, 0, *(s32 *)(o + 0xDC), *(s32 *)(o + 0xD0), 0);
        if (D_800BFA20 >= 10) {
            a[5]++;
        }
        a[1] = 1;
        break;
    case 5:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        if (D_800BFA20 >= 11) {
            a[4] = 3;
        }
        a[1] = 1;
        break;
    }
    if (a[5] >= 4 && !(g_FrameCounter_u16 & 3)) {
        if (++S16_AT(a, 0x40) >= 6) {
            S16_AT(a, 0x40) = 0;
        }
        e = D_80144D88 + D_80144E08[S16_AT(a, 0x40)] * 0x20;
        r.w = 0x10;
        r.h = 1;
        r.x = 0x3F0;
        if ((MEMBER_AT(u16, &g_GameState, 0x5E6) >> g_GameState.area) & 1) {
            r.y = 0xC0;
        } else {
            r.y = 0xD0;
        }
        LoadImage(&r, e);
    }
}

void f_UpdateFloatingRewardObject(Actor *actor) {
    u8 *o = D_800BF868;
    SV *v;
    s32 t;
    switch (actor->subState) {
    case 0:
        if (AS_U16(actor->scaleX) < 0x1000) {
            AS_U16(actor->scaleX) += 0x100;
            AS_U16(actor->scaleY) += 0x100;
            AS_U16(actor->scaleZ) += 0x100;
        } else {
            actor->subState = 1;
            actor->unk50 = 0;
        }
        break;
    case 1:
        t = (AS_U16(actor->unk50) + 0x80) & 0xFFF;
        actor->unk50 = t;
        POS_Y(actor) -= rcos(t) << 7;
        if (D_800BFA22 >= 0x2E) {
            actor->subState++;
        }
        break;
    case 2:
        g_ScratchVectorA_SV.x = 0;
        v = &g_ScratchVectorA_SV;
        v->y = 0x5A;
        v->z = 0;
        f_PositionActorFromModelParts(actor, 1, S32_AT(o, 0xDC), S32_AT(o, 0xD0), v);
        if (D_800BFA22 >= 0x31) {
            actor->state = 3;
            f_AddItemWithMessage(0x19, 1);
            f_SpawnEffect1FAtTomba(actor);
        }
        break;
    }
    f_UpdatePickupBlinkRenderFlag(actor, 1);
    actor->active = 1;
    f_UpdateActorScaledModelTransforms(actor);
}

static inline void setmove4(Actor *actor, s32 x, s32 y, s32 z, s16 n) {
    actor->timer = n;
    actor->velX = (x << 4) / n;
    actor->unk50 = -0x2800;
    actor->unk52 = 0x280;
    actor->velY = (y << 4) / actor->timer;
    actor->velZ = (z << 4) / actor->timer;
}
void f_UpdateRewardFliesToTomba(u8 *a) {
    Tomba *tomba = g_Tomba;
    s32 st = a[6];

    switch (st) {
    case 0:
        a[6] = 1;
        { s32 x, y, z;
        x = tomba->x - S16_AT(a, 0x2E);
        { s32 gy = tomba->y; s32 ty = S16_AT(a, 0x32) + 0xC8;
        y = gy - ty; }
        z = tomba->z - S16_AT(a, 0x36);
        setmove4(a, x, y, z, 0x1E); }
        break;
    case 1:
        *(s32 *)(a + 0x2C) += S16_AT(a, 0x48) << 12;
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 12;
        *(s32 *)(a + 0x34) += S16_AT(a, 0x4C) << 12;
        *(s32 *)(a + 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x50) += U16_AT(a, 0x52);
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        *(s32 *)(a + 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x50) += U16_AT(a, 0x52);
        if (S16_AT(a, 0x32) >= tomba->y) {
            a[6]++;
        }
        break;
    case 3:
        f_AddItemWithMessage(0xA7, 1);
        f_DespawnGrabbedItem(a);
        a[4] = st;
        break;
    default:
        a[1] = 1;
        return;
    }
    a[1] = 1;
}

typedef struct { u16 a, b, c, d, e, f; } T82F4;
extern T82F4 D_8014489C[];
extern T82F4 D_80144248[];
extern T82F4 D_80144680[];
s32 f_FollowScriptedFlightPath(Actor *actor) {
    if (actor->behaviour == 0) {
        if (actor->timer >= 0x5A) {
            return 1;
        }
        actor->x = D_8014489C[actor->timer].d; 
        actor->y = D_8014489C[actor->timer].e; 
        actor->z = D_8014489C[actor->timer].f; 
        g_Camera_s16Array[1] = D_8014489C[actor->timer].a; 
        g_Camera_s16Array[3] = D_8014489C[actor->timer].b; 
        g_Camera_s16Array[5] = D_8014489C[actor->timer].c;
    } else if (actor->behaviour == 1) {
        if (actor->timer >= 0x5A) {
            return 1;
        }
        actor->x = D_80144248[actor->timer].d + 0x99; 
        actor->y = D_80144248[actor->timer].e + 0xF9; 
        actor->z = D_80144248[actor->timer].f; 
        g_Camera_s16Array[1] = D_80144248[actor->timer].a; 
        g_Camera_s16Array[3] = D_80144248[actor->timer].b; 
        g_Camera_s16Array[5] = D_80144248[actor->timer].c;
    } else {
        if (actor->timer >= 0x2D) {
            return 1;
        }
        actor->x = D_80144680[actor->timer].d; 
        actor->y = D_80144680[actor->timer].e; 
        actor->z = D_80144680[actor->timer].f; 
        g_Camera_s16Array[1] = D_80144680[actor->timer].a; 
        g_Camera_s16Array[3] = D_80144680[actor->timer].b; 
        g_Camera_s16Array[5] = D_80144680[actor->timer].c;
    }
    f_SetCameraFocusPosition(POS(actor));
    return 0;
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
extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u32 *g_RenderOrderingTables_u32Ptr;
#define primSetAddr(p, a) (((PrimTag *)(p))->addr = (u32)(a))
#define primGetAddr(p) ((u32)((PrimTag *)(p))->addr)
#define primAdd(ot, p) primSetAddr(p, primGetAddr(ot)), primSetAddr(ot, p)
/* Draws a line between two world points. */
void f_DrawWorldLine(u8 *a, u8 *b, s32 col) {
    s32 v[3];
    LineG3 *p;
    DrMode *q;
    s32 t;
    s32 n;
    s32 mid;
    u32 *o;
    u32 *o2;
    v[2] = f_ProjectPointToScreen(a, &v[0]);
    t = (v[2] + f_ProjectPointToScreen(b, &v[1])) / 2 + 0x10;
    n = t >> 10;
    v[2] = (t >> n) + (n << 9);
    if ((u32)(v[2] - 4) >= 0x7FC) {
        v[2] = -1;
    }
    mid = (v[0] + v[1]) / 2;
    if (v[2] > 0) {
        p = (LineG3 *)g_UiPrimitiveCursor_u8Ptr;
        *(s32 *)&p->r0 = col / 2;
        ((PrimTag *)p)->code = 0x58;
        *(s32 *)&p->r1 = col;
        *(s32 *)&p->r2 = 0;
        ((PrimTag *)p)->len = 7;
        p->p2 = 0;
        ((PrimTag *)p)->code |= 2;
        *(s32 *)&p->x0 = v[0];
        *(s32 *)&p->x1 = mid;
        *(s32 *)&p->x2 = v[1];
        p->pad = 0x55555555;
        o = (u32 *)((v[2] << 2) + (u32)g_RenderOrderingTables_u32Ptr);
        primAdd(o, p);
        g_UiPrimitiveCursor_u8Ptr += sizeof(LineG3);
        q = (DrMode *)g_UiPrimitiveCursor_u8Ptr;
        SetDrawMode(q, 0, 0, 0x120, 0);
        o2 = (u32 *)((v[2] << 2) + (u32)g_RenderOrderingTables_u32Ptr);
        primAdd(o2, q);
        g_UiPrimitiveCursor_u8Ptr += sizeof(DrMode);
    }
}

typedef struct { s16 pad[3]; s16 x, y, z; } Rec8664;
typedef struct { s16 x, y, z, p; } SV8664;
extern Rec8664 D_8014489C_Rec8664Array[];
extern Rec8664 D_80144248_Rec8664Array[];
extern Rec8664 D_80144680_Rec8664Array[];
extern u8 g_ViewMatrix_u8Array[];
void f_DrawFlightBeamPath(Actor *actor)
{
    SV8664 v0;
    SV8664 v1;
    s32 i;
    s32 j;
    Rec8664 *p;
    Rec8664 *q;
    Rec8664 *b;

    SetRotMatrix(g_ViewMatrix_u8Array);
    SetTransMatrix(g_ViewMatrix_u8Array);
    if (actor->behaviour == 0) {
        i = 0;
        j = 9;
        p = D_8014489C_Rec8664Array;
        b = p;
        q = p + 9;
        for (; i < 0x5A; i += 9, j += 9, p += 3, p += 3, p += 3, q += 3, q += 3, q += 3) {
            if (j >= 0x5A) {
                q = &b[0x59];
                j = 0x59;
            }
            v0.x = p->x;
            v0.y = p->y;
            v0.z = p->z;
            v1.x = q->x;
            v1.y = q->y;
            v1.z = q->z;
            f_DrawWorldLine(&v0, &v1, 0x103050);
        }
    } else if (actor->behaviour == 1) {
        i = 0;
        j = 9;
        p = D_80144248_Rec8664Array;
        b = p;
        q = p + 9;
        for (; i < 0x5A; i += 9, j += 9, p += 3, p += 3, p += 3, q += 3, q += 3, q += 3) {
            if (j >= 0x5A) {
                q = &b[0x59];
                j = 0x59;
            }
            v0.x = p->x + 0x99;
            v0.y = p->y + 0xF9;
            v0.z = p->z;
            v1.x = q->x + 0x99;
            v1.y = q->y + 0xF9;
            v1.z = q->z;
            f_DrawWorldLine(&v0, &v1, 0x103050);
        }
    } else {
        i = 0;
        j = 9;
        p = D_80144680_Rec8664Array;
        b = p;
        q = p + 9;
        for (; i < 0x2D; i += 9, j += 9, p += 3, p += 3, p += 3, q += 3, q += 3, q += 3) {
            if (j >= 0x2D) {
                q = &b[0x2C];
                j = 0x2C;
            }
            v0.x = p->x;
            v0.y = p->y;
            v0.z = p->z;
            v1.x = q->x;
            v1.y = q->y;
            v1.z = q->z;
            f_DrawWorldLine(&v0, &v1, 0x103050);
        }
    }
    v0.x = 0x1CC1;
    v0.y = -0xA28;
    v0.z = 0x1A40;
    f_DrawWorldLine(&v1, &v0, 0x103050);
}

extern u8 D_800BF9CB;
void f_UpdateFlightPathCutscene(Actor *actor)
{
    u8 *e;

    switch (actor->subState) {
    case 0:
        if ((D_800BF9CB >> actor->behaviour) & 1) {
            actor->subState = 1;
            g_ScriptedInteractionMode = 2;
            actor->timer = 0;
            {
                u8 *g = g_SceneState_u8Array;
                s32 one = 1;
                g[0x39] = one;
                g[1] = one;
            }
            f_SetCameraMode(8);
            f_FollowScriptedFlightPath(actor);
        }
        break;
    case 1:
        if (f_FollowScriptedFlightPath(actor)) {
            actor->state = 3;
            g_GameState_u8Array_4[0x1DC]++;
        } else {
            if ((actor->timer & 7) == 0) {
                AS_PTR(actor->linked) = f_SpawnTransientEffectAtFixedPosition(0x715, POS(actor), -0x5A);
            } else {
                e = actor->linked;
                *(s16 *)(e + 0x2C) = actor->x;
                *(s16 *)(e + 0x2E) = actor->y;
                *(s16 *)(e + 0x30) = actor->z;
            }
            (actor->timer)++;
        }
        break;
    }
    f_DrawFlightBeamPath(actor);
}

extern u8 D_8014CEF0[];
extern s32 g_FileTableEntry10;
extern void *g_FileTableEntry10_voidPtr;
extern u8 D_80017334[];
extern s8 *g_FileTable[];
extern u16 D_1F8000E2;
extern u8 g_EventTakeTheGrapple;
extern u8 D_8014D014[];
extern u8 D_80144D28[];
static inline void f_InitializeForestPropSprite5_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_8014CEF0, 5);
    p[0xD] = 1;
    p[0xB] = 0x11;
    *(s16 *)(p + 0x7A) = 0x1000;
    *(s16 *)(p + 0x7C) = 0x1000;
    *(s16 *)(p + 0x7E) = 0x1000;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xCE;
}
static inline void f_PulsePropScale_inl(u8 *a)
{
    s16 v;
    switch (a[6]) {
    default:
        break;
    case 0:
        a[6]++;
        *(s16 *)(a + 0x50) = 0;
        break;
    case 1:
        *(s16 *)(a + 0x50) = (*(s16 *)(a + 0x50) + 0x40) & 0xFFF;
        v = (rsin(*(s16 *)(a + 0x50)) >> 2) + 0x1400;
        *(s16 *)(a + 0x7A) = v;
        *(s16 *)(a + 0x7E) = v;
        *(s16 *)(a + 0x7C) = v;
        break;
    }
    a[1] = 1;
}
static inline void f_SpawnHangingChainActor_inl(u8 *a)
{
    void f_UpdateHangingChainActor();
    u8 *p;

    f_InitializeSinglePartActorModel(a, 0xC, 0x2A);
    *(s16 *)(a + 0x56) = 0x800;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x58) = 0;
    if (g_EventUseRockCrabsForBalance == 0xFF) {
        *(s16 *)(a + 0x32) = -0x2178;
        a[5] = 0x63;
    }
    p = f_AllocateActor(a, 1, 4, 0x17);
    if (p != NULL) {
        *(void **)(p + 0x1C) = f_UpdateHangingChainActor;
        p[3] = 0;
        p[0x28] |= 0x80;
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
    }
}
static inline void f_InitializeForestPropSprite9_inl(u8 *a) {
    VOIDP_AT(a, 0x3C) = g_FileTableEntry10_voidPtr;
    f_StartActorTimedFrameSequence(a, D_8014CEF0, 9);
    S16_AT(a, 0x5C) = 0;
    a[0xD] = 3;
    a[0xB] = 0x11;
    S16_AT(a, 0x7A) = 0x2800;
    S16_AT(a, 0x7C) = 0x2000;
    a[8] = 0x30;
    a[0x18] = a[0x19] = a[0x1A] = 0x40;
    S16_AT(a, 0x7E) = 0x2800;
    S16_AT(a, 0x5A) = 0;
    a[0x47] = 0;
    S16_AT(a, 0x60) = 150;
}
static inline void f_UpdateDonglinInteriorQuestObjectState2_inl(u8 *a)
{
    s32 s = a[5];
    u8 *g;

    switch (s) {
    case 0:
        if (g_EventTakeTheGrapple == 0xFF) {
            a[5] = 1;
        }
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction()) {
            a[5]++;
            f_BeginScriptedInteractionAudio(1, 1);
            g = (u8 *)&g_GameState;
            g[0x1AD] |= 1;
            f_InitializeActorScript(a, D_8014D014, D_80144D28);
            a[0x70] = s;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[4] = 3;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
static inline void f_InitializePropModel4COr4D_inl(u8 *p)
{
    if (g_EventMoreBlueForThePicture != 0xFF) {
        f_InitializeSinglePartActorModel(p, 0xC, 0x4C);
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x4D);
    }
    *(s16 *)(p + 0x56) = -0x244;
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void f_UpdateQuestObjectFlashStages_inl(u8 *p)
{
    switch (p[5]) {
    case 0:
        f_UpdateQuestObjectFlashScene(p);
        break;
    case 1:
        f_UpdateQuestObjectWhiteOut(p);
        break;
    case 2:
        break;
    }
    f_TestAndQueueActorForRender(p);
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void f_InitializeThrownPropSprite_inl(u8 *a)
{
    *(s32 *)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8014CEF0, a[0x5E] + 0x12);
    a[0xD] = 1;
    a[0xB] = 0x11;
    *(s16 *)(a + 0x7A) = 0x1000;
    *(s16 *)(a + 0x7C) = 0x1000;
    *(s16 *)(a + 0x7E) = 0x1000;
    a[8] = 0xFB;
    *(s16 *)(a + 0x2E) = 0x5D33;
    *(s16 *)(a + 0x32) = -0x1C20;
    *(s16 *)(a + 0x36) = 0x412C;
    *(s16 *)(a + 0x4A) = -0x2800;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    *(s16 *)(a + 0x50) = 0x280;
    *(s16 *)(a + 0x32) += 0x64;
}
static inline void f_InitializeForestPropModel47_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x47);
    p[0xD] |= 4;
    (*(u8 **)(p + 0xC0))[0x3F] = 0xF6;
    *(s16 *)(p + 0x2E) = 0x2380;
    *(s16 *)(p + 0x32) = -0xC76;
    *(s16 *)(p + 0x36) = 0x34D4;
}
static inline void f_BreakPropAtQuestStep6_inl(void *arg0) {
    if (f_TestAndQueueActorForRender(arg0) != 0) {
        f_UpdateActorUnscaledModelTransforms(arg0);
    }
    if (g_GameState.pad1[0x162] == 6) {
        g_GameState.pad1[0x162] = 7;
        f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), arg0 + 0x2C, 0x700, 0x24);
        f_PlaySoundEffect(0xC, 0, 0);
        S8_AT(arg0, 4) = 3;
    }
}
static inline void f_InitializeForestPropModel59_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x59);
    p[0xD] |= 4;
    (*(u8 **)(p + 0xC0))[0x3F] = 0x20;
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void f_InitializeRewardPropAtOwner_inl(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    f_InitializeSinglePartActorModel(a, 0xC, 0x1C);
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x2E) = *(s16 *)(o + 0x2E);
    *(s16 *)(a + 0x32) = *(s16 *)(o + 0x32) - 0x50;
    *(s16 *)(a + 0x36) = *(s16 *)(o + 0x36);
    f_SetPickupWhiteTintEnabled(a, 1);
    *(s16 *)(a + 0xB8) = 0;
    *(s16 *)(a + 0xBA) = 0;
    *(s16 *)(a + 0xBC) = 0;
}
static inline void f_InitializeForestPropSparkle_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = (s32)g_FileTable[0];
    f_StartActorTimedFrameSequence(p, D_80017334, 0x17C);
    p[0xB] = 0x11;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x7A) = 0x1400;
    *(s16 *)(p + 0x7C) = 0x1400;
    *(s16 *)(p + 0x7E) = 0x1400;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
}
static inline void f_InitializeForestPropSparkleKeepX_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = (s32)g_FileTable[0];
    f_StartActorTimedFrameSequence(p, D_80017334, 0x17C);
    p[0xB] = 0x11;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x7A) = 0x1400;
    *(s16 *)(p + 0x7C) = 0x1400;
    *(s16 *)(p + 0x7E) = 0x1400;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    p[0x5E] = p[0x2E];
}
/* Shared lifecycle for many Donglin interior quest objects, including Treasure House props, Rock Crab balance
 * objects, the Snow Firefly box, Potato Bug state, and other mode-selected actors. */
void f_UpdateDonglinInteriorQuestObjectActor(u8 *a)
{
    u8 *g;
    u8 *p;
    s32 i;
    s32 s;

    switch (a[4]) {
    case 0: /* set up, by kind (a[3]) */
        a[4] = 1;
        switch (a[3]) {
        case 0:
            f_InitializeForestPropSprite5_inl(a);
            break;
        case 1:
            *(s32 *)(a + 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014CEF0, 6);
            a[0xD] = 1;
            S16_AT(a, 0x5C) = 0;
            a[0xB] = 0x10;
            S16_AT(a, 0x5A) = 0;
            a[0x47] = 0;
            a[8] = 0;
            break;
        case 2:
            break;
        case 3:
            f_InitializeThreePartForestObject(a);
            break;
        case 4:
            f_InitializeTwoPartQuestObject(a);
            break;
        case 5:
            f_InitializeSinglePartActorModel(a, 0xC, 0x26);
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = 0x800;
            S16_AT(a, 0x58) = 0;
            break;
        case 6:
            f_SpawnHangingChainActor_inl(a);
            break;
        case 7:
            f_InitializeForestPropSprite9_inl(a);
            break;
        case 8:
            f_InitializeScaledThreePartObject(a);
            break;
        case 9:
            f_InitializePropModel4COr4D_inl(a);
            break;
        case 10: /* the box of the snow fireflies: closed, open, or with the ones caught so far */
            g = (u8 *)&g_GameState;
            if (g[0xB1] == 0xFF) {
                if (g[0xB2] == 0xFF || g[0x294] != 0) {
                    f_InitializeSinglePartActorModel(a, 0xC, 0x48);
                    a[5] = 2;
                } else {
                    f_InitializeSinglePartActorModel(a, 0xC, 0x49);
                    a[5] = 1;
                }
            } else {
                f_InitializeSinglePartActorModel(a, 0xC, 0x48);
                a[5] = 0;
                for (i = 0; i < g[0x1B1] && i < 10; i++) {
                    f_SpawnDonglinSnowFireflyActor(a + 0x2C, 1, 0);
                }
            }
            break;
        case 11:
            f_InitializeThrownPropSprite_inl(a);
            break;
        case 12:
            f_InitializeTwoPartModel4A(a);
            break;
        case 13:
            f_InitializeForestPropModel47_inl(a);
            break;
        case 14:
            f_InitializeForestPropModel59_inl(a);
            break;
        case 15:
            f_InitializeRewardPropAtOwner_inl(a);
            break;
        case 16:
            f_InitializeForestPropSparkle_inl(a);
            break;
        case 17:
            f_InitializeForestPropSparkleKeepX_inl(a);
            break;
        }
        break;
    case 1: /* every frame */
        switch (a[3]) {
        case 0:
            f_PulsePropScale_inl(a);
            break;
        case 1:
            f_AdvanceActorTimedFrameSequence(a);
            a[1] = 1;
            break;
        case 2:
            break;
        case 3:
            f_UpdateForestObjectOpensAndDrops(a);
            break;
        case 4: /* needs the step of the scene (D_800BFA22): blinks before */
            switch (a[5]) {
            case 0:
                if (D_800BFA22 == 0) {
                    a[5] = 1;
                } else {
                    a[5] = 2;
                }
                break;
            case 1:
                if (D_800BFA22 != 0) {
                    a[5] = 2;
                    a[6] = 0;
                } else {
                    a[1] = 1;
                    f_UpdateActorUnscaledModelTransforms(a);
                    f_UpdatePickupBlinkRenderFlag(a, 1);
                }
                break;
            case 2:
                f_UpdateQuestObjectOpenedByScript(a);
                break;
            }
            break;
        case 5:
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 6: /* comes down at step 0x19 until step 0x1A */
            switch (a[5]) {
            case 0:
                if (D_800BFA22 >= 0x19) {
                    a[5] = 1;
                    S16_AT(a, 0x4A) = 0;
                }
                break;
            case 1:
                *(s32 *)(a + 0x30) -= S16_AT(a, 0x4A) << 8;
                S16_AT(a, 0x4A) += 0x100;
                if (S16_AT(a, 0x4A) > 0x1000) {
                    S16_AT(a, 0x4A) = 0x1000;
                }
                if (D_800BFA22 >= 0x1A) {
                    a[5]++;
                }
                break;
            case 2:
                break;
            }
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 7: /* a flame on another actor: goes out when it dies (p[0x5E]) */
            p = *(u8 **)(a + 0x10);
            switch (a[5]) {
            case 0:
                if (p[0x5E] == 1) {
                    a[5] = p[0x5E];
                }
                break;
            case 1:
                S16_AT(a, 0x60) -= 10;
                S16_AT(a, 0x7C) -= 0x200;
                a[0x18] += 0x10;
                a[0x19] += 0x10;
                a[0x1A] += 0x10;
                if (a[0x18] == 0) {
                    a[4] = 3;
                }
                break;
            }
            S16_AT(a, 0x2E) = S16_AT(p, 0x2E);
            S16_AT(a, 0x32) = S16_AT(p, 0x32) - S16_AT(a, 0x60);
            S16_AT(a, 0x36) = S16_AT(p, 0x36);
            a[1] = p[1];
            f_AdvanceActorTimedFrameSequence(a);
            break;
        case 8: /* three steps, then it can be taken */
            f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - S16_AT(a, 0x32)));
            s = a[5];
            switch (s) {
            case 0:
                if (f_ShrinkQuestObjectStage1(a) != 0) {
                    a[5]++;
                }
                break;
            case 1:
                if (f_ShrinkQuestObjectStage2(a) != 0) {
                    a[5]++;
                }
                break;
            case 2:
                if (f_ShrinkQuestObjectStage3(a) != 0) {
                    a[4] = s;
                    a[5] = 0;
                }
                break;
            }
            f_UpdateActorScaledModelTransforms(a);
            break;
        case 9: /* changes its model once */
            if ((g_GameState.pad1[0x62] != 0xFF) && (g_GameState.pad1[0x62] & 4)) {
                g_GameState.pad1[0x62] &= 0xFB;
                f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x4D);
            }
            f_TestAndQueueActorForRender(a);
            break;
        case 10:
            f_UpdateQuestObjectFlashStages_inl(a);
            break;
        case 11: /* jumps up and falls on part 7 of the actor it belongs to */
            a[1] = 1;
            p = *(u8 **)(a + 0x10);
            switch (a[5]) {
            case 0:
                S16_AT(a, 0x4A) += S16_AT(a, 0x50);
                if (S16_AT(a, 0x4A) > 0) {
                    S16_AT(a, 0x50) = S16_AT(a, 0x50) >> 2;
                    a[5]++;
                }
                *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
                break;
            case 1:
                S16_AT(a, 0x4A) += S16_AT(a, 0x50);
                *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
                if (*(s32 *)(*(u8 **)(p + 0xDC) + 0x30) - 0x3C < S16_AT(a, 0x32)) {
                    a[5]++;
                }
                break;
            case 2:
                S16_AT(a, 0x2E) = S16_AT(*(u8 **)(p + 0xDC), 0x2C);
                S16_AT(a, 0x32) = S16_AT(*(u8 **)(p + 0xDC), 0x30) - 0xF;
                S16_AT(a, 0x36) = S16_AT(*(u8 **)(p + 0xDC), 0x34);
                break;
            }
            break;
        case 12:
            f_UpdateObjectHandedOver(a);
            break;
        case 13:
            f_BreakPropAtQuestStep6_inl(a);
            break;
        case 14:
            f_TestAndQueueActorForRender(a);
            break;
        case 15:
            f_UpdateFloatingRewardObject(a);
            break;
        case 16:
            f_UpdateRewardFliesToTomba(a);
            break;
        case 17:
            f_UpdateFlightPathCutscene(a);
            break;
        }
        break;
    case 2:
        if (a[3] == 8) {
            f_UpdateDonglinInteriorQuestObjectState2_inl(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_InitializeForestPropSprite5(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8014CEF0, 5);
    actor->renderMode = 1;
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x1000;
    actor->unk7C = 0x1000;
    actor->unk7E = 0x1000;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xCE;
}

void f_PulsePropScale(u8 *a)
{
    s16 v;
    switch (a[6]) {
    default:
        break;
    case 0:
        a[6]++;
        *(s16 *)(a + 0x50) = 0;
        break;
    case 1:
        *(s16 *)(a + 0x50) = (*(s16 *)(a + 0x50) + 0x40) & 0xFFF;
        v = (rsin(*(s16 *)(a + 0x50)) >> 2) + 0x1400;
        *(s16 *)(a + 0x7A) = v;
        *(s16 *)(a + 0x7E) = v;
        *(s16 *)(a + 0x7C) = v;
        break;
    }
    a[1] = 1;
}

void f_UpdateKomaPigForestHandsActor();
/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8014CEF0, 6);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_ShowTimedFrameSprite(void *arg0) {
    f_AdvanceActorTimedFrameSequence();
    S8_AT(arg0, 1) = 1;
}

s32 f_SpawnDonglinInteriorQuestObjectActorTypeF(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateDonglinInteriorQuestObjectActor;
        r->subtype = 0xF;
        r->poolFlags |= 0x80;
    }
    return 1;
}

void f_RenderBlinkingQuestObject(Actor *actor) {
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms();
    f_UpdatePickupBlinkRenderFlag(actor, 1);
}

void f_UpdateScriptedQuestObject(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA22 == 0) {
            actor->subState = 1;
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        if (D_800BFA22 != 0) {
            actor->subState = 2;
            actor->step = 0;
            break;
        }
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        f_UpdatePickupBlinkRenderFlag(actor, 1);
        break;
    case 2:
        f_UpdateQuestObjectOpenedByScript(actor);
        break;
    }
}

void f_InitializeQuestObjectModel26(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x26);
    actor->rotX = 0;
    actor->rotY = 0x800;
    actor->rotZ = 0;
}

void f_ShowUnscaledModel_80119974(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
}

void f_UpdateHangingChainActor();
void f_SpawnHangingChainActor(Actor *actor)
{
    Actor *p;

    f_InitializeSinglePartActorModel(actor, 0xC, 0x2A);
    actor->rotY = 0x800;
    S16_AT(actor, 0x54) = 0;
    S16_AT(actor, 0x58) = 0;
    if (g_EventUseRockCrabsForBalance == 0xFF) {
        actor->y = -0x2178;
        actor->subState = 0x63;
    }
    p = f_AllocateActor(actor, 1, 4, 0x17);
    if (p != NULL) {
        VOIDP_AT(p, 0x1C) = f_UpdateHangingChainActor;
        p->subtype = 0;
        p->poolFlags |= 0x80;
        p->x = actor->x;
        p->y = actor->y;
        p->z = actor->z;
    }
}

void f_UpdateQuestObjectRise(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (D_800BFA22 >= 0x19) {
            actor->subState = 1;
            actor->velY = 0;
        }
        break;
    case 1:
        POS_Y(actor) -= actor->velY << 8;
        actor->velY += 0x100;
        if (actor->velY > 0x1000) {
            actor->velY = 0x1000;
        }
        if (D_800BFA22 >= 0x1A) {
            actor->subState++;
        }
        break;
    case 2:
        break;
    }
    actor->active = 1;
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_UpdateDonglinInteriorQuestObjectActor();
u8 *f_SpawnDonglinInteriorQuestObjectActorType7(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 0, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateDonglinInteriorQuestObjectActor;
        r->subtype = 7;
    }
    return r;
}

void f_InitializeForestPropSprite9(Actor *actor) {
    actor->resource = g_FileTableEntry10_voidPtr;
    f_StartActorTimedFrameSequence(actor, D_8014CEF0, 9);
    actor->spriteClut = 0;
    actor->renderMode = 3;
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x2800;
    actor->unk7C = 0x2000;
    actor->partFrame = 0x30;
    actor->tintR = actor->tintG = actor->tintB = 0x40;
    actor->unk7E = 0x2800;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->unk60 = 150;
}

void f_FadeSpriteAboveOwner(u8 *a) {
    u8 *b = PTR_AT(a, 0x10);
    switch (a[5]) {
    case 0:
        if (b[0x5E] == 1) {
            a[5] = 1;
        }
        break;
    case 1:
        U16_AT(a, 0x60) -= 10;
        U16_AT(a, 0x7C) -= 0x200;
        a[0x18] += 0x10;
        a[0x19] += 0x10;
        a[0x1A] += 0x10;
        if (a[0x18] == 0) {
            a[4] = 3;
        }
        break;
    }
    U16_AT(a, 0x2E) = U16_AT(b, 0x2E);
    U16_AT(a, 0x32) = U16_AT(b, 0x32) - U16_AT(a, 0x60);
    U16_AT(a, 0x36) = U16_AT(b, 0x36);
    a[1] = b[1];
    f_AdvanceActorTimedFrameSequence(a);
}

void f_UpdateShrinkingQuestObject(Actor *actor)
{
    s32 s;

    f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(D_1F8000E2 - actor->y));
    s = actor->subState;
    switch (s) {
    case 0:
        if (f_ShrinkQuestObjectStage1(actor) != 0) {
            actor->subState++;
        }
        break;
    case 1:
        if (f_ShrinkQuestObjectStage2(actor) != 0) {
            actor->subState++;
        }
        break;
    case 2:
        if (f_ShrinkQuestObjectStage3(actor) != 0) {
            actor->state = s;
            actor->subState = 0;
        }
        break;
    }
    f_UpdateActorScaledModelTransforms(actor);
}

void f_UpdateDonglinInteriorQuestObjectState2(Actor *actor)
{
    s32 s = actor->subState;
    u8 *g;

    switch (s) {
    case 0:
        if (g_EventTakeTheGrapple == 0xFF) {
            actor->subState = 1;
        }
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction()) {
            actor->subState++;
            f_BeginScriptedInteractionAudio(1, 1);
            g = (u8 *)&g_GameState;
            g[0x1AD] |= 1;
            f_InitializeActorScript(actor, D_8014D014, D_80144D28);
            actor->scriptStatus = s;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

void f_InitializePropModel4COr4D(Actor *actor)
{
    if (g_EventMoreBlueForThePicture != 0xFF) {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x4C);
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x4D);
    }
    actor->rotY = -0x244;
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_UpdateFireflyBoxModel(Actor *actor) {
    if ((g_GameState.pad1[0x62] != 0xFF) && (g_GameState.pad1[0x62] & 4)) {
        g_GameState.pad1[0x62] &= 0xFB;
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x4D);
    }
    f_TestAndQueueActorForRender(actor);
}

u8 *f_SpawnDonglinSnowFireflyActor();
void f_InitializeFireflyBox(Actor *actor) {
    s32 i;
    if (g_GameState.pad1[0xB0] == 0xFF) {
        if (g_GameState.pad1[0xB1] == 0xFF || g_GameState.itemCounts[0x50] != 0) {
            f_InitializeSinglePartActorModel(actor, 0xC, 0x48);
            actor->subState = 2;
        } else {
            f_InitializeSinglePartActorModel(actor, 0xC, 0x49);
            actor->subState = 1;
        }
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x48);
        actor->subState = 0;
        for (i = 0; i < g_GameState.pad1[0x1B0]; i++) {
            if (i >= 0xA) break;
            f_SpawnDonglinSnowFireflyActor(POS(actor), 1, 0);
        }
    }
}

extern u16 g_TombaX_s8Array;
extern u16 g_TombaZ_s8Array;
void f_UpdateQuestObjectFlashStages(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        f_UpdateQuestObjectFlashScene(actor);
        break;
    case 1:
        f_UpdateQuestObjectWhiteOut(actor);
        break;
    case 2:
        break;
    }
    f_TestAndQueueActorForRender(actor);
    f_UpdateActorUnscaledModelTransforms(actor);
}

u8 *f_SpawnDonglinInteriorQuestObjectActorTypeB(Actor *a0, u8 a1)
{
    u8 *r = f_AllocateActorRecordByType(0, 3, 1);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x10;
    r[3] = 0xB;
    r[0x5E] = a1;
    *(void **)(r + 0x1C) = f_UpdateDonglinInteriorQuestObjectActor;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
}

void f_InitializeThrownPropSprite(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8014CEF0, actor->behaviour + 0x12);
    actor->renderMode = 1;
    actor->renderKind = 0x11;
    S16_AT(actor, 0x7A) = 0x1000;
    actor->unk7C = 0x1000;
    actor->unk7E = 0x1000;
    actor->partFrame = 0xFB;
    actor->x = 0x5D33;
    actor->y = -0x1C20;
    actor->z = 0x412C;
    actor->velY = -0x2800;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->unk50 = 0x280;
    actor->y += 0x64;
}

void f_UpdateItemRaisedByOwner(u8 *a)
{
    u8 *o;

    a[1] = 1;
    o = *(u8 **)(a + 0x10);
    switch (a[5]) {
    case 0:
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) > 0) {
            S16_AT(a, 0x50) = S16_AT(a, 0x50) >> 2;
            a[5]++;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        break;
    case 1:
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S32_AT(*(u8 **)(o + 0xDC), 0x30) - 0x3C < S16_AT(a, 0x32)) {
            a[5]++;
        }
        break;
    case 2:
        U16_AT(a, 0x2E) = U16_AT(*(u8 **)(o + 0xDC), 0x2C);
        U16_AT(a, 0x32) = U16_AT(*(u8 **)(o + 0xDC), 0x30) - 0xF;
        U16_AT(a, 0x36) = U16_AT(*(u8 **)(o + 0xDC), 0x34);
        break;
    }
}

void f_InitializeForestPropModel47(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x47);
    actor->renderMode |= 4;
    (actor->parts[0])[0x3F] = 0xF6;
    actor->x = 0x2380;
    actor->y = -0xC76;
    actor->z = 0x34D4;
}

void f_BreakPropAtQuestStep6(Actor *actor) {
    if (f_TestAndQueueActorForRender() != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
    if (g_GameState.pad1[0x162] == 6) {
        g_GameState.pad1[0x162] = 7;
        f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0x700, 0x24);
        f_PlaySoundEffect(0xC, 0, 0);
        actor->state = 3;
    }
}

void f_InitializeForestPropModel59(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x59);
    actor->renderMode |= 4;
    (actor->parts[0])[0x3F] = 0x20;
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_InitializeRewardPropAtOwner(Actor *actor)
{
    u8 *o = actor->linked;

    f_InitializeSinglePartActorModel(actor, 0xC, 0x1C);
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->x = *(s16 *)(o + 0x2E);
    actor->y = *(s16 *)(o + 0x32) - 0x50;
    actor->z = *(s16 *)(o + 0x36);
    f_SetPickupWhiteTintEnabled(actor, 1);
    actor->scaleX = 0;
    actor->scaleY = 0;
    actor->scaleZ = 0;
}

void f_InitializeForestPropSparkle(Actor *actor)
{
    AS_S32(actor->resource) = (s32)g_FileTable[0];
    f_StartActorTimedFrameSequence(actor, D_80017334, 0x17C);
    actor->renderKind = 0x11;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    S16_AT(actor, 0x7A) = 0x1400;
    actor->unk7C = 0x1400;
    actor->unk7E = 0x1400;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_InitializeForestPropSparkleKeepX(Actor *actor)
{
    AS_S32(actor->resource) = (s32)g_FileTable[0];
    f_StartActorTimedFrameSequence(actor, D_80017334, 0x17C);
    actor->renderKind = 0x11;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    S16_AT(actor, 0x7A) = 0x1400;
    actor->unk7C = 0x1400;
    actor->unk7E = 0x1400;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->behaviour = U8_AT(actor, 0x2E);
}

void f_InitializeDriftingSpriteMotion(Actor *a);
void f_UpdateDriftingSpriteActor(Actor *actor) {
    s32 r;
    switch (actor->state) {
    case 0:
        if (actor->timer != 0) {
            actor->timer--;
            break;
        }
        r = rand() & 3;
        if (actor->subtype == 0 && !(g_PurifiedAreas & 0x40)) {
            actor->spriteClut = 0;
        } else {
            actor->spriteClut = 0x75E7;
        }
        actor->renderKind = 0x12;
        actor->renderMode = 0;
        actor->unk5A = 0;
        actor->partFrame = 0xC4;
        actor->state++;
        actor->timer = (rand() & 0x1F) + 0x1E;
        actor->unk60 = 1;
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        f_InitializeDriftingSpriteMotion(actor);
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014CEF0, r | 0xC);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        actor->timer--;
        if (actor->active == 0 || actor->timer <= 0) {
            actor->state = 3;
            break;
        }
        POS_X(actor) += actor->speed * actor->velX;
        POS_Z(actor) += actor->speed * actor->velZ;
        actor->y += actor->velY >> 8;
        actor->rotX += actor->unk4E;
        actor->velY += actor->unk50;
        if (actor->subtype == 0) {
            if (actor->velY <= actor->unk60) {
                f_InitializeDriftingSpriteMotion(actor);
            }
        } else {
            if (actor->velY >= actor->unk60) {
                actor->velY = actor->unk60;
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

extern void f_UpdateDriftingSpriteActor();
void f_SpawnDriftingSprites(u8 *p, s32 kind)
{
    s32 n = (rand() & 3) + 2;
    Actor *a;
    s32 r;

    for (; n >= 0; n--) {
        a = (u8 *)f_AllocateActor(0, 0, 3, 0x11);
        if (a == 0) {
            break;
        }
        *(void (**)())((u8 *)&a->callback) = f_UpdateDriftingSpriteActor;
        r = rand();
        a->timer = n;
        a->subtype = kind;
        if ((kind & 0xFF) == 1) {
            a->poolFlags |= 0x80;
            a->x = U16_AT(p, 2);
            a->y = U16_AT(p, 6) - (r & 0x3F);
            a->z = U16_AT(p, 0xA) - (r & 0x3F);
        } else {
            a->x = U16_AT(p, 2);
            a->y = U16_AT(p, 6) - (r & 0xF0);
            a->z = U16_AT(p, 0xA) + (r & 0xF0);
        }
    }
}

void f_InitializeDriftingSpriteMotion(Actor *actor) {
    s16 r = rand();

    if (r & 1) {
        actor->speed = 0x800;
    } else {
        actor->speed = -0x800;
    }
    if (r & 2) {
        actor->unk4E = 0x180;
    } else {
        actor->rotX = 0;
        actor->unk4E = 0;
    }
    actor->speed += r & 0x300;
    if (actor->subtype == 0) {
        actor->velY = (r & 0x700) + 0x1000;
        actor->unk50 = (r & 0x30) - 0x100;
        actor->unk60 = -0x400 - (r & 0x70);
    } else {
        s16 k = -0xA00;

        actor->velY = k - (r & 0x700);
        actor->unk50 = (r & 0x30) + 0xC0;
        actor->unk60 = 0x1000;
    }
}

void f_UpdateHiveUpperThread(Actor *actor) {
    u8 *p = actor->linked;
    u8 *m;
    s16 *g;
    s32 dx, dy, dz;
    if (p[0x5E] != 0) {
        actor->state = 3;
        return;
    }
    if ((actor->active = p[1]) == 0) {
        f_TestAndQueueActorForRender(actor);
    }
    if (actor->active == 0) {
        return;
    }
    g = g_Camera_s16Array;
    m = *(u8 **)(p + 0xC0) + 0x18;
    dx = g[0x14] >> 8;
    dy = g[0x15] >> 8;
    dz = g[0x16] >> 8;
    actor->unk60 = actor->unk66 = *(u16 *)(m + 0x14) - ((*(s16 *)(m + 2) * 3) >> 6);
    actor->unk62 = actor->unk68 = *(u16 *)(m + 0x18) - ((*(s16 *)(m + 8) * 3) >> 6);
    actor->unk64 = actor->unk6A = *(u16 *)(m + 0x1C) - ((*(s16 *)(m + 0xE) * 3) >> 6);
    actor->unk6C = actor->scriptCommand = *(u16 *)(p + 0x60);
    actor->unk6E = actor->scriptArg1 = *(u16 *)(p + 0x62);
    S16_AT(actor, 0x70) = actor->scriptArg2 = *(u16 *)(p + 0x64);
    actor->unk60 -= dx;
    actor->unk62 -= dy;
    actor->unk64 -= dz;
    actor->unk66 += dx;
    actor->unk68 += dy;
    actor->unk6A += dz;
    actor->unk6C -= dx;
    actor->unk6E -= dy;
    S16_AT(actor, 0x70) -= dz;
    actor->scriptCommand += dx;
    actor->scriptArg1 += dy;
    actor->scriptArg2 += dz;
}

/* f_UpdateHiveLowerThread, inlined */
static inline void f_UpdateHiveLowerThread_inl(Actor *actor) {
    u8 temp_v0;
    void *temp_v1;

    temp_v1 = actor->linked;
    temp_v0 = U8_AT(temp_v1, 1);
    actor->active = temp_v0;
    if (temp_v0 & 0xFF) {
        actor->unk60 = (u16) U16_AT(temp_v1, 0x2E);
        actor->unk62 = (u16) U16_AT(temp_v1, 0x32);
        actor->unk64 = (s16) (U16_AT(temp_v1, 0x36) - 4);
        actor->unk66 = (u16) U16_AT(temp_v1, 0x2E);
        actor->unk68 = (u16) U16_AT(temp_v1, 0x32);
        actor->unk6A = (s16) (U16_AT(temp_v1, 0x36) + 4);
        actor->unk6C = (u16) U16_AT(temp_v1, 0x6A);
        actor->unk6E = (u16) U16_AT(temp_v1, 0x6C);
        S16_AT(actor, 0x70) = (s16) (U16_AT(temp_v1, 0x6E) - 4);
        actor->scriptCommand = (u16) U16_AT(temp_v1, 0x6A);
        actor->scriptArg1 = (u16) U16_AT(temp_v1, 0x6C);
        actor->scriptArg2 = (s16) (U16_AT(temp_v1, 0x6E) + 4);
    }
}
void f_UpdateHiveThreadActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->renderKind = 0x14;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateHiveUpperThread(actor);
            break;
        case 1:
            f_UpdateHiveLowerThread_inl(actor);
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

void f_UpdateHiveThreadActor();
u8 *f_SpawnHiveThread(Actor *parent)
{
    Actor *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    VOIDP_AT(p, 0x1C) = f_UpdateHiveThreadActor;
    p->subtype = 0;
    VOIDP_AT(p, 0x10) = parent;
    AS_S32(p->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_8014CEF0, 7);
    p->renderMode = 0;
    p->spriteClut = 0;
    p->unk5A = 0;
    p->unk47 = 0;
    p->partFrame = 0;
        return p;
    }
    return NULL;
}

s32 f_ReturnZeroForDoorTrigger(void) {
    return 0;
}

void f_UpdateHiveLowerThread(void *arg0) {
    u8 temp_v0;
    void *temp_v1;

    temp_v1 = VOIDP_AT(arg0, 0x10);
    temp_v0 = U8_AT(temp_v1, 1);
    U8_AT(arg0, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        U16_AT(arg0, 0x60) = (u16) U16_AT(temp_v1, 0x2E);
        U16_AT(arg0, 0x62) = (u16) U16_AT(temp_v1, 0x32);
        S16_AT(arg0, 0x64) = (s16) (U16_AT(temp_v1, 0x36) - 4);
        U16_AT(arg0, 0x66) = (u16) U16_AT(temp_v1, 0x2E);
        U16_AT(arg0, 0x68) = (u16) U16_AT(temp_v1, 0x32);
        S16_AT(arg0, 0x6A) = (s16) (U16_AT(temp_v1, 0x36) + 4);
        U16_AT(arg0, 0x6C) = (u16) U16_AT(temp_v1, 0x6A);
        U16_AT(arg0, 0x6E) = (u16) U16_AT(temp_v1, 0x6C);
        S16_AT(arg0, 0x70) = (s16) (U16_AT(temp_v1, 0x6E) - 4);
        U16_AT(arg0, 0x72) = (u16) U16_AT(temp_v1, 0x6A);
        U16_AT(arg0, 0x74) = (u16) U16_AT(temp_v1, 0x6C);
        S16_AT(arg0, 0x76) = (s16) (U16_AT(temp_v1, 0x6E) + 4);
    }
}

extern u8 D_800BFA1C;
extern u16 D_80144E10[][3];
void f_UpdateSpiritsEyeQuestActor();
/* Allocates one of the three captured Forest Entrance ghost quest actors. An uncaught ghost starts at its
 * source actor and enters the Spirit's Eye sequence; an already-caught ghost starts at its indexed fixed
 * position for scene restoration or the Treasure House guard encounter. Completed guard-damage stages are
 * suppressed. */
u8 *f_SpawnCapturedForestGhostQuestActor(Actor *actor, s32 k) {
    u8 *g = (u8 *)&g_GameState;
    s32 flags = g[0x1A4];
    s32 done = (flags >> k) & 1;
    Actor *p;

    if ((u32)(flags & 7) < 7) {
        if (k == 2) {
            if (!(flags & 2)) {
                k = 1;
            }
        } else if (k == 1) {
            if (flags & 4) {
                k = 2;
            }
        }
    } else {
        if (k == 1 && g[0x1AC] >= 2) {
            return 0;
        }
        if (k == 0 && D_800BFA1C != 0) {
            return 0;
        }
    }
    p = f_AllocateActor(0, 1, 3, 0x1F);
    if (p != 0) {
        AS_S32(p->callback) = (s32)f_UpdateSpiritsEyeQuestActor;
        p->subtype = k;
        if (!done) {
            p->x = actor->x;
            p->y = actor->y;
            p->z = actor->z;
            p->behaviour = 0;
        } else {
            p->x = D_80144E10[k][0];
            p->y = D_80144E10[k][1];
            p->z = D_80144E10[k][2];
            p->behaviour = 1;
        }
    }
    return p;
}

typedef struct {
    s16 x, y, z;
} EyeVec;
extern EyeVec D_80144E10_EyeVecArray[];
extern u8 D_800BF841;
extern s16 D_801003F8;
/* Runs the captured Forest Entrance ghost's camera-controlled insertion into the Spirit's Eye. It moves the
 * indexed ghost to its fixed destination, queues message 0x3D, 0x3E, or 0x3F, and starts event 0x1C for the
 * first ghost or completes it for the third before restoring ordinary camera control. */
void f_RunCapturedForestGhostSpiritsEyeInsertion(u8 *a)
{
    EyeVec *tbl;
    s32 dx;
    u8 *st;
    s32 dy;

    switch (a[5]) {
    case 0:
        a[5]++;
        f_PlaySoundEffect(0x94, -0xA, -0x1E);
        g_ScriptedInteractionMode = 2;
        D_800BF841 = 1;
        g_CameraState_mode_u8 = 8;
        f_SetCameraFocusPosition(a + 0x2C);
        S16_AT(a, 0x44) = -0x3000;
        S16_AT(a, 0x40) = 0x28;
        S16_AT(a, 0x60) = U16_AT(a, 0x2E);
        S16_AT(a, 0x62) = U16_AT(a, 0x32);
        S16_AT(a, 0x64) = U16_AT(a, 0x36);
        dy = D_80144E10_EyeVecArray[a[3]].y - S16_AT(a, 0x32);
        S16_AT(a, 0x4A) = (dy << 8) / (dy / (-S16_AT(a, 0x44) >> 8) + 1);
    case 1:
        tbl = D_80144E10_EyeVecArray;
        if (S16_AT(a, 0x32) < tbl[a[3]].y) {
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        }
        S32_AT(a, 0x2C) += S16_AT(a, 0x44) * S16_AT(a, 0x48);
        S32_AT(a, 0x34) += S16_AT(a, 0x44) * S16_AT(a, 0x4C);
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        if (--S16_AT(a, 0x40) == 0) {
            s32 dz;
            u8 *p;
            p = g_CameraState_u8Array;
            p[0x64] = 2;
            S16_AT(p, 0x6E) = 0x80;
            S16_AT(p, 0x70) = -0x140;
            S16_AT(p, 0x6C) = D_801003F8 * 5;
            S16_AT(p, 0x3A) = tbl[a[3]].x;
            S16_AT(p, 0x3E) = tbl[a[3]].y + 0x64;
            S16_AT(p, 0x42) = tbl[a[3]].z;
            S16_AT(a, 0x2E) = 0x47EA;
            S16_AT(a, 0x32) = -0x9B9;
            a[5]++;
            S16_AT(a, 0x36) = 0x266A;
            { EyeVec *e = &tbl[a[3]];
            dy = e->y - S16_AT(a, 0x32);
            dx = e->x - S16_AT(a, 0x2E);
            dz = e->z - S16_AT(a, 0x36);
            if (a[3] == 0) { S16_AT(a, 0x40) = 0x5A; } else if (a[3] == 1) { S16_AT(a, 0x40) = 0x1E; } else { S16_AT(a, 0x40) = 0x5A; } }
            S16_AT(a, 0x48) = (dx << 8) / S16_AT(a, 0x40);
            S16_AT(a, 0x4A) = (dy << 8) / S16_AT(a, 0x40);
            S16_AT(a, 0x4C) = (dz << 8) / S16_AT(a, 0x40);
        } else {
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 2:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
            D_800BF854 = a[3] + 1;
            f_PlaySoundEffect(8, -0xF, -0x28);
            if (a[3] == 0) {
                f_QueueResourceMessage(0x3D, 0x41);
                f_StartEvent(0x1C);
            } else if (a[3] == 1) {
                f_QueueResourceMessage(0x3E, 0x41);
            } else {
                f_QueueResourceMessage(0x3F, 0x41);
                f_UpdateEvent(0x1C);
            }
        }
        break;
    case 3:
        st = g_SceneState_u8Array;
        if (S32_AT(st, 0x4C) == 0) {
            a[5] = 0;
            a[0x5E] = 1;
            g_ScriptedInteractionMode = 0;
            st[0x39] = 0;
            f_UpdateCameraFollowTomba();
            g_CameraState_mode_u8 = 0;
        } else if (S32_AT(st, 0x4C) == 0xFF) {
            a[5] = 0;
            a[0x5E] = 2;
        }
        break;
    }
}

extern u8 *D_800BF860;
static inline void SetOrbitMove(Actor *actor, s32 x, s32 y, s32 z, s16 n) {
    actor->timer = n;
    actor->velX = (x << 8) / n;
    actor->velY = (y << 8) / actor->timer;
    actor->velZ = (z << 8) / actor->timer;
}
/* Moves an indexed captured ghost toward an orbit point around the active Treasure House guard, maintains its
 * circular orbit, and retires that ghost when PurpleGhostDamageDealt reaches the corresponding milestone of
 * one, two, or three hits. */
void f_UpdateCapturedForestGhostGuardOrbit(u8 *a)
{
    s32 st = a[5];
    u8 *g = D_800BF860;
    s32 x, y, z;

    switch (st) {
    case 0:
        a[5] = 1;
        x = S16_AT(g, 0x2E) - S16_AT(a, 0x2E);
        z = S16_AT(g, 0x36) - S16_AT(a, 0x36);
        { s32 ty = S16_AT(a, 0x32) + 0x104;
        y = S16_AT(g, 0x32) - ty; }
        S16_AT(a, 0x4E) = a[3] * 0x560;
        x += (rsin(S16_AT(a, 0x4E)) * 0xA0) >> 12;
        z += (rcos(S16_AT(a, 0x4E)) * 0xA0) >> 12;
        SetOrbitMove(a, x, y, z, 0x1E);
        break;
    case 1:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 2:
        U16_AT(a, 0x4E) = (U16_AT(a, 0x4E) + 0x40) & 0xFFF;
        U16_AT(a, 0x32) = U16_AT(g, 0x32) - 0x104;
        U16_AT(a, 0x2E) = U16_AT(g, 0x2E);
        U16_AT(a, 0x36) = U16_AT(g, 0x36);
        S32_AT(a, 0x2C) += (rsin(S16_AT(a, 0x4E)) * 0xA0) << 4;
        S32_AT(a, 0x34) += (rcos(S16_AT(a, 0x4E)) * 0xA0) << 4;
        if (a[3] == 0) {
            if (D_800BFA1C != 0) {
                a[4] = st;
                f_PlaySoundEffect(0x8E, 0, 0);
            }
        } else if (a[3] == 1) {
            if (D_800BFA1C >= 2) {
                a[4] = st;
                f_PlaySoundEffect(0x8E, 0, 0);
            }
        } else {
            if (D_800BFA1C >= 3) {
                a[4] = st;
                f_PlaySoundEffect(0x8E, 0, 0);
            }
        }
        break;
    }
}

extern u8 g_EventPutInTheSpiritsEye;
u8 *f_SpawnTransientEffect();
/* Lifecycle for the three-stage Put in the Spirit's Eye object. Moves each stage into place, queues its
 * message, starts or updates event 0x1C, and coordinates the linked effect actor. */
void f_UpdateSpiritsEyeQuestActor(Actor *actor)
{
    u8 *r;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->renderKind = 0x10;
        r = f_SpawnTransientEffect(0x707, 0);
        if (r != 0) {
            *(u8 **)(r + 0x10) = actor;
            PTR_AT(actor, 0x10) = r;
        }
        if (g_EventPutInTheSpiritsEye == 0xFF) {
            actor->behaviour = 2;
            do {
                f_UpdateCapturedForestGhostGuardOrbit(actor);
            } while (actor->subState != 2);
        }
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_RunCapturedForestGhostSpiritsEyeInsertion(actor);
            break;
        case 1:
            if (D_800BF854 == 0xFF) {
                actor->subState = 0;
                actor->behaviour = 2;
                if (actor->subtype == 0) {
                    f_PlaySoundEffect(0x94, -10, -30);
                }
            }
            break;
        case 2:
            f_UpdateCapturedForestGhostGuardOrbit(actor);
            break;
        }
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        (PTR_AT(actor, 0x10))[4] = 2;
        (PTR_AT(actor, 0x10))[5] = 0;
        (PTR_AT(actor, 0x10))[6] = 0;
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_StartSpiritsEyeSequence(void *arg0) {
    if (D_800BF854 == 0xFF) {
        S8_AT(arg0, 5) = 0;
        S8_AT(arg0, 0x5E) = 2;
        if (U8_AT(arg0, 3) == 0) {
            f_PlaySoundEffect(0x94, -0xA, -0x1E);
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } AB958;
#define PT(a, i) (((AB958 *)(a))->parts[i])
extern u8 g_ScratchMatrix0_u8Array[];
extern u8 g_ScratchMatrix1_u8Array_2[];
extern s16 D_80144E94[];
void f_UpdateScalesPartTransforms(Actor *actor)
{
    s32 i;
    s16 k;
    Actor *a_p = actor;

    RotMatrix_gte((u8 *)&a_p->rotX, (u8 *)a_p->matrix);
    for (i = 0; i < a_p->partFrame; i++) {
        k = S16_AT(PT((u8 *)a_p, i), 6);
        if (k == -1) {
            RotMatrix_gte(PT((u8 *)a_p, i) + 8, g_ScratchMatrix0_u8Array);
            MulMatrix0((u8 *)a_p->matrix, g_ScratchMatrix0_u8Array, PT((u8 *)a_p, i) + 0x18);
            ApplyRotMatrix(PT((u8 *)a_p, i), PT((u8 *)a_p, i) + 0x2C);
            S32_AT(PT((u8 *)a_p, i), 0x2C) += a_p->x;
            S32_AT(PT((u8 *)a_p, i), 0x30) += a_p->y;
            S32_AT(PT((u8 *)a_p, i), 0x34) += a_p->z;
        } else {
            if ((u32)(i - 2) < 2) {
                RotMatrix_gte(PT((u8 *)a_p, i) + 8, g_ScratchMatrix0_u8Array);
                f_SetIdentityMatrix(g_ScratchMatrix1_u8Array_2);
                RotMatrixZ(S16_AT(a_p->parts[1], 0xC), g_ScratchMatrix1_u8Array_2);
                RotMatrixY(a_p->rotY, g_ScratchMatrix1_u8Array_2);
                MulMatrix0(g_ScratchMatrix1_u8Array_2, g_ScratchMatrix0_u8Array, PT((u8 *)a_p, i) + 0x18);
                ApplyMatrix(PT((u8 *)a_p, k) + 0x18, PT((u8 *)a_p, i), PT((u8 *)a_p, i) + 0x2C);
            } else {
                f_SetIdentityMatrix(g_ScratchMatrix0_u8Array);
                RotMatrixZYX(PT((u8 *)a_p, i) + 8, g_ScratchMatrix0_u8Array);
                MulMatrix0(PT((u8 *)a_p, k) + 0x18, g_ScratchMatrix0_u8Array, PT((u8 *)a_p, i) + 0x18);
                ApplyRotMatrix(PT((u8 *)a_p, i), PT((u8 *)a_p, i) + 0x2C);
            }
            S32_AT(PT((u8 *)a_p, i), 0x2C) += S32_AT(PT((u8 *)a_p, k), 0x2C);
            S32_AT(PT((u8 *)a_p, i), 0x30) += S32_AT(PT((u8 *)a_p, k), 0x30);
            S32_AT(PT((u8 *)a_p, i), 0x34) += S32_AT(PT((u8 *)a_p, k), 0x34);
        }
    }
    switch (a_p->subtype) {
    case 0:
    case 1:
        i = 0;
        break;
    case 2:
        i = 1;
        break;
    case 3:
        i = 2;
        break;
    }
    S32_AT(a_p->parts[2], 0x2C) = D_80144E94[i];
    S32_AT(a_p->parts[3], 0x2C) = D_80144E94[i + 1];
}

typedef struct { u8 pad[0xC0]; u8 *parts[9]; } PartsOwner_8592;
typedef struct { s16 v[4]; s16 idx; } PartRec;
#define PT_d090(p, i) (((PartsOwner_8592 *)(p))->parts[i])
extern u16 D_80144E84[][2];
extern PartRec D_80144E28[];
extern u8 *g_FileTableEntry18;
extern u8 D_800BF9CE;
extern u8 *D_1F80024C;
extern u8 *D_1F800248;
extern u8 *D_1F800240;
void f_InitializeScalesActor(Actor *actor)
{
    s32 i;
    u8 *base;
    u8 *q;
    s32 *tab;

    for (i = 0; i < 2; i++) {
        S16_AT(actor, 0x60 + i * 2) = D_80144E84[actor->subtype][i];
    }
    actor->flags = 1;
    actor->state++;
    base = g_FileTableEntry18;
    actor->renderMode = 4;
    actor->renderKind = 0;
    actor->partCount = 0;
    actor->partFrame = 9;
    tab = (s32 *)(base + 4);
    for (i = 0; i < actor->partFrame; i++) {
        q = f_AllocateActorModelPart();
        if (q == NULL) {
            actor->state = 3;
            return;
        }
        PT_d090((u8 *)actor, i) = q;
        S16_AT(q, 6) = D_80144E28[i].v[0];
        S16_AT(PT_d090((u8 *)actor, i), 0) = D_80144E28[i].v[1];
        S16_AT(PT_d090((u8 *)actor, i), 2) = D_80144E28[i].v[2];
        S16_AT(PT_d090((u8 *)actor, i), 4) = D_80144E28[i].v[3];
        S16_AT(PT_d090((u8 *)actor, i), 8) = 0;
        if (i == 3) {
            S16_AT(PT_d090((u8 *)actor, 3), 0xA) = 0x800;
        } else {
            S16_AT(PT_d090((u8 *)actor, i), 0xA) = 0;
        }
        S16_AT(PT_d090((u8 *)actor, i), 0xC) = 0;
        S32_AT(PT_d090((u8 *)actor, i), 0x40) = (s32)(base + tab[D_80144E28[i].idx]);
        actor->partCount++;
    }
    actor->radius = 0x64;
    actor->width = 0xC8;
    actor->heightOffset = 0x7D;
    actor->height = 0xFA;
    actor->unk6A = 0x2A0;
    switch (actor->subtype) {
    case 0:
        S16_AT(actor, 0x70) = -0x111;
        D_1F80024C = actor;
        f_SpawnAreaIndexedPersistentPickupOnce(actor, 1);
        break;
    case 2:
        S16_AT(actor, 0x70) = -0x111;
        D_1F800248 = actor;
        f_SpawnAreaIndexedPersistentPickupOnce(actor, 2);
        break;
    case 1:
        S16_AT(actor, 0x70) = -0x5B;
        f_SpawnAreaIndexedPersistentPickupOnce(actor, 3);
        break;
    case 3:
        S16_AT(actor, 0x70) = 0x111;
        D_1F800240 = actor;
        break;
    }
    S16_AT(PT_d090((u8 *)actor, 1), 0xA) = S16_AT(actor, 0x70);
    if ((D_800BF9CE >> actor->subtype) & 1) {
        actor->unk68 = 1;
        S16_AT(PT_d090((u8 *)actor, 1), 8) = actor->unk62;
        S16_AT(PT_d090((u8 *)actor, 5), 0xA) = -0x400;
        S16_AT(PT_d090((u8 *)actor, 7), 8) = (s16)actor->unk62 >> 1;
        S16_AT(PT_d090((u8 *)actor, 8), 8) = -actor->unk62 >> 1;
        PT_d090((u8 *)actor, 8)[0x3E] = 1;
    } else {
        actor->unk68 = 0;
        S16_AT(PT_d090((u8 *)actor, 1), 8) = actor->unk60 & 0xFFF;
        S16_AT(PT_d090((u8 *)actor, 5), 0xA) = 0x400;
        S16_AT(PT_d090((u8 *)actor, 7), 8) = (s16)actor->unk60 >> 1;
        S16_AT(PT_d090((u8 *)actor, 8), 8) = -actor->unk60 >> 1;
        PT_d090((u8 *)actor, 8)[0x3E] = 0;
    }
    f_LevelScalesArms(actor);
    f_UpdateScalesPartTransforms(actor);
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->scriptCommand = 0;
    actor->scriptArg1 = 0;
    PT_d090((u8 *)actor, 6)[0x3E] = 0;
}

extern s32 D_80144E24;
extern s16 g_Tomba_health;
extern void f_PlaySoundEffect();
s32 f_ApplyWeightToScalesSwing(Actor *a, s32 m);
void f_LevelScalesArms(Actor *a);
#define CLAMP48() \
    S16_AT(a, 0x48) += S16_AT(a, 0x4E); \
    if (S16_AT(a, 0x48) > 0x1600) { S16_AT(a, 0x48) = 0x1600; } \
    else if (S16_AT(a, 0x48) < -0x1600) { S16_AT(a, 0x48) = -0x1600; }
/* The seesaw of the forest: turns with the weight of Tomba or of the actor on it, bounces at its ends
 * (a.s1_60 and a.s1_62 = the two limits), and carries him. */
void f_UpdateScalesState1_1(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 r;
    s16 ang;
    s16 old;
    s16 d;
    s8 hit = 0;

    /* not while he swings on something */
    if (tomba->unk61 == 0x31 || tomba->unk61 == 0x41 || D_800BF841 != 0) {
        return;
    }
    ang = S16_AT(PTR_AT(a, 0xC4), 8);
    /* ang = the angle now */
    if (ang > 0x800) {
        ang |= 0xF000;
    }
    old = ang;
    switch (a[6]) {
    case 0: /* start: a sound if it is going to move */
        if (a[1] != 0 && D_80144E24 == 0) {
            r = 1;
            if (ang == S16_AT(a, 0x60)) {
                if (((a[0x29] & 4) && S16_AT(a, 0x44) < 0) || (a[0x29] & 0x80)) {
                    r = 0;
                }
            } else if (ang == S16_AT(a, 0x62)) {
                if (a[0x29] & 4) {
                    if (S16_AT(a, 0x44) > 0) {
                        r = 0;
                    }
                } else if (!(a[0x29] & 0x80)) {
                    r = 0;
                }
            }
            if (r) {
                if (ang < 0) {
                    D_80144E24 = ((s32 (*)())f_PlaySoundEffect)(0x88, 0, 0x2A);
                } else {
                    D_80144E24 = ((s32 (*)())f_PlaySoundEffect)(0x88, -0xA, -0xE);
                }
            }
        }
        a[6]++;
        break;
    case 1: /* turning; r = is somebody on it, and on which side */
        r = f_ApplyWeightToScalesSwing(a, 1);
        /* empty: slows down and stops */
        if (r == 0) {
            d = S16_AT(a, 0x48) + S16_AT(a, 0x4E);
            if (S16_AT(a, 0x4E) * d >= 0) {
                s32 q;
                a[5] = 0;
                a[6] = 0;
                q = D_80144E24;
                S16_AT(a, 0x48) = 0;
                S16_AT(a, 0x4E) = 0;
                if (q != 0) {
                    f_StopSoundEffectHandle(q);
                    D_80144E24 = 0;
                }
                break;
            }
        } else if (r == 1 && !(tomba->airState & 1)) {
            d = (rsin(ang) * -S16_AT(PTR_AT(a, 0xC8), 4)) >> 12;
            hit = 1;
        }
        CLAMP48();
        ang += (s16)U16_AT(a, 0x48) >> 8;
        /* at one end */
        if (ang < S16_AT(a, 0x60) || S16_AT(a, 0x62) < ang) {
            if (a[1] != 0 && old != S16_AT(a, 0x60) && old != S16_AT(a, 0x62)) {
                f_StopSoundEffectHandle(D_80144E24);
                D_80144E24 = 0;
            }
            if (ang < 0) {
                ang = S16_AT(a, 0x60);
                /* fast with somebody on it: bounces, and remembers which side is down */
                if (a[0x29] != 0 && S16_AT(a, 0x48) < -0xA00) {
                    S16_AT(a, 0x48) = 0xA00;
                    S16_AT(a, 0x4E) = -0x200;
                    a[0x5E] = 1;
                    a[6]++;
                    if (g_Tomba_health != 0) {
                        u8 *gs = (u8 *)&g_GameState;
 gs[0x15E] &= ~(1 << a[3]);
                    }
                    break;
                }
                S16_AT(a, 0x48) = 0;
                S16_AT(a, 0x4E) = 0;
                if (r == 0) {
                    a[5] = 0;
                    a[6] = 0;
                }
            } else if (ang > 0) {
                /* at the other end */
                ang = S16_AT(a, 0x62);
                if (a[0x29] != 0 && S16_AT(a, 0x48) > 0xA00) {
                    S16_AT(a, 0x48) = -0xA00;
                    S16_AT(a, 0x4E) = 0x200;
                    a[0x5E] = 1;
                    a[6]++;
                    if (g_Tomba_health != 0) {
                        u8 *gs = (u8 *)&g_GameState;
 gs[0x15E] |= 1 << a[3];
                    }
                    break;
                }
                S16_AT(a, 0x48) = 0;
                S16_AT(a, 0x4E) = 0;
                if (r == 0) {
                    a[5] = 0;
                    a[6] = 0;
                }
            }
        }
        break;
    case 2: /* after the bounce, until it has gone past the middle */
        if (f_ApplyWeightToScalesSwing(a, 0) == 1 && !(tomba->airState & 1)) {
            d = (rsin(ang) * -S16_AT(PTR_AT(a, 0xC8), 4)) >> 12;
            hit = 1;
        }
        CLAMP48();
        {
            r = ang;
            ang += (s16)U16_AT(a, 0x48) >> 8;
            if (r * ang <= 0) {
                a[6] = 1;
            }
        }
        /* stopped at the end */
        if (ang < S16_AT(a, 0x60) || S16_AT(a, 0x62) < ang) {
            if (ang < 0) {
                ang = S16_AT(a, 0x60);
                PTR_AT(a, 0xE0)[0x3E] = 0;
            } else if (ang > 0) {
                ang = S16_AT(a, 0x62);
                PTR_AT(a, 0xE0)[0x3E] = 1;
            }
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x4E) = 0;
            S16_AT(a, 0x72) = 1;
            S16_AT(a, 0x74) = 1;
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
    S16_AT(PTR_AT(a, 0xC4), 8) = ang & 0xFFF;
    /* the other two parts turn half as much */
    S16_AT(PTR_AT(a, 0xDC), 8) = ang >> 1;
    if (S16_AT(a, 0x68) != 0) {
        S16_AT(PTR_AT(a, 0xE0), 8) = (-ang >> 1) + 0x800;
    } else {
        S16_AT(PTR_AT(a, 0xE0), 8) = -ang >> 1;
    }
    f_LevelScalesArms(a);
    /* Move Tomba by what his point of the seesaw has moved. */
    if (hit) {
        s16 e = ((rsin(ang) * -S16_AT(PTR_AT(a, 0xC8), 4)) >> 12) - d;
        if (e < 0) {
            Tomba *p = g_Tomba;
            p->y -= e;
        } else {
            Tomba *p2 = g_Tomba;
            p2->y += e;
        }
    }
    f_ApplyHitToScalesSwing(a);
}

void f_UpdateScalesState1_2(AreaPartsOwner *a)
{
    u8 v;
    u8 f;
    u8 *p;

    switch (a->pad[6]) {
    case 0:
        f = a->pad[0x47];
        if (f & 0x40) {
            S16_AT(a->parts[1], 0x12) = 0x20;
            S16_AT(a, 0x40) = 0x20;
        } else if (f & 0x80) {
            S16_AT(a->parts[1], 0x12) = 0x60;
            S16_AT(a, 0x40) = 0x60;
        } else {
            S16_AT(a->parts[1], 0x12) = 0x40;
            S16_AT(a, 0x40) = 0x40;
        }
        if (f_TestWrappedAngleSide(a->pad[0x46] << 4, S16_AT(a->parts[S16_AT(a, 0x6C)], 0xA), 0) != 0) {
            S16_AT(a->parts[1], 0x12) = -S16_AT(a->parts[1], 0x12);
        }
        a->pad[0x5E] = 4;
        a->pad[6]++;
        break;
    case 1:
        S16_AT(a->parts[1], 0xA) += U16_AT(a->parts[1], 0x12);
        {
        u8 *p = a->parts[1];
        if (S16_AT(p, 0xA) > S16_AT(a, 0x70) + S16_AT(a, 0x40) || S16_AT(p, 0xA) < S16_AT(a, 0x70) - S16_AT(a, 0x40)) {
            if (S16_AT(p, 0x12) > 0) {
                S16_AT(p, 0xA) = U16_AT(a, 0x70) + U16_AT(a, 0x40);
            } else {
                S16_AT(p, 0xA) = U16_AT(a, 0x70) - U16_AT(a, 0x40);
            }
            S16_AT(a->parts[1], 0x12) = -S16_AT(a->parts[1], 0x12);
            S16_AT(a, 0x40) -= 0x10;
            if (S16_AT(a, 0x40) <= 0) {
                S16_AT(a, 0x40) = 10;
                a->pad[0x5E] = 0;
                a->pad[6]++;
            }
        }
        }
        break;
    case 2:
        p = a->parts[1];
        if (S16_AT(a, 0x70) < S16_AT(p, 0xA)) {
            S16_AT(p, 0xA) = U16_AT(p, 0xA) - 8;
        } else {
            S16_AT(p, 0xA) = U16_AT(p, 0xA) + 8;
        }
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a->parts[1], 0xA) = U16_AT(a, 0x70);
            a->pad[5] = 0;
            a->pad[6] = 0;
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x4E) = 0;
        }
        break;
    }
    if (f_ApplyHitToScalesSwing(a) != 0) {
        S16_AT(a->parts[1], 0xA) = U16_AT(a, 0x70);
    }
}

s32 f_ApplyWeightToScalesSwing(Actor *actor, s32 m)
{
    u8 f;

    if (actor->scriptCommand != 0) {
        return 0;
    }
    f = actor->onGround;

    if (f & 1) {
        if (f & 0x80) {
            if (m != 0) {
                actor->unk4E = -0x100;
            }
            if (actor->velX >= 0) {
                goto ret2;
            }
            return 1;
        } else {
            if (m != 0) {
                actor->unk4E = 0x100;
            }
            if (actor->velX <= 0) {
                goto ret2;
            }
            return 1;
        }
    }
    if (f & 4) {
        if (m != 0) {
            actor->unk4E = (actor->speed << 7) / actor->unk6A;
        }
        if (actor->speed * actor->velX <= 0) {
            goto ret2;
        }
        return 1;
    }
    if (m != 0) {
        if (actor->velX > 0) {
            actor->unk4E = -0x80;
        } else if (actor->velX < 0) {
            actor->unk4E = 0x80;
        }
    }
    return 0;
ret2:
    return 2;
}

s32 f_ApplyHitToScalesSwing(Actor *actor)
{
    s16 f; s32 g;

    if (actor->hitAngle != 0) {
    actor->unk6C = actor->hitAngle;
    f = actor->unk47;
    actor->hitAngle = 0;
    if (f & 4) {
        actor->subState = 2;
        actor->step = 0;
    } else {
        if (actor->scriptCommand != 0) {
            return 0;
        }
        if (!(f & 1)) {
            if (actor->unk6C == 2) {
                actor->velX = -0x2000;
                actor->unk4E = 0x80;
            } else {
                actor->velX = 0x2000;
                actor->unk4E = -0x80;
            }
            g = *(s16 *)(actor->parts[1] + 8); actor->subState = 1; actor->step = 1; __asm__ volatile("" :: "r"(g));
        }
    }
    return 1;
    }
    return 0;
}

typedef struct { u8 pad[0xC0]; u8 *s[8]; } AS8011CA24;
typedef struct { s16 x, y, z, pad; } SV8011CA24;
extern u8 g_Tomba_zone;
s32 f_AreScalesVisible(Actor *actor)
{
    SV8011CA24 v[3];
    s32 i;
    SV8011CA24 *w;

    if (g_SeesawMovementAxis != 0 && D_1F800184_u8Ptr == actor) {
        return 1;
    }
    if ((u32)(g_Tomba_zone - 1) < 0xD) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        w = i + v;
        w->x = U16_AT(((AS8011CA24 *)actor)->s[i + 1], 0x2C) - actor->x;
        w->y = U16_AT(((AS8011CA24 *)actor)->s[i + 1], 0x30) - actor->y;
        w->z = U16_AT(((AS8011CA24 *)actor)->s[i + 1], 0x34) - actor->z;
    }
    if (f_TestActorVisibilityWithXYZOffset(actor, v[0].x, v[0].y, v[0].z) || f_TestActorVisibilityWithXYZOffset(actor, v[1].x, v[1].y, v[1].z) || f_TestActorVisibilityWithXYZOffset(actor, v[2].x, v[2].y, v[2].z)) {
        return 1;
    }
    return 0;
}

void f_UpdateScalesPansSwing(u8 *a)
{
    u8 *m;
    u8 *n;
    s32 v;

    switch (S16_AT(a, 0x74)) {
    case 1:
        if (S16_AT(a, 0x68) == PTR_AT(a, 0xE0)[0x3E]) {
            S16_AT(PTR_AT(a, 0xE0), 0x10) = 0;
        } else if (S16_AT(a, 0x68) != 0) {
            S16_AT(PTR_AT(a, 0xE0), 0x10) = -0x100;
        } else {
            S16_AT(PTR_AT(a, 0xE0), 0x10) = 0x100;
        }
        S16_AT(a, 0x68) = PTR_AT(a, 0xE0)[0x3E];
        if (S16_AT(PTR_AT(a, 0xD4), 0xA) > 0) {
            S16_AT(PTR_AT(a, 0xD4), 0x12) = -0x80;
        } else {
            S16_AT(PTR_AT(a, 0xD4), 0x12) = 0x80;
        }
        S16_AT(PTR_AT(a, 0xD0), 0x14) = -0x80;
        S16_AT(a, 0x42) = 8;
        S16_AT(a, 0x74)++;
        f_PlaySoundEffect(0x8A, 0, 0);
        break;
    case 2:
        S16_AT(PTR_AT(a, 0xE0), 8) += S16_AT(PTR_AT(a, 0xE0), 0x10);
    case 4:
        S16_AT(PTR_AT(a, 0xD0), 0xC) += S16_AT(PTR_AT(a, 0xD0), 0x14);
        S16_AT(PTR_AT(a, 0xD4), 0xA) += S16_AT(PTR_AT(a, 0xD4), 0x12);
        if (--S16_AT(a, 0x42) == 0) {
            S16_AT(a, 0x72) = 2;
            S16_AT(a, 0x74)++;
        }
        break;
    case 3:
        if (PTR_AT(a, 0xD8)[0x3E] != 0) {
            if (PTR_AT(a, 0xD8)[0x3E] & 1) {
                S16_AT(PTR_AT(a, 0xD4), 0x12) = 0x80;
            } else {
                S16_AT(PTR_AT(a, 0xD4), 0x12) = -0x80;
            }
            S16_AT(PTR_AT(a, 0xD0), 0x14) = 0x80;
            S16_AT(a, 0x42) = 8;
            S16_AT(a, 0x72) = 1;
            S16_AT(a, 0x74)++;
            f_PlaySoundEffect(0x8A, 0, 0);
        }
        break;
    case 5:
        S16_AT(a, 0x72) = 0;
        S16_AT(a, 0x74) = 0;
        break;
    }
    PTR_AT(a, 0xD8)[0x3E] = 0;
}

void f_UpdateScalesActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeScalesActor(actor);
        break;
    case 1:
        if (f_AreScalesVisible(actor) != 0) {
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
        }
        switch (actor->subState) {
        case 0:
            f_UpdateScalesState1_0(actor);
            break;
        case 1:
            if (g_ScriptedInteractionMode == 0) {
                f_UpdateScalesState1_1(actor);
            }
            break;
        case 2:
            f_UpdateScalesState1_2(actor);
            break;
        }
        f_UpdateScalesPansSwing(actor);
        if (actor->active != 0) {
            f_UpdateScalesPartTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_UpdateScalesState1_0(Actor *actor) {
    if (actor->step == 0) {
        f_LevelScalesArms(actor);
        actor->step = (u8) (actor->step + 1);
    }
    if (f_ApplyWeightToScalesSwing(actor, 1) != 0) {
        actor->subState = 1;
        actor->step = 0U;
    }
    return f_ApplyHitToScalesSwing(actor);
}

extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
extern void f_HandleLaunchedTownActorChild();
extern void f_SetEffectRenderTransform();
void f_LevelScalesArms(Actor *actor)
{
    s32 q;
    s32 k;

    q = rcos(S16_AT(actor->parts[1], 8));
    k = actor->unk6A << 12;
    q = k / q;
    k = rsin(S16_AT(actor->parts[1], 8));
    if (k < 0) {
        k = -k;
    }
    k >>= 6;
    q = q + k;
    S16_AT(actor->parts[2], 4) = -q;
    S16_AT(actor->parts[3], 4) = q;
}

void f_ApplyBarrelSeesawContactImpulse(u8 *a) {
    u8 k = a[0x2B];
    s32 t;

    if (k == 0) {
        return;
    }
    switch (a[0x47] & 3) {
    case 0:
        if (k != 2) {
            S16_AT(a, 0x48) -= 0x2000;
        } else {
            S16_AT(a, 0x48) += 0x2000;
        }
        break;
    case 2:
        if (k == 2) {
            S16_AT(a, 0x48) -= 0x2000;
        } else {
            S16_AT(a, 0x48) += 0x2000;
        }
        break;
    }
    t = a[0x2B];
    a[0x2B] = 0;
    a[6] = 1;
    S16_AT(a, 0x6C) = t;
}

s32 f_SettleDryingRackGrabHandleRotation(AreaPartsOwner *a) {
    s16 v = S16_AT(a, 0x44);
    s16 ang = U16_AT(a->parts[0], 0xC);
    ang &= 0xFFF;

    if (v > 0) {
        v -= 10;
        if (v < 0) {
            v = 0;
        }
    } else {
        v += 10;
        if (v > 0) {
            v = 0;
        }
    }
    if (ang > 0x800) {
        ang += v;
        if (ang >= 0x1000) {
        settle:
            if (abs(v) < 0x8C) {
                return 1;
            }
        } else if (v < 0x96) {
            v += 0x1E;
        }
    } else {
        ang += v;
        if (ang <= 0) {
            goto settle;
        }
        if (v >= -0x95) {
            v -= 0x1E;
        }
    }
    S16_AT(a, 0x44) = v;
    S16_AT(a->parts[0], 0xC) = ang;
    return 0;
}

static inline s32 Turn8011D100(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        S16_AT(a, 0x40) = 4;
        break;
    case 1:
        if (a[0x46] == 0) {
            U16_AT(PTR_AT(a, 0xC0), 0xC) -= 0x100;
        } else {
            U16_AT(PTR_AT(a, 0xC0), 0xC) += 0x100;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            S16_AT(a, 0x44) = 0x40;
        } else {
            S16_AT(a, 0x44) = -0x40;
        }
        return 1;
    }
    return 0;
}
/* A platform that goes up and down (unk60 the top, unk62 the bottom): it goes up or down with the way Tomba
 * leans on it, and hangs swinging at the bottom. */
void f_UpdateLiftState1(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    switch (actor->step) {
    case 0: /* empty */
        /* He is on it. */
        if (actor->onGround != 0) {
            actor->step = 1;
            actor->subStep = 0;
            break;
        }
        /* hit: turns */
        if (actor->hitAngle != 0) {
            actor->animation = f_TestWrappedAngleSide(actor->contactSide << 4, 0x1A, 0);
            actor->step = 3;
            actor->subStep = 0;
            break;
        }
        /* at the bottom: swings */
        if (actor->unk62 <= actor->y) {
            switch (actor->subStep) {
            case 0:
                actor->subStep = 1;
                actor->unk52 = 0x40;
                actor->velZ = 0;
            case 1:
                S16_AT(actor->parts[0], 0xC) = (u32)rcos(actor->velZ) >> 6;
                actor->velZ = (actor->velZ + actor->unk52 * 3) & 0xFFF;
                break;
            case 2:
                actor->velZ = (actor->velZ + actor->unk52 * 8) & 0xFFF;
                break;
            }
            if (actor->velZ == 0) {
                actor->subStep = (rand() & 1) + 1;
            }
        } else {
            /* falling */
            POS_Y(actor) += 0xF0000;
            if (actor->unk62 <= actor->y) {
                actor->speed = 0x100;
                actor->y = actor->unk62;
            }
        }
        break;
    case 1: /* with him: it leans, and moves when he walks on it */
        if (actor->onGround == 0) {
            s32 two = 2;
            actor->step = two;
            /* left: it goes on for a while, by his last speed */
            switch (tomba->supportMotionLevel) {
            case 0:
                actor->speed = 0x40;
                break;
            case 1:
                actor->speed = 0x60;
                break;
            case 2:
                actor->speed = 0x80;
                break;
            default:
                actor->speed = 0x100;
                break;
            }
            if (tomba->facing == 0) {
                actor->speed = -actor->speed;
            }
        } else {
            Tomba *g2 = tomba;
            if (g2->facing == 0) {
                S16_AT(actor->parts[0], 0xC) = g2->rotZ;
            } else {
                S16_AT(actor->parts[0], 0xC) = -g2->rotZ;
            }
            if (g2->supportMotionLevel >= 3) {
                if (g2->facing == 0) {
                    POS_Y(actor) -= actor->unk50 << 8;
                    if (actor->y < actor->unk60) {
                        actor->y = actor->unk60;
                    }
                } else {
                    POS_Y(actor) += actor->unk50 << 8;
                    if (actor->y > actor->unk62) {
                        actor->y = actor->unk62;
                    }
                }
            }
        }
        break;
    case 2: /* slowing down */
        if (actor->onGround != 0) {
            actor->step = 1;
            actor->subStep = 0;
        } else if (f_SettleDryingRackGrabHandleRotation(actor) != 0) {
            actor->step = 0;
            actor->subStep = 0;
        }
        break;
    case 3: /* turning */
        if (Turn8011D100(actor) != 0) {
            actor->subStep = 0;
            actor->step--;
        }
        break;
    }
}

extern s16 D_80144E9C[];
extern s32 f_InitializeSinglePartActorModel(Actor *, s32, s32);
u8 *f_SpawnMoreBlueQuestPickup(Actor *a0);
extern s32 f_TestAndQueueActorForRender();
extern void f_UpdateLiftState1();
extern s32 f_UpdateActorUnscaledModelTransforms();
extern s32 f_DestroyActor();
void f_UpdateLiftActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x36) != 0) {
            break;
        }
        actor->radius = 0x1E;
        actor->width = 0x3C;
        actor->heightOffset = 0x32;
        actor->height = 0x64;
        actor->state++;
        actor->flags = 1;
        actor->onGround = 0;
        actor->unk50 = 0x780;
        actor->unk60 = actor->y - D_80144E9C[actor->subtype];
        actor->unk62 = actor->y;
        if (actor->subtype == 0) {
            g = (u8 *)&g_GameState;
            if (g[0x63] != 0xFF && g[0x274] == 0) {
                f_SpawnMoreBlueQuestPickup(actor);
            }
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateLiftState1(actor);
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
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

extern s32 rand();
void f_UpdateLiftIdleSway(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7] = 1;
        S16_AT(a, 0x52) = 0x40;
        S16_AT(a, 0x4C) = 0;
    case 1:
        U16_AT(PTR_AT(a, 0xC0), 0xC) = (u32)rcos(S16_AT(a, 0x4C)) >> 6;
        U16_AT(a, 0x4C) = (U16_AT(a, 0x4C) + S16_AT(a, 0x52) * 3) & 0xFFF;
        break;
    case 2:
        U16_AT(a, 0x4C) = (U16_AT(a, 0x4C) + S16_AT(a, 0x52) * 8) & 0xFFF;
        break;
    }
    if (S16_AT(a, 0x4C) == 0) {
        a[7] = (rand() & 1) + 1;
    }
}

s32 f_MoveLiftWithTombaSwing(u8 *a) {
    Tomba *tomba = g_Tomba;
    if (tomba->facing == 0) {
        U16_AT(PTR_AT(a, 0xC0), 0xC) = tomba->rotZ;
    } else {
        U16_AT(PTR_AT(a, 0xC0), 0xC) = -tomba->rotZ;
    }
    if (tomba->supportMotionLevel >= 3) {
        if (tomba->facing == 0) {
            S32_AT(a, 0x30) -= S16_AT(a, 0x50) << 8;
            if (S16_AT(a, 0x32) < S16_AT(a, 0x60)) {
                S16_AT(a, 0x32) = S16_AT(a, 0x60);
            }
        } else {
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
            if (S16_AT(a, 0x32) > S16_AT(a, 0x62)) {
                S16_AT(a, 0x32) = S16_AT(a, 0x62);
            }
        }
    }
    return 0;
}

s32 f_UpdateLiftTilt(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7] = 1;
        S16_AT(a, 0x40) = 4;
        break;
    case 1:
        if (a[0x46] == 0) {
            U16_AT(PTR_AT(a, 0xC0), 0xC) -= 0x100;
        } else {
            U16_AT(PTR_AT(a, 0xC0), 0xC) += 0x100;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            S16_AT(a, 0x44) = 0x40;
        } else {
            S16_AT(a, 0x44) = -0x40;
        }
        return 1;
    default:
        return 0;
    }
    return 0;
}

typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
extern s8 g_FrameCounter[];
typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_80144EA0[];
typedef struct { s16 x, y, z, pad; } AreaSVec;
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
            S16_AT(a, 0xB8) = D_80144EA0[S16_AT(a, 0x7A)].x;
            S16_AT(a, 0xBA) = D_80144EA0[S16_AT(a, 0x7A)].y;
            S16_AT(a, 0xBC) = D_80144EA0[S16_AT(a, 0x7A)].z;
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
            if (S32_AT(g, 0x64) == 0) {
                f_SpawnAreaIndexedPersistentPickupOnce(actor, 0);
                S32_AT(g, 0x64) = s;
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

/* Main lifecycle for the Donglin Forest aquatic plant, dispatching active, hit, destruction, render, and
 * cleanup phases; collection starts Secret of the Aquatic Plant (event 0x7F). */
void f_UpdateDonglinAquaticPlantActor(Actor *actor) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeDonglinAquaticPlantActor(actor);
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
        f_CompleteDonglinAquaticPlantDestruction(actor);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAquaticPlantCollisionBounds(Actor *arg0);
extern u16 g_GroundYaw_u16;
extern u16 g_GroundPitch_u16;
void f_InitializeDonglinAquaticPlantActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0xB) == 0) {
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
            u16 x = g_GroundYaw_u16;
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

/* Completes destruction of a Donglin aquatic plant, starts Secret of the Aquatic Plant, emits the break
 * effects, and advances the actor to its destroyed state. */
void f_CompleteDonglinAquaticPlantDestruction(Actor *actor) {
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, -0x7FDC);
    f_PlaySoundEffect(0xC, 0, 0);
    actor->y -= 0x96;
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15C] |= 1;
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

extern u16 D_80144ED0[][4];
void f_UpdateVineActor(Actor *actor)
{
    s32 i;
    u8 *m;
    u8 *q;
    s32 j;

    switch (actor->state) {
    case 0:
        actor->partFrame = 0xA;
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
        } else {
            actor->partCount = 0xA;
            actor->radius = 0x60;
            actor->width = 0xC0;
            actor->height = 0x180;
            actor->renderMode = 0;
            actor->renderKind = 0;
            actor->flags = 1;
            actor->onGround = 0;
            actor->heightOffset = 0;
            actor->state++;
            for (i = 0; i < actor->partFrame; i++) {
                m = PT_3932((u8 *)actor, i) = f_AllocateActorModelPart();
                U16_AT(m, 6) = D_80144ED0[i][0];
                U16_AT(PT_3932((u8 *)actor, i), 0) = D_80144ED0[i][1];
                U16_AT(PT_3932((u8 *)actor, i), 2) = D_80144ED0[i][2];
                U16_AT(PT_3932((u8 *)actor, i), 4) = D_80144ED0[i][3];
                U16_AT(PT_3932((u8 *)actor, i), 8) = 0;
                U16_AT(PT_3932((u8 *)actor, i), 0xA) = 0;
                U16_AT(PT_3932((u8 *)actor, i), 0xC) = 0;
                f_SetActorPartModel(PT_3932((u8 *)actor, i), 0xC, i + 0x38);
                U16_AT(PT_3932((u8 *)actor, i), 0x16) = 0;
                PT_3932((u8 *)actor, i)[0x3E] = i;
                S16_AT(PT_3932((u8 *)actor, i), 0x10) = -2;
            }
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRenderWithYOffset(actor, (s16)(D_1F8000E2 - actor->y)) != 0) {
            if ((g_FrameCounter_u16 & 3) == 0) {
                for (j = 5; j < actor->partFrame; j++) {
                    m = PT_3932((u8 *)actor, j);
                    U16_AT(m, 8) += U16_AT(m, 0x10);
                    U16_AT(PT_3932((u8 *)actor, j), 8) &= 0xFFF;
                    q = PT_3932((u8 *)actor, j);
                    if (S16_AT(q, 8) == 0x10 || S16_AT(q, 8) == 0xFF0) {
                        S16_AT(q, 0x10) *= -1;
                    }
                }
            }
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

extern u8 g_TombaCutsceneControl;
extern u8 g_TransitionDirection_u8;
/* Runs the Laughing Door contact and transition state machine. It starts event 0x56 outside an interior,
 * branches on Tomba's active status, queues the status-specific message, advances the shared entrance-door
 * transition, and restores control when the interaction ends. */
void f_RunLaughingDoorEntranceTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    switch (actor->subState) {
    case 0:
        if (tomba->zone != actor->zone) break;
        if (tomba->subState != 0) break;
        actor->subState++;
        g_ScriptedInteractionMode = 2;
        break;
    case 1:
        if (tomba->forceUpdate != 0) break;
        if (g_TimeStopped == 0) {
            f_StartEvent(0x56);
        }
        if (tomba->statusFlags & 1) {
            actor->subState = 2;
            tomba->subState = 0x38;
            tomba->step = 2;
        } else if (tomba->statusFlags & 2) {
            actor->subState = 5;
            tomba->subState = 0x39;
            tomba->step = 2;
        } else {
            actor->subState = 6;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl == 0) break;
        actor->subState++;
        f_PlaySoundEffect(0x84, 0, 0);
        f_QueueResourceMessage(0x4F, 0x41);
        break;
    case 3:
        actor->onGround = 1;
        actor->subState++;
        g_TransitionDirection_u8 = (1 - actor->contactSide) << 4;
    case 4:
        if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
            actor->subState = 7;
        }
        break;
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

/* Runs the Crying Door contact and transition state machine. It starts event 0x57, selects the
 * status-specific Tomba response and message, advances the shared entrance-door transition, and restores
 * control when the interaction ends. */
void f_RunCryingDoorEntranceTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    switch (actor->subState) {
    case 0:
        if (tomba->zone != actor->zone) break;
        if (tomba->subState != 0) break;
        actor->subState++;
        g_ScriptedInteractionMode = 2;
        break;
    case 1:
        if (tomba->forceUpdate != 0) break;
        f_StartEvent(0x57);
        if (tomba->statusFlags & 1) {
            actor->subState = 5;
            tomba->subState = 0x38;
            tomba->step = 2;
        } else if (tomba->statusFlags & 2) {
            actor->subState = 2;
            tomba->subState = 0x39;
            tomba->step = 2;
        } else {
            actor->subState = 6;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl == 0) break;
        actor->subState++;
        f_PlaySoundEffect(0x85, 0, 0);
        f_QueueResourceMessage(0x50, 0x41);
        break;
    case 3:
        actor->onGround = 1;
        actor->subState++;
        g_TransitionDirection_u8 = (1 - actor->contactSide) << 4;
    case 4:
        if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
            actor->subState = 7;
        }
        break;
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

extern u8 g_InsideWeaponlessInterior;
/* Runs the persistent interior entry and exit cycle used by the Crying Door mode-0/mode-12 path. It opens and
 * closes the door, drives interior-transition handshakes, mirrors the door yaw, handles the mode-12 X offset,
 * and returns true after the complete exit reset. */
s32 f_RunCryingDoorPersistentInteriorTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 r;

    switch (actor->step) {
    case 0: /* opens if Tomba is at it (s1_68) */
        if (S16_AT(actor, 0x68) != 0) {
            if (f_OpenInteriorEntranceDoor(actor)) {
                actor->step++;
                f_BeginInteriorEntryTransition(actor);
            }
        } else {
            actor->step++;
        }
        break;
    case 1: /* he is inside; kind 0x63 is somewhere else, so all is moved */
        if (g_InsideWeaponlessInterior != 0) {
            actor->step++;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            {
            s32 m = actor->unk66;
            s32 n = S16_AT(actor, 0x68);
            if (m == 0x63) {
                S16_AT(actor, 0x2E) -= 0x334;
                if (n != 0) {
                    u8 *g = g_CameraState_u8Array;
                    S16_AT(tomba, 0x2E) -= 0x334;
                    S16_AT(g, 0xA) -= 0x334;
                }
            }
            }
        }
        break;
    case 2: /* From inside it is the other way round, and taller. */
        if (g_SceneState_u8Array[0x10] == 2 && g_SceneState_u8Array[7] == 0) {
            actor->step++;
            actor->flags = 1;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset += 0x320;
            actor->height += 0x320;
        }
        break;
    case 3: /* he goes out */
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            u8 *g = g_SceneState_u8Array;
            if (g[7] == 0) {
                actor->step++;
                S32_AT(g, 0x48) = 1;
                S16_AT(actor, 0x68) = 1;
                f_BeginInteriorExitTransition(actor);
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
            }
        } else {
            u8 *g = g_SceneState_u8Array;
            if (S32_AT(g, 0x48) == 1) {
                S16_AT(actor, 0x68) = 0;
                actor->step++;
                S32_AT(g, 0x48) = 0;
            }
        }
        break;
    case 4: /* outside again */
        if (g_SceneState_u8Array[0x10] == 4) {
            actor->step++;
            g_SceneState_u8Array[0x10] = 0;
        } else if (g_SceneState_u8Array[0x10] == 0) {
            actor->step++;
        }
        break;
    case 5: /* move it back */
        actor->step++;
        {
            s32 m = actor->unk66;
            s32 n = S16_AT(actor, 0x68);
            if (m == 0x63) {
                S16_AT(actor, 0x2E) += 0x334;
                if (n != 0) {
                    u8 *g = g_CameraState_u8Array;
                    S16_AT(tomba, 0x2E) += 0x334;
                    S16_AT(g, 0xA) += 0x334;
                }
            }
            }
    case 6: /* close it: slowly if he is there, else at once */
        if (S16_AT(actor, 0x68) != 0) {
            if (!f_CloseInteriorEntranceDoor(actor)) {
                break;
            }
            actor->flags = 1;
            actor->step = 0;
            S16_AT(actor, 0x68) = 0;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset -= 0x320;
            actor->height -= 0x320;
            return 1;
        } else {
            actor->unkBF = 0;
            while (!f_CloseInteriorEntranceDoor(actor)) {
            }
            actor->unkBF = 1;
            actor->flags = 1;
            actor->step = 0;
            S16_AT(actor, 0x68) = 0;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset -= 0x320;
            actor->height -= 0x320;
            return 1;
        }
    }
    return 0;
}

extern u8 D_800BF81E;
extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 g_Tomba_facing;
/* Runs the alternate Crying Door entrance used by router mode zero and remapped mode 0x0C. It takes control
 * on contact, starts event 0x57 for the ordinary variant, queues messages 0x50 or 0x51 for status outcomes,
 * and delegates the persistent interior entry/exit lifecycle. */
s32 f_RunCryingDoorMode0Or12EntranceSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *s;
    u8 *s2;

    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            g_ScriptedInteractionMode = 2;
            tomba->airState = 0;
            f_ResetTombaControlState(tomba);
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            if (actor->unk66 == 0) {
                f_StartEvent(0x57);
                if (tomba->statusFlags & 2) {
                    actor->subState = 1;
                    tomba->subState = 0x39;
                    tomba->step = 2;
                } else if (tomba->statusFlags & 1) {
                    actor->subState = 3;
                    tomba->subState = 0x38;
                    tomba->step = 2;
                } else {
                    actor->subState = 4;
                }
            } else {
                actor->unk68 = 1;
                actor->subState = 2;
                g_Area0SpawnedIndexedPickupMask = 1;
            }
        } else {
            s = g_SceneState_u8Array;
            if (S32_AT(s, 0x48) == 1) {
                actor->subState = 2;
                actor->unk68 = 0;
                S32_AT(s, 0x48) = 0;
            }
        }
        break;
    case 1:
        s2 = g_SceneState_u8Array;
        if (s2[6] != 0) {
            actor->unk68 = 1;
            actor->subState++;
            S32_AT(s2, 0x48) = 1;
            f_PlaySoundEffect(0x85, 0, 0);
            f_QueueResourceMessage(0x50, 0x41);
        }
        break;
    case 2:
        if (f_RunCryingDoorPersistentInteriorTransition(actor) != 0) {
            actor->subState = 0;
        }
        break;
    case 3:
        if (g_TombaCutsceneControl != 0) {
            actor->subState++;
        }
        break;
    case 4:
        switch (actor->step) {
        case 0:
            actor->step++;
            if (g_ScriptedInteractionMode == 2) {
                g_ScriptedInteractionMode = 0;
            }
            f_QueueResourceMessage(0x51, 0x41);
            f_PlaySoundEffect(0x19, 0, 0xF);
            break;
        case 1:
            if (actor->onGround == 0) {
                if ((g_Tomba_facing & 1) == actor->contactSide) {
                    actor->subState = 0;
                    actor->step = 0;
                }
            } else if ((tomba->statusFlags & 2) && (tomba->onGround & 0x80) && tomba->forceUpdate == 0) {
                g_ScriptedInteractionMode = 2;
                D_800BF81E = 0;
                actor->subState = 1;
                actor->step = 0;
            }
            break;
        }
        break;
    }
}

typedef struct { u8 pad[0x84]; u16 h84; u16 h86; } TS_6dce;
/* Runs a bidirectional contact passage between Donglin section IDs 0x12 and 0x13. It prepares the transition,
 * updates the current section, offsets Tomba and the entrance vertically by 0xC4 or -0xC4, mirrors the
 * entrance side, and restores control after each handshake. */
void f_RunDonglinSections12And13PassageTransition(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *g;
    u8 *g2;

    switch (actor->step) {
    case 0:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->step++;
            f_PrepareInteriorTransition(actor);
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
            g_InteriorTransitionGate = 2;
        }
        break;
    case 1:
        g = g_SceneState_u8Array;
        if (g[7] == 0) {
            g_AreaSection = 0x13;
            g[7] = 1;
            actor->step++;
            tomba->state = 4;
            tomba->subState = 0x24;
            tomba->step = 0;
            g[0x17] = 0x10;
            tomba->z += 0xC4;
            actor->z += 0x80;
        }
        break;
    case 2:
        if (g_InteriorTransitionGate == 0) {
            actor->step++;
            g_ScriptedInteractionMode = 0;
            actor->flags = 1;
            ((TS_6dce *)actor)->h84 += 0x320;
            ((TS_6dce *)actor)->h86 += 0x320;
            actor->contactSide = 1 - actor->contactSide;
        }
        break;
    case 3:
        if (actor->onGround != 0) {
            if (tomba->onGround != 0 && tomba->forceUpdate == 0) {
                actor->step++;
                f_PrepareInteriorTransition(actor);
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
                g_InteriorTransitionGate = 2;
            }
            actor->onGround = 0;
        }
        break;
    case 4:
        g2 = g_SceneState_u8Array;
        if (g2[7] == 0) {
            g_AreaSection = 0x12;
            g2[7] = 1;
            actor->step++;
            tomba->state = 4;
            tomba->subState = 0x24;
            tomba->step = 0;
            g2[0x17] = 0;
            tomba->z -= 0xC4;
            actor->z -= 0x80;
        }
        break;
    case 5:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 0;
            g_ScriptedInteractionMode = 0;
            actor->flags = 1;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset -= 0x320;
            actor->height -= 0x320;
        }
        break;
    }
    f_UpdateEntranceContactIndicator(actor, 0x63);
}

/* Runs router mode 0x0B as a full weaponless-interior door lifecycle. It begins entry, opens and mirrors the
 * door, waits for the interior-transition handshake, supports a later exit request, closes the door, and
 * restores the entrance scale and side state. */
void f_RunDonglinInteriorMode0BDoorTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g;

    if (tomba->interaction == 7) {
    switch (actor->step) {
    case 0:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            u8 *h = g_SceneState_u8Array;
            u8 *sp = &g_ScriptedInteractionMode;
            actor->flags = 2;
            actor->step++;
            h[0x10] = 1;
            h[0xF] = actor->subtype;
            if (*sp == 0) {
                *sp = 2;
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
        g = g_SceneState_u8Array;
        if (g[0x10] == 2 && g[7] == 0) {
            actor->flags = 1;
            actor->step++;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset += 0x320;
            actor->height += 0x320;
        }
        break;
    case 3:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0 && g_InteriorTransitionGate == 0) {
            actor->step++;
            f_BeginInteriorExitTransition(actor);
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
        }
        break;
    case 4:
        g = g_SceneState_u8Array;
        if (g[0x10] == 4 && g[7] == 0) {
            actor->step++;
            g[0x10] = 0;
        }
        break;
    case 5:
        if (f_CloseInteriorEntranceDoor(actor) != 0) {
            actor->flags = 1;
            actor->step = 0;
            actor->contactSide = 1 - actor->contactSide;
            actor->heightOffset -= 0x320;
            actor->height -= 0x320;
        }
        break;
    }
    } else {
        f_UpdateInteriorEntranceDoorTransition(actor);
    }
}

extern u16 g_FrameCounter_u16_2;
extern u8 g_EventMythicalTowerOfWisdom;
extern s8 g_TransitionDirection;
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
        if (g_ScriptedInteractionMode == 2) {
            g_ScriptedInteractionMode = 0;
        }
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
/* Runs the Mythical Tower of Wisdom entrance effect and contact path. Before event 0x64 is complete it
 * presents message 0x42; after completion it animates the entrance's rotation offset, stages Tomba's
 * transition state, and initiates warp destination 0x1200. */
void f_RunMythicalTowerWisdomEntranceSequence(Actor *actor) {
    Tomba *tomba = g_Tomba;

    switch (actor->subState) {
    case 0:
        if (g_EventMythicalTowerOfWisdom >= 3) {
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
        if (g_EventMythicalTowerOfWisdom >= 3) {
            inl_gate(actor, tomba);
        }
        break;
    case 2:
        do {
            actor->subState = 3;
        } while (0);
        g_GameplayPhase = 1;
        g_SceneState_u8Array[7] = 2;
        g_SceneState_u8Array[0x31] = 1;
        S16_AT(g_SceneState_u8Array, 0x32) = 0x1200;
        break;
    }
}

/* Runs the complementary Mythical Tower of Wisdom route. On section 0x14 it first closes and mirrors the
 * entrance and records section 0x11; subsequent contact animates the same rotation offset and initiates warp
 * destination 0x1200. */
void f_RunMythicalTowerWisdomReturnSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s32 done;
    u16 t;

    switch (actor->subState) {
    case 0:
        if (g_AreaSection == 20) {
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
            g_AreaSection = 17;
        }
        break;
    case 2:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            actor->subState = 3;
            g_ScriptedInteractionMode = 2;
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
            S16_AT(s, 0x32) = 0x1200;
        }
        break;
    }
}

/* Runs the purification-gated door between Donglin section IDs 0x0E and 0x0F. It closes and mirrors the
 * entrance when arriving from section 0x0E, presents message 0x2B while the area is unpurified, and after
 * purification opens the door and initiates warp destination 0x011C. */
void f_RunDonglinSections0EAnd0FPurificationDoor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    s8 *q;

    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0] == 0xE) {
            a[5] = 1;
            a[0] = 2;
            S16_AT(a, 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            S16_AT(a, 0x42) = 0xF;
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
            g_GameState.pad1[0] = 0xF;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (!(g_PurifiedAreas & 2)) {
                a[5]++;
            } else {
                q = (s8 *)g_SceneState_u8Array;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    g_ScriptedInteractionMode = 2;
                    a[0] = 2;
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
            }
        }
        break;
    case 4:
        switch (a[6]) {
        case 0:
            a[6]++;
            if (g_ScriptedInteractionMode == 2) {
                g_ScriptedInteractionMode = 0;
            }
            f_QueueResourceMessage(0x2B, 0x41);
            f_PlaySoundEffect(0x19, 0, 0xF);
            break;
        case 1:
            if (a[0x29] == 0 && (g_Tomba_facing & 1) == a[0x5F]) {
                a[5] = 3;
                a[6] = 0;
            }
            break;
        }
        break;
    case 5:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
            g_GameplayPhase = 1;
            g = g_SceneState_u8Array;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x11C;
        }
        break;
    }
}

typedef struct { s16 x, y, z; u8 b6; s16 w, h; } TEnt06;
extern u8 D_80144F20[];
extern u8 D_80144F30[];
extern TEnt06 D_80144F40[];
extern u8 g_CurrentInterior;
extern u8 g_Tomba_statusFlags;
/* Shared lifecycle for Donglin Forest interior entrances and doors, selecting room models and dispatching
 * ordinary, Laughing Door, Crying Door, and Mythical Tower transitions. */
void f_UpdateDonglinInteriorEntranceActor(Actor *actor) {
    u8 k;

    switch (actor->state) {
    case 0: /* set up; the tables by subtype: model, plane, and the box in front of the door */
        /* 0x63 = kind 0 seen from the other place */
        if (actor->subtype == 0x63) {
            actor->subtype = 0;
            actor->unk66 = 0x63;
        } else {
            actor->unk66 = 0;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_80144F20[actor->subtype]) != 0) {
            break;
        }
        actor->state++;
        actor->poolFlags |= 0x80;
        k = D_80144F30[actor->subtype];
        if (k != 0) {
            actor->zone = k;
            if (D_80144F40[actor->subtype].x != 0) {
                actor->unk60 = (u16)D_80144F40[actor->subtype].x - actor->x;
            } else {
                actor->unk60 = D_80144F40[actor->subtype].x;
            }
            if (D_80144F40[actor->subtype].z != 0) {
                actor->unk64 = (u16)D_80144F40[actor->subtype].z - actor->z;
            } else {
                actor->unk64 = D_80144F40[actor->subtype].z;
            }
            actor->unk62 = D_80144F40[actor->subtype].y;
            actor->contactSide = D_80144F40[actor->subtype].b6;
            actor->width = D_80144F40[actor->subtype].w;
            actor->radius = actor->width / 2;
            {
                u16 hh = D_80144F40[actor->subtype].h;
                actor->flags = 1;
                actor->height = hh;
            }
            actor->heightOffset = actor->height / 2;
        }
        actor->unk50 = 0;
        actor->onGround = 0;
        actor->unkBF = 1;
        actor->unk5A = actor->rotY;
        /* its state: contents, sound, whether it starts open */
        switch (actor->subtype) {
        case 0:
            actor->unk68 = 0;
            actor->animation = 1;
            if (actor->unk66 == 0x63) {
                actor->unk60 = 0x2569 - actor->x;
                actor->unk62 = D_80144F40[actor->subtype].y;
                actor->unk64 = 0x1FC0 - actor->z;
                actor->contactSide = 1;
                f_SetActorPartModel(actor->parts[0], 0xC, 0x1D);
            }
            break;
        case 4: /* Tomba has just come out of this door. */
            {
                u8 *g = g_SceneState_u8Array;
                if (g[0xE] != 0 && g[0xF] == 4) {
                    actor->state = 1;
                    actor->subState = 0;
                    actor->step = 2;
                }
            }
        case 5:
            actor->partFrame = 0;
            actor->unkBF = 0;
            break;
        case 2:
        case 3:
        case 6:
            actor->animation = 1;
            break;
        case 7:
            actor->unkBF = 0;
            actor->partFrame = 0;
            {
                u8 *g = g_SceneState_u8Array;
                if (g[0xE] != 0 && g[0xF] == 4) {
                    actor->state = 1;
                    actor->subState = 0;
                    actor->step = 2;
                }
            }
            break;
        case 1:
        case 8:
            actor->unkBF = 0;
            actor->partFrame = 0;
            break;
        case 10:
            actor->animation = 0;
            break;
        case 11: /* the tower: by the step of its event */
            actor->animation = 1;
            if (g_EventMythicalTowerOfWisdom == 0) {
                actor->behaviour = 0;
            } else if (g_EventMythicalTowerOfWisdom < 3) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 2;
            }
            break;
        case 12: /* with time stopped, another model */
            actor->animation = 1;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x5F);
            }
            break;
        case 9:
            break;
        }
        break;
    case 1: /* While he is inside, only the door of that interior is drawn. */
        {
            u8 *g = g_SceneState_u8Array;
            if (g[0xE] != 0) {
                if (g[0xF] == actor->subtype) {
                    f_QueueClass4ActorForRender(actor);
                }
            } else {
                f_TestAndQueueActorForRender(actor);
            }
        }
        /* its own update */
        switch (actor->subtype) {
        case 0:
            f_RunCryingDoorMode0Or12EntranceSequence(actor);
            break;
        case 1: /* It opens by itself when he comes into its plane. */
            {
                Tomba *tomba = g_Tomba;
                switch (actor->subState) {
                case 0:
                    if (tomba->zone == actor->zone && tomba->subState == 0) {
                        actor->subState = 1;
                        g_ScriptedInteractionMode = 2;
                    }
                    break;
                case 1:
                    actor->subState = 2;
                    actor->onGround = 1;
                    g_TransitionDirection_u8 = (1 - actor->contactSide) << 4;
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
                f_UpdateEntranceContactIndicator(actor, 0x5D);
            }
            break;
        case 2:
            f_RunLaughingDoorEntranceTransition(actor);
            break;
        case 3:
            f_RunCryingDoorEntranceTransition(actor);
            break;
        case 4:
        case 5:
            f_UpdateInteriorEntranceDoorTransition(actor);
            break;
        case 6:
            f_RunLaughingDoorEntranceTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x5F);
            break;
        case 7:
            f_RunDonglinSections12And13PassageTransition(actor);
            break;
        case 8:
            f_RunDonglinInteriorMode0BDoorTransition(actor);
            break;
        case 10: /* only for the small Tomba */
            {
                u8 *g = (u8 *)&g_GameState;
                if (g[1] == 0x13) {
                    actor->active = 0;
                    break;
                }
                if (g_Tomba_statusFlags & 4) {
                    f_UpdateInteriorEntranceDoorTransition(actor);
                }
                if (g[1] == 0x13) {
                    u8 *o = actor->unk14;
                    if (o != NULL && o[4] < 2) {
                        o[4] = 2;
                        AS_S32(actor->unk14) = 0;
                        actor->subStep = 0;
                    }
                } else {
                    f_UpdateEntranceContactIndicator(actor, 0x67);
                }
            }
            break;
        case 11: /* the tower: hidden, shows itself, open, and the way back */
            switch (actor->behaviour) {
            case 0:
                switch (actor->subState) {
                case 0:
                    if (g_EventMythicalTowerOfWisdom == 1) {
                        actor->subState = 1;
                        f_SpawnMovingTransientEffectAtFixedPosition(0x719, POS(actor), -0x20, (u8 *)&actor->rotX);
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                case 1:
                    if (g_EventMythicalTowerOfWisdom >= 2) {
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
                f_RunMythicalTowerWisdomEntranceSequence(actor);
                f_UpdateEntranceContactIndicator(actor, 0x6C);
                break;
            case 2:
                f_RunMythicalTowerWisdomReturnSequence(actor);
                f_UpdateEntranceContactIndicator(actor, 0x6C);
                break;
            }
            break;
        case 12:
            f_RunDonglinSections0EAnd0FPurificationDoor(actor);
            break;
        case 9:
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

void f_RunCryingDoorMode0Or12EntranceSequenceWrapper(void) {
    ((s32 (*)())f_RunCryingDoorMode0Or12EntranceSequence)();
}

void f_UpdateForestDoorTransitionWithMarker(Actor *actor) {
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
        actor->onGround = k;
        g_TransitionDirection = (k - actor->contactSide) * 16;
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
    f_UpdateEntranceContactIndicator(actor, 0x5D);
}

void f_RunLaughingDoorEntranceTransitionWrapper(void) {
    ((void (*)())f_RunLaughingDoorEntranceTransition)();
}

void f_RunCryingDoorEntranceTransitionWrapper(void) {
    ((void (*)())f_RunCryingDoorEntranceTransition)();
}

void f_UpdateInteriorEntranceDoorTransitionWrapper_8012074C(void) {
    f_UpdateInteriorEntranceDoorTransition();
}

void f_UpdateInteriorEntranceDoorTransitionWrapper_8012076C(void) {
    f_UpdateInteriorEntranceDoorTransition();
}

void f_UpdateLaughingDoorWithMarker(Actor *actor) {
    ((void (*)())f_RunLaughingDoorEntranceTransition)();
    f_UpdateEntranceContactIndicator(actor, 0x5F);
}

void f_UpdateLockedDoorTransition(Actor *actor)
{
    u8 *t;

    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition(actor);
    }
    if (g_AreaSection == 0x13) {
        t = actor->unk14;
        if (t != NULL && t[4] < 2) {
            t[4] = 2;
            actor->unk14 = NULL;
            actor->subStep = 0;
        }
    } else {
        f_UpdateEntranceContactIndicator(actor, 0x67);
    }
}

/* Updates the Mythical Tower of Wisdom entrance effect and its contact indicator. Visibility and lifecycle
 * are gated directly by the tower event state. */
void f_UpdateMythicalTowerEntranceEffect(Actor *actor) {
    switch (actor->behaviour) {
    case 0:
        switch (actor->subState) {
        case 0:
            if (g_EventMythicalTowerOfWisdom == 1) {
                actor->subState = 1;
                f_SpawnMovingTransientEffectAtFixedPosition(0x719, POS(actor), -0x20, (u8 *)&actor->rotX);
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        case 1:
            if (g_EventMythicalTowerOfWisdom >= 2) {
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
        f_RunMythicalTowerWisdomEntranceSequence(actor);
        f_UpdateEntranceContactIndicator(actor, 0x6C);
        break;
    case 2:
        f_RunMythicalTowerWisdomReturnSequence(actor);
        f_UpdateEntranceContactIndicator(actor, 0x6C);
        break;
    }
}

#define P (*(s16 **)(a + 0xC0))
void f_UpdateAntlerActor(u8 *a)
{
    Tomba *tomba;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x31) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x1E;
        *(s16 *)(a + 0x82) = 0x3C;
        *(s16 *)(a + 0x84) = 0x32;
        *(s16 *)(a + 0x86) = 0x64;
        a[0] = 1;
        a[0x29] = 0;
        *(s16 *)(a + 0x60) = 0x3E0;
        a[4]++;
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
    u16 pad1;
    s16 x3, y3;
    u16 uv3;
    u16 pad2;
} SprFT4;
typedef struct { s16 vx, vy, vz, pad; } SVec;
extern void f_ProjectAndQueueFourVertexPrimitive();
#define B(o) (((u8 *)PP)[o])
void f_DrawActorTexturedCard(u8 *a)
{
    SVec *VV = (SVec *)0x1F800028;
    SprFT4 *PP = (SprFT4 *)0x1F800000;
    u8 *o;
    s32 h;
    s32 i;
    s32 n;
    u16 u0, u1, u2, u3;
    u16 t0, t1;
    s16 z;

    z = 0;
    if (a[3] == 1) {
        z = -8;
    }
    o = *(u8 **)(a + 0xC0);
    h = *(s16 *)(a + 0x6C) / 2;
    PP->code = 0x2D;
    VV[0].vx = -h;
    VV[1].vx = h;
    VV[2].vx = -h;
    VV[3].vx = h;
    PP->tpage = *(u16 *)(a + 0x60);
    PP->clut = *(u16 *)(a + 0x62);
    t0 = *(u16 *)(a + 0x68);
    t1 = *(u16 *)(a + 0x6A);
    PP->uv0 = t0;
    PP->uv1 = t1;
    B(0x1C) = B(0xC);
    B(0x24) = B(0x14);
    B(0x1D) = B(0xD) + 10;
    B(0x25) = B(0x15) + 10;
    VV[0].vy = *(u16 *)(o + 0x3A);
    VV[0].vz = 0;
    VV[1].vy = *(u16 *)(o + 0x3A);
    VV[1].vz = 0;
    VV[2].vy = *(u16 *)(o + 0x3A) + 0x32;
    VV[2].vz = 0x14;
    VV[3].vy = *(u16 *)(o + 0x3A) + 0x32;
    VV[3].vz = 0x14;
    f_ProjectAndQueueFourVertexPrimitive(PP, (void *)0x1F800028, z);
    u0 = *(u16 *)(a + 0x64);
    u1 = *(u16 *)(a + 0x66);
    u2 = *(u16 *)(a + 0x68);
    u3 = *(u16 *)(a + 0x6A);
    VV[2].vz = 0;
    VV[3].vz = 0;
    VV[0].vy = *(u16 *)(o + 0x3A) - 0x50;
    VV[1].vy = *(u16 *)(o + 0x3A) - 0x50;
    VV[2].vy = *(u16 *)(o + 0x3A);
    VV[3].vy = *(u16 *)(o + 0x3A);
    n = (u16)(*(u16 *)(o + 0x3A) / 80);
    PP->uv0 = u0;
    PP->uv1 = u1;
    PP->uv2 = u2;
    PP->uv3 = u3;
    for (i = 0; i < n; i++) {
        f_ProjectAndQueueFourVertexPrimitive(PP, VV, -8);
        VV[0].vy -= 0x50;
        VV[1].vy -= 0x50;
        VV[2].vy -= 0x50;
        VV[3].vy -= 0x50;
    }
    f_ProjectAndQueueFourVertexPrimitive(PP, VV, z);
}

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
extern AreaSVec g_ScratchVectorA;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
extern AreaScratchD0 g_Camera;
extern AreaMatrix g_ScratchMatrix0_AreaMatrix;
/* Draws the actor with the matrix of its first model part times the camera's. */
void f_DrawActorWithPart0Transform(u8 *a) {
    g_ScratchVectorA.x = S16_AT(PTR_AT(a, 0xC0), 0x2C);
    g_ScratchVectorA.y = S16_AT(PTR_AT(a, 0xC0), 0x30);
    g_ScratchVectorA.z = S16_AT(PTR_AT(a, 0xC0), 0x34);
    MulMatrix0(&g_Camera.m, PTR_AT(a, 0xC0) + 0x18, &g_ScratchMatrix0_AreaMatrix);
    ApplyRotMatrix(&g_ScratchVectorA, g_ScratchMatrix0_AreaMatrix.t);
    g_ScratchMatrix0_AreaMatrix.t[0] += g_Camera.m.t[0];
    g_ScratchMatrix0_AreaMatrix.t[1] += g_Camera.m.t[1];
    g_ScratchMatrix0_AreaMatrix.t[2] += g_Camera.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0_AreaMatrix);
    SetTransMatrix(&g_ScratchMatrix0_AreaMatrix);
    f_DrawActorTexturedCard(a);
}

#define C (*(u8 **)(a + 0xC0))
extern u16 D_80144FDC[];
void f_InitializeHangingChainActor(u8 *a) {
    u16 *t;
    s32 one;
    s32 n;
    a[8] = 1;
    one = 1;
    if (g_FreeModelPartCount <= 0) {
        a[4] = 3;
        return;
    }
    a[0xB] = 2;
    S16_AT(a, 0x60) = 0xF;
    S16_AT(a, 0x62) = 0x3EFF;
    S16_AT(a, 0x64) = 0x1C00;
    S16_AT(a, 0x66) = 0x1C0F;
    S16_AT(a, 0x68) = 0x2C00;
    S16_AT(a, 0x6A) = 0x2C0F;
    S16_AT(a, 0x6C) = 0x50;
    a[9] = one;
    S16_AT(a, 0x6E) = 0;
    a[4]++;
    t = &D_80144FDC[a[3] * 3];
    C = (u8 *)f_AllocateActorModelPart();
    *(s16 *)(C + 6) = -1;
    *(s16 *)(C + 0) = 0;
    *(s16 *)(C + 4) = 0;
    *(s16 *)(C + 8) = 0;
    *(s16 *)(C + 0xA) = 0;
    *(s16 *)(C + 0xC) = 0;
    *(s32 *)(C + 0x40) = 0;
    S16_AT(a, 0x88) = 0;
    S16_AT(a, 0x8A) = 0;
    S16_AT(a, 0x8C) = 0;
    S16_AT(a, 0x54) = t[0];
    S16_AT(a, 0x56) = t[1];
    S16_AT(a, 0x58) = t[2];
    n = a[3];
    if (n != 0) {
        if (n != one) {
            goto other;
        }
        S16_AT(a, 0x2E) = 0x3500;
    }
    *(s16 *)(C + 0x3A) = U16_AT(a, 0x32) + 0x23C0;
    S16_AT(a, 0x32) -= *(u16 *)(C + 0x3A);
    return;
other:
    S16_AT(a, 0x32) -= 0x118;
    *(s16 *)(C + 0x3A) = 0x300;
    S16_AT(a, 0x56) = 0x400;
}

extern u16 g_CameraYaw;
void f_UpdateHangingChainActor(Actor *actor) {
    s32 st = actor->state;
    switch (st) {
    case 0:
        f_InitializeHangingChainActor(actor);
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        if (actor->subtype < 2) {
            actor->y = AS_U16(actor->linked->y);
            U16_AT(actor->parts[0], 0x3A) = AS_U16(actor->y) + 0x23C0;
            AS_U16(actor->y) -= U16_AT(actor->parts[0], 0x3A);
            actor->rotY = -g_CameraYaw;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = st;
        f_QueueClass4ActorForRender(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u16 g_StoredAppearanceAndPhysics;
extern u8 D_800BFB20;
extern u8 D_80144FF0[];
extern u8 D_80144FF8[];
/* Runs the ordinary mode-0 Ghost Sticker capture sequence: locks Tomba, starts event 0x7C, focuses the
 * camera, executes the optional Clear Fruit scripts, and completes the event before restoring control. */
void f_RunGhostStickerMode0CaptureSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[6]) {
    case 0: /* Tomba touches it dressed in clothes item 0x6C */
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[6]++;
                f_BeginScriptedInteractionAudio(1, 2);
                f_ResetTombaControlState(tomba);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 4);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1: /* the camera goes near */
        a[6]++;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x200;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2: /* He turns to it and walks into it. */
        if (c[0x66] == 3 && f_StepActorYawTowardAngle(tomba, (s16)(tomba->planeYaw + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[6]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        } else {
            POS_X(tomba) -= tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) -= tomba->velZ * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4: /* a script; a second one if he has the Clear Fruit */
        a[6]++;
        f_InitializeActorScript(a, 0, D_80144FF0);
        a[0x70] = 1;
        break;
    case 5:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB20 == 0) {
                a[6] += 2;
            } else {
                a[6]++;
                f_InitializeActorScript(a, 0, D_80144FF8);
                a[0x70] = 1;
            }
        }
        break;
    case 6:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 7: /* He turns round and is thrown out. */
        if (f_StepActorYawTowardAngle(tomba, tomba->planeYaw, 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[6]++;
            f_SetTombaAnimationIfChanged(tomba, 0x69, 0);
        }
        break;
    case 8:
        if (*(s16 *)(a + 0x4A) > 0) {
            tomba->subState = 0x22;
            a[6]++;
        }
    case 9: /* the event is finished */
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
            c[0x64] = 6;
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            POS_X(tomba) += tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) += tomba->velZ * *(s16 *)(a + 0x44);
            POS_Y(tomba) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 10: /* the camera is back */
        if (c[0x66] == 3) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Runs the mode-0 Ghost Sticker sequence selected when Ghost Portrait use survives an area transition. It
 * places Tomba at fixed coordinates, runs the capture scripts and motion, updates event 0x7C, and returns
 * nonzero when the sequence is ready to reset. */
s32 f_RunGhostStickerMode0PortraitResumeSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[6]) {
    case 0:
        a[6]++;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
        tomba->x = 0x647D;
        tomba->y = -0x70C;
        tomba->z = 0x478C;
        f_SetCameraMode(1);
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x200;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(a, 0, D_80144FF0);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB20 == 0) {
                a[6] += 2;
            } else {
                a[6]++;
                f_InitializeActorScript(a, 0, D_80144FF8);
                a[0x70] = 1;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 4:
        if (f_StepActorYawTowardAngle(tomba, tomba->planeYaw, 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[6]++;
            f_SetTombaAnimationIfChanged(tomba, 0x69, 0);
        }
        break;
    case 5:
        if (*(s16 *)(a + 0x4A) > 0) {
            tomba->subState = 0x22;
            a[6]++;
        }
    case 6:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
            f_RestorePreviousCameraMode();
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            POS_X(tomba) += tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) += tomba->velZ * *(s16 *)(a + 0x44);
            POS_Y(tomba) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 7:
        if (c[0x66] == 3) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern s32 D_800BF858;
extern void f_SetCameraFocusPosition();
extern s32 f_TestActorVisibilityWithXYZOffset();
extern s32 f_RunForestEntranceGhostGateCompletionScript();
extern s32 f_QuantizeActorDistanceToPoint();
extern s32 f_SpawnTransientEffectAtFixedPosition();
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
/* Runs Ghost Sticker reward mode 1. The first eligible completion sets DonglinForestProgress bit 3 and grants
 * item 0x4F; later or already-consumed branches skip the item or use the native health fallback, then
 * complete event 0x7C. */
void f_RunGhostStickerMode1RewardSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[5]) {
    case 0: /* Tomba touches it dressed in clothes item 0x6C */
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[5]++;
                f_BeginScriptedInteractionAudio(1, 2);
                f_ResetTombaControlState(tomba);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 4);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1: /* the camera goes near */
        a[5]++;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x200;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2: /* He turns to it and walks into it. */
        if (c[0x66] == 3 && f_StepActorYawTowardAngle(tomba, (s16)(tomba->planeYaw + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
        } else {
            POS_X(tomba) -= tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) -= tomba->velZ * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4: /* the first time: item 0x4F; later: health */
        if (!(D_800BF858 & 1)) {
            u8 *g = (u8 *)&g_GameState;
            if (!(g[0x1AD] & 8)) {
                *(s16 *)(a + 0x68) = 0x4F;
                a[5]++;
                g[0x1AD] |= 8;
            } else {
                a[5] += 2;
            }
            {
                u8 *s = (u8 *)g_SceneState;
                *(s32 *)(s + 0x50) |= 1;
            }
        } else {
            a[5] += 3;
        }
        break;
    case 5: /* the item */
        if (f_GrantNonGemPickupReward(a) != 0) {
            a[5] += 2;
        }
        break;
    case 6: /* the health */
        if (f_GrantPickupHealth(a, 1) != 0) {
            a[7] = 0;
            a[5]++;
        }
        break;
    case 7: /* He turns round and is thrown out. */
        if (f_StepActorYawTowardAngle(tomba, tomba->planeYaw, 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[5]++;
            f_SetTombaAnimationIfChanged(tomba, 0x69, 0);
        }
        break;
    case 8:
        if (*(s16 *)(a + 0x4A) > 0) {
            tomba->subState = 0x22;
            a[5]++;
        }
    case 9: /* the event is finished */
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
            c[0x64] = 6;
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            POS_X(tomba) += tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) += tomba->velZ * *(s16 *)(a + 0x44);
            POS_Y(tomba) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 10: /* the camera is back */
        if (c[0x66] == 3) {
            a[5] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Runs Ghost Sticker reward mode 2. Its first eligible branch grants item 0x6C when Clear Fruit is absent;
 * consumed and fallback branches bypass that grant before completing event 0x7C. */
void f_RunGhostStickerMode2RewardSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[5]) {
    case 0: /* Tomba touches it dressed in clothes item 0x6C */
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[5]++;
                f_BeginScriptedInteractionAudio(1, 2);
                f_ResetTombaControlState(tomba);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 4);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1: /* the camera goes near */
        a[5]++;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x400;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2: /* He turns to it and walks into it. */
        if (c[0x66] == 3 && f_StepActorYawTowardAngle(tomba, tomba->planeYaw, 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
        } else {
            POS_X(tomba) += tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) += tomba->velZ * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4: /* the first time, without the Clear Fruit: item 0x6C; else health */
        if (!(D_800BF858 & 2)) {
            if (D_800BFB20 == 0) {
                *(s16 *)(a + 0x68) = 0x6C;
                a[5]++;
            } else {
                a[5] += 2;
            }
            {
                u8 *s = (u8 *)g_SceneState;
                *(s32 *)(s + 0x50) |= 2;
            }
        } else {
            a[5] += 3;
        }
        break;
    case 5: /* the item */
        if (f_GrantNonGemPickupReward(a) != 0) {
            a[5] += 2;
        }
        break;
    case 6: /* the health */
        if (f_GrantPickupHealth(a, 1) != 0) {
            a[7] = 0;
            a[5]++;
        }
        break;
    case 7: /* He turns round and is thrown out. */
        if (f_StepActorYawTowardAngle(tomba, (s16)(tomba->planeYaw + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[5]++;
            f_SetTombaAnimationIfChanged(tomba, 0x69, 0);
        }
        break;
    case 8:
        if (*(s16 *)(a + 0x4A) > 0) {
            tomba->subState = 0x22;
            a[5]++;
        }
    case 9: /* the event is finished */
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
            c[0x64] = 6;
            f_SetTombaAnimationIfChanged(tomba, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            POS_X(tomba) -= tomba->velX * *(s16 *)(a + 0x44);
            POS_Z(tomba) -= tomba->velZ * *(s16 *)(a + 0x44);
            POS_Y(tomba) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 10: /* the camera is back */
        if (c[0x66] == 3) {
            a[5] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_800BFA2B_u8;
/* Shared Ghost Sticker lifecycle for its three mode variants, including Ghost Portrait use, scripted capture
 * phases, event 0x7C start/update calls, rendering, and cleanup. */
void f_UpdateGhostStickerQuestActor(Actor *actor)
{
    s32 st = actor->state;
    u8 *g;

    switch (st) {
    case 0:
        actor->state = 1;
        actor->flags = 1;
        switch (actor->subtype) {
        case 0:
            actor->radius = 0x78;
            actor->width = 0xF0;
            actor->heightOffset = 0xC8;
            actor->height = 0x190;
            break;
        case 1:
        case 2:
            actor->radius = 0x40;
            actor->width = 0x80;
            actor->heightOffset = 0xC8;
            actor->height = 0x190;
            break;
        }
        actor->onGround = 0;
        f_ResolveActorAreaPlanePosition(actor);
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            switch (actor->subState) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[1] == 2 && g[0x1BB] != 0) {
                    actor->subState = 2;
                } else {
                    actor->subState = 1;
                }
                break;
            case 1:
                f_RunGhostStickerMode0CaptureSequence(actor);
                break;
            case 2:
                if (f_RunGhostStickerMode0PortraitResumeSequence(actor)) {
                    actor->subState = 1;
                    D_800BFA2B_u8 = 0;
                }
                break;
            }
            break;
        case 1:
            f_RunGhostStickerMode1RewardSequence(actor);
            break;
        case 2:
            f_RunGhostStickerMode2RewardSequence(actor);
            break;
        }
        f_TestAndQueueActorForRender(actor);
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s8 D_800BFA2B;
void f_UpdateGhostStickerMode0(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((g_GameState.pad1[0] == 2) && (g_GameState.pad1[0x1BA] != 0)) {
            actor->subState = (u8) g_GameState.pad1[0];
            return;
        }
        actor->subState = 1U;
        return;
    case 1:
        f_RunGhostStickerMode0CaptureSequence(actor);
        return;
    case 2:
        if (f_RunGhostStickerMode0PortraitResumeSequence(actor) != 0) {
            actor->subState = 1U;
            D_800BFA2B = 0;
        }
        return;
    }
}

void f_UpdateDonglinForestPegState2(Actor *actor) {
    s32 st = actor->step;
    u8 *g;
    switch (st) {
    case 0:
        if (g_Tomba_health != 0) {
            g_ScriptedInteractionMode = 2;
            actor->flags = 2;
            f_PlaySoundEffect(0x82, 0, 0);
            actor->step++;
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0x10;
            if (actor->subtype == 0) {
                f_UnlockWarpDestinationAndAreaDoor(6, 0x14);
            }
        }
        break;
    case 1:
        if (AS_U16(actor->scaleY) <= 0x200) {
            actor->scaleY = 0x100;
            AS_U16(actor->y) += 0x10;
            actor->step++;
            f_StartEvent(0x1E);
            g = (u8 *)&g_GameState;
            g[0x15B] |= st << actor->subtype;
        } else {
            AS_U16(actor->scaleY) -= 0x1D0;
        }
        break;
    case 2:
        break;
    }
}

/* Lifecycle for indexed Forest Peg actors. Hammering a peg records its persistent bit, starts Take the
 * Grapple (event 0x1E), and unlocks the first associated warp destination. */
void f_UpdateDonglinForestPegActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2C) != 0) {
            break;
        }
        S16_AT(actor, 0x80) = 0x50;
        S16_AT(actor, 0x82) = 0xA0;
        S16_AT(actor, 0x84) = 0xFA;
        S16_AT(actor, 0x86) = 0xFA;
        actor->flags = 1;
        actor->hitAngle = 0;
        actor->state++;
        if ((D_800BF9CB >> actor->subtype) & 1) {
            actor->scaleY = 0x100;
            actor->flags = 2;
            S16_AT(actor, 0x32) += 0x10;
            actor->renderMode |= 4;
            (actor->parts[0])[0x3F] = 0x10;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        f_UpdateDonglinForestPegState2(actor);
        f_UpdateActorScaledModelTransforms(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BFA10;
static inline u8 *GS_2524(void)
{
    return (u8 *)&g_GameState;
}
/* Updates the moving Donglin switch mechanism variants. It records the active switch index, animates press
 * and reset motion, updates event 0x7E, and advances Switch with Donglin progress after the scripted
 * descending branch. */
void f_UpdateDonglinSwitchMechanismState(u8 *a)
{
    s32 v;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            D_800BFA10 = a[3];
            S16_AT(a, 0x40) = 0xA;
            a[5]++;
        }
        break;
    case 1:
        S16_AT(a, 0x32) += 0xA;
        if (--S16_AT(a, 0x40) == 0) {
            f_UpdateEvent(0x7E);
            a[5]++;
        }
        break;
    case 2:
        if (a[3] != D_800BFA10) {
            S16_AT(a, 0x40) = 0xA;
            a[5]++;
        }
        break;
    case 3:
        S16_AT(a, 0x32) -= 0xA;
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
        }
        break;
    case 4:
        v = a[0x5F];
        if (v & 2) {
            if (!(v & 1)) {
                S16_AT(a, 0x40) = 0xA;
                a[5]++;
            }
        }
        break;
    case 5:
        if ((*(s32 *)(a + 0x5C) & 0x3000000) == 0x2000000) {
            if (S16_AT(a, 0x40) == 0) {
                a[5]++;
            } else {
                S16_AT(a, 0x40)--;
            }
        } else {
            a[5]--;
        }
        break;
    case 6:
        S16_AT(a, 0x36) -= 0xA;
        if (S16_AT(a, 0x36) <= S16_AT(a, 0x74)) {
            S16_AT(a, 0x36) = S16_AT(a, 0x74);
            a[0x5E] = 0;
            S16_AT(a, 0x40) = 4;
            a[5]++;
        }
        break;
    case 7:
        S16_AT(a, 0x32) += 8;
        if (--S16_AT(a, 0x40) == 0) {
            GS_2524()[0xC2]++;
            f_PlaySoundEffect(0x1A, 0x14, 0);
            a[5] = 0;
        }
        break;
    }
    a[0x5F] = 0;
}

/* Runs the short switch-activation cutscene shared by the Donglin switch actor and one related scene actor:
 * locks Tomba at the switch, enables letterboxing, animates the press, records DonglinForestProgress bit 2,
 * then releases the parent state. */
void f_RunDonglinSwitchActivationCutscene(u8 *a) {
    Tomba *tomba;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            tomba = g_Tomba;
            a[6] = 1;
            f_ResetTombaControlState(tomba);
            tomba->x = U16_AT(a, 0x2E);
            tomba->z = U16_AT(a, 0x36);
            g_ScriptedInteractionMode = 2;
            f_PlaySoundEffect(0x1A, 0xA, 0);
            S16_AT(a, 0x40) = 8;
            g = (u8 *)&g_GameState;
            g[0x1AD] |= 4;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x3C;
            a[6]++;
        } else {
            U16_AT(a, 0x32) += 8;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            a[6] = 0;
            a[5]++;
            g_ScriptedInteractionMode = 0;
        }
        break;
    }
}

void f_UpdateDonglinSwitchState2(u8 *a) {
    if (g_TimeStopped != 0 || a[5] != 6) {
        goto out;
    }
    switch (a[6]) {
    case 0:
        a[6]++;
        a[0] = 1;
        S16_AT(a, 0x40) = 0x1E;
        if (S16_AT(a, 0x42) >= 0x5A) {
            f_UpdateDonglinSwitchState2_0(a);
            S16_AT(a, 0x42) = 0;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(PTR_AT(a, 0xC0), 2) = 0;
            S16_AT(PTR_AT(a, 0xC0), 0) = 0;
            a[4] = 1;
        } else {
            S16_AT(PTR_AT(a, 0xC0), 2) = (g_FrameCounter_u16 & 1) * 6;
            S16_AT(PTR_AT(a, 0xC0), 0) = ((rand() & 3) - 2) * 6;
        }
        S16_AT(a, 0x42)++;
        break;
    }
    return;
out:
    a[4] = 1;
    a[0] = 1;
}

extern u8 g_FileTable_u8Array[];
extern u8 D_8014005C[];
extern u8 g_EventSwitchWithDonglin;
extern u8 D_800BFA1D;
/* Lifecycle for the mode-selected Donglin switch actors, coordinating DonglinForestProgress, DonglinSwitch,
 * and Switch with Donglin (event 0x7E).\n\nEvent ownership atlas: starts 0x7E Switch with Donglin. */
void f_UpdateDonglinSwitchActor(Actor *actor)
{
    s16 t;

    switch (actor->state) {
    case 0:
        /* set up, by kind */
        switch (actor->subtype) {
        case 0:
        case 1:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x29) != 0) {
                break;
            }
            S16_AT(actor, 0x80) = 0x64;
            S16_AT(actor, 0x82) = 0xC8;
            S16_AT(actor, 0x84) = 0x9A;
            S16_AT(actor, 0x86) = 0x9A;
            actor->flags = 1;
            actor->onGround = 0;
            S16_AT(actor, 0x54) = 0;
            S16_AT(actor, 0x56) = 0;
            S16_AT(actor, 0x58) = 0;
            actor->state++;
            /* the second one when the event has not finished: Tomba finds it for the first time */
            if (actor->subtype == 1 && g_EventSwitchWithDonglin < 2) {
                f_StartEvent(0x7E);
                t = actor->z;
                actor->z = 0x21A0;
                actor->behaviour = 1;
                actor->contactSide = 0;
                actor->subState = 4;
                actor->y -= 0x20;
                actor->scriptArg1 = t;
                break;
            }
            actor->behaviour = 0;
            /* this one is already down */
            if (actor->subtype == D_800BFA10) {
                actor->subState = 2;
                actor->y += 0x64;
            }
            break;
        case 2: /* the big one, down if it has been used */
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2B) != 0) {
                break;
            }
            S16_AT(actor, 0x80) = 0xE0;
            S16_AT(actor, 0x82) = 0x1C0;
            S16_AT(actor, 0x84) = 0x10;
            S16_AT(actor, 0x86) = 0x40;
            S16_AT(actor, 0x56) = 0x800;
            actor->flags = 1;
            S16_AT(actor, 0x54) = 0;
            S16_AT(actor, 0x58) = 0;
            actor->state++;
            if (D_800BFA1D & 4) {
                actor->subState = 1;
                actor->y += 0x40;
            }
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x46) != 0) {
                break;
            }
            S16_AT(actor, 0x80) = 0x64;
            S16_AT(actor, 0x82) = 0xC8;
            actor->flags = 1;
            S16_AT(actor, 0x84) = 0x4D;
            S16_AT(actor, 0x86) = 0x4D;
            S16_AT(actor, 0x54) = 0;
            S16_AT(actor, 0x56) = 0;
            S16_AT(actor, 0x58) = 0;
            actor->timer2 = 0;
            actor->state++;
            break;
        }
        break;
    case 1: /* every frame */
        switch (actor->subtype) {
        case 0:
        case 1:
            f_UpdateDonglinSwitchMechanismState(actor);
            break;
        case 2:
            if (actor->subState == 0) {
                f_RunDonglinSwitchActivationCutscene(actor);
            }
            break;
        case 3:
            actor->timer2 += 1;
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->onGround = 0;
        break;
    case 2: /* taken */
        if (actor->subtype == 3) {
            f_UpdateDonglinSwitchState2(actor);
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateInteractionZoneActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x190;
        actor->height = 0x320;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->behaviour = 0;
        actor->onGround = 0;
        actor->zone = 0x12;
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

void f_InitializeSwitchModel2B(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2B) == 0) {
        actor->flags = 1;
        S16_AT(actor, 0x80) = 0xE0;
        S16_AT(actor, 0x82) = 0x1C0;
        S16_AT(actor, 0x84) = 0x10;
        S16_AT(actor, 0x86) = 0x40;
        S16_AT(actor, 0x54) = 0;
        S16_AT(actor, 0x56) = 0x800;
        S16_AT(actor, 0x58) = 0;
        actor->state++;
        if (D_800BFA1D & 4) {
            actor->subState = 1;
            actor->y += 0x40;
        }
    }
}

void f_RunSwitchActivationCutsceneInState0(void *arg0) {
    if (U8_AT(arg0, 5) == 0) {
        ((void (*)())f_RunDonglinSwitchActivationCutscene)();
    }
}

void f_InitializeSwitchModel46(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x46) == 0) {
        actor->flags = 1;
        actor->radius = 100;
        actor->width = 200;
        actor->heightOffset = 0x4D;
        actor->height = 0x4D;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->timer2 = 0;
        actor->state++;
    }
}

typedef struct { s16 v; } S16S;
static inline void setv(Actor *actor, s32 x, s16 n) {
    { s32 q = ((x - actor->x) << 4) / n;
    { register s32 t __asm__("$3") = n; actor->timer = t; }
    ((struct { u8 pad[0x48]; s16 v; } *)actor)->v = q; }
    { register s32 m __asm__("$4") = actor->z; register s32 e __asm__("$3") = actor->timer; actor->velZ = (((s16)g_TombaZ_s8Array - m) << 4) / e; }
}
s32 f_BaronFliesIntoTombaScriptStep(Actor *actor) {
    s32 one = 1;
    switch (actor->interaction) {
    case 0:
        do {
            actor->interaction = one;
        } while (0);
        setv(actor, (s16)g_TombaX_s8Array, 0x10);
        f_SetActorAnimationIfChanged(actor, 3, 4);
        break;
    case 1:
        if (actor->timer == 0) {
            actor->scaleX = 0;
            actor->scaleY = 0;
            actor->scaleZ = 0;
            f_AddItemWithMessage(0x5F, 1);
            return 1;
        }
        (actor->timer)--;
        POS_X(actor) += actor->velX << 12;
        POS_Z(actor) += actor->velZ << 12;
        actor->scaleX -= 0x100;
        actor->scaleY -= 0x100;
        actor->scaleZ -= 0x100;
        break;
    }
    return 0;
}

extern u8 g_EventBaronTurnedToStone;
extern u8 D_800A43E8[];
extern u8 D_8001B354[];
extern u8 D_80145000[];
extern u8 D_801450D0[];
extern u8 D_80145100[];
/* Lifecycle of the baron turned to stone (event Baron Turned to Stone): two talks, and one more scene when
 * bit 7 of the scene mask is set. */
void f_UpdateBaronActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        /* The event is finished: he is not here. */
        if (g_EventBaronTurnedToStone == 0xFF) {
            actor->state = 3;
            break;
        }
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0x12, *(s32 *)(g + 0x14), D_800A43E8) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x18);
        f_StartActorSkeletalAnimation(actor, D_8001B354, 9);
        actor->radius = 0xF0;
        actor->width = 0x1E0;
        actor->heightOffset = 0x88;
        actor->height = 0x100;
        actor->rotY = 0x100;
        actor->tintR = 0x38;
        actor->tintG = 0x3C;
        actor->flags = 1;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->renderKind = 1;
        actor->tintB = 0x40;
        actor->state++;
        break;
    case 1: /* waiting */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            st = g_SceneState_u8Array;
            if (*(s32 *)(st + 0x4C) & 0x80) {
                actor->subState = 1;
                break;
            }
            tomba = g_Tomba;
            switch (actor->step) {
            case 0:
                /* Tomba comes near */
                if (actor->hitAngle == 3) {
                    actor->step = 1;
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    tomba->unk61 = 0;
                    /* the first talk, or the next ones */
                    if (g_EventBaronTurnedToStone == 0) {
                        f_BeginScriptedInteractionAudio(1, 4);
                        f_InitializeActorScript(actor, D_8001B354, D_80145000);
                    } else {
                        f_BeginScriptedInteractionAudio(1, 2);
                        f_InitializeActorScript(actor, D_8001B354, D_801450D0);
                    }
                    actor->scriptStatus = 1;
                }
                break;
            case 1:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    st[1] = 0;
                    actor->step = 0;
                }
                break;
            }
            break;
        case 2: /* set free: the last script, then he goes */
            f_AdvanceActorAnimationAndStoreCompletion(actor);
        case 1:
            switch (actor->step) {
            case 0:
                actor->step++;
                f_InitializeActorScript(actor, D_8001B354, D_80145100);
                actor->scriptStatus = 1;
                break;
            case 1:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    actor->state = 3;
                }
                break;
            }
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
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

#define MOD3318(d, k) \
    t = ((d) * (k)) / 128; \
    v = t; \
    if (t > 0xFF) { \
        v = 0xFF; \
    } \
    (d) = v
void f_TintBaronPrimitives(Actor *actor, u8 *p, u8 *end)
{
    u8 v;
    s32 t;
    u8 *p_p = p;

    while (p_p < end) {
        switch (p_p[7] & 0xFC) {
        case 0x34:
            MOD3318(p_p[4], actor->tintR);
            MOD3318(p_p[0x10], actor->tintR);
            MOD3318(p_p[0x1C], actor->tintR);
            MOD3318(p_p[5], actor->tintG);
            MOD3318(p_p[0x11], actor->tintG);
            MOD3318(p_p[0x1D], actor->tintG);
            MOD3318(p_p[6], actor->tintB);
            MOD3318(p_p[0x12], actor->tintB);
            MOD3318(p_p[0x1E], actor->tintB);
            p_p += 0x28;
            break;
        case 0x3C:
            MOD3318(p_p[4], actor->tintR);
            MOD3318(p_p[0x10], actor->tintR);
            MOD3318(p_p[0x1C], actor->tintR);
            MOD3318(p_p[0x28], actor->tintR);
            MOD3318(p_p[5], actor->tintG);
            MOD3318(p_p[0x11], actor->tintG);
            MOD3318(p_p[0x1D], actor->tintG);
            MOD3318(p_p[0x29], actor->tintG);
            MOD3318(p_p[6], actor->tintB);
            MOD3318(p_p[0x12], actor->tintB);
            MOD3318(p_p[0x1E], actor->tintB);
            MOD3318(p_p[0x2A], actor->tintB);
            p_p += 0x34;
            break;
        }
    }
}

extern u8 D_800E806E;
s32 f_ZoomCameraToBaronScriptStep(u8 *a) {
    u8 *c;
    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        c = g_CameraState_u8Array;
        S16_AT(c, 0x70) = 0;
        c[0x64] = 1;
        S16_AT(c, 0x6E) = 0xC0;
        S16_AT(c, 0x6C) = D_801003F8 * 35 / 10;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 1:
        if (D_800E806E == 3) {
            return 1;
        }
        break;
    }
    if (!(U16_AT(a, 0x40) & 0xF)) {
        f_PlaySoundEffect(0x38, 0, 0);
    }
    U16_AT(a, 0x40)++;
    return 0;
}

s32 f_ZoomCameraToTombaScriptStep(u8 *a)
{
    u8 *c;

    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        c = g_CameraState_u8Array;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x180;
        *(s16 *)(c + 0x70) = 0x180;
        *(s16 *)(c + 0x6C) = D_801003F8 * 35 / 10;
        f_SetCameraFocusPosition(g_Tomba_x_u8Array);
        return 0;
    case 1:
        if (D_800E806E != 3) {
            break;
        }
        return 1;
    }
    return 0;
}

s32 f_ClearBaronSignalScriptStep(void) {
    D_800BF854 = 0;
    return 1;
}

s32 f_IsBaronSignalSetScriptStep(void) {
    return D_800BF854 == 1;
}

s32 f_StartBaronAudioScriptStep(void *arg0) {
    U8_AT(arg0, 5) = (u8) (U8_AT(arg0, 5) + 1);
    f_BeginScriptedInteractionAudio(1, 3);
    return 1;
}

s32 f_SpawnBaronSparkleScriptStep(u8 *p)
{
    S13AE38 v;

    v.a = *(s16 *)(p + 0x2E);
    v.b = *(s16 *)(p + 0x32) - 0xF0;
    v.c = *(s16 *)(p + 0x36);
    f_SpawnTransientEffectAtFixedPosition(0x70F, &v, -0x32);
    f_PlaySoundEffect(0x38, 0, 0);
    *(s16 *)(p + 0x40) = 0;
    return 1;
}

s32 f_FlickerBaronScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        S16_AT(a, 0x42) = 0x1E;
    case 1:
        if (g_FrameCounter_u16 & 1) {
            a[0xB] = 0;
        } else {
            a[0xB] = 1;
        }
        if (--S16_AT(a, 0x42) == -1) {
            a[0x78]++;
        }
        break;
    case 2:
        a[0xB] = 0;
        return 1;
    }
    if (!(U16_AT(a, 0x40) & 0xF)) {
        f_PlaySoundEffect(0x38, 0, 0);
    }
    U16_AT(a, 0x40)++;
    return 0;
}

s32 f_PlaceBaronAboveTombaScriptStep(u8 *p)
{
    u16 x;
    u16 z;

    *(s16 *)(p + 0x58) = -0x200;
    x = g_TombaX_s8Array;
    z = g_TombaZ_s8Array;
    *(s16 *)(p + 0x2E) = x + 0x90;
    *(s16 *)(p + 0x36) = z + 0x90;
    return 1;
}

extern u8 g_DeliveredAnemones;
s32 f_PlaceBaronBesideTombaScriptStep(u8 *p)
{
    u16 x = g_TombaX_s8Array;
    u16 z = g_TombaZ_s8Array;

    *(s16 *)(p + 0x58) = 0;
    *(s16 *)(p + 0x2E) = x + 0xC4;
    *(s16 *)(p + 0x36) = z + 0xC4;
    return 1;
}

void f_DrawTintedBaron(Actor *a0)
{
    s32 t = g_UiPrimitiveCursor;

    f_BuildActorModelPartPrimitives(a0, 1);
    f_TintBaronPrimitives(a0, t, g_UiPrimitiveCursor);
}

s32 f_UpdateSwingState0_1(u8 *a) {
    Tomba *tomba = g_Tomba;
    switch (a[6]) {
    case 0:
        if (g_AreaSection != 0) return 1;
        *(s16 *)(a + 0x40) = 8;
        a[6] = 1;
        *(s16 *)(a + 0x32) -= 0x190;
        tomba->x = *(u16 *)(a + 0x2E);
        tomba->y = *(u16 *)(a + 0x32) - tomba->heightOffset;
        tomba->z = *(u16 *)(a + 0x36);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x32) += 0xA;
        tomba->y += 0xA;
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 3:
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 4;
        tomba->subStep = 0;
        g_ScriptedInteractionMode = 0;
        a[0x29] = 0;
        g_AreaSection = 1;
        f_PlaySoundEffect(0x31, -0x10, -0x28);
        return 1;
    }
    if (a[6] < 3 && *(u16 *)g_FrameCounter % 10 == 0) {
        f_PlaySoundEffect(0x27, -0x10, -0x28);
    }
    return 0;
}

s32 f_UpdateSwingState1(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *e;
    s32 s = a[6];
    switch (s) {
    case 0:
        if (tomba->zone == 1 && tomba->x > S16_AT(a, 0x2E)) {
            tomba->x = S16_AT(a, 0x2E);
            tomba->z = S16_AT(a, 0x36);
            if (tomba->onGround != 0 && tomba->forceUpdate == 0) {
                e = (u8 *)g_SceneState;
                if (((s8 *)e)[5] == 0 && e[0x31] == 0) {
                    g_ScriptedInteractionMode = 2;
                    S16_AT(a, 0x40) = 0xF;
                    a[6]++;
                    f_SetTombaAnimationIfChanged(tomba, 2, 6);
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    tomba->rotY = 0x570;
                }
            }
        }
        break;
    case 1:
        S16_AT(a, 0x32) -= 0xA;
        tomba->y -= 0xA;
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        g_GameplayPhase = 3;
        {
            u8 *e2 = (u8 *)g_SceneState;
            e2[0x31] = 1;
            e2[7] = s;
            S16_AT(e2, 0x32) = 0x506;
        }
        a[6]++;
        break;
    case 3:
        S16_AT(a, 0x32) -= 0xA;
        tomba->y -= 0xA;
        break;
    }
    if (a[6] != 0 && (u16)(*(u16 *)g_FrameCounter % 10) == 0) {
        f_PlaySoundEffect(0x27, -0x10, -0x28);
    }
}

void f_UpdateSwingActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x37) != 0) {
                break;
            }
            actor->radius = 0x12C;
            actor->width = 0x258;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->flags = 1;
            actor->heightOffset = 0;
            actor->height = 0x40;
            actor->subState++;
            f_ResolveActorAreaPlanePosition(actor);
            f_ResolveActorTerrainSurfaceOrientation(actor);
            actor->rotY = g_GroundYaw_u16;
            break;
        case 1:
            if (f_UpdateSwingState0_1(actor)) {
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
            }
            goto common;
        }
        break;
    case 1:
        f_UpdateSwingState1(actor);
    common:
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[8]; } PartsOwner_a6b5;
#define PT_d090(p, i) (((PartsOwner_a6b5 *)(p))->parts[i])
extern u16 D_8014530C[];
extern u16 D_8014532C[];
extern u16 D_80145334[];
extern u8 D_80145300[];
extern u16 *D_801452EC[];
s32 f_IsSpikeVisible(Actor *a);
/* A turning spike of the tree (scriptArg1 = its place): several pieces one after another, the last one
 * carries Tomba. unk60 = its limit, from a table. */
void f_UpdateSpikeActor(Actor *actor)
{
    s32 i;
    s32 k;
    s32 r;
    u16 *d;
    u8 *q;

    switch (actor->state) {
    case 0: /* which kind: 0-19, 20-29, 30-39, 40-49 or more */
        actor->scriptArg1 = actor->subtype;
        k = actor->scriptArg1;
        if (k < 0x14) {
            actor->unk60 = D_8014530C[k];
            actor->subtype = 0;
        } else if (k < 0x1E) {
            u16 v = D_8014532C[k - 0x14];
            actor->subtype = 1;
            actor->unk60 = v;
        } else if (k < 0x28) {
            u16 v = D_80145334[k - 0x1E];
            actor->subtype = 2;
            actor->unk60 = v;
        } else if (k < 0x32) {
            actor->subtype = 3;
            actor->rotX = 0;
            actor->rotY = 0x400;
            actor->rotZ = 0;
        } else {
            actor->subtype = 4;
            actor->rotX = 0;
            actor->rotY = 0;
            actor->rotZ = 0x800;
        }
        actor->partFrame = D_80145300[actor->subtype * 2];
        /* no room for its pieces */
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->state++;
        actor->renderMode = 0;
        actor->renderKind = 0;
        d = D_801452EC[actor->subtype];
        /* the pieces */
        for (i = 0; i < actor->partFrame; i++) {
            q = f_AllocateActorModelPart();
            PT_d090((u8 *)actor, i) = q;
            S16_AT(q, 6) = *d++;
            S16_AT(PT_d090((u8 *)actor, i), 0) = *d++;
            S16_AT(PT_d090((u8 *)actor, i), 2) = *d++;
            S16_AT(PT_d090((u8 *)actor, i), 4) = *d++;
            S16_AT(PT_d090((u8 *)actor, i), 8) = 0;
            S16_AT(PT_d090((u8 *)actor, i), 0xA) = 0;
            S16_AT(PT_d090((u8 *)actor, i), 0xC) = 0;
            f_SetActorPartModel(PT_d090((u8 *)actor, i), 0xC, (s16)*d++);
        }
        if (actor->subtype < 3) {
            actor->flags = 1;
        } else {
            actor->flags = 2;
        }
        r = AS_U16(actor->rotZ);
        actor->rotZ = 0;
        /* these depend on the switch: they start turned if it is on */
        if ((u8)(actor->subtype - 2) < 2) {
            u8 *g = (u8 *)&g_GameState;
            actor->unkBF = g[0x1A0];
            if (g[0x1A0] != 0) {
                r += 0x800;
            }
        }
        {
            s32 m = r & 0xFFF;
            r = (s16)m;
            /* on its feet or upside down */
            if (m == 0) {
                actor->behaviour = 0;
                actor->heightOffset = 0x82;
            } else {
                actor->behaviour = 1;
                actor->heightOffset = 0x64;
            }
        }
        actor->radius = 0xBE;
        actor->width = 0x17C;
        actor->height = 0xE6;
        S16_AT(PT_d090((u8 *)actor, actor->partCount - 1), 0xC) = r;
        f_UpdateActorSequentialAxisModelTransforms(actor);
        actor->unk6A = 0;
        actor->scriptArg2 = U16_AT(PT_d090((u8 *)actor, actor->partCount - 1), 0x2C);
        S16_AT(actor, 0x78) = U16_AT(PT_d090((u8 *)actor, actor->partCount - 1), 0x30);
        S16_AT(actor, 0x7A) = U16_AT(PT_d090((u8 *)actor, actor->partCount - 1), 0x34);
        actor->unk7C = 0;
        break;
    case 1:
        /* its movement, not with time stopped */
        if (g_TimeStopped == 0) {
            switch (actor->subtype) {
            case 0:
            case 1:
                f_UpdateSpikeByPhase(actor);
                break;
            case 2:
                f_SwitchSpikePhase(actor);
                break;
            case 3:
                f_UpdateSpikeTurnOver(actor);
                break;
            case 4:
                break;
            }
        }
        if (f_IsSpikeVisible(actor) != 0) {
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            f_UpdateActorSequentialAxisModelTransforms(actor);
            /* Tomba goes up and down with it. */
            if (actor->unk7C != 0) {
                { u8 *t = g_Tomba; U16_AT(t, 0x32) += U16_AT(PT_d090((u8 *)actor, actor->partCount - 1), 0x30) - U16_AT(actor, 0x78); }
            }
            S16_AT(actor, 0x78) = U16_AT(PT_d090((u8 *)actor, actor->partCount - 1), 0x30);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateSpikeTilt(u8 *a)
{
    s16 y = S16_AT(PTR_AT(a, 0xC0), 8);

    switch (a[7]) {
    case 1:
        if (a[3] == 0) {
            S16_AT(a, 0x4E) = 0x20;
            S16_AT(a, 0x42) = 2;
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x40) = 0xB;
            f_PlaySoundEffect(0x87, 0, 0);
        } else {
            S16_AT(a, 0x4E) = 0x10;
            S16_AT(a, 0x40) = 0xB;
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x42) = 3;
        }
        a[7]++;
        break;
    case 2:
        S16_AT(a, 0x48) += S16_AT(a, 0x4E);
        y += S16_AT(a, 0x48) >> 4;
        if (y >= S16_AT(a, 0x40)) {
            y = S16_AT(a, 0x40);
            if (--S16_AT(a, 0x42) != 0) {
                S16_AT(a, 0x48) = -S16_AT(a, 0x48);
            } else {
                a[7] = 0;
            }
        }
        break;
    case 3:
        if (a[3] == 0) {
            S16_AT(a, 0x48) = 0x10;
            S16_AT(a, 0x4E) = -0x20;
            S16_AT(a, 0x42) = 2;
        } else {
            S16_AT(a, 0x48) = 0x10;
            S16_AT(a, 0x4E) = -0x10;
            S16_AT(a, 0x42) = 3;
        }
        S16_AT(a, 0x40) = 0;
        a[7]++;
        break;
    case 4:
        S16_AT(a, 0x48) += S16_AT(a, 0x4E);
        y += S16_AT(a, 0x48) >> 4;
        if (y <= S16_AT(a, 0x40)) {
            y = S16_AT(a, 0x40);
            if (--S16_AT(a, 0x42) != 0) {
                S16_AT(a, 0x48) = -S16_AT(a, 0x48);
            } else {
                a[7] = 0;
            }
        }
        break;
    }
    if (a[0x29] != 0 && S16_AT(PTR_AT(a, 0xC0), 8) < y && !(g_Tomba[0x145] & 1) && g_Tomba[0x164] == 0) {
        S16_AT(a, 0x7C) = 1;
    } else {
        S16_AT(a, 0x7C) = 0;
    }
    S16_AT(PTR_AT(a, 0xC0), 8) = y;
    S16_AT(PTR_AT(a, 0xC4), 8) = y;
    if (a[3] == 2) {
        S16_AT(PTR_AT(a, 0xC8), 8) = y;
    }
}

#define O(a) (*(u8 **)((a) + 0xC0))
void f_UpdateSpikeWobble(u8 *a)
{
    if (a[0x2B] != 0) {
        S16_AT(a, 0x6A) = 1;
        S16_AT(O(a), 0xA) = 0;
        if (a[3] == 1) {
            S16_AT(a, 0x58) = 0;
        } else {
            S16_AT(O(a), 0xC) = 0;
        }
    }
    switch (S16_AT(a, 0x6A)) {
    case 1:
        if (a[3] == 0) {
            S16_AT(a, 0x4A) = 4;
            S16_AT(a, 0x6C) = 4;
            S16_AT(a, 0x6E) = 0xF;
        } else {
            S16_AT(a, 0x4A) = 8;
            S16_AT(a, 0x6C) = 8;
            S16_AT(a, 0x6E) = 0x1E;
        }
        if (rand() & 1) {
            S16_AT(a, 0x4A) = -S16_AT(a, 0x4A);
        }
        S16_AT(a, 0x6A)++;
        break;
    case 2:
        S16_AT(O(a), 0xA) += S16_AT(a, 0x4A);
        if ((u16)(S16_AT(O(a), 0xA) + S16_AT(a, 0x6C)) > S16_AT(a, 0x6C) * 2) {
            if (S16_AT(a, 0x4A) > 0) {
                S16_AT(O(a), 0xA) = S16_AT(a, 0x6C);
            } else {
                S16_AT(O(a), 0xA) = -S16_AT(a, 0x6C);
            }
            if (--S16_AT(a, 0x6C) < 3) {
                S16_AT(a, 0x6C) = 2;
            }
            S16_AT(a, 0x4A) = -S16_AT(a, 0x4A);
        }
        if (--S16_AT(a, 0x6E) <= 0) {
            S16_AT(O(a), 0xA) = 0;
            S16_AT(a, 0x6A) = 0;
        }
        if (a[3] == 1) {
            S16_AT(a, 0x58) = *(u16 *)(O(a) + 0xA) * 4;
        } else {
            S16_AT(O(a), 0xC) = *(u16 *)(O(a) + 0xA) * 4;
        }
        break;
    }
}

void f_UpdateSpikePressState();
/* f_UpdateSpikeByPhase, inlined */
static inline void f_UpdateSpikeByPhase_inl(Actor *actor) {
    u8 temp_v0;

    if (actor->behaviour == 0) {
        if (actor->subState == 0) {
            f_UpdateSpikePressState(actor);
            goto block_6;
        }
    } else if (actor->subState == 0) {
        temp_v0 = actor->onGround;
        if (temp_v0 != 0) {
            actor->hitAngle = temp_v0;
        }
block_6:
        f_UpdateSpikeWobble(actor);
    }
    actor->onGround = 0U;
    actor->hitAngle = 0U;
}
void f_SwitchSpikePhase(Actor *a0)
{
    Actor *a = a0;
    if (D_800BFA10 != a->unkBF) {
        u8 f;
        *(u16 *)(((PartsOwner *)a)->parts[a->partCount - 1] + 0xC) += 0x800;
        *(u16 *)(((PartsOwner *)a)->parts[a->partCount - 1] + 0xC) &= 0xFFF;
        f = a->behaviour ^ 1;
        a->unkBF ^= 1;
        a->behaviour = f;
        if (f == 0) {
            a->heightOffset = 0x82;
        } else {
            a->heightOffset = 0x64;
        }
        a->subState = 0;
        a->step = 0;
        a->subStep = 0;
    }
    f_UpdateSpikeByPhase_inl(a);
}

typedef struct { s16 x, y, z; } D3;
typedef struct { u8 pad[0xC0]; u8 *parts[4]; } PartsActor;
extern u8 g_TombaZone_s8Array;
s32 f_IsSpikeVisible(Actor *actor)
{
    D3 d;

    if (actor->subtype >= 3) {
        return 1;
    }
    if (actor->unk60 == 0x400) {
        if ((u32)(g_TombaZone_s8Array - 1) < 13) {
            return 0;
        }
        if (g_AreaSection == 0x13) {
            return 0;
        }
    }
    d.x = *(u16 *)(((PartsActor *)actor)->parts[actor->partCount - 1] + 0x2C) - actor->x;
    d.y = *(u16 *)(((PartsActor *)actor)->parts[actor->partCount - 1] + 0x30) - actor->y;
    d.z = *(u16 *)(((PartsActor *)actor)->parts[actor->partCount - 1] + 0x34) - actor->z;
    if (f_TestActorVisibilityWithXYZOffset(actor, 0, 0, 0)) {
        return 1;
    }
    return f_TestActorVisibilityWithXYZOffset(actor, d.x, d.y, d.z) != 0;
}

void f_UpdateSpikeByPhase(Actor *actor) {
    u8 temp_v0;

    if (actor->behaviour == 0) {
        if (actor->subState == 0) {
            f_UpdateSpikePressState();
            goto block_6;
        }
    } else if (actor->subState == 0) {
        temp_v0 = actor->onGround;
        if (temp_v0 != 0) {
            actor->hitAngle = temp_v0;
        }
block_6:
        f_UpdateSpikeWobble(actor);
    }
    actor->onGround = 0U;
    actor->hitAngle = 0U;
}

extern u8 D_80142028[];
extern u8 D_8014D798[];
void f_UpdateSpikePressState(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->onGround) {
            actor->step = 1;
            actor->subStep = 1;
        }
        break;
    case 1:
        if (actor->onGround == 0) {
            actor->step = 0;
            actor->subStep = 3;
        }
        break;
    }
    f_UpdateSpikeTilt(actor);
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[2];
} PT;
void f_UpdateSpikeTurnOver(u8 *a) {
    switch (a[5]) {
    case 0:
        if (a[0xBF] != D_800BFA10) {
            S16_AT(a, 0x40) = 8;
            a[5]++;
        }
        break;
    case 1:
        U16_AT(((PT *)a)->parts[a[9] - 1], 0xC) += 0x100;
        U16_AT(((PT *)a)->parts[a[9] - 1], 0xC) &= 0xFFF;
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
            a[0xBF] ^= 1;
            f_PlaySoundEffect(0x1A, -8, 0);
        }
        break;
    }
}

extern u8 D_800BFAB5;
extern u16 D_80145340[][6];
s32 f_InitializeHiveActor(Actor *actor) {
    u16 *t;
    u16 *p;

    if (f_InitializeSinglePartActorModel(actor, 0xC, 0xC) != 0) {
        return 0;
    }
    actor->flags = 1;
    S16_AT(actor, 0x80) = 0x60;
    S16_AT(actor, 0x82) = 0xC0;
    S16_AT(actor, 0x84) = 0xB4;
    S16_AT(actor, 0x86) = 0x168;
    actor->onGround = 0;
    if (D_800BFAB5 == 0) {
        AS_S32(actor->linked) = f_SpawnHiveThread(actor);
        t = D_80145340[actor->subtype];
        p = (u16 *)((u8 *)&actor->unk60);
        actor->x = p[0] = t[0];
        actor->y = p[1] = t[1];
        actor->z = p[2] = t[2];
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        p[4] = t[3];
        p[5] = t[4];
        p[6] = t[5];
        p[3] = 0;
        p[7] = g_GroundYaw_u16;
        actor->behaviour = 0;
        actor->rotY = g_GroundYaw_u16;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->state = 1;
    } else {
        actor->state = 3;
    }
}

extern s16 g_GroundYaw;
void f_UpdateHiveState1(Actor *actor) {
    s16 *p;
    s32 vis;
    s16 r;
    s16 old;
    s16 new;
    if (D_800BFAB5 != 0) {
        actor->behaviour = 1;
        actor->state = 2;
        return;
    }
    vis = 0;
    if (PTR_AT(actor, 0x10) != 0) {
        vis = (PTR_AT(actor, 0x10))[1];
    }
    p = (s16 *)((u8 *)&actor->unk60);
    old = p[3];
    new = old + p[5];
    p[3] = new;
    if (actor->active != 0) {
        if (old < 0x800 && new >= 0x800) {
            f_PlaySoundEffect(0x86, 0, 0);
        } else if (p[3] >= 0x1000) {
            p[3] = 0;
            f_PlaySoundEffect(0x86, 0, 0);
        }
    }
    r = (rsin(p[3]) * p[4]) >> 12;
    *(s16 *)(actor->parts[0] + 0xC) = r;
    actor->y = p[1] + ((rcos(r) * p[6]) >> 12);
    r = (-rsin(r) * p[6]) >> 12;
    actor->x = p[0] + ((rcos(p[7]) * r) >> 12);
    actor->z = p[2] + ((-rsin(p[7]) * r) >> 12);
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->rotY = (u16)g_GroundYaw;
    if (actor->active != 0 || vis != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_UpdateHiveActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        f_InitializeHiveActor(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateHiveState1(actor);
        actor->onGround = 0;
        break;
    case 2:
        actor->state++;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateLeafActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x1F) == 0) {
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

extern u8 D_800BFA14;
extern s16 *D_80145C64[];
extern s16 *D_80146594[];
extern s16 *D_80146EC4[];
extern s16 *D_801477F4[];
extern u8 D_80147824[];
u8 *f_SpawnTreasureHouseGuardQuestActor();
#define GATE_FRAME(a, tbl) \
    { \
    s16 **tb = (tbl); \
    s16 *v = tb[S16_AT(a, 0xE)]; \
    u8 *m = *(u8 **)(*(u8 **)((a) + 0xC0) + 0x40); \
    s32 i; s32 n; u8 *idx; u8 *d; \
    n = U16_AT(m, 0); \
    d = m + 0xC; \
    for (i = 0; i < n; d += 0x24, i++) { \
        idx = D_80147824 + i * 3; \
        k = idx[0]; \
        s = (s16 *)((u8 *)v + k * 6); \
        S16_AT(d, 0x14) = *s++; \
        S16_AT(d, 0x16) = s[0]; \
        S16_AT(d, 0x18) = s[1]; \
        k = idx[1]; \
        s = (s16 *)((u8 *)v + k * 6); \
        S16_AT(d, 0x1C) = *s++; \
        S16_AT(d, 0x1E) = s[0]; \
        S16_AT(d, 0x1A) = s[1]; \
        k = idx[2]; \
        s = (s16 *)((u8 *)v + k * 6); \
        S16_AT(d, 0x20) = *s++; \
        S16_AT(d, 0x22) = s[0]; \
        S16_AT(d, 0x24) = s[1]; \
    } }
/* Runs the Forest Entrance gate's pre-guard progression. Values one through three of the shared ghost-stage
 * command select separate vertex-frame tables, allowing the model to advance as each Forest Entrance ghost is
 * captured. Once all three persistent bits are set, it waits for presentation gates, plays the final model
 * sequence, and spawns the next Treasure House quest actor. */
void f_RunForestEntranceGhostGateProgressSequence(u8 *a)
{
    s32 cnt;
    s32 k;
    s16 *s;

    switch (a[6]) {
    case 0:
        if (D_800BF854 != 0) {
            S16_AT(a, 0xE) = 0;
            a[6]++;
        }
        return;
    case 1:
        cnt = S16_AT(a, 0xE);
        if (cnt == 7) {
            S16_AT(a, 0x40) = 0x10;
            a[6]++;
        } else if (cnt >= 0xC) {
            a[6] += 2;
            return;
        }
        if (D_800BF854 == 1) {
            GATE_FRAME(a, D_80145C64);
        } else if (D_800BF854 == 2) {
            GATE_FRAME(a, D_80146594);
        } else if (D_800BF854 == 3) {
            GATE_FRAME(a, D_80146EC4);
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]--;
        }
        return;
    case 3:
        if ((D_800BFA14 & 7) == 7) {
            S16_AT(a, 0xE) = 0;
            a[6]++;
        } else {
            D_800BF854 = 0;
            a[6] = 0;
        }
        return;
    case 4:
        if (f_IsEventPresentationComplete() != 0) {
            a[6]++;
        }
        return;
    case 5:
        if (S16_AT(a, 0xE) == 4) {
            a[6]++;
            f_SpawnTreasureHouseGuardQuestActor(a, 0);
            return;
        }
        GATE_FRAME(a, D_801477F4);
        break;
    case 6:
        if (*(u8 *)0x1F800137 == 0) {
            a[6]++;
        }
        return;
    case 7:
        if (S16_AT(a, 0xE) >= 0xC) {
            a[6] = 0;
            a[5]++;
            return;
        }
        GATE_FRAME(a, D_801477F4);
        break;
    default:
        return;
    }
    S16_AT(a, 0xE)++;
}

typedef struct { s16 x0, y0, z0, z1, x1, y1, x2, y2, z2; s16 pad[9]; } Tri59F8;
typedef struct { u16 n; u8 pad[0x1E]; Tri59F8 t[1]; } Mesh59F8;
extern u16 *D_80146EC4_u16PtrArray[];
s32 f_MorphGhostGateScriptStep(u8 *a)
{
    u16 *src;
    s32 v;
    Mesh59F8 *m;
    s32 i;
    s32 n;

    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        *(s16 *)(a + 0xE) = 0;
    case 1:
        if (*(s16 *)(a + 0xE) >= 0xC) {
            a[0x78]++;
            a[0xD] |= 3;
            f_PlaySoundEffect(0x90, 0, 0);
            return 0;
        }
        src = D_80146EC4_u16PtrArray[*(s16 *)(a + 0xE)];
        m = *(Mesh59F8 **)(*(u8 **)(a + 0xC0) + 0x40);
        n = m->n;
        for (i = 0; i < n; m = (Mesh59F8 *)((u8 *)m + 0x24), i++) {
            u8 *idx = &D_80147824[i * 3];

            v = idx[0];
            v = (s32)src + v * 6;
            m->t[0].x0 = *(u16 *)v;
            v += 2;
            m->t[0].y0 = ((u16 *)v)[0];
            m->t[0].z0 = ((u16 *)v)[1];
            v = idx[1];
            v = (s32)src + v * 6;
            m->t[0].x1 = *(u16 *)v;
            v += 2;
            m->t[0].y1 = ((u16 *)v)[0];
            m->t[0].z1 = ((u16 *)v)[1];
            v = idx[2];
            v = (s32)src + v * 6;
            m->t[0].x2 = *(u16 *)v;
            v += 2;
            m->t[0].y2 = ((u16 *)v)[0];
            m->t[0].z2 = ((u16 *)v)[1];
        }
        (*(s16 *)(a + 0xE))++;
        break;
    case 2:
        a[0x18] -= 8;
        a[0x19] -= 8;
        a[0x1A] -= 8;
        if (a[0x18] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct {
    u8 pad[0x64];
    u8 f64;
    u8 pad65[7];
    s16 f6C;
    s16 f6E;
    s16 f70;
} GateCam;
extern u8 D_801478C0[];
/* Runs the scripted part of the Forest Entrance gate's post-guard completion. It places Tomba at the fixed
 * scene anchor, configures camera and animation state, initializes script A06::801478C0 after the camera
 * transition, and returns true when that actor script finishes. */
s32 f_RunForestEntranceGhostGateCompletionScript(Actor *actor) {
    Tomba *tomba = g_Tomba;
    GateCam *c;

    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        tomba->x = 0x45E6;
        tomba->y = -0x74C;
        tomba->z = 0x2466;
        D_800BF841 = 0;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
        c = (GateCam *)g_CameraState_u8Array;
        c->f64 = 1;
        c->f6E = 0;
        c->f70 = -0x100;
        c->f6C = D_801003F8 * 5;
        break;
    case 1:
        if (D_800E806E == 3) {
            actor->subStep = 2;
            f_InitializeActorScript(actor, 0, D_801478C0);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    }
    return 0;
}

/* Waits until the Treasure House guard chain has advanced PurpleGhostDamageDealt beyond three, then starts
 * the gate's camera presentation, runs its completion script, and retires the gate actor as its presentation
 * intensity reaches zero. */
void f_RunForestEntranceGhostGateCompletionSequence(Actor *actor) {
    u8 *c;
    switch (actor->step) {
    case 0:
        if (D_800BFA1C >= 4) {
            c = g_CameraState_u8Array;
            actor->tintB = 0x80;
            actor->tintG = 0x80;
            actor->tintR = 0x80;
            actor->step = 1;
            S16_AT(c, 0x6E) = 0x80;
            c[0x64] = 1;
            S16_AT(c, 0x70) = -0x200;
            S16_AT(c, 0x6C) = D_801003F8 * 4;
            U16_AT(c, 0x3A) = U16_AT(actor, 0x2E);
            U16_AT(c, 0x3E) = AS_U16(actor->y) - S16_AT(actor, 0x84) / 3;
            U16_AT(c, 0x42) = AS_U16(actor->z);
        }
        break;
    case 1:
        if (D_800E806E == 3) {
            actor->step = 2;
            actor->subStep = 0;
        }
        break;
    case 2:
        if (f_RunForestEntranceGhostGateCompletionScript(actor) != 0) {
            actor->state = 3;
        }
        if (actor->tintR == 0) {
            actor->active = 0;
        }
        break;
    }
}

u8 *f_SpawnTreasureHouseGuardQuestActor(Actor *a, s32 b);
/* Large Forest Entrance quest actor gated by Kill the Guards; changes behavior after all three entrance-ghost
 * bits are set and coordinates its linked visual effect. */
void f_UpdateForestEntranceGhostGateActor(Actor *actor)
{
    S13AE38 v;
    u8 *r;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x60) != 0) {
            break;
        }
        actor->radius = 0x12C;
        actor->width = 0x258;
        actor->heightOffset = 0x3E8;
        actor->height = 0x3E8;
        actor->rotY = -0x600;
        actor->flags = 1;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        v.a = actor->x;
        v.b = actor->y - 0x118;
        v.c = actor->z;
        r = f_SpawnTransientEffectAtFixedPosition(0x702, &v, -0x30);
        if (r != NULL) {
            *(u8 **)(r + 0x10) = actor;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        if ((D_800BFA14 & 7) == 7) {
            f_SpawnTreasureHouseGuardQuestActor(actor, 1);
            actor->subState = 1;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            f_RunForestEntranceGhostGateProgressSequence(actor);
            break;
        case 1:
            f_RunForestEntranceGhostGateCompletionSequence(actor);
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

s32 f_SpawnDonglinInteriorQuestObjectActorType10(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0, 3, 0x10);

    if (r) {
        r->callback = f_UpdateDonglinInteriorQuestObjectActor;
        r->subtype = 0x10;
        r->x = a0->x;
        r->y = a0->y - 0x12C;
        r->z = a0->z;
    }
    return 1;
}

extern u8 D_800BFB5B;
s32 f_IsGhostGateQuestDoneScriptStep(void) {
    return D_800BFB5B != 0;
}

extern s16 D_80147938[];
extern u8 g_EventDeviceGuardsTheTreasure;
void f_UpdateDeepForestSeesawState1_0(Actor *p);
/* Table-driven Deep Forest seesaw/device lifecycle. Projects DeepForestSeesaws bits into actor state and
 * starts or updates Device Guards the Treasure (event 0x20).\n\nEvent ownership atlas: starts 0x20 Device
 * Guards the Treasure!. */
void f_UpdateDeepForestSeesawActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (actor->subtype & 0x80) {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x53) != 0) {
                break;
            }
            actor->radius = 0xA0;
            actor->width = 0x140;
            actor->heightOffset = 0xA0;
            actor->height = 0x140;
            f_UpdateActorUnscaledModelTransforms(actor);
        } else {
            if (f_InitializeSinglePartActorModel(actor, 0xC, D_80147938[actor->subtype]) != 0) {
                break;
            }
            if (!(actor->subtype & 2)) {
                actor->radius = 0x60;
            } else {
                actor->radius = 0x80;
            }
            actor->heightOffset = 0x300;
            actor->height = 0x300;
            actor->width = actor->radius * 2;
            if (actor->subtype == 0) {
                if (g_EventDeviceGuardsTheTreasure == 1) {
                    actor->subState = 2;
                } else if (g_EventDeviceGuardsTheTreasure == 0xFF) {
                    actor->subState = 4;
                }
            }
        }
        actor->flags = 1;
        actor->state++;
    case 1:
        if (actor->subtype & 0x80) {
            if ((D_800BF9CE >> (actor->subtype & 3)) & 1) {
                actor->flags = 1;
                if (g_TombaZone_s8Array == 0xE) {
                    f_TestAndQueueActorForRender(actor);
                }
            } else {
                actor->flags = 2;
            }
        } else {
            if (!((D_800BF9CE >> actor->subtype) & 1)) {
                actor->y = -0x1C00;
            } else {
                actor->y = -0x1A40;
            }
            if (g_AreaSection == 0x13) {
                actor->active = 1;
                f_QueueClass4ActorForRender(actor);
                f_UpdateActorUnscaledModelTransforms(actor);
            }
        }
        if (actor->subtype != 0 || g_Tomba_health == 0) {
            break;
        }
        switch (actor->subState) {
        case 0:
            if (D_800BF9CE == 4) {
                if (actor->active != 0) {
                    f_StartEvent(0x20);
                    actor->subState = 2;
                }
            } else {
                f_UpdateDeepForestSeesawState1_0(actor);
            }
            break;
        case 1:
            f_UpdateDeepForestSeesawState1_1(actor, 0);
            break;
        case 2:
            if (D_800BF9CE == 0xF) {
                f_UpdateDeepForestSeesawState1_0(actor);
            }
            break;
        case 3:
            f_UpdateDeepForestSeesawState1_1(actor, 1);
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

extern u8 D_1F8000DC[];
extern s16 D_80147920[];
extern u8 D_8014792C[];
void f_UpdateDeepForestSeesawState1_1(u8 *a, s32 b) {
    u8 *c = g_CameraState_u8Array;
    s16 *q;
    s16 *p;
    s16 dx, dy, dz;

    switch (a[6]) {
    case 0:
        f_SetCameraMode(7);
        f_SetCameraFocusPosition(D_1F8000DC);
        a[6]++;
        break;
    case 1:
        q = D_80147920;
        p = g_Camera_s16Array;
        dx = q[3] - p[1];
        dy = q[4] - p[3];
        dz = q[5] - p[5];
        if (SquareRoot0(dx * dx + dy * dy + dz * dz) >= 0x9C4) {
            f_StartCameraTransformInterpolation(c, q, 0x1E);
            S16_AT(c, 0x78) = 0;
            S16_AT(c, 0x7A) = 0;
            S16_AT(c, 0x7C) = 0;
        } else {
            f_StartCameraTransformInterpolation(c, D_8014792C, 0x2D);
        }
        a[6]++;
        break;
    case 2:
        if (f_UpdateCameraTransformInterpolation(c) != 0) {
            a[6]++;
            f_StartCameraTransformInterpolation(c, D_80147920, 0x1E);
        }
        break;
    case 3:
        if (f_UpdateCameraTransformInterpolation(c) != 0) {
            S16_AT(a, 0x40) = 0xF;
            a[6]++;
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            c[0x76] = 1;
            S16_AT(a, 0x40) = 0x5A;
            S16_AT(a, 0x42) = 6;
            a[6]++;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x42) == 0) {
            S16_AT(a, 0x42) = 6;
            f_PlaySoundEffect(0x8A, -0x14, 0);
        }
        if (--S16_AT(a, 0x40) < 0) {
            c[0x76] = 5;
            S16_AT(a, 0x40) = 10;
            a[6]++;
        }
        break;
    case 6:
        if (--S16_AT(a, 0x40) < 0) {
            c[0x76] = 0;
            f_RestorePreviousCameraMode();
            f_UpdateCameraFollowTomba();
            if (b == 0) {
                f_StartEvent(0x20);
            } else {
                f_UpdateEvent(0x20);
            }
            a[6]++;
        }
        break;
    case 7:
        if (f_IsEventPresentationComplete() != 0) {
            f_EndScriptedInteractionAudio();
            a[5]++;
        }
        break;
    }
}

void f_UpdateDeepForestSeesawState1_0(Actor *actor)
{
    Tomba *tomba;

    if (f_TryPrepareTombaForInteraction(actor)) {
        tomba = g_Tomba;
        if (tomba->supportKind == 0) {
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            f_SetTombaAnimationIfChanged(tomba, 2, 6);
        }
        f_BeginScriptedInteractionAudio(1, 1);
        actor->step = 0;
        actor->subState++;
    }
}

typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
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

extern u16 D_1F8000D6;
/* Runs the Evil Pig door opening transition: locks scene control, faces the door toward Tomba, rotates its two
 * leaves apart, waits, sets the persistent opened bit, and restores scene control. */
void f_OpenEvilPigDoor(u8 *a) {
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

extern u16 g_Camera_u16Array[];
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
            g_ScriptedInteractionMode = 2;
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
            g_ScriptedInteractionMode = 0;
            f_RestorePreviousCameraMode();
        }
        a[1] = 0;
        break;
    }
}

extern ClutCycle D_80147A30[];
extern s8 D_8014CE64[];
/* Initializes or advances the compact animated-texture stream used by the Evil Pig door scene and uploads its
 * selected frame. */
void f_UpdateEvilPigDoorAnimatedTexture(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_8014CE64[i] = 0;
        }
        return;
    }
    e = D_80147A30;
    for (i = 0; i < 1; i++, e++) {
        if (--D_8014CE64[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_8014CE64[i] = e->ptr[1];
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
extern u8 D_80147A3C[];
extern u8 D_80147A5C[];
extern s16 g_TombaX;
extern s16 g_TombaY_s16;
extern s16 g_TombaZ;
extern u8 D_1F80027A;
void f_UpdateEvilPigDoorActorInForest(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            f_UpdateEvilPigDoorAnimatedTexture(0);
            actor->unkBF = 0xA0;
            actor->unk7E = 0x17;
            actor->unk7C = 0x400;
            S16_AT(actor, 0x7A) = 7;
            S16_AT(actor, 0x78) = 0x13;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->subState++;
        case 1:
            f_InitializeEvilPigDoorState(actor, D_80147A3C);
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
            f_DestroyEvilPigDoor(actor, D_80147A5C);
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

extern u8 g_UsingItem;
extern u8 g_EventTheEvilGhostPigPlate;
extern u8 g_Tomba_clothes;
/* Lifecycle for the Evil Ghost Pig plate. Contact starts event 0x34; using clothes 0x14 updates the event,
 * records the indexed destroyed-statue bit, focuses the camera, and destroys the plate.\n\nEvent ownership
 * atlas: starts 0x34 The Evil Ghost Pig Plate!; completes 0x34 The Evil Ghost Pig Plate!. */
void f_UpdateEvilGhostPigPlateActor(Actor *actor)
{
    s16 sp[8];

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x64) == 0) {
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
        if (actor->onGround != 0 && g_EventTheEvilGhostPigPlate == 0) {
            f_StartEvent(0x34);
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
            if (g_Tomba_clothes != 0x14) {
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
                f_UpdateEvent(0x34);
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

extern u8 *g_SpawnedPickup_u8Ptr;
extern u8 D_800ED058[];
extern u8 g_PresentationBusyFlags;
s32 f_HoldUpPotatoBugItemScriptStep(Actor *actor)
{
    u8 *q;
    u8 *e;

    switch (actor->interaction) {
    case 0:
        q = g_SpawnedPickup_u8Ptr = f_SpawnAreaLinkedItemPickupActor(actor, 0x91);
        if (q != 0) {
            *(s16 *)(q + 0x60) = -0x20;
            *(s16 *)(q + 0x62) = 0x30;
            q[0x5E] = 1;
            q[0x5F] |= 1;
            f_SetActorAnimation(actor, 0xC, 4);
            actor->interaction++;
        }
        break;
    case 1:
        if (actor->animationDone != 1) {
            return 0;
        }
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
        actor->interaction++;
        break;
    case 2:
        e = g_SceneState_u8Array;
        if (e[6] != 0) {
            f_DrawHudHealthPips(D_800ED058, 0, 0);
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            q = *(u8 **)(e + 0x3C);
            q[4] = 2;
            q[5] = 0;
            q[6] = 0;
            f_SetActorAnimation(actor, 0x10, 4);
            actor->interaction++;
        }
        break;
    case 3:
        f_DrawHudHealthPips(D_800ED058, 0, 0);
        if (!(g_PresentationBusyFlags & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BF9D3;
extern s16 g_Tomba_appearanceFlags;
extern u8 D_80147B10[];
extern u8 D_80147B20[];
extern u8 D_80147B38[];
extern u8 D_80147BA0[];
extern u8 D_80147BD0[];
/* Routes the Potato Bug quest NPC through scripts selected by Wormy Charles state and PotatoBugProgress,
 * including its first conversation, the post-progress branch, and actor retirement after the terminal script. */
void f_RunPotatoBugQuestNpcInteraction(Actor *actor)
{
    u8 *g;

    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0xAE] == 0) {
            if (g_Tomba_appearanceFlags & 0x8200) {
                actor->subState = 7;
            } else {
                actor->subState = 1;
            }
        } else if (g[0x163] == 2) {
            actor->subState = 2;
        } else {
            actor->subState = 4;
        }
        actor->step = 0;
        break;
    case 7:
        if (g_ScriptedInteractionMode == 0 && !(g_Tomba_appearanceFlags & 0x8200) && f_TryPrepareTombaForInteraction() != 0) {
            actor->flags = 2;
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_80147B20);
            actor->scriptStatus = 2;
            actor->step = 1;
            actor->subState = 1;
        }
        break;
    case 1:
        switch (actor->step) {
        case 0:
            if (g_InteriorTransitionGate == 0 && !(g_Tomba_appearanceFlags & 0x8200)) {
                actor->flags = 2;
                if (D_800BF9D3 < 2) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                f_LoadActorScript(actor, D_80147B10);
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                actor->flags = 1;
                if (D_800BF9D3 >= 2) {
                    actor->flags = 2;
                    f_LoadActorScript(actor, D_80147BD0);
                    actor->step = 0;
                    actor->subState = 3;
                } else {
                    f_LoadActorScript(actor, D_80147B38);
                    actor->step++;
                }
                actor->scriptStatus = 2;
            }
            break;
        case 2:
            if (actor->scriptStatus == 0xFF) {
                actor->subState = 4;
            }
            break;
        }
        break;
    case 2:
        switch (actor->step) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                f_LoadActorScript(actor, D_80147BA0);
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                actor->flags = 2;
                f_LoadActorScript(actor, D_80147BD0);
                actor->step = 0;
                actor->subState = 3;
                actor->scriptStatus = 2;
            }
            break;
        }
        break;
    case 3:
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141F80[];
extern u8 D_800A3D18[];
/* Scripted Donglin NPC lifecycle selected by PotatoBugProgress and placed during the Itchy Charles/Wormy Charles
 * sequence. */
void f_UpdatePotatoBugQuestNpcActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80141F80) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014D014, D_800A3D18);
        actor->radius = 0x78;
        actor->width = 0xF0;
        actor->heightOffset = 0x80;
        actor->height = 0xE0;
        actor->renderKind = 0;
        actor->flags = 1;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->restAnimation = 0x10;
        f_SetActorAnimation(actor, 0x10, 1);
        actor->zone = 0xE;
        POS_X(actor) = 0x23800000;
        POS_Y(actor) = 0xF3120000;
        POS_Z(actor) = 0x34B80000;
        f_ResolveActorAreaPlanePosition(actor);
        actor->rotY = 0xC00;
        st = (u8 *)&g_GameState;
        actor->rotZ = 0;
        actor->rotX = 0;
        if (st[0x163] == 1) {
            st[0x163] = 2;
        }
        actor->state++;
        break;
    case 1:
        f_RunPotatoBugQuestNpcInteraction(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        switch (actor->subState) {
        case 2:
        case 3:
            actor->subState = 4;
            actor->heightOffset = 0x80;
            actor->state = 1;
            actor->flags = 1;
            actor->height = 0xE0;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 p0, x, p4, y, p8, z; } HV;
extern u8 *g_CurrentScriptActor_s8Array;
s32 f_PotatoBugQuestNpcInteractionScriptStep_80127E18(Actor *actor)
{
    HV v;
    u8 *g = g_CurrentScriptActor_s8Array;

    switch (actor->interaction) {
    default:
        return 0;
    case 0:
        if (actor->scriptCommand == 0 && D_800BF9D3 != 0) {
            return 1;
        }
        v.x = *(s16 *)(g + 0x2E);
        v.y = *(s16 *)(g + 0x32);
        if (actor->scriptCommand == 0) {
            v.z = 0x35B6;
        } else {
            v.z = g_TombaZ;
        }
        f_SetScriptActorInteractionOffset(actor, 1, &v);
        f_SetCurrentScriptActorMode(3);
        actor->interaction++;
        break;
    case 1:
        if (g[3] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_TombaSwallowsItemScriptStep(u8 *a) {
    Tomba *tomba = g_Tomba;
    switch (a[0x78]) {
    case 0:
        f_PlaySoundEffect(0x20, 0, 0);
        f_StartTombaScriptedAnimation(tomba, 0x50, 4);
        S16_AT(a, 0x72) = 0;
        a[0x78]++;
        break;
    case 1:
        if (++S16_AT(a, 0x72) >= 6) {
            f_PlaySoundEffect(0xE, -0xB, 0);
            a[0x78]++;
        }
    case 2:
        if (g_TombaCutsceneControl != 0) {
            return 1;
        }
        break;
    default:
        goto rs_ret;
    }
rs_ret:
    return 0;
}

/* Counts +0x72 down. Returns 1 at zero or when a scene takes control of Tomba. */
s32 f_TickActorDelay(void *arg0) {
    u16 temp_v0;

    if ((g_TombaCutsceneControl != 0) || (temp_v0 = U16_AT(arg0, 0x72), U16_AT(arg0, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
extern Entry10 D_80147D58[];
void f_UpdateLastEvilPigAccessActor();
u8 *f_SpawnLastEvilPigAccessActor(Actor *actor, s32 i)
{
    Entry10 *t = D_80147D58;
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
        p->zone = 0x12;
        p->unk6A = 5;
        p->poolFlags |= 0x80;
        return p;
    }
    return NULL;
}

extern u8 g_RedKeyItem;
/* Interior-aware access actor controlled by DonglinForestProgress and the Red Key; its active interaction
 * starts Capture the Last Evil Pig (event 0x38).\n\nEvent ownership atlas: starts 0x38 A Red Treasure Chest. */
void f_UpdateLastEvilPigAccessActor(Actor *actor)
{
    u8 *g;
    u8 *r;

    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0: /* where it is: up until the switch is on */
            if (!(D_800BFA1D & 4)) {
                actor->subState = 1;
                actor->x = 0x3340;
                actor->y = -0x1D60;
                actor->contactSide = 0;
                actor->z = 0x6D42;
            } else {
                actor->subState = 2;
                actor->x = 0x3340;
                actor->y = -0x1A40;
                actor->contactSide = 1;
                actor->z = 0x6D42;
            }
            break;
        case 1: /* waiting for the switch */
            if (D_800BFA1D & 4) {
                actor->subState = 2;
            }
            break;
        case 2: /* set up the chest */
            if (f_InitializeChestModel(actor, actor->subtype) != 0) {
                if (actor->contactSide == 0) {
                    actor->velY = 0;
                    actor->unk50 = 0x200;
                    actor->subState++;
                } else {
                    actor->subState = 0;
                    actor->state++;
                }
                actor->flags = 1;
                actor->radius = 0x40;
                actor->width = 0x80;
                actor->heightOffset = 0x96;
                actor->height = 0x96;
                actor->animation = 0;
                actor->onGround = 0;
                actor->hitAngle = 0;
                actor->behaviour = 1;
                actor->rotX = 0;
                actor->rotY = 0x400;
                actor->rotZ = 0;
            }
            break;
        case 3: /* It falls. */
            actor->velY += actor->unk50;
            if (actor->velY > 0x3800) {
                actor->velY = 0x3800;
            }
            POS_Y(actor) += actor->velY << 8;
            if (actor->y >= -0x1A40) {
                actor->y = -0x1A40;
                actor->state = 1;
                actor->subState = 0;
                r = f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x40);
                r[0x28] |= 0x80;
                f_PlaySoundEffect(0x32, -0xE, 0);
            }
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        }
        break;
    case 1: /* on the ground */
        switch (actor->subState) {
        case 0:
            f_UpdateChestHitWait(actor);
            break;
        case 1: /* what it does, as any other chest */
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
        g = g_SceneState_u8Array;
        /* only drawn inside its interior */
        if (g[0xE] != 0 && g[0xF] == actor->unk6A) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->onGround = 0;
        break;
    case 2:
        /* what Tomba has done to it */
        switch (actor->subState) {
        case 0:
            break;
        case 1: /* the chest needs the Red Key: starts the event */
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
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == actor->unk6A) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80147D64[];
extern u8 D_8001B4DC[];
extern u8 D_80147DDC[];
extern u8 D_80147E6C[];
/* Scripted Nishiki bird lifecycle that advances NishikiTempleStuff when the required bird has been returned,
 * then runs the completion interaction and retires the actor. */
void f_UpdateNishikiTempleBirdActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80147D64) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x7C);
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
        f_SetActorPartModel(actor->parts[11], 0xF, 0x13);
        f_SetActorPartModel(actor->parts[12], 0xF, 0x14);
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
            if (st[0x1DE] == 2 && st[0x1D8] == 1) {
                f_InitializeActorScript(actor, D_8001B4DC, D_80147DDC);
                st[0x1DE] = 3;
                actor->step += 2;
            } else {
                f_InitializeActorScript(actor, D_8001B4DC, D_80147E6C);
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

extern u8 g_ItemUseState;
extern u8 D_800A3D70[];
extern u8 D_80147EDC[];
extern u8 D_80147EA4[];
extern u8 D_80147EF4[];
extern u8 D_80148004[];
extern u16 g_Tomba_zInt;
/* Runs the Laughing Traveler item-use interaction. It accepts the supported item ranges, spawns the held-item
 * presentation actor, chooses the special item-0x68 response, and restores non-consumed alternatives through
 * AddItemWithoutMessage. */
void f_RunLaughingTravelerItemUseExchange(Actor *actor)
{
    s32 r;
    u8 *e;
    Actor *q;
    u8 *e2;

    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        r = actor->hitAngle;
        /* a talk */
        if (r == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        } else {
            /* the item used on him */
            e = g_SceneState_u8Array;
            if (e[2] == 1 && r == 2) {
                /* only these items */
                switch (actor->contactSide = e[3]) {
                case 0x59:
                case 0x5A:
                case 0x5B:
                case 0x5C:
                case 0x66:
                case 0x67:
                case 0x68:
                    if (e[3] == 0x68) {
                        f_BeginScriptedInteractionAudio(1, 1);
                    } else {
                        f_BeginScriptedInteractionAudio(1, 3);
                    }
                    e2 = g_SceneState_u8Array;
                    q = f_SpawnAreaLinkedItemPickupActor(actor, e2[3]);
                    *(u8 **)(e2 + 0x3C) = q;
                    if (q != 0) {
                        q->behaviour = 0;
                    }
                    f_LoadActorScript(actor, D_80147EDC);
                    g_Tomba_zInt = actor->z;
                    actor->step = 0;
                    actor->subState = 2;
                    break;
                }
            }
        }
        break;
    case 1: /* the talk */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_80147EA4);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2: /* the item */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->step) {
        case 0:
            if (g_ItemUseState == 0) {
                actor->scriptStatus = 2;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                switch (actor->subStep) {
                case 0: /* 0x68 is the one he wants */
                    if (actor->contactSide == 0x68) {
                        f_LoadActorScript(actor, D_80147EF4);
                        actor->subStep = 1;
                    } else {
                        f_LoadActorScript(actor, D_80148004);
                        actor->subStep = 2;
                    }
                    actor->scriptStatus = 2;
                    break;
                case 1:
                    actor->restAnimation = 0;
                    actor->behaviour = 1;
                    actor->subState = 0;
                    break;
                case 2: /* any other goes back to the inventory */
                    f_AddItemWithoutMessage(actor->contactSide, 1);
                    actor->subState = 0;
                    break;
                }
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141F08[];
extern u8 D_8014801C[];
/* Scripted Laughing Traveler lifecycle, selecting animation and interaction behavior from
 * EventLaughingTraveler and handling the completed-event dialogue branch. */
void f_UpdateLaughingTravelerActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80141F08) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014D014, D_800A3D18);
        actor->flags = 9;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0xC0;
        actor->height = 0x160;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x800;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        st = (u8 *)&g_GameState;
        if (st[0xA2] != 0xFF) {
            f_SetActorModelResources(actor, -1, 0);
            if (st[0xA2] == 0) {
                actor->restAnimation = 0xBD;
            } else {
                actor->restAnimation = 0xE1;
            }
            actor->behaviour = 0;
        } else {
            actor->restAnimation = 0;
            actor->behaviour = 1;
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_RunLaughingTravelerItemUseExchange(actor);
            break;
        case 1:
            switch (actor->subState) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
                    f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
                    f_BeginScriptedInteractionAudio(1, 3);
                    f_LoadActorScript(actor, D_800A3D70);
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
                        actor->dialogue = 5;
                        f_LoadActorScript(actor, D_8014801C);
                        actor->scriptStatus = 2;
                        actor->step++;
                        break;
                    case 1:
                        actor->subState = 0;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(actor);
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

s32 f_TravelerItemSoundsScriptStep(u8 *a)
{
    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        *(s16 *)(a + 0x72) = 0;
        a[0x78]++;
        break;
    case 1:
        if (++*(s16 *)(a + 0x72) % 6 == 0) {
            f_PlaySoundEffect(8, 6, -0x1E);
        }
        if (*(s16 *)(a + 0x72) >= 0x2A) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_UpdateDoorTriggerHops(u8 *a) {
    s32 r;
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            r = 3;
        } else {
            r = rand() % 3;
        }
        if (r == 0) {
            S16_AT(a, 0x4A) = -0x800;
            S16_AT(a, 0x50) = 0x100;
            a[6] = 1;
        } else if (r == 1) {
            S16_AT(a, 0x4A) = -0x1000;
            S16_AT(a, 0x50) = 0x200;
            a[6] = 1;
        } else if (r == 2) {
            if ((rand() & 1) && g_ScriptedInteractionMode != 1) {
                f_PlaySoundEffect(0x80, 0, -0x28);
            }
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x400;
            a[6] = 1;
        } else {
            S16_AT(a, 0x42) = 0x20;
            a[6] = 2;
        }
        break;
    case 1:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x32) >= S16_AT(a, 0x66)) {
            S16_AT(a, 0x32) = U16_AT(a, 0x66);
            a[6] = 0;
            return 1;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x42) == 0) {
            a[6] = 0;
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    return 0;
}

extern u8 g_FrameCounter_u8;
s32 f_UpdateDoorTriggerWalks(u8 *a)
{
    s32 r;
    s32 c;
    u16 t;

    switch (a[6]) {
    case 0:
        if (g_Tomba_statusFlags & 4) {
            return;
        }
        r = rand() % 3;
        if (r == 0) {
            S16_AT(a, 0x42) = 0x20;
            a[6] = 2;
            break;
        }
        if (r == 1) {
            S16_AT(a, 0x44) = 0xC00;
            a[6] = 1;
            a[0x46] = (g_FrameCounter_u8 + g_ActorListAPreviousCount) & 1;
            S16_AT(a, 0x4E) = -0x200;
            if (rand() & 1) {
                if (g_ScriptedInteractionMode != 1) {
                    f_PlaySoundEffect(0x81, 0, -0x28);
                }
            }
        } else {
            S16_AT(a, 0x44) = 0x1800;
            a[6] = 1;
            a[0x46] = (g_FrameCounter_u8 + g_ActorListAPreviousCount) & 1;
            S16_AT(a, 0x4E) = -0x400;
        }
        break;
    case 1:
        if (a[0x46] == 0) {
            S32_AT(a, 0x2C) += S16_AT(a, 0x44) * S16_AT(a, 0x48);
            S32_AT(a, 0x34) += S16_AT(a, 0x44) * S16_AT(a, 0x4C);
            S16_AT(a, 0x44) += S16_AT(a, 0x4E);
            if (S16_AT(a, 0x2E) <= S16_AT(a, 0x64)) {
                S16_AT(a, 0x2E) = S16_AT(a, 0x64);
                a[6] = 0;
                S16_AT(a, 0x36) = S16_AT(a, 0x68);
                return 1;
            }
        } else {
            S32_AT(a, 0x2C) -= S16_AT(a, 0x44) * S16_AT(a, 0x48);
            S32_AT(a, 0x34) -= S16_AT(a, 0x44) * S16_AT(a, 0x4C);
            S16_AT(a, 0x44) += S16_AT(a, 0x4E);
            if (S16_AT(a, 0x2E) >= S16_AT(a, 0x64)) {
                S16_AT(a, 0x2E) = S16_AT(a, 0x64);
                a[6] = 0;
                S16_AT(a, 0x36) = S16_AT(a, 0x68);
                return 1;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x80), 0);
        break;
    case 2:
        if (--S16_AT(a, 0x42) == 0) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8014E4D4[];
/* f_ShouldDoorTriggerSwitch, inlined */
static inline s32 Chk9218(Actor *actor)
{
    if (actor->unk7C == 1) {
        if (actor->subtype == 2) {
            return 1;
        }
        if ((rand() % 3) & 1) {
            return 1;
        }
    } else {
        if (actor->subtype == 1) {
            return 1;
        }
        if ((rand() % 3) & 1) {
            return 1;
        }
    }
    return 0;
}

static inline void Next9218(Actor *actor, s32 k)
{
    actor->subState++;
    f_StartActorSkeletalAnimation(actor, D_8014E4D4, k);
}
void f_UpdateLaughingDoorTrigger(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->timer = 0x96;
        actor->subState++;
        break;
    case 1:
        if (actor->timer != 0) {
            actor->timer--;
        }
        if (f_UpdateDoorTriggerHops(actor) != 0 && actor->timer == 0) {
            actor->subState++;
        }
        break;
    case 2:
        if (Chk9218(actor) != 0) {
          actor->subState++;
            f_StartActorSkeletalAnimation(actor, D_8014E4D4, 5);
            actor->timer = 8;
        } else {
            actor->subState = 0;
        }
        break;
    case 3:
        if (actor->tintR == 0) {
            break;
        }
        actor->timer--;
        if (actor->timer != 0) {
            break;
        }
        Next9218(actor, 7);
        break;
    case 4:
        if (actor->tintR != 0) {
            Next9218(actor, 6);
        }
        break;
    case 5:
        if (actor->tintR != 0) {
            actor->subState = 0;
            actor->subtype = 2;
            f_SetActorPartModel(actor->parts[0], 0xC, 8);
            f_StartActorSkeletalAnimation(actor, D_8014E4D4, 1);
        }
        break;
    }
}

static inline void Next945C(Actor *actor, s32 k)
{
    actor->subState++;
    f_StartActorSkeletalAnimation(actor, D_8014E4D4, k);
}
void f_UpdateCryingDoorTrigger(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->timer = 0x96;
        actor->subState++;
        break;
    case 1:
        if (actor->timer != 0) {
            actor->timer--;
        }
        if (f_UpdateDoorTriggerWalks(actor) != 0 && actor->timer == 0) {
            actor->subState++;
        }
        break;
    case 2:
        if (Chk9218(actor) != 0) {
          actor->subState++;
            f_StartActorSkeletalAnimation(actor, D_8014E4D4, 2);
            actor->timer = 8;
        } else {
            actor->subState = 0;
        }
        break;
    case 3:
        if (actor->tintR == 0) {
            break;
        }
        actor->timer--;
        if (actor->timer != 0) {
            break;
        }
        Next945C(actor, 7);
        break;
    case 4:
        if (actor->tintR != 0) {
            Next945C(actor, 3);
        }
        break;
    case 5:
        if (actor->tintR != 0) {
            actor->subState = 0;
            actor->subtype = 1;
            f_SetActorPartModel(actor->parts[0], 0xC, 9);
            f_StartActorSkeletalAnimation(actor, D_8014E4D4, 4);
        }
        break;
    }
}

void f_UpdateLaughingCryingDoorTriggerState2_6(Actor *actor)
{
    s32 k = 0x100;

    switch (actor->step) {
    case 0:
        actor->step++;
        actor->animation = f_TestWrappedAngleSide(actor->hitAngle << 4, actor->unk60, 0);
        actor->speed = 0;
    case 1:
        if ((actor->speed += 0x40) > 0x180) {
            actor->step++;
        }
        break;
    case 2:
        if ((actor->speed -= 0x30) < -0x100) {
            actor->step++;
        }
        break;
    case 3:
        if ((actor->speed += 0x20) > 0x80) {
            actor->step++;
        }
        break;
    case 4:
        if ((actor->speed -= 0x10) < 0) {
            actor->speed = 0;
            actor->state = 1;
            actor->subState = 0;
            actor->step = 0;
        }
        break;
    }
    actor->x = actor->unk64;
    actor->y = actor->unk66 - k;
    POS_Y(actor) += (rcos(actor->speed) * k) << 4;
    if (actor->animation == 0) {
        POS_X(actor) += (rsin(actor->speed) * k) << 4;
    } else {
        POS_X(actor) -= (rsin(actor->speed) * k) << 4;
    }
}

extern s16 D_80148044[];
/* f_UpdateLaughingCryingDoorTriggerState4_0, inlined */
static inline void f_UpdateLaughingCryingDoorTriggerState4_0_inl(Actor *actor)
{
    if (actor->subtype == 0) {
        f_SetActorPartModel(actor->parts[0], 0xC, 7);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 0);
    } else if (actor->subtype == 1) {
        f_SetActorPartModel(actor->parts[0], 0xC, 9);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 4);
    } else {
        f_SetActorPartModel(actor->parts[0], 0xC, 8);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 1);
    }
}
/* f_UpdateLaughingCryingDoorTriggerState4_4, inlined */
static inline void f_UpdateLaughingCryingDoorTriggerState4_4_inl(Actor *actor)
{
    if (actor->behaviour == 0) {
        actor->zone = 0;
        f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
        return;
    }
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->unk60 = g_GroundYaw;
    actor->unk62 = g_GroundPitch;
    actor->rotY = actor->unk60;
    ((void (*)(void *))f_ReturnZeroForDoorTrigger)(actor);
}
void f_UpdateLaughingCryingDoorTriggerState4(u8 *a)
{
    s32 t;
    s16 n;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0x384;
        a[5]++;
        a[3] = a[0x7C];
        f_UpdateLaughingCryingDoorTriggerState4_0_inl(a);
        S16_AT(a, 0x2E) = S16_AT(a, 0x64);
        S16_AT(a, 0x36) = S16_AT(a, 0x68);
        return;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            if (a[0x5E] == 1) {
                s16 v = D_80148044[S16_AT(a, 0x7E)];
                S16_AT(a, 0x50) = 0x200;
                S16_AT(a, 0x4A) = 0;
                a[5] = 2;
                S16_AT(a, 0x32) = v;
            } else {
                S16_AT(a, 0x4A) = -0x1000;
                a[5] = 3;
                S16_AT(a, 0x32) = S16_AT(a, 0x66) + 0x12C;
            }
        }
        return;
    case 2:
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        n = S16_AT(a, 0x4A) + S16_AT(a, 0x50);
        S16_AT(a, 0x4A) = n;
        if (n > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        if (!(S16_AT(a, 0x32) < S16_AT(a, 0x66))) {
            S16_AT(a, 0x32) = S16_AT(a, 0x66);
            a[5] = 4;
        }
        break;
    case 3:
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) <= S16_AT(a, 0x66)) {
            S16_AT(a, 0x32) = S16_AT(a, 0x66);
            a[5] = 4;
        }
        break;
    case 4:
        f_UpdateLaughingCryingDoorTriggerState4_4_inl(a);
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        a[0] = 1;
        break;
    }
    f_TestAndQueueActorForRender(a);
    f_AdvanceActorSkeletalAnimation(a);
    f_UpdateActorScaledOffsetModelTransforms(a);
}

/* Draws a line that changes from one colour to another. */
void f_DrawGradientLine(s32 xy0, s32 xy1, s32 col, s32 otz) {
    LineG3 *p;
    DrMode *q;

    p = (LineG3 *)g_UiPrimitiveCursor_u8Ptr;
    *(s32 *)&p->r0 = col;
    *(s32 *)&p->r1 = 0xA000;
    ((PrimTag *)p)->len = 7;
    ((PrimTag *)p)->code = 0x58;
    p->pad = 0x55555555;
    *(s32 *)&p->x0 = xy0;
    *(s32 *)&p->x2 = xy1;
    *(s32 *)&p->r2 = 0;
    p->p2 = 0;
    *(s32 *)&p->x1 = (xy0 + xy1) / 2;
    ((PrimTag *)p)->code |= 2;
    primAdd(g_RenderOrderingTables_u32Ptr + otz, p);
    g_UiPrimitiveCursor_u8Ptr += sizeof(LineG3);
    q = (DrMode *)g_UiPrimitiveCursor_u8Ptr;
    SetDrawMode(q, 0, 0, 0x120, 0);
    primAdd(g_RenderOrderingTables_u32Ptr + otz, q);
    g_UiPrimitiveCursor_u8Ptr += sizeof(DrMode);
}

extern s32 g_FileTableEntry30;
extern u8 D_80148034[];
static inline void ClampOtz_blue(s32 *z)
{
    *z = (*z >> (*z >> 10)) + ((*z >> 10) << 9);
    if ((u32)(*z - 4) >= 0x7FC) {
        *z = -1;
    }
}
/* f_UpdateLaughingCryingDoorTriggerState4_4, inlined */
static inline void Land_a384(Actor *actor)
{
    if (actor->behaviour == 0) {
        actor->zone = 0;
        f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
        return;
    }
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->unk60 = g_GroundYaw;
    actor->unk62 = g_GroundPitch;
    actor->rotY = actor->unk60;
    ((void (*)(void *))f_ReturnZeroForDoorTrigger)(actor);
}
/* f_UpdateLaughingCryingDoorTriggerState4_0, inlined */
static inline void Anim_a410(Actor *actor)
{
    if (actor->subtype == 0) {
        f_SetActorPartModel(actor->parts[0], 0xC, 7);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 0);
    } else if (actor->subtype == 1) {
        f_SetActorPartModel(actor->parts[0], 0xC, 9);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 4);
    } else {
        f_SetActorPartModel(actor->parts[0], 0xC, 8);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 1);
    }
}
/* f_ApplyLaughingCryingDoorStatus, inlined */
static inline void Event_a4b0(Actor *actor)
{
    if (actor->subtype == 0) {
        f_ApplyTombaStatusCommand(g_Tomba, 0xA);
    } else if (actor->subtype == 1) {
        f_StartEvent(0x56);
        f_ApplyTombaStatusCommand(g_Tomba, 0xD);
    } else {
        f_StartEvent(0x57);
        f_ApplyTombaStatusCommand(g_Tomba, 0xE);
    }
    actor->state = 4;
    actor->subState = 0;
    actor->flags = 2;
    f_SpawnActorImpactEffectPair(POS(actor));
}
/* Physical trigger shared by the Laughing and Crying Doors. Its mode-selected impact sequence starts event
 * 0x56 or 0x57 and applies the corresponding Tomba status response.\n\nEvent ownership atlas: starts 0x56 The
 * Laughing Door, 0x57 The Crying Door . */
void f_UpdateLaughingCryingDoorTriggerActor(Actor *actor)
{
    s16 v[3];

    switch (actor->state) {
    case 0: /* subtype: high half = 0 plain, 1 or 2 the one of each door; low half = which one */
        {
            s32 r;
            s32 g;
            actor->unk7E = actor->subtype & 0xF;
            actor->subtype >>= 4;
            actor->unk7C = actor->subtype;
            actor->behaviour = D_80148034[actor->unk7E];
            if (actor->subtype == 0) {
                r = f_InitializeSinglePartActorModel(actor, 0xC, 7);
            } else if (actor->subtype == 1) {
                r = f_InitializeSinglePartActorModel(actor, 0xC, 9);
            } else {
                r = f_InitializeSinglePartActorModel(actor, 0xC, 8);
            }
            if (r != 0) {
                break;
            }
            g = g_FileTableEntry30;
            actor->flags = 1;
            actor->radius = 0x64;
            actor->width = 0xC8;
            actor->height = 0xAA;
            actor->heightOffset = 0;
            actor->hitAngle = 0;
            AS_S32(actor->resource) = g;
            actor->state++;
            Anim_a410(actor);
            Land_a384(actor);
            actor->tintR = 0;
            actor->unk64 = actor->x;
            actor->unk66 = actor->y;
            actor->unk68 = actor->z;
            actor->unk6E = actor->y - 0x2BC;
        }
        break;
    case 1: /* free; the small Tomba with this item sees only its line */
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        /* a line in the air marks where it hangs from */
        if ((g_Tomba_statusFlags & 4) && D_1F80027A != 0) {
            if (actor->behaviour == 0) {
                break;
            }
            {
                s32 ox;
                s32 oy;
                s32 oz;
                u8 *m = g_ViewMatrix_u8Array;
                actor->unk6C = actor->unk64;
                S16_AT(actor, 0x70) = actor->unk68;
                SetRotMatrix(m);
                SetTransMatrix(m);
                v[0] = actor->x;
                v[1] = actor->y;
                v[2] = actor->z;
                oz = f_ProjectPointToScreen(v, &ox);
                f_ProjectPointToScreen((u8 *)&actor->unk6C, &oy);
                ClampOtz_blue(&oz);
                if (oz > 0) {
                    if (actor->subtype == 2) {
                        f_DrawGradientLine(ox, oy, 0xFF0040, oz);
                    } else {
                        f_DrawGradientLine(ox, oy, 0xFF, oz);
                    }
                }
            }
        } else {
            /* its movement, then the same line */
            switch (actor->subtype) {
            case 0:
                break;
            case 1:
                f_UpdateLaughingDoorTrigger(actor);
                break;
            case 2:
                f_UpdateCryingDoorTrigger(actor);
                break;
            }
            actor->tintR = f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
            if (actor->behaviour == 0) {
                break;
            }
            {
                s32 ox;
                s32 oy;
                s32 oz;
                u8 *m = g_ViewMatrix_u8Array;
                actor->unk6C = actor->unk64;
                S16_AT(actor, 0x70) = actor->unk68;
                SetRotMatrix(m);
                SetTransMatrix(m);
                v[0] = actor->x;
                v[1] = actor->y;
                v[2] = actor->z;
                oz = f_ProjectPointToScreen(v, &ox);
                f_ProjectPointToScreen((u8 *)&actor->unk6C, &oy);
                ClampOtz_blue(&oz);
                if (oz > 0) {
                    if (actor->subtype == 2) {
                        f_DrawGradientLine(ox, oy, 0xFF0040, oz);
                    } else {
                        f_DrawGradientLine(ox, oy, 0xFF, oz);
                    }
                }
            }
        }
        break;
    case 2: /* what Tomba has done to it */
        switch (actor->subState) {
        case 0: /* hit */
        case 4:
        case 5:
        case 6:
            f_UpdateLaughingCryingDoorTriggerState2_6(actor);
            break;
        case 1:
            if (actor->step == 0) {
                actor->step = 1;
            }
            break;
        case 2:
            actor->subState = 3;
            break;
        case 3: /* thrown: starts the event and the laugh or the cry */
            Event_a4b0(actor);
            break;
        }
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorSkeletalAnimation(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        if (actor->behaviour == 0) {
            break;
        }
        {
            s32 ox;
            s32 oy;
            s32 oz;
            u8 *m = g_ViewMatrix_u8Array;
            actor->unk6C = actor->unk64;
            S16_AT(actor, 0x70) = actor->unk68;
            SetRotMatrix(m);
            SetTransMatrix(m);
            v[0] = actor->x;
            v[1] = actor->y;
            v[2] = actor->z;
            oz = f_ProjectPointToScreen(v, &ox);
            f_ProjectPointToScreen((u8 *)&actor->unk6C, &oy);
            ClampOtz_blue(&oz);
            if (oz > 0) {
                if (actor->subtype == 2) {
                    f_DrawGradientLine(ox, oy, 0xFF0040, oz);
                } else {
                    f_DrawGradientLine(ox, oy, 0xFF, oz);
                }
            }
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    case 4: /* after it */
        f_UpdateLaughingCryingDoorTriggerState4(actor);
        break;
    }
}

s32 f_ShouldDoorTriggerSwitch(u8 *a)
{
    if (S16_AT(a, 0x7C) == 1) {
        if (a[3] == 2) {
            return 1;
        }
        if ((rand() % 3) & 1) {
            return 1;
        }
    } else {
        if (a[3] == 1) {
            return 1;
        }
        if ((rand() % 3) & 1) {
            return 1;
        }
    }
    return 0;
}

s32 f_ReturnZeroForDoorTrigger(void);
void f_UpdateLaughingCryingDoorTriggerState4_4(Actor *actor)
{
    if (actor->behaviour == 0) {
        actor->zone = 0;
        f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
        return;
    }
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    actor->unk60 = g_GroundYaw;
    actor->unk62 = g_GroundPitch;
    actor->rotY = actor->unk60;
    ((void (*)(void *))f_ReturnZeroForDoorTrigger)(actor);
}

void f_UpdateLaughingCryingDoorTriggerState4_0(Actor *actor)
{
    if (actor->subtype == 0) {
        f_SetActorPartModel(actor->parts[0], 0xC, 7);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 0);
    } else if (actor->subtype == 1) {
        f_SetActorPartModel(actor->parts[0], 0xC, 9);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 4);
    } else {
        f_SetActorPartModel(actor->parts[0], 0xC, 8);
        f_StartActorSkeletalAnimation(actor, D_8014E4D4, 1);
    }
}

void f_ApplyLaughingCryingDoorStatus(u8 *a)
{
    if (a[3] == 0) {
        f_ApplyTombaStatusCommand(g_Tomba, 0xA);
    } else if (a[3] == 1) {
        f_StartEvent(0x56);
        f_ApplyTombaStatusCommand(g_Tomba, 0xD);
    } else {
        f_StartEvent(0x57);
        f_ApplyTombaStatusCommand(g_Tomba, 0xE);
    }
    a[4] = 4;
    a[5] = 0;
    a[0] = 2;
    f_SpawnActorImpactEffectPair(a + 0x2C);
}

void f_AdvanceDoorTriggerStep(void *arg0) {
    if (U8_AT(arg0, 6) == 0) {
        U8_AT(arg0, 6) = 1U;
    }
}

/* Pickup lifecycle for More Blue for the Picture. On collection it starts event 0x1F, grants item 0x30 with
 * the native message, despawns the pickup, and retires the actor.\n\nEvent ownership atlas: starts 0x1F More
 * Blue for the Picture!. */
void f_UpdateMoreBlueQuestPickup(Actor *actor) {
    s16 v[3];

    switch (actor->state) {
    case 0:
        /* It hangs over the ground, from the actor it belongs to. */
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x35) == 0) {
            u8 *e;
            s32 y;
            s32 t;
            e = actor->linked;
            actor->x = 0x5000;
            actor->y = -0x1640;
            actor->z = 0x2E80;
            y = U16_AT(e, 0x32);
            actor->state++;
            actor->radius = 0x50;
            actor->width = 0x50;
            actor->heightOffset = 0x46;
            actor->flags = 1;
            actor->height = 0x8C;
            actor->timer = 0;
            actor->unk60 = y;
            f_ResolveActorAreaPlanePosition(actor);
            f_ResolveActorTerrainSurfaceOrientation(actor);
            t = g_GroundYaw_u16;
            actor->rotX = 0;
            actor->rotZ = 0;
            actor->behaviour = 1;
            actor->rotY = t;
            f_SetPickupWhiteTintEnabled(actor, 1);
        }
        break;
    case 1: /* It goes up and down against the other actor. */
        {
            s32 ox;
            s32 oy;
            s32 oz;
            actor->y = actor->unk60 - actor->linked->y - 0x1640;
            if (f_TestAndQueueActorForRender(actor)) {
                f_UpdateActorScaledModelTransforms(actor);
                f_UpdatePickupBlinkRenderFlag(actor, 1);
            }
            /* the line it hangs from, while it has been seen in the last 150 frames */
            if (actor->active != 0) {
                actor->timer = 0;
            } else {
                if (actor->timer >= 0x96) {
                    break;
                }
                actor->timer++;
            }
            SetRotMatrix(g_ViewMatrix_u8Array);
            SetTransMatrix(g_ViewMatrix_u8Array);
            v[0] = actor->x;
            v[1] = actor->y - 0x70;
            v[2] = actor->z;
            oz = f_ProjectPointToScreen(v, &ox);
            v[1] = -0x1900;
            f_ProjectPointToScreen(v, &oy);
            ClampOtz_blue(&oz);
            if (oz > 0) {
                f_DrawGradientLine(ox, oy, 0xFF0000, oz);
            }
        }
        break;
    case 2: /* taken */
        {
            s32 ox;
            s32 oy;
            s32 oz;
            switch (actor->subState) {
            case 0:
            case 4:
            case 5:
            case 6:
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
                break;
            case 2: /* starts the event and gives item 0x30 */
                actor->subState = 3;
            case 3:
                if (f_StartEvent(0x1F) >= 0) {
                    f_AddItemWithMessage(0x30, 1);
                    f_DespawnGrabbedItem(actor);
                }
                actor->state = 3;
            case 1:
                break;
            }
            if (f_TestAndQueueActorForRender(actor)) {
                f_UpdateActorScaledModelTransforms(actor);
            }
            if (actor->active != 0) {
                actor->timer = 0;
            } else {
                if (actor->timer >= 0x96) {
                    break;
                }
                actor->timer++;
            }
            SetRotMatrix(g_ViewMatrix_u8Array);
            SetTransMatrix(g_ViewMatrix_u8Array);
            v[0] = actor->x;
            v[1] = actor->y - 0x70;
            v[2] = actor->z;
            oz = f_ProjectPointToScreen(v, &ox);
            v[1] = -0x1900;
            f_ProjectPointToScreen(v, &oy);
            ClampOtz_blue(&oz);
            if (oz > 0) {
                f_DrawGradientLine(ox, oy, 0xFF0000, oz);
            }
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnMoreBlueQuestPickup(Actor *a0)
{
    u8 *r = f_AllocateActorRecordByType(1, 2, 0);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x3C;
    r[3] = 0;
    *(void **)(r + 0x1C) = f_UpdateMoreBlueQuestPickup;
    *(void **)(r + 0x10) = a0;
    return r;
}

s32 f_MizunoBrewsPotionScriptStep(u8 *a)
{
    u8 *p;

    switch (a[0x78]) {
    case 0:
        *(s16 *)(a + 0x64) = 0;
        a[0x78]++;
        break;
    case 1:
        if (++*(s16 *)(a + 0x64) < 0x2E) {
            return 0;
        }
        p = *(u8 **)(a + 0x14);
        if (p != 0) {
            p[4] = 2;
        }
        f_PlaySoundEffect(0x8E, -0xA, 0x1E);
        *(s16 *)(a + 0x64) = 0;
        a[0x78]++;
        break;
    case 2:
        if (++*(s16 *)(a + 0x64) < 0xB) {
            return 0;
        }
        f_PlaySoundEffect(0x86, 0x24, 0);
        *(u8 **)(a + 0x14) = f_SpawnDonglinInteriorQuestObjectActorTypeB(a, a[0x5F] != 0x3E);
        a[0x78]++;
        break;
    case 3:
        if (*(s16 *)(*(u8 **)(a + 0x14) + 0x4A) > 0) {
            f_SetActorAnimationIfChanged(a, 0xC, 4);
            a[0x78]++;
        }
        break;
    case 4:
        if ((*(u8 **)(a + 0x14))[5] != 2) {
            return 0;
        }
        f_StartTombaScriptedAnimation(g_Tomba, 0x80B4, 4);
        a[0x78]++;
        break;
    case 5:
        if (f_StepActorYawTowardAngle(a, 0x5A3, 0x100) != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { s32 x; union { s32 w; s16 h[2]; } y; s32 z; } V267;
u8 *f_SpawnLinkedItemPickupActor();
s32 f_MizunoCastsSpellScriptStep(Actor *actor) {
    V267 v;
    Actor *o;
    s32 id;
    switch (actor->interaction) {
    case 0:
        if (U16_AT(actor->sequence, 4) != 1) {
            return 0;
        }
        if (actor->unk14 != 0) {
            actor->unk14[4] = 3;
        }
        f_StartTombaScriptedAnimation(g_Tomba, 0xBD, 4);
        actor->unk64 = 0;
        actor->interaction++;
        break;
    case 1:
        if (actor->animationDone == 1) {
            f_SetActorAnimationIfChanged(actor, 0, 4);
            actor->interaction++;
        }
    case 2:
        if (actor->unk64 >= 0x1F) {
            f_SetActorAnimationIfChanged(actor, 0, 4);
            actor->unk64 = 0;
            actor->interaction = 3;
            break;
        }
        if ((actor->unk64 & 0xF) == 0) {
            f_PlaySoundEffect(0x38, 0, 0);
        }
        if ((s16)(actor->unk64 % 3) == 0) {
            u8 *e = g_Tomba;
            v = *(V267 *)(e + 0x2C);
            v.y.h[1] -= 0xA0;
            o = f_SpawnTransientEffectAtFixedPosition(actor->contactSide == 0x3E ? 0x712 : 0x713, &v, -0x14);
            if (o != 0) {
                o->poolFlags |= 0x80;
            }
        }
        actor->unk64++;
        break;
    case 3:
        if (actor->unk64 >= 0x1F) {
            o = f_SpawnLinkedItemPickupActor(actor, actor->contactSide == 0x3E ? 0x22 : 0x21);
            g_SpawnedPickup_u8Ptr = o;
            if (o != 0) {
                u8 *e = g_Tomba;
                *(V267 *)(POS(o)) = *(V267 *)(e + 0x2C);
                return 1;
            }
            break;
        }
        actor->unk64++;
        break;
    }
    return 0;
}

extern u8 D_80148064[];
extern u8 D_80148074[];
extern u8 D_801480DC[];
extern u8 D_801482A4[];
extern u8 D_801480F4[];
extern u8 D_80148114[];
extern u8 D_801481E4[];
extern u8 D_8014825C[];
u8 *f_SpawnAreaLinkedItemPickupActor();
/* The character who asks for anemones: a talk, or takes item 0x3E or 0x3F from Tomba. State byte 0x1AF: bits
 * 0-1 the first kind, 2-3 the second, 4 = has talked. */
void f_UpdateMizunoTheWitchState1(Actor *actor)
{
    s32 r;
    s32 n;
    s32 m;
    u8 t;
    u8 *e;
    Actor *q;

    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            return;
        }
        r = actor->hitAngle;
        /* a talk */
        if (r == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            if (g_DeliveredAnemones == 0) {
                f_LoadActorScript(actor, D_80148064);
            } else {
                f_LoadActorScript(actor, D_800A3D70);
            }
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 1;
        } else {
            /* the item used on him */
            e = g_SceneState_u8Array;
            if (e[2] == 1 && r == 2) {
                switch (actor->contactSide = e[3]) {
                case 0x3E:
                case 0x3F:
                    actor->contactSide = e[3];
                    f_BeginScriptedInteractionAudio(1, 2);
                    f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
                    q = f_SpawnAreaLinkedItemPickupActor(actor, e[3]);
                    PTR_AT(e, 0x3C) = q;
                    if (q != 0) {
                        q->behaviour = 0;
                    }
                    {
                        u8 *g = g_Tomba;
                        S16_AT(g, 0x2E) = 0x5BE4;
                        S16_AT(g, 0x36) = 0x40B4;
                    }
                    actor->step = 0;
                    actor->subState = r;
                    break;
                }
            }
        }
        break;
    case 1: /* the lines, by what has been delivered and what Tomba has */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0: {
                u8 *g = (u8 *)&g_GameState;
                if (g[0x1AF] == 0) {
                    g[0x1AF] |= 0x10;
                    f_LoadActorScript(actor, D_80148074);
                } else if (g[0x29A] == 0) {
                    n = g[0x265] != 0;
                    if (g[0x266] != 0) {
                        n++;
                    }
                    switch (n) {
                    case 0:
                        actor->dialogue = 3;
                        break;
                    case 1:
                        actor->dialogue = 9;
                        break;
                    case 2:
                        actor->dialogue = 0xB;
                        break;
                    }
                    f_LoadActorScript(actor, D_801480DC);
                } else {
                    f_LoadActorScript(actor, D_801482A4);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            }
            case 1:
                actor->subState = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2: /* the item */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->step) {
        case 0:
            if (g_ItemUseState == 0) {
                f_LoadActorScript(actor, D_801480F4);
                actor->scriptStatus = 2;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                switch (actor->subStep) {
                case 0: {
                    u8 *g;
                    /* which one, and how many of the other */
                    if (actor->contactSide == 0x3E) {
                        m = 1;
                        t = (g_DeliveredAnemones >> 2) & 3;
                    } else {
                        m = 4;
                        t = g_DeliveredAnemones & 3;
                    }
                    g = (u8 *)&g_GameState;
                    /* a second one of the same kind */
                    if (g[0x1AF] & m) {
                        g[0x1AF] |= m << 1;
                        f_LoadActorScript(actor, D_80148114);
                    } else {
                        g[0x1AF] |= m;
                        /* the first one: his answer depends on the other */
                        switch (t) {
                        case 0:
                            f_LoadActorScript(actor, D_801481E4);
                            break;
                        case 1:
                            actor->dialogue = 0xC;
                            f_LoadActorScript(actor, D_8014825C);
                            break;
                        case 3:
                            actor->dialogue = 0xD;
                            f_LoadActorScript(actor, D_8014825C);
                            break;
                        }
                    }
                    actor->scriptStatus = 2;
                    actor->subStep++;
                    break;
                }
                case 1:
                    actor->subState = 0;
                    break;
                }
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141D98[];
void f_UpdateMizunoTheWitchActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0x10, *(s32 *)(g + 0x3C), D_80141D98) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014D014, D_800A3D18);
        (*(u8 **)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0))[0x3F] = 0xF;
        actor->rotY = 0x1A3;
        actor->renderMode = 4;
        actor->flags = 9;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0x100;
        actor->renderKind = 0;
        actor->height = 0x160;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->restAnimation = 0;
        actor->rotZ = 0;
        actor->rotX = 0;
        POS_Y(actor) = 0xE3E00000;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
        actor->x = 0x5D2A - ((rcos(actor->rotY) * 0xC0) >> 12);
        actor->z = 0x4122 - ((-rsin(actor->rotY) * 0xC0) >> 12);
        f_SetActorAnimation(actor, 0x1B, 0);
        actor->state++;
        break;
    case 1:
        f_UpdateMizunoTheWitchState1(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            if (actor->animation == 0x1B && !(g_FrameCounter_u16 & 0x1F)) {
                f_PlaySoundEffect(2, 7, 0);
            }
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

s32 f_SpawnCauldronEffectScriptStep(u8 *p)
{
    S13AE38 v;
    u8 *r;

    v.a = 0x5D2A;
    v.b = -0x1C08;
    v.c = 0x4122;
    *(u8 **)(p + 0x14) = 0;
    r = f_SpawnTransientEffectAtFixedPosition(0x716, &v, -0x14);
    if (r) {
        *(u8 **)(p + 0x14) = r;
        r[0x28] |= 0x80;
    }
    return 1;
}

s32 f_HasAllMizunoItemsScriptStep(void)
{
    if ((g_DeliveredAnemones & 0xF) == 0xF) {
        return 3;
    }
    return 2;
}

typedef struct {
    u16 a, b, c, d;
} PbQ;
extern PbQ D_801482FC[];
extern PbQ D_8014832C[];
/* Main Potato Bug Eats Leaves lifecycle, dispatching the pre-event, feeding, completion, movement, and
 * post-event phases from event 0x6B and Wormy Charles state. */
void f_UpdatePotatoBugEatsLeavesActor(u8 *a)
{
    u8 *g;
    s32 x;
    u8 *q;

    switch (a[4]) {
    case 0:
        g = (u8 *)&g_GameState;
        /* only while its quest is possible */
        if (g[3] != 0 || g[0xAE] == 0xFF) {
            a[4] = 3;
            break;
        }
        if (D_1F800240 == 0) {
            break;
        }
        PTR_AT(a, 0x10) = D_1F800240;
        PTR_AT(a, 0x14) = 0;
        /* g[0xAF] done: it is on the ground for good */
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x1E) != 0) {
            break;
        }
        S16_AT(a, 0xE) = 0;
        a[4]++;
        if (g[0xAF] == 0xFF) {
            S16_AT(a, 0x80) = 0x8C;
            S16_AT(a, 0x82) = 0x118;
            S16_AT(a, 0x84) = 0x78;
            S16_AT(a, 0x86) = 0x78;
            f_ResetPotatoBugToForestAnchor(a);
        } else {
            S16_AT(a, 0x80) = 0x28;
            S16_AT(a, 0x82) = 0x50;
            S16_AT(a, 0x84) = 0x8C;
            S16_AT(a, 0x86) = 0xF0;
            a[0] = 9;
            S16_AT(PTR_AT(a, 0xC0), 0) = 0x8C;
            q = D_1F800240;
            S16_AT(a, 0x58) = -0x400;
            x = U16_AT(PTR_AT(q, 0xC4), 0xA);
            S16_AT(a, 0x60) = 0;
            S16_AT(a, 0x68) = 0;
            a[0xBF] = 0;
            S16_AT(a, 0x56) = x + 0x800;
        }
        S16_AT(a, 0x62) = 0;
        break;
    case 1:
        /* its walk: size and place change each 4 frames */
        if ((g_FrameCounter_u16 & 3) == 0) {
            if ((s16)++S16_AT(a, 0xE) >= 6) {
                S16_AT(a, 0xE) = 0;
            }
            if (S16_AT(a, 0x60) == 0) {
                S16_AT(PTR_AT(a, 0xC0), 0x38) = D_801482FC[S16_AT(a, 0xE)].a;
                S16_AT(PTR_AT(a, 0xC0), 0x3A) = D_801482FC[S16_AT(a, 0xE)].b;
                S16_AT(PTR_AT(a, 0xC0), 0x3C) = D_801482FC[S16_AT(a, 0xE)].c;
            } else {
                S16_AT(PTR_AT(a, 0xC0), 0x38) = D_8014832C[S16_AT(a, 0xE)].a;
                S16_AT(PTR_AT(a, 0xC0), 0x3A) = D_8014832C[S16_AT(a, 0xE)].b;
                S16_AT(PTR_AT(a, 0xC0), 0x3C) = D_8014832C[S16_AT(a, 0xE)].c;
                U16_AT(PTR_AT(a, 0xC0), 0) += D_8014832C[S16_AT(a, 0xE)].d;
            }
        }
        /* its phase */
        switch (a[5]) {
        case 0:
            if (g_ScriptedInteractionMode == 0) {
                f_BeginPotatoBugEatsLeavesEvent(a);
            }
            break;
        case 1:
            if (g_ScriptedInteractionMode == 0) {
                f_UpdatePotatoBugLinkedTargetMovement(a);
            }
            break;
        case 2:
            if (g_ScriptedInteractionMode == 0) {
                f_RunPotatoBugLeafEatingCompletionSequence(a);
            }
            break;
        case 3:
            f_ResolveActorAreaPlanePosition(a);
            f_UpdatePotatoBugForestSettlePhase(a);
            break;
        case 4:
            f_ResolveActorAreaPlanePosition(a);
            f_RunPotatoBugScriptedTravelSequence(a);
            break;
        case 5:
            f_ResolveActorAreaPlanePosition(a);
            f_RunPotatoBugPostEventDepartureSequence(a);
            break;
        }
        /* on a leaf it follows it */
        if (f_TestAndQueueActorForRender(a) != 0) {
            if (S16_AT(a, 0x62) == 0) {
                f_UpdateActorScaledModelTransforms(a);
            } else {
                f_UpdatePotatoBugLinkedModelTransform(a);
            }
        }
        /* lines to the plants until the event is finished */
        if (g_EventPotatoBugEatsLeaves != 0xFF) {
            f_DrawPotatoBugTargetLinkRibbons(a);
        }
        break;
    case 2: /* what Tomba has done to it */
        switch (a[5]) {
        case 1:
            a[4] = 1;
            a[5] = 4;
            a[6] = 0;
            break;
        case 2:
            if (g_InteriorTransitionGate != 0) {
                a[4] = 1;
                a[5] = 4;
                a[6] = 8;
                break;
            }
            a[0] = 1;
            a[4] = 1;
            a[5] = 3;
            a[6] = 0;
            break;
        case 0:
        case 3:
        case 4:
        case 5:
        case 6:
            break;
        }
        f_TestAndQueueActorForRender(a);
        f_UpdateActorScaledModelTransforms(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern M2C_UNK g_ScratchMatrix0;
extern M2C_UNK g_ScratchMatrix1_u8Array;
extern M2C_UNK g_ScratchMatrix2;
/* Builds the Potato Bug actor transform, composes it with the linked model part's local scale/rotation
 * transform, rotates that part's offset, and writes its resulting world position and matrix. */
void f_UpdatePotatoBugLinkedModelTransform(Actor *actor) {
    M2C_UNK *temp_s4;
    void *temp_s2;

    temp_s2 = actor->parts[0];
    f_SetScaleMatrix(&g_ScratchMatrix0, actor->scaleX, actor->scaleY, actor->scaleZ);
    f_SetIdentityMatrix(&g_ScratchMatrix1_u8Array);
    RotMatrixX(actor->rotX, &g_ScratchMatrix1_u8Array);
    RotMatrixZ(actor->rotZ, &g_ScratchMatrix1_u8Array);
    RotMatrixY(actor->rotY, &g_ScratchMatrix1_u8Array);
    temp_s4 = (u8 *)actor->matrix;
    MulMatrix0(&g_ScratchMatrix1_u8Array, &g_ScratchMatrix0, temp_s4);
    actor->matrixT[0] = (s32) actor->x;
    actor->matrixT[1] = (s32) actor->y;
    actor->matrixT[2] = (s32) actor->z;
    f_SetScaleMatrix(&g_ScratchMatrix0, S16_AT(temp_s2, 0x38), S16_AT(temp_s2, 0x3A), S16_AT(temp_s2, 0x3C));
    f_SetIdentityMatrix(&g_ScratchMatrix1_u8Array);
    RotMatrixX(S16_AT(temp_s2, 8), &g_ScratchMatrix1_u8Array);
    RotMatrixZ(S16_AT(temp_s2, 0xC), &g_ScratchMatrix1_u8Array);
    RotMatrixY(S16_AT(temp_s2, 0xA), &g_ScratchMatrix1_u8Array);
    MulMatrix0(&g_ScratchMatrix0, &g_ScratchMatrix1_u8Array, &g_ScratchMatrix2);
    MulMatrix0(temp_s4, &g_ScratchMatrix2, temp_s2 + 0x18);
    ApplyRotMatrix(temp_s2, temp_s2 + 0x2C);
    S32_AT(temp_s2, 0x2C) = (s32) (S32_AT(temp_s2, 0x2C) + actor->matrixT[0]);
    S32_AT(temp_s2, 0x30) = (s32) (S32_AT(temp_s2, 0x30) + actor->matrixT[1]);
    S32_AT(temp_s2, 0x34) = (s32) (S32_AT(temp_s2, 0x34) + actor->matrixT[2]);
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    u32 pad;
} LineF3;
/* Allocates and submits one semitransparent white screen-space quadrilateral joining two projected endpoints,
 * followed by its draw-mode primitive, for the Potato Bug target-link renderer. */
void f_DrawPotatoBugTargetRibbonSegment(s32 xy0, s32 xy1, s32 otz) {
    LineF3 *p;
    DrMode *q;

    p = (LineF3 *)g_UiPrimitiveCursor_u8Ptr;
    *(s32 *)&p->r0 = 0xFFFFFF;
    ((PrimTag *)p)->len = 5;
    ((PrimTag *)p)->code = 0x48;
    *(s32 *)&p->x0 = xy0;
    *(s32 *)&p->x1 = (xy0 + xy1) / 2;
    *(s32 *)&p->x2 = xy1;
    p->pad = 0x55555555;
    primAdd(g_RenderOrderingTables_u32Ptr + otz, p);
    g_UiPrimitiveCursor_u8Ptr += sizeof(LineF3);
    q = (DrMode *)g_UiPrimitiveCursor_u8Ptr;
    SetDrawMode(q, 0, 0, 0x120, 0);
    primAdd(g_RenderOrderingTables_u32Ptr + otz, q);
    g_UiPrimitiveCursor_u8Ptr += sizeof(DrMode);
}

typedef struct { s16 x, y, z, pad; } SV_d501;
typedef struct { s32 xy; s32 z; } PZ;
#define DEPTH(p, r) \
    n = r >> 10; \
    p.z = (r >> n) + (n << 9); \
    if ((u32)(p.z - 4) >= 0x7FC) { \
        p.z = -1; \
    }
#define LOAD(A, B) q = (u8 *)S32_AT(A, 0xC8), cnt = A[1] + B[1], s = (u8 *)S32_AT(B, 0xCC)
/* Projects the Potato Bug and the three scratchpad-linked target actors, then draws ribbon segments between
 * valid projected points. Before the event it also draws two vertical segments from the bug's linked model
 * part. */
void f_DrawPotatoBugTargetLinkRibbons(Actor *actor) {
    SV_d501 v;
    PZ p0;
    PZ p1;
    s32 i;
    s32 r;
    s32 n;
    u8 *m;
    u8 *k;
    u8 *q;
    u8 *s;
    s32 cnt;

    SetRotMatrix(g_ViewMatrix_u8Array);
    SetTransMatrix(g_ViewMatrix_u8Array);
    if (actor->unk68 == 0 && actor->active != 0) {
        v.x = U16_AT(AS_S32(actor->parts[0]), 0x2C) - (rcos(actor->rotY) >> 7);
        v.y = U16_AT(AS_S32(actor->parts[0]), 0x30);
        v.z = U16_AT(AS_S32(actor->parts[0]), 0x34) + (rsin(actor->rotY) >> 7);
        r = f_ProjectPointToScreen(&v, &p0);
        DEPTH(p0, r)
        if (p0.z > 0) {
            for (i = 0; i < 2; i++) {
                v.y -= 0x320;
                f_ProjectPointToScreen(&v, &p1);
                f_DrawPotatoBugTargetRibbonSegment(p0.xy, p1.xy, p0.z);
                p0.xy = p1.xy;
            }
        }
    }
    for (i = 0, LOAD(D_1F800240, D_1F800248); i < 2; i++, LOAD(D_1F800248, D_1F80024C)) {
        if (cnt != 0) {
            v.x = U16_AT(q, 0x2C);
            v.y = U16_AT(q, 0x30);
            v.z = U16_AT(q, 0x34);
            r = f_ProjectPointToScreen(&v, &p0);
            DEPTH(p0, r)
            v.x = U16_AT(s, 0x2C);
            v.y = U16_AT(s, 0x30);
            v.z = U16_AT(s, 0x34);
            r = f_ProjectPointToScreen(&v, &p1);
            DEPTH(p1, r)
            if (p0.z > 0) {
                f_DrawPotatoBugTargetRibbonSegment(p0.xy, p1.xy, p0.z);
            } else if (p1.z > 0) {
                f_DrawPotatoBugTargetRibbonSegment(p1.xy, p0.xy, p1.z);
            }
        }
    }
}

/* Runs pickup phase 0 for Potato Bug Eats Leaves. On contact it takes camera control, faces and raises the
 * bug, waits through its animation gates, flies it away, restores the camera, and starts event 0x6B. */
void f_BeginPotatoBugEatsLeavesEvent(Actor *actor) {
    u8 *p = actor->linked;
    u8 *q = *(u8 **)(p + 0xC4);
    u16 ang;
    u8 *r;
    u16 v;

    v = U16_AT(q, 8);
    if (S16_AT(q, 8) >= 0x800) {
        ang = v | 0xF000;
    } else {
        ang = v;
    }
    f_KeepPotatoBugOnTiltedLeaf(actor, p, q);
    switch (actor->step) {
    case 0:
        if (actor->hitAngle != 0) {
            D_800BF841 = 1;
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(POS(actor));
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
            actor->radius = 0x8C;
            actor->width = 0x118;
            actor->heightOffset = 0x78;
            actor->height = 0x78;
            actor->velY = 0;
            actor->unk68 = 1;
            actor->step++;
        }
        break;
    case 1:
        f_SetCameraFocusPosition(POS(actor));
        actor->rotZ += 0x80;
        if (actor->rotZ >= (s16)ang) {
            actor->rotZ = ang;
            actor->step++;
        }
    case 2:
        f_SetCameraFocusPosition(POS(actor));
        actor->velY += 0x100;
        if (actor->velY >= 0x1000) {
            actor->velY = 0x1000;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->onGround != 0) {
            actor->unk62 = 1;
            actor->animation = 0;
            actor->speed = 0x800;
            actor->step++;
        }
        break;
    case 3:
        f_SetCameraFocusPosition(POS(actor));
        if (actor->unk0E == 0) {
            actor->unk60 = 1;
            actor->step++;
        }
        break;
    case 4:
        f_SetCameraFocusPosition(POS(actor));
        if (actor->unk0E != 0) {
            actor->step++;
        }
        break;
    case 5:
        f_SetCameraFocusPosition(POS(actor));
        if ((u32)(U8_AT(actor, 0xE) - 1) >= 3) {
            POS_X(actor) += actor->speed * actor->velX;
            POS_Z(actor) += actor->speed * actor->velZ;
            r = actor->parts[0];
            S16_AT(r, 2) -= 4;
            actor->rotX += 0x40;
            if (actor->rotX >= 0x500) {
                actor->rotX = 0x500;
                actor->subState = 1;
                actor->step = 0;
                D_800BF841 = 0;
                f_RestorePreviousCameraMode();
                f_StartEvent(0x6B);
            }
        }
        break;
    }
}

extern u16 g_TombaX_u16_2;
extern u16 g_TombaZ_u16_2;
extern s32 SquareRoot0(s32);
extern s32 f_KeepPotatoBugOnTiltedLeaf(Actor *, u8 *, u8 *);
/* Runs pickup phase 1, the Potato Bug's ordinary movement state machine around its linked target. It selects
 * facing from target yaw, responds to animation gates and proximity, adjusts yaw toward the target, and
 * advances the bug along its current heading. */
void f_UpdatePotatoBugLinkedTargetMovement(Actor *actor)
{
    /* b = the plant, c = its leaf; ang = the slope of the leaf */
    u8 *b = actor->linked;
    u8 *c = PTR_AT(b, 0xC4);
    s16 ang;
    s32 raw;
    s32 sv;
    u8 k;
    s16 dx;
    s16 dz;
    u16 v;


    sv = S16_AT(c, 8);
    raw = U16_AT(c, 8);
    if (sv >= 0x800) {
        ang = raw | 0xF000;
    } else {
        ang = raw;
    }
    POS_Y(actor) += actor->velY << 8;
    f_KeepPotatoBugOnTiltedLeaf(actor, b, c);
    switch (actor->step) {
    case 0: /* walk along the leaf */
        if (actor->animation == 0) {
            actor->rotZ = ang;
        } else {
            actor->rotZ = ang - 0x800;
        }
        /* the end of the leaf: jump off, or turn */
        if (actor->contactSide == 0) {
            actor->unkBF = 1;
            actor->step = 8;
        } else if (actor->contactSide == 1) {
            actor->step = 6;
        } else {
            k = 2;
            if (ang != 0) {
                k = ang > 0;
            }
            if (actor->animation == k) {
                actor->step++;
            }
        }
        /* It waits when Tomba is far. */
        if (!(g_Tomba_appearanceFlags & 0x8200)) {
            dx = g_TombaX_u16_2 - actor->x;
            dz = g_TombaZ_u16_2 - actor->z;
            if (SquareRoot0(dx * dx + dz * dz) < 0x2BD) {
                goto tail;
            }
        }
        actor->step = 9;
        actor->subStep = 0;
        break;
    case 1: /* stop, then turn to the other side */
        if (actor->unk0E != 0) {
            break;
        }
        actor->unk60 = 0;
        S16_AT(actor->parts[0], 0) = 0x8C;
        if (actor->animation == 0) {
            actor->step++;
        } else {
            actor->step = 3;
        }
        break;
    case 2: /* turning one way or the other */
        actor->rotZ -= 0x80;
        if ((s16)ang - 0x800 >= actor->rotZ) {
            actor->rotZ = ang - 0x800;
            actor->animation = 1;
            actor->step = 4;
        }
        break;
    case 3:
        actor->rotZ += 0x80;
        if (actor->rotZ >= (s16)ang) {
            actor->rotZ = ang;
            actor->animation = 0;
            actor->step++;
        }
        break;
    case 4:
        if (actor->unk0E == 0) {
            actor->step++;
        }
        break;
    case 5: /* walk again */
        if (actor->unk0E == 0) {
            break;
        }
        if (actor->animation != 0) {
            actor->speed = -0x800;
        } else {
            actor->speed = 0x800;
        }
        actor->unk60 = 1;
        actor->step = 0;
        break;
    case 6: /* at the lower end: waits until the leaf goes up */
        actor->rotZ = ang - 0x800;
        if (actor->unk0E != 0) {
            break;
        }
        actor->unk60 = 0;
        S16_AT(actor->parts[0], 0) = 0x8C;
        actor->step++;
        break;
    case 7:
        actor->rotZ = ang - 0x800;
        if ((s16)ang > 0) {
            actor->step = 3;
        }
        break;
    case 8: /* at the upper end: when it touches the next plant, the final part */
        actor->rotZ = ang;
        if (actor->contactSide == 0) {
            actor->subState = 2;
            actor->step = 0;
            actor->unk66 = 2;
        } else {
        tail:
            if ((u32)(U8_AT(actor, 0xE) - 1) < 3) {
                break;
            }
        }
        POS_X(actor) += actor->speed * actor->velX;
        POS_Z(actor) += actor->speed * actor->velZ;
        break;
    case 9: /* waiting for Tomba */
        if (actor->animation == 0) {
            actor->rotZ = ang;
        } else {
            actor->rotZ = ang - 0x800;
        }
        switch (actor->subStep) {
        case 0:
            if (actor->unk0E != 0) {
                break;
            }
            actor->unk60 = 0;
            S16_AT(actor->parts[0], 0) = 0x8C;
            actor->subStep++;
            break;
        case 1:
            if (g_Tomba_appearanceFlags & 0x8200) {
                break;
            }
            dx = g_TombaX_u16_2 - actor->x;
            dz = g_TombaZ_u16_2 - actor->z;
            if (SquareRoot0(dx * dx + dz * dz) < 0x2BD) {
                actor->subStep++;
            }
            break;
        case 2:
            if (actor->unk0E != 0) {
                break;
            }
            actor->unk60 = 1;
            actor->step = 0;
            break;
        }
        break;
    }
}

s32 f_StepPotatoBugYawTowardTarget(Actor *p, s32 a1, s32 step);
/* Runs pickup phase 2, the event-completion choreography. It interpolates the bug between the three linked
 * leaf/plant targets, animates its model through eating passes, handles the camera-controlled final approach,
 * restores the forest anchor, and completes event 0x6B. */
void f_RunPotatoBugLeafEatingCompletionSequence(Actor *actor)
{
    /* q = the plant it is on, t = its leaf; the bug goes over the three plants one after another */
    u8 *q = actor->linked;
    u8 *t = PTR_AT(q + (actor->unk66 << 2), 0xC0);
    s32 done = 0;
    s16 dx, dy, dz;
    u8 *u;
    s16 ang;
    s32 px, py, pz, ty, tz;

    /* u8_E - 1 >= 3: only in the frames of its step in which it moves */
    switch (actor->step) {
    case 0: /* to the leaf */
        actor->flags = 2;
        actor->timer = 0x10;
        S16_AT(actor, 0x7A) = AS_U16(actor->x);
        actor->unk7C = U16_AT(actor, 0x32);
        actor->unk7E = AS_U16(actor->z);
        actor->step++;
        break;
    case 1: {
        dx = U16_AT(actor, 0x7A) - U16_AT(t, 0x2C);
        dy = AS_U16(actor->unk7C) - U16_AT(t, 0x30);
        dz = AS_U16(actor->unk7E) - U16_AT(t, 0x34);
        if ((u32)(U8_AT(actor, 0xE) - 1) >= 3) {
            if (actor->timer != 0) {
                actor->timer--;
            }
            actor->rotX -= 0x10;
            if (actor->rotX <= 0x400) {
                actor->rotX = 0x400;
            }
            done = f_StepPotatoBugYawTowardTarget(actor, 0, 0x40);
            if (actor->timer == 0 && done != 0) {
                /* which plant is next */
                if (actor->linked == D_1F800240) {
                    actor->unk14 = D_1F800248;
                    actor->step++;
                } else if (actor->linked == D_1F800248) {
                    actor->unk14 = D_1F80024C;
                    actor->step++;
                } else {
                    actor->step = 5;
                }
            }
        }
        px = dx * actor->timer;
        py = dy * actor->timer;
        pz = dz * actor->timer;
        actor->x = U16_AT(t, 0x2C) + (px >> 4);
        S16_AT(actor, 0x32) = U16_AT(t, 0x30) + (py >> 4);
        actor->z = U16_AT(t, 0x34) + (pz >> 4);
        break;
    }
    case 2: /* turn on the leaf */
        actor->x = U16_AT(t, 0x2C);
        S16_AT(actor, 0x32) = U16_AT(t, 0x30);
        actor->z = U16_AT(t, 0x34);
        if ((u32)(U8_AT(actor, 0xE) - 1) >= 3) {
            actor->rotY -= 0x40;
            if (actor->rotY <= 0x200) {
                s16 v;
                actor->rotY = 0x200;
                v = S16_AT(actor->parts[0], 2);
                actor->step++;
                actor->subStep = 0;
                actor->timer = 0x40;
                actor->unk64 = 0;
                actor->unk50 = v >> 3;
            }
        }
        break;
    case 3: {
        /* to the next plant, looking the way it goes */
        u = PTR_AT(actor->unk14, 0xCC);
        dx = U16_AT(t, 0x2C) - U16_AT(u, 0x2C);
        dy = U16_AT(t, 0x30) - U16_AT(u, 0x30);
        dz = U16_AT(t, 0x34) - U16_AT(u, 0x34);
        ang = ratan2(-dy, dz);
        if ((u32)(U8_AT(actor, 0xE) - 1) >= 3) {
            if (actor->timer != 0) {
                actor->timer--;
            }
            /* it comes off the leaf, straightens up, walks, and climbs on the other one */
            switch (actor->subStep) {
            case 0:
                U16_AT(actor->parts[0], 2) -= AS_U16(actor->unk50);
                actor->rotY += 0x40;
                if (actor->rotY >= 0x400) {
                    actor->rotY = 0x400;
                    S16_AT(actor->parts[0], 2) = 0;
                    actor->unk4E = actor->rotX >> 3;
                    actor->subStep++;
                }
                break;
            case 1:
                actor->rotX -= AS_U16(actor->unk4E);
                if (actor->rotX <= 0) {
                    actor->rotX = 0;
                    actor->subStep++;
                }
                break;
            case 2:
                if (actor->timer < 0x10) {
                    done = 1;
                    actor->unk64 = 0;
                    actor->subStep += done;
                }
                break;
            case 3:
                done = 1;
                actor->rotX += AS_U16(actor->unk4E);
                if (actor->rotX >= 0x400) {
                    actor->rotX = 0x400;
                    actor->subStep += done;
                }
                break;
            case 4:
                done = 1;
                U16_AT(actor->parts[0], 2) += AS_U16(actor->unk50);
                actor->rotY += 0x40;
                if (actor->rotY >= 0x600) {
                    actor->rotY = 0x600;
                    S16_AT(actor->parts[0], 2) = -0x50;
                    actor->subStep += done;
                }
                break;
            case 5:
                done = 2;
                break;
            }
            /* facing the way */
            if (done == 0) {
                if (actor->unk64 == 0) {
                    if (f_StepPotatoBugYawTowardTarget(actor, ang, 0x40) != 0) {
                        actor->unk64 = 1;
                    }
                }
            } else {
                /* facing the leaf */
                s32 sv, raw;
                t = PTR_AT(actor->unk14, 0xC4);
                sv = S16_AT(t, 8);
                raw = U16_AT(t, 8);
                if (sv >= 0x800) {
                    ang = raw | 0xF000;
                } else {
                    ang = raw;
                }
                if (f_StepPotatoBugYawTowardTarget(actor, ang, 0x40) != 0 && done == 2) {
                    if (actor->linked == D_1F800240) {
                        AS_PTR(actor->linked) = D_1F800248;
                    } else {
                        AS_PTR(actor->linked) = D_1F80024C;
                    }
                    actor->unk66 = 3;
                    actor->timer2 = 0x20;
                    actor->subStep = 0;
                    actor->step++;
                }
            }
        }
        /* between both by the time left */
        if (actor->unk64 != 0) {
            actor->rotZ = ang;
        }
        px = dx * actor->timer;
        py = dy * actor->timer;
        pz = dz * actor->timer;
        actor->x = U16_AT(u, 0x2C) + (px >> 6);
        S16_AT(actor, 0x32) = U16_AT(u, 0x30) + (py >> 6);
        actor->z = U16_AT(u, 0x34) + (pz >> 6);
        break;
    }
    case 4: {
        /* onto the end of the leaf */
        s32 oy, oz, r, sw;
        s16 x, y, z;
        u = PTR_AT(q, 0xC4);
        oy = -(rsin(S16_AT(u, 8)) * 580) >> 12;
        r = -(rcos(S16_AT(u, 8)) * 540) >> 12;
        oz = (rsin(S16_AT(u, 0xA)) * (s16)r) >> 12;
        S16_AT(actor, 0x7A) = U16_AT(u, 0x2C) + (-(rcos(S16_AT(u, 0xA)) * (s16)r) >> 12);
        actor->unk7C = U16_AT(u, 0x30) + oy;
        actor->unk7E = U16_AT(u, 0x34) + oz;
        dx = U16_AT(t, 0x2C) - U16_AT(actor, 0x7A);
        dy = U16_AT(t, 0x30) - AS_U16(actor->unk7C);
        dz = U16_AT(t, 0x34) - AS_U16(actor->unk7E);
        if ((u32)(U8_AT(actor, 0xE) - 1) >= 3) {
            if (actor->timer2 != 0) {
                actor->timer2--;
            }
            sw = actor->subStep;
            switch (sw) {
            case 0:
                actor->rotX += 0x40;
                if (actor->rotX >= 0x500) {
                    actor->rotX = 0x500;
                    done = 1;
                }
                {
                s16 v, lim;
                v = AS_U16(actor->rotY) + 0x40;
                lim = U16_AT(u, 0xA) + 0x800;
                actor->rotY = v;
                if (v >= lim) {
                    actor->rotY = lim;
                    if (done != 0) {
                        actor->unkBF = 0;
                        actor->subStep++;
                    }
                }
                }
                break;
            case 1:
                /* It pushes itself off: normal movement again. */
                if (actor->timer2 == 0) {
                    actor->velX = rcos(S16_AT(u, 0xA) + 0x800) >> 4;
                    actor->velZ = -rsin(S16_AT(u, 0xA) + 0x800) >> 4;
                    actor->velY = 0x1000;
                    actor->animation = 0;
                    actor->speed = 0x800;
                    actor->subState = sw;
                    actor->step = 0;
                }
                break;
            }
        }
        px = dx * actor->timer2;
        py = dy * actor->timer2;
        pz = dz * actor->timer2;
        actor->x = U16_AT(actor, 0x7A) + (px >> 5);
        S16_AT(actor, 0x32) = AS_U16(actor->unk7C) + (py >> 5);
        actor->z = AS_U16(actor->unk7E) + (pz >> 5);
        break;
    }
    case 5: /* the last plant: when Tomba is near, the final scene */
        S16_AT(actor, 0x32) = U16_AT(t, 0x30);
        if (g_Tomba_appearanceFlags & 0x8200) {
            break;
        }
        {
            s32 ex = (s16)(g_TombaX_s8Array - AS_U16(actor->x));
            s32 ez = (s16)(g_TombaZ_s8Array - AS_U16(actor->z));
            if (SquareRoot0(ex * ex + ez * ez) >= 0x191) {
                break;
            }
        }
        D_800BF841 = 1;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(POS(actor));
        actor->unk14 = 0;
        actor->unk52 = (0x4B1A - *(s32 *)(t + 0x34)) / 16;
        actor->subStep = 0;
        actor->step++;
    case 6: /* to the ground, with the camera on it */
        f_SetCameraFocusPosition(POS(actor));
        S16_AT(actor, 0x32) += 0x10;
        if (S16_AT(actor, 0x32) >= -0xD98) {
            S16_AT(actor, 0x32) = -0xD98;
        }
        switch (actor->subStep) {
        case 0:
            U16_AT(actor->parts[0], 2) += 5;
            actor->z += AS_U16(actor->unk52);
            if (S16_AT(actor->parts[0], 2) >= 0) {
                done++;
                S16_AT(actor->parts[0], 2) = 0;
                actor->z = 0x4B1A;
            }
            actor->rotX -= 0x40;
            if (actor->rotX <= 0) {
                actor->rotX = 0;
                done++;
            }
            if (done == 2) {
                actor->subStep++;
            }
            break;
        case 1:
            actor->rotY -= 0x40;
            if (actor->rotY <= 0x400) {
                actor->rotY = 0x400;
                actor->subStep++;
            }
            break;
        case 2:
            if (S16_AT(actor, 0x32) == -0xD98) {
                f_PlaySoundEffect(0x1C, 0, 0);
                actor->subStep++;
            }
            break;
        case 3: /* on the ground: the event is finished */
            if (actor->unk0E == 0) {
                s16 yy = -0xD98;
                actor->x = 0x2380;
                AS_PTR(actor->linked) = 0;
                S16_AT(actor, 0x32) = yy;
                actor->z = 0x4B1A;
                S16_AT(actor->parts[0], 0) = 0x8C;
                f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
                S16_AT(actor, 0x32) = yy;
                actor->unk60 = 0;
                actor->flags = 1;
                actor->subState = 3;
                actor->step = 0;
                D_800BF841 = 0;
                f_RestorePreviousCameraMode();
                f_UpdateCameraFollowTomba();
                f_UpdateEvent(0x6B);
            }
            break;
        }
        break;
    }
}

extern u8 D_800BF9CD;
extern u8 D_8014835C[];
extern u8 D_80148368[];
/* Runs pickup phase 4 across PotatoBugProgress and area-transition handshakes. It times animation gates,
 * interpolates the camera, repositions and orbits the bug around Tomba, and returns it to either the ordinary
 * settle phase or the post-event phase. */
void f_RunPotatoBugScriptedTravelSequence(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *cam = g_CameraState_u8Array;

    /* u8_E = the frame of its step; it only advances in some of them */
    switch (a[6]) {
    case 0: /* It starts walking in the interior. */
        if (S16_AT(a, 0xE) != 0) {
            break;
        }
        D_800BF9D3 = 1;
        S16_AT(a, 0x60) = 1;
        a[6]++;
    case 1:
        if (S16_AT(a, 0xE) == 0) {
            break;
        }
        S16_AT(a, 0x40) = 3;
        a[7] = 0;
        a[6]++;
    case 2:
        if ((u32)(a[0xE] - 1) < 3) {
            break;
        }
        S16_AT(a, 0x36) -= 8;
        /* three steps in place */
        switch (a[7]) {
        case 0:
            if (S16_AT(a, 0xE) != 0) {
                break;
            }
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
            } else {
                a[7]++;
            }
            break;
        case 1:
            if (S16_AT(a, 0xE) != 0) {
                a[7] = 0;
            }
            break;
        }
        break;
    case 3: /* the camera goes to the leaf */
        f_SetCameraMode(7);
        f_SetCameraFocusPosition(D_1F8000DC);
        f_StartCameraTransformInterpolation(cam, D_8014835C, 0x1E);
        a[6]++;
    case 4: /* walk to it; how far depends on a bit of the quest */
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            S16_AT(a, 0x36) = 0x3CF0;
            if (D_800BF9CD & 1) {
                S16_AT(a, 0x40) = 0x3C28;
            } else {
                S16_AT(a, 0x40) = 0x3AB6;
            }
            a[6]++;
        }
        if ((u32)(a[0xE] - 1) >= 3) {
            S16_AT(a, 0x36) -= 8;
        }
        break;
    case 5:
        if ((u32)(a[0xE] - 1) < 3) {
            break;
        }
        S16_AT(a, 0x36) -= 8;
        if (S16_AT(a, 0x36) <= S16_AT(a, 0x40)) {
            a[6]++;
        }
        break;
    case 6: /* down */
        S16_AT(a, 0x32) += 0x10;
        if (S16_AT(a, 0x32) >= -0xC80) {
            S16_AT(a, 0x32) = -0xC80;
            a[6]++;
        }
        if ((u32)(a[0xE] - 1) >= 3) {
            S16_AT(a, 0x36) -= 8;
        }
        break;
    case 7: /* out of the interior with Tomba */
        if (g_InteriorTransitionGate == 2) {
            a[6]++;
        }
        if ((u32)(a[0xE] - 1) >= 3) {
            S16_AT(a, 0x36) -= 8;
        }
        break;
    case 8:
        if (g_InteriorTransitionGate != 1) {
            break;
        }
        if (D_800BF9D3 == 1) {
            f_SetCameraMode(7);
            f_SetCameraTransform(cam, D_80148368);
        }
        tomba->z -= 0x82;
        S16_AT(a, 0x32) = -0xC80;
        S16_AT(a, 0x36) = 0x36B0;
        S16_AT(a, 0x60) = 0;
        S16_AT(PTR_AT(a, 0xC0), 0) = 0x8C;
        a[6]++;
        break;
    case 9: /* outside */
        if (g_InteriorTransitionGate != 0) {
            break;
        }
        if (D_800BF9D3 != 1) {
            a[5] = 5;
            a[6] = 0;
            break;
        }
        S16_AT(a, 0x50) = 0x40;
        a[6]++;
        break;
    case 10: /* Turn towards him, then go half a circle round him. */
        S16_AT(a, 0x56) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x56) >= 0x800) {
            S16_AT(a, 0x56) = 0x800;
            S16_AT(a, 0x60) = 1;
            S16_AT(a, 0x40) = tomba->z - S16_AT(a, 0x36);
            a[6]++;
        }
        break;
    case 11:
        if ((u32)(a[0xE] - 1) >= 3) {
            S16_AT(a, 0x56) += S16_AT(a, 0x50);
            if (S16_AT(a, 0x56) >= 0x1000) {
                S16_AT(a, 0x56) = 0x1000;
                a[6]++;
            }
        }
        S16_AT(a, 0x2E) = tomba->x + ((rcos(S16_AT(a, 0x56) - 0x400) * S16_AT(a, 0x40)) >> 12);
        S16_AT(a, 0x36) = tomba->z + ((-rsin(S16_AT(a, 0x56) - 0x400) * S16_AT(a, 0x40)) >> 12);
        break;
    case 12: /* turn away */
        S16_AT(a, 0x56) -= S16_AT(a, 0x50);
        if (S16_AT(a, 0x56) <= 0xC00) {
            S16_AT(a, 0x56) = 0xC00;
            a[6]++;
        }
        break;
    case 13: /* walk off, and the camera goes back */
        if ((u32)(a[0xE] - 1) < 3) {
            break;
        }
        S16_AT(a, 0x36) += 8;
        if (S16_AT(a, 0x36) >= 0x3A34) {
            s32 y;
            D_800BF9D3 = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            y = -0xD98;
            S16_AT(a, 0x2E) = 0x2380;
            S16_AT(a, 0x36) = 0x4B1A;
            S16_AT(a, 0x32) = y;
            S16_AT(PTR_AT(a, 0xC0), 0) = 0x8C;
            f_PlaceActorOnTerrainSurface(a, S16_AT(a, 0x86) - S16_AT(a, 0x84), 0, 0);
            a[0] = 1;
            S16_AT(a, 0x32) = y;
            S16_AT(a, 0x60) = 0;
            a[5] = 3;
            a[6] = 0;
        }
        break;
    }
    if (a[6] < 8) {
        tomba->rotZ = -0x100;
    }
}

/* Runs pickup phase 5 through PotatoBugProgress states 3, 4, 10, and 11. It lowers the bug into its scene,
 * emits periodic eating effects and sounds, performs the final orbit around Tomba, then moves it out and
 * destroys the actor. */
void f_RunPotatoBugPostEventDepartureSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    switch (actor->step) {
    case 0:
        if (D_800BF9D3 == 3) {
            AS_U16(actor->unk60) = 1;
            actor->step++;
        }
        break;
    case 1:
        if ((u8)(U8_AT(actor, 0xE) - 1) < 3) {
            break;
        }
        AS_U16(actor->z) -= 8;
        if (AS_S16(actor->z) < 0x35E9) {
            AS_U16(actor->unk60) = 0;
            D_800BF9D3 = 4;
            AS_U16(actor->z) = 0x35E8;
            actor->step++;
        }
        break;
    case 2:
        {
            u16 r = g_FrameCounter_u16 % 46;
            if (r == 10 || r == 45) {
                f_PlaySoundEffect(0x2E, -3, -0x32);
            }
        }
        if (!(g_FrameCounter_u16 & 0x1F)) {
            AS_U16(actor->z) -= 0x96;
            f_SpawnDriftingSprites(POS(actor), 1);
            AS_U16(actor->z) += 0x96;
        }
        if (D_800BF9D3 == 7) {
            AS_U16(actor->unk50) = 0x40;
            actor->step++;
        }
        break;
    case 3:
        AS_U16(actor->rotY) += AS_U16(actor->unk50);
        if (AS_S16(actor->rotY) >= 0xC00) {
            AS_U16(actor->rotY) = 0xC00;
            AS_U16(actor->unk60) = 1;
            actor->step++;
        }
        break;
    case 4:
        AS_U16(actor->z) += 8;
        if (AS_S16(actor->z) >= 0x367E) {
            AS_U16(actor->z) = 0x364C;
            actor->step++;
        }
        break;
    case 5:
        AS_U16(actor->rotY) -= AS_U16(actor->unk50);
        if (AS_S16(actor->rotY) < 0x801) {
            AS_U16(actor->rotY) = 0x800;
            AS_U16(actor->timer) = AS_U16(tomba->z) - AS_U16(actor->z);
            actor->step++;
        }
        break;
    case 6:
        if ((u8)(U8_AT(actor, 0xE) - 1) >= 3) {
            AS_U16(actor->rotY) += AS_U16(actor->unk50);
            if (AS_S16(actor->rotY) >= 0x1000) {
                D_800BF9D3 = 8;
                AS_U16(actor->rotY) = 0x1000;
                actor->step++;
            }
        }
        AS_U16(actor->x) = AS_U16(tomba->x) + ((rcos(AS_S16(actor->rotY) - 0x400) * AS_S16(actor->timer)) >> 12);
        AS_U16(actor->z) = AS_U16(tomba->z) + ((-rsin(AS_S16(actor->rotY) - 0x400) * AS_S16(actor->timer)) >> 12);
        break;
    case 7:
        AS_U16(actor->rotY) -= AS_U16(actor->unk50);
        if (AS_S16(actor->rotY) < 0xC01) {
            AS_U16(actor->rotY) = 0xC00;
            actor->step++;
        }
        break;
    case 8:
        if ((u8)(U8_AT(actor, 0xE) - 1) < 3) {
            break;
        }
        AS_U16(actor->z) += 0x10;
        if (AS_S16(actor->z) >= 0x3872) {
            actor->state = 3;
        }
        break;
    }
}

/* Restores the Potato Bug to its fixed forest anchor, places it on terrain, resets presentation state, and
 * selects pickup phase 3 with a cleared special phase. */
void f_ResetPotatoBugToForestAnchor(Actor *actor)
{
    s16 y = -0xD98;
    actor->x = 0x2380;
    actor->y = y;
    actor->z = 0x4B1A;
    **(s16 **)((u8 *)&actor->parts[0]) = 0x8C;
    f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
    actor->flags = 1;
    actor->y = y;
    actor->unk60 = 0;
    actor->subState = 3;
    actor->step = 0;
}

/* Moves the Potato Bug's Y rotation toward a target by a fixed step without overshooting. Returns true once
 * the target yaw is reached exactly. */
s32 f_StepPotatoBugYawTowardTarget(Actor *actor, s32 a1, s32 step)
{
    s16 target = a1;
    s16 cur = actor->rotZ;

    if (cur == target) {
        return 1;
    }
    if (target < cur) {
        actor->rotZ = cur - step;
        if (target >= actor->rotZ) {
            actor->rotZ = a1;
            return 1;
        }
    } else if (cur < target) {
        actor->rotZ = cur + step;
        if (actor->rotZ >= target) {
            actor->rotZ = a1;
            return 1;
        }
    }
    return 0;
}

/* Runs pickup phase 3 by raising the bug toward its fixed forest height and, once its current animation gate
 * clears, resetting the local animation flag and advancing the phase substate. */
void f_UpdatePotatoBugForestSettlePhase(Actor *actor)
{
    actor->y += 0x10;
    if (actor->y >= -0xD98) {
        actor->y = -0xD98;
    }
    if (actor->step == 0 && actor->unk0E == 0) {
        actor->unk60 = 0;
        actor->step++;
    }
}

extern u8 D_8014D94C[];
void f_UpdateRockCrabPickupDrop(u8 *a) {
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 0) {
            S16_AT(a, 0x4A) = -0x1000;
            S16_AT(a, 0x50) = 0x200;
            a[6]++;
        }
        break;
    case 1:
        a[8] = 1;
        if (S16_AT(a, 0x54) < 0x800) {
            S16_AT(a, 0x54) = (U16_AT(a, 0x54) + 0x100) & 0xFFF;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0) {
            a[6]++;
        }
        break;
    case 2:
        a[8] = 1;
        if (S16_AT(a, 0x54) < 0x800) {
            S16_AT(a, 0x54) = (U16_AT(a, 0x54) + 0x100) & 0xFFF;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84))) != 0) {
            S16_AT(a, 0x40) = 0x96;
            S16_AT(a, 0x80) = 0x8C;
            S16_AT(a, 0x82) = 0x118;
            S16_AT(a, 0x84) = 0x3C;
            a[0x5E] = 1;
            S16_AT(a, 0x86) = 0xC4;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_8014D94C, 1);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[0x5E] = 0;
            a[6]++;
        }
        break;
    case 4:
        a[8] = 1;
        if (S16_AT(a, 0x54) > 0) {
            S16_AT(a, 0x54) = (U16_AT(a, 0x54) + 0x100) & 0xFFF;
        } else {
            S16_AT(a, 0x80) = 0x8C;
            S16_AT(a, 0x82) = 0x118;
            S16_AT(a, 0x84) = 0x88;
            S16_AT(a, 0x86) = 0xC4;
            a[6] = 0;
            f_PlaceActorOnTerrainSurface(a, 0xC4 - S16_AT(a, 0x84), 0, 0);
            f_StartActorSkeletalAnimation(a, D_8014D94C, 0);
        }
        break;
    }
}

extern s8 g_CameraState_mode;
extern s32 D_800E7F5C;
s32 f_UpdateRockCrabPickupInHands(u8 *a) {
    switch (a[6]) {
    case 0:
        if (D_800BFA22 >= 0x15) {
            a[6] = 1;
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(a + 0x2C);
        }
        {
            u8 *e = g_Tomba;
            f_PositionActorFromModelParts(a, 0, *(s32 *)(e + 0xDC), *(s32 *)(e + 0xD0), 0);
        }
        *(s16 *)(a + 0x2E) += 0x32;
        break;
    case 1:
        if (D_800BFA22 >= 0x16) {
            a[6] = 2;
        }
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = 0;
        g_ScratchVectorA.z = 0;
        f_PositionActorFromModelParts(a, 1, D_800E7F5C, 0, &g_ScratchVectorA);
        break;
    case 2:
        if (D_800BFA22 >= 0x17) {
            a[6] = 3;
            *(s16 *)(a + 0x40) = 0xF;
        }
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = 0;
        g_ScratchVectorA.z = -0x32;
        f_PositionActorFromModelParts(a, 1, D_800E7F5C, 0, &g_ScratchVectorA);
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[6] = 0;
            return 1;
        }
        {
            u8 *e = g_Tomba;
            f_PositionActorFromModelParts(a, 0, *(s32 *)(e + 0xDC), *(s32 *)(e + 0xD0), 0);
        }
        break;
    }
    if (a[6] != 0) {
        f_SetCameraFocusPosition(a + 0x2C);
    }
    return 0;
}

s32 f_UpdateRockCrabPickupThrownIntoPlace(u8 *a, u8 *b)
{
    u8 *m;
    s32 t;
    s32 d;
    s32 e;
    s32 x, y, z;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        m = PTR_AT(b, 0xC4);
        x = S32_AT(m, 0x2C);
        d = S16_AT(a, 0x86) - S16_AT(a, 0x84) - 0x1F4;
        y = S32_AT(m, 0x30);
        z = S32_AT(m, 0x34);
        S16_AT(a, 0x40) = 0x1B;
        S16_AT(a, 0x48) = ((x - S16_AT(a, 0x2E)) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x4A) = ((y - d - S16_AT(a, 0x32)) << 8) / S16_AT(a, 0x40);
        e = S16_AT(a, 0x36) - 0x14;
        S16_AT(a, 0x4C) = ((z - e) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x50) = -0x3000;
        S16_AT(a, 0x52) = 0x360;
        break;
    case 1:
        if (S16_AT(a, 0x40) == 0) {
            a[6] = 2;
            S16_AT(a, 0x40) = 0xF;
            U16_AT(a, 0x2E) = U16_AT(PTR_AT(b, 0xC4), 0x2C);
            U16_AT(a, 0x32) = U16_AT(PTR_AT(b, 0xC4), 0x30) - (U16_AT(a, 0x86) - U16_AT(a, 0x84) - 0x1F4);
            U16_AT(a, 0x36) = U16_AT(PTR_AT(b, 0xC4), 0x34) + 0x14;
        } else {
            U16_AT(a, 0x40)--;
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
            t = S16_AT(a, 0x50);
            U16_AT(a, 0x50) += U16_AT(a, 0x52);
            S32_AT(a, 0x30) += t << 8;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            a[6] = 0;
            f_SetCameraFocusPosition(b + 0x2C);
            D_800BFA22 = 0x18;
            return 1;
        }
        break;
    }
    f_SetCameraFocusPosition(a + 0x2C);
    return 0;
}

void f_UpdateRockCrabPickupHandoff(u8 *a) {
    u8 *p;
    u8 *g;
    s32 d;

    g = g_SceneState_u8Array;
    p = (u8 *)S32_AT(g, 0x5C);
    if (g[0xE] == 0) {
        a[4] = 3;
    }
    switch (a[5]) {
    case 0:
        if (g_EventUseRockCrabsForBalance == 0xFF) {
            a[5] = 4;
        } else {
            S16_AT(a, 0x40) = 0xC;
            a[5]++;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
        }
        a[1] = 0;
        break;
    case 2:
        if (f_UpdateRockCrabPickupInHands(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (f_UpdateRockCrabPickupThrownIntoPlace(a, p) != 0) {
            a[5]++;
        }
        break;
    case 4:
        S16_AT(a, 0x2E) = U16_AT(S32_AT(p, 0xC4), 0x2C);
        d = U16_AT(a, 0x86) - U16_AT(a, 0x84) - 0x1F4;
        S16_AT(a, 0x32) = U16_AT(S32_AT(p, 0xC4), 0x30) - d;
        S16_AT(a, 0x36) = U16_AT(S32_AT(p, 0xC4), 0x34) + 0x14;
        break;
    }
}

extern u8 D_80141FF8[];
/* Three-mode Rock Crab item lifecycle. The grabbed-item path starts Use Rock Crabs for Balance (event 0x21),
 * grants item 0x31, and despawns the pickup.\n\nEvent ownership atlas: starts 0x21 Use Rock Crabs for
 * Balance!. */
void f_UpdateRockCrabItemPickupActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    s16 d;
    s32 k;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 6, *(s32 *)(g + 0x50), D_80141FF8) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x54);
        f_StartActorSkeletalAnimation(actor, D_8014D94C, 0);
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x88;
        actor->height = 0xC4;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        switch (actor->subtype) {
        case 0:
            actor->flags = 1;
            actor->hitAngle = 0;
            actor->mirrored = 0;
            f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
            f_ApplyActorOrientationToRotation(actor, 0);
            actor->behaviour = 0;
            break;
        case 1:
            actor->rotY = -0x400;
            break;
        case 2:
            actor->rotY = 0x400;
            break;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        st = g_SceneState_u8Array;
        if (st[1] == 0) {
            switch (actor->subtype) {
            case 0:
                f_UpdateRockCrabPickupDrop(actor);
                actor->hitAngle = 0;
                break;
            case 1:
                st = *(u8 **)(st + 0x5C);
                d = actor->height - actor->heightOffset - 0x1F4;
                actor->y = *(s16 *)(*(u8 **)(st + 0xC8) + 0x30) - d;
                break;
            case 2:
                f_UpdateRockCrabPickupHandoff(actor);
                break;
            }
            if (actor->active == 0) {
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        k = actor->subState;
        if (k == 1) {
            actor->partFrame = 1;
        } else if (k != 0 && k < 4) {
            if (g_Tomba_health != 0) {
                f_StartEvent(0x21);
                f_AddItemWithMessage(0x31, 1);
                f_DespawnGrabbedItem(actor);
            }
            actor->state = 3;
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_SetRockCrabBounds(void *arg0) {
    S16_AT(arg0, 0x80) = 0x8C;
    S16_AT(arg0, 0x82) = 0x118;
    S16_AT(arg0, 0x84) = 0x88;
    S16_AT(arg0, 0x86) = 0xC4;
}

void f_SetRockCrabLowBounds(void *arg0) {
    S16_AT(arg0, 0x80) = 0x8C;
    S16_AT(arg0, 0x82) = 0x118;
    S16_AT(arg0, 0x84) = 0x3C;
    S16_AT(arg0, 0x86) = 0xC4;
}

/* Compact Rock Crab collection helper that starts event 0x21, grants item 0x31 with its native message,
 * despawns the grabbed actor, and marks it retired.\n\nEvent ownership atlas: starts 0x21 Use Rock Crabs for
 * Balance!. */
void f_CollectRockCrabItemPickup(Actor *actor) {
    if (g_Tomba_health != 0) {
        f_StartEvent(0x21);
        f_AddItemWithMessage(0x31, 1);
        f_DespawnGrabbedItem(actor);
    }
    actor->state = 3;
}

typedef struct { u16 x, y, z; } PtE4D0;
extern u8 D_8014D97C[];
extern PtE4D0 *D_80148C2C[];
#define VH(p, o) (*(volatile s16 *)((u8 *)(p) + (o)))
void f_UpdateForestGhostAndRockCrabFlies(u8 *a)
{
    s32 old;
    s32 r;
    u16 *p;
    s32 vx, vy, vz;
    s32 n;

    switch (a[6]) {
    case 0:
        r = rand() & 3;
        old = a[0xBE];
        S16_AT(a, 0x6A) = r;
        p = (u16 *)D_80148C2C[a[3]]; p += r * 3;
        U16_AT(a, 0x64) = *p++;
        U16_AT(a, 0x66) = p[0];
        U16_AT(a, 0x68) = p[1];
        a[0xBE] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(U16_AT(a, 0x68) - U16_AT(a, 0x36)), (s16)(U16_AT(a, 0x64) - U16_AT(a, 0x2E))), S16_AT(a, 0x60), 0);
        if (a[0xBE] != old) {
            S16_AT(a, 0x40) = 0x10;
            a[6]++;
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_ApplyActorOrientationToRotation(a, 0);
        } else {
            U16_AT(a, 0x56) += 0x80;
        }
        break;
    case 2:
        a[6]++;
        f_StartActorSkeletalAnimationBlend(a, D_8014D97C, 1, 4);
        S16_AT(a, 0x40) = 0x2D;
        S16_AT(a, 0x4E) = ((S16_AT(a, 0x64) - S16_AT(a, 0x2E)) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x50) = ((S16_AT(a, 0x66) - S16_AT(a, 0x32)) << 8) / S16_AT(a, 0x40);
        S16_AT(a, 0x52) = ((S16_AT(a, 0x68) - S16_AT(a, 0x36)) << 8) / S16_AT(a, 0x40);
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
        }
        *(s32 *)(a + 0x2C) += S16_AT(a, 0x4E) << 8;
        *(s32 *)(a + 0x30) += S16_AT(a, 0x50) << 8;
        *(s32 *)(a + 0x34) += S16_AT(a, 0x52) << 8;
        break;
    }
}

extern s16 g_TombaY;
void f_UpdateForestGhostAndRockCrabHovers(Actor *actor) {
    s32 *p = (s32 *)((u8 *)&actor->unk6C);
    s32 d;
    u16 y;
    switch (actor->step) {
    case 0:
        actor->step = 1;
        actor->unk50 = 0;
        p[1] = 0;
    case 1:
        y = (u16)g_TombaY;
        if ((u16)(y + 0xA26) < 0x11B) {
            actor->y = y;
            actor->unk50 += 0x40;
            p[1] -= rsin(actor->unk50) * 96;
            POS_Y(actor) += p[1];
        } else {
            actor->unk66 = actor->y;
            actor->unk50 = 0;
            actor->step++;
            p[1] = 0;
        }
        break;
    case 2:
        if ((u16)((u16)g_TombaY + 0xA26) < 0x11B) {
            actor->step = 3;
        } else {
            actor->unk50 += 0x40;
            p[1] -= rsin(actor->unk50) * 96;
            POS_Y(actor) = (actor->unk66 << 16) + p[1];
        }
        break;
    case 3:
        d = g_TombaY - actor->y;
        if ((u16)(d + 0xA) >= 0x15) {
            POS_Y(actor) += d << 13;
        } else {
            actor->step = 0;
            actor->y = (u16)g_TombaY;
        }
        break;
    }
    d = actor->y;
    if (d >= -0x90B) {
        actor->y = -0x90C;
    } else if (d < -0xA26) {
        actor->y = -0xA26;
    }
}

extern s16 *D_80148C38[];
#define PT_136b() pt = D_80148C38[a[3] - 3]; pt += S16_AT(a, 0x40) * 3
void f_UpdateForestGhostAndRockCrabMovement1(u8 *a) {
    s32 x;
    s32 y;
    s32 z;
    s16 *pt;
    s32 r;
    u8 *g;
    u8 *g2;

    if (D_800BFA22 >= 0x29) {
        a[5] = 4;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        if ((u32)(a[3] - 6) < 3) {
            S16_AT(a, 0x40) = 0x3C;
        } else {
            S16_AT(a, 0x40) = 0;
            a[0x5F] = 0;
        }
        S16_AT(a, 0x4E) = 0x20;
        a[6]++;
    case 1:
        PT_136b();
        g = g_SceneState_u8Array;
        x = S16_AT(g, 8) - pt[0];
        y = S16_AT(g, 0xA) + pt[1];
        z = S16_AT(g, 0xC) + pt[2];
        if (a[0x5F] & 1) {
            if (++S16_AT(a, 0x40) >= 0x78) {
                S16_AT(a, 0x40) = 0;
            }
            PT_136b();
            x += S16_AT(g, 8) - pt[0];
            x /= 2;
            y += S16_AT(g, 0xA) + pt[1];
            y /= 2;
            z += S16_AT(g, 0xC) + pt[2];
            z /= 2;
            if (!(S16_AT(a, 0x40) & 7)) {
                S16_AT(a, 0x42) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)x, (s16)z) & 0xFFF;
            }
        }
        a[0x5F]++;
        if (D_800BFA22 >= 0x28) {
            S16_AT(a, 0x4E) = 0x40;
            a[6]++;
        }
        goto setpos;
    case 2:
        PT_136b();
        g2 = g_SceneState_u8Array;
        x = S16_AT(g2, 8) - pt[0];
        y = S16_AT(g2, 0xA) + pt[1];
        z = S16_AT(g2, 0xC) + pt[2];
        if (++S16_AT(a, 0x40) >= 0x78) {
            S16_AT(a, 0x40) = 0;
        }
        if (!(S16_AT(a, 0x40) & 7)) {
            S16_AT(a, 0x42) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)x, (s16)z) & 0xFFF;
        }
    setpos:
        S16_AT(a, 0x2E) = x;
        S16_AT(a, 0x32) = y;
        S16_AT(a, 0x36) = z;
        break;
    }
    S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x42), S16_AT(a, 0x56), S16_AT(a, 0x4E));
    if (a[3] == 3 && !(g_FrameCounter_u16 & 7)) {
        r = rand() % 3;
        if (r == 0) {
            f_PlaySoundEffect(0x8F, -0x14, -0x1E);
        } else if (r == 1) {
            f_PlaySoundEffect(0x8F, -0x10, -0x1E);
        } else {
            f_PlaySoundEffect(0x8F, -0xC, -0x1E);
        }
    }
}

u8 *f_SpawnTreasureHouseGuardQuestActor();
static inline void setmove3(Actor *actor, s32 x, s32 y, s32 z, s16 n) {
    actor->timer = n;
    actor->velX = ((x - actor->x) << 4) / n;
    actor->velY = ((y - actor->y) << 4) / actor->timer;
    actor->velZ = ((z - actor->z) << 4) / actor->timer;
}
void f_UpdateForestGhostAndRockCrabState1_4(u8 *a) {
    Actor *p;
    s16 n;

    switch (a[6]) {
    case 0:
        setmove3(a, 0x3340, -0x23F0, 0x72D8, 0x20);
        a[6] = 1;
        S16_AT(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, 0x3340, 0x72D8) & 0xFFF;
        break;
    case 1:
        *(s32 *)(a + 0x2C) += S16_AT(a, 0x48) << 12;
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 12;
        *(s32 *)(a + 0x34) += S16_AT(a, 0x4C) << 12;
        n = --S16_AT(a, 0x40);
        if (n == 0) {
            if (a[3] == 3) {
                f_PlaySoundEffect(0x94, -0xA, -0x14);
                p = f_SpawnTreasureHouseGuardQuestActor(a, 2);
                p->x = 0x3340;
                p->y = -0x23F0;
                p->z = 0x72D8;
                p->poolFlags |= 0x80;
            }
            a[4] = 3;
        } else if (n == 8) {
            p = f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x32);
            p->poolFlags |= 0x80;
        }
        break;
    }
    if (a[3] == 3 && !(g_FrameCounter_u16 & 7)) {
        f_PlaySoundEffect(0x8F, 0xF, -0x1E);
    }
}

extern u8 D_80142120[];
#define PULSE_F54(a)                                                                                                   \
    f_AdvanceActorAnimationAndStoreCompletion(a);                                                                                                  \
    switch (S16_AT(a, 0x7E)) {                                                                                              \
    case 0:                                                                                                            \
        U16_AT(a, 0xB8) += 0x10;                                                                                           \
        U16_AT(a, 0xBA) += 0x10;                                                                                           \
        U16_AT(a, 0xBC) += 0x10;                                                                                           \
        if (U16_AT(a, 0xB8) >= 0x1200) {                                                                                   \
            S16_AT(a, 0x7E)++;                                                                                              \
        }                                                                                                              \
        break;                                                                                                         \
    case 1:                                                                                                            \
        U16_AT(a, 0xB8) -= 0x10;                                                                                           \
        U16_AT(a, 0xBA) -= 0x10;                                                                                           \
        U16_AT(a, 0xBC) -= 0x10;                                                                                           \
        if (U16_AT(a, 0xB8) <= 0x1000) {                                                                                   \
            S16_AT(a, 0x7E)--;                                                                                              \
        }                                                                                                              \
        break;                                                                                                         \
    }                                                                                                                  \
    f_UpdateActorScaledOffsetModelTransforms(a);
/* Shared multipart lifecycle used by Forest Entrance ghost modes 0-2 and Rock Crab balance modes 3-8,
 * including terrain placement, animation, effects, rendering, and cleanup. */
void f_UpdateForestGhostAndRockCrabActor(Actor *actor)
{
    u8 *s;
    u8 *st;
    Tomba *tomba;
    s32 v;

    switch (actor->state) {
    case 0:
        s = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 7, S32_AT(s, 0x58), D_80142120) != 0) {
            break;
        }
        v = S32_AT(s, 0x5C);
        S16_AT(actor, 0x80) = 0x50;
        actor->width = 0xA0;
        actor->heightOffset = 0x64;
        actor->height = 0xC8;
        actor->tintCode = 1;
        actor->flags = 1;
        actor->behaviour = 0;
        actor->onGround = 0;
        actor->renderMode |= 1;
        AS_S32(actor->resource) = v;
        actor->state++;
        /* the ghosts stand on the ground */
        if (actor->subtype < 3) {
            f_ResolveActorAreaPlanePosition(actor);
            f_ApplyAreaPlaneDirectionToActor(actor);
            {
                u16 x = g_GroundYaw_u16;
                u16 y = g_GroundPitch_u16;
                actor->unk7E = 0;
                actor->unk60 = x;
                actor->unk62 = y;
            }
            f_SpawnDonglinInteriorQuestObjectActorType7(actor);
        }
        actor->unk6A = 0;
        actor->unk64 = AS_U16(actor->x);
        actor->unk66 = AS_U16(actor->y);
        actor->unk68 = AS_U16(actor->z);
        /* the ghost that waits */
        if (actor->subtype == 0) {
            actor->mirrored = 0;
            f_ApplyActorOrientationToRotation(actor, 0);
            f_StartActorSkeletalAnimation(actor, D_8014D97C, 1);
            actor->subState = 1;
        } else if ((u8)(actor->subtype - 1) < 2) {
            /* the other two */
            actor->mirrored = 1;
            f_ApplyActorOrientationToRotation(actor, 0);
            f_StartActorSkeletalAnimation(actor, D_8014D97C, 0);
            actor->subState = 0;
        } else {
            /* the rock crabs of the balance */
            f_StartActorSkeletalAnimation(actor, D_8014D97C, 1);
            actor->subState = 3;
            actor->flags = 2;
        }
        break;
    case 1:
        /* stopped: only moves its colour */
        if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
            if (f_TestAndQueueActorForRender(actor) != 0) {
                PULSE_F54((u8 *)actor)
            }
        }
        /* free */
        switch (actor->subState) {
        case 0:
            f_TestAndQueueActorForRender(actor);
            f_UpdateForestGhostAndRockCrabFlies(actor);
            break;
        case 1:
            f_TestAndQueueActorForRender(actor);
            f_UpdateForestGhostAndRockCrabHovers(actor);
            break;
        case 3:
            actor->active = 1;
            f_UpdateForestGhostAndRockCrabMovement1(actor);
            break;
        case 4:
            actor->active = 1;
            f_UpdateForestGhostAndRockCrabState1_4(actor);
            break;
        }
        if (actor->active != 0) {
            PULSE_F54((u8 *)actor)
        }
        break;
    case 2: /* what Tomba has done to it */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* a hit that does nothing: back in 16 frames */
        case 5:
        case 6:
        case 8:
            switch (actor->step) {
            case 0:
                actor->step++;
                actor->flags = 1;
                if (actor->subtype == 0) {
                    actor->timer = 0;
                } else {
                    actor->timer = 0x10;
                    f_StartActorSkeletalAnimation(actor, D_8014D97C, 2);
                }
            case 1:
                actor->timer--;
                if (actor->timer == -1) {
                    actor->state = 1;
                    if (actor->subtype == 0) {
                        actor->subState = 1;
                    } else {
                        actor->subState = 0;
                        f_StartActorSkeletalAnimation(actor, D_8014D97C, 1);
                    }
                    actor->step = 0;
                }
                break;
            }
            break;
        case 4: /* the right hit: message, and it can be caught from now on */
        case 7:
            switch (actor->step) {
            case 0:
                actor->step++;
                if (actor->behaviour == 0) {
                    actor->renderMode &= 0xFE;
                    f_QueueResourceMessage(0x3C, 0x41);
                    actor->behaviour = 1;
                    f_PlaySoundEffect(0x91, 0, 0);
                }
                actor->flags = 1;
                if (actor->subtype == 0) {
                    actor->timer = 0;
                } else {
                    actor->timer = 0x10;
                    f_StartActorSkeletalAnimation(actor, D_8014D97C, 2);
                }
            case 1:
                actor->timer--;
                if (actor->timer == -1) {
                    actor->state = 1;
                    if (actor->subtype == 0) {
                        actor->subState = 1;
                    } else {
                        actor->subState = 0;
                        f_StartActorSkeletalAnimation(actor, D_8014D97C, 1);
                    }
                    actor->step = 0;
                }
                break;
            }
            break;
        case 1: /* grabbed */
            switch (actor->step) {
            case 0:
                actor->step = 1;
                f_StartActorSkeletalAnimation(actor, D_8014D97C, 3);
                f_PlaySoundEffect(0x95, 0, 0);
                break;
            case 1:
                break;
            case 2:
                if (g_TombaX < 0x4930) {
                    tomba = g_Tomba;
                    tomba->x = 0x4930;
                    tomba->z = 0x27B0;
                }
                break;
            }
            break;
        case 2: /* thrown */
            actor->subState = 3;
            break;
        case 3: /* It falls: with Tomba alive the ghost is caught and will be in the interior. */
            if (g_Tomba_health == 0) {
                actor->flags = 2;
                actor->state = 3;
                f_SpawnTransientEffectAtFixedPosition(0x706, POS(actor), -0x20);
            } else {
                actor->flags = 2;
                actor->state = 3;
                f_SpawnCapturedForestGhostQuestActor(actor, actor->subtype);
                st = (u8 *)&g_GameState;
                st[0x1A4] |= 1 << actor->subtype;
                f_SpawnTransientEffectAtFixedPosition(0x706, POS(actor), -0x20);
            }
            break;
        }
        if (actor->active != 0) {
            PULSE_F54((u8 *)actor)
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateForestGhostAppear(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        if (a[0x5E] == 0) {
            a[0xD] &= 0xFE;
            f_QueueResourceMessage(0x3C, 0x41);
            a[0x5E] = 1;
            f_PlaySoundEffect(0x91, 0, 0);
        }
        a[0] = 1;
        if (a[3] == 0) {
            S16_AT(a, 0x40) = 0;
        } else {
            S16_AT(a, 0x40) = 0x10;
            f_StartActorSkeletalAnimation(a, D_8014D97C, 2);
        }
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[4] = 1;
            if (a[3] == 0) {
                a[5] = 1;
            } else {
                a[5] = 0;
                f_StartActorSkeletalAnimation(a, D_8014D97C, 1);
            }
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateForestGhostBlocksWay(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_StartActorSkeletalAnimation(actor, D_8014D97C, 3);
        f_PlaySoundEffect(0x95, 0, 0);
        break;
    case 1:
        break;
    case 2:
        if (g_TombaX < 0x4930) {
            Tomba *tomba = g_Tomba;
            tomba->x = 0x4930;
            tomba->z = 0x27B0;
        }
        break;
    }
}

void f_CaptureForestGhost(Actor *actor)
{
    if (g_Tomba_health == 0) {
        actor->flags = 2;
        actor->state = 3;
        f_SpawnTransientEffectAtFixedPosition(0x706, POS(actor), -0x20);
    } else {
        actor->flags = 2;
        actor->state = 3;
        f_SpawnCapturedForestGhostQuestActor(actor, actor->subtype);
        g_GameState.pad1[0x1A3] |= 1 << actor->subtype;
        f_SpawnTransientEffectAtFixedPosition(0x706, POS(actor), -0x20);
    }
}

void f_UpdateForestGhostReappear(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        a[0] = 1;
        if (a[3] == 0) {
            S16_AT(a, 0x40) = 0;
        } else {
            S16_AT(a, 0x40) = 0x10;
            f_StartActorSkeletalAnimation(a, D_8014D97C, 2);
        }
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[4] = 1;
            if (a[3] == 0) {
                a[5] = 1;
            } else {
                a[5] = 0;
                f_StartActorSkeletalAnimation(a, D_8014D97C, 1);
            }
            a[6] = 0;
        }
        break;
    }
}

extern s32 g_FileTable_s32Array[];
extern u8 D_80142258[];
extern u8 D_8014DA1C[];
u8 *f_SpawnKomaPigForestHandsActor(Actor *a0);
void f_InitializeKomaPigForestActor(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (f_InitializeMultiPartActorModel(actor, 4, g_FileTable_s32Array[0x18], D_80142258) != 0) {
            break;
        }
        {
            s32 r = g_FileTable_s32Array[0x19];
            u16 x = actor->x;
            u16 y = actor->y;
            u16 z = actor->z;

            S32_AT(actor, 0x7C) = (s32)D_8014DA1C;
            AS_S32(actor->resource) = r;
            actor->scriptArg1 = x;
            actor->scriptArg2 = y;
            actor->unk6A = z;
        }
    case 1:
        actor->zone = 0;
        actor->x = actor->scriptArg1;
        actor->y = actor->scriptArg2;
        actor->z = actor->unk6A;
        f_UpdateActorScaledOffsetModelTransforms(actor);
        f_SetActorAnimation(actor, 0, 0);
        actor->flags = 2;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0xA0;
        actor->height = 0x100;
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        actor->unk62 = 0;
        actor->rotX = 0;
        f_ApplyActorOrientationToRotation(actor, 1);
        actor->contactSide = 0;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->unkBF = 0;
        if ((AS_S32(actor->linked) = f_SpawnKomaPigForestHandsActor(actor)) != 0) {
            actor->subState = 5;
            actor->subStep = 0;
            actor->step = 0;
            actor->state = 1;
        }
        break;
    }
}

extern u8 D_80148C50[];
extern u8 D_80148C60[];
extern u8 D_80148C70[];
static inline u8 Pick8012FAF0(u8 *t)
{
    return t[rand() & 0xF];
}
s32 f_PickForestPigNextAction(Actor *actor)
{
    s32 n = f_QuantizeActorDistanceToPoint(actor, g_Tomba_x_u8Array, 1);
    u8 r;
    s32 f;

    if (n < 3) {
        r = Pick8012FAF0(D_80148C50);
    } else if (n < 6) {
        r = Pick8012FAF0(D_80148C60);
    } else {
        r = Pick8012FAF0(D_80148C70);
    }
    f = g_Tomba_appearanceFlags & 0x8200;
    if (!(actor->subtype & 0x80)) {
        if (g_TombaZone_s8Array >= 4) {
            f |= 1;
        }
    } else {
        if (g_TombaZone_s8Array != 0xE) {
            f |= 1;
        }
    }
    if (f) {
        switch (r) {
        case 3:
            r = 2;
            break;
        case 1:
            r = 0;
            break;
        }
    }
    return r;
}

s32 f_QuantizeActorDistanceToPoint();
void f_TestTombaSideOfActor(Actor *p);
static inline s32 Turn_FBF0(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->unk60 = g_GroundYaw;
        actor->unk62 = 0;
        actor->rotZ = 0;
        if (actor->mirrored == 0) {
            actor->unk64 = actor->unk60 + 0x7F8;
        } else {
            actor->unk64 = actor->unk60 + 8;
        }
        actor->unk64 &= 0xFFF;
        actor->subStep++;
    case 1:
        if (f_StepAngleTowardTarget((u8 *)&actor->rotY, actor->unk64, 0x80) != 0) {
            actor->rotY = actor->unk64;
            actor->unk64 = -1;
            actor->mirrored = 1 - actor->mirrored;
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateKomaPigForestLooksAround(u8 *a)
{
    s32 r;
    s32 k;

    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 1, 4);
        S16_AT(a, 0x62) = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x40) = (rand() & 0x1F) + 0xF;
        a[6]++;
    case 1:
        if (a[1] != 0) {
            if (f_QuantizeActorDistanceToPoint(a, g_Tomba_x_u8Array, 1) < 2) {
                S16_AT(a, 0x40) = 0;
            }
            if (--S16_AT(a, 0x40) < 0) {
                r = f_PickForestPigNextAction(a);
                k = r & 0xFF;
                switch (k) {
                case 0:
                case 1:
                case 2:
                    a[6] = 0;
                    a[5] = r;
                    break;
                case 3:
                    a[6] = 0;
                    if (((s32 (*)())f_TestTombaSideOfActor)(a) == a[0xBE]) {
                        a[5] = k;
                    } else {
                        a[5] = 1;
                    }
                    break;
                default:
                    a[7] = 0;
                    a[6]++;
                    break;
                }
            }
        } else {
            a[5] = 6;
            a[6] = 0;
        }
        break;
    case 2:
        if (Turn_FBF0(a)) {
            S16_AT(a, 0x40) = (rand() & 0x1F) + 0xF;
            a[6]--;
        }
        break;
    }
    U16_AT(a, 0x42) += 0x1F;
    U16_AT(a, 0x32) += rsin(S16_AT(a, 0x42)) >> 10;
}

static inline void ProbeE60(Actor *actor)
{
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    if (actor->onGround == 0) {
        actor->contactSide = f_ProbeActorTerrainAlongFacing(actor, 0, 0xC0);
        if (actor->contactSide != 0) {
            actor->onGround = 4;
            if (actor->contactSide == 2) {
                return;
            }
            actor->contactSide = 0;
        }
        actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, 0x60) != 0;
        actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, -0xA0) != 0;
        actor->onGround |= f_SnapActorToTerrainAlongFacing(actor, 0, -0x140) != 0 ? 2 : 0;
    }
}
static inline s32 TurnE60(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->unk60 = g_GroundYaw_u16;
        actor->unk62 = 0;
        actor->rotZ = 0;
        if (actor->mirrored == 0) {
            actor->unk64 = actor->unk60 + 0x7F8;
        } else {
            actor->unk64 = actor->unk60 + 8;
        }
        actor->unk64 &= 0xFFF;
        actor->subStep++;
    case 1:
        if (f_StepAngleTowardTarget((u8 *)&actor->rotY, actor->unk64, 0x80) != 0) {
            actor->rotY = actor->unk64;
            actor->unk64 = -1;
            actor->mirrored = 1 - actor->mirrored;
            return 1;
        }
        break;
    }
    return 0;
}
/* The forest Koma Pig chases Tomba through the air; when it is near it can throw its hands (subState 3). */
void f_UpdateKomaPigForestState1_1(Actor *actor)
{
    s32 sh;
    s16 ang;
    s32 n;
    s32 r;
    s32 k;

    switch (actor->step) {
    case 0: /* aim at him */
        f_SetActorAnimationIfChanged(actor, 0, 4);
        {
            Tomba *tomba = g_Tomba;
            if (AS_S16(tomba->appearanceFlags) & 0x8200) {
                actor->speed = 0;
                actor->subState = 0;
                return;
            }
            actor->unk66 = f_CalculatePitchToPoint(actor, POS(tomba));
        }
        actor->speed = 0x400;
        actor->step++;
    case 1: /* fly, faster when it goes straight */
        ang = f_CalculatePitchToPoint(actor, g_Tomba_x_u8Array);
        n = (g_FrameCounter_u16 + (actor->subtype & 0xF) * 24) & 0x3F;
        if (((s32 (*)())f_TestTombaSideOfActor)(actor) == actor->mirrored) {
            f_StepAngleTowardTarget((u8 *)&actor->unk66, ang, 0x20);
            if (__builtin_abs(actor->unk66 - ang) < 0xC9) {
                actor->speed += 0x38;
                if (actor->speed > 0xC00) {
                    actor->speed = 0xC00;
                }
            } else {
                actor->speed -= 0x38;
                if (actor->speed < 0x400) {
                    actor->speed = 0x400;
                }
            }
            /* every 64 frames: too far, stop; near, maybe throw */
            if (n == 0) {
                r = f_QuantizeActorDistanceToPoint(actor, g_Tomba_x_u8Array, 1);
                if (r >= 6) {
                    actor->speed = 0;
                    actor->step = 0;
                    actor->subState = 0;
                    return;
                }
                if (r < 4) {
                    if (rand() & 3) {
                        actor->step = 2;
                        actor->subStep = 3;
                        return;
                    }
                }
            }
        } else {
            /* He is behind it: brake. */
            actor->speed -= 0xA0;
            if (actor->speed <= 0) {
                actor->speed = 0;
                actor->subStep = 0;
                actor->step = 3;
                return;
            }
        }
        f_MoveActorAlongPitchedVelocity(actor, actor->unk66, actor->speed >> 8);
        ProbeE60(actor);
        f_ApplyActorOrientationToRotation(actor, 0);
        actor->rotZ = actor->unk62 = (s16)AS_U16(actor->speed) >> 4;
        /* ground or wall: fly about, or turn */
        if ((n == 0 && actor->onGround != 0) || actor->contactSide != 0) {
            actor->speed = 0;
            if (actor->onGround != 7) {
                actor->step = 0;
                actor->subState = 2;
            } else {
                actor->unk62 = 0;
                actor->rotZ = 0;
                actor->subStep = 0;
                actor->step = 3;
            }
        }
        break;
    case 2: /* brake, then the next thing */
        actor->speed -= 0x140;
        if (actor->speed <= 0) {
            actor->speed = 0;
            actor->step = 0;
            actor->subState = actor->subStep;
        }
        f_MoveActorAlongPitchedVelocity(actor, actor->unk66, actor->speed >> 8);
        ProbeE60(actor);
        f_ApplyActorOrientationToRotation(actor, 0);
        actor->rotZ = actor->unk62 = (s16)AS_U16(actor->speed) >> 4;
        break;
    case 3: /* turn round, then choose */
        if (TurnE60(actor)) {
            if (((s32 (*)())f_TestTombaSideOfActor)(actor) != actor->mirrored) {
                k = 0;
            } else {
                k = f_PickForestPigNextAction(actor);
                if (((k & 0xFF) == 2 || (k & 0xFF) == 0xFF) && !(g_Tomba_appearanceFlags & 0x8200)) {
                    k = 1;
                }
            }
            actor->step = 0;
            actor->subState = k;
        }
        break;
    }
    sh = 8;
    /* It goes up and down a little. */
    if ((AS_U16(actor->unk66) >= 0xB00 && AS_U16(actor->unk66) <= 0xD00) || (AS_U16(actor->unk66) >= 0x100 && AS_U16(actor->unk66) <= 0x500)) {
        sh = 0xA;
    }
    actor->timer2 += 0x1F;
    actor->y += rsin(actor->timer2) >> sh;
}

static inline void Probe468(Actor *actor)
{
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    if (actor->onGround == 0) {
        actor->contactSide = f_ProbeActorTerrainAlongFacing(actor, 0, 0xC0);
        if (actor->contactSide != 0) {
            actor->onGround = 4;
            if (actor->contactSide == 2) {
                return;
            }
            actor->contactSide = 0;
        }
        actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, 0x60) != 0;
        actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, -0xA0) != 0;
        actor->onGround |= f_SnapActorToTerrainAlongFacing(actor, 0, -0x140) != 0 ? 2 : 0;
    }
}
static inline s32 Turn468(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->unk60 = g_GroundYaw_u16;
        actor->unk62 = 0;
        actor->rotZ = 0;
        if (actor->mirrored == 0) {
            actor->unk64 = actor->unk60 + 0x7F8;
        } else {
            actor->unk64 = actor->unk60 + 8;
        }
        actor->unk64 &= 0xFFF;
        actor->subStep++;
    case 1:
        if (f_StepAngleTowardTarget((u8 *)&actor->rotY, actor->unk64, 0x80) != 0) {
            actor->rotY = actor->unk64;
            actor->unk64 = -1;
            actor->mirrored = 1 - actor->mirrored;
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateKomaPigForestFlies(u8 *a)
{
    s32 t;
    s32 sh;
    s16 n;

    switch (a[6]) {
    case 0:
        Probe468(a);
        if (a[0x29] == 0) {
            S16_AT(a, 0x66) = (rand() & 7) << 9;
            if ((rand() & 3) != 0 && (S16_AT(a, 0x66) & 0x3FF) != 0) {
                if (rand() & 0x80) {
                    S16_AT(a, 0x66) += 0x200;
                } else {
                    S16_AT(a, 0x66) -= 0x200;
                }
            }
        } else {
            switch (a[0x29]) {
            case 2:
            case 3:
                S16_AT(a, 0x66) = 0x400;
                break;
            case 1:
            case 6:
            case 7:
                if (a[0xBE] != 0) {
                    S16_AT(a, 0x66) = 0;
                } else {
                    S16_AT(a, 0x66) = 0x800;
                }
                break;
            default:
                S16_AT(a, 0x66) = 0xC00;
                break;
            }
        }
        S16_AT(a, 0x40) = (rand() & 0x3F) + 0x14;
        S16_AT(a, 0x44) = 0x400;
        if (f_TestWrappedAngleSide((s16)(S16_AT(a, 0x66) + S16_AT(a, 0x60)), S16_AT(a, 0x56), 0) != 0) {
            a[7] = 0;
            a[6] = 3;
        } else {
            a[6]++;
        }
        break;
    case 1:
        S16_AT(a, 0x44) += 0x38;
        if (S16_AT(a, 0x44) > 0xC00) {
            S16_AT(a, 0x44) = 0xC00;
        }
        f_MoveActorAlongPitchedVelocity(a, S16_AT(a, 0x66), S16_AT(a, 0x44) >> 8);
        Probe468(a);
        f_ApplyActorOrientationToRotation(a, 0);
        S16_AT(a, 0x58) = S16_AT(a, 0x62) = (s16)U16_AT(a, 0x44) >> 4;
        if (--S16_AT(a, 0x40) < 0 || (a[0x5F] != 0 && S16_AT(a, 0x66) != 0xC00)) {
            a[6]++;
        }
        break;
    case 2:
        f_MoveActorAlongPitchedVelocity(a, S16_AT(a, 0x66), S16_AT(a, 0x44) >> 8);
        Probe468(a);
        f_ApplyActorOrientationToRotation(a, 0);
        S16_AT(a, 0x58) = S16_AT(a, 0x62) = (s16)U16_AT(a, 0x44) >> 4;
        S16_AT(a, 0x44) -= 0x38;
        if (S16_AT(a, 0x44) < 0) {
            if (a[0x5F] != 0) {
                a[6] = 0;
            } else {
                a[6] = 0;
                a[5] = 0;
            }
            S16_AT(a, 0x44) = 0;
        }
        break;
    case 3:
        if (Turn468(a)) {
            a[6] = 1;
        }
        break;
    }
    sh = 8;
    if ((U16_AT(a, 0x66) >= 0xB00 && U16_AT(a, 0x66) <= 0xD00) || (U16_AT(a, 0x66) >= 0x100 && U16_AT(a, 0x66) <= 0x500)) {
        sh = 0xA;
    }
    S16_AT(a, 0x42) += 0x1F;
    S16_AT(a, 0x32) += rsin(S16_AT(a, 0x42)) >> sh;
}

void f_UpdateKomaPigForestMakesTombaInvisible(Actor *actor) {
    u8 *p = actor->linked;

    f_ResolveActorAreaPlanePosition(actor);
    switch (actor->step) {
    case 0:
        f_SetActorAnimationIfChanged(actor, 0, 4);
        if (g_Tomba_appearanceFlags & 0x8200) {
            actor->speed = 0;
            actor->subState = 0;
            return;
        }
        p[6] = 0;
        p[5] = 1;
        actor->step++;
    case 1:
        if (p[4] == 1) {
            switch (p[5]) {
            case 0:
            case 3:
            case 4:
                if (actor->unk47 != 0) {
                    f_SetActorAnimationIfChanged(actor, 5, 4);
                }
                actor->unk47 = 0;
                actor->step = 2;
                break;
            case 5:
                actor->step = 0;
                actor->subState = 4;
                break;
            }
        }
        break;
    case 2:
        if (p[5] == 0) {
            actor->step = 0;
            actor->subState = 1;
        }
        break;
    }
    actor->timer2 += 0x1F;
    actor->y += rsin(actor->timer2) >> 9;
}

extern s32 D_1F80023C;
s32 f_CalculatePitchToPoint(Actor *a, u8 *b);
void f_TestTombaSideOfActor(Actor *p);
void f_MoveActorAlongPitchedVelocity(Actor *a, s16 ang, s16 spd);
void f_UpdateKomaPigForestState1_4(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *o = actor->linked;
    u8 *q;
    switch (actor->step) {
    case 0:
        actor->flags = 2;
        actor->unk66 = f_CalculatePitchToPoint(actor, o + 0x2C);
        actor->mirrored = ((s32 (*)())f_TestTombaSideOfActor)(actor);
        actor->speed = 0x800;
        actor->step++;
    case 1:
        actor->speed += 0x180;
        if (actor->speed > 0x3000) {
            actor->speed = 0x3000;
        }
        f_MoveActorAlongPitchedVelocity(actor, actor->unk66, actor->speed >> 8);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        f_ApplyActorOrientationToRotation(actor, 0);
        actor->rotZ = actor->unk62 = actor->speed >> 5;
        if (f_TestActorCylinderOverlap(g_Tomba, actor) != 0) {
            f_PlaySoundEffect(0x94, 0, 0);
            q = actor->linked;
            if (q != 0) {
                q[6] = 0;
                q[5] = 0;
                q[4] = 3;
                AS_PTR(actor->linked) = 0;
            }
            {
                u16 x = g_TombaX_s8Array;
                u16 y = g_TombaY;
                u16 z = g_TombaZ_s8Array;
                actor->x = x;
                actor->y = y;
                actor->z = z;
            }
            f_SpawnTransientEffectAtFixedPosition(0x706, POS(actor), -0x1E);
            if (!(tomba->appearanceFlags & 0x200)) {
                if (tomba->back != 0) {
                    f_ClearBackItem();
                }
                tomba->step = 2;
                g_ScriptedInteractionMode = 2;
                D_800BF81E = 0;
                D_1F80023C = S32_AT(tomba, 0x4);
                tomba->clothes = 0x6C;
                tomba->subState = 0x3A;
                tomba->step = 0;
                f_QueueResourceMessage(0x43, 0x41);
            }
            actor->subState = 0;
            actor->state = 4;
        }
        break;
    }
}

/* f_ReleaseTombaFromForestPig, inlined */
static inline void Check_1BE8(void)
{
    Tomba *tomba = g_Tomba;

    if (tomba->subState == 0x18 && tomba->flags == 6) {
        tomba->step = 2;
    }
}
void f_UpdateKomaPigForestState2_2(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *q;

    switch (a[6]) {
    case 0:
        Check_1BE8();
        f_PlaySoundEffect(0x1B, 0, 0);
        q = *(u8 **)(a + 0x10);
        if (q != NULL) {
            q[6] = 0;
            q[5] = 0;
            q[4] = 3;
            *(u8 **)(a + 0x10) = NULL;
        }
        f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x1E);
        a[0] = 2;
        *(s16 *)(a + 0x40) = 3;
        if (tomba->appearanceFlags & 0x200) {
            D_800BF81E = 0;
            g_ScriptedInteractionMode = 2;
        }
        a[6]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) < 0) {
            if (tomba->appearanceFlags & 0x200) {
                if (tomba->health != 0 && tomba->state != 2) {
                    D_800BF81E = 0;
                    D_1F80023C = S32_AT(tomba, 0x4);
                    tomba->subState = 0x3A;
                    tomba->clothes = 0;
                    tomba->step = 0;
                    f_QueueResourceMessage(0x44, 0x41);
                }
            }
            a[5] = 0;
            a[4] = 4;
        }
        break;
    }
}

extern u8 g_Tomba_x_u8Array_3[];
/* f_UpdateKomaPigForestState1_6, inlined */
static inline void inl_80131B10(u8 *a)
{
    u8 *o;
    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 0;
        a[6]++;
    case 1:
        if (a[1] == 0) {
            if (++*(s16 *)(a + 0x40) >= 0x708) {
                o = *(u8 **)(a + 0x10);
                if (o != NULL) {
                    o[6] = 0;
                    o[5] = 0;
                    o[4] = 3;
                    *(u8 **)(a + 0x10) = NULL;
                }
                a[5] = 1;
                a[4] = 0;
                return;
            }
        } else {
            a[6] = 0;
            a[5] = 0;
            return;
        }
        break;
    }
}
/* f_UpdateKomaPigForestGrabbedByTomba, inlined */
static inline void inl_80131BE8(Actor *actor)
{
    switch (actor->step) {
    case 0:
        Check_1BE8();
        f_PlaySoundEffect(0x95, 0, 0);
        actor->heightOffset = 0x20;
        actor->height = 0x94;
        f_SetActorAnimationIfChanged(actor, 3, 4);
        f_AddEvilPigRobePower(4);
        actor->scriptCommand = actor->y;
        actor->step++;
    case 1:
        actor->timer2 += rand() & 0x3F;
        actor->y = actor->scriptCommand + (rsin(actor->timer2) >> 7);
        break;
    }
}
/* f_UpdateKomaPigForestState2_8, inlined */
static inline void inl_80131CD4(u8 *a)
{
    u8 *q;

    switch (a[6]) {
    case 0:
        Check_1BE8();
        a[0] = 2;
        f_SetActorAnimationIfChanged(a, 5, 4);
        *(s16 *)(a + 0x40) = 0x10;
        a[6]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) < 0) {
            f_PlaySoundEffect(0x1B, 0, 0);
            q = *(u8 **)(a + 0x10);
            if (q != NULL) {
                q[6] = 0;
                q[5] = 0;
                q[4] = 3;
                *(u8 **)(a + 0x10) = NULL;
            }
            f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x1E);
            a[5] = 0;
            a[4] = 4;
        }
        break;
    }
}
/* f_UpdateKomaPigForestState3, inlined */
static inline s32 inl_80131650(Actor *actor)
{
    u8 *q = actor->linked;

    if (q != 0) {
        q[6] = 0;
        q[5] = 0;
        q[4] = 3;
        AS_PTR(actor->linked) = 0;
        return 1;
    }
    return 0;
}
/* Lifecycle of the Koma Pig of the forest: it throws its hands (f_UpdateKomaPigForestHandsActor) at Tomba
 * and gets into him, which leaves him with clothes item 0x6C. subState: 0 rests, 1 chases, 2 flies about, 3 throws, 4 goes into him,
 * 5 hidden, 6 other. */
void f_UpdateKomaPigForestActor(u8 *a)
{
    u8 c;
    u8 *q;

    switch (a[4]) {
    case 0:
        f_InitializeKomaPigForestActor(a);
        break;
    case 1:
        /* only in its part of the forest */
        if (!(a[3] & 0x80)) {
            if (g_TombaZone_s8Array >= 7) {
                return;
            }
        } else {
            c = g_TombaZone_s8Array;
            if (c == 0xE && g_TombaX >= 0x283C) {
                return;
            }
            if (c >= 1 && c < 14) {
                return;
            }
        }
        if (a[5] != 5) {
            f_TestAndQueueActorForRender(a);
        }
        /* hit */
        if (a[0x2B] != 0) {
            a[6] = 0;
            a[5] = 0;
            a[4] = 2;
            return;
        }
        if (g_ScriptedInteractionMode == 0) {
            if (g_UsingItem == 0) {
                switch (a[5]) {
                case 0:
                    f_UpdateKomaPigForestLooksAround(a);
                    break;
                case 1:
                    f_UpdateKomaPigForestState1_1(a);
                    break;
                case 2:
                    f_UpdateKomaPigForestFlies(a);
                    break;
                case 3:
                    f_UpdateKomaPigForestMakesTombaInvisible(a);
                    break;
                case 4:
                    f_UpdateKomaPigForestState1_4(a);
                    break;
                case 5: /* hidden: appears with a puff when he is near */
                    switch (a[6]) {
                    case 0:
                        if (f_QuantizeActorDistanceToPoint(a, g_Tomba_x_u8Array_3, 1) < 3) {
                            f_SpawnTransientEffectAtFixedPosition(0x70C, a + 0x2C, -0x14);
                            *(s16 *)(a + 0x40) = 0xE;
                            a[6]++;
                        }
                        break;
                    case 1:
                        if (--*(s16 *)(a + 0x40) < 0) {
                            f_SpawnTransientEffectAtFixedPosition(0x705, a + 0x2C, -0x14);
                            *(s16 *)(a + 0x40) = 0x14;
                            a[6]++;
                        }
                        break;
                    case 2:
                        if (--*(s16 *)(a + 0x40) < 0) {
                            a[0] = 1;
                            a[6] = 0;
                            a[5] = 0;
                        }
                        break;
                    }
                    break;
                case 6:
                    inl_80131B10(a);
                    break;
                }
            }
        } else {
            /* in a scene: if its parts have hold of him it lets go */
            u8 *r = *(u8 **)(a + 0x10);
            switch (a[5]) {
            case 3:
            case 4:
                if (*(u16 *)(r + 4) == 0x501) {
                    a[6] = 0;
                    a[5] = 0;
                    a[4] = 2;
                }
                break;
            }
        }
        if (a[1] != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        /* what Tomba has done to it */
        switch (a[5]) {
        case 1:
            f_TestAndQueueActorForRender(a);
            inl_80131BE8(a);
            break;
        case 10: /* turned into a ball */
            if ((s16)f_SpawnPigBallPickup(a) != 0) {
                Check_1BE8();
                f_PlaySoundEffect(0x37, 0x20, 0);
                goto release;
            }
            a[6] = 0;
            a[5] = 0;
            break;
        case 2:
            f_UpdateKomaPigForestState2_2(a);
            break;
        case 11: /* turned into ice candy */
            if (f_SpawnIceCandyPickup(a, *(s32 *)(a + 0xC0), 0) != 0) {
                Check_1BE8();
            release: /* Its loose parts go away with it, and it comes back later. */
                q = *(u8 **)(a + 0x10);
                if (q != NULL) {
                    q[6] = 0;
                    q[5] = 0;
                    q[4] = 3;
                    *(u8 **)(a + 0x10) = NULL;
                }
                a[5] = 0;
                a[4] = 4;
                return;
            }
            a[5] = 2;
            break;
        case 0: /* hit */
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            f_TestAndQueueActorForRender(a);
            inl_80131CD4(a);
            break;
        case 9:
            break;
        }
        if (a[1] != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 3:
        if (inl_80131650(a) == 0) {
            f_DestroyActor(a);
        }
        break;
    case 4: /* gone: comes back after 20 to 25 seconds */
        switch (a[5]) {
        case 0:
            q = *(u8 **)(a + 0x10);
            if (q != NULL) {
                q[6] = 0;
                q[5] = 0;
                q[4] = 3;
                *(u8 **)(a + 0x10) = NULL;
            }
            *(s16 *)(a + 0x40) = (rand() & 0xFF) + 0x4B0;
            a[5]++;
            break;
        case 1:
            if (--*(s16 *)(a + 0x40) < 0) {
                a[4] = 0;
            }
            break;
        }
        break;
    }
}

s32 f_UpdateKomaPigForestState3(u8 *p)
{
    u8 *q = *(u8 **)(p + 0x10);

    if (q != 0) {
        q[6] = 0;
        q[5] = 0;
        q[4] = 3;
        *(u8 **)(p + 0x10) = 0;
        return 1;
    }
    return 0;
}

u8 f_TestFlyingPigTerrainContact(Actor *actor)
{
    s32 r;

    if (actor->onGround == 0) {
        r = f_ProbeActorTerrainAlongFacing(actor, 0, 0xC0);
        actor->contactSide = r;
        if (r & 0xFF) {
            actor->onGround = 4;
            if (actor->contactSide == 2) {
                return actor->onGround;
            }
            actor->contactSide = 0;
        }
        actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, 0x60) != 0;
        actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, -0xA0) != 0;
        actor->onGround |= f_SnapActorToTerrainAlongFacing(actor, 0, -0x140) != 0 ? 2 : 0;
    }
    return actor->onGround;
}

void f_MoveFlyingPig(Actor *actor, s16 x, s16 y, s32 flag)
{
    s32 r;

    f_MoveActorAlongPitchedVelocity(actor, x, y);
    if (flag & 1) {
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        if (actor->onGround == 0) {
            r = f_ProbeActorTerrainAlongFacing(actor, 0, 0xC0);
            actor->contactSide = r;
            if (r & 0xFF) {
                actor->onGround = 4;
                if (actor->contactSide == 2) {
                    goto end;
                }
                actor->contactSide = 0;
            }
            actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, 0x60) != 0;
            actor->onGround |= f_ResolveActorFacingTerrainContact(actor, 0x30, -0xA0) != 0;
            actor->onGround |= f_SnapActorToTerrainAlongFacing(actor, 0, -0x140) != 0 ? 2 : 0;
        }
    end:
        f_ApplyActorOrientationToRotation(actor, 0);
        actor->rotZ = actor->unk62 = actor->speed >> 4;
    }
}

void f_TiltFlyingPigBySpeed(u8 *p)
{
    if (p[0xBE] == 0) {
        *(s16 *)(p + 0x62) = *(s16 *)(p + 0x44) >> 4;
    } else {
        *(s16 *)(p + 0x62) = (0x1000 - (*(s16 *)(p + 0x44) >> 4)) & 0xFFF;
    }
    *(s16 *)(p + 0x58) = *(s16 *)(p + 0x62);
}

void f_BobFlyingPig(void *arg0, s32 arg1) {
    s32 var_s0;
    u16 temp_a0;
    u16 temp_v1;

    var_s0 = arg1;
    if ((var_s0 == 8) && ((temp_v1 = U16_AT(arg0, 0x66), (((u32) (temp_v1 - 0xB00) < 0x201U) != 0)) || ((u32) (temp_v1 - 0x100) < 0x401U))) {
        var_s0 = 0xA;
    }
    temp_a0 = U16_AT(arg0, 0x42) + 0x1F;
    U16_AT(arg0, 0x42) = temp_a0;
    U16_AT(arg0, 0x32) = (u16) (U16_AT(arg0, 0x32) + (rsin((s16) temp_a0) >> var_s0));
}

s32 f_TurnFlyingPigAround(Actor *actor)
{
    s16 t;
    s32 b;

    switch (actor->subStep) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(actor);
        t = g_GroundYaw;
        b = actor->mirrored;
        actor->unk62 = 0;
        actor->rotZ = 0;
        actor->unk60 = t;
        if (b == 0) {
            actor->unk64 = t + 0x7F8;
        } else {
            actor->unk64 = *(volatile s16 *)((u8 *)&actor->unk60) + 8;
        }
        actor->unk64 &= 0xFFF;
        actor->subStep++;
    case 1:
        if (f_StepAngleTowardTarget((u8 *)&actor->rotY, actor->unk64, 0x80) != 0) {
            b = *(volatile s16 *)&(actor->unk64);
            actor->rotY = b;
            actor->unk64 = -1;
            actor->mirrored = 1 - actor->mirrored;
            return 1;
        }
        return 0;
    }
    return 0;
}

void f_UpdateForestPigAppear(u8 *a) {
    switch (a[6]) {
    case 0:
        if (f_QuantizeActorDistanceToPoint(a, g_Tomba_x_u8Array, 1) < 3) {
            f_SpawnTransientEffectAtFixedPosition(0x70C, a + 0x2C, -0x14);
            S16_AT(a, 0x40) = 0xE;
            a[6]++;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) < 0) {
            f_SpawnTransientEffectAtFixedPosition(0x705, a + 0x2C, -0x14);
            S16_AT(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) < 0) {
            a[0] = 1;
            a[6] = 0;
            a[5] = 0;
        }
        break;
    }
}

void f_UpdateKomaPigForestState1_6(u8 *a)
{
    u8 *o;
    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 0;
        a[6]++;
    case 1:
        if (a[1] == 0) {
            if (++*(s16 *)(a + 0x40) >= 0x708) {
                o = *(u8 **)(a + 0x10);
                if (o != NULL) {
                    o[6] = 0;
                    o[5] = 0;
                    o[4] = 3;
                    *(u8 **)(a + 0x10) = NULL;
                }
                a[5] = 1;
                a[4] = 0;
                return;
            }
        } else {
            a[6] = 0;
            a[5] = 0;
            return;
        }
        break;
    }
}

void f_ReleaseTombaFromForestPig(void)
{
    Tomba *tomba = g_Tomba;

    if (tomba->subState == 0x18 && tomba->flags == 6) {
        tomba->step = 2;
    }
}

void f_UpdateKomaPigForestGrabbedByTomba(Actor *actor)
{
    switch (actor->step) {
    case 0:
        Check_1BE8();
        f_PlaySoundEffect(0x95, 0, 0);
        actor->heightOffset = 0x20;
        actor->height = 0x94;
        f_SetActorAnimationIfChanged(actor, 3, 4);
        f_AddEvilPigRobePower(4);
        actor->scriptCommand = actor->y;
        actor->step++;
    case 1:
        actor->timer2 += rand() & 0x3F;
        actor->y = actor->scriptCommand + (rsin(actor->timer2) >> 7);
        break;
    }
}

void f_UpdateKomaPigForestState2_8(u8 *a)
{
    u8 *q;

    switch (a[6]) {
    case 0:
        Check_1BE8();
        a[0] = 2;
        f_SetActorAnimationIfChanged(a, 5, 4);
        *(s16 *)(a + 0x40) = 0x10;
        a[6]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) < 0) {
            f_PlaySoundEffect(0x1B, 0, 0);
            q = *(u8 **)(a + 0x10);
            if (q != NULL) {
                q[6] = 0;
                q[5] = 0;
                q[4] = 3;
                *(u8 **)(a + 0x10) = NULL;
            }
            f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x1E);
            a[5] = 0;
            a[4] = 4;
        }
        break;
    }
}

typedef struct { u8 pad[0x64]; u8 b64; u8 pad2[9]; s16 h6E; s16 h70; } GS;
extern s32 g_SceneState_s32Array[];
/* Runs the Treasure House guard encounter introduction. It scales and moves the guard into the scene under
 * camera control, publishes the guard as the captured ghosts' orbit center, starts event 0x1D Kill the
 * Guards, then restores ordinary camera control and advances the guard's pickup phase. */
void f_RunTreasureHouseGuardIntroSequence(u8 *a) {
    u8 *g;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        S16_AT(a, 0xB8) = 0x100;
        S16_AT(a, 0x40) = 0x10;
        S16_AT(a, 0x44) = 0xC00;
        S16_AT(a, 0xBA) = 0x100;
        S16_AT(a, 0xBC) = 0x100;
        g_CameraState_u8Array[0x64] = 1;
        S16_AT(g_CameraState_u8Array, 0x6E) = 0x100;
        S16_AT(g_CameraState_u8Array, 0x70) = 0x100;
        f_PlaySoundEffect(0x8F, 0, 0);
        break;
    case 1:
        if (S16_AT(a, 0x40) != 0) {
            U16_AT(a, 0x40)--;
            U16_AT(a, 0x32) -= 4;
        }
        U16_AT(a, 0xB8) += 0x40;
        U16_AT(a, 0xBA) += 0x40;
        U16_AT(a, 0xBC) += 0x40;
        if (U16_AT(a, 0xB8) >= 0x1000) {
            a[6]++;
            S16_AT(a, 0x40) = 0x28;
            g_SceneState_s32Array[0x13] = 0xFF;
            g_SceneState_s32Array[0x16] = (s32)a;
            break;
        }
        if (a[0xBE] == 0) {
            *(s32 *)(a + 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            *(s32 *)(a + 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        } else {
            *(s32 *)(a + 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x44);
            *(s32 *)(a + 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        U16_AT(a, 0x56) = g_GroundYaw_u16;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_StartEvent(0x1D);
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
            a[5]++;
            g_ScriptedInteractionMode = 0;
            D_800BF841 = 0;
            f_UpdateCameraFollowTomba();
            g_CameraState_mode_u8 = 0;
        }
        break;
    }
}

typedef struct {
    s16 f0, f2, f4, f6;
} Pose203C;
typedef struct {
    u8 pad[0xC0];
    s16 *parts[16];
} Act203C;
extern u8 D_8014DAF8[];
extern Pose203C D_801421D8[];
extern Pose203C D_80142158[];
/* The guard of the treasure house in the fight: waits, slides to one of three places (a.s1_64 = 0, 1 or 2)
 * and hits with one of its two weapons. */
void f_UpdateTreasureHouseGuardIdle1(u8 *a)
{
    s32 i, j;
    s32 n;

    switch (a[6]) {
    case 0: /* start */
        S16_AT(a, 0x40) = 0x3C;
        a[0x5E] = 0;
        a[6]++;
        f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 2, 4);
        S16_AT(a, 0x44) = 0x1800;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 2: /* choose: stay, or move */
        if (!(rand() & 1)) {
            S16_AT(a, 0x40) = 0x10;
            a[6]++;
            break;
        }
        a[6] += 2;
        n = S16_AT(a, 0x64);
        if (n == 0) {
            S16_AT(a, 0x40) = 0x10;
            a[0xBE] = 1;
            S16_AT(a, 0x64) = 1;
        } else if (n == 2) {
            S16_AT(a, 0x40) = 8;
            a[0xBE] = 1;
            S16_AT(a, 0x64) = 1;
        } else {
            a[0xBE] = 0;
            if (rand() & 1) {
                S16_AT(a, 0x64) = 2;
                S16_AT(a, 0x40) = 8;
            } else {
                S16_AT(a, 0x64) = 0;
                S16_AT(a, 0x40) = 0x10;
            }
        }
        f_PlaySoundEffect(0x8F, 0, 0);
        break;
    case 3: /* stay */
        if (--S16_AT(a, 0x40) == -1) {
            a[6] += 2;
        }
        break;
    case 4: /* moving */
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
            break;
        }
        if (a[0xBE] == 0) {
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        } else {
            S32_AT(a, 0x2C) -= S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) -= S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        S16_AT(a, 0x56) = g_GroundYaw_u16;
        break;
    case 5: /* which arm: the middle place uses the other one */
        a[6]++;
        n = S16_AT(a, 0x64);
        if (n == 0 || n == 2) {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 4, 4);
            a[0xBF] = 0;
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 9, 4);
            a[0xBF] = 1;
        }
        break;
    case 6: /* It has raised it: change the parts of its body; from now on it hurts (a[0x5E]). */
        if (a[0x79] != 1) {
            break;
        }
        a[6]++;
        if (a[0xBF] == 0) {
            for (i = 7, j = 0; i < 0x10; i++, j++) {
                ((Act203C *)a)->parts[i][0] = D_801421D8[i].f2;
                ((Act203C *)a)->parts[i][1] = D_801421D8[i].f4;
                ((Act203C *)a)->parts[i][2] = D_801421D8[i].f6;
                f_SetActorPartModel(((Act203C *)a)->parts[i], 0x1C, j + 7);
            }
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 5, 4);
        } else {
            for (i = 7, j = 0; i < 0x10; i++, j++) {
                ((Act203C *)a)->parts[i][0] = D_80142158[i].f2;
                ((Act203C *)a)->parts[i][1] = D_80142158[i].f4;
                ((Act203C *)a)->parts[i][2] = D_80142158[i].f6;
                f_SetActorPartModel(((Act203C *)a)->parts[i], 0x1C, j + 0x10);
            }
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 0xA, 4);
        }
        f_PlaySoundEffect(0x92, 0, 0);
        a[0x5E] = 1;
        break;
    case 7: /* the blow */
        if (a[0x79] != 1) {
            break;
        }
        a[6]++;
        if (a[0xBF] == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 6, 4);
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 0xB, 4);
        }
        break;
    case 8: /* how long it stays down */
        if (a[0x79] != 1) {
            break;
        }
        a[6]++;
        if (rand() & 1) {
            S16_AT(a, 0x40) = 0x14;
        } else {
            S16_AT(a, 0x40) = 0x28;
        }
        break;
    case 9: /* back up */
        if (--S16_AT(a, 0x40) != -1) {
            break;
        }
        a[6]++;
        if (a[0xBF] == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 7, 4);
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 0xC, 4);
        }
        break;
    case 10: /* again */
        if (a[0x79] == 1) {
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
}

static inline u8 *GS_256c(void)
{
    return (u8 *)&g_GameState;
}
/* Runs one captured-ghost hit reaction for the Treasure House guard. It selects the guard's reaction
 * animation, increments PurpleGhostDamageDealt for each of the three attacks, returns the guard to combat
 * between hits, and advances through the final shrink-and-retire phase after the third hit. */
void f_RunTreasureHouseGuardGhostDamageSequence(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        actor->step++;
        if (actor->unkBF == 0) {
            f_StartActorSkeletalAnimationBlend(actor, D_8014DAF8, 8, 1);
        } else {
            f_StartActorSkeletalAnimationBlend(actor, D_8014DAF8, 0xD, 1);
        }
        actor->behaviour = 0;
        f_PlaySoundEffect(0x93, 0, 0);
        if (g_Tomba_health != 0) {
            if (++GS_256c()[0x1AC] >= 3) {
                g_ScriptedInteractionMode = 2;
                D_800BF841 = 1;
                f_SetCameraMode(8);
                f_SetCameraFocusPosition(POS(actor));
            }
        }
        break;
    case 2:
        if (g_GameState.pad1[0x1AB] >= 3) {
            actor->step++;
            f_StartActorSkeletalAnimationBlend(actor, D_8014DAF8, 3, 1);
        } else {
            actor->state = 1;
            actor->subState = 1;
            actor->step = 0;
            actor->flags = 1;
        }
        break;
    case 3:
        if (D_800E806E != 3) {
            break;
        }
    case 1:
        if (actor->animationDone == 1) {
            actor->step++;
        }
        break;
    case 4:
        actor->scaleX -= 0x100;
        actor->scaleY += 0x20;
        actor->scaleZ -= 0x100;
        if (AS_U16(actor->scaleX) < 0x81) {
            actor->state = 3;
            GS_256c()[0x1AC]++;
            f_BeginScriptedInteractionAudio(1, 2);
        }
        break;
    }
}

typedef struct {
    s16 xl, x, yl, y, zl, z;
} VGuard;
extern u8 D_801421D8_u8Array[];
extern u8 D_800BFA5A;
static inline void WakeGuard(Actor *actor)
{
    if (f_TestAndQueueActorForRender(actor) == 0) {
        if (g_TombaX >= 0x4D65) {
            return;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}
/* Multipart Treasure House guard lifecycle. Handles Kill the Guards (event 0x1D), PurpleGhostDamageDealt,
 * linked ghost effects, camera focus, and the TreasureHouseCutscene destruction sequence. */
void f_UpdateTreasureHouseGuardActor(u8 *a)
{
    VGuard v;
    s32 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeMultiPartActorModel(a, 0x10, g_FileTable_s32Array[0x1C], D_801421D8_u8Array) != 0) {
            break;
        }
        S32_AT(a, 0x3C) = g_FileTable_s32Array[0x1D];
        f_StartActorSkeletalAnimation(a, D_8014DAF8, 0);
        /* which guard: 0 outside, 1 inside with the three ghosts, 2 the one of the cutscene */
        a[0] = 1;
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0x64;
        S16_AT(a, 0x86) = 0xC8;
        a[0x5E] = 0;
        a[4]++;
        k = a[3];
        if (k == 2) {
            a[4] = 4;
        } else {
            if (k == 1) {
                u8 *g = g_SceneState_u8Array;
                S32_AT(g, 0x4C) = 0xFF;
                PTR_AT(g, 0x58) = a;
                f_SpawnCapturedForestGhostQuestActor(a, 0);
                f_SpawnCapturedForestGhostQuestActor(a, 1);
                f_SpawnCapturedForestGhostQuestActor(a, 2);
                a[5] = 1;
            }
            f_ResolveActorAreaPlanePosition(a);
            f_ApplyAreaPlaneDirectionToActor(a);
            {
                u16 x = g_GroundYaw_u16;
                u16 y = g_GroundPitch_u16;
                a[0xBE] = 0;
                S16_AT(a, 0x60) = x;
                S16_AT(a, 0x62) = y;
            }
            f_ApplyActorOrientationToRotation(a, 0);
        }
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x64) = 0;
        break;
    case 1: /* free */
        WakeGuard(a);
        switch (a[5]) {
        case 0: /* the scene before the fight */
            f_RunTreasureHouseGuardIntroSequence(a);
            break;
        case 1: /* the fight */
            if (g_ScriptedInteractionMode != 0) {
                return;
            }
            if (g_UsingItem != 0) {
                return;
            }
            f_UpdateTreasureHouseGuardIdle1(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2: /* hit by a ghost */
        WakeGuard(a);
        switch (a[5]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
        case 8:
            break;
        case 5:
        case 6:
            f_RunTreasureHouseGuardGhostDamageSequence(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    case 4: /* the cutscene: it falls */
        switch (a[5]) {
        case 0: /* lying down */
            S16_AT(a, 0x56) = 0x400;
            S16_AT(a, 0x58) = 0x180;
            a[5]++;
            f_StartActorSkeletalAnimation(a, D_8014DAF8, 2);
            S16_AT(a, 0x40) = 0x1E;
            break;
        case 1:
            if (--S16_AT(a, 0x40) == -1) {
                S16_AT(a, 0x40) = 0x28;
                a[5]++;
            }
            break;
        case 2:
            if (--S16_AT(a, 0x40) == -1) {
                a[5]++;
                break;
            }
            S16_AT(a, 0x32) += 0xA;
            S16_AT(a, 0x36) -= 0xA;
            break;
        case 3: /* the camera goes to it */
            {
            u8 *cam;
            S16_AT(a, 0x40) = 0x3C;
            a[5]++;
            cam = g_CameraState_u8Array;
            cam[0x64] = 2;
            S16_AT(cam, 0x6E) = -0x100;
            S16_AT(cam, 0x6C) = D_801003F8 * 3;
            S16_AT(cam, 0x70) = 0x400;
            f_SetCameraFocusPosition(a + 0x2C);
            }
            break;
        case 4: /* the next step of the scene */
            if (--S16_AT(a, 0x40) == -1) {
                a[5]++;
                D_800BFA22 = 0x2A;
            }
            break;
        case 5:
            if (D_800BFA5A != 0) {
                a[5]++;
            }
            break;
        case 6: /* The floor breaks: pieces, and it falls. */
            if (D_800BFA22 >= 0x2B) {
            u8 *cam;
            a[5]++;
            cam = g_CameraState_u8Array;
            cam[0x64] = 2;
            S16_AT(cam, 0x6E) = -0x200;
            S16_AT(cam, 0x6C) = D_801003F8 * 4;
            S16_AT(cam, 0x70) = 0x400;
            f_SetCameraFocusPosition(a + 0x2C);
            S16_AT(a, 0x40) = 0x10;
            v.x = S16_AT(a, 0x2E);
            v.y = S16_AT(a, 0x32) + 0x64;
            v.z = S16_AT(a, 0x36);
            f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), &v, 0x800, 0x28);
            f_PlaySoundEffect(0xC, 0, 0);
            f_PlaySoundEffect(0x85, -3, 0x32);
            S16_AT(a, 0x40) = 0;
            f_PlaySoundEffect(0x32, -0xE, 0x32);
            break;
            }
            S16_AT(a, 0x32) += 0xA;
            S16_AT(a, 0x36) -= 0xA;
            break;
        case 7: /* It gets smaller until it is gone. */
            if (U16_AT(a, 0xB8) >= 0x100) {
                U16_AT(a, 0xB8) -= 0x100;
                U16_AT(a, 0xBC) -= 0x100;
            } else {
                a[4] = 3;
            }
            S16_AT(a, 0x40)++;
            if ((S16_AT(a, 0x40) & 3) == 0) {
                f_PlaySoundEffect(0x32, -0xE, 0x32);
            }
            break;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    }
}

void f_UpdateTreasureHouseGuardActor();
/* Allocates a Treasure House guard quest actor, installs the shared guard lifecycle callback, records the
 * requested mode, and supplies fixed scene positions for modes zero and one. Mode two leaves positioning to
 * its caller before the new actor begins its dedicated lifecycle branch. */
u8 *f_SpawnTreasureHouseGuardQuestActor(Actor *actor, s32 b)
{
    Actor *p = f_AllocateActor(0, 3, 2, 0x44);

    if (p != NULL) {
        p->callback = f_UpdateTreasureHouseGuardActor;
        p->subtype = b;
        if (b == 0) {
            p->x = 0x444A;
            p->y = -0x782;
            p->z = 0x22CA;
        } else if (b == 1) {
            p->x = 0x46B5;
            p->y = -0x7C2;
            p->z = 0x2535;
        }
    }
    return p;
}

extern u8 D_80142090[];
extern u8 D_8014E0F8[];
void f_FitBansheeTrailToGround(Actor *a);
void f_InitializeBansheeActor(Actor *actor)
{
    u8 *t = g_FileTable_u8Array;
    u8 *m;
    s32 rs_l1;

    if (f_InitializeMultiPartActorModel(actor, 0x12, *(s32 *)(t + 0x68), D_80142090)) {
        return;
    }
    m = D_8014E0F8;
    rs_l1 = *(s32 *)(t + 0x6C);
    PTR_AT(actor, 0x7C) = m;
    AS_S32(actor->resource) = rs_l1;
    f_SetActorAnimation(actor, 0xE, 0);
    {
        u8 k = **(u8 **)(m + 0x28);
        actor->flags = 1;
    actor->radius = 0xA0;
    actor->width = 0x140;
    actor->heightOffset = 0x60;
    actor->height = 0xE0;
        actor->unk47 = k;
    }
    if (!(actor->subtype & 0x80)) {
        f_PlaceActorOnTerrainSurface(actor, 0x80, 0, 0);
        actor->scriptCommand = g_GroundHeight - 0x2A0;
    } else {
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        actor->unk62 = 0;
        actor->scriptCommand = actor->y;
    }
    actor->rotX = 0;
    actor->scriptArg1 = actor->x;
    actor->scriptArg2 = actor->z;
    f_ApplyActorOrientationToRotation(actor, 1);
    actor->unk64 = -1;
    actor->unk66 = 0;
    f_FitBansheeTrailToGround(actor);
    actor->contactSide = 0;
    actor->onGround = 0;
    actor->hitAngle = 0;
    do {
        actor->tintCode &= 0xBF;
    } while (0);
    actor->unk6A = 0;
    actor->subState = 0;
    actor->state = 1;
}

extern s16 g_Tomba_yInt;
extern u16 g_TombaY_u16;
s32 f_CheckBansheeTombaRange(Actor *actor) {
    s32 r;
    s32 d;
    s16 dx, dz, dy;

    r = 0;
    if (g_Tomba_appearanceFlags & 0x8200) {
        return -1;
    }
    dx = g_TombaX_s8Array - actor->x;
    dz = g_TombaZ_s8Array - actor->z;
    dy = g_TombaY_u16 - actor->y;
    d = SquareRoot0(dx * dx + dz * dz);
    if (d < actor->radius) {
        if (!((actor->radius >> 1) < d)) {
            actor->unk6A = 0;
            if (dy < 0) {
                r = -1;
            } else if (dy < 0x12C) {
                r = 2;
            } else if (dy < 0x3E8) {
                r = 1;
            }
        } else {
            (actor->unk6A)++;
            if (actor->unk6A >= 0xD) {
                if (dy >= 0) {
                    r = 1;
                }
                actor->unk6A = 0;
            }
        }
    } else {
        actor->unk6A = 0;
    }
    if (r != 0) {
        f_ResolveAreaPlaneSurfaceAngles(actor);
        if (g_GroundHeight_s16 < g_Tomba_yInt) {
            r = 0;
        }
    }
    return r;
}

typedef struct { u8 c[4]; } T4;
extern T4 D_8010A134;
void f_UpdateBansheeRisesFromTheGround(Actor *actor) {
    s16 d;
    s16 w;
    s32 k;

    switch (actor->step) {
    case 0:
        actor->flags = 3;
        actor->unk62 = 0;
        actor->rotZ = 0;
        f_SetActorAnimationIfChanged(actor, 0xB, 4);
        actor->step++;
    case 1:
        d = (actor->scriptCommand - actor->y) >> 3;
        if (d >= -0xF) {
            f_SetActorAnimationIfChanged(actor, 0xC, 4);
            d = -0x10;
        } else if (d < -0x30) {
            d = -0x30;
        }
        actor->y += d;
        f_ResolveAreaPlaneSurfaceAngles(actor);
        w = g_GroundHeight - actor->y;
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || actor->unk66 != w) {
            actor->unk66 = w;
            S16_AT(actor->parts[17], 0x3A) = (w * 819) >> 7;
        }
        if (actor->y < actor->scriptCommand) {
            actor->y = actor->scriptCommand;
            actor->step++;
        }
        break;
    case 2:
        if (actor->animationDone == 1) {
            actor->flags = actor->animationDone;
            actor->step = 0;
            if (!(g_Tomba_appearanceFlags & 0x8200)) {
                k = actor->mirrored;
                if (k != ((s32 (*)())f_TestTombaSideOfActor)(actor)) {
                    actor->subState = 6;
                    break;
                }
            }
            {
                T4 tb = D_8010A134;
                actor->subState = tb.c[rand() & 3];
            }
        }
        break;
    }
}

/* The Banshee, which stays up over the ground, looks for Tomba. */
void f_UpdateBansheeHovers(u8 *a) {
    s16 w;
    /* He is under it: drop. */
    if (f_CheckBansheeTombaRange(a) > 0) {
        a[6] = 0;
        a[5] = 4;
        return;
    }
    /* He is behind it: turn round. */
    if (!(g_Tomba_appearanceFlags & 0x8200) && a[0xBE] != ((s32(*)())f_TestTombaSideOfActor)(a)) {
        a[6] = 0;
        a[5] = 6;
        return;
    }
    /* far away and off the screen: back to its place */
    if (!(a[3] & 0x80) && a[1] == 0 && f_QuantizeActorDistanceToPoint(a, g_Tomba_x_u8Array, 0) >= 8) {
        f_SetActorAnimation(a, 0xE, 0);
        (*(s16 *)((u8 *)(a) + (0x2E))) = (*(s16 *)((u8 *)(a) + (0x74)));
        (*(s16 *)((u8 *)(a) + (0x36))) = (*(s16 *)((u8 *)(a) + (0x76)));
        f_PlaceActorOnTerrainSurface(a, 0x80, a[0xBE], 0);
        (*(s16 *)((u8 *)(a) + (0x66))) = 0;
        f_ResolveAreaPlaneSurfaceAngles(a);
        w = g_GroundHeight - (*(u16 *)((u8 *)(a) + (0x32)));
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || (*(s16 *)((u8 *)(a) + (0x66))) != w) {
            (*(s16 *)((u8 *)(a) + (0x66))) = w;
            (*(s16 *)((u8 *)((*(u8 **)((u8 *)(a) + (0x104)))) + (0x3A))) = (w * 819) >> 7;
        };
        a[6] = 0;
        a[5] = 0;
        return;
    }
    /* choose a movement */
    switch (a[6]) {
    case 0:
        if (!(rand() & 3)) {
            f_SetActorAnimationIfChanged(a, 0xA, 0);
            a[6]++;
        } else {
            f_SetActorAnimationIfChanged(a, 0, 0);
            a[6] = 2;
        }
        (*(s16 *)((u8 *)(a) + (0x40))) = (rand() & 0x3F) + 0x20;
        (*(s16 *)((u8 *)(a) + (0x68))) = (*(s16 *)((u8 *)((*(u8 **)((u8 *)(a) + (0x104)))) + (0x3A)));
        break;
    case 1: /* stretches and shrinks with its animation */
        if (--(*(s16 *)((u8 *)(a) + (0x40))) < 0) {
            a[6] = 0;
            a[5] = 5;
            break;
        }
        switch ((*(u16 *)((u8 *)((*(u8 **)((u8 *)(a) + (0x38)))) + (0))) - a[0x47]) {
        case 0:
        case 4:
        case 5:
        case 6:
        case 10:
        case 11:
            (*(s16 *)((u8 *)(a) + (0x68))) += 0xA0;
            if ((*(s16 *)((u8 *)(a) + (0x68))) > 0x10CC) {
                (*(s16 *)((u8 *)(a) + (0x68))) = 0x10CC;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 7:
        case 8:
        case 9:
            (*(s16 *)((u8 *)(a) + (0x68))) -= 0xA0;
            if ((*(s16 *)((u8 *)(a) + (0x68))) < 0xE66) {
                (*(s16 *)((u8 *)(a) + (0x68))) = 0xE66;
            }
            break;
        }
        (*(s16 *)((u8 *)((*(u8 **)((u8 *)(a) + (0x104)))) + (0x3A))) = (*(s16 *)((u8 *)(a) + (0x68)));
        break;
    case 2: /* goes up and down over its place */
        (*(s16 *)((u8 *)(a) + (0x42))) = ((*(s16 *)((u8 *)(a) + (0x42))) + (rand() & 0x3F)) & 0xFFF;
        if ((*(s16 *)((u8 *)(a) + (0x40))) != 0) {
            (*(s16 *)((u8 *)(a) + (0x40)))--;
        } else if ((*(s16 *)((u8 *)(a) + (0x42))) < 0x40) {
            (*(s16 *)((u8 *)(a) + (0x42))) = 0;
            a[6] = 0;
            a[5] = 5;
        }
        (*(s16 *)((u8 *)(a) + (0x32))) =
            (*(s16 *)((u8 *)(a) + (0x72))) + (rsin((*(s16 *)((u8 *)(a) + (0x42)))) >> 6);
        f_ResolveAreaPlaneSurfaceAngles(a);
        /* The long part reaches down to the ground. */
        w = g_GroundHeight - (*(u16 *)((u8 *)(a) + (0x32)));
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || (*(s16 *)((u8 *)(a) + (0x66))) != w) {
            (*(s16 *)((u8 *)(a) + (0x66))) = w;
            (*(s16 *)((u8 *)((*(u8 **)((u8 *)(a) + (0x104)))) + (0x3A))) = (w * 819) >> 7;
        };
        break;
    }
}

typedef struct { u8 pad[0x60]; u16 h60; u16 h62; } TS_7848;
void f_UpdateBansheeSinksIntoTheGround(Actor *actor) {
    s16 w;

    switch (actor->step) {
    case 0:
        f_CheckBansheeTombaRange(actor);
        actor->velY = 0x1600;
        do {
            actor->unk50 = 0x580;
        } while (0);
        f_SetActorAnimation(actor, 8, 0);
        actor->step++;
    case 1:
        if (actor->animationDone == 1) {
            f_SetActorAnimation(actor, 9, 4);
            actor->step++;
        }
    case 2:
        actor->velY += actor->unk50;
        if (actor->velY >= 0x4800) {
            actor->velY = 0x4800;
        }
        POS_Y(actor) += actor->velY << 8;
        f_ResolveAreaPlaneSurfaceAngles(actor);
        w = g_GroundHeight - actor->y;
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || actor->unk66 != w) {
            actor->unk66 = w;
            S16_AT(actor->parts[17], 0x3A) = (w * 819) >> 7;
        }
        f_ResolveActorAreaPlanePosition(actor);
        if (actor->onGround != 0 || ((actor->onGround = f_ProbeActorTerrainAlongFacing(actor, 0, 0x80) << 1) != 0)) {
            f_ApplyTerrainProfileOrientationToActor(actor);
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        ((TS_7848 *)actor)->h60 = g_GroundYaw_u16;
        ((TS_7848 *)actor)->h62 = g_GroundPitch_u16;
        if (actor->onGround != 0) {
            if (g_Tomba_u8 != 1) {
                f_SetActorAnimationIfChanged(actor, 0xD, 4);
                actor->timer = (rand() & 0x1F) + 0x32;
            } else {
                f_SetActorAnimationIfChanged(actor, 0xE, 4);
                actor->timer = (rand() & 0x1F) + 0x1E;
            }
            actor->subState = 1;
            actor->step = 2;
        }
        break;
    }
}

typedef struct {
    s16 xl, x, yl, y, zl, z;
} V38A8;
static inline s32 Wall38A8(Actor *actor, s16 dir, s16 d)
{
    if (dir == 0) {
        return 0;
    }
    if (dir < 0) {
        d = -d;
    }
    actor->contactSide = f_ResolveActorRadialTerrainContact(actor, d, 0, actor->unk60);
    if (actor->contactSide == 0) {
        actor->contactSide |= f_ResolveActorRadialTerrainContact(actor, d, 0xFA, actor->unk60) << 1;
        if (actor->contactSide == 0) {
            actor->contactSide |= f_ResolveActorRadialTerrainContact(actor, d, 0x1F4, actor->unk60) << 2;
        }
    }
    return actor->contactSide;
}
static inline void Anim38A8(Actor *actor)
{
    s16 t = actor->unk4E;

    if (actor->mirrored != 0) {
        t = -t;
    }
    if (t > 0) {
        f_SetActorAnimation(actor, 2, 4);
    } else {
        f_SetActorAnimation(actor, 3, 4);
    }
    if (actor->active != 0) {
        f_PlaySoundEffect(0x8F, 0, 0);
    }
}
static inline void Move38A8(Actor *actor)
{
    f_AdvanceActorAlongVelocity(actor, 1);
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    f_ApplyActorOrientationToRotation(actor, 0);
    if (actor->mirrored == 0) {
        actor->unk62 = (s16)actor->speed >> 4;
    } else {
        actor->unk62 = (0x1000 - ((s16)actor->speed >> 4)) & 0xFFF;
    }
    actor->rotZ = actor->unk62;
    if (!(actor->subtype & 0x80)) {
        u16 t;
        s16 d;
        f_ResolveAreaPlaneSurfaceAngles(actor);
        t = g_GroundHeight - 0x2A0;
        d = t - actor->scriptCommand;
        if (d > 0) {
            if (d <= 0x80) {
                actor->scriptCommand = t;
            }
        } else {
            actor->scriptCommand = t;
        }
    }
}
/* The Banshee, which stays up over the ground, moves along: towards its place if it is far from it, else at
 * random, then stops. */
void f_UpdateBansheeAttacks(u8 *a)
{
    V38A8 v;
    s32 f;

    /* Tomba is under it: drop. */
    if (f_CheckBansheeTombaRange(a) > 0) {
        S16_AT(a, 0x62) = 0;
        S16_AT(a, 0x58) = 0;
        a[6] = 0;
        a[5] = 4;
        return;
    }
    switch (a[6]) {
    case 0: /* choose where to: f = how far it is from its place */
        f_ResolveActorAreaPlanePositionAndDirection(a);
        v.x = S16_AT(a, 0x74);
        v.y = S16_AT(a, 0x72);
        v.z = S16_AT(a, 0x76);
        f = 0;
        if (!(a[3] & 0x80)) {
            if (a[3] == 0) {
                f = S16_AT(a, 0x2E) >= 0x3520;
            } else if (S16_AT(a, 0x2E) >= 0x23F0) {
                f = 1;
            }
        }
        if (f == 0) {
            f = f_QuantizeActorDistanceToPoint(a, &v, 0);
        }
        /* back to its place */
        if (f > 0) {
            s32 t;
            if (!(a[3] & 0x40)) {
                if (S16_AT(a, 0x74) < S16_AT(a, 0x2E)) {
                    S16_AT(a, 0x4E) = -0x40;
                } else {
                    S16_AT(a, 0x4E) = 0x40;
                }
                t = S16_AT(a, 0x48);
            } else {
                if (S16_AT(a, 0x76) < S16_AT(a, 0x36)) {
                    S16_AT(a, 0x4E) = -0x40;
                } else {
                    S16_AT(a, 0x4E) = 0x40;
                }
                t = S16_AT(a, 0x4C);
            }
            if (t < 0) {
                S16_AT(a, 0x4E) = -S16_AT(a, 0x4E);
            }
            S16_AT(a, 0x40) = f * 8 + 0x28;
            S16_AT(a, 0x42) = 3;
        } else {
            /* at random, for 30 to 60 frames */
            if (rand() & 1) {
                S16_AT(a, 0x4E) = 0x40;
            } else {
                S16_AT(a, 0x4E) = -0x40;
            }
            S16_AT(a, 0x40) = (rand() & 0x1F) + 0x1E;
            S16_AT(a, 0x42) = 0;
        }
        S16_AT(a, 0x44) = S16_AT(a, 0x4E);
        /* a wall that way: the other one */
        if (Wall38A8(a, S16_AT(a, 0x44), S16_AT(a, 0x80))) {
            S16_AT(a, 0x4E) = -S16_AT(a, 0x4E);
            S16_AT(a, 0x44) = -S16_AT(a, 0x44);
        }
        Anim38A8(a);
        a[6]++;
        break;
    case 1: /* speeding up */
        S16_AT(a, 0x44) += S16_AT(a, 0x4E);
        if (__builtin_abs(S16_AT(a, 0x44)) > 0xC00) {
            if (S16_AT(a, 0x4E) > 0) {
                S16_AT(a, 0x44) = 0xC00;
            } else {
                S16_AT(a, 0x44) = -0xC00;
            }
        }
        Move38A8(a);
        if (Wall38A8(a, S16_AT(a, 0x44), S16_AT(a, 0x80) << 1)) {
            S16_AT(a, 0x40) = 0;
            S16_AT(a, 0x44) = (s16)U16_AT(a, 0x44) >> 1;
        }
        /* too far from its place: stop */
        if (S16_AT(a, 0x42) != 3) {
            v.x = S16_AT(a, 0x74);
            v.y = S16_AT(a, 0x72);
            v.z = S16_AT(a, 0x76);
            f = f_QuantizeActorDistanceToPoint(a, &v, 0);
            if (!(a[3] & 0x80)) {
                s32 c;
                if (a[3] == 0) {
                    c = S16_AT(a, 0x2E) < 0x3520;
                } else {
                    c = S16_AT(a, 0x2E) < 0x23F0;
                }
                if (!c) {
                    f = 2;
                }
            }
            if (f >= 2) {
                S16_AT(a, 0x40) = 0;
                S16_AT(a, 0x42) = 3;
            }
        }
        if (--S16_AT(a, 0x40) < 0) {
            S16_AT(a, 0x4E) = -(S16_AT(a, 0x4E) << 1);
            a[6]++;
        }
        break;
    case 2: /* braking */
        S16_AT(a, 0x44) += S16_AT(a, 0x4E);
        if (S16_AT(a, 0x4E) > 0) {
            if (S16_AT(a, 0x44) >= 0) {
                S16_AT(a, 0x44) = 0;
            }
        } else {
            if (S16_AT(a, 0x44) <= 0) {
                S16_AT(a, 0x44) = 0;
            }
        }
        if (Wall38A8(a, S16_AT(a, 0x44), S16_AT(a, 0x80))) {
            S16_AT(a, 0x44) = 0;
        }
        Move38A8(a);
        /* stopped: turn to Tomba, stay, or go on */
        if (S16_AT(a, 0x44) == 0) {
            if (!(g_Tomba_appearanceFlags & 0x8200) && a[0xBE] != ((s32 (*)())f_TestTombaSideOfActor)(a)) {
                a[6] = 0;
                a[5] = 6;
            } else if ((rand() & 3) == 0 || ++S16_AT(a, 0x42) >= 3) {
                a[6] = 0;
                a[5] = 3;
            } else {
                Anim38A8(a);
                S16_AT(a, 0x4E) = (s16)U16_AT(a, 0x4E) >> 1;
                S16_AT(a, 0x44) = S16_AT(a, 0x4E);
                S16_AT(a, 0x40) = (rand() & 0x1F) + 0x1E;
                a[6] = 1;
            }
        }
        break;
    }
    /* It leans with its speed. */
    if (a[0xBE] == 0) {
        S16_AT(a, 0x32) = S16_AT(a, 0x72) - ((s16)U16_AT(a, 0x44) >> 5);
    } else {
        S16_AT(a, 0x32) = S16_AT(a, 0x72) + ((s16)U16_AT(a, 0x44) >> 5);
    }
}

void f_UpdateBansheeState2_10(u8 *a) {
    switch (a[6]) {
    case 0:
        do {
            a[0x1B] &= 0xBF;
        } while (0);
        f_SetActorAnimationIfChanged(a, 0xF, 4);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 0) != 0) {
            S16_AT(a, 0x48) = -rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = rsin(S16_AT(a, 0x56)) >> 4;
        } else {
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        }
        S16_AT(a, 0x4A) = -0x200;
        S16_AT(a, 0x44) = 0x1000;
        S16_AT(a, 0x40) = 0x5A;
        a[6]++;
        break;
    case 1:
        S16_AT(a, 0x58) += 0x200;
        f_AdvanceActorAlongVelocity(a, 0);
        f_ResolveActorAreaPlanePositionAndDirection(a);
        S16_AT(a, 0x4A) += 0x30;
        if (S16_AT(a, 0x4A) > 0x1000) {
            S16_AT(a, 0x4A) = 0x1000;
        }
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x80, 0) != 0 || --S16_AT(a, 0x40) <= 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
            }
            a[4] = 3;
        }
        break;
    }
}

void f_UpdateBansheeState2_8(u8 *a) {
    s16 w;

    switch (a[6]) {
    case 0:
        if (S16_AT(a, 0x64) != -1) {
            S16_AT(a, 0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            f_ApplyActorOrientationToRotation(a, 0);
        }
        S16_AT(a, 0x62) = 0;
        S16_AT(a, 0x58) = 0;
        f_PlaySoundEffect(0x90, 0, 0);
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, *(s32 *)(a + 0xDC), -0xC8, 0);
            a[0x1B] |= 0x40;
        }
        S16_AT(a, 0x4A) = 0x400;
        S16_AT(a, 0x50) = 0x380;
        f_SetActorAnimationIfChanged(a, 4, 2);
        a[6]++;
    case 1:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 5, 2);
            a[6]++;
        }
    case 2:
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x4000) {
            S16_AT(a, 0x4A) = 0x4000;
        }
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        f_ResolveAreaPlaneSurfaceAngles(a);
        w = g_GroundHeight - U16_AT(a, 0x32);
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || S16_AT(a, 0x66) != w) {
            S16_AT(a, 0x66) = w;
            S16_AT(*(u8 **)(a + 0x104), 0x3A) = (w * 819) >> 7;
        }
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] != 0 || ((a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, 0x80) << 1) != 0)) {
            f_ApplyTerrainProfileOrientationToActor(a);
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
        }
        ((TS_7848 *)a)->h60 = g_GroundYaw_u16;
        ((TS_7848 *)a)->h62 = g_GroundPitch_u16;
        if (a[0x29] != 0) {
            f_SetActorAnimationIfChanged(a, 6, 2);
            a[6] = 3;
            S16_AT(a, 0x40) = 0x5A;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) < 0) {
            do {
                a[0x1B] &= 0xBF;
            } while (0);
            a[0x2B] = 0;
            a[0] = 1;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
}

void f_AdvanceBansheeScroll(s32 arg0);
static inline void Wobble4564(Actor *actor)
{
    s32 t = actor->speed;
    s32 n = (__builtin_abs(t) >> 7) + 8;

    if (t >= 0) {
        n = -n;
    }
    f_AdvanceBansheeScroll(n);
}
/* Lifecycle of the Banshee: it stays up over the ground (part 17 reaches down to it) and drops on Tomba.
 * subState: 0 waits, 1 rests, 2 goes up, 3 stays, 4 drops, 5 moves along, 6 turns round. */
void f_UpdateBansheeActor(u8 *a)
{
    s32 n;
    s32 k;

    switch (a[4]) {
    case 0:
        f_InitializeBansheeActor(a);
        break;
    case 1:
        /* subtype bit 7: the ones of plane 0xE on; only in Tomba's part of the forest */
        if (!(a[3] & 0x80)) {
            if (g_TombaZone_s8Array >= 0xE) {
                return;
            }
        } else {
            if (g_TombaZone_s8Array < 0xE) {
                return;
            }
        }
        if (f_TestAndQueueActorForRenderWithYOffset(a, 0x100) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
        }
        if (g_ScriptedInteractionMode == 0 && g_UsingItem == 0) {
            /* It shakes for a while after a hit. */
            if (a[0x2B] != 0) {
                if (g_FrameCounter_u16 & 1) {
                    S16_AT(a, 0x56) += 0x80;
                } else {
                    S16_AT(a, 0x56) -= 0x80;
                }
                if (--a[0x2B] == 0) {
                    if (a[5] != 6) {
                        f_ApplyActorOrientationToRotation(a, 0);
                    }
                }
            } else {
                switch (a[5]) {
                case 0: /* far: waits until he is near */
                    if (a[3] & 0x80) {
                        a[6] = 0;
                        a[5] = 2;
                        break;
                    }
                    switch (a[6]) {
                    case 0:
                        f_SetActorAnimationIfChanged(a, 0xE, 4);
                        a[6]++;
                    case 1:
                        {
                            Tomba *tomba = g_Tomba;
                            if (AS_S16(tomba->appearanceFlags) & 0x8200) {
                                break;
                            }
                            if (f_QuantizeActorDistanceToPoint(a, POS(tomba), 0) < 4) {
                                a[6] = 0;
                                a[5] = 1;
                            }
                        }
                        break;
                    }
                    break;
                case 1: /* a rest, shorter when he is near */
                    n = f_QuantizeActorDistanceToPoint(a, g_Tomba_x_u8Array, 0);
                    switch (a[6]) {
                    case 0:
                        f_SetActorAnimationIfChanged(a, 0xD, 4);
                        S16_AT(a, 0x40) = (n & 0xFF) << 4;
                        a[6]++;
                        break;
                    case 2:
                        n = 8;
                    case 1:
                        if (S16_AT(a, 0x40) == 0 || --S16_AT(a, 0x40) == 0 || n < 3) {
                            a[6] = 0;
                            a[5] = 2;
                        }
                        break;
                    }
                    break;
                case 2:
                    f_UpdateBansheeRisesFromTheGround(a);
                    break;
                case 3:
                    f_UpdateBansheeHovers(a);
                    break;
                case 4:
                    f_UpdateBansheeSinksIntoTheGround(a);
                    break;
                case 5:
                    f_UpdateBansheeAttacks(a);
                    break;
                case 6: /* turn round */
                    n = a[6];
                    switch (n) {
                    case 0:
                        f_ResolveActorAreaPlanePositionAndDirection(a);
                        S16_AT(a, 0x62) = 0;
                        S16_AT(a, 0x58) = 0;
                        if (a[0xBE] == 0) {
                            S16_AT(a, 0x64) = S16_AT(a, 0x60) + 0x7F8;
                        } else {
                            S16_AT(a, 0x64) = S16_AT(a, 0x60) + 8;
                        }
                        S16_AT(a, 0x64) &= 0xFFF;
                        f_SetActorAnimationIfChanged(a, 2, 4);
                        a[6]++;
                        break;
                    case 1:
                        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x64), S16_AT(a, 0x56), 0xC0);
                        if (S16_AT(a, 0x64) == S16_AT(a, 0x56)) {
                            S16_AT(a, 0x64) = -1;
                            a[0xBE] = 1 - a[0xBE];
                            f_ApplyActorOrientationToRotation(a, 0);
                            a[6] = 0;
                            a[5] = 3;
                        }
                        break;
                    }
                    break;
                }
            }
        }
        if (a[1] != 0) {
            k = a[0x46];
            /* It swings in some animations. */
            if (k >= 2) {
                if (k < 6) {
                    Wobble4564(a);
                } else if (k < 0xD) {
                    if (k >= 8) {
                        Wobble4564(a);
                    }
                }
            }
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
        }
        /* what Tomba has done to it */
        switch (a[5]) {
        case 1: /* grabbed: its long part shrinks */
            switch (a[6]) {
            case 0:
                f_PlaySoundEffect(0x95, 0, 0);
                do {
                    a[0x1B] &= 0xBF;
                } while (0);
                S16_AT(a, 0x84) = 0;
                S16_AT(a, 0x86) = 0x80;
                f_SetActorAnimationIfChanged(a, 9, 6);
                f_AddEvilPigRobePower(8);
                a[6]++;
            case 1:
                {
                    u8 *q = PTR_AT(a, 0x104);
                    U16_AT(q, 0x3A) -= 0x1C0;
                    if (U16_AT(q, 0x3A) >= 0x334) {
                        break;
                    }
                }
                {
                    S16_AT(PTR_AT(a, 0x104), 0x3A) = 0x333;
                    f_SetActorAnimationIfChanged(a, 7, 6);
                    a[6]++;
                }
                break;
            }
            break;
        case 11: /* turned into ice candy */
            if (f_SpawnIceCandyPickup(a, PTR_AT(a, 0xC0), 0) != 0) {
                a[4] = 3;
                return;
            }
        case 2: /* thrown */
        case 3:
        case 10:
            f_UpdateBansheeState2_10(a);
            break;
        case 0: /* hit */
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            f_UpdateBansheeState2_8(a);
            break;
        case 9:
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 3:
        a[0] = 2;
        if (a[0x1B] & 0x40) {
            a[0x1B] &= 0xBF;
        } else {
            f_DestroyActor(a);
        }
        break;
    }
}

void f_FitBansheeTrailToGround(Actor *actor)
{
    s16 d;

    f_ResolveAreaPlaneSurfaceAngles(actor);
    d = *(u16 *)0x1F8001A4 - actor->y;
    if (d > 0x280) {
        d = 0x280;
    } else if (d < 0x80) {
        d = 0x80;
    }
    if (d != 0x280 || actor->unk66 != d) {
        actor->unk66 = d;
        *(s16 *)(actor->parts[17] + 0x3A) = (d * 819) >> 7;
    }
}

typedef struct { u16 *p; s32 pad; } T4C0C;
extern T4C0C D_80148E70_T4C0CArray[];
extern u8 *f_SpawnTransientEffect();
void f_InitializeFlameActor(Actor *actor)
{
    u16 *p;
    u8 *c;
    s32 v;
    T4C0C *q;

    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8014CEF0, 3);
    actor->spriteClut = 0;
    actor->unk47 = 0;
    actor->unk5A = 0;
    actor->partFrame = 0xEC;
    if (!(actor->subtype & 0x80)) {
        actor->unk47 = 0;
    } else if (actor->subtype & 0x40) {
        actor->unk47 = 2;
    } else {
        actor->unk47 = 1;
    }
    actor->flags = 1;
    actor->radius = 0x3C;
    actor->subtype &= 0x3F;
    q = &D_80148E70_T4C0CArray[actor->subtype];
    actor->width = 0x78;
    actor->heightOffset = 0x3C;
    actor->height = 0x78;
    p = q->p;
    actor->x = p[0];
    actor->y = p[1];
    actor->z = p[2];
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    actor->unk7E = 0x1000;
    actor->unk7C = 0x1000;
    S16_AT(actor, 0x7A) = 0x1000;
    actor->unk62 = 0;
    actor->unk64 = 0;
    actor->animation = 0;
    AS_S32(actor->linked) = 0;
    actor->renderMode = 1;
    actor->renderKind = 0xFF;
    c = f_SpawnTransientEffect(0x703, 0);
    if (c != 0) {
        *(u8 **)(c + 0x10) = actor;
        AS_PTR(actor->linked) = c;
    }
    actor->onGround = 0;
    actor->state++;
}

typedef struct {
    s16 *pts;
    u8 n;
} Ent_4d54;
extern Ent_4d54 D_80148E70[];
s32 f_CalculatePitchToPoint();
void f_MoveActorAlongPitchedVelocity(Actor *a, s16 ang, s16 spd);
s32 f_CalculateActorDistance3D();
void f_UpdateFlameState1(u8 *a) {
    s16 pos[6];
    Ent_4d54 *e;
    s16 *pt;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x68) = 0x600;
        S16_AT(a, 0x6A) = (rand() & 0x3FF) + 0x1000;
        S16_AT(a, 0x4E) = (rand() & 0x1F) + 0x20;
        a[5]++;
    case 1:
        S16_AT(a, 0x68) += S16_AT(a, 0x4E);
        if (S16_AT(a, 0x68) >= S16_AT(a, 0x6A)) {
            S16_AT(a, 0x68) = S16_AT(a, 0x6A);
            a[5]++;
        }
        break;
    case 2:
        S16_AT(a, 0x68) -= S16_AT(a, 0x4E);
        if (S16_AT(a, 0x68) <= 0x600) {
            S16_AT(a, 0x68) = 0x600;
            S16_AT(a, 0x40) = (rand() & 0xF) + 8;
            a[5]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
        }
        break;
    }
    e = &D_80148E70[a[3]];
    pt = e->pts + a[0x46] * 3;
    pos[1] = pt[0];
    pos[3] = pt[1];
    pos[5] = pt[2];
    if (!(g_FrameCounter_u16 & 7)) {
        S16_AT(a, 0x64) = f_CalculatePitchToPoint(a, pos);
    }
    S16_AT(a, 0x66) = (__builtin_abs(S16_AT(a, 0x64) - S16_AT(a, 0x62)) >> 5) + 0x20;
    f_StepAngleTowardTarget(a + 0x62, S16_AT(a, 0x64), S16_AT(a, 0x66));
    f_MoveActorAlongPitchedVelocity(a, S16_AT(a, 0x62), S16_AT(a, 0x68) >> 8);
    f_ResolveActorAreaPlanePositionAndDirection(a);
    if ((s16)f_CalculateActorDistance3D(a, pos) <= 0x40) {
        if (!(a[0x5E] & 1)) {
            a[0x46]++;
            if (e->n < a[0x46]) {
                a[0x46] = 0;
            }
        } else {
            a[0x46]--;
            if ((s8)a[0x46] < 0) {
                a[0x46] = e->n;
            }
        }
    }
    S16_AT(a, 0x32) += rsin(g_FrameCounter_u16 << 4) >> 10;
}

void f_UpdateFlameFall(u8 *a) {
    u8 *q;
    s32 t;
    s16 d;

    switch (a[6]) {
    case 0:
        q = *(u8 **)(a + 0x10);
        if (q != 0) {
            q[4] = 3;
        }
        a[0] = 4;
        f_PlaySoundEffect(0x8E, 0, 0);
        a[0xB] = 0x11;
        S16_AT(a, 0x7E) = 0x1000;
        S16_AT(a, 0x7C) = 0x1000;
        S16_AT(a, 0x7A) = 0x1000;
        S16_AT(a, 0x40) = 0xC;
        S16_AT(a, 0x5A) = 0;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x50) = 0x380;
        f_StartActorTimedFrameSequence(a, D_8014CEF0, 2);
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x4000) {
            S16_AT(a, 0x4A) = 0x4000;
        }
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] == 0) {
            a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, 0x50) << 1;
        }
        f_ApplyAreaPlaneDirectionToActor(a);
        U16_AT(a, 0x60) = g_GroundYaw_u16;
        if (a[0x29] != 0) {
            a[6]++;
        }
        break;
    case 3:
        U16_AT(a, 0x7A) -= 0x180;
        if (S16_AT(a, 0x7A) < 0x200) {
            S16_AT(a, 0x7A) = 0x200;
            a[4] = 3;
        }
        U16_AT(a, 0x7C) = U16_AT(a, 0x7E) = U16_AT(a, 0x7A);
        t = (S16_AT(a, 0x7A) * 40) / 4096;
        S16_AT(a, 0x84) = t;
        S16_AT(a, 0x80) = t;
        S16_AT(a, 0x86) = t * 2;
        S16_AT(a, 0x82) = t * 2;
        U16_AT(a, 0x32) += 8;
        d = U16_AT(a, 0x86) - U16_AT(a, 0x84);
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] == 0) {
            a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, d) << 1;
        }
        f_ApplyAreaPlaneDirectionToActor(a);
        U16_AT(a, 0x60) = g_GroundYaw_u16;
        if (a[0x29] == 4) {
            U16_AT(a, 0x32) -= 8;
        }
        break;
    }
}

void f_UpdateFlameActor(Actor *actor)
{
    s32 st = actor->state;
    u8 *p;

    switch (st) {
    case 0:
        f_InitializeFlameActor(actor);
        break;
    case 1:
        switch (actor->unk47) {
        case 0:
            if (g_TombaZone_s8Array >= 6) {
                return;
            }
            break;
        case 1:
            if ((u32)(g_TombaZone_s8Array - 6) >= 8) {
                return;
            }
            break;
        case 2:
            if ((u32)(g_TombaZone_s8Array - 1) < 13) {
                return;
            }
            break;
        }
        if (f_TestAndQueueActorForRender(actor)) {
            f_AdvanceActorTimedFrameSequence(actor);
        }
        if (g_ScriptedInteractionMode == 0 && g_UsingItem == 0) {
            f_UpdateFlameState1(actor);
        }
        actor->onGround = 0;
        break;
    case 2:
        switch (actor->subState) {
        case 0xB:
            switch (actor->step) {
            case 0:
                if (f_SpawnIceCandyPickup(actor, 0, 0)) {
                    p = actor->linked;
                    if (p != 0) {
                        p[4] = 3;
                    }
                    actor->step++;
                } else {
                    if (f_TestAndQueueActorForRender(actor)) {
                        f_AdvanceActorTimedFrameSequence(actor);
                    }
                    actor->subState = 2;
                }
                break;
            case 1:
                actor->state = 3;
                break;
            }
            break;
        case 2:
        default:
            if (f_TestAndQueueActorForRender(actor)) {
                f_AdvanceActorTimedFrameSequence(actor);
            }
            f_UpdateFlameFall(actor);
            actor->onGround = 0;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    s32 x, y, z;
} Vec3w;
void f_InitializeKomaPigForestHandsActor(Actor *actor) {
    s32 i;
    u8 *c;
    u8 *q;

    if (g_FreeModelPartCount < 2) {
        q = (u8 *)&actor->linked;
        if (q != 0) {
            S32_AT(q, 0x10) = 0;
        }
        actor->partCount = 0;
        actor->state = 3;
        return;
    }
    actor->partFrame = 2;
    actor->partCount = 2;
    actor->renderMode = 0;
    actor->scaleZ = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleX = 0x1000;
    for (i = 0; i < 2; i++) {
        c = f_AllocateActorModelPart();
        S32_AT((u8 *)actor + i * 4, 0xC0) = (s32)c;
        S16_AT(c, 6) = -1;
        S16_AT(c, 4) = 0;
        S16_AT(c, 2) = 0;
        S16_AT(c, 0) = 0;
        S16_AT(c, 0x3C) = 0x1000;
        S16_AT(c, 0x3A) = 0x1000;
        S16_AT(c, 0x38) = 0x1000;
        f_SetActorPartModel(c, 0x18, i + 4);
    }
    *(Vec3w *)(POS(actor)) = *(Vec3w *)((u8 *)AS_S32(actor->linked) + 0x2C);
    actor->width = 0x80;
    AS_S32(actor->unk14) = 0;
    actor->radius = 0x40;
    actor->heightOffset = 0x20;
    actor->height = 0x40;
    actor->rotZ = 0;
    actor->rotY = 0;
    actor->rotX = 0;
    actor->contactSide = 0;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->state = 1;
    actor->subState = 0;
    actor->step = 0;
}

#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
extern s16 g_ScratchVectorA_s16Array[];
extern s16 g_ScratchVectorB_s16Array[];
extern u8 g_ScratchMatrix2_u8Array[];
static inline void approach(s16 *q, u16 tgt) {
    s32 d = (s16)(tgt - *(u16 *)q);
    s32 ad = __builtin_abs(d);
    s16 s;
    if (ad >= 5) {
        if (ad >= 0x47) {
            if (d > 0) *q = tgt - 0x46;
            else *q = tgt + 0x46;
        } else {
            s = d >> 3;
            if (__builtin_abs(s) < 4) {
                s = -4;
                if (d > 0) s = 4;
            }
            *q += s;
        }
    } else {
        *q = tgt;
    }
}
void f_UpdateKomaPigForestHandsState1_0(Actor *actor) {
    u8 *p;

    p = actor->linked;
    if (actor->step == 0) {
        actor->flags = 2;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        S16_AT(PART((u8 *)actor, 0), 0) = 0;
        S16_AT(PART((u8 *)actor, 0), 2) = 0x50;
        S16_AT(PART((u8 *)actor, 0), 4) = 0x68;
        S16_AT(PART((u8 *)actor, 1), 0) = 0;
        S16_AT(PART((u8 *)actor, 1), 2) = 0x50;
        S16_AT(PART((u8 *)actor, 1), 4) = -0x68;
        S16_AT(PART((u8 *)actor, 0), 8) = 0;
        S16_AT(PART((u8 *)actor, 0), 0xA) = 0;
        S16_AT(PART((u8 *)actor, 0), 0xC) = 0;
        S16_AT(PART((u8 *)actor, 1), 8) = 0;
        S16_AT(PART((u8 *)actor, 1), 0xA) = 0;
        S16_AT(PART((u8 *)actor, 1), 0xC) = 0;
        actor->timer = 0;
        actor->step++;
    }
    actor->timer += 0x20;
    S16_AT(PART((u8 *)actor, 0), 8) = -0x100 - __builtin_abs(rsin(actor->timer) >> 3);
    S16_AT(PART((u8 *)actor, 1), 8) = __builtin_abs(rsin(actor->timer) >> 3) + 0x100;
    f_StepAngleTowardTarget((u8 *)&actor->rotZ, ((S16_AT(p, 0x44) >> 5) + 0xE80) & 0xFFF, 0x20);
    f_CopyMatrixRotation(S32_AT(p, 0xC0) + 0x18, g_ScratchMatrix1_u8Array_2);
    RotMatrix_gte((u8 *)&actor->rotX, g_ScratchMatrix2_u8Array);
    MulMatrix0(g_ScratchMatrix1_u8Array_2, g_ScratchMatrix2_u8Array, (u8 *)actor->matrix);
    g_ScratchVectorA_s16Array[1] = -0x78;
    g_ScratchVectorA_s16Array[2] = 0;
    g_ScratchVectorA_s16Array[0] = 0;
    f_TransformPointByModelPart(S32_AT(p, 0xC0), g_ScratchVectorA_s16Array, g_ScratchVectorB_s16Array);
    if (actor->y < g_ScratchVectorB_s16Array[1]) {
        actor->y = g_ScratchVectorB_s16Array[1];
    }
    approach((s16 *)((u8 *)&actor->x), g_ScratchVectorB_s16Array[0]);
    approach((s16 *)((u8 *)&actor->y), g_ScratchVectorB_s16Array[1]);
    approach((s16 *)((u8 *)&actor->z), g_ScratchVectorB_s16Array[2]);
    ApplyMatrix((u8 *)actor->matrix, (u8 *)&actor->unk88, (u8 *)&actor->matrixT[0]);
    actor->matrixT[0] += actor->x;
    actor->matrixT[1] += actor->y;
    actor->matrixT[2] += actor->z;
    f_UpdateActorScaledPartTransforms(actor);
}

typedef struct { s32 x, y, z; } V3w;
typedef struct { s16 v[4]; } S8h;
void f_UpdateKomaPigForestHandsState1_1(Actor *actor) {
    Actor *p;
    s32 v;

    p = actor->linked;
    *(V3w *)(POS(actor)) = *(V3w *)(POS(p));
    AS_U16(actor->y) -= 0x50;
    if (p->state == 2) {
        actor->step = 0;
        actor->subState = 4;
        return;
    }
    switch (actor->step) {
    case 0:
        actor->flags = 2;
        actor->mirrored = p->mirrored;
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        S16_AT(PART((u8 *)actor, 0), 0) = 0;
        S16_AT(PART((u8 *)actor, 0), 2) = 0x50;
        S16_AT(PART((u8 *)actor, 0), 4) = 0x68;
        S16_AT(PART((u8 *)actor, 1), 0) = 0;
        S16_AT(PART((u8 *)actor, 1), 2) = 0x50;
        S16_AT(PART((u8 *)actor, 1), 4) = -0x68;
        S16_AT(PART((u8 *)actor, 0), 8) = 0;
        S16_AT(PART((u8 *)actor, 0), 0xA) = 0;
        S16_AT(PART((u8 *)actor, 0), 0xC) = 0;
        S16_AT(PART((u8 *)actor, 1), 8) = 0;
        S16_AT(PART((u8 *)actor, 1), 0xA) = 0;
        S16_AT(PART((u8 *)actor, 1), 0xC) = 0;
        *(S8h *)((u8 *)&actor->rotX) = *(S8h *)((u8 *)&p->rotX);
        actor->unk64 = 0x820;
        actor->timer = 0;
        actor->step++;
    case 1:
        if (f_StepAngleTowardTarget((u8 *)&actor->rotZ, actor->unk64, 0xA0) != 0) {
            if (actor->unk64 == 0x820) {
                actor->unk64 = 0x680;
            } else {
                actor->step++;
            }
        }
        break;
    case 2:
        AS_U16(actor->scaleX) += 0x40;
        if (AS_U16(actor->scaleX) >= 0x157C) {
            actor->unk64 = 0x801;
            actor->scaleX = 0x157C;
            actor->step++;
        }
        actor->scaleY = AS_U16(actor->scaleZ) = AS_U16(actor->scaleX);
        break;
    case 3:
        if (((s32 (*)())f_TestTombaSideOfActor)(p) != p->mirrored) {
            actor->step = 0;
            actor->subState = 4;
            break;
        }
        if (f_StepAngleTowardTarget((u8 *)&actor->rotZ, actor->unk64, 0x100) != 0) {
            if (actor->unk64 == 0x801) {
                v = f_CalculatePitchToPoint(actor, g_Tomba_x_u8Array) - 0x400;
                actor->unk64 = v;
                if (p->mirrored != 0) {
                    actor->unk64 = 0x1000 - v;
                }
                AS_U16(actor->unk64) &= 0xFFF;
            } else {
                actor->step = 0;
                actor->subState = 2;
            }
        }
        break;
    }
    AS_U16(actor->timer) += 0x20;
    S16_AT(PART((u8 *)actor, 0), 8) = -0x100 - __builtin_abs(rsin(actor->timer) >> 3);
    S16_AT(PART((u8 *)actor, 1), 8) = __builtin_abs(rsin(actor->timer) >> 3) + 0x100;
    if (actor->active != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}

s32 f_MoveForestPigHandAndTestHit(Actor *actor)
{
    if (actor->onGround == 1) {
        {
            u16 x = g_TombaX_s8Array;
            u16 y = g_TombaY_u16;
            u16 z = g_TombaZ_s8Array;
            actor->x = x;
            actor->y = y;
            actor->z = z;
        }
        f_MoveActorAlongPitchedVelocity(actor, actor->unk64, -0x50);
        actor->step = 0;
        actor->subState = 5;
        actor->linked->unkBF = 1;
        return 1;
    }
    if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0, 0) != 0 || actor->contactSide != 0) {
        actor->linked->unk47 = 1;
        actor->flags = 2;
        actor->step = 0;
        actor->subState = 3;
        return 2;
    }
    f_MoveActorAlongPitchedVelocity(actor, actor->unk64, actor->speed >> 8);
    f_ResolveActorAreaPlanePositionAndDirection(actor);
    if (actor->mirrored == 0) {
        actor->rotZ = actor->unk64 - 0x400;
    } else {
        actor->rotZ = 0x1400 - actor->unk64;
    }
    actor->rotZ &= 0xFFF;
    return 0;
}

typedef struct {
    s32 x;
    s16 yl;
    s16 yh;
    s32 z;
} V5E7C;
typedef struct {
    u8 pad[0x2C];
    V5E7C v;
} G5E7C;
/* The two hands of the forest Koma Pig fly at Tomba: straight, then a curve, then again at him; they turn round
 * each other. f_MoveForestPigHandAndTestHit = moves them, not 0 if they have caught him or hit something. */
void f_UpdateKomaPigForestHandsState1_2(u8 *a)
{
    V5E7C v;
    u8 *b = PTR_AT(a, 0x10);
    u8 *c;

    /* The Koma Pig is hit: back. */
    if (b[4] == 2) {
        a[0] = 2;
        a[6] = 0;
        a[5] = 3;
        return;
    }
    switch (a[6]) {
    case 0: /* start: aim at him */
        if (PTR_AT(a, 0x14) != 0) {
            PTR_AT(a, 0x14)[4] = 2;
            PTR_AT(a, 0x14) = 0;
        }
        c = f_SpawnTransientEffect(0x700, 0);
        if (c != 0) {
            PTR_AT(c, 0x10) = a;
        }
        PTR_AT(a, 0x14) = c;
        b[0x47] = 0;
        a[0] = 1;
        S16_AT(PTR_AT(a, 0xC0), 8) = -0x4E2;
        S16_AT(PTR_AT(a, 0xC4), 8) = 0x4E2;
        v = ((G5E7C *)g_Tomba)->v;
        v.yh -= 0x28;
        S16_AT(a, 0x64) = f_CalculatePitchToPoint(a, (u8 *)&v);
        a[0xBE] = b[0xBE];
        f_ResolveActorAreaPlanePositionAndDirection(a);
        S16_AT(a, 0x44) = 0x1000;
        S16_AT(a, 0x40) = 0;
        S16_AT(a, 0x42) = 5;
        a[6]++;
    case 1: /* straight on for 5 frames */
        if (f_MoveForestPigHandAndTestHit(a) == 0) {
            if (--S16_AT(a, 0x42) <= 0) {
                if (rand() & 1) {
                    S16_AT(a, 0x68) = 0x140;
                } else {
                    S16_AT(a, 0x68) = -0x140;
                }
                S16_AT(a, 0x66) = S16_AT(a, 0x64) + S16_AT(a, 0x68);
                a[6]++;
            }
        }
        break;
    case 2: /* curve to one side */
        if (f_MoveForestPigHandAndTestHit(a) == 0) {
            if (f_StepAngleTowardTarget(a + 0x64, S16_AT(a, 0x66), 0x20) != 0) {
                S16_AT(a, 0x42) = 5;
                a[6]++;
            }
        }
        break;
    case 3: /* is he still in front? */
        if (f_MoveForestPigHandAndTestHit(a) != 0) {
            break;
        }
        if (--S16_AT(a, 0x42) <= 0) {
            if (((s32 (*)())f_TestTombaSideOfActor)(a) != a[0xBE]) {
                a[6] = 5;
                S16_AT(a, 0x66) -= S16_AT(a, 0x68);
            } else {
                a[6] = 4;
            }
            S16_AT(a, 0x42) = 0x1E;
        }
        S16_AT(a, 0x44) += 0xC0;
        break;
    case 4: /* aim at him again */
        if (((s32 (*)())f_TestTombaSideOfActor)(a) == a[0xBE]) {
            v = ((G5E7C *)g_Tomba)->v;
            v.yh -= 0x28;
            S16_AT(a, 0x66) = f_CalculatePitchToPoint(a, (u8 *)&v);
        }
    case 5: /* faster and faster; after 30 frames back */
        if (f_MoveForestPigHandAndTestHit(a) != 0) {
            break;
        }
        if (--S16_AT(a, 0x42) <= 0) {
            a[0] = 2;
            a[6] = 0;
            a[5] = 3;
            break;
        }
        f_StepAngleTowardTarget(a + 0x64, S16_AT(a, 0x66), 0x20);
        S16_AT(a, 0x44) += 0x180;
        if (S16_AT(a, 0x44) > 0x3800) {
            S16_AT(a, 0x44) = 0x3800;
        }
        break;
    }
    S16_AT(a, 0x40) += 0xC0;
    /* the two parts turn round the middle */
    if (S16_AT(a, 0x48) == 0) {
        S16_AT(PTR_AT(a, 0xC0), 0) = (rsin(S16_AT(a, 0x40)) * 104) >> 12;
        S16_AT(PTR_AT(a, 0xC4), 0) = -(rsin(S16_AT(a, 0x40)) * 104) >> 12;
        S16_AT(PTR_AT(a, 0xC0), 4) = (rcos(S16_AT(a, 0x40)) * 104) >> 12;
        S16_AT(PTR_AT(a, 0xC4), 4) = -(rcos(S16_AT(a, 0x40)) * 104) >> 12;
    } else {
        S16_AT(PTR_AT(a, 0xC0), 0) = (((rsin(S16_AT(a, 0x40)) * 104) >> 12) * S16_AT(a, 0x48)) >> 8;
        S16_AT(PTR_AT(a, 0xC4), 0) = (-((rsin(S16_AT(a, 0x40)) * 104) >> 12) * S16_AT(a, 0x48)) >> 8;
        S16_AT(PTR_AT(a, 0xC0), 4) = (((rcos(S16_AT(a, 0x40)) * 104) >> 12) * S16_AT(a, 0x4C)) >> 8;
        S16_AT(PTR_AT(a, 0xC4), 4) = (-((rcos(S16_AT(a, 0x40)) * 104) >> 12) * S16_AT(a, 0x4C)) >> 8;
    }
    /* They come down to the height of the middle. */
    if (S16_AT(PTR_AT(a, 0xC0), 2) > 0) {
        S16_AT(PTR_AT(a, 0xC0), 2) -= 8;
        if (S16_AT(PTR_AT(a, 0xC0), 2) <= 0) {
            S16_AT(PTR_AT(a, 0xC0), 2) = 0;
        }
        S16_AT(PTR_AT(a, 0xC4), 2) = S16_AT(PTR_AT(a, 0xC0), 2);
    }
    S16_AT(PTR_AT(a, 0xC0), 0xC) = S16_AT(a, 0x40) & 0xFFF;
    S16_AT(PTR_AT(a, 0xC4), 0xC) = -(S16_AT(a, 0x40) & 0xFFF);
    if (a[1] != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

typedef struct { s32 x; union { s32 w; s16 h[2]; } y; s32 z; } V230;
void f_UpdateKomaPigForestHandsState1_3(Actor *actor) {
    u8 *t = actor->linked;
    V230 v;
    s32 ang;
    s32 k;
    switch (actor->step) {
    case 0:
        actor->flags = 2;
        S16_AT(actor->parts[0], 0) = 0;
        S16_AT(actor->parts[0], 2) = 0x50;
        S16_AT(actor->parts[0], 4) = 0x68;
        S16_AT(actor->parts[1], 0) = 0;
        S16_AT(actor->parts[1], 2) = 0x50;
        S16_AT(actor->parts[1], 4) = -0x68;
        S16_AT(actor->parts[0], 8) = 0;
        S16_AT(actor->parts[0], 0xA) = 0;
        S16_AT(actor->parts[0], 0xC) = 0;
        S16_AT(actor->parts[1], 8) = 0;
        S16_AT(actor->parts[1], 0xA) = 0;
        S16_AT(actor->parts[1], 0xC) = 0;
        S16_AT(actor->parts[0], 8) = -0x4E2;
        S16_AT(actor->parts[1], 8) = 0x4E2;
        actor->speed = 0x3C;
        actor->step++;
    case 1:
        v = *(V230 *)(t + 0x2C);
        v.y.h[1] -= 0x50;
        ang = f_CalculatePitchToPoint(actor, &v);
        f_MoveActorAlongPitchedVelocity(actor, (s16)ang, actor->speed);
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        if (AS_U16(actor->scaleX) > 0x1000) {
            AS_U16(actor->scaleX) -= 0x80;
            if (AS_U16(actor->scaleX) <= 0x1000) {
                actor->scaleX = 0x1000;
            }
            actor->scaleY = actor->scaleZ = AS_U16(actor->scaleX);
        }
        if (f_CalculateActorDistance3D(actor, &v) < 0x3D) {
            actor->scaleX = actor->scaleY = actor->scaleZ = 0x1000;
            actor->step = 0;
            actor->subState = 4;
        } else {
            k = ang + 0x400;
            if (actor->mirrored == 0) {
                actor->rotZ = k;
            } else {
                actor->rotZ = 0x1000 - k;
            }
            actor->rotZ &= 0xFFF;
        }
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}

typedef struct { s32 x, y, z; } V262;
void f_UpdateKomaPigForestHandsState1_4(Actor *actor) {
    s32 r;
    *(V262 *)(POS(actor)) = *(V262 *)(AS_PTR(actor->linked) + 0x2C);
    actor->y -= 0x50;
    switch (actor->step) {
    case 0:
        actor->flags = 2;
        if (AS_U16(actor->rotZ) < 0x820) {
            actor->unk64 = 0x820;
        } else {
            actor->unk64 = AS_U16(actor->rotZ);
        }
        S16_AT(actor->parts[0], 0) = 0;
        S16_AT(actor->parts[0], 2) = 0x50;
        S16_AT(actor->parts[0], 4) = 0x68;
        S16_AT(actor->parts[1], 0) = 0;
        S16_AT(actor->parts[1], 2) = 0x50;
        S16_AT(actor->parts[1], 4) = -0x68;
        S16_AT(actor->parts[0], 8) = 0;
        S16_AT(actor->parts[0], 0xA) = 0;
        S16_AT(actor->parts[0], 0xC) = 0;
        S16_AT(actor->parts[1], 8) = 0;
        S16_AT(actor->parts[1], 0xA) = 0;
        S16_AT(actor->parts[1], 0xC) = 0;
        actor->timer = 0;
        actor->step++;
    case 1:
        if (AS_U16(actor->scaleX) > 0x1000) {
            AS_U16(actor->scaleX) -= 0x80;
            if (AS_U16(actor->scaleX) <= 0x1000) {
                actor->scaleX = 0x1000;
            }
            actor->scaleY = actor->scaleZ = AS_U16(actor->scaleX);
        }
        if (f_StepAngleTowardTarget((u8 *)&actor->rotZ, actor->unk64, 0xE0) != 0) {
            if (actor->unk64 == 0) {
                if (actor->unk14 != 0) {
                    actor->unk14[4] = 2;
                    actor->unk14 = 0;
                }
                actor->scaleX = actor->scaleY = actor->scaleZ = 0x1000;
                actor->step = 0;
                actor->subState = 0;
            } else {
                actor->unk64 = 0;
            }
        }
        break;
    }
    actor->timer += 0x20;
    S16_AT(actor->parts[0], 8) = -0x100 - abs(rsin(actor->timer) >> 3);
    S16_AT(actor->parts[1], 8) = abs(rsin(actor->timer) >> 3) + 0x100;
    if (actor->active != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor);
    }
}

static inline s32 Kill6848(Actor *actor)
{
    if (actor->unk14 != 0) {
        actor->unk14[4] = 2;
        actor->unk14 = 0;
        return 1;
    }
    return 0;
}
/* Lifecycle of the two hands of the forest Koma Pig (linked). subState: 0 with it, 1 getting ready, 2 thrown, 3
 * coming back, 4 back, 5 holding Tomba. */
void f_UpdateKomaPigForestHandsActor(Actor *actor)
{
    u8 *b = actor->linked;
    s32 flag;

    switch (actor->state) {
    case 0:
        f_InitializeKomaPigForestHandsActor(actor);
        break;
    case 1:
        actor->active = b[1];
        /* seen when the Koma Pig is seen, or by the part of the forest */
        if (actor->active != 0) {
            f_QueueClass2Or9ActorForRender(actor);
        } else if (b[5] != 5) {
            flag = 1;
            if (!(b[3] & 0x80)) {
                flag = g_TombaZone_s8Array < 7;
            } else {
                if (g_TombaZone_s8Array == 0xE && g_TombaX >= 0x283C) {
                    flag = 0;
                }
                if ((u32)(g_TombaZone_s8Array - 1) < 0xD) {
                    flag = 0;
                }
            }
            if (flag) {
                f_TestAndQueueActorForRender(actor);
            }
        }
        /* its own movement, stopped for a few frames after a hit */
        if (g_ScriptedInteractionMode == 0) {
            if (g_UsingItem == 0) {
            if (actor->hitAngle != 0) {
                actor->hitAngle--;
            } else {
            switch (actor->subState) {
            case 0:
                f_UpdateKomaPigForestHandsState1_0(actor);
                break;
            case 1:
                f_UpdateKomaPigForestHandsState1_1(actor);
                break;
            case 2:
                f_UpdateKomaPigForestHandsState1_2(actor);
                break;
            case 3:
                f_UpdateKomaPigForestHandsState1_3(actor);
                break;
            case 4:
                f_UpdateKomaPigForestHandsState1_4(actor);
                break;
            case 5: /* holding him: the parts closed round him */
                if (actor->step == 0) {
                    S16_AT(actor->parts[0], 0) = 0;
                    S16_AT(actor->parts[0], 2) = 0x50;
                    S16_AT(actor->parts[0], 4) = 0x68;
                    S16_AT(actor->parts[1], 0) = 0;
                    S16_AT(actor->parts[1], 2) = 0x50;
                    S16_AT(actor->parts[1], 4) = -0x68;
                    S16_AT(actor->parts[0], 8) = 0;
                    S16_AT(actor->parts[0], 0xA) = 0;
                    S16_AT(actor->parts[0], 0xC) = 0;
                    S16_AT(actor->parts[1], 8) = 0;
                    S16_AT(actor->parts[1], 0xA) = 0;
                    S16_AT(actor->parts[1], 0xC) = 0;
                    S16_AT(actor->parts[0], 2) = 0;
                    S16_AT(actor->parts[1], 2) = 0;
                    S16_AT(actor->parts[0], 8) = -0x4E2;
                    S16_AT(actor->parts[1], 8) = 0x4E2;
                    actor->rotZ = 0xC00;
                    actor->step++;
                }
                if (actor->active != 0) {
                    f_UpdateActorScaledOffsetModelTransforms(actor);
                }
                break;
            }
            }
            }
        } else {
            /* In a scene, if they have just caught him, they stay on him. */
            if (actor->subState == 2 && actor->onGround == 1) {
                u16 x = g_TombaX;
                u16 y = g_TombaY;
                u16 z = g_TombaZ;
                actor->x = x;
                actor->y = y;
                actor->z = z;
                f_MoveActorAlongPitchedVelocity(actor, actor->unk64, -0x50);
                actor->step = 0;
                actor->subState = 5;
            }
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        break;
    case 2: /* hit: back to the Koma Pig */
        Kill6848(actor);
        actor->linked->unk47 = 1;
        actor->hitAngle = 0;
        actor->step = 0;
        actor->subState = 3;
        actor->state = 1;
        actor->onGround = 0;
        actor->contactSide = 0;
        break;
    case 3: /* gone */
        if (!Kill6848(actor)) {
            f_DestroyActor(actor);
        }
        break;
    }
}

u8 *f_SpawnKomaPigForestHandsActor(Actor *a0)
{
    u8 *r = f_AllocateActorRecordByType(2, 2, 0);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x48;
    r[3] = a0->subtype;
    *(void **)(r + 0x1C) = f_UpdateKomaPigForestHandsActor;
    *(void **)(r + 0x10) = a0;
    return r;
}

void f_SpreadForestPigHands(Actor *actor) {
    if (actor->step == 0) {
        S16_AT(actor->parts[0], 0) = 0;
        S16_AT(actor->parts[0], 2) = 0x50;
        S16_AT(actor->parts[0], 4) = 0x68;
        S16_AT(actor->parts[1], 0) = 0;
        S16_AT(actor->parts[1], 2) = 0x50;
        S16_AT(actor->parts[1], 4) = -0x68;
        S16_AT(actor->parts[0], 8) = 0;
        S16_AT(actor->parts[0], 0xA) = 0;
        S16_AT(actor->parts[0], 0xC) = 0;
        S16_AT(actor->parts[1], 8) = 0;
        S16_AT(actor->parts[1], 0xA) = 0;
        S16_AT(actor->parts[1], 0xC) = 0;
        S16_AT(actor->parts[0], 2) = 0;
        S16_AT(actor->parts[1], 2) = 0;
        S16_AT(actor->parts[0], 8) = -0x4E2;
        S16_AT(actor->parts[1], 8) = 0x4E2;
        actor->rotZ = 0xC00;
        actor->step = (u8) (actor->step + 1);
    }
    if (actor->active != 0) {
        f_UpdateActorScaledOffsetModelTransforms(actor, actor);
    }
}

typedef struct { u8 f0[0x140]; u16 h140; } Tm;
typedef struct { s32 x; s16 ylo; u16 yhi; s32 z; } V3;
typedef struct { u8 f0[5]; u8 b5; u8 f6[0x28]; u16 h2E; u16 h30; u16 h32; u16 h34; u16 h36; u8 f38[0xC]; s16 h44; s16 h46; s16 h48; s16 h4A; u8 f4C[0x14]; s16 h60; } Ob;
extern u8 D_8010A1EC[];
/* The character throws the blue paint (item 0x30) up, and it falls on Tomba, who turns blue. Returns 1 at
 * the end. */
s32 f_ThrowPaintToPainterScriptStep(u8 *a)
{
    V3 pos;
    Actor *o = g_SpawnedPickup_u8Ptr;
    u8 *p;
    s32 v;

    switch (a[0x78]) {
    case 0: /* take it from him */
        o = f_SpawnAreaLinkedItemPickupActor(a, 0x30);
        if (o == 0) {
            break;
        }
        g_SpawnedPickup_u8Ptr = o;
        ((Ob *)o)->h60 = 0;
        ((Ob *)o)->h2E = g_TombaX_s8Array;
        ((Ob *)o)->h32 = g_TombaY_u16;
        ((Ob *)o)->h36 = g_TombaZ_s8Array;
        ((Ob *)o)->b5 = 1;
        ((Ob *)o)->h4A = -0x2C00;
        ((Ob *)o)->h44 = 0x240;
        {
        u8 *t = g_Tomba;
        U16_AT(a, 0x56) = ((Tm *)t)->h140;
        S16_AT(a, 0x48) = rcos(-S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4C) = rsin(-S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x44) = -0x480;
        f_SetActorAnimationIfChanged(a, 0xF, 4);
        f_StartTombaScriptedAnimation(t, 0x57, 4);
        f_PlaySoundEffect(0x32, 0, 0x14);
        D_800E807E = 1;
        }
        a[0x78]++;
        break;
    case 1: /* step back */
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0x13, 4);
            a[0x78]++;
        }
        f_AdvanceActorAlongVelocity(a, 1);
    case 2: /* it goes up, turning */
        o->rotZ = (AS_U16(o->rotZ) + 0x100) & 0xFFF;
        AS_U16(o->velY) += AS_U16(o->speed);
        if (o->velY >= 0) {
            if (o->rotZ >= 0x800) {
                AS_U16(o->rotZ) -= 0x1000;
            }
            f_SetActorAnimationIfChanged(a, 0x13, 4);
            f_StartTombaScriptedAnimation(g_Tomba, 0xB4, 4);
            D_800E807E = 0;
            a[0x78]++;
        }
        POS_Y(o) += o->velY << 8;
        break;
    case 3: /* upside down: it pours */
        v = (AS_U16(o->rotZ) + 0x100) & 0xFFF;
        o->rotZ = v;
        if (v < 0x800) {
            return 0;
        }
        o->rotZ = 0x800;
        pos = *(V3 *)(POS(o));
        pos.yhi += 0xD2;
        p = f_SpawnMovingTransientEffectAtFixedPosition(0x70A, &pos, -0x14, D_8010A1EC);
        if (p != 0) {
            p[0x28] |= 0x80;
        }
        p = f_SpawnTransientEffectAtFixedPosition(0x70B, &pos, -0x14);
        if (p != 0) {
            p[0x28] |= 0x80;
        }
        S16_AT(a, 0x40) = 0;
        f_PlaySoundEffect(7, 7, 0);
        a[0x78]++;
        break;
    case 4: /* Keep his own colour and turn him blue. */
        if (++S16_AT(a, 0x40) < 3) {
            return 0;
        }
        {
            u8 *t = g_Tomba;
            S16_AT(a, 0x60) = t[0x18] | (t[0xD] << 8);
            S16_AT(a, 0x62) = t[0x1A] | (t[0x19] << 8);
            t[0xD] = 0x32;
            t[0x19] = 0x20;
            t[0x18] = 0x20;
            t[0x1A] = 0x7F;
        }
        a[0x78]++;
        break;
    case 5: /* it falls to the ground */
        AS_U16(o->velY) += AS_U16(o->speed);
        POS_Y(o) += o->velY << 8;
        if (o->y >= -0x1549) {
            o->behaviour = 5;
            o->rotZ = 0;
            o->subState = 0;
            o->unk60 = 0x40;
            f_StartTombaScriptedAnimation(g_Tomba, 0xC8, 4);
            return 1;
        }
        break;
    }
    return 0;
}

M2C_UNK f_SetActorAnimationIfChanged(Actor *, M2C_UNK, M2C_UNK);
M2C_UNK f_StartTombaScriptedAnimation(M2C_UNK *, M2C_UNK, M2C_UNK);
M2C_UNK f_RemoveItemWithoutMessage(M2C_UNK, M2C_UNK);
M2C_UNK f_QueueItemMessage(M2C_UNK, M2C_UNK);
extern void *g_SpawnedPickup;
s32 f_GivePaintToPainterScriptStep(Actor *actor) {
    u8 *s = g_SpawnedPickup;
    switch (actor->interaction) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 4);
        s[5] = 0;
        s[0x5E] = 0;
        f_QueueItemMessage(0x30, 4);
        f_RemoveItemWithoutMessage(0x30, 1);
        actor->interaction++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimationIfChanged(actor, 0xC, 4);
            actor->interaction++;
        }
        break;
    case 2:
        if ((actor->sequence)[4] != 0) {
            s[4] = 2;
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            actor->interaction++;
        }
        break;
    case 3:
        if (actor->animationDone == 1) {
            f_SetActorAnimationIfChanged(actor, 0x17, 4);
            actor->interaction++;
        }
        break;
    case 4:
        if (!(g_PresentationBusyFlags & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8010A220[];
#define Aim7284(a, tx, ty, tz)                                                                                         \
    {                                                                                                                  \
        u8 *g_ = g_Tomba;                                                                                           \
        s32 dz_ = (s16)(tz - U16_AT(g_, 0x36));                                                                            \
        s32 dx_ = (s16)(tx - U16_AT(g_, 0x2E));                                                                            \
        s32 ang_ = (s16)-ratan2(dz_, dx_);                                                                      \
        s32 d_, dy_;                                                                                                   \
        S16_AT(a, 0x48) = rcos(ang_) >> 4;                                                                         \
        S16_AT(a, 0x4C) = -rsin(ang_) >> 4;                                                                        \
        d_ = SquareRoot0(dx_ * dx_ + dz_ * dz_);                                                                     \
        dy_ = ty - U16_AT(g_, 0x32);                                                                                       \
        S16_AT(a, 0x4A) = -rsin(-ratan2((s16)dy_, (s16)d_)) >> 4;                                           \
    }
/* The character with the blue paint hits Tomba: spins him round, throws him against the wall, and he falls
 * and rolls back. Returns 1 at the end. */
s32 f_PainterSpinsTombaScriptStep(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *c;
    u8 *e;
    u8 *st;

    switch (actor->interaction) {
    case 0: /* start */
        f_PlaySoundEffect(6, 4, -0x14);
        D_1F800184 = 1;
        f_SetActorAnimationIfChanged(actor, 0x1A, 4);
        f_StartTombaScriptedAnimation(tomba, 0xEB, 4);
        actor->velY = 0;
        tomba->subState = 0x21;
        tomba->step = 0;
        actor->interaction++;
        break;
    case 1: /* turning faster and faster with him */
        actor->velY += 4;
        if (actor->velY > 0x80) {
            actor->velY = 0x80;
        }
        actor->rotY -= AS_U16(actor->velY);
        /* let go: he flies to the wall */
        if (actor->rotY <= 0x1B8) {
            f_PlaySoundEffect(6, 0xC, -0x14);
            f_StartTombaScriptedAnimation(tomba, 0x71, 0);
            Aim7284((u8 *)actor, 0x5759, -0x1583, 0x3F8B)
            S16_AT(actor, 0x44) = 0x1800;
            actor->rotY = 0x1B8;
            f_SetActorAnimationIfChanged(actor, 0x17, 4);
            actor->interaction++;
        }
        tomba->rotY = (AS_U16(actor->rotY) - 0x400) & 0xFFF;
        tomba->x = AS_U16(actor->x) + (rcos(actor->rotY) >> 4);
        tomba->z = AS_U16(actor->z) - (rsin(actor->rotY) >> 4);
        break;
    case 2: /* flying */
        f_StepAngleTowardTarget((u8 *)&actor->rotY, 0xED0, 0x80);
        f_StepAngleTowardTarget(g_CurrentScriptActor_s8Array + 0x56, 0xED0, 0x80);
        S16_AT(actor, 0x44) += 0x180;
        POS_X(tomba) += actor->velX * S16_AT(actor, 0x44);
        POS_Y(tomba) += actor->velY * S16_AT(actor, 0x44);
        POS_Z(tomba) += actor->velZ * S16_AT(actor, 0x44);
        /* against the wall: he gets his own colour back, and the camera shakes */
        if (tomba->z < 0x3F8B) {
            return 0;
        }
        f_PlaySoundEffect(0x32, -0x11, 0);
        e = f_SpawnMovingTransientEffectAtFixedPosition(0x70A, POS(tomba), -0x1E, D_8010A220);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        e = f_SpawnTransientEffectAtFixedPosition(0x70B, POS(tomba), -0x1E);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        tomba->renderMode = AS_U16(actor->unk60) >> 8;
        tomba->tintR = U8_AT(actor, 0x60);
        tomba->tintG = AS_U16(actor->unk62) >> 8;
        tomba->tintB = U8_AT(actor, 0x62);
        st = (u8 *)&g_GameState;
        st[0x63] |= 4;
        actor->timer = 0;
        tomba->x = 0x5759;
        tomba->y = -0x1583;
        tomba->z = 0x3F8B;
        f_StartTombaScriptedAnimation(tomba, 0xED, 4);
        c = D_1F8000DC;
        actor->unk4E = U16_AT(c, 2);
        actor->unk50 = U16_AT(c, 6);
        actor->unk52 = U16_AT(c, 0xA);
        f_StartControllerVibration(0, 0, 0xFA, 0x1E);
        actor->interaction++;
        break;
    case 3: /* stuck to it for 30 frames */
        tomba->x = 0x5759;
        tomba->y = -0x1583;
        tomba->z = 0x3F8B;
        c = D_1F8000DC;
        S16_AT(c, 2) = AS_U16(actor->unk4E);
        S16_AT(c, 6) = AS_U16(actor->unk50);
        S16_AT(c, 0xA) = AS_U16(actor->unk52);
        actor->timer++;
        if (actor->timer >= 0x1F) {
            f_StartTombaScriptedAnimation(tomba, 0xEC, 4);
            actor->velY = 0x800;
            actor->interaction++;
            break;
        }
        if ((actor->timer & 7) == 0) {
            f_PlaySoundEffect(0x32, -0x11, 0);
        }
        S16_AT(c, 2) += 0x3F - (rand() & 0x7F);
        S16_AT(c, 6) += 0x3F - (rand() & 0x7F);
        S16_AT(c, 0xA) += 0x3F - (rand() & 0x7F);
        if (actor->timer >= 8) {
            return 0;
        }
        tomba->x += 0x10 - (rand() & 0x1F);
        tomba->y += 0x10 - (rand() & 0x1F);
        tomba->z += 0x10 - (rand() & 0x1F);
        break;
    case 4: /* falling */
        actor->velY += 0xA8;
        POS_Y(tomba) += actor->velY << 8;
        if (tomba->y < -0x14CC) {
            return 0;
        }
        {
            s32 y;
            Aim7284((u8 *)actor, 0x5698, -0x14CC, 0x3E79)
            S16_AT(actor, 0x44) = 0x1400;
            y = -0x14CC;
            tomba->y = y;
        }
        f_StartTombaScriptedAnimation(tomba, 0x5A, 4);
        actor->interaction++;
        break;
    case 5: /* rolling to his place */
        if ((g_FrameCounter_u16 & 7) == 0) {
            f_PlaySoundEffect(0x10, 0, 0);
        }
        POS_X(tomba) += actor->velX * S16_AT(actor, 0x44);
        POS_Z(tomba) += actor->velZ * S16_AT(actor, 0x44);
        tomba->rotZ = (AS_U16(tomba->rotZ) - 0x200) & 0xFFF;
        if (tomba->z < 0x3E7A) {
            D_1F800184 = 0;
            f_StartTombaScriptedAnimation(tomba, 0xEC, 4);
            tomba->x = 0x5698;
            tomba->z = 0x3E79;
            tomba->rotZ = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800A3D40[];
extern u8 D_80148ECC[];
extern u8 D_80148F74[];
extern u8 D_80148F84[];
extern u8 D_80148FB4[];
/* Runs the More Blue for the Picture NPC dialogue state machine. It records the conversation bit, selects
 * branches from Blue Fruit ownership and event completion, and falls back to Crying Door-aware post-event
 * dialogue. */
void f_RunMoreBlueForPictureNpcInteraction(Actor *actor)
{
    actor->active = 1;
    f_QueueClass2Or9ActorForRender(actor);
    switch (actor->subState) {
    case 0: /* which part of the quest */
        if (g_GameState.pad1[0x62] == 0xFF) {
            actor->subState = 3;
        } else if (!(g_GameState.pad1[0x62] & 2)) {
            actor->subState = 1;
        } else if (g_GameState.pad1[0x273] != 0) {
            actor->subState = 2;
        } else {
            actor->subState = 3;
        }
        actor->subStep = 0;
        actor->step = 0;
        actor->scriptStatus = 0xFF;
        break;
    case 1: /* the first talk, by himself; bit 1 = done */
        switch (actor->step) {
        case 0:
            if (g_ScriptedInteractionMode == 0 && !(g_Tomba_appearanceFlags & 0x8200)) {
                f_BeginScriptedInteractionAudio(1, 3);
                f_LoadActorScript(actor, D_80148ECC);
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                g_GameState.pad1[0x62] |= 2;
                /* whether Tomba has the blue paint already */
                if (g_GameState.pad1[0x273] == 0) {
                    f_EndScriptedInteractionAudio();
                    actor->step = 0;
                    actor->subState = 3;
                } else {
                    f_LoadActorScript(actor, D_80148FB4);
                    actor->subState = 4;
                    actor->step = 0;
                    actor->scriptStatus = 2;
                }
            }
            break;
        }
        break;
    case 2: /* he has it */
        if (g_ScriptedInteractionMode == 0 && !(g_Tomba_appearanceFlags & 0x8200)) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_80148FB4);
            actor->subState = 4;
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 3: /* later talks, when Tomba comes */
        switch (actor->step) {
        case 0:
            if (actor->hitAngle == 3) {
                f_BeginScriptedInteractionAudio(1, 3);
                f_LoadActorScript(actor, D_800A3D40);
                actor->subStep = 0;
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 1: /* by the events that are finished */
            if (actor->scriptStatus == 0xFF) {
                switch (actor->subStep) {
                case 0:
                    if (g_GameState.pad1[0x62] != 0xFF) {
                        f_LoadActorScript(actor, D_80148F74);
                    } else {
                        if (g_GameState.pad1[0x9A] == 0xFF) {
                            actor->dialogue = 0xE;
                        } else {
                            actor->dialogue = 0xD;
                        }
                        f_LoadActorScript(actor, D_80148F84);
                    }
                    actor->scriptStatus = 2;
                    actor->subStep++;
                    break;
                case 1:
                    actor->step = 0;
                    break;
                }
            }
            break;
        }
        break;
    case 4: /* after giving it */
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            actor->subState = 3;
        }
        break;
    case 5:
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80141E18[];
/* Scripted NPC lifecycle whose model, animation, and interaction behavior are selected by More Blue for the
 * Picture event state. */
void f_UpdateMoreBlueForPictureNpcActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_80141E18) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014D014, D_800A3D18);
        actor->flags = 9;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0xC0;
        actor->height = 0x160;
        actor->zone = 5;
        actor->rotY = 0xDB6;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->restAnimation = 0x17;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
        if (g_EventMoreBlueForThePicture != 0xFF) {
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 0xB7, 0);
        } else {
            f_SetActorAnimation(actor, 0x17, 0);
        }
        actor->state++;
        break;
    case 1:
        f_RunMoreBlueForPictureNpcInteraction(actor);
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

/* Counts +0x72 down. Returns 1 at zero or when a scene takes control of Tomba. */
s32 f_TickActorDelay2(void *arg0) {
    u16 temp_v0;

    if ((g_TombaCutsceneControl != 0) || (temp_v0 = U16_AT(arg0, 0x72), U16_AT(arg0, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

s32 f_HoldPaintedTombaScriptStep(u8 *p)
{
    Tomba *tomba = g_Tomba;

    if (*(s16 *)(p + 0x72) == 0) {
        f_StartTombaScriptedAnimation(tomba, 0xB9, 4);
        D_1F800184 = 2;
    } else {
        D_1F800184 = 0;
    }
    return 1;
}

void f_DrawFishingLineSegment(s32 xy0, s32 xy1, s32 otz) {
    LineG3 *p;
    DrMode *q;

    p = (LineG3 *)g_UiPrimitiveCursor_u8Ptr;
    *(s32 *)&p->r0 = 0x8000;
    *(s32 *)&p->r1 = 0xFF00;
    ((PrimTag *)p)->len = 7;
    ((PrimTag *)p)->code = 0x58;
    p->pad = 0x55555555;
    *(s32 *)&p->x0 = xy0;
    *(s32 *)&p->x2 = xy1;
    *(s32 *)&p->r2 = 0;
    p->p2 = 0;
    *(s32 *)&p->x1 = (xy0 + xy1) / 2;
    ((PrimTag *)p)->code |= 2;
    primAdd(g_RenderOrderingTables_u32Ptr + otz, p);
    g_UiPrimitiveCursor_u8Ptr += sizeof(LineG3);
    q = (DrMode *)g_UiPrimitiveCursor_u8Ptr;
    SetDrawMode(q, 0, 0, 0x120, 0);
    primAdd(g_RenderOrderingTables_u32Ptr + otz, q);
    g_UiPrimitiveCursor_u8Ptr += sizeof(DrMode);
}

void f_UpdateQuestNpcLineActor(Actor *actor) {
    s16 v[4];
    s32 xy0;
    s32 xy1;
    s32 z;
    u8 *b = actor->linked;
    switch (actor->state) {
    case 0:
        actor->unk60 = 0x25B5;
        actor->state = 1;
        actor->unk64 = 0x20DE;
    case 1:
        if (b[0x5F] == 0 || g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        actor->x = *(u16 *)(*(u8 **)(b + 0xDC) + 0x2C);
        actor->y = *(u16 *)(*(u8 **)(b + 0xDC) + 0x30);
        actor->z = *(u16 *)(*(u8 **)(b + 0xDC) + 0x34);
        switch (actor->subState) {
        case 0:
            actor->subState = 1;
            actor->unk62 = actor->y;
        case 1:
            if (actor->unk62 < -0x1738) {
                actor->subState++;
            } else {
                actor->unk62 -= 0x60;
            }
            break;
        case 2:
            break;
        }
        SetRotMatrix(g_ViewMatrix_u8Array);
        SetTransMatrix(g_ViewMatrix_u8Array);
        v[0] = actor->x;
        v[1] = actor->y;
        v[2] = actor->z;
        z = f_ProjectPointToScreen(v, &xy0);
        f_ProjectPointToScreen((u8 *)&actor->unk60, &xy1);
        if (z > 0) {
            f_DrawFishingLineSegment(xy0, xy1, z);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_DonglinStoryGuideInitialScript[];
extern u8 g_DonglinStoryGuideProgressScript[];
extern u8 g_DonglinStoryGuideSpiritsEyeScript[];
extern u8 g_DonglinStoryGuideGuardsActiveScript[];
extern u8 g_DonglinStoryGuideGuardsCompleteScript[];
extern u8 g_DonglinStoryGuideRockCrabsCompleteScript[];
extern u8 g_DonglinStoryGuidePurifiedScript[];
extern u8 g_EventKillTheGuards;
extern u8 D_800BFA1B;
static inline s32 anim_r(Actor *actor, u8 *t, s32 k) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, k);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8014D014, t);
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
static inline void anim(Actor *actor, u8 *t, s32 k)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, k);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_8014D014, t);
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
}
/* Runs the mode-zero Donglin quest-guide dialogue state machine. It selects scripts from purification,
 * Spirit's Eye, Kill the Guards, Rock Crab, and local Donglin progress state, and records completion of the
 * initial guide exchange. */
void f_UpdateDonglinStoryGuideQuestRole(Actor *actor)
{
    u8 *g;

    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (*(u16 *)(g + 0x5E6) & 0x40) {
            actor->subState = 7;
        } else if (g[0x65] == 0xFF) {
            actor->subState = 6;
        } else if (g[0x61] == 0xFF) {
            actor->subState = 5;
        } else if (g[0x61] != 0) {
            actor->subState = 4;
        } else if (g[0x60] != 0) {
            actor->subState = 3;
        } else if (g[0x1AB] == 1) {
            actor->subState = 2;
        } else {
            actor->subState = 1;
        }
        break;
    case 1:
        if (g_EventPutInTheSpiritsEye != 0) {
            actor->subState += 2;
        } else if (anim_r(actor, g_DonglinStoryGuideInitialScript, 2) != 0) {
            D_800BFA1B = 1;
            actor->subState++;
        }
        break;
    case 2:
        if (g_EventPutInTheSpiritsEye != 0) {
            actor->subState++;
        } else {
            anim(actor, g_DonglinStoryGuideProgressScript, 2);
        }
        break;
    case 3:
        if (g_EventKillTheGuards != 0) {
            actor->subState++;
        } else {
            anim(actor, g_DonglinStoryGuideSpiritsEyeScript, 2);
        }
        break;
    case 4:
        if (g_EventKillTheGuards == 0xFF) {
            actor->subState++;
        } else {
            anim(actor, g_DonglinStoryGuideGuardsActiveScript, 2);
        }
        break;
    case 5:
        anim(actor, g_DonglinStoryGuideGuardsCompleteScript, 1);
        break;
    case 6:
        anim(actor, g_DonglinStoryGuideRockCrabsCompleteScript, 1);
        break;
    case 7:
        anim(actor, g_DonglinStoryGuidePurifiedScript, 1);
        break;
    }
}

extern u8 D_801494C8[];
/* Script callback that accelerates and decelerates angular motion around a saved position, selects animation
 * by angular sector, alternates direction, and returns one after its bounded orbit cycles finish. */
s32 f_RunDonglinQuestNpcOrbitMotion(u8 *a) {
    u8 *tbl;
    s32 d;
    s16 e;
    s16 k;

    switch (a[7]) {
    case 0:
        S16_AT(a, 0x44) = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x40) = 0;
        a[7]++;
        f_PlaySoundEffect(6, 3, -0x14);
    case 1:
        S16_AT(a, 0x44) += 8;
        if (S16_AT(a, 0x44) > 0x80) {
            S16_AT(a, 0x44) = 0x80;
        }
        S16_AT(a, 0x4E) -= S16_AT(a, 0x44);
        if (S16_AT(a, 0x4E) < 0) {
            if (++S16_AT(a, 0x40) >= 6) {
                a[0xBF]++;
                if (a[0x47] == 1) {
                    a[0x5E] = 0;
                } else {
                    a[0x5E] = 1;
                }
            }
            a[7]++;
            if (S16_AT(a, 0x40) >= 3) {
                f_PlaySoundEffect(6, 3, -0x14);
            }
        }
        break;
    case 2:
        S16_AT(a, 0x44) -= 8;
        if (S16_AT(a, 0x44) < 0) {
            S16_AT(a, 0x44) = 0;
            a[7]++;
        }
        S16_AT(a, 0x4E) -= S16_AT(a, 0x44);
        if (a[0xBF] != 0) {
            if (a[0xBF] >= 4) {
                a[0xBF] = 0;
                a[7] = 0;
                return 1;
            }
            a[0xBF]++;
        }
        break;
    case 3:
        S16_AT(a, 0x44) += 8;
        if (S16_AT(a, 0x44) > 0x80) {
            S16_AT(a, 0x44) = 0x80;
        }
        S16_AT(a, 0x4E) += S16_AT(a, 0x44);
        if (S16_AT(a, 0x4E) > 0) {
            a[7]++;
            if (S16_AT(a, 0x40) >= 3) {
                f_PlaySoundEffect(6, 3, -0x14);
            }
        }
        break;
    case 4:
        S16_AT(a, 0x44) -= 8;
        if (S16_AT(a, 0x44) < 0) {
            S16_AT(a, 0x44) = 0;
            a[7] = 1;
        }
        S16_AT(a, 0x4E) += S16_AT(a, 0x44);
        break;
    }
    if (a[0x47] != 0) {
        S16_AT(a, 0x58) = U16_AT(a, 0x4E);
        S16_AT(a, 0x2E) = U16_AT(a, 0x48);
        S16_AT(a, 0x32) = U16_AT(a, 0x4A);
        S32_AT(a, 0x2C) += (rsin(S16_AT(a, 0x58)) * 3) << 12;
        S32_AT(a, 0x30) += (rcos(S16_AT(a, 0x58)) * 3) << 12;
    } else {
        S16_AT(a, 0x58) = U16_AT(a, 0x4E);
        S16_AT(a, 0x2E) = U16_AT(a, 0x48);
        S16_AT(a, 0x32) = U16_AT(a, 0x4A);
        S32_AT(a, 0x2C) += (rsin(-S16_AT(a, 0x58)) * 3) << 12;
        S32_AT(a, 0x30) += (rcos(-S16_AT(a, 0x58)) * 3) << 12;
    }
    tbl = D_801494C8;
    e = abs(S16_AT(a, 0x58));
    if (e >= 0xE2) {
        k = 3;
    } else if (e >= 0x97) {
        k = 2;
    } else {
        k = e >= 0x4C;
    }
    if (S16_AT(a, 0x58) < 0) {
        k = 0xF - k;
    }
    f_SetActorAnimationIfChanged(a, tbl[k], 4);
    return 0;
}

extern s32 g_FileTableEntry4_s32;
extern u8 D_80017FE8[];
extern s16 D_800E8046;
void f_UpdateQuestNpcLineActor();
/* Script callback that turns the quest NPC, swaps presentation resources, spawns a linked helper, coordinates
 * letterbox and camera offsets, moves the actor vertically, and returns one when the sequence resets. */
s32 f_RunDonglinQuestNpcRiseAndCameraSequence(u8 *a) {
    Actor *e;

    switch (a[0x78]) {
    case 0:
        if (f_StepActorYawTowardAngle(a, (a[0x47] == 1) << 11, 0x80)) {
            a[0x78]++;
            S32_AT(a, 0x3C) = g_FileTableEntry4_s32;
            S32_AT(a, 0x7C) = (s32)D_80017FE8;
            f_SetActorAnimationIfChanged(a, 2, 0);
            S16_AT(a, 0x40) = 0x14;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 0x54, 8);
            a[0x5F] = 1;
            e = f_AllocateActor(a, 0, 3, 0x18);
            if (e != NULL) {
                AS_S32(e->callback) = (s32)f_UpdateQuestNpcLineActor;
                e->poolFlags |= 0x80;
            }
            f_PlaySoundEffect(0xC, -2, -0x14);
        }
        break;
    case 2:
        if (a[0x79] == 2) {
            u8 *g;
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 0xD7, 4);
            g = g_CameraState_u8Array;
            S16_AT(g, 0x6E) = -0x100;
            if (a[0x47] == 1) {
                S16_AT(g, 0x70) = 0x300;
            } else {
                S16_AT(g, 0x70) = 0x500;
            }
            D_800E8046 = U16_AT(a, 0x32) - 0x258;
        }
        break;
    case 3:
        if (g_ScriptedInteractionMode == 0 || D_800E806E == 3) {
            f_SetActorAnimationIfChanged(a, 0xDA, 8);
            S16_AT(a, 0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            u8 *g;
            s32 x;
            s32 z;
            x = U16_AT(a, 0x2E);
            z = U16_AT(a, 0x36);
            a[0x78] = 0;
            S16_AT(a, 0x48) = x;
            S16_AT(a, 0x4A) = U16_AT(a, 0x32) - 0x300;
            S16_AT(a, 0x4C) = z;
            g = g_CameraState_u8Array;
            S16_AT(g, 0x6E) = -0x80;
            S16_AT(g, 0x3E) = U16_AT(a, 0x32);
            return 1;
        }
        S16_AT(a, 0x32) -= 0xC;
        break;
    }
    return 0;
}

extern u8 *g_FileTableEntry14;
extern u8 *g_FileTableEntry4;
/* Script callback that turns the NPC, alternates between the ordinary and secondary presentation resources,
 * toggles its direction selector, and returns one after the swap completes. */
s32 f_RunDonglinQuestNpcTurnAndModelSwap(Actor *actor)
{
    __typeof__(g_FileTableEntry14) rs_l3;
    __typeof__(g_FileTableEntry4) rs_l7;
    switch (actor->interaction) {
    case 0:
        actor->interaction = 1;
        rs_l3 = g_FileTableEntry14;
        PTR_AT(actor, 0x7C) = D_8014D014;
        AS_PTR(actor->resource) = rs_l3;
        f_SetActorAnimationIfChanged(actor, 0, 0);
        break;
    case 1:
        if (f_StepActorYawTowardAngle(actor, -0x400, 0x100)) {
            actor->interaction++;
            f_SetActorAnimationIfChanged(actor, 0xB, 8);
        }
        break;
    case 2:
        if (actor->animationDone == 1) {
            actor->interaction = 3;
            rs_l7 = g_FileTableEntry4;
            PTR_AT(actor, 0x7C) = D_80017FE8;
            AS_PTR(actor->resource) = rs_l7;
            f_SetActorAnimationIfChanged(actor, 2, 0);
        }
        break;
    case 3:
        actor->interaction = 0;
        actor->behaviour = 2;
        actor->unk47 = 1 - actor->unk47;
        return 1;
    }
    return 0;
}

typedef struct { s16 lo, hi; } Fx32;
extern s32 g_FileTableEntry14_s32;
static inline void RestoreNpc(Actor *actor) {
    actor->interaction = 0;
    AS_S32(actor->resource) = g_FileTableEntry14;
    S32_AT(actor, 0x7C) = (s32)D_8014D014;
    f_SetActorAnimationIfChanged(actor, 0, 0);
}
/* Script callback that moves the NPC along a timed arcing path to one of three fixed destinations selected by
 * pickup_behavior, plays landing effects, restores the ordinary model resources, and returns one on
 * completion. */
s32 f_RunDonglinQuestNpcJumpTravelSequence(u8 *a)
{
    s32 dx, dy, dz;

    Fx32 pos[3];
    u8 *q;

    switch (a[0x78]) {
    case 0: /* turn to where he goes */
        if (f_StepActorYawTowardAngle(a, (a[0x47] == 1) << 11, 0x80) == 0) {
            return 0;
        }
        a[0x78]++;
        break;
    case 1: /* where to, and how long the jump takes */
        a[0x78]++;
        f_SetActorAnimationIfChanged(a, 0x63, 3);
        if (a[0x5E] == 0) {
            { s32 x; s32 z; s32 y;
            y = -0x14D8;
            S16_AT(a, 0x64) = y;
            S16_AT(a, 0x40) = 0x10;
            S16_AT(a, 0x50) = -0x2000;
            S16_AT(a, 0x52) = 0x400;
            S16_AT(a, 0x42) = 4;
            x = 0x2378; z = 0x211C;
            dx = x - S16_AT(a, 0x2E);
            dy = y - S16_AT(a, 0x32);
            dz = z - S16_AT(a, 0x36); }
        } else if (a[0x5E] == 1) {
            { s32 x; s32 z; s32 y;
            y = -0x14D8;
            S16_AT(a, 0x64) = y;
            S16_AT(a, 0x40) = 0x10;
            S16_AT(a, 0x50) = -0x2000;
            S16_AT(a, 0x52) = 0x400;
            S16_AT(a, 0x42) = 4;
            x = 0x27B3; z = 0x2114;
            dx = x - S16_AT(a, 0x2E);
            dy = y - S16_AT(a, 0x32);
            dz = z - S16_AT(a, 0x36); }
        } else {
            { s32 x; s32 z; s32 y;
            y = -0x1304;
            S16_AT(a, 0x64) = y;
            S16_AT(a, 0x40) = 0x20;
            S16_AT(a, 0x50) = -0x2000;
            S16_AT(a, 0x52) = 0x200;
            S16_AT(a, 0x42) = 0x14;
            x = 0x259D; z = 0x2088;
            dx = x - S16_AT(a, 0x2E);
            dy = y - S16_AT(a, 0x32);
            dz = z - S16_AT(a, 0x36); }
            f_PlaySoundEffect(0xE, 5, -0x28);
        }
        S16_AT(a, 0x48) = (dx << 4) / S16_AT(a, 0x40);
        S16_AT(a, 0x4A) = (dy << 4) / S16_AT(a, 0x40);
        S16_AT(a, 0x4C) = (dz << 4) / S16_AT(a, 0x40);
        break;
    case 2: /* he crouches, then flies */
        if (S16_AT(a, 0x42) == 0) {
            u8 *g;
            f_SetActorAnimationIfChanged(a, 0x65, 0xC);
            g = g_CameraState_u8Array;
            S16_AT(g, 0x6E) = 0x80;
            U16_AT(g, 0x3E) = U16_AT(a, 0x32);
            a[0x5F] = 0;
        } else {
            S16_AT(a, 0x42)--;
        }
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 12;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 12;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 12;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x50) += U16_AT(a, 0x52);
        if (--S16_AT(a, 0x40) == 0) {
            a[0x78]++;
        }
        break;
    case 3: /* the last part: straight down */
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x50) += U16_AT(a, 0x52);
        /* on the ground */
        if (S16_AT(a, 0x32) >= S16_AT(a, 0x64)) {
            S16_AT(a, 0x32) = S16_AT(a, 0x64);
            S16_AT(a, 0x58) = 0;
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 2, 6);
            f_PlaySoundEffect(0xE, 5, -0x28);
            pos[0].hi = U16_AT(a, 0x2E);
            pos[1].hi = U16_AT(a, 0x32) + 0x78;
            pos[2].hi = U16_AT(a, 0x36);
            q = f_SpawnTransientEffectAtFixedPosition(0, pos, -0x40);
            q[0x28] |= 0x80;
        }
        break;
    case 4: /* stand up */
        if (a[0x79] == 1) {
            RestoreNpc(a);
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { u8 pad[0x6C]; s16 h6C, h6E, h70; } Cam8008;
extern Cam8008 g_CameraState_Cam8008;
extern u8 g_DonglinGrappleGuideIntroScript[];
extern u8 g_DonglinGrappleGuideMiddleFollowupScript[];
extern u8 g_DonglinGrappleGuideHighFollowupScript[];
extern u8 g_DonglinGrappleGuideLowFollowupScript[];
/* Runs the mode-one guide introduction: prepares Tomba, focuses the camera, executes the introductory and
 * position-selected follow-up scripts, restores the camera, and sets DonglinForestProgress bit 0x02. */
void f_RunDonglinGrappleGuideIntroSequence(Actor *actor)
{
    s16 x;

    switch (actor->step) {
    case 0:
        actor->step++;
        f_SetActorAnimationIfChanged(actor, 8, 0);
        break;
    case 1:
        if (g_StoredAppearanceAndPhysics & 0x200) {
            actor->step = 4;
            break;
        }
        if (g_InteriorTransitionGate == 0) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(actor, D_8014D014, g_DonglinGrappleGuideIntroScript);
            actor->scriptStatus = 1;
            actor->unk47 = 0;
            f_SetCameraMode(1);
            f_SetCameraFocusPosition(POS(actor));
            g_CameraState_Cam8008.h6E = 0x80;
            g_CameraState_Cam8008.h70 = 0x200;
            g_CameraState_Cam8008.h6C = D_801003F8 * 5;
            actor->spriteClut = 0;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            x = g_TombaX;
            if (x > 0x2738) {
                f_InitializeActorScript(actor, D_8014D014, g_DonglinGrappleGuideHighFollowupScript);
            } else if (x < 0x25A8) {
                f_InitializeActorScript(actor, D_8014D014, g_DonglinGrappleGuideLowFollowupScript);
            } else {
                f_InitializeActorScript(actor, D_8014D014, g_DonglinGrappleGuideMiddleFollowupScript);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            actor->subState++;
            f_EndScriptedInteractionAudio();
            g_GameState.pad1[0x1AC] |= 2;
            f_RestorePreviousCameraMode();
        }
        break;
    case 4:
        if (!(g_StoredAppearanceAndPhysics & 0x200)) {
            actor->step++;
        }
        break;
    case 5:
        if (f_TryPrepareTombaForInteraction() != 0) {
            actor->step = 2;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(actor, D_8014D014, g_DonglinGrappleGuideIntroScript);
            actor->scriptStatus = 1;
            actor->unk47 = 0;
            f_SetCameraMode(1);
            f_SetCameraFocusPosition(POS(actor));
            g_CameraState_Cam8008.h6E = 0x80;
            g_CameraState_Cam8008.h70 = 0x200;
            g_CameraState_Cam8008.h6C = D_801003F8 * 5;
            actor->spriteClut = 0;
        }
        break;
    }
}

extern u8 g_DonglinGrappleGuideDepartureScript[];
extern u8 g_DonglinGrappleGuideDefaultStatusScript[];
extern u8 g_DonglinGrappleGuideGrappleCompleteScript[];
extern u8 g_DonglinGrappleGuideRockCrabsCompleteScript[];
/* Runs repeat dialogue for the mode-one guide after its introduction. It turns the actor, applies a cooldown,
 * and selects dialogue according to completion of Take the Grapple and Use Rock Crabs for Balance. */
void f_RunDonglinGrappleGuideFollowupDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideDepartureScript);
        a[0x70] = 1;
        a[0x47] = 0;
        a[0] = 2;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            *(u16 *)(a + 0x40) = 0xB4;
            a[0] = 9;
            a[6]++;
        }
        break;
    case 2:
        if (f_StepActorYawTowardAngle(a, 0xC00, 0x80) != 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 8, 0);
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[6] = 0;
        } else if (a[0x2B] == 3) {
            a[6]++;
            if (g_GameState.pad1[0x64] == 0xFF) {
                f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideRockCrabsCompleteScript);
                f_BeginScriptedInteractionAudio(1, 1);
            } else if (g_GameState.pad1[0x61] == 0xFF) {
                f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideGrappleCompleteScript);
                f_BeginScriptedInteractionAudio(1, 1);
            } else {
                f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideDefaultStatusScript);
                f_BeginScriptedInteractionAudio(1, 2);
            }
            a[0x70] = 1;
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_80149868[];
extern u8 D_80149874[];
extern u8 D_80149880[];
extern u8 D_8014988C[];
extern u8 D_80149898[];
extern u8 D_801498A4[];
/* Multi-phase camera transform sequence for the Rock Crab balance objective; interpolates fixed views and
 * starts Use Rock Crabs for Balance (event 0x21) at completion.\n\nEvent ownership atlas: starts 0x21 Use
 * Rock Crabs for Balance!. */
s32 f_RunRockCrabBalanceCameraSequence(u8 *a)
{
    u8 *c = g_CameraState_u8Array;

    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        f_SetCameraMode(7);
        f_SetCameraFocusPosition(g_Tomba_x_u8Array);
        f_StartCameraTransformInterpolation(c, D_80149868, 0x2D);
        if (f_UpdateCameraTransformInterpolation(c) == 1) {
            S16_AT(a, 0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            a[0x78]++;
            f_StartCameraTransformInterpolation(c, D_80149874, 0x2D);
        }
        break;
    case 3:
        if (f_UpdateCameraTransformInterpolation(c) == 1) {
            a[0x78]++;
        }
        break;
    case 4:
        a[0x78]++;
        f_SetCameraTransform(c, D_80149880);
        break;
    case 1:
    case 5:
        if (f_UpdateCameraTransformInterpolation(c) == 1) {
            S16_AT(a, 0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 6:
        if (--S16_AT(a, 0x40) == -1) {
            a[0x78]++;
            f_StartCameraTransformInterpolation(c, D_8014988C, 0x1E);
        }
        break;
    case 7:
        if (f_UpdateCameraTransformInterpolation(c) == 1) {
            a[0x78]++;
            f_StartCameraTransformInterpolation(c, D_80149898, 0x1E);
        }
        break;
    case 8:
        if (f_UpdateCameraTransformInterpolation(c) == 1) {
            a[0x78]++;
            f_StartCameraTransformInterpolation(c, D_801498A4, 0x1E);
        }
        break;
    case 9:
        if (f_UpdateCameraTransformInterpolation(c) == 1) {
            S16_AT(a, 0x40) = 0x2D;
            a[0x78]++;
            f_StartEvent(0x21);
        }
        break;
    case 10:
        if (--S16_AT(a, 0x40) == -1) {
            a[0x78]++;
            f_RestorePreviousCameraMode();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8014994C[];
/* Script callback that drives a grayscale fullscreen fade state machine, marks TreasureHouseCutscene 0x2B
 * during the hidden interval, installs the fixed camera transform, and returns one after fading back in. */
s32 f_RunTreasureHouseTransitionFadeSequence(u8 *a)
{
    s32 c;

    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x40) = 0;
        a[0x78]++;
    case 1:
    case 3:
        S16_AT(a, 0x40) += 0x40;
        if (S16_AT(a, 0x40) >= 0x80) {
            a[0x78]++;
        }
        break;
    case 2:
        S16_AT(a, 0x40) -= 0x40;
        if (S16_AT(a, 0x40) == 0) {
            a[0x78]++;
        }
        break;
    case 4:
        S16_AT(a, 0x40) -= 0x40;
        if (S16_AT(a, 0x40) == 0) {
            a[0x78]++;
            D_800BFA22 = 0x2B;
        }
        break;
    case 5:
        S16_AT(a, 0x40) += 0x10;
        if (S16_AT(a, 0x40) >= 0x100) {
            S16_AT(a, 0x40) = 0xFF;
            S16_AT(a, 0x42) = 0x1E;
            a[0x78]++;
            g_CameraState_u8Array[0x64] = 7;
            f_SetCameraTransform(g_CameraState_u8Array, D_8014994C);
        }
        break;
    case 6:
        S16_AT(a, 0x42)--;
        if (S16_AT(a, 0x42) == -1) {
            a[0x78]++;
        }
        break;
    case 7:
        S16_AT(a, 0x40) -= 0x10;
        if (S16_AT(a, 0x40) <= 0) {
            return 1;
        }
        break;
    }
    c = a[0x40];
    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 1, 4);
    return 0;
}

extern u8 D_800BFAE5;
extern u8 g_RockCrabQuestNpcHandoffSetupScript[];
extern u8 g_RockCrabQuestNpcTurnInPromptScript[];
extern u8 g_RockCrabQuestNpcNoItemFollowupScript[];
/* Advances the Rock Crab handoff script phases. It returns zero while scripts run, two after the no-item
 * branch, or three when the Rock Crab item is available for the handoff cutscene. */
s32 f_RunRockCrabItemHandoffScriptSequence(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcTurnInPromptScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep++;
            f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcHandoffSetupScript);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFAE5 == 0) {
                actor->subStep++;
                f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcNoItemFollowupScript);
                actor->scriptStatus = 1;
            } else {
                actor->subStep = 0;
                return 3;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 2;
        }
        break;
    }
    return 0;
}

extern u8 g_RockCrabQuestNpcMissingItemScript[];
extern u8 g_RockCrabQuestNpcHandoffCutsceneScript[];
static inline s32 f_RunRockCrabQuestNpcInteraction_missing(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcMissingItemScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunRockCrabQuestNpcInteraction_turnin(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcTurnInPromptScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep++;
            f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcHandoffCutsceneScript);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunRockCrabQuestNpcInteraction_handoff(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcHandoffCutsceneScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Runs the Rock Crab quest NPC interaction after the Treasure House setup. It selects missing-item or handoff
 * script chains and retires the actor when the final scripted branch completes. */
void f_RunRockCrabQuestNpcInteraction(Actor *actor) {
    s32 r;
    switch (actor->step) {
    case 0:
        if (actor->hitAngle != 3) break;
        f_BeginScriptedInteractionAudio(1, 4);
        if (D_800BFAE5 == 0) {
            actor->step = 1;
        } else {
            actor->step = 2;
        }
        break;
    case 1:
        if (f_RunRockCrabQuestNpcInteraction_missing(actor) == 1) {
            f_EndScriptedInteractionAudio();
            actor->step = 0;
        }
        break;
    case 2:
        r = f_RunRockCrabQuestNpcInteraction_turnin(actor);
        goto chk;
    case 3:
        r = f_RunRockCrabQuestNpcInteraction_handoff(actor);
    chk:
        if (r == 1) {
            f_EndScriptedInteractionAudio();
            actor->state = 3;
        }
        break;
    }
}

extern u8 g_RockCrabQuestNpcSetupScript[];
extern u8 g_RockCrabQuestNpcPurifiedFollowupScript[];
extern u8 g_RockCrabQuestNpcUnpurifiedFollowupScript[];
/* Runs mode four of the shared quest NPC. Phase selection depends on Use Rock Crabs for Balance and
 * TreasureHouseCutscene; the role coordinates its prompt, item handoff, post-cutscene dialogue, and
 * purified-area variant. */
void f_UpdateRockCrabQuestNpcRole(Actor *actor) {
    u8 *st;
    s32 s;
    s32 r;

    switch (actor->subState) {
    case 0:
        st = (u8 *)&g_GameState;
        if (st[0x65] == 0xFF) {
            actor->subState = 4;
            f_StartActorSkeletalAnimation(actor, D_8014D014, 0);
        } else if (st[0x1B2] >= 0x14) {
            actor->subState = 3;
        } else if (st[0x1B2] >= 0xA) {
            actor->subState = 2;
        } else {
            actor->subState = 1;
        }
        break;
    case 1:
        switch (actor->step) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                actor->step++;
                f_BeginScriptedInteractionAudio(1, 4);
                f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcSetupScript);
                    actor->scriptStatus = 1;
                    break;
            }
            break;
        case 1:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                f_EndScriptedInteractionAudio();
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
            if (actor->hitAngle == 3) {
                actor->step = 2;
                f_BeginScriptedInteractionAudio(1, 4);
            }
            break;
        case 2:
            r = f_RunRockCrabItemHandoffScriptSequence(actor);
            if (r == s) {
                f_EndScriptedInteractionAudio();
                actor->step = 0;
                actor->subState++;
            } else if (r == 3) {
                actor->step = r;
                actor->subState++;
            }
            break;
        }
        break;
    case 3:
        f_RunRockCrabQuestNpcInteraction(actor);
        break;
    case 4:
        switch (actor->step) {
        case 0:
            if (actor->hitAngle == 3) {
                actor->step = 1;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            actor->step = 2;
            if ((MEMBER_AT(u16, &g_GameState, 0x5E6) >> g_GameState.area) & 1) {
                f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcPurifiedFollowupScript);
            } else {
                f_InitializeActorScript(actor, D_8014D014, g_RockCrabQuestNpcUnpurifiedFollowupScript);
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
    }
}

extern u8 D_800BFB29;
extern u8 g_SnowFireflyQuestNpcInitialProgressScript[];
extern u8 g_SnowFireflyQuestNpcTurnInPromptScript[];
extern u8 g_CollectSnowFirefliesEventStartScript[];
/* Advances the initial Snow Firefly item-check scripts. It returns zero while active, two after the
 * missing-item branch, or three when Snow Fireflies are available for delivery. */
s32 f_RunSnowFireflyItemCheckScriptSequence(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcTurnInPromptScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep++;
            f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcInitialProgressScript);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFB29 == 0) {
                actor->subStep++;
                f_InitializeActorScript(actor, D_8014D014, g_CollectSnowFirefliesEventStartScript);
                actor->scriptStatus = 1;
            } else {
                actor->subStep = 0;
                return 3;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 2;
        }
        break;
    }
    return 0;
}

extern u8 g_DeliveredFireflies;
extern u8 D_800BFB03;
extern u8 g_SnowFireflyDeliverySetupScript[];
extern u8 g_SnowFireflyPartialDeliveryScript[];
extern u8 g_SnowFireflyFinalDeliveryScript[];
extern u8 g_LightCuttingBoxFirstHandoffScript[];
/* Runs the full Snow Firefly delivery script graph, including the initial prompt, the twenty-firefly
 * threshold, and the Light-Cutting Box availability branch. Return codes tell the caller whether to stop,
 * advance, or enter the box handoff. */
s32 f_RunSnowFireflyDeliveryScriptSequence(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep++;
        f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcTurnInPromptScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep++;
            f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyDeliverySetupScript);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (g_DeliveredFireflies < 0x14) {
                actor->subStep++;
                f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyPartialDeliveryScript);
                actor->scriptStatus = 1;
            } else {
                actor->subStep += 2;
                f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyFinalDeliveryScript);
                actor->scriptStatus = 1;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFB03 == 0) {
                actor->subStep++;
                f_InitializeActorScript(actor, D_8014D014, g_LightCuttingBoxFirstHandoffScript);
                actor->scriptStatus = 1;
            } else {
                actor->subStep = 0;
                return 3;
            }
        }
        break;
    case 5:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 2;
        }
        break;
    }
    return 0;
}

/* Repeat-entry form of the Snow Firefly delivery graph. It begins after the initial prompt but preserves the
 * same twenty-firefly and Light-Cutting Box branch results. */
s32 f_RunRepeatSnowFireflyDeliveryScriptSequence(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep++;
        f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyDeliverySetupScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (g_DeliveredFireflies < 0x14) {
                actor->subStep++;
                f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyPartialDeliveryScript);
                actor->scriptStatus = 1;
            } else {
                actor->subStep += 2;
                f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyFinalDeliveryScript);
                actor->scriptStatus = 1;
            }
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFB03 == 0) {
                actor->subStep++;
                f_InitializeActorScript(actor, D_8014D014, g_LightCuttingBoxFirstHandoffScript);
                actor->scriptStatus = 1;
            } else {
                actor->subStep = 0;
                return 3;
            }
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 2;
        }
        break;
    }
    return 0;
}

extern u8 g_SnowFireflyQuestNpcMissingFirefliesScript[];
static inline s32 talk(Actor *actor) {
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcMissingFirefliesScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Runs the Snow Firefly interaction for mode five. It chooses missing-item dialogue or the first/repeat
 * delivery graph and advances to the Light-Cutting Box stage when the script return code requests it. */
void f_RunSnowFireflyQuestNpcInteraction(Actor *actor) {
    s32 r;
    s32 st = actor->step;
    switch (st) {
    case 0:
        if (actor->hitAngle != 3) break;
        f_BeginScriptedInteractionAudio(1, 1);
        if (D_800BFB29 == 0) actor->step = 1;
        else actor->step = 2;
        break;
    case 1:
        if (talk(actor) == 1) goto done;
        break;
    case 2:
        r = f_RunSnowFireflyDeliveryScriptSequence(actor);
        if (r == 1) goto done;
        if (r == 2) {
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            actor->subState++;
        } else if (r == 3) {
            actor->step = r;
            actor->subState++;
        }
        break;
    case 3:
        r = f_RunRepeatSnowFireflyDeliveryScriptSequence(actor);
        if (r == 1) {
        done:
            f_EndScriptedInteractionAudio();
            actor->step = 0;
        } else if (r == 2) {
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            actor->subState++;
        } else if (r == 3) {
            actor->step = r;
            actor->subState++;
        }
        break;
    }
}

extern u8 g_SnowFireflyQuestNpcMissingLightBoxScript[];
extern u8 g_LightCuttingBoxRepeatHandoffScript[];
static inline s32 f_RunLightCuttingBoxQuestNpcInteraction_missing(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcMissingLightBoxScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunLightCuttingBoxQuestNpcInteraction_turnin(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcTurnInPromptScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep++;
            f_InitializeActorScript(actor, D_8014D014, g_LightCuttingBoxRepeatHandoffScript);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 2;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunLightCuttingBoxQuestNpcInteraction_handoff(Actor *actor)
{
    switch (actor->subStep) {
    case 0:
        actor->subStep = 1;
        f_InitializeActorScript(actor, D_8014D014, g_LightCuttingBoxRepeatHandoffScript);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            return 2;
        }
        break;
    }
    return 0;
}
/* Runs the Light-Cutting Box exchange branch. It selects missing-item or handoff scripts, then advances the
 * shared role after the scripted exchange completes. */
void f_RunLightCuttingBoxQuestNpcInteraction(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle != 3) break;
        f_BeginScriptedInteractionAudio(1, 1);
        if (D_800BFB03 == 0) {
            actor->step = 1;
        } else {
            actor->step = 2;
        }
        break;
    case 1:
        if (f_RunLightCuttingBoxQuestNpcInteraction_missing(actor) == 1) {
            f_EndScriptedInteractionAudio();
            actor->step = 0;
        }
        break;
    case 2:
        if (f_RunLightCuttingBoxQuestNpcInteraction_turnin(actor) != 0) {
            f_EndScriptedInteractionAudio();
            goto adv;
        }
        break;
    case 3:
        if (f_RunLightCuttingBoxQuestNpcInteraction_handoff(actor) != 0) {
        adv:
            actor->step = 0;
            actor->subState++;
        }
        break;
    }
}

extern u8 g_SnowFireflyQuestNpcCompletedScript[];
/* Runs mode five of the shared quest NPC. It selects phases from LightCuttingBoxCutscene, Too Dark to See,
 * Collect Snow Fireflies, and SnowFireflyBox state, then dispatches Snow Firefly delivery or Light-Cutting
 * Box exchange logic. */
void f_UpdateSnowFireflyQuestNpcRole(Actor *actor) {
    s32 s;
    s32 r;
    switch (actor->subState) {
    case 0:
        {
        u8 *g = (u8 *)&g_GameState;
        if (g[0x1B0] == 0) {
            actor->subState = 1;
        } else if (g[0xB2] == 0xFF || g[0x294] != 0) {
            actor->subState = 4;
        } else if (g[0xB1] == 0xFF) {
            actor->subState = 3;
        } else {
            actor->subState = 2;
        }
        }
        break;
    case 1:
        s = actor->step;
        switch (s) {
        case 0:
            if (actor->hitAngle != 3) break;
            actor->step = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            break;
        case 2:
            r = f_RunSnowFireflyItemCheckScriptSequence(actor);
            if (r == s) {
                f_EndScriptedInteractionAudio();
                actor->step = 0;
                actor->subState++;
            } else if (r == 3) {
                actor->step = r;
                actor->subState++;
            }
            break;
        }
        break;
    case 2:
        f_RunSnowFireflyQuestNpcInteraction(actor);
        break;
    case 3:
        f_RunLightCuttingBoxQuestNpcInteraction(actor);
        break;
    case 4:
        switch (actor->step) {
        case 0:
            if (actor->hitAngle != 3) break;
            actor->step = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            f_InitializeActorScript(actor, D_8014D014, g_SnowFireflyQuestNpcCompletedScript);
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
    }
}

extern u8 D_80141E90[];
extern u8 g_EventStrangeFruit;
extern u8 g_EventNormalFruit;
extern u8 g_StrangeFruitQuestStartScript[];
extern u8 g_StrangeFruitQuestFollowupScript[];
extern u8 g_NormalFruitQuestStartScript[];
extern u8 g_NormalFruitQuestFollowupScript[];
static inline void DongCase0(Actor *actor)
{
    u8 *g = (u8 *)g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, S32_AT(g, 0x4C), D_80141E90) != 0) {
        return;
    }
    {
        s32 t = S32_AT(g, 0x38);

        PTR_AT(actor, 0x7C) = D_8014D014;
        AS_S32(actor->resource) = t;
    }
    f_SetActorAnimation(actor, 0, 0);
    actor->flags = 9;
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->unkBF = 0;
    actor->contactSide = 0;
    actor->hitAngle = 0;
    actor->state++;
    switch (actor->subtype) {
    case 0:
        actor->rotY = 0x80;
        actor->radius = 0x50;
        actor->width = 0xA0;
        break;
    case 1:
        actor->rotY = 0xC00;
        actor->radius = 0x8C;
        actor->width = 0x118;
        break;
    case 2:
        actor->rotY = 0x800;
        actor->radius = 0x50;
        actor->width = 0xA0;
        break;
    case 3:
        actor->rotY = 0x200;
        actor->radius = 0x50;
        actor->width = 0xA0;
        break;
    case 4:
        actor->radius = 0x50;
        actor->rotY = 0;
        actor->width = 0xA0;
        f_SetActorPartModel(actor->parts[1], 0x13, 0xF);
        f_StartActorSkeletalAnimation(actor, D_8014D014, 0x15);
        D_800BF868 = actor;
        break;
    case 5:
        actor->rotY = 0x100;
        actor->radius = 0x50;
        actor->width = 0xA0;
        break;
    }
    actor->heightOffset = 0x88;
    actor->height = 0xA6;
}
/* Shared multipart lifecycle for six Donglin quest-NPC roles selected by reward_type 0 through 5. It
 * initializes model 0x0F, configures role-specific bounds and presentation, dispatches the guide, fruit, Rock
 * Crab, and Snow Firefly state machines, and destroys retired instances. */
void f_UpdateDonglinMultiRoleQuestNpcActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        DongCase0(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        /* which character */
        switch (actor->subtype) {
        case 0: /* the guide of the story */
            f_UpdateDonglinStoryGuideQuestRole(actor);
            break;
        case 1: /* the guide of the grapple: the first time, then the others */
            switch (actor->subState) {
            case 0:
                g = (u8 *)&g_GameState;
                if (!(g[0x1AD] & 2) && g[0x62] != 0xFF) {
                    actor->subState = 1;
                } else {
                    actor->subState = 2;
                }
                break;
            case 1:
                f_RunDonglinGrappleGuideIntroSequence(actor);
                break;
            case 2:
                f_RunDonglinGrappleGuideFollowupDialogue(actor);
                break;
            }
            break;
        case 2: /* the strange fruit */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 2);
                }
                break;
            case 1:
                actor->step++;
                if (g_EventStrangeFruit == 0) {
                    f_InitializeActorScript(actor, D_8014D014, g_StrangeFruitQuestStartScript);
                } else {
                    f_InitializeActorScript(actor, D_8014D014, g_StrangeFruitQuestFollowupScript);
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
        case 3: /* the normal fruit */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 2);
                }
                break;
            case 1:
                actor->step++;
                if (g_EventNormalFruit == 0) {
                    f_InitializeActorScript(actor, D_8014D014, g_NormalFruitQuestStartScript);
                } else {
                    f_InitializeActorScript(actor, D_8014D014, g_NormalFruitQuestFollowupScript);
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
        case 4:
            f_UpdateRockCrabQuestNpcRole(actor);
            break;
        case 5:
            f_UpdateSnowFireflyQuestNpcRole(actor);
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

/* One-shot actor-script callback that restores the previous camera mode and returns true. */
s32 f_RestoreQuestNpcCameraScriptCallback(void) {
    f_RestorePreviousCameraMode();
    return 1;
}

/* Positions the active script actor at fixed X 0x2738, 200 units behind Tomba on Z, preserves Tomba Y,
 * selects script-actor mode three, and returns true. */
s32 f_SetRockCrabNpcRightInteractionPosition(Actor *a0)
{
    S13AE38 v;
    Tomba *tomba;

    v.a = 0x2738;
    tomba = g_Tomba;
    v.b = tomba->y - 0xC8;
    v.c = tomba->z;
    f_SetScriptActorInteractionOffset(a0, 1, &v);
    f_SetCurrentScriptActorMode(3);
    return 1;
}

/* Positions the active script actor at fixed X 0x25A8, 200 units behind Tomba on Z, preserves Tomba Y,
 * selects script-actor mode three, and returns true. */
s32 f_SetRockCrabNpcLeftInteractionPosition(Actor *a0)
{
    S13AE38 v;
    Tomba *tomba;

    v.a = 0x25A8;
    tomba = g_Tomba;
    v.b = tomba->y - 0xC8;
    v.c = tomba->z;
    f_SetScriptActorInteractionOffset(a0, 1, &v);
    f_SetCurrentScriptActorMode(3);
    return 1;
}

/* Returns whether byte +0x03 of the current script actor is zero. */
s32 f_IsCurrentScriptActorSubtypeZero(void) {
    return U8_AT(*(void **)0x1F800214, 3) == 0;
}

void f_UpdateRockCrabItemPickupActor();
/* Allocates the temporary Rock Crab pickup actor used by the handoff, selects reward_type two, marks it
 * linked, removes inventory item 0x31 when the event is still active, and returns whether allocation
 * succeeded. */
s32 f_SpawnRockCrabHandoffActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 3, 3, 0x3F);

    if (r) {
        r->callback = f_UpdateRockCrabItemPickupActor;
        r->subtype = 2;
        r->poolFlags |= 0x80;
        if (g_EventUseRockCrabsForBalance != 0xFF) {
            f_RemoveItemWithMessage(0x31, 1);
        }
        return 1;
    }
    return 0;
}

/* Releases the current NPC parts, initializes multipart model 0x0D and its associated resources, starts
 * skeletal animation zero, and returns true. */
s32 f_SwapRockCrabQuestNpcPresentation(Actor *actor)
{
    s8 **t;

    f_ReleaseActorModelParts(actor);
    t = g_FileTable;
    f_InitializeMultiPartActorModel(actor, 0xD, (s32)t[0x3C / 4], D_80142028);
    AS_S32(actor->resource) = (s32)t[0x80 / 4];
    VOIDP_AT(actor, 0x7C) = D_8014D798;
    f_StartActorSkeletalAnimation(actor, D_8014D798, 0);
    return 1;
}

/* Moves the current script actor toward fixed Rock Crab scene coordinates in mode three, then waits until the
 * linked scratch actor's subtype byte reaches zero. */
s32 f_MoveRockCrabScriptActorToScenePosition(Actor *actor)
{
    HV v;
    u8 *g = g_CurrentScriptActor_s8Array;

    switch (actor->interaction) {
    default:
        return 0;
    case 0:
        v.x = 0x34E8;
        v.y = -0x1E46;
        v.z = 0x7530;
        f_SetScriptActorInteractionOffset(actor, 1, &v);
        f_SetCurrentScriptActorMode(3);
        actor->interaction++;
        break;
    case 1:
        if (g[3] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Spawns effect template 0x718 at the fixed Rock Crab balance position, marks it linked, and configures the
 * camera to focus on that position before returning true. */
s32 f_SpawnRockCrabBalanceEffectAndFocusCamera(void) {
    s16 v[6];
    u8 *e;
    u8 *c;
    s32 k;

    v[1] = 0x3340;
    v[3] = -0x2016;
    v[5] = 0x6F86;
    e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x718, v, -0x32);
    e[0x28] |= 0x80;
    c = g_CameraState_u8Array;
    c[0x64] = 2;
    k = D_801003F8;
    MEMBER_AT(s16, c, 0x6E) = 0;
    *(s16 *)(c + 0x70) = 0x800;
    *(s16 *)(c + 0x6C) = k * 7;
    f_SetCameraFocusPosition(v);
    return 1;
}

/* Configures camera mode two and focuses it on the quest NPC position with fixed yaw, pitch, and duration
 * parameters. */
s32 f_FocusCameraOnDonglinQuestNpc(u8 *a0)
{
    u8 *c = g_CameraState_u8Array;

    c[0x64] = 2;
    *(s16 *)(c + 0x6E) = 0x200;
    *(s16 *)(c + 0x70) = -0x400;
    *(s16 *)(c + 0x6C) = D_801003F8 * 4;
    f_SetCameraFocusPosition(a0 + 0x2C);
    return 1;
}

extern M2C_UNK g_Tomba_x;
s32 f_FocusCameraOnTombaScriptStep(void) {
    g_CameraState_mode = 8;
    f_SetCameraFocusPosition(&g_Tomba_x);
    return 1;
}

/* Runs a three-phase grayscale fullscreen fade using the actor script callback state and returns one after
 * the fade-out/fade-in cycle completes. */
s32 f_RunDonglinQuestNpcFadeTransition(u8 *a)
{
    u8 c;

    switch (a[0x78]) {
    case 0:
        *(s16 *)(a + 0x40) = 0;
        a[0x78]++;
        break;
    case 1:
        *(s16 *)(a + 0x40) += 0x20;
        if (*(s16 *)(a + 0x40) >= 0x80) {
            a[0x78]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x40) -= 0x20;
        if (*(s16 *)(a + 0x40) == 0) {
            return 1;
        }
        break;
    }
    c = a[0x40];
    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 1, 4);
    return 0;
}

/* Sets multipart slot 0x0F to model 0x0D and returns true. */
s32 f_SetDonglinQuestNpcPartModelD(void *arg0) {
    f_SetActorPartModel(S32_AT(arg0, 0xD0), 0xF, 0xD);
    return 1;
}

/* Sets multipart slot 0x0F to model 0x04 and returns true. */
s32 f_SetDonglinQuestNpcPartModel4(void *arg0) {
    f_SetActorPartModel(S32_AT(arg0, 0xD0), 0xF, 4);
    return 1;
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern u8 g_StreamedAudioStatusFlags;
extern s32 D_1F800090_s32Array[];
extern u8 D_800A1CD4[];
extern u8 D_8014C39C[];
/* Actor-script wait callback that returns false while streamed-audio status bit 0x80 remains set and the
 * sixty-tick timeout has not expired; otherwise it returns true. */
s32 f_WaitForStreamedAudioOrSixtyTicks(u8 *p)
{
    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s16 *)(p + 0x40) = 0x3C;
    case 1:
        if (--*(s16 *)(p + 0x40) == -1 || !(g_StreamedAudioStatusFlags & 0x80)) {
            return 1;
        }
    }
    return 0;
}

/* Consumes the current quantity of item 0x75, adds it to DeliveredFireflies, caches the delivered count on
 * the NPC, and spawns the corresponding Donglin Snow Firefly presentation actor. */
s32 f_DeliverSnowFireflyItems(void *arg0) {
    u8 temp_s1;

    temp_s1 = g_GameState.pad1[0x2B8];
    f_RemoveItemWithAltMessage(0x75, temp_s1);
    g_GameState.pad1[0x1B0] += temp_s1;
    S8_AT(arg0, 0xBF) = 0;
    U8_AT(arg0, 0x5F) = temp_s1;
    f_SpawnDonglinSnowFireflyActor(0, 0, arg0);
    return 1;
}

/* Sets quest-NPC byte +0xBF to one and returns true. */
s32 f_SetDonglinQuestNpcPresentationFlag(void *arg0) {
    S8_AT(arg0, 0xBF) = 1;
    return 1;
}

extern u8 D_8014CA58[];
/* Spawns a class-2/subclass-3/variant-0x10 interior quest object, assigns the Donglin interior-object
 * lifecycle and reward_type 0x0C, then returns true. */
s32 f_SpawnLightCuttingBoxQuestObject(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 2, 3, 0x10);

    if (r) {
        r->callback = f_UpdateDonglinInteriorQuestObjectActor;
        r->subtype = 0xC;
    }
    return 1;
}

extern s8 D_800BFA20_s8;
/* Consumes item 0x4F with its alternate message, advances LightCuttingBoxCutscene to seven, and returns true. */
s32 f_ConsumeLightCuttingBoxItem(void) {
    f_RemoveItemWithAltMessage(0x4F, 1);
    D_800BFA20_s8 = 7;
    return 1;
}

/* Grants item 0x50 with its native message, runs the associated inventory helper, advances
 * LightCuttingBoxCutscene to ten, and returns true. */
s32 f_GrantSnowFireflyBoxItem(void) {
    f_AddItemWithMessage(0x50, 1);
    f_SpawnEffect1FAtTomba();
    D_800BFA20_s8 = 0xA;
    return 1;
}

extern u8 g_PigBallMinifiedPig;
void f_UpdateForestPigDroppedPickup(u8 *a) {
    s32 s = a[4];
    switch (s) {
    case 0:
        a[4] = 1;
        S32_AT(a, 0x3C) = g_FileTableEntry10;
        a[0xD] = 0;
        S16_AT(a, 0x5A) = 0;
        a[0xB] = 0x10;
        a[8] = 0;
        S16_AT(a, 0x5C) = 0;
        a[0x5E] = 1;
        a[3] = 4;
        f_StartActorTimedFrameSequence(a, D_8014CEF0, 0xA);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        S16_AT(a, 0x80) = 0x1E;
        S16_AT(a, 0x82) = 0x3C;
        S16_AT(a, 0x84) = 0x3C;
        S16_AT(a, 0x86) = 0x5A;
        a[0] = 1;
        S16_AT(a, 0x4A) = 0;
        a[5] = 1;
        a[6] = 2;
        S16_AT(a, 0x60) = 0;
        S16_AT(a, 0x64) = S16_AT(a, 0x32);
        break;
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        f_ResolveActorAreaPlanePosition(a);
        S16_AT(a, 0x32) = U16_AT(a, 0x64) + (rsin(S16_AT(a, 0x4A)) >> 6);
        S16_AT(a, 0x4A) += 0x40;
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
        case 3:
            {
            u8 *g = (u8 *)&g_GameState;
            g[0x164] = 0;
            g[0xC6] |= 0x10;
            f_AddItemWithMessage(0x43, 1);
            f_DespawnGrabbedItem(a);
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

void f_UpdateForestPigDroppedPickup();
/* Spawns the temporary Pig Ball pickup at the source actor when Ball to the Pigs bit 0x02 is clear and no Pig
 * Ball actor is already active. Returns nonzero after a successful spawn. */
s32 f_SpawnPigBallPickup(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    Actor *e;

    if (g[0xC6] & 0x10) {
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
    e->callback = f_UpdateForestPigDroppedPickup;
    e->x = actor->x;
    e->y = actor->y;
    e->z = actor->z;
    e->zone = actor->zone;
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, POS(e), -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

/* Distance to a point in steps of 0x100, at most 8. f = 1 counts the height too. */
s32 f_QuantizeActorDistanceToPoint(Actor *actor, u8 *b, s32 f)
{
    s16 dx, dz, dy;
    s32 d;

    f &= 1;
    dx = *(s16 *)(b + 2) - actor->x;
    dz = *(s16 *)(b + 0xA) - actor->z;
    if (f) {
        dy = *(s16 *)(b + 6) - actor->y;
    } else {
        dy = 0;
    }
    d = SquareRoot0(dx * dx + dz * dz + dy * dy);
    if (d >= 0x800) {
        return 8;
    }
    return d >> 8;
}

/* Tests on which side of the actor's heading Tomba is. */
void f_TestTombaSideOfActor(Actor *actor)
{
    u16 cz = g_TombaZ_s8Array;
    u16 cx = g_TombaX_s8Array;
    s16 dz = cz - actor->z;
    s16 dx = cx - actor->x;
    s32 a = ratan2(-dz, dx);

    f_TestWrappedAngleSide(a & 0xFFF, actor->unk60, 0);
}

/* Pitch from the actor to a point, measured along the actor's heading. */
s32 f_CalculatePitchToPoint(Actor *actor, u8 *b)
{
    s16 dx = *(s16 *)(b + 2) - actor->x;
    s16 dy = *(s16 *)(b + 6) - actor->y;
    s16 dz = *(s16 *)(b + 0xA) - actor->z;
    s32 c = rcos(-actor->unk60);
    return ratan2(dy, (c * dx + rsin(-actor->unk60) * dz) >> 12) & 0xFFF;
}

/* Moves the actor spd along its heading, tilted up or down by ang. */
void f_MoveActorAlongPitchedVelocity(Actor *actor, s16 ang, s16 spd)
{
    s32 s = rsin(ang);
    s32 c = (s16)rcos(ang) >> 4;
    s32 x = c * actor->velX;
    s32 z = c * actor->velZ;

    s32 px = spd * x;
    s32 py = spd * ((s >> 4) << 8);
    s32 pz = spd * z;

    POS_Y(actor) += py;
    POS_X(actor) += px;
    POS_Z(actor) += pz;
}

/* Distance between two actors, height included. */
s32 f_CalculateActorDistance3D(Actor *actor, u8 *b)
{
    s16 dx = *(s16 *)(b + 2) - actor->x;
    s16 dy = *(s16 *)(b + 6) - actor->y;
    s16 dz = *(s16 *)(b + 0xA) - actor->z;
    return SquareRoot0(dx * dx + dy * dy + dz * dz);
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
extern void *g_UiPrimitiveCursor_voidPtr;
u32 *f_DrawOverlayGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[6];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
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
                    if ((mode & 4) && g_ContactAngle != 0) {
                        goto next;
                    }
                    switch (mode & 3) {
                    case 1:
                    case 3:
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
    next:
        f += 9;
    }
    g_UiPrimitiveCursor_voidPtr = p;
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
/* GT4 batch of this area: like the normal one, but the quads with bit 2 of the mode are left out when
 * g_ContactAngle is not 0. */
u32 *f_DrawOverlayGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[8];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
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
                        if ((mode & 4) && g_ContactAngle != 0) {
                            goto next;
                        }
                        /* depth by the furthest corner, the nearest, or the average */
                        switch (mode & 3) {
                        case 1:
                        case 3:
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
    next:
        f += 11;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

extern s32 D_1F800084_s32;
u32 *f_DrawOverlayFoggedGt3Batch(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
    s32 *otz = (s32 *)0x1F800004;
    u32 c;
    u32 mode;
    s32 b;
    s32 d0, d1, d2;
    u32 *o;

    rgb = 0x34808080;
    T2_ldrgb(&rgb);
    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        if (*(s32 *)0x1F800000 >= 0) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz((s32 *)0x1F800000);
            if (*(s32 *)0x1F800000 > 0) {
                T2_stsxy3_gt3(p);
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    T2_stsz1(&D_1F800084_s32);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C_s32);
                    mode = c >> 24;
                    if ((mode & 4) && g_ContactAngle != 0) {
                        goto next;
                    }
                    /* the depth to sort by */
                    switch (mode & 3) {
                    case 1:
                    case 3:
                        if (D_1F800084_s32 > D_1F800088) {
                            b = D_1F80008C_s32;
                            if (b < D_1F800084_s32) {
                                b = D_1F800084_s32;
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
                        if (D_1F800084_s32 < D_1F800088) {
                            b = D_1F80008C_s32;
                            if (D_1F800084_s32 < b) {
                                b = D_1F800084_s32;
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
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        /* the distance from Tomba to each corner */
                        if (dp != 0) {
                            d0 = d1 = d2 = dp;
                        } else {
                            d0 = f_ApproximateVectorLength3D(((s16 *)f)[8] - g_TombaX, ((s16 *)f)[9] - g_TombaY, ((s16 *)f)[10] - g_TombaZ) * 2;
                            d1 = f_ApproximateVectorLength3D(((s16 *)f)[12] - g_TombaX, ((s16 *)f)[13] - g_TombaY, ((s16 *)f)[11] - g_TombaZ) * 2;
                            d2 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[16] - g_TombaZ) * 2;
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
    next:
        f += 9;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

extern s32 D_1F800090;
u32 *f_DrawOverlayFoggedGt4Batch(u32 *f, u32 *ot, s32 n, s32 dp)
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
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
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
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        if ((mode & 4) && g_ContactAngle != 0) {
                            goto next;
                        }
                        T2_stsz0(&D_1F800084_s32);
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C_s32);
                        T2_stsz3(&D_1F800090);
                        /* the depth to sort by */
                        switch (mode & 3) {
                        case 1:
                        case 3:
                            a = D_1F800088;
                            if (a < D_1F800084_s32) {
                                a = D_1F800084_s32;
                            }
                            b = D_1F800090;
                            if (b < D_1F80008C_s32) {
                                b = D_1F80008C_s32;
                            }
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
                            a = D_1F800088;
                            if (D_1F800084_s32 < a) {
                                a = D_1F800084_s32;
                            }
                            b = D_1F800090;
                            if (D_1F80008C_s32 < b) {
                                b = D_1F80008C_s32;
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
                        b = *otz >> 10;
                        *otz = (*otz >> b) + (b << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* the distance from Tomba to each corner */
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

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
extern Mat g_ViewMatrix;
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
    if (g_EventMythicalTowerOfWisdom >= 2) {
        g_ContactAngle = 1;
    } else {
        g_ContactAngle = 0;
    }
    gte_SetRotMatrix(&g_ViewMatrix);
    gte_SetTransMatrix(&g_ViewMatrix);
    i = (u16 *)(a + 0x10);
    if (g_TimeStopped) {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot = g_RenderOrderingTables_u32Ptr;
        gte_ldfcdir(0, 0, 0);
        for (; i < end; i++) {
            m = tbl + *i;
            w = *m;
            f_DrawOverlayFoggedGt4Batch(f_DrawOverlayFoggedGt3Batch(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = g_RenderOrderingTables_u32Ptr;
        for (; i < end; i++) {
            m_f = tbl + *i;
            w_f = *m_f;
            m_f = f_DrawOverlayGt3Batch(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            f_DrawOverlayGt4Batch(m_f, ot_f, w_f & 0xFF);
        }
    }
}

extern s32 D_1F800080_s32;
extern u16 D_8014A450;
u32 *f_DrawOverlayGt3Batch_8013CF00(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    T2PolyGT3 *p = g_UiPrimitiveCursor_voidPtr;
    u32 m = 0xFFF0F0F0;
    s32 *flg = &D_1F800080_s32;
    s32 *otz = &D_1F800084_s32;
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
            p->rgb1 = c & m;
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt3(p);
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    p->rgb2 = (c << 4) & m;
                    c >>= 24; mode = c & 3;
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
                                *otz = b >> 2;
                            } else {
                                b = sz[2];
                                if (b < sz[1]) {
                                    b = sz[1];
                                }
                                *otz = b >> 2;
                            }
                        } else {
                            if (sz[0] < sz[1]) {
                                b = sz[2];
                                if (sz[0] < b) {
                                    b = sz[0];
                                }
                                *otz = b >> 2;
                            } else {
                                b = sz[2];
                                if (sz[1] < b) {
                                    b = sz[1];
                                }
                                *otz = b >> 2;
                            }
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
                        if (c & 8) {
                            u32 u = D_8014A450 >> 4;
                            *(u8 *)&p->uv0 += u;
                            *(u8 *)&p->uv1 += u;
                            *(u8 *)&p->uv2 += u;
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
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

extern s32 D_80143D2C;
/* GT4 batch of this area, last corner first; bit 3 of the mode moves the texture down (D_8014A450), for
 * running water. */
u32 *f_DrawOverlayGt4Batch_8013D1E4(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    T2PolyGT4 *p = g_UiPrimitiveCursor_voidPtr;
    u32 m = 0xFFF0F0F0;
    s32 *flg = &D_1F800080_s32;
    s32 *otz = &D_1F800084_s32;
    u32 c, c0;
    u32 mode;
    s32 b, a, v, e;
    u32 *o;

    /* One quad = 11 words. */
    while (n-- != 0) {
        T2_ldv1p(f);
        c = f[1];
        p->rgb2 = c & m;
        T2_rtps();
        p->uv1 = f[3];
        p->rgb3 = (c << 4) & m;
        T2_stflg(flg);
        /* behind the camera or facing away: skip */
        if (*flg >= 0) {
            T2_stsxy(&p->x3);
            T2_ldv3p(f);
            c0 = f[0];
            p->rgb0 = c0 & m;
            T2_rtpt();
            p->rgb1 = (c0 << 4) & m;
            T2_stflg(flg);
            if (*flg >= 0) {
                T2_nclip();
                p->uv0 = f[2];
                T2_stopz(flg);
                if (*flg > 0) {
                    T2_stsxy3_gt4(p);
                    /* off the screen: skip */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        c >>= 24;
                        mode = c & 3;
                        /* depth by the furthest corner, the nearest, or the average */
                        if (mode != 0) {
                            T2_stsz0(&sz[0]);
                            T2_stsz1(&sz[1]);
                            T2_stsz2(&sz[2]);
                            T2_stsz3(&sz[3]);
                            if (mode == 1) {
                                a = sz[1];
                                if (a < sz[0]) {
                                    a = sz[0];
                                }
                                b = sz[3];
                                if (b < sz[2]) {
                                    do {
                                        b = sz[2];
                                    } while (0);
                                }
                                if (b < a) {
                                    b = a;
                                }
                                *otz = b >> 2;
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
                                *otz = b >> 2;
                            }
                        } else {
                            T2_avsz4();
                            T2_stotz(otz);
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
                            if (c & 8) {
                                u32 u = D_8014A450 >> 4;
                                *(u8 *)&p->uv0 += u;
                                *(u8 *)&p->uv1 += u;
                                *(u8 *)&p->uv2 += u;
                                *(u8 *)&p->uv3 += u;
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
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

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
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = f_ApproximateVectorLength3D(x - g_TombaX, y - g_TombaY, z - g_TombaZ) << 1; }
        gte_ldfcdir(0, 0, 0);
        w = *s1;
        f_DrawOverlayFoggedGt4Batch(f_DrawOverlayFoggedGt3Batch(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        w = *s1;
        f_DrawOverlayGt4Batch_8013D1E4(f_DrawOverlayGt3Batch_8013CF00(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

typedef struct {
    u8 x[8];
} S8;
extern S8 D_8014A428[];
/* Turns the area's palettes grey while time is stopped. */
void f_GrayOutAreaPalettesWhileTimeStopped(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 5; i++) {
            f_ConvertVramRectToGrayscale(&D_8014A428[i]);
        }
    }
}

void f_AdvanceBansheeScroll(s32 arg0) {
    D_8014A450 = (D_8014A450 + arg0) & 0xFF;
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4[3];
    s16 z;
    s16 padC;
    s16 tx;
    s16 pad10[3];
    s16 tz;
    s16 pad18[4];
    s16 pitch;
    s16 yaw;
} Cam8013D6D8;
extern Cam8013D6D8 g_Camera_Cam_3;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
void f_CollectGridCellsInsideTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    s32 p[6];
    s32 ang;
    s32 s;
    s32 dx;
    s32 dz;
    u16 *q;
    s32 y;
    Cam8013D6D8 *c0 = &g_Camera_Cam_3;

    if (g_AreaSection == 0x13) {
        a[6] = 0;
        return;
    }
    if (g_ScriptedInteractionMode != 0) {
        D_8014CE68 = f_GetForestCellFlags((s16)(c0->tx / 640), (s16)(c0->tz / 640));
    } else {
        D_8014CE68 = f_GetForestCellFlags((s16)(g_TombaX / 640), (s16)(g_TombaZ / 640));
    }
    D_800A3F90 = 0x5780;
    D_800A3F94 = 0x1C7;
    y = g_Camera_Cam_3.yaw;
    ang = (-y - D_800A3F94) & 0xFFF;
    q = &D_8014CE68;
    do {
        *q &= 0xF;
    } while (0);

    p[0] = g_Camera_Cam_3.x;
    p[1] = g_Camera_Cam_3.z;
    p[2] = p[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p[3] = p[1] + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)g_Camera_Cam_3.yaw) & 0xFFF;
    p[4] = p[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p[5] = p[1] + ((rcos(ang) * D_800A3F90) >> 12);
    s = abs(rsin(g_Camera_Cam_3.pitch));
    dx = (rsin(-(s16)g_Camera_Cam_3.yaw) * s) >> 12;
    dz = (rcos(-(s16)g_Camera_Cam_3.yaw) * s) >> 12;
    dx = (dx * D_800A3F90 * 5) >> 16;
    dz = (dz * D_800A3F90 * 5) >> 16;
    p[2] -= dx;
    p[3] -= dz;
    p[4] -= dx;
    p[0] -= dx;
    p[5] -= dz;
    p[1] -= dz;
    p[0] /= 640;
    p[1] /= 640;
    p[2] /= 640;
    p[3] /= 640;
    p[4] /= 640;
    p[5] /= 640;
    a[6] = 0;
    f_CollectGridCellsInsideTriangle(a, &p[0], &p[2], &p[4]);
}

typedef struct { u8 pad[0x10]; u16 cells[1]; } A00CellList;
static inline void tri_span(u8 *a, s32 y, s32 l, s32 r) {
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
            if (*p != -1 && (s16)f_IsForestCellVisible(x, y) != 0) {
                u8 n = a[6];
                if (n < 0xFE) {
                    a[6] = n + 1;
                    ((A00CellList *)a)->cells[n] = *p;
                }
            }
            off = S16_AT(a, 0xA);
            x++;
        }
    }
}
void f_CollectGridCellsInsideTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
        for (y = y0; y < y1; y++) { tri_span(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
    }
}

u32 f_IsForestCellVisible(s32 x, u32 y)
{
    u32 v;

    if (y >= 0x34 || x < 0 || x >= 0x34) {
        v = 0;
    } else {
        v = D_8014CE6C_u8Ptr[y * 0x34 + x];
    }
    return v & (D_8014CE68 << 4);
}

s32 f_GetForestCellFlags(s32 x, u32 y)
{
    if (y >= 0x34 || x < 0 || x >= 0x34) {
        return 0;
    }
    return D_8014CE6C_u8Ptr[y * 0x34 + x];
}

extern s8 *D_8014CE6C;
/* Reads the size of the area's mesh grid from its header. */
void f_InitializeMeshCellGrid(u8 *a)
{
    s8 **t = g_FileTable;
    u16 *p = (u16 *)t[8];
    u16 v;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    v = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = v;
    D_8014CE6C = t[9];
}

typedef struct {
    s16 x, y, z, t;
} Trail;
typedef struct {
    u8 b0, b1;
    s16 pad;
    Trail e[10];
} TrailSet;
void f_UpdateAreaEffect00(Actor *actor) {
    u8 *p = actor->linked;
    TrailSet *q = (TrailSet *)(POS(actor));
    s32 i;
    u8 *src;

    switch (actor->state) {
    case 0:
        for (i = 0; i < 10; i++) {
            *(s32 *)&q->e[i].x = 0;
            q->e[i].z = 0;
            q->e[i].t = -1;
        }
        q->b0 = 0;
        q->b1 = 0;
        actor->state = 1;
    case 1:
        q->b1--;
        for (i = 0; i < 10; i++) {
            if (q->e[i].t >= 0) {
                q->e[i].t += 2;
                if ((u16)q->e[i].t < 0x14) {
                    continue;
                }
            }
            if ((s8)q->b1 <= 0) {
                if (i & 1) {
                    q->e[i].x = *(u16 *)(*(u8 **)(p + 0xC0) + 0x2C);
                    q->e[i].y = *(u16 *)(*(u8 **)(p + 0xC0) + 0x30);
                    q->e[i].z = *(u16 *)(*(u8 **)(p + 0xC0) + 0x34);
                } else {
                    q->e[i].x = *(u16 *)(*(u8 **)(p + 0xC4) + 0x2C);
                    q->e[i].y = *(u16 *)(*(u8 **)(p + 0xC4) + 0x30);
                    q->e[i].z = *(u16 *)(*(u8 **)(p + 0xC4) + 0x34);
                }
                q->e[i].t = 0;
                q->b1 = 1;
            } else {
                q->e[i].t = -1;
            }
        }
        actor->active = p[1];
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, w; } Seg4;
extern u8 D_8014C1B4[];
void f_UpdateAreaEffect03(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    Seg4 *e;
    s32 i;
    s32 dx, dy, dz;

    switch (a[4]) {
    case 0:
        e = (Seg4 *)(a + 0x50);
        for (i = 0; i < 7; i++) {
            e->x = U16_AT(o, 0x2E);
            e->y = U16_AT(o, 0x32);
            e->z = U16_AT(o, 0x36);
            e->w = (u32)(rand() * 3) >> 14;
            e++;
        }
        *(u8 **)(a + 0x34) = D_8014C1B4;
        a[4] = 1;
        if (a[3] == 0x83) {
            a[5] = 0;
        } else {
            a[5] = 1;
        }
    case 1:
        a[1] = o[1];
        e = (Seg4 *)(a + 0x80);
        for (i = 6; i > 0; i--, e--) {
            dx = (e[-1].x - e->x) >> 1;
            dy = (e[-1].y - e->y) >> 1;
            dz = (e[-1].z - e->z) >> 1;
            e->x += dx;
            e->y += dy;
            e->z += dz;
            if (rand() & 1) {
                if (++e->w >= 7) {
                    e->w -= 7;
                }
            }
        }
        e = (Seg4 *)(a + 0x50);
        e->x = U16_AT(o, 0x2E);
        e->y = U16_AT(o, 0x32);
        e->z = U16_AT(o, 0x36);
        if (++e->w >= 7) {
            e->w -= 7;
        }
        break;
    case 2:
        switch (a[5]) {
        default:
        case 0:
            S16_AT(a, 0x4A) = -(rand() & 0xF) - 7;
            a[5] = 1;
            a[7] = 0;
        case 1:
            e = (Seg4 *)(a + 0x50);
            for (i = 0; i < 7; i++) {
                e->x += rcos(i << 9) >> 8;
                e->z += rsin(i << 9) >> 8;
                e->y += S16_AT(a, 0x4A);
                e++;
            }
            S16_AT(a, 0x4A) += 2;
            if (++a[7] >= 15) {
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

typedef struct { u8 b[10]; } Tab_e5d8;
typedef struct { s16 x, y, z, t; } Pt_e5d8;
extern Tab_e5d8 D_8010A3E4;
extern s32 D_8014C1B0;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawAreaEffect03(u8 *a)
{
    u8 *tbl = *(u8 **)(a + 0x34);
    Tab_e5d8 t = D_8010A3E4;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090;
    Pt_e5d8 *b = (Pt_e5d8 *)(a + 0x50);
    s32 k;
    s32 i;
    s32 w;

    f_SetEffectProjectionTransform(6);
    if (a[5] == 0) {
        k = D_8014C1B0;
    } else {
        k = (D_8014C1B0 & 0xFFFF0000) | 0x33FF;
    }
    for (i = 0; i < 7; i++) {
        LDV0(&b[i]);
        if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
            w = (*p84 * t.b[i]) >> 4;
            *p84 = w;
            *p88 = w;
            *p90 = (a[7] << 8) - (rand() & 0x3FF);
            f_DrawProjectedSpriteDefinitionStream(tbl + (b[i].t << 3), k);
        }
    }
}

typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0_Mat_2;
extern s32 D_1F800014[];
extern CamT g_Camera_CamT;
extern RingVec D_8014CE70[];
/* Draws a flat ring that fades as it grows. */
void f_DrawExpandingFadingRing(u8 *a)
{
    Mat *m = &g_ScratchMatrix0_Mat_2;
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
    gte_MulMatrix0(&g_ViewMatrix, &g_ScratchMatrix0_Mat_2, &g_ScratchMatrix0_Mat_2);
    gte_ldv0(a + 0x2C);
    gte_rtv0();
    gte_stlvnl(D_1F800014);
    m->t[0] += g_Camera_CamT.x;
    m->t[1] += g_Camera_CamT.y;
    m->t[2] += g_Camera_CamT.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    v = D_8014CE70;
    p = g_UiPrimitiveCursor_voidPtr;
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
        ot = &g_RenderOrderingTables_u32Ptr[otz];
        /* link it and its drawing mode into the list */
        do {
            p[0] = *ot | 0x05000000;
        } while (0);
        *ot = (u32)p;
        p += 6;
        q = p;
        SetDrawMode(q, 0, 1, 0x35, 0);
        ot = &g_RenderOrderingTables_u32Ptr[otz];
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
        ot = &g_RenderOrderingTables_u32Ptr[otz];
        do {
            p[0] = *ot | 0x05000000;
        } while (0);
        *ot = (u32)p;
        p += 6;
        q = p;
        SetDrawMode(q, 0, 1, 0x55, 0);
        ot = &g_RenderOrderingTables_u32Ptr[otz];
        do {
            q[0] = *ot | 0x02000000;
        } while (0);
        *ot = (u32)q;
        q += 3;
        p = q;
    }
    g_UiPrimitiveCursor_voidPtr = p;
}

typedef struct { s16 x, y, z, w; } P8;
void f_UpdateAreaEffect08(Actor *actor) {
    P8 *p;
    s16 i;
    s16 r;
    u16 x, y, z;
    p = (P8 *)((u8 *)&actor->unk50);
    switch (actor->state) {
    case 0:
        x = actor->xFrac;
        y = actor->x;
        z = actor->yFrac;
        actor->unk4E = 7;
        for (i = 0; i < 7; i++, p++) {
            p->x = x + (rand() & 0x3FF) - 0x200;
            p->y = y + (rand() & 0x3FF) - 0x200;
            p->z = z + (rand() & 0x3FF) - 0x200;
            p->w = (rand() & 0x1FF) + 0x100;
        }
        S32_AT(actor, 0x4) = 1;
        f_SpawnTransientEffectAtShortPosition(0x70D, POS(actor), 0);
    case 1:
        actor->subStep += rand() >> 10;
        r = f_TestEffectVisibility(actor);
        if ((s8)actor->subStep < 0) {
            actor->subStep += 0x80;
            break;
        }
        if ((POS_Z(actor) = AS_S32(actor->sequence)) == 0) {
            actor->state = 2;
            break;
        }
        if (r == 0) {
            f_ResolveEffectEightByteStreamPayload(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800A0B38[];
extern u8 D_8014C828[];
extern u8 D_8014C85C[];
void f_UpdateAreaEffect09(Actor *actor)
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
        AS_PTR(actor->resource) = D_8014C828 + s[4] * 4;
        actor->onGround = D_8014C85C[s[4]];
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

typedef struct { u8 a, b, c, d; } Ent;
extern u8 *g_FileTableEntry12;
void f_UpdateAreaEffect13(u8 *a)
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
            e[i].b = rand() | 0x20;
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
        a[7] = 0x14;
        *(s16 *)(a + 0x48) = rand();
        *(s16 *)(a + 0x4A) = rand();
        *(s16 *)(a + 0x4C) = rand();
        b = g_FileTableEntry12;
        h = (s32 *)(b + 4);
        *(u8 **)(a + 0x3C) = b + h[0x56];
        *(u8 **)(a + 0x38) = b + h[0x57];
        *(u8 **)(a + 0x34) = b + h[0x58];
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
extern T2Bytes4 D_8010A460;
extern s32 g_RenderOrderingTables;
void f_DrawAreaEffect13(u8 *a)
{
    T2Bytes4 c;
    T2Vec3s pos, rot;
    s32 i = 0;
    u8 *e = a + 0x50;
    s32 ang;
    s32 r, sx, sz, k, o;

    c = D_8010A460;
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
            f_DrawModelPrimitiveStreamForCurrentArea(S32_AT(a, 0x3C), g_RenderOrderingTables, 0);
        } else if (k == 1) {
            f_DrawModelPrimitiveStreamForCurrentArea(S32_AT(a, 0x34), g_RenderOrderingTables, 0);
        } else {
            f_DrawModelPrimitiveStreamForCurrentArea(S32_AT(a, 0x38), g_RenderOrderingTables, 0);
        }
        i++;
        ang += 0x124;
    } while (i < 14);
}

extern u8 D_8014C7D4[];
/* Updates a water-wake effect attached to Tomba. It follows Tomba's position, facing, rotation, render state,
 * and horizontal speed, then derives wake scale and fade. */
void f_UpdateTombaWaterWakeActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 v;
    s32 w;
    s32 k;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 4) = 1;
        a[0x29] = 0;
        *(s32 *)(a + 0x58) = tomba->facing;
        *(s16 *)(a + 0x4E) = 0;
        *(u8 **)(a + 0x3C) = D_8014C7D4;
        *(s16 *)(a + 0x32) = -0x14;
    case 1:
        if (tomba->swimming == 0) {
            a[4] = 2;
        }
        if (++a[5] == 3) {
            a[5] = 0;
            a[0x29] += 0x20;
        }
        {
            u16 x = g_TombaX;
            u16 z = g_TombaZ;
            u16 y;
            *(s16 *)(a + 0x2C) = x;
            y = g_TombaY_s16;
            *(s16 *)(a + 0x30) = z;
            *(s16 *)(a + 0x2E) = y + 0x14;
        }
        *(s16 *)(a + 0x2C) += (tomba->matrix[0] * 15) >> 11;
        *(s16 *)(a + 0x2E) += (tomba->matrix[3] * 15) >> 11;
        *(s16 *)(a + 0x30) += (tomba->matrix[6] * 15) >> 11;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = tomba->rotY;
        *(s16 *)(a + 0x4C) = 0;
        if (*(s32 *)(a + 0x58) != tomba->facing) {
            *(s32 *)(a + 0x58) = tomba->facing;
            *(s16 *)(a + 0x4E) = 0;
        }
        {
            s16 t;
            s16 q;
            do {
                t = *(s16 *)(a + 0x4E) + ((__builtin_abs(tomba->speed) - *(s16 *)(a + 0x4E)) >> 3);
            } while (0);
            q = t >> 9;
            q += 5;
            *(s16 *)(a + 0x4E) = t;
            *(s32 *)(a + 0x50) = ((q + 0x10) << 16) | (q | 0x1000);
        }
        w = __builtin_abs(tomba->speed);
        if (w > 0x1000) {
            w = 0;
        } else {
            w = 0x1000 - w;
        }
        *(s32 *)(a + 0x54) = w;
        a[1] = tomba->active;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateAreaEffect15(Actor *actor)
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

extern FlickerTbl D_8010A468;
/* Short effect that flickers and then removes itself. */
void f_UpdateFlickeringEffectActor(u8 *a) {
    FlickerTbl t = D_8010A468;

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

void f_UpdateAreaEffect22(Actor *actor) {
    u32 v;

    switch (actor->state) {
    case 0:
        U32_AT(actor, 0x50) = 0x303030;
        actor->active = 1;
        U32_AT(actor, 0x58) = 0x1000;
        U32_AT(actor, 0x5C) = 0;
        U32_AT(actor, 0x48) = 0;
        U32_AT(actor, 0x4C) = 0;
        actor->state = 1;
        actor->subState = 0;
    case 1:
        actor->active = 1;
        {s32 c = actor->subState; if (c == 0) {
            if (U32_AT(actor, 0x58) != 0) {
                U32_AT(actor, 0x58) -= 0x100;
            } else {
                actor->subState = c + 1;
            }
        }}
        goto common;
    case 2:
        v = U32_AT(actor, 0x58);
        actor->active = 1;
        if (v <= 0x1000) {
            U32_AT(actor, 0x58) = v + 0x111;
        } else {
            actor->state = 3;
        }
    common:
        if (g_FrameCounter_u16 & 1) {
            if ((U32_AT(actor, 0x5C) += 0x20) >= 0xC0) {
                U32_AT(actor, 0x5C) = 0;
            }
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateAreaEffect24(Actor *actor) {
    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x4) = 1;
    case 1:
        switch (actor->subState) {
        case 0:
            actor->subStep += 2;
            if (actor->subStep >= 0x10) {
                actor->subState++;
            }
            break;
        case 1:
            if ((g_FrameCounter_u16 & 3) == 0) {
                actor->subStep++;
            }
            actor->step++;
            if (actor->step >= 0xF) {
                actor->subState++;
            }
            break;
        case 2:
            actor->subStep += 4;
            if ((s8)actor->subStep < 0) {
                actor->subState++;
            }
            break;
        default:
            actor->state = 2;
            break;
        }
        actor->active = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 D_8014A544[];
void f_DrawAreaEffect00(u8 *a)
{
    u8 *b = a + 0x2C;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090;
    s32 i;
    s32 off;
    s32 *tbl;
    s16 *q;

    f_SetEffectProjectionTransform(6);
    i = 0;
    tbl = D_8014A544;
    off = 4;
    do {
        q = (s16 *)(b + off);
        if (q[3] >= 0) {
            LDV0(q);
            if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
                *p90 = 0;
                *p84 >>= 1;
                *p88 = *p84;
                f_DrawProjectedSpriteDefinitionStream(q[3] * 8 + (s32)tbl, tbl[-1]);
            }
        }
        i++;
        off += 8;
    } while (i < 10);
}

extern u8 D_8014C818[];
extern u8 D_8014C7F8[];
void f_UpdateAreaEffect02(Actor *actor)
{
    u8 *o = actor->linked;
    u8 *t;
    s32 lo;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x40) = D_8014C818;
        PTR_AT(actor, 0x50) = D_8014C7F8;
        S32_AT(actor, 0x54) = 0;
        actor->state = 1;
        POS_Z(actor) = 0x05000300;
    case 1:
        if (o[4] >= 2) {
            actor->state = 2;
        }
        if (o[1] != 0) {
            actor->active = 1;
            t = PTR_AT(actor, 0x40);
            AS_PTR(actor->resource) = t;
            if (t == 0) {
                PTR_AT(actor, 0x40) = D_8014C818;
                AS_PTR(actor->resource) = D_8014C818;
            }
            lo = (rcos(S32_AT(actor, 0x54)) >> 5) + 0x300;
            POS_Z(actor) = lo + (((rsin(S32_AT(actor, 0x54)) >> 5) + 0x500) << 16);
            S32_AT(actor, 0x54) += 0xCC;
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

    p = D_8014CE70;
    for (i = 0; i < 15; i++, p++) {
        ang = (i << 12) / 15;
        p->x = rcos(ang) >> 4;
        p->y = 0;
        p->z = rsin(ang) >> 4;
    }
    p->x = D_8014CE70[0].x;
    p->y = D_8014CE70[0].y;
    p->z = D_8014CE70[0].z;
}

/* Runs the short Donglin water-ripple lifecycle: initialize radius, test visibility, expand the effect, and
 * retire it after the size limit. */
void f_UpdateDonglinWaterRippleActor(Actor *actor) {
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

typedef struct { s32 a, b; } Pair9F44;
typedef struct { Pair9F44 e[14]; } Tbl9F44;
extern Tbl9F44 D_8010A3F0;
void f_UpdateAreaEffect10(u8 *a)
{
    Tbl9F44 t = D_8010A3F0;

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
        if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_DrawFourfoldRotatedEffect(u8 *p) {
    s32 *d = D_1F800090_s32Array;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransformSpinX(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(S32_AT(p, 0x3C), 0, S16_AT(p, 0x32), 0);
        S16_AT(p, 0x4E) += 0x400;
    }
}

/* Builds the effect transform and submits the packed quad stream used to draw Tomba's water wake. */
void f_DrawTombaWaterWakeActor(u8 *a)
{
    u8 buf[0x30];
    void *m;
    s32 y;

    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    m = *(void **)(a + 0x3C);
    y = *(s16 *)(a + 0x32);
    D_1F800090 = *(s32 *)(a + 0x54);
    f_DrawPackedGouraudQuadStream(m, 0, y, a[0x29]);
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern u8 D_8014A5E8[];
extern s32 D_8014A5E4;
void f_DrawProjectedEffectSpriteStream(u8 *a) {
    AreaSVec v;
    u8 *p;
    s32 r, k;

    p = PTR_AT(a, 0x78);
    if (p == NULL) {
        p = D_8014A5E8;
    }
    f_SetEffectProjectionTransform(6);
    v.x = S16_AT(a, 0x2E);
    v.y = S16_AT(a, 0x32);
    v.z = S16_AT(a, 0x36);
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
        D_1F800088 = D_1F800084_s32;
        r = rand();
        k = D_8014A5E4;
        r &= 0x7FF;
        D_1F800090 = r;
        PTR_AT(a, 0x78) = f_DrawProjectedSpriteDefinitionStream(p, k);
    }
}

typedef struct { s8 x, y, z; } Byte3;
extern Byte3 D_8010A464;
extern u8 D_8014C42C[];
void f_DrawAreaEffect15(u8 *a)
{
    s32 *d = D_1F800090_s32Array;
    u8 *s = a + 0x50;
    Byte3 c;

    c = D_8010A464;
    gte_ldfcdir(0, 0, 0);
    {
        s32 v = *(s16 *)(a + 0x50);
        u8 y = *(u16 *)(s + 4) >> 3;

        *d = v;
        c.y = y;
    }
    f_SetEffectRenderTransformSpinY(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8014C42C, 0, -0x1E, *(s16 *)(s + 2));
}

extern u8 D_8014C6FC[];
void f_DrawAreaEffect22(u8 *a) {
    s32 *d;
    s32 t;

    d = &D_1F800090;
    gte_ldfcdir(0, 0, 0);
    t = U16_AT(a, 0x4A) + 0x400;
    *d = S32_AT(a, 0x58);
    S16_AT(a, 0x4A) = t;
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    S16_AT(a, 0x4A) -= 0x400;
    f_DrawPackedGouraudQuadStream(D_8014C6FC, 0, -0x14, S32_AT(a, 0x5C));
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8014C6FC, 0, -0x14, S32_AT(a, 0x5C));
}

typedef struct { u8 b[4]; } B4;
extern B4 D_8010A480;
void f_DrawAreaEffect24(u8 *a)
{
    B4 c = D_8010A480;
    u8 *p = a;
    s32 t;
    s32 t3;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    __asm__ volatile("lwc2	$0, 0x2C( %0 );" "lwc2	$1, 0x30( %0 )" : : "r"(p));
    if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
        s32 v;
        register s32 k __asm__("$7");
        register s32 z __asm__("$4");
        register s32 w __asm__("$6");
        register u8 *q __asm__("$2");

        /* retail's order (a0, a2, the scratchpad high, a3's high, the load) needs every one of these as an
           unflagged hard-register set in this source order: sched1 ranks them by luid only */
        __asm__("" : "=r"(z) : "0"(0));
        __asm__("" : "=r"(w) : "0"(0xFFFFFF));
        q = (u8 *)0x1F800000;
        __asm__("" : "=r"(q) : "0"(q));
        k = 0x808040;
        v = *(s32 *)(q + 0x84);
        D_1F800088 = v;
        t = a[7];
        t3 = t * 3;
        t *= 4;
        f_DrawGradientEllipseRing(z, t3, w, k);
        f_DrawGradientEllipseRing(t3, t, 0x808040, 0);
    }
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
                g_EventMythicalTowerOfWisdom = 2;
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

void f_DrawMythicalTowerOpeningEffect(u8 *p)
{
    s32 *d = D_1F800090_s32Array;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x50);
    f_SetEffectRenderTransform(p + 0x2C, D_800A1CD4, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_8014C39C, *(s16 *)(p + 0x4E), *(s16 *)(p + 0x32), 0);
}

typedef struct { u16 a, b; } Range;
extern Range D_8014CA60[];
extern Range D_8014CA78[];
extern Range D_8014CA8C[];
extern Range D_8014CB10[];
extern Range D_8014CB20[];
extern Range D_8014CB34[];
extern Range D_8014CB64[];
extern Range D_8014CBA4[];
extern Range D_8014CBF4[];
extern Range D_8014CC7C[];
extern Range D_8014CCD4[];
extern Range D_8014CCEC[];
extern Range D_8014CD0C[];
extern Range D_8014CD34[];
extern Range D_8014CD70[];
extern Range D_8014CDA4[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8014CA60;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_8014CA78;
        n = 0x16;
        base = 0x4A7;
        break;
    case 2:
        t = D_8014CA8C;
        n = 0xD;
        base = 0;
        break;
    case 3:
        t = D_8014CB10;
        n = 0x1C;
        base = 0x1AC;
        break;
    case 4:
        t = D_8014CB20;
        n = 0xD;
        base = 0x24C;
        break;
    case 5:
        t = D_8014CB34;
        n = 0x1D;
        base = 0x26A;
        break;
    case 6:
        t = D_8014CB64;
        n = 0x6;
        base = 0x334;
        break;
    case 7:
        t = D_8014CBA4;
        n = 0x13;
        base = 0x399;
        break;
    case 8:
        t = D_8014CBF4;
        n = 0x14;
        base = 0x313;
        break;
    case 9:
        t = D_8014CC7C;
        n = 0x12;
        base = 0;
        break;
    case 10:
        t = D_8014CCD4;
        n = 0x12;
        base = 0x227;
        break;
    case 11:
        t = D_8014CCEC;
        n = 0xE;
        base = 0x162;
        break;
    case 12:
        t = D_8014CD0C;
        n = 0x8;
        base = 0x194;
        break;
    case 13:
        t = D_8014CD34;
        n = 0xD;
        base = 0x2B9;
        break;
    case 14:
        t = D_8014CD70;
        n = 0x1;
        base = 0x40;
        break;
    case 15:
        t = D_8014CDA4;
        n = 0x2;
        base = 0x61;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

void f_PlayForestSectionMusic(s32 i)
{
    if (g_PurifiedAreas & 0x40) {
        i += 4;
    }
    f_QueueBackgroundTrackAfterFade(D_8014CA58[i]);
}

void f_UpdateDonglinSnowFireflyPickup();
/* Updates Snow Firefly mode 0 while it is attached to a linked actor's model parts. After that actor signals
 * release, it emits the requested number of mode-1 fireflies and converts the original actor into
 * released-flight behavior. */
void f_UpdateSnowFireflyEmitterAttachment(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *o = *(u8 **)(a + 0x10);
    Actor *n;
    s16 *v;
    u8 *src;

    switch (a[5]) {
    case 0:
        a[0] = 2;
        a[5]++;
    case 1:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        if (g_TombaCutsceneControl != 0) {
            *(s16 *)(a + 0x40) = 0xF;
            a[5]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 3:
        if (o[0xBF] != 0) {
            a[5]++;
            *(s16 *)(a + 0x60) = o[0x5F] - 1;
        } else {
            v = g_ScratchVectorA_s16Array;
            v[0] = 0;
            v[1] = 0;
            v[2] = 0;
            f_PositionActorFromModelParts(a, 1, *(s32 *)(o + 0xDC), 0, v);
        }
        break;
    case 4:
        if (*(s16 *)(a + 0x60) == 0) {
            a[0x5E] = 1;
            a[5] = 0;
        } else {
            src = a + 0x2C;
            n = f_AllocateActor(0, 1, 2, 0x47);
            if (n != 0) {
                n->callback = f_UpdateDonglinSnowFireflyPickup;
                n->behaviour = 1;
                n->subtype = 0;
                n->x = *(u16 *)(src + 2);
                n->y = *(u16 *)(src + 6);
                S16_AT(n, 0x36) = *(u16 *)(src + 0xA);
                n->zone = g_Tomba_zone;
            }
            --*(s16 *)(a + 0x60);
        }
        break;
    }
}

typedef struct { s16 x; s16 z; } Pair;
extern Pair D_8014CE4C[];
/* Updates Snow Firefly mode 1 from its randomized launch drift through a fixed-coordinate flight and the
 * final hovering pattern. Exact narrative meaning of the destination remains unconfirmed. */
void f_UpdateReleasedSnowFireflyMotion(u8 *a)
{
    s32 x;
    s32 y;
    s32 z;
    s32 t;
    s16 n;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x50) = 0;
        *(s16 *)(a + 0x40) = 0x3C;
        a[5]++;
        a[3] = rand() & 3;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x50) = 0;
            a[5]++;
            *(s16 *)(a + 0x40) = a[3] * 10;
        } else {
            *(s16 *)(a + 0x32) -= 4;
            *(s32 *)(a + 0x30) -= rsin(*(s16 *)(a + 0x50)) * 0xC0;
            *(s16 *)(a + 0x50) += 0x80;
            *(s16 *)(a + 0x2E) += D_8014CE4C[a[3]].x;
            *(s16 *)(a + 0x36) += D_8014CE4C[a[3]].z;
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
        *(s16 *)(a + 0x50) = -0x1000;
        *(s16 *)(a + 0x52) = 0x200;
        a[5]++;
        *(s16 *)(a + 0x40) = 0x10;
        *(s16 *)(a + 0x48) = ((0x4B40 - *(s16 *)(a + 0x2E)) * 16) / *(s16 *)(a + 0x40);
        *(s16 *)(a + 0x4A) = ((-0x1F40 - *(s16 *)(a + 0x32)) * 16) / *(s16 *)(a + 0x40);
        *(s16 *)(a + 0x4C) = ((0x2DC0 - *(s16 *)(a + 0x36)) * 16) / *(s16 *)(a + 0x40);
    case 4:
        t = *(s16 *)(a + 0x50) << 8;
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) << 12;
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 12;
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) << 12;
        *(s16 *)(a + 0x50) += *(s16 *)(a + 0x52);
        *(s32 *)(a + 0x30) += t;
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 5:
        *(s16 *)(a + 0x48) = 0x180;
        *(s16 *)(a + 0x4C) = 0x180;
        a[5]++;
        if (rand() & 1) {
            *(s16 *)(a + 0x4E) = 0;
        } else {
            *(s16 *)(a + 0x4E) = 0x800;
        }
        *(s16 *)(a + 0x50) = 0;
        break;
    case 6:
        *(s16 *)(a + 0x2E) = 0x4B40;
        *(s16 *)(a + 0x32) = -0x1F40;
        *(s16 *)(a + 0x36) = 0x2DC0;
        *(s32 *)(a + 0x30) += rsin(*(s16 *)(a + 0x50)) << 11;
        if (a[3] & 1) {
            *(s16 *)(a + 0x44) = (rsin(*(s16 *)(a + 0x4E)) * 0x60) >> 4;
        } else {
            *(s16 *)(a + 0x44) = (rsin(*(s16 *)(a + 0x4E)) << 6) >> 4;
        }
        *(s16 *)(a + 0x50) += 0x28;
        *(s16 *)(a + 0x4E) += 0x18;
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * *(s16 *)(a + 0x44);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x44);
        break;
    }
}

extern s32 D_800BF85C;
/* Moves a captured Snow Firefly from its pickup position toward the collection destination while updating its
 * orbit, scale, and completion state. Called by the reviewed Donglin Snow Firefly actor. */
void f_UpdateCapturedSnowFireflyMotion(Actor *actor)
{
    switch (actor->subState) {

    case 0:
        actor->subState++;
        {
            u8 r = g_FrameCounter_u8;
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
        D_800BF85C = 0;
    }
}

void f_DrawProjectedEffectSpriteStream();
/* Snow Firefly pickup lifecycle. Collection increments FirefliesCaughtInDonglin, starts Collect Snow
 * Fireflies (event 0x6D), grants item 0x75, and retires the actor.\n\nEvent ownership atlas: starts 0x6D
 * Collect Snow Fireflies. */
void f_UpdateDonglinSnowFireflyPickup(Actor *actor) {
    u8 *st;
    s32 s;

    s = actor->state;
    switch (s) {
    case 0:
        actor->renderKind = 0x16;
        S32_AT(actor, 0x7C) = (s32)f_DrawProjectedEffectSpriteStream;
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
        if (D_800BFA20 < 6) {
            f_TestAndQueueActorForRender(actor);
            switch (actor->behaviour) {
            case 0:
                f_UpdateSnowFireflyEmitterAttachment(actor);
                break;
            case 1:
                f_UpdateReleasedSnowFireflyMotion(actor);
                break;
            case 2:
                f_UpdateCapturedSnowFireflyMotion(actor);
                break;
            }
        } else {
            actor->state = 3;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 2:
            actor->subState = 3;
            break;
        case 3:
            if (g_Tomba_health != 0) {
                st = (u8 *)&g_GameState;
                D_800BF85C = 0;
                st[0x19E]++;
                f_StartEvent(0x6D);
                f_AddItemWithMessage(0x75, 1);
                actor->state = 3;
            }
            break;
        case 0:
        case 1:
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

void f_UpdateDonglinSnowFireflyPickup();
/* Allocates a Snow Firefly actor and selects linked-emitter, released-flight, or collectible behavior.
 * Collectible mode enforces area, active-instance, and per-region/combined catch-count limits before
 * spawning. */
u8 *f_SpawnDonglinSnowFireflyActor(u8 *a, s32 b, s32 c)
{
    Actor *p;
    u8 *g;

    if (b == 2) {
        u8 *s;
        if (g_Tomba_zone >= 13) {
            return NULL;
        }
        s = g_SceneState_u8Array;
        if (*(s32 *)(s + 0x54) != 0) {
            return NULL;
        }
        g = (u8 *)&g_GameState;
        if (g[0x19D] + g[0x19E] >= 11) {
            return NULL;
        }
        if (g[0x19E] >= 10) {
            return NULL;
        }
        *(s32 *)(s + 0x54) = 1;
    }
    p = f_AllocateActor(0, 1, 2, 0x47);
    if (p != NULL) {
        p->callback = f_UpdateDonglinSnowFireflyPickup;
        p->behaviour = b;
        p->subtype = c;
        if (b == 0) {
            S32_AT(p, 0x10) = c;
        } else {
            p->x = *(s16 *)(a + 2);
            p->y = *(s16 *)(a + 6);
            S16_AT(p, 0x36) = *(s16 *)(a + 0xA);
            p->zone = g_Tomba_zone;
        }
    }
    return p;
}

void f_CollectSnowFirefly(void *arg0) {
    if (g_Tomba_health != 0) {
        D_800BF85C = 0;
        g_GameState.pad1[0x19D] += 1;
        f_StartEvent(0x6D, &g_GameState);
        f_AddItemWithMessage(0x75, 1);
        S8_AT(arg0, 4) = 3;
    }
}

extern u8 D_800BFA49;
extern u8 D_800BFA4A;
void f_UpdateSwitchRewardActor(Actor *a);
u8 *f_UpdateDonglinSwitchState2_0(Actor *actor) {
    s32 pos[3];
    s32 k;
    s32 r;
    Actor *p;

    S16_AT(pos, 2) = 0x332C;
    S16_AT(pos, 6) = -0x52C;
    S16_AT(pos, 10) = 0x1A40;
    f_SpawnTransientEffectAtFixedPosition(8, pos, -0x20);
    if (!(D_800BFA49 & 2)) {
        r = rand() & 0xF;
        if (r == 0) {
            k = 1;
        } else if (r == 1) {
            k = 2;
        } else if (r == 2) {
            k = 3;
        } else if (r == 3) {
            return 0;
        } else {
            k = 0;
        }
    } else {
        r = rand() & 3;
        if (r == 0) {
            k = 1;
        } else if (r == 1) {
            k = 2;
        } else if (r == 2) {
            k = 3;
        } else {
            return 0;
        }
    }
    if ((u32)(k - 2) < 2 && D_800BFA4A >= 4) {
        return 0;
    }
    if (k == 0) {
        p = f_AllocateActor(actor, 0, 2, 0x50);
    } else {
        p = f_AllocateActor(actor, 0, 5, 3);
    }
    if (p != 0) {
        AS_S32(p->callback) = (s32)f_UpdateSwitchRewardActor;
        p->subtype = k;
        AS_U16(p->x) = U16_AT(pos, 2);
        AS_U16(p->y) = U16_AT(pos, 6);
        AS_U16(p->z) = U16_AT(pos, 10);
    }
    return p;
}

void f_InitializeSwitchReward(Actor *actor) {
    actor->renderKind = 0x10;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->state++;
    actor->partFrame = 0xF0;
    switch (actor->subtype) {
    case 0:
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_8014CEF0, 4);
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x20;
        actor->height = 0x40;
        break;
    case 1:
        AS_S32(actor->resource) = (s32)g_FileTable[0];
        f_StartActorTimedFrameSequence(actor, D_80017334, 0);
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x20;
        actor->height = 0x40;
        break;
    case 2:
        AS_S32(actor->resource) = (s32)g_FileTable[0];
        f_StartActorTimedFrameSequence(actor, D_80017334, 1);
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x40;
        actor->height = 0x80;
        actor->behaviour = 0x64;
        actor->spriteClut = 0x2B1F;
        break;
    case 3:
        AS_S32(actor->resource) = (s32)g_FileTable[0];
        f_StartActorTimedFrameSequence(actor, D_80017334, 1);
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x40;
        actor->height = 0x80;
        actor->spriteClut = 0x2A5F;
        actor->behaviour = 0xC8;
        break;
    }
}

/* f_CollectSwitchRewardItem, inlined */
static inline void inl_80141770(Actor *actor)
{
    f_AddItemWithMessage(0x3D, 1);
    f_DespawnGrabbedItem(actor);
    actor->state = 3;
    g_GameState.pad1[0x1D8] |= 2;
}
/* f_CollectSwitchRewardAP, inlined */
static inline void inl_801417C4(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        actor->step++;
        actor->subStep = 0;
    case 1:
        if (f_GrantPickupAP(actor, actor->behaviour)) {
            g = (u8 *)&g_GameState;
            actor->state = 3;
            g[0x1DA]++;
        }
        break;
    }
}
/* f_CollectSwitchRewardHealth, inlined */
static inline void inl_8014183C(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        actor->subStep = 0;
    case 1:
        if (f_GrantPickupHealth(actor, 1)) {
            actor->state = 3;
        }
        break;
    }
}
void f_UpdateSwitchRewardActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        f_InitializeSwitchReward(actor);
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            actor->velY = -0x4000;
            actor->unk50 = 0x280;
            actor->subState = 1;
            actor->unk60 = 0x4000;
            actor->flags = 1;
            break;
        case 1:
            POS_Y(actor) += actor->velY << 8;
            actor->velY += actor->unk50;
            if (actor->velY > 0) {
                actor->unk4E = 0;
                actor->subState++;
            }
            break;
        case 2:
            actor->unk4E += 0x200;
            if (actor->unk4E >= 0x1000) {
                actor->subState++;
            }
            break;
        case 3:
            POS_Y(actor) += actor->velY << 8;
            actor->velY += actor->unk50;
            if (actor->unk60 < actor->velY) {
                actor->state = 3;
                f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x20);
            }
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorTimedFrameSequence(actor);
        }
        break;
    case 2:
        switch (actor->subtype) {
        case 0:
            switch (actor->subState) {
            case 1:
                if (f_TestAndQueueActorForRender(actor) != 0) {
                    f_AdvanceActorTimedFrameSequence(actor);
                }
                break;
            case 2:
            case 3:
                inl_80141770(actor);
                break;
            }
            break;
        case 2:
        case 3:
            inl_801417C4(actor);
            break;
        case 1:
            inl_8014183C(actor);
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_CollectSwitchRewardItem(Actor *actor) {
    f_AddItemWithMessage(0x3D, 1);
    f_DespawnGrabbedItem(actor);
    actor->state = 3;
    g_GameState.pad1[0x1D8] |= 2;
}

void f_CollectSwitchRewardAP(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        actor->step++;
        actor->subStep = 0;
    case 1:
        if (f_GrantPickupAP(actor, actor->behaviour)) {
            g = (u8 *)&g_GameState;
            actor->state = 3;
            g[0x1DA]++;
        }
        break;
    }
}

void f_CollectSwitchRewardHealth(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        actor->subStep = 0;
    case 1:
        if (f_GrantPickupHealth(actor, 1)) {
            actor->state = 3;
        }
        break;
    }
}

extern u8 *g_FileTableEntry11;
extern s16 D_1F8000F0;
extern s16 g_CameraYaw_s16;
/* Reads the backdrop layer header, then scrolls the layer with the camera. */
void f_UpdateTilemapLayerScroll(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
    s32 y, x;
    u16 n;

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
        y = (D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12;
        y += a[0x11] * 8;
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
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
/* Draws the scrolling backdrop: a screen of 16x16 tiles from a map that wraps horizontally. */
void f_DrawDonglinWrappedTilemapLayer(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    u16 sy = U16_AT(a, 0x2A);
    s16 y0;
    s32 size;
    u16 sx;
    s16 x0;
    s16 row, col, x, y, c, i;
    T2Sprt16b *p, *start;
    s16 t;

    y0 = sy - 0x88;
    row = (y0 >> 4) * w2;
    size = w2 * a[0x11];
    sx = U16_AT(a, 0x28);
    x0 = sx - 0xB0;
    sx = -sx + 0x98;
    sy = -sy + 0x70;
    y0 += 16;
    x0 += 16;
    col = x0 >> 4;
    if (col < 0) {
        do {
            col += a[0x10];
        } while (col < 0);
    }
    while (col >= a[0x10]) {
        col -= a[0x10];
    }
    if (g_AreaSection == 0x13) {
        return;
    }
    col <<= 1;
    p = g_UiPrimitiveCursor_T2Sprt16bPtr;
    start = p;
    for (y = y0; y < y0 + 0x100; y += 16) {
        c = col;
        for (x = x0; x < x0 + 0x160;) {
            if (row <= 0) {
                if (g_Camera_s16Array[0x10] < 0) {
                    t = *(u16 *)(*(u8 **)(a + 0x14) + c);
                } else {
                    t = *(u16 *)(*(u8 **)(a + 0x14) + (size - w2 + c));
                }
            } else if (row >= size) {
                t = *(u16 *)(*(u8 **)(a + 0x14) + (size - w2 + c));
            } else {
                t = *(u16 *)(*(u8 **)(a + 0x14) + (row + c));
            }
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
    }
    p[-1].tag = g_RenderOrderingTables_u32Ptr[0x7FF] | 0x03000000;
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    *(T2Sprt16b **)&g_RenderOrderingTables_u32Ptr[0x7FF] = p;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
}
